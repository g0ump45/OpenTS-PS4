/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 ******************************************************************************/

#include "always.h"
#include "tactical_controls.h"
#include "route_toolbar.h"
#include "portmaster_input.h"
#include "android_lan_game.h"
#include "portmaster_menu.h"
#include "portmaster_presentation.h"

#include "_keyboar.h"
#include "_rect.h"
#include "_tactica.h"
#include "_map.h"
#include "dbgprint.h"
#include "globals.h"
#include "init.h"
#include "movies.h"
#include "tactical.h"
#include "keyboard.h"
#include "video.h"
#include "gamedirs.h"
#include "sidebar.h"

#include <SDL.h>
#ifdef OPENTS_PS4
#include "pad_input.h"
#include "hid_input.h"
#include "controller_probe.h"
#ifdef OPENTS_PS4_HOST_TEST
#include "event.h"
#endif
#endif

namespace {
SDL_GameController *Controller = nullptr;
SDL_JoystickID ControllerId = -1;
Uint32 LastMove = 0;
#ifdef OPENTS_PS4
PS4PadState PadState;
PS4TouchGesture TouchGesture;
unsigned PhysicalModifiers=0;
bool PadBlocked=false;
bool PadFocused=true;
float CursorRemainderX=0,CursorRemainderY=0;
#endif
bool LeftHeld = false;
bool RightHeld = false;
unsigned ClickSources[2]{};
bool QuitRequested = false;
bool KeysHeld[256]{};
int ControlButtons[PM_CONTROL_COUNT] = {SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B,
	SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_START, SDL_CONTROLLER_BUTTON_X,
	SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
#ifdef OPENTS_PS4
    SDL_CONTROLLER_BUTTON_LEFTSTICK
#else
    -1
#endif
, -1, -1};
int CursorSpeed = 6;
int CaptureAction = -1;
int CapturedButton = -1;
bool ControlsLoaded = false;
bool NameEntryActive = false;
int NameEntryLetter = 0;
int NameEntryPendingKey = 0;

// A finger can move the building ghost freely. Only a new tap on the
// previously previewed map cell can commit the pending building.
struct TouchBuildPreview {
    ObjectClass const *object = nullptr;
    Cell cell{};
    bool tracking = false, confirm = false;
    void begin(Point2D point) {
        Cell next = TacticalMap->Pixel_To_Cell(point);
        confirm = object && object == Map.PendingObjectPtr && next == cell;
        object = Map.PendingObjectPtr;
        cell = next;
        tracking = true;
        move(point);
    }
    void move(Point2D point) {
        if (!TacticalMap || !object || object != Map.PendingObjectPtr || !TacticalRect.Is_Point_Within(point)) {
            object = nullptr;
            confirm = false;
            return;
        }
        Cell next = TacticalMap->Pixel_To_Cell(point);
        if (!(next == cell)) confirm = false;
        cell = next;
        Keyboard->Set_Mouse_Position(point.X,point.Y);
        Map.Message_Handler(nullptr, WM_MOUSEMOVE, 0, MAKELPARAM(point.X,point.Y));
    }
    bool finish(Point2D point) {
        move(point);
        tracking = false;
        if (!confirm) return false;
        object = nullptr;
        return true;
    }
} buildPreview;

struct SidebarFinger {
    int column=-1, x=0,y=0,last=0;
    Uint32 down=0;
    bool dragged=false;
    bool begin(Point2D pt){
        column=-1;
        if(!Map.IsSidebarActive)return false;
        for(int i=0;i<2;i++){
            int dx=pt.X-SidebarRect.X-Map.Column[i].X,dy=pt.Y-SidebarRect.Y-Map.Column[i].Y;
            if(dx>=0 && dx<SidebarClass::StripClass::OBJECT_WIDTH && dy>=0 && dy<Map.Max_Visible()*SidebarClass::StripClass::OBJECT_HEIGHT){
                column=i;x=pt.X;y=last=pt.Y;down=SDL_GetTicks();dragged=false;return true;
            }
        }
        return false;
    }
    void move(Point2D pt){
        if(column<0)return;
        if(abs(pt.X-x)>=10 || abs(pt.Y-y)>=10)dragged=true;
        int step=SidebarClass::StripClass::OBJECT_HEIGHT/2;
        while(abs(pt.Y-last)>=step){
            bool up=pt.Y>last;
            Map.Scroll(up,column);
            last+=up?step:-step;
        }
    }
    bool held()const{return SDL_GetTicks()-down>=500;}
} production;
SDL_FingerID ActiveFinger = -1;
constexpr int RawJoystickButtonCount = 256;

void Load_Controls()
{
	if (ControlsLoaded) return;
	ControlsLoaded = true;
	FILE *file = std::fopen(User_File_Write_Name(
#ifdef OPENTS_PS4
        "DS4-CONTROLS.cfg"
#else
        "PORTMASTER-CONTROLS.cfg"
#endif
).c_str(), "r");
	if (!file) return;
	int version = 0, values[PM_CONTROL_COUNT]{};
	bool valid = std::fscanf(file, "%d", &version) == 1 && (version >= 1 && version <= 3);
	for (int i = 0; i < (version == 1 ? 8 : version == 2 ? 9 : PM_CONTROL_COUNT); ++i)
		valid = valid && std::fscanf(file, "%d", &values[i]) == 1;
	int speed = CursorSpeed;
	valid = valid && std::fscanf(file, "%d", &speed) == 1;
	std::fclose(file);
	if (!valid) return;
	for (int i = 0; i < (version == 1 ? 8 : version == 2 ? 9 : PM_CONTROL_COUNT); ++i)
		if (values[i] == -1 || (values[i] >= 0 && values[i] < SDL_CONTROLLER_BUTTON_MAX + RawJoystickButtonCount)) ControlButtons[i] = values[i];
	for (int i = 0; i < PM_CONTROL_COUNT; ++i) {
		if (ControlButtons[i] < 0) continue;
		for (int earlier = 0; earlier < i; ++earlier) {
			if (ControlButtons[earlier] == ControlButtons[i]) {
				ControlButtons[i] = -1;
				break;
			}
		}
	}
	CursorSpeed = std::clamp(speed, 1, 16);
}

unsigned short Virtual_Key(SDL_Keycode key)
{
	if (key >= SDLK_a && key <= SDLK_z) return 'A' + key - SDLK_a;
	if (key >= SDLK_0 && key <= SDLK_9) return '0' + key - SDLK_0;
	if (key >= SDLK_F1 && key <= SDLK_F12) return VK_F1 + key - SDLK_F1;
	switch (key) {
		case SDLK_ESCAPE: return VK_ESCAPE;
		case SDLK_SPACE: return VK_SPACE;
		case SDLK_BACKSPACE: return VK_BACK;
		case SDLK_TAB: return VK_TAB;
		case SDLK_RETURN: case SDLK_KP_ENTER: return VK_RETURN;
		case SDLK_LEFT: return VK_LEFT;
		case SDLK_RIGHT: return VK_RIGHT;
		case SDLK_UP: return VK_UP;
		case SDLK_DOWN: return VK_DOWN;
		case SDLK_HOME: return VK_HOME;
		case SDLK_END: return VK_END;
		case SDLK_PAGEUP: return VK_PRIOR;
		case SDLK_PAGEDOWN: return VK_NEXT;
		case SDLK_INSERT: return VK_INSERT;
		case SDLK_DELETE: return VK_DELETE;
        case SDLK_MINUS:return 0xbd;case SDLK_EQUALS:case SDLK_PLUS:return 0xbb;
        case SDLK_SEMICOLON:return 0xba;case SDLK_COMMA:return 0xbc;case SDLK_PERIOD:return 0xbe;
        case SDLK_SLASH:return 0xbf;case SDLK_BACKQUOTE:return 0xc0;case SDLK_LEFTBRACKET:return 0xdb;
        case SDLK_BACKSLASH:return 0xdc;case SDLK_RIGHTBRACKET:return 0xdd;case SDLK_QUOTE:return 0xde;
		case SDLK_LSHIFT: return VK_SHIFT;
		case SDLK_RSHIFT: return VK_SHIFT;
		case SDLK_LCTRL: return VK_CONTROL;
		case SDLK_RCTRL: return VK_CONTROL;
		case SDLK_LALT: return VK_MENU;
		case SDLK_RALT: return VK_MENU;
		default: return 0;
	}
}

void Update_Keyboard(SDL_KeyboardEvent const & event)
{
	unsigned short key = Virtual_Key(event.keysym.sym);
	if (!Keyboard || !key) return;
	bool const pressed = event.type == SDL_KEYDOWN;
	KeysHeld[key] = pressed;
	auto const mods = event.keysym.mod;
#ifdef OPENTS_PS4
    PhysicalModifiers=mods;
    KeysHeld[VK_SHIFT]=(mods&KMOD_SHIFT)||(!PadBlocked&&PadState.axes[SDL_CONTROLLER_AXIS_TRIGGERRIGHT]>8192);
    KeysHeld[VK_CONTROL]=(mods&KMOD_CTRL)!=0;KeysHeld[VK_MENU]=(mods&KMOD_ALT)!=0;
#endif
	if (mods & KMOD_SHIFT) key |= WWKEY_SHIFT_BIT;
	if (mods & KMOD_CTRL) key |= WWKEY_CTRL_BIT;
	if (mods & KMOD_ALT) key |= WWKEY_ALT_BIT;
	if (!pressed) key |= WWKEY_RLS_BIT;
	Keyboard->Put(key);
}

void Set_Pointer_From_Frame(int x, int y)
{
	if (!Keyboard) return;
	auto const & scale = Video_Get_Scale_Info();
	if (scale.GameWidth <= 0 || scale.GameHeight <= 0) return;
	int left, top, width, height;
	PortMaster_Presentation_Bounds(left, top, width, height);
	Point2D const point = PortMaster_Pointer_From_Frame(
		Point2D(std::clamp(x, left, left + width - 1), std::clamp(y, top, top + height - 1)));
	Keyboard->Set_Mouse_Position(point.X, point.Y);
#ifdef OPENTS_PS4
    if(PortMaster_Battlefield_Input_Active())
        Map.Message_Handler(nullptr,WM_MOUSEMOVE,KeysHeld[VK_SHIFT]?0x0004u:0,MAKELPARAM(point.X,point.Y));
#endif
    Video_Mark_Dirty();
}

bool Set_Pointer_From_Window(float x, float y)
{
	int frame_x = 0, frame_y = 0;
	if (!PortMaster_Map_Window_To_Frame(x, y, frame_x, frame_y)) return false;
	Set_Pointer_From_Frame(frame_x, frame_y);
	return true;
}

bool FieldInput(touch_shortcuts::Phase phase, int x,int y) {
    using touch_shortcuts::Phase;
    if(touch_shortcuts::menuDepth.load() || !ScenarioActive || !GameInFocus || Movie_Is_Playing())return false;
    auto& bar=route_ui::bar;
    static bool routeTouch=false;
    if(phase==Phase::Down)routeTouch=bar.visible&&Map.IsWaypointMode&&bar.down(x,y);
    if(routeTouch){
        if(phase==Phase::Up){bar.up(x,y);routeTouch=false;}
        if(phase==Phase::Extra||phase==Phase::Cancel){bar.pressed=route_ui::None;if(phase==Phase::Cancel)routeTouch=false;}
        return true;
    }
    if(field2::open||field2::line||field2::consume){
        using namespace field2;
        if(phase==Phase::Cancel||phase==Phase::Extra){reset();return true;}
        if(phase==Phase::Down){x0=x;field2::y0=y;drag=true;}
        x1=x;field2::y1=y;
        if(phase==Phase::Up){
            if(drag&&field2::open){
                if(abs(x-cx)<34&&abs(y-cy)<18&&abs(x0-cx)<34&&abs(field2::y0-cy)<18)pending="@Visibility";
                for(int i=0;i<8;i++)if(abs(x-cx-dx[i])<35&&abs(y-cy-dy[i])<20)pending=orders[slots[i]];
            }else if(drag&&line&&abs(x1-x0)+abs(field2::y1-field2::y0)>16)pending="@Form";
            drag=field2::open=line=consume=false;
        }
        return true;
    }
    return false;
}

void SendClick(unsigned short key, bool pressed, bool &held)
{
    static bool uiHeld=false;
    if(key==KN_RMOUSE&&pressed&&touch_shortcuts::panel.cancel_target())return;
    if(Keyboard && key==KN_LMOUSE && (pressed || uiHeld)){
        auto point=PortMaster_Pointer_To_Frame(Keyboard->Get_Mouse_Position());
        bool handled=FieldInput(pressed?touch_shortcuts::Phase::Down:touch_shortcuts::Phase::Up,point.X,point.Y) || touch_shortcuts::panel.touch(pressed?touch_shortcuts::Phase::Down:touch_shortcuts::Phase::Up,
            point.X,point.Y,std::int64_t(SDL_GetTicks())*1000000LL);
        if(!pressed)uiHeld=false;
        if(handled){uiHeld=pressed;Video_Mark_Dirty();return;}
    }

	if (pressed == held || !Keyboard) {
		return;
	}

	Point2D const point = Keyboard->Get_Mouse_Position();
    int chatX;
    if (key == KN_LMOUSE && pressed && PortMaster_Match_Chat_Button(chatX) && point.Y >= 0 && point.Y < 16
        && point.X >= chatX && point.X < chatX + 64) {
        SpecialDialog = SDLG_CHAT;
        return;
    }
	if (Keyboard->Put_Mouse_Message(key, point.X, point.Y, !pressed)) {
		held = pressed;
		UINT const message = key == KN_LMOUSE
			? (pressed ? WM_LBUTTONDOWN : WM_LBUTTONUP)
			: (pressed ? WM_RBUTTONDOWN : WM_RBUTTONUP);
#ifdef OPENTS_PS4_HOST_TEST
        int queued_before=int(OutList.size());
#endif
        Map.Message_Handler(nullptr, message,
#ifdef OPENTS_PS4
            KeysHeld[VK_SHIFT]?0x0004u:0,
#else
            0,
#endif
            MAKELPARAM(point.X, point.Y));
#ifdef OPENTS_PS4_HOST_TEST
        if(key==KN_LMOUSE) PS4_Controller_Mouse_Dispatched(pressed,queued_before);
#endif
    }
}

void OwnedClick(int source,unsigned short key,bool pressed){
    unsigned &mask=ClickSources[key==KN_RMOUSE?1:0];
    if(pressed)mask|=1u<<source;else mask&=~(1u<<source);
    SendClick(key,mask!=0,key==KN_RMOUSE?RightHeld:LeftHeld);
}
void ReleasePadClicks(){
#ifdef OPENTS_PS4
    if(((ClickSources[0]==1&&LeftHeld)||(ClickSources[1]==1&&RightHeld))&&ScenarioActive&&TacticalActive)Map.Abort_Drag_Select();
#endif
    OwnedClick(0,KN_LMOUSE,false);OwnedClick(0,KN_RMOUSE,false);
}
void ReleaseClicks()
{
    field2::reset();route_ui::bar.hide();
	touch_shortcuts::panel.touch(touch_shortcuts::Phase::Cancel,0,0,0);
    ClickSources[0]=ClickSources[1]=0;
#ifdef OPENTS_PS4
    // Focus/disconnect must cancel a drag, not commit an order at its endpoint.
    if((LeftHeld||RightHeld)&&ScenarioActive&&TacticalActive) Map.Abort_Drag_Select();
#endif
	SendClick(KN_LMOUSE, false, LeftHeld);
	SendClick(KN_RMOUSE, false, RightHeld);
}

void FindController()
{
	SDL_JoystickEventState(SDL_ENABLE);
	SDL_GameControllerEventState(SDL_ENABLE);
	for (int index = 0; index < SDL_NumJoysticks(); ++index) {
		if (!SDL_IsGameController(index)) {
			continue;
		}
		Controller = SDL_GameControllerOpen(index);
		if (Controller) {
			ControllerId = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(Controller));
			DebugString("PortMaster controller: %s\n", SDL_GameControllerName(Controller));
			return;
		}
	}
}

