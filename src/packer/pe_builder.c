/* ============================================================================
 * PE Builder Module
 *
 * This module constructs the PE headers (DOS header, NT headers, section headers)
 * for Windows output files. Similar to elf_builder.c but for PE format.
 *
 * Responsibilities:
 *   - Build DOS header with PE offset
 *   - Build COFF file header
 *   - Build PE32/PE32+ optional header
 *   - Build section headers for each segment
 *   - Pure computation, no I/O
 *
 * Reference: Microsoft PE and COFF Specification
 * ============================================================================ */

#include <string.h>
#include <stdio.h>
#include "../../include/packer_internal.h"
#include "../../include/pe.h"

/* Build the DOS header (legacy MS-DOS stub)
 *
 * The DOS header is 64 bytes and contains the magic "MZ" signature.
 * The e_lfanew field points to the PE header offset.
 */
static void pe_build_dos_header(t_pe_dos_header *dos)
{
    memset(dos, 0, sizeof(t_pe_dos_header));

    /* Magic number - "MZ" */
    dos->e_magic = PE_DOS_MAGIC;

    /* Bytes on last page of file - minimal DOS program */
    dos->e_cblp = 0x90;

    /* Pages in file */
    dos->e_cp = 0x03;

    /* Relocations */
    dos->e_crlc = 0x00;

    /* Size of header in paragraphs (16 bytes) */
    dos->e_cparhdr = 0x04;

    /* Minimum extra paragraphs needed */
    dos->e_minalloc = 0x00;

    /* Maximum extra paragraphs needed */
    dos->e_maxalloc = 0xFFFF;

    /* Initial (relative) SS value */
    dos->e_ss = 0x00;

    /* Initial SP value */
    dos->e_sp = 0xB8;

    /* Checksum */
    dos->e_csum = 0x00;

    /* Initial IP value */
    dos->e_ip = 0x00;

    /* Initial (relative) CS value */
    dos->e_cs = 0x00;

    /* File address of relocation table */
    dos->e_lfarlc = 0x40;

    /* Overlay number */
    dos->e_ovno = 0x00;

    /* OEM identifier (unused) */
    dos->e_oemid = 0x00;

    /* OEM information (unused) */
    dos->e_oeminfo = 0x00;

    /* File address of new exe header (PE header) */
    /* DOS header (64) + DOS stub (minimal 8) + padding to 8-byte boundary */
    dos->e_lfanew = 0x40;  /* PE header starts at offset 0x40 */
}

/* Build the PE32 (32-bit) NT headers
 *
 * Creates a complete PE32 executable header with:
 *   - COFF file header
 *   - PE32 optional header
 *   - Data directories for imports and relocations
 */
