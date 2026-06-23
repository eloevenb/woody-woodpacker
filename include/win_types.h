/* ============================================================================
 * Windows Type Definitions for MinGW Cross-Compilation
 *
 * This header provides Windows-specific types and constants for building
 * Windows executables from Linux using MinGW cross-compiler.
 *
 * When compiling with MinGW, we use its native Windows types from windows.h
 * For other compilers, we define minimal types needed for the loaders.
 * ============================================================================ */

#ifndef WIN_TYPES_H
#define WIN_TYPES_H

#include <stdint.h>
#include <stddef.h>

/* ============================================================================
 * MinGW: Use native Windows headers for basic types
 * ============================================================================ */

#ifdef __MINGW32__
#include <windows.h>
#include <winnt.h>

/* MinGW defines the calling convention macros differently */
#ifndef WINAPI
#define WINAPI __stdcall
#endif

/* ============================================================================
 * Non-MinGW: Define minimal Windows types ourselves
 * ============================================================================ */
#else /* !__MINGW32__ */

/* Integer types */
typedef uint8_t     BYTE;
typedef uint8_t     UCHAR;
typedef uint16_t    WORD;
typedef uint32_t    DWORD;
typedef uint64_t    DWORDLONG;
#ifdef __MINGW32__
typedef long        LONG;
#else
typedef int32_t     LONG;
#endif
typedef int64_t     LONGLONG;
typedef uint32_t    ULONG;
typedef uint64_t    ULONGLONG;

/* Boolean type */
typedef int32_t     BOOL;
#ifndef TRUE
#define TRUE        1
#endif
#ifndef FALSE
#define FALSE       0
#endif

/* Handle type - opaque pointer */
typedef void*       HANDLE;
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)

/* Size types */
typedef size_t      SIZE_T;
typedef intptr_t    SSIZE_T;

/* Character types */
typedef char        CHAR;
typedef uint16_t    WCHAR;

/* Pointer types */
typedef void*       LPVOID;
typedef const void* LPCVOID;
typedef BYTE*       LPBYTE;
typedef char*       LPSTR;
typedef const char* LPCSTR;
typedef WCHAR*      LPWSTR;
typedef const WCHAR* LPCWSTR;

/* ============================================================================
 * Windows Memory Protection Constants (non-MinGW only)
 * ============================================================================ */

#define PAGE_NOACCESS           0x01
#define PAGE_READONLY           0x02
#define PAGE_READWRITE          0x04
#define PAGE_WRITECOPY          0x08
#define PAGE_EXECUTE            0x10
#define PAGE_EXECUTE_READ       0x20
#define PAGE_EXECUTE_READWRITE  0x40
#define PAGE_EXECUTE_WRITECOPY  0x80

/* Memory allocation types */
#define MEM_COMMIT              0x1000
#define MEM_RESERVE             0x2000
#define MEM_RELEASE             0x8000
#define MEM_FREE                0x10000
#define MEM_PRIVATE             0x20000
#define MEM_MAPPED              0x40000

#define MEM_TOP_DOWN            0x00100000

/* ============================================================================
 * Windows File Access Constants (non-MinGW only)
 * ============================================================================ */

#define GENERIC_READ            0x80000000
#define GENERIC_WRITE           0x40000000
#define GENERIC_EXECUTE         0x20000000
#define GENERIC_ALL             0x10000000

#define FILE_SHARE_READ         0x00000001
#define FILE_SHARE_WRITE        0x00000002
#define FILE_SHARE_DELETE       0x00000004

#define CREATE_NEW              1
#define CREATE_ALWAYS           2
#define OPEN_EXISTING           3
#define OPEN_ALWAYS             4
#define TRUNCATE_EXISTING       5

#define FILE_ATTRIBUTE_NORMAL   0x00000080
#define FILE_ATTRIBUTE_READONLY 0x00000001

/* ============================================================================
 * Windows Standard Handles (non-MinGW only)
 * ============================================================================ */

#define STD_INPUT_HANDLE        ((DWORD)-10)
#define STD_OUTPUT_HANDLE       ((DWORD)-11)
#define STD_ERROR_HANDLE        ((DWORD)-12)

/* ============================================================================
 * Windows Return Codes (non-MinGW only)
 * ============================================================================ */

#define ERROR_SUCCESS           0
#define NO_ERROR                0
#define ERROR_FILE_NOT_FOUND    2
#define ERROR_ACCESS_DENIED     5
#define ERROR_NOT_ENOUGH_MEMORY 8
#define ERROR_INVALID_PARAMETER 87
#define INVALID_FILE_SIZE       ((DWORD)-1)
#define INVALID_SET_FILE_POINTER ((DWORD)-1)

/* File pointer move methods */
#define FILE_BEGIN              0
#define FILE_CURRENT            1
#define FILE_END                2

/* Path length */
#define MAX_PATH                260

/* ============================================================================
 * Windows Calling Conventions (non-MinGW only)
 * ============================================================================ */

#ifdef __x86_64__
    #define WINAPI
    #define APIENTRY
    #define CALLBACK
