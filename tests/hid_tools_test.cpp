/* SPDX-License-Identifier: GPL-3.0-or-later */
#undef NDEBUG
#include "../platform/ps4/hid_input.h"
#include "../platform/ps4/touch_gesture.h"
#include "../platform/ps4/user_tools.h"
#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <cstdio>
#include <string>
namespace fs=std::filesystem;
std::string User_File_Write_Name(char const *name){return std::string("user/")+name;}
std::string Saved_Game_Name(char const *name){fs::create_directories("user/Saved Games");return std::string("user/Saved Games/")+name;}
std::string Read(fs::path const &p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(){
    SDL_Init(SDL_INIT_EVENTS);PS4HIDDecoder decoder;PS4HIDSample s;s.keyboard=true;s.count=1;s.keys[0]=4;s.modifiers=2;
    auto f=decoder.Decode(s,true,0);assert(f.keys.size()==2&&f.keys[0].keysym.sym==SDLK_a&&(f.keys[0].keysym.mod&KMOD_LSHIFT));
    assert(decoder.Decode(s,true,100).keys.empty());assert(decoder.Decode(s,true,450).keys[0].repeat);
    f=decoder.Decode(s,false,500);assert(f.keys.size()==2&&f.keys[0].type==SDL_KEYUP);
    assert(decoder.Decode(s,true,600).keys.empty());s.count=0;s.modifiers=0;decoder.Decode(s,true,650);
    s.count=1;s.keys[0]=4;assert(decoder.Decode(s,true,700).keys.size()==1);
    s.keys[0]=1;f=decoder.Decode(s,true,750);assert(f.keys.size()==1&&f.keys[0].type==SDL_KEYUP);
    s.count=0;PS4MouseRecord m;m.connected=true;m.buttons=1;m.x=10;m.y=-5;m.wheel=1;s.mouse={m};
    f=decoder.Decode(s,true,800);assert(f.mouse.size()==1&&f.mouse[0].x==10&&f.mouse[0].buttons==1);
    f=decoder.Decode(s,false,850);assert(f.mouse.size()==1&&!f.mouse[0].buttons);
    assert(decoder.Decode(s,true,900).mouse.empty());auto heldMouse=s.mouse;s.mouse.clear();assert(decoder.Decode(s,true,925).mouse.empty());s.mouse=heldMouse;s.mouse[0].buttons=0;decoder.Decode(s,true,950);
    s.mouse[0].buttons=1;assert(decoder.Decode(s,true,1000).mouse[0].buttons==1);
    s.mouse[0].connected=false;assert(decoder.Decode(s,true,1050).mouse[0].buttons==0);
    PS4TouchGesture gesture;PS4TouchPoint p[2]{{100,100,1},{200,100,2}};
    assert(!gesture.Update(1,p,true).panX);p[0].x+=40;assert(gesture.Update(1,p,true).panX==-10);
    gesture.Update(0,p,true);assert(!gesture.Update(2,p,true).zoom);p[1].x+=200;assert(gesture.Update(2,p,true).zoom==1);
    p[1].x-=200;assert(gesture.Update(2,p,true).zoom==-1);assert(!gesture.Update(1,p,false).panX);
    puts("PASS HID key/modifier edges, repeat, rollover, focus/rearm, mouse disconnect; touch pan/pinch/reset");
    fs::create_directories("user/Saved Games");fs::create_directories("usb");setenv("OPENTS_PS4_TOOLS_USB","usb",1);
    auto exported=PS4_Export_Public_Text("room-code.txt",(std::string(32,'a')+"\n"));assert(Read(exported)==(std::string(32,'a')+"\n"));
    assert(PS4_Import_Room_Code()==std::string(32,'a'));
    bool rejected=false;try{PS4_Export_Public_Text("../secret.txt","x");}catch(...){rejected=true;}assert(rejected);
    std::ofstream("user/multiplayer-profiles.json")<<"PRIVATE-KEY-MUST-NOT-EXPORT";
    std::ofstream("user/SYNC_H0_123_F300.LOG")<<"test desync report";
    PS4_Export_Sync_Report("user/SYNC_H0_123_F300.LOG");
    assert(Read("usb/opents-ps4/exports/desync/SYNC_H0_123_F300.LOG")=="test desync report");
    PS4_Export_Sync_Report("user/multiplayer-profiles.json");
    assert(!fs::exists("usb/opents-ps4/exports/desync/multiplayer-profiles.json"));
    fs::create_symlink(fs::absolute("user/multiplayer-profiles.json"),"user/SYNC_H0_link.LOG");
    PS4_Export_Sync_Report("user/SYNC_H0_link.LOG");
    assert(!fs::exists("usb/opents-ps4/exports/desync/SYNC_H0_link.LOG"));
    fs::remove("user/SYNC_H0_link.LOG");
    std::ofstream("user/Saved Games/mission.sav",std::ios::binary)<<"save content";
    auto backup=fs::path(PS4_Backup_Saves());assert(Read(backup/"mission.sav")=="save content"&&fs::exists(backup/"COMPLETE.txt"));
    assert(!fs::exists(backup/"multiplayer-profiles.json"));assert(Read("user/Saved Games/mission.sav")=="save content");
    fs::create_symlink(fs::absolute("user/multiplayer-profiles.json"),"user/Saved Games/bad.sav");
    rejected=false;try{PS4_Backup_Saves();}catch(...){rejected=true;}assert(rejected);fs::remove("user/Saved Games/bad.sav");
    std::ofstream pkg("usb/OpenTS-PS4-new.pkg",std::ios::binary);pkg.write("\177CNT",4);pkg.close();
    std::ofstream("usb/OpenTS-PS4-fake.pkg")<<"bad";assert(PS4_USB_Updates().size()==1);
    assert(!PS4_Setup_Requested());PS4_Request_Setup();assert(PS4_Setup_Requested());
    unsetenv("OPENTS_PS4_TOOLS_USB");exported=PS4_Export_Public_Text("chat-report.txt","test report");assert(exported=="user/chat-report.txt");
    PS4_Export_Sync_Report("user/SYNC_H0_123_F300.LOG");assert(Read("user/SYNC_H0_123_F300.LOG")=="test desync report");
    puts("PASS USB exports/fallback, original-save preservation, private-key exclusion, symlink rejection, PKG header filter and setup request");
    SDL_Quit();
}