int AxisMovement(Sint16 value)
{
	return std::abs(static_cast<int>(value)) >= 8192 ? value / (16000 / CursorSpeed) : 0;
}

#ifdef OPENTS_PS4
Sint16 PadAxis(SDL_GameControllerAxis axis) {return PadState.axes[axis];}
int PadButton(SDL_GameControllerButton button) {return PadState.buttons[button];}
#else
Sint16 PadAxis(SDL_GameControllerAxis axis) {return SDL_GameControllerGetAxis(Controller,axis);}
int PadButton(SDL_GameControllerButton button) {return SDL_GameControllerGetButton(Controller,button);}
#endif
void MovePointer()
{
	Uint32 const now = SDL_GetTicks();
	if (
#ifdef OPENTS_PS4
        !PadState.connected || PadBlocked || !PadFocused ||
#else
        !Controller ||
#endif
        !Keyboard || now - LastMove < 16) {
		return;
	}
	#ifdef OPENTS_PS4
    float const elapsed=std::min<Uint32>(now-LastMove,50)/1000.0f;
#endif
    LastMove = now;

#ifdef OPENTS_PS4
    // Continuous deadzone/curve and elapsed time prevent an abrupt jump at
    // the deadzone edge and polling-rate-dependent cursor speed.
    auto velocity=[](Sint16 raw) {
        float value=std::abs(int(raw))/32768.0f;
        if(value<=0.20f) return 0.0f;
        value=(value-0.20f)/0.80f;
        return (raw<0?-1.0f:1.0f)*value*value;
    };
    bool const precision=PadAxis(SDL_CONTROLLER_AXIS_TRIGGERLEFT)>8192;
    float const speed=CursorSpeed*60.0f*(precision?0.25f:1.0f);
    CursorRemainderX+=(velocity(PadAxis(SDL_CONTROLLER_AXIS_LEFTX))*speed+
        (PadButton(SDL_CONTROLLER_BUTTON_DPAD_RIGHT)-PadButton(SDL_CONTROLLER_BUTTON_DPAD_LEFT))*speed*0.35f)*elapsed;
    CursorRemainderY+=(velocity(PadAxis(SDL_CONTROLLER_AXIS_LEFTY))*speed+
        (PadButton(SDL_CONTROLLER_BUTTON_DPAD_DOWN)-PadButton(SDL_CONTROLLER_BUTTON_DPAD_UP))*speed*0.35f)*elapsed;
    int const dx=int(CursorRemainderX),dy=int(CursorRemainderY);
    CursorRemainderX-=dx;CursorRemainderY-=dy;
#else
    int const dx = AxisMovement(PadAxis(SDL_CONTROLLER_AXIS_LEFTX)) +
        CursorSpeed * (PadButton(SDL_CONTROLLER_BUTTON_DPAD_RIGHT)-PadButton(SDL_CONTROLLER_BUTTON_DPAD_LEFT));
    int const dy = AxisMovement(PadAxis(SDL_CONTROLLER_AXIS_LEFTY)) +
        CursorSpeed * (PadButton(SDL_CONTROLLER_BUTTON_DPAD_DOWN)-PadButton(SDL_CONTROLLER_BUTTON_DPAD_UP));
#endif

	auto const &scale = Video_Get_Scale_Info();
	if ((dx || dy) && scale.GameWidth > 0 && scale.GameHeight > 0) {
		Point2D const point = PortMaster_Pointer_To_Frame(Keyboard->Get_Mouse_Position());
		Set_Pointer_From_Frame(point.X + dx, point.Y + dy);
	}

	if (PortMaster_Battlefield_Input_Active() && !LeftHeld && !RightHeld) {
		int pan_x = AxisMovement(PadAxis(SDL_CONTROLLER_AXIS_RIGHTX));
        int pan_y = AxisMovement(PadAxis(SDL_CONTROLLER_AXIS_RIGHTY));
#ifdef OPENTS_PS4
        pan_x=int(velocity(PadAxis(SDL_CONTROLLER_AXIS_RIGHTX))*600*elapsed);
        pan_y=int(velocity(PadAxis(SDL_CONTROLLER_AXIS_RIGHTY))*600*elapsed);
#endif
		if (pan_x) {
			int distance = std::abs(pan_x) * 2;
			Map.Scroll_Map(pan_x > 0 ? FACING_E : FACING_W, distance, true);
		}
		if (pan_y) {
			int distance = std::abs(pan_y) * 2;
			Map.Scroll_Map(pan_y > 0 ? FACING_S : FACING_N, distance, true);
		}
	}
}

