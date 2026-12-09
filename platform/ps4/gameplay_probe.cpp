/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "always.h"
#include "gameplay_probe.h"
#include "audio_sdl.h"
#include "controller_probe.h"
#include "globals.h"
#include "scenario.h"
#include "session.h"
#include "unit.h"
#include "building.h"
#ifdef OPENTS_PS4_HOST_TEST
#include "house.h"
#include "keyboard.h"
#include "_keyboar.h"
#endif
#include <SDL.h>
#include <cstdio>
#include <cstdlib>
static bool active=false;
static bool captured=false;
static unsigned last_report=0;
void PS4_Game_Tick() {
    if(!ScenarioActive||!TacticalActive) return;
    PS4_Controller_Game_Tick();
#ifdef OPENTS_PS4_HOST_TEST
    if(Frame==10&&SDL_getenv("OPENTS_PS4_SCORE_TEST")&&PlayerPtr){Scen->IsSkipScore=false;PlayerPtr->Flag_To_Win(true);PlayerPtr->BorrowedTime=0;std::fprintf(stderr,"PS4_HOST_SCORE_VICTORY_REQUEST frame=10\n");}
#endif
    if(!active||Frame==1) {
        active=true;captured=false;last_report=0;PS4_Audio_Gameplay_Begin();
        std::fprintf(stderr,"PS4_GAMEPLAY_START scenario=%s type=%d units=%d buildings=%d\n",Scen->ScenarioName,int(Session.Type),Units.Count(),Buildings.Count());
    }
    if(unsigned(Frame)>=last_report+100) {last_report=Frame;std::fprintf(stderr,"PS4_GAMEPLAY_TICK frame=%d units=%d buildings=%d\n",Frame,Units.Count(),Buildings.Count());}
}
void PS4_Game_Frame_Presented(SDL_Window *window) {
    if(!active||captured||!ScenarioActive||!TacticalActive) return;
#ifdef OPENTS_PS4_HOST_TEST
    const char *text=SDL_getenv("OPENTS_PS4_GAME_TEST_FRAMES");
    if(text&&Frame>=std::atoi(text)&&PS4_Controller_Test_Ready()) {
        if(const char *ack=SDL_getenv("OPENTS_PS4_LAN_PAIR_ACK")){
            if(FILE *f=std::fopen(ack,"wb")){std::fputs("ready",f);std::fclose(f);}
            const char *peer=SDL_getenv("OPENTS_PS4_LAN_PAIR_PEER_ACK");
            FILE *f=peer?std::fopen(peer,"rb"):nullptr;if(!f)return;std::fclose(f);
        }
        const char *path=SDL_getenv("OPENTS_PS4_GAME_SNAPSHOT");
        SDL_Surface *surface=SDL_GetWindowSurface(window);
        if(path&&surface) std::fprintf(stderr,"PS4_HOST_GAME_SNAPSHOT result=%d\n",SDL_SaveBMP(surface,path));
        std::fprintf(stderr,"PS4_HOST_GAME_CHECK frame=%d scenario=%s type=%d\n",Frame,Scen->ScenarioName,int(Session.Type));
        SDL_Event quit{};quit.type=SDL_QUIT;SDL_PushEvent(&quit);captured=true;
    }
#else
    (void)window;
#endif
}

#ifdef OPENTS_PS4_HOST_TEST
void PS4_Score_Test_Frame(){
 if(!SDL_getenv("OPENTS_PS4_SCORE_TEST"))return;
 static unsigned draws=0,moves=0;static Uint32 begin=0;static int x=0,y=0;
 auto p=Keyboard->Get_Mouse_Position();if(!draws){begin=SDL_GetTicks();x=p.X;y=p.Y;}else if(p.X!=x||p.Y!=y)++moves;
 if(++draws==30){Uint32 elapsed=SDL_GetTicks()-begin;
  if(auto path=SDL_getenv("OPENTS_PS4_SCORE_SNAPSHOT"))if(auto w=SDL_GetWindowFromID(1))if(auto s=SDL_GetWindowSurface(w))SDL_SaveBMP(s,path);
  std::fprintf(stderr,"PS4_HOST_SCORE_IDLE_CHECK draws=%u elapsed_ms=%u pointer_moves=%u\n",draws,elapsed,moves);std::fflush(stderr);
  std::_Exit(moves==0&&elapsed>=100&&elapsed<5000?0:74);
 }
}
#endif
