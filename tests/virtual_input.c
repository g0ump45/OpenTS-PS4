/* Host SDL >=2.0.14 integration check. No physical controller is implied. */
#define SDL_MAIN_HANDLED
#undef NDEBUG
#include <SDL.h>
#include <assert.h>
int ot_boot_main(int argc,char **argv);
int main(void) {
    SDL_SetMainReady();assert(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK|SDL_INIT_GAMECONTROLLER)==0);
    int index=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,6,16,1);
    assert(index>=0);
    SDL_Joystick *j=SDL_JoystickOpen(index);assert(j);
    assert(SDL_JoystickSetVirtualButton(j,0,1)==0);
    assert(SDL_JoystickSetVirtualAxis(j,0,20000)==0);
    SDL_JoystickUpdate();
    char *args[]={"boot","--frames","5","--data","build/host/fixture","--snapshot","build/host/boot.bmp",0};
    return ot_boot_main(7,args);
}
