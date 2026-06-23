#include <stddef.h>
#include <stdint.h>

#include "manifest.h"
#include "libft.h"

int manifest_read(const uint8_t *file_data, size_t file_size, t_manifest *out) {
    if (!file_data || file_size < sizeof(t_end_marker))
        return (-1);

    /* Read end marker from end of file */
    t_end_marker marker;
    ft_memcpy(&marker, file_data + file_size - sizeof(t_end_marker), sizeof(t_end_marker));

    /* Check magic */
    if (ft_memcmp(marker.magic, END_MARKER_MAGIC, 8) != 0)
        return (-1);

    if (marker.manifest_offset + sizeof(t_manifest) > file_size)
        return (-1);

    /* Read t_manifest */
    ft_memcpy(out, file_data + marker.manifest_offset, sizeof(t_manifest));

    /* Verify t_manifest magic */
    if (ft_memcmp(out->magic, MANIFEST_MAGIC, 8) != 0)
        return (-1);

    return (0);
}
