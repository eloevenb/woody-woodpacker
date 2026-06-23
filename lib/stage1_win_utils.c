/**
 * stage1_win_utils.c - Utility functions for Windows Stage1 Loader
 */

#include <stdint.h>
#include <stddef.h>
#include "../include/stage_win_internal.h"

void *ft_memcpy(void *dest, const void *src, size_t n) {
    uint8_t *d = dest;
    const uint8_t *s = src;
    while (n--)
        *d++ = *s++;
    return dest;
}

int ft_memcmp(const void *s1, const void *s2, size_t n) {
    const uint8_t *p1 = s1;
    const uint8_t *p2 = s2;
    while (n--) {
        if (*p1 != *p2)
            return (*p1 - *p2);
        p1++;
        p2++;
    }
    return 0;
}
