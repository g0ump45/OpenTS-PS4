/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <SDL.h>
#include <cstdint>
#include "touch_gesture.h"
// Raw Orbis button masks/8-bit sticks. Neutral stick position is 128.
struct PS4PadRaw {
    uint32_t buttons=0;
    uint8_t lx=128,ly=128,rx=128,ry=128,l2=0,r2=0;
    bool connected=false;
    int fingers=0;PS4TouchPoint touch[2]{};
};
struct PS4PadState {
    bool connected=false;
    int fingers=0;PS4TouchPoint touch[2]{};
    bool buttons[SDL_CONTROLLER_BUTTON_MAX]{};
    Sint16 axes[SDL_CONTROLLER_AXIS_MAX]{};
};
PS4PadState PS4_Pad_Decode(PS4PadRaw const &raw);
void PS4_Pad_Open();
PS4PadState PS4_Pad_Poll();
void PS4_Pad_Close();
#ifdef OPENTS_PS4_HOST_TEST
// Deterministic host fixture; never compiled into native builds.
void PS4_Pad_Host_Set(PS4PadRaw const &raw);
#endif
