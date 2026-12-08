/* SPDX-License-Identifier: GPL-3.0-or-later */
#define _DEFAULT_SOURCE
#undef NDEBUG
#include "platform.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
int main(void) {
    OT_Rect r=ot_fit(1920,1080,800,600);
    assert(r.x==240&&r.y==0&&r.w==1440&&r.h==1080);
    r=ot_fit(3840,2160,960,540); assert(r.w==3840&&r.h==2160);
    r=ot_fit(1280,1024,960,540); assert(r.y==152&&r.h==720);
    assert(!ot_fit(0,1080,960,540).w);
    assert(ot_sony_ds4(0x054c,0x05c4)&&ot_sony_ds4(0x054c,0x09cc));
    assert(!ot_sony_ds4(0x054c,0x0ce6));
    char path[]="/tmp/opents-ps4-data-XXXXXX";
    assert(mkdtemp(path)); assert(!ot_data_probe(path));
    char file[256];snprintf(file,sizeof(file),"%s/TIBSUN.MIX",path);
    FILE *f=fopen(file,"w");assert(f);fclose(f);assert(!ot_data_probe(path));
    f=fopen(file,"w");assert(f);fputs("fixture",f);fclose(f);assert(ot_data_probe(path)==1);
    char directory[256];snprintf(directory,sizeof(directory),"%s/local.mix",path);
    assert(!mkdir(directory,0700));assert(ot_data_probe(path)==1);rmdir(directory);
    f=fopen(directory,"w");assert(f);fputs("fixture",f);fclose(f);assert(ot_data_probe(path)==3);
    unlink(file);unlink(directory);rmdir(path);puts("PASS scaling, DS4 IDs, missing/empty/mixed-case/non-file data");
}