int pe_build_nt_headers_pe32(t_pe32_nt_headers *nt,
                             const t_packer_layout *layout,
                             uint64_t entry_point,
                             int num_sections,
                             uint64_t image_base)
{
    memset(nt, 0, sizeof(t_pe32_nt_headers));

    /* PE Signature */
    nt->Signature = PE_SIGNATURE;

    /* COFF File Header */
    nt->FileHeader.Machine = PE_MACHINE_I386;
    nt->FileHeader.NumberOfSections = num_sections;
    nt->FileHeader.TimeDateStamp = 0;  /* Could set to current time */
    nt->FileHeader.PointerToSymbolTable = 0;  /* No symbol table */
    nt->FileHeader.NumberOfSymbols = 0;
    nt->FileHeader.SizeOfOptionalHeader = sizeof(t_pe32_optional_header);
    nt->FileHeader.Characteristics = PE_CHAR_EXECUTABLE_IMAGE |
                                     PE_CHAR_32BIT_MACHINE;

    /* PE32 Optional Header */
    nt->OptionalHeader.Magic = PE_OPT_MAGIC_PE32;
    nt->OptionalHeader.MajorLinkerVersion = 14;  /* MSVC 14.x */
    nt->OptionalHeader.MinorLinkerVersion = 0;
    nt->OptionalHeader.SizeOfCode = 0;  /* Will be calculated from sections */
    nt->OptionalHeader.SizeOfInitializedData = 0;
    nt->OptionalHeader.SizeOfUninitializedData = 0;
    nt->OptionalHeader.AddressOfEntryPoint = (uint32_t)(entry_point - image_base);
    nt->OptionalHeader.BaseOfCode = 0x1000;  /* Typical code section RVA */
    nt->OptionalHeader.BaseOfData = 0x2000;  /* Typical data section RVA */

    /* Windows-specific fields */
    nt->OptionalHeader.ImageBase = (uint32_t)image_base;
    nt->OptionalHeader.SectionAlignment = 0x1000;   /* 4KB page alignment */
    nt->OptionalHeader.FileAlignment = 0x200;       /* 512-byte file alignment */
    nt->OptionalHeader.MajorOperatingSystemVersion = 6;
    nt->OptionalHeader.MinorOperatingSystemVersion = 0;
    nt->OptionalHeader.MajorImageVersion = 1;
    nt->OptionalHeader.MinorImageVersion = 0;
    nt->OptionalHeader.MajorSubsystemVersion = 6;
    nt->OptionalHeader.MinorSubsystemVersion = 0;
    nt->OptionalHeader.Win32VersionValue = 0;       /* Reserved, must be 0 */
    nt->OptionalHeader.SizeOfImage = (uint32_t)layout->guest_aligned_end;
    nt->OptionalHeader.SizeOfHeaders = 0x400;     /* Typical header size */
    nt->OptionalHeader.CheckSum = 0;              /* Can be calculated later */
    nt->OptionalHeader.Subsystem = PE_SUBSYSTEM_WINDOWS_CUI;
    nt->OptionalHeader.DllCharacteristics = PE_DLLCHAR_DYNAMIC_BASE |
                                             PE_DLLCHAR_NX_COMPAT;
    nt->OptionalHeader.SizeOfStackReserve = 0x100000;   /* 1MB stack reserve */
    nt->OptionalHeader.SizeOfStackCommit = 0x1000;        /* 4KB stack commit */
    nt->OptionalHeader.SizeOfHeapReserve = 0x100000;    /* 1MB heap reserve */
    nt->OptionalHeader.SizeOfHeapCommit = 0x1000;         /* 4KB heap commit */
    nt->OptionalHeader.LoaderFlags = 0;           /* Reserved, must be 0 */
    nt->OptionalHeader.NumberOfRvaAndSizes = PE_DD_NUMBER;

    /* Data directories - import and relocation tables will be set up later */
    /* For now, leave them zeroed - they'll be filled during section creation */

    return (0);
}

/* Build the PE32+ (64-bit) NT headers
 *
 * Creates a complete PE64 executable header with:
 *   - COFF file header
 *   - PE32+ optional header
 *   - Data directories for imports and relocations
 */
