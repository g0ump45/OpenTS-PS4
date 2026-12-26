/* SPDX-License-Identifier: GPL-3.0-or-later */
#define SDL_MAIN_HANDLED
#include "always.h"
#include "_alpha.h"
#include "_deploymentconfig.h"
#include "_keyboar.h"
#include "_map.h"
#include "_rect.h"
#include "_surface.h"
#include "_zbuffer.h"
#include "audio/audioengine.h"
#include "classfactory.h"
#include "conquer.h"
#include "deploymentconfig.h"
#include "dsurface.h"
#include "gamedirs.h"
#include "globals.h"
#include "goptions.h"
#include "init.h"
#include "keyboard.h"
#include "misc.h"
#include "sidebar.h"
#include "video.h"
#include "wwmouse.h"
#include "zbuffer.h"
#include "../setup/setup.h"
#include "../setup/menu.h"
#include "user_tools.h"
#include <SDL.h>
#include <string>
#include <sys/stat.h>
extern "C" {
#include "../../src/platform.h"
#include "../../src/logging.h"
void ot_ps4_clock_diagnostics(void);
}
extern bool GameInFocus;
extern "C" int ot_boot_main(int,char **);
#ifndef OPENTS_PS4_HOST_TEST
extern "C" void ot_missing_data_screen(const char *logpath);
#endif
#include "battlefield_preview.h"
void Android_Init_Language();
void Reset_Surfaces();
bool WindowedMode=false;
void Emergency_Exit() {AudioEngine.End();Reset_Surfaces();SDL_Quit();std::exit(EXIT_FAILURE);}
static bool OpenSurfaces() {
    Options.ScreenWidth=VideoModeWidth;Options.ScreenHeight=VideoModeHeight;
    VisibleRect=Rect(0,0,VideoModeWidth,VideoModeHeight);
    VisibleSurface=DSurface::Create_Primary();if(!VisibleSurface) return false;
    VisibleSurface->Fill(0);
    Rect sidebar(0,0,SidebarClass::SIDE_WIDTH,VideoModeHeight);
    Rect tactical(0,0,VideoModeWidth-sidebar.Width,VideoModeHeight);
    TacticalRect=Rect(0,16,tactical.Width,tactical.Height-16);
    if(!Allocate_Surfaces(VisibleRect,tactical,tactical,sidebar,false)) return false;
    LogicalSurface=HiddenSurface;DepthBuffer=new ZBuffer(TacticalRect);
    DepthBuffer->Set_Scroll(ZBUFFER_MAX);AlphaBuffer=new ABuffer(TacticalRect);return true;
}
void PS4_Show_Startup_Status() {
    SDL_Window *window=SDL_GetWindowFromID(1);
    SDL_Surface *target=window?SDL_GetWindowSurface(window):nullptr;
    SDL_Surface *image=SDL_CreateRGBSurfaceWithFormat(0,640,480,32,SDL_PIXELFORMAT_ARGB8888);
    if(target&&image){
        otsetup::MenuView view;view.title="Starting OpenTS-PS4";
        view.status="Loading game resources. Please wait...";
        otsetup::draw_menu(static_cast<uint32_t*>(image->pixels),640,480,view);
        if(SDL_BlitScaled(image,nullptr,target,nullptr)==0&&SDL_UpdateWindowSurface(window)==0)
            ot_log_stage("STARTUP_STATUS_VISIBLE");
    }
    if(image)SDL_FreeSurface(image);
}
int main(int argc,char **argv) {
    const char *user="/data/opents-ps4/user";
#ifdef OPENTS_PS4_HOST_TEST
    if(SDL_getenv("OPENTS_PS4_TEST_USER")) user=SDL_getenv("OPENTS_PS4_TEST_USER");
#else
    mkdir("/data/opents-ps4",0777);
#endif
    mkdir(user,0777);
    ot_log_init();
    ot_log_stage("ENGINE_MAIN_ENTERED");
#ifndef OPENTS_PS4_HOST_TEST
    ot_ps4_clock_diagnostics();
#endif
    fprintf(stderr,"PS4_ENGINE_START 0.5.9-controls-20261212-r2 revised panel, button-only information, no startup guide; protocol 13 retained\n");
    ot_log_stage("DATA_DETECTION");
    const char *data=nullptr;
#ifdef OPENTS_PS4_HOST_TEST
    data=SDL_getenv("OPENTS_PS4_TEST_DATA");
#endif
    if(!data)
    for(auto path:{"/data/opents-ps4/data","/mnt/usb0/opents-ps4/data","/mnt/usb1/opents-ps4/data","/app0/data"}) {
        unsigned mask=ot_data_probe(path);fprintf(stderr,"PS4_DATA %s mask=%u\n",path,mask);
        if(otsetup::ready(path)) {data=path;break;}
    }
    std::string setup_request=std::string(user)+"/setup-request.txt";
    bool force_setup=false;if(FILE *f=fopen(setup_request.c_str(),"rb")){force_setup=true;fclose(f);unlink(setup_request.c_str());}
    if(force_setup||!data) {
        fprintf(stderr,"PS4_DATA_MISSING: data belongs at USB/opents-ps4/data or /data/opents-ps4/data\n");
#ifndef OPENTS_PS4_HOST_TEST
        if(!otsetup::run_menu("/data/opents-ps4/data",ot_log_path())) return EXIT_SUCCESS;
        if(otsetup::ready("/data/opents-ps4/data")) data="/data/opents-ps4/data";
#endif
        if(!data) return ot_boot_main(argc,argv);
    }
    std::string dataarg=std::string("-DATADIR=")+data,userarg=std::string("-USERDIR=")+user;
    char *engineargs[]={argv[0],dataarg.data(),userarg.data()};
    ot_log_stage("GAME_DIRECTORIES");
    if(!Parse_Command_Line(3,engineargs)||!Apply_Game_Directories()) return EXIT_FAILURE;
    // Resource fallbacks in the inherited engine also use relative file names.
    if(chdir(data)) {fprintf(stderr,"PS4_DATA_CHDIR_FAILED\n");return EXIT_FAILURE;}
    Android_Init_Language();
    DeploymentConfig.Read_File(Data_Directory().c_str());Init_Search_Folders(DeploymentConfig.SearchPaths.c_str());
    ot_log_stage("SDL_VIDEO_INIT");
    SDL_SetMainReady();if(SDL_Init(SDL_INIT_VIDEO)) {fprintf(stderr,"PS4_SDL_FAIL %s\n",SDL_GetError());return EXIT_FAILURE;}
    // Keep an application-level audio reference until SDL_Quit. The SDK backend
    // initializes SceAudioOut but has no matching backend deinitializer.
#ifndef OPENTS_PS4_HOST_TEST
    SDL_setenv("SDL_AUDIODRIVER","ps4",0);
#endif
    int result=EXIT_FAILURE;
    ot_log_stage("VIDEO_AND_SURFACES");
    if(Video_Init({},0,0,60)&&OpenSurfaces()) {
        fprintf(stderr,"PS4_SURFACES_READY %dx%d\n",VideoModeWidth,VideoModeHeight);
        KeyboardClass keyboard;WWMouseClass mouse(nullptr);Keyboard=&keyboard;MouseCursor=&mouse;
        keyboard.Set_Mouse_Position(VideoModeWidth/2,VideoModeHeight/2);GameInFocus=true;
        ot_log_stage("SDL_AUDIO_INIT");
        int audio_system=SDL_InitSubSystem(SDL_INIT_AUDIO);
        fprintf(stderr,"PS4_AUDIO_SYSTEM status=%d driver=%s error=%s\n",audio_system,
            SDL_GetCurrentAudioDriver()?SDL_GetCurrentAudioDriver():"none",audio_system?SDL_GetError():"none");
        ot_log_stage("REGISTER_CLASSES");
        RegisterClasses();
        fprintf(stderr,"PS4_AUDIO_ENGINE_INIT available=%d\n",AudioEngine.Init());
        fprintf(stderr,"PS4_ENGINE_MAIN_GAME\n");
        ot_log_stage("MAIN_GAME");
        field2::persist(User_File_Write_Name("FIELD.cfg"),false);
        int status=Main_Game(3,engineargs);
        AudioEngine.End();Map.Shutdown();Reset_Surfaces();Keyboard=nullptr;MouseCursor=nullptr;
        result=status==0?EXIT_SUCCESS:EXIT_FAILURE;
    } else {fprintf(stderr,"PS4_SURFACES_FAILED\n");Reset_Surfaces();}
    SDL_Quit();return result;
}
