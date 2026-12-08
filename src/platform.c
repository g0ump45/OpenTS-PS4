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
