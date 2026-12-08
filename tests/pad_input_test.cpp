/* SPDX-License-Identifier: GPL-3.0-or-later */
#undef NDEBUG
#include "pad_input.h"
#include <cassert>
#include <cstdio>
int main() {
    PS4PadRaw raw;raw.connected=true;
    auto state=PS4_Pad_Decode(raw);
    for(auto value:state.axes) assert(value==0);
    for(auto down:state.buttons) assert(!down);
    struct Bind {uint32_t mask;SDL_GameControllerButton button;} const binds[]={
        {0x4000,SDL_CONTROLLER_BUTTON_A},{0x2000,SDL_CONTROLLER_BUTTON_B},
        {0x8000,SDL_CONTROLLER_BUTTON_X},{0x1000,SDL_CONTROLLER_BUTTON_Y},
        {0x0400,SDL_CONTROLLER_BUTTON_LEFTSHOULDER},{0x0800,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER},
        {0x0008,SDL_CONTROLLER_BUTTON_START},{0x0002,SDL_CONTROLLER_BUTTON_LEFTSTICK},
        {0x0004,SDL_CONTROLLER_BUTTON_RIGHTSTICK},{0x0010,SDL_CONTROLLER_BUTTON_DPAD_UP},
        {0x0040,SDL_CONTROLLER_BUTTON_DPAD_DOWN},{0x0080,SDL_CONTROLLER_BUTTON_DPAD_LEFT},
        {0x0020,SDL_CONTROLLER_BUTTON_DPAD_RIGHT},{0x100000,SDL_CONTROLLER_BUTTON_BACK}
    };
    for(auto bind:binds) {
        raw.buttons=bind.mask;state=PS4_Pad_Decode(raw);
        for(int i=0;i<SDL_CONTROLLER_BUTTON_MAX;++i) assert(state.buttons[i]==(i==bind.button));
    }
    raw.buttons=0;raw.lx=0;raw.ly=255;raw.rx=255;raw.ry=0;raw.l2=255;raw.r2=128;
    state=PS4_Pad_Decode(raw);
    assert(state.axes[SDL_CONTROLLER_AXIS_LEFTX]==-32768);
    assert(state.axes[SDL_CONTROLLER_AXIS_LEFTY]==32767);
    assert(state.axes[SDL_CONTROLLER_AXIS_RIGHTX]==32767);
    assert(state.axes[SDL_CONTROLLER_AXIS_RIGHTY]==-32768);
    assert(state.axes[SDL_CONTROLLER_AXIS_TRIGGERLEFT]==32767);
    assert(state.axes[SDL_CONTROLLER_AXIS_TRIGGERRIGHT]>16000);
    raw={};raw.connected=true;state=PS4_Pad_Decode(raw);
    for(auto value:state.axes) assert(value==0); // no stale deflection after recenter
    raw.buttons=0xffffffff;raw.lx=255;raw.connected=false;state=PS4_Pad_Decode(raw);
    for(auto value:state.axes) assert(value==0);
    for(auto down:state.buttons) assert(!down);
    PS4_Pad_Open();PS4_Pad_Host_Set(raw);assert(!PS4_Pad_Poll().connected);
    raw.connected=true;PS4_Pad_Host_Set(raw);assert(PS4_Pad_Poll().connected);
    PS4_Pad_Close();assert(!PS4_Pad_Poll().connected);
    std::puts("PASS raw DS4 buttons, signed axes, right stick, triggers, neutral reset and disconnect");
}
