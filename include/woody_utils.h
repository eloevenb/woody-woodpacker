#ifndef WOODY_UTILS_H
# define WOODY_UTILS_H

# include <stdint.h>
# include <stddef.h>

void heap_init(void *start, size_t size);
void *ft_malloc(size_t size);
void ft_free(void *ptr);
size_t ft_malloc_size(void *ptr);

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

#endif
