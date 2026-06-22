#ifndef RELA_H
#define RELA_H

#include "elf.h"
#include <stdint.h>

/* x86_64 relocation types */
#define R_X86_64_NONE     0   /* No relocation */
#define R_X86_64_64       1   /* Direct 64-bit */
#define R_X86_64_PC32     2   /* PC-relative 32-bit */
#define R_X86_64_GOT32    3   /* 32-bit GOT entry */
#define R_X86_64_PLT32    4   /* 32-bit PLT entry */
#define R_X86_64_COPY     5   /* Copy symbol at runtime */
#define R_X86_64_GLOB_DAT 6   /* Create GOT entry */
#define R_X86_64_JUMP_SLOT 7 /* Create PLT entry */
#define R_X86_64_RELATIVE 8   /* Adjust by program base */
#define R_X86_64_GOTPCREL 9   /* 32-bit PC-relative GOT entry */
#define R_X86_64_32       10  /* Direct 32-bit */
#define R_X86_64_32S      11  /* Direct 32-bit signed */
#define R_X86_64_16       12  /* Direct 16-bit */
#define R_X86_64_PC16     13  /* PC-relative 16-bit */
#define R_X86_64_8        14  /* Direct 8-bit */
#define R_X86_64_PC8      15  /* PC-relative 8-bit */
#define R_X86_64_PC64     24  /* PC-relative 64-bit */
#define R_X86_64_GOT64    26  /* 64-bit GOT entry offset */
#define R_X86_64_GOTPCREL64 27 /* 64-bit PC-relative GOT entry */
#define R_X86_64_GOTPLT64 28  /* 64-bit GOT entry offset for PLT */
#define R_X86_64_PLTOFF64 29  /* 64-bit GOT-relative PLT offset */

/* TLS (Thread-Local Storage) relocations */
#define R_X86_64_DTPMOD64   37  /* ID of module containing symbol (dynamic TLS) */
#define R_X86_64_DTPOFF64   38  /* Offset in TLS block */
#define R_X86_64_TPOFF64    39  /* Offset in static TLS block */
#define R_X86_64_TLSGD      41  /* TLS General Dynamic */
#define R_X86_64_TLSLD      42  /* TLS Local Dynamic */
#define R_X86_64_DTPOFF32   45  /* 32-bit offset in TLS block */

/* Get relocation type from r_info */
static inline uint32_t ELF64_R_TYPE(uint64_t r_info) {
    return (uint32_t)(r_info & 0xffffffff);
}

/* Get symbol table index from r_info */
static inline uint32_t ELF64_R_SYM(uint64_t r_info) {
    return (uint32_t)(r_info >> 32);
}

/* Make r_info from symbol and type */
static inline uint64_t ELF64_R_INFO(uint32_t sym, uint32_t type) {
    return ((uint64_t)sym << 32) | (uint64_t)type;
}

/* Check if relocation type is supported for our simple loader */
static inline int rela_type_supported(uint32_t type) {
    /* Basic relocations */
    if (type == R_X86_64_64 ||
        type == R_X86_64_GLOB_DAT ||
        type == R_X86_64_JUMP_SLOT ||
        type == R_X86_64_RELATIVE)
        return (1);

    /* TLS relocations - recognized but require TLS initialization for full support */
    if (type == R_X86_64_DTPMOD64 ||
        type == R_X86_64_DTPOFF64 ||
        type == R_X86_64_TPOFF64 ||
        type == R_X86_64_TLSGD ||
        type == R_X86_64_TLSLD ||
        type == R_X86_64_DTPOFF32)
        return (1);

    return (0);
}

/* Apply a single relocation
 *
 * target: pointer to the memory location to patch
 * type: relocation type
 * sym_value: symbol value (from symbol table)
 * base_offset: base address where object is mapped
 * addend: relocation addend
 */
static inline void rela_apply(uint64_t *target, uint32_t type,
                               uint64_t sym_value, uint64_t base_offset,
                               int64_t addend) {
    uint64_t value;

    switch (type) {
    case R_X86_64_64:
    case R_X86_64_GLOB_DAT:
    case R_X86_64_JUMP_SLOT:
        /* S + A + B: Symbol + Addend + Base */
        value = sym_value + addend + base_offset;
        break;
    case R_X86_64_RELATIVE:
        /* B + A: Base + Addend */
        value = base_offset + addend;
        break;

    /* TLS relocations - minimal support */
    case R_X86_64_DTPMOD64:
        /* Module ID for TLS - main executable is module 1 */
        /* Full TLS support requires arch_prctl and thread pointer setup */
        value = 1;
        break;
    case R_X86_64_DTPOFF64:
        /* Offset in dynamic TLS block */
        value = sym_value + addend;
        break;
    case R_X86_64_TPOFF64:
        /* Offset in static TLS block */
        value = sym_value + addend;
        break;
    case R_X86_64_DTPOFF32:
        /* 32-bit offset in TLS block */
        *(uint32_t *)target = (uint32_t)(sym_value + addend);
        return;

    default:
        /* Unknown type - don't apply */
        return;
    }

    *target = value;
}

#endif /* RELA_H */
