/*
 * Packer Output Module
 *
 * User-facing output, progress messages, and results display.
 */

#include <stdint.h>
#include <stdio.h>
#include "format.h"
#include "packer_internal.h"
#include "chacha20.h"

/* Print packing start message */
void print_packing_start(const char *input, const char *output, int verbose)
{
    if (verbose)
        printf("Packing: %s -> %s\n", input, output);
}

/* Print guest file info */
void print_guest_info(t_format_type type, const t_exec_info *info, int verbose)
{
    if (verbose)
        printf("Input format: %s (%d-bit, %d segments)\n",
               format_name(type), info->word_size, info->num_segments);
}

/* Print stage info */
void print_stage_info(size_t stage1_size, int num_segments, int verbose)
{
    if (verbose)
        printf("Stage1: %zu bytes, %d segments\n", stage1_size, num_segments);
}

/* Print output format configuration */
void print_output_format(const t_output_format *out_fmt, int verbose)
{
    if (!verbose)
        return;

    printf("Output format: %s\n", format_name(out_fmt->format_type));
    printf("Using stage1: %s\n", out_fmt->stage1_name);
    if (out_fmt->stage2_name)
        printf("Using stage2: %s\n", out_fmt->stage2_name);
}

/* Print encryption key to stdout */
void print_encryption_key(const uint8_t *key, size_t key_size)
{
    printf("key_value: ");
    for (size_t i = 0; i < key_size; i++)
        printf("%02x", key[i]);
    printf("\n");
}

/* Print packing results */
void print_results(const char *output_path, t_format_type format_type,
                   const uint8_t *key, int key_interactive, int verbose)
{
    if (verbose) {
        printf("\nPacked executable created: %s\n", output_path);
        printf("Format: %s\n", format_name(format_type));
    }

    if (key_interactive) {
        printf("\nInteractive mode - key NOT stored in binary\n");
        printf("Set WOODY_KEY environment variable or provide via stdin\n");
    }

    print_encryption_key(key, CHACHA20_KEY_SIZE);
}
