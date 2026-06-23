/* ============================================================================
 * Relocations Module
 *
 * This module applies ELF relocations to stage1 binary in memory.
 * Stage1 is compiled as a PIE shared object (ET_DYN) and needs to be
 * relocated to run at a different base address.
 *
 * Responsibilities:
 *   - Parse dynamic section of stage1
 *   - Apply RELA relocations
 *   - Apply PLT relocations
 *   - Handle various relocation types
 *
 * Reference: ELF64 relocation types for x86_64
 *   R_X86_64_64:    Direct 64-bit relocation (S + A)
 *   R_X86_64_RELATIVE: Relative to load address (B + A)
 *   R_X86_64_GLOB_DAT: Global data symbol (S)
 *   R_X86_64_JUMP_SLOT: PLT jump slot (S)
 * ============================================================================ */

#include <stdio.h>
#include <string.h>
#include "../../include/packer_internal.h"
#include "../../include/rela.h"
#include "../../include/dynamic.h"

/* Apply a single relocation
 *
 * This is the core relocation application logic. It modifies the
 * target address in the stage1 data based on the relocation type.
 *
 * target: pointer to the value to modify (in stage1_data)
 * type: ELF relocation type (e.g., R_X86_64_RELATIVE)
 * sym_value: symbol value (from symbol table, 0 if none)
 * base_offset: new base address where stage1 will be loaded
 * addend: relocation addend (from Rela entry, or 0 for Rel)
 */
static void apply_single_relocation(uint64_t *target, uint32_t type,
                                    uint64_t sym_value, uint64_t base_offset,
                                    int64_t addend)
{
    (void)sym_value; /* May be unused for some relocation types */

    switch (type) {
    case R_X86_64_RELATIVE:
        /* B + A: Base address + addend
         * Used for data that needs to be fixed up to point
         * to addresses relative to the load base.
         */
        *target = base_offset + addend;
        break;

    case R_X86_64_64:
        /* S + A: Symbol value + addend
         * Direct 64-bit relocation.
         */
        *target = sym_value + addend;
        break;

    case R_X86_64_GLOB_DAT:
    case R_X86_64_JUMP_SLOT:
        /* S: Symbol value only
         * Used for global data and PLT entries.
         * The symbol value already includes the base offset
         * if the symbol is defined in stage1 itself.
         */
        *target = sym_value;
        break;

    default:
        /* Unknown type - leave unchanged */
        printf("packer: Warning: unhandled relocation type %u\n", type);
        break;
    }
}

/* Apply RELA relocations from a table
 *
 * Processes a table of RELA entries and applies each one.
 * This handles both the main RELA table and the PLT RELA table.
 */
static int apply_rela_table(uint8_t *stage1_data, size_t stage1_size,
                            const t_dynamic_info *dyn, const t_sym_info *sym,
                            uint64_t base_offset,
                            uint64_t rela_offset, uint64_t relasz,
                            int use_relaent)
{
    size_t entry_size = use_relaent && dyn->relaent > 0
        ? dyn->relaent
        : sizeof(t_elf64_rela);

    size_t num_rela = relasz / entry_size;

    /* Validate offset */
    if (rela_offset + relasz > stage1_size) {
        printf("packer: RELA table offset 0x%lx out of bounds (size %zu)\n",
               (unsigned long)rela_offset, stage1_size);
        return (-1);
    }

    for (size_t i = 0; i < num_rela; i++) {
        t_elf64_rela *rela = (t_elf64_rela *)(stage1_data + rela_offset +
                                          i * entry_size);

        uint32_t type = ELF64_R_TYPE(rela->r_info);
        uint32_t sym_idx = ELF64_R_SYM(rela->r_info);

        if (!rela_type_supported(type)) {
            printf("packer: Warning: unsupported relocation type %u\n", type);
            continue;
        }

        /* Get symbol value if needed */
        uint64_t sym_value = 0;
        if (sym_idx != 0 && sym->symtab) {
            const t_elf64_sym *s = syminfo_get(sym, sym_idx);
            if (s)
                sym_value = s->st_value + base_offset; /* Add base for local symbols */
        }

        /* Calculate target address */
        uint64_t target_offset = rela->r_offset;
        if (target_offset >= stage1_size) {
            printf("packer: Warning: relocation offset 0x%lx out of bounds\n",
                   (unsigned long)target_offset);
            continue;
        }

        uint64_t *target = (uint64_t *)(stage1_data + target_offset);
        uint64_t old_value = *target;

        /* Apply the relocation */
        apply_single_relocation(target, type, sym_value, base_offset,
                                rela->r_addend);

        if (old_value != *target) {
            printf("packer: Reloc @ 0x%lx: 0x%lx -> 0x%lx\n",
                   (unsigned long)target_offset,
                   (unsigned long)old_value,
                   (unsigned long)*target);
        }
    }

    return (0);
}

