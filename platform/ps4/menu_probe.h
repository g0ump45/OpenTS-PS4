/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <SDL.h>
#ifdef __cplusplus
extern "C" {
#endif
void OTPS4_Menu_Entered(char const *name);
void OTPS4_Frame_Presented(SDL_Window *window);
#ifdef __cplusplus
}
#endif
