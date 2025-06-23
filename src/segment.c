#include <elf.h>
#include "segment.h"

int is_code_segment(Elf64_Phdr *program_header) {
	if (!program_header)
		return 0;
	if (program_header->p_type == PT_LOAD && (program_header->p_flags & PF_X)) {
		return 1;
	}
	return 0;
}