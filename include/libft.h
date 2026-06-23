#ifndef LIBFT_H
#define LIBFT_H

#include <stdint.h>
#include <stddef.h>
#include "syscall.h"
#include "elf.h"

size_t ft_strlen(const char *s);
int ft_strcmp(const char *s1, const char *s2);
int ft_strncmp(const char *s1, const char *s2, size_t n);
char *ft_strcpy(char *dest, const char *src);
char *ft_strncpy(char *dest, const char *src, size_t n);
void *ft_memcpy(void *dest, const void *src, size_t n);
void *ft_memmove(void *dest, const void *src, size_t n);
void *ft_memset(void *s, int c, size_t n);
int ft_memcmp(const void *s1, const void *s2, size_t n);
char *ft_strcat(char *dest, const char *src);
char *ft_strchr(const char *s, int c);
void ft_bzero(void *s, size_t n);

int ft_atoi(const char *s);
unsigned long ft_strtoul(const char *s, char **endptr, int base);

void ft_putchar(char c);
void ft_puts(const char *s);
void print(const char *s);
void print_hex(unsigned long n);
void print_dec(unsigned long n);
void print_int(long n);

void heap_init(void *start, size_t size);

typedef struct {
    int fd;
    size_t size;
    void *map;
} t_file;

int file_open(t_file *f, const char *path, int flags);
int file_create(t_file *f, const char *path, int mode);
void file_close(t_file *f);
int file_map(t_file *f, int prot);
size_t file_write(t_file *f, const void *buf, size_t count);

/* ELF utilities */
void *elf_map(const char *path, size_t *size);

#endif