int pe_build_nt_headers_pe64(t_pe64_nt_headers *nt,
                             const t_packer_layout *layout,
                             uint64_t entry_point,
                             int num_sections,
                             uint64_t image_base)
{
    memset(nt, 0, sizeof(t_pe64_nt_headers));

    /* PE Signature */
    nt->Signature = PE_SIGNATURE;

    /* COFF File Header */
    nt->FileHeader.Machine = PE_MACHINE_AMD64;
    nt->FileHeader.NumberOfSections = num_sections;
    nt->FileHeader.TimeDateStamp = 0;  /* Could set to current time */
    nt->FileHeader.PointerToSymbolTable = 0;  /* No symbol table */
    nt->FileHeader.NumberOfSymbols = 0;
    nt->FileHeader.SizeOfOptionalHeader = sizeof(t_pe64_optional_header);
    nt->FileHeader.Characteristics = PE_CHAR_EXECUTABLE_IMAGE |
                                     PE_CHAR_LARGE_ADDRESS_AWARE;

    /* PE32+ Optional Header */
    nt->OptionalHeader.Magic = PE_OPT_MAGIC_PE32_PLUS;
    nt->OptionalHeader.MajorLinkerVersion = 14;  /* MSVC 14.x */
    nt->OptionalHeader.MinorLinkerVersion = 0;
    nt->OptionalHeader.SizeOfCode = 0;  /* Will be calculated from sections */
    nt->OptionalHeader.SizeOfInitializedData = 0;
    nt->OptionalHeader.SizeOfUninitializedData = 0;
    nt->OptionalHeader.AddressOfEntryPoint = (uint32_t)(entry_point - image_base);
    nt->OptionalHeader.BaseOfCode = 0x1000;  /* Typical code section RVA */

    /* Windows-specific fields (64-bit differences from PE32) */
    nt->OptionalHeader.ImageBase = image_base;
    nt->OptionalHeader.SectionAlignment = 0x1000;   /* 4KB page alignment */
    nt->OptionalHeader.FileAlignment = 0x200;       /* 512-byte file alignment */
    nt->OptionalHeader.MajorOperatingSystemVersion = 6;
    nt->OptionalHeader.MinorOperatingSystemVersion = 0;
    nt->OptionalHeader.MajorImageVersion = 1;
    nt->OptionalHeader.MinorImageVersion = 0;
    nt->OptionalHeader.MajorSubsystemVersion = 6;
    nt->OptionalHeader.MinorSubsystemVersion = 0;
    nt->OptionalHeader.Win32VersionValue = 0;       /* Reserved, must be 0 */
    nt->OptionalHeader.SizeOfImage = (uint32_t)layout->guest_aligned_end;
    nt->OptionalHeader.SizeOfHeaders = 0x400;     /* Typical header size */
    nt->OptionalHeader.CheckSum = 0;              /* Can be calculated later */
    nt->OptionalHeader.Subsystem = PE_SUBSYSTEM_WINDOWS_CUI;
    nt->OptionalHeader.DllCharacteristics = PE_DLLCHAR_DYNAMIC_BASE |
                                             PE_DLLCHAR_NX_COMPAT |
                                             PE_DLLCHAR_HIGH_ENTROPY_VA;
    nt->OptionalHeader.SizeOfStackReserve = 0x100000;     /* 1MB stack reserve */
    nt->OptionalHeader.SizeOfStackCommit = 0x1000;        /* 4KB stack commit */
    nt->OptionalHeader.SizeOfHeapReserve = 0x100000;      /* 1MB heap reserve */
    nt->OptionalHeader.SizeOfHeapCommit = 0x1000;       /* 4KB heap commit */
    nt->OptionalHeader.LoaderFlags = 0;           /* Reserved, must be 0 */
    nt->OptionalHeader.NumberOfRvaAndSizes = PE_DD_NUMBER;

    /* Data directories - import and relocation tables will be set up later */
    /* For now, leave them zeroed - they'll be filled during section creation */

    return (0);
}

/* Build a section header for a loadable segment
 *
 * Translates the segment properties into PE section characteristics.
 * Section name is auto-generated (e.g., .text, .data, .woody0, etc.)
 */
int pe_build_section_header(t_pe_section_header *sect,
                            const char *name,
                            uint64_t virtual_address,
                            uint32_t virtual_size,
                            uint32_t file_offset,
                            uint32_t file_size,
                            uint32_t characteristics)
{
    memset(sect, 0, sizeof(t_pe_section_header));

    /* Section name (8 chars max, null-padded) */
    size_t name_len = strlen(name);
    if (name_len > PE_SECTION_NAME_SIZE)
        name_len = PE_SECTION_NAME_SIZE;
    memcpy(sect->Name, name, name_len);

    /* Virtual size and address */
    sect->Misc.VirtualSize = virtual_size;
    sect->VirtualAddress = (uint32_t)(virtual_address & 0xFFFFFFFF);

    /* File offset and size */
    sect->SizeOfRawData = file_size;
    sect->PointerToRawData = file_offset;

    /* Relocations and line numbers (not used in modern PE) */
    sect->PointerToRelocations = 0;
    sect->PointerToLinenumbers = 0;
    sect->NumberOfRelocations = 0;
    sect->NumberOfLinenumbers = 0;

    /* Characteristics (protection flags) */
    sect->Characteristics = characteristics;

    return (0);
}

/* Build section headers from stage1 PE sections
 *
 * Similar to elf_build_phdrs, but creates PE section headers
 */
