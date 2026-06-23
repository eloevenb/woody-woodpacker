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
 *   - Memory map with size limits and validation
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

/* Memory map a file for reading with maximum size validation
 *
 * Similar to mmap_file but enforces a maximum file size limit.
 * This prevents memory exhaustion from accidentally mapping huge files.
 *
 * If the file exceeds max_size, an error is printed and NULL is returned.
 *
 * Returns mapped memory on success, NULL on failure.
 * If size_out is non-NULL, the actual file size is written there.
 */
void *mmap_file_ro(const char *path, size_t *size_out, size_t max_size)
{
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        perror("open");
        return NULL;
    }

    struct stat st;
    if (fstat(fd, &st) < 0) {
        perror("fstat");
        close(fd);
        return NULL;
    }

    if (st.st_size == 0) {
        fprintf(stderr, "Error: File is empty\n");
        close(fd);
        return NULL;
    }

    if ((size_t)st.st_size > max_size) {
        fprintf(stderr, "Error: File too large (%zu bytes, max %zu MB)\n",
                (size_t)st.st_size, max_size / (1024 * 1024));
        close(fd);
        return NULL;
    }

    void *map = mmap(NULL, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);

    if (map == MAP_FAILED) {
        perror("mmap");
        return NULL;
    }

    if (size_out)
        *size_out = st.st_size;
    return map;
}
