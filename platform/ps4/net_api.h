/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <cstddef>
#include <cstdint>
// The SDK export is present but its declaration omits the return type.
#define sceNetErrnoLoc ot_untyped_net_errno
#include <orbis/Net.h>
#undef sceNetErrnoLoc
#include <orbis/NetCtl.h>
#include <orbis/Sysmodule.h>
extern "C" int *sceNetErrnoLoc();
namespace ps4net {
struct Address { uint8_t length, family; uint16_t port; uint32_t ip; uint8_t zero[8]; };
static_assert(sizeof(Address)==16);
constexpr int SocketLevel=0xffff, Broadcast=0x20, SendBuffer=0x1001,
    ReceiveBuffer=0x1002, Error=0x1007, NonBlocking=0x1200, Truncated=0x10;
int ErrorNumber(int result);
bool Initialize();
}
