/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "pad_input.h"
#include <cstdio>
#include <algorithm>
#ifndef OPENTS_PS4_HOST_TEST
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#endif
namespace {
PS4PadRaw current;
bool was_connected=false;
#ifndef OPENTS_PS4_HOST_TEST
int handle=-1;
bool owns_handle=false;
Uint32 next_open=0;
void FindPad() {
    int32_t user=-1;
    int result=sceUserServiceGetInitialUser(&user);
    if(result<0) {std::fprintf(stderr,"PS4_PAD_USER_FAILED code=0x%x\n",unsigned(result));return;}
    handle=scePadGetHandle(user,ORBIS_PAD_PORT_TYPE_STANDARD,0);
    if(handle<=0) {handle=scePadOpen(user,ORBIS_PAD_PORT_TYPE_STANDARD,0,nullptr);owns_handle=handle>0;}
    std::fprintf(stderr,"PS4_PAD_OPEN user=%d handle=%d owned=%d\n",user,handle,owns_handle);
}
#endif
}
PS4PadState PS4_Pad_Decode(PS4PadRaw const &raw) {
    PS4PadState state;state.connected=raw.connected;
    if(!state.connected) return state;
    state.fingers=raw.fingers;std::copy_n(raw.touch,2,state.touch);
    // SDK OrbisPadButton constants. Kept numeric here so the same decoder is
    // covered by host tests without needing console headers/libraries.
    static const struct {uint32_t mask; SDL_GameControllerButton button;} mapping[]={
        {0x4000,SDL_CONTROLLER_BUTTON_A},{0x2000,SDL_CONTROLLER_BUTTON_B},
        {0x8000,SDL_CONTROLLER_BUTTON_X},{0x1000,SDL_CONTROLLER_BUTTON_Y},
        {0x0400,SDL_CONTROLLER_BUTTON_LEFTSHOULDER},{0x0800,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER},
        {0x0008,SDL_CONTROLLER_BUTTON_START},{0x0002,SDL_CONTROLLER_BUTTON_LEFTSTICK},
        {0x0004,SDL_CONTROLLER_BUTTON_RIGHTSTICK},{0x0010,SDL_CONTROLLER_BUTTON_DPAD_UP},
        {0x0040,SDL_CONTROLLER_BUTTON_DPAD_DOWN},{0x0080,SDL_CONTROLLER_BUTTON_DPAD_LEFT},
        {0x0020,SDL_CONTROLLER_BUTTON_DPAD_RIGHT},
        // SDK SDL version predates SDL_CONTROLLER_BUTTON_TOUCHPAD. Map its
        // physical click to BACK, which is the engine's groups action.
        {0x100000,SDL_CONTROLLER_BUTTON_BACK}
    };
    for(auto const &bind:mapping) state.buttons[bind.button]=(raw.buttons&bind.mask)!=0;
    auto axis=[](uint8_t value)->Sint16 {int delta=int(value)-128;return Sint16(delta<0?delta*256:delta*32767/127);};
    state.axes[SDL_CONTROLLER_AXIS_LEFTX]=axis(raw.lx);
    state.axes[SDL_CONTROLLER_AXIS_LEFTY]=axis(raw.ly);
    state.axes[SDL_CONTROLLER_AXIS_RIGHTX]=axis(raw.rx);
    state.axes[SDL_CONTROLLER_AXIS_RIGHTY]=axis(raw.ry);
    state.axes[SDL_CONTROLLER_AXIS_TRIGGERLEFT]=Sint16(raw.l2*32767/255);
    state.axes[SDL_CONTROLLER_AXIS_TRIGGERRIGHT]=Sint16(raw.r2*32767/255);
    return state;
}
void PS4_Pad_Open() {
#ifndef OPENTS_PS4_HOST_TEST
    int result=sceUserServiceInitialize(nullptr);
    if(result<0&&uint32_t(result)!=ORBIS_USER_SERVICE_ERROR_ALREADY_INITIALIZED)
        std::fprintf(stderr,"PS4_PAD_USER_INIT_FAILED code=0x%x\n",unsigned(result));
    result=scePadInit();
    std::fprintf(stderr,"PS4_PAD_INIT code=0x%x transport=direct-orbis\n",unsigned(result));
    FindPad();
#else
    std::fprintf(stderr,"PS4_PAD_INIT transport=host-raw-fixture physical=0\n");
#endif
}
PS4PadState PS4_Pad_Poll() {
#ifndef OPENTS_PS4_HOST_TEST
    if(handle<=0&&Sint32(SDL_GetTicks()-next_open)>=0) {next_open=SDL_GetTicks()+2000;FindPad();}
    OrbisPadData data{};
    int result=handle>0?scePadReadState(handle,&data):-1;
    current={};
    if(result<0&&handle>0) {
        std::fprintf(stderr,"PS4_PAD_READ_FAILED code=0x%x; releasing input and retrying\n",unsigned(result));
        if(owns_handle) scePadClose(handle);
        handle=-1;owns_handle=false;next_open=SDL_GetTicks()+2000;
    }
    if(result==0&&data.connected) {
        current.buttons=data.buttons;current.lx=data.leftStick.x;current.ly=data.leftStick.y;
        current.rx=data.rightStick.x;current.ry=data.rightStick.y;
        current.l2=data.analogButtons.l2;current.r2=data.analogButtons.r2;current.connected=true;
        current.fingers=std::min(int(data.touch.fingers),2);
        for(int i=0;i<current.fingers;i++)current.touch[i]={data.touch.touch[i].x,data.touch.touch[i].y,data.touch.touch[i].finger};
    }
    // Retain a disconnected valid handle: reading the same user's handle
    // resumes on reconnect. Read failures release input immediately.
#endif
    if(current.connected!=was_connected) {
        was_connected=current.connected;
        std::fprintf(stderr,"PS4_PAD_CONNECTION connected=%d\n",was_connected);
    }
    return PS4_Pad_Decode(current);
}
void PS4_Pad_Close() {
#ifndef OPENTS_PS4_HOST_TEST
    if(handle>0&&owns_handle) scePadClose(handle);
    handle=-1;owns_handle=false;
#endif
    current={};was_connected=false;
}
#ifdef OPENTS_PS4_HOST_TEST
void PS4_Pad_Host_Set(PS4PadRaw const &raw) {current=raw;}
#endif
