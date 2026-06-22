#include "../include/libft.h"

/* Simple struct for fstat - minimal version */
struct stat_buf {
    unsigned long   st_dev;
    unsigned long   st_ino;
    unsigned long   st_nlink;
    unsigned int    st_mode;
    unsigned int    st_uid;
    unsigned int    st_gid;
    unsigned int    __pad0;
    unsigned long   st_rdev;
    long            st_size;
    long            st_blksize;
    long            st_blocks;
    unsigned long   st_atime;
    unsigned long   st_atime_nsec;
    unsigned long   st_mtime;
    unsigned long   st_mtime_nsec;
    unsigned long   st_ctime;
    unsigned long   st_ctime_nsec;
    long            __unused[3];
};

int file_open(t_file *f, const char *path, int flags) {
    f->fd = sys_open(path, flags, 0644);
    if (f->fd < 0)
        return (-1);

    struct stat_buf st;
    if (sys_fstat(f->fd, &st) < 0) {
        sys_close(f->fd);
        return (-1);
    }
    f->size = st.st_size;
    f->map = NULL;
    return (0);
}

int file_create(t_file *f, const char *path, int mode) {
    f->fd = sys_open(path, O_WRONLY | O_CREAT | O_TRUNC, mode);
    if (f->fd < 0)
        return (-1);
    f->size = 0;
    f->map = NULL;
    return (0);
}

void file_close(t_file *f) {
    if (f->map) {
        sys_munmap(f->map, f->size);
        f->map = NULL;
    }
    if (f->fd >= 0) {
        sys_close(f->fd);
        f->fd = -1;
    }
}

int file_map(t_file *f, int prot) {
    f->map = sys_mmap(NULL, f->size, prot, MAP_PRIVATE, f->fd, 0);
    if (f->map == MAP_FAILED)
        return (-1);
    return (0);
}

size_t file_write(t_file *f, const void *buf, size_t count) {
    return (sys_write(f->fd, buf, count));
}

void *elf_map(const char *path, size_t *size) {
    t_file f;
    if (file_open(&f, path, O_RDONLY) < 0)
        return (NULL);

    if (file_map(&f, PROT_READ) < 0) {
        file_close(&f);
        return (NULL);
    }

    void *data = f.map;
    if (size)
        *size = f.size;

    /* Keep fd open since we need the mapping */
    /* Caller must munmap when done */
    sys_close(f.fd);
    return (data);
}
