/* SPDX-License-Identifier: GPL-3.0-or-later */
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include "pad_input.h"
#include "../../src/logging.h"
#include "../../src/debug_draw.h"

static SDL_atomic_t tone;
static float phase;
static void audio(void *, Uint8 *bytes, int length) {
    float *out=reinterpret_cast<float *>(bytes);
    bool on=SDL_AtomicGet(&tone)!=0;
    for(int n=0;n<length/int(sizeof(float))/2;n++) {
        float sample=on?0.04f*std::sin(phase):0;
        phase+=6.283185307f*440.0f/48000.0f;
        if(phase>6.283185307f) phase-=6.283185307f;
        *out++=sample;*out++=sample;
    }
}
int main(int argc,char **argv) {
    ot_log_init();ot_log_stage("STARTUP_CHECK_MAIN_NO_ENGINE");
    int limit=0;
    const char *snapshot=nullptr;
#ifdef OPENTS_PS4_HOST_TEST
    for(int i=1;i<argc;i++) {
        if(!strcmp(argv[i],"--frames")&&i+1<argc) limit=atoi(argv[++i]);
        if(!strcmp(argv[i],"--snapshot")&&i+1<argc) snapshot=argv[++i];
    }
#else
    (void)argc;(void)argv;
#endif
    SDL_SetMainReady();ot_log_stage("STARTUP_CHECK_VIDEO_INIT");
    if(SDL_Init(SDL_INIT_VIDEO)) {fprintf(stderr,"VIDEO_FAIL %s\n",SDL_GetError());return 1;}
    SDL_DisplayMode mode{};int width=1920,height=1080;
    if(!SDL_GetCurrentDisplayMode(0,&mode)&&mode.w>0&&mode.h>0) {width=mode.w;height=mode.h;}
    SDL_Window *window=SDL_CreateWindow("OpenTS PS4 Startup Check",0,0,width,height,0);
    if(!window) {fprintf(stderr,"WINDOW_FAIL %s\n",SDL_GetError());SDL_Quit();return 1;}
    SDL_Surface *surface=SDL_GetWindowSurface(window);
    SDL_Renderer *renderer=surface?SDL_CreateSoftwareRenderer(surface):nullptr;
    if(!renderer) {fprintf(stderr,"RENDERER_FAIL %s\n",SDL_GetError());SDL_DestroyWindow(window);SDL_Quit();return 1;}
    SDL_RenderSetLogicalSize(renderer,960,540);
    ot_log_stage("STARTUP_CHECK_VIDEO_READY");
    int stage=0,frames=0;bool quit=false,pressed=false;SDL_AudioDeviceID device=0;
    const char *status="VIDEO READY - PAD CHECK NEXT";
    Uint32 started=SDL_GetTicks(),next=started+4000;
    while(!quit&&(!limit||frames<limit)) {
        SDL_Event e;while(SDL_PollEvent(&e)) if(e.type==SDL_QUIT) quit=true;
        if(SDL_GetTicks()>=next) {
            if(stage==0) {status="INITIALIZING PAD";stage=1;next=SDL_GetTicks()+2000;}
            else if(stage==1) {
                ot_log_stage("STARTUP_CHECK_PAD_INIT");PS4_Pad_Open();
                ot_log_stage("STARTUP_CHECK_PAD_READY");status="PAD READY - AUDIO CHECK NEXT";
                stage=2;next=SDL_GetTicks()+4000;
            } else if(stage==2) {status="INITIALIZING AUDIO";stage=3;next=SDL_GetTicks()+2000;}
            else if(stage==3) {
                ot_log_stage("STARTUP_CHECK_AUDIO_INIT");
#ifndef OPENTS_PS4_HOST_TEST
                SDL_setenv("SDL_AUDIODRIVER","ps4",0);
#endif
                if(SDL_InitSubSystem(SDL_INIT_AUDIO)==0) {
                    SDL_AudioSpec requested{};requested.freq=48000;requested.format=AUDIO_F32SYS;
                    requested.channels=2;requested.samples=1024;requested.callback=audio;
                    device=SDL_OpenAudioDevice(nullptr,0,&requested,nullptr,0);
                    if(device) SDL_PauseAudioDevice(device,0);
                }
                fprintf(stderr,"STARTUP_AUDIO device=%u error=%s\n",device,SDL_GetError());
                ot_log_stage(device?"STARTUP_CHECK_AUDIO_READY":"STARTUP_CHECK_AUDIO_FAILED");
                status=device?"READY - CROSS TO TOGGLE QUIET TONE":"AUDIO FAILED - SEE USB LOG";stage=4;
            }
        }
        PS4PadState pad{};
        if(stage>=2) pad=PS4_Pad_Poll();
        bool cross=pad.buttons[SDL_CONTROLLER_BUTTON_A];
        if(cross&&!pressed) {SDL_AtomicSet(&tone,!SDL_AtomicGet(&tone));fprintf(stderr,"STARTUP_TONE enabled=%d\n",SDL_AtomicGet(&tone));}
        pressed=cross;
#ifdef OPENTS_PS4_HOST_TEST
        if(pad.buttons[SDL_CONTROLLER_BUTTON_START]) quit=true;
#else
        if(pad.buttons[SDL_CONTROLLER_BUTTON_START]) {SDL_AtomicSet(&tone,0);status="USE PS MENU TO CLOSE THIS TEST";}
#endif
        SDL_SetRenderDrawColor(renderer,12,25,35,255);SDL_RenderClear(renderer);
        label(renderer,30,35,"OPENTS PS4 STARTUP CHECK - NO GAME DATA NEEDED");
        label(renderer,30,90,status);
        label(renderer,30,145,pad.connected?"PAD CONNECTED":"PAD NOT CONNECTED OR NOT CHECKED YET");
        char text[100];snprintf(text,sizeof(text),"LEFT STICK %d %d",pad.axes[0],pad.axes[1]);label(renderer,30,180,text);
        label(renderer,30,235,"LOGS: USB / OPENTS-PS4 / LOGS");
        label(renderer,30,270,"USE PS MENU TO CLOSE THIS TEST");
        label(renderer,30,330,"GAME DATA: USB / OPENTS-PS4 / DATA");
        label(renderer,30,365,"TIBSUN.MIX AND LOCAL.MIX DIRECTLY INSIDE DATA");
#ifdef OPENTS_PS4_HOST_TEST
        label(renderer,30,430,"LOCAL HOST CHECK - NO PHYSICAL PAD TEST");
#endif
        SDL_RenderPresent(renderer);SDL_UpdateWindowSurface(window);frames++;SDL_Delay(16);
    }
    if(snapshot) SDL_SaveBMP(surface,snapshot);
    if(device) SDL_CloseAudioDevice(device);
    if(stage>=2) PS4_Pad_Close();
    SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();ot_log_stage("STARTUP_CHECK_EXIT");return 0;
}
