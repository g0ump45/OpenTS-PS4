/* SPDX-License-Identifier: GPL-3.0-or-later */
#undef NDEBUG
#include "../platform/ps4/user_tools.h"
#include <cassert>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
// Reproduce the unsupported metadata operations behind the console's
// libc++ posix_stat exception. The report path must not depend on them.
extern "C" int lstat(char const *,struct stat *) {errno=ENOSYS;return -1;}
extern "C" int fstatat(int,char const *,struct stat *,int) {errno=ENOSYS;return -1;}
std::string User_File_Write_Name(char const *name){return std::string("user/")+name;}
std::string Saved_Game_Name(char const *name){return std::string("user/Saved Games/")+name;}
std::string Read(char const *name){std::ifstream f(name);return {std::istreambuf_iterator<char>(f),{}};}
static bool fail_sync=false;
extern "C" int __real_fsync(int);
extern "C" int __wrap_fsync(int fd){if(fail_sync){errno=ENOSYS;return -1;}return __real_fsync(fd);}
int main(){
 ::mkdir("user",0700);::mkdir("usb",0700);setenv("OPENTS_PS4_TOOLS_USB","usb",1);
 bool reproduced=false;try{(void)std::filesystem::symlink_status("user");}catch(std::filesystem::filesystem_error const &e){reproduced=e.code().value()==ENOSYS;}assert(reproduced);
 std::ofstream("user/SYNC_H2_1796826320_F905.LOG")<<"EXISTING_INTERNAL_REPORT frame=905 checked=901\n";
 PS4_Export_Sync_Report("user/SYNC_H2_1796826320_F905.LOG");
 char const *usb="usb/opents-ps4/exports/desync/SYNC_H2_1796826320_F905.LOG";
 assert(Read(usb)==Read("user/SYNC_H2_1796826320_F905.LOG"));
 fail_sync=true;::unlink(usb);PS4_Recover_Sync_Reports();assert(Read(usb)==Read("user/SYNC_H2_1796826320_F905.LOG"));
 PS4_Recover_Sync_Reports();assert(Read(usb)==Read("user/SYNC_H2_1796826320_F905.LOG"));
 std::ofstream("user/private.json")<<"PRIVATE-KEY-MUST-NOT-EXPORT";
 PS4_Export_Sync_Report("user/private.json");
 ::symlink("private.json","user/SYNC_H2_link.LOG");PS4_Export_Sync_Report("user/SYNC_H2_link.LOG");
 assert(Read("usb/opents-ps4/exports/desync/SYNC_H2_link.LOG").empty());
 assert(::rename("usb","detached-usb")==0);PS4_Export_Sync_Report("user/SYNC_H2_1796826320_F905.LOG");
 assert(!Read("user/SYNC_H2_1796826320_F905.LOG").empty());
 std::puts("PASS reproduced libc++ ENOSYS; POSIX USB export, startup recovery, main-log fallback, original preservation and private/symlink rejection");
}
