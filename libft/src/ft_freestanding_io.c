/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ft_freestanding_io.c                               :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: eloevenb <eloevenb@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/01 00:00:00 by eloevenb          #+#    #+#             */
/*   Updated: 2025/01/01 00:00:00 by eloevenb         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../libft_freestanding.h"

/* ============================================================================
 * Syscall wrappers for freestanding I/O (no libc dependency)
 * ============================================================================ */

#define SYS_write   1
#define STDOUT_FILENO   1

static long ft_syscall3(long n, long a1, long a2, long a3)
{
    long ret;

    __asm__ __volatile__ (
        "syscall"
        : "=a"(ret)
        : "a"(n), "D"(a1), "S"(a2), "d"(a3)
        : "rcx", "r11", "memory"
    );
    return (ret);
}

static long ft_write(int fd, const void *buf, size_t count)
{
    return (ft_syscall3(SYS_write, fd, (long)buf, count));
}

/* ============================================================================
 * Freestanding I/O functions
 * ============================================================================ */

void ft_puts(const char *s, int fd)
{
    size_t  len;

    if (!s)
        return;
    len = ft_strlen(s);
    ft_write(fd, s, len);
}

int ft_putchar(int c)
{
    char    ch;

    ch = (char)c;
    ft_write(STDOUT_FILENO, &ch, 1);
    return (c);
}

int ft_putstr(const char *s)
{
    size_t  len;

    if (!s)
        return (0);
    len = ft_strlen(s);
    ft_write(STDOUT_FILENO, s, len);
    return ((int)len);
}

int ft_putendl(const char *s)
{
    size_t  len;

    len = ft_putstr(s);
    ft_write(STDOUT_FILENO, "\n", 1);
    return ((int)len + 1);
}

static int ft_putnbr_internal(unsigned int n)
{
    char    buf[12];
    int     i;
    int     count;

    if (n == 0)
    {
        ft_write(STDOUT_FILENO, "0", 1);
        return (1);
    }
    i = 0;
    while (n > 0)
    {
        buf[i++] = '0' + (n % 10);
        n /= 10;
    }
    count = i;
    while (i > 0)
        ft_write(STDOUT_FILENO, &buf[--i], 1);
    return (count);
}

int ft_putnbr(int n)
{
    int count;

    count = 0;
    if (n < 0)
    {
        ft_write(STDOUT_FILENO, "-", 1);
        count++;
        n = -n;
    }
    count += ft_putnbr_internal((unsigned int)n);
    return (count);
}

int ft_puthex(unsigned long n)
{
    const char  hex[] = "0123456789abcdef";
    char        buf[32];
    int         i;
    int         count;

    if (n == 0)
    {
        ft_write(STDOUT_FILENO, "0", 1);
        return (1);
    }
    i = 0;
    while (n > 0)
    {
        buf[i++] = hex[n & 0xf];
        n >>= 4;
    }
    count = i;
    while (i > 0)
        ft_write(STDOUT_FILENO, &buf[--i], 1);
    return (count);
}

int ft_putdec(unsigned long n)
{
    char    buf[32];
    int     i;
    int     count;

    if (n == 0)
    {
        ft_write(STDOUT_FILENO, "0", 1);
        return (1);
    }
    i = 0;
    while (n > 0)
    {
        buf[i++] = '0' + (n % 10);
        n /= 10;
    }
    count = i;
    while (i > 0)
        ft_write(STDOUT_FILENO, &buf[--i], 1);
    return (count);
}

int ft_putint(long n)
{
    int count;

    count = 0;
    if (n < 0)
    {
        ft_write(STDOUT_FILENO, "-", 1);
        count++;
        n = -n;
    }
    count += ft_putdec((unsigned long)n);
    return (count);
}
