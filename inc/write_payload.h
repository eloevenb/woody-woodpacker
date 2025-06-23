#ifndef WRITE_PAYLOAD_H
# define WRITE_PAYLOAD_H

# include <stddef.h>
# include <stdint.h>

int write_payload(const char *path, const uint8_t *buffer, size_t size);

#endif
