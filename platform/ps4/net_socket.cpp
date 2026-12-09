/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "netsocket.h"
#include "net_api.h"
#include "net_status.h"
#include <cstdio>
#include <cstring>
#include <mutex>
namespace ps4net {
int ErrorNumber(int result) {
    uint32_t raw=static_cast<uint32_t>(result);
    if((raw&0xffffff00U)==0x80410100U) return int(raw&255);
    int *error=sceNetErrnoLoc();
    return error?*error:0;
}
bool Initialize() {
    static std::once_flag loaded;
    std::call_once(loaded,[] {
        auto module=sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_NET);
        auto ctlmodule=sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_NETCTL);
        int net=sceNetInit(),ctl=sceNetCtlInit();
        // Setup may already own these services. Do not terminate shared state.
        std::fprintf(stderr,"PS4_NET_INIT module=0x%x ctlmodule=0x%x net=0x%x ctl=0x%x\n",module,ctlmodule,unsigned(net),unsigned(ctl));
    });
    return true; // Socket creation is the authoritative availability check.
}
static SocketError Translate(int result) {
    switch(ErrorNumber(result)) {
        case 4: case 35: return SocketError::WOULD_BLOCK;
        case 54: case 61: return SocketError::RESET;
        case 40: return SocketError::MESSAGE_SIZE;
        default: return SocketError::OTHER;
    }
}
class Socket final : public SocketClass {
    int fd=-1;
    bool Option(int name,int value) {
        if(fd<0)return false;int rc=sceNetSetsockopt(fd,SocketLevel,name,&value,sizeof(value));
        if(rc<0)std::fprintf(stderr,"PS4_NET_OPTION option=0x%x result=0x%x errno=%d\n",name,unsigned(rc),ErrorNumber(rc));
        return rc==0;
    }
public:
    ~Socket() override {Close();}
    bool Open(unsigned short port) override {
        Close();Initialize();fd=sceNetSocket("OpenTS LAN",ORBIS_NET_AF_INET,ORBIS_NET_SOCK_DGRAM,0);
        if(fd<0) {std::fprintf(stderr,"PS4_NET_OPEN failed=0x%x\n",unsigned(fd));return false;}
        Address address{sizeof(Address),ORBIS_NET_AF_INET,Socket_Network_Port(port),0,{}};
        // Set nonblocking before binding; never expose a blocking receive to the game loop.
        int rc=0;
        if(!Option(NonBlocking,1)||(rc=sceNetBind(fd,reinterpret_cast<OrbisNetSockaddr*>(&address),sizeof(address)))<0) {
            std::fprintf(stderr,"PS4_NET_BIND failed=0x%x errno=%d port=%u\n",unsigned(rc),ErrorNumber(rc),port);Close();return false;
        }
        std::fprintf(stderr,"PS4_NET_OPEN port=%u handle=%d nonblocking=1\n",port,fd);return true;
    }
    void Close() override {if(fd>=0){sceNetSocketClose(fd);fd=-1;}}
    bool Is_Open() const override {return fd>=0;}
    bool Set_Broadcast(bool enabled) override {return Option(Broadcast,enabled?1:0);}
    bool Set_Buffer_Sizes(int receive,int send) override {
        if(receive<=0||send<=0)return false;
        bool first=Option(ReceiveBuffer,receive);return Option(SendBuffer,send)&&first;
    }
    void Clear_Error() override {if(fd>=0){int error=0;OrbisNetSocklen_t n=sizeof(error);sceNetGetsockopt(fd,SocketLevel,Error,&error,&n);}}
    TransferResult Send_To(const void *bytes,int length,IPXAddressClass const &to) override {
        if(fd<0||length<0||(!bytes&&length))return {SocketError::OTHER,0};
        Address address{sizeof(Address),ORBIS_NET_AF_INET,to.Get_Port(),to.Get_IP(),{}};
        int n=sceNetSendto(fd,bytes,size_t(length),0,reinterpret_cast<OrbisNetSockaddr*>(&address),sizeof(address));
        return n<0?TransferResult{Translate(n),0}:TransferResult{n==length?SocketError::NONE:SocketError::MESSAGE_SIZE,n};
    }
    TransferResult Receive_From(void *bytes,int length,IPXAddressClass &from) override {
        if(fd<0||length<=0||!bytes)return {SocketError::OTHER,0};
        Address address{};OrbisNetIovec vector{bytes,size_t(length)};OrbisNetMsghdr message{};
        message.msg_name=&address;message.msg_namelen=sizeof(address);message.msg_iov=&vector;message.msg_iovlen=1;
        int n=sceNetRecvmsg(fd,&message,0);
        if(n<0)return {Translate(n),0};
        if(message.msg_namelen<sizeof(address)||address.family!=ORBIS_NET_AF_INET||
            (message.msg_flags&Truncated)||n>length)return {SocketError::MESSAGE_SIZE,0};
        from.Set_Address(address.ip,address.port);return {SocketError::NONE,n};
    }
    bool Local_Interfaces(std::vector<InterfaceType> &interfaces) override {
        Initialize();OrbisNetCtlInfo ip{},mask{};uint32_t address=0,netmask=0;
        if(sceNetCtlGetInfo(ORBIS_NET_CTL_INFO_IP_ADDRESS,&ip)<0||
            sceNetInetPton(ORBIS_NET_AF_INET,ip.ip_address,&address)!=1||address==0)return false;
        uint32_t broadcast=0xffffffffU;
        if(sceNetCtlGetInfo(ORBIS_NET_CTL_INFO_NETMASK,&mask)==0&&
            sceNetInetPton(ORBIS_NET_AF_INET,mask.netmask,&netmask)==1&&netmask!=0xffffffffU)
            broadcast=address|~netmask;
        interfaces.push_back({address,broadcast});
        std::fprintf(stderr,"PS4_NET_INTERFACE ip=%s mask=%s\n",ip.ip_address,mask.netmask);return true;
    }
};
}
std::unique_ptr<SocketClass> Socket_Create_Platform_Socket(){return std::make_unique<ps4net::Socket>();}

std::string PS4_Host_Address(){
    ps4net::Initialize();OrbisNetCtlInfo info{};int rc=sceNetCtlGetInfo(ORBIS_NET_CTL_INFO_IP_ADDRESS,&info);
    if(rc<0){char text[80];std::snprintf(text,sizeof(text),"Network address unavailable: 0x%08x",unsigned(rc));return text;}
    return info.ip_address[0]?std::string(info.ip_address):"No active IPv4 address found.";
}
