/* Packer Public Interface */

#ifndef PACKER_H
# define PACKER_H

# include <stddef.h>
# include <stdint.h>

# define PACKER_MAX_INPUT_SIZE  (256 * 1024 * 1024)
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

void packer_options_init(t_packer_options *opts);

/* Pack an executable file */
t_packer_result packer_run(const t_packer_options *opts);

/* Check if a file can be packed */
t_packer_result packer_check(const char *path, char *info, size_t info_size);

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

#endif
