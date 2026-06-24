/*
 * Packer Orchestrator Module
 *
 * Core packing logic: layout calculation, relocations, and stage coordination.
 */

#include <stdio.h>
#include <fcntl.h>
#include <string.h>
#include <stdint.h>

#include "packer.h"
#include "format.h"
#include "packer_internal.h"
#include "chacha20.h"

/* Calculate base offset for packing */
uint64_t calculate_base_offset(const t_exec_info *guest_info, int verbose)
{
    uint64_t base_offset;

    if (format_is_relocatable(guest_info)) {
        base_offset = 0x800000;
        if (verbose)
            printf("Guest is PIE, using base 0x%lx\n", (unsigned long)base_offset);
    } else {
        base_offset = format_get_base_address(guest_info);
        if (verbose)
            printf("Guest is fixed-address, base 0x%lx\n", (unsigned long)base_offset);
    }
    return base_offset;
}

/* Apply relocations to stage1 */
t_packer_result apply_stage1_relocations(t_exec_info *info,
                                          uint8_t *data, size_t size,
                                          uint64_t base_offset,
                                          int verbose)
{
    if (format_is_relocatable(info)) {
        base_offset = 0x800000;
        if (verbose)
            printf("Guest is PIE, using base 0x%lx\n", (unsigned long)base_offset);
    } else {
        base_offset = format_get_base_address(info);
        if (verbose)
            printf("Guest is fixed-address, base 0x%lx\n", (unsigned long)base_offset);
    }

    if (format_apply_relocations(info, data, size, base_offset) < 0) {
        fprintf(stderr, "Error: Failed to apply relocations to stage1\n");
        return PACKER_ERROR;
    }
    return PACKER_OK;
}

/* Build convex hull from exec info */
t_convex_hull build_hull(const t_exec_info *info)
{
    t_convex_hull hull;

    hull.start = info->hull_start;
    hull.end = info->hull_end;
    return hull;
}

/* Create stage info structure */
t_stage_info create_stage_info(uint8_t *data, size_t size, t_convex_hull hull)
{
    t_stage_info info;

    info.data = data;
    info.size = size;
    info.hull = hull;
    return info;
}

/* Build stage info structures for writing */
void build_stage_infos(t_stage1_ctx *stage1, t_guest_ctx *guest,
                       t_stage_info *stage1_st, t_stage_info *guest_st)
{
    t_convex_hull guest_hull = build_hull(&guest->guest_info);
    t_convex_hull stage1_hull = build_hull(&stage1->stage1_info);

    *stage1_st = create_stage_info(stage1->stage1_data,
                                   stage1->stage1_size, stage1_hull);
    *guest_st = create_stage_info(guest->guest_data,
                                   guest->guest_size, guest_hull);
}

/* Calculate packing layout for ELF64 */
t_packer_result calculate_elf_layout(const t_stage_info *stage1,
                                      const t_stage_info *guest,
                                      uint64_t base_offset,
                                      size_t stage2_size,
                                      t_packer_layout *layout)
{
    if (layout_calc(layout, stage1, guest, base_offset, stage2_size) < 0) {
        fprintf(stderr, "Error: Failed to calculate layout\n");
        return PACKER_ERROR;
    }
    return PACKER_OK;
}

/* Generate encryption key */
t_packer_result generate_key(uint8_t *key)
{
    if (chacha20_random_key(key) < 0) {
        fprintf(stderr, "Error: Failed to generate encryption key\n");
        return PACKER_ERROR_CRYPTO;
    }
    return PACKER_OK;
}

/* Generate encryption nonce */
t_packer_result generate_nonce(uint8_t *nonce)
{
    if (chacha20_random_nonce(nonce) < 0) {
        fprintf(stderr, "Error: Failed to generate nonce\n");
        return PACKER_ERROR_CRYPTO;
    }
    return PACKER_OK;
}

/* Generate encryption key and nonce */
t_packer_result init_crypto(t_crypto_ctx *crypto, int verbose)
{
    t_packer_result result = generate_key(crypto->key);
    if (result != PACKER_OK)
        return result;

    result = generate_nonce(crypto->nonce);
    if (result != PACKER_OK)
        return result;

    if (verbose)
        printf("Encryption: chacha20\n");
    return PACKER_OK;
}

/* Create output file descriptor */
t_packer_result create_output_fd(const char *path, int *fd)
{
    *fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0755);
    if (*fd < 0) {
        fprintf(stderr, "Error: Cannot create output file\n");
        return PACKER_ERROR_IO;
    }
    return PACKER_OK;
}

/* Setup stage2 loading */
static void setup_stage2(t_stage2_ctx *stage2, t_output_format *out_fmt, int verbose)
{
    load_stage2_data(out_fmt, &stage2->stage2_data, &stage2->stage2_size, verbose);
}

/* Apply relocations to stage1 wrapper */
t_packer_result relocate_stage1(t_stage1_ctx *stage1, t_guest_ctx *guest,
                                 uint64_t *base_offset, int verbose)
{
    *base_offset = calculate_base_offset(&guest->guest_info, verbose);
    return apply_stage1_relocations(&stage1->stage1_info, stage1->stage1_data,
                                     stage1->stage1_size, *base_offset, verbose);
}

/* Initialize all packing stages */
t_packer_result init_packing(t_stage1_ctx *stage1, t_guest_ctx *guest,
                              t_stage2_ctx *stage2, t_output_format *out_fmt,
                              int verbose, uint64_t *base_offset)
{
    t_packer_result result = relocate_stage1(stage1, guest, base_offset, verbose);
    if (result != PACKER_OK)
        return result;

    setup_stage2(stage2, out_fmt, verbose);
    return PACKER_OK;
}
