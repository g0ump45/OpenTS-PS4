// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <memory>
#include <string>
class RelayConnection;
bool Android_Has_Relay();
std::shared_ptr<RelayConnection> Android_Open_Relay(std::string const & origin, std::string const & room,
    std::string const & token, std::string const & joinKey, bool host);
std::string Android_Room_Request(std::string const & method, std::string const & id, std::string const & token,
    std::string const & name, std::string const & map, int protocol, int players, int capacity);
