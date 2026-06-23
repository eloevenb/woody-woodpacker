/**
 * stage_win_internal.h - Internal shared definitions for Windows stage loaders
 *
 * This header contains common structures, function prototypes, and global
 * variables shared between stage1_win and stage2_win modules.
 */

#ifndef STAGE_WIN_INTERNAL_H
#define STAGE_WIN_INTERNAL_H

#include <stdint.h>
#include <stddef.h>
#include "win_types.h"

/* ============================================================================
 * Magic strings and constants
 * ============================================================================ */

#define MANIFEST_MAGIC_STR     "piximani"
#define END_MARKER_MAGIC_STR   "pixiendm"

#define PE_DOS_MAGIC           0x5A4D
#define PE_SIGNATURE           0x00004550

#define HASH_KERNEL32          0x6DDB9555

/* API hashes */
#define HASH_VIRTUALALLOC       0x097BC257
#define HASH_VIRTUALFREE        0xE144A60E
#define HASH_VIRTUALPROTECT     0xE857500D
#define HASH_GETPROCADDRESS     0xDECFC1BF
#define HASH_LOADLIBRARYA       0xB7072FDB
#define HASH_FREELIBRARY        0x4AD9B11C
#define HASH_CREATEFILEA        0x687D20FA
#define HASH_READFILE           0x84D15061
#define HASH_CLOSEHANDLE        0xFDB928E7
#define HASH_GETFILESIZE        0x7B813820
#define HASH_SETFILEPOINTER     0x638D7292
#define HASH_GETMODULEHANDLEA   0xD908E1D8
#define HASH_GETMODULEFILENAMEA 0x206167AD
#define HASH_GETSTDHANDLE       0x9AB85B1C
#define HASH_WRITEFILE          0xF1D207D0
#define HASH_GETLASTERROR       0x29A4E14B
#define HASH_EXITPROCESS        0xD154167E

/* Relocation types */
#define IMAGE_REL_BASED_HIGHLOW 3
#define IMAGE_REL_BASED_DIR64   10

/* ============================================================================
 * Data structures
 * ============================================================================ */

typedef struct {
    uint64_t offset;
    uint64_t len;
} t_data_ref;

typedef struct {
    char magic[8];
    t_data_ref stage2;
    t_data_ref guest;
    uint64_t original_size;
    uint64_t entry_point;
    uint64_t phdr_offset;
    uint64_t phnum;
    uint64_t phdr_vaddr;
    uint64_t base_offset;
    uint64_t is_pie;
    uint64_t key_external;
    uint64_t algorithm;
    uint8_t key[32];
    uint8_t nonce[16];
    uint64_t key_size;
    uint64_t nonce_size;
} t_manifest;

typedef struct {
    char magic[8];
    uint64_t manifest_offset;
} t_end_marker;

typedef struct {
    uint32_t VirtualAddress;
    uint32_t Size;
} t_data_directory;

typedef struct {
    uint16_t Magic;
    uint8_t MajorLinkerVersion;
    uint8_t MinorLinkerVersion;
    uint32_t SizeOfCode;
    uint32_t SizeOfInitializedData;
    uint32_t SizeOfUninitializedData;
    uint32_t AddressOfEntryPoint;
    uint32_t BaseOfCode;
    uint32_t BaseOfData;
    uint32_t ImageBase32;
    uint64_t ImageBase64;
    uint32_t SectionAlignment;
    uint32_t FileAlignment;
    uint16_t MajorOperatingSystemVersion;
    uint16_t MinorOperatingSystemVersion;
    uint16_t MajorImageVersion;
    uint16_t MinorImageVersion;
    uint16_t MajorSubsystemVersion;
    uint16_t MinorSubsystemVersion;
    uint32_t Win32VersionValue;
    uint32_t SizeOfImage;
    uint32_t SizeOfHeaders;
    uint32_t CheckSum;
    uint16_t Subsystem;
    uint16_t DllCharacteristics;
    uint64_t SizeOfStackReserve;
    uint64_t SizeOfStackCommit;
    uint64_t SizeOfHeapReserve;
    uint64_t SizeOfHeapCommit;
    uint32_t LoaderFlags;
    uint32_t NumberOfRvaAndSizes;
    t_data_directory DataDirectory[16];
} t_optional_header_universal;

typedef struct {
    char Name[8];
    union {
        uint32_t PhysicalAddress;
        uint32_t VirtualSize;
    } Misc;
    uint32_t VirtualAddress;
    uint32_t SizeOfRawData;
    uint32_t PointerToRawData;
    uint32_t PointerToRelocations;
    uint32_t PointerToLinenumbers;
    uint16_t NumberOfRelocations;
    uint16_t NumberOfLinenumbers;
    uint32_t Characteristics;
} t_section_header;

/* Stage1 specific structures */
typedef struct {
    uint8_t *base_addr;
    uint64_t entry_point;
    uint32_t num_sections;
} t_loaded_stage2;

/* Stage2 specific structures */
typedef struct {
    uint8_t *base;
    uint64_t entry_point;
    uint64_t preferred_base;
    int is_64bit;
} t_loaded_guest;

#ifndef __MINGW32__
typedef struct {
    uint32_t OriginalFirstThunk;
    uint32_t TimeDateStamp;
    uint32_t ForwarderChain;
    uint32_t Name;
    uint32_t FirstThunk;
} IMAGE_IMPORT_DESCRIPTOR;

typedef struct {
    union {
        uint32_t Function;
        uint32_t Ordinal;
        uint64_t AddressOfData;
    } u1;
} IMAGE_THUNK_DATA32;

