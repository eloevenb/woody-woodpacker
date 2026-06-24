#include <string.h>
#include <stdio.h>
#include "elf.h"
#include "packer_internal.h"
#include "manifest.h"
#include "libft.h"
#include "libft_freestanding.h"

int	manifest_write_end_marker(int fd, t_elf64_off manifest_offset)
{
	t_end_marker	marker;

	ft_memcpy(marker.magic, END_MARKER_MAGIC, 8);
	marker.manifest_offset = manifest_offset;
	if (writer_write_all(fd, &marker, sizeof(marker)) < 0)
		return (-1);
	return (0);
}

int	manifest_write(int fd, const t_packer_layout *layout,
		const t_manifest_params *params, size_t guest_size,
		size_t stage2_size)
{
	t_manifest	manifest;

	ft_memcpy(manifest.magic, MANIFEST_MAGIC, 8);
	if (stage2_size > 0)
		manifest.stage2.offset = layout->stage2_offset;
	else
		manifest.stage2.offset = 0;
	manifest.stage2.len = stage2_size;
	manifest.guest.offset = layout->guest_offset;
	manifest.guest.len = guest_size;
	manifest.original_size = guest_size;
	manifest.entry_point = params->guest_entry;
	if (params->guest_ehdr)
		manifest.phdr_offset = params->guest_ehdr->e_phoff;
	else
		manifest.phdr_offset = 0;
	if (params->guest_ehdr)
		manifest.phnum = params->guest_ehdr->e_phnum;
	else
		manifest.phnum = 0;
	manifest.phdr_vaddr = 0;
	manifest.base_offset = layout->base_offset;
	if (params->guest_hull_start == 0)
		manifest.is_pie = 1;
	else
		manifest.is_pie = 0;
	if (params->opts && params->opts->key_interactive)
		manifest.key_external = 1;
	else
		manifest.key_external = 0;
	manifest.key_size = CHACHA20_KEY_SIZE;
	manifest.nonce_size = CHACHA20_NONCE_SIZE;
	if (params->opts && params->opts->key_interactive)
		ft_memset(manifest.key, 0, CHACHA20_KEY_SIZE);
	else
		ft_memcpy(manifest.key, params->key, CHACHA20_KEY_SIZE);
	ft_memcpy(manifest.nonce, params->nonce, CHACHA20_NONCE_SIZE);
	if (writer_write_all(fd, &manifest, sizeof(manifest)) < 0)
		return (-1);
	return (0);
}
