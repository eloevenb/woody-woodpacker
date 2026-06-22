/* ============================================================================
 * t_manifest Writer Module
 *
 * This module constructs and writes the manifest and end marker structures
 * that allow the stage1 loader to find and decrypt the packed components.
 *
 * Responsibilities:
 *   - Populate t_manifest structure with layout information
 *   - Write manifest to output file
 *   - Write end marker to output file
 *
 * The manifest contains:
 *   - Magic number (for identification)
 *   - Stage2 location (if present)
 *   - Guest binary location and size
 *   - Original entry point
 *   - Encryption key and nonce
 *   - Original ELF program header info
 * ============================================================================ */

#include <string.h>
#include <stdio.h>
#include "../../include/packer_internal.h"

/* Write t_manifest structure to file
 *
 * The t_manifest is the "directory" that stage1 uses to find everything.
 * It contains:
 *   - Magic (MANIFEST_MAGIC) for identification
 *   - stage2 offset/size (for decryption helper)
 *   - guest offset/size (encrypted payload)
 *   - Encryption key and nonce for ChaCha20
 *   - Original entry point (where to jump after decryption)
 *   - Original program header info (for restoring guest segments)
 *
 * Returns 0 on success, -1 on failure.
 */
int manifest_write(int fd, const t_packer_layout *layout,
                   const t_manifest_params *params)
{
    t_manifest manifest;

    memcpy(manifest.magic, MANIFEST_MAGIC, 8);

    /* Stage2 info (0 if not present) */
    manifest.stage2.offset = layout->stage2_offset;
    manifest.stage2.len = 0; /* Will be set by caller if needed */

    /* Guest info */
    manifest.guest.offset = layout->guest_offset;
    manifest.guest.len = params->guest_ehdr ? 0 : 0; /* Caller sets actual len */

    /* Original file info for restoration */
    manifest.original_size = 0; /* Caller sets */
    manifest.entry_point = params->guest_entry;
    manifest.phdr_offset = params->guest_ehdr ? params->guest_ehdr->e_phoff : 0;
    manifest.phnum = params->guest_ehdr ? params->guest_ehdr->e_phnum : 0;
    manifest.phdr_vaddr = 0;
    manifest.base_offset = layout->base_offset;
    manifest.is_pie = (params->guest_hull_start == 0) ? 1 : 0;

    /* Encryption parameters */
    memcpy(manifest.key, params->key, CHACHA20_KEY_SIZE);
    memcpy(manifest.nonce, params->nonce, CHACHA20_NONCE_SIZE);

    if (writer_write_all(fd, &manifest, sizeof(manifest)) < 0)
        return (-1);

    return (0);
}

/* Write end marker to file
 *
 * The end marker is a small structure at the very end of the file
 * that contains the offset to the manifest. This allows stage1 to
 * find the manifest by reading just the last few bytes of the file.
 *
 * Structure: [END_MARKER_MAGIC (8 bytes)][manifest_offset (8 bytes)]
 *
 * Returns 0 on success, -1 on failure.
 */
int manifest_write_end_marker(int fd, t_elf64_off manifest_offset)
{
    t_end_marker marker;

    memcpy(marker.magic, END_MARKER_MAGIC, 8);
    marker.manifest_offset = manifest_offset;

    if (writer_write_all(fd, &marker, sizeof(marker)) < 0)
        return (-1);

    return (0);
}

/* Convenience: Build complete manifest with all fields
 *
 * This helper sets all manifest fields including stage2 and guest lengths
 * that the basic manifest_write() leaves unset.
 *
 * Returns 0 on success, -1 on failure.
 */
int manifest_write_complete(int fd, const t_packer_layout *layout,
                            const t_manifest_params *params,
                            size_t guest_size,
                            size_t stage2_size)
{
    t_manifest manifest;

    memcpy(manifest.magic, MANIFEST_MAGIC, 8);

    /* Stage2 info */
    manifest.stage2.offset = stage2_size > 0 ? layout->stage2_offset : 0;
    manifest.stage2.len = stage2_size;

    /* Guest info */
    manifest.guest.offset = layout->guest_offset;
    manifest.guest.len = guest_size;

    /* Original file info */
    manifest.original_size = guest_size;
    manifest.entry_point = params->guest_entry;
    manifest.phdr_offset = params->guest_ehdr ? params->guest_ehdr->e_phoff : 0;
    manifest.phnum = params->guest_ehdr ? params->guest_ehdr->e_phnum : 0;
    manifest.phdr_vaddr = 0;
    manifest.base_offset = layout->base_offset;
    manifest.is_pie = (params->guest_hull_start == 0) ? 1 : 0;

    /* Encryption parameters */
    manifest.key_external = params->key_interactive ? 1 : 0;
    manifest.algorithm = params->algorithm;
    manifest.key_size = params->key_size;
    manifest.nonce_size = params->nonce_size;

    if (params->key_interactive) {
        /* Key is not stored in binary - zero out the key field */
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
