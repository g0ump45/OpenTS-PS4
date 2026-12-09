/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "video.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int frames;
static SDL_Surface *override_surface;
SDL_Surface *__real_SDL_GetWindowSurface(SDL_Window *window);
SDL_Surface *__wrap_SDL_GetWindowSurface(SDL_Window *window){SDL_Surface*actual=__real_SDL_GetWindowSurface(window);return override_surface?override_surface:actual;}
static void require(int valid,const char*message){if(!valid){fprintf(stderr,"FAIL %s: %s\n",message,SDL_GetError());exit(1);}}
void OTPS4_Frame_Presented(SDL_Window*window){(void)window;frames++;}
void OTPS4_Menu_Entered(const char*name){(void)name;}
// A return to the failing SDL renderer path must fail this regression test.
SDL_Renderer*__wrap_SDL_CreateSoftwareRenderer(SDL_Surface*s){(void)s;require(0,"SDL renderer queue used");return NULL;}
int __wrap_SDL_RenderSetViewport(SDL_Renderer*r,const SDL_Rect*v){(void)r;(void)v;require(0,"renderer viewport command used");return -1;}
void __wrap_SDL_RenderPresent(SDL_Renderer*r){(void)r;require(0,"renderer present used");}
static void pixel(SDL_Surface*s,int x,int y,int red,int green,int blue){
 Uint32 value=0;memcpy(&value,(Uint8*)s->pixels+y*s->pitch+x*s->format->BytesPerPixel,s->format->BytesPerPixel);
 Uint8 r,g,b;SDL_GetRGB(value,s->format,&r,&g,&b);
 require(abs(r-red)<8&&abs(g-green)<8&&abs(b-blue)<8,"incorrect framebuffer colour");
}
static void run(int bgr){
 frames=0;
 if(bgr){override_surface=SDL_CreateRGBSurfaceWithFormat(0,1280,720,32,SDL_PIXELFORMAT_BGR888);require(override_surface!=NULL,"native BGR framebuffer fixture");}
 PortMasterVideo v={0};
 require(PortMaster_OpenVideo(&v,"PS4 surface test",640,480)==0,"surface backend opens");
 require(!v.renderer&&!v.texture&&v.frame_surface,"must not create a renderer or texture");
 SDL_SetWindowSize(v.window,1280,720);require(PortMaster_RefreshVideo(&v)==0,"resize refresh");
 int pitch=640*2+16;Uint8*data=calloc(pitch,480);require(data!=NULL,"frame allocation");
 for(int y=0;y<480;y++)for(int x=0;x<640;x++)((Uint16*)(data+y*pitch))[x]=x<320?0xf800:0x07e0;
 require(PortMaster_PresentFrame(&v,data,pitch)==0,"first surface frame");
 SDL_Surface*out=SDL_GetWindowSurface(v.window);pixel(out,0,360,0,0,0);pixel(out,200,360,255,0,0);pixel(out,1000,360,0,255,0);
 require(v.destination.x==160&&v.destination.w==960&&v.destination.h==720,"aspect scaling/letterbox");
 int x,y;require(!PortMaster_MapWindow(&v,0,360,&x,&y),"letterbox rejects input");require(PortMaster_MapWindow(&v,640,360,&x,&y)&&x==320&&y==240,"scaled input maps to logical pixels");
 Uint8 cursor[4*4*4];for(int i=0;i<16;i++){cursor[4*i]=cursor[4*i+1]=cursor[4*i+2]=255;cursor[4*i+3]=i%4<2?255:0;}
 SDL_Rect cr={100,100,4,4};require(PortMaster_PresentFrameWithCursor(&v,data,pitch,cursor,16,&cr)==0,"RGBA cursor frame");pixel(out,311,151,255,255,255);pixel(out,315,151,255,0,0);
 v.source=(SDL_Rect){320,0,320,480};require(PortMaster_PresentFrame(&v,data,pitch)==0,"cropped movie frame");pixel(out,640,360,0,255,0);pixel(out,300,360,0,0,0);
 v.source=(SDL_Rect){0,0,0,0};v.zoom_source=(SDL_Rect){0,0,320,480};v.zoom_destination=(SDL_Rect){0,0,100,100};require(PortMaster_PresentFrame(&v,data,pitch)==0,"zoom overlay");pixel(out,50,50,255,0,0);
 require(frames==4,"all frames presented");free(data);PortMaster_CloseVideo(&v);require(!v.window&&!v.frame_surface,"surface resources released");
 if(override_surface){SDL_FreeSurface(override_surface);override_surface=NULL;}
}
int main(void){
 SDL_setenv("SDL_VIDEODRIVER","dummy",1);SDL_setenv("OPENTS_LAYOUT","safe",1);
 require(SDL_Init(SDL_INIT_VIDEO)==0,"SDL video init");run(0);run(1);SDL_Quit();
 puts("PASS PS4 surface backend: renderer queue forbidden, RGB565 to RGB/BGR framebuffers, padded pitch, resizing, letterbox/input, RGBA cursor, movie crop, zoom and cleanup");return 0;
}
