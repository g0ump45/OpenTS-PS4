/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "../platform/launch/access_raw.h"
static int mode,visible,calls;
int sceKernelOpen(const char *p,int flags,unsigned permissions) {(void)p;(void)permissions;assert(flags==0x20000);return visible?15:(int)0x80020002;}
int sceKernelClose(int fd) {assert(fd==15);return 0;}
void ot_gh_raw(uint64_t command,void *data,OtGhReply *reply) {
    calls++;
    if(command==0) {
        assert(!data);
        reply->carry=mode!=0;
        reply->value=mode==2?78:mode==3?13:mode==4?0:mode==5?0x10000:mode==6?0x100000100ULL:0x100;
    } else {
        assert(command==2&&data);
        reply->value=mode==7?13:0;reply->carry=mode==7||mode==8;
        if(mode!=7&&mode!=9) visible=1;
    }
}
int main(void) {
    for(mode=0;mode<11;mode++) {
        visible=mode==10;calls=0;
        OtRawAccessResult r=ot_request_usb_access_raw();
        if(mode==10) assert(calls==0&&!r.requested&&r.after>=0);
        else if(mode>=2&&mode<=6) assert(calls==1&&!r.requested&&r.after<0);
        else {
            assert(calls==2&&r.requested&&r.version==0x100);
            assert(r.version_compat==(mode!=0));
            if(mode==7) assert(r.result==-1&&r.result_errno==13&&r.after<0);
            else if(mode==9) assert(r.result==0&&r.after<0);
            else assert(r.after>=0);
            if(mode==8) assert(r.request_reply.carry==1&&r.result==-1&&r.after>=0);
        }
        printf("PASS raw access case %d: exact-version compatibility, genuine errors, raw request and observed access\n",mode);
    }
    return 0;
}
