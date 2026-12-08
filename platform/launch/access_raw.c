/* SPDX-License-Identifier: MIT
 * Public command/backup ABI from GoldHEN Plugin SDK, Copyright (c) 2022 GoldHEN.
 * See goldhen/LICENSE. Raw syscall results are retained instead of POSIX errno conversion.
 */
#include "access_raw.h"
#include "goldhen/GoldHEN.h"
#include <stddef.h>
#include <orbis/libkernel.h>
_Static_assert(sizeof(struct jailbreak_backup)==72,"GoldHEN backup ABI");
_Static_assert(offsetof(struct jailbreak_backup,fd_rdir)==64,"GoldHEN backup layout");
_Static_assert(offsetof(OtGhReply,carry)==8,"raw assembly output layout");
static struct jailbreak_backup backup;
OtRawAccessResult ot_request_usb_access_raw(void) {
    OtRawAccessResult r={0};r.version=-1;r.result=-1;
    r.before=sceKernelOpen("/mnt",0x20000,0);
    if(r.before>=0) {sceKernelClose(r.before);r.after=r.before;return r;}
    ot_gh_raw(GOLDHEN_SDK_CMD_VERSION,NULL,&r.version_reply);
    r.version_errno=r.version_reply.carry?(int)r.version_reply.value:0;
    /* Narrow compatibility for the user's observed -1/errno=0x100 response.
       Accept only the exact SDK constant, retaining CF as evidence. No general
       errno suppression, future-version guessing, or request-success inference. */
    if(r.version_reply.value==GOLDHEN_SDK_VERSION) {
        r.version=GOLDHEN_SDK_VERSION;r.version_compat=r.version_reply.carry!=0;
        r.requested=1;
        ot_gh_raw(GOLDHEN_SDK_CMD_JAILBREAK,&backup,&r.request_reply);
        r.result=r.request_reply.carry?-1:(int)r.request_reply.value;
        r.result_errno=r.request_reply.carry?(int)r.request_reply.value:0;
    }
    r.after=sceKernelOpen("/mnt",0x20000,0);
    if(r.after>=0) sceKernelClose(r.after);
    return r;
}
