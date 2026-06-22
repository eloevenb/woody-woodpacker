#ifndef PACKER_H
# define PACKER_H

# include <stddef.h>
# include <stdint.h>
# include "elf.h"

/* Argument structure for packer */
typedef struct {
    const char *input;
    const char *output;
    int verbose;
    int key_interactive;    /* Key from env/stdin instead of stored in binary */
} Args;

/* Packer result codes */
# define PACKER_OK      0
# define PACKER_ERROR   1

/* Core packer function - performs the actual packing
 * Returns PACKER_OK on success, PACKER_ERROR on failure
 */
int packer_run(const char *input_path, const char *output_path, int verbose, int key_interactive);

/* Utility functions exposed for main.c */
void usage(const char *name);
int parse_args(int argc, char **argv, Args *args);

/* File reading utility */
void *read_file(const char *path, size_t *size);

#endif /* PACKER_H */
