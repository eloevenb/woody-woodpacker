#include <stddef.h>
#include <stdint.h>

#include "dynamic.h"
#include "elf.h"
#include "libft.h"

int dynamic_parse(const uint8_t *data, size_t size, uint64_t dyn_vaddr,
                  t_dynamic_info *info) {
    if (!data || !info || dyn_vaddr >= size)
        return (-1);

    /* Clear info */
    ft_memset(info, 0, sizeof(*info));

    /* Find dynamic section in file
     * For a PIE/DSO, dyn_vaddr is relative to base (0)
     * For ET_DYN loaded at base_offset, we need to subtract base_offset */
    /* For now assume data is the raw file content and dyn_vaddr is a file offset */
    const t_elf64_dyn *dyn = (const t_elf64_dyn *)(data + dyn_vaddr);

    /* Count entries and find key values */
    size_t count = 0;
    while (1) {
        /* Bounds check */
        if ((const uint8_t *)(dyn + count + 1) > data + size)
            return (-1);

        if (dyn[count].d_tag == DT_NULL)
            break;

        switch (dyn[count].d_tag) {
        case DT_STRTAB:
            info->strtab = dyn[count].d_un.d_ptr;
            break;
        case DT_STRSZ:
            info->strsz = dyn[count].d_un.d_val;
            break;
        case DT_SYMTAB:
            info->symtab = dyn[count].d_un.d_ptr;
            break;
        case DT_SYMENT:
            info->syment = dyn[count].d_un.d_val;
            break;
        case DT_RELA:
            info->rela = dyn[count].d_un.d_ptr;
            info->has_rela = 1;
            break;
        case DT_RELASZ:
            info->relasz = dyn[count].d_un.d_val;
            break;
        case DT_RELAENT:
            info->relaent = dyn[count].d_un.d_val;
            break;
        case DT_JMPREL:
            info->jmprel = dyn[count].d_un.d_ptr;
            info->has_jmprel = 1;
            break;
        case DT_PLTRELSZ:
            info->pltrelsz = dyn[count].d_un.d_val;
            break;
        }
        count++;
    }

    info->entries = dyn;
    info->count = count;

    /* Set defaults */
    if (info->syment == 0)
        info->syment = sizeof(t_elf64_sym);

    return (0);
}

int syminfo_init(const t_dynamic_info *dyn, const uint8_t *data, size_t size,
                 uint64_t base_offset, t_sym_info *sym) {
    if (!dyn || !data || !sym)
        return (-1);

    ft_memset(sym, 0, sizeof(*sym));

    /* Convert virtual addresses to file offsets
     * For ET_DYN (PIE), vaddr is relative to base (0), so we need base_offset */
    /* Simple heuristic: if address is less than size, treat as file offset */
    /* Otherwise, treat as vaddr and subtract base_offset */

    uint64_t symtab_addr = dyn->symtab;
    uint64_t strtab_addr = dyn->strtab;

    /* Calculate file offsets from virtual addresses */
    if (symtab_addr >= base_offset && symtab_addr - base_offset < size) {
        sym->symtab = (const t_elf64_sym *)(data + (symtab_addr - base_offset));
    } else if (symtab_addr < size) {
        sym->symtab = (const t_elf64_sym *)(data + symtab_addr);
    } else {
        return (-1); /* Symbol table not found */
    }

    if (strtab_addr >= base_offset && strtab_addr - base_offset < size) {
        sym->strtab = (const char *)(data + (strtab_addr - base_offset));
    } else if (strtab_addr < size) {
        sym->strtab = (const char *)(data + strtab_addr);
    } else {
        return (-1); /* String table not found */
    }

    sym->strsz = dyn->strsz;
    sym->syment = dyn->syment ? dyn->syment : sizeof(t_elf64_sym);

    /* Calculate number of symbols: string table size / average symbol name length
     * is hard to guess, so use RELASZ / RELAENT if available */
    /* Conservative estimate: just count until we hit the string table */
    size_t max_syms = (strtab_addr - symtab_addr) / sym->syment;
    sym->count = max_syms;

    return (0);
}

const char *dynamic_get_string(const t_dynamic_info *info, uint64_t strtab_offset) {
    if (strtab_offset >= info->strsz)
        return (NULL);
    return (const char *)(info->strtab + strtab_offset);
}

const t_elf64_sym *syminfo_get(const t_sym_info *sym, size_t idx) {
    if (idx >= sym->count)
        return (NULL);
    return (const t_elf64_sym *)((const uint8_t *)sym->symtab + idx * sym->syment);
}

const char *syminfo_name(const t_sym_info *sym, const t_elf64_sym *s) {
    if (s->st_name >= sym->strsz)
        return (NULL);
    return (sym->strtab + s->st_name);
}

int syminfo_find(const t_sym_info *sym, const char *name, t_elf64_sym **out_sym,
                 const char **out_name) {
    if (!sym || !name || !out_sym)
        return (-1);

    for (size_t i = 0; i < sym->count; i++) {
        const t_elf64_sym *s = syminfo_get(sym, i);
        if (!s)
            continue;

        const char *sym_name = syminfo_name(sym, s);
        if (!sym_name)
            continue;

        if (ft_strcmp(sym_name, name) == 0) {
            *out_sym = (t_elf64_sym *)s;  /* Cast away const for caller */
            if (out_name)
                *out_name = sym_name;
            return (0);
        }
    }

    return (-1); /* Not found */
}
