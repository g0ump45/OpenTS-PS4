/* SPDX-License-Identifier: GPL-3.0-or-later */
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "platform.h"
#include "logging.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static FILE *logfile;
static SDL_GameController *mapped_pad;
static void report(const char *fmt, ...) {
    char line[1024]; va_list a; va_start(a,fmt);
    vsnprintf(line,sizeof(line),fmt,a); va_end(a);
    printf("%s\n",line); fflush(stdout);
    if (logfile) { fprintf(logfile,"%s\n",line); fflush(logfile); }
}
/* Original 5x7 diagnostic glyphs: no external font or FreeType dependency. */
static const char chars[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:-./ ";
static const unsigned char glyph[][7]={
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
 {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
 {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{31,4,4,4,4,4,31},
 {7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
 {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
 {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
 {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
 {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
 {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
 {14,17,17,15,1,1,14},{0,4,4,0,4,4,0},{0,0,0,31,0,0,0},
 {0,0,0,0,0,4,4},{1,2,2,4,8,8,16},{0,0,0,0,0,0,0}};
static void label(SDL_Renderer *r,int x,int y,const char *s) {
    SDL_SetRenderDrawColor(r,220,235,240,255);
    for (;*s;s++,x+=12) {
        char c=*s; if(c>='a'&&c<='z') c-=32;
        const char *p=strchr(chars,c); if(!p) continue;
        int g=(int)(p-chars);
        for(int row=0;row<7;row++) for(int col=0;col<5;col++)
            if(glyph[g][row]&(16>>col)) { SDL_Rect q={x+col*2,y+row*2,2,2}; SDL_RenderFillRect(r,&q); }
    }
}
static SDL_Joystick *open_pad(void) {
    for(int i=0;i<SDL_NumJoysticks();i++) {
        SDL_Joystick *j=SDL_JoystickOpen(i); if(!j) continue;
        unsigned v=SDL_JoystickGetVendor(j),p=SDL_JoystickGetProduct(j);
        char guid[64]; SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(j),guid,sizeof(guid));
        report("PAD name=%s vendor=%04x product=%04x ds4_usb_id=%d guid=%s axes=%d buttons=%d",
            SDL_JoystickName(j),v,p,ot_sony_ds4(v,p),guid,SDL_JoystickNumAxes(j),SDL_JoystickNumButtons(j));
        if(SDL_IsGameController(i)) mapped_pad=SDL_GameControllerOpen(i);
        report("PAD mapped_controller=%d",mapped_pad!=NULL);
        /* Console SDL may expose a synthetic GUID with no USB IDs. Log the name
           and raw events instead of falsely claiming an identified DS4 model. */
        return j;
    }
    return NULL;
}
int main(int argc,char **argv) {
    int frames=0,limit=0,quit=0,rc=1; unsigned data=0,buttons=0;
    const char *root=NULL,*snapshot=NULL; char logpath[1024],last[80]="WAITING FOR INPUT";
    SDL_Window *w=NULL; SDL_Renderer *r=NULL; SDL_Joystick *pad=NULL;
    for(int i=1;i<argc;i++) {
        if(!strcmp(argv[i],"--frames")&&i+1<argc) limit=atoi(argv[++i]);
        else if(!strcmp(argv[i],"--data")&&i+1<argc) root=argv[++i];
        else if(!strcmp(argv[i],"--snapshot")&&i+1<argc) snapshot=argv[++i];
    }
#ifdef OPENTS_PS4
    mkdir("/data/opents-ps4",0777);
    snprintf(logpath,sizeof(logpath),"/data/opents-ps4/boot.log");
#else
    snprintf(logpath,sizeof(logpath),"boot.log");
#endif
    ot_log_init();
    ot_log_stage("BOOT_DIAGNOSTIC_MAIN");
    logfile=fopen(logpath,"a");
#ifdef OPENTS_PORTMASTER
    report("OpenTS-PS4 0.4 controls test; waiting for game data; log_file=%s writable=%d",logpath,logfile!=NULL);
#else
    report("OpenTS-PS4 0.1 boot test; engine not linked; log_file=%s writable=%d",logpath,logfile!=NULL);
#endif
    if(root) { data=ot_data_probe(root); report("DATA root=%s mask=%u",root,data); }
    else {
        const char *paths[]={"/data/opents-ps4/data","/mnt/usb0/opents-ps4/data","/mnt/usb1/opents-ps4/data","/app0/data"};
        for(unsigned i=0;i<sizeof(paths)/sizeof(paths[0]);i++) {
            unsigned m=ot_data_probe(paths[i]); report("DATA root=%s mask=%u",paths[i],m);
            if(m==3) { data=m; root=paths[i]; break; }
        }
    }
    SDL_SetMainReady();
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK|SDL_INIT_GAMECONTROLLER)) {report("SDL_INIT_FAIL %s",SDL_GetError());goto done;}
    SDL_version linked; SDL_GetVersion(&linked); report("SDL linked=%d.%d.%d driver=%s",linked.major,linked.minor,linked.patch,SDL_GetCurrentVideoDriver());
    SDL_DisplayMode mode; int width=1920,height=1080;
    if(!SDL_GetCurrentDisplayMode(0,&mode)&&mode.w>0&&mode.h>0) {width=mode.w;height=mode.h;report("DISPLAY %dx%d hz=%d",width,height,mode.refresh_rate);}
    w=SDL_CreateWindow("OpenTS-PS4 boot test",SDL_WINDOWPOS_UNDEFINED,SDL_WINDOWPOS_UNDEFINED,width,height,0);
    if(!w) {report("WINDOW_FAIL %s",SDL_GetError());goto done;}
    SDL_Surface *surface=SDL_GetWindowSurface(w);
    if(!surface) {report("SURFACE_FAIL %s",SDL_GetError());goto done;}
    r=SDL_CreateSoftwareRenderer(surface);
    if(!r) {report("RENDERER_FAIL %s",SDL_GetError());goto done;}
    OT_Rect fit=ot_fit(surface->w,surface->h,960,540);
    report("SCALING output=%dx%d logical=960x540 dest=%d,%d %dx%d",surface->w,surface->h,fit.x,fit.y,fit.w,fit.h);
    SDL_RenderSetLogicalSize(r,960,540); pad=open_pad();
    while(!quit && (!limit||frames<limit)) {
        SDL_Event e;
        while(SDL_PollEvent(&e)) {
            if(e.type==SDL_QUIT||(e.type==SDL_KEYDOWN&&e.key.keysym.sym==SDLK_ESCAPE)) quit=1;
            if(e.type==SDL_JOYDEVICEADDED&&!pad) pad=open_pad();
            if(e.type==SDL_JOYDEVICEREMOVED&&pad&&e.jdevice.which==SDL_JoystickInstanceID(pad)) {
                report("PAD disconnected");
                if(mapped_pad) {SDL_GameControllerClose(mapped_pad);mapped_pad=NULL;}
                SDL_JoystickClose(pad);pad=NULL;
            }
            if(e.type==SDL_JOYBUTTONDOWN||e.type==SDL_JOYBUTTONUP) {
                snprintf(last,sizeof(last),"BUTTON %u %s",e.jbutton.button,e.jbutton.state?"DOWN":"UP");report("INPUT %s",last);buttons++;
            }
            if(e.type==SDL_JOYAXISMOTION&&abs(e.jaxis.value)>8000)
                snprintf(last,sizeof(last),"AXIS %u VALUE %d",e.jaxis.axis,e.jaxis.value);
            if(e.type==SDL_CONTROLLERBUTTONDOWN&&e.cbutton.button==SDL_CONTROLLER_BUTTON_START) quit=1;
        }
        SDL_SetRenderDrawColor(r,12,20,30,255);SDL_RenderClear(r);
        SDL_SetRenderDrawColor(r,45,95,120,255);
        SDL_Rect edge={8,8,944,524};SDL_RenderDrawRect(r,&edge);
#ifdef OPENTS_PORTMASTER
        label(r,40,40,"OPENTS-PS4 0.4 GAME DATA REQUIRED");
#else
        label(r,40,40,"OPENTS-PS4 0.1 BOOT TEST");
#endif
        label(r,40,80,"GRAPHICS: SDL2 SOFTWARE RENDERER");
        char line[80];snprintf(line,sizeof(line),"OUTPUT: %d X %d",surface->w,surface->h);label(r,40,110,line);
        label(r,40,140,"SCALING: 960 X 540 ASPECT FIT");
        label(r,40,180,pad?"PAD: CONNECTED - SEE LOG FOR ID":"PAD: WAITING - CONNECT DUALSHOCK 4");
        label(r,40,210,last);
        label(r,40,250,data==3?"DATA: CANDIDATE FILES FOUND":"DATA: TIBSUN.MIX / LOCAL.MIX MISSING");
        label(r,40,280,"DATA CHECK IS NOT ARCHIVE VALIDATION");
        label(r,40,330,logfile?"LOG: WRITING BOOT.LOG":"LOG: FILE UNAVAILABLE - STDOUT ONLY");
#ifdef OPENTS_PORTMASTER
        label(r,40,370,"ENGINE: WAITING FOR COMPLETE GAME DATA");
#else
        label(r,40,370,"ENGINE GAMEPLAY AND AUDIO NOT LINKED");
#endif
        label(r,40,410,"OPTIONS IF MAPPED / ESC TO EXIT");
        snprintf(line,sizeof(line),"FRAME: %d INPUT EVENTS: %u",frames,buttons);label(r,40,460,line);
        SDL_RenderPresent(r);
        if(SDL_UpdateWindowSurface(w)) {report("PRESENT_FAIL %s",SDL_GetError());goto done;}
        frames++;SDL_Delay(16);
    }
    if(snapshot&&SDL_SaveBMP(surface,snapshot)) {report("SNAPSHOT_FAIL %s",SDL_GetError());goto done;}
    report("BOOT_TEST_COMPLETE frames=%d input_events=%u data_mask=%u",frames,buttons,data);rc=0;
done:
    if(mapped_pad) SDL_GameControllerClose(mapped_pad);
    if(pad) SDL_JoystickClose(pad);
    if(r) SDL_DestroyRenderer(r);
    if(w) SDL_DestroyWindow(w);
    SDL_Quit();if(logfile) fclose(logfile);return rc;
}
