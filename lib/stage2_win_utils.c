/**
 * stage2_win_utils.c - Utility functions for Windows Stage2 Loader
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

void *ft_memset(void *s, int c, size_t n) {
    uint8_t *p = s;
    while (n--)
        *p++ = (uint8_t)c;
    return s;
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

size_t ft_strlen(const char *s) {
    size_t len = 0;
    while (s[len])
        len++;
    return len;
}

void write_error(const char *msg) {
    if (!g_GetStdHandle || !g_WriteFile)
        return;
    HANDLE hStdErr = g_GetStdHandle(STD_ERROR_HANDLE);
    if (hStdErr != INVALID_HANDLE_VALUE) {
        DWORD written;
        g_WriteFile(hStdErr, msg, ft_strlen(msg), &written, NULL);
    }
}
