/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "fast_scale.h"
#include <stdio.h>
#include <stdlib.h>
static void check(int ok){if(!ok){fprintf(stderr,"fast scaler test failed: %s\n",SDL_GetError());exit(1);}}
int main(void){
 struct PS4FastScaler *state=NULL;Uint16 data[19*17];
 for(int y=0;y<17;y++)for(int x=0;x<19;x++)data[y*19+x]=(Uint16)(y*337+x*2053);
 Uint32 formats[]={SDL_PIXELFORMAT_BGR888,SDL_PIXELFORMAT_RGB888,SDL_PIXELFORMAT_ARGB8888};
 SDL_Rect sources[]={{0,0,16,17},{3,4,8,9},{1,1,14,15}};
 SDL_Rect destinations[]={{2,2,59,41},{-7,-3,40,36},{58,39,9,8},{4,7,5,4}};
 for(unsigned f=0;f<3;f++){
  SDL_Surface *out=SDL_CreateRGBSurfaceWithFormat(0,63,45,32,formats[f]);check(out!=NULL);
  for(unsigned c=0;c<12;c++){
   SDL_Rect src=sources[c%3],dst=destinations[c%4];
   Uint32 sentinel=SDL_MapRGB(out->format,12,34,56);SDL_FillRect(out,NULL,sentinel);
   check(PS4_FastScale(&state,c%2,data,38,16,17,src,out,dst)==0);
   for(int y=0;y<45;y++)for(int x=0;x<63;x++){
    Uint32 actual=*(Uint32*)((Uint8*)out->pixels+y*out->pitch+x*4);
    if(x<dst.x||x>=dst.x+dst.w||y<dst.y||y>=dst.y+dst.h){check(actual==sentinel);continue;}
    int sx=src.x+(int)(((Sint64)(x-dst.x)*2+1)*src.w/(2*dst.w));
    int sy=src.y+(int)(((Sint64)(y-dst.y)*2+1)*src.h/(2*dst.h));
    Uint16 colour=data[sy*19+sx];unsigned r=colour>>11,g=(colour>>5)&63,b=colour&31;
    check(actual==SDL_MapRGB(out->format,(r<<3)|(r>>2),(g<<2)|(g>>4),(b<<3)|(b>>2)));
   }
  }
  check(PS4_FastScale(&state,0,data,38,16,17,(SDL_Rect){0,16,16,2},out,(SDL_Rect){0,0,1,1})<0);
  SDL_FreeSurface(out);
 }
 PS4_FreeScaler(state);
 puts("PASS cached scaler: clipped/negative destinations, upscale/downscale, padded source pitch, changing RGB/BGR/ARGB output formats, separate plans and source bounds");return 0;
}
