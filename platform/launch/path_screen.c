/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "path_screen.h"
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
static void code(char *out,uint32_t value) {
    const char digits[]="0123456789ABCDEF";out[0]='0';out[1]='X';
    for(int i=0;i<8;i++) out[i+2]=digits[(value>>(28-i*4))&15];out[10]=0;
}
void ot_path_draw(uint32_t *pixels,int width,int height,const OtPathResults *r) {
    const uint32_t white=0xffe6eff8,green=0xff8ae6b0,yellow=0xffffd080;
    for(int y=0;y<height;y++) for(int x=0;x<width;x++) pixels[y*width+x]=0xff101d2a;
    int x=96;char number[11];
    text(pixels,width,height,x,88,"OPENTS PS4 - USB RESULTS 0.4.4",white);
    text(pixels,width,height,x,160,"DESTINATION:",white);
    const char *labels[]={"USB0 FOLDER","USB0 ROOT","USB1 FOLDER","USB1 ROOT","INTERNAL"};
    text(pixels,width,height,432,160,r->selected>=0&&r->selected<5?labels[r->selected]:"NONE",yellow);
    text(pixels,width,height,x,212,r->destination,white);
    text(pixels,width,height,x,280,r->write_ok?"WRITE: OK":"WRITE: FAILED",r->write_ok?green:yellow);
    text(pixels,width,height,600,280,r->readback==0?"READ BACK: VERIFIED":"READ BACK: FAILED",r->readback==0?green:yellow);
    text(pixels,width,height,x,335,"FSYNC:",white);
    code(number,(uint32_t)r->sync_result);
    text(pixels,width,height,432,335,r->selected>=0?number:"NOT TRIED",white);
    const char *names[]={"USB0 FOLDER OPEN:","USB0 ROOT OPEN:","USB1 FOLDER OPEN:","USB1 ROOT OPEN:","INTERNAL OPEN:"};
    for(int i=0;i<5;i++) {
        int y=430+i*60;code(number,(uint32_t)r->codes[i]);
        text(pixels,width,height,x,y,names[i],white);
        text(pixels,width,height,672,y,r->attempted[i]?number:"NOT TRIED",r->attempted[i]&&r->codes[i]<0?yellow:green);
    }
    text(pixels,width,height,x,790,"0X8002... IS AN ERROR. POSITIVE CODE IS A FILE HANDLE.",white);
    text(pixels,width,height,x,860,"RESULTS STAY HERE - TAKE A PHOTO WHEN READY.",green);
    text(pixels,width,height,x,920,"CLOSE USING THE PS MENU. NO GAME DATA NEEDED.",white);
}
int ot_path_present(const OtPathResults *results) {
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
    ot_path_draw(pixels,1920,1080,results);
    OrbisVideoOutBufferAttribute attribute;
    sceVideoOutSetBufferAttribute(&attribute,0x80000000,1,0,1920,1080,1920);
    void *buffers[]={pixels};
    result=sceVideoOutRegisterBuffers(video,0,buffers,1,&attribute);
    if(result<0) {sceVideoOutClose(video);sceKernelMunmap(pixels,allocation);sceKernelReleaseDirectMemory(offset,allocation);return result;}
    sceVideoOutSetFlipRate(video,0);
    return sceVideoOutSubmitFlip(video,0,ORBIS_VIDEO_OUT_FLIP_VSYNC,0);
#else
    (void)results;return 0;
#endif
}
