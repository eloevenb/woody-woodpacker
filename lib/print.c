#include "../include/libft.h"

void ft_putchar(char c) {
    sys_write(STDOUT_FILENO, &c, 1);
}

void ft_puts(const char *s) {
    sys_write(STDOUT_FILENO, s, ft_strlen(s));
}

void print(const char *s) {
    ft_puts(s);
}

void print_hex(unsigned long n) {
    const char hex[] = "0123456789abcdef";
    if (n == 0) {
        ft_putchar('0');
        return;
    }
    char buf[32];
    int i = 0;
    while (n > 0) {
        buf[i++] = hex[n & 0xf];
        n >>= 4;
    }
    while (i > 0) {
        ft_putchar(buf[--i]);
    }
}

void print_hex_fixed(unsigned long n, int digits) {
    const char hex[] = "0123456789abcdef";
    for (int i = digits - 1; i >= 0; i--) {
        ft_putchar(hex[(n >> (i * 4)) & 0xf]);
    }
}

void print_dec(unsigned long n) {
    if (n == 0) {
        ft_putchar('0');
        return;
    }
    char buf[32];
    int i = 0;
    while (n > 0) {
        buf[i++] = '0' + (n % 10);
        n /= 10;
    }
    while (i > 0) {
        ft_putchar(buf[--i]);
    }
}

void print_int(long n) {
    if (n < 0) {
        ft_putchar('-');
        n = -n;
    }
    print_dec((unsigned long)n);
}