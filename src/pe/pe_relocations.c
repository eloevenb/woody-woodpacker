/*
 * PE Relocation Handler Module
 *
 * Handles PE-specific relocation types for Windows executables.
 * PE files use a different relocation format than ELF, with relocation blocks
 * grouped by page (4KB) boundaries.
 *
 * PE Base Relocation Types:
 *   0: ABSOLUTE - Padding, no relocation needed
 *   1: HIGH - High 16 bits of 32-bit address
 *   2: LOW - Low 16 bits of 32-bit address
 *   3: HIGHLOW - Full 32-bit address (most common)
 *   4: HIGHADJ - Adjusted high 16 bits
 *   5: MIPS_JMPADDR - MIPS 26-bit jump address
 *   9: MIPS_JMPADDR16 - MIPS 16-bit jump address
 *   10: DIR64 - Full 64-bit address (PE32+)
 *   11: HIGH3ADJ - High 16 bits of 48-bit address (ARM)
 */

#include <string.h>
#include "../../include/pe.h"


/* Apply a single relocation entry.
 * Returns 0 on success, 1 if paired entry needed, -1 on error.
 */
static int apply_single_relocation(uint8_t *base, uint16_t entry,
                                    int64_t delta, int is_pe32plus)
{
    uint16_t type = (entry >> 12) & 0xF;
    uint16_t offset = entry & 0xFFF;
    uint8_t *target = base + offset;

    switch (type) {
        case PE_REL_ABSOLUTE:
            return 0;

        case PE_REL_HIGHLOW:
            if (is_pe32plus) {
                uint32_t *addr = (uint32_t *)target;
                *addr += (uint32_t)delta;
            } else {
                uint32_t *addr = (uint32_t *)target;
                *addr += (uint32_t)delta;
            }
            return 0;

        case PE_REL_DIR64:
            if (!is_pe32plus)
                return -1;
            uint64_t *addr64 = (uint64_t *)target;
            *addr64 += (uint64_t)delta;
            return 0;

        case PE_REL_HIGH:
            {
                uint16_t *addr = (uint16_t *)target;
                uint32_t full_addr = (*addr << 16) | (uint16_t)(delta & 0xFFFF);
                full_addr += (uint32_t)delta;
                *addr = (uint16_t)(full_addr >> 16);
            }
            return 0;

        case PE_REL_LOW:
            {
                uint16_t *addr = (uint16_t *)target;
                uint32_t full_addr = (uint32_t)*addr + (uint32_t)(delta & 0xFFFF);
                *addr = (uint16_t)(full_addr & 0xFFFF);
            }
            return 0;

        case PE_REL_HIGHADJ:
            /* HIGHADJ uses paired entries: HIGHADJ offset + low 16 bits */
            return 1;

        case PE_REL_MIPS_JMPADDR:
        case PE_REL_MIPS_JMPADDR16:
        case PE_REL_SECTION:
        case PE_REL_REL32:
        case PE_REL_HIGH3ADJ:
            return 0;

        default:
            return -1;
    }
}

/* Apply all base relocations to a PE image at a new base address.
 * Returns 0 on success, -1 on failure.
 */
