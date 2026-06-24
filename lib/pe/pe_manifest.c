/**
 * pe_manifest.c - Manifest finding for Windows Stage1 Loader
 *
 * Reads manifest from end of executable file using end marker.
 */

#include <stdint.h>
#include <stddef.h>
#include "stage_win_internal.h"
#include "win_types.h"

/* Set file pointer to 64-bit offset, returns FALSE on error */
BOOL set_file_pointer_64(HANDLE hFile, uint64_t offset) {
    LONG high = (LONG)(offset >> 32);
    DWORD result = g_SetFilePointer(hFile, (LONG)(offset & 0xFFFFFFFF), &high, FILE_BEGIN);
    if (result == INVALID_SET_FILE_POINTER && g_GetLastError() != NO_ERROR)
        return FALSE;
    return TRUE;
}

/**
 * Read manifest from end of executable file using end marker.
 * If hFileOut is non-NULL, the file handle is returned (caller must close).
 */
BOOL find_manifest_ex(t_manifest *manifest, HANDLE *hFileOut, uint64_t *out_file_size) {
    char filename[MAX_PATH];
    DWORD path_len;
    HANDLE hFile = INVALID_HANDLE_VALUE;

    HMODULE hModule = g_GetModuleHandleA(NULL);
    if (!hModule) {
        return FALSE;
    }

    path_len = g_GetModuleFileNameA(hModule, filename, sizeof(filename));
    if (path_len == 0 || path_len >= sizeof(filename)) {
        return FALSE;
    }

    hFile = g_CreateFileA(filename, GENERIC_READ, FILE_SHARE_READ, NULL,
                          OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) {
        return FALSE;
    }

    DWORD file_size_high;
    DWORD file_size_low = g_GetFileSize(hFile, &file_size_high);
    if (file_size_low == INVALID_FILE_SIZE && g_GetLastError() != NO_ERROR) {
        g_CloseHandle(hFile);
        return FALSE;
    }
    uint64_t file_size = ((uint64_t)file_size_high << 32) | file_size_low;

    if (file_size < sizeof(t_end_marker)) {
        g_CloseHandle(hFile);
        return FALSE;
    }

    t_end_marker marker;
    uint64_t end_marker_offset = file_size - sizeof(t_end_marker);

    if (!set_file_pointer_64(hFile, end_marker_offset)) {
        g_CloseHandle(hFile);
        return FALSE;
    }

    DWORD bytes_read;
    if (!g_ReadFile(hFile, &marker, sizeof(marker), &bytes_read, NULL)) {
        g_CloseHandle(hFile);
        return FALSE;
    }

    if (bytes_read != sizeof(marker)) {
        g_CloseHandle(hFile);
        return FALSE;
    }

    if (ft_memcmp(marker.magic, END_MARKER_MAGIC_STR, 8) != 0) {
        g_CloseHandle(hFile);
        return FALSE;
    }

    if (marker.manifest_offset + sizeof(t_manifest) > file_size) {
        g_CloseHandle(hFile);
        return FALSE;
    }

    if (!set_file_pointer_64(hFile, marker.manifest_offset)) {
        g_CloseHandle(hFile);
        return FALSE;
    }

    if (!g_ReadFile(hFile, manifest, sizeof(t_manifest), &bytes_read, NULL)) {
        g_CloseHandle(hFile);
        return FALSE;
    }

    if (bytes_read != sizeof(t_manifest)) {
        g_CloseHandle(hFile);
        return FALSE;
    }

    if (ft_memcmp(manifest->magic, MANIFEST_MAGIC_STR, 8) != 0) {
        g_CloseHandle(hFile);
        return FALSE;
    }

    if (hFileOut) {
        *hFileOut = hFile;
        if (out_file_size)
            *out_file_size = file_size;
        return TRUE;
    }

    g_CloseHandle(hFile);
    return TRUE;
}
