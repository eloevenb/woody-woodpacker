#ifndef PACKER_INTERNAL_H
# define PACKER_INTERNAL_H

# include <stddef.h>
# include <stdint.h>
# include <unistd.h>
# include "elf.h"
# include "manifest.h"
# include "format.h"
# include "packer.h"

typedef struct {
    uint64_t start;
    uint64_t end;
} t_convex_hull;

int hull_calc(const uint8_t *data, size_t size, t_convex_hull *hull);
int hull_count_load_segments(const uint8_t *data, size_t size);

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

int layout_calc(t_packer_layout *layout,
                const t_stage_info *stage1,
                const t_stage_info *guest,
                uint64_t base_offset,
                size_t stage2_size);

typedef struct {
    t_elf64_ehdr ehdr;
    t_elf64_phdr *phdrs;
    int num_phdrs;
} t_output_elf;

int elf_build_header(t_elf64_ehdr *ehdr,
                     const t_packer_layout *layout,
                     uint64_t entry_point);

int elf_build_phdrs(t_elf64_phdr *phdrs,
                    const t_packer_layout *layout,
                    const t_stage_info *stage1,
                    const uint8_t *stage1_raw);

int writer_write_all(int fd, const void *buf, size_t count);
int writer_pad_to(int fd, size_t current_offset, size_t target_offset);
ssize_t writer_write_segment(int fd, const void *data, size_t size,
                           size_t current_offset, size_t page_size);

/* File position utilities */
off_t file_pos_get(int fd);
off_t file_pos_set(int fd, off_t offset);
size_t file_pos_current(int fd);

typedef struct {
    uint64_t guest_hull_start;
    uint64_t guest_hull_end;
    uint64_t guest_entry;
    const t_elf64_ehdr *guest_ehdr;
    const uint8_t *key;
    const uint8_t *nonce;
    const t_packer_options *opts;
} t_manifest_params;

int manifest_write_end_marker(int fd, t_elf64_off manifest_offset);
int manifest_write(int fd, const t_packer_layout *layout,
                            const t_manifest_params *params,
                            size_t guest_size,
                            size_t stage2_size);

void *utils_read_stage_file(const char *name, size_t *size);
int utils_get_executable_dir(char *buf, size_t bufsize);

uint64_t align_up(uint64_t value, uint64_t n);

int relocations_apply(uint8_t *stage1_data, size_t stage1_size,
                      uint64_t base_offset);

/* ELF output writing */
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

/* PE output writing */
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

#endif
