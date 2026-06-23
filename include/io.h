#ifndef IO_H
# define IO_H

# include <stdint.h>
# include <stddef.h>
# include <unistd.h>

off_t file_pos_get(int fd);
off_t file_pos_set(int fd, off_t offset);
size_t file_pos_current(int fd);

int writer_write_all(int fd, const void *buf, size_t count);
int writer_pad_to(int fd, size_t current_offset, size_t target_offset);
ssize_t writer_write_segment(int fd, const void *data, size_t size,
                           size_t current_offset, size_t page_size);
#endif