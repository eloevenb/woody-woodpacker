/* ============================================================================
 * Writer Module
 *
 * This module handles low-level file writing operations.
 * All functions operate on a file descriptor and handle partial writes.
 *
 * Responsibilities:
 *   - Write buffers completely (handling partial writes)
 *   - Write padding (zeros) to reach alignment
 *   - Write segments with page alignment
 *
 * Design notes:
 *   - All functions return 0/-1 for easy error checking
 *   - EINTR handling could be added for robustness
 * ============================================================================ */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

#include "io.h"
#include "packer_internal.h"

/* Get current file position */
off_t file_pos_get(int fd)
{
    return lseek(fd, 0, SEEK_CUR);
}

/* Set file position */
off_t file_pos_set(int fd, off_t offset)
{
    return lseek(fd, offset, SEEK_SET);
}

/* Get current file position as size_t */
size_t file_pos_current(int fd)
{
    off_t pos = lseek(fd, 0, SEEK_CUR);
    return (size_t)(pos < 0 ? 0 : pos);
}

/* Write all bytes from buffer to file descriptor
 *
 * Handles partial writes by looping until complete or error.
 * Returns 0 on success, -1 on failure.
 *
 * Test cases:
 *   - Normal write -> returns 0
 *   - Write error -> returns -1
 *   - Partial write (e.g., disk full mid-write) -> handles correctly
 */
int writer_write_all(int fd, const void *buf, size_t count)
{
    const uint8_t *ptr = buf;
    size_t remaining = count;

    while (remaining > 0) {
        ssize_t written = write(fd, ptr, remaining);
        if (written < 0) {
            if (errno == EINTR)
                continue;
            return (-1);
        }
        ptr += written;
        remaining -= written;
    }

    return (0);
}

/* Static padding buffer - used by writer_pad_to
 * Using a 4KB buffer is efficient and page-aligned.
 */
static const char pad_buffer[4096] = {0};

/* Write padding bytes to reach target offset
 *
 * Calculates how many bytes are needed based on current offset,
 * then writes zeros until target is reached.
 *
 * Returns 0 on success, -1 on failure.
 *
 * Test cases:
 *   - current == target -> no write, returns 0
 *   - current < target -> writes (target - current) zeros
 *   - current > target -> error (should not happen)
 */
int writer_pad_to(int fd, size_t current_offset, size_t target_offset)
{
    if (current_offset > target_offset)
        return (-1);

    size_t to_pad = target_offset - current_offset;

    while (to_pad > 0) {
        size_t chunk = to_pad > sizeof(pad_buffer) ? sizeof(pad_buffer) : to_pad;
        if (writer_write_all(fd, pad_buffer, chunk) < 0)
            return (-1);
        to_pad -= chunk;
    }

    return (0);
}

/* Write a segment (data + page padding)
 *
 * Writes the data then pads to the next page boundary.
 * Returns the new file offset (after padding), or -1 on error.
 *
 * This is used for writing stage1, stage2 - they need to be page-aligned
 * for the next segment to start at a page boundary.
 *
 * Test cases:
 *   - size aligned to page -> no padding needed
 *   - size not aligned -> pads to next page
 *   - size == 0 -> just returns current_offset (no write)
 */
ssize_t writer_write_segment(int fd, const void *data, size_t size,
                             size_t current_offset, size_t page_size)
{
    if (size == 0)
        return (current_offset);

    /* Write the actual data */
    if (writer_write_all(fd, data, size) < 0)
        return (-1);

    /* Calculate and write padding to next page */
    size_t end_offset = current_offset + size;
    size_t next_page = align_up(end_offset, page_size);

    if (next_page > end_offset) {
        if (writer_pad_to(fd, end_offset, next_page) < 0)
            return (-1);
    }

    return (next_page);
}
