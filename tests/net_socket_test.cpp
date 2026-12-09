/* SPDX-License-Identifier: GPL-3.0-or-later */
#undef NDEBUG
#include "netsocket.h"
#include "android_lan.h"
#include "net_api.h"
#include "net_status.h"
#include "../platform/ps4/random.h"
#include <stdexcept>
#include <cstdlib>
#include <cassert>
#include <cstdio>
#include <thread>
#include <chrono>
#include <cstring>
void PS4_Test_Random_Fail(bool);void PS4_Test_Net_Fail_Option(int);int PS4_Test_Net_Closes();
IPXAddressClass::IPXAddressClass():IP(0xffffffffU),Port(0){}
IPXAddressClass::IPXAddressClass(uint32_t ip,uint16_t port):IP(ip),Port(port){}
void IPXAddressClass::Set_Address(uint32_t ip,uint16_t port){IP=ip;Port=port;}
const char*IPXAddressClass::As_String(){return "host-peer";}
int main(){
#ifdef OPENTS_PS4
 AndroidLanProbe::PROTOCOL=std::getenv("OPENTS_PS4_TEST_PROTOCOL13")?13:12;
 std::printf("PS4_TEST_LOBBY_PROTOCOL %u\n",unsigned(AndroidLanProbe::PROTOCOL));
#endif
 assert(PS4_Host_Address()=="10.20.30.40");
 assert(ps4net::ErrorNumber(int(0x80410123U))==35);*sceNetErrnoLoc()=54;assert(ps4net::ErrorNumber(-1)==54);
 (void)PS4_Random_Word();PS4_Test_Random_Fail(true);bool failed=false;try{(void)PS4_Random_Word();}catch(std::runtime_error const&){failed=true;}assert(failed);PS4_Test_Random_Fail(false);
 auto host=Socket_Create_Platform_Socket(),client=Socket_Create_Platform_Socket();
 assert(host&&client&&host->Open(22441)&&client->Open(0));assert(host->Set_Broadcast(true));assert(host->Set_Buffer_Sizes(65536,65536));
 std::vector<InterfaceType> interfaces;assert(host->Local_Interfaces(interfaces)&&interfaces.size()==1);
 uint32_t broadcast=0;assert(sceNetInetPton(2,"10.20.30.255",&broadcast)==1);assert(interfaces[0].Broadcast==broadcast);
 uint32_t loop=0;assert(sceNetInetPton(2,"127.0.0.1",&loop)==1);IPXAddressClass target(loop,Socket_Network_Port(22441)),sender;
 char bytes[256];assert(host->Receive_From(bytes,sizeof(bytes),sender).Error==SocketError::WOULD_BLOCK);
 assert(client->Send_To("payload",8,target).Length==8);
 TransferResult received{SocketError::WOULD_BLOCK,0};for(int i=0;i<100&&received.Error==SocketError::WOULD_BLOCK;i++){received=host->Receive_From(bytes,sizeof(bytes),sender);std::this_thread::sleep_for(std::chrono::milliseconds(1));}
 assert(received.Error==SocketError::NONE&&received.Length==8&&!std::strcmp(bytes,"payload")&&sender.Get_Port()!=0);
 assert(host->Send_To("reply",6,sender).Length==6);assert(client->Receive_From(bytes,sizeof(bytes),sender).Length==6);
 assert(client->Send_To(bytes,128,target).Length==128);assert(host->Receive_From(bytes,4,sender).Error==SocketError::MESSAGE_SIZE);
 int closed=PS4_Test_Net_Closes();PS4_Test_Net_Fail_Option(ps4net::NonBlocking);assert(!host->Open(22441)&&!host->Is_Open());assert(PS4_Test_Net_Closes()==closed+2);PS4_Test_Net_Fail_Option(-1);
 assert(host->Open(22441));host->Close();host->Close();assert(!host->Is_Open());client->Close();
 // Exercise the real inherited lobby protocol through real loopback UDP sockets.
 AndroidLanProbe server(Socket_Create_Platform_Socket()),guest(Socket_Create_Platform_Socket());
 assert(server.Open(true,101,false)&&guest.Open(false,202,false));assert(server.Set_Player("Host","GDI")&&guest.Set_Player("Guest","Nod"));
 assert(server.Set_Map(AndroidLanProbe::CO_COMMANDERS_MAP,42));server.Set_Available(true);guest.Set_Available(true);
 std::array<unsigned char,20> digest{};digest[0]=42;server.Set_Content(digest);guest.Set_Content(digest);
 guest.Join_Peer(IPXAddressClass(loop,Socket_Network_Port(AndroidLanProbe::PORT)));
 uint64_t time=1000;auto settle=[&](){for(int i=0;i<30;i++){server.Tick(time);guest.Tick(time);time+=50;std::this_thread::sleep_for(std::chrono::milliseconds(1));}};settle();
 assert(server.Connected&&guest.Connected&&server.Compatible()&&guest.Compatible());
 server.Set_Available(true);guest.Set_Available(true);settle();server.Set_Ready(true);guest.Set_Ready(true);settle();assert(server.Both_Ready()&&guest.Both_Ready());
 assert(guest.Send_Chat("Loopback LAN chat"));settle();assert(!server.ChatHistory.empty());
 assert(server.Request_Start());settle();assert(server.Launch_Ready()&&guest.Launch_Ready());
 puts("PASS Orbis UDP ABI via real loopback: nonblocking, bind/reopen, address/broadcast, datagram/reply, truncation, failure cleanup; Co-Commanders lobby, content match, ready, chat and start handshake");
}
