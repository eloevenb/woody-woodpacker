/* ELF Builder Module
 *
 * This module constructs the ELF header and program headers for the output file.
 * It only builds the data structures - actual writing is handled by writer.c
 */

#include <string.h>
#include <stdint.h>
#include "elf.h"
#include "packer_internal.h"
#include "libft_freestanding.h"

/* Build the output ELF header */
int elf_build_header(t_elf64_ehdr *ehdr,
                     const t_packer_layout *layout,
                     uint64_t entry_point)
{
    ft_memset(ehdr, 0, sizeof(t_elf64_ehdr));

    ehdr->e_ident[0] = 0x7f;
    ehdr->e_ident[1] = 'E';
    ehdr->e_ident[2] = 'L';
    ehdr->e_ident[3] = 'F';
    ehdr->e_ident[4] = ELFCLASS64;
    ehdr->e_ident[5] = ELFDATA2LSB;
    ehdr->e_ident[6] = 1;
    ehdr->e_ident[7] = ELFOSABI_SYSV;

    ehdr->e_type = ET_EXEC;
    ehdr->e_machine = EM_X86_64;
    ehdr->e_version = 1;
    ehdr->e_entry = entry_point;
    ehdr->e_phoff = layout->phdr_offset;
    ehdr->e_shoff = 0;
    ehdr->e_flags = 0;
    ehdr->e_ehsize = sizeof(t_elf64_ehdr);
    ehdr->e_phentsize = sizeof(t_elf64_phdr);
    ehdr->e_phnum = layout->num_phdrs;
    ehdr->e_shentsize = 0;
    ehdr->e_shnum = 0;
    ehdr->e_shstrndx = 0;

    return (0);
}

/* Build the PT_PHDR program header */
static void elf_build_phdr_phdr(t_elf64_phdr *phdr, const t_packer_layout *layout)
{
    ft_memset(phdr, 0, sizeof(t_elf64_phdr));
    phdr->p_type = PT_PHDR;
    phdr->p_flags = PF_R;
    phdr->p_offset = layout->phdr_offset;
    phdr->p_vaddr = layout->base_offset + layout->phdr_offset;
    phdr->p_paddr = layout->base_offset + layout->phdr_offset;
    phdr->p_filesz = layout->num_phdrs * sizeof(t_elf64_phdr);
    phdr->p_memsz = layout->num_phdrs * sizeof(t_elf64_phdr);
    phdr->p_align = 8;
}

/* Build a PT_LOAD program header for a stage1 segment */
static void elf_build_stage1_load_phdr(t_elf64_phdr *phdr,
                                       const t_elf64_phdr *orig_phdr,
                                       const t_packer_layout *layout)
{
    ft_memset(phdr, 0, sizeof(t_elf64_phdr));
    phdr->p_type = PT_LOAD;
    phdr->p_flags = orig_phdr->p_flags;
    phdr->p_offset = layout->stage1_offset + orig_phdr->p_offset;
    phdr->p_vaddr = layout->base_offset + orig_phdr->p_vaddr;
    phdr->p_paddr = layout->base_offset + orig_phdr->p_vaddr;
    phdr->p_filesz = orig_phdr->p_filesz;
    phdr->p_memsz = orig_phdr->p_memsz;
    phdr->p_align = 0x1000;
}

/* Build the BRK extension segment program header */
static void elf_build_brk_phdr(t_elf64_phdr *phdr, const t_packer_layout *layout)
{
    ft_memset(phdr, 0, sizeof(t_elf64_phdr));
    phdr->p_type = PT_LOAD;
    phdr->p_flags = PF_R | PF_W;
    phdr->p_offset = 0;
    phdr->p_vaddr = layout->stage1_aligned_end;
    phdr->p_paddr = layout->stage1_aligned_end;
    phdr->p_filesz = 0;
    phdr->p_memsz = layout->guest_aligned_end - layout->stage1_aligned_end;
    phdr->p_align = 0x1000;
}

/* Build the GNU_STACK program header */
static void elf_build_stack_phdr(t_elf64_phdr *phdr)
{
    ft_memset(phdr, 0, sizeof(t_elf64_phdr));
    phdr->p_type = PT_GNU_STACK;
    phdr->p_flags = PF_R | PF_W;
    phdr->p_offset = 0;
    phdr->p_vaddr = 0;
    phdr->p_paddr = 0;
    phdr->p_filesz = 0;
    phdr->p_memsz = 0;
    phdr->p_align = 0x10;
}

/* Build all program headers */
int elf_build_phdrs(t_elf64_phdr *phdrs,
                    const t_packer_layout *layout,
                    const t_stage_info *stage1,
                    const uint8_t *stage1_raw)
{
    int phdr_idx = 0;

    elf_build_phdr_phdr(&phdrs[phdr_idx++], layout);

    t_elf64_ehdr *stage1_ehdr = (t_elf64_ehdr *)stage1->data;
    t_elf64_phdr *stage1_phdr = (t_elf64_phdr *)(stage1_raw + stage1_ehdr->e_phoff);

    for (int i = 0; i < stage1_ehdr->e_phnum; i++) {
        if (stage1_phdr[i].p_type == PT_LOAD) {
            elf_build_stage1_load_phdr(&phdrs[phdr_idx++], &stage1_phdr[i], layout);
        }
    }

    if (layout->need_brk_phdr) {
        elf_build_brk_phdr(&phdrs[phdr_idx++], layout);
    }

    elf_build_stack_phdr(&phdrs[phdr_idx++]);

    if (phdr_idx != layout->num_phdrs)
        return (-1);

    return (0);
}
