.text

/* Entry point for Windows stage1 loader
 * Must be first code executed when packed executable starts
 * Simply jumps to entry_main (defined in pe/stage1_pe.c)
 *
 * For 32-bit Windows, symbols have underscore prefix
 * For 64-bit Windows, symbols do NOT have underscore prefix
 */

#ifdef __i386__
/* 32-bit Windows */
.global _entry
.global _entry_main
_entry:
    jmp _entry_main
#else
/* 64-bit Windows */
.global entry
.global entry_main
entry:
    jmp entry_main
#endif
