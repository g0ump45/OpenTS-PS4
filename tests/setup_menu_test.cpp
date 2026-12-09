/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "menu.h"
#include "setup.h"
#include <SDL.h>
#include <cassert>
#include <thread>
#include <cstdio>
int main(int argc,char**argv){
 if(argc!=3&&argc!=4)return 2;bool core=argc==4&&std::string(argv[3])=="core",zip=argc==4&&!core;std::string dest=argv[2];
 SDL_setenv("SDL_VIDEODRIVER","dummy",1);SDL_setenv("OPENTS_PS4_SETUP_ROOT",argv[1],1);
#ifdef OPENTS_PS4_VIDEO_TEST
 if(SDL_Init(SDL_INIT_VIDEO))return 1;
#endif
 std::thread input([zip,core,dest]{
  SDL_Delay(1000);
  // Language English -> Spanish, then choose a folder, storage, use this folder.
  std::vector<SDL_Keycode> keys=core?std::vector<SDL_Keycode>{SDLK_DOWN,SDLK_RETURN,SDLK_RETURN}:zip?std::vector<SDL_Keycode>{SDLK_RETURN,SDLK_DOWN,SDLK_RETURN,SDLK_DOWN,SDLK_RETURN,SDLK_DOWN,SDLK_DOWN,SDLK_DOWN,SDLK_RETURN,SDLK_RETURN,SDLK_DOWN,SDLK_RETURN}:std::vector<SDL_Keycode>{SDLK_RETURN,SDLK_DOWN,SDLK_DOWN,SDLK_RETURN,SDLK_RETURN,SDLK_RETURN};
  for(auto key:keys){SDL_Event e{};e.type=SDL_KEYDOWN;e.key.keysym.sym=key;SDL_PushEvent(&e);SDL_Delay(250);}
  for(int i=0;i<1800;i++){FILE*f=fopen((dest+"/.opents-game-language").c_str(),"rb");if(f){fclose(f);break;}SDL_Delay(100);}
  SDL_Delay(500);SDL_Event e{};e.type=SDL_KEYDOWN;e.key.keysym.sym=SDLK_RETURN;SDL_PushEvent(&e);
 });
 bool complete=otsetup::run_menu(argv[2],"USB/opents-ps4/logs/opents-ps4.log");input.join();
 if(!complete||!otsetup::ready(argv[2])){fprintf(stderr,"Menu result complete=%d ready=%d\n",complete,otsetup::ready(argv[2]));return 1;}
 FILE*f=fopen((std::string(argv[2])+"/.opents-game-language").c_str(),"rb");if(!f)return 1;char language[8]{};fgets(language,sizeof(language),f);fclose(f);if(std::string(language)!=(core?"en\n":"es\n")){fprintf(stderr,"Wrong installed language: %s\n",language);return 1;}
 if(core){puts("PASS actual freeware core packages: download menu, native HTTP API contract, checksums, extraction, install destination and Start Game");return 0;}
 puts(zip?"PASS first-run menu: download confirmation/back, ZIP browser/import, completion and Start Game":"PASS first-run menu: language, folder browser, import, completion and Start Game");
}
