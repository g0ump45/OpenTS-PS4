/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "data_screen.h"
#include "path_glyphs.h"
#include <stddef.h>
#ifndef OT_PATH_SCREEN_HOST
#include <orbis/libkernel.h>
#include <orbis/VideoOut.h>
#endif

static void text(uint32_t *pixels,int width,int height,int x,int y,const char *s,uint32_t color) {
    for(;*s;s++,x+=24) {
        char c=*s;if(c>='a'&&c<='z') c-=32;
        int g=0;while(chars[g]&&chars[g]!=c) g++;
        if(!chars[g]) continue;
        for(int row=0;row<7;row++) for(int col=0;col<5;col++) {
            if(!(glyph[g][row]&(16>>col))) continue;
            for(int py=0;py<4;py++) for(int px=0;px<4;px++) {
                int xx=x+col*4+px,yy=y+row*4+py;
                if(xx>=0&&xx<width&&yy>=0&&yy<height) pixels[yy*width+xx]=color;
            }
        }
    }
}
void ot_data_draw(uint32_t *pixels,int width,int height,const char *logpath) {
    const uint32_t white=0xffe6eff8,green=0xff8ae6b0,yellow=0xffffd080;
    for(int y=0;y<height;y++) for(int x=0;x<width;x++) pixels[y*width+x]=0xff101d2a;
    int x=96;
    text(pixels,width,height,x,88,"OPENTS PS4 ENGINE USB TEST 0.4.8",white);
    text(pixels,width,height,x,180,"GAME DATA NOT FOUND",yellow);
    text(pixels,width,height,x,250,"USB ROOT / OPENTS-PS4 / DATA",white);
    text(pixels,width,height,x,310,"INTERNAL: /DATA/OPENTS-PS4/DATA",white);
    text(pixels,width,height,x,400,"TIBSUN.MIX AND LOCAL.MIX DIRECTLY INSIDE DATA",white);
    text(pixels,width,height,x,455,"PLUS THE REMAINING COMPLETE GAME DATA FILES",white);
    text(pixels,width,height,x,550,"LOG DESTINATION:",green);
    text(pixels,width,height,x,610,logpath,white);
    text(pixels,width,height,x,750,"COPY YOUR LEGALLY OBTAINED GAME DATA THEN RELAUNCH",white);
    text(pixels,width,height,x,860,"THIS SCREEN STAYS HERE. CLOSE USING THE PS MENU.",green);
}
#ifndef OT_PATH_SCREEN_HOST
static int present(const char *logpath) {
#ifndef OT_PATH_SCREEN_HOST
    /* Linear ARGB scanout follows the SDK Scene2D sample. One immutable buffer
       is presented once and retained for the lifetime of this diagnostic. */
    int video=sceVideoOutOpen(ORBIS_VIDEO_USER_MAIN,ORBIS_VIDEO_OUT_BUS_MAIN,0,NULL);
    if(video<0) return video;
    const size_t allocation=0x800000,alignment=0x200000;
    off_t offset=0;void *pixels=NULL;
    int result=sceKernelAllocateDirectMemory(0,sceKernelGetDirectMemorySize(),allocation,alignment,3,&offset);
    if(result<0) {sceVideoOutClose(video);return result;}
    result=sceKernelMapDirectMemory(&pixels,allocation,0x33,0,offset,alignment);
    if(result<0) {sceKernelReleaseDirectMemory(offset,allocation);sceVideoOutClose(video);return result;}
    ot_data_draw(pixels,1920,1080,logpath);
    OrbisVideoOutBufferAttribute attribute;
    sceVideoOutSetBufferAttribute(&attribute,0x80000000,1,0,1920,1080,1920);
    void *buffers[]={pixels};
    result=sceVideoOutRegisterBuffers(video,0,buffers,1,&attribute);
    if(result<0) {sceVideoOutClose(video);sceKernelMunmap(pixels,allocation);sceKernelReleaseDirectMemory(offset,allocation);return result;}
    sceVideoOutSetFlipRate(video,0);
    return sceVideoOutSubmitFlip(video,0,ORBIS_VIDEO_OUT_FLIP_VSYNC,0);
#else
    (void)logpath;return 0;
#endif
}

#endif
#ifndef OT_PATH_SCREEN_HOST
#include <stdio.h>
void ot_missing_data_screen(const char *logpath) {
    int result=present(logpath);
    fprintf(stderr,"PS4_MISSING_DATA_PANEL result=0x%08x log=%s\n",(unsigned)result,logpath);
    for(;;) sceKernelSleep(1);
}
#endif
