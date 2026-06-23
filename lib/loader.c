#include <stddef.h>
#include <stdint.h>

#include "loader.h"
#include "dynamic.h"
#include "elf.h"
#include "rela.h"
#include "syscall.h"
#include "libft_freestanding.h"

int prot_from_phdr(const t_elf64_phdr *ph) {
    int prot = 0;
    if (ph->p_flags & PF_R) prot |= 0x1;  /* PROT_READ */
    if (ph->p_flags & PF_W) prot |= 0x2;  /* PROT_WRITE */
    if (ph->p_flags & PF_X) prot |= 0x4;  /* PROT_EXEC */
    return (prot);
}

uint64_t page_align_up(uint64_t addr) {
    return (addr + 0xFFF) & ~0xFFF;
}

uint64_t page_align_down(uint64_t addr) {
    return (addr & ~0xFFF);
}

int loader_is_relocatable(const t_loaded_object *obj) {
    return (obj->hull_start == 0);
}

static int find_load_convex_hull(const uint8_t *data, const t_elf64_ehdr *ehdr,
                                  uint64_t *start_out, uint64_t *end_out) {
    t_elf64_phdr *phdr = (t_elf64_phdr *)(data + ehdr->e_phoff);
    uint64_t start = (uint64_t)-1;
    uint64_t end = 0;
    int found = 0;

    for (int i = 0; i < ehdr->e_phnum; i++) {
        if (phdr[i].p_type == PT_LOAD) {
            found = 1;
            if (phdr[i].p_vaddr < start)
                start = phdr[i].p_vaddr;
            uint64_t seg_end = phdr[i].p_vaddr + phdr[i].p_memsz;
            if (seg_end > end)
                end = seg_end;
        }
    }

    if (!found)
        return (-1);

    *start_out = start;
    *end_out = end;
    return (0);
}

int loader_calc_convex_hull(const uint8_t *data, size_t size,
                            uint64_t *hull_start, uint64_t *hull_end) {
    if (!data || size < sizeof(t_elf64_ehdr) || !hull_start || !hull_end)
        return (-1);

    t_elf64_ehdr *ehdr = (t_elf64_ehdr *)data;
    if (!elf_check_header(ehdr))
        return (-1);

    if (ehdr->e_phoff + ehdr->e_phnum * sizeof(t_elf64_phdr) > size)
        return (-1);

    return (find_load_convex_hull(data, ehdr, hull_start, hull_end));
}

int loader_parse_elf(const uint8_t *data, size_t size, t_loaded_object *obj) {
    if (!data || !obj || size < sizeof(t_elf64_ehdr))
        return (-1);

    ft_memset(obj, 0, sizeof(*obj));

    ft_memcpy(&obj->ehdr, data, sizeof(t_elf64_ehdr));

    if (!elf_check_header(&obj->ehdr))
        return (-1);

    if (obj->ehdr.e_phoff + obj->ehdr.e_phnum * sizeof(t_elf64_phdr) > size)
        return (-1);

    uint64_t hull_start, hull_end;
    if (find_load_convex_hull(data, &obj->ehdr, &hull_start, &hull_end) < 0)
        return (-1);

    obj->hull_start = hull_start;
    obj->hull_end = hull_end;
    obj->hull_size = hull_end - hull_start;
    obj->is_relocatable = (hull_start == 0);

    t_elf64_phdr *phdr = (t_elf64_phdr *)(data + obj->ehdr.e_phoff);
    for (int i = 0; i < obj->ehdr.e_phnum; i++) {
        if (phdr[i].p_type == PT_DYNAMIC) {
            obj->has_dynamic = 1;
            if (dynamic_parse(data, size, phdr[i].p_offset, &obj->dyn_info) < 0) {
                obj->has_dynamic = 0;
            }
            break;
        }
    }

    return (0);
}

