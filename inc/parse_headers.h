#ifndef PARSE_HEADERS_H
# define PARSE_HEADERS_H

# include <elf.h>
# include "packer_data.h"

int		parse_elf_headers(t_packer_data *packer_data);
void	print_elf_headers(Elf64_Ehdr *elf_headers);

int parse_program_headers(t_packer_data *packer_data);
void	print_program_headers(Elf64_Phdr *program_headers);

int parse_headers(t_packer_data *packer_data);

#endif