/*
 * PE Builder Module
 *
 * This module constructs the PE headers (DOS header, NT headers, section headers)
 * for Windows output files.
 */

#include <string.h>
#include <stdio.h>
#include "../../include/packer_internal.h"
#include "../../include/pe.h"
#include "../../include/libft.h"

static void	pe_build_dos_header(t_pe_dos_header *dos)
{
	ft_bzero(dos, sizeof(t_pe_dos_header));
	dos->e_magic = PE_DOS_MAGIC;
	dos->e_cblp = 0x90;
	dos->e_cp = 0x03;
	dos->e_cparhdr = 0x04;
	dos->e_maxalloc = 0xFFFF;
	dos->e_sp = 0xB8;
	dos->e_lfarlc = 0x40;
	dos->e_lfanew = 0x40;
}

int	pe_build_nt_headers_pe32(t_pe32_nt_headers *nt,
		const t_packer_layout *layout, uint64_t entry_point,
		int num_sections, uint64_t image_base)
{
	ft_bzero(nt, sizeof(t_pe32_nt_headers));
	nt->Signature = PE_SIGNATURE;
	nt->FileHeader.Machine = PE_MACHINE_I386;
	nt->FileHeader.NumberOfSections = num_sections;
	nt->FileHeader.TimeDateStamp = 0;
	nt->FileHeader.PointerToSymbolTable = 0;
	nt->FileHeader.NumberOfSymbols = 0;
	nt->FileHeader.SizeOfOptionalHeader = sizeof(t_pe32_optional_header);
	nt->FileHeader.Characteristics = PE_CHAR_EXECUTABLE_IMAGE |
		PE_CHAR_32BIT_MACHINE;
	nt->OptionalHeader.Magic = PE_OPT_MAGIC_PE32;
	nt->OptionalHeader.MajorLinkerVersion = 14;
	nt->OptionalHeader.MinorLinkerVersion = 0;
	nt->OptionalHeader.SizeOfCode = 0;
	nt->OptionalHeader.SizeOfInitializedData = 0;
	nt->OptionalHeader.SizeOfUninitializedData = 0;
	nt->OptionalHeader.AddressOfEntryPoint = (uint32_t)(
		entry_point - image_base);
	nt->OptionalHeader.BaseOfCode = 0x1000;
	nt->OptionalHeader.BaseOfData = 0x2000;
	nt->OptionalHeader.ImageBase = (uint32_t)image_base;
	nt->OptionalHeader.SectionAlignment = 0x1000;
	nt->OptionalHeader.FileAlignment = 0x200;
	nt->OptionalHeader.MajorOperatingSystemVersion = 6;
	nt->OptionalHeader.MinorOperatingSystemVersion = 0;
	nt->OptionalHeader.MajorImageVersion = 1;
	nt->OptionalHeader.MinorImageVersion = 0;
	nt->OptionalHeader.MajorSubsystemVersion = 6;
	nt->OptionalHeader.MinorSubsystemVersion = 0;
	nt->OptionalHeader.Win32VersionValue = 0;
	nt->OptionalHeader.SizeOfImage = (uint32_t)layout->guest_aligned_end;
	nt->OptionalHeader.SizeOfHeaders = 0x400;
	nt->OptionalHeader.CheckSum = 0;
	nt->OptionalHeader.Subsystem = PE_SUBSYSTEM_WINDOWS_CUI;
	nt->OptionalHeader.DllCharacteristics = PE_DLLCHAR_DYNAMIC_BASE |
		PE_DLLCHAR_NX_COMPAT;
	nt->OptionalHeader.SizeOfStackReserve = 0x100000;
	nt->OptionalHeader.SizeOfStackCommit = 0x1000;
	nt->OptionalHeader.SizeOfHeapReserve = 0x100000;
	nt->OptionalHeader.SizeOfHeapCommit = 0x1000;
	nt->OptionalHeader.LoaderFlags = 0;
	nt->OptionalHeader.NumberOfRvaAndSizes = PE_DD_NUMBER;
	return (0);
}

int	pe_build_nt_headers_pe64(t_pe64_nt_headers *nt,
		const t_packer_layout *layout, uint64_t entry_point,
		int num_sections, uint64_t image_base)
{
	ft_bzero(nt, sizeof(t_pe64_nt_headers));
	nt->Signature = PE_SIGNATURE;
	nt->FileHeader.Machine = PE_MACHINE_AMD64;
	nt->FileHeader.NumberOfSections = num_sections;
	nt->FileHeader.TimeDateStamp = 0;
	nt->FileHeader.PointerToSymbolTable = 0;
	nt->FileHeader.NumberOfSymbols = 0;
	nt->FileHeader.SizeOfOptionalHeader = sizeof(t_pe64_optional_header);
	nt->FileHeader.Characteristics = PE_CHAR_EXECUTABLE_IMAGE |
		PE_CHAR_LARGE_ADDRESS_AWARE;
	nt->OptionalHeader.Magic = PE_OPT_MAGIC_PE32_PLUS;
	nt->OptionalHeader.MajorLinkerVersion = 14;
	nt->OptionalHeader.MinorLinkerVersion = 0;
	nt->OptionalHeader.SizeOfCode = 0;
	nt->OptionalHeader.SizeOfInitializedData = 0;
	nt->OptionalHeader.SizeOfUninitializedData = 0;
	nt->OptionalHeader.AddressOfEntryPoint = (uint32_t)(
		entry_point - image_base);
	nt->OptionalHeader.BaseOfCode = 0x1000;
	nt->OptionalHeader.ImageBase = image_base;
	nt->OptionalHeader.SectionAlignment = 0x1000;
	nt->OptionalHeader.FileAlignment = 0x200;
	nt->OptionalHeader.MajorOperatingSystemVersion = 6;
	nt->OptionalHeader.MinorOperatingSystemVersion = 0;
	nt->OptionalHeader.MajorImageVersion = 1;
	nt->OptionalHeader.MinorImageVersion = 0;
	nt->OptionalHeader.MajorSubsystemVersion = 6;
	nt->OptionalHeader.MinorSubsystemVersion = 0;
	nt->OptionalHeader.Win32VersionValue = 0;
	nt->OptionalHeader.SizeOfImage = (uint32_t)layout->guest_aligned_end;
	nt->OptionalHeader.SizeOfHeaders = 0x400;
	nt->OptionalHeader.CheckSum = 0;
	nt->OptionalHeader.Subsystem = PE_SUBSYSTEM_WINDOWS_CUI;
	nt->OptionalHeader.DllCharacteristics = PE_DLLCHAR_DYNAMIC_BASE |
		PE_DLLCHAR_NX_COMPAT | PE_DLLCHAR_HIGH_ENTROPY_VA;
	nt->OptionalHeader.SizeOfStackReserve = 0x100000;
	nt->OptionalHeader.SizeOfStackCommit = 0x1000;
	nt->OptionalHeader.SizeOfHeapReserve = 0x100000;
	nt->OptionalHeader.SizeOfHeapCommit = 0x1000;
	nt->OptionalHeader.LoaderFlags = 0;
	nt->OptionalHeader.NumberOfRvaAndSizes = PE_DD_NUMBER;
	return (0);
}

int	pe_build_section_header(t_pe_section_header *sect, const char *name,
		uint64_t virtual_address, uint32_t virtual_size,
		uint32_t file_offset, uint32_t file_size, uint32_t characteristics)
{
	size_t	name_len;

	ft_bzero(sect, sizeof(t_pe_section_header));
	name_len = strlen(name);
	if (name_len > PE_SECTION_NAME_SIZE)
		name_len = PE_SECTION_NAME_SIZE;
	ft_memcpy(sect->Name, name, name_len);
	sect->Misc.VirtualSize = virtual_size;
	sect->VirtualAddress = (uint32_t)(virtual_address & 0xFFFFFFFF);
	sect->SizeOfRawData = file_size;
	sect->PointerToRawData = file_offset;
	sect->PointerToRelocations = 0;
	sect->PointerToLinenumbers = 0;
	sect->NumberOfRelocations = 0;
	sect->NumberOfLinenumbers = 0;
	sect->Characteristics = characteristics;
	return (0);
}

int	pe_build_section_headers(t_pe_section_header *sects,
		const t_packer_layout *layout, const t_stage_info *stage1,
		const uint8_t *stage1_raw, uint64_t image_base)
{
	int			sect_idx;
	int			i;
	t_pe_dos_header		*stage1_dos;
	t_pe_nt_headers_common	*stage1_nt;
	t_pe_section_header	*stage1_sects;
	t_pe_section_header	*orig_sect;
	uint64_t		new_vaddr;
	uint32_t		new_file_offset;
	char			name[9];

	sect_idx = 0;
	stage1_dos = (t_pe_dos_header *)stage1->data;
	stage1_nt = (t_pe_nt_headers_common *)(stage1_raw +
		stage1_dos->e_lfanew);
	stage1_sects = pe_get_section_headers(stage1_raw);
	i = 0;
	while (i < stage1_nt->FileHeader.NumberOfSections)
	{
		orig_sect = &stage1_sects[i];
		if (!(orig_sect->Characteristics & PE_SCN_MEM_DISCARDABLE))
		{
			new_vaddr = image_base + orig_sect->VirtualAddress;
			new_file_offset = (uint32_t)(layout->stage1_offset +
				orig_sect->PointerToRawData);
			if (orig_sect->Name[0] == '.')
				ft_memcpy(name, orig_sect->Name, 8);
			else if (i < 10)
			{
				name[0] = '.';
				name[1] = 'w';
				name[2] = 'd';
				name[3] = '0' + i;
				name[4] = '\0';
			}
			else if (i < 100)
			{
				name[0] = '.';
				name[1] = 'w';
				name[2] = 'd';
				name[3] = '0' + (i / 10);
				name[4] = '0' + (i % 10);
				name[5] = '\0';
			}
			else
			{
				name[0] = '.';
				name[1] = 'w';
				name[2] = 'd';
				name[3] = 'x';
				name[4] = '\0';
			}
			pe_build_section_header(&sects[sect_idx++],
				name, new_vaddr, orig_sect->Misc.VirtualSize,
				new_file_offset, orig_sect->SizeOfRawData,
				orig_sect->Characteristics);
		}
		i++;
	}
	return (sect_idx);
}

