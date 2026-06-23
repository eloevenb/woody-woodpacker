/**
 * stage2_win_pe.c - Guest PE loading for Windows Stage2 Loader
 *
 * Loads guest PE into memory, resolves imports, applies relocations,
 * and executes TLS callbacks.
 */

#include <stdint.h>
#include <stddef.h>
#include "../include/stage_win_internal.h"

/* External references from stage2_win_utils.c */
extern void *ft_memcpy(void *dest, const void *src, size_t n);
extern void write_error(const char *msg);

/* Map PE section characteristics to VirtualAlloc protection flags */
static DWORD prot_to_virtual_alloc(uint32_t characteristics) {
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

/* Resolve PE import table: load required DLLs and patch IAT with function addresses */
BOOL resolve_imports(uint8_t *image_base, uint8_t *optional_header,
                     uint16_t magic, t_data_directory *import_dir) {
    (void)optional_header;

    if (!import_dir || import_dir->VirtualAddress == 0)
        return TRUE;

    IMAGE_IMPORT_DESCRIPTOR *import_desc = (IMAGE_IMPORT_DESCRIPTOR *)(image_base + import_dir->VirtualAddress);

    int is_64bit = (magic == 0x20b);

    for (; import_desc->Name != 0; import_desc++) {
        const char *dll_name = (const char *)(image_base + import_desc->Name);

        HMODULE hModule = g_LoadLibraryA(dll_name);
        if (!hModule) {
            write_error("Failed to load DLL: ");
            write_error(dll_name);
            write_error("\n");
            return FALSE;
        }

        if (is_64bit) {
            uint64_t *iat = (uint64_t *)(image_base + import_desc->FirstThunk);
            uint64_t *lookup_table = NULL;

            if (import_desc->OriginalFirstThunk != 0)
                lookup_table = (uint64_t *)(image_base + import_desc->OriginalFirstThunk);
            else
                lookup_table = iat;

            for (int i = 0; lookup_table[i] != 0; i++) {
                uint64_t lookup = lookup_table[i];
                FARPROC proc = NULL;

                if (lookup & 0x8000000000000000ULL) {
                    uint16_t ordinal = (uint16_t)(lookup & 0xFFFF);
                    proc = g_GetProcAddress(hModule, (const char *)(uintptr_t)ordinal);
                } else {
                    IMAGE_IMPORT_BY_NAME *import_by_name = (IMAGE_IMPORT_BY_NAME *)(image_base + lookup);
                    proc = g_GetProcAddress(hModule, import_by_name->Name);
                }

                if (!proc) {
                    write_error("Failed to resolve import from ");
                    write_error(dll_name);
                    write_error("\n");
                    return FALSE;
                }

                iat[i] = (uint64_t)(uintptr_t)proc;
            }
        } else {
            uint32_t *iat = (uint32_t *)(image_base + import_desc->FirstThunk);
            uint32_t *lookup_table = NULL;

            if (import_desc->OriginalFirstThunk != 0)
                lookup_table = (uint32_t *)(image_base + import_desc->OriginalFirstThunk);
            else
                lookup_table = iat;

            for (int i = 0; lookup_table[i] != 0; i++) {
                uint32_t lookup = lookup_table[i];
                FARPROC proc = NULL;

                if (lookup & 0x80000000U) {
                    uint16_t ordinal = (uint16_t)(lookup & 0xFFFF);
                    proc = g_GetProcAddress(hModule, (const char *)(uintptr_t)ordinal);
                } else {
                    IMAGE_IMPORT_BY_NAME *import_by_name = (IMAGE_IMPORT_BY_NAME *)(image_base + lookup);
                    proc = g_GetProcAddress(hModule, import_by_name->Name);
                }

                if (!proc) {
                    write_error("Failed to resolve import from ");
                    write_error(dll_name);
                    write_error("\n");
                    return FALSE;
                }

                iat[i] = (uint32_t)(uintptr_t)proc;
            }
        }
    }

    return TRUE;
}

/* Apply PE base relocations when loaded at different address than preferred */
void apply_relocations(uint8_t *image_base, uintptr_t delta,
                      uint32_t reloc_rva, uint32_t reloc_size,
                      int is_64bit) {
    if (delta == 0 || reloc_rva == 0)
        return;

    IMAGE_BASE_RELOCATION *reloc = (IMAGE_BASE_RELOCATION *)(image_base + reloc_rva);
    size_t processed = 0;

    while (processed < reloc_size) {
        if (reloc->SizeOfBlock == 0)
            break;

        uint32_t num_entries = (reloc->SizeOfBlock - 8) / 2;
        uint16_t *entries = (uint16_t *)((uint8_t *)reloc + 8);

        for (uint32_t i = 0; i < num_entries; i++) {
            uint16_t entry = entries[i];
            uint16_t type = (entry >> 12) & 0xF;
            uint16_t offset = entry & 0xFFF;

            void *target = image_base + reloc->VirtualAddress + offset;

            switch (type) {
                case IMAGE_REL_BASED_HIGHLOW:
                    *(uint32_t *)target += (uint32_t)delta;
                    break;

                case IMAGE_REL_BASED_DIR64:
                    if (is_64bit)
                        *(uint64_t *)target += (uint64_t)delta;
                    break;

                case 0:
                    break;

                default:
                    break;
            }
        }

        processed += reloc->SizeOfBlock;
        reloc = (IMAGE_BASE_RELOCATION *)((uint8_t *)reloc + reloc->SizeOfBlock);
    }
}

/* Execute TLS callbacks (for DLL_THREAD_ATTACH/DLL_PROCESS_ATTACH) */
void execute_tls_callbacks(uint8_t *image_base, uint32_t tls_rva, int is_64bit,
                          uint64_t preferred_base) {
    if (tls_rva == 0)
        return;

    PIMAGE_TLS_CALLBACK *callbacks;

    if (is_64bit) {
        IMAGE_TLS_DIRECTORY64 *tls_dir = (IMAGE_TLS_DIRECTORY64 *)(image_base + tls_rva);
        if (tls_dir->AddressOfCallBacks == 0)
            return;
        callbacks = (PIMAGE_TLS_CALLBACK *)(image_base +
            (tls_dir->AddressOfCallBacks - preferred_base));
    } else {
        IMAGE_TLS_DIRECTORY32 *tls_dir = (IMAGE_TLS_DIRECTORY32 *)(image_base + tls_rva);
        if (tls_dir->AddressOfCallBacks == 0)
            return;
        callbacks = (PIMAGE_TLS_CALLBACK *)(image_base +
            (tls_dir->AddressOfCallBacks - (uint32_t)preferred_base));
    }

    for (int i = 0; callbacks[i] != NULL; i++) {
        callbacks[i](image_base, 1, NULL);
    }
}

/* Load guest PE: allocate memory, map sections, resolve imports, apply relocations */
BOOL load_guest(uint8_t *guest_data, size_t guest_size,
               t_loaded_guest *loaded, uint64_t preferred_base) {
    (void)guest_size;
    (void)preferred_base;

    uint16_t *dos_magic = (uint16_t *)guest_data;
    if (*dos_magic != 0x5A4D) {
        write_error("Invalid DOS magic\n");
        return FALSE;
    }

    uint32_t pe_offset = *(uint32_t *)(guest_data + 0x3C);
    uint8_t *pe_header = guest_data + pe_offset;

    uint32_t *pe_magic = (uint32_t *)pe_header;
    if (*pe_magic != 0x00004550) {
        write_error("Invalid PE magic\n");
        return FALSE;
    }

    uint16_t *num_sections = (uint16_t *)(pe_header + 6);
    uint16_t *opt_header_size = (uint16_t *)(pe_header + 20);
    uint8_t *opt_header = pe_header + 24;
    uint16_t *magic = (uint16_t *)opt_header;

    int is_64bit = (*magic == 0x20b);
    loaded->is_64bit = is_64bit;

    uint64_t image_base;
    uint32_t entry_point;
    uint32_t size_of_image;
    uint32_t size_of_headers;

    t_data_directory *data_dir;
    int num_data_dir;
    (void)opt_header_size;

    if (is_64bit) {
        image_base = *(uint64_t *)(opt_header + 24);
        entry_point = *(uint32_t *)(opt_header + 16);
        size_of_image = *(uint32_t *)(opt_header + 56);
        size_of_headers = *(uint32_t *)(opt_header + 60);
        data_dir = (t_data_directory *)(opt_header + 112);
        num_data_dir = *(uint32_t *)(opt_header + 108);
    } else {
        image_base = *(uint32_t *)(opt_header + 28);
        entry_point = *(uint32_t *)(opt_header + 16);
        size_of_image = *(uint32_t *)(opt_header + 56);
        size_of_headers = *(uint32_t *)(opt_header + 60);
        data_dir = (t_data_directory *)(opt_header + 96);
        num_data_dir = *(uint32_t *)(opt_header + 92);
    }

    loaded->preferred_base = image_base;

    LPVOID base = g_VirtualAlloc((LPVOID)(uintptr_t)image_base, size_of_image,
                                  MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);

    if (!base) {
        base = g_VirtualAlloc(NULL, size_of_image,
                              MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    }

    if (!base) {
        write_error("Failed to allocate memory for guest\n");
        return FALSE;
    }

    loaded->base = (uint8_t *)base;

    ft_memcpy(base, guest_data, size_of_headers);

    IMAGE_SECTION_HEADER *sections = (IMAGE_SECTION_HEADER *)(opt_header + *opt_header_size);

    for (int i = 0; i < *num_sections; i++) {
        if (sections[i].SizeOfRawData > 0) {
            void *dest = (uint8_t *)base + sections[i].VirtualAddress;
            void *src = guest_data + sections[i].PointerToRawData;
            ft_memcpy(dest, src, sections[i].SizeOfRawData);
        }
    }

    uintptr_t delta = (uintptr_t)base - (uintptr_t)image_base;
    if (delta != 0 && num_data_dir > 5 && data_dir[5].VirtualAddress != 0) {
        apply_relocations(loaded->base, delta, data_dir[5].VirtualAddress,
                          data_dir[5].Size, is_64bit);
    }

    if (num_data_dir > 1 && data_dir[1].VirtualAddress != 0) {
        if (!resolve_imports(loaded->base, opt_header, *magic, &data_dir[1])) {
            write_error("Failed to resolve imports\n");
            g_VirtualFree(base, 0, MEM_RELEASE);
            return FALSE;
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

    if (num_data_dir > 9 && data_dir[9].VirtualAddress != 0)
        execute_tls_callbacks(loaded->base, data_dir[9].VirtualAddress, is_64bit,
                              loaded->preferred_base);

    return TRUE;
}
