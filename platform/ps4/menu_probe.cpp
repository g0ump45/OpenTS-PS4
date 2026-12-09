/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "menu_probe.h"
#include "gameplay_probe.h"
#include "controller_probe.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
static bool active=false;
static unsigned frames=0;
static unsigned menus=0;
static char title[128]{};
void OTPS4_Menu_Entered(char const *name) {
    PS4_Controller_Menu_Observed(name);
    active=true;frames=0;++menus;std::snprintf(title,sizeof(title),"%s",name);std::fprintf(stderr,"PS4_MENU_ENTERED %s\n",name);
}
void OTPS4_Frame_Presented(SDL_Window *window) {
    PS4_Game_Frame_Presented(window);
    if(!active) return;
    ++frames;
    if(frames==1) std::fprintf(stderr,"PS4_MENU_FRAME_PRESENTED\n");
#ifdef OPENTS_PS4_HOST_TEST
    const char *limit=SDL_getenv("OPENTS_PS4_MENU_TEST_FRAMES");
    if(limit&&frames==unsigned(std::atoi(limit))) {
        const char *play=SDL_getenv("OPENTS_PS4_AUTOPLAY");
        if(play) {
            if(std::strcmp(play,"lan-host")==0&&std::strcmp(title,"LAN Match")==0){
                if(const char *path=SDL_getenv("OPENTS_PS4_SNAPSHOT")) {
                    auto surface=SDL_GetWindowSurface(window);std::fprintf(stderr,"PS4_HOST_LAN_SNAPSHOT result=%d\n",surface?SDL_SaveBMP(surface,path):-1);
                }
                SDL_Event quit{};quit.type=SDL_QUIT;SDL_PushEvent(&quit);
                std::fprintf(stderr,"PS4_HOST_LAN_MENU_CHECK hosted lobby displayed\n");return;
            }
            int x=320,y=200;
            if(menus==1) {x=160;y=240;}
            else if(menus==2) {y=std::strncmp(play,"lan-",4)==0?260:std::strcmp(play,"skirmish")==0?347:200;}
            else if(std::strncmp(play,"lan-",4)==0&&(std::strcmp(title,"Local Wi-Fi")==0||std::strcmp(title,"Internet Multiplayer")==0)) {y=std::strcmp(play,"lan-pair-guest")==0?245:200;}
            else if(SDL_getenv("OPENTS_PS4_RELAY_PAIR")&&std::strcmp(title,"Lobby Visibility")==0) {y=195;}
            else if(SDL_getenv("OPENTS_PS4_RELAY_PAIR")&&std::strcmp(title,"Public Rooms")==0) {return;}
            else if(std::strcmp(title,"New Campaign")==0) {y=100;}
            else if(std::strcmp(title,"Difficulty")==0) {y=195;}
            else if(std::strcmp(title,"Skirmish")==0) {x=217;y=405;}
            else if(std::strncmp(play,"lan-pair",8)==0&&std::strcmp(title,"LAN Match")==0){return;}
            else {std::fprintf(stderr,"PS4_AUTOPLAY_UNEXPECTED menu=%s serial=%u\n",title,menus);return;}
            if(SDL_getenv("OPENTS_PS4_CONTROLLER_TEST")) {PS4_Controller_Menu_Target(x,y);return;}
            int width=0,height=0;SDL_GetWindowSize(window,&width,&height);
            x=x*width/640;y=y*height/480;SDL_WarpMouseInWindow(window,x,y);
            SDL_Event motion{};motion.type=SDL_MOUSEMOTION;motion.motion.windowID=SDL_GetWindowID(window);motion.motion.x=x;motion.motion.y=y;SDL_PushEvent(&motion);
            SDL_Event down{};down.type=SDL_MOUSEBUTTONDOWN;down.button.windowID=SDL_GetWindowID(window);down.button.button=SDL_BUTTON_LEFT;down.button.state=SDL_PRESSED;down.button.x=x;down.button.y=y;SDL_PushEvent(&down);
            down.type=SDL_MOUSEBUTTONUP;down.button.state=SDL_RELEASED;SDL_PushEvent(&down);
            std::fprintf(stderr,"PS4_AUTOPLAY_CLICK menu=%s serial=%u x=%d y=%d\n",title,menus,x,y);return;
        }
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
