/* ============================================================================
 * PE Builder Header
 *
 * Public interface for building PE (Portable Executable) headers
 * for Windows output files.
 *
 * Reference: Microsoft PE and COFF Specification
 * ============================================================================ */

#ifndef PE_BUILDER_H
#define PE_BUILDER_H

#include <stdint.h>
#include <stddef.h>
#include "packer_internal.h"
#include "../include/pe.h"

/* Note: This header requires packer_internal.h to be included first
 * for t_packer_layout and t_stage_info definitions */

/* ============================================================================
 * PE32 (32-bit) Header Building
 * ============================================================================ */

/* Build complete PE32 header
 *
 * buf:          Output buffer for header data
 * buf_size:     Size of output buffer
 * layout:       Packer layout information
 * stage1:       Stage1 PE file info
 * stage1_raw:   Raw stage1 PE data
 * entry_point:  Entry point virtual address
 * image_base:   Preferred image base address
 *
 * Returns total header size on success, -1 on failure
 */
int pe_build_header_pe32(uint8_t *buf, size_t buf_size,
                         const t_packer_layout *layout,
                         const t_stage_info *stage1,
                         const uint8_t *stage1_raw,
                         uint64_t entry_point,
                         uint64_t image_base);

/* Build PE32 NT headers only */
int pe_build_nt_headers_pe32(t_pe32_nt_headers *nt,
                             const t_packer_layout *layout,
                             uint64_t entry_point,
                             int num_sections,
                             uint64_t image_base);

/* ============================================================================
 * PE32+ (64-bit) Header Building
 * ============================================================================ */

/* Build complete PE64 header
 *
 * buf:          Output buffer for header data
 * buf_size:     Size of output buffer
 * layout:       Packer layout information
 * stage1:       Stage1 PE file info
 * stage1_raw:   Raw stage1 PE data
 * entry_point:  Entry point virtual address
 * image_base:   Preferred image base address
 *
 * Returns total header size on success, -1 on failure
 */
int pe_build_header_pe64(uint8_t *buf, size_t buf_size,
                         const t_packer_layout *layout,
                         const t_stage_info *stage1,
                         const uint8_t *stage1_raw,
                         uint64_t entry_point,
                         uint64_t image_base);

/* Build PE64 NT headers only */
int pe_build_nt_headers_pe64(t_pe64_nt_headers *nt,
                             const t_packer_layout *layout,
                             uint64_t entry_point,
                             int num_sections,
                             uint64_t image_base);

/* ============================================================================
 * Section Header Building
 * ============================================================================ */

/* Build a single section header
 *
 * sect:           Output section header
 * name:           Section name (max 8 chars, null-padded)
 * virtual_address: Virtual address (RVA + image base)
 * virtual_size:    Size in memory
 * file_offset:     Offset in file
 * file_size:       Size in file
 * characteristics: Section flags (PE_SCN_*)
 */
int pe_build_section_header(t_pe_section_header *sect,
                            const char *name,
                            uint64_t virtual_address,
                            uint32_t virtual_size,
                            uint32_t file_offset,
                            uint32_t file_size,
                            uint32_t characteristics);

/* Build section headers from stage1 PE sections
 *
 * sects:        Output array of section headers
 * layout:       Packer layout
 * stage1:       Stage1 info
 * stage1_raw:   Raw stage1 data
 * image_base:   Target image base
 *
 * Returns number of sections created, or -1 on error
 */
int pe_build_section_headers(t_pe_section_header *sects,
                             const t_packer_layout *layout,
                             const t_stage_info *stage1,
                             const uint8_t *stage1_raw,
                             uint64_t image_base);

/* ============================================================================
 * Utility Functions
 * ============================================================================ */

/* Calculate required header size for given number of sections */
int pe_calc_header_size(int num_sections);

/* Set import directory entry */
void pe_set_import_directory(t_pe_data_directory *dd,
                             uint32_t rva,
                             uint32_t size);

/* Set relocation directory entry */
void pe_set_relocation_directory(t_pe_data_directory *dd,
                                 uint32_t rva,
                                 uint32_t size);

#endif /* PE_BUILDER_H */
