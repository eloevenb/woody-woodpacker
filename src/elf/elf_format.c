/*
 * ELF64 Format Implementation
 *
 * This module implements the t_format_ops interface for ELF64 executables.
 */

#include <string.h>
#include <stdlib.h>
#include "../../include/format.h"
#include "../../include/elf.h"
#include "../../include/packer_internal.h"
#include "../../include/libft.h"

typedef struct s_elf64_context
{
	t_elf64_ehdr	ehdr;
	t_elf64_phdr	*phdrs;
	int		num_phdrs;
} t_elf64_context;

static int	elf64_detect(const uint8_t *data, size_t size)
{
	const t_elf64_ehdr	*ehdr;

	if (!data || size < sizeof(t_elf64_ehdr))
		return (0);
	ehdr = (const t_elf64_ehdr *)data;
	if (ehdr->e_ident[0] != 0x7f ||
		ehdr->e_ident[1] != 'E' ||
		ehdr->e_ident[2] != 'L' ||
		ehdr->e_ident[3] != 'F')
		return (0);
	if (ehdr->e_ident[4] != ELFCLASS64)
		return (0);
	if (ehdr->e_ident[5] != ELFDATA2LSB)
		return (0);
	return (1);
}

static int	elf64_parse(const uint8_t *data, size_t size, t_exec_info *info)
{
	const t_elf64_ehdr	*ehdr;
	t_elf64_context		*ctx;
	size_t			phdr_table_size;
	int			i;
	t_format_segment	*seg;
	uint64_t		hull_start;
	uint64_t		hull_end;
	uint64_t		seg_end;

	if (!data || !info || size < sizeof(t_elf64_ehdr))
		return (-1);
	ehdr = (const t_elf64_ehdr *)data;
	if (!elf_check_header(ehdr))
		return (-1);
	ctx = calloc(1, sizeof(t_elf64_context));
	if (!ctx)
		return (-1);
	ft_memcpy(&ctx->ehdr, ehdr, sizeof(t_elf64_ehdr));
	if (ehdr->e_phoff == 0 || ehdr->e_phnum == 0)
	{
		free(ctx);
		return (-1);
	}
	phdr_table_size = (size_t)ehdr->e_phnum * sizeof(t_elf64_phdr);
	if (ehdr->e_phoff + phdr_table_size > size)
	{
		free(ctx);
		return (-1);
	}
	ctx->num_phdrs = ehdr->e_phnum;
	ctx->phdrs = malloc(phdr_table_size);
	if (!ctx->phdrs)
	{
		free(ctx);
		return (-1);
	}
	ft_memcpy(ctx->phdrs, data + ehdr->e_phoff, phdr_table_size);
	info->format_type = FORMAT_TYPE_ELF64;
	info->entry_point = ehdr->e_entry;
	info->machine_type = ehdr->e_machine;
	info->word_size = 64;
	info->endianness = FORMAT_ENDIAN_LITTLE;
	if (ehdr->e_type == ET_DYN)
		info->exec_type = EXEC_TYPE_POSITION_INDEP;
	else if (ehdr->e_type == ET_EXEC)
		info->exec_type = EXEC_TYPE_DYNAMIC;
	else
		info->exec_type = EXEC_TYPE_UNKNOWN;
	info->num_segments = 0;
	i = 0;
	while (i < ehdr->e_phnum && info->num_segments < FORMAT_MAX_SEGMENTS)
	{
		if (ctx->phdrs[i].p_type == PT_LOAD)
		{
			seg = &info->segments[info->num_segments++];
			seg->vaddr = ctx->phdrs[i].p_vaddr;
			seg->paddr = ctx->phdrs[i].p_paddr;
			seg->file_offset = ctx->phdrs[i].p_offset;
			seg->file_size = ctx->phdrs[i].p_filesz;
			seg->mem_size = ctx->phdrs[i].p_memsz;
			seg->prot = phdr_get_prot(&ctx->phdrs[i]);
			seg->align = ctx->phdrs[i].p_align;
		}
		i++;
	}
	info->has_dynamic = 0;
	i = 0;
	while (i < ehdr->e_phnum)
	{
		if (ctx->phdrs[i].p_type == PT_DYNAMIC)
		{
			info->has_dynamic = 1;
			info->dynamic_offset = ctx->phdrs[i].p_offset;
			info->dynamic_vaddr = ctx->phdrs[i].p_vaddr;
			info->dynamic_size = ctx->phdrs[i].p_filesz;
			break;
		}
		i++;
	}
	info->has_interpreter = 0;
	i = 0;
	while (i < ehdr->e_phnum)
	{
		if (ctx->phdrs[i].p_type == PT_INTERP)
		{
			if (ctx->phdrs[i].p_offset + ctx->phdrs[i].p_filesz <= size &&
				ctx->phdrs[i].p_filesz < sizeof(info->interpreter))
			{
				ft_memcpy(info->interpreter,
					data + ctx->phdrs[i].p_offset,
					ctx->phdrs[i].p_filesz);
				info->interpreter[ctx->phdrs[i].p_filesz - 1] = '\0';
				info->has_interpreter = 1;
			}
			break;
		}
		i++;
	}
	hull_start = (uint64_t)-1;
	hull_end = 0;
	i = 0;
	while (i < info->num_segments)
	{
		if (info->segments[i].vaddr < hull_start)
			hull_start = info->segments[i].vaddr;
		seg_end = info->segments[i].vaddr + info->segments[i].mem_size;
		if (seg_end > hull_end)
			hull_end = seg_end;
		i++;
	}
	info->hull_start = hull_start;
	info->hull_end = hull_end;
	info->format_data = ctx;
	info->format_data_size = sizeof(t_elf64_context);
	return (0);
}

