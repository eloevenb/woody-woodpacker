/*
 * PE32/PE64 Format Implementation
 *
 * Implements t_format_ops for PE (Portable Executable) files.
 * Supports PE32 (32-bit) and PE32+ (64-bit) formats.
 */

#include <string.h>
#include <stdlib.h>
#include "../../include/format.h"
#include "../../include/pe.h"

typedef struct {
    t_pe_dos_header dos_header;
    t_pe32_nt_headers nt_headers;
    t_pe_section_header *sections;
    int num_sections;
} t_pe32_context;

static int pe32_detect(const uint8_t *data, size_t size)
{
    if (!data || size < sizeof(t_pe_dos_header))
        return (0);

    t_pe_dos_header *dos = (t_pe_dos_header *)data;
    if (dos->e_magic != PE_DOS_MAGIC)
        return (0);

    if (dos->e_lfanew + sizeof(uint32_t) > size)
        return (0);

    uint32_t *pe_sig = (uint32_t *)(data + dos->e_lfanew);
    if (*pe_sig != PE_SIGNATURE)
        return (0);

    uint16_t *opt_magic = (uint16_t *)(data + dos->e_lfanew +
                                       sizeof(t_pe_nt_headers_common));
    if (*opt_magic != PE_OPT_MAGIC_PE32)
        return (0);

    return (1);
}

static int pe32_parse(const uint8_t *data, size_t size, t_exec_info *info)
{
    if (!data || !info || size < sizeof(t_pe_dos_header))
        return (-1);

    t_pe32_context *ctx = calloc(1, sizeof(t_pe32_context));
    if (!ctx)
        return (-1);

    memcpy(&ctx->dos_header, data, sizeof(t_pe_dos_header));

    if (ctx->dos_header.e_lfanew + sizeof(t_pe32_nt_headers) > size) {
        free(ctx);
        return (-1);
    }

    memcpy(&ctx->nt_headers, data + ctx->dos_header.e_lfanew,
           sizeof(t_pe32_nt_headers));

    if (ctx->nt_headers.OptionalHeader.Magic != PE_OPT_MAGIC_PE32) {
        free(ctx);
        return (-1);
    }

    ctx->num_sections = ctx->nt_headers.FileHeader.NumberOfSections;
    if (ctx->num_sections <= 0 || ctx->num_sections > 96) {
        free(ctx);
        return (-1);
    }

    uint32_t section_table_offset = ctx->dos_header.e_lfanew +
                                    sizeof(t_pe_nt_headers_common) +
                                    ctx->nt_headers.FileHeader.SizeOfOptionalHeader;

    size_t section_table_size = (size_t)ctx->num_sections * sizeof(t_pe_section_header);
    if (section_table_offset + section_table_size > size) {
        free(ctx);
        return (-1);
    }

    ctx->sections = malloc(section_table_size);
    if (!ctx->sections) {
        free(ctx);
        return (-1);
    }
    memcpy(ctx->sections, data + section_table_offset, section_table_size);

    info->format_type = FORMAT_TYPE_PE32;
    info->entry_point = ctx->nt_headers.OptionalHeader.ImageBase +
                        ctx->nt_headers.OptionalHeader.AddressOfEntryPoint;
    info->machine_type = ctx->nt_headers.FileHeader.Machine;
    info->word_size = 32;
    info->endianness = FORMAT_ENDIAN_LITTLE;

    if (ctx->nt_headers.FileHeader.Characteristics & PE_CHAR_DLL) {
        info->exec_type = EXEC_TYPE_SHARED_LIB;
    } else if (ctx->nt_headers.OptionalHeader.DllCharacteristics & PE_DLLCHAR_DYNAMIC_BASE) {
        info->exec_type = EXEC_TYPE_POSITION_INDEP;
    } else {
        info->exec_type = EXEC_TYPE_DYNAMIC;
    }

    info->num_segments = 0;
    uint64_t hull_start = (uint64_t)-1;
    uint64_t hull_end = 0;

    for (int i = 0; i < ctx->num_sections && info->num_segments < FORMAT_MAX_SEGMENTS; i++) {
        t_pe_section_header *sect = &ctx->sections[i];

        if (sect->Characteristics & PE_SCN_MEM_DISCARDABLE)
            continue;

        uint64_t vaddr = ctx->nt_headers.OptionalHeader.ImageBase + sect->VirtualAddress;

        t_format_segment *seg = &info->segments[info->num_segments++];
        seg->vaddr = vaddr;
        seg->paddr = vaddr;
        seg->file_offset = sect->PointerToRawData;
        seg->file_size = sect->SizeOfRawData;
        seg->mem_size = sect->Misc.VirtualSize > sect->SizeOfRawData ?
                        sect->Misc.VirtualSize : sect->SizeOfRawData;
        seg->prot = pe_prot_from_section(sect->Characteristics);
        seg->align = ctx->nt_headers.OptionalHeader.SectionAlignment;

        if (vaddr < hull_start)
            hull_start = vaddr;
        uint64_t seg_end = vaddr + seg->mem_size;
        if (seg_end > hull_end)
            hull_end = seg_end;
    }

    info->hull_start = hull_start;
    info->hull_end = hull_end;

    t_pe_data_directory *import_dd = &ctx->nt_headers.OptionalHeader.DataDirectory[PE_DD_IMPORT];
    info->has_dynamic = (import_dd->VirtualAddress != 0 && import_dd->Size != 0);
    if (info->has_dynamic) {
        info->dynamic_vaddr = ctx->nt_headers.OptionalHeader.ImageBase + import_dd->VirtualAddress;
        info->dynamic_size = import_dd->Size;
        info->dynamic_offset = 0;
    }

    info->has_interpreter = 0;

    info->format_data = ctx;
    info->format_data_size = sizeof(t_pe32_context);

    return (0);
}

