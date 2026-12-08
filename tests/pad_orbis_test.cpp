/* SPDX-License-Identifier: GPL-3.0-or-later */
#undef NDEBUG
#include "pad_input.h"
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <cassert>
#include <cstdio>
namespace {int opens=0,closes=0,initializes=0;bool borrowed=false;int read_result=0;OrbisPadData sample{};}
extern "C" {
int32_t sceUserServiceInitialize(void*) {return 0;}
int32_t sceUserServiceGetInitialUser(int32_t *user) {*user=42;return 0;}
int32_t scePadInit() {++initializes;return 0;}
int32_t scePadGetHandle(int32_t user,uint32_t type,uint32_t index) {assert(user==42&&type==0&&index==0);return borrowed?7:-1;}
int32_t scePadOpen(int32_t user,int32_t type,int32_t index,void*) {assert(user==42&&type==0&&index==0);++opens;return 7;}
int32_t scePadReadState(int32_t handle,OrbisPadData *data) {assert(handle==7);*data=sample;return read_result;}
int32_t scePadClose(int32_t handle) {assert(handle==7);++closes;return 0;}
}
int main() {
    PS4_Pad_Open();assert(initializes==1&&opens==1);
    sample.connected=1;sample.leftStick={128,128};sample.rightStick={255,0};sample.buttons=ORBIS_PAD_BUTTON_CROSS;
    auto state=PS4_Pad_Poll();assert(state.connected&&state.buttons[SDL_CONTROLLER_BUTTON_A]);
    assert(state.axes[SDL_CONTROLLER_AXIS_RIGHTX]==32767&&state.axes[SDL_CONTROLLER_AXIS_RIGHTY]==-32768);
    sample.rightStick={128,128};sample.buttons=0;state=PS4_Pad_Poll();
    assert(state.axes[SDL_CONTROLLER_AXIS_RIGHTX]==0&&state.axes[SDL_CONTROLLER_AXIS_RIGHTY]==0);
    sample.connected=0;state=PS4_Pad_Poll();assert(!state.connected&&closes==0);
    sample.connected=1;state=PS4_Pad_Poll();assert(state.connected&&opens==1);
    read_result=-1;state=PS4_Pad_Poll();assert(!state.connected&&closes==1);
    read_result=0;SDL_Delay(2050);state=PS4_Pad_Poll();assert(state.connected&&opens==2);
    PS4_Pad_Close();assert(closes==2); // one close per owned handle
    borrowed=true;read_result=0;PS4_Pad_Open();state=PS4_Pad_Poll();assert(state.connected);
    PS4_Pad_Close();assert(closes==2); // never close someone else's handle
    assert(opens==2);
    std::puts("PASS direct Orbis transport: right-stick axes, recenter, reconnect, read failure, handle ownership");
}