int pe_apply_relocations(uint8_t *image_data, size_t image_size, uint64_t new_base)
{
    if (!image_data || image_size < sizeof(t_pe_dos_header))
        return -1;

    t_pe_dos_header *dos = (t_pe_dos_header *)image_data;
    if (dos->e_magic != PE_DOS_MAGIC)
        return -1;

    if (dos->e_lfanew + sizeof(t_pe_nt_headers_common) > image_size)
        return -1;

    t_pe_nt_headers_common *nt_common = (t_pe_nt_headers_common *)(image_data + dos->e_lfanew);
    if (nt_common->Signature != PE_SIGNATURE)
        return -1;

    uint64_t old_base;
    uint8_t *opt_header = (uint8_t *)(nt_common + 1);
    uint16_t *magic = (uint16_t *)opt_header;
    int is_pe32plus = (*magic == PE_OPT_MAGIC_PE32_PLUS);

    if (is_pe32plus) {
        t_pe64_optional_header *opt64 = (t_pe64_optional_header *)opt_header;
        old_base = opt64->ImageBase;
    } else {
        t_pe32_optional_header *opt32 = (t_pe32_optional_header *)opt_header;
        old_base = opt32->ImageBase;
    }

    t_pe_data_directory *data_dir;
    if (is_pe32plus)
        data_dir = ((t_pe64_optional_header *)opt_header)->DataDirectory;
    else
        data_dir = ((t_pe32_optional_header *)opt_header)->DataDirectory;

    uint32_t reloc_rva = data_dir[PE_DD_BASERELOC].VirtualAddress;
    uint32_t reloc_size = data_dir[PE_DD_BASERELOC].Size;

    if (reloc_rva == 0 || reloc_size == 0)
        return 0;

    if (reloc_rva + reloc_size > image_size)
        return -1;

    int64_t delta = (int64_t)new_base - (int64_t)old_base;
    if (delta == 0)
        return 0;

    uint8_t *reloc_data = image_data + reloc_rva;
    size_t processed = 0;
    int had_errors = 0;

    while (processed < reloc_size) {
        t_pe_base_relocation_block *block = (t_pe_base_relocation_block *)(reloc_data + processed);

        if (block->SizeOfBlock == 0)
            break;

        if (block->SizeOfBlock < sizeof(t_pe_base_relocation_block) ||
            processed + block->SizeOfBlock > reloc_size) {
            return -1;
        }

        uint32_t num_entries = (block->SizeOfBlock - sizeof(t_pe_base_relocation_block)) / sizeof(uint16_t);
        uint16_t *entries = (uint16_t *)(block + 1);
        uint8_t *page_base = image_data + block->VirtualAddress;

        if (block->VirtualAddress >= image_size) {
            processed += block->SizeOfBlock;
            continue;
        }

        for (uint32_t i = 0; i < num_entries; i++) {
            uint16_t entry = entries[i];
            uint16_t type = (entry >> 12) & 0xF;
            uint16_t offset = entry & 0xFFF;

            if (block->VirtualAddress + offset + 8 > image_size) {
                had_errors++;
                continue;
            }

            if (type == PE_REL_HIGHADJ) {
                if (i + 1 >= num_entries) {
                    had_errors++;
                    continue;
                }

                uint16_t low_entry = entries[i + 1];
                uint32_t addr32 = (uint32_t)(*(uint16_t *)(page_base + offset) << 16) |
                                 low_entry;
                addr32 += (uint32_t)delta;

                *(uint16_t *)(page_base + offset) = (uint16_t)((addr32 + 0x8000) >> 16);
                i++;
            } else {
                int result = apply_single_relocation(page_base, entry, delta, is_pe32plus);
                if (result < 0)
                    had_errors++;
            }
        }

        processed += block->SizeOfBlock;
    }

    return (had_errors > 0) ? -1 : 0;
}

/* Update the ImageBase field in PE optional header.
 * Returns 0 on success, -1 on failure.
 */
int pe_update_image_base(uint8_t *image_data, size_t image_size, uint64_t new_base)
{
    if (!image_data || image_size < sizeof(t_pe_dos_header))
        return -1;

    t_pe_dos_header *dos = (t_pe_dos_header *)image_data;
    if (dos->e_magic != PE_DOS_MAGIC)
        return -1;

    if (dos->e_lfanew + sizeof(t_pe_nt_headers_common) > image_size)
        return -1;

    t_pe_nt_headers_common *nt = (t_pe_nt_headers_common *)(image_data + dos->e_lfanew);
    if (nt->Signature != PE_SIGNATURE)
        return -1;

    uint8_t *opt_header = (uint8_t *)(nt + 1);
    uint16_t *magic = (uint16_t *)opt_header;

    if (*magic == PE_OPT_MAGIC_PE32_PLUS) {
        t_pe64_optional_header *opt64 = (t_pe64_optional_header *)opt_header;
        opt64->ImageBase = new_base;
    } else if (*magic == PE_OPT_MAGIC_PE32) {
        t_pe32_optional_header *opt32 = (t_pe32_optional_header *)opt_header;
        opt32->ImageBase = (uint32_t)new_base;
    } else {
        return -1;
    }

    return 0;
}

/* Get the export directory from a loaded PE image.
 * Returns 0 on success, -1 on failure.
 */
int pe_get_export_directory(void *image_base, t_pe_data_directory *exports_out)
{
    if (!image_base || !exports_out)
        return -1;

    uint8_t *base = (uint8_t *)image_base;

    t_pe_dos_header *dos = (t_pe_dos_header *)base;
    if (dos->e_magic != PE_DOS_MAGIC)
        return -1;

    t_pe_nt_headers_common *nt = (t_pe_nt_headers_common *)(base + dos->e_lfanew);
    if (nt->Signature != PE_SIGNATURE)
        return -1;

    uint8_t *opt_header = (uint8_t *)(nt + 1);
    uint16_t *magic = (uint16_t *)opt_header;

    t_pe_data_directory *data_dir;
    int num_data_dirs;

    if (*magic == PE_OPT_MAGIC_PE32_PLUS) {
        t_pe64_optional_header *opt64 = (t_pe64_optional_header *)opt_header;
        data_dir = opt64->DataDirectory;
        num_data_dirs = opt64->NumberOfRvaAndSizes;
    } else if (*magic == PE_OPT_MAGIC_PE32) {
        t_pe32_optional_header *opt32 = (t_pe32_optional_header *)opt_header;
        data_dir = opt32->DataDirectory;
        num_data_dirs = opt32->NumberOfRvaAndSizes;
    } else {
        return -1;
    }

    if (num_data_dirs <= PE_DD_EXPORT)
        return -1;

    *exports_out = data_dir[PE_DD_EXPORT];
    return 0;
}

