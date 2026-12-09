/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "../platform/launch/data_screen.h"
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
    const char *log="/mnt/usb0/opents-ps4/logs/opents-ps4.log";
    ot_data_draw(memory+1,width,height,log);
    assert(memory[0]==0x12345678&&memory[count+1]==0x87654321);
    /* Drawing twice must retain the same results, with no countdown/state change. */
    uint64_t first=0,second=0;
    for(size_t i=1;i<=count;i++) first=first*131+memory[i];
    ot_data_draw(memory+1,width,height,log);
    for(size_t i=1;i<=count;i++) second=second*131+memory[i];
    assert(first==second);
    FILE *file=fopen(argv[1],"wb");assert(file);
    fputc('B',file);fputc('M',file);word(file,54+count*4,4);word(file,0,4);word(file,54,4);
    word(file,40,4);word(file,width,4);word(file,(uint32_t)-height,4);word(file,1,2);word(file,32,2);
    word(file,0,4);word(file,count*4,4);for(int i=0;i<4;i++) word(file,0,4);
    assert(fwrite(memory+1,4,count,file)==count);fclose(file);
    ot_data_draw(memory+1,320,180,log);
    assert(memory[0]==0x12345678&&memory[count+1]==0x87654321);
    free(memory);puts("PASS persistent results rendering, bounds guards and missing-destination case");return 0;
}
