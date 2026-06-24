/*
 * Packer Cleanup Module
 *
 * Resource cleanup and error logging utilities.
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>

#include "format.h"
#include "packer_internal.h"

/* Log error info if buffer provided */
void log_check_error(char *info, size_t info_size, const char *msg)
{
    if (info && info_size > 0)
        snprintf(info, info_size, "%s", msg);
}

/* Cleanup all allocated resources */
void cleanup_resources(uint8_t *guest_data, size_t guest_size,
                       t_exec_info *guest_info,
                       uint8_t *stage1_data,
                       t_exec_info *stage1_info,
                       uint8_t *stage2_data,
                       int out_fd)
{
    if (out_fd >= 0)
        close(out_fd);
    free(stage2_data);
    if (stage1_info)
        format_free(stage1_info);
    free(stage1_data);
    if (guest_info)
        format_free(guest_info);
    if (guest_data)
        munmap(guest_data, guest_size);
}

/* Cleanup stage2 data */
void cleanup_stage2(t_stage2_ctx *stage2)
{
    free(stage2->stage2_data);
}
