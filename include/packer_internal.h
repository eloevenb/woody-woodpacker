#ifndef PACKER_INTERNAL_H
# define PACKER_INTERNAL_H

# include <stddef.h>
# include <stdint.h>
# include <unistd.h>
# include "elf.h"
# include "crypto.h"
# include "manifest.h"

/* ============================================================================
 * Convex Hull - Memory region calculation
 * ============================================================================ */

typedef struct {
    uint64_t start;
    uint64_t end;
} t_convex_hull;

/* Calculate convex hull from ELF LOAD segments
 * Returns 0 on success, -1 on failure
 */
int hull_calc(const uint8_t *data, size_t size, t_convex_hull *hull);

/* Count number of LOAD segments in an ELF */
int hull_count_load_segments(const uint8_t *data, size_t size);

/* ============================================================================
 * Layout - Output file structure calculation
 * ============================================================================ */

typedef struct {
    /* Segment counts */
    int stage1_load_count;
    int need_brk_phdr;

    /* Offsets in output file */
    t_elf64_off phdr_offset;
    int num_phdrs;
    t_elf64_off first_segment_offset;
    t_elf64_off stage1_offset;
    t_elf64_off stage2_offset;
    t_elf64_off guest_offset;
    t_elf64_off manifest_offset;

    /* Address calculations */
    uint64_t base_offset;
    uint64_t stage1_hull_start;
    uint64_t stage1_hull_end;
    uint64_t stage1_aligned_end;
    uint64_t guest_aligned_end;
} t_packer_layout;

typedef struct {
    uint8_t *data;
    size_t size;
    t_convex_hull hull;
} t_stage_info;

/* Calculate all file offsets and memory layout
 * This is a pure function - no I/O, just calculations
 * Returns 0 on success, -1 on failure
 */
int layout_calc(t_packer_layout *layout,
                const t_stage_info *stage1,
                const t_stage_info *guest,
                uint64_t base_offset,
                size_t stage2_size);

/* ============================================================================
 * ELF Builder - Construct output ELF headers
 * ============================================================================ */

typedef struct {
    t_elf64_ehdr ehdr;
    t_elf64_phdr *phdrs;
    int num_phdrs;
} t_output_elf;

/* Build the output ELF header
 * Returns 0 on success, -1 on failure
 */
int elf_build_header(t_elf64_ehdr *ehdr,
                     const t_packer_layout *layout,
                     uint64_t entry_point);

/* Build all program headers
 * phdrs array must be pre-allocated with layout->num_phdrs elements
 * Returns 0 on success, -1 on failure
 */
int elf_build_phdrs(t_elf64_phdr *phdrs,
                    const t_packer_layout *layout,
                    const t_stage_info *stage1,
                    const uint8_t *stage1_raw);

/* ============================================================================
 * File Writer - Write data to output file descriptor
 * ============================================================================ */

/* Write full buffer to fd, handling partial writes
 * Returns 0 on success, -1 on failure
 */
int writer_write_all(int fd, const void *buf, size_t count);

/* Write padding bytes (zeros) to reach target offset
 * Returns 0 on success, -1 on failure
 */
int writer_pad_to(int fd, size_t current_offset, size_t target_offset);

/* Write a chunk of data followed by page padding
 * Returns new file offset, or -1 on failure
 */
ssize_t writer_write_segment(int fd, const void *data, size_t size,
                           size_t current_offset, size_t page_size);

/* ============================================================================
 * Encryption - Generic crypto streaming encryption (via crypto.h)
 * ============================================================================ */

/* The crypto abstraction layer provides t_crypto_state in crypto.h.
 * Use crypto_init(), crypto_encrypt_stream(), and crypto_cleanup() for
 * streaming encryption operations.
 *
 * Example usage:
 *   t_crypto_state state;
 *   crypto_init(&state, CRYPTO_ALG_CHACHA20, key, nonce);
 *   crypto_encrypt_stream(fd, &state, data, size);
 *   crypto_cleanup(&state);
 *
 * To add a new algorithm:
 *   1. Define it in crypto.h's t_crypto_algorithm enum
 *   2. Implement t_crypto_ops interface in a new .c file
 *   3. Register in crypto.c's g_crypto_registry
 */

/* ============================================================================
 * manifest Writer - Write manifest and end marker
 * ============================================================================ */

typedef struct {
    uint64_t guest_hull_start;
    uint64_t guest_hull_end;
    uint64_t guest_entry;
    const t_elf64_ehdr *guest_ehdr;
    const uint8_t *key;
    const uint8_t *nonce;
    int key_interactive;     /* 1 if key is from env/stdin, 0 if stored in binary */
    t_crypto_algorithm algorithm;  /* Encryption/compression algorithm */
    size_t key_size;         /* Actual key size for algorithm */
    size_t nonce_size;       /* Actual nonce size for algorithm */
} t_manifest_params;

/* Write t_manifest structure to fd
 * Returns 0 on success, -1 on failure
 */
int manifest_write(int fd, const t_packer_layout *layout,
                   const t_manifest_params *params);

/* Write end marker structure to fd
 * Returns 0 on success, -1 on failure
 */
int manifest_write_end_marker(int fd, t_elf64_off manifest_offset);

/* Write complete t_manifest with all fields set
 * Returns 0 on success, -1 on failure
 */
int manifest_write_complete(int fd, const t_packer_layout *layout,
                            const t_manifest_params *params,
                            size_t guest_size,
                            size_t stage2_size);

/* ============================================================================
 * Utilities - Path and file helpers
 * ============================================================================ */

/* Read stage1 or stage2 from the packer's directory
 * Returns malloc'd buffer on success, NULL on failure
 * Size is written to *size
 */
void *utils_read_stage_file(const char *name, size_t *size);

/* Get the directory containing the current executable
 * Returns 0 on success, -1 on failure
 */
int utils_get_executable_dir(char *buf, size_t bufsize);

/* Align value up to n (power of 2) */
static inline uint64_t align_up(uint64_t value, uint64_t n)
{
    return (value + n - 1) & ~(n - 1);
}

/* ============================================================================
 * Relocations - Apply relocations to stage1
 * ============================================================================ */

/* Apply relocations to stage1 binary in memory
 * base_offset: where stage1 will be loaded in the final executable
 * Returns 0 on success, -1 on failure
 */
int relocations_apply(uint8_t *stage1_data, size_t stage1_size,
                      uint64_t base_offset);

#endif /* PACKER_INTERNAL_H */