static void pe32_free_info(t_exec_info *info)
{
    if (!info || !info->format_data)
        return;

    t_pe32_context *ctx = (t_pe32_context *)info->format_data;
    if (ctx->sections)
        free(ctx->sections);
    free(ctx);
    info->format_data = NULL;
}

static int pe32_calc_hull(const t_exec_info *info, uint64_t *hull_start, uint64_t *hull_end)
{
    if (!info || !hull_start || !hull_end)
        return (-1);

    *hull_start = info->hull_start;
    *hull_end = info->hull_end;
    return (0);
}

static int pe32_count_segments(const t_exec_info *info)
{
    if (!info)
        return (-1);
    return (info->num_segments);
}

static int pe32_get_segment(const t_exec_info *info, int index, t_format_segment *segment)
{
    if (!info || !segment || index < 0 || index >= info->num_segments)
        return (-1);

    memcpy(segment, &info->segments[index], sizeof(t_format_segment));
    return (0);
}

static int pe32_is_relocatable(const t_exec_info *info)
{
    if (!info)
        return (0);

    return (info->exec_type == EXEC_TYPE_POSITION_INDEP);
}

static uint64_t pe32_get_base_address(const t_exec_info *info)
{
    if (!info)
        return (0);

    if (pe32_is_relocatable(info))
        return (0);

    if (info->format_data) {
        t_pe32_context *ctx = (t_pe32_context *)info->format_data;
        return (ctx->nt_headers.OptionalHeader.ImageBase);
    }

    return (info->hull_start);
}

