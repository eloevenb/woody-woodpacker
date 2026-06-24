/**
 * pe_api.c - API resolution for Windows PE loaders (Stage1 and Stage2)
 *
 * Resolves Windows APIs from kernel32.dll using PEB walk and hash-based lookup.
 * Shared inline functions (hash_function_name, get_module_by_hash, get_proc_by_hash)
 * are defined in stage_win_internal.h.
 */

#include <stdint.h>
#include <stddef.h>
#include "stage_win_internal.h"
#include "win_types.h"

/* Global API function pointers - defined as extern in header, instantiated here */
LPVIRTUALALLOC g_VirtualAlloc = NULL;
LPVIRTUALFREE g_VirtualFree = NULL;
LPVIRTUALPROTECT g_VirtualProtect = NULL;
LPGETPROCADDRESS g_GetProcAddress = NULL;
LPLOADLIBRARYA g_LoadLibraryA = NULL;
LPFREELIBRARY g_FreeLibrary = NULL;
LPCREATEFILEA g_CreateFileA = NULL;
LPREADFILE g_ReadFile = NULL;
LPCLOSEHANDLE g_CloseHandle = NULL;
LPGETFILESIZE g_GetFileSize = NULL;
LPSETFILEPOINTER g_SetFilePointer = NULL;
LPGETMODULEHANDLEA g_GetModuleHandleA = NULL;
LPGETMODULEFILENAMEA g_GetModuleFileNameA = NULL;
LPGETLASTERROR g_GetLastError = NULL;
LPGETSTDHANDLE g_GetStdHandle = NULL;
LPWRITEFILE g_WriteFile = NULL;
LPEXITPROCESS g_ExitProcess = NULL;

/* Resolve all required kernel32.dll APIs for Stage1 */
BOOL resolve_kernel32_apis(void) {
    HMODULE hKernel32 = get_module_by_hash(HASH_KERNEL32);
    if (!hKernel32)
        return FALSE;

    g_VirtualAlloc = (LPVIRTUALALLOC)get_proc_by_hash(hKernel32, HASH_VIRTUALALLOC);
    g_VirtualFree = (LPVIRTUALFREE)get_proc_by_hash(hKernel32, HASH_VIRTUALFREE);
    g_VirtualProtect = (LPVIRTUALPROTECT)get_proc_by_hash(hKernel32, HASH_VIRTUALPROTECT);
    g_GetProcAddress = (LPGETPROCADDRESS)get_proc_by_hash(hKernel32, HASH_GETPROCADDRESS);
    g_LoadLibraryA = (LPLOADLIBRARYA)get_proc_by_hash(hKernel32, HASH_LOADLIBRARYA);
    g_FreeLibrary = (LPFREELIBRARY)get_proc_by_hash(hKernel32, HASH_FREELIBRARY);
    g_CreateFileA = (LPCREATEFILEA)get_proc_by_hash(hKernel32, HASH_CREATEFILEA);
    g_ReadFile = (LPREADFILE)get_proc_by_hash(hKernel32, HASH_READFILE);
    g_CloseHandle = (LPCLOSEHANDLE)get_proc_by_hash(hKernel32, HASH_CLOSEHANDLE);
    g_GetFileSize = (LPGETFILESIZE)get_proc_by_hash(hKernel32, HASH_GETFILESIZE);
    g_SetFilePointer = (LPSETFILEPOINTER)get_proc_by_hash(hKernel32, HASH_SETFILEPOINTER);
    g_GetModuleHandleA = (LPGETMODULEHANDLEA)get_proc_by_hash(hKernel32, HASH_GETMODULEHANDLEA);
    g_GetModuleFileNameA = (LPGETMODULEFILENAMEA)get_proc_by_hash(hKernel32, HASH_GETMODULEFILENAMEA);
    g_GetStdHandle = (LPGETSTDHANDLE)get_proc_by_hash(hKernel32, HASH_GETSTDHANDLE);
    g_GetLastError = (LPGETLASTERROR)get_proc_by_hash(hKernel32, HASH_GETLASTERROR);
    g_WriteFile = (LPWRITEFILE)get_proc_by_hash(hKernel32, HASH_WRITEFILE);
    g_ExitProcess = (LPEXITPROCESS)get_proc_by_hash(hKernel32, HASH_EXITPROCESS);

    return (g_VirtualAlloc && g_GetProcAddress && g_ExitProcess);
}

/* Resolve Windows APIs from kernel32.dll for Stage2 (subset needed) */
BOOL resolve_apis(void) {
    HMODULE hKernel32 = get_module_by_hash(HASH_KERNEL32);
    if (!hKernel32)
        return FALSE;

    g_VirtualAlloc = (LPVIRTUALALLOC)get_proc_by_hash(hKernel32, HASH_VIRTUALALLOC);
    g_VirtualFree = (LPVIRTUALFREE)get_proc_by_hash(hKernel32, HASH_VIRTUALFREE);
    g_VirtualProtect = (LPVIRTUALPROTECT)get_proc_by_hash(hKernel32, HASH_VIRTUALPROTECT);
    g_GetProcAddress = (LPGETPROCADDRESS)get_proc_by_hash(hKernel32, HASH_GETPROCADDRESS);
    g_LoadLibraryA = (LPLOADLIBRARYA)get_proc_by_hash(hKernel32, HASH_LOADLIBRARYA);
    g_FreeLibrary = (LPFREELIBRARY)get_proc_by_hash(hKernel32, HASH_FREELIBRARY);
    g_GetModuleHandleA = (LPGETMODULEHANDLEA)get_proc_by_hash(hKernel32, HASH_GETMODULEHANDLEA);
    g_ExitProcess = (LPEXITPROCESS)get_proc_by_hash(hKernel32, HASH_EXITPROCESS);
    g_GetLastError = (LPGETLASTERROR)get_proc_by_hash(hKernel32, HASH_GETLASTERROR);
    g_GetStdHandle = (LPGETSTDHANDLE)get_proc_by_hash(hKernel32, HASH_GETSTDHANDLE);
    g_WriteFile = (LPWRITEFILE)get_proc_by_hash(hKernel32, HASH_WRITEFILE);
    g_CreateFileA = (LPCREATEFILEA)get_proc_by_hash(hKernel32, HASH_CREATEFILEA);
    g_ReadFile = (LPREADFILE)get_proc_by_hash(hKernel32, HASH_READFILE);
    g_CloseHandle = (LPCLOSEHANDLE)get_proc_by_hash(hKernel32, HASH_CLOSEHANDLE);
    g_GetFileSize = (LPGETFILESIZE)get_proc_by_hash(hKernel32, HASH_GETFILESIZE);
    g_SetFilePointer = (LPSETFILEPOINTER)get_proc_by_hash(hKernel32, HASH_SETFILEPOINTER);
    g_GetModuleFileNameA = (LPGETMODULEFILENAMEA)get_proc_by_hash(hKernel32, HASH_GETMODULEFILENAMEA);

    return (g_VirtualAlloc && g_GetProcAddress && g_CreateFileA && g_ReadFile);
}
