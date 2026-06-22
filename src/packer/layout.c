/* ============================================================================
 * Layout Module
 *
 * This module handles all calculations for the output file structure.
 * It is pure computation - no I/O, no side effects, fully testable.
 *
 * Responsibilities:
 *   - Calculate convex hull (memory region spanning LOAD segments)
 *   - Calculate file offsets for each component
 *   - Determine if brk extension segment is needed
 * ============================================================================ */

#include "../../include/packer_internal.h"

/* Calculate convex hull from ELF LOAD segments
 *
 * The convex hull is the memory region spanning all PT_LOAD segments.
 * This tells us the minimum and maximum virtual addresses used by the binary.
 *
 * Test cases:
 *   - Empty ELF (too small) -> returns -1
 *   - ELF with no LOAD segments -> returns -1
 *   - Single LOAD segment -> hull = segment range
 *   - Multiple LOAD segments -> hull = min(start) to max(end)
 */
int hull_calc(const uint8_t *data, size_t size, t_convex_hull *hull)
{
    if (size < sizeof(t_elf64_ehdr))
        return (-1);

    t_elf64_ehdr *ehdr = (t_elf64_ehdr *)data;
    if (!elf_check_header(ehdr))
        return (-1);

    if (ehdr->e_phoff + ehdr->e_phnum * sizeof(t_elf64_phdr) > size)
        return (-1);

    t_elf64_phdr *phdr = (t_elf64_phdr *)(data + ehdr->e_phoff);

    hull->start = (uint64_t)-1;
    hull->end = 0;
    int found = 0;

    for (int i = 0; i < ehdr->e_phnum; i++) {
        if (phdr[i].p_type == PT_LOAD) {
            found = 1;
            if (phdr[i].p_vaddr < hull->start)
                hull->start = phdr[i].p_vaddr;
            uint64_t seg_end = phdr[i].p_vaddr + phdr[i].p_memsz;
            if (seg_end > hull->end)
                hull->end = seg_end;
        }
    }

    return (found ? 0 : -1);
}

/* Count number of LOAD segments in an ELF
 *
 * This is needed to know how many program headers to allocate for stage1.
 */
int hull_count_load_segments(const uint8_t *data, size_t size)
{
    if (size < sizeof(t_elf64_ehdr))
        return (-1);

    t_elf64_ehdr *ehdr = (t_elf64_ehdr *)data;
    if (!elf_check_header(ehdr))
        return (-1);

    if (ehdr->e_phoff + ehdr->e_phnum * sizeof(t_elf64_phdr) > size)
        return (-1);

    t_elf64_phdr *phdr = (t_elf64_phdr *)(data + ehdr->e_phoff);
    int count = 0;

    for (int i = 0; i < ehdr->e_phnum; i++) {
        if (phdr[i].p_type == PT_LOAD)
            count++;
    }

    return (count);
}

/* Calculate all file offsets and memory layout
 *
 * This is the core layout calculation. It determines where each component
 * will be placed in the output file and what memory addresses they'll use.
 *
 * Layout structure:
 *   [ELF Header][Program Headers][padding]
 *   [Stage1 binary][padding]
 *   [Stage2 binary (optional)][padding]
 *   [Encrypted Guest][padding]
 *   [t_manifest][End Marker]
 *
 * Test cases:
 *   - PIE guest (hull.start == 0) -> base_offset = 0x800000
 *   - Non-PIE guest -> base_offset = guest_hull.start
 *   - stage2_size == 0 -> stage2 not included in layout
 */
int layout_calc(t_packer_layout *layout,
                const t_stage_info *stage1,
                const t_stage_info *guest,
                uint64_t base_offset,
                size_t stage2_size)
{
    /* Count stage1 LOAD segments */
    layout->stage1_load_count = hull_count_load_segments(stage1->data, stage1->size);
    if (layout->stage1_load_count < 0)
        return (-1);

    /* Calculate stage1 hull after relocation */
    layout->base_offset = base_offset;
    layout->stage1_hull_start = (uint64_t)-1;
    layout->stage1_hull_end = 0;

    t_elf64_ehdr *stage1_ehdr = (t_elf64_ehdr *)stage1->data;
    t_elf64_phdr *stage1_phdr = (t_elf64_phdr *)(stage1->data + stage1_ehdr->e_phoff);

    for (int i = 0; i < stage1_ehdr->e_phnum; i++) {
        if (stage1_phdr[i].p_type == PT_LOAD) {
            uint64_t vaddr = stage1_phdr[i].p_vaddr;
            if (vaddr < layout->stage1_hull_start)
                layout->stage1_hull_start = vaddr;
            uint64_t seg_end = vaddr + stage1_phdr[i].p_memsz;
            if (seg_end > layout->stage1_hull_end)
                layout->stage1_hull_end = seg_end;
        }
    }

    (void)layout->stage1_hull_start;
    uint64_t stage1_new_end = base_offset + layout->stage1_hull_end;

    /* Calculate brk segment size - extends memory if guest needs more than stage1 */
    layout->stage1_aligned_end = align_up(stage1_new_end, 0x1000);
    layout->guest_aligned_end = align_up(guest->hull.end, 0x1000);
    layout->need_brk_phdr = (layout->guest_aligned_end > layout->stage1_aligned_end) ? 1 : 0;

    /* Calculate file offsets */
    layout->phdr_offset = sizeof(t_elf64_ehdr);
    /* PHDR + stage1 LOAD segments + optional BRK + GNU_STACK */
    layout->num_phdrs = 1 + layout->stage1_load_count + (layout->need_brk_phdr ? 1 : 0) + 1;
    layout->first_segment_offset = align_up(
        layout->phdr_offset + layout->num_phdrs * sizeof(t_elf64_phdr), 0x1000);

    layout->stage1_offset = layout->first_segment_offset;
    layout->stage2_offset = layout->stage1_offset + align_up(stage1->size, 0x1000);
    layout->guest_offset = stage2_size > 0
        ? layout->stage2_offset + align_up(stage2_size, 0x1000)
        : layout->stage2_offset;
    layout->manifest_offset = align_up(layout->guest_offset + guest->size, 0x1000);

    return (0);
}
