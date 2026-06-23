/**
 * stage1_win_pe.c - PE loading for Windows Stage1 Loader
 *
 * Loads a PE (stage2) from memory, applies relocations, and sets section protections.
 */

#include <stdint.h>
#include <stddef.h>
#include "../include/stage_win_internal.h"

/* External reference to ft_memcpy from stage1_win_utils.c */
extern void *ft_memcpy(void *dest, const void *src, size_t n);

/* Map PE section characteristics to VirtualAlloc protection flags */
DWORD prot_to_virtual_alloc(uint32_t characteristics) {
    int is_readable = (characteristics & 0x40000000) != 0;
    int is_writable = (characteristics & 0x80000000) != 0;
    int is_executable = (characteristics & 0x20000000) != 0;

    if (is_executable && is_writable)
        return PAGE_EXECUTE_READWRITE;
    if (is_executable && is_readable)
        return PAGE_EXECUTE_READ;
    if (is_executable)
        return PAGE_EXECUTE;
    if (is_writable)
        return PAGE_READWRITE;
    if (is_readable)
        return PAGE_READONLY;
    return PAGE_NOACCESS;
}

/* Load a PE (stage2) from memory, apply relocations, set section protections */
BOOL load_stage2(uint8_t *stage2_data, size_t stage2_size, t_loaded_stage2 *loaded) {
    (void)stage2_size;

    uint16_t *dos_magic = (uint16_t *)stage2_data;
    if (*dos_magic != PE_DOS_MAGIC)
        return FALSE;

    uint32_t pe_offset = *(uint32_t *)(stage2_data + 0x3C);
    uint8_t *pe_header = stage2_data + pe_offset;

    uint32_t *pe_magic = (uint32_t *)pe_header;
    if (*pe_magic != PE_SIGNATURE)
        return FALSE;

    uint16_t *num_sections = (uint16_t *)(pe_header + 6);
    uint16_t *opt_header_size = (uint16_t *)(pe_header + 20);

    uint8_t *opt_header = pe_header + 24;
    uint16_t *magic = (uint16_t *)opt_header;

    uint64_t image_base;
    uint32_t entry_point;
    uint32_t size_of_image;

    if (*magic == 0x20b) {
        image_base = *(uint64_t *)(opt_header + 24);
        entry_point = *(uint32_t *)(opt_header + 16);
        size_of_image = *(uint32_t *)(opt_header + 56);
    } else {
        image_base = *(uint32_t *)(opt_header + 28);
        entry_point = *(uint32_t *)(opt_header + 16);
        size_of_image = *(uint32_t *)(opt_header + 56);
    }

    LPVOID base = g_VirtualAlloc(NULL, size_of_image, MEM_COMMIT | MEM_RESERVE,
                                  PAGE_READWRITE);
    if (!base)
        return FALSE;

    loaded->base_addr = (uint8_t *)base;

    uint32_t size_of_headers = *(uint32_t *)(opt_header + 60);
    ft_memcpy(base, stage2_data, size_of_headers);

    t_section_header *sections = (t_section_header *)(opt_header + *opt_header_size);

    for (int i = 0; i < *num_sections; i++) {
        if (sections[i].SizeOfRawData > 0) {
            void *dest = (uint8_t *)base + sections[i].VirtualAddress;
            void *src = stage2_data + sections[i].PointerToRawData;
            ft_memcpy(dest, src, sections[i].SizeOfRawData);
        }
    }

    uintptr_t delta = (uintptr_t)base - (uintptr_t)image_base;
    if (delta != 0) {
        t_data_directory *reloc_dir;
        if (*magic == 0x20b)
            reloc_dir = (t_data_directory *)(opt_header + 112) + 5;
        else
            reloc_dir = (t_data_directory *)(opt_header + 96) + 5;

        if (reloc_dir->VirtualAddress != 0 && reloc_dir->Size != 0) {
            uint8_t *reloc_data = (uint8_t *)base + reloc_dir->VirtualAddress;
            size_t processed = 0;

            while (processed < reloc_dir->Size) {
                uint32_t *block_rva = (uint32_t *)(reloc_data + processed);
                uint32_t *block_size = (uint32_t *)(reloc_data + processed + 4);

                if (*block_size == 0)
                    break;

                uint32_t num_entries = (*block_size - 8) / 2;
                uint16_t *entries = (uint16_t *)(reloc_data + processed + 8);

                for (uint32_t j = 0; j < num_entries; j++) {
                    uint16_t entry = entries[j];
                    uint16_t type = (entry >> 12) & 0xF;
                    uint16_t offset = entry & 0xFFF;

                    if (type == 3) {
                        uint32_t *target = (uint32_t *)((uint8_t *)base + *block_rva + offset);
                        *target += (uint32_t)delta;
#if defined(_WIN64) || defined(__x86_64__) || defined(__amd64__)
                    } else if (type == 10) {
                        uint64_t *target = (uint64_t *)((uint8_t *)base + *block_rva + offset);
                        *target += delta;
#endif
                    }
                }

                processed += *block_size;
            }
        }
    }

    for (int i = 0; i < *num_sections; i++) {
        DWORD old_prot;
        DWORD new_prot = prot_to_virtual_alloc(sections[i].Characteristics);
        void *addr = (uint8_t *)base + sections[i].VirtualAddress;
        SIZE_T size = sections[i].Misc.VirtualSize;
        if (size == 0)
            size = sections[i].SizeOfRawData;

        g_VirtualProtect(addr, size, new_prot, &old_prot);
    }

    loaded->entry_point = (uintptr_t)base + entry_point;
    loaded->num_sections = *num_sections;

    return TRUE;
}
