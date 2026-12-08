/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "../platform/launch/raw_screen.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

static void word(FILE *file,uint32_t value,int bytes) {for(int i=0;i<bytes;i++) fputc((value>>(i*8))&255,file);}
int main(int argc,char **argv) {
    assert(argc==2);
    const int width=1920,height=1080;
    size_t count=(size_t)width*height;
    uint32_t *memory=calloc(count+2,sizeof(*memory));assert(memory);
    memory[0]=0x12345678;memory[count+1]=0x87654321;
    OtRawResults r={0};
    r.selected=16;r.destination="/data/opents-ps4/user/launch-probe.log";
    r.write_ok=1;r.readback=0;
    for(int i=0;i<5;i++) {r.attempted[i]=1;r.codes[i]=(int)0x8002000d;}
    r.codes[16]=3;r.access.before=(int)0x80020002;r.access.after=15;r.access.version=0x100;r.access.requested=1;r.access.version_reply.value=0x100;r.access.version_reply.carry=1;r.access.version_compat=1;
    static char names[16][16];
    for(int i=0;i<16;i++) {snprintf(names[i],16,i<8?"/mnt/usb%d":"/usb%d",i%8);r.roots[i]=names[i];r.directory_codes[i]=(int)0x80020002;r.attempted[i]=0;}
    r.base_codes[0]=3;r.base_codes[1]=4;r.base_codes[2]=5;
    ot_raw_draw(memory+1,width,height,&r);
    assert(memory[0]==0x12345678&&memory[count+1]==0x87654321);
    /* Drawing twice must retain the same results, with no countdown/state change. */
    uint64_t first=0,second=0;
    for(size_t i=1;i<=count;i++) first=first*131+memory[i];
    ot_raw_draw(memory+1,width,height,&r);
    for(size_t i=1;i<=count;i++) second=second*131+memory[i];
    assert(first==second);
    FILE *file=fopen(argv[1],"wb");assert(file);
    fputc('B',file);fputc('M',file);word(file,54+count*4,4);word(file,0,4);word(file,54,4);
    word(file,40,4);word(file,width,4);word(file,(uint32_t)-height,4);word(file,1,2);word(file,32,2);
    word(file,0,4);word(file,count*4,4);for(int i=0;i<4;i++) word(file,0,4);
    assert(fwrite(memory+1,4,count,file)==count);fclose(file);
    /* Also cover the no-destination layout and clipped surfaces. */
    r.selected=-1;r.destination="NO WRITABLE DESTINATION";r.write_ok=0;r.readback=-1;
    ot_raw_draw(memory+1,width,height,&r);
    ot_raw_draw(memory+1,320,180,&r);
    assert(memory[0]==0x12345678&&memory[count+1]==0x87654321);
    free(memory);puts("PASS persistent results rendering, bounds guards and missing-destination case");return 0;
}
