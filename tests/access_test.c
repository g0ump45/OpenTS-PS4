/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <assert.h>
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include "../platform/launch/access.h"
static int mode,visible,calls,requests;
int sceKernelOpen(const char *p,int flags,unsigned permissions) {
    (void)p;(void)permissions;assert(flags==0x20000);
    return visible?15:(int)0x80020002;
}
int sceKernelClose(int fd) {assert(fd==15);return 0;}
int ot_gh_syscall(int number,...) {
    assert(number==500);calls++;
    va_list args;va_start(args,number);uint64_t cmd=va_arg(args,uint64_t);void *data=va_arg(args,void*);va_end(args);
    if(cmd==0) {
        assert(!data);
        if(mode==1) {errno=ENOSYS;return -1;}
        if(mode==2) return 0;
        if(mode==3) return 0x10000;
        return 0x100;
    }
    assert(cmd==2&&data);requests++;
    if(mode==4) {errno=EACCES;return -1;}
    if(mode!=5) visible=1;
    return 0;
}
int main(void) {
    for(mode=0;mode<7;mode++) {
        visible=mode==6;calls=0;requests=0;
        OtAccessResult r=ot_request_usb_access();
        if(mode==6) assert(calls==0&&!r.requested&&r.after>=0);
        else if(mode>=1&&mode<=3) assert(calls==1&&!r.requested&&requests==0&&r.after<0);
        else {
            assert(calls==2&&requests==1&&r.requested);
            if(mode==4) assert(r.result==-1&&r.result_errno==EACCES&&r.after<0);
            if(mode==5) assert(r.result==0&&r.after<0);
            if(mode==0) assert(r.result==0&&r.after>=0);
        }
        printf("PASS access case %d: version gating, exact command set and observed MNT result\n",mode);
    }
    return 0;
}
