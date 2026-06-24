#ifndef PACKER_INTERNAL_H
# define PACKER_INTERNAL_H

# include <stddef.h>
# include <stdint.h>
# include <unistd.h>
# include <fcntl.h>
# include "elf.h"
# include "format.h"
# include "packer.h"
# include "chacha20.h"

/* ============================================================================
 * Type Definitions
 * ============================================================================ */

typedef struct {
    uint64_t start;
    uint64_t end;
} t_convex_hull;

typedef struct {
    int stage1_load_count;
    int need_brk_phdr;
    t_elf64_off phdr_offset;
    int num_phdrs;
    t_elf64_off first_segment_offset;
    t_elf64_off stage1_offset;
    t_elf64_off stage2_offset;
    t_elf64_off guest_offset;
    t_elf64_off manifest_offset;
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

typedef struct {
    t_elf64_ehdr ehdr;
    t_elf64_phdr *phdrs;
    int num_phdrs;
} t_output_elf;

typedef struct {
    uint64_t guest_hull_start;
    uint64_t guest_hull_end;
    uint64_t guest_entry;
    const t_elf64_ehdr *guest_ehdr;
    const uint8_t *key;
    const uint8_t *nonce;
    const t_packer_options *opts;
} t_manifest_params;

/* Context structures for packing operations */
typedef struct {
    t_format_type format_type;
    const char *stage1_name;
    const char *stage2_name;
} t_output_format;

typedef struct {
    uint8_t *guest_data;
    size_t guest_size;
    t_exec_info guest_info;
    t_format_type guest_type;
} t_guest_ctx;

typedef struct {
    uint8_t *stage1_data;
    size_t stage1_size;
    t_exec_info stage1_info;
} t_stage1_ctx;

typedef struct {
    uint8_t *stage2_data;
    size_t stage2_size;
} t_stage2_ctx;

typedef struct {
    uint8_t key[CHACHA20_KEY_SIZE];
    uint8_t nonce[CHACHA20_NONCE_SIZE];
} t_crypto_ctx;

/* ============================================================================
 * Layout Calculation
 * ============================================================================ */

int layout_calc(t_packer_layout *layout,
                const t_stage_info *stage1,
                const t_stage_info *guest,
                uint64_t base_offset,
                size_t stage2_size);

/* ============================================================================
 * ELF Building
 * ============================================================================ */

int elf_build_header(t_elf64_ehdr *ehdr,
                     const t_packer_layout *layout,
                     uint64_t entry_point);

int elf_build_phdrs(t_elf64_phdr *phdrs,
                    const t_packer_layout *layout,
                    const t_stage_info *stage1,
                    const uint8_t *stage1_raw);

/* ============================================================================
 * Writer Utilities
 * ============================================================================ */

int writer_write_all(int fd, const void *buf, size_t count);
int writer_pad_to(int fd, size_t current_offset, size_t target_offset);
ssize_t writer_write_segment(int fd, const void *data, size_t size,
                           size_t current_offset, size_t page_size);

/* ============================================================================
 * File Position Utilities
 * ============================================================================ */

off_t file_pos_get(int fd);
off_t file_pos_set(int fd, off_t offset);
size_t file_pos_current(int fd);

/* ============================================================================
 * Manifest Writing
 * ============================================================================ */

int manifest_write_end_marker(int fd, t_elf64_off manifest_offset);
int manifest_write(int fd, const t_packer_layout *layout,
                            const t_manifest_params *params,
                            size_t guest_size,
                            size_t stage2_size);

/* ============================================================================
 * Utilities
 * ============================================================================ */

void *utils_read_stage_file(const char *name, size_t *size);
int utils_get_executable_dir(char *buf, size_t bufsize);
uint64_t align_up(uint64_t value, uint64_t n);

/* ============================================================================
 * Relocations
 * ============================================================================ */

int relocations_apply(uint8_t *stage1_data, size_t stage1_size,
                      uint64_t base_offset);

/* ============================================================================
 * Output Writing (ELF/PE)
 * ============================================================================ */

int write_elf_output(int out_fd,
                     const t_packer_layout *layout,
                     const t_stage_info *stage1,
                     const uint8_t *stage2_data,
                     size_t stage2_size,
                     const t_stage_info *guest,
                     uint64_t guest_entry,
                     const uint8_t *key,
                     const uint8_t *nonce,
                     const t_packer_options *opts);

int write_pe_output(int out_fd,
                    t_format_type pe_type,
                    const t_stage_info *stage1,
                    const uint8_t *stage2_data,
                    size_t stage2_size,
                    const t_stage_info *guest,
                    uint64_t guest_entry,
                    const uint8_t *key,
                    const uint8_t *nonce,
                    const t_packer_options *opts);

/* ============================================================================
 * Validation Functions (src/packer/validate.c)
 * ============================================================================ */

t_packer_result validate_options(const t_packer_options *opts);
int get_output_format(t_format_type input_type, t_output_format *out);
t_packer_result load_config(t_format_type guest_type,
                            t_output_format *out_fmt, int verbose);
t_packer_result validate_segments(const t_exec_info *exec_info,
                                   char *info, size_t info_size);
t_packer_result detect_format(uint8_t *data, size_t size, char *info,
                              size_t info_size, t_format_type *type);
t_packer_result check_file_access(const char *path, char *info, size_t info_size);

/* ============================================================================
 * Context Management (src/packer/context.c)
 * ============================================================================ */

const char* get_output_path(const t_packer_options *opts);

/* ============================================================================
 * Loader Functions (src/packer/loader.c)
 * ============================================================================ */

t_packer_result load_guest(const char *input_path, int verbose,
                           t_guest_ctx *guest);
t_packer_result load_guest_file(const char *path, uint8_t **data, size_t *size);
t_packer_result parse_guest_file(uint8_t *data, size_t size,
                                  t_format_type *type, t_exec_info *info);
t_packer_result load_stage1(const t_output_format *out_fmt,
                            uint8_t **data, size_t *size,
                            t_format_type *detected_type);
t_packer_result parse_stage1(uint8_t *data, size_t size, t_exec_info *info);
void load_stage2_data(const t_output_format *out_fmt, uint8_t **data,
                     size_t *size, int verbose);
t_packer_result load_and_parse_stage1(const t_output_format *out_fmt,
                                         int verbose, t_stage1_ctx *stage1);

/* ============================================================================
 * Writer Functions (src/packer/writer.c)
 * ============================================================================ */

t_packer_result write_elf(int out_fd, t_stage1_ctx *stage1,
                          t_stage2_ctx *stage2, t_guest_ctx *guest,
                          uint64_t base_offset,
                          const t_crypto_ctx *crypto,
                          const t_packer_options *opts);
t_packer_result write_pe(int out_fd, t_format_type format_type,
                         t_stage1_ctx *stage1, t_stage2_ctx *stage2,
                         t_guest_ctx *guest,
                         const t_crypto_ctx *crypto,
                         const t_packer_options *opts);
t_packer_result write_output(int out_fd, t_format_type format_type,
                             t_stage1_ctx *stage1, t_stage2_ctx *stage2,
                             t_guest_ctx *guest, uint64_t base_offset,
                             const t_crypto_ctx *crypto,
                             const t_packer_options *opts);
t_packer_result do_write_output(int out_fd, t_format_type format_type,
                                t_stage1_ctx *stage1, t_stage2_ctx *stage2,
                                t_guest_ctx *guest, uint64_t base_offset,
                                const t_crypto_ctx *crypto,
                                const t_packer_options *opts);
t_packer_result open_and_write(const char *output_path, int *out_fd,
                                t_format_type format_type,
                                t_stage1_ctx *stage1, t_stage2_ctx *stage2,
                                t_guest_ctx *guest, uint64_t base_offset,
                                t_crypto_ctx *crypto,
                                const t_packer_options *opts);
t_packer_result write_elf_format(int out_fd, const t_packer_layout *layout,
                                  const t_stage_info *stage1,
                                  const uint8_t *stage2_data,
                                  size_t stage2_size,
                                  const t_stage_info *guest,
                                  uint64_t guest_entry,
                                  const uint8_t *key, const uint8_t *nonce,
                                  const t_packer_options *opts);
t_packer_result write_pe_format(int out_fd, t_format_type pe_type,
                                const t_stage_info *stage1,
                                const uint8_t *stage2_data,
                                size_t stage2_size,
                                const t_stage_info *guest,
                                uint64_t guest_entry,
                                const uint8_t *key, const uint8_t *nonce,
                                const t_packer_options *opts);

/* ============================================================================
 * Orchestrator Functions (src/packer/orchestrator.c)
 * ============================================================================ */

t_packer_result pack_and_write(const t_packer_options *opts,
                               const char *output_path,
                               t_guest_ctx *guest,
                               t_stage1_ctx *stage1,
                               t_output_format *out_fmt,
                               int verbose);
t_packer_result init_packing(t_stage1_ctx *stage1, t_guest_ctx *guest,
                              t_stage2_ctx *stage2, t_output_format *out_fmt,
                              int verbose, uint64_t *base_offset);
t_packer_result relocate_stage1(t_stage1_ctx *stage1, t_guest_ctx *guest,
                                 uint64_t *base_offset, int verbose);
t_packer_result init_crypto(t_crypto_ctx *crypto, int verbose);
uint64_t calculate_base_offset(const t_exec_info *guest_info, int verbose);
void build_stage_infos(t_stage1_ctx *stage1, t_guest_ctx *guest,
                       t_stage_info *stage1_st, t_stage_info *guest_st);
t_convex_hull build_hull(const t_exec_info *info);
t_stage_info create_stage_info(uint8_t *data, size_t size, t_convex_hull hull);
t_packer_result calculate_elf_layout(const t_stage_info *stage1,
                                      const t_stage_info *guest,
                                      uint64_t base_offset,
                                      size_t stage2_size,
                                      t_packer_layout *layout);
t_packer_result apply_stage1_relocations(t_exec_info *info,
                                          uint8_t *data, size_t size,
                                          uint64_t base_offset,
                                          int verbose);

/* ============================================================================
 * Output Functions (src/packer/output.c)
 * ============================================================================ */

void print_packing_start(const char *input, const char *output, int verbose);
void print_guest_info(t_format_type type, const t_exec_info *info, int verbose);
void print_stage_info(size_t stage1_size, int num_segments, int verbose);
void print_output_format(const t_output_format *out_fmt, int verbose);
void print_results(const char *output_path, t_format_type format_type,
                   const uint8_t *key, int key_interactive, int verbose);
void print_encryption_key(const uint8_t *key, size_t key_size);

/* ============================================================================
 * Cleanup Functions (src/packer/cleanup.c)
 * ============================================================================ */

void cleanup_resources(uint8_t *guest_data, size_t guest_size,
                       t_exec_info *guest_info,
                       uint8_t *stage1_data,
                       t_exec_info *stage1_info,
                       uint8_t *stage2_data,
                       int out_fd);
void cleanup_stage2(t_stage2_ctx *stage2);
void log_check_error(char *info, size_t info_size, const char *msg);

/* ============================================================================
 * Check Functions (src/packer/check.c)
 * ============================================================================ */

void populate_info(const t_exec_info *exec_info, char *info, size_t info_size);

/* ============================================================================
 * Crypto Functions (src/packer/crypto.c - extended)
 * ============================================================================ */

t_packer_result generate_key(uint8_t *key);
t_packer_result generate_nonce(uint8_t *nonce);
t_packer_result create_output_fd(const char *path, int *fd);

#endif
