/* SPDX-License-Identifier: GPL-3.0-or-later */
#define _GNU_SOURCE
#include <assert.h>
#include <fcntl.h>
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#define main probe_main
#include "../platform/launch/raw_probe.c"
#undef main
OtRawAccessResult ot_request_usb_access_raw(void) {OtRawAccessResult r={0};r.before=(int)0x80020002;r.after=15;r.version=0x100;r.requested=1;return r;}
static jmp_buf finished;
static int scenario,screen_calls,write_attempts;
static char folder[512],file[512];
int sceKernelSendNotificationRequest(int a,OrbisNotificationRequest *r,size_t s,int b) {(void)a;(void)r;(void)s;(void)b;return 0;}
int sceKernelMkdir(const char *p,unsigned mode) {
    (void)mode;assert(!strncmp(p,"/data/",6));return 0;
}
int sceKernelOpen(const char *p,int flags,unsigned mode) {
    if(flags==0) return open(file,O_RDONLY);
    if(flags==0x20000) {
        if(!strcmp(p,"/")||!strcmp(p,"/mnt")||!strcmp(p,"/data")) return open(folder,O_RDONLY|O_DIRECTORY);
        int i=0;while(i<16&&strcmp(p,roots[i])) i++;assert(i<16);
        int visible=(scenario==0&&i==0)||(scenario==1&&i==7)||(scenario==2&&i==8)||
            (scenario==3&&i==15)||(scenario==5&&i==0)||(scenario==6&&(i==0||i==6))||scenario==7;
        return visible?open(folder,O_RDONLY|O_DIRECTORY):(int)0x80020002;
    }
    int i=0;while(i<17&&strcmp(p,paths[i])) i++;assert(i<17);write_attempts++;
    if((scenario==5||scenario==6)&&i==0) return (int)0x8002000d;
    if(scenario==8) return (int)0x8002000d;
    return open(file,O_WRONLY|O_CREAT|O_APPEND,mode);
}
size_t sceKernelWrite(int fd,const void *p,size_t n) {return (size_t)write(fd,p,n>3?3:n);}
int sceKernelFsync(int fd) {return fsync(fd);}
int64_t sceKernelLseek(int fd,int64_t off,int origin) {return lseek(fd,off,origin);}
size_t sceKernelRead(int fd,void *p,size_t n) {return (size_t)read(fd,p,n);}
int sceKernelClose(int fd) {return close(fd);}
int sceKernelSleep(unsigned s) {(void)s;longjmp(finished,1);}
void ot_sdk_start(void *args) {(void)args;probe_main();abort();}
int ot_raw_present(const OtRawResults *r) {
    assert(r->selected==selected);assert(r->write_ok==(write_ok&&selected>=0));
    assert(r->readback==readback_result);
    for(int i=0;i<16;i++) {
        assert(r->directory_codes[i]==directory_codes[i]);
        if(directory_codes[i]<0) assert(attempted[i]==0);
    }
    screen_calls++;return 0;
}
int main(void) {
    char temp[]="/tmp/opents-mount-test-XXXXXX";assert(mkdtemp(temp));snprintf(folder,sizeof(folder),"%s",temp);
    const int expected[]={0,7,8,15,16,16,6,0,-1};
    for(scenario=0;scenario<9;scenario++) {
        snprintf(file,sizeof(file),"%s/%d.log",temp,scenario);
        descriptor=-1;selected=-1;write_ok=1;readback_result=-1;write_attempts=0;
        memset(attempted,0,sizeof(attempted));
        if(!setjmp(finished)) ot_launch_entry(NULL);
        assert(selected==expected[scenario]);assert(screen_calls==scenario+1);
        assert((readback_result==0)==(selected>=0));
        if(scenario==7) assert(write_attempts==1);
        if(descriptor>=0) close(descriptor);unlink(file);
        printf("PASS mount case %d: selection %d, directory gating, read-back and persistent screen state\n",scenario,selected);
    }
    rmdir(temp);return 0;
}
