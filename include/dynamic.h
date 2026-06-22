#ifndef DYNAMIC_H
#define DYNAMIC_H

#include "elf.h"
#include <stdint.h>
#include <stddef.h>

/* Dynamic section tag values (already in elf.h but explicit here) */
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
#define DT_ENCODING     32
#define DT_PREINIT_ARRAY 32
#define DT_PREINIT_ARRAYSZ 33
#define DT_GNU_HASH     0x6ffffef5
#define DT_VERDEF       0x6ffffffc
#define DT_VERDEFNUM    0x6ffffffd
#define DT_VERNEED      0x6ffffffe
#define DT_VERNEEDNUM   0x6fffffff

/* Dynamic section entries container */
typedef struct {
    const t_elf64_dyn *entries;    /* Pointer to dynamic section */
    size_t count;                /* Number of entries */

    /* Cached values */
    uint64_t strtab;           /* String table address */
    uint64_t strsz;            /* String table size */
    uint64_t symtab;           /* Symbol table address */
    uint64_t syment;           /* Symbol entry size */
    uint64_t rela;             /* RELA table address */
    uint64_t relasz;           /* RELA table size */
    uint64_t relaent;          /* RELA entry size */
    uint64_t jmprel;           /* PLT relocations address */
    uint64_t pltrelsz;         /* PLT relocations size */
    int has_rela;              /* True if RELA exists */
    int has_jmprel;            /* True if JMPREL exists */
} t_dynamic_info;

/* Symbol table iterator */
typedef struct {
    const t_elf64_sym *symtab;   /* Symbol table base */
    const char *strtab;        /* String table base */
    size_t strsz;              /* String table size */
    size_t syment;             /* Symbol entry size */
    size_t count;              /* Number of symbols */
} t_sym_info;

/* Initialize dynamic_info from PT_DYNAMIC segment
 * Returns 0 on success, -1 on failure */
int dynamic_parse(const uint8_t *data, size_t size, uint64_t dyn_vaddr,
                  t_dynamic_info *info);

/* Get pointer to string from string table */
static inline const char *dynamic_get_string(const t_dynamic_info *info,
                                              uint64_t strtab_offset) {
    if (strtab_offset >= info->strsz)
        return (NULL);
    return (const char *)(info->strtab + strtab_offset);
}

/* Initialize symbol table info from dynamic_info */
int syminfo_init(const t_dynamic_info *dyn, const uint8_t *data, size_t size,
                 uint64_t base_offset, t_sym_info *sym);

/* Get symbol by index */
static inline const t_elf64_sym *syminfo_get(const t_sym_info *sym, size_t idx) {
    if (idx >= sym->count)
        return (NULL);
    return (const t_elf64_sym *)((const uint8_t *)sym->symtab + idx * sym->syment);
}

/* Get symbol name */
static inline const char *syminfo_name(const t_sym_info *sym, const t_elf64_sym *s) {
    if (s->st_name >= sym->strsz)
        return (NULL);
    return (sym->strtab + s->st_name);
}

/* Find symbol by name (linear search - O(n)) */
int syminfo_find(const t_sym_info *sym, const char *name, t_elf64_sym **out_sym,
                 const char **out_name);

#endif /* DYNAMIC_H */
