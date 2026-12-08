/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Diagnostic entry wrapper only. Uses libkernel directly before musl/stdio.
   The SDK crt1 object is copied, with _start renamed to ot_sdk_start; its
   process parameters and startup routine otherwise remain byte-identical. */
#include <orbis/libkernel.h>
#include <stddef.h>
#include <stdint.h>

static OrbisNotificationRequest notice;
static int descriptor=-1;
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
            if(count<=0 || (uint64_t)count>remaining) break;
            p+=count;remaining-=(size_t)count;
        }
        sceKernelFsync(descriptor);
    }
}
static void open_log(void) {
    /* FreeBSD/Orbis flags, independent of host fcntl values. Append/create. */
    const int flags=1|0x8|0x200;
    sceKernelMkdir("/mnt/usb0/opents-ps4",0777);
    sceKernelMkdir("/mnt/usb0/opents-ps4/logs",0777);
    descriptor=sceKernelOpen("/mnt/usb0/opents-ps4/logs/launch-probe.log",flags,0666);
    if(descriptor<0) {
        sceKernelMkdir("/mnt/usb1/opents-ps4",0777);
        sceKernelMkdir("/mnt/usb1/opents-ps4/logs",0777);
        descriptor=sceKernelOpen("/mnt/usb1/opents-ps4/logs/launch-probe.log",flags,0666);
    }
    if(descriptor<0) {
        sceKernelMkdir("/data/opents-ps4",0777);
        sceKernelMkdir("/data/opents-ps4/user",0777);
        descriptor=sceKernelOpen("/data/opents-ps4/user/launch-probe.log",flags,0666);
    }
}
void ot_sdk_start(void *args) __attribute__((noreturn));
void ot_launch_entry(void *args) __attribute__((noreturn));
void ot_launch_entry(void *args) {
    notify("OpenTS Launch Probe: executable entry reached");
    open_log();write_stage("\nLAUNCH_042 ENTRY_BEFORE_CRT\n");
    ot_sdk_start(args);
}
int main(void) {
    write_stage("LAUNCH_042 CRT_MAIN_REACHED\n");
    notify(descriptor>=0 ? "OpenTS Launch Probe: main reached, log opened. Close using PS menu."
                         : "OpenTS Launch Probe: main reached, log unavailable. Close using PS menu.");
    /* Returning through this SDK's _exit is deliberately excluded from probe. */
    for(;;) sceKernelSleep(1);
}