static int pe32_apply_relocations(uint8_t *data, size_t size, uint64_t base_offset)
{
    if (!data || size < sizeof(t_pe_dos_header))
        return (-1);

    t_pe_dos_header *dos = (t_pe_dos_header *)data;
    if (dos->e_magic != PE_DOS_MAGIC)
        return (-1);

    if (dos->e_lfanew + sizeof(t_pe32_nt_headers) > size)
        return (-1);

    t_pe32_nt_headers *nt = (t_pe32_nt_headers *)(data + dos->e_lfanew);
    uint32_t image_base = nt->OptionalHeader.ImageBase;

    t_pe_data_directory *reloc_dd = &nt->OptionalHeader.DataDirectory[PE_DD_BASERELOC];
    if (reloc_dd->VirtualAddress == 0 || reloc_dd->Size == 0)
        return (0);

    uint32_t section_table_offset = dos->e_lfanew +
                                     sizeof(t_pe_nt_headers_common) +
                                     nt->FileHeader.SizeOfOptionalHeader;
    t_pe_section_header *sections = (t_pe_section_header *)(data + section_table_offset);

    uint32_t reloc_offset = 0;
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        if (sections[i].VirtualAddress <= reloc_dd->VirtualAddress &&
            reloc_dd->VirtualAddress < sections[i].VirtualAddress + sections[i].Misc.VirtualSize) {
            reloc_offset = sections[i].PointerToRawData +
                          (reloc_dd->VirtualAddress - sections[i].VirtualAddress);
            break;
        }
    }

    if (reloc_offset == 0 || reloc_offset + reloc_dd->Size > size)
        return (-1);

    int32_t delta = (int32_t)(base_offset - image_base);
    if (delta == 0)
        return (0);

    uint8_t *reloc_data = data + reloc_offset;
    size_t processed = 0;

    while (processed < reloc_dd->Size) {
        t_pe_base_relocation_block *block = (t_pe_base_relocation_block *)(reloc_data + processed);
        if (block->SizeOfBlock == 0)
            break;

        uint32_t num_entries = (block->SizeOfBlock - sizeof(t_pe_base_relocation_block)) / sizeof(uint16_t);
        uint16_t *entries = (uint16_t *)(block + 1);

        for (uint32_t i = 0; i < num_entries; i++) {
            uint16_t entry = entries[i];
            uint16_t type = (entry >> 12) & 0xF;
            uint16_t offset = entry & 0xFFF;

            if (type == PE_REL_BASED_HIGHLOW) {
                uint32_t *target = (uint32_t *)(data + reloc_offset +
                                               (block->VirtualAddress - reloc_dd->VirtualAddress) +
                                               offset);
                if ((uint8_t *)target >= data && (uint8_t *)target < data + size - sizeof(uint32_t)) {
                    *target += (uint32_t)delta;
                }
            }
        }

        processed += block->SizeOfBlock;
    }

    return (0);
}

static int pe32_build_header(uint8_t *buf, size_t buf_size,
                              uint64_t entry_point,
                              uint64_t phdr_offset,
                              int num_phdrs)
{
    (void)phdr_offset;
    (void)num_phdrs;

    if (!buf || buf_size < sizeof(t_pe_dos_header) + sizeof(t_pe32_nt_headers))
        return (-1);

    uint8_t *ptr = buf;

    t_pe_dos_header *dos = (t_pe_dos_header *)ptr;
    memset(dos, 0, sizeof(t_pe_dos_header));
    dos->e_magic = PE_DOS_MAGIC;
    dos->e_lfanew = sizeof(t_pe_dos_header);
    ptr += sizeof(t_pe_dos_header);

    uint32_t *pe_sig = (uint32_t *)ptr;
    *pe_sig = PE_SIGNATURE;
    ptr += sizeof(uint32_t);

    t_pe_coff_header *coff = (t_pe_coff_header *)ptr;
    memset(coff, 0, sizeof(t_pe_coff_header));
    coff->Machine = PE_MACHINE_I386;
    coff->NumberOfSections = num_phdrs;
    coff->SizeOfOptionalHeader = sizeof(t_pe32_optional_header);
    coff->Characteristics = PE_CHAR_EXECUTABLE_IMAGE | PE_CHAR_32BIT_MACHINE;
    ptr += sizeof(t_pe_coff_header);

    t_pe32_optional_header *opt = (t_pe32_optional_header *)ptr;
    memset(opt, 0, sizeof(t_pe32_optional_header));
    opt->Magic = PE_OPT_MAGIC_PE32;
    opt->AddressOfEntryPoint = (uint32_t)(entry_point & 0xFFFFFFFF);
    opt->ImageBase = 0x400000;
    opt->SectionAlignment = 0x1000;
    opt->FileAlignment = 0x200;
    opt->MajorSubsystemVersion = 6;
    opt->MinorSubsystemVersion = 0;
    opt->SizeOfImage = 0x10000;
    opt->SizeOfHeaders = 0x400;
    opt->Subsystem = PE_SUBSYSTEM_WINDOWS_CUI;
    opt->DllCharacteristics = PE_DLLCHAR_DYNAMIC_BASE | PE_DLLCHAR_NX_COMPAT;
    opt->NumberOfRvaAndSizes = PE_DD_NUMBER;

    return (sizeof(t_pe_dos_header) + sizeof(t_pe32_nt_headers));
}

