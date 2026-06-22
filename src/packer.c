/* ============================================================================
 * Packer Main Module
 *
 * This module orchestrates the packing process.
 * ============================================================================ */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include "../include/elf.h"
#include "../include/manifest.h"
#include "../include/packer.h"
#include "../include/packer_internal.h"

/* Forward declarations for external functions from other modules */
extern void *mmap_file(const char *path, size_t *size);

/* Get current file position */
static off_t get_file_pos(int fd)
{
    return (lseek(fd, 0, SEEK_CUR));
}

/* Default encryption algorithm - change this to switch algorithms */
#define DEFAULT_ALGORITHM   CRYPTO_ALG_CHACHA20

/* Write the complete packed executable */
static int write_packed_executable(int out_fd,
                                  const t_packer_layout *layout,
                                  const t_stage_info *stage1,
                                  const uint8_t *stage2_data,
                                  size_t stage2_size,
                                  const t_stage_info *guest,
                                  uint64_t guest_entry,
                                  t_crypto_algorithm alg,
                                  const uint8_t *key,
                                  const uint8_t *nonce,
                                  int verbose,
                                  int key_interactive)
{
    /* Build and write ELF header */
    t_elf64_ehdr ehdr;
    uint64_t entry_point = layout->base_offset +
                           ((t_elf64_ehdr *)stage1->data)->e_entry;

    if (elf_build_header(&ehdr, layout, entry_point) < 0)
        return (-1);

    if (writer_write_all(out_fd, &ehdr, sizeof(ehdr)) < 0)
        return (-1);

    /* Build and write program headers */
    t_elf64_phdr *phdrs = malloc(layout->num_phdrs * sizeof(t_elf64_phdr));
    if (!phdrs)
        return (-1);
    memset(phdrs, 0, layout->num_phdrs * sizeof(t_elf64_phdr));

    if (elf_build_phdrs(phdrs, layout, stage1, stage1->data) < 0) {
        free(phdrs);
        return (-1);
    }

    if (writer_write_all(out_fd, phdrs, layout->num_phdrs * sizeof(t_elf64_phdr)) < 0) {
        free(phdrs);
        return (-1);
    }
    free(phdrs);

    /* Pad to first segment offset */
    off_t current = get_file_pos(out_fd);
    if (current < 0)
        return (-1);
    if (writer_pad_to(out_fd, current, layout->first_segment_offset) < 0)
        return (-1);

    /* Write stage1 binary */
    if (writer_write_all(out_fd, stage1->data, stage1->size) < 0)
        return (-1);
    /* Pad to next page */
    current = get_file_pos(out_fd);
    if (current < 0)
        return (-1);
    size_t stage1_end = align_up(layout->first_segment_offset + stage1->size, 0x1000);
    if (writer_pad_to(out_fd, current, stage1_end) < 0)
        return (-1);

    /* Write stage2 if present */
    if (stage2_size > 0) {
        if (writer_write_all(out_fd, stage2_data, stage2_size) < 0)
            return (-1);
        /* Pad to next page */
        current = get_file_pos(out_fd);
        if (current < 0)
            return (-1);
        size_t stage2_end = align_up(layout->stage2_offset + stage2_size, 0x1000);
        if (writer_pad_to(out_fd, current, stage2_end) < 0)
            return (-1);
    }

    /* Verify we're at guest offset */
    current = get_file_pos(out_fd);
    if ((t_elf64_off)current != layout->guest_offset) {
        if (verbose) {
            fprintf(stderr, "Warning: file position mismatch at guest: %zx vs expected %zx\n",
                    (size_t)current, (size_t)layout->guest_offset);
        }
    }

    /* Encrypt and write guest using generic crypto API */
    t_crypto_state crypto_state;
    if (crypto_init(&crypto_state, alg, key, nonce) < 0)
        return (-1);

    if (crypto_encrypt_stream(out_fd, &crypto_state, guest->data, guest->size) < 0) {
        crypto_cleanup(&crypto_state);
        return (-1);
    }
    crypto_cleanup(&crypto_state);

    /* Pad to t_manifest offset */
    current = get_file_pos(out_fd);
    if (current < 0)
        return (-1);
    if (writer_pad_to(out_fd, current, layout->manifest_offset) < 0)
        return (-1);

    /* Write t_manifest */
    const t_crypto_ops *ops = crypto_get_ops(alg);
    t_manifest_params mparams = {
        .guest_hull_start = guest->hull.start,
        .guest_hull_end = guest->hull.end,
        .guest_entry = guest_entry,
        .guest_ehdr = (t_elf64_ehdr *)guest->data,
        .key = key,
        .nonce = nonce,
        .key_interactive = key_interactive,
        .algorithm = alg,
        .key_size = ops ? ops->key_size : 0,
        .nonce_size = ops ? ops->nonce_size : 0
    };

    if (manifest_write_complete(out_fd, layout, &mparams,
                                guest->size, stage2_size) < 0)
        return (-1);

    /* Write end marker */
    if (manifest_write_end_marker(out_fd, layout->manifest_offset) < 0)
        return (-1);

    return (0);
}

