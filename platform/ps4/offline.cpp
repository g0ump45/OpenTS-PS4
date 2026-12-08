/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "netsocket.h"
#include "portmaster_network.h"
#include "audio/audiodevice.h"
std::unique_ptr<SocketClass> Socket_Create_Platform_Socket() {return {};}
bool Android_Has_Relay() {return false;}
std::shared_ptr<RelayConnection> Android_Open_Relay(std::string const &,std::string const &,std::string const &,std::string const &,bool) {return {};}
std::string Android_Room_Request(std::string const &,std::string const &,std::string const &,std::string const &,std::string const &,int,int,int) {return "!Networking is unavailable in this PS4 menu test.";}
std::unique_ptr<AudioDeviceClass> Audio_Create_Miniaudio_Device() {return {};}