static int pe32_build_load_phdr(uint8_t *buf, size_t buf_size,
                                 uint64_t file_offset,
                                 uint64_t vaddr,
                                 uint64_t file_size,
                                 uint64_t mem_size,
                                 uint32_t prot)
{
    if (!buf || buf_size < sizeof(t_pe_section_header))
        return (-1);

    t_pe_section_header *sect = (t_pe_section_header *)buf;
    memset(sect, 0, sizeof(t_pe_section_header));

    const char *prefix = ".woody";
    int name_len = strlen(prefix);
    memcpy(sect->Name, prefix, name_len);

    sect->Misc.VirtualSize = (uint32_t)mem_size;
    sect->VirtualAddress = (uint32_t)(vaddr & 0xFFFFFFFF);
    sect->SizeOfRawData = (uint32_t)file_size;
    sect->PointerToRawData = (uint32_t)file_offset;

    sect->Characteristics = PE_SCN_CNT_INITIALIZED_DATA;
    if (prot & PROT_READ)
        sect->Characteristics |= PE_SCN_MEM_READ;
    if (prot & PROT_WRITE)
        sect->Characteristics |= PE_SCN_MEM_WRITE;
    if (prot & PROT_EXEC)
        sect->Characteristics |= PE_SCN_MEM_EXECUTE;

    return (sizeof(t_pe_section_header));
}

static int pe32_build_phdr_phdr(uint8_t *buf, size_t buf_size,
                                uint64_t phdr_offset,
                                size_t phdr_struct_size,
                                int num_phdrs,
                                uint64_t base_addr)
{
    (void)buf;
    (void)buf_size;
    (void)phdr_offset;
    (void)phdr_struct_size;
    (void)num_phdrs;
    (void)base_addr;

    return (0);
}

static int pe32_build_stack_phdr(uint8_t *buf, size_t buf_size)
{
    (void)buf;
    (void)buf_size;

    return (0);
}

const t_format_ops g_pe32_format_ops = {
    .type = FORMAT_TYPE_PE32,
    .name = "PE32",
    .magic = (const uint8_t *)"MZ",
    .magic_size = 2,

    .detect = pe32_detect,
    .parse = pe32_parse,
    .free_info = pe32_free_info,

    .calc_hull = pe32_calc_hull,
    .count_segments = pe32_count_segments,
    .get_segment = pe32_get_segment,

    .is_relocatable = pe32_is_relocatable,
    .get_base_address = pe32_get_base_address,
    .apply_relocations = pe32_apply_relocations,

    .build_header = pe32_build_header,
    .header_size = sizeof(t_pe_dos_header) + sizeof(t_pe32_nt_headers),
    .build_load_phdr = pe32_build_load_phdr,
    .phdr_size = sizeof(t_pe_section_header),
    .build_phdr_phdr = pe32_build_phdr_phdr,
    .build_stack_phdr = pe32_build_stack_phdr,
};