int pe_build_section_headers(t_pe_section_header *sects,
                             const t_packer_layout *layout,
                             const t_stage_info *stage1,
                             const uint8_t *stage1_raw,
                             uint64_t image_base)
{
    int sect_idx = 0;

    /* Get stage1 PE headers */
    t_pe_dos_header *stage1_dos = (t_pe_dos_header *)stage1->data;
    t_pe_nt_headers_common *stage1_nt = (t_pe_nt_headers_common *)(stage1_raw + stage1_dos->e_lfanew);
    t_pe_section_header *stage1_sects = pe_get_section_headers(stage1_raw);

    /* Create section headers for each stage1 section */
    for (int i = 0; i < stage1_nt->FileHeader.NumberOfSections; i++) {
        t_pe_section_header *orig_sect = &stage1_sects[i];

        /* Skip discardable sections */
        if (orig_sect->Characteristics & PE_SCN_MEM_DISCARDABLE)
            continue;

        /* Calculate new addresses */
        uint64_t new_vaddr = image_base + orig_sect->VirtualAddress;
        uint32_t new_file_offset = (uint32_t)(layout->stage1_offset + orig_sect->PointerToRawData);

        /* Generate section name - max 8 chars for PE */
        char name[9] = {0};
        if (orig_sect->Name[0] == '.') {
            /* Keep original name for standard sections */
            memcpy(name, orig_sect->Name, 8);
        } else {
            /* Generate numbered name for non-standard sections
             * Section index is typically small, use fixed format */
            if (i < 10) {
                name[0] = '.'; name[1] = 'w'; name[2] = 'd';
                name[3] = '0' + i;
                name[4] = '\0';
            } else if (i < 100) {
                name[0] = '.'; name[1] = 'w'; name[2] = 'd';
                name[3] = '0' + (i / 10);
                name[4] = '0' + (i % 10);
                name[5] = '\0';
            } else {
                name[0] = '.'; name[1] = 'w'; name[2] = 'd';
                name[3] = 'x'; name[4] = '\0';
            }
        }

        pe_build_section_header(&sects[sect_idx++],
                               name,
                               new_vaddr,
                               orig_sect->Misc.VirtualSize,
                               new_file_offset,
                               orig_sect->SizeOfRawData,
                               orig_sect->Characteristics);
    }

    return (sect_idx);
}

/* Build complete PE header for 32-bit output
 *
 * Constructs the full PE32 header:
 *   - DOS header (64 bytes)
 *   - PE signature (4 bytes)
 *   - COFF header (20 bytes)
 *   - PE32 optional header (224 bytes)
 *   - Section headers (40 bytes each)
 *
 * Returns total header size on success, -1 on failure
 */
int pe_build_header_pe32(uint8_t *buf, size_t buf_size,
                         const t_packer_layout *layout,
                         const t_stage_info *stage1,
                         const uint8_t *stage1_raw,
                         uint64_t entry_point,
                         uint64_t image_base)
{
    /* Calculate required header size */
    t_pe_dos_header *stage1_dos = (t_pe_dos_header *)stage1->data;
    t_pe_nt_headers_common *stage1_nt = (t_pe_nt_headers_common *)(stage1_raw + stage1_dos->e_lfanew);
    int num_sections = stage1_nt->FileHeader.NumberOfSections;

    size_t header_size = sizeof(t_pe_dos_header) +
                         sizeof(uint32_t) +  /* PE signature */
                         sizeof(t_pe_coff_header) +
                         sizeof(t_pe32_optional_header) +
                         (num_sections * sizeof(t_pe_section_header));

    /* Align to file alignment (512 bytes) */
    header_size = (header_size + 0x1FF) & ~0x1FF;

    if (buf_size < header_size)
        return (-1);

    uint8_t *ptr = buf;

    /* 1. DOS Header */
    pe_build_dos_header((t_pe_dos_header *)ptr);
    ptr += sizeof(t_pe_dos_header);

    /* 2. PE Signature */
    *(uint32_t *)ptr = PE_SIGNATURE;
    ptr += sizeof(uint32_t);

    /* 3. NT Headers (COFF + Optional) */
    t_pe32_nt_headers *nt = (t_pe32_nt_headers *)ptr;
    pe_build_nt_headers_pe32(nt, layout, entry_point, num_sections, image_base);
    ptr += sizeof(t_pe_coff_header) + sizeof(t_pe32_optional_header);

    /* 4. Section Headers */
    t_pe_section_header *sects = (t_pe_section_header *)ptr;
    int actual_sections = pe_build_section_headers(sects, layout, stage1, stage1_raw, image_base);

    if (actual_sections != num_sections)
        return (-1);

    return ((int)header_size);
}

