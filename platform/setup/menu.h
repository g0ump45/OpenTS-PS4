/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace otsetup {
struct MenuView {std::string title,path,status;std::vector<std::string> rows;int selected=0;};
void draw_menu(uint32_t *pixels,int width,int height,const MenuView& view);
bool run_menu(const std::string& destination,const std::string& log);
}