constexpr int RawButtonBase = SDL_CONTROLLER_BUTTON_MAX;

bool Raw_Button_Is_Mapped(Uint8 button)
{
	if (!Controller) return false;
	for (int index = 0; index < SDL_CONTROLLER_BUTTON_MAX; ++index) {
		SDL_GameControllerButtonBind const bind = SDL_GameControllerGetBindForButton(
			Controller, static_cast<SDL_GameControllerButton>(index));
		if (bind.bindType == SDL_CONTROLLER_BINDTYPE_BUTTON && bind.value.button == button) return true;
	}
	return false;
}

void Handle_Button_Event(int button, bool pressed, bool &group_menu_open, bool &open_groups)
{
	if (!Keyboard) return;
	if (CaptureAction >= 0) {
		if (pressed) {
			for (int action = 0; action < PM_CONTROL_COUNT; ++action) {
				if (action != CaptureAction && ControlButtons[action] == button) ControlButtons[action] = -1;
			}
			ControlButtons[CaptureAction] = button;
			CapturedButton = button;
			CaptureAction = -1;
		}
		return;
	}
	if (NameEntryActive) {
		if (pressed) {
			switch (button) {
				case SDL_CONTROLLER_BUTTON_DPAD_LEFT: NameEntryLetter = (NameEntryLetter + 26) % 27; break;
				case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: NameEntryLetter = (NameEntryLetter + 1) % 27; break;
				case SDL_CONTROLLER_BUTTON_DPAD_UP: NameEntryLetter = (NameEntryLetter + 13) % 27; break;
				case SDL_CONTROLLER_BUTTON_DPAD_DOWN: NameEntryLetter = (NameEntryLetter + 14) % 27; break;
				case SDL_CONTROLLER_BUTTON_A: NameEntryPendingKey = NameEntryLetter == 26 ? 32 : 'A' + NameEntryLetter; break;
				case SDL_CONTROLLER_BUTTON_B: NameEntryPendingKey = KN_BACKSPACE; break;
				default:
					if (button == ControlButtons[PM_CONTROL_OPTIONS]) NameEntryPendingKey = KN_RETURN;
					break;
			}
		}
		return;
	}
    if (button == ControlButtons[PM_CONTROL_OPTIONS]) {
		Keyboard->Put(pressed ? KN_ESC : KN_ESC | KN_RLSE_BIT);
		#ifdef OPENTS_PS4
        KeysHeld[VK_ESCAPE]=pressed;
#endif
        if (pressed) DebugString("PortMaster: Options button received (%d).\n", button);
		return;
	}
	if (button == ControlButtons[PM_CONTROL_LEFT_CLICK]) {
		OwnedClick(0,KN_LMOUSE,pressed);
	} else if (button == ControlButtons[PM_CONTROL_RIGHT_CLICK] && !group_menu_open) {
		OwnedClick(0,KN_RMOUSE,pressed);
	} else if (button == ControlButtons[PM_CONTROL_GROUPS] ||
		(button == ControlButtons[PM_CONTROL_RIGHT_CLICK] && group_menu_open)) {
		if (pressed) {
			if (group_menu_open) Keyboard->Put(KN_ESC);
			else if (PortMaster_Battlefield_Input_Active() && !LeftHeld && !RightHeld) open_groups = true;
		}
	} else if (pressed && PortMaster_Battlefield_Input_Active() &&
		!LeftHeld && !RightHeld && !Map.PendingObjectPtr) {
		if (button == ControlButtons[PM_CONTROL_ALL_UNITS]) Execute_Command("AllUnits");
        else if (button == ControlButtons[PM_CONTROL_SCATTER]) Execute_Command("ScatterObject");
        else if (button == ControlButtons[PM_CONTROL_SELECT_TYPE]) {
			Execute_Command("SelectType");
		} else if (button == ControlButtons[PM_CONTROL_PLACE_READY_BUILDING]) {
			if (Map.Place_Ready_Building()) Video_Mark_Dirty();
		} else if (button == ControlButtons[PM_CONTROL_ATTACK_MOVE]) {
			Point2D const cursor = Keyboard->Get_Mouse_Position();
			if (TacticalRect.Is_Point_Within(cursor)) {
				Cell const cell = TacticalMap->Pixel_To_Cell(cursor);
				if (Map.In_Radar(cell)) Map.Active_Click(nullptr, cell, ACTION_PATROL_WAYPOINT);
			}
		}
#ifdef OPENTS_PS4
        else if(button==SDL_CONTROLLER_BUTTON_RIGHTSTICK) Execute_Command(PadAxis(SDL_CONTROLLER_AXIS_TRIGGERLEFT)>8192?"StopObject":"DeployObject");
#endif
        else if (button == ControlButtons[PM_CONTROL_ZOOM_OUT]) PortMaster_Adjust_Zoom(-1);
		else if (button == ControlButtons[PM_CONTROL_ZOOM_IN]) PortMaster_Adjust_Zoom(1);
	}
}
}

