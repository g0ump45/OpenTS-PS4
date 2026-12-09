/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
int __wrap_SDL_GetRendererOutputSize(SDL_Renderer *renderer, int *w, int *h) {
    (void)renderer; (void)w; (void)h;
    fputs("FAIL forbidden renderer output-size query in PS4 surface path\n", stderr);
    abort();
}