int	pe_build_header_pe32(uint8_t *buf, size_t buf_size,
		const t_packer_layout *layout, const t_stage_info *stage1,
		const uint8_t *stage1_raw, uint64_t entry_point,
		uint64_t image_base)
{
	t_pe_dos_header		*stage1_dos;
	t_pe_nt_headers_common	*stage1_nt;
	int			num_sections;
	size_t			header_size;
	uint8_t			*ptr;
	t_pe32_nt_headers	*nt;
	t_pe_section_header	*sects;
	int			actual_sections;

	stage1_dos = (t_pe_dos_header *)stage1->data;
	stage1_nt = (t_pe_nt_headers_common *)(stage1_raw +
		stage1_dos->e_lfanew);
	num_sections = stage1_nt->FileHeader.NumberOfSections;
	header_size = sizeof(t_pe_dos_header) +
		sizeof(uint32_t) +
		sizeof(t_pe_coff_header) +
		sizeof(t_pe32_optional_header) +
		(num_sections * sizeof(t_pe_section_header));
	header_size = (header_size + 0x1FF) & ~0x1FF;
	if (buf_size < header_size)
		return (-1);
	ptr = buf;
	pe_build_dos_header((t_pe_dos_header *)ptr);
	ptr += sizeof(t_pe_dos_header);
	*(uint32_t *)ptr = PE_SIGNATURE;
	ptr += sizeof(uint32_t);
	nt = (t_pe32_nt_headers *)ptr;
	pe_build_nt_headers_pe32(nt, layout, entry_point, num_sections,
		image_base);
	ptr += sizeof(t_pe_coff_header) + sizeof(t_pe32_optional_header);
	sects = (t_pe_section_header *)ptr;
	actual_sections = pe_build_section_headers(sects, layout, stage1,
		stage1_raw, image_base);
	if (actual_sections != num_sections)
		return (-1);
	return ((int)header_size);
}

int	pe_build_header_pe64(uint8_t *buf, size_t buf_size,
		const t_packer_layout *layout, const t_stage_info *stage1,
		const uint8_t *stage1_raw, uint64_t entry_point,
		uint64_t image_base)
{
	t_pe_dos_header		*stage1_dos;
	t_pe_nt_headers_common	*stage1_nt;
	int			num_sections;
	size_t			header_size;
	uint8_t			*ptr;
	t_pe64_nt_headers	*nt;
	t_pe_section_header	*sects;
	int			actual_sections;

	stage1_dos = (t_pe_dos_header *)stage1->data;
	stage1_nt = (t_pe_nt_headers_common *)(stage1_raw +
		stage1_dos->e_lfanew);
	num_sections = stage1_nt->FileHeader.NumberOfSections;
	header_size = sizeof(t_pe_dos_header) +
		sizeof(uint32_t) +
		sizeof(t_pe_coff_header) +
		sizeof(t_pe64_optional_header) +
		(num_sections * sizeof(t_pe_section_header));
	header_size = (header_size + 0x1FF) & ~0x1FF;
	if (buf_size < header_size)
		return (-1);
	ptr = buf;
	pe_build_dos_header((t_pe_dos_header *)ptr);
	ptr += sizeof(t_pe_dos_header);
	*(uint32_t *)ptr = PE_SIGNATURE;
	ptr += sizeof(uint32_t);
	nt = (t_pe64_nt_headers *)ptr;
	pe_build_nt_headers_pe64(nt, layout, entry_point, num_sections,
		image_base);
	ptr += sizeof(t_pe_coff_header) + sizeof(t_pe64_optional_header);
	sects = (t_pe_section_header *)ptr;
	actual_sections = pe_build_section_headers(sects, layout, stage1,
		stage1_raw, image_base);
	if (actual_sections != num_sections)
		return (-1);
	return ((int)header_size);
}

int	pe_calc_header_size(int num_sections)
{
	size_t	header_size;

	header_size = sizeof(t_pe_dos_header) +
		sizeof(uint32_t) +
		sizeof(t_pe_coff_header) +
		sizeof(t_pe64_optional_header) +
		(num_sections * sizeof(t_pe_section_header));
	return ((int)((header_size + 0x1FF) & ~0x1FF));
}

void	pe_set_import_directory(t_pe_data_directory *dd,
		uint32_t rva, uint32_t size)
{
	dd->VirtualAddress = rva;
	dd->Size = size;
}

void	pe_set_relocation_directory(t_pe_data_directory *dd,
		uint32_t rva, uint32_t size)
{
	dd->VirtualAddress = rva;
	dd->Size = size;
}
