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

#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>

#include "packer.h"
#include "packer_internal.h"
#include "libft_freestanding.h"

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
    ft_memset(opts, 0, sizeof(t_packer_options));
    opts->output_path = PACKER_DEFAULT_OUTPUT;
}

