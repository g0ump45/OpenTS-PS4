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
#include "../platform/launch/screen_probe.c"
#undef main
static int screen_calls;
int ot_path_present(const OtPathResults *r) {
 assert(r->selected==selected);assert(r->write_ok==(write_ok&&selected>=0));
 assert(r->readback==readback_result);
 for(int i=0;i<5;i++) {assert(r->attempted[i]==attempted[i]);assert(r->codes[i]==open_results[i]);}
 screen_calls++;return 0;
}
static jmp_buf finished;
static int scenario;
static char last[512],destination_notice[512],file[512];
int sceKernelSendNotificationRequest(int a,OrbisNotificationRequest *request,size_t size,int b) {
    (void)a;(void)b;(void)size;
    snprintf(last,sizeof(last),"%s",request->message);
    if(strstr(last,"Destination:")) snprintf(destination_notice,sizeof(destination_notice),"%s",last);
    return 0;
}
int sceKernelMkdir(const char *p,unsigned mode) {(void)p;(void)mode;return 0;}
int sceKernelOpen(const char *p,int flags,unsigned mode) {
    if(flags==0) return open(file,O_RDONLY);
    int index=0;while(index<5&&strcmp(p,paths[index])) index++;
    if(index!=scenario && !(scenario==5&&index==0)) return (int)0x8002000d;
    return open(file,O_WRONLY|O_CREAT|O_APPEND,mode);
}
size_t sceKernelWrite(int fd,const void *p,size_t size) {
    if(scenario==5) return (size_t)-1;
    /* Exercise partial writes as well as full marker read-back. */
    return (size_t)write(fd,p,size>3?3:size);
}
int sceKernelFsync(int fd) {return fsync(fd);}
int64_t sceKernelLseek(int fd,int64_t where,int mode) {return lseek(fd,where,mode);}
size_t sceKernelRead(int fd,void *p,size_t size) {return (size_t)read(fd,p,size);}
int sceKernelClose(int fd) {return close(fd);}
int sceKernelSleep(unsigned seconds) {(void)seconds;longjmp(finished,1);}
void ot_sdk_start(void *args) {(void)args;probe_main();abort();}
int main(void) {
    char folder[]="/tmp/opents-path-test-XXXXXX";
    assert(mkdtemp(folder));
    for(scenario=0;scenario<7;scenario++) {
        snprintf(file,sizeof(file),"%s/%d.log",folder,scenario);
        descriptor=-1;selected=-1;write_ok=1;sync_result=0;readback_result=-1;
        memset(attempted,0,sizeof(attempted));
        if(!setjmp(finished)) ot_launch_entry(NULL);
        assert(selected==(scenario==6?-1:(scenario==5?0:scenario)));
        if(selected>=0) assert(strstr(destination_notice,paths[selected]));
        else assert(strstr(destination_notice,"Destination: NONE"));
        if(scenario>=5) {
            assert(strstr(destination_notice,"WRITE FAILED"));
            assert(strstr(destination_notice,"Read-back FAILED"));
        } else {
            assert(strstr(destination_notice,"Write OK"));
            assert(strstr(destination_notice,"Read-back VERIFIED"));
        }
        if(scenario==4) assert(strstr(last,"USB0 folder=0x8002000D"));
        assert(screen_calls==scenario+1);
        if(descriptor>=0) close(descriptor);unlink(file);
        printf("PASS path scenario %d: exact destination, errors and write/read-back status\n",scenario);
    }
    rmdir(folder);return 0;
}