#else
    #define WINAPI __attribute__((stdcall))
    #define APIENTRY __attribute__((stdcall))
    #define CALLBACK __attribute__((stdcall))
#endif

#endif /* __MINGW32__ */

/* ============================================================================
 * Pointer types that may be needed by both MinGW and non-MinGW
 * ============================================================================ */

#ifndef __MINGW32__
#ifndef PLONG
typedef int32_t* PLONG;
#endif
#endif

/* ============================================================================
 * Module handle type - MinGW already provides HMODULE and FARPROC
 * ============================================================================ */

#ifndef __MINGW32__
typedef void* HMODULE;
typedef void* FARPROC;
#endif

typedef uint32_t UINT;

/* ============================================================================
 * API Function Pointer Types (needed for both MinGW and non-MinGW)
 * These define the types for function pointers we resolve dynamically
 * ============================================================================ */

/* VirtualAlloc/VirtualFree */
typedef LPVOID (WINAPI *LPVIRTUALALLOC)(
    LPVOID lpAddress,
    SIZE_T dwSize,
    DWORD flAllocationType,
    DWORD flProtect
);

typedef BOOL (WINAPI *LPVIRTUALFREE)(
    LPVOID lpAddress,
    SIZE_T dwSize,
    DWORD dwFreeType
);

typedef BOOL (WINAPI *LPVIRTUALPROTECT)(
    LPVOID lpAddress,
    SIZE_T dwSize,
    DWORD flNewProtect,
    DWORD *lpflOldProtect
);

/* Heap functions */
typedef HANDLE (WINAPI *LPGETPROCESSHEAP)(void);

typedef LPVOID (WINAPI *LPHEAPALLOC)(
    HANDLE hHeap,
    DWORD dwFlags,
    SIZE_T dwBytes
);

typedef BOOL (WINAPI *LPHEAPFREE)(
    HANDLE hHeap,
    DWORD dwFlags,
    LPVOID lpMem
);

/* File functions */
typedef HANDLE (WINAPI *LPCREATEFILEA)(
    LPCSTR lpFileName,
    DWORD dwDesiredAccess,
    DWORD dwShareMode,
    void* lpSecurityAttributes,
    DWORD dwCreationDisposition,
    DWORD dwFlagsAndAttributes,
    HANDLE hTemplateFile
);

typedef BOOL (WINAPI *LPREADFILE)(
    HANDLE hFile,
    LPVOID lpBuffer,
    DWORD nNumberOfBytesToRead,
    DWORD* lpNumberOfBytesRead,
    void* lpOverlapped
);

typedef BOOL (WINAPI *LPWRITEFILE)(
    HANDLE hFile,
    LPCVOID lpBuffer,
    DWORD nNumberOfBytesToWrite,
    DWORD* lpNumberOfBytesWritten,
    void* lpOverlapped
);

typedef BOOL (WINAPI *LPCLOSEHANDLE)(HANDLE hObject);

typedef DWORD (WINAPI *LPGETFILESIZE)(
    HANDLE hFile,
    DWORD* lpFileSizeHigh
);

typedef DWORD (WINAPI *LPSETFILEPOINTER)(
    HANDLE hFile,
    LONG lDistanceToMove,
    PLONG lpDistanceToMoveHigh,
    DWORD dwMoveMethod
);

typedef HANDLE (WINAPI *LPGETSTDHANDLE)(DWORD nStdHandle);

/* Module functions */
typedef HMODULE (WINAPI *LPGETMODULEHANDLEA)(LPCSTR lpModuleName);
typedef DWORD (WINAPI *LPGETMODULEFILENAMEA)(HMODULE hModule, LPSTR lpFilename, DWORD nSize);
typedef FARPROC (WINAPI *LPGETPROCADDRESS)(HMODULE hModule, LPCSTR lpProcName);
typedef HMODULE (WINAPI *LPLOADLIBRARYA)(LPCSTR lpLibFileName);
typedef BOOL (WINAPI *LPFREELIBRARY)(HMODULE hModule);

/* Process/Thread functions */
typedef void (WINAPI *LPEXITPROCESS)(UINT uExitCode);
typedef DWORD (WINAPI *LPGETLASTERROR)(void);

/* String types */
typedef int (WINAPI *LPLSTRLENA)(LPCSTR lpString);
typedef int (WINAPI *LPLSTRLENW)(LPCWSTR lpString);

/* ============================================================================
 * PEB/TEB structures for finding kernel32.dll (needed for both MinGW and non-MinGW)
 * These are internal Windows structures not fully documented in standard headers
 * ============================================================================ */

/* For MinGW, we use a prefix to avoid conflicts with system headers */
#ifdef __MINGW32__
#define WW_PREFIX(name) WW_##name
#else
#define WW_PREFIX(name) name
#endif

