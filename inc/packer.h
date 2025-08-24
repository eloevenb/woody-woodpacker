/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   packer.h                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: eloevenb <eloevenb@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/24 05:26:12 by eloevenb          #+#    #+#             */
/*   Updated: 2025/08/24 17:50:53 by eloevenb         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef PACKER_H
# define PACKER_H

# include <stdint.h>
# include <stdio.h>
# include <sys/mman.h>
# include <sys/stat.h>
# include <fcntl.h>
# include <unistd.h>
# include <elf.h>

typedef struct s_binary {
    void        *mem;
    size_t      size;
    int         fd;
    Elf64_Ehdr  *elf_header;
} t_binary;

// Main packer function
int pack_binary(const char *input_path, const char *output_path);

// Binary loading functions
t_binary *load_binary(const char *path);
void unload_binary(t_binary *binary);

// ELF validation functions
Elf64_Ehdr *validate_elf_64_header(char *mem, size_t size);
int is_valid_elf64(t_binary *binary);

// ELF parsing functions
Elf64_Phdr *get_program_headers(t_binary *binary);
Elf64_Shdr *get_section_headers(t_binary *binary);
Elf64_Phdr *find_loadable_segment(t_binary *binary);
Elf64_Shdr *find_section_by_name(t_binary *binary, const char *name);

#endif
