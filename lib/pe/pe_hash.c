#include "stage_win_internal.h"
#include "win_types.h"
#include <stddef.h>
#include <stdint.h>

/* djb2 hash for case-insensitive function name matching */
uint32_t hash_function_name(const char *name) {
    uint32_t hash = 5381;
    int c;
    while ((c = *name++)) {
        if (c >= 'a' && c <= 'z')
            c -= 32;
        hash = ((hash << 5) + hash) + c;
    }
    return hash;
}

/* Get loaded module by hash of its name (uses PEB Ldr list) */
HMODULE get_module_by_hash(uint32_t hash) {
    PWW_PEB peb = WW_NtCurrentPeb();
    if (!peb || !peb->Ldr)
        return NULL;

    PWW_PEB_LDR_DATA ldr = peb->Ldr;
    PWW_LIST_ENTRY head = &ldr->InLoadOrderModuleList;
    PWW_LIST_ENTRY current = head->Flink;

    while (current != head) {
        PWW_LDR_DATA_TABLE_ENTRY entry = (PWW_LDR_DATA_TABLE_ENTRY)current;

        if (entry->BaseDllName.Buffer && entry->BaseDllName.Length > 0) {
            uint32_t mod_hash = 5381;
            for (int i = 0; i < entry->BaseDllName.Length / 2; i++) {
                WCHAR c = entry->BaseDllName.Buffer[i];
                if (c >= L'a' && c <= L'z')
                    c -= 32;
                char ch = (char)c;
                mod_hash = ((mod_hash << 5) + mod_hash) + ch;
            }

            if (mod_hash == hash)
                return (HMODULE)entry->DllBase;
        }

        current = current->Flink;
    }

    return NULL;
}

/* Get exported function by hash from a PE module using its export directory */
FARPROC get_proc_by_hash(HMODULE hModule, uint32_t hash) {
    if (!hModule)
        return NULL;

    uint8_t *base = (uint8_t *)hModule;
    uint16_t *dos_magic = (uint16_t *)base;
    if (*dos_magic != PE_DOS_MAGIC)
        return NULL;

    uint32_t *pe_offset = (uint32_t *)(base + 0x3C);
    uint8_t *pe_header = base + *pe_offset;

    uint32_t *pe_magic = (uint32_t *)pe_header;
    if (*pe_magic != PE_SIGNATURE)
        return NULL;

    uint8_t *opt_header = pe_header + 0x18;
    uint16_t *magic = (uint16_t *)opt_header;

    uint32_t export_dir_rva;
    if (*magic == 0x20b)
        export_dir_rva = *(uint32_t *)(opt_header + 112);
    else
        export_dir_rva = *(uint32_t *)(opt_header + 96);

    if (!export_dir_rva)
        return NULL;

    uint8_t *export_dir = base + export_dir_rva;

    uint32_t *num_names = (uint32_t *)(export_dir + 24);
    uint32_t *func_table_rva = (uint32_t *)(export_dir + 28);
    uint32_t *name_table_rva = (uint32_t *)(export_dir + 32);
    uint32_t *ordinal_table_rva = (uint32_t *)(export_dir + 36);

    uint32_t *name_table = (uint32_t *)(base + *name_table_rva);
    uint16_t *ordinal_table = (uint16_t *)(base + *ordinal_table_rva);
    uint32_t *func_table = (uint32_t *)(base + *func_table_rva);

    for (uint32_t i = 0; i < *num_names; i++) {
        const char *func_name = (const char *)(base + name_table[i]);
        if (hash_function_name(func_name) == hash)
            return (FARPROC)(base + func_table[ordinal_table[i]]);
    }

    return NULL;
}
