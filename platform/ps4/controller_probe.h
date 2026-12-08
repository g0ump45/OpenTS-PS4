/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
void PS4_Controller_Host_Poll();
void PS4_Controller_Menu_Target(int x,int y);
void PS4_Controller_Game_Tick();
void PS4_Controller_Menu_Observed(char const *title);
bool PS4_Controller_Test_Ready();
#ifdef OPENTS_PS4_HOST_TEST
void PS4_Controller_Mouse_Dispatched(bool pressed,int queued_before);
#endif
