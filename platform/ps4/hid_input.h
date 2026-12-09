/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <SDL.h>
#include <array>
#include <vector>
struct PS4MouseRecord {
    uint64_t timestamp=0; bool connected=false; uint8_t padding[3]{};
    uint32_t buttons=0; int32_t x=0,y=0,wheel=0,tilt=0; uint8_t reserved[8]{};
};
static_assert(sizeof(PS4MouseRecord)==40);
static_assert(offsetof(PS4MouseRecord,buttons)==12);
struct PS4HIDSample {
    bool keyboard=false; uint32_t modifiers=0;
    std::array<uint16_t,32> keys{}; int count=0;
    std::vector<PS4MouseRecord> mouse;
};
struct PS4HIDFrame {std::vector<SDL_KeyboardEvent> keys;std::vector<PS4MouseRecord> mouse;};
class PS4HIDDecoder {
    std::array<bool,256> held{};
    uint32_t modifiers=0,buttons=0,physicalButtons=0,nextRepeat=0;
    int repeating=0; bool blocked=false;
public:
    PS4HIDFrame Decode(PS4HIDSample const &,bool focused,uint32_t now);
};
void PS4_HID_Open();
PS4HIDFrame PS4_HID_Poll(bool focused);
void PS4_HID_Close();
