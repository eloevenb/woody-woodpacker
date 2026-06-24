/*
 * Packer Writer Module
 *
 * Output file writing for ELF and PE formats.
 */

#include <stdint.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>

#include "packer.h"
#include "format.h"
#include "packer_internal.h"

/* Write ELF format output */
t_packer_result write_elf_format(int out_fd, const t_packer_layout *layout,
                                  const t_stage_info *stage1,
                                  const uint8_t *stage2_data,
                                  size_t stage2_size,
                                  const t_stage_info *guest,
                                  uint64_t guest_entry,
                                  const uint8_t *key, const uint8_t *nonce,
                                  const t_packer_options *opts)
{
    if (write_elf_output(out_fd, layout, stage1, stage2_data, stage2_size,
                         guest, guest_entry, key, nonce, opts) < 0) {
        fprintf(stderr, "Error: Failed to write packed executable\n");
        return PACKER_ERROR_IO;
    }
    return PACKER_OK;
}

/* Write PE format output */
t_packer_result write_pe_format(int out_fd, t_format_type pe_type,
                                const t_stage_info *stage1,
                                const uint8_t *stage2_data,
                                size_t stage2_size,
                                const t_stage_info *guest,
                                uint64_t guest_entry,
                                const uint8_t *key, const uint8_t *nonce,
                                const t_packer_options *opts)
{
    if (write_pe_output(out_fd, pe_type, stage1, stage2_data, stage2_size,
                        guest, guest_entry, key, nonce, opts) < 0) {
        fprintf(stderr, "Error: Failed to write packed executable\n");
        return PACKER_ERROR_IO;
    }
    return PACKER_OK;
}

/* Write ELF format output with layout calculation */
t_packer_result write_elf(int out_fd, t_stage1_ctx *stage1,
                          t_stage2_ctx *stage2, t_guest_ctx *guest,
                          uint64_t base_offset,
                          const t_crypto_ctx *crypto,
                          const t_packer_options *opts)
{
    t_stage_info stage1_st, guest_st;
    build_stage_infos(stage1, guest, &stage1_st, &guest_st);

    t_packer_layout layout;
    t_packer_result result = calculate_elf_layout(&stage1_st, &guest_st,
                                                     base_offset,
                                                     stage2->stage2_size,
                                                     &layout);
    if (result != PACKER_OK)
        return result;

    return write_elf_format(out_fd, &layout, &stage1_st, stage2->stage2_data,
                            stage2->stage2_size, &guest_st,
                            guest->guest_info.entry_point,
                            crypto->key, crypto->nonce, opts);
}

/* Write PE format output */
t_packer_result write_pe(int out_fd, t_format_type format_type,
                         t_stage1_ctx *stage1, t_stage2_ctx *stage2,
                         t_guest_ctx *guest,
                         const t_crypto_ctx *crypto,
                         const t_packer_options *opts)
{
    t_stage_info stage1_st, guest_st;
    build_stage_infos(stage1, guest, &stage1_st, &guest_st);

    return write_pe_format(out_fd, format_type, &stage1_st, stage2->stage2_data,
                           stage2->stage2_size, &guest_st,
                           guest->guest_info.entry_point,
                           crypto->key, crypto->nonce, opts);
}

/* Write packed output file */
t_packer_result write_output(int out_fd, t_format_type format_type,
                             t_stage1_ctx *stage1, t_stage2_ctx *stage2,
                             t_guest_ctx *guest, uint64_t base_offset,
                             const t_crypto_ctx *crypto,
                             const t_packer_options *opts)
{
    if (format_type == FORMAT_TYPE_ELF64)
        return write_elf(out_fd, stage1, stage2, guest, base_offset, crypto, opts);
    return write_pe(out_fd, format_type, stage1, stage2, guest, crypto, opts);
}

/* Write output file with all resources */
t_packer_result do_write_output(int out_fd, t_format_type format_type,
                                t_stage1_ctx *stage1, t_stage2_ctx *stage2,
                                t_guest_ctx *guest, uint64_t base_offset,
                                const t_crypto_ctx *crypto,
                                const t_packer_options *opts)
{
    t_packer_result result = write_output(out_fd, format_type, stage1, stage2,
                                           guest, base_offset, crypto, opts);
    close(out_fd);
    return result;
}

/* Open output and write packed data */
t_packer_result open_and_write(const char *output_path, int *out_fd,
                                t_format_type format_type,
                                t_stage1_ctx *stage1, t_stage2_ctx *stage2,
                                t_guest_ctx *guest, uint64_t base_offset,
                                t_crypto_ctx *crypto,
                                const t_packer_options *opts)
{
    t_packer_result result = create_output_fd(output_path, out_fd);
    if (result != PACKER_OK) return result;

    result = do_write_output(*out_fd, format_type, stage1, stage2, guest,
                              base_offset, crypto, opts);
    return result;
}
