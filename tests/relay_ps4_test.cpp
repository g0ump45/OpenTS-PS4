// SPDX-License-Identifier: GPL-3.0-or-later
#include "android_lan.h"
#include "android_relay_socket.h"
#undef NDEBUG
#include <cassert>
#include "../platform/ps4/tls.h"
#include "../platform/ps4/net_status.h"
#include <sys/stat.h>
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
std::string Saved_Game_Name(char const *filename){return std::string("test-user/")+filename;}
using Clock=std::chrono::steady_clock;
static uint64_t Now(){return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count();}
template<class Predicate> void Until(Predicate predicate){auto end=Clock::now()+std::chrono::seconds(15);while(!predicate()){assert(Clock::now()<end);std::this_thread::sleep_for(std::chrono::milliseconds(5));}}
int main(int argc, char **argv)
{
    AndroidLanProbe::PROTOCOL=12;
    setvbuf(stdout,nullptr,_IOLBF,0);
    std::signal(SIGPIPE,SIG_IGN);
    if(argc==2 && std::string(argv[1])=="--public-directory") {
        auto rooms=Android_Room_Request("GET","","","","",12,0,0);
        if(!rooms.empty()&&rooms.front()=='!'){std::fprintf(stderr,"%s\n",rooms.c_str());return 1;}
        auto ip=PS4_Public_Address();assert(!ip.empty()&&ip.front()!='!');
        puts("PASS read-only public IPv4 lookup over verified TLS");
        puts("PASS read-only public directory over PS4 TLS adapter; no profiles or listings created");return 0;
    }
    std::filesystem::create_directories("test-user");
    assert(!Android_Open_Relay("","bad","bad","bad",true));
    auto rooms=Android_Room_Request("GET","","","","",AndroidLanProbe::PROTOCOL,0,0);
    assert(rooms.empty()||rooms.front()!='!');
    puts("PASS: bounded HTTPS public directory request and JSON parsing");
    auto ca=std::string(std::getenv("OPENTS_PS4_TLS_TEST_CA"));
    unsetenv("OPENTS_PS4_TLS_TEST_CA");
    auto rejected=Android_Room_Request("GET","","","","",12,0,0);
    assert(rejected.rfind("!",0)==0);
    setenv("OPENTS_PS4_TLS_TEST_CA",ca.c_str(),1);
    auto origin=std::string(std::getenv("OPENTS_RELAY_URL"));
    auto wrong=origin;wrong.replace(wrong.find("localhost"),9,"127.0.0.1");
    setenv("OPENTS_RELAY_URL",wrong.c_str(),1);
    rejected=Android_Room_Request("GET","","","","",12,0,0);assert(rejected.rfind("!",0)==0);
    setenv("OPENTS_RELAY_URL",origin.c_str(),1);
    puts("PASS: untrusted certificate and wrong hostname rejected");
    auto request=[](const char *method,const std::string &name="") {return Android_Room_Request(method,"","",name,"",12,0,0);};
    assert(request("PROFILE_CREATE","PS4 fixture").empty());
    auto profile=request("PROFILE_ID");assert(profile.size()==32);
    assert(request("PROFILE_SELECTED")=="PS4 fixture");
    assert(request("PROFILE_LIST").find(profile)!=std::string::npos);
    assert(request("PROFILE_SAVE","PS4 renamed").empty());
    assert(request("PROFILE_GET").find("PS4 renamed")!=std::string::npos);
    assert(request("PROFILE_LOOKUP",profile).find("win 1")!=std::string::npos);
    assert(request("PROFILE_SELECT",profile).empty());
    struct stat credentials{};assert(stat("test-user/multiplayer-profiles.json",&credentials)==0 && (credentials.st_mode&0777)==0600);
    puts("PASS: profile create/edit/read/list/select/history and private saved credentials");
    auto stamp=Now();char digits[33];snprintf(digits,sizeof(digits),"%032llx",(unsigned long long)stamp);
    std::string room=digits,key=room+room,owner(64,'a');
    auto host=Android_Open_Relay("",room,owner,key,true);
    Until([&]{return host->Seat()!=-1;});assert(host->Connected()&&host->Seat()==0);
    assert(Android_Room_Request("PUT",room,owner,"PS4 fixture room","G_CANYON.MAP",12,1,8).empty());
    assert(Android_Room_Request("GET","","","","",12,0,0).find("relay:"+room)!=std::string::npos);
    assert(Android_Room_Request("GET","","","","",13,0,0).find(room)==std::string::npos);
    assert(Android_Room_Request("PUT",room,std::string(64,'b'),"bad","G_CANYON.MAP",12,1,8).rfind("!",0)==0);
    puts("PASS: authenticated room listing, protocol filtering and rejected wrong owner");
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
    puts("PASS: protocol 12 lobby handshake, map/content, roster, colours, teams and chat");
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
    assert(Android_Room_Request("DELETE",room,owner,"","",12,0,0).empty());
    assert(Android_Room_Request("GET","","","","",12,0,0).find(room)==std::string::npos);
    assert(host->Match_Event("started","G_CANYON.MAP","no"));
    assert(host->Match_Event("result","win","normal"));
    Until([&]{return request("PROFILE_GET").find("G_CANYON.MAP / win / normal")!=std::string::npos;});
    puts("PASS: authenticated match start/result events reach profile history");
    host.reset();guest.reset();
    puts("PASS: relay test complete (local fixture; no public service mutations)");
}
