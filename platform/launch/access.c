/* SPDX-License-Identifier: MIT
 * GoldHEN SDK syscall adapter derived from source/Syscall.c and source/GoldHEN.c.
 * Copyright (c) 2022 GoldHEN. See goldhen/LICENSE and sdk provenance evidence.
 * Only the public VERSION and current-process JAILBREAK commands are used.
 */
#include "access.h"
#include "goldhen/GoldHEN.h"
#include <errno.h>
#include <stddef.h>
#include <orbis/libkernel.h>

_Static_assert(sizeof(struct jailbreak_backup)==72,"GoldHEN x86-64 backup ABI");
_Static_assert(offsetof(struct jailbreak_backup,fd_rdir)==64,"GoldHEN backup layout");
static struct jailbreak_backup backup;
int ot_gh_syscall(int number,...);
#ifndef OT_ACCESS_HOST
/* Matches GoldHEN's indirect syscall-0 calling convention and CF/errno handling.
   This is its existing SDK service, not a new exploit or firmware patch. */
__asm__(
    ".text\n"
    ".globl ot_gh_syscall\n"
    "ot_gh_syscall:\n"
    "movq $0, %rax\n"
    "movq %rcx, %r10\n"
    "syscall\n"
    "jb .Lot_gh_error\n"
    "retq\n"
    ".Lot_gh_error:\n"
    "pushq %rax\n"
    "callq __error\n"
    "popq %rcx\n"
    "movl %ecx, (%rax)\n"
    "movq $-1, %rax\n"
    "movq $-1, %rdx\n"
    "retq\n"
);
#endif
OtAccessResult ot_request_usb_access(void) {
    OtAccessResult r={0};
    r.result=-1;
    r.before=sceKernelOpen("/mnt",0x20000,0);
    if(r.before>=0) {sceKernelClose(r.before);r.after=r.before;return r;}
    errno=0;
    r.version=ot_gh_syscall(500,(uint64_t)GOLDHEN_SDK_CMD_VERSION,NULL);
    r.version_errno=errno;
    /* Reject unavailable/negative/unknown-format versions. A successful query
       alone is not proof the command or subsequent filesystem access succeeds. */
    if(r.version>=GOLDHEN_SDK_VERSION&&r.version<=0xffff) {
        r.requested=1;errno=0;
        r.result=ot_gh_syscall(500,(uint64_t)GOLDHEN_SDK_CMD_JAILBREAK,&backup);
        r.result_errno=errno;
    }
    r.after=sceKernelOpen("/mnt",0x20000,0);
    if(r.after>=0) sceKernelClose(r.after);
    return r;
}
