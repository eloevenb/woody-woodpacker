#include "../include/elf.h"

int elf_check_header(const t_elf64_ehdr *hdr) {
    if (hdr->e_ident[0] != 0x7f ||
        hdr->e_ident[1] != 'E' ||
        hdr->e_ident[2] != 'L' ||
        hdr->e_ident[3] != 'F')
        return (0);
    if (hdr->e_ident[4] != ELFCLASS64)
        return (0);
    if (hdr->e_ident[5] != ELFDATA2LSB)
        return (0);
    return (1);
}

int phdr_is_load(const t_elf64_phdr *phdr) {
    return (phdr->p_type == PT_LOAD);
}

int phdr_get_prot(const t_elf64_phdr *phdr) {
    int prot = 0;
    if (phdr->p_flags & PF_R) prot |= 0x1;
    if (phdr->p_flags & PF_W) prot |= 0x2;
    if (phdr->p_flags & PF_X) prot |= 0x4;
    return (prot);
}
