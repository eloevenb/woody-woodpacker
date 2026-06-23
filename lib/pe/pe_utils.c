/**
 * pe_utils.c - Utility functions for Windows PE loaders
 *
 * Common utility functions shared between Stage1 and Stage2 loaders.
 * Stage2-specific functions are guarded by STAGE2 define.
 */

#include <stdint.h>
#include <stddef.h>
#include "../../include/stage_win_internal.h"

#include "../../include/pe.h"
#include "../../include/win_types.h"

#ifdef __x86_64__
/* x64: GS segment register points to TEB */
PWW_TEB WW_NtCurrentTeb(void) {
    PWW_TEB teb;
    __asm__ volatile (
        "movq %%gs:0x30, %0"
        : "=r" (teb)
    );
    return teb;
}
#else
/* x86: FS segment register points to TEB */
PWW_TEB WW_NtCurrentTeb(void) {
    PWW_TEB teb;
    __asm__ volatile (
        "movl %%fs:0x18, %0"
        : "=r" (teb)
    );
    return teb;
}
#endif

/* Get PEB */
PWW_PEB WW_NtCurrentPeb(void) {
    return (WW_NtCurrentTeb()->ProcessEnvironmentBlock);
}

/* String comparison helpers */
int win_strcmp(const char *s1, const char *s2) {
    while (*s1 && *s2) {
        char c1 = (*s1 >= 'A' && *s1 <= 'Z') ? (*s1 + 32) : *s1;
        char c2 = (*s2 >= 'A' && *s2 <= 'Z') ? (*s2 + 32) : *s2;
        if (c1 != c2)
            return c1 - c2;
        s1++;
        s2++;
    }
    return (unsigned char)*s1 - (unsigned char)*s2;
}

int win_strncmp(const char *s1, const char *s2, size_t n) {
    while (n && *s1 && *s2) {
        char c1 = (*s1 >= 'A' && *s1 <= 'Z') ? (*s1 + 32) : *s1;
        char c2 = (*s2 >= 'A' && *s2 <= 'Z') ? (*s2 + 32) : *s2;
        if (c1 != c2)
            return c1 - c2;
        s1++;
        s2++;
        n--;
    }
    return n ? (unsigned char)*s1 - (unsigned char)*s2 : 0;
}

size_t win_strlen(const char *s) {
    size_t len = 0;
    while (s[len])
        len++;
    return len;
}

int pe_check_magic(const uint8_t *data, size_t size) {
    if (size < sizeof(t_pe_dos_header))
        return 0;
    t_pe_dos_header *dos = (t_pe_dos_header *)data;
    if (dos->e_magic != PE_DOS_MAGIC)
        return 0;
    if (dos->e_lfanew + sizeof(uint32_t) > size)
        return 0;
    uint32_t *pe_sig = (uint32_t *)(data + dos->e_lfanew);
    return (*pe_sig == PE_SIGNATURE);
}

t_pe_nt_headers_common *pe_get_nt_headers(const uint8_t *data) {
    t_pe_dos_header *dos = (t_pe_dos_header *)data;
    return (t_pe_nt_headers_common *)(data + dos->e_lfanew);
}

int pe_is_64bit(const uint8_t *data) {
    t_pe_nt_headers_common *nt = pe_get_nt_headers(data);
    uint16_t *magic = (uint16_t *)((uint8_t *)nt + sizeof(t_pe_nt_headers_common));
    return (*magic == PE_OPT_MAGIC_PE32_PLUS);
}

t_pe_section_header *pe_get_section_headers(const uint8_t *data) {
    t_pe_nt_headers_common *nt = pe_get_nt_headers(data);
    uint16_t opt_header_size = nt->FileHeader.SizeOfOptionalHeader;
    return (t_pe_section_header *)((uint8_t *)nt +
                                   sizeof(t_pe_nt_headers_common) +
                                   opt_header_size);
}

int pe_prot_from_section(uint32_t characteristics) {
    int prot = 0;
    if (characteristics & PE_SCN_MEM_READ)
        prot |= 0x1;  /* PROT_READ */
    if (characteristics & PE_SCN_MEM_WRITE)
        prot |= 0x2;  /* PROT_WRITE */
    if (characteristics & PE_SCN_MEM_EXECUTE)
        prot |= 0x4;  /* PROT_EXEC */
    return prot;
}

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

#ifdef STAGE2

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

#endif /* STAGE2 */
