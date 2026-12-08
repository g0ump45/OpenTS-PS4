/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Diagnostic entry wrapper only. Uses libkernel directly before musl/stdio.
   The SDK crt1 object is copied, with _start renamed to ot_sdk_start; its
   process parameters and startup routine otherwise remain byte-identical. */
#include <orbis/libkernel.h>
#include <stddef.h>
#include <stdint.h>
#include "raw_screen.h"

static OrbisNotificationRequest notice;
static int descriptor=-1;
static const char *roots[]={"/mnt/usb0","/mnt/usb1","/mnt/usb2","/mnt/usb3","/mnt/usb4","/mnt/usb5","/mnt/usb6","/mnt/usb7","/usb0","/usb1","/usb2","/usb3","/usb4","/usb5","/usb6","/usb7"};
static const char *paths[]={"/mnt/usb0/OpenTS-PS4-USB-TEST.log","/mnt/usb1/OpenTS-PS4-USB-TEST.log","/mnt/usb2/OpenTS-PS4-USB-TEST.log","/mnt/usb3/OpenTS-PS4-USB-TEST.log","/mnt/usb4/OpenTS-PS4-USB-TEST.log","/mnt/usb5/OpenTS-PS4-USB-TEST.log","/mnt/usb6/OpenTS-PS4-USB-TEST.log","/mnt/usb7/OpenTS-PS4-USB-TEST.log","/usb0/OpenTS-PS4-USB-TEST.log","/usb1/OpenTS-PS4-USB-TEST.log","/usb2/OpenTS-PS4-USB-TEST.log","/usb3/OpenTS-PS4-USB-TEST.log","/usb4/OpenTS-PS4-USB-TEST.log","/usb5/OpenTS-PS4-USB-TEST.log","/usb6/OpenTS-PS4-USB-TEST.log","/usb7/OpenTS-PS4-USB-TEST.log","/data/opents-ps4/user/launch-probe.log"};
static int selected=-1,open_results[17],attempted[17],directory_codes[16],base_codes[3];
static int write_ok=1,sync_result,readback_result=-1;
static char message[512];
static char *append(char *out,const char *text) {while(*text) *out++=*text++;*out=0;return out;}
static char *hex(char *out,uint32_t value) {
    const char digits[]="0123456789ABCDEF";
    out=append(out,"0x");
    for(int shift=28;shift>=0;shift-=4) *out++=digits[(value>>shift)&15];
    *out=0;return out;
}
static size_t length(const char *s) { size_t n=0;while(s[n]) n++;return n; }
static void copy(char *out,const char *in) {while((*out++=*in++)) {} }
static void notify(const char *text) {
    notice.type=NotificationRequest;notice.targetId=-1;
    notice.useIconImageUri=0;copy(notice.message,text);
    sceKernelSendNotificationRequest(0,&notice,sizeof(notice),0);
}
static void write_stage(const char *text) {
    if(descriptor>=0) {
        size_t remaining=length(text);const char *p=text;
        while(remaining) {
            int64_t count=(int64_t)sceKernelWrite(descriptor,p,remaining);
            if(count<=0 || (uint64_t)count>remaining) {write_ok=0;break;}
            p+=count;remaining-=(size_t)count;
        }
        sync_result=sceKernelFsync(descriptor);
    }
}
static void open_log(void) {
    /* FreeBSD/Orbis flags, independent of host fcntl values. Append/create. */
    const int flags=1|0x8|0x200;
    const char *base[]={"/","/mnt","/data"};
    for(int i=0;i<3;i++) {
        base_codes[i]=sceKernelOpen(base[i],0x20000,0);
        if(base_codes[i]>=0) sceKernelClose(base_codes[i]);
    }
    for(int i=0;i<16;i++) {
        directory_codes[i]=sceKernelOpen(roots[i],0x20000,0);
        if(directory_codes[i]>=0) {
            sceKernelClose(directory_codes[i]);
            if(selected<0) {
                attempted[i]=1;open_results[i]=sceKernelOpen(paths[i],flags,0666);
                if(open_results[i]>=0) {descriptor=open_results[i];selected=i;}
            }
        }
    }
    if(selected<0) {
        sceKernelMkdir("/data/opents-ps4",0777);
        sceKernelMkdir("/data/opents-ps4/user",0777);
        attempted[16]=1;open_results[16]=sceKernelOpen(paths[16],flags,0666);
        if(open_results[16]>=0) {descriptor=open_results[16];selected=16;}
    }
}
void ot_sdk_start(void *args) __attribute__((noreturn));
void ot_launch_entry(void *args) __attribute__((noreturn));
void ot_launch_entry(void *args) {
    notify("OpenTS Launch Probe: executable entry reached");
    ot_sdk_start(args);
}
int main(void) {
    OtRawAccessResult access=ot_request_usb_access_raw();
    open_log();
    write_stage("RAW_047 CRT_MAIN_REACHED\n");
    const char marker[]="RAW_047 READBACK_PROBE\n";
    if(selected>=0) {
        write_stage(marker);
        int input=sceKernelOpen(paths[selected],0,0);
        readback_result=input;
        if(input>=0) {
            char buffer[64];size_t size=length(marker);
            int64_t position=(int64_t)sceKernelLseek(input,-(int64_t)size,2);
            if(position>=0) {
                int64_t count=(int64_t)sceKernelRead(input,buffer,size);
                readback_result=count==(int64_t)size?0:-1;
                if(readback_result==0) for(size_t i=0;i<size;i++) if(buffer[i]!=marker[i]) readback_result=-2;
            } else readback_result=(int)position;
            sceKernelClose(input);
        }
    }
    char *out=append(message,"OpenTS 0.4.7 main reached. Destination: ");
    out=append(out,selected==16?"INTERNAL: ":"USB: ");
    if(selected>=0) out=append(out,paths[selected]);else out=append(out,"NONE");
    out=append(out,write_ok&&selected>=0?". Write OK":". WRITE FAILED");
    out=append(out,readback_result==0?". Read-back VERIFIED":". Read-back FAILED");
    notify(message);write_stage(message);write_stage("\n");
    for(int i=0;i<16;i++) {
        out=append(message,roots[i]);out=append(out," directory=");hex(out,(uint32_t)directory_codes[i]);
        write_stage(message);write_stage(" write=");
        if(attempted[i]) {hex(message,(uint32_t)open_results[i]);write_stage(message);}else write_stage("NOT TRIED");
        write_stage("\n");
    }
    out=append(message,"GoldHEN SDK version=");out=hex(out,(uint32_t)access.version);
    out=append(out," request=");out=hex(out,(uint32_t)access.result);
    out=append(out," errno=");hex(out,(uint32_t)access.result_errno);
    write_stage(message);write_stage("\n");
    out=append(message,"VERSION RAW LOW=");out=hex(out,(uint32_t)access.version_reply.value);
    out=append(out," HIGH=");out=hex(out,(uint32_t)(access.version_reply.value>>32));
    out=append(out," CF=");hex(out,access.version_reply.carry);write_stage(message);write_stage("\n");
    out=append(message,"REQUEST RAW LOW=");out=hex(out,(uint32_t)access.request_reply.value);
    out=append(out," HIGH=");out=hex(out,(uint32_t)(access.request_reply.value>>32));
    out=append(out," CF=");hex(out,access.request_reply.carry);write_stage(message);write_stage("\n");
    OtRawResults results={0};results.access=access;
    results.selected=selected;results.destination=selected>=0?paths[selected]:"NO WRITABLE DESTINATION";
    results.write_ok=write_ok&&selected>=0;results.readback=readback_result;results.sync_result=sync_result;
    for(int i=0;i<17;i++) {results.attempted[i]=attempted[i];results.codes[i]=open_results[i];}
    for(int i=0;i<16;i++) {results.roots[i]=roots[i];results.directory_codes[i]=directory_codes[i];}
    for(int i=0;i<3;i++) results.base_codes[i]=base_codes[i];
    int screen_result=ot_raw_present(&results);
    if(screen_result<0) {
        char *p=append(message,"OpenTS persistent screen failed: ");hex(p,(uint32_t)screen_result);
        notify(message);write_stage(message);write_stage("\n");
    }
    /* Returning through this SDK's _exit is deliberately excluded from probe. */
    for(;;) sceKernelSleep(1);
}