typedef struct {
    t_pe_dos_header dos_header;
    t_pe64_nt_headers nt_headers;
    t_pe_section_header *sections;
    int num_sections;
} t_pe64_context;

static int pe64_detect(const uint8_t *data, size_t size)
{
    if (!data || size < sizeof(t_pe_dos_header))
        return (0);

    t_pe_dos_header *dos = (t_pe_dos_header *)data;
    if (dos->e_magic != PE_DOS_MAGIC)
        return (0);

    if (dos->e_lfanew + sizeof(uint32_t) > size)
        return (0);

    uint32_t *pe_sig = (uint32_t *)(data + dos->e_lfanew);
    if (*pe_sig != PE_SIGNATURE)
        return (0);

    uint16_t *opt_magic = (uint16_t *)(data + dos->e_lfanew +
                                       sizeof(t_pe_nt_headers_common));
    if (*opt_magic != PE_OPT_MAGIC_PE32_PLUS)
        return (0);

    return (1);
}

static int pe64_parse(const uint8_t *data, size_t size, t_exec_info *info)
{
    if (!data || !info || size < sizeof(t_pe_dos_header))
        return (-1);

    t_pe64_context *ctx = calloc(1, sizeof(t_pe64_context));
    if (!ctx)
        return (-1);

    memcpy(&ctx->dos_header, data, sizeof(t_pe_dos_header));

    if (ctx->dos_header.e_lfanew + sizeof(t_pe64_nt_headers) > size) {
        free(ctx);
        return (-1);
    }

    memcpy(&ctx->nt_headers, data + ctx->dos_header.e_lfanew,
           sizeof(t_pe64_nt_headers));

    if (ctx->nt_headers.OptionalHeader.Magic != PE_OPT_MAGIC_PE32_PLUS) {
        free(ctx);
        return (-1);
    }

    ctx->num_sections = ctx->nt_headers.FileHeader.NumberOfSections;
    if (ctx->num_sections <= 0 || ctx->num_sections > 96) {
        free(ctx);
        return (-1);
    }

    uint32_t section_table_offset = ctx->dos_header.e_lfanew +
                                    sizeof(t_pe_nt_headers_common) +
                                    ctx->nt_headers.FileHeader.SizeOfOptionalHeader;

    size_t section_table_size = (size_t)ctx->num_sections * sizeof(t_pe_section_header);
    if (section_table_offset + section_table_size > size) {
        free(ctx);
        return (-1);
    }

    ctx->sections = malloc(section_table_size);
    if (!ctx->sections) {
        free(ctx);
        return (-1);
    }
    memcpy(ctx->sections, data + section_table_offset, section_table_size);

    info->format_type = FORMAT_TYPE_PE64;
    info->entry_point = ctx->nt_headers.OptionalHeader.ImageBase +
                        ctx->nt_headers.OptionalHeader.AddressOfEntryPoint;
    info->machine_type = ctx->nt_headers.FileHeader.Machine;
    info->word_size = 64;
    info->endianness = FORMAT_ENDIAN_LITTLE;

    if (ctx->nt_headers.FileHeader.Characteristics & PE_CHAR_DLL) {
        info->exec_type = EXEC_TYPE_SHARED_LIB;
    } else if (ctx->nt_headers.OptionalHeader.DllCharacteristics & PE_DLLCHAR_DYNAMIC_BASE) {
        info->exec_type = EXEC_TYPE_POSITION_INDEP;
    } else {
        info->exec_type = EXEC_TYPE_DYNAMIC;
    }

    info->num_segments = 0;
    uint64_t hull_start = (uint64_t)-1;
    uint64_t hull_end = 0;

    for (int i = 0; i < ctx->num_sections && info->num_segments < FORMAT_MAX_SEGMENTS; i++) {
        t_pe_section_header *sect = &ctx->sections[i];

        if (sect->Characteristics & PE_SCN_MEM_DISCARDABLE)
            continue;

        uint64_t vaddr = ctx->nt_headers.OptionalHeader.ImageBase + sect->VirtualAddress;

        t_format_segment *seg = &info->segments[info->num_segments++];
        seg->vaddr = vaddr;
        seg->paddr = vaddr;
        seg->file_offset = sect->PointerToRawData;
        seg->file_size = sect->SizeOfRawData;
        seg->mem_size = sect->Misc.VirtualSize > sect->SizeOfRawData ?
                        sect->Misc.VirtualSize : sect->SizeOfRawData;
        seg->prot = pe_prot_from_section(sect->Characteristics);
        seg->align = ctx->nt_headers.OptionalHeader.SectionAlignment;

        if (vaddr < hull_start)
            hull_start = vaddr;
        uint64_t seg_end = vaddr + seg->mem_size;
        if (seg_end > hull_end)
            hull_end = seg_end;
    }

    info->hull_start = hull_start;
    info->hull_end = hull_end;

    t_pe_data_directory *import_dd = &ctx->nt_headers.OptionalHeader.DataDirectory[PE_DD_IMPORT];
    info->has_dynamic = (import_dd->VirtualAddress != 0 && import_dd->Size != 0);
    if (info->has_dynamic) {
        info->dynamic_vaddr = ctx->nt_headers.OptionalHeader.ImageBase + import_dd->VirtualAddress;
        info->dynamic_size = import_dd->Size;
        info->dynamic_offset = 0;
    }

    info->has_interpreter = 0;

    info->format_data = ctx;
    info->format_data_size = sizeof(t_pe64_context);

    return (0);
}

