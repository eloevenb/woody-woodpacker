/* launch.S - Pure assembly launcher for in-memory execution
 * 
 * This avoids the complexity of GCC inline assembly constraints.
 */

.text
.global loader_launch_asm
.type loader_launch_asm, @function

/*
 * loader_launch_asm(void *stack_top, void *entry_point)
 *
 * Arguments:
 *   %rdi - stack_top (new stack pointer)
 *   %rsi - entry_point (where to jump)
 *
 * Does not return.
 */
loader_launch_asm:
    /* Move entry point to r13 (preserved through clearing) */
    movq %rsi, %r13

    /* Set stack pointer - stack already contains argc, argv, envp, auxv */
    movq %rdi, %rsp

    /* Clear all registers (like kernel does) */
    xorl %eax, %eax
    xorl %ecx, %ecx
    xorl %edx, %edx
    xorl %esi, %esi
    xorl %edi, %edi
    xorl %ebx, %ebx
    xorl %ebp, %ebp
    xorq %r8, %r8
    xorq %r9, %r9
    xorq %r10, %r10
    xorq %r11, %r11
    xorq %r12, %r12
    /* r13 holds entry point - DO NOT CLEAR */
    xorq %r14, %r14
    xorq %r15, %r15

    /* Jump to entry point */
    jmp *%r13

.size loader_launch_asm, . - loader_launch_asm