int packer_run(const char *input_path, const char *output_path, int verbose, int key_interactive)
{
    /* Read stage1 binary (PIE shared object) */
    size_t stage1_size;
    uint8_t *stage1_data = utils_read_stage_file("stage1", &stage1_size);
    if (!stage1_data) {
        fprintf(stderr, "Failed to read stage1\n");
        return (PACKER_ERROR);
    }

    /* Verify stage1 is a valid ELF */
    t_elf64_ehdr *stage1_ehdr = (t_elf64_ehdr *)stage1_data;
    if (!elf_check_header(stage1_ehdr)) {
        fprintf(stderr, "stage1 is not a valid ELF\n");
        free(stage1_data);
        return (PACKER_ERROR);
    }
    if (stage1_ehdr->e_type != ET_DYN) {
        if (verbose) {
            printf("Warning: stage1 is not ET_DYN (PIE). Relocations may fail.\n");
        }
    }

    /* Memory-map guest ELF */
    size_t guest_size;
    uint8_t *guest_data = mmap_file(input_path, &guest_size);
    if (!guest_data) {
        fprintf(stderr, "Failed to mmap input file: %s\n", input_path);
        free(stage1_data);
        return (PACKER_ERROR);
    }

    /* Validate guest ELF */
    t_elf64_ehdr *guest_ehdr = (t_elf64_ehdr *)guest_data;
    if (!elf_check_header(guest_ehdr)) {
        fprintf(stderr, "Invalid ELF file\n");
        goto cleanup;
    }

    if (guest_ehdr->e_type != ET_EXEC && guest_ehdr->e_type != ET_DYN) {
        fprintf(stderr, "Only ET_EXEC and ET_DYN files are supported\n");
        goto cleanup;
    }

    /* Calculate convex hulls */
    t_convex_hull guest_hull, stage1_hull;
    if (hull_calc(guest_data, guest_size, &guest_hull) < 0) {
        fprintf(stderr, "Failed to calculate guest convex hull\n");
        goto cleanup;
    }
    if (hull_calc(stage1_data, stage1_size, &stage1_hull) < 0) {
        fprintf(stderr, "Failed to calculate stage1 convex hull\n");
        goto cleanup;
    }

    /* Determine base offset for relocation */
    uint64_t base_offset;
    if (guest_hull.start == 0) {
        /* Guest is PIE - pick a safe address */
        base_offset = 0x800000;
        if (verbose) {
            printf("Guest is PIE, using base offset 0x%lx\n",
                   (unsigned long)base_offset);
        }
    } else {
        /* Guest is non-PIE - must use its base address */
        base_offset = guest_hull.start;
        if (verbose) {
            printf("Guest is non-PIE, relocating stage1 to 0x%lx\n",
                   (unsigned long)base_offset);
        }
    }

    /* Check if stage1 will fit */
    uint64_t stage1_new_start = base_offset + stage1_hull.start;
    uint64_t stage1_new_end = base_offset + stage1_hull.end;

    if (verbose) {
        printf("Stage1 will be at 0x%lx - 0x%lx\n",
               (unsigned long)stage1_new_start, (unsigned long)stage1_new_end);
    }

    /* Apply relocations to stage1 */
    if (relocations_apply(stage1_data, stage1_size, base_offset) < 0) {
        fprintf(stderr, "Failed to apply relocations\n");
        goto cleanup;
    }

    /* Read stage2 binary */
    size_t stage2_size = 0;
    uint8_t *stage2_data = utils_read_stage_file("stage2", &stage2_size);
    if (!stage2_data) {
        printf("Warning: Failed to read stage2, "
               "stage2 won't be available\n");
    } else {
        if (verbose) {
            printf("Stage2: %zu bytes\n", stage2_size);
        }
    }

    /* Select encryption algorithm */
    t_crypto_algorithm alg = DEFAULT_ALGORITHM;
    const t_crypto_ops *crypto_ops = crypto_get_ops(alg);
    if (!crypto_ops) {
        fprintf(stderr, "Failed to get crypto operations for algorithm %d\n", alg);
        goto cleanup;
    }

    /* Generate encryption key and nonce */
    uint8_t key[CRYPTO_MAX_KEY_SIZE];
    uint8_t nonce[CRYPTO_MAX_NONCE_SIZE];

    if (crypto_random_key(alg, key) < 0) {
        fprintf(stderr, "Failed to generate encryption key\n");
        goto cleanup;
    }
    if (crypto_random_nonce(alg, nonce) < 0) {
        fprintf(stderr, "Failed to generate encryption nonce\n");
        goto cleanup;
    }

    if (verbose) {
        printf("Will encrypt guest: %zu bytes (%s, streaming)\n",
               guest_size, crypto_ops->name);
    }

    /* Create output file */
    int out_fd = open(output_path, O_WRONLY | O_CREAT | O_TRUNC, 0755);
    if (out_fd < 0) {
        perror("open");
        goto cleanup;
    }

    /* Prepare stage info structures for layout calculation */
    t_stage_info stage1_info = {
        .data = stage1_data,
        .size = stage1_size,
        .hull = stage1_hull
    };
    t_stage_info guest_info = {
        .data = guest_data,
        .size = guest_size,
        .hull = guest_hull
    };

    /* Calculate layout */
    t_packer_layout layout;
    if (layout_calc(&layout, &stage1_info, &guest_info, base_offset, stage2_size) < 0) {
        fprintf(stderr, "Failed to calculate layout\n");
        close(out_fd);
        goto cleanup;
    }

    /* Write packed executable */
    if (write_packed_executable(out_fd, &layout,
                                 &stage1_info,
                                 stage2_data, stage2_size,
                                 &guest_info,
                                 guest_ehdr->e_entry,
                                 alg, key, nonce, verbose, key_interactive) < 0) {
        fprintf(stderr, "Failed to write packed executable\n");
        close(out_fd);
        goto cleanup;
    }

    close(out_fd);

    /* Success output */
    if (verbose) {
        printf("Packed executable created: %s\n", output_path);
        printf("Entry point: 0x%lx (relocated stage1)\n",
               (unsigned long)(base_offset + stage1_ehdr->e_entry));
        printf("Stage1 at: 0x%lx - 0x%lx\n",
               (unsigned long)stage1_new_start, (unsigned long)stage1_new_end);
        if (stage2_size > 0) {
            printf("Stage2 at: offset 0x%lx, len %zu\n",
                   (unsigned long)layout.stage2_offset, stage2_size);
        }
        printf("Guest offset: 0x%lx, len %zu\n",
               (unsigned long)layout.guest_offset, guest_info.size);
    }

    /* Display the encryption key */
    if (key_interactive) {
        printf("Interactive mode - key NOT stored in binary\n");
        printf("Set WOODY_KEY environment variable or provide via stdin\n");
        printf("key_value: ");
    } else {
        printf("key_value: ");
    }
    for (size_t i = 0; i < crypto_ops->key_size; i++) {
        printf("%02x", key[i]);
    }
    printf("\n");

    free(stage1_data);
    free(stage2_data);
    munmap(guest_data, guest_size);

    return (PACKER_OK);

cleanup:
    free(stage1_data);
    free(stage2_data);
    munmap(guest_data, guest_size);
    return (PACKER_ERROR);
}