/* Check if PE has import table.
 * Returns 1 if has imports, 0 if not, -1 on error.
 */
int pe_has_imports(const uint8_t *image_data, size_t image_size)
{
    if (!image_data || image_size < sizeof(t_pe_dos_header))
        return -1;

    const t_pe_dos_header *dos = (const t_pe_dos_header *)image_data;
    if (dos->e_magic != PE_DOS_MAGIC)
        return -1;

    if (dos->e_lfanew + sizeof(t_pe_nt_headers_common) > image_size)
        return -1;

    const t_pe_nt_headers_common *nt = (const t_pe_nt_headers_common *)(image_data + dos->e_lfanew);
    if (nt->Signature != PE_SIGNATURE)
        return -1;

    const uint8_t *opt_header = (const uint8_t *)(nt + 1);
    const uint16_t *magic = (const uint16_t *)opt_header;

    const t_pe_data_directory *data_dir;
    int num_data_dirs;

    if (*magic == PE_OPT_MAGIC_PE32_PLUS) {
        const t_pe64_optional_header *opt64 = (const t_pe64_optional_header *)opt_header;
        data_dir = opt64->DataDirectory;
        num_data_dirs = opt64->NumberOfRvaAndSizes;
    } else {
        const t_pe32_optional_header *opt32 = (const t_pe32_optional_header *)opt_header;
        data_dir = opt32->DataDirectory;
        num_data_dirs = opt32->NumberOfRvaAndSizes;
    }

    if (num_data_dirs <= PE_DD_IMPORT)
        return 0;

    return (data_dir[PE_DD_IMPORT].VirtualAddress != 0 &&
            data_dir[PE_DD_IMPORT].Size != 0) ? 1 : 0;
}

/* Get section that contains a given RVA.
 * Returns pointer to section header, or NULL if not found.
 */
t_pe_section_header *pe_get_section_for_rva(uint8_t *image_data, size_t image_size,
                                              uint32_t rva)
{
    if (!image_data || image_size < sizeof(t_pe_dos_header))
        return NULL;

    t_pe_dos_header *dos = (t_pe_dos_header *)image_data;
    if (dos->e_magic != PE_DOS_MAGIC)
        return NULL;

    if (dos->e_lfanew + sizeof(t_pe_nt_headers_common) > image_size)
        return NULL;

    t_pe_nt_headers_common *nt = (t_pe_nt_headers_common *)(image_data + dos->e_lfanew);
    if (nt->Signature != PE_SIGNATURE)
        return NULL;

    uint32_t section_table_offset = dos->e_lfanew +
                                     sizeof(t_pe_nt_headers_common) +
                                     nt->FileHeader.SizeOfOptionalHeader;

    if (section_table_offset + nt->FileHeader.NumberOfSections * sizeof(t_pe_section_header) > image_size)
        return NULL;

    t_pe_section_header *sections = (t_pe_section_header *)(image_data + section_table_offset);

    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        uint32_t section_start = sections[i].VirtualAddress;
        uint32_t section_end = section_start + sections[i].Misc.VirtualSize;

        if (rva >= section_start && rva < section_end)
            return &sections[i];
    }

    return NULL;
}

/* Convert RVA to file offset. Returns offset, or 0 on error. */
uint32_t pe_rva_to_offset(uint8_t *image_data, size_t image_size, uint32_t rva)
{
    t_pe_section_header *section = pe_get_section_for_rva(image_data, image_size, rva);
    if (!section)
        return 0;

    return section->PointerToRawData + (rva - section->VirtualAddress);
}

/* Convert file offset to RVA. Returns RVA, or 0 on error. */
uint32_t pe_offset_to_rva(uint8_t *image_data, size_t image_size, uint32_t offset)
{
    if (!image_data || image_size < sizeof(t_pe_dos_header))
        return 0;

    t_pe_dos_header *dos = (t_pe_dos_header *)image_data;
    if (dos->e_magic != PE_DOS_MAGIC)
        return 0;

    if (dos->e_lfanew + sizeof(t_pe_nt_headers_common) > image_size)
        return 0;

    t_pe_nt_headers_common *nt = (t_pe_nt_headers_common *)(image_data + dos->e_lfanew);
    if (nt->Signature != PE_SIGNATURE)
        return 0;

    uint32_t section_table_offset = dos->e_lfanew +
                                     sizeof(t_pe_nt_headers_common) +
                                     nt->FileHeader.SizeOfOptionalHeader;

    t_pe_section_header *sections = (t_pe_section_header *)(image_data + section_table_offset);

    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        uint32_t section_start = sections[i].PointerToRawData;
        uint32_t section_end = section_start + sections[i].SizeOfRawData;

        if (offset >= section_start && offset < section_end)
            return sections[i].VirtualAddress + (offset - section_start);
    }

    if (offset < section_table_offset)
        return offset;

    return 0;
}
