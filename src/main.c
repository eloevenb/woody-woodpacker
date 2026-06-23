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
#include <stdlib.h>
#include <string.h>
#include "../include/packer.h"
#include "../libarg/libarg.h"

/* ============================================================================
 * Version Information
 * ============================================================================ */

#define WOODY_VERSION   "1.0.0"
#define WOODY_NAME      "woody-woodpacker"

/* ============================================================================
 * Command-Line Interface
 * ============================================================================ */

static const t_arg_spec g_arg_specs[] = {
    {"help",      'h', ARG_BOOL,   0, "Show this help message", NULL, NULL},
    {"version",   'V', ARG_BOOL,   0, "Show version information", NULL, NULL},
    {"verbose",   'v', ARG_BOOL,   0, "Enable verbose output", NULL, NULL},
    {"check",     'c', ARG_BOOL,   0, "Check if file is packable (dry run)", NULL, NULL},
    {"list",      'l', ARG_BOOL,   0, "List supported formats", NULL, NULL},
    {"output",    'o', ARG_STRING, 0, "Output file path", "FILE", "woody"},
    {"interactive", 'i', ARG_BOOL, 0,
     "Interactive mode: get key from env/stdin (not stored in binary)", NULL, NULL},
};

static const t_positional_spec g_positional_specs[] = {
    {"input", "Input executable file to pack", 0},
};

/* ============================================================================
 * Help and Information
 * ============================================================================ */

static void print_version(void)
{
    printf("%s version %s\n", WOODY_NAME, WOODY_VERSION);
    printf("\n");
    printf("Supported formats: %s\n", packer_get_supported_formats());
}

static void print_formats(void)
{
    printf("Supported executable formats:\n");
    printf("\n");
    printf("  ELF64    - Linux/Unix 64-bit executables\n");
    printf("  PE32     - Windows 32-bit executables\n");
    printf("  PE64     - Windows 64-bit executables\n");
    printf("\n");
    printf("More formats can be added by implementing the t_format_ops interface.\n");
}

static void print_usage(const char *program_name)
{
    printf("Usage: %s [options] <input-file>\n", program_name);
    printf("\n");
    printf("Pack an executable by encrypting it and prepending a loader stub.\n");
    printf("The packed executable decrypts and runs the original at runtime.\n");
    printf("\n");
    printf("Options:\n");
    printf("  -h, --help          Show this help message\n");
    printf("  -V, --version       Show version information\n");
    printf("  -v, --verbose       Enable verbose output\n");
    printf("  -c, --check         Check if file can be packed (no output)\n");
    printf("  -l, --list          List supported formats\n");
    printf("  -o, --output FILE   Output file (default: woody)\n");
    printf("  -i, --interactive   Get key from env/stdin (not stored in binary)\n");
    printf("\n");
    printf("Examples:\n");
    printf("  %s /bin/ls                    # Pack /bin/ls -> woody\n", program_name);
    printf("  %s -o packed -v program       # Pack with output name and verbose\n", program_name);
    printf("  %s -c /bin/ls                # Check if /bin/ls can be packed\n", program_name);
}

/* ============================================================================
 * Argument Parsing
 * ============================================================================ */

typedef struct {
    t_packer_options packer_opts;
    int show_help;
    int show_version;
    int check_only;
    int list_formats;
    const char *input_path;
} t_cli_options;

static int parse_command_line(int argc, char **argv, t_cli_options *opts)
{
    t_arg_parser parser;

    memset(opts, 0, sizeof(t_cli_options));
    packer_options_init(&opts->packer_opts);

    /* Initialize parser */
    if (arg_init(&parser, g_arg_specs,
                 sizeof(g_arg_specs) / sizeof(g_arg_specs[0])) != 0) {
        fprintf(stderr, "%s: Failed to initialize argument parser\n", argv[0]);
        return -1;
    }

    /* Set positional arguments */
    if (arg_set_positional_specs(&parser, g_positional_specs,
                                  sizeof(g_positional_specs) / sizeof(g_positional_specs[0]),
                                  NULL) != 0) {
        fprintf(stderr, "%s: Failed to set positional specs\n", argv[0]);
        arg_free(&parser);
        return -1;
    }

    /* Parse arguments */
    if (arg_parse(&parser, argc, argv) != 0) {
        fprintf(stderr, "%s: %s\n", argv[0],
                parser.error_msg ? parser.error_msg : "Unknown error");
        if (parser.error_spec && parser.error_spec->long_name) {
            fprintf(stderr, "  (option: --%s)\n", parser.error_spec->long_name);
        }
        fprintf(stderr, "\n");
        print_usage(argv[0]);
        arg_free(&parser);
        return -1;
    }

    /* Extract flags */
    int val;
    if (arg_get_bool(&parser, "help", &val) == 0 && val) {
        opts->show_help = 1;
    }
    if (arg_get_bool(&parser, "version", &val) == 0 && val) {
        opts->show_version = 1;
    }
    if (arg_get_bool(&parser, "verbose", &val) == 0 && val) {
        opts->packer_opts.verbose = 1;
    }
    if (arg_get_bool(&parser, "check", &val) == 0 && val) {
        opts->check_only = 1;
    }
    if (arg_get_bool(&parser, "list", &val) == 0 && val) {
        opts->list_formats = 1;
    }
    if (arg_get_bool(&parser, "interactive", &val) == 0 && val) {
        opts->packer_opts.key_interactive = 1;
    }

    /* Extract options */
    const char *strval;
    if (arg_get_string(&parser, "output", &strval) == 0) {
        opts->packer_opts.output_path = strval;
    }

    /* Extract positional argument */
    const char **positionals;
    size_t pos_count;
    if (arg_get_positionals(&parser, &positionals, &pos_count) == 0) {
        if (pos_count > 0) {
            opts->input_path = positionals[0];
            opts->packer_opts.input_path = positionals[0];
        }
    }

    arg_free(&parser);
    return 0;
}

/* ============================================================================
 * Main Entry Point
 * ============================================================================ */

int main(int argc, char **argv)
{
    t_cli_options opts;

    /* Parse command line */
    if (parse_command_line(argc, argv, &opts) < 0) {
        return 1;
    }

    /* Handle info-only flags */
    if (opts.show_help) {
        print_usage(argv[0]);
        return 0;
    }

    if (opts.show_version) {
        print_version();
        return 0;
    }

    if (opts.list_formats) {
        print_formats();
        return 0;
    }

    /* Validate input file provided */
    if (!opts.input_path) {
        fprintf(stderr, "%s: No input file specified\n", argv[0]);
        fprintf(stderr, "\n");
        print_usage(argv[0]);
        return 1;
    }

    /* Check mode - validate without packing */
    if (opts.check_only) {
        char info[256];
        t_packer_result result = packer_check(opts.input_path, info, sizeof(info));

        if (result == PACKER_OK) {
            printf("OK: %s can be packed\n", opts.input_path);
            printf("Format: %s\n", info);
            return 0;
        } else {
            printf("NO: %s\n", packer_result_string(result));
            if (info[0]) {
                printf("Details: %s\n", info);
            }
            return 1;
        }
    }

    /* Run packer */
    t_packer_result result = packer_run(&opts.packer_opts);

    if (result != PACKER_OK) {
        fprintf(stderr, "%s: Packing failed: %s\n",
                argv[0], packer_result_string(result));
        return 1;
    }

    return 0;
}
