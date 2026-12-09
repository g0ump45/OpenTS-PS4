/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "campaign_probe.h"
#ifdef OPENTS_PS4_HOST_TEST
#include "always.h"
#include "_map.h"
#include "_rect.h"
#include "_keyboar.h"
#include "tactical.h"
#include "_tactica.h"
#include "keyboard.h"
#include "globals.h"
#include "house.h"
#include "building.h"
#include "builtype.h"
#include "infantry.h"
#include "infatype.h"
#include "unit.h"
#include "factory.h"
#include "scenario.h"
#include "goptions.h"
#include "options.h"
#include "gamedirs.h"
#include "ccfile.h"
#include "event.h"
#include "portmaster_input.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <vector>
#include <string>
#include <algorithm>
namespace {
int stage=0,build_step=0,base_refineries=0,base_barracks=0,base_infantry=0;
Uint32 deadline=0,pulse_start=0,pulse_end=0;
uint32_t pulse=0;
bool complete=false,dumped=false,save_seen=false,load_seen=false;
int saved_frame=0,saved_money=0,saved_buildings=0,saved_infantry=0;
std::string saved_world;
char building_name[64]{};
void Snapshot(char const *name) {
    if(auto window=SDL_GetWindowFromID(1)) if(auto surface=SDL_GetWindowSurface(window)) {
        std::string path=User_File_Write_Name((std::string(name)+".bmp").c_str());SDL_SaveBMP(surface,path.c_str());
    }
}
void Fail(char const *text) {std::fprintf(stderr,"PS4_CAMPAIGN_FAIL stage=%d frame=%d %s\n",stage,Frame,text);Snapshot("failed");std::exit(74);}
void Mark(char const *text) {std::fprintf(stderr,"PS4_CAMPAIGN_PASS stage=%d frame=%d money=%d %s\n",stage,Frame,PlayerPtr?PlayerPtr->Available_Money():-1,text);}
void SetStage(int value,int seconds=120) {stage=value;deadline=SDL_GetTicks()+seconds*1000;}
void Pulse(uint32_t buttons,int delay=0) {pulse=buttons;pulse_start=SDL_GetTicks()+delay;pulse_end=pulse_start+100;}
int OwnedBuildings(int which=0) {int count=0;for(int i=0;i<Buildings.Count();++i) {auto b=Buildings[i];if(b&&b->IsActive&&!b->IsInLimbo&&b->House==PlayerPtr&&(which==0||(which==1&&b->Class->IsRefinery)||(which==2&&b->Class->ToBuild==RTTI_INFANTRY))) ++count;}return count;}
int OwnedInfantry() {int count=0;for(int i=0;i<Infantry.Count();++i) {auto u=Infantry[i];if(u&&u->IsActive&&!u->IsInLimbo&&u->House==PlayerPtr) ++count;}return count;}
std::string World() {
    std::vector<std::string> rows;
    for(int i=0;i<Buildings.Count();++i) {auto b=Buildings[i];if(b&&b->IsActive&&!b->IsInLimbo&&b->House==PlayerPtr)
        rows.push_back("B:"+std::string(b->Class->IniName.c_str())+":"+std::to_string(b->Position.X)+":"+std::to_string(b->Position.Y)+":"+std::to_string(b->Strength));}
    for(int i=0;i<Infantry.Count();++i) {auto u=Infantry[i];if(u&&u->IsActive&&!u->IsInLimbo&&u->House==PlayerPtr)
        rows.push_back("I:"+std::string(u->Class->IniName.c_str())+":"+std::to_string(u->Position.X)+":"+std::to_string(u->Position.Y)+":"+std::to_string(u->Strength));}
    std::sort(rows.begin(),rows.end());std::string out;for(auto const &row:rows) out+=row+"\n";return out;
}
bool Cameo(int kind) {
    for(int col=0;col<2;++col) {
        auto const &strip=Map.Column[col];
        for(int i=0;i<strip.BuildableCount;++i) {
            auto const &item=strip.Buildables[i];bool found=false;
            if(item.BuildableType==RTTI_BUILDINGTYPE) {auto type=BuildingTypes[item.BuildableID];found=kind==1?type->IsRefinery:kind==2&&type->ToBuild==RTTI_INFANTRY;
                if(found) std::snprintf(building_name,sizeof(building_name),"%s",type->IniName.c_str());}
            if(kind==3&&item.BuildableType==RTTI_INFANTRYTYPE) found=std::strcmp(InfantryTypes[item.BuildableID]->IniName.c_str(),"E1")==0;
            if(!found) continue;
            int slot=i-strip.TopIndex;if(slot<0||slot>=Map.Max_Visible()) continue;
            int x=SidebarRect.X+strip.X+32,y=SidebarRect.Y+strip.Y+slot*51+24;
            std::fprintf(stderr,"PS4_CAMPAIGN_CAMEO kind=%d type=%d id=%d x=%d y=%d\n",kind,int(item.BuildableType),item.BuildableID,x,y);
            PS4_Lab_Target(x,y);return true;
        }
    }
    return false;
}
bool Placement() {
    if(!Map.PendingObject||!Map.PendingObjectPtr||!Map.CursorSize) return false;
    for(int y=75;y<TacticalRect.Height-35;y+=8) for(int x=35;x<TacticalRect.Width-35;x+=8) {
        Cell cell;Coord coord;ObjectClass *object=nullptr;bool fog=false,shadow=false;
        Point2D p(x,y);
        if(!Map.Resolve_Point(p-TacticalRect.TopLeft,cell,coord,object,fog,shadow)||fog||shadow) continue;
        Cell origin=cell+Map.ZoneOffset;
        if(!static_cast<BuildingTypeClass const *>(Map.PendingObject)->Legal_Placement(origin,PlayerPtr)) continue;
        if(!Map.Passes_Proximity_Check(Map.PendingObject,Map.PendingHouse,Map.CursorSize,origin)||!Map.Passes_Shroud_Check(Map.PendingObject,Map.PendingHouse,Map.CursorSize,origin)) continue;
        std::fprintf(stderr,"PS4_CAMPAIGN_PLACEMENT type=%s cell=%d,%d cursor=%d,%d\n",building_name,origin.X,origin.Y,x,y);
        PS4_Lab_Target(x,y);return true;
    }
    return false;
}
void Dump() {
    CCFileClass map(Scen->ScenarioName);int size=map.Size();
    if(size>0&&size<16000000) {std::vector<char> bytes(size);if(map.Read(bytes.data(),size)==size) if(FILE *file=std::fopen(User_File_Write_Name("scenario-audit.map").c_str(),"wb")) {std::fwrite(bytes.data(),1,bytes.size(),file);std::fclose(file);}}
    dumped=true;
}
}
bool PS4_Campaign_Test_Enabled() {return SDL_getenv("OPENTS_PS4_CAMPAIGN_TEST")!=nullptr;}
bool PS4_Campaign_Test_Ready() {return complete;}
void PS4_Campaign_Test_Poll(PS4PadRaw &raw) {if(pulse&&Sint32(SDL_GetTicks()-pulse_end)<0) {if(Sint32(SDL_GetTicks()-pulse_start)>=0) raw.buttons=pulse;}else pulse=0;}
void PS4_Campaign_Test_Mouse(bool pressed,int queued_before) {
    for(int i=queued_before;i<int(OutList.size());++i) {
        auto const &e=OutList[i];if(e.Type==EventClass::PRODUCE||e.Type==EventClass::PLACE)
            std::fprintf(stderr,"PS4_CAMPAIGN_COMMAND type=%u stage=%d\n",unsigned(e.Type),stage);
    }
}
void PS4_Campaign_Test_Menu(char const *title) {
    if(!PS4_Campaign_Test_Enabled()) return;
    if(std::strstr(title,"failed")||std::strstr(title,"Failed")) Fail(title);
    if(stage==1&&std::strcmp(title,"Control Groups")==0) {PS4_Lab_Target(320,131);return;}
    if(stage>=20&&stage<=24) {
        if(std::strcmp(title,"Options")==0) {if(save_seen) {SetStage(24);Pulse(0x0008,250);}else PS4_Lab_Target(320,229);}
        else if(std::strcmp(title,"Save Game")==0) {
            if(save_seen) {SetStage(22);Pulse(0x0008,250);}else PS4_Lab_Target(320,103);
        } else if(std::strcmp(title,"Name Your Save")==0) PS4_Lab_Target(225,385);
        else if(std::strcmp(title,"Game saved")==0) {
            save_seen=true;saved_frame=Frame;saved_money=PlayerPtr->Available_Money();saved_buildings=OwnedBuildings();saved_infantry=OwnedInfantry();saved_world=World();
            std::fprintf(stderr,"PS4_CAMPAIGN_SAVED frame=%d money=%d buildings=%d infantry=%d\n",saved_frame,saved_money,saved_buildings,saved_infantry);
            Mark("controller menu save written");PS4_Lab_Target(320,405);
        }
    } else if(stage==26) {
        if(std::strcmp(title,"Options")==0) PS4_Lab_Target(320,201);
        else if(std::strcmp(title,"Load Game")==0) PS4_Lab_Target(320,145);
        else if(std::strcmp(title,"Load this save?")==0) PS4_Lab_Target(225,375);
    }
}
void PS4_Campaign_Load_Observed() {
    if(!PS4_Campaign_Test_Enabled()||stage!=26) return;
    std::fprintf(stderr,"PS4_CAMPAIGN_LOADED frame=%d money=%d buildings=%d infantry=%d\n",Frame,PlayerPtr->Available_Money(),OwnedBuildings(),OwnedInfantry());
    if(Frame!=saved_frame||PlayerPtr->Available_Money()!=saved_money||OwnedBuildings()!=saved_buildings||OwnedInfantry()!=saved_infantry||World()!=saved_world) Fail("loaded state differs from saved snapshot");
    load_seen=true;Mark("save/load restores frame, credits, owned structures, infantry positions and health");SetStage(30);
}
void PS4_Campaign_Test_Tick() {
    if(!dumped) Dump();
    if(SDL_getenv("OPENTS_PS4_CAMPAIGN_FAST")) Options.GameSpeed=1;
    if(stage&&Sint32(SDL_GetTicks()-deadline)>0) Fail("stage timeout");
    if(!PlayerPtr||!PortMaster_Battlefield_Input_Active()||PS4_Lab_Target_Busy()||pulse) return;
    if(stage==0&&Frame>=20&&SDL_getenv("OPENTS_PS4_SAVE_ONLY")) {
        Mark("independent save/load test begins before production prerequisites");Pulse(0x0008);SetStage(20);
    } else if(stage==0&&Frame>=20) {
        base_refineries=OwnedBuildings(1);base_barracks=OwnedBuildings(2);base_infantry=OwnedInfantry();
        std::fprintf(stderr,"PS4_CAMPAIGN_INITIAL refineries=%d barracks=%d infantry=%d credits=%d\n",base_refineries,base_barracks,base_infantry,PlayerPtr->Available_Money());
        for(int col=0;col<2;++col) for(int i=0;i<Map.Column[col].BuildableCount;++i) {auto const &v=Map.Column[col].Buildables[i];if(v.BuildableType==RTTI_BUILDINGTYPE) std::fprintf(stderr,"PS4_CAMPAIGN_BUILDABLE %s\n",BuildingTypes[v.BuildableID]->IniName.c_str());}
        Pulse(0x100000);SetStage(1);
    } else if(stage==1) {if(!Cameo(1)) Fail("refinery cameo unavailable");SetStage(10);
    } else if(stage==10) {
        auto f=PlayerPtr->BuildingFactory;
        if(f&&f->Has_Completed()&&!f->Is_Building()) {Mark("building production completed");Pulse(0x0002);SetStage(11);}
    } else if(stage==11) {if(Map.PendingObjectPtr) {if(!Placement()) Fail("no visible legal building site");SetStage(12);}}
    else if(stage==12) {
        int expected=build_step?base_barracks+1:base_refineries+1;
        if(OwnedBuildings(build_step?2:1)>=expected) {
            Mark(build_step?"barracks placed through L3 and Cross":"refinery placed through L3 and Cross");Snapshot(build_step?"barracks":"refinery");
            if(!build_step) {build_step=1;SetStage(13);}else SetStage(15);
        } else if(!Map.PendingObjectPtr) Fail("placement exited without new building");
    } else if(stage==13) {if(Cameo(2)) SetStage(10);}
    else if(stage==15) {if(Cameo(3)) SetStage(16);}
    else if(stage==16&&OwnedInfantry()>base_infantry) {
        Mark("new infantry produced from sidebar");Snapshot("production");Pulse(0x0008);SetStage(20);
    } else if(stage==23) {Pulse(0x0008);SetStage(24);}
    else if(stage==24) {if(!save_seen) Fail("save not observed");if(SDL_getenv("OPENTS_PS4_SAVE_ONLY")||Cameo(3)) SetStage(25);}
    else if(stage==25&&((SDL_getenv("OPENTS_PS4_SAVE_ONLY")&&Frame>saved_frame+120)||OwnedInfantry()>saved_infantry)) {
        Mark("world changed after save");Pulse(0x0008);SetStage(26);
    } else if(stage==30&&load_seen&&Frame>saved_frame+120) {
        Mark("simulation continues after load");Snapshot("loaded");complete=true;SetStage(31);Mark(SDL_getenv("OPENTS_PS4_SAVE_ONLY")?"independent save/load sequence complete":"base production save/load sequence complete");
    }
}
#else
bool PS4_Campaign_Test_Enabled(){return false;}
bool PS4_Campaign_Test_Ready(){return true;}
void PS4_Campaign_Test_Tick(){}
void PS4_Campaign_Test_Poll(PS4PadRaw&){}
void PS4_Campaign_Test_Menu(char const*){}
void PS4_Campaign_Test_Mouse(bool,int){}
void PS4_Campaign_Load_Observed(){}
#endif