static void pe64_free_info(t_exec_info *info)
{
    if (!info || !info->format_data)
        return;

    t_pe64_context *ctx = (t_pe64_context *)info->format_data;
    if (ctx->sections)
        free(ctx->sections);
    free(ctx);
    info->format_data = NULL;
}

static int pe64_calc_hull(const t_exec_info *info, uint64_t *hull_start, uint64_t *hull_end)
{
    if (!info || !hull_start || !hull_end)
        return (-1);

    *hull_start = info->hull_start;
    *hull_end = info->hull_end;
    return (0);
}

static int pe64_count_segments(const t_exec_info *info)
{
    if (!info)
        return (-1);
    return (info->num_segments);
}

static int pe64_get_segment(const t_exec_info *info, int index, t_format_segment *segment)
{
    if (!info || !segment || index < 0 || index >= info->num_segments)
        return (-1);

    memcpy(segment, &info->segments[index], sizeof(t_format_segment));
    return (0);
}

static int pe64_is_relocatable(const t_exec_info *info)
{
    if (!info)
        return (0);

    return (info->exec_type == EXEC_TYPE_POSITION_INDEP);
}

static uint64_t pe64_get_base_address(const t_exec_info *info)
{
    if (!info)
        return (0);

    if (pe64_is_relocatable(info))
        return (0);

    if (info->format_data) {
        t_pe64_context *ctx = (t_pe64_context *)info->format_data;
        return (ctx->nt_headers.OptionalHeader.ImageBase);
    }

    return (info->hull_start);
}

