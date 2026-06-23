/* ============================================================================
 * Portable Executable (PE) Format Definitions
 *
 * This header defines the PE/PE32+ format structures for Windows executables.
 * Currently defined for future use when PE support is implemented.
 *
 * PE File Structure:
 *   [DOS Header] [DOS Stub] [PE Signature] [COFF Header] [Optional Header]
 *   [Section Headers] [Sections]
 *
 * Reference: Microsoft PE and COFF Specification
 * ============================================================================ */

#ifndef PE_H
#define PE_H

#include <stddef.h>
#include <stdint.h>

/* ============================================================================
 * DOS Header (64 bytes, legacy from MS-DOS)
 * ============================================================================ */

#define PE_DOS_MAGIC 0x5A4D  /* "MZ" */
#define PE_SIGNATURE 0x00004550  /* "PE\0\0" */

typedef struct {
    uint16_t e_magic;       /* Magic number (MZ) */
    uint16_t e_cblp;        /* Bytes on last page of file */
    uint16_t e_cp;          /* Pages in file */
    uint16_t e_crlc;        /* Relocations */
    uint16_t e_cparhdr;     /* Size of header in paragraphs */
    uint16_t e_minalloc;    /* Minimum extra paragraphs needed */
    uint16_t e_maxalloc;    /* Maximum extra paragraphs needed */
    uint16_t e_ss;          /* Initial (relative) SS value */
    uint16_t e_sp;          /* Initial SP value */
    uint16_t e_csum;        /* Checksum */
    uint16_t e_ip;          /* Initial IP value */
    uint16_t e_cs;          /* Initial (relative) CS value */
    uint16_t e_lfarlc;      /* File address of relocation table */
    uint16_t e_ovno;        /* Overlay number */
    uint16_t e_res[4];      /* Reserved words */
    uint16_t e_oemid;       /* OEM identifier */
    uint16_t e_oeminfo;     /* OEM information */
    uint16_t e_res2[10];    /* Reserved words */
    uint32_t e_lfanew;      /* File address of new exe header (PE header) */
} t_pe_dos_header;

/* ============================================================================
 * COFF File Header (20 bytes)
 * ============================================================================ */

/* Machine types */
#define PE_MACHINE_I386         0x014c  /* x86 */
#define PE_MACHINE_AMD64        0x8664  /* x64 */
#define PE_MACHINE_ARM          0x01c0  /* ARM Little-Endian */
#define PE_MACHINE_ARM64        0xaa64  /* ARM64 Little-Endian */

/* Characteristics flags */
#define PE_CHAR_RELOCS_STRIPPED     0x0001
#define PE_CHAR_EXECUTABLE_IMAGE    0x0002
#define PE_CHAR_LINE_NUMS_STRIPPED  0x0004
#define PE_CHAR_LOCAL_SYMS_STRIPPED 0x0008
#define PE_CHAR_AGGRESSIVE_WS_TRIM  0x0010
#define PE_CHAR_LARGE_ADDRESS_AWARE 0x0020
#define PE_CHAR_BYTES_REVERSED_LO   0x0080
#define PE_CHAR_32BIT_MACHINE       0x0100
#define PE_CHAR_DEBUG_STRIPPED      0x0200
#define PE_CHAR_REMOVABLE_RUN_FROM_SWAP 0x0400
#define PE_CHAR_NET_RUN_FROM_SWAP   0x0800
#define PE_CHAR_SYSTEM              0x1000
#define PE_CHAR_DLL                 0x2000
#define PE_CHAR_UP_SYSTEM_ONLY      0x4000
#define PE_CHAR_BYTES_REVERSED_HI   0x8000

typedef struct {
    uint16_t Machine;           /* Machine type */
    uint16_t NumberOfSections;  /* Number of sections */
    uint32_t TimeDateStamp;     /* Time stamp */
    uint32_t PointerToSymbolTable; /* Symbol table offset */
    uint32_t NumberOfSymbols;   /* Number of symbols */
    uint16_t SizeOfOptionalHeader; /* Size of optional header */
    uint16_t Characteristics;   /* Characteristics */
} t_pe_coff_header;

/* ============================================================================
 * Optional Header Magic Numbers
 * ============================================================================ */

#define PE_OPT_MAGIC_PE32       0x10b   /* PE32 (32-bit) */
#define PE_OPT_MAGIC_PE32_PLUS  0x20b   /* PE32+ (64-bit) */
#define PE_OPT_MAGIC_ROM        0x107   /* ROM image */

/* ============================================================================
 * Data Directory Indices
 * ============================================================================ */

