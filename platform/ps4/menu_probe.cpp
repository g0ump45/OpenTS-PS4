/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "menu_probe.h"
#include <cstdio>
#include <cstdlib>
static bool active=false;
static unsigned frames=0;
static unsigned menus=0;
void OTPS4_Menu_Entered(char const *name) {
    active=true;frames=0;++menus;std::fprintf(stderr,"PS4_MENU_ENTERED %s\n",name);
}
void OTPS4_Frame_Presented(SDL_Window *window) {
    if(!active) return;
    ++frames;
    if(frames==1) std::fprintf(stderr,"PS4_MENU_FRAME_PRESENTED\n");
#ifdef OPENTS_PS4_HOST_TEST
    const char *limit=SDL_getenv("OPENTS_PS4_MENU_TEST_FRAMES");
    if(limit&&frames==unsigned(std::atoi(limit))) {
        const char *path=SDL_getenv("OPENTS_PS4_SNAPSHOT");
        if(path) {
            SDL_Surface *surface=SDL_GetWindowSurface(window);
            std::fprintf(stderr,"PS4_HOST_SNAPSHOT result=%d\n",surface?SDL_SaveBMP(surface,path):-1);
        }
        if(menus==1&&SDL_getenv("OPENTS_PS4_TEST_SELECT_TS")) {
            int width=0,height=0;SDL_GetWindowSize(window,&width,&height);
            int x=width/4,y=height/2;
            SDL_WarpMouseInWindow(window,x,y);
            SDL_Event motion{};motion.type=SDL_MOUSEMOTION;motion.motion.windowID=SDL_GetWindowID(window);motion.motion.x=x;motion.motion.y=y;SDL_PushEvent(&motion);
            SDL_Event down{};down.type=SDL_MOUSEBUTTONDOWN;down.button.windowID=SDL_GetWindowID(window);down.button.button=SDL_BUTTON_LEFT;down.button.state=SDL_PRESSED;down.button.x=x;down.button.y=y;SDL_PushEvent(&down);
            down.type=SDL_MOUSEBUTTONUP;down.button.state=SDL_RELEASED;SDL_PushEvent(&down);
            std::fprintf(stderr,"PS4_HOST_MENU_SELECTION_QUEUED Tiberian Sun\n");
            return;
        }
        SDL_Event quit{};quit.type=SDL_QUIT;SDL_PushEvent(&quit);
        std::fprintf(stderr,"PS4_HOST_MENU_CHECK frames=%u quit queued\n",frames);
    }
#else
    (void)window;
#endif
}
