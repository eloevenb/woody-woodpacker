#include <stddef.h>
#include <stdint.h>
#include <unistd.h>

#include "packer_internal.h"
#include "pe_builder.h"

int write_pe_stage2(int out_fd,
	const uint8_t *stage2_data,
	size_t stage2_size,
	t_packer_layout *layout)
{
	off_t	current;
	size_t	stage2_aligned;

	if (stage2_size == 0)
		return (0);

	if (writer_write_all(out_fd, stage2_data, stage2_size) < 0)
		return (-1);

	current = file_pos_get(out_fd);
	if (current < 0) 
		return (-1);
	stage2_aligned = (stage2_size + 0x1FF) & ~0x1FF;
	if (writer_pad_to(out_fd, current, layout->stage2_offset + stage2_aligned) < 0)
		return (-1);

	return (0);
}