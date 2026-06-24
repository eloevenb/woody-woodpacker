/*
 * Packer Check Module
 *
 * File validation and format checking functionality.
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

#include "packer.h"
#include "format.h"
#include "packer_internal.h"

extern const char *packer_get_supported_formats(void);

/* Populate info string from exec info */
void populate_info(const t_exec_info *exec_info, char *info, size_t info_size)
{
    if (info && info_size > 0) {
        extern int format_get_info_string(const t_exec_info *, char *, size_t);
        format_get_info_string(exec_info, info, info_size);
    }
}

/* Check if a file can be packed */
t_packer_result packer_check(const char *path, char *info, size_t info_size)
{
    t_packer_result result = check_file_access(path, info, info_size);
    if (result != PACKER_OK) return result;

    size_t size;
    uint8_t *data = mmap_file_ro(path, &size, PACKER_MAX_INPUT_SIZE);
    if (!data) {
        log_check_error(info, info_size, "Failed to map file");
        return PACKER_ERROR_IO;
    }

    t_format_type type;
    result = detect_format(data, size, info, info_size, &type);
    if (result != PACKER_OK) { munmap(data, size); return result; }

    t_exec_info exec_info;
    if (format_parse(data, size, &exec_info) < 0) {
        log_check_error(info, info_size, "Failed to parse format");
        munmap(data, size);
        return PACKER_ERROR_FORMAT;
    }

    result = validate_segments(&exec_info, info, info_size);
    if (result == PACKER_OK)
        populate_info(&exec_info, info, info_size);

    format_free(&exec_info);
    munmap(data, size);
    return result;
}
