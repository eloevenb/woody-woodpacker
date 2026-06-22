#ifndef MINI_ELF_H
#define MINI_ELF_H

#include <stdint.h>

/* ELF header constants */
#define ELFMAG          "\x7fELF"
#define SELFMAG         4

/* EI_CLASS */
#define ELFCLASSNONE    0
#define ELFCLASS32      1
#define ELFCLASS64      2

/* EI_DATA */
#define ELFDATANONE     0
#define ELFDATA2LSB     1
#define ELFDATA2MSB     2

/* EI_OSABI */
#define ELFOSABI_SYSV   0

/* e_type */
#define ET_NONE         0
#define ET_REL          1
#define ET_EXEC         2
#define ET_DYN          3
#define ET_CORE         4

/* e_machine */
#define EM_386          3
#define EM_X86_64       62

/* p_type */
#define PT_NULL         0
#define PT_LOAD         1
#define PT_DYNAMIC      2
#define PT_INTERP       3
#define PT_NOTE         4
#define PT_SHLIB        5
#define PT_PHDR         6
#define PT_TLS          7
#define PT_GNU_EH_FRAME 0x6474e550
#define PT_GNU_STACK    0x6474e551
#define PT_GNU_RELRO    0x6474e552

/* p_flags */
#define PF_X            (1 << 0)
#define PF_W            (1 << 1)
#define PF_R            (1 << 2)

/* Special section indexes */
#define SHN_UNDEF       0

/* sh_type */
#define SHT_NULL        0
#define SHT_PROGBITS    1
#define SHT_SYMTAB      2
#define SHT_STRTAB      3
#define SHT_RELA        4
#define SHT_HASH        5
#define SHT_DYNAMIC     6
#define SHT_NOTE        7
#define SHT_NOBITS      8
#define SHT_REL         9
#define SHT_SHLIB       10
#define SHT_DYNSYM      11

/* sh_flags */
#define SHF_WRITE       (1 << 0)
#define SHF_ALLOC       (1 << 1)
#define SHF_EXECINSTR   (1 << 2)

/* ELF typedefs */
typedef uint64_t t_elf64_addr;
typedef uint64_t t_elf64_off;
typedef uint16_t t_elf64_half;
typedef uint32_t t_elf64_word;
typedef int32_t  t_elf64_sword;
typedef uint64_t t_elf64_xword;
typedef int64_t  t_elf64_sxword;

/* ELF64 header */
typedef struct {
    unsigned char   e_ident[16];
    t_elf64_half      e_type;
    t_elf64_half      e_machine;
    t_elf64_word      e_version;
    t_elf64_addr      e_entry;
    t_elf64_off       e_phoff;
    t_elf64_off       e_shoff;
    t_elf64_word      e_flags;
    t_elf64_half      e_ehsize;
    t_elf64_half      e_phentsize;
    t_elf64_half      e_phnum;
    t_elf64_half      e_shentsize;
    t_elf64_half      e_shnum;
    t_elf64_half      e_shstrndx;
} t_elf64_ehdr;

/* Program header */
typedef struct {
    t_elf64_word      p_type;
    t_elf64_word      p_flags;
    t_elf64_off       p_offset;
    t_elf64_addr      p_vaddr;
    t_elf64_addr      p_paddr;
    t_elf64_xword     p_filesz;
    t_elf64_xword     p_memsz;
    t_elf64_xword     p_align;
} t_elf64_phdr;

/* Section header */
typedef struct {
    t_elf64_word      sh_name;
    t_elf64_word      sh_type;
    t_elf64_xword     sh_flags;
    t_elf64_addr      sh_addr;
    t_elf64_off       sh_offset;
    t_elf64_xword     sh_size;
    t_elf64_word      sh_link;
    t_elf64_word      sh_info;
    t_elf64_xword     sh_addralign;
    t_elf64_xword     sh_entsize;
} t_elf64_shdr;

/* Symbol table entry */
typedef struct {
    t_elf64_word      st_name;
    unsigned char   st_info;
    unsigned char   st_other;
    t_elf64_half      st_shndx;
    t_elf64_addr      st_value;
    t_elf64_xword     st_size;
} t_elf64_sym;

/* Relocation entries */
typedef struct {
    t_elf64_addr      r_offset;
    t_elf64_xword     r_info;
} t_elf64_rel;

typedef struct {
    t_elf64_addr      r_offset;
    t_elf64_xword     r_info;
    t_elf64_sxword    r_addend;
} t_elf64_rela;

/* Dynamic section entry */
typedef struct {
    t_elf64_sxword    d_tag;
    union {
        t_elf64_xword d_val;
        t_elf64_addr  d_ptr;
    } d_un;
} t_elf64_dyn;

/* d_tag values */
#define DT_NULL         0
#define DT_NEEDED       1
#define DT_PLTRELSZ     2
#define DT_PLTGOT       3
#define DT_HASH         4
#define DT_STRTAB       5
#define DT_SYMTAB       6
#define DT_RELA         7
#define DT_RELASZ       8
#define DT_RELAENT      9
#define DT_STRSZ        10
#define DT_SYMENT       11
#define DT_INIT         12
#define DT_FINI         13
#define DT_SONAME       14
#define DT_RPATH        15
#define DT_SYMBOLIC     16
#define DT_REL          17
#define DT_RELSZ        18
#define DT_RELENT       19
#define DT_PLTREL       20
#define DT_DEBUG        21
#define DT_TEXTREL      22
#define DT_JMPREL       23
#define DT_BIND_NOW     24
#define DT_INIT_ARRAY   25
#define DT_FINI_ARRAY   26
#define DT_INIT_ARRAYSZ 27
#define DT_FINI_ARRAYSZ 28
#define DT_RUNPATH      29
#define DT_FLAGS        30

/* ELF checks */
static inline int elf_check_header(const t_elf64_ehdr *hdr) {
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

/* Check if program header is a load segment */
static inline int phdr_is_load(const t_elf64_phdr *phdr) {
    return (phdr->p_type == PT_LOAD);
}

/* Get memory protection from program header flags */
static inline int phdr_get_prot(const t_elf64_phdr *phdr) {
    int prot = 0;
    if (phdr->p_flags & PF_R) prot |= 0x1;  /* PROT_READ */
    if (phdr->p_flags & PF_W) prot |= 0x2;  /* PROT_WRITE */
    if (phdr->p_flags & PF_X) prot |= 0x4;  /* PROT_EXEC */
    return (prot);
}

/* Program header size constant */
#define ELF64_PHDR_SIZE 56

/* ELF header size constant */
#define ELF64_EHDR_SIZE 64

#endif /* MINI_ELF_H */
