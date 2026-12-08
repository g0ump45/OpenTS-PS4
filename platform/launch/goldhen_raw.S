/* SPDX-License-Identifier: MIT
 * GoldHEN SDK indirect syscall convention; see goldhen/LICENSE and provenance.
 * Capture the raw RAX and CF before conversion or flag-changing instructions.
 */
.text
.globl ot_gh_raw
.type ot_gh_raw,@function
ot_gh_raw:
    pushq %rbx
    movq %rdx,%rbx
    movq %rsi,%rdx
    movq %rdi,%rsi
    movq $500,%rdi
    xorq %rax,%rax
#ifdef OT_GH_RAW_HOST_ASM_TEST
    call ot_fake_syscall
#else
    syscall
#endif
    movq %rax,(%rbx)
    setc 8(%rbx)
    popq %rbx
    retq
.size ot_gh_raw,.-ot_gh_raw
.section .note.GNU-stack,"",@progbits
