/* Packer Public Interface */

#ifndef PACKER_H
# define PACKER_H

# include <stddef.h>
# include <stdint.h>

# define PACKER_MAX_INPUT_SIZE  (512 * 1024 * 1024)
# define PACKER_DEFAULT_OUTPUT   "woody"

typedef enum {
    PACKER_OK = 0,
    PACKER_ERROR,
    PACKER_ERROR_FORMAT,
    PACKER_ERROR_IO,
    PACKER_ERROR_MEMORY,
    PACKER_ERROR_CRYPTO,
    PACKER_ERROR_STAGE,
} t_packer_result;

const char *packer_result_string(t_packer_result result);

typedef struct {
    const char *input_path;
    const char *output_path;
    int verbose;
    int key_interactive;
} t_packer_options;

typedef struct s_arg_parser t_arg_parser;
typedef struct {
    t_packer_options packer_opts;
    int show_help;
    int check_only;
    const char *input_path;
} t_cli_options;


int parse_command_line(int argc, char **argv, t_cli_options *opts, t_arg_parser *parser);
void packer_options_init(t_packer_options *opts);

/* Pack an executable file */
t_packer_result packer_run(const t_packer_options *opts);

/* Check if a file can be packed */
t_packer_result packer_check(const char *path, char *info, size_t info_size);

/* Lightweight check if file is accessible and readable */
int packer_validate_input_path(const char *path);

/* Get list of supported formats */
const char *packer_get_supported_formats(void);

/* Legacy compatibility */
typedef struct {
    const char *input;
    const char *output;
    int verbose;
    int key_interactive;
} Args;

int packer_run_legacy(const char *input_path, const char *output_path,
                      int verbose, int key_interactive);

void usage(const char *name);
int parse_args(int argc, char **argv, Args *args);

void *read_file(const char *path, size_t *size);

/* Memory map a file with size limit validation */
void *mmap_file_ro(const char *path, size_t *size_out, size_t max_size);

#endif
