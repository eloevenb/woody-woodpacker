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

#include "packer.h"
#include "format.h"
#include "packer_internal.h"
#include "chacha20.h"
#include "syscall.h"
#include "libft_freestanding.h"

typedef struct {
    t_format_type format_type;
    const char *stage1_name;
    const char *stage2_name;
} t_output_format;

/*
 * packer_result_string() and packer_options_init() are now in lib/packer_utils.c
 * for reusability across the codebase.
 */

const char *packer_get_supported_formats(void)
{
    extern const char *format_get_supported_names(void);
    return format_get_supported_names();
}

/*
 * mmap_file_ro() is now in lib/file_libc.c with max_size parameter support.
 * file_pos_get() is now in src/packer/file_pos.c
 */

/* Check file access using syscall (faccessat) */
static int ft_access(const char *path, int mode)
{
    return (int)sys_faccessat(AT_FDCWD, path, mode);
}

t_packer_result packer_check(const char *path, char *info, size_t info_size)
{
    if (ft_access(path, R_OK) < 0) {
        if (info && info_size > 0)
            snprintf(info, info_size, "Cannot read file: %s", strerror(errno));
        return PACKER_ERROR_IO;
    }

    size_t size;
    uint8_t *data = mmap_file_ro(path, &size, PACKER_MAX_INPUT_SIZE);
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
    ft_memset(out, 0, sizeof(t_output_format));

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
    uint8_t *guest_data = mmap_file_ro(opts->input_path, &guest_size, PACKER_MAX_INPUT_SIZE);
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

    uint8_t key[CHACHA20_KEY_SIZE];
    uint8_t nonce[CHACHA20_NONCE_SIZE];

    if (chacha20_random_key(key) < 0) {
        fprintf(stderr, "Error: Failed to generate encryption key\n");
        free(stage2_data);
        format_free(&stage1_exec_info);
        free(stage1_data);
        format_free(&guest_info);
        munmap(guest_data, guest_size);
        return PACKER_ERROR_CRYPTO;
    }

    if (chacha20_random_nonce(nonce) < 0) {
        fprintf(stderr, "Error: Failed to generate nonce\n");
        free(stage2_data);
        format_free(&stage1_exec_info);
        free(stage1_data);
        format_free(&guest_info);
        munmap(guest_data, guest_size);
        return PACKER_ERROR_CRYPTO;
    }

    if (verbose)
        printf("Encryption: chacha20\n");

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

    t_stage_info stage1_internal = {
        .data = stage1_data,
        .size = stage1_size,
        .hull = stage1_hull
    };
    t_stage_info guest_internal = {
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
                                        key, nonce,
                                        opts);
    } else {
        write_result = write_pe_output(out_fd,
                                       out_fmt.format_type,
                                       &stage1_internal,
                                       stage2_data, stage2_size,
                                       &guest_internal,
                                       guest_info.entry_point,
                                       key, nonce,
                                       opts);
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
    for (size_t i = 0; i < CHACHA20_KEY_SIZE; i++)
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