int PortMaster_Control_Button(int action) { Load_Controls(); return action >= 0 && action < PM_CONTROL_COUNT ? ControlButtons[action] : -1; }
int PortMaster_Captured_Button() { return CapturedButton; }
void PortMaster_Begin_Button_Capture(int action) { CaptureAction = action; CapturedButton = -1; }
void PortMaster_Cancel_Button_Capture() { CaptureAction = -1; }
int PortMaster_Cursor_Speed() { Load_Controls(); return CursorSpeed; }
void PortMaster_Adjust_Cursor_Speed(int delta) { Load_Controls(); CursorSpeed = std::clamp(CursorSpeed + delta, 1, 16); }
const char *PortMaster_Button_Name(int button)
{
	static const char *names[] = {
#ifdef OPENTS_PS4
        "Cross", "Circle", "Square", "Triangle", "Touchpad", "PS", "Options",
#else
        "A", "B", "X", "Y", "Back", "Guide", "Start",
#endif
        "L3", "R3", "L1", "R1", "D-pad Up", "D-pad Down", "D-pad Left", "D-pad Right", "Misc", "Paddle 1", "Paddle 2", "Paddle 3", "Paddle 4", "Touchpad"};
	static char raw_name[32];
	if (button >= 0 && button < static_cast<int>(SDL_arraysize(names))) return names[button];
	if (button >= SDL_CONTROLLER_BUTTON_MAX && button < SDL_CONTROLLER_BUTTON_MAX + RawJoystickButtonCount) {
		std::snprintf(raw_name, sizeof(raw_name), "Button %d", button - SDL_CONTROLLER_BUTTON_MAX);
		return raw_name;
	}
	return button >= 0 ? "Other" : "Unassigned";
}
void PortMaster_Set_Name_Entry(bool active) { NameEntryActive = active; NameEntryLetter = 0; NameEntryPendingKey = 0; }
int PortMaster_Name_Entry_Letter() { return NameEntryLetter; }
bool PortMaster_Name_Entry_Active() { return NameEntryActive; }
int PortMaster_Take_Name_Entry_Key() { int key = NameEntryPendingKey; NameEntryPendingKey = 0; return key; }
bool PortMaster_Save_Controls()
{
	Load_Controls();
	std::string path = User_File_Write_Name(
#ifdef OPENTS_PS4
        "DS4-CONTROLS.cfg"
#else
        "PORTMASTER-CONTROLS.cfg"
#endif
), temporary = path + ".tmp";
	FILE *file = std::fopen(temporary.c_str(), "w");
	if (!file) return false;
	bool ok = std::fprintf(file, "3") > 0;
	for (int value : ControlButtons) ok = ok && std::fprintf(file, " %d", value) > 0;
	ok = ok && std::fprintf(file, " %d\n", CursorSpeed) > 0;
	bool closed = std::fclose(file) == 0;
	return ok && closed && std::rename(temporary.c_str(), path.c_str()) == 0;
}

bool PortMaster_Battlefield_Input_Active()
{
	return PortMaster_Presentation_Is_Game() && GameActive && ScenarioActive && TacticalActive && TacticalMap &&
		SpecialDialog == SDLG_NONE && !IgnoreInput && !Movie_Is_Playing();
}

bool PortMaster_Key_Down(unsigned short key)
{
	switch (key) {
		case KN_LMOUSE: return LeftHeld;
		case KN_RMOUSE: return RightHeld;
		default: return key < 256 && KeysHeld[key];
	}
}

void PortMaster_Open_Input()
{
	Load_Controls();
	#ifdef OPENTS_PS4
    QuitRequested=false;PadState={};PadBlocked=true;PadFocused=true;LastMove=SDL_GetTicks();
    PS4_Pad_Open();PS4_HID_Open();PhysicalModifiers=0;TouchGesture={};
#else
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
	if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) == 0) {
		FindController();
		if (!Controller) {
			DebugString("PortMaster: no SDL game controller detected (%d joystick devices).\n", SDL_NumJoysticks());
		}
	}
#endif
}

static void CloseController()
{
	ReleaseClicks();
	if (Controller) {
		SDL_GameControllerClose(Controller);
		Controller = nullptr;
		ControllerId = -1;
	}
}

void PortMaster_Close_Input()
{
	CloseController();
	#ifdef OPENTS_PS4
    PS4_HID_Close();PS4_Pad_Close();PadState={};
#else
    SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);
#endif
}

bool PortMaster_Quit_Requested()
{
	return QuitRequested;
}

void PortMaster_Poll_Input()
{
	static bool group_menu_open = false;
	bool open_groups = false;
#ifdef OPENTS_PS4
    PS4_Controller_Host_Poll();
    PS4PadState const next=PS4_Pad_Poll();
    // Do not carry buttons, clicks or stick motion across focus loss or a
    // disconnect. Re-arm only after all buttons/triggers/sticks are neutral.
    if(!next.connected) {
        if(PadState.connected)ReleasePadClicks();
        if(KeysHeld[VK_ESCAPE]&&Keyboard) Keyboard->Put(KN_ESC|KN_RLSE_BIT);
        KeysHeld[VK_ESCAPE]=false;PadBlocked=true;
        CursorRemainderX=CursorRemainderY=0;
    }
    bool neutral=true;
    for(bool down:next.buttons) neutral=neutral&&!down;
    for(int i=0;i<SDL_CONTROLLER_AXIS_MAX;++i) neutral=neutral&&std::abs(int(next.axes[i]))<8192;
    if(PadBlocked&&next.connected) ReleasePadClicks();
    if(PadBlocked&&PadFocused&&next.connected&&neutral&&!LeftHeld&&!RightHeld) PadBlocked=false;
    KeysHeld[VK_SHIFT]=(PhysicalModifiers&KMOD_SHIFT)||(!PadBlocked&&next.axes[SDL_CONTROLLER_AXIS_TRIGGERRIGHT]>8192);
    PS4PadState const previous=PadState;
    PadState=next; // chords read axes from the same sample as the button edge
    if(!PadBlocked) {
        for(int i=0;i<SDL_CONTROLLER_BUTTON_MAX;++i)
            if(next.buttons[i]!=previous.buttons[i])
                Handle_Button_Event(i,next.buttons[i],group_menu_open,open_groups);
    }

#endif
#ifdef OPENTS_PS4
    auto hid=PS4_HID_Poll(PadFocused);
    for(auto const &key:hid.keys)Update_Keyboard(key);
    for(auto const &mouse:hid.mouse){
        if(!mouse.connected&&((ClickSources[0]==2&&LeftHeld)||(ClickSources[1]==2&&RightHeld))&&ScenarioActive&&TacticalActive)Map.Abort_Drag_Select();
        if(Keyboard&&(mouse.x||mouse.y)){
            auto p=PortMaster_Pointer_To_Frame(Keyboard->Get_Mouse_Position());
            Set_Pointer_From_Frame(p.X+mouse.x,p.Y+mouse.y);
        }
        OwnedClick(1,KN_LMOUSE,(mouse.buttons&1)!=0);
        OwnedClick(1,KN_RMOUSE,(mouse.buttons&2)!=0);
        if(mouse.wheel&&PortMaster_Battlefield_Input_Active())PortMaster_Adjust_Zoom(mouse.wheel>0?1:-1);
    }
    auto gesture=TouchGesture.Update(next.fingers,next.touch,PadFocused&&!PadBlocked&&PortMaster_Battlefield_Input_Active()&&!LeftHeld&&!RightHeld);
    if(gesture.zoom)PortMaster_Adjust_Zoom(gesture.zoom);
    static int swipe=0;
    if(next.fingers==1 && Keyboard && Map.IsSidebarActive && SidebarRect.Is_Point_Within(Keyboard->Get_Mouse_Position())){
        swipe-=gesture.panY;
        int col=Keyboard->Get_Mouse_Position().X < SidebarRect.X+SidebarClass::COLUMN_TWO_X ? 0 : 1;
        while(std::abs(swipe)>=25){Map.Scroll(swipe>0,col);swipe+=swipe>0?-25:25;}
        gesture.panX=gesture.panY=0;
    } else swipe=0;
    if(gesture.panX){int distance=std::abs(gesture.panX);Map.Scroll_Map(gesture.panX>0?FACING_E:FACING_W,distance,true);}
    if(gesture.panY){int distance=std::abs(gesture.panY);Map.Scroll_Map(gesture.panY>0?FACING_S:FACING_N,distance,true);}
#endif
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
		switch (event.type) {
		#ifndef OPENTS_PS4
        case SDL_CONTROLLERDEVICEADDED:
			if (!Controller) {
				FindController();
			}
			break;
		case SDL_CONTROLLERDEVICEREMOVED:
			if (event.cdevice.which == ControllerId) {
				CloseController();
				FindController();
			}
			break;
		case SDL_CONTROLLERBUTTONDOWN:
		case SDL_CONTROLLERBUTTONUP:
			if (event.cbutton.which == ControllerId && Keyboard) {
				Handle_Button_Event(event.cbutton.button, event.type == SDL_CONTROLLERBUTTONDOWN,
					group_menu_open, open_groups);
			}
			break;
		case SDL_JOYBUTTONDOWN:
		case SDL_JOYBUTTONUP:
			if (event.jbutton.which == ControllerId && Keyboard && !Raw_Button_Is_Mapped(event.jbutton.button)) {
				Handle_Button_Event(RawButtonBase + event.jbutton.button,
					event.type == SDL_JOYBUTTONDOWN, group_menu_open, open_groups);
			}
			break;
#endif
        case SDL_KEYDOWN:
		case SDL_KEYUP:
			Update_Keyboard(event.key);
			break;
		case SDL_MOUSEMOTION:
			if (event.motion.which != SDL_TOUCH_MOUSEID )
				Set_Pointer_From_Window(event.motion.x, event.motion.y);
			break;
		case SDL_MOUSEBUTTONDOWN:
		case SDL_MOUSEBUTTONUP:
			if (event.button.which != SDL_TOUCH_MOUSEID ) {
				bool const pressed = event.type == SDL_MOUSEBUTTONDOWN;
				bool const inside = Set_Pointer_From_Window(event.button.x, event.button.y);
				if (inside || !pressed) {
					if (event.button.button == SDL_BUTTON_LEFT) OwnedClick(2,KN_LMOUSE,pressed);
					else if (event.button.button == SDL_BUTTON_RIGHT) OwnedClick(2,KN_RMOUSE,pressed);
				}
			}
			break;
        case SDL_MOUSEWHEEL:
            if(PortMaster_Battlefield_Input_Active()&&event.wheel.y)PortMaster_Adjust_Zoom(event.wheel.y>0?1:-1);
            break;
		case SDL_FINGERDOWN:
            if(!Map.PendingObjectPtr) buildPreview={};
			if (ActiveFinger < 0) {
				SDL_Window *window = SDL_GetKeyboardFocus();
				if (!window) window = SDL_GetMouseFocus();
				int window_width = 0, window_height = 0;
				if (window) SDL_GetWindowSize(window, &window_width, &window_height);
				if (window && window_width > 0 && window_height > 0 &&
					Set_Pointer_From_Window(event.tfinger.x * window_width, event.tfinger.y * window_height)) {
					ActiveFinger = event.tfinger.fingerId;
					if(Keyboard && PortMaster_Battlefield_Input_Active() && production.begin(Keyboard->Get_Mouse_Position())) {
                        buildPreview={};
                    } else if(Keyboard && PortMaster_Battlefield_Input_Active() && Map.PendingObjectPtr &&
                        TacticalRect.Is_Point_Within(Keyboard->Get_Mouse_Position())) {
                        buildPreview.begin(Keyboard->Get_Mouse_Position());
                    } else {
                        buildPreview={};
                        OwnedClick(3,KN_LMOUSE,true);
                    }
				}
			}
			break;
		case SDL_FINGERMOTION:
			if (ActiveFinger == event.tfinger.fingerId) {
				SDL_Window *window = SDL_GetKeyboardFocus();
				if (!window) window = SDL_GetMouseFocus();
				int window_width = 0, window_height = 0;
				if (window) SDL_GetWindowSize(window, &window_width, &window_height);
				if (window && window_width > 0 && window_height > 0)
					Set_Pointer_From_Window(event.tfinger.x * window_width, event.tfinger.y * window_height);
                if(Keyboard && production.column>=0) production.move(Keyboard->Get_Mouse_Position());
                else if(buildPreview.tracking && Keyboard) buildPreview.move(Keyboard->Get_Mouse_Position());
            }
            break;
        case SDL_FINGERUP:
			if (ActiveFinger == event.tfinger.fingerId) {
				SDL_Window *window = SDL_GetKeyboardFocus();
				if (!window) window = SDL_GetMouseFocus();
				int window_width = 0, window_height = 0;
				if (window) SDL_GetWindowSize(window, &window_width, &window_height);
				if (window && window_width > 0 && window_height > 0)
					Set_Pointer_From_Window(event.tfinger.x * window_width, event.tfinger.y * window_height);
				if(production.column>=0){
                    if(Keyboard && PortMaster_Battlefield_Input_Active()){
                        production.move(Keyboard->Get_Mouse_Position());
                        if(!production.dragged){
                            Keyboard->Set_Mouse_Position(production.x,production.y);
                            bool right=production.held();
                            auto key=right?KN_RMOUSE:KN_LMOUSE;
                            bool &held=right?RightHeld:LeftHeld;
                            if(!held){SendClick(key,true,held);SendClick(key,false,held);}
                        }
                    }
                    production.column=-1;
                } else if (buildPreview.tracking) {
                    if (Keyboard && PortMaster_Battlefield_Input_Active() && buildPreview.finish(Keyboard->Get_Mouse_Position())) {
                        OwnedClick(3,KN_LMOUSE,true); OwnedClick(3,KN_LMOUSE,false);
                    }
                    buildPreview.tracking=false;
                } else OwnedClick(3,KN_LMOUSE,false);
				ActiveFinger = -1;
			}
			break;
		case SDL_WINDOWEVENT:
#ifdef OPENTS_PS4
            if(event.window.event==SDL_WINDOWEVENT_FOCUS_GAINED) PadFocused=true;
#endif
			if (event.window.event == SDL_WINDOWEVENT_MINIMIZED) Android_LAN_Set_Foreground(false);
			if (event.window.event == SDL_WINDOWEVENT_RESTORED) Android_LAN_Set_Foreground(true);
			if (event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED || event.window.event == SDL_WINDOWEVENT_RESIZED ||
				event.window.event == SDL_WINDOWEVENT_EXPOSED || event.window.event == SDL_WINDOWEVENT_RESTORED)
				Video_On_Resize(0, 0);
			if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
#ifdef OPENTS_PS4
                if(KeysHeld[VK_ESCAPE]&&Keyboard) Keyboard->Put(KN_ESC|KN_RLSE_BIT);
#endif
                ReleaseClicks();
#ifdef OPENTS_PS4
                PadFocused=false;PadBlocked=true;CursorRemainderX=CursorRemainderY=0;PhysicalModifiers=0;TouchGesture={};
#endif
                ActiveFinger = -1; buildPreview={}; production.column=-1;
				std::fill_n(KeysHeld, 256, false);
			}
			break;
		case SDL_QUIT:
			QuitRequested = true;
			ReleaseClicks();
			GameActive = false;
			if (Keyboard) {
				Keyboard->Put(KN_ESC | KN_RLSE_BIT);
			}
			break;
		}
	}
	if (open_groups && PortMaster_Battlefield_Input_Active()) {
		group_menu_open = true;
		PortMaster_Group_Menu();
		group_menu_open = false;
	}
	MovePointer();
    if(Keyboard){auto p=PortMaster_Pointer_To_Frame(Keyboard->Get_Mouse_Position());
        if(!FieldInput(touch_shortcuts::Phase::Move,p.X,p.Y))touch_shortcuts::panel.touch(touch_shortcuts::Phase::Move,p.X,p.Y,std::int64_t(SDL_GetTicks())*1000000LL);}

	Video_Present_If_Dirty();
}

int PortMaster_Production_Hold(int &x,int &y){
    if(production.column<0||production.dragged||!Map.IsSidebarActive)return 0;
    x=SidebarRect.X+Map.Column[production.column].X;
    int top=SidebarRect.Y+Map.Column[production.column].Y;
    int h=SidebarClass::StripClass::OBJECT_HEIGHT;
    y=top+((production.y-top)/h+1)*h-5;
    unsigned duration=SDL_GetTicks()-production.down;
    return duration<90?0:static_cast<int>(std::min(500u,duration)*60/500);
}
