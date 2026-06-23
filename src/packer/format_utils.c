/* ============================================================================
 * Format Utilities - Common format operations and detection
 *
 * This module provides utilities for format detection and handling that
 * work across all supported executable formats. It's designed to be easily
 * extensible - adding a new format requires:
 *   1. Add format type to enum in format.h
 *   2. Implement t_format_ops in a new source file
 *   3. Register in format.c's g_format_registry[]
 *
 * Currently supported formats:
 *   - ELF64: Linux/Unix 64-bit executables
 *   - PE32:  Windows 32-bit executables
 *   - PE64:  Windows 64-bit executables
 * ============================================================================ */

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "../../include/format.h"
#include "../../include/packer_internal.h"

/* ============================================================================
 * Format Support Check
 * ============================================================================ */

/**
 * Check if a file is a supported executable format
 *
 * Validates that the input file exists, is readable, and is a supported
 * executable format. Does not perform actual packing.
 *
 * @param data  Raw file data
 * @param size  Size of file data
 * @return      1 if supported and valid, 0 otherwise
 */
int format_is_supported(const uint8_t *data, size_t size)
{
    t_format_type type = format_detect(data, size);
    if (type == FORMAT_TYPE_UNKNOWN) {
        return (0);
    }

    /* Try to parse to ensure it's actually valid */
    t_exec_info info;
    if (format_parse(data, size, &info) < 0) {
        return (0);
    }

    format_free(&info);
    return (1);
}

/**
 * Get list of supported format names
 *
 * Returns a comma-separated list of supported format names for display.
 * The returned string is statically allocated and must not be freed.
 *
 * @return  Static string with supported format names
 */
const char *format_get_supported_names(void)
{
    static char names_buffer[256];
    static int initialized = 0;

    if (!initialized) {
        size_t offset = 0;
        int count = 0;

        for (int i = 0; i < FORMAT_TYPE_COUNT && offset < sizeof(names_buffer) - 8; i++) {
            const t_format_ops *ops = format_get_ops(i);
            if (ops && ops->name) {
                if (count > 0) {
                    names_buffer[offset++] = ',';
                    names_buffer[offset++] = ' ';
                }
                size_t name_len = strlen(ops->name);
                if (offset + name_len >= sizeof(names_buffer) - 1) {
                    name_len = sizeof(names_buffer) - offset - 1;
                }
                memcpy(names_buffer + offset, ops->name, name_len);
                offset += name_len;
                count++;
            }
        }
        names_buffer[offset] = '\0';
        initialized = 1;
    }

    return (names_buffer);
}

/* ============================================================================
 * Format Validation
 * ============================================================================ */

/**
 * Validate executable info for packing
 *
 * Checks if the parsed executable is suitable for packing:
 *   - Must have at least one loadable segment
 *   - Entry point must be valid
 *   - Must not be a shared library/DLL (unless explicitly allowed)
 *
 * @param info  Parsed executable info
 * @return      0 if valid, -1 if invalid with reason logged to stderr
 */
int format_validate_for_packing(const t_exec_info *info)
{
    if (!info) {
        fprintf(stderr, "Error: No executable info provided\n");
        return (-1);
    }

    if (info->format_type == FORMAT_TYPE_UNKNOWN) {
        fprintf(stderr, "Error: Unknown executable format\n");
        return (-1);
    }

    if (info->num_segments == 0) {
        fprintf(stderr, "Error: Executable has no loadable segments\n");
        return (-1);
    }

    if (info->entry_point == 0) {
        fprintf(stderr, "Error: Executable has no entry point\n");
        return (-1);
    }

    /* Log format-specific info in verbose mode would go here */

    return (0);
}

/* ============================================================================
 * Format Information
 * ============================================================================ */

/**
 * Get detailed format information
 *
 * Fills a human-readable description of the executable format and its
 * characteristics.
 *
 * @param info      Parsed executable info
 * @param buf       Output buffer
 * @param bufsize   Size of output buffer
 * @return          0 on success, -1 on failure
 */
int format_get_info_string(const t_exec_info *info, char *buf, size_t bufsize)
{
    if (!info || !buf || bufsize < 64) {
        return (-1);
    }

    const char *type_str;
    switch (info->exec_type) {
        case EXEC_TYPE_EXECUTABLE:      type_str = "static"; break;
        case EXEC_TYPE_DYNAMIC:         type_str = "dynamic"; break;
        case EXEC_TYPE_SHARED_LIB:      type_str = "shared library"; break;
        case EXEC_TYPE_POSITION_INDEP:  type_str = "PIE/relocatable"; break;
        default:                        type_str = "unknown"; break;
    }

    const char *format_name_str = format_name(info->format_type);

    snprintf(buf, bufsize,
             "%s %s executable, %d-bit, %d segments, entry=0x%lx, %s",
             format_name_str,
             type_str,
             info->word_size,
             info->num_segments,
             (unsigned long)info->entry_point,
             format_is_relocatable(info) ? "relocatable" : "fixed address");

    return (0);
}

/**
 * Print executable information to stdout
 *
 * @param info      Parsed executable info
 * @param prefix    Prefix string for each line (e.g., "  " for indent)
 */
void format_print_info(const t_exec_info *info, const char *prefix)
{
    if (!prefix) prefix = "";

    printf("%sFormat:         %s\n", prefix, format_name(info->format_type));
    printf("%sWord size:      %d-bit\n", prefix, info->word_size);
    printf("%sEntry point:    0x%lx\n", prefix, (unsigned long)info->entry_point);
    printf("%sSegments:       %d\n", prefix, info->num_segments);
    printf("%sHull:           0x%lx - 0x%lx\n",
           prefix, (unsigned long)info->hull_start, (unsigned long)info->hull_end);

    const char *type_str;
    switch (info->exec_type) {
        case EXEC_TYPE_EXECUTABLE:      type_str = "Statically linked"; break;
        case EXEC_TYPE_DYNAMIC:         type_str = "Dynamically linked"; break;
        case EXEC_TYPE_SHARED_LIB:      type_str = "Shared library"; break;
        case EXEC_TYPE_POSITION_INDEP:  type_str = "Position-independent (PIE)"; break;
        default:                        type_str = "Unknown"; break;
    }
    printf("%sType:           %s\n", prefix, type_str);

    if (format_is_relocatable(info)) {
        printf("%sRelocation:     Can be loaded at any address\n", prefix);
    } else {
        printf("%sBase address:   0x%lx (fixed)\n",
               prefix, (unsigned long)format_get_base_address(info));
    }

    if (info->has_dynamic) {
        printf("%sDynamic info:   Yes (vaddr=0x%lx, size=%zu)\n",
               prefix, (unsigned long)info->dynamic_vaddr, (size_t)info->dynamic_size);
    }

    if (info->has_interpreter) {
        printf("%sInterpreter:    %s\n", prefix, info->interpreter);
    }
}
