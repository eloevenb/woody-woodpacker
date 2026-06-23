/**
 * Windows Stage1 Loader
 *
 * Embedded at the beginning of packed Windows executables.
 * Finds stage2 via manifest, loads it into memory, resolves Windows APIs,
 * and jumps to stage2's entry point.
 *
 * Uses PEB to find kernel32.dll and resolves APIs dynamically.
 */

#include <stdint.h>
#include <stddef.h>
#include "stage_win_internal.h"
#include "win_types.h"

/**
 * Entry point called from pe/start_pe.S.
 * Resolves APIs, finds manifest, loads stage2, jumps to it.
 */
__attribute__((noinline))
void entry_main(void) {
    if (!resolve_kernel32_apis()) return;

    PWW_PEB peb = WW_NtCurrentPeb();
    if (!peb)
        g_ExitProcess(1);

    uint8_t *image_base = (uint8_t *)peb->ImageBaseAddress;

    t_manifest manifest;
    HANDLE hFile = INVALID_HANDLE_VALUE;
    uint64_t file_size = 0;
    BOOL found = find_manifest_ex(&manifest, &hFile, &file_size);
    if (!found)
        g_ExitProcess(1);

    if (manifest.stage2.len == 0 || manifest.stage2.offset == 0) {
        g_CloseHandle(hFile);
        g_ExitProcess(1);
    }

    uint8_t *stage2_data = (uint8_t *)g_VirtualAlloc(NULL, manifest.stage2.len,
                                                      MEM_COMMIT | MEM_RESERVE,
                                                      PAGE_READWRITE);
    if (!stage2_data) {
        g_CloseHandle(hFile);
        g_ExitProcess(1);
    }

    if (manifest.stage2.offset + manifest.stage2.len > file_size) {
        g_VirtualFree(stage2_data, 0, MEM_RELEASE);
        g_CloseHandle(hFile);
        g_ExitProcess(1);
    }

    if (!set_file_pointer_64(hFile, manifest.stage2.offset)) {
        g_VirtualFree(stage2_data, 0, MEM_RELEASE);
        g_CloseHandle(hFile);
        g_ExitProcess(1);
    }

    DWORD bytes_read;
    if (!g_ReadFile(hFile, stage2_data, (DWORD)manifest.stage2.len, &bytes_read, NULL) ||
        bytes_read != manifest.stage2.len) {
        g_VirtualFree(stage2_data, 0, MEM_RELEASE);
        g_CloseHandle(hFile);
        g_ExitProcess(1);
    }

    g_CloseHandle(hFile);
    hFile = INVALID_HANDLE_VALUE;

    size_t stage2_size = manifest.stage2.len;

    // Loading and jumping to stage2 (out of the hull, so we won't interfere with the decrypted guest)
    t_loaded_stage2 loaded;
    if (!load_stage2(stage2_data, stage2_size, &loaded)) {
        g_VirtualFree(stage2_data, 0, MEM_RELEASE);
        g_ExitProcess(1);
    }
    g_VirtualFree(stage2_data, 0, MEM_RELEASE);

    typedef void (*stage2_entry_t)(void *, void *, void *);
    stage2_entry_t stage2_entry = (stage2_entry_t)(uintptr_t)loaded.entry_point;

    stage2_entry(peb, &manifest, image_base);

    g_ExitProcess(1);
}
