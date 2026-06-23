/**
 * Windows Stage2 Loader
 *
 * Loaded by stage1_win. Reads manifest, decrypts guest using ChaCha20,
 * loads guest PE into memory, resolves imports, and jumps to entry point.
 */

#include <stdint.h>
#include <stddef.h>
#include "stage_win_internal.h"
#include "win_types.h"

/**
 * Set file pointer to 64-bit offset, returns FALSE on error
 */
static BOOL set_file_ptr_64(HANDLE hFile, uint64_t offset) {
    LONG high = (LONG)(offset >> 32);
    DWORD result = g_SetFilePointer(hFile, (LONG)(offset & 0xFFFFFFFF), &high, FILE_BEGIN);
    if (result == INVALID_SET_FILE_POINTER && g_GetLastError() != NO_ERROR)
        return FALSE;
    return TRUE;
}

/**
 * Entry point called from stage1
 */
__attribute__((used))
void stage2_entry(void *peb, void *manifest_ptr, void *packed_image_base) {
    (void)peb;
    (void)packed_image_base;

    if (!resolve_apis()) return;

    if (!manifest_ptr)
        g_ExitProcess(1);

    t_manifest manifest;
    ft_memcpy(&manifest, manifest_ptr, sizeof(t_manifest));

    if (manifest.guest.len == 0 || manifest.guest.offset == 0) {
        g_ExitProcess(1);
    }

    char filename[MAX_PATH];
    HMODULE hModule = g_GetModuleHandleA(NULL);
    if (!hModule)
        g_ExitProcess(1);

    DWORD path_len = g_GetModuleFileNameA(hModule, filename, sizeof(filename));
    if (path_len == 0 || path_len >= sizeof(filename))
        g_ExitProcess(1);

    HANDLE hFile = g_CreateFileA(filename, GENERIC_READ, FILE_SHARE_READ, NULL,
                                 OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        g_ExitProcess(1);

    size_t guest_size = manifest.guest.len;
    uint8_t *guest_data = (uint8_t *)g_VirtualAlloc(NULL, guest_size,
                                                    MEM_COMMIT | MEM_RESERVE,
                                                    PAGE_READWRITE);
    if (!guest_data) {
        g_CloseHandle(hFile);
        g_ExitProcess(1);
    }

    if (!set_file_ptr_64(hFile, manifest.guest.offset)) {
        g_VirtualFree(guest_data, 0, MEM_RELEASE);
        g_CloseHandle(hFile);
        g_ExitProcess(1);
    }

    DWORD bytes_read;
    if (!g_ReadFile(hFile, guest_data, (DWORD)guest_size, &bytes_read, NULL) ||
        bytes_read != guest_size) {
        g_VirtualFree(guest_data, 0, MEM_RELEASE);
        g_CloseHandle(hFile);
        g_ExitProcess(1);
    }

    g_CloseHandle(hFile);

    uint8_t *decrypted = decrypt_guest(guest_data, guest_size,
                                       manifest.key, manifest.nonce,
                                       manifest.original_size);

    g_VirtualFree(guest_data, 0, MEM_RELEASE);

    if (!decrypted)
        g_ExitProcess(1);

    t_loaded_guest loaded;
    if (!load_guest(decrypted, manifest.original_size, &loaded,
                    manifest.base_offset)) {
        g_VirtualFree(decrypted, 0, MEM_RELEASE);
        g_ExitProcess(1);
    }

    g_VirtualFree(decrypted, 0, MEM_RELEASE);

    if (g_GetStdHandle && g_WriteFile) {
        HANDLE hStdOut = g_GetStdHandle(STD_OUTPUT_HANDLE);
        if (hStdOut != INVALID_HANDLE_VALUE) {
            const char *msg = "....WOODY....\n";
            DWORD written;
            g_WriteFile(hStdOut, msg, 14, &written, NULL);
        }
    }

    typedef int (*guest_entry_t)(void);
    guest_entry_t guest_entry = (guest_entry_t)(uintptr_t)loaded.entry_point;

    int result = guest_entry();

    g_ExitProcess(result);
}
