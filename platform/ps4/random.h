/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <cstdint>
uint32_t PS4_Random_Word();
struct PS4RandomDevice {uint32_t operator()() const {return PS4_Random_Word();}};
