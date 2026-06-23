#include "../include/syscall.h"

long syscall0(long n) {
    long ret;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n) : "rcx", "r11", "memory");
    return (ret);
}

long syscall1(long n, long a1) {
    long ret;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1) : "rcx", "r11", "memory");
    return (ret);
}

long syscall2(long n, long a1, long a2) {
    long ret;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2) : "rcx", "r11", "memory");
    return (ret);
}

long syscall3(long n, long a1, long a2, long a3) {
    long ret;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3) : "rcx", "r11", "memory");
    return (ret);
}

long syscall4(long n, long a1, long a2, long a3, long a4) {
    long ret;
    register long r10 __asm__("r10") = a4;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10) : "rcx", "r11", "memory");
    return (ret);
}

long syscall5(long n, long a1, long a2, long a3, long a4, long a5) {
    long ret;
    register long r10 __asm__("r10") = a4;
    register long r8 __asm__("r8") = a5;
    __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10), "r"(r8) : "rcx", "r11", "memory");
    return (ret);
}

long syscall6(long n, long a1, long a2, long a3, long a4, long a5, long a6) {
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

long sys_dup(int fd) {
    return (syscall1(SYS_dup, fd));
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

long sys_arch_prctl(int code, unsigned long addr) {
    return (syscall2(SYS_arch_prctl, code, addr));
}

long sys_brk(unsigned long addr) {
    return (syscall1(SYS_brk, addr));
}

long sys_execve(const char *filename, char *const argv[], char *const envp[]) {
    return (syscall3(SYS_execve, (long)filename, (long)argv, (long)envp));
}