static void	elf64_free_info(t_exec_info *info)
{
	t_elf64_context	*ctx;

	if (!info || !info->format_data)
		return;
	ctx = (t_elf64_context *)info->format_data;
	if (ctx->phdrs)
		free(ctx->phdrs);
	free(ctx);
	info->format_data = NULL;
}

static int	elf64_calc_hull(const t_exec_info *info, uint64_t *hull_start,
			uint64_t *hull_end)
{
	if (!info || !hull_start || !hull_end)
		return (-1);
	*hull_start = info->hull_start;
	*hull_end = info->hull_end;
	return (0);
}

static int	elf64_count_segments(const t_exec_info *info)
{
	if (!info)
		return (-1);
	return (info->num_segments);
}

static int	elf64_get_segment(const t_exec_info *info, int index,
			t_format_segment *segment)
{
	if (!info || !segment || index < 0 || index >= info->num_segments)
		return (-1);
	ft_memcpy(segment, &info->segments[index], sizeof(t_format_segment));
	return (0);
}

static int	elf64_is_relocatable(const t_exec_info *info)
{
	if (!info)
		return (0);
	if (info->exec_type == EXEC_TYPE_POSITION_INDEP &&
		info->hull_start == 0)
		return (1);
	return (0);
}

static uint64_t	elf64_get_base_address(const t_exec_info *info)
{
	if (!info)
		return (0);
	if (!elf64_is_relocatable(info))
		return (info->hull_start);
	return (0);
}

static int	elf64_apply_relocations(uint8_t *data, size_t size,
			uint64_t base_offset)
{
	return (relocations_apply(data, size, base_offset));
}

static int	elf64_build_header(uint8_t *buf, size_t buf_size,
			uint64_t entry_point, uint64_t phdr_offset, int num_phdrs)
{
	t_elf64_ehdr	*ehdr;

	if (!buf || buf_size < sizeof(t_elf64_ehdr))
		return (-1);
	ehdr = (t_elf64_ehdr *)buf;
	ft_bzero(ehdr, sizeof(t_elf64_ehdr));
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
	ehdr->e_phoff = phdr_offset;
	ehdr->e_shoff = 0;
	ehdr->e_flags = 0;
	ehdr->e_ehsize = sizeof(t_elf64_ehdr);
	ehdr->e_phentsize = sizeof(t_elf64_phdr);
	ehdr->e_phnum = num_phdrs;
	ehdr->e_shentsize = 0;
	ehdr->e_shnum = 0;
	ehdr->e_shstrndx = 0;
	return (sizeof(t_elf64_ehdr));
}