typedef struct {
    union {
        uint64_t Function;
        uint64_t Ordinal;
        uint64_t AddressOfData;
    } u1;
} IMAGE_THUNK_DATA64;

typedef struct {
    uint16_t Hint;
    char Name[1];
} IMAGE_IMPORT_BY_NAME;

typedef struct {
    uint32_t VirtualAddress;
    uint32_t SizeOfBlock;
} IMAGE_BASE_RELOCATION;

typedef void (*PIMAGE_TLS_CALLBACK)(void *DllHandle, uint32_t Reason, void *Reserved);

typedef struct {
    uint64_t StartAddressOfRawData;
    uint64_t EndAddressOfRawData;
    uint64_t AddressOfIndex;
    uint64_t AddressOfCallBacks;
    uint32_t SizeOfZeroFill;
    uint32_t Characteristics;
} IMAGE_TLS_DIRECTORY64;

typedef struct {
    uint32_t StartAddressOfRawData;
    uint32_t EndAddressOfRawData;
    uint32_t AddressOfIndex;
    uint32_t AddressOfCallBacks;
    uint32_t SizeOfZeroFill;
    uint32_t Characteristics;
} IMAGE_TLS_DIRECTORY32;

typedef struct {
    char Name[8];
    union {
        uint32_t PhysicalAddress;
        uint32_t VirtualSize;
    } Misc;
    uint32_t VirtualAddress;
    uint32_t SizeOfRawData;
    uint32_t PointerToRawData;
    uint32_t PointerToRelocations;
    uint32_t PointerToLinenumbers;
    uint16_t NumberOfRelocations;
    uint16_t NumberOfLinenumbers;
    uint32_t Characteristics;
} IMAGE_SECTION_HEADER;
#endif

/* ============================================================================
 * Global API function pointers (defined in each stage's main file)
 * ============================================================================ */

/* These are declared as extern and defined in the main stage files */
extern LPVIRTUALALLOC g_VirtualAlloc;
extern LPVIRTUALFREE g_VirtualFree;
extern LPVIRTUALPROTECT g_VirtualProtect;
extern LPGETPROCADDRESS g_GetProcAddress;
extern LPLOADLIBRARYA g_LoadLibraryA;
extern LPFREELIBRARY g_FreeLibrary;
extern LPCREATEFILEA g_CreateFileA;
extern LPREADFILE g_ReadFile;
extern LPCLOSEHANDLE g_CloseHandle;
extern LPGETFILESIZE g_GetFileSize;
extern LPSETFILEPOINTER g_SetFilePointer;
extern LPGETMODULEHANDLEA g_GetModuleHandleA;
extern LPGETMODULEFILENAMEA g_GetModuleFileNameA;
extern LPGETLASTERROR g_GetLastError;
extern LPGETSTDHANDLE g_GetStdHandle;
extern LPWRITEFILE g_WriteFile;
extern LPEXITPROCESS g_ExitProcess;

/* ============================================================================
 * Utility functions (utils.c)
 * ============================================================================ */

void *ft_memcpy(void *dest, const void *src, size_t n);
void *ft_memset(void *s, int c, size_t n);
int ft_memcmp(const void *s1, const void *s2, size_t n);
size_t ft_strlen(const char *s);
void write_error(const char *msg);

/* ============================================================================
 * Shared utility functions (used by both stages)
 * ============================================================================ */

/* djb2 hash for case-insensitive function name matching */
uint32_t hash_function_name(const char *name);

/* Get loaded module by hash of its name (uses PEB Ldr list) */
HMODULE get_module_by_hash(uint32_t hash);

/* Get exported function by hash from a PE module using its export directory */
FARPROC get_proc_by_hash(HMODULE hModule, uint32_t hash);

/* ============================================================================
 * API resolution functions (stage-specific resolution functions)
 * ============================================================================ */

/* Stage1 specific API resolution */
BOOL resolve_kernel32_apis(void);

/* Stage2 specific API resolution */
BOOL resolve_apis(void);

/* ============================================================================
 * PE loading functions (pe_loader.c) - Stage1
 * ============================================================================ */

BOOL load_stage2(uint8_t *stage2_data, size_t stage2_size, t_loaded_stage2 *loaded);

/* ============================================================================
 * Manifest finding functions (manifest_find.c) - Stage1
 * ============================================================================ */

BOOL set_file_pointer_64(HANDLE hFile, uint64_t offset);
BOOL find_manifest_ex(t_manifest *manifest, HANDLE *hFileOut, uint64_t *out_file_size);

/* ============================================================================
 * PE guest loading functions (pe_guest.c) - Stage2
 * ============================================================================ */

BOOL resolve_imports(uint8_t *image_base, uint8_t *optional_header,
                     uint16_t magic, t_data_directory *import_dir);
void apply_relocations(uint8_t *image_base, uintptr_t delta,
                      uint32_t reloc_rva, uint32_t reloc_size, int is_64bit);
void execute_tls_callbacks(uint8_t *image_base, uint32_t tls_rva,
                           int is_64bit, uint64_t preferred_base);
BOOL load_guest(uint8_t *guest_data, size_t guest_size,
                t_loaded_guest *loaded, uint64_t preferred_base);

/* ============================================================================
 * Decryption functions (decrypt.c) - Stage2
 * ============================================================================ */

uint8_t *decrypt_guest(uint8_t *encrypted_data, size_t encrypted_size,
                       const uint8_t *key, const uint8_t *nonce,
                       size_t original_size);

/* ============================================================================
 * Manifest finding (memory) - Stage2
 * ============================================================================ */

BOOL find_manifest(uint8_t *image_base, size_t image_size, t_manifest *manifest);

#endif /* STAGE_WIN_INTERNAL_H */
