/* ============================================================================
 * File Utilities (libc version)
 *
 * This module provides file I/O utilities using standard libc functions.
 * It is used by the packer (which runs with libc), not by stage1/stage2
 * (which use lib/file.c with raw syscalls).
 *
 * Responsibilities:
 *   - Read entire file into malloc'd memory
 *   - Memory map files (for guest binary inspection)
 * ============================================================================ */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include "../include/packer.h"

/* Read a file into malloc'd memory */
void *read_file(const char *path, size_t *size)
{
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        perror("open");
        return (NULL);
    }

    struct stat st;
    if (fstat(fd, &st) < 0) {
        perror("fstat");
        close(fd);
        return (NULL);
    }

    void *data = malloc(st.st_size);
    if (!data) {
        perror("malloc");
        close(fd);
        return (NULL);
    }

    ssize_t n = read(fd, data, st.st_size);
    close(fd);

    if (n != st.st_size) {
        free(data);
        return (NULL);
    }

    if (size)
        *size = st.st_size;
    return (data);
}

/* Memory map a file for read-only access */
void *mmap_file(const char *path, size_t *size)
{
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        perror("open");
        return (NULL);
    }

    struct stat st;
    if (fstat(fd, &st) < 0) {
        perror("fstat");
        close(fd);
        return (NULL);
    }

    void *map = mmap(NULL, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);

    if (map == MAP_FAILED) {
        perror("mmap");
        return (NULL);
    }

    if (size)
        *size = st.st_size;
    return (map);
}
