#ifndef LOADER_H
#define LOADER_H

#include "elf.h"
#include "rela.h"
#include "dynamic.h"
#include <stdint.h>
#include <stddef.h>

/* Auxiliary vector types - must match kernel definitions */
#define AT_NULL         0
#define AT_IGNORE       1
#define AT_EXECFD       2
#define AT_PHDR         3
#define AT_PHENT        4
#define AT_PHNUM        5
#define AT_PAGESZ       6
#define AT_BASE         7
#define AT_FLAGS        8
#define AT_ENTRY        9
#define AT_NOTELF       10
#define AT_UID          11
#define AT_EUID         12
#define AT_GID          13
#define AT_EGID         14
#define AT_PLATFORM     15
#define AT_HWCAP        16
#define AT_CLKTCK       17
#define AT_SECURE       23
#define AT_RANDOM       25
#define AT_HWCAP2       26
#define AT_EXECFN       31
#define AT_SYSINFO_EHDR 33

/* Auxiliary vector entry */
typedef struct {
    uint64_t type;
    uint64_t value;
} t_auxv;

/* Information about a loaded segment */
typedef struct {
    t_elf64_addr vaddr;        /* Virtual address */
    t_elf64_xword memsz;       /* Memory size */
    t_elf64_xword filesz;      /* File size */
    int prot;                /* Memory protection */
    void *mapped_addr;       /* Actual mapped address */
} t_load_segment;

/* Maximum number of load segments we support */
#define MAX_LOAD_SEGMENTS 16

/* Loaded ELF object */
typedef struct {
    t_elf64_ehdr ehdr;                    /* ELF header copy */
    t_load_segment segments[MAX_LOAD_SEGMENTS];
    int num_segments;

    /* Memory region info */
    void *base_addr;            /* Where the convex hull is mapped */
    uint64_t hull_size;         /* Total size of mapped region */
    uint64_t hull_start;        /* Start vaddr of convex hull */
    uint64_t hull_end;          /* End vaddr of convex hull */

    /* Relocation info */
    uint64_t base_offset;       /* Difference between expected and actual base */
    int is_relocatable;         /* True if vaddr starts at 0 (PIE) */

    /* Entry point */
    t_elf64_addr entry_point;     /* Actual entry point (base + e_entry) */

    /* Dynamic section info (for relocations) */
    t_dynamic_info dyn_info;       /* Parsed dynamic section */
    t_sym_info sym_info;           /* Symbol table info */
    int has_dynamic;            /* True if has PT_DYNAMIC */

    /* Preferred base address hint (for PIE objects that need a specific address) */
    uint64_t preferred_base;    /* If non-zero, try to map PIE at this address */
} t_loaded_object;

/* Parse ELF headers and compute load convex hull */
int loader_parse_elf(const uint8_t *data, size_t size, t_loaded_object *obj);

/* Load all PT_LOAD segments into memory at an available address */
int loader_load_segments(t_loaded_object *obj, const uint8_t *data);

/* Apply relocations to a loaded object
 * This is the key function for Part 18 - it processes .rela.dyn and .rela.plt
 * to fix up addresses based on the actual mapping address */
int loader_apply_relocations(t_loaded_object *obj, const uint8_t *data);

/* Free memory allocated for loaded object */
void loader_free(t_loaded_object *obj);

/* Update auxiliary vectors in stack to match loaded object */
void loader_update_auxv(void *stack_top, t_loaded_object *obj);

/* Find auxiliary vector entry */
t_auxv *loader_find_auxv(void *stack_top, uint64_t type);

/* Launch the loaded object - does not return on success */
__attribute__((noreturn))
void loader_launch(void *stack_top, t_elf64_addr entry_point);

/* Look up a symbol by name (used by stage1 to find stage2's entry) */
int loader_lookup_symbol(t_loaded_object *obj, const char *name,
                         uint64_t *value_out);

/* Memory protection helpers */
static inline int prot_from_phdr(const t_elf64_phdr *ph) {
    int prot = 0;
    if (ph->p_flags & PF_R) prot |= 0x1;  /* PROT_READ */
    if (ph->p_flags & PF_W) prot |= 0x2;  /* PROT_WRITE */
    if (ph->p_flags & PF_X) prot |= 0x4;  /* PROT_EXEC */
    return (prot);
}

/* Align up to page boundary */
static inline uint64_t page_align_up(uint64_t addr) {
    return (addr + 0xFFF) & ~0xFFF;
}

/* Align down to page boundary */
static inline uint64_t page_align_down(uint64_t addr) {
    return (addr & ~0xFFF);
}

/* Check if object is relocatable (PIE) - vaddr starts at 0 */
static inline int loader_is_relocatable(const t_loaded_object *obj) {
    return (obj->hull_start == 0);
}

/* Calculate convex hull from PT_LOAD segments
 * Returns hull_start and hull_end in output parameters */
int loader_calc_convex_hull(const uint8_t *data, size_t size,
                            uint64_t *hull_start, uint64_t *hull_end);

#endif /* LOADER_H */
