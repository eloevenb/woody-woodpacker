/*
 * Packer Loader Module
 *
 * Guest file, stage1, and stage2 loading operations.
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

#include "packer.h"
#include "format.h"
#include "packer_internal.h"

/* Load guest file into memory */
t_packer_result load_guest_file(const char *path, uint8_t **data, size_t *size)
{
    *data = mmap_file_ro(path, size, PACKER_MAX_INPUT_SIZE);
    if (!*data) {
        fprintf(stderr, "Error: Failed to map input file\n");
        return PACKER_ERROR_IO;
    }
    return PACKER_OK;
}

/* Parse and validate guest file format */
t_packer_result parse_guest_file(uint8_t *data, size_t size,
                                  t_format_type *type,
                                  t_exec_info *info)
{
    *type = format_detect(data, size);
    if (*type == FORMAT_TYPE_UNKNOWN) {
        fprintf(stderr, "Error: Unknown input format (supported: %s)\n",
                packer_get_supported_formats());
        return PACKER_ERROR_FORMAT;
    }

    if (format_parse(data, size, info) < 0) {
        fprintf(stderr, "Error: Failed to parse input file\n");
        return PACKER_ERROR_FORMAT;
    }

    if (info->num_segments == 0) {
        fprintf(stderr, "Error: No loadable segments in input file\n");
        format_free(info);
        return PACKER_ERROR_FORMAT;
    }
    return PACKER_OK;
}

/* Load and parse guest (input) file */
t_packer_result load_guest(const char *input_path, int verbose,
                           t_guest_ctx *guest)
{
    t_packer_result result = load_guest_file(input_path, &guest->guest_data,
                                              &guest->guest_size);
    if (result != PACKER_OK)
        return result;

    result = parse_guest_file(guest->guest_data, guest->guest_size,
                               &guest->guest_type, &guest->guest_info);
    if (result != PACKER_OK) {
        munmap(guest->guest_data, guest->guest_size);
        guest->guest_data = NULL;
        return result;
    }

    print_guest_info(guest->guest_type, &guest->guest_info, verbose);
    return PACKER_OK;
}

/* Load stage1 file and validate format */
t_packer_result load_stage1(const t_output_format *out_fmt,
                            uint8_t **data, size_t *size,
                            t_format_type *detected_type)
{
    *data = utils_read_stage_file(out_fmt->stage1_name, size);
    if (!*data) {
        fprintf(stderr, "Error: Failed to load stage1 '%s'\n", out_fmt->stage1_name);
        return PACKER_ERROR_STAGE;
    }

    *detected_type = format_detect(*data, *size);
    if (*detected_type != out_fmt->format_type) {
        fprintf(stderr, "Error: Stage1 '%s' is not %s format (detected: %s)\n",
                out_fmt->stage1_name, format_name(out_fmt->format_type),
                format_name(*detected_type));
        free(*data);
        *data = NULL;
        return PACKER_ERROR_STAGE;
    }
    return PACKER_OK;
}

/* Parse stage1 executable info */
t_packer_result parse_stage1(uint8_t *data, size_t size, t_exec_info *info)
{
    if (format_parse(data, size, info) < 0) {
        fprintf(stderr, "Error: Failed to parse stage1\n");
        return PACKER_ERROR_STAGE;
    }
    return PACKER_OK;
}

/* Load stage1 and parse it */
t_packer_result load_and_parse_stage1(const t_output_format *out_fmt,
                                         int verbose, t_stage1_ctx *stage1)
{
    t_format_type stage1_type;
    t_packer_result result = load_stage1(out_fmt, &stage1->stage1_data,
                                          &stage1->stage1_size, &stage1_type);
    if (result != PACKER_OK)
        return result;

    result = parse_stage1(stage1->stage1_data, stage1->stage1_size,
                          &stage1->stage1_info);
    if (result != PACKER_OK) {
        free(stage1->stage1_data);
        stage1->stage1_data = NULL;
        return result;
    }

    print_stage_info(stage1->stage1_size, stage1->stage1_info.num_segments,
                     verbose);
    return PACKER_OK;
}

/* Load optional stage2 file */
void load_stage2_data(const t_output_format *out_fmt, uint8_t **data,
                       size_t *size, int verbose)
{
    *size = 0;
    *data = NULL;

    if (out_fmt->stage2_name) {
        *data = utils_read_stage_file(out_fmt->stage2_name, size);
        if (!*data && verbose)
            printf("Warning: Stage2 '%s' not available\n", out_fmt->stage2_name);
        else if (verbose)
            printf("Stage2: %zu bytes\n", *size);
    }
}