static int pe64_apply_relocations(uint8_t *data, size_t size, uint64_t base_offset)
{
    if (!data || size < sizeof(t_pe_dos_header))
        return (-1);

    t_pe_dos_header *dos = (t_pe_dos_header *)data;
    if (dos->e_magic != PE_DOS_MAGIC)
        return (-1);

    if (dos->e_lfanew + sizeof(t_pe64_nt_headers) > size)
        return (-1);

    t_pe64_nt_headers *nt = (t_pe64_nt_headers *)(data + dos->e_lfanew);
    uint64_t image_base = nt->OptionalHeader.ImageBase;

    t_pe_data_directory *reloc_dd = &nt->OptionalHeader.DataDirectory[PE_DD_BASERELOC];
    if (reloc_dd->VirtualAddress == 0 || reloc_dd->Size == 0)
        return (0);

    uint32_t section_table_offset = dos->e_lfanew +
                                     sizeof(t_pe_nt_headers_common) +
                                     nt->FileHeader.SizeOfOptionalHeader;
    t_pe_section_header *sections = (t_pe_section_header *)(data + section_table_offset);

    uint32_t reloc_offset = 0;
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        if (sections[i].VirtualAddress <= reloc_dd->VirtualAddress &&
            reloc_dd->VirtualAddress < sections[i].VirtualAddress + sections[i].Misc.VirtualSize) {
            reloc_offset = sections[i].PointerToRawData +
                          (reloc_dd->VirtualAddress - sections[i].VirtualAddress);
            break;
        }
    }

    if (reloc_offset == 0 || reloc_offset + reloc_dd->Size > size)
        return (-1);

    int64_t delta = (int64_t)(base_offset - image_base);
    if (delta == 0)
        return (0);

    uint8_t *reloc_data = data + reloc_offset;
    size_t processed = 0;

    while (processed < reloc_dd->Size) {
        t_pe_base_relocation_block *block = (t_pe_base_relocation_block *)(reloc_data + processed);
        if (block->SizeOfBlock == 0)
            break;

        uint32_t num_entries = (block->SizeOfBlock - sizeof(t_pe_base_relocation_block)) / sizeof(uint16_t);
        uint16_t *entries = (uint16_t *)(block + 1);

        for (uint32_t i = 0; i < num_entries; i++) {
            uint16_t entry = entries[i];
            uint16_t type = (entry >> 12) & 0xF;
            uint16_t offset = entry & 0xFFF;

            if (type == PE_REL_BASED_HIGHLOW) {
                uint32_t *target = (uint32_t *)(data + reloc_offset +
                                               (block->VirtualAddress - reloc_dd->VirtualAddress) +
                                               offset);
                if ((uint8_t *)target >= data && (uint8_t *)target < data + size - sizeof(uint32_t)) {
                    *target += (uint32_t)delta;
                }
            } else if (type == PE_REL_BASED_DIR64) {
                uint64_t *target = (uint64_t *)(data + reloc_offset +
                                               (block->VirtualAddress - reloc_dd->VirtualAddress) +
                                               offset);
                if ((uint8_t *)target >= data && (uint8_t *)target < data + size - sizeof(uint64_t)) {
                    *target += (uint64_t)delta;
                }
            }
        }

        processed += block->SizeOfBlock;
    }

    return (0);
}

static int pe64_build_header(uint8_t *buf, size_t buf_size,
                              uint64_t entry_point,
                              uint64_t phdr_offset,
                              int num_phdrs)
{
    (void)phdr_offset;
    (void)num_phdrs;

    if (!buf || buf_size < sizeof(t_pe_dos_header) + sizeof(t_pe64_nt_headers))
        return (-1);

    uint8_t *ptr = buf;

    t_pe_dos_header *dos = (t_pe_dos_header *)ptr;
    memset(dos, 0, sizeof(t_pe_dos_header));
    dos->e_magic = PE_DOS_MAGIC;
    dos->e_lfanew = sizeof(t_pe_dos_header);
    ptr += sizeof(t_pe_dos_header);

    uint32_t *pe_sig = (uint32_t *)ptr;
    *pe_sig = PE_SIGNATURE;
    ptr += sizeof(uint32_t);

    t_pe_coff_header *coff = (t_pe_coff_header *)ptr;
    memset(coff, 0, sizeof(t_pe_coff_header));
    coff->Machine = PE_MACHINE_AMD64;
    coff->NumberOfSections = num_phdrs;
    coff->SizeOfOptionalHeader = sizeof(t_pe64_optional_header);
    coff->Characteristics = PE_CHAR_EXECUTABLE_IMAGE | PE_CHAR_LARGE_ADDRESS_AWARE;
    ptr += sizeof(t_pe_coff_header);

    t_pe64_optional_header *opt = (t_pe64_optional_header *)ptr;
    memset(opt, 0, sizeof(t_pe64_optional_header));
    opt->Magic = PE_OPT_MAGIC_PE32_PLUS;
    opt->AddressOfEntryPoint = (uint32_t)(entry_point & 0xFFFFFFFF);
    opt->ImageBase = 0x140000000;
    opt->SectionAlignment = 0x1000;
    opt->FileAlignment = 0x200;
    opt->MajorSubsystemVersion = 6;
    opt->MinorSubsystemVersion = 0;
    opt->SizeOfImage = 0x10000;
    opt->SizeOfHeaders = 0x400;
    opt->Subsystem = PE_SUBSYSTEM_WINDOWS_CUI;
    opt->DllCharacteristics = PE_DLLCHAR_DYNAMIC_BASE | PE_DLLCHAR_NX_COMPAT | PE_DLLCHAR_HIGH_ENTROPY_VA;
    opt->NumberOfRvaAndSizes = PE_DD_NUMBER;

    return (sizeof(t_pe_dos_header) + sizeof(t_pe64_nt_headers));
}

