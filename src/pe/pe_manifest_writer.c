#include "../../include/packer_internal.h"
#include "../../include/manifest.h"
#include "../../include/chacha20.h"
#include "../../include/libft.h"
#include "../../include/pe_builder.h"

/* Write the manifest to the PE output file descriptor (at the end of the file) */
int write_pe_manifest(int out_fd,
	const t_packer_layout *layout,
	const t_stage_info *guest,
	size_t stage2_size,
	uint64_t guest_entry,
	uint64_t image_base,
	int key_interactive,
	const uint8_t *key,
	const uint8_t *nonce)
{
	t_end_marker	marker;
	off_t			current;

	current = file_pos_get(out_fd);
	if (current < 0) 
		return (-1);

	t_manifest manifest = {
		.stage2 = { layout->stage2_offset, stage2_size },
		.guest = { layout->guest_offset, guest->size },
		.original_size = guest->size,
		.entry_point = guest_entry,
		.phdr_offset = 0,
		.phnum = 0,
		.phdr_vaddr = 0,
		.base_offset = image_base,
		.is_pie = 1,
		.key_external = key_interactive ? 1 : 0,
	};

	ft_memcpy(manifest.magic, MANIFEST_MAGIC, 8);
	ft_memcpy(manifest.key, key, CHACHA20_KEY_SIZE);
	ft_memcpy(manifest.nonce, nonce, CHACHA20_NONCE_SIZE);
	manifest.key_size = CHACHA20_KEY_SIZE;
	manifest.nonce_size = CHACHA20_NONCE_SIZE;

	if (writer_write_all(out_fd, &manifest, sizeof(manifest)) < 0)
		return (-1);

	marker.manifest_offset = (uint64_t)file_pos_current(out_fd);
	ft_memcpy(marker.magic, END_MARKER_MAGIC, 8);

	if (writer_write_all(out_fd, &marker, sizeof(marker)) < 0)
		return (-1);

	return (0);
}