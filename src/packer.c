/*
 * Packer Main Module
 *
 * Orchestrates the packing process for multiple executable formats (ELF64, PE32, PE64).
 * Process: detect input, load stage1/stage2, calculate layout, encrypt, write output.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <errno.h>

#include "../include/packer.h"
#include "../include/format.h"
#include "../include/packer_internal.h"
#include "../include/manifest.h"
#include "../include/crypto.h"
#include "../include/pe.h"

typedef struct {
    uint8_t *data;
    size_t size;
    t_convex_hull hull;
} t_stage_info_internal;

typedef struct {
    t_format_type format_type;
    const char *stage1_name;
    const char *stage2_name;
} t_output_format;

const char *packer_result_string(t_packer_result result)
{
    switch (result) {
        case PACKER_OK:         return "Success";
        case PACKER_ERROR:      return "General error";
        case PACKER_ERROR_FORMAT: return "Unsupported format";
        case PACKER_ERROR_IO:     return "I/O error";
        case PACKER_ERROR_MEMORY: return "Memory allocation failed";
        case PACKER_ERROR_CRYPTO: return "Encryption error";
        case PACKER_ERROR_STAGE:  return "Stage loader error";
        default:                return "Unknown error";
    }
}

void packer_options_init(t_packer_options *opts)
{
    memset(opts, 0, sizeof(t_packer_options));
    opts->output_path = PACKER_DEFAULT_OUTPUT;
}

const char *packer_get_supported_formats(void)
{
    extern const char *format_get_supported_names(void);
    return format_get_supported_names();
}

/* Memory map a file for reading */
static void *mmap_file_ro(const char *path, size_t *size)
{
    int fd = open(path, O_RDONLY);
    if (fd < 0)
        return NULL;

    struct stat st;
    if (fstat(fd, &st) < 0) {
        close(fd);
        return NULL;
    }

    if (st.st_size == 0) {
        close(fd);
        return NULL;
    }

    if ((size_t)st.st_size > PACKER_MAX_INPUT_SIZE) {
        fprintf(stderr, "Error: File too large (max %d MB)\n",
                PACKER_MAX_INPUT_SIZE / (1024 * 1024));
        close(fd);
        return NULL;
    }

    void *data = mmap(NULL, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);

    if (data == MAP_FAILED)
        return NULL;

    *size = st.st_size;
    return data;
}

static off_t get_file_pos(int fd)
{
    return lseek(fd, 0, SEEK_CUR);
}

t_packer_result packer_check(const char *path, char *info, size_t info_size)
{
    if (access(path, R_OK) < 0) {
        if (info && info_size > 0)
            snprintf(info, info_size, "Cannot read file: %s", strerror(errno));
        return PACKER_ERROR_IO;
    }

    size_t size;
    uint8_t *data = mmap_file_ro(path, &size);
    if (!data) {
        if (info && info_size > 0)
            snprintf(info, info_size, "Failed to map file: %s", strerror(errno));
        return PACKER_ERROR_IO;
    }

    t_format_type type = format_detect(data, size);
    if (type == FORMAT_TYPE_UNKNOWN) {
        munmap(data, size);
        if (info && info_size > 0)
            snprintf(info, info_size, "Unknown format (supported: %s)",
                     packer_get_supported_formats());
        return PACKER_ERROR_FORMAT;
    }

    t_exec_info exec_info;
    if (format_parse(data, size, &exec_info) < 0) {
        munmap(data, size);
        if (info && info_size > 0)
            snprintf(info, info_size, "Failed to parse %s format", format_name(type));
        return PACKER_ERROR_FORMAT;
    }

    if (exec_info.num_segments == 0) {
        format_free(&exec_info);
        munmap(data, size);
        if (info && info_size > 0)
            snprintf(info, info_size, "No loadable segments found");
        return PACKER_ERROR_FORMAT;
    }

    if (info && info_size > 0) {
        extern int format_get_info_string(const t_exec_info *, char *, size_t);
        format_get_info_string(&exec_info, info, info_size);
    }

    format_free(&exec_info);
    munmap(data, size);
    return PACKER_OK;
}

/* Determine output format and stage1 based on input format */
static int get_output_format(t_format_type input_type, t_output_format *out)
{
    memset(out, 0, sizeof(t_output_format));

    switch (input_type) {
        case FORMAT_TYPE_ELF64:
            out->format_type = FORMAT_TYPE_ELF64;
            out->stage1_name = "stage1";
            out->stage2_name = "stage2";
            return 0;

        case FORMAT_TYPE_PE64:
            out->format_type = FORMAT_TYPE_PE64;
            out->stage1_name = "stage1_win.exe";
            out->stage2_name = "stage2_win.dll";
            return 0;

        case FORMAT_TYPE_PE32:
            out->format_type = FORMAT_TYPE_PE32;
            out->stage1_name = "stage1_win32.exe";
            out->stage2_name = "stage2_win32.dll";
            return 0;

        default:
            fprintf(stderr, "Error: No output format mapping for input type %d\n",
                    input_type);
            return -1;
    }
}

static int write_elf_output(int out_fd,
                            const t_packer_layout *layout,
                            const t_stage_info_internal *stage1,
                            const uint8_t *stage2_data,
                            size_t stage2_size,
                            const t_stage_info_internal *guest,
                            uint64_t guest_entry,
                            t_crypto_algorithm alg,
                            const uint8_t *key,
                            const uint8_t *nonce,
                            int key_interactive)
{
    const t_format_ops *ops = format_get_ops(FORMAT_TYPE_ELF64);
    if (!ops) {
        fprintf(stderr, "Error: ELF64 output format not available\n");
        return -1;
    }

    uint8_t header_buf[4096];
    uint64_t entry_point = layout->base_offset + ((t_elf64_ehdr *)stage1->data)->e_entry;

    int header_size = ops->build_header(header_buf, sizeof(header_buf),
                                        entry_point,
                                        sizeof(t_elf64_ehdr),
                                        layout->num_phdrs);
    if (header_size < 0) {
        fprintf(stderr, "Error: Failed to build ELF header\n");
        return -1;
    }

    if (writer_write_all(out_fd, header_buf, header_size) < 0)
        return -1;

    size_t phdr_buf_size = layout->num_phdrs * ops->phdr_size;
    uint8_t *phdrs_buf = malloc(phdr_buf_size);
    if (!phdrs_buf)
        return -1;
    memset(phdrs_buf, 0, phdr_buf_size);

    t_elf64_phdr *phdrs = (t_elf64_phdr *)phdrs_buf;
    t_stage_info stage1_for_layout = {
        .data = stage1->data,
        .size = stage1->size,
        .hull = stage1->hull
    };
    if (elf_build_phdrs(phdrs, layout, &stage1_for_layout, stage1->data) < 0) {
        free(phdrs_buf);
        return -1;
    }

    if (writer_write_all(out_fd, phdrs_buf, phdr_buf_size) < 0) {
        free(phdrs_buf);
        return -1;
    }
    free(phdrs_buf);

    off_t current = get_file_pos(out_fd);
    if (current < 0) return -1;
    if (writer_pad_to(out_fd, current, layout->first_segment_offset) < 0) return -1;

    if (writer_write_all(out_fd, stage1->data, stage1->size) < 0) return -1;

    current = get_file_pos(out_fd);
    if (current < 0) return -1;
    size_t stage1_end = align_up(layout->first_segment_offset + stage1->size, 0x1000);
    if (writer_pad_to(out_fd, current, stage1_end) < 0) return -1;

    if (stage2_size > 0) {
        if (writer_write_all(out_fd, stage2_data, stage2_size) < 0) return -1;
        current = get_file_pos(out_fd);
        if (current < 0) return -1;
        size_t stage2_end = align_up(layout->stage2_offset + stage2_size, 0x1000);
        if (writer_pad_to(out_fd, current, stage2_end) < 0) return -1;
    }

    t_crypto_state crypto_state;
    if (crypto_init(&crypto_state, alg, key, nonce) < 0) {
        fprintf(stderr, "Error: Failed to initialize crypto\n");
        return -1;
    }

    if (crypto_encrypt_stream(out_fd, &crypto_state, guest->data, guest->size) < 0) {
        fprintf(stderr, "Error: Encryption failed\n");
        crypto_cleanup(&crypto_state);
        return -1;
    }
    crypto_cleanup(&crypto_state);

    current = get_file_pos(out_fd);
    if (current < 0) return -1;
    if (writer_pad_to(out_fd, current, layout->manifest_offset) < 0) return -1;

    const t_crypto_ops *crypto_ops = crypto_get_ops(alg);
    t_manifest_params mparams = {
        .guest_hull_start = guest->hull.start,
        .guest_hull_end = guest->hull.end,
        .guest_entry = guest_entry,
        .guest_ehdr = (t_elf64_ehdr *)guest->data,
        .key = key,
        .nonce = nonce,
        .key_interactive = key_interactive,
        .algorithm = alg,
        .key_size = crypto_ops ? crypto_ops->key_size : 0,
        .nonce_size = crypto_ops ? crypto_ops->nonce_size : 0
    };

    if (manifest_write(out_fd, layout, &mparams, guest->size, stage2_size) < 0) {
        fprintf(stderr, "Error: Failed to write manifest\n");
        return -1;
    }

    if (manifest_write_end_marker(out_fd, layout->manifest_offset) < 0)
        return -1;

    return 0;
}

