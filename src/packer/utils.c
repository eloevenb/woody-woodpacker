/* ============================================================================
 * Utils Module
 *
 * This module provides utility functions for the packer that don't fit
 * elsewhere: path resolution, stage file reading, etc.
 *
 * Responsibilities:
 *   - Get the directory containing the current executable
 *   - Read stage1/stage2 files from packer's directory
 *   - Path manipulation helpers
 *
 * Note: read_file() is in lib/file_libc.c as it's a general utility
 * that might be useful elsewhere (and is properly separated from the
 * freestanding file.c used by stage1/stage2).
 * ============================================================================ */

#include <linux/limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include "packer.h"
#include "syscall.h"
#include "libft_freestanding.h"

/* Forward declaration - read_file is in lib/file_libc.c */
extern void *read_file(const char *path, size_t *size);

/* Get the directory containing the current executable
 *
 * Uses /proc/self/exe to find the executable path, then removes
 * the filename to get the directory. This allows the packer to
 * find stage1/stage2 relative to its own location.
 *
 * The returned path includes a trailing slash.
 *
 * Returns 0 on success, -1 on failure.
 *
 * Test cases:
 *   - Normal path /usr/local/bin/packer -> /usr/local/bin/
 *   - Single component packer -> ./
 *   - /packer (root) -> /
 */
int utils_get_executable_dir(char *buf, size_t bufsize)
{
    long len = sys_readlink("/proc/self/exe", buf, bufsize - 1);
    if (len < 0)
        return (-1);
    buf[len] = '\0';

    /* Find last slash and truncate after it */
    char *last_slash = ft_strrchr(buf, '/');
    if (last_slash) {
        *(last_slash + 1) = '\0';  /* Keep the trailing slash */
    } else {
        /* No slash found - use current directory */
        if (bufsize < 3)
            return (-1);
        ft_strncpy(buf, "./", bufsize);
    }

    return (0);
}

/* Read a stage file (stage1 or stage2) from the packer's directory
 *
 * Constructs the full path by combining the executable directory
 * with the filename, then reads the entire file into memory.
 *
 * The caller is responsible for freeing the returned buffer.
 *
 * Returns malloc'd buffer on success, NULL on failure.
 * The size is written to *size.
 */
void *utils_read_stage_file(const char *name, size_t *size)
{
    char path[PATH_MAX];
    char exec_dir[PATH_MAX];

    if (utils_get_executable_dir(exec_dir, sizeof(exec_dir)) < 0) {
        fprintf(stderr, "packer: Failed to get executable directory\n");
        return (NULL);
    }

    /* Build full path */
    int ret = snprintf(path, sizeof(path), "%s%s", exec_dir, name);
    if (ret < 0 || (size_t)ret >= sizeof(path)) {
        fprintf(stderr, "packer: Path too long: %s%s\n", exec_dir, name);
        return (NULL);
    }

    return (read_file(path, size));
}
