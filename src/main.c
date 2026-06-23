/* ============================================================================
 * Woody Woodpacker - Main Entry Point
 *
 * A binary packer supporting multiple executable formats:
 *   - ELF64: Linux/Unix 64-bit executables
 *   - PE32:  Windows 32-bit executables
 *   - PE64:  Windows 64-bit executables
 *
 * Usage: woody [options] <input-file>
 *
 * The packer encrypts the input binary and prepends a loader stub (stage1)
 * that decrypts and executes the original program at runtime.
 * ============================================================================ */

#include <stdio.h>
#include "../include/packer.h"
#include "../libarg/libarg.h"


/* ============================================================================
 * Main Entry Point
 * ============================================================================ */

int main(int argc, char **argv)
{
    t_cli_options opts;
    t_arg_parser parser;

    if (parse_command_line(argc, argv, &opts, &parser) < 0) {
        arg_free(&parser);
        return 1;
    }

    if (opts.show_help) {
        arg_print_help(&parser, argv[0]);
        arg_free(&parser);
        return 0;
    }

    if (!opts.input_path) {
        fprintf(stderr, "%s: No input file specified\n", argv[0]);
        fprintf(stderr, "\n");
        arg_print_help(&parser, argv[0]);
        arg_free(&parser);
        return 1;
    }

    if (opts.check_only) {
        char info[256];
        t_packer_result result = packer_check(opts.input_path, info, sizeof(info));

        if (result == PACKER_OK) {
            printf("OK: %s can be packed\n", opts.input_path);
            printf("Format: %s\n", info);
            arg_free(&parser);
            return 0;
        } else {
            printf("NO: %s\n", packer_result_string(result));
            if (info[0]) {
                printf("Details: %s\n", info);
            }
            arg_free(&parser);
            return 1;
        }
    }

    /* Run packer */
    t_packer_result result = packer_run(&opts.packer_opts);

    if (result != PACKER_OK) {
        fprintf(stderr, "%s: Packing failed: %s\n",
                argv[0], packer_result_string(result));
        arg_free(&parser);
        return 1;
    }

    arg_free(&parser);
    return 0;
}
