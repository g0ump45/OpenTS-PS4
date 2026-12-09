/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "netsocket.h"
#include "portmaster_network.h"
bool Android_Has_Relay() {return false;}
std::shared_ptr<RelayConnection> Android_Open_Relay(std::string const &,std::string const &,std::string const &,std::string const &,bool) {return {};}
std::string Android_Room_Request(std::string const &,std::string const &,std::string const &,std::string const &,std::string const &,int,int,int) {return "!Public rooms and profiles are not available yet. LAN games use the LAN menu.";}
