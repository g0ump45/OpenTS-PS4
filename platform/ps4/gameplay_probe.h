/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <SDL.h>
void PS4_Game_Tick();
void PS4_Game_Frame_Presented(SDL_Window *window);

#ifdef OPENTS_PS4_HOST_TEST
void PS4_Score_Test_Frame();
#endif