static int calc_pe_layout(t_format_type pe_type,
                          const t_stage_info_internal *stage1,
                          size_t stage2_size,
                          size_t guest_size,
                          t_packer_layout *layout)
{
    (void)pe_type;
    memset(layout, 0, sizeof(t_packer_layout));

    t_pe_dos_header *dos = (t_pe_dos_header *)stage1->data;
    t_pe_nt_headers_common *nt = (t_pe_nt_headers_common *)(stage1->data + dos->e_lfanew);
    int num_sections = nt->FileHeader.NumberOfSections;

    size_t header_size;
    if (pe_type == FORMAT_TYPE_PE32) {
        header_size = sizeof(t_pe_dos_header) +
                      sizeof(uint32_t) +
                      sizeof(t_pe_coff_header) +
                      sizeof(t_pe32_optional_header) +
                      (num_sections * sizeof(t_pe_section_header));
    } else {
        header_size = sizeof(t_pe_dos_header) +
                      sizeof(uint32_t) +
                      sizeof(t_pe_coff_header) +
                      sizeof(t_pe64_optional_header) +
                      (num_sections * sizeof(t_pe_section_header));
    }

    header_size = (header_size + 0x1FF) & ~0x1FF;

    layout->first_segment_offset = header_size;
    layout->stage1_offset = header_size;

    size_t stage1_aligned = (stage1->size + 0x1FF) & ~0x1FF;
    layout->stage2_offset = layout->stage1_offset + stage1_aligned;

    size_t stage2_aligned = stage2_size > 0 ? ((stage2_size + 0x1FF) & ~0x1FF) : 0;
    layout->guest_offset = layout->stage2_offset + stage2_aligned;

    layout->manifest_offset = layout->guest_offset + guest_size;
    layout->num_phdrs = num_sections;

    return 0;
}

