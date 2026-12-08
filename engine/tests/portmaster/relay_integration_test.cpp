// SPDX-License-Identifier: GPL-3.0-or-later
#include "android_lan.h"
#include "android_relay_socket.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <thread>
#include <csignal>
#include <filesystem>

IPXAddressClass::IPXAddressClass() : IP(0xffffffffU), Port(0) {}
IPXAddressClass::IPXAddressClass(uint32_t ip, uint16_t port) : IP(ip), Port(port) {}
void IPXAddressClass::Set_Address(uint32_t ip,uint16_t port){IP=ip;Port=port;}
char const * IPXAddressClass::As_String(){return "test-peer";}
std::string User_File_Write_Name(char const * filename){return std::string("test-user/")+filename;}
using Clock=std::chrono::steady_clock;
static uint64_t Now(){return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count();}
template<class Predicate> void Until(Predicate predicate){auto end=Clock::now()+std::chrono::seconds(15);while(!predicate()){assert(Clock::now()<end);std::this_thread::sleep_for(std::chrono::milliseconds(5));}}
int main()
{
    setvbuf(stdout,nullptr,_IOLBF,0);
    std::signal(SIGPIPE,SIG_IGN);
    std::filesystem::create_directories("test-user");
    assert(!Android_Open_Relay("","bad","bad","bad",true));
    auto rooms=Android_Room_Request("GET","","","","",AndroidLanProbe::PROTOCOL,0,0);
    assert(rooms.empty()||rooms.front()!='!');
    puts("PASS: bounded HTTPS public directory request and JSON parsing");
    auto stamp=Now();char digits[33];snprintf(digits,sizeof(digits),"%032llx",(unsigned long long)stamp);
    std::string room=digits,key=room+room,owner(64,'a');
    auto host=Android_Open_Relay("",room,owner,key,true);
    Until([&]{return host->Seat()!=-1;});assert(host->Connected()&&host->Seat()==0);
    auto guest=Android_Open_Relay("",room,key,key,false);
    Until([&]{return guest->Seat()!=-1;});assert(guest->Connected()&&guest->Seat()==1);
    puts("PASS: TLS verification and authenticated WebSocket host/guest seat assignment");
    AndroidLanProbe h(std::make_unique<RelaySocket>(host,0)),g(std::make_unique<RelaySocket>(guest,0));
    assert(h.Open(true,100,false)&&g.Open(false,200,false));
    assert(h.Set_Player("ARM64 Host","GDI"));assert(g.Set_Player("Android Guest","Nod"));
    assert(h.Set_Map("G_CANYON.MAP",1729,8));
    auto selectedRules=h.Rules();
    selectedRules.Units=2; selectedRules.Speed=3; selectedRules.Tech=7;
    selectedRules.Flags|=AndroidLanProbe::MatchRules::Crates|AndroidLanProbe::MatchRules::HarvesterTruce;
    assert(h.Set_Rules(selectedRules));
    std::array<unsigned char,20> content{};content[0]=1;h.Set_Content(content);g.Set_Content(content);
    g.Join_Peer(Relay_Address(0,AndroidLanProbe::PORT));
    auto tick=[&]{h.Tick(Now());g.Tick(Now());};
    Until([&]{tick();return h.Connected&&g.Connected&&g.Roster().size()==2;});
    h.Set_Available(true);g.Set_Available(true);
    assert(h.Set_Team_Colour(1,0));assert(g.Set_Team_Colour(2,1));
    Until([&]{tick();h.Set_Available(true);g.Set_Available(true);auto roster=h.Roster();return h.Compatible()&&g.Compatible()&&roster.size()==2&&roster[1].Info.Available;});
    assert(g.Rules()==selectedRules);
    assert(h.Send_Chat("hello from ARM64"));
    Until([&]{tick();return !g.ChatHistory.empty();});
    assert(g.ChatHistory.back().find("hello from ARM64")!=std::string::npos);
    puts("PASS: released v11 lobby handshake, map/content, roster, colours, teams and chat");
    RelaySocket gameHost(host,1),gameGuest(guest,1);assert(gameHost.Open(49153)&&gameGuest.Open(49153));
    unsigned char payload[]={0,1,2,255,0,99};
    assert(gameHost.Send_To(payload,sizeof(payload),Relay_Address(1,49153)).Length==sizeof(payload));
    unsigned char bytes[1400];IPXAddressClass from;TransferResult result;
    Until([&]{result=gameGuest.Receive_From(bytes,sizeof(bytes),from);return result.Error==SocketError::NONE;});
    assert(result.Length==sizeof(payload)&&!memcmp(bytes,payload,sizeof(payload))&&from.Get_IP()==Relay_Address(0,49153).Get_IP());
    assert(!host->Send(2,1,payload,sizeof(payload))&&!host->Send(1,8,payload,sizeof(payload)));
    puts("PASS: separate gameplay channel, binary datagrams, virtual source address and invalid destinations");
    h.Set_Ready(true);g.Set_Ready(true);
    Until([&]{tick();return h.Both_Ready();});assert(h.Request_Start());
    Until([&]{tick();return h.Launch_Ready()&&g.Launch_Ready();});
    assert(h.Seed==g.Seed&&h.Map==g.Map);
    puts("PASS: launch request/commit/ack and shared seed across relay");
    host.reset();guest.reset();
    puts("PASS: relay test complete (unlisted test room; no public messages)");
}
