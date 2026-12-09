/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "video.h"
#include <stdio.h>
#include <stdlib.h>
static SDL_Surface *output;
SDL_Surface *__real_SDL_GetWindowSurface(SDL_Window *w);
SDL_Surface *__wrap_SDL_GetWindowSurface(SDL_Window *w){__real_SDL_GetWindowSurface(w);return output;}
void OTPS4_Frame_Presented(SDL_Window*w){(void)w;}
void OTPS4_Menu_Entered(const char*n){(void)n;}
int main(void){
 SDL_setenv("SDL_VIDEODRIVER","dummy",1);SDL_setenv("OPENTS_LAYOUT","custom",1);
 if(SDL_Init(SDL_INIT_VIDEO))return 1;
 output=SDL_CreateRGBSurfaceWithFormat(0,1920,1080,32,SDL_PIXELFORMAT_BGR888);
 PortMasterVideo v={0};if(!output||PortMaster_OpenVideo(&v,"benchmark",853,480))return 2;
 Uint16 *pixels=malloc(853*480*2);for(int i=0;i<853*480;i++)pixels[i]=(Uint16)(i*37);
 for(int i=0;i<10;i++)if(PortMaster_PresentFrame(&v,pixels,853*2))return 3;
 Uint64 begin=SDL_GetPerformanceCounter();
 for(int i=0;i<120;i++)if(PortMaster_PresentFrame(&v,pixels,853*2))return 4;
 double ms=1000.0*(SDL_GetPerformanceCounter()-begin)/SDL_GetPerformanceFrequency()/120;
 printf("1920x1080 BGR888 from 853x480 RGB565: %.3f ms/present, host dummy update (not PS4 FPS)\n",ms);
 free(pixels);PortMaster_CloseVideo(&v);SDL_FreeSurface(output);SDL_Quit();return 0;
}