static int pe64_build_load_phdr(uint8_t *buf, size_t buf_size,
                                 uint64_t file_offset,
                                 uint64_t vaddr,
                                 uint64_t file_size,
                                 uint64_t mem_size,
                                 uint32_t prot)
{
    if (!buf || buf_size < sizeof(t_pe_section_header))
        return (-1);

    t_pe_section_header *sect = (t_pe_section_header *)buf;
    memset(sect, 0, sizeof(t_pe_section_header));

    const char *prefix = ".woody";
    int name_len = strlen(prefix);
    memcpy(sect->Name, prefix, name_len);

    sect->Misc.VirtualSize = (uint32_t)mem_size;
    sect->VirtualAddress = (uint32_t)(vaddr & 0xFFFFFFFF);
    sect->SizeOfRawData = (uint32_t)file_size;
    sect->PointerToRawData = (uint32_t)file_offset;

    sect->Characteristics = PE_SCN_CNT_INITIALIZED_DATA;
    if (prot & PROT_READ)
        sect->Characteristics |= PE_SCN_MEM_READ;
    if (prot & PROT_WRITE)
        sect->Characteristics |= PE_SCN_MEM_WRITE;
    if (prot & PROT_EXEC)
        sect->Characteristics |= PE_SCN_MEM_EXECUTE;

    return (sizeof(t_pe_section_header));
}

static int pe64_build_phdr_phdr(uint8_t *buf, size_t buf_size,
                                uint64_t phdr_offset,
                                size_t phdr_struct_size,
                                int num_phdrs,
                                uint64_t base_addr)
{
    (void)buf;
    (void)buf_size;
    (void)phdr_offset;
    (void)phdr_struct_size;
    (void)num_phdrs;
    (void)base_addr;

    return (0);
}

static int pe64_build_stack_phdr(uint8_t *buf, size_t buf_size)
{
    (void)buf;
    (void)buf_size;

    return (0);
}

const t_format_ops g_pe64_format_ops = {
    .type = FORMAT_TYPE_PE64,
    .name = "PE64",
    .magic = (const uint8_t *)"MZ",
    .magic_size = 2,

    .detect = pe64_detect,
    .parse = pe64_parse,
    .free_info = pe64_free_info,

    .calc_hull = pe64_calc_hull,
    .count_segments = pe64_count_segments,
    .get_segment = pe64_get_segment,

    .is_relocatable = pe64_is_relocatable,
    .get_base_address = pe64_get_base_address,
    .apply_relocations = pe64_apply_relocations,

    .build_header = pe64_build_header,
    .header_size = sizeof(t_pe_dos_header) + sizeof(t_pe64_nt_headers),
    .build_load_phdr = pe64_build_load_phdr,
    .phdr_size = sizeof(t_pe_section_header),
    .build_phdr_phdr = pe64_build_phdr_phdr,
    .build_stack_phdr = pe64_build_stack_phdr,
};
