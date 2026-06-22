#include "../include/loader.h"
#include "../include/libft.h"

/* Find the convex hull of all load segments */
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

    /* Copy ELF header */
    ft_memcpy(&obj->ehdr, data, sizeof(t_elf64_ehdr));

    /* Verify ELF header */
    if (!elf_check_header(&obj->ehdr))
        return (-1);

    /* Verify we have enough data */
    if (obj->ehdr.e_phoff + obj->ehdr.e_phnum * sizeof(t_elf64_phdr) > size)
        return (-1);

    /* Find convex hull of load segments */
    uint64_t hull_start, hull_end;
    if (find_load_convex_hull(data, &obj->ehdr, &hull_start, &hull_end) < 0)
        return (-1);

    obj->hull_start = hull_start;
    obj->hull_end = hull_end;
    obj->hull_size = hull_end - hull_start;
    obj->is_relocatable = (hull_start == 0);

    /* Check for PT_DYNAMIC (needed for relocations) */
    t_elf64_phdr *phdr = (t_elf64_phdr *)(data + obj->ehdr.e_phoff);
    for (int i = 0; i < obj->ehdr.e_phnum; i++) {
        if (phdr[i].p_type == PT_DYNAMIC) {
            obj->has_dynamic = 1;
            /* Parse dynamic section */
            if (dynamic_parse(data, size, phdr[i].p_offset, &obj->dyn_info) < 0) {
                /* Non-fatal for now - might not need it */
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

    /* Allocate one big memory region for the convex hull */
    /* For PIE executables, we let the kernel choose the address */
    /* For non-PIE, we must map at the fixed address */
    /* If preferred_base is set for a PIE, use MAP_FIXED to ensure it loads there */
    void *base;
    if (obj->is_relocatable) {
        if (obj->preferred_base != 0) {
            /* PIE with preferred base - map at specified address with MAP_FIXED */
            base = sys_mmap((void *)obj->preferred_base, obj->hull_size,
                            PROT_READ | PROT_WRITE | PROT_EXEC,
                            MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
            if (base == MAP_FAILED)
                return (-1);
        } else {
            /* PIE - map anywhere */
            base = sys_mmap(NULL, obj->hull_size, PROT_READ | PROT_WRITE | PROT_EXEC,
                            MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        }
    } else {
        /* Non-PIE - must map at specific address */
        base = sys_mmap((void *)obj->hull_start, obj->hull_size,
                        PROT_READ | PROT_WRITE | PROT_EXEC,
                        MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    }

    if (base == MAP_FAILED)
        return (-1);

    obj->base_addr = base;
    obj->base_offset = (uint64_t)base - obj->hull_start;
    obj->entry_point = obj->ehdr.e_entry + obj->base_offset;

    /* Load each PT_LOAD segment */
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

        /* Compute destination address */
        uint64_t dest_vaddr = phdr[i].p_vaddr + obj->base_offset;
        void *dest = (void *)dest_vaddr;

        /* Copy data from file */
        if (phdr[i].p_filesz > 0) {
            ft_memcpy(dest, data + phdr[i].p_offset, phdr[i].p_filesz);
        }

        /* Zero BSS (if memsz > filesz) */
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

    /* Initialize symbol info with the MAPPED address
     * After loader_load_segments, the data is at obj->base_addr, not the file data pointer.
     * Use hull_start as the base_offset (0 for PIE, actual address for non-PIE).
     */
    if (syminfo_init(&obj->dyn_info, obj->base_addr, obj->hull_size, obj->hull_start, &obj->sym_info) < 0) {
        /* Continue anyway - might not need symbols for some relocations */
    }

    /* Apply RELA relocations (.rela.dyn) */
    if (obj->dyn_info.has_rela && obj->dyn_info.relasz > 0) {
        /* Calculate file offset of relocation table */
        /* For PIE/DSO at base_offset, rela vaddr = file_offset + base_offset */
        /* So file_offset = rela vaddr - base_offset */
        /* But since we might have the file, use the raw offset if < size */
        uint64_t rela_offset = obj->dyn_info.rela;

        /* If this looks like a virtual address (> 0x1000), assume it's relative to base */
        if (rela_offset >= 0x1000) {
            rela_offset = rela_offset - obj->hull_start;  /* Convert to file offset */
        }

        size_t num_rela = obj->dyn_info.relasz / (obj->dyn_info.relaent ? obj->dyn_info.relaent : sizeof(t_elf64_rela));

        for (size_t i = 0; i < num_rela; i++) {
            const t_elf64_rela *rela = (const t_elf64_rela *)(data + rela_offset +
                i * (obj->dyn_info.relaent ? obj->dyn_info.relaent : sizeof(t_elf64_rela)));

            uint32_t type = ELF64_R_TYPE(rela->r_info);
            uint32_t sym_idx = ELF64_R_SYM(rela->r_info);

            /* Check if supported */
            if (!rela_type_supported(type))
                continue;

            /* Get target address */
            /* r_offset is a vaddr, need to add base_offset */
            uint64_t target_vaddr = rela->r_offset + obj->base_offset;
            uint64_t *target = (uint64_t *)target_vaddr;

            /* Get symbol value if needed */
            uint64_t sym_value = 0;
            if (sym_idx != 0 && obj->sym_info.symtab) {
                const t_elf64_sym *sym = syminfo_get(&obj->sym_info, sym_idx);
                if (sym)
                    sym_value = sym->st_value;
            }

            /* Apply the relocation */
            rela_apply(target, type, sym_value, obj->base_offset, rela->r_addend);
        }
    }

    /* Apply PLT relocations (.rela.plt / .rel.plt) */
    if (obj->dyn_info.has_jmprel && obj->dyn_info.pltrelsz > 0) {
        uint64_t jmprel_offset = obj->dyn_info.jmprel;
        if (jmprel_offset >= 0x1000) {
            jmprel_offset = jmprel_offset - obj->hull_start;
        }

        /* Check if REL or RELA */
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

/* Find auxiliary vector entry by type */
/* Safe bounds for stack scanning */
#define MAX_ENV_VARS 4096
#define MAX_AUXV_ENTRIES 64

t_auxv *loader_find_auxv(void *stack_top, uint64_t type) {
    /* Stack layout: argc, argv..., NULL, envp..., NULL, auxv[] */
    uint64_t *sp = (uint64_t *)stack_top;
    
    /* Validate stack pointer alignment */
    if (((uintptr_t)sp & 0x7) != 0)
        return (NULL);
    
    uint64_t argc = *sp;
    if (argc > 10000)
        return (NULL);

    /* Skip argc and argv */
    sp++;
    for (uint64_t i = 0; i < argc; i++) {
        sp++;
    }
    sp++;  /* Skip NULL */

    /* Skip envp with bounds checking */
    int env_count = 0;
    while (*sp != 0) {
        sp++;
        if (++env_count > MAX_ENV_VARS)
            return (NULL);
    }
    sp++;  /* Skip NULL */

    /* Now at auxv - search with bounds checking */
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

/* Update auxiliary vectors for the loaded object */
void loader_update_auxv(void *stack_top, t_loaded_object *obj) {
    /* Update AT_PHDR to point to program headers in loaded object */
    t_auxv *phdr = loader_find_auxv(stack_top, AT_PHDR);
    if (phdr) {
        uint64_t new_phdr = obj->ehdr.e_phoff + obj->base_offset;
        phdr->value = new_phdr;
    }

    /* Update AT_PHNUM */
    t_auxv *phnum = loader_find_auxv(stack_top, AT_PHNUM);
    if (phnum) {
        phnum->value = obj->ehdr.e_phnum;
    }

    /* Update AT_ENTRY */
    t_auxv *entry = loader_find_auxv(stack_top, AT_ENTRY);
    if (entry) {
        entry->value = obj->entry_point;
    }

    /* Set AT_BASE to our base offset (for PIE self-relocation) */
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

/* External assembly launcher */
__attribute__((noreturn))
extern void loader_launch_asm(void *stack_top, void *entry_point);

/* Launch the loaded executable - does not return */
__attribute__((noreturn))
void loader_launch(void *stack_top, t_elf64_addr entry_point) {
    /* Call the assembly launcher */
    print("....WOODY....\n");
    loader_launch_asm(stack_top, (void *)entry_point);

    __builtin_unreachable();
}