int loader_load_segments(t_loaded_object *obj, const uint8_t *data) {
    if (!obj || !data)
        return (-1);

    void *base;
    if (obj->is_relocatable) {
        if (obj->preferred_base != 0) {
            base = sys_mmap((void *)obj->preferred_base, obj->hull_size,
                            PROT_READ | PROT_WRITE | PROT_EXEC,
                            MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
            if (base == MAP_FAILED)
                return (-1);
        } else {
            base = sys_mmap(NULL, obj->hull_size, PROT_READ | PROT_WRITE | PROT_EXEC,
                            MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        }
    } else {
        base = sys_mmap((void *)obj->hull_start, obj->hull_size,
                        PROT_READ | PROT_WRITE | PROT_EXEC,
                        MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    }

    if (base == MAP_FAILED)
        return (-1);

    obj->base_addr = base;
    obj->base_offset = (uint64_t)base - obj->hull_start;
    obj->entry_point = obj->ehdr.e_entry + obj->base_offset;

    t_elf64_phdr *phdr = (t_elf64_phdr *)(data + obj->ehdr.e_phoff);
    int seg_idx = 0;

    for (int i = 0; i < obj->ehdr.e_phnum && seg_idx < MAX_LOAD_SEGMENTS; i++) {
        if (phdr[i].p_type != PT_LOAD)
            continue;

        t_load_segment *seg = &obj->segments[seg_idx];
        seg->vaddr = phdr[i].p_vaddr;
        seg->memsz = phdr[i].p_memsz;
        seg->filesz = phdr[i].p_filesz;
        seg->prot = prot_from_phdr(&phdr[i]);

        uint64_t dest_vaddr = phdr[i].p_vaddr + obj->base_offset;
        void *dest = (void *)dest_vaddr;

        if (phdr[i].p_filesz > 0) {
            ft_memcpy(dest, data + phdr[i].p_offset, phdr[i].p_filesz);
        }

        if (phdr[i].p_memsz > phdr[i].p_filesz) {
            uint64_t bss_start = dest_vaddr + phdr[i].p_filesz;
            uint64_t bss_size = phdr[i].p_memsz - phdr[i].p_filesz;
            ft_memset((void *)bss_start, 0, bss_size);
        }

        seg->mapped_addr = dest;
        seg_idx++;
    }

    obj->num_segments = seg_idx;

    return (0);
}

int loader_apply_relocations(t_loaded_object *obj, const uint8_t *data) {
    if (!obj || !data)
        return (-1);

    if (!obj->has_dynamic)
        return (0);

    if (syminfo_init(&obj->dyn_info, obj->base_addr, obj->hull_size, obj->hull_start, &obj->sym_info) < 0) {
    }

    if (obj->dyn_info.has_rela && obj->dyn_info.relasz > 0) {
        uint64_t rela_offset = obj->dyn_info.rela;

        if (rela_offset >= 0x1000) {
            rela_offset = rela_offset - obj->hull_start;
        }

        size_t num_rela = obj->dyn_info.relasz / (obj->dyn_info.relaent ? obj->dyn_info.relaent : sizeof(t_elf64_rela));

        for (size_t i = 0; i < num_rela; i++) {
            const t_elf64_rela *rela = (const t_elf64_rela *)(data + rela_offset +
                i * (obj->dyn_info.relaent ? obj->dyn_info.relaent : sizeof(t_elf64_rela)));

            uint32_t type = ELF64_R_TYPE(rela->r_info);
            uint32_t sym_idx = ELF64_R_SYM(rela->r_info);

            if (!rela_type_supported(type))
                continue;

            uint64_t target_vaddr = rela->r_offset + obj->base_offset;
            uint64_t *target = (uint64_t *)target_vaddr;

            uint64_t sym_value = 0;
            if (sym_idx != 0 && obj->sym_info.symtab) {
                const t_elf64_sym *sym = syminfo_get(&obj->sym_info, sym_idx);
                if (sym)
                    sym_value = sym->st_value;
            }

            rela_apply(target, type, sym_value, obj->base_offset, rela->r_addend);
        }
    }

    if (obj->dyn_info.has_jmprel && obj->dyn_info.pltrelsz > 0) {
        uint64_t jmprel_offset = obj->dyn_info.jmprel;
        if (jmprel_offset >= 0x1000) {
            jmprel_offset = jmprel_offset - obj->hull_start;
        }

        int use_rela = (obj->dyn_info.relaent > 0);
        size_t entry_size = use_rela ? obj->dyn_info.relaent : sizeof(t_elf64_rel);
        if (entry_size == 0) entry_size = sizeof(t_elf64_rela);

        size_t num_jmprel = obj->dyn_info.pltrelsz / entry_size;

        for (size_t i = 0; i < num_jmprel; i++) {
            uint64_t r_offset, r_info, r_addend = 0;

            if (use_rela) {
                const t_elf64_rela *rela = (const t_elf64_rela *)(data + jmprel_offset + i * entry_size);
                r_offset = rela->r_offset;
                r_info = rela->r_info;
                r_addend = rela->r_addend;
            } else {
                const t_elf64_rel *rel = (const t_elf64_rel *)(data + jmprel_offset + i * entry_size);
                r_offset = rel->r_offset;
                r_info = rel->r_info;
            }

            uint32_t type = ELF64_R_TYPE(r_info);
            uint32_t sym_idx = ELF64_R_SYM(r_info);

            if (!rela_type_supported(type))
                continue;

            uint64_t target_vaddr = r_offset + obj->base_offset;
            uint64_t *target = (uint64_t *)target_vaddr;

            uint64_t sym_value = 0;
            if (sym_idx != 0 && obj->sym_info.symtab) {
                const t_elf64_sym *sym = syminfo_get(&obj->sym_info, sym_idx);
                if (sym)
                    sym_value = sym->st_value;
            }

            rela_apply(target, type, sym_value, obj->base_offset, r_addend);
        }
    }

    return (0);
}

void loader_free(t_loaded_object *obj) {
    if (obj && obj->base_addr) {
        sys_munmap(obj->base_addr, obj->hull_size);
        obj->base_addr = NULL;
    }
}

#define MAX_ENV_VARS 4096
#define MAX_AUXV_ENTRIES 64

t_auxv *loader_find_auxv(void *stack_top, uint64_t type) {
    uint64_t *sp = (uint64_t *)stack_top;
    
    if (((uintptr_t)sp & 0x7) != 0)
        return (NULL);
    
    uint64_t argc = *sp;
    if (argc > 10000)
        return (NULL);

    sp++;
    for (uint64_t i = 0; i < argc; i++) {
        sp++;
    }
    sp++;

    int env_count = 0;
    while (*sp != 0) {
        sp++;
        if (++env_count > MAX_ENV_VARS)
            return (NULL);
    }
    sp++;

    t_auxv *auxv = (t_auxv *)sp;
    int aux_count = 0;
    while (auxv->type != AT_NULL) {
        if (auxv->type == type)
            return (auxv);
        auxv++;
        if (++aux_count > MAX_AUXV_ENTRIES)
            return (NULL);
    }

    return (NULL);
}

void loader_update_auxv(void *stack_top, t_loaded_object *obj) {
    t_auxv *phdr = loader_find_auxv(stack_top, AT_PHDR);
    if (phdr) {
        uint64_t new_phdr = obj->ehdr.e_phoff + obj->base_offset;
        phdr->value = new_phdr;
    }

    t_auxv *phnum = loader_find_auxv(stack_top, AT_PHNUM);
    if (phnum) {
        phnum->value = obj->ehdr.e_phnum;
    }

    t_auxv *entry = loader_find_auxv(stack_top, AT_ENTRY);
    if (entry) {
        entry->value = obj->entry_point;
    }

    t_auxv *base = loader_find_auxv(stack_top, AT_BASE);
    if (base) {
        base->value = obj->base_offset;
    }
}

int loader_lookup_symbol(t_loaded_object *obj, const char *name, uint64_t *value_out) {
    if (!obj || !name || !value_out)
        return (-1);

    if (!obj->sym_info.symtab)
        return (-1);

    t_elf64_sym *sym;
    const char *sym_name;
    if (syminfo_find(&obj->sym_info, name, &sym, &sym_name) < 0)
        return (-1);

    *value_out = sym->st_value + obj->base_offset;

    return (0);
}

__attribute__((noreturn))
extern void loader_launch_asm(void *stack_top, void *entry_point);

/* Launch the loaded executable - does not return */
__attribute__((noreturn))
void loader_launch(void *stack_top, t_elf64_addr entry_point) {
    ft_puts("....WOODY....\n", STDOUT_FILENO);
    loader_launch_asm(stack_top, (void *)entry_point);

    __builtin_unreachable();
}
