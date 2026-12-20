/* Bionic sigsetjmp entry. Preserve the caller's LR and mask argument across
 * the buffer lookup, then tail-call glibc so it records the guest's frame. */
.text
.p2align 2
.global gd_sigsetjmp
.type gd_sigsetjmp,%function
gd_sigsetjmp:
 .cfi_startproc
 stp x1,x30,[sp,#-16]!
 .cfi_def_cfa_offset 16
 .cfi_offset x30,-8
 bl gd_host_jump_buffer
 ldp x1,x30,[sp],#16
 .cfi_def_cfa_offset 0
 .cfi_restore x30
 b __sigsetjmp
 .cfi_endproc
.size gd_sigsetjmp,.-gd_sigsetjmp
.section .note.GNU-stack,"",%progbits