/* Build complete PE header for 64-bit output
 *
 * Constructs the full PE64 header:
 *   - DOS header (64 bytes)
 *   - PE signature (4 bytes)
 *   - COFF header (20 bytes)
 *   - PE32+ optional header (240 bytes)
 *   - Section headers (40 bytes each)
 *
 * Returns total header size on success, -1 on failure
 */
int pe_build_header_pe64(uint8_t *buf, size_t buf_size,
                         const t_packer_layout *layout,
                         const t_stage_info *stage1,
                         const uint8_t *stage1_raw,
                         uint64_t entry_point,
                         uint64_t image_base)
{
    /* Calculate required header size */
    t_pe_dos_header *stage1_dos = (t_pe_dos_header *)stage1->data;
    t_pe_nt_headers_common *stage1_nt = (t_pe_nt_headers_common *)(stage1_raw + stage1_dos->e_lfanew);
    int num_sections = stage1_nt->FileHeader.NumberOfSections;

    size_t header_size = sizeof(t_pe_dos_header) +
                         sizeof(uint32_t) +  /* PE signature */
                         sizeof(t_pe_coff_header) +
                         sizeof(t_pe64_optional_header) +
                         (num_sections * sizeof(t_pe_section_header));

    /* Align to file alignment (512 bytes) */
    header_size = (header_size + 0x1FF) & ~0x1FF;

    if (buf_size < header_size)
        return (-1);

    uint8_t *ptr = buf;

    /* 1. DOS Header */
    pe_build_dos_header((t_pe_dos_header *)ptr);
    ptr += sizeof(t_pe_dos_header);

    /* 2. PE Signature */
    *(uint32_t *)ptr = PE_SIGNATURE;
    ptr += sizeof(uint32_t);

    /* 3. NT Headers (COFF + Optional) */
    t_pe64_nt_headers *nt = (t_pe64_nt_headers *)ptr;
    pe_build_nt_headers_pe64(nt, layout, entry_point, num_sections, image_base);
    ptr += sizeof(t_pe_coff_header) + sizeof(t_pe64_optional_header);

    /* 4. Section Headers */
    t_pe_section_header *sects = (t_pe_section_header *)ptr;
    int actual_sections = pe_build_section_headers(sects, layout, stage1, stage1_raw, image_base);

    if (actual_sections != num_sections)
        return (-1);

    return ((int)header_size);
}

/* Calculate PE header size for a given number of sections
 *
 * Helper function to determine buffer size needed for pe_build_header
 */
int pe_calc_header_size(int num_sections)
{
    size_t header_size = sizeof(t_pe_dos_header) +
                         sizeof(uint32_t) +  /* PE signature */
                         sizeof(t_pe_coff_header) +
                         sizeof(t_pe64_optional_header) +  /* Use larger PE32+ */
                         (num_sections * sizeof(t_pe_section_header));

    /* Align to file alignment (512 bytes) */
    return (int)((header_size + 0x1FF) & ~0x1FF);
}

/* Build import directory entry for a DLL
 *
 * This creates the data directory entry for the import table.
 * The import table is used by Windows to resolve API dependencies.
 */
void pe_set_import_directory(t_pe_data_directory *dd,
                             uint32_t rva,
                             uint32_t size)
{
    dd->VirtualAddress = rva;
    dd->Size = size;
}

/* Build base relocation directory entry
 *
 * The base relocation table is used by Windows to relocate the image
 * if it cannot be loaded at its preferred address.
 */
void pe_set_relocation_directory(t_pe_data_directory *dd,
                                 uint32_t rva,
                                 uint32_t size)
{
    dd->VirtualAddress = rva;
    dd->Size = size;
}
