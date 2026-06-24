#include <stddef.h>

#include "syscall.h"

static long syscall1(long n, long a1) {
    long ret;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1) : "rcx", "r11", "memory");
    return (ret);
}

static long syscall2(long n, long a1, long a2) {
    long ret;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2) : "rcx", "r11", "memory");
    return (ret);
}

static long syscall3(long n, long a1, long a2, long a3) {
    long ret;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3) : "rcx", "r11", "memory");
    return (ret);
}

static long syscall6(long n, long a1, long a2, long a3, long a4, long a5, long a6) {
    long ret;
    register long r10 __asm__("r10") = a4;
    register long r8 __asm__("r8") = a5;
    register long r9 __asm__("r9") = a6;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10), "r"(r8), "r"(r9) : "rcx", "r11", "memory");
    return (ret);
}

long sys_read(int fd, void *buf, size_t count) {
    return (syscall3(SYS_read, fd, (long)buf, count));
}

long sys_write(int fd, const void *buf, size_t count) {
    return (syscall3(SYS_write, fd, (long)buf, count));
}

long sys_open(const char *pathname, int flags, int mode) {
    return (syscall3(SYS_open, (long)pathname, flags, mode));
}

long sys_close(int fd) {
    return (syscall1(SYS_close, fd));
}

void *sys_mmap(void *addr, size_t length, int prot, int flags, int fd, long offset) {
    return (void *)syscall6(SYS_mmap, (long)addr, length, prot, flags, fd, offset);
}

long sys_munmap(void *addr, size_t length) {
    return (syscall2(SYS_munmap, (long)addr, length));
}

long sys_mprotect(void *addr, size_t len, int prot) {
    return (syscall3(SYS_mprotect, (long)addr, len, prot));
}

long sys_exit(int error_code) {
    return (syscall1(SYS_exit, error_code));
}

long sys_exit_group(int error_code) {
    return (syscall1(SYS_exit_group, error_code));
}

long sys_fstat(int fd, void *statbuf) {
    return (syscall2(SYS_fstat, fd, (long)statbuf));
}

long sys_readlink(const char *pathname, char *buf, size_t bufsize) {
    return (syscall3(SYS_readlink, (long)pathname, (long)buf, bufsize));
}

long sys_faccessat(int dfd, const char *filename, int mode) {
    return (syscall3(SYS_faccessat, dfd, (long)filename, mode));
}