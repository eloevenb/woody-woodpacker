#include <elf.h>
#include <stddef.h>
#include "segment.h"
#include <unistd.h>
#include <sys/mman.h>
#include <errno.h>
#include <stdio.h>

int is_code_segment(Elf64_Phdr *program_header) {
	if (!program_header)
		return 0;
	if (program_header->p_type == PT_LOAD && (program_header->p_flags & PF_X)) {
		return 1;
	}
	return 0;
}

int	make_writable(void *addr, size_t length) {
	size_t page_size = sysconf(_SC_PAGESIZE);
	uintptr_t page_start = (uintptr_t)addr & ~(page_size - 1);
	size_t total_size = ((uintptr_t)addr + length) - page_start;

	if (mprotect((void *)page_start, total_size, PROT_READ | PROT_WRITE | PROT_EXEC) != 0) {
		perror("mprotect");
		return (1);
	}
	return (0);
}