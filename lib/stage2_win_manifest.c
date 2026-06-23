/**
 * stage2_win_manifest.c - Manifest finding (memory-based) for Windows Stage2 Loader
 *
 * Finds manifest by searching backwards in memory from image end.
 */

#include <stdint.h>
#include <stddef.h>
#include "../include/stage_win_internal.h"

/* External reference from stage2_win_utils.c */
extern int ft_memcmp(const void *s1, const void *s2, size_t n);
extern void *ft_memcpy(void *dest, const void *src, size_t n);

/* Find manifest by searching backwards from end of image */
__attribute__((unused))
BOOL find_manifest(uint8_t *image_base, size_t image_size, t_manifest *manifest) {
    if (image_size < sizeof(t_manifest))
        return FALSE;

    uint8_t *search_start = image_base + image_size - sizeof(t_manifest);
    if (search_start < image_base)
        search_start = image_base;

    for (uint8_t *ptr = search_start; ptr >= image_base; ptr -= 8) {
        if (ft_memcmp(ptr, MANIFEST_MAGIC_STR, 8) == 0) {
            ft_memcpy(manifest, ptr, sizeof(t_manifest));
            return TRUE;
        }
    }
    return FALSE;
}
