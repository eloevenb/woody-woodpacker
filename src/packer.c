/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   packer.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: eloevenb <eloevenb@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/24 05:26:33 by eloevenb          #+#    #+#             */
/*   Updated: 2025/08/24 18:10:35 by eloevenb         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <elf.h>
#include <errno.h>
#include "packer.h"
#include "libft.h"


t_binary *load_binary(const char *path)
{
    t_binary	*binary;
    struct stat	st;

    if (!path)
        return (NULL);

    binary = (t_binary *) malloc(sizeof(t_binary));
    if (!binary)
        return (NULL);

    binary->mem = NULL;
    binary->size = 0;
    binary->fd = -1;
    binary->elf_header = NULL;

    binary->fd = open(path, O_RDONLY);
    if (binary->fd == -1) {
        perror("Error opening file");
        free(binary);
        return (NULL);
    }

    if (fstat(binary->fd, &st) == -1) {
        perror("Error getting file stats");
        close(binary->fd);
        free(binary);
        return (NULL);
    }
    
    binary->size = st.st_size;

    if (binary->size < sizeof(Elf64_Ehdr)) {
        printf("Error: File too small to be a valid ELF64 binary\n");
        close(binary->fd);
        free(binary);
        return (NULL);
    }

    binary->mem = mmap(NULL, binary->size, PROT_READ, MAP_PRIVATE, binary->fd, 0);
    if (binary->mem == MAP_FAILED) {
        perror("Error mapping file to memory");
        close(binary->fd);
        free(binary);
        return (NULL);
    }
    return (binary);
}

void unload_binary(t_binary *binary)
{
    if (!binary)
        return;
    
    if (binary->mem && binary->mem != MAP_FAILED) {
        munmap(binary->mem, binary->size);
    }
    
    if (binary->fd != -1) {
        close(binary->fd);
    }
    
    if (binary->elf_header) {
        free(binary->elf_header);
    }
    
    free(binary);
}

/**
 * Validate ELF64 header and return a copy if valid
 */
Elf64_Ehdr *validate_elf_64_header(char *mem, size_t size)
{
    Elf64_Ehdr *header_copy;

    if (size < sizeof(Elf64_Ehdr))
        return (NULL);
    
    header_copy = (Elf64_Ehdr *) malloc(sizeof(Elf64_Ehdr));
    if (!header_copy)
        return (NULL);
    
    ft_memcpy(header_copy, mem, sizeof(Elf64_Ehdr));
    if (ft_memcmp(header_copy->e_ident, ELFMAG, SELFMAG) != 0)
        fprintf(stderr, "Error: Invalid ELF magic number\n");
    else if (header_copy->e_ident[EI_CLASS] != ELFCLASS64)
        fprintf(stderr, "Error: Not a 64-bit ELF binary\n");
    else if (header_copy->e_ident[EI_DATA] != ELFDATA2LSB)
        fprintf(stderr, "Error: Only little-endian binaries are supported\n");
    else if (header_copy->e_ident[EI_VERSION] != EV_CURRENT)
        fprintf(stderr, "Error: Unsupported ELF version\n");
    else if (header_copy->e_type != ET_EXEC && header_copy->e_type != ET_DYN)
        fprintf(stderr, "Error: File is not an executable\n");
    else if (header_copy->e_machine != EM_X86_64)
        fprintf(stderr, "Error: Only x86-64 binaries are supported\n");
	else
		return (header_copy);
	free(header_copy);
	return (NULL);
}

int is_valid_elf64(t_binary *binary)
{
    if (!binary || !binary->mem)
        return (0);
    
    binary->elf_header = validate_elf_64_header(binary->mem, binary->size);
    return (binary->elf_header != NULL);
}

