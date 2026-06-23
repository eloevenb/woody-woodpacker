#include <string.h>
#include <stdio.h>
#include "../../include/packer_internal.h"

/* Write end marker to file */
int manifest_write_end_marker(int fd, t_elf64_off manifest_offset)
{
    t_end_marker marker;

    memcpy(marker.magic, END_MARKER_MAGIC, 8);
    marker.manifest_offset = manifest_offset;

    if (writer_write_all(fd, &marker, sizeof(marker)) < 0)
        return (-1);

    return (0);
}

/* Write manifest to file */
int manifest_write(int fd, const t_packer_layout *layout,
                            const t_manifest_params *params,
                            size_t guest_size,
                            size_t stage2_size)
{
    t_manifest manifest;

    memcpy(manifest.magic, MANIFEST_MAGIC, 8);

    manifest.stage2.offset = stage2_size > 0 ? layout->stage2_offset : 0;
    manifest.stage2.len = stage2_size;

    manifest.guest.offset = layout->guest_offset;
    manifest.guest.len = guest_size;

    manifest.original_size = guest_size;
    manifest.entry_point = params->guest_entry;
    manifest.phdr_offset = params->guest_ehdr ? params->guest_ehdr->e_phoff : 0;
    manifest.phnum = params->guest_ehdr ? params->guest_ehdr->e_phnum : 0;
    manifest.phdr_vaddr = 0;
    manifest.base_offset = layout->base_offset;
    manifest.is_pie = (params->guest_hull_start == 0) ? 1 : 0;

    manifest.key_external = params->key_interactive ? 1 : 0;
    manifest.algorithm = params->algorithm;
    manifest.key_size = params->key_size;
    manifest.nonce_size = params->nonce_size;

    if (params->key_interactive) {
        memset(manifest.key, 0, CRYPTO_MAX_KEY_SIZE);
    } else {
        size_t key_bytes = params->key_size < CRYPTO_MAX_KEY_SIZE ? params->key_size : CRYPTO_MAX_KEY_SIZE;
        memcpy(manifest.key, params->key, key_bytes);
    }
    size_t nonce_bytes = params->nonce_size < CRYPTO_MAX_NONCE_SIZE ? params->nonce_size : CRYPTO_MAX_NONCE_SIZE;
    memcpy(manifest.nonce, params->nonce, nonce_bytes);

    if (writer_write_all(fd, &manifest, sizeof(manifest)) < 0)
        return (-1);

    return (0);
}
