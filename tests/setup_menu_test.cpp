/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "menu.h"
#include "setup.h"
#include <SDL.h>
#include <cassert>
#include <thread>
#include <cstdio>
int main(int argc,char**argv){
 if(argc!=3&&argc!=4)return 2;bool zip=argc==4;
 SDL_setenv("SDL_VIDEODRIVER","dummy",1);SDL_setenv("OPENTS_PS4_SETUP_ROOT",argv[1],1);
 std::thread input([zip]{
  SDL_Delay(1000);
  // Language English -> Spanish, then choose a folder, storage, use this folder.
  std::vector<SDL_Keycode> keys=zip?std::vector<SDL_Keycode>{SDLK_RETURN,SDLK_DOWN,SDLK_RETURN,SDLK_DOWN,SDLK_RETURN,SDLK_DOWN,SDLK_DOWN,SDLK_DOWN,SDLK_RETURN,SDLK_RETURN,SDLK_DOWN,SDLK_RETURN}:std::vector<SDL_Keycode>{SDLK_RETURN,SDLK_DOWN,SDLK_DOWN,SDLK_RETURN,SDLK_RETURN,SDLK_RETURN};
  for(auto key:keys){SDL_Event e{};e.type=SDL_KEYDOWN;e.key.keysym.sym=key;SDL_PushEvent(&e);SDL_Delay(250);}
  SDL_Delay(1500);SDL_Event e{};e.type=SDL_KEYDOWN;e.key.keysym.sym=SDLK_RETURN;SDL_PushEvent(&e);
 });
 bool complete=otsetup::run_menu(argv[2],"USB/opents-ps4/logs/opents-ps4.log");input.join();
 if(!complete||!otsetup::ready(argv[2]))return 1;
 FILE*f=fopen((std::string(argv[2])+"/.opents-game-language").c_str(),"rb");if(!f)return 1;char language[8]{};fgets(language,sizeof(language),f);fclose(f);if(std::string(language)!="es\n")return 1;
 puts(zip?"PASS first-run menu: download confirmation/back, ZIP browser/import, completion and Start Game":"PASS first-run menu: language, folder browser, import, completion and Start Game");
}