Elf64_Phdr *get_program_headers(t_binary *binary)
{
    if (!binary || !binary->elf_header)
        return (NULL);
    
    if (binary->elf_header->e_phoff >= binary->size ||
        binary->elf_header->e_phoff + (binary->elf_header->e_phnum * sizeof(Elf64_Phdr)) > binary->size) {
        fprintf(stderr, "Error: Program headers outside file bounds\n");
        return (NULL);
    }
    
    return ((Elf64_Phdr *)((char *)binary->mem + binary->elf_header->e_phoff));
}

Elf64_Shdr *get_section_headers(t_binary *binary)
{
    if (!binary || !binary->elf_header)
        return (NULL);
    
    if (binary->elf_header->e_shoff >= binary->size ||
        binary->elf_header->e_shoff + (binary->elf_header->e_shnum * sizeof(Elf64_Shdr)) > binary->size) {
        fprintf(stderr, "Error: Section headers outside file bounds\n");
        return (NULL);
    }
    
    return ((Elf64_Shdr *)((char *)binary->mem + binary->elf_header->e_shoff));
}

/**
 * Find the first loadable segment (PT_LOAD)
 */
Elf64_Phdr *find_loadable_segment(t_binary *binary)
{
    Elf64_Phdr *phdrs;
    int i;

    phdrs = get_program_headers(binary);
    if (!phdrs)
        return (NULL);
    
    for (i = 0; i < binary->elf_header->e_phnum; i++) {
        if (phdrs[i].p_type == PT_LOAD) {
            fprintf(stderr, "Found loadable segment: offset=0x%lx, vaddr=0x%lx, size=0x%lx\n",
				phdrs[i].p_offset, phdrs[i].p_vaddr, phdrs[i].p_filesz);
            return (&phdrs[i]);
        }
    }
    
    return (NULL);
}

/**
 * Find section by name (simplified version without string table parsing)
 */
Elf64_Shdr *find_section_by_name(t_binary *binary, const char *name)
{
    Elf64_Shdr *shdrs;
    char *strtab;
    int i;

    if (!binary || !name)
        return (NULL);
    
    shdrs = get_section_headers(binary);
    if (!shdrs || binary->elf_header->e_shstrndx >= binary->elf_header->e_shnum)
        return (NULL);
    
    // Get string table section
    Elf64_Shdr *strtab_hdr = &shdrs[binary->elf_header->e_shstrndx];
    if (strtab_hdr->sh_offset >= binary->size)
        return (NULL);
    
    strtab = (char *)binary->mem + strtab_hdr->sh_offset;
    
    // Search for section by name
    for (i = 0; i < binary->elf_header->e_shnum; i++) {
        if (shdrs[i].sh_name < strtab_hdr->sh_size) {
            char *section_name = strtab + shdrs[i].sh_name;
            if (ft_strlen(section_name) == ft_strlen(name) &&
                ft_memcmp(section_name, name, ft_strlen(name)) == 0) {
                return (&shdrs[i]);
            }
        }
    }
    
    return (NULL);
}

/**
 * Main packing function - loads and validates binary before packing
 */
int pack_binary(const char *input_path, const char *output_path)
{
    t_binary *binary;
    int result = -1;

    (void)output_path;
    
    printf("Loading binary: %s\n", input_path);

    binary = load_binary(input_path);
    if (!binary) {
        printf("Failed to load binary\n");
        return (-1);
    }

    if (!is_valid_elf64(binary)) {
        printf("Invalid ELF64 binary\n");
        unload_binary(binary);
        return (-1);
    }

    Elf64_Phdr *load_segment = find_loadable_segment(binary);
    if (!load_segment) {
        printf("No loadable segment found\n");
        unload_binary(binary);
        return (-1);
    }
    
    Elf64_Shdr *text_section = find_section_by_name(binary, ".text");
    if (text_section) {
        printf("Found .text section: offset=0x%lx, size=0x%lx\n",
				text_section->sh_offset, text_section->sh_size);
    }
    
    printf("Binary validation complete. Ready for packing.\n");

    result = 0;
    
    unload_binary(binary);
    return (result);
}