/* Apply PLT relocations (rel or rela format)
 *
 * The PLT (Procedure Linkage Table) uses a different relocation
 * format depending on the binary. This handles both.
 */
static int apply_jmprel(uint8_t *stage1_data, size_t stage1_size,
                        const t_dynamic_info *dyn, const t_sym_info *sym,
                        uint64_t base_offset)
{
    size_t entry_size = (dyn->relaent > 0) ? dyn->relaent : sizeof(t_elf64_rela);
    if (entry_size == 0)
        entry_size = sizeof(t_elf64_rela);

    size_t num_jmprel = dyn->pltrelsz / entry_size;
    int use_rela = dyn->relaent > 0;

    uint64_t jmprel_offset = dyn->jmprel;
    if (jmprel_offset >= stage1_size)
        jmprel_offset = 0; /* ET_DYN base is 0 */

    for (size_t i = 0; i < num_jmprel; i++) {
        uint64_t r_offset, r_info, r_addend = 0;

        if (use_rela) {
            t_elf64_rela *rela = (t_elf64_rela *)(stage1_data + jmprel_offset +
                                              i * entry_size);
            r_offset = rela->r_offset;
            r_info = rela->r_info;
            r_addend = rela->r_addend;
        } else {
            t_elf64_rel *rel = (t_elf64_rel *)(stage1_data + jmprel_offset +
                                           i * entry_size);
            r_offset = rel->r_offset;
            r_info = rel->r_info;
        }

        uint32_t type = ELF64_R_TYPE(r_info);
        uint32_t sym_idx = ELF64_R_SYM(r_info);

        if (!rela_type_supported(type))
            continue;

        if (r_offset >= stage1_size)
            continue;

        uint64_t *target = (uint64_t *)(stage1_data + r_offset);
        uint64_t sym_value = 0;
        if (sym_idx != 0 && sym->symtab) {
            const t_elf64_sym *s = syminfo_get(sym, sym_idx);
            if (s)
                sym_value = s->st_value + base_offset;
        }

        apply_single_relocation(target, type, sym_value, base_offset, r_addend);
    }

    return (0);
}

/* Apply relocations to stage1 binary in memory
 *
 * This is the main entry point for relocation processing.
 * It:
 *   1. Parses the dynamic section
 *   2. Initializes symbol table info
 *   3. Applies RELA relocations
 *   4. Applies PLT relocations
 *
 * base_offset: the new base address where stage1 will be loaded
 *
 * Returns 0 on success, -1 on failure.
 */
int relocations_apply(uint8_t *stage1_data, size_t stage1_size,
                      uint64_t base_offset)
{
    /* Validate ELF header */
    if (stage1_size < sizeof(t_elf64_ehdr))
        return (-1);

    t_elf64_ehdr *ehdr = (t_elf64_ehdr *)stage1_data;
    if (!elf_check_header(ehdr))
        return (-1);

    t_elf64_phdr *phdr = (t_elf64_phdr *)(stage1_data + ehdr->e_phoff);

    /* Find PT_DYNAMIC */
    t_elf64_phdr *dyn_phdr = NULL;
    for (int i = 0; i < ehdr->e_phnum; i++) {
        if (phdr[i].p_type == PT_DYNAMIC) {
            dyn_phdr = &phdr[i];
            break;
        }
    }

    if (!dyn_phdr) {
        printf("packer: No dynamic section found (static binary?)\n");
        return (0); /* No relocations needed */
    }

    /* Parse dynamic section */
    t_dynamic_info dyn;
    if (dynamic_parse(stage1_data, stage1_size, dyn_phdr->p_offset, &dyn) < 0) {
        printf("packer: Failed to parse dynamic section\n");
        return (-1);
    }

    /* Initialize symbol info */
    t_sym_info sym;
    if (syminfo_init(&dyn, stage1_data, stage1_size, 0, &sym) < 0) {
        printf("packer: Failed to init symbol info\n");
        /* Continue - some relocations don't need symbols */
    }

    /* Apply RELA relocations */
    if (dyn.has_rela && dyn.relasz > 0) {
        printf("packer: Applying RELA relocations...\n");

        uint64_t rela_offset = dyn.rela;
        /* For ET_DYN, virtual addresses typically equal file offsets */
        if (rela_offset >= stage1_size)
            rela_offset = 0;

        if (apply_rela_table(stage1_data, stage1_size, &dyn, &sym,
                             base_offset, rela_offset, dyn.relasz, 1) < 0)
            return (-1);
    }

    /* Apply PLT relocations */
    if (dyn.has_jmprel && dyn.pltrelsz > 0) {
        printf("packer: Applying PLT relocations...\n");
        if (apply_jmprel(stage1_data, stage1_size, &dyn, &sym, base_offset) < 0)
            return (-1);
    }

    return (0);
}
