/* SPDX-License-Identifier: GPL-3.0-or-later */
#undef NDEBUG
#include "audio/audiodevice.h"
#include <SDL.h>
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
#include <cstring>
struct State {std::atomic<unsigned> Calls{0};unsigned Phase=0;};
static void Render(void *context,float *out,unsigned frames) {
    auto &state=*static_cast<State *>(context);
    for(unsigned i=0;i<frames;++i) {float v=0.5f*std::sin(6.28318530718f*440*(state.Phase++%48000)/48000.0f);out[i*2]=v;out[i*2+1]=-v;}
    if(frames>=2) {out[0]=std::numeric_limits<float>::quiet_NaN();out[1]=std::numeric_limits<float>::infinity();out[2]=2.0f;out[3]=-2.0f;}
    ++state.Calls;
}
int main(int argc,char **argv) {
    if(argc>1&&std::strcmp(argv[1],"--expect-open-failure")==0) {
        SDL_SetMainReady();assert(SDL_Init(0)==0);State state;auto device=Audio_Create_Miniaudio_Device();
        assert(!device->Open(48000,2,Render,&state));assert(!device->Is_Open());device->Close();SDL_Quit();
        std::puts("PASS unavailable audio driver fails cleanly");return 0;
    }
    SDL_SetMainReady();assert(SDL_Init(SDL_INIT_AUDIO)==0);
    auto device=Audio_Create_Miniaudio_Device();assert(device);State state;
    assert(!device->Open(44100,2,Render,&state));assert(!device->Is_Open());
    assert(!device->Open(48000,1,Render,&state));assert(!device->Open(48000,2,nullptr,&state));
    assert(device->Open(48000,2,Render,&state));assert(device->Rate()==48000&&device->Channels()==2);
    assert(!device->Is_Running());assert(device->Start());SDL_Delay(180);assert(state.Calls>2);
    device->Stop();unsigned paused=state.Calls;SDL_Delay(100);assert(state.Calls==paused);assert(!device->Is_Running());
    assert(device->Start());SDL_Delay(100);assert(state.Calls>paused);device->Close();assert(!device->Is_Open());
    assert(device->Open(48000,2,Render,&state));assert(device->Start());SDL_Delay(80);device->Close();
    SDL_Quit();std::puts("PASS SDL audio validation, callbacks, pause/resume, close/reopen");
}
