/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <string>
#include <vector>
std::string PS4_Export_Public_Text(std::string const &name,std::string const &text);
std::string PS4_Last_Export();
std::string PS4_Import_Room_Code();
std::string PS4_Backup_Saves();
std::vector<std::string> PS4_USB_Updates();
void PS4_Request_Setup();
bool PS4_Setup_Requested();
void PS4_Export_Sync_Report(std::string const &path) noexcept;
void PS4_Recover_Sync_Reports() noexcept;
