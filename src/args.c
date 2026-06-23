#include <stdio.h>

#include "../libarg/libarg.h"
#include "../include/packer.h"
#include "../include/libft.h"



int parse_command_line(int argc, char **argv, t_cli_options *opts, t_arg_parser *parser)
{
    int         int_val;
    const char  *strval;
    const char  **positionals;
    size_t      pos_count;
    static const t_arg_spec arg_specs[] = {
        {"help",      'h', ARG_BOOL,   0, "Show this help message", NULL, NULL},
        {"verbose",   'v', ARG_BOOL,   0, "Enable verbose output", NULL, NULL},
        {"check",     'c', ARG_BOOL,   0, "Check if file is packable (dry run)", NULL, NULL},
        {"output",    'o', ARG_STRING, 0, "Output file path", "FILE", "woody"},
        {"interactive", 'i', ARG_BOOL, 0,
        "Interactive mode: get key from env/stdin (not stored in binary)", NULL, NULL},
    };

    static const t_positional_spec positional_specs[] = {
        {"INPUT_BIN", "Input file path", ARG_REQUIRED},
    };

    static const char *help_footer = "Supported executable formats:\n"
    "  ELF64    - Linux/Unix 64-bit executables\n"
    "  PE32     - Windows 32-bit executables\n"
    "  PE64     - Windows 64-bit executables\n"
    "\n"
    "More formats can be added by implementing the t_format_ops interface.\n";

    ft_memset(opts, 0, sizeof(t_cli_options));
    packer_options_init(&opts->packer_opts);

    /* Initialize parser */
    if (arg_init(parser, arg_specs,
                 sizeof(arg_specs) / sizeof(arg_specs[0])) != 0) {
        fprintf(stderr, "%s: Failed to initialize argument parser\n", argv[0]);
        return -1;
    }

    /* Set positional arguments */
    if (arg_set_positional_specs(parser, positional_specs,
                                  sizeof(positional_specs) / sizeof(positional_specs[0]),
                                  NULL) != 0) {
        fprintf(stderr, "%s: Failed to set positional specs\n", argv[0]);
        arg_free(parser);
        return -1;
    }
    arg_set_help_footer(parser, help_footer);
    /* Parse arguments */
    if (arg_parse(parser, argc, argv) != 0) {
        if (!(arg_get_bool(parser, "help", &int_val) == 0 && int_val)) {
            fprintf(stderr, "%s: %s\n", argv[0],
                    parser->error_msg ? parser->error_msg : "Unknown error");
            if (parser->error_spec && parser->error_spec->long_name) {
                fprintf(stderr, "  (option: --%s)\n", parser->error_spec->long_name);
            }
            fprintf(stderr, "\n");
        }
        arg_print_help(parser, argv[0]);
        arg_free(parser);
        return -1;
    }

    /* Extract flags */
    if (arg_get_bool(parser, "help", &int_val) == 0 && int_val) {
        opts->show_help = 1;
    }
    if (arg_get_bool(parser, "verbose", &int_val) == 0 && int_val) {
        opts->packer_opts.verbose = 1;
    }
    if (arg_get_bool(parser, "check", &int_val) == 0 && int_val) {
        opts->check_only = 1;
    }
    if (arg_get_bool(parser, "interactive", &int_val) == 0 && int_val) {
        opts->packer_opts.key_interactive = 1;
    }

    if (arg_get_string(parser, "output", &strval) == 0) {
        opts->packer_opts.output_path = strval;
    }

    if (arg_get_positionals(parser, &positionals, &pos_count) == 0) {
        if (pos_count > 0) {
            opts->input_path = positionals[0];
            opts->packer_opts.input_path = positionals[0];
        }
    }
    return 0;
}
