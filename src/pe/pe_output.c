/*
 * PE Output Writing Module
 *
 * Handles writing packed PE32/PE64 output files.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "../../include/format.h"
#include "../../include/packer_internal.h"
#include "../../include/pe.h"
#include "../../include/pe_builder.h"
#include "../../include/libft.h"

static int	calc_pe_layout(t_format_type pe_type, const t_stage_info *stage1,
			size_t stage2_size, size_t guest_size, t_packer_layout *layout)
{
	t_pe_dos_header		*dos;
	t_pe_nt_headers_common	*nt;
	int			num_sections;
	size_t			header_size;
	size_t			stage1_aligned;
	size_t			stage2_aligned;

	(void)pe_type;
	memset(layout, 0, sizeof(t_packer_layout));
	dos = (t_pe_dos_header *)stage1->data;
	nt = (t_pe_nt_headers_common *)(stage1->data + dos->e_lfanew);
	num_sections = nt->FileHeader.NumberOfSections;
	if (pe_type == FORMAT_TYPE_PE32)
	{
		header_size = sizeof(t_pe_dos_header) +
			sizeof(uint32_t) +
			sizeof(t_pe_coff_header) +
			sizeof(t_pe32_optional_header) +
			(num_sections * sizeof(t_pe_section_header));
	}
	else
	{
		header_size = sizeof(t_pe_dos_header) +
			sizeof(uint32_t) +
			sizeof(t_pe_coff_header) +
			sizeof(t_pe64_optional_header) +
			(num_sections * sizeof(t_pe_section_header));
	}
	header_size = (header_size + 0x1FF) & ~0x1FF;
	layout->first_segment_offset = header_size;
	layout->stage1_offset = header_size;
	stage1_aligned = (stage1->size + 0x1FF) & ~0x1FF;
	layout->stage2_offset = layout->stage1_offset + stage1_aligned;
	stage2_aligned = stage2_size > 0 ? ((stage2_size + 0x1FF) & ~0x1FF) : 0;
	layout->guest_offset = layout->stage2_offset + stage2_aligned;
	layout->manifest_offset = layout->guest_offset + guest_size;
	layout->num_phdrs = num_sections;
	return (0);
}

static int	build_dos_header(uint8_t *header_buf, uint32_t e_lfanew)
{
	t_pe_dos_header	*dos;

	dos = (t_pe_dos_header *)header_buf;
	dos->e_magic = PE_DOS_MAGIC;
	dos->e_cblp = 0x90;
	dos->e_cp = 0x03;
	dos->e_cparhdr = 0x04;
	dos->e_maxalloc = 0xFFFF;
	dos->e_sp = 0xB8;
	dos->e_lfarlc = 0x40;
	dos->e_lfanew = e_lfanew;
	return (0);
}

static int	build_pe32_optional_header(t_pe32_optional_header *opt,
			const t_pe_nt_headers_common *stage1_nt,
			t_pe_section_header *stage1_sections, int num_sections,
			uint32_t entry_rva, uint32_t image_base)
{
	uint32_t	max_rva;
	uint32_t	sect_end;
	int		i;
	t_pe_data_directory	reloc_dd;

	ft_memcpy(opt, (uint8_t *)stage1_nt + sizeof(t_pe_nt_headers_common),
		sizeof(t_pe32_optional_header));
	opt->AddressOfEntryPoint = entry_rva;
	opt->ImageBase = image_base;
	max_rva = 0;
	i = 0;
	while (i < num_sections)
	{
		sect_end = stage1_sections[i].VirtualAddress +
			stage1_sections[i].Misc.VirtualSize;
		if (sect_end > max_rva)
			max_rva = sect_end;
		i++;
	}
	opt->SizeOfImage = (max_rva + 0xFFF) & ~0xFFF;
	reloc_dd = opt->DataDirectory[PE_DD_BASERELOC];
	ft_bzero(opt->DataDirectory, sizeof(opt->DataDirectory));
	opt->DataDirectory[PE_DD_BASERELOC] = reloc_dd;
	return (0);
}

static int	build_pe64_optional_header(t_pe64_optional_header *opt,
			const t_pe_nt_headers_common *stage1_nt,
			t_pe_section_header *stage1_sections, int num_sections,
			uint32_t entry_rva, uint64_t image_base)
{
	uint32_t	max_rva;
	uint32_t	sect_end;
	int		i;
	t_pe_data_directory	reloc_dd;

	ft_memcpy(opt, (uint8_t *)stage1_nt + sizeof(t_pe_nt_headers_common),
		sizeof(t_pe64_optional_header));
	opt->AddressOfEntryPoint = entry_rva;
	opt->ImageBase = image_base;
	max_rva = 0;
	i = 0;
	while (i < num_sections)
	{
		sect_end = stage1_sections[i].VirtualAddress +
			stage1_sections[i].Misc.VirtualSize;
		if (sect_end > max_rva)
			max_rva = sect_end;
		i++;
	}
	opt->SizeOfImage = (max_rva + 0xFFF) & ~0xFFF;
	reloc_dd = opt->DataDirectory[PE_DD_BASERELOC];
	ft_bzero(opt->DataDirectory, sizeof(opt->DataDirectory));
	opt->DataDirectory[PE_DD_BASERELOC] = reloc_dd;
	return (0);
}

static int	build_section_headers(uint8_t *header_buf,
			const t_packer_layout *layout, t_pe_section_header *stage1_sections,
			int num_sections, size_t opt_header_size)
{
	t_pe_section_header	*sections;
	uint32_t		current_file_offset;
	uint32_t		section_size;
	int			i;

	sections = (t_pe_section_header *)(header_buf +
		sizeof(t_pe_dos_header) +
		sizeof(uint32_t) +
		sizeof(t_pe_coff_header) +
		opt_header_size);
	current_file_offset = (uint32_t)layout->first_segment_offset;
	i = 0;
	while (i < num_sections)
	{
		ft_memcpy(&sections[i], &stage1_sections[i],
			sizeof(t_pe_section_header));
		section_size = stage1_sections[i].SizeOfRawData;
		current_file_offset = (current_file_offset + 0x1FF) & ~0x1FF;
		sections[i].PointerToRawData = current_file_offset;
		current_file_offset += section_size;
		i++;
	}
	return (0);
}

static int	write_pe_headers(int out_fd, t_format_type pe_type,
			const t_stage_info *stage1, const t_packer_layout *layout,
			uint64_t image_base, uint64_t entry_rva)
{
	t_pe_dos_header		*stage1_dos;
	t_pe_nt_headers_common	*stage1_nt;
	int			num_sections;
	uint32_t		opt_header_size;
	t_pe_section_header	*stage1_sections;
	const uint32_t		e_lfanew = 0x40;
	size_t			header_size;
	uint8_t			*header_buf;
	uint8_t			*pe_ptr;
	t_pe_coff_header	*coff;
	int			result;

	stage1_dos = (t_pe_dos_header *)stage1->data;
	stage1_nt = (t_pe_nt_headers_common *)(stage1->data + stage1_dos->e_lfanew);
	num_sections = stage1_nt->FileHeader.NumberOfSections;
	opt_header_size = stage1_nt->FileHeader.SizeOfOptionalHeader;
	stage1_sections = (t_pe_section_header *)(
		stage1->data + stage1_dos->e_lfanew +
		sizeof(uint32_t) + sizeof(t_pe_coff_header) + opt_header_size);
	if (pe_type == FORMAT_TYPE_PE32)
	{
		header_size = e_lfanew +
			sizeof(uint32_t) +
			sizeof(t_pe_coff_header) +
			sizeof(t_pe32_optional_header) +
			(num_sections * sizeof(t_pe_section_header));
	}
	else
	{
		header_size = e_lfanew +
			sizeof(uint32_t) +
			sizeof(t_pe_coff_header) +
			sizeof(t_pe64_optional_header) +
			(num_sections * sizeof(t_pe_section_header));
	}
	header_size = (header_size + 0x1FF) & ~0x1FF;
	header_buf = calloc(1, header_size);
	if (!header_buf)
		return (-1);
	build_dos_header(header_buf, e_lfanew);
	*(uint32_t *)(header_buf + e_lfanew) = PE_SIGNATURE;
	pe_ptr = header_buf + e_lfanew + sizeof(uint32_t);
	coff = (t_pe_coff_header *)pe_ptr;
	ft_memcpy(coff, &stage1_nt->FileHeader, sizeof(t_pe_coff_header));
	pe_ptr += sizeof(t_pe_coff_header);
	if (pe_type == FORMAT_TYPE_PE32)
	{
		build_pe32_optional_header((t_pe32_optional_header *)pe_ptr,
			stage1_nt, stage1_sections, num_sections,
			(uint32_t)entry_rva, (uint32_t)image_base);
		pe_ptr += sizeof(t_pe32_optional_header);
	}
	else
	{
		build_pe64_optional_header((t_pe64_optional_header *)pe_ptr,
			stage1_nt, stage1_sections, num_sections,
			(uint32_t)entry_rva, image_base);
		pe_ptr += sizeof(t_pe64_optional_header);
	}
	build_section_headers(header_buf, layout, stage1_sections, num_sections,
		pe_type == FORMAT_TYPE_PE32 ? sizeof(t_pe32_optional_header)
			: sizeof(t_pe64_optional_header));
	result = writer_write_all(out_fd, header_buf, header_size);
	free(header_buf);
	return (result);
}

static int	extract_pe_base_and_entry(t_format_type pe_type,
			const t_stage_info *stage1, uint64_t *image_base,
			uint32_t *entry_rva)
{
	t_pe_dos_header		*stage1_dos;
	t_pe_nt_headers_common	*stage1_nt;
	t_pe32_optional_header	*opt32;
	t_pe64_optional_header	*opt64;

	stage1_dos = (t_pe_dos_header *)stage1->data;
	stage1_nt = (t_pe_nt_headers_common *)(stage1->data + stage1_dos->e_lfanew);
	if (pe_type == FORMAT_TYPE_PE32)
	{
		opt32 = (t_pe32_optional_header *)((uint8_t *)stage1_nt +
			sizeof(t_pe_nt_headers_common));
		*image_base = opt32->ImageBase;
		*entry_rva = opt32->AddressOfEntryPoint;
	}
	else
	{
		opt64 = (t_pe64_optional_header *)((uint8_t *)stage1_nt +
			sizeof(t_pe_nt_headers_common));
		*image_base = opt64->ImageBase;
		*entry_rva = opt64->AddressOfEntryPoint;
	}
	return (0);
}

static int	write_pe_stage1_sections(int out_fd, const t_stage_info *stage1)
{
	t_pe_dos_header		*s1_dos;
	t_pe_nt_headers_common	*s1_nt;
	uint32_t		s1_opt_size;
	t_pe_section_header	*s1_sections;
	int			i;
	t_pe_section_header	*sect;
	off_t			current;
	uint32_t		aligned_offset;
	uint8_t			*section_data;

	s1_dos = (t_pe_dos_header *)stage1->data;
	s1_nt = (t_pe_nt_headers_common *)(stage1->data + s1_dos->e_lfanew);
	s1_opt_size = s1_nt->FileHeader.SizeOfOptionalHeader;
	s1_sections = (t_pe_section_header *)(stage1->data + s1_dos->e_lfanew +
		sizeof(uint32_t) + sizeof(t_pe_coff_header) + s1_opt_size);
	i = 0;
	while (i < s1_nt->FileHeader.NumberOfSections)
	{
		sect = &s1_sections[i];
		if (sect->SizeOfRawData != 0)
		{
			current = file_pos_get(out_fd);
			if (current < 0)
				return (-1);
			aligned_offset = ((uint32_t)current + 0x1FF) & ~0x1FF;
			if (writer_pad_to(out_fd, current, aligned_offset) < 0)
				return (-1);
			section_data = stage1->data + sect->PointerToRawData;
			if (writer_write_all(out_fd, section_data,
				sect->SizeOfRawData) < 0)
				return (-1);
		}
		i++;
	}
	return (0);
}

int	write_pe_output(int out_fd, t_format_type pe_type,
		const t_stage_info *stage1, const uint8_t *stage2_data,
		size_t stage2_size, const t_stage_info *guest, uint64_t guest_entry,
		const uint8_t *key, const uint8_t *nonce,
		const t_packer_options *opts)
{
	t_packer_layout	layout;
	uint64_t	image_base;
	uint32_t	entry_rva;
	off_t		current;

	(void)guest_entry;
	if (calc_pe_layout(pe_type, stage1, stage2_size, guest->size,
		&layout) < 0)
	{
		fprintf(stderr, "Error: Failed to calculate PE layout\n");
		return (-1);
	}
	extract_pe_base_and_entry(pe_type, stage1, &image_base, &entry_rva);
	if (write_pe_headers(out_fd, pe_type, stage1, &layout, image_base,
		entry_rva) < 0)
	{
		fprintf(stderr, "Error: Failed to write PE headers\n");
		return (-1);
	}
	current = file_pos_get(out_fd);
	if (current < 0)
		return (-1);
	if (writer_pad_to(out_fd, current, layout.first_segment_offset) < 0)
		return (-1);
	if (write_pe_stage1_sections(out_fd, stage1) < 0)
		return (-1);
	current = file_pos_get(out_fd);
	if (current < 0)
		return (-1);
	if (writer_pad_to(out_fd, current, layout.stage2_offset) < 0)
		return (-1);
	if (write_pe_stage2(out_fd, stage2_data, stage2_size, &layout) < 0)
		return (-1);
	if (write_pe_guest(out_fd, guest, key, nonce) < 0)
		return (-1);
	if (write_pe_manifest(out_fd, &layout, guest, stage2_size, guest_entry,
		image_base, opts ? opts->key_interactive : 0, key, nonce) < 0)
		return (-1);
	return (0);
}