#define PE_DD_EXPORT            0       /* Export table */
#define PE_DD_IMPORT            1       /* Import table */
#define PE_DD_RESOURCE          2       /* Resource table */
#define PE_DD_EXCEPTION         3       /* Exception table */
#define PE_DD_SECURITY          4       /* Certificate table */
#define PE_DD_BASERELOC         5       /* Base relocation table */
#define PE_DD_DEBUG             6       /* Debug */
#define PE_DD_ARCHITECTURE      7       /* Architecture */
#define PE_DD_GLOBALPTR         8       /* Global pointer */
#define PE_DD_TLS               9       /* TLS table */
#define PE_DD_LOAD_CONFIG       10      /* Load config table */
#define PE_DD_BOUND_IMPORT      11      /* Bound import */
#define PE_DD_IAT               12      /* Import address table */
#define PE_DD_DELAY_IMPORT      13      /* Delay import descriptor */
#define PE_DD_COM_DESCRIPTOR    14      /* COM descriptor */
#define PE_DD_RESERVED          15      /* Reserved */
#define PE_DD_NUMBER            16      /* Number of data directories */

/* Data directory entry */
typedef struct {
    uint32_t VirtualAddress;    /* RVA of table */
    uint32_t Size;              /* Size of table */
} t_pe_data_directory;

/* ============================================================================
 * Optional Header - PE32 (32-bit) Version
 * ============================================================================ */

/* Subsystem values */
#define PE_SUBSYSTEM_UNKNOWN    0
#define PE_SUBSYSTEM_NATIVE     1
#define PE_SUBSYSTEM_WINDOWS_GUI    2
#define PE_SUBSYSTEM_WINDOWS_CUI    3
#define PE_SUBSYSTEM_POSIX_CUI      7
#define PE_SUBSYSTEM_WINDOWS_CE_GUI  9
#define PE_SUBSYSTEM_EFI_APPLICATION 10
#define PE_SUBSYSTEM_EFI_BOOT_SERVICE_DRIVER 11
#define PE_SUBSYSTEM_EFI_RUNTIME_DRIVER 12
#define PE_SUBSYSTEM_EFI_ROM    13
#define PE_SUBSYSTEM_XBOX       14
#define PE_SUBSYSTEM_WINDOWS_BOOT_APPLICATION 16

/* DLL characteristics */
#define PE_DLLCHAR_HIGH_ENTROPY_VA      0x0020
#define PE_DLLCHAR_DYNAMIC_BASE         0x0040  /* ASLR */
#define PE_DLLCHAR_FORCE_INTEGRITY      0x0080
#define PE_DLLCHAR_NX_COMPAT            0x0100  /* DEP */
#define PE_DLLCHAR_NO_ISOLATION         0x0200
#define PE_DLLCHAR_NO_SEH               0x0400
#define PE_DLLCHAR_NO_BIND              0x0800
#define PE_DLLCHAR_APPCONTAINER         0x1000
#define PE_DLLCHAR_WDM_DRIVER           0x2000
#define PE_DLLCHAR_GUARD_CF             0x4000
#define PE_DLLCHAR_TERMINAL_SERVER_AWARE 0x8000

typedef struct {
    /* Standard fields */
    uint16_t Magic;             /* 0x10b for PE32 */
    uint8_t MajorLinkerVersion;
    uint8_t MinorLinkerVersion;
    uint32_t SizeOfCode;
    uint32_t SizeOfInitializedData;
    uint32_t SizeOfUninitializedData;
    uint32_t AddressOfEntryPoint;   /* Entry point RVA */
    uint32_t BaseOfCode;
    uint32_t BaseOfData;

    /* Windows-specific fields */
    uint32_t ImageBase;         /* Preferred load address */
    uint32_t SectionAlignment;  /* Alignment in memory */
    uint32_t FileAlignment;     /* Alignment in file */
    uint16_t MajorOperatingSystemVersion;
    uint16_t MinorOperatingSystemVersion;
    uint16_t MajorImageVersion;
    uint16_t MinorImageVersion;
    uint16_t MajorSubsystemVersion;
    uint16_t MinorSubsystemVersion;
    uint32_t Win32VersionValue;
    uint32_t SizeOfImage;       /* Size of image in memory */
    uint32_t SizeOfHeaders;     /* Size of headers in file */
    uint32_t CheckSum;
    uint16_t Subsystem;         /* Subsystem type */
    uint16_t DllCharacteristics;/* DLL characteristics */
    uint32_t SizeOfStackReserve;
    uint32_t SizeOfStackCommit;
    uint32_t SizeOfHeapReserve;
    uint32_t SizeOfHeapCommit;
    uint32_t LoaderFlags;
    uint32_t NumberOfRvaAndSizes; /* Number of data directory entries */

    /* Data directories */
    t_pe_data_directory DataDirectory[PE_DD_NUMBER];
} t_pe32_optional_header;

