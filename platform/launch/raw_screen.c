/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "raw_screen.h"
#include "path_glyphs.h"
#include <stddef.h>
#ifndef OT_PATH_SCREEN_HOST
#include <orbis/libkernel.h>
#include <orbis/VideoOut.h>
#endif

static void text(uint32_t *pixels,int width,int height,int x,int y,const char *s,uint32_t color) {
    for(;*s;s++,x+=18) {
        char c=*s;if(c>='a'&&c<='z') c-=32;
        int g=0;while(chars[g]&&chars[g]!=c) g++;
        if(!chars[g]) continue;
        for(int row=0;row<7;row++) for(int col=0;col<5;col++) {
            if(!(glyph[g][row]&(16>>col))) continue;
            for(int py=0;py<3;py++) for(int px=0;px<3;px++) {
                int xx=x+col*3+px,yy=y+row*3+py;
                if(xx>=0&&xx<width&&yy>=0&&yy<height) pixels[yy*width+xx]=color;
            }
        }
    }
}
static void code(char *out,uint32_t value) {
    const char digits[]="0123456789ABCDEF";out[0]='0';out[1]='X';
    for(int i=0;i<8;i++) out[i+2]=digits[(value>>(28-i*4))&15];out[10]=0;
}
void ot_raw_draw(uint32_t *pixels,int width,int height,const OtRawResults *r) {
    const uint32_t white=0xffe6eff8,green=0xff8ae6b0,yellow=0xffffd080;
    for(int y=0;y<height;y++) for(int x=0;x<width;x++) pixels[y*width+x]=0xff101d2a;
    int x=96;char number[11];
    text(pixels,width,height,x,88,"OPENTS PS4 - USB RAW REPLY TEST 0.4.7",white);
    text(pixels,width,height,x,145,r->selected==16?"DESTINATION: INTERNAL":r->selected>=0?"DESTINATION: USB":"DESTINATION: NONE",yellow);
    text(pixels,width,height,x,185,r->destination,white);
    text(pixels,width,height,x,235,r->write_ok?"WRITE: OK":"WRITE: FAILED",r->write_ok?green:yellow);
    text(pixels,width,height,500,235,r->readback==0?"READ BACK: VERIFIED":"READ BACK: FAILED",r->readback==0?green:yellow);
    text(pixels,width,height,x,280,"MNT BEFORE:",white);code(number,(uint32_t)r->access.before);
    text(pixels,width,height,x+215,280,number,yellow);
    text(pixels,width,height,x+520,280,"MNT AFTER:",white);code(number,(uint32_t)r->access.after);
    text(pixels,width,height,x+720,280,number,r->access.after>=0?green:yellow);
    text(pixels,width,height,x+1080,280,"SDK:",white);code(number,(uint32_t)r->access.version);
    text(pixels,width,height,x+1180,280,r->access.before>=0?"NOT NEEDED":number,white);
    text(pixels,width,height,x,320,"VERSION RAW:",white);code(number,(uint32_t)r->access.version_reply.value);
    text(pixels,width,height,x+250,320,number,white);
    text(pixels,width,height,x+500,320,r->access.version_reply.carry?"CF: 1":"CF: 0",white);
    text(pixels,width,height,x+700,320,r->access.version_compat?"EXACT 0X100 VIA CARRY":"",yellow);
    text(pixels,width,height,x,360,"REQUEST RAW:",white);code(number,(uint32_t)r->access.request_reply.value);
    text(pixels,width,height,x+250,360,r->access.requested?number:"NOT CALLED",white);
    text(pixels,width,height,x+500,360,r->access.request_reply.carry?"CF: 1":"CF: 0",white);
    for(int column=0;column<2;column++) {
        int left=x+column*880;
        text(pixels,width,height,left,405,"PATH        DIR OPEN      FILE OPEN",white);
        for(int row=0;row<8;row++) {
            int i=column*8+row,y=450+row*45;
            text(pixels,width,height,left,y,r->roots[i],white);
            code(number,(uint32_t)r->directory_codes[i]);
            text(pixels,width,height,left+215,y,number,r->directory_codes[i]<0?yellow:green);
            code(number,(uint32_t)r->codes[i]);
            text(pixels,width,height,left+450,y,r->attempted[i]?number:"NOT TRIED",r->attempted[i]&&r->codes[i]>=0?green:yellow);
        }
    }
    text(pixels,width,height,x,865,"DIR OPEN TESTS EXISTING ROOTS. FILE OPEN APPENDS A TEST LOG.",white);
    text(pixels,width,height,x,915,"GOLDHEN ACCESS APPLIES TO THIS RUNNING APP. TAKE A PHOTO.",green);
    text(pixels,width,height,x,965,"RESULTS STAY VISIBLE. CLOSE USING THE PS MENU.",white);
}
int ot_raw_present(const OtRawResults *results) {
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
    ot_raw_draw(pixels,1920,1080,results);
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