/* Write PE headers for packed executable */
static int write_pe_headers(int out_fd,
                            t_format_type pe_type,
                            const t_stage_info_internal *stage1,
                            const t_packer_layout *layout,
                            uint64_t image_base,
                            uint64_t entry_rva)
{
    t_pe_dos_header *stage1_dos = (t_pe_dos_header *)stage1->data;
    t_pe_nt_headers_common *stage1_nt = (t_pe_nt_headers_common *)(stage1->data + stage1_dos->e_lfanew);
    int num_sections = stage1_nt->FileHeader.NumberOfSections;

    uint32_t opt_header_size = stage1_nt->FileHeader.SizeOfOptionalHeader;
    t_pe_section_header *stage1_sections = (t_pe_section_header *)(
        stage1->data + stage1_dos->e_lfanew +
        sizeof(uint32_t) + sizeof(t_pe_coff_header) + opt_header_size);

    const uint32_t e_lfanew = 0x40;
    size_t header_size;
    if (pe_type == FORMAT_TYPE_PE32) {
        header_size = e_lfanew +
                      sizeof(uint32_t) +
                      sizeof(t_pe_coff_header) +
                      sizeof(t_pe32_optional_header) +
                      (num_sections * sizeof(t_pe_section_header));
    } else {
        header_size = e_lfanew +
                      sizeof(uint32_t) +
                      sizeof(t_pe_coff_header) +
                      sizeof(t_pe64_optional_header) +
                      (num_sections * sizeof(t_pe_section_header));
    }
    header_size = (header_size + 0x1FF) & ~0x1FF;

    uint8_t *header_buf = calloc(1, header_size);
    if (!header_buf)
        return -1;

    uint8_t *ptr = header_buf;

    t_pe_dos_header *dos = (t_pe_dos_header *)ptr;
    dos->e_magic = PE_DOS_MAGIC;
    dos->e_cblp = 0x90;
    dos->e_cp = 0x03;
    dos->e_cparhdr = 0x04;
    dos->e_maxalloc = 0xFFFF;
    dos->e_sp = 0xB8;
    dos->e_lfarlc = 0x40;
    dos->e_lfanew = e_lfanew;
    ptr += sizeof(t_pe_dos_header);

    *(uint32_t *)(header_buf + e_lfanew) = PE_SIGNATURE;

    uint8_t *pe_ptr = header_buf + e_lfanew + sizeof(uint32_t);
    t_pe_coff_header *coff = (t_pe_coff_header *)pe_ptr;
    memcpy(coff, &stage1_nt->FileHeader, sizeof(t_pe_coff_header));
    pe_ptr += sizeof(t_pe_coff_header);

    if (pe_type == FORMAT_TYPE_PE32) {
        t_pe32_optional_header *opt = (t_pe32_optional_header *)pe_ptr;

        memcpy(opt,
               (uint8_t *)stage1_nt + sizeof(t_pe_nt_headers_common),
               sizeof(t_pe32_optional_header));

        opt->AddressOfEntryPoint = (uint32_t)entry_rva;
        opt->ImageBase = (uint32_t)image_base;

        uint32_t max_rva = 0;
        for (int i = 0; i < num_sections; i++) {
            uint32_t sect_end = stage1_sections[i].VirtualAddress +
                                stage1_sections[i].Misc.VirtualSize;
            if (sect_end > max_rva)
                max_rva = sect_end;
        }
        opt->SizeOfImage = (max_rva + 0xFFF) & ~0xFFF;

        t_pe_data_directory reloc_dd = opt->DataDirectory[PE_DD_BASERELOC];
        memset(opt->DataDirectory, 0, sizeof(opt->DataDirectory));
        opt->DataDirectory[PE_DD_BASERELOC] = reloc_dd;

        pe_ptr += sizeof(t_pe32_optional_header);
    } else {
        t_pe64_optional_header *opt = (t_pe64_optional_header *)pe_ptr;

        memcpy(opt,
               (uint8_t *)stage1_nt + sizeof(t_pe_nt_headers_common),
               sizeof(t_pe64_optional_header));

        opt->AddressOfEntryPoint = (uint32_t)entry_rva;
        opt->ImageBase = image_base;

        uint32_t max_rva = 0;
        for (int i = 0; i < num_sections; i++) {
            uint32_t sect_end = stage1_sections[i].VirtualAddress +
                                stage1_sections[i].Misc.VirtualSize;
            if (sect_end > max_rva)
                max_rva = sect_end;
        }
        opt->SizeOfImage = (max_rva + 0xFFF) & ~0xFFF;

        t_pe_data_directory reloc_dd = opt->DataDirectory[PE_DD_BASERELOC];
        memset(opt->DataDirectory, 0, sizeof(opt->DataDirectory));
        opt->DataDirectory[PE_DD_BASERELOC] = reloc_dd;

        pe_ptr += sizeof(t_pe64_optional_header);
    }

    t_pe_section_header *sections = (t_pe_section_header *)pe_ptr;
    uint32_t current_file_offset = (uint32_t)layout->first_segment_offset;

    for (int i = 0; i < num_sections; i++) {
        memcpy(&sections[i], &stage1_sections[i], sizeof(t_pe_section_header));

        uint32_t section_size = stage1_sections[i].SizeOfRawData;
        current_file_offset = (current_file_offset + 0x1FF) & ~0x1FF;
        sections[i].PointerToRawData = current_file_offset;
        current_file_offset += section_size;
    }

    int result = writer_write_all(out_fd, header_buf, header_size);
    free(header_buf);

    return result;
}

