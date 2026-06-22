/* stage1: Stage2 loader for non-PIE executables (Part 18)
 *
 * This code is mapped at the beginning of the packed executable.
 * Its job is:
 * 1. Find stage2 via t_manifest
 * 2. Map stage2 into memory (at any address, "out of the way")
 * 3. Apply relocations to stage2
 * 4. Jump to stage2's entry point
 *
 * Stage2 then handles the guest.
 *
 * This two-stage approach solves the brk problem: stage1 shares the
 * packed executable's brk (which matches the guest's), and stage2 gets
 * mapped "out of the way" so the guest can be loaded at its fixed address.
 */

#include "../include/libft.h"
#include "../include/manifest.h"
#include "../include/loader.h"

/* pre_main - called from _start in start.S with stack pointer as argument */
int pre_main(void *stack) {
    /* Map our own executable to find stage2 */
    const char self_path[] = "/proc/self/exe";
    t_file self;
    if (file_open(&self, self_path, O_RDONLY) < 0)
        return (1);

    if (file_map(&self, PROT_READ) < 0) {
        file_close(&self);
        return (1);
    }

    /* Read manifest */
    t_manifest manifest;
    if (manifest_read(self.map, self.size, &manifest) < 0) {
        file_close(&self);
        return (1);
    }

    /* Check if we have stage2 */
    if (manifest.stage2.len == 0 || manifest.stage2.offset == 0) {
        file_close(&self);
        return (1);
    }

    /* Get pointer to stage2 data */
    const uint8_t *stage2_data = (const uint8_t *)self.map + manifest.stage2.offset;
    size_t stage2_size = manifest.stage2.len;

    /* Parse stage2 ELF */
    t_loaded_object stage2_obj;
    if (loader_parse_elf(stage2_data, stage2_size, &stage2_obj) < 0) {
        file_close(&self);
        return (1);
    }

    /* Load stage2 segments into memory */
    /* Stage2 is PIE, so it will be mapped "out of the way" (at a random address) */
    if (loader_load_segments(&stage2_obj, stage2_data) < 0) {
        file_close(&self);
        return (1);
    }

    /* Apply relocations to stage2 */
    loader_apply_relocations(&stage2_obj, stage2_data);

    /* We can close self mapping now */
    file_close(&self);

    /* Find stage2's entry point symbol */
    uint64_t entry_addr;
    if (loader_lookup_symbol(&stage2_obj, "entry", &entry_addr) < 0) {
        /* Fallback: use ELF header entry point */
        entry_addr = stage2_obj.entry_point;
    }

    /* Create a function pointer and call stage2
     * stage2(entry_point, stack) -> !
     * Stage2 takes our stack pointer and handles everything else
     */
    typedef void (*stage2_entry_t)(void *stack_top);
    stage2_entry_t stage2_entry = (stage2_entry_t)entry_addr;

    /* Launch stage2 - does not return */
    stage2_entry(stack);

    /* Should never reach here */
    return (1);
}
