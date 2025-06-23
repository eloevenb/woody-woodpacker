#ifndef SEGMENT_H
# define SEGMENT_H

# include <elf.h>

int	is_code_segment(Elf64_Phdr *program_header);
int make_writable(void *addr, size_t length);

#endif