#include "../include/libft.h"

size_t ft_strlen(const char *s) {
    size_t len = 0;
    if (!s) return (0);
    while (s[len]) len++;
    return (len);
}

int ft_strcmp(const char *s1, const char *s2) {
    if (!s1 || !s2) return (0);
    while (*s1 && *s1 == *s2) {
        s1++;
        s2++;
    }
    return (*(unsigned char *)s1 - *(unsigned char *)s2);
}

int ft_strncmp(const char *s1, const char *s2, size_t n) {
    if (!s1 || !s2) return (0);
    while (n && *s1 && *s1 == *s2) {
        s1++;
        s2++;
        n--;
    }
    if (n == 0) return (0);
    return (*(unsigned char *)s1 - *(unsigned char *)s2);
}

char *ft_strcpy(char *dest, const char *src) {
    if (!dest || !src) return (NULL);
    char *d = dest;
    while ((*d++ = *src++));
    return (dest);
}

char *ft_strncpy(char *dest, const char *src, size_t n) {
    if (!dest || !src) return (NULL);
    char *d = dest;
    while (n && (*d++ = *src++)) n--;
    while (n--) *d++ = '\0';
    return (dest);
}

void *ft_memcpy(void *dest, const void *src, size_t n) {
    if (!dest || !src) return (NULL);
    unsigned char *d = dest;
    const unsigned char *s = src;
    while (n--) *d++ = *s++;
    return (dest);
}

void *ft_memmove(void *dest, const void *src, size_t n) {
    if (!dest || !src) return (NULL);
    unsigned char *d = dest;
    const unsigned char *s = src;
    if (d < s) {
        while (n--) *d++ = *s++;
    } else {
        d += n;
        s += n;
        while (n--) *--d = *--s;
    }
    return (dest);
}

void *ft_memset(void *s, int c, size_t n) {
    if (!s) return (NULL);
    unsigned char *p = s;
    while (n--) *p++ = (unsigned char)c;
    return (s);
}

int ft_memcmp(const void *s1, const void *s2, size_t n) {
    if (!s1 || !s2) return (0);
    const unsigned char *p1 = s1, *p2 = s2;
    while (n--) {
        if (*p1 != *p2) return (*p1 - *p2);
        p1++;
        p2++;
    }
    return (0);
}

char *ft_strcat(char *dest, const char *src) {
    if (!dest || !src) return (NULL);
    char *d = dest;
    while (*d) d++;
    while ((*d++ = *src++));
    return (dest);
}

char *ft_strchr(const char *s, int c) {
    if (!s) return (NULL);
    while (*s) {
        if (*s == c) return (char *)s;
        s++;
    }
    return (NULL);
}

int ft_atoi(const char *s) {
    if (!s) return (0);
    int n = 0;
    int sign = 1;
    if (*s == '-') {
        sign = -1;
        s++;
    }
    while (*s >= '0' && *s <= '9') {
        n = n * 10 + (*s - '0');
        s++;
    }
    return (n * sign);
}

unsigned long ft_strtoul(const char *s, char **endptr, int base) {
    if (!s) return (0);
    unsigned long n = 0;
    if (base == 0) {
        if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
            base = 16;
            s += 2;
        } else {
            base = 10;
        }
    }
    while ((*s >= '0' && *s <= '9') ||
           (base == 16 && ((*s >= 'a' && *s <= 'f') || (*s >= 'A' && *s <= 'F')))) {
        int digit;
        if (*s >= '0' && *s <= '9') digit = *s - '0';
        else if (*s >= 'a' && *s <= 'f') digit = *s - 'a' + 10;
        else digit = *s - 'A' + 10;
        n = n * base + digit;
        s++;
    }
    if (endptr) *endptr = (char *)s;
    return (n);
}

void ft_bzero(void *s, size_t n) {
    if (!s) return;
    unsigned char *p = s;
    while (n--) *p++ = 0;
}