/*
 * Packer Main Module
 *
 * Main entry points and orchestration for the packing process.
 * Supporting functions are organized in src/packer/ submodules:
 *   - validate.c: Input validation and format detection
 *   - loader.c: File loading (guest, stage1, stage2)
 *   - orchestrator.c: Layout, relocations, crypto setup
 *   - writer.c: Output file writing (ELF/PE)
 *   - output.c: User-facing messages and results
 *   - cleanup.c: Resource cleanup
 *   - check.c: File validation (packer_check)
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "packer.h"
#include "format.h"
#include "packer_internal.h"

const char *packer_get_supported_formats(void)
{
    extern const char *format_get_supported_names(void);
    return format_get_supported_names();
}

/* Pack all components and write output */
t_packer_result pack_and_write(const t_packer_options *opts,
                               const char *output_path,
                               t_guest_ctx *guest,
                               t_stage1_ctx *stage1,
                               t_output_format *out_fmt,
                               int verbose)
{
    uint64_t base_offset;
    t_stage2_ctx stage2 = {0};
    t_crypto_ctx crypto = {0};
    int out_fd;

    t_packer_result result = init_packing(stage1, guest, &stage2, out_fmt, verbose, &base_offset);
    if (result == PACKER_OK) {
        result = init_crypto(&crypto, verbose);
        if (result == PACKER_OK) {
            result = open_and_write(output_path, &out_fd, out_fmt->format_type, stage1, &stage2,
                                    guest, base_offset, &crypto, opts);
            if (result == PACKER_OK)
                print_results(output_path, out_fmt->format_type, crypto.key, opts->key_interactive, verbose);
        }
    }

    cleanup_stage2(&stage2);
    return result;
}

/* Main packer orchestration */
t_packer_result packer_run(const t_packer_options *opts)
{
    t_packer_result result = validate_options(opts);
    if (result != PACKER_OK) return result;

    const char *output_path = get_output_path(opts);
    int verbose = opts->verbose;
    print_packing_start(opts->input_path, output_path, verbose);

    t_guest_ctx guest = {0};
    result = load_guest(opts->input_path, verbose, &guest);
    if (result != PACKER_OK) return result;

    t_output_format out_fmt;
    result = load_config(guest.guest_type, &out_fmt, verbose);
    if (result != PACKER_OK) {
        cleanup_resources(guest.guest_data, guest.guest_size, &guest.guest_info, NULL, NULL, NULL, -1);
        return result;
    }

    t_stage1_ctx stage1 = {0};
    result = load_and_parse_stage1(&out_fmt, verbose, &stage1);
    if (result != PACKER_OK) {
        cleanup_resources(NULL, 0, NULL, stage1.stage1_data, &stage1.stage1_info, NULL, -1);
        cleanup_resources(guest.guest_data, guest.guest_size, &guest.guest_info, NULL, NULL, NULL, -1);
        return result;
    }

    result = pack_and_write(opts, output_path, &guest, &stage1, &out_fmt, verbose);

    cleanup_resources(NULL, 0, NULL, stage1.stage1_data, &stage1.stage1_info, NULL, -1);
    cleanup_resources(guest.guest_data, guest.guest_size, &guest.guest_info, NULL, NULL, NULL, -1);
    return result;
}

/* Legacy compatibility wrapper */
int packer_run_legacy(const char *input_path, const char *output_path,
                    int verbose, int key_interactive)
{
    t_packer_options opts;
    packer_options_init(&opts);
    opts.input_path = input_path;
    opts.output_path = output_path;
    opts.verbose = verbose;
    opts.key_interactive = key_interactive;

    return packer_run(&opts);
}
