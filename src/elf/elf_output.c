/*
 * ELF Output Writing Module
 *
 * Handles writing packed ELF64 output files.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>

#include "../../include/format.h"
#include "../../include/packer_internal.h"
#include "../../include/crypto.h"
#include "../../include/elf.h"
 
int write_elf_output(int out_fd,
                     const t_packer_layout *layout,
                     const t_stage_info *stage1,
                     const uint8_t *stage2_data,
                     size_t stage2_size,
                     const t_stage_info *guest,
                     uint64_t guest_entry,
                     const uint8_t *key,
                     const uint8_t *nonce,
                     const t_packer_options *opts)
{
    const t_format_ops *ops = format_get_ops(FORMAT_TYPE_ELF64);
    if (!ops) {
        fprintf(stderr, "Error: ELF64 output format not available\n");
        return -1;
    }

    uint8_t header_buf[4096];
    uint64_t entry_point = layout->base_offset + ((t_elf64_ehdr *)stage1->data)->e_entry;

    int header_size = ops->build_header(header_buf, sizeof(header_buf),
                                        entry_point,
                                        sizeof(t_elf64_ehdr),
                                        layout->num_phdrs);
    if (header_size < 0) {
        fprintf(stderr, "Error: Failed to build ELF header\n");
        return -1;
    }

    if (writer_write_all(out_fd, header_buf, header_size) < 0)
        return -1;

    size_t phdr_buf_size = layout->num_phdrs * ops->phdr_size;
    uint8_t *phdrs_buf = malloc(phdr_buf_size);
    if (!phdrs_buf)
        return -1;
    memset(phdrs_buf, 0, phdr_buf_size);

    t_elf64_phdr *phdrs = (t_elf64_phdr *)phdrs_buf;
    if (elf_build_phdrs(phdrs, layout, stage1, stage1->data) < 0) {
        free(phdrs_buf);
        return -1;
    }

    if (writer_write_all(out_fd, phdrs_buf, phdr_buf_size) < 0) {
        free(phdrs_buf);
        return -1;
    }
    free(phdrs_buf);

    off_t current = file_pos_get(out_fd);
    if (current < 0) return -1;
    if (writer_pad_to(out_fd, current, layout->first_segment_offset) < 0) return -1;

    if (writer_write_all(out_fd, stage1->data, stage1->size) < 0) return -1;

    current = file_pos_get(out_fd);
    if (current < 0) return -1;
    size_t stage1_end = align_up(layout->first_segment_offset + stage1->size, 0x1000);
    if (writer_pad_to(out_fd, current, stage1_end) < 0) return -1;

    if (stage2_size > 0) {
        if (writer_write_all(out_fd, stage2_data, stage2_size) < 0) return -1;
        current = file_pos_get(out_fd);
        if (current < 0) return -1;
        size_t stage2_end = align_up(layout->stage2_offset + stage2_size, 0x1000);
        if (writer_pad_to(out_fd, current, stage2_end) < 0) return -1;
    }

    t_crypto_state crypto_state;
    if (crypto_init(&crypto_state, key, nonce) < 0) {
        fprintf(stderr, "Error: Failed to initialize crypto\n");
        return -1;
    }

    if (crypto_encrypt_stream(out_fd, &crypto_state, guest->data, guest->size) < 0) {
        fprintf(stderr, "Error: Encryption failed\n");
        crypto_cleanup(&crypto_state);
        return -1;
    }
    crypto_cleanup(&crypto_state);

    current = file_pos_get(out_fd);
    if (current < 0) return -1;
    if (writer_pad_to(out_fd, current, layout->manifest_offset) < 0) return -1;

    t_manifest_params mparams = {
        .guest_hull_start = guest->hull.start,
        .guest_hull_end = guest->hull.end,
        .guest_entry = guest_entry,
        .guest_ehdr = (t_elf64_ehdr *)guest->data,
        .key = key,
        .nonce = nonce,
        .opts = opts
    };

    if (manifest_write(out_fd, layout, &mparams, guest->size, stage2_size) < 0) {
        fprintf(stderr, "Error: Failed to write manifest\n");
        return -1;
    }

    if (manifest_write_end_marker(out_fd, layout->manifest_offset) < 0)
        return -1;

    return 0;
}
