/* _start entry point that captures initial stack state */
.text
.global _start

.type _start, @function

_start:
    /* Save stack pointer - it points to argc */
    /* Pass it as first argument (rdi) to pre_main */
    movq %rsp, %rdi
    
    /* Call our main */
    call pre_main
    
    /* Exit with return value in %rax */
    movq %rax, %rdi           /* exit code */
    movq $60, %rax            /* sys_exit */
    syscall
