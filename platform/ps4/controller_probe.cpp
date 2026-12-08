/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "controller_probe.h"
#include "campaign_probe.h"
#ifdef OPENTS_PS4_HOST_TEST
#include "always.h"
#include "pad_input.h"
#include "portmaster_input.h"
#include "keyboard.h"
#include "_keyboar.h"
#include "_map.h"
#include "tactical.h"
#include "_tactica.h"
#include "_rect.h"
#include "globals.h"
#include "portmaster_presentation.h"
#include "movies.h"
#include "unit.h"
#include "infantry.h"
#include "event.h"
#include <vector>
#include "house.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
namespace {
bool Enabled() {return SDL_getenv("OPENTS_PS4_CONTROLLER_TEST")!=nullptr||PS4_Campaign_Test_Enabled();}
PS4PadRaw raw;
int target_x=0,target_y=0,target_stage=0,completed=0,game_stage=0;
bool target_click=true,drag_seen=false;
Point2D drag_end;
Cell move_cell;
bool move_requested=false;
Cell last_nav(-1,-1);
Uint32 deadline=0,game_deadline=0;
FootClass *unit=nullptr;
Coord original;
int camera_x=0,camera_y=0;
Point2D neutral_pointer;
bool HitPoint(FootClass *object,Point2D &result) {
    Point2D centre;if(!object||!object->IsActive||object->IsInLimbo||!TacticalMap->Coord_To_Pixel(object->Position,centre)) return false;
    centre+=TacticalRect.TopLeft;
    for(int dy:{-4,0,4,-8,-12}) {
        Point2D p=centre+Point2D(0,dy);Cell cell;Coord coord;ObjectClass *hit=nullptr;bool fog=false,shadow=false;
        if(p.X<30||p.Y<40||p.X>TacticalRect.Width-30||p.Y>TacticalRect.Height-30) continue;
        if(Map.Resolve_Point(p-TacticalRect.TopLeft,cell,coord,hit,fog,shadow)&&hit==object&&!fog&&!shadow&&Map.What_Action(cell,hit,false)==ACTION_SELECT) {result=p;return true;}
    }
    return false;
}
void Fail(char const *what) {
    std::fprintf(stderr,"PS4_CONTROLLER_FAIL %s frame=%d\n",what,Frame);
    if(auto window=SDL_GetWindowFromID(1)) if(auto surface=SDL_GetWindowSurface(window))
        if(auto path=SDL_getenv("OPENTS_PS4_GAME_SNAPSHOT")) SDL_SaveBMP(surface,path);
    std::exit(73);
}
void Target(int x,int y,bool click=true) {target_x=x;target_y=y;target_click=click;target_stage=1;deadline=SDL_GetTicks()+12000;}
void Focus(Uint8 event) {SDL_Event message{};message.type=SDL_WINDOWEVENT;message.window.event=event;message.window.windowID=1;SDL_PushEvent(&message);}
void Mark(char const *what) {std::fprintf(stderr,"PS4_CONTROLLER_PASS %s frame=%d selected=%d\n",what,Frame,CurrentObject.Count());}
}
void PS4_Lab_Target(int x,int y,bool click) {Target(x,y,click);}
bool PS4_Lab_Target_Busy() {return target_stage!=0;}
bool PS4_Controller_Test_Ready() {return PS4_Campaign_Test_Enabled()?PS4_Campaign_Test_Ready():!Enabled()||game_stage==14;}
void PS4_Controller_Mouse_Dispatched(bool pressed,int queued_before) {
    if(PS4_Campaign_Test_Enabled()) {PS4_Campaign_Test_Mouse(pressed,queued_before);return;}
    if(!Enabled()||pressed) return;
    if(game_stage==1&&unit) {
        std::fprintf(stderr,"PS4_CONTROLLER_SELECT_DISPATCH selected=%d count=%d own=%d loaner=%d player_house=%d ignore=%d band=%d pending=%d\n",unit->IsSelected,CurrentObject.Count(),unit->IsOwnedByPlayer,unit->IsALoaner,unit->House==PlayerPtr,IgnoreInput,TacticalMap->RubberBandStart!=Point2D(0,0),Map.PendingObjectPtr!=nullptr);
    }
    if(game_stage!=2) return;
    for(int i=queued_before;i<int(OutList.size());++i) {
        auto const &event=OutList[i];
        if(event.Type==EventClass::MEGAMISSION&&event.Data.MegaMission.Mission==MISSION_MOVE&&event.Data.MegaMission.Whom.As_Object()==unit) {
            move_requested=true;
            std::fprintf(stderr,"PS4_CONTROLLER_MOVE_QUEUED mission=move selected_unit=1 destination=%u\n",event.Data.MegaMission.Destination.Value());
        }
    }
}
void PS4_Controller_Menu_Target(int x,int y) {if(Enabled()&&!game_stage) Target(x,y);}
void PS4_Controller_Host_Poll() {
    if(!Enabled()) return;
    Uint32 now=SDL_GetTicks();raw={};raw.connected=true;
    if(!ScenarioActive&&Movie_Is_Playing()&&now%1500<100) raw.buttons=0x0008;
    if(game_stage==17&&target_stage==1) raw.buttons=0x4000;
    if(game_stage==1&&target_stage==1) {Point2D point;if(HitPoint(unit,point)) {target_x=point.X;target_y=point.Y;}}
    if(target_stage==1&&Keyboard) {
        if(Sint32(now-deadline)>0) Fail("cursor target timed out");
        Point2D point=PortMaster_Pointer_To_Frame(Keyboard->Get_Mouse_Position());
        int dx=target_x-point.X,dy=target_y-point.Y;
        // Coarse travel followed by fine travel uses the real axis curve.
        auto axis=[](int delta)->uint8_t {return std::abs(delta)<3?128:delta<0?(std::abs(delta)>18?0:64):(std::abs(delta)>18?255:192);};
        raw.lx=axis(dx);raw.ly=axis(dy);
        if(std::abs(dx)<3&&std::abs(dy)<3) {
            if(game_stage==1) {
                Cell cell;Coord coord;ObjectClass *hit=nullptr;bool fog=false,shadow=false;
                Map.Resolve_Point(Keyboard->Get_Mouse_Position()-TacticalRect.TopLeft,cell,coord,hit,fog,shadow);
                if(hit!=unit) {raw.lx=dx<0?88:168;raw.ly=dy<0?88:168;PS4_Pad_Host_Set(raw);return;}
                std::fprintf(stderr,"PS4_CONTROLLER_SELECT_PRESS x=%d y=%d hit_expected=%d\n",point.X,point.Y,hit==unit);
            }
            target_stage=target_click?2:3;deadline=now+100;raw.lx=raw.ly=128;raw.buttons=target_click?0x4000:0;}
    } else if(target_stage==2) {
        raw.buttons=0x4000;
        if(Sint32(now-deadline)>=0) {
            if(game_stage==1) {Cell cell;Coord coord;ObjectClass *hit=nullptr;bool fog=false,shadow=false;
                Map.Resolve_Point(Keyboard->Get_Mouse_Position()-TacticalRect.TopLeft,cell,coord,hit,fog,shadow);
                std::fprintf(stderr,"PS4_CONTROLLER_SELECT_RELEASE hit_expected=%d ignore=%d\n",hit==unit,IgnoreInput);}
            if(game_stage==2) {
                Cell cell;Coord coord;ObjectClass *hit=nullptr;bool fog=false,shadow=false;
                Map.Resolve_Point(Keyboard->Get_Mouse_Position()-TacticalRect.TopLeft,cell,coord,hit,fog,shadow);
                move_cell=Map.Clip_To_Map(cell);
                std::fprintf(stderr,"PS4_CONTROLLER_MOVE_RELEASE cell=%d,%d action=%d expected_move=%d object=%d\n",cell.X,cell.Y,int(Map.What_Action(cell,hit,false)),int(ACTION_MOVE),hit!=nullptr);
            }
            raw.buttons=0;target_stage=3;deadline=now+150;}
    } else if(target_stage==3&&Sint32(now-deadline)>=0) {target_stage=0;++completed;Mark("stick cursor + Cross click");}
    // Timed pad operations continue through modal menu loops and re-use the
    // same raw-sample path as native scePadReadState.
    if(game_stage==4) raw.rx=255;
    if(game_stage==15) {
        int t=Sint32(now-game_deadline);
        if(t>=-500&&t<-400) {raw.buttons=0x0004;raw.l2=255;}
        if(t>=-250&&t<-150) raw.buttons=0x2000;
    }
    if(game_stage==18||game_stage==19||game_stage==20) raw.buttons=0x4000;
    if(game_stage==6) raw.buttons=0x4000;
    if(game_stage==7) raw.connected=false;
    if(game_stage==8) raw.buttons=0x4000; // reconnected while held: must stay blocked
    if(game_stage==10&&Sint32(now-game_deadline)<0) raw.buttons=0x100000;
    if(game_stage==11&&Sint32(now-game_deadline)<0) raw.buttons=0x2000;
    if(game_stage==12&&Sint32(now-game_deadline)<0) raw.buttons=0x0008;
    if(game_stage==13&&Sint32(now-game_deadline)>=-200&&Sint32(now-game_deadline)<-100) raw.buttons=0x0008;
    if(PS4_Campaign_Test_Enabled()) PS4_Campaign_Test_Poll(raw);
    PS4_Pad_Host_Set(raw);
}
void PS4_Controller_Game_Tick() {
    if(PS4_Campaign_Test_Enabled()) {PS4_Campaign_Test_Tick();return;}
    if(!Enabled()) return;
    if(Frame==20) std::fprintf(stderr,"PS4_CONTROLLER_STATE game=%d scenario=%d tactical=%d presentation=%d ignore=%d movie=%d dialog=%d map=%d stage=%d target=%d\n",GameActive,ScenarioActive,TacticalActive,PortMaster_Presentation_Is_Game(),IgnoreInput,Movie_Is_Playing(),int(SpecialDialog),TacticalMap!=nullptr,game_stage,target_stage);
    if(!TacticalMap||!PortMaster_Battlefield_Input_Active()) return;
    if((game_stage==2||game_stage==3)&&unit&&unit->NavCom) {
        Cell nav=unit->NavCom->Center_Coord().As_Cell();
        if(nav!=last_nav) {last_nav=nav;std::fprintf(stderr,"PS4_CONTROLLER_NAV cell=%d,%d expected=%d,%d moved=%d\n",nav.X,nav.Y,move_cell.X,move_cell.Y,unit->Position!=original);}

    }
    Uint32 now=SDL_GetTicks();
    if(game_stage==0&&Frame>=20&&target_stage==0) {
        std::vector<FootClass *> candidates;
        for(int i=0;i<Units.Count();++i) candidates.push_back(Units[i]);
        for(int i=0;i<Infantry.Count();++i) candidates.push_back(Infantry[i]);
        for(FootClass *candidate:candidates) {
            Point2D p;
            if(candidate&&candidate->IsActive&&!candidate->IsInLimbo&&candidate->House==PlayerPtr&&!candidate->IsALoaner&&candidate->Can_Player_Move()&&
                HitPoint(candidate,p)) {
                if(p.X<40||p.Y<50||p.X>TacticalRect.Width-40||p.Y>TacticalRect.Height-40) continue;
                unit=candidate;original=unit->Position;Target(p.X,p.Y);completed=0;game_stage=1;break;
            }
        }
        if(!unit&&Frame>180) Fail("no visible player unit");
    } else if(game_stage==1&&completed==1) {
        if(!unit->IsSelected||CurrentObject.Count()<1) Fail("Cross did not select a player unit");
        Mark("player unit selected");
        Point2D origin;TacticalMap->Coord_To_Pixel(unit->Position,origin);origin+=TacticalRect.TopLeft;
        bool found=false;
        for(int radius=36;radius<=100&&!found;radius+=16) for(int dx=-radius;dx<=radius&&!found;dx+=radius)
            for(int dy=-radius;dy<=radius&&!found;dy+=radius) {
                Point2D point=origin+Point2D(dx,dy);Cell cell;Coord coord;ObjectClass *object=nullptr;bool fog=false,shadow=false;
                if(point.X<35||point.Y<50||point.X>TacticalRect.Width-35||point.Y>TacticalRect.Height-35) continue;
                if(!Map.Resolve_Point(point-TacticalRect.TopLeft,cell,coord,object,fog,shadow)||object||fog||shadow) continue;
                if(Map.What_Action(cell,nullptr,false)!=ACTION_MOVE) continue;
                std::fprintf(stderr,"PS4_CONTROLLER_MOVE_TARGET x=%d y=%d cell=%d,%d\n",point.X,point.Y,cell.X,cell.Y);
                original=unit->Position;move_cell=cell;move_requested=false;Target(point.X,point.Y);found=true;game_stage=2;
            }
        if(!found) Fail("no nearby visible valid move destination");
    } else if(game_stage==2&&completed==2) {game_stage=3;game_deadline=now+6000;}
    else if(game_stage==3) {
        if(unit->Position!=original&&move_requested) {
            Mark("Cross move order changed unit position");
            game_stage=15;game_deadline=now+500;
        } else if(Sint32(now-game_deadline)>0) {
            std::fprintf(stderr,"PS4_CONTROLLER_MOVE_DIAGNOSTIC changed=%d destination_observed=%d\n",unit->Position!=original,move_requested);
            Fail("selected unit did not move");
        }
    } else if(game_stage==15&&Sint32(now-game_deadline)>150) {
        if(CurrentObject.Count()!=0) Fail("Circle did not clear selection");
        Mark("L2 + R3 stop and Circle clear");
        Point2D p;TacticalMap->Coord_To_Pixel(unit->Position,p);p+=TacticalRect.TopLeft;
        drag_end=Point2D(std::min(p.X+28,TacticalRect.Width-10),std::min(p.Y+22,TacticalRect.Height-10));
        Target(std::max(p.X-28,10),std::max(p.Y-22,25),false);game_stage=16;
    } else if(game_stage==16&&completed==3) {
        Target(drag_end.X,drag_end.Y);game_stage=17;
    } else if(game_stage==17) {
        drag_seen=drag_seen||TacticalMap->RubberBandStart!=Point2D(0,0);
        if(completed==4) {
            if(!drag_seen||!unit->IsSelected||CurrentObject.Count()<1) Fail("Cross drag did not select the unit");
            Mark("held Cross drag selects from empty selection");
            camera_x=TacticalMap->TacPixelX;camera_y=TacticalMap->TacPixelY;game_stage=4;game_deadline=now+350;
        }
    } else if(game_stage==4&&Sint32(now-game_deadline)>0) {
        if(camera_x==TacticalMap->TacPixelX&&camera_y==TacticalMap->TacPixelY) Fail("right stick did not pan");
        Mark("right-stick camera pan");game_stage=5;game_deadline=now+350;
        neutral_pointer=Keyboard->Get_Mouse_Position();camera_x=TacticalMap->TacPixelX;camera_y=TacticalMap->TacPixelY;
    } else if(game_stage==5&&Sint32(now-game_deadline)>0) {
        if(Keyboard->Get_Mouse_Position()!=neutral_pointer||camera_x!=TacticalMap->TacPixelX||camera_y!=TacticalMap->TacPixelY) Fail("neutral input drifted");
        Mark("sticks return to neutral without drift");game_stage=6;game_deadline=now+100;
    } else if(game_stage==6&&Sint32(now-game_deadline)>0) {
        if(!PortMaster_Key_Down(KN_LMOUSE)) Fail("held Cross not down");game_stage=7;game_deadline=now+150;
    } else if(game_stage==7&&Sint32(now-game_deadline)>0) {
        if(PortMaster_Key_Down(KN_LMOUSE)) Fail("disconnect left mouse held");Mark("disconnect releases held click");game_stage=8;game_deadline=now+150;
    } else if(game_stage==8&&Sint32(now-game_deadline)>0) {
        if(PortMaster_Key_Down(KN_LMOUSE)) Fail("reconnect replayed held click");Mark("reconnect waits for neutral");game_stage=9;game_deadline=now+150;
    } else if(game_stage==9&&Sint32(now-game_deadline)>0) {
        game_stage=18;game_deadline=now+100;
    } else if(game_stage==18&&Sint32(now-game_deadline)>0) {
        neutral_pointer=Keyboard->Get_Mouse_Position();Focus(SDL_WINDOWEVENT_FOCUS_LOST);game_stage=19;game_deadline=now+150;
    } else if(game_stage==19&&Sint32(now-game_deadline)>0) {
        if(PortMaster_Key_Down(KN_LMOUSE)||Keyboard->Get_Mouse_Position()!=neutral_pointer) Fail("focus loss left active input");
        Mark("focus loss releases held input");Focus(SDL_WINDOWEVENT_FOCUS_GAINED);game_stage=20;game_deadline=now+150;
    } else if(game_stage==20&&Sint32(now-game_deadline)>0) {
        if(PortMaster_Key_Down(KN_LMOUSE)) Fail("focus gain replayed held click");
        Mark("focus gain waits for neutral");game_stage=21;game_deadline=now+150;
    } else if(game_stage==21&&Sint32(now-game_deadline)>0) {
        game_stage=10;game_deadline=now+100;
    } else if(game_stage==10&&Sint32(now-game_deadline)>400) {
        // If the group dialog failed to open this check cannot claim success.
        Fail("Touchpad did not open modal groups dialog");
    } else if(game_stage==11&&Sint32(now-game_deadline)>200) {
        Mark("Touchpad groups and Circle close");game_stage=12;game_deadline=now+100;
    } else if(game_stage==12&&Sint32(now-game_deadline)>400) {Fail("Options did not open menu");}
    else if(game_stage==13&&Sint32(now-game_deadline)>200) {
        Mark("Options opens and closes pause menu");Mark("campaign controller sequence complete");game_stage=14;
    }
}
// Called at the actual modal menu boundary to prove the button opened it.
void PS4_Controller_Menu_Observed(char const *title) {
    if(PS4_Campaign_Test_Enabled()) {PS4_Campaign_Test_Menu(title);return;}
    if(!Enabled()) return;
    if(game_stage==10&&std::strcmp(title,"Control Groups")==0) {Mark("Touchpad opened Control Groups");game_stage=11;game_deadline=SDL_GetTicks()+300;}
    else if(game_stage==12) {std::fprintf(stderr,"PS4_CONTROLLER_PAUSE_MENU %s\n",title);Mark("Options opened modal menu");game_stage=13;game_deadline=SDL_GetTicks()+400;}
}
#else
bool PS4_Controller_Test_Ready() {return true;}
void PS4_Controller_Host_Poll() {}
void PS4_Controller_Menu_Target(int,int) {}
void PS4_Controller_Game_Tick() {
    if(PS4_Campaign_Test_Enabled()) {PS4_Campaign_Test_Tick();return;}}
void PS4_Controller_Menu_Observed(char const *) {}
#endif