static int	elf64_build_load_phdr(uint8_t *buf, size_t buf_size,
			uint64_t file_offset, uint64_t vaddr, uint64_t file_size,
			uint64_t mem_size, uint32_t prot)
{
	t_elf64_phdr	*phdr;

	if (!buf || buf_size < sizeof(t_elf64_phdr))
		return (-1);
	phdr = (t_elf64_phdr *)buf;
	ft_bzero(phdr, sizeof(t_elf64_phdr));
	phdr->p_type = PT_LOAD;
	phdr->p_flags = 0;
	if (prot & PROT_READ)
		phdr->p_flags |= PF_R;
	if (prot & PROT_WRITE)
		phdr->p_flags |= PF_W;
	if (prot & PROT_EXEC)
		phdr->p_flags |= PF_X;
	phdr->p_offset = file_offset;
	phdr->p_vaddr = vaddr;
	phdr->p_paddr = vaddr;
	phdr->p_filesz = file_size;
	phdr->p_memsz = mem_size;
	phdr->p_align = 0x1000;
	return (sizeof(t_elf64_phdr));
}

static int	elf64_build_phdr_phdr(uint8_t *buf, size_t buf_size,
			uint64_t phdr_offset, size_t phdr_struct_size, int num_phdrs,
			uint64_t base_addr)
{
	t_elf64_phdr	*phdr;

	(void)phdr_struct_size;
	if (!buf || buf_size < sizeof(t_elf64_phdr))
		return (-1);
	phdr = (t_elf64_phdr *)buf;
	ft_bzero(phdr, sizeof(t_elf64_phdr));
	phdr->p_type = PT_PHDR;
	phdr->p_flags = PF_R;
	phdr->p_offset = phdr_offset;
	phdr->p_vaddr = base_addr + phdr_offset;
	phdr->p_paddr = base_addr + phdr_offset;
	phdr->p_filesz = num_phdrs * sizeof(t_elf64_phdr);
	phdr->p_memsz = num_phdrs * sizeof(t_elf64_phdr);
	phdr->p_align = 8;
	return (sizeof(t_elf64_phdr));
}

static int	elf64_build_stack_phdr(uint8_t *buf, size_t buf_size)
{
	t_elf64_phdr	*phdr;

	if (!buf || buf_size < sizeof(t_elf64_phdr))
		return (-1);
	phdr = (t_elf64_phdr *)buf;
	ft_bzero(phdr, sizeof(t_elf64_phdr));
	phdr->p_type = PT_GNU_STACK;
	phdr->p_flags = PF_R | PF_W;
	phdr->p_offset = 0;
	phdr->p_vaddr = 0;
	phdr->p_paddr = 0;
	phdr->p_filesz = 0;
	phdr->p_memsz = 0;
	phdr->p_align = 0x10;
	return (sizeof(t_elf64_phdr));
}

const t_format_ops	g_elf64_format_ops = {
	.type = FORMAT_TYPE_ELF64,
	.name = "ELF64",
	.magic = (const uint8_t *)"\x7f" "ELF",
	.magic_size = 4,
	.detect = elf64_detect,
	.parse = elf64_parse,
	.free_info = elf64_free_info,
	.calc_hull = elf64_calc_hull,
	.count_segments = elf64_count_segments,
	.get_segment = elf64_get_segment,
	.is_relocatable = elf64_is_relocatable,
	.get_base_address = elf64_get_base_address,
	.apply_relocations = elf64_apply_relocations,
	.build_header = elf64_build_header,
	.header_size = sizeof(t_elf64_ehdr),
	.build_load_phdr = elf64_build_load_phdr,
	.phdr_size = sizeof(t_elf64_phdr),
	.build_phdr_phdr = elf64_build_phdr_phdr,
	.build_stack_phdr = elf64_build_stack_phdr,
};
