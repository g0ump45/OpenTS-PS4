/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "hid_input.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#ifndef OPENTS_PS4_HOST_TEST
#include <orbis/Keyboard.h>
#include <orbis/Sysmodule.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>
#endif
namespace {
PS4HIDDecoder decoder;
SDL_Keymod Mods(uint32_t m){
    int result=0;const int values[]={KMOD_LCTRL,KMOD_LSHIFT,KMOD_LALT,KMOD_LGUI,KMOD_RCTRL,KMOD_RSHIFT,KMOD_RALT,KMOD_RGUI};
    for(int i=0;i<8;i++)if(m&(1u<<i))result|=values[i];return SDL_Keymod(result);
}
SDL_Keycode Keycode(int code){
    // The PS4 SDL fork has no hardware keyboard backend to install a keymap.
    // USB usage IDs are SDL scancodes, but printable symbols need this fallback.
    if(code>=4&&code<=29)return SDLK_a+code-4;
    if(code>=30&&code<=38)return SDLK_1+code-30;
    if(code==39)return SDLK_0;
    if(code>=58&&code<=69)return SDLK_F1+code-58;
    if(code>=89&&code<=97)return SDLK_1+code-89;
    if(code==98)return SDLK_0;
    switch(code){
        case 40:case 88:return SDLK_RETURN;case 41:return SDLK_ESCAPE;case 42:return SDLK_BACKSPACE;
        case 43:return SDLK_TAB;case 44:return SDLK_SPACE;case 45:return SDLK_MINUS;case 46:return SDLK_EQUALS;
        case 47:return SDLK_LEFTBRACKET;case 48:return SDLK_RIGHTBRACKET;case 49:return SDLK_BACKSLASH;
        case 51:return SDLK_SEMICOLON;case 52:return SDLK_QUOTE;case 53:return SDLK_BACKQUOTE;
        case 54:return SDLK_COMMA;case 55:return SDLK_PERIOD;case 56:return SDLK_SLASH;
        case 73:return SDLK_INSERT;case 74:return SDLK_HOME;case 75:return SDLK_PAGEUP;case 76:return SDLK_DELETE;
        case 77:return SDLK_END;case 78:return SDLK_PAGEDOWN;case 79:return SDLK_RIGHT;case 80:return SDLK_LEFT;
        case 81:return SDLK_DOWN;case 82:return SDLK_UP;case 224:return SDLK_LCTRL;case 225:return SDLK_LSHIFT;
        case 226:return SDLK_LALT;case 227:return SDLK_LGUI;case 228:return SDLK_RCTRL;case 229:return SDLK_RSHIFT;
        case 230:return SDLK_RALT;case 231:return SDLK_RGUI;default:return SDL_GetKeyFromScancode(SDL_Scancode(code));
    }
}
SDL_KeyboardEvent Key(int code,bool down,uint32_t mods,uint32_t now,bool repeat=false){
    SDL_KeyboardEvent e{};e.type=down?SDL_KEYDOWN:SDL_KEYUP;e.timestamp=now;e.state=down?SDL_PRESSED:SDL_RELEASED;e.repeat=repeat;
    e.keysym.scancode=SDL_Scancode(code);e.keysym.sym=Keycode(code);e.keysym.mod=Mods(mods);return e;
}
#ifndef OPENTS_PS4_HOST_TEST
struct MouseOpen {uint8_t merged=1,reserved[7]{};};
using Init=int(*)();using Open=int(*)(int,int,int,void*);using Close=int(*)(int);
using KRead=int(*)(int,OrbisKeyboardData*);using MRead=int(*)(int,PS4MouseRecord*,int);
Init kinit=nullptr,minit=nullptr;Open kopen=nullptr,mopen=nullptr;Close kclose=nullptr,mclose=nullptr;
KRead kread=nullptr;MRead mread=nullptr;int kh=-1,mh=-1,user=-1;Uint32 retry=0;
template<class T>void Symbol(int module,char const *name,T &out){void *p=nullptr;if(module>=0&&sceKernelDlsym(module,name,&p)==0)out=reinterpret_cast<T>(p);}
int Module(char const *name){
    OrbisKernelModule modules[256]{};size_t count=0;
    if(sceKernelGetModuleList(modules,256,&count)<0)return -1;
    for(size_t i=0;i<std::min(count,size_t(256));++i){OrbisKernelModuleInfo info{};info.size=sizeof(info);
        if(sceKernelGetModuleInfo(modules[i],&info)==0&&std::strstr(info.name,name))return int(modules[i]);}
    return -1;
}
void Find(){
    if(user<0&&sceUserServiceGetInitialUser(&user)<0)return;
    if(kh<0&&kopen)kh=kopen(user,0,0,nullptr);
    if(mh<0&&mopen){MouseOpen param;mh=mopen(user,0,0,&param);}
}
#endif
}
PS4HIDFrame PS4HIDDecoder::Decode(PS4HIDSample const &sample,bool focused,uint32_t now){
    PS4HIDFrame frame;std::array<bool,256> next{};
    bool valid=sample.keyboard&&sample.count>=0&&sample.count<=32;
    if(valid)for(int i=0;i<sample.count;i++){
        int key=sample.keys[i];if(key>=1&&key<=3){valid=false;break;} // HID rollover/error, release every key.
        if(key>3&&key<224)next[key]=true;
    }
    uint32_t mods=valid?sample.modifiers&255:0;
    if(!valid)next.fill(false);
    for(int i=0;i<8;i++)next[224+i]=(mods&(1u<<i))!=0;
    bool neutral=mods==0&&std::none_of(next.begin(),next.end(),[](bool b){return b;});
    for(auto const &m:sample.mouse)physicalButtons=m.connected?m.buttons:0;
    neutral=neutral&&physicalButtons==0;
    if(!focused){blocked=true;next.fill(false);mods=0;}
    if(blocked){next.fill(false);mods=0;if(focused&&neutral)blocked=false;}
    for(int i=4;i<256;i++)if(next[i]!=held[i]){
        frame.keys.push_back(Key(i,next[i],mods,now));
        if(next[i]&&i<224){repeating=i;nextRepeat=now+400;}
    }
    if(repeating&&!next[repeating])repeating=0;
    if(repeating&&Sint32(now-nextRepeat)>=0){frame.keys.push_back(Key(repeating,true,mods,now,true));nextRepeat=now+35;}
    held=next;modifiers=mods;
    if(!focused||blocked){if(buttons){PS4MouseRecord release;frame.mouse.push_back(release);buttons=0;}}
    else for(auto record:sample.mouse){
        if(!record.connected)record.buttons=0;
        record.x=std::clamp(record.x,-4096,4096);record.y=std::clamp(record.y,-4096,4096);
        record.wheel=std::clamp(record.wheel,-8,8);frame.mouse.push_back(record);buttons=record.buttons;
    }
    return frame;
}
void PS4_HID_Open(){
    decoder={};
#ifndef OPENTS_PS4_HOST_TEST
    // Optional modules are resolved at runtime: an unavailable HID service must
    // never add a mandatory import that prevents the controller-only app booting.
    int kr=sceSysmoduleLoadModule(ORBIS_SYSMODULE_KEYBOARD),mr=sceSysmoduleLoadModule(ORBIS_SYSMODULE_MOUSE);
    if(kr<0)kr=int(sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_KEYBOARD));
    int k=Module("libSceKeyboard"),m=Module("libSceMouse");
    Symbol(k,"sceKeyboardInit",kinit);Symbol(k,"sceKeyboardOpen",kopen);Symbol(k,"sceKeyboardClose",kclose);Symbol(k,"sceKeyboardReadState",kread);
    Symbol(m,"sceMouseInit",minit);Symbol(m,"sceMouseOpen",mopen);Symbol(m,"sceMouseClose",mclose);Symbol(m,"sceMouseRead",mread);
    if(!kinit||!kopen||!kread||!kclose){kopen=nullptr;kread=nullptr;}else kinit();
    if(!minit||!mopen||!mread||!mclose){mopen=nullptr;mread=nullptr;}else minit();
    Find();std::fprintf(stderr,"PS4_HID_OPEN keyboard_module=0x%x mouse_module=0x%x keyboard=%d mouse=%d\n",kr,mr,kh,mh);
#endif
}
PS4HIDFrame PS4_HID_Poll(bool focused){
    PS4HIDSample sample;
#ifndef OPENTS_PS4_HOST_TEST
    auto now=SDL_GetTicks();if(Sint32(now-retry)>=0){retry=now+2000;Find();}
    if(kh>=0&&kread){OrbisKeyboardData data{};int rc=kread(kh,&data);
        if(rc<0){kclose(kh);kh=-1;}else{sample.keyboard=true;sample.count=data.nkeys;sample.modifiers=data.mods;std::copy_n(data.keycodes,32,sample.keys.begin());}}
    if(mh>=0&&mread){PS4MouseRecord records[16]{};int n=mread(mh,records,16);
        if(n<0||n>16){mclose(mh);mh=-1;sample.mouse.push_back({});}
        else sample.mouse.assign(records,records+n);}
#endif
    return decoder.Decode(sample,focused,SDL_GetTicks());
}
void PS4_HID_Close(){
#ifndef OPENTS_PS4_HOST_TEST
    if(kh>=0&&kclose)kclose(kh);if(mh>=0&&mclose)mclose(mh);kh=mh=-1;
#endif
    decoder={};
}