/* LIST_ENTRY structure - avoid conflict with MinGW winnt.h */
#ifndef _WW_LIST_ENTRY_DEFINED
#define _WW_LIST_ENTRY_DEFINED
typedef struct _WW_LIST_ENTRY {
    struct _WW_LIST_ENTRY *Flink;
    struct _WW_LIST_ENTRY *Blink;
} WW_LIST_ENTRY, *PWW_LIST_ENTRY;
#endif

/* UNICODE_STRING */
typedef struct _WW_UNICODE_STRING {
    WORD Length;
    WORD MaximumLength;
    WCHAR* Buffer;
} WW_UNICODE_STRING, *PWW_UNICODE_STRING;

/* LDR_DATA_TABLE_ENTRY - describes a loaded module */
typedef struct _WW_LDR_DATA_TABLE_ENTRY {
    WW_LIST_ENTRY InLoadOrderLinks;
    WW_LIST_ENTRY InMemoryOrderLinks;
    WW_LIST_ENTRY InInitializationOrderLinks;
    void* DllBase;
    void* EntryPoint;
    ULONG SizeOfImage;
    WW_UNICODE_STRING FullDllName;
    WW_UNICODE_STRING BaseDllName;
} WW_LDR_DATA_TABLE_ENTRY, *PWW_LDR_DATA_TABLE_ENTRY;

/* PEB_LDR_DATA */
typedef struct _WW_PEB_LDR_DATA {
    ULONG Length;
    UCHAR Initialized;
    HANDLE SsHandle;
    WW_LIST_ENTRY InLoadOrderModuleList;
    WW_LIST_ENTRY InMemoryOrderModuleList;
    WW_LIST_ENTRY InInitializationOrderModuleList;
    void* EntryInProgress;
    UCHAR ShutdownInProgress;
    HANDLE ShutdownThreadId;
} WW_PEB_LDR_DATA, *PWW_PEB_LDR_DATA;

/* PEB - Process Environment Block */
typedef struct _WW_PEB {
    UCHAR InheritedAddressSpace;
    UCHAR ReadImageFileExecOptions;
    UCHAR BeingDebugged;
    UCHAR BitField;
    HANDLE Mutant;
    void* ImageBaseAddress;
    PWW_PEB_LDR_DATA Ldr;
} WW_PEB, *PWW_PEB;

/* TEB - Thread Environment Block */
typedef struct _WW_TEB {
    void* Reserved1[12];
    PWW_PEB ProcessEnvironmentBlock;
} WW_TEB, *PWW_TEB;

/* Get TEB/PEB via inline assembly or intrinsics */
#ifdef __x86_64__
/* x64: GS segment register points to TEB */
static inline PWW_TEB WW_NtCurrentTeb(void) {
    PWW_TEB teb;
    __asm__ volatile (
        "movq %%gs:0x30, %0"
        : "=r" (teb)
    );
    return teb;
}
#else
/* x86: FS segment register points to TEB */
static inline PWW_TEB WW_NtCurrentTeb(void) {
    PWW_TEB teb;
    __asm__ volatile (
        "movl %%fs:0x18, %0"
        : "=r" (teb)
    );
    return teb;
}
#endif

/* Get PEB */
#define WW_NtCurrentPeb() (WW_NtCurrentTeb()->ProcessEnvironmentBlock)

/* ============================================================================
 * Backwards compatibility macros
 * ============================================================================ */

#ifndef __MINGW32__
/* For non-MinGW, provide the standard names */
#define LIST_ENTRY WW_LIST_ENTRY
#define PLIST_ENTRY PWW_LIST_ENTRY
#define UNICODE_STRING WW_UNICODE_STRING
#define PUNICODE_STRING PWW_UNICODE_STRING
#define PEB WW_PEB
#define PPEB PWW_PEB
#define TEB WW_TEB
#define PTEB PWW_TEB
#define NtCurrentTeb WW_NtCurrentTeb
#define NtCurrentPeb WW_NtCurrentPeb
#endif

/* String comparison helpers */
static inline int win_strcmp(const char *s1, const char *s2) {
    while (*s1 && *s2) {
        char c1 = (*s1 >= 'A' && *s1 <= 'Z') ? (*s1 + 32) : *s1;
        char c2 = (*s2 >= 'A' && *s2 <= 'Z') ? (*s2 + 32) : *s2;
        if (c1 != c2)
            return c1 - c2;
        s1++;
        s2++;
    }
    return (unsigned char)*s1 - (unsigned char)*s2;
}

static inline int win_strncmp(const char *s1, const char *s2, size_t n) {
    while (n && *s1 && *s2) {
        char c1 = (*s1 >= 'A' && *s1 <= 'Z') ? (*s1 + 32) : *s1;
        char c2 = (*s2 >= 'A' && *s2 <= 'Z') ? (*s2 + 32) : *s2;
        if (c1 != c2)
            return c1 - c2;
        s1++;
        s2++;
        n--;
    }
    return n ? (unsigned char)*s1 - (unsigned char)*s2 : 0;
}

static inline size_t win_strlen(const char *s) {
    size_t len = 0;
    while (s[len])
        len++;
    return len;
}

#endif /* WIN_TYPES_H */
