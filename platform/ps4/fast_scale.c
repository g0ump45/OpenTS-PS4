/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "fast_scale.h"
struct ScaleMap {int *x; int capacity; SDL_Rect source, destination;};
struct PS4FastScaler {Uint32 colours[65536]; Uint32 format; struct ScaleMap maps[2];};
static int same(SDL_Rect a,SDL_Rect b){return a.x==b.x&&a.y==b.y&&a.w==b.w&&a.h==b.h;}
int PS4_FastScale(struct PS4FastScaler **state,int slot,const void *pixels,int pitch,int width,int height,
    SDL_Rect source,SDL_Surface *output,SDL_Rect destination){
    if(!state||!pixels||!output||output->format->BytesPerPixel!=4||slot<0||slot>1||
       source.x<0||source.y<0||source.w<=0||source.h<=0||destination.w<=0||destination.h<=0||
       width<=0||height<=0||width>pitch/2||(Sint64)source.x+source.w>width||
       (Sint64)source.y+source.h>height||pitch<=0||pitch%2)
        return SDL_SetError("Invalid PS4 fast scaler input");
    if(!*state){*state=SDL_calloc(1,sizeof(**state));if(!*state)return SDL_OutOfMemory();}
    struct PS4FastScaler *s=*state;
    if(!s->format||s->format!=output->format->format){
        for(unsigned i=0;i<65536;i++){
            unsigned r=(i>>11)&31,g=(i>>5)&63,b=i&31;
            s->colours[i]=SDL_MapRGB(output->format,(r<<3)|(r>>2),(g<<2)|(g>>4),(b<<3)|(b>>2));
        }
        s->format=output->format->format;
    }
    struct ScaleMap *map=&s->maps[slot];
    if(!same(map->source,source)||!same(map->destination,destination)){
        if(map->capacity<destination.w){
            int *replacement=SDL_realloc(map->x,(size_t)destination.w*sizeof(int));
            if(!replacement)return SDL_OutOfMemory();
            map->x=replacement;map->capacity=destination.w;
        }
        for(int x=0;x<destination.w;x++)
            map->x[x]=source.x+(int)(((Sint64)x*2+1)*source.w/(2*(Sint64)destination.w));
        map->source=source;map->destination=destination;
    }
    int left=SDL_max(0,destination.x),top=SDL_max(0,destination.y);
    int right=(int)SDL_min((Sint64)output->w,(Sint64)destination.x+destination.w);
    int bottom=(int)SDL_min((Sint64)output->h,(Sint64)destination.y+destination.h);
    if(right<=left||bottom<=top)return 0;
    if(SDL_MUSTLOCK(output)&&SDL_LockSurface(output))return -1;
    int previous=-1;Uint32 *previous_row=NULL;
    for(int y=top;y<bottom;y++){
        int sy=source.y+(int)(((Sint64)(y-destination.y)*2+1)*source.h/(2*(Sint64)destination.h));
        Uint32 *row=(Uint32*)((Uint8*)output->pixels+(size_t)y*output->pitch)+left;
        if(sy==previous)SDL_memcpy(row,previous_row,(size_t)(right-left)*4);
        else{
            const Uint16 *input=(const Uint16*)((const Uint8*)pixels+(size_t)sy*pitch);
            const int *xs=map->x+left-destination.x;
            for(int x=0;x<right-left;x++)row[x]=s->colours[input[xs[x]]];
        }
        previous=sy;previous_row=row;
    }
    if(SDL_MUSTLOCK(output))SDL_UnlockSurface(output);
    return 0;
}
void PS4_FreeScaler(struct PS4FastScaler *s){if(s){SDL_free(s->maps[0].x);SDL_free(s->maps[1].x);SDL_free(s);}}