static int write_pe_output(int out_fd,
                           t_format_type pe_type,
                           const t_stage_info_internal *stage1,
                           const uint8_t *stage2_data,
                           size_t stage2_size,
                           const t_stage_info_internal *guest,
                           uint64_t guest_entry,
                           t_crypto_algorithm alg,
                           const uint8_t *key,
                           const uint8_t *nonce,
                           int key_interactive,
                           int verbose)
{
    (void)guest_entry;
    (void)key_interactive;
    (void)verbose;

    t_packer_layout layout;
    if (calc_pe_layout(pe_type, stage1, stage2_size, guest->size, &layout) < 0) {
        fprintf(stderr, "Error: Failed to calculate PE layout\n");
        return -1;
    }

    t_pe_dos_header *stage1_dos = (t_pe_dos_header *)stage1->data;
    t_pe_nt_headers_common *stage1_nt = (t_pe_nt_headers_common *)(stage1->data + stage1_dos->e_lfanew);

    uint64_t stage1_image_base;
    uint32_t stage1_entry_rva;

    if (pe_type == FORMAT_TYPE_PE32) {
        t_pe32_optional_header *opt = (t_pe32_optional_header *)((uint8_t *)stage1_nt +
                                       sizeof(t_pe_nt_headers_common));
        stage1_image_base = opt->ImageBase;
        stage1_entry_rva = opt->AddressOfEntryPoint;
    } else {
        t_pe64_optional_header *opt = (t_pe64_optional_header *)((uint8_t *)stage1_nt +
                                       sizeof(t_pe_nt_headers_common));
        stage1_image_base = opt->ImageBase;
        stage1_entry_rva = opt->AddressOfEntryPoint;
    }

    uint64_t image_base = stage1_image_base;
    uint64_t entry_rva = stage1_entry_rva;

    if (write_pe_headers(out_fd, pe_type, stage1, &layout, image_base, entry_rva) < 0) {
        fprintf(stderr, "Error: Failed to write PE headers\n");
        return -1;
    }

    t_pe_dos_header *s1_dos = (t_pe_dos_header *)stage1->data;
    t_pe_nt_headers_common *s1_nt = (t_pe_nt_headers_common *)(stage1->data + s1_dos->e_lfanew);
    uint32_t s1_opt_size = s1_nt->FileHeader.SizeOfOptionalHeader;
    t_pe_section_header *s1_sections = (t_pe_section_header *)(stage1->data + s1_dos->e_lfanew +
                                    sizeof(uint32_t) + sizeof(t_pe_coff_header) + s1_opt_size);

    off_t current = get_file_pos(out_fd);
    if (current < 0) return -1;
    if (writer_pad_to(out_fd, current, layout.first_segment_offset) < 0) return -1;

    for (int i = 0; i < s1_nt->FileHeader.NumberOfSections; i++) {
        t_pe_section_header *sect = &s1_sections[i];

        if (sect->SizeOfRawData == 0)
            continue;

        current = get_file_pos(out_fd);
        if (current < 0) return -1;
        uint32_t aligned_offset = ((uint32_t)current + 0x1FF) & ~0x1FF;
        if (writer_pad_to(out_fd, current, aligned_offset) < 0) return -1;

        uint8_t *section_data = stage1->data + sect->PointerToRawData;
        if (writer_write_all(out_fd, section_data, sect->SizeOfRawData) < 0) return -1;
    }

    current = get_file_pos(out_fd);
    if (current < 0) return -1;
    if (writer_pad_to(out_fd, current, layout.stage2_offset) < 0) return -1;

    if (stage2_size > 0) {
        if (writer_write_all(out_fd, stage2_data, stage2_size) < 0) return -1;
        current = get_file_pos(out_fd);
        if (current < 0) return -1;
        size_t stage2_aligned = (stage2_size + 0x1FF) & ~0x1FF;
        if (writer_pad_to(out_fd, current, layout.stage2_offset + stage2_aligned) < 0) return -1;
    }

    t_crypto_state crypto_state;
    if (crypto_init(&crypto_state, alg, key, nonce) < 0) {
        fprintf(stderr, "Error: Failed to initialize crypto\n");
        return -1;
    }

    if (crypto_encrypt_stream(out_fd, &crypto_state, guest->data, guest->size) < 0) {
        fprintf(stderr, "Error: Encryption failed\n");
        crypto_cleanup(&crypto_state);
        return -1;
    }
    crypto_cleanup(&crypto_state);

    current = get_file_pos(out_fd);
    if (current < 0) return -1;

    const t_crypto_ops *crypto_ops = crypto_get_ops(alg);

    t_manifest manifest = {
        .stage2 = { layout.stage2_offset, stage2_size },
        .guest = { layout.guest_offset, guest->size },
        .original_size = guest->size,
        .entry_point = guest_entry,
        .phdr_offset = 0,
        .phnum = 0,
        .phdr_vaddr = 0,
        .base_offset = image_base,
        .is_pie = 1,
        .key_external = key_interactive ? 1 : 0,
        .algorithm = alg,
        .key_size = crypto_ops ? crypto_ops->key_size : 0,
        .nonce_size = crypto_ops ? crypto_ops->nonce_size : 0,
    };

    memcpy(manifest.magic, MANIFEST_MAGIC, 8);

    if (crypto_ops) {
        memcpy(manifest.key, key, crypto_ops->key_size);
        memcpy(manifest.nonce, nonce, crypto_ops->nonce_size);
    }

    if (writer_write_all(out_fd, &manifest, sizeof(manifest)) < 0)
        return -1;

    t_end_marker marker = {
        .manifest_offset = (uint64_t)current
    };
    memcpy(marker.magic, END_MARKER_MAGIC, 8);

    if (writer_write_all(out_fd, &marker, sizeof(marker)) < 0)
        return -1;

    return 0;
}

