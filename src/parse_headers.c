#include <elf.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "packer_data.h"
#include "packer_errors.h"

int	parse_elf_headers(t_packer_data *packer_data) {
	if (!packer_data || !packer_data->mapped_data)
		return E_INVALID_ARGUMENTS;
	packer_data->elf_headers = packer_data->mapped_data;
	packer_data->e_phnum = packer_data->elf_headers->e_phnum;
	packer_data->e_phoff = packer_data->elf_headers->e_phoff;
	return (OK);
}

void print_elf_headers(Elf64_Ehdr *elf_headers) {
	if (!elf_headers)
		return;
	printf("ELF Header:\n");
	printf("  Magic:   %02x %02x %02x %02x\n",
		elf_headers->e_ident[EI_MAG0],
		elf_headers->e_ident[EI_MAG1],
		elf_headers->e_ident[EI_MAG2],
		elf_headers->e_ident[EI_MAG3]);
	printf("  Class:                             %d\n", elf_headers->e_ident[EI_CLASS]);
	printf("  Data:                              %d\n", elf_headers->e_ident[EI_DATA]);
	printf("  Version:                           %d\n", elf_headers->e_ident[EI_VERSION]);
	printf("  OS/ABI:                            %d\n", elf_headers->e_ident[EI_OSABI]);
	printf("  ABI Version:                       %d\n", elf_headers->e_ident[EI_ABIVERSION]);
	printf("  Type:                              %d\n", elf_headers->e_type);
	printf("  Machine:                           %d\n", elf_headers->e_machine);
	printf("  Version:                           %d\n", elf_headers->e_version);
	printf("  Entry point address:               %#lx\n", elf_headers->e_entry);
	printf("  Start of program headers:          %#lx\n", elf_headers->e_phoff);
	printf("  Number of program headers:         %d\n", elf_headers->e_phnum);
	printf("  Size of program headers:           %d\n", elf_headers->e_phentsize);
	printf("  Start of section headers:          %#lx\n", elf_headers->e_shoff);
	printf("  Number of section headers:         %d\n", elf_headers->e_shnum);
	printf("  Size of section headers:           %d\n", elf_headers->e_shentsize);
	printf("  Section header string table index: %d\n", elf_headers->e_shstrndx);
}

int parse_program_headers(t_packer_data *packer_data) {
	if (!packer_data || !packer_data->mapped_data || !packer_data->elf_headers || !packer_data->elf_headers->e_phoff || !packer_data->elf_headers->e_phnum)
		return E_INVALID_ARGUMENTS;
	packer_data->program_headers  = (Elf64_Phdr *)(packer_data->mapped_data + packer_data->elf_headers->e_phoff);
	return (OK);
}

void print_program_headers(Elf64_Phdr *program_headers) {
	if (!program_headers)
		return;
	printf("Program Header:\n");
	printf("  Type:           %d\n", program_headers->p_type);
	printf("  Offset:         %#lx\n", program_headers->p_offset);
	printf("  Virtual Address: %#lx\n", program_headers->p_vaddr);
	printf("  Physical Address: %#lx\n", program_headers->p_paddr);
	printf("  File Size:      %ld\n", program_headers->p_filesz);
	printf("  Memory Size:    %ld\n", program_headers->p_memsz);
	printf("  Flags:          %d\n", program_headers->p_flags);
	printf("  Alignment:      %ld\n", program_headers->p_align);
}

int parse_headers(t_packer_data *packer_data) {
	int ret;
	if (!packer_data || !packer_data->mapped_data)
		return E_INVALID_ARGUMENTS;
	ret = parse_elf_headers(packer_data);
	if (ret != OK)
		return ret;
	ret = parse_program_headers(packer_data);
	return ret;
}