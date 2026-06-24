#ifndef SYSCALL_H
#define SYSCALL_H

#include <stdint.h>
#include <stddef.h>

/* Syscall numbers for x86_64 Linux */
#define SYS_read        0
#define SYS_write       1
#define SYS_open        2
#define SYS_close       3
#define SYS_stat        4
#define SYS_fstat       5
#define SYS_lstat       6
#define SYS_poll        7
#define SYS_lseek       8
#define SYS_mmap        9
#define SYS_mprotect    10
#define SYS_munmap      11
#define SYS_brk         12
#define SYS_rt_sigaction    13
#define SYS_rt_sigprocmask  14
#define SYS_ioctl       16
#define SYS_pread64     17
#define SYS_pwrite64    18
#define SYS_dup         32
#define SYS_exit        60
#define SYS_exit_group  231
#define SYS_arch_prctl  158
#define SYS_execve      59
#define SYS_readlink    89
#define SYS_faccessat   269

#define AT_FDCWD        -100

/* File descriptor constants */
#define STDIN_FILENO    0
#define STDOUT_FILENO   1
#define STDERR_FILENO   2

/* Open flags */
#ifndef O_RDONLY
#define O_RDONLY        00000000
#endif
#ifndef O_WRONLY
#define O_WRONLY        00000001
#endif
#ifndef O_RDWR
#define O_RDWR          00000002
#endif
#ifndef O_CREAT
#define O_CREAT         00000100
#endif
#ifndef O_TRUNC
#define O_TRUNC         00001000
#endif
#ifndef O_APPEND
#define O_APPEND        00002000
#endif

/* Mode flags */
#ifndef S_IRWXU
#define S_IRWXU         00700
#endif
#ifndef S_IRUSR
#define S_IRUSR         00400
#endif
#ifndef S_IWUSR
#define S_IWUSR         00200
#endif
#ifndef S_IXUSR
#define S_IXUSR         00100
#endif

/* mmap protections */
#ifndef PROT_NONE
#define PROT_NONE       0x0
#endif
#ifndef PROT_READ
#define PROT_READ       0x1
#endif
#ifndef PROT_WRITE
#define PROT_WRITE      0x2
#endif
#ifndef PROT_EXEC
#define PROT_EXEC       0x4
#endif

/* mmap flags */
#ifndef MAP_SHARED
#define MAP_SHARED      0x01
#endif
#ifndef MAP_PRIVATE
#define MAP_PRIVATE     0x02
#endif
#ifndef MAP_FIXED
#define MAP_FIXED       0x10
#endif
#ifndef MAP_ANONYMOUS
#define MAP_ANONYMOUS   0x20
#endif
#ifndef MAP_FAILED
#define MAP_FAILED      ((void *)-1)
#endif

/* arch_prctl codes */
#define ARCH_SET_FS     0x1002

/* Syscall wrappers */
long sys_read(int fd, void *buf, size_t count);
long sys_write(int fd, const void *buf, size_t count);
long sys_open(const char *pathname, int flags, int mode);
long sys_close(int fd);
void *sys_mmap(void *addr, size_t length, int prot, int flags, int fd, long offset);
long sys_munmap(void *addr, size_t length);
long sys_mprotect(void *addr, size_t len, int prot);
long sys_exit(int error_code);
long sys_exit_group(int error_code);
long sys_fstat(int fd, void *statbuf);
long sys_readlink(const char *pathname, char *buf, size_t bufsize);
long sys_faccessat(int dfd, const char *filename, int mode);

#endif /* SYSCALL_H */
