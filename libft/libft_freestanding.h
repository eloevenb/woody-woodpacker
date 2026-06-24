/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   libft_freestanding.h                               :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: eloevenb <eloevenb@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2022/11/08 11:18:22 by eloevenb          #+#    #+#             */
/*   Updated: 2025/01/01 00:00:00 by eloevenb         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef LIBFT_FREESTANDING_H
# define LIBFT_FREESTANDING_H

/* ============================================================================
 * FREESTANDING LIBFT - Pure functions only, no libc dependencies
 * No malloc, no I/O, no syscalls - just string/memory/character operations
 * ============================================================================ */

/* Basic type definitions (instead of stddef.h and stdint.h) */
#include <stddef.h>
typedef unsigned long           size_t;
typedef long                    ssize_t;
typedef unsigned char           uint8_t;
typedef unsigned short          uint16_t;
typedef unsigned int            uint32_t;
typedef unsigned long           uint64_t;
typedef signed char             int8_t;
typedef signed short            int16_t;
typedef signed int              int32_t;
typedef signed long             int64_t;

/* NULL definition */
# ifndef NULL
#  define NULL ((void *)0)
# endif

/* Standard file descriptors for freestanding I/O */
# ifndef STDIN_FILENO
#  define STDIN_FILENO    0
# endif
# ifndef STDOUT_FILENO
#  define STDOUT_FILENO   1
# endif
# ifndef STDERR_FILENO
#  define STDERR_FILENO   2
# endif

/* Limits */
# ifndef SIZE_MAX
#  define SIZE_MAX                  (~(size_t)0)
# endif
# ifndef INT_MAX
#  define INT_MAX                   2147483647
# endif
# ifndef INT_MIN
#  define INT_MIN                   (-2147483648)
# endif

/* ============================================================================
 * LIBC FUNCTIONS - pure computation (no malloc, no I/O, no syscalls)
 * ============================================================================ */

/* Character classification */
int     ft_isalpha(int c);
int     ft_isdigit(int c);
int     ft_isalnum(int c);
int     ft_isascii(int c);
int     ft_isprint(int c);
int     ft_toupper(int c);
int     ft_tolower(int c);

/* String functions */
size_t  ft_strlen(const char *s);
size_t  ft_strlcpy(char *dst, const char *src, size_t size);
size_t  ft_strlcat(char *dst, const char *src, size_t size);
char    *ft_strchr(const char *s, int c);
char    *ft_strrchr(const char *s, int c);
int     ft_strncmp(const char *s1, const char *s2, size_t n);
char    *ft_strnstr(const char *big, const char *little, size_t len);
int     ft_atoi(const char *nptr);
char    *ft_strcpy(char *dst, const char *src);
char    *ft_strncpy(char *dst, const char *src, size_t n);
char    *ft_strcat(char *dst, const char *src);
int     ft_strcmp(const char *s1, const char *s2);
unsigned long ft_strtoul(const char *nptr, char **endptr, int base);
long    ft_strtol(const char *nptr, char **endptr, int base);
double  ft_strtod(const char *nptr, char **endptr);

/* Memory functions */
void    *ft_memset(void *s, int c, size_t n);
void    ft_bzero(void *s, size_t n);
void    *ft_memcpy(void *dest, const void *src, size_t n);
void    *ft_memmove(void *dest, const void *src, size_t n);
void    *ft_memchr(const void *s, int c, size_t n);
int     ft_memcmp(const void *s1, const void *s2, size_t n);
void    *ft_calloc(size_t nmemb, size_t size);
void    *ft_realloc(void *ptr, size_t old_size, size_t new_size);

/* String iteration (no malloc version) */
void    ft_striteri(char *s, void (*f)(unsigned int, char*));
void    ft_puts(const char *s, int fd);
int     ft_putchar(int c);
int     ft_putstr(const char *s);
int     ft_putendl(const char *s);
int     ft_putnbr(int n);
int     ft_puthex(unsigned long n);
int     ft_putdec(unsigned long n);
int     ft_putint(long n);

#endif /* LIBFT_FREESTANDING_H */
