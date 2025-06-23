#include <stdio.h>
#include <unistd.h>

#include "write_payload.h"

int	write_payload(const char *path, const uint8_t *buffer, size_t size)
{
	FILE *f = fopen(path, "wb");
    if (!f) {
        perror("fopen");
        return -1;
    }

    if (fwrite(buffer, 1, size, f) != size) {
        perror("fwrite");
        fclose(f);
        return -1;
    }

    fclose(f);
    return 0;
}