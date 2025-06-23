#ifndef ENCRYPTION_H
# define ENCRYPTION_H

# include <stddef.h>

int	encrypt_segment(unsigned char *segment, size_t size, unsigned char encryption_key);

#endif