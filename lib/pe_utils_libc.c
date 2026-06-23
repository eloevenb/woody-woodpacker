/* ============================================================================
 * PE Utility Functions for Packer (libc version)
 *
 * These are the PE helper functions needed by the packer, without
 * Windows-specific dependencies.
 * ============================================================================ */

#include <stdint.h>
#include <stddef.h>
#include "../include/pe.h"

int pe_check_magic(const uint8_t *data, size_t size) {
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

t_pe_nt_headers_common *pe_get_nt_headers(const uint8_t *data) {
    t_pe_dos_header *dos = (t_pe_dos_header *)data;
    return (t_pe_nt_headers_common *)(data + dos->e_lfanew);
}

int pe_is_64bit(const uint8_t *data) {
    t_pe_nt_headers_common *nt = pe_get_nt_headers(data);
    uint16_t *magic = (uint16_t *)((uint8_t *)nt + sizeof(t_pe_nt_headers_common));
    return (*magic == PE_OPT_MAGIC_PE32_PLUS);
}

t_pe_section_header *pe_get_section_headers(const uint8_t *data) {
    t_pe_nt_headers_common *nt = pe_get_nt_headers(data);
    uint16_t opt_header_size = nt->FileHeader.SizeOfOptionalHeader;
    return (t_pe_section_header *)((uint8_t *)nt +
                                   sizeof(t_pe_nt_headers_common) +
                                   opt_header_size);
}

int pe_prot_from_section(uint32_t characteristics) {
    int prot = 0;
    if (characteristics & PE_SCN_MEM_READ)
        prot |= 0x1;  /* PROT_READ */
    if (characteristics & PE_SCN_MEM_WRITE)
        prot |= 0x2;  /* PROT_WRITE */
    if (characteristics & PE_SCN_MEM_EXECUTE)
        prot |= 0x4;  /* PROT_EXEC */
    return prot;
}
