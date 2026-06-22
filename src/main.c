#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/packer.h"
#include "../libarg/libarg.h"

static const t_arg_spec g_specs[] = {
	{"help", 'h', ARG_BOOL, 0, "Show this help message", NULL, NULL},
	{"verbose", 'v', ARG_BOOL, 0, "Verbose output", NULL, NULL},
	{"interactive", 'i', ARG_BOOL, 0, "Interactive mode: key from env/stdin (not stored in binary)", NULL, NULL},
	{"output", 'o', ARG_STRING, 0, "Output file (default: woody)", "FILE", "woody"},
};

static const t_positional_spec g_positional_specs[] = {
	{"input", "Path to the executable to pack (required)", 0},
};

int parse_args_libarg(int argc, char **argv, Args *args)
{
	t_arg_parser	parser;
	int			show_help;
	int			verbose;
	int			interactive;
	const char	*output;
	const char	**positionals;
	size_t		positional_count;

	args->input = NULL;
	args->output = NULL;
	args->verbose = 0;
	args->key_interactive = 0;

	if (arg_init(&parser, g_specs, sizeof(g_specs) / sizeof(g_specs[0])) != 0) {
		fprintf(stderr, "Error: Failed to initialize argument parser\n");
		return (-1);
	}
	if (arg_set_positional_specs(&parser, g_positional_specs,
			sizeof(g_positional_specs) / sizeof(g_positional_specs[0]),
			NULL) != 0) {
		fprintf(stderr, "Error: Failed to set positional specs\n");
		arg_free(&parser);
		return (-1);
	}
	if (arg_parse(&parser, argc, argv) != 0) {
		fprintf(stderr, "%s: %s", argv[0],
			parser.error_msg ? parser.error_msg : "unknown error");
		if (parser.error_spec && parser.error_spec->long_name)
			fprintf(stderr, " (--%s)", parser.error_spec->long_name);
		fprintf(stderr, "\n\n");
		arg_print_help(&parser, argv[0]);
		arg_free(&parser);
		return (-1);
	}

	show_help = 0;
	if (arg_get_bool(&parser, "help", &show_help) == 0 && show_help) {
		arg_print_help(&parser, argv[0]);
		arg_free(&parser);
		exit(0);
	}

	if (arg_get_bool(&parser, "verbose", &verbose) == 0)
		args->verbose = verbose;
	if (arg_get_bool(&parser, "interactive", &interactive) == 0)
		args->key_interactive = interactive;
	if (arg_get_string(&parser, "output", &output) == 0)
		args->output = output;

	if (arg_get_positionals(&parser, &positionals, &positional_count) == 0
		&& positional_count > 0) {
		args->input = positionals[0];
	}

	if (!args->input) {
		fprintf(stderr, "Error: Missing input file\n");
		arg_print_help(&parser, argv[0]);
		arg_free(&parser);
		return (-1);
	}

	arg_free(&parser);
	return (0);
}

int main(int argc, char **argv) {
	Args args;
	if (parse_args_libarg(argc, argv, &args) < 0) {
		return (1);
	}

	if (args.verbose) {
		printf("%s: Packing %s -> %s\n", argv[0], args.input, args.output);
	}

	return (packer_run(args.input, args.output, args.verbose, args.key_interactive));
}
