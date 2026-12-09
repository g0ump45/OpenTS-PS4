/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef OPENTS_PS4_FAST_SCALE_H
#define OPENTS_PS4_FAST_SCALE_H
#include <SDL.h>
#ifdef __cplusplus
extern "C" {
#endif
struct PS4FastScaler;
/* Call only for validated RGB565 input and 32-bit SDL output. Slots cache main/zoom maps. */
int PS4_FastScale(struct PS4FastScaler **state, int slot, const void *pixels, int pitch, int width, int height,
    SDL_Rect source, SDL_Surface *output, SDL_Rect destination);
void PS4_FreeScaler(struct PS4FastScaler *state);
#ifdef __cplusplus
}
#endif
#endif