t_packer_result packer_run(const t_packer_options *opts)
{
    if (!opts || !opts->input_path) {
        fprintf(stderr, "Error: No input file specified\n");
        return PACKER_ERROR;
    }

    const char *output_path = opts->output_path ? opts->output_path : PACKER_DEFAULT_OUTPUT;
    int verbose = opts->verbose;

    if (verbose)
        printf("Packing: %s -> %s\n", opts->input_path, output_path);

    size_t guest_size;
    uint8_t *guest_data = mmap_file_ro(opts->input_path, &guest_size);
    if (!guest_data) {
        fprintf(stderr, "Error: Failed to map input file\n");
        return PACKER_ERROR_IO;
    }

    t_format_type guest_type = format_detect(guest_data, guest_size);
    if (guest_type == FORMAT_TYPE_UNKNOWN) {
        fprintf(stderr, "Error: Unknown input format (supported: %s)\n",
                packer_get_supported_formats());
        munmap(guest_data, guest_size);
        return PACKER_ERROR_FORMAT;
    }

    t_exec_info guest_info;
    if (format_parse(guest_data, guest_size, &guest_info) < 0) {
        fprintf(stderr, "Error: Failed to parse input file\n");
        munmap(guest_data, guest_size);
        return PACKER_ERROR_FORMAT;
    }

    if (guest_info.num_segments == 0) {
        fprintf(stderr, "Error: No loadable segments in input file\n");
        format_free(&guest_info);
        munmap(guest_data, guest_size);
        return PACKER_ERROR_FORMAT;
    }

    if (verbose)
        printf("Input format: %s (%d-bit, %d segments)\n",
               format_name(guest_type), guest_info.word_size, guest_info.num_segments);

    t_output_format out_fmt;
    if (get_output_format(guest_type, &out_fmt) < 0) {
        fprintf(stderr, "Error: Cannot determine output format for input type\n");
        format_free(&guest_info);
        munmap(guest_data, guest_size);
        return PACKER_ERROR_FORMAT;
    }

    if (verbose) {
        printf("Output format: %s\n", format_name(out_fmt.format_type));
        printf("Using stage1: %s\n", out_fmt.stage1_name);
        if (out_fmt.stage2_name)
            printf("Using stage2: %s\n", out_fmt.stage2_name);
    }

    size_t stage1_size;
    uint8_t *stage1_data = utils_read_stage_file(out_fmt.stage1_name, &stage1_size);
    if (!stage1_data) {
        fprintf(stderr, "Error: Failed to load stage1 '%s'\n", out_fmt.stage1_name);
        format_free(&guest_info);
        munmap(guest_data, guest_size);
        return PACKER_ERROR_STAGE;
    }

    t_format_type stage1_type = format_detect(stage1_data, stage1_size);
    if (stage1_type != out_fmt.format_type) {
        fprintf(stderr, "Error: Stage1 '%s' is not %s format (detected: %s)\n",
                out_fmt.stage1_name, format_name(out_fmt.format_type), format_name(stage1_type));
        free(stage1_data);
        format_free(&guest_info);
        munmap(guest_data, guest_size);
        return PACKER_ERROR_STAGE;
    }

    t_exec_info stage1_exec_info;
    if (format_parse(stage1_data, stage1_size, &stage1_exec_info) < 0) {
        fprintf(stderr, "Error: Failed to parse stage1\n");
        free(stage1_data);
        format_free(&guest_info);
        munmap(guest_data, guest_size);
        return PACKER_ERROR_STAGE;
    }

    if (verbose)
        printf("Stage1: %zu bytes, %d segments\n", stage1_size, stage1_exec_info.num_segments);

    t_convex_hull guest_hull, stage1_hull;
    guest_hull.start = guest_info.hull_start;
    guest_hull.end = guest_info.hull_end;
    stage1_hull.start = stage1_exec_info.hull_start;
    stage1_hull.end = stage1_exec_info.hull_end;

    uint64_t base_offset;
    if (format_is_relocatable(&guest_info)) {
        base_offset = 0x800000;
        if (verbose)
            printf("Guest is PIE, using base 0x%lx\n", (unsigned long)base_offset);
    } else {
        base_offset = format_get_base_address(&guest_info);
        if (verbose)
            printf("Guest is fixed-address, base 0x%lx\n", (unsigned long)base_offset);
    }

    if (format_apply_relocations(&stage1_exec_info, stage1_data, stage1_size, base_offset) < 0) {
        fprintf(stderr, "Error: Failed to apply relocations to stage1\n");
        format_free(&stage1_exec_info);
        free(stage1_data);
        format_free(&guest_info);
        munmap(guest_data, guest_size);
        return PACKER_ERROR;
    }

    size_t stage2_size = 0;
    uint8_t *stage2_data = NULL;
    if (out_fmt.stage2_name) {
        stage2_data = utils_read_stage_file(out_fmt.stage2_name, &stage2_size);
        if (!stage2_data && verbose)
            printf("Warning: Stage2 '%s' not available\n", out_fmt.stage2_name);
        else if (verbose)
            printf("Stage2: %zu bytes\n", stage2_size);
    }

    t_crypto_algorithm alg = CRYPTO_ALG_CHACHA20;
    const t_crypto_ops *crypto_ops = crypto_get_ops(alg);
    if (!crypto_ops) {
        fprintf(stderr, "Error: Crypto algorithm not available\n");
        free(stage2_data);
        format_free(&stage1_exec_info);
        free(stage1_data);
        format_free(&guest_info);
        munmap(guest_data, guest_size);
        return PACKER_ERROR_CRYPTO;
    }

    uint8_t key[CRYPTO_MAX_KEY_SIZE];
    uint8_t nonce[CRYPTO_MAX_NONCE_SIZE];

    if (crypto_random_key(alg, key) < 0) {
        fprintf(stderr, "Error: Failed to generate encryption key\n");
        free(stage2_data);
        format_free(&stage1_exec_info);
        free(stage1_data);
        format_free(&guest_info);
        munmap(guest_data, guest_size);
        return PACKER_ERROR_CRYPTO;
    }

    if (crypto_random_nonce(alg, nonce) < 0) {
        fprintf(stderr, "Error: Failed to generate nonce\n");
        free(stage2_data);
        format_free(&stage1_exec_info);
        free(stage1_data);
        format_free(&guest_info);
        munmap(guest_data, guest_size);
        return PACKER_ERROR_CRYPTO;
    }

    if (verbose)
        printf("Encryption: %s\n", crypto_ops->name);

    int out_fd = open(output_path, O_WRONLY | O_CREAT | O_TRUNC, 0755);
    if (out_fd < 0) {
        fprintf(stderr, "Error: Cannot create output file: %s\n", strerror(errno));
        free(stage2_data);
        format_free(&stage1_exec_info);
        free(stage1_data);
        format_free(&guest_info);
        munmap(guest_data, guest_size);
        return PACKER_ERROR_IO;
    }

    t_stage_info_internal stage1_internal = {
        .data = stage1_data,
        .size = stage1_size,
        .hull = stage1_hull
    };
    t_stage_info_internal guest_internal = {
        .data = guest_data,
        .size = guest_size,
        .hull = guest_hull
    };

    int write_result;

    if (out_fmt.format_type == FORMAT_TYPE_ELF64) {
        t_packer_layout layout;
        t_stage_info stage1_for_layout = {
            .data = stage1_data,
            .size = stage1_size,
            .hull = stage1_hull
        };
        t_stage_info guest_for_layout = {
            .data = guest_data,
            .size = guest_size,
            .hull = guest_hull
        };

        if (layout_calc(&layout, &stage1_for_layout, &guest_for_layout, base_offset, stage2_size) < 0) {
            fprintf(stderr, "Error: Failed to calculate layout\n");
            close(out_fd);
            free(stage2_data);
            format_free(&stage1_exec_info);
            free(stage1_data);
            format_free(&guest_info);
            munmap(guest_data, guest_size);
            return PACKER_ERROR;
        }

        write_result = write_elf_output(out_fd, &layout,
                                        &stage1_internal,
                                        stage2_data, stage2_size,
                                        &guest_internal,
                                        guest_info.entry_point,
                                        alg, key, nonce,
                                        opts->key_interactive);
    } else {
        write_result = write_pe_output(out_fd,
                                       out_fmt.format_type,
                                       &stage1_internal,
                                       stage2_data, stage2_size,
                                       &guest_internal,
                                       guest_info.entry_point,
                                       alg, key, nonce,
                                       opts->key_interactive,
                                       verbose);
    }

    if (write_result < 0) {
        fprintf(stderr, "Error: Failed to write packed executable\n");
        close(out_fd);
        free(stage2_data);
        format_free(&stage1_exec_info);
        free(stage1_data);
        format_free(&guest_info);
        munmap(guest_data, guest_size);
        return PACKER_ERROR_IO;
    }

    close(out_fd);

    if (verbose) {
        printf("\nPacked executable created: %s\n", output_path);
        printf("Format: %s\n", format_name(out_fmt.format_type));
    }

    if (opts->key_interactive) {
        printf("\nInteractive mode - key NOT stored in binary\n");
        printf("Set WOODY_KEY environment variable or provide via stdin\n");
    }
    printf("key_value: ");
    for (size_t i = 0; i < crypto_ops->key_size; i++)
        printf("%02x", key[i]);
    printf("\n");

    free(stage2_data);
    format_free(&stage1_exec_info);
    free(stage1_data);
    format_free(&guest_info);
    munmap(guest_data, guest_size);

    return PACKER_OK;
}

/* Legacy compatibility wrapper */
int packer_run_legacy(const char *input_path, const char *output_path,
                    int verbose, int key_interactive)
{
    t_packer_options opts;
    packer_options_init(&opts);
    opts.input_path = input_path;
    opts.output_path = output_path;
    opts.verbose = verbose;
    opts.key_interactive = key_interactive;

    return packer_run(&opts);
}
