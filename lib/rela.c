#include <stdint.h>

#include "rela.h"

uint32_t ELF64_R_TYPE(uint64_t r_info) {
    return (uint32_t)(r_info & 0xffffffff);
}

uint32_t ELF64_R_SYM(uint64_t r_info) {
    return (uint32_t)(r_info >> 32);
}

uint64_t ELF64_R_INFO(uint32_t sym, uint32_t type) {
    return ((uint64_t)sym << 32) | (uint64_t)type;
}

int rela_type_supported(uint32_t type) {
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

void rela_apply(uint64_t *target, uint32_t type,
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
