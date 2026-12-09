/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "platform.h"
#include <dirent.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
OT_Rect ot_fit(int ow, int oh, int lw, int lh) {
    OT_Rect r = {0,0,0,0};
    if (ow <= 0 || oh <= 0 || lw <= 0 || lh <= 0) return r;
    if ((int64_t)ow * lh > (int64_t)oh * lw) {
        r.h = oh; r.w = (int)((int64_t)oh * lw / lh);
    } else { r.w = ow; r.h = (int)((int64_t)ow * lh / lw); }
    r.x = (ow-r.w)/2; r.y = (oh-r.h)/2;
    return r;
}
unsigned ot_data_probe(const char *root) {
    DIR *d = opendir(root); struct dirent *e; unsigned mask = 0;
    if (!d) return 0;
    while ((e = readdir(d))) {
        unsigned bit = !strcasecmp(e->d_name,"tibsun.mix") ? 1u :
                       !strcasecmp(e->d_name,"local.mix") ? 2u : 0u;
        if (bit) {
            char path[1024]; struct stat st;
            int n = snprintf(path,sizeof(path),"%s/%s",root,e->d_name);
            if (n > 0 && (size_t)n < sizeof(path) && !stat(path,&st) &&
                S_ISREG(st.st_mode) && st.st_size > 0) mask |= bit;
        }
    }
    closedir(d); return mask;
}
int ot_sony_ds4(unsigned vendor, unsigned product) {
    return vendor == 0x054c && (product == 0x05c4 || product == 0x09cc);
}

#if defined(OPENTS_PS4) && (!defined(OPENTS_PS4_HOST_TEST) || defined(OPENTS_PS4_CLOCK_TEST))
#include <time.h>
#include <errno.h>
/* musl/libc++ clock identifiers differ from the PS4 kernel's FreeBSD ABI. */
extern uint64_t sceKernelGetProcessTime(void);
extern int32_t ot_native_clock_gettime(int, struct timespec *) __asm__("sceKernelClockGettime");
int clock_gettime(clockid_t id, struct timespec *out) {
    if (!out) { errno=EFAULT; return -1; }
    int native_id;
    switch(id) {
    case CLOCK_MONOTONIC: case CLOCK_MONOTONIC_RAW: case CLOCK_MONOTONIC_COARSE: native_id=4;break;
    case CLOCK_REALTIME: native_id=0;break;
    case CLOCK_PROCESS_CPUTIME_ID: native_id=15;break;
    case CLOCK_THREAD_CPUTIME_ID: native_id=14;break;
    case CLOCK_REALTIME_COARSE: native_id=10;break;
    default: errno=EINVAL;return -1;
    }
    int32_t result=ot_native_clock_gettime(native_id,out);
    if(result<0){errno=(int)((uint32_t)result&0xffffu);return -1;}return result;
}
#ifndef OPENTS_PS4_CLOCK_TEST
extern int32_t sceKernelUsleep(uint32_t);
void ot_ps4_clock_diagnostics(void){
 struct timespec before={},after={},fixed_before={},fixed_after={};
 clock_gettime(CLOCK_MONOTONIC,&fixed_before);
 int a=ot_native_clock_gettime(1,&before);uint64_t start=sceKernelGetProcessTime();
 sceKernelUsleep(20000);uint64_t wall=sceKernelGetProcessTime()-start;
 int b=ot_native_clock_gettime(1,&after);
 clock_gettime(CLOCK_MONOTONIC,&fixed_after);
 long long fixed=(long long)(fixed_after.tv_sec-fixed_before.tv_sec)*1000000+(fixed_after.tv_nsec-fixed_before.tv_nsec)/1000;
 long long old=(long long)(after.tv_sec-before.tv_sec)*1000000+(after.tv_nsec-before.tv_nsec)/1000;
 fprintf(stderr,"PS4_CLOCK_CHECK idle_wall_us=%llu legacy_clock1_us=%lld legacy_status=%d/%d steady_us=%lld; steady_clock=PS4_monotonic_clock4\n",(unsigned long long)wall,old,a,b,fixed);
}
#endif
#endif