/* ============================================================================
 * Optional Header - PE32+ (64-bit) Version
 * ============================================================================ */

typedef struct {
    /* Standard fields */
    uint16_t Magic;             /* 0x20b for PE32+ */
    uint8_t MajorLinkerVersion;
    uint8_t MinorLinkerVersion;
    uint32_t SizeOfCode;
    uint32_t SizeOfInitializedData;
    uint32_t SizeOfUninitializedData;
    uint32_t AddressOfEntryPoint;   /* Entry point RVA */
    uint32_t BaseOfCode;

    /* Windows-specific fields */
    uint64_t ImageBase;         /* Preferred load address (64-bit) */
    uint32_t SectionAlignment;  /* Alignment in memory */
    uint32_t FileAlignment;     /* Alignment in file */
    uint16_t MajorOperatingSystemVersion;
    uint16_t MinorOperatingSystemVersion;
    uint16_t MajorImageVersion;
    uint16_t MinorImageVersion;
    uint16_t MajorSubsystemVersion;
    uint16_t MinorSubsystemVersion;
    uint32_t Win32VersionValue;
    uint32_t SizeOfImage;       /* Size of image in memory */
    uint32_t SizeOfHeaders;     /* Size of headers in file */
    uint32_t CheckSum;
    uint16_t Subsystem;         /* Subsystem type */
    uint16_t DllCharacteristics;/* DLL characteristics */
    uint64_t SizeOfStackReserve;
    uint64_t SizeOfStackCommit;
    uint64_t SizeOfHeapReserve;
    uint64_t SizeOfHeapCommit;
    uint32_t LoaderFlags;
    uint32_t NumberOfRvaAndSizes; /* Number of data directory entries */

    /* Data directories */
    t_pe_data_directory DataDirectory[PE_DD_NUMBER];
} t_pe64_optional_header;

/* ============================================================================
 * Section Header (40 bytes)
 * ============================================================================ */

#define PE_SECTION_NAME_SIZE    8

/* Section characteristics */
#define PE_SCN_TYPE_NO_PAD          0x00000008
#define PE_SCN_CNT_CODE             0x00000020
#define PE_SCN_CNT_INITIALIZED_DATA 0x00000040
#define PE_SCN_CNT_UNINITIALIZED_DATA 0x00000080
#define PE_SCN_LNK_OTHER            0x00000100
#define PE_SCN_LNK_INFO             0x00000200
#define PE_SCN_LNK_REMOVE           0x00000800
#define PE_SCN_LNK_COMDAT           0x00001000
#define PE_SCN_NO_DEFER_SPEC_EXC    0x00004000
#define PE_SCN_GPREL                0x00008000
#define PE_SCN_MEM_PURGEABLE        0x00020000
#define PE_SCN_MEM_LOCKED           0x00040000
#define PE_SCN_MEM_PRELOAD          0x00080000
#define PE_SCN_ALIGN_1BYTES         0x00100000
#define PE_SCN_ALIGN_2BYTES         0x00200000
#define PE_SCN_ALIGN_4BYTES         0x00300000
#define PE_SCN_ALIGN_8BYTES         0x00400000
#define PE_SCN_ALIGN_16BYTES        0x00500000
#define PE_SCN_ALIGN_32BYTES        0x00600000
#define PE_SCN_ALIGN_64BYTES        0x00700000
#define PE_SCN_ALIGN_128BYTES       0x00800000
#define PE_SCN_ALIGN_256BYTES       0x00900000
#define PE_SCN_ALIGN_512BYTES       0x00A00000
#define PE_SCN_ALIGN_1024BYTES      0x00B00000
#define PE_SCN_ALIGN_2048BYTES      0x00C00000
#define PE_SCN_ALIGN_4096BYTES      0x00D00000
#define PE_SCN_ALIGN_8192BYTES      0x00E00000
#define PE_SCN_ALIGN_MASK           0x00F00000
#define PE_SCN_LNK_NRELOC_OVFL      0x01000000
#define PE_SCN_MEM_DISCARDABLE      0x02000000
#define PE_SCN_MEM_NOT_CACHED       0x04000000
#define PE_SCN_MEM_NOT_PAGED        0x08000000
#define PE_SCN_MEM_SHARED           0x10000000
#define PE_SCN_MEM_EXECUTE          0x20000000
#define PE_SCN_MEM_READ             0x40000000
#define PE_SCN_MEM_WRITE            0x80000000

