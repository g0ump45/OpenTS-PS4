/* SPDX-License-Identifier: GPL-3.0-or-later */
#define _POSIX_C_SOURCE 200809L
#include "logging.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/time.h>
#ifdef OPENTS_PS4_ACCESS_ENABLED
#include "../platform/launch/access_raw.h"
static OtRawAccessResult access_state;
static int access_checked;
#endif

static int log_fd = -1;
static char destination[1024];
static char history_internal[1024], history_folder[1024];
static int is_directory(const char *path) {
#if defined(OPENTS_PS4) && !defined(OPENTS_PS4_HOST_TEST)
    /* Avoid the SDK public stat-layout mismatch for directory checks. */
    int fd=open(path,O_RDONLY|O_DIRECTORY);
    if(fd<0) return 0;
    close(fd);return 1;
#else
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
#endif
}
/* stdout/stderr remain unbuffered. O_SYNC on every tiny printf turns engine
   initialization into thousands of USB media flushes. Sync stage boundaries. */
static int append_file(const char *path) {
    return open(path, O_WRONLY | O_CREAT | O_APPEND, 0666);
}
static unsigned long long started_us, last_stage_us;
static unsigned long long monotonic_us(void) {
#if defined(OPENTS_PS4) && !defined(OPENTS_PS4_HOST_TEST)
    extern unsigned long long sceKernelGetProcessTime(void);
    return sceKernelGetProcessTime();
#else
    struct timeval t; gettimeofday(&t, NULL);
    return (unsigned long long)t.tv_sec*1000000u+(unsigned)t.tv_usec;
#endif
}
static void raw_write(const char *text) {
    size_t left = strlen(text);
    const char *p = text;
    if (log_fd < 0) return;
    while (left) {
        ssize_t count = write(log_fd, p, left);
        if (count <= 0) break;
        p += count; left -= (size_t)count;
    }
    fsync(log_fd);
}
static void copy_previous(const char *source, const char *folder, const char *name) {
    char path[1024], checkpoint[1060], buffer[8192], text[64];
    int input = open(source, O_RDONLY | O_NOFOLLOW), output, stamp;
    long long saved = 0; off_t end; ssize_t count; int ok=1;
    if (input < 0) return;
    end=lseek(input,0,SEEK_END);
    if (end<0 || snprintf(path,sizeof(path),"%s/%s",folder,name)>=(int)sizeof(path)) {close(input);return;}
    snprintf(checkpoint,sizeof(checkpoint),"%s.offset",path);
    stamp=open(checkpoint,O_RDONLY | O_NOFOLLOW);
    if(stamp>=0){count=read(stamp,text,sizeof(text)-1);if(count>0){text[count]=0;sscanf(text,"%lld",&saved);}close(stamp);}
    /* These internal logs append. Do not recopy their entire history on every boot. */
    if(saved<0 || saved>end || access(path,F_OK)!=0) saved=0;
    if(saved==end || lseek(input,(off_t)saved,SEEK_SET)<0){close(input);return;}
    output=open(path,O_WRONLY|O_CREAT|O_APPEND|O_NOFOLLOW,0666);
    if(output<0){close(input);return;}
    const char marker[]="\n--- INTERNAL LOG COPY ---\n";
    if(write(output,marker,sizeof(marker)-1)!=(ssize_t)sizeof(marker)-1)ok=0;
    while(ok && (count=read(input,buffer,sizeof(buffer)))>0){
        ssize_t offset=0;
        while(offset<count){ssize_t n=write(output,buffer+offset,(size_t)(count-offset));if(n<=0){ok=0;break;}offset+=n;}
    }
    if(ok && count<0)ok=0;
    if(fsync(output)!=0)ok=0;
    if(close(output)!=0)ok=0;
    close(input);
    if(ok){stamp=open(checkpoint,O_WRONLY|O_CREAT|O_TRUNC|O_NOFOLLOW,0666);
        if(stamp>=0){int n=snprintf(text,sizeof(text),"%lld\n",(long long)end);write(stamp,text,(size_t)n);close(stamp);}}
}
static int try_usb(const char *root, const char *internal) {
    char folder[1024];
    if (!root || !*root || !is_directory(root)) return 0;
    if (snprintf(folder,sizeof(folder),"%s/opents-ps4",root) >= (int)sizeof(folder)) return 0;
    /* Directory-open success alone does not establish removable media. Require
       a user-prepared folder or the known probe report before creating folders
       below a candidate USB root. Never create the mount root itself. */
    if (!is_directory(folder)) {
        char anchor[1024];
        if(snprintf(anchor,sizeof(anchor),"%s/OpenTS-PS4-USB-TEST.log",root)>=(int)sizeof(anchor)) return 0;
        int fd=open(anchor,O_RDONLY);
        if(fd<0) return 0;
        close(fd);mkdir(folder,0777);
    }
    if (snprintf(folder,sizeof(folder),"%s/opents-ps4/logs",root) >= (int)sizeof(folder)) return 0;
    mkdir(folder,0777);
    if (snprintf(destination,sizeof(destination),"%s/opents-ps4.log",folder) >= (int)sizeof(destination)) return 0;
    log_fd = append_file(destination);
    if (log_fd < 0) {
        if(snprintf(destination,sizeof(destination),"%s/OpenTS-PS4.log",root)>=(int)sizeof(destination)) return 0;
        log_fd=append_file(destination);
        if(log_fd<0) return 0;
    }
    /* Keep first-frame startup independent of historical log volume. */
    snprintf(history_internal,sizeof(history_internal),"%s",internal);
    snprintf(history_folder,sizeof(history_folder),"%s",folder);
    return 1;
}
static void open_log(void) {
    const char *internal = "/data/opents-ps4/user";
    const char *usb0 = "/mnt/usb0", *usb1 = "/mnt/usb1";
    if (log_fd >= 0) return;
    started_us=monotonic_us();last_stage_us=started_us;
#ifdef OPENTS_PS4_ACCESS_ENABLED
    if(!access_checked) {access_checked=1;access_state=ot_request_usb_access_raw();}
#endif
#if !defined(OPENTS_PS4) || defined(OPENTS_PS4_HOST_TEST)
    internal = getenv("OPENTS_PS4_TEST_USER");
    if (!internal) internal = ".";
    usb0 = getenv("OPENTS_PS4_LOG_USB0");
    usb1 = getenv("OPENTS_PS4_LOG_USB1");
#else
    mkdir("/data/opents-ps4",0777);
#endif
    mkdir(internal,0777);
    if (!try_usb(usb0,internal) && !try_usb(usb1,internal)) {
        snprintf(destination,sizeof(destination),"%s/menu.log",internal);
        log_fd = append_file(destination);
    }
    if (log_fd < 0) { destination[0] = 0; return; }
    /* Both streams share one append descriptor: no competing truncation. */
    dup2(log_fd,STDOUT_FILENO); dup2(log_fd,STDERR_FILENO);
    raw_write("\n=== OPENTS-PS4 LOG SESSION ===\n");
    raw_write(destination); raw_write("\n");
#ifdef OPENTS_PS4_ACCESS_ENABLED
    char line[256];
    snprintf(line,sizeof(line),"PS4_ACCESS before=0x%08x after=0x%08x version=0x%08x version_cf=%u requested=%d request=0x%08x request_cf=%u\n",
        (unsigned)access_state.before,(unsigned)access_state.after,(unsigned)access_state.version_reply.value,
        access_state.version_reply.carry,access_state.requested,(unsigned)access_state.request_reply.value,access_state.request_reply.carry);
    raw_write(line);
#endif
}
void ot_log_archive_previous(void) {
    char source[1060];
    open_log();
    if(!history_folder[0]){raw_write("PS4_LOG_ARCHIVE USB unavailable; internal logs retained\n");return;}
    snprintf(source,sizeof(source),"%s/menu.log",history_internal);
    copy_previous(source,history_folder,"previous-menu.log");
    snprintf(source,sizeof(source),"%s/../boot.log",history_internal);
    copy_previous(source,history_folder,"previous-boot.log");
    ot_log_stage("HISTORICAL_LOG_EXPORT_COMPLETE");
}
#if defined(OPENTS_PS4) && !defined(OPENTS_PS4_HOST_TEST)
/* Plain .init_array entry, linked before engine objects. SDK link.x does not
   collect priority-suffixed .init_array sections. No heap or stdio here. */
__attribute__((constructor)) static void ot_log_early(void) {
    open_log();
    setvbuf(stdout,NULL,_IONBF,0); setvbuf(stderr,NULL,_IONBF,0);
    raw_write("PS4_STAGE EARLY_BEFORE_ENGINE_CONSTRUCTORS\n");
}
#endif
void ot_log_init(void) {
    open_log();
    setvbuf(stdout,NULL,_IONBF,0); setvbuf(stderr,NULL,_IONBF,0);
    ot_log_stage("MAIN_LOGGING_READY");
}
void ot_log_stage(const char *stage) {
    char line[256];unsigned long long now=monotonic_us();
    snprintf(line,sizeof(line),"PS4_STAGE %s elapsed_ms=%llu step_ms=%llu\n",stage,(now-started_us)/1000,(now-last_stage_us)/1000);
    last_stage_us=now;raw_write(line);
}
const char *ot_log_path(void) { return destination; }
