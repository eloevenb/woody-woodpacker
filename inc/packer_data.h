#ifndef PACKER_DATA_H
# define PACKER_DATA_H

# include <elf.h>
# include <sys/stat.h>

typedef struct	s_packer_data {
	int			fd;
	struct stat	sb;
	size_t		e_phnum;
	size_t		e_phoff;
	void		*mapped_data;
	Elf64_Ehdr	*elf_headers;
	Elf64_Phdr	*program_headers;
}				t_packer_data;

#endif