#ifndef PACKER_DATA_H
# define PACKER_DATA_H

# include <elf.h>
# include <sys/stat.h>

typedef struct	s_packer_data {
	Elf64_Ehdr	elf_headers;
	Elf64_Phdr	program_headers;
	struct stat	sb;
	void		*mapped_data;
}				t_packer_data;

#endif