/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include "pad_input.h"
bool PS4_Campaign_Test_Enabled();
bool PS4_Campaign_Test_Ready();
void PS4_Campaign_Test_Tick();
void PS4_Campaign_Test_Poll(PS4PadRaw &raw);
void PS4_Campaign_Test_Menu(char const *title);
void PS4_Campaign_Test_Mouse(bool pressed,int queued_before);
void PS4_Campaign_Load_Observed();
#ifdef OPENTS_PS4_HOST_TEST
void PS4_Lab_Target(int x,int y,bool click=true);
bool PS4_Lab_Target_Busy();
#endif
