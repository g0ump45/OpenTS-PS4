/* SPDX-License-Identifier: GPL-3.0-or-later */
#undef NDEBUG
#include "android_lan.h"
#include "net_api.h"
#include <cassert>
#include <chrono>
#include <thread>
#include <cstring>
#include <cstdio>
IPXAddressClass::IPXAddressClass():IP(0xffffffffU),Port(0){}
IPXAddressClass::IPXAddressClass(uint32_t ip,uint16_t port):IP(ip),Port(port){}
void IPXAddressClass::Set_Address(uint32_t ip,uint16_t port){IP=ip;Port=port;}
char const *IPXAddressClass::As_String(){return "fixture-peer";}
int main(int argc,char **argv){
    bool host=argc==2&&!std::strcmp(argv[1],"host");
    assert(AndroidLanProbe::PROTOCOL==12);
    AndroidLanProbe probe(Socket_Create_Platform_Socket());
    assert(probe.Open(host,host?100:200,false));
    assert(probe.Set_Player(host?"PS4 protocol12":"Recovered protocol12","GDI"));
    std::array<unsigned char,20> content{};content[0]=8;probe.Set_Content(content);
    if(host)assert(probe.Set_Map(AndroidLanProbe::CO_COMMANDERS_MAP,143,2));
    else{uint32_t ip{};assert(sceNetInetPton(2,"127.0.0.1",&ip)==1);probe.Join_Peer(IPXAddressClass(ip,Socket_Network_Port(AndroidLanProbe::PORT)));}
    using Clock=std::chrono::steady_clock;
    auto end=Clock::now()+std::chrono::seconds(15);bool sent=false,ready=false;
    while(Clock::now()<end){
        auto now=std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count();
        probe.Tick(now);probe.Set_Available(true);
        if(probe.Connected&&probe.Compatible()){
            if(!sent)sent=probe.Send_Chat(host?"from PS4":"from protocol12");
            probe.Set_Ready(true);
            probe.Send_Camera({100,200,640,480});probe.Send_Commander_Presence(true);
            if(host&&probe.Both_Ready()&&!probe.Starting())assert(probe.Request_Start());
        }
        if(probe.Launch_Ready()&&!probe.ChatHistory.empty()){
            assert(probe.Map==AndroidLanProbe::CO_COMMANDERS_MAP&&probe.Seed==143&&probe.Roster().size()==2);
            if(!ready){ready=true;end=Clock::now()+std::chrono::seconds(2);}
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    assert(ready);
    puts(host?"PASS PS4 protocol12 host: recovered-v12 peer, content, roster, chat, camera/presence and launch":"PASS recovered protocol12 guest: PS4 peer, content, roster, chat and launch");
}
