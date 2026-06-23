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

#include "syscall.h"
#include "woody_utils.h"
#include "manifest.h"
#include "loader.h"
#include <stddef.h>
#include <stdint.h>

/* Entry point called from _start in elf/start_elf.S with stack pointer as argument */
int pre_main(void *stack) {
    const char self_path[] = "/proc/self/exe";
    t_file self;
    if (file_open(&self, self_path, O_RDONLY) < 0)
        return (1);

    if (file_map(&self, PROT_READ) < 0) {
        file_close(&self);
        return (1);
    }

    t_manifest manifest;
    if (manifest_read(self.map, self.size, &manifest) < 0) {
        file_close(&self);
        return (1);
    }

    if (manifest.stage2.len == 0 || manifest.stage2.offset == 0) {
        file_close(&self);
        return (1);
    }

    const uint8_t *stage2_data = (const uint8_t *)self.map + manifest.stage2.offset;
    size_t stage2_size = manifest.stage2.len;

    t_loaded_object stage2_obj;
    if (loader_parse_elf(stage2_data, stage2_size, &stage2_obj) < 0) {
        file_close(&self);
        return (1);
    }

    if (loader_load_segments(&stage2_obj, stage2_data) < 0) {
        file_close(&self);
        return (1);
    }

    loader_apply_relocations(&stage2_obj, stage2_data);

    file_close(&self);

    uint64_t entry_addr;
    if (loader_lookup_symbol(&stage2_obj, "entry", &entry_addr) < 0)
        entry_addr = stage2_obj.entry_point;

    typedef void (*stage2_entry_t)(void *stack_top);
    stage2_entry_t stage2_entry = (stage2_entry_t)entry_addr;

    stage2_entry(stack);

    return (1);
}
