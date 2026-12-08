/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Diagnostic entry wrapper only. Uses libkernel directly before musl/stdio.
   The SDK crt1 object is copied, with _start renamed to ot_sdk_start; its
   process parameters and startup routine otherwise remain byte-identical. */
#include <orbis/libkernel.h>
#include <stddef.h>
#include <stdint.h>
#include "path_screen.h"

static OrbisNotificationRequest notice;
static int descriptor=-1;
static const char *paths[]={
    "/mnt/usb0/opents-ps4/logs/launch-probe.log",
    "/mnt/usb0/OpenTS-PS4-USB-TEST.log",
    "/mnt/usb1/opents-ps4/logs/launch-probe.log",
    "/mnt/usb1/OpenTS-PS4-USB-TEST.log",
    "/data/opents-ps4/user/launch-probe.log"
};
static int selected=-1,open_results[5],attempted[5];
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
    sceKernelMkdir("/mnt/usb0/opents-ps4",0777);
    sceKernelMkdir("/mnt/usb0/opents-ps4/logs",0777);
    sceKernelMkdir("/mnt/usb1/opents-ps4",0777);
    sceKernelMkdir("/mnt/usb1/opents-ps4/logs",0777);
    sceKernelMkdir("/data/opents-ps4",0777);
    sceKernelMkdir("/data/opents-ps4/user",0777);
    for(int i=0;i<5;i++) {
        attempted[i]=1;open_results[i]=sceKernelOpen(paths[i],flags,0666);
        if(open_results[i]>=0) {descriptor=open_results[i];selected=i;break;}
    }
}
void ot_sdk_start(void *args) __attribute__((noreturn));
void ot_launch_entry(void *args) __attribute__((noreturn));
void ot_launch_entry(void *args) {
    notify("OpenTS Launch Probe: executable entry reached");
    open_log();write_stage("\nLAUNCH_044 ENTRY_BEFORE_CRT\n");
    ot_sdk_start(args);
}
int main(void) {
    write_stage("LAUNCH_044 CRT_MAIN_REACHED\n");
    const char marker[]="LAUNCH_044 READBACK_PROBE\n";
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
    char *out=append(message,"OpenTS 0.4.4 main reached. Destination: ");
    const char *labels[]={"USB0 FOLDER: ","USB0 ROOT: ","USB1 FOLDER: ","USB1 ROOT: ","INTERNAL: "};
    out=append(out,selected>=0?labels[selected]:"NONE");
    if(selected>=0) out=append(out,paths[selected]);
    out=append(out,write_ok&&selected>=0?". Write OK":". WRITE FAILED");
    out=append(out,readback_result==0?". Read-back VERIFIED":". Read-back FAILED");
    notify(message);write_stage(message);write_stage("\n");
    out=append(message,"OpenTS USB attempts: ");
    const char *names[]={"USB0 folder=","USB0 root=","USB1 folder=","USB1 root=","internal="};
    for(int i=0;i<5;i++) {
        out=append(out,names[i]);
        out=attempted[i]?hex(out,(uint32_t)open_results[i]):append(out,"not tried");
        out=append(out," ");
    }
    out=append(out,"fsync=");
    if(descriptor>=0) hex(out,(uint32_t)sync_result);else append(out,"not tried");
    notify(message);write_stage(message);write_stage("\n");
    OtPathResults results={0};
    results.selected=selected;results.destination=selected>=0?paths[selected]:"NO WRITABLE DESTINATION";
    results.write_ok=write_ok&&selected>=0;results.readback=readback_result;results.sync_result=sync_result;
    for(int i=0;i<5;i++) {results.attempted[i]=attempted[i];results.codes[i]=open_results[i];}
    int screen_result=ot_path_present(&results);
    if(screen_result<0) {
        char *p=append(message,"OpenTS persistent screen failed: ");hex(p,(uint32_t)screen_result);
        notify(message);write_stage(message);write_stage("\n");
    }
    /* Returning through this SDK's _exit is deliberately excluded from probe. */
    for(;;) sceKernelSleep(1);
}
