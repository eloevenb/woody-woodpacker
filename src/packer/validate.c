/*
 * Packer Validation Module
 *
 * Input validation, format detection, and output format configuration.
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include "packer.h"
#include "format.h"
#include "packer_internal.h"
#include "syscall.h"
#include "libft_freestanding.h"

/* Check file access using syscall (faccessat) */
static int ft_access(const char *path, int mode)
{
    return (int)sys_faccessat(AT_FDCWD, path, mode);
}

/* Validate packer options */
t_packer_result validate_options(const t_packer_options *opts)
{
    if (!opts || !opts->input_path) {
        fprintf(stderr, "Error: No input file specified\n");
        return PACKER_ERROR;
    }
    return PACKER_OK;
}

/* Get output path from options or use default */
const char* get_output_path(const t_packer_options *opts)
{
    return opts->output_path ? opts->output_path : PACKER_DEFAULT_OUTPUT;
}

/* Determine output format and stage1 based on input format */
int get_output_format(t_format_type input_type, t_output_format *out)
{
    ft_memset(out, 0, sizeof(t_output_format));

    switch (input_type) {
        case FORMAT_TYPE_ELF64:
            out->format_type = FORMAT_TYPE_ELF64;
            out->stage1_name = "stage1";
            out->stage2_name = "stage2";
            return 0;

        case FORMAT_TYPE_PE64:
            out->format_type = FORMAT_TYPE_PE64;
            out->stage1_name = "stage1_win.exe";
            out->stage2_name = "stage2_win.dll";
            return 0;

        case FORMAT_TYPE_PE32:
            out->format_type = FORMAT_TYPE_PE32;
            out->stage1_name = "stage1_win32.exe";
            out->stage2_name = "stage2_win32.dll";
            return 0;

        default:
            fprintf(stderr, "Error: No output format mapping for input type %d\n",
                    input_type);
            return -1;
    }
}

/* Load output format configuration */
t_packer_result load_config(t_format_type guest_type,
                            t_output_format *out_fmt, int verbose)
{
    if (get_output_format(guest_type, out_fmt) < 0) {
        fprintf(stderr, "Error: Cannot determine output format for input type\n");
        return PACKER_ERROR_FORMAT;
    }
    print_output_format(out_fmt, verbose);
    return PACKER_OK;
}

/* Check if file is readable */
t_packer_result check_file_access(const char *path, char *info, size_t info_size)
{
    if (ft_access(path, R_OK) < 0) {
        if (info && info_size > 0)
            snprintf(info, info_size, "%s", strerror(errno));
        return PACKER_ERROR_IO;
    }
    return PACKER_OK;
}

/* Detect and validate format type */
t_packer_result detect_format(uint8_t *data, size_t size, char *info,
                              size_t info_size, t_format_type *type)
{
    *type = format_detect(data, size);
    if (*type == FORMAT_TYPE_UNKNOWN) {
        if (info && info_size > 0)
            snprintf(info, info_size, "%s", "Unknown format");
        return PACKER_ERROR_FORMAT;
    }
    return PACKER_OK;
}

/* Validate exec info has loadable segments */
t_packer_result validate_segments(const t_exec_info *exec_info,
                                   char *info, size_t info_size)
{
    if (exec_info->num_segments == 0) {
        if (info && info_size > 0)
            snprintf(info, info_size, "%s", "No loadable segments found");
        return PACKER_ERROR_FORMAT;
    }
    return PACKER_OK;
}