typedef struct {
    char Name[PE_SECTION_NAME_SIZE];    /* Section name */
    union {
        uint32_t PhysicalAddress;
        uint32_t VirtualSize;
    } Misc;
    uint32_t VirtualAddress;    /* RVA of section */
    uint32_t SizeOfRawData;     /* Size in file */
    uint32_t PointerToRawData;  /* Offset in file */
    uint32_t PointerToRelocations;
    uint32_t PointerToLinenumbers;
    uint16_t NumberOfRelocations;
    uint16_t NumberOfLinenumbers;
    uint32_t Characteristics; /* Section characteristics */
} t_pe_section_header;

/* ============================================================================
 * Combined NT Headers
 * ============================================================================ */

typedef struct {
    uint32_t Signature;         /* PE\0\0 */
    t_pe_coff_header FileHeader;
    /* Optional header follows (variable size) */
} t_pe_nt_headers_common;

typedef struct {
    uint32_t Signature;
    t_pe_coff_header FileHeader;
    t_pe32_optional_header OptionalHeader;
} t_pe32_nt_headers;

typedef struct {
    uint32_t Signature;
    t_pe_coff_header FileHeader;
    t_pe64_optional_header OptionalHeader;
} t_pe64_nt_headers;

/* ============================================================================
 * Base Relocation (for position-independent code)
 * ============================================================================ */

#define PE_REL_BASED_HIGHLOW      3   /* 32-bit relocation */
#define PE_REL_BASED_DIR64        10  /* 64-bit relocation */

#define PE_REL_ABSOLUTE         0
#define PE_REL_HIGH             1
#define PE_REL_LOW              2
#define PE_REL_HIGHADJ          4
#define PE_REL_MIPS_JMPADDR     5
#define PE_REL_SECTION          6
#define PE_REL_REL32            7
#define PE_REL_MIPS_JMPADDR16   9
#define PE_REL_HIGH3ADJ        11

#define PE_REL_HIGHLOW          PE_REL_BASED_HIGHLOW
#define PE_REL_DIR64            PE_REL_BASED_DIR64

typedef struct {
    uint32_t VirtualAddress;    /* RVA of relocation block */
    uint32_t SizeOfBlock;       /* Size of block */
    /* Followed by array of uint16_t relocation entries */
} t_pe_base_relocation_block;

/* ============================================================================
 * PE Format Helper Functions (for format abstraction layer)
 * ============================================================================ */

/* Check if data is a valid PE file */
static inline int pe_check_magic(const uint8_t *data, size_t size) {
    if (size < sizeof(t_pe_dos_header))
        return 0;
    t_pe_dos_header *dos = (t_pe_dos_header *)data;
    if (dos->e_magic != PE_DOS_MAGIC)
        return 0;
    if (dos->e_lfanew + sizeof(uint32_t) > size)
        return 0;
    uint32_t *pe_sig = (uint32_t *)(data + dos->e_lfanew);
    return (*pe_sig == PE_SIGNATURE);
}

/* Get pointer to NT headers */
static inline t_pe_nt_headers_common *pe_get_nt_headers(const uint8_t *data) {
    t_pe_dos_header *dos = (t_pe_dos_header *)data;
    return (t_pe_nt_headers_common *)(data + dos->e_lfanew);
}

/* Check if PE is 64-bit */
static inline int pe_is_64bit(const uint8_t *data) {
    t_pe_nt_headers_common *nt = pe_get_nt_headers(data);
    uint16_t *magic = (uint16_t *)((uint8_t *)nt + sizeof(t_pe_nt_headers_common));
    return (*magic == PE_OPT_MAGIC_PE32_PLUS);
}

/* Get section headers */
static inline t_pe_section_header *pe_get_section_headers(const uint8_t *data) {
    t_pe_nt_headers_common *nt = pe_get_nt_headers(data);
    uint16_t opt_header_size = nt->FileHeader.SizeOfOptionalHeader;
    return (t_pe_section_header *)((uint8_t *)nt +
                                   sizeof(t_pe_nt_headers_common) +
                                   opt_header_size);
}

/* Protection flags from section characteristics */
static inline int pe_prot_from_section(uint32_t characteristics) {
    int prot = 0;
    if (characteristics & PE_SCN_MEM_READ)
        prot |= 0x1;  /* PROT_READ */
    if (characteristics & PE_SCN_MEM_WRITE)
        prot |= 0x2;  /* PROT_WRITE */
    if (characteristics & PE_SCN_MEM_EXECUTE)
        prot |= 0x4;  /* PROT_EXEC */
    return prot;
}

#endif /* PE_H */
