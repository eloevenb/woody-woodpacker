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

/* File descriptor constants */
#define STDIN_FILENO    0
#define STDOUT_FILENO   1
#define STDERR_FILENO   2

/* Open flags */
#define O_RDONLY        00000000
#define O_WRONLY        00000001
#define O_RDWR          00000002
#define O_CREAT         00000100
#define O_TRUNC         00001000
#define O_APPEND        00002000

/* Mode flags */
#define S_IRWXU         00700
#define S_IRUSR         00400
#define S_IWUSR         00200
#define S_IXUSR         00100

/* mmap protections */
#define PROT_NONE       0x0
#define PROT_READ       0x1
#define PROT_WRITE      0x2
#define PROT_EXEC       0x4

/* mmap flags */
#define MAP_SHARED      0x01
#define MAP_PRIVATE     0x02
#define MAP_FIXED       0x10
#define MAP_ANONYMOUS   0x20
#define MAP_FAILED      ((void *)-1)

/* arch_prctl codes */
#define ARCH_SET_FS     0x1002

/* Make a syscall with 0-6 arguments */
static inline long syscall0(long n) {
    long ret;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n) : "rcx", "r11", "memory");
    return (ret);
}

static inline long syscall1(long n, long a1) {
    long ret;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1) : "rcx", "r11", "memory");
    return (ret);
}

static inline long syscall2(long n, long a1, long a2) {
    long ret;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2) : "rcx", "r11", "memory");
    return (ret);
}

static inline long syscall3(long n, long a1, long a2, long a3) {
    long ret;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3) : "rcx", "r11", "memory");
    return (ret);
}

static inline long syscall4(long n, long a1, long a2, long a3, long a4) {
    long ret;
    register long r10 __asm__("r10") = a4;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10) : "rcx", "r11", "memory");
    return (ret);
}

static inline long syscall5(long n, long a1, long a2, long a3, long a4, long a5) {
    long ret;
    register long r10 __asm__("r10") = a4;
    register long r8 __asm__("r8") = a5;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10), "r"(r8) : "rcx", "r11", "memory");
    return (ret);
}

static inline long syscall6(long n, long a1, long a2, long a3, long a4, long a5, long a6) {
    long ret;
    register long r10 __asm__("r10") = a4;
    register long r8 __asm__("r8") = a5;
    register long r9 __asm__("r9") = a6;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10), "r"(r8), "r"(r9) : "rcx", "r11", "memory");
    return (ret);
}

/* Syscall wrappers */
static inline long sys_read(int fd, void *buf, size_t count) {
    return (syscall3(SYS_read, fd, (long)buf, count));
}

static inline long sys_write(int fd, const void *buf, size_t count) {
    return (syscall3(SYS_write, fd, (long)buf, count));
}

static inline long sys_open(const char *pathname, int flags, int mode) {
    return (syscall3(SYS_open, (long)pathname, flags, mode));
}

static inline long sys_close(int fd) {
    return (syscall1(SYS_close, fd));
}

static inline long sys_dup(int fd) {
    return (syscall1(SYS_dup, fd));
}

static inline void *sys_mmap(void *addr, size_t length, int prot, int flags, int fd, long offset) {
    return (void *)syscall6(SYS_mmap, (long)addr, length, prot, flags, fd, offset);
}

static inline long sys_munmap(void *addr, size_t length) {
    return (syscall2(SYS_munmap, (long)addr, length));
}

static inline long sys_mprotect(void *addr, size_t len, int prot) {
    return (syscall3(SYS_mprotect, (long)addr, len, prot));
}

static inline long sys_exit(int error_code) {
    return (syscall1(SYS_exit, error_code));
}

static inline long sys_exit_group(int error_code) {
    return (syscall1(SYS_exit_group, error_code));
}

static inline long sys_fstat(int fd, void *statbuf) {
    return (syscall2(SYS_fstat, fd, (long)statbuf));
}

static inline long sys_arch_prctl(int code, unsigned long addr) {
    return (syscall2(SYS_arch_prctl, code, addr));
}

static inline long sys_brk(unsigned long addr) {
    return (syscall1(SYS_brk, addr));
}

static inline long sys_execve(const char *filename, char *const argv[], char *const envp[]) {
    return (syscall3(SYS_execve, (long)filename, (long)argv, (long)envp));
}

#endif /* SYSCALL_H */
