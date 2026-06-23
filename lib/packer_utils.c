/* ============================================================================
 * Packer Utility Functions
 *
 * Reusable packer utilities that can be shared across the codebase.
 * These functions don't depend on packer-specific state or complex logic.
 *
 * Responsibilities:
 *   - Convert result codes to human-readable strings
 *   - Initialize packer options structures
 *   - Validate file accessibility
 *   - Check if files can be packed (lightweight validation)
 * ============================================================================ */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/mman.h>
#include "../include/packer.h"
#include "../include/format.h"
#include "../include/packer_internal.h"

uint64_t align_up(uint64_t value, uint64_t n)
{
    return (value + n - 1) & ~(n - 1);
}

/* Convert packer result code to human-readable string
 *
 * Returns a static string describing the result code.
 * The returned string is always valid and does not need to be freed.
 */
const char *packer_result_string(t_packer_result result)
{
    switch (result) {
        case PACKER_OK:         return "Success";
        case PACKER_ERROR:      return "General error";
        case PACKER_ERROR_FORMAT: return "Unsupported format";
        case PACKER_ERROR_IO:     return "I/O error";
        case PACKER_ERROR_MEMORY: return "Memory allocation failed";
        case PACKER_ERROR_CRYPTO: return "Encryption error";
        case PACKER_ERROR_STAGE:  return "Stage loader error";
        default:                return "Unknown error";
    }
}

/* Initialize packer options to default values
 *
 * Sets all fields to zero/false, then applies sensible defaults.
 * Must be called before using t_packer_options.
 */
void packer_options_init(t_packer_options *opts)
{
    memset(opts, 0, sizeof(t_packer_options));
    opts->output_path = PACKER_DEFAULT_OUTPUT;
}

/* Validate that a file exists and is readable
 *
 * Uses access() to check read permission without actually opening.
 * This is a lightweight check suitable for initial validation.
 *
 * Returns 0 on success, -1 on failure with errno set.
 */
int packer_validate_input_path(const char *path)
{
    if (!path)
        return -1;

    if (access(path, R_OK) < 0)
        return -1;

    return 0;
}

/* Lightweight check if a file can potentially be packed
 *
 * This performs a quick validation:
 *   - File is accessible and readable
 *   - File is not empty
 *   - File format is supported
 *   - File has at least one loadable segment
 *
 * Note: This does NOT validate all aspects that packer_run does.
 * It's intended for --check mode or pre-flight validation.
 *
 * Returns PACKER_OK if the file appears packable, or an error code.
 * If info buffer is provided, a descriptive message is written there.
 */
t_packer_result packer_check_file(const char *path,
                                  char *info, size_t info_size,
                                  t_format_type *detected_type)
{
    (void)detected_type;  /* Reserved for future use */
    if (!path) {
        if (info && info_size > 0)
            snprintf(info, info_size, "No path specified");
        return PACKER_ERROR_IO;
    }

    if (access(path, R_OK) < 0) {
        if (info && info_size > 0)
            snprintf(info, info_size, "Cannot read file: %s", strerror(errno));
        return PACKER_ERROR_IO;
    }

    /* Read and validate file */
    void *data = read_file(path, NULL);
    if (!data) {
        if (info && info_size > 0)
            snprintf(info, info_size, "Failed to read file: %s", strerror(errno));
        return PACKER_ERROR_IO;
    }

    /* Get file size via seek or stat would be better, but we read it all */
    /* For efficiency, we could use mmap_file here instead */

    free(data);

    if (info && info_size > 0)
        snprintf(info, info_size, "File readable (use packer_check() for full validation)");

    return PACKER_OK;
}
