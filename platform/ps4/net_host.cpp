/* SPDX-License-Identifier: GPL-3.0-or-later */
// Host-only adapter: real Linux UDP sockets behind the SDK's Orbis ABI.
#include "net_api.h"
#include <arpa/inet.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstdlib>
#include <sys/random.h>
#include <cstring>
namespace {thread_local int neterror;int failoption=-1;bool failrandom;int closes;int translate(int n){if(n>=0)return n;neterror=errno==EAGAIN?35:errno==ECONNREFUSED?61:errno==EMSGSIZE?40:errno;return int(0x80410100u+neterror);}sockaddr_in address(const OrbisNetSockaddr*p){auto a=reinterpret_cast<const ps4net::Address*>(p);sockaddr_in result{};result.sin_family=AF_INET;result.sin_addr.s_addr=a->ip;result.sin_port=a->port;return result;}}
void PS4_Test_Random_Fail(bool fail){failrandom=fail;}
void PS4_Test_Net_Fail_Option(int option){failoption=option;}
int PS4_Test_Net_Closes(){return closes;}
extern "C" {
int *sceNetErrnoLoc(){return &neterror;}
uint32_t sceSysmoduleLoadModuleInternal(OrbisSysModuleInternal){return 0;}
int32_t sceSysmoduleLoadModule(OrbisSysModule){return 0;}
int32_t sceSysmoduleIsLoaded(OrbisSysModule){return 0;}
int32_t sceRandomGetRandomNumber(uint8_t*bytes,size_t n){return !failrandom&&getrandom(bytes,n,0)==(ssize_t)n?0:-1;}
int32_t sceNetInit(){return 0;}
int32_t sceNetCtlInit(){return 0;}
int32_t sceNetCtlGetInfo(int code,OrbisNetCtlInfo*info){std::memset(info,0,sizeof(*info));if(code==14)std::strcpy(info->ip_address,std::getenv("OPENTS_PS4_HOST_BIND_IP")?std::getenv("OPENTS_PS4_HOST_BIND_IP"):"10.20.30.40");else if(code==15)std::strcpy(info->netmask,std::getenv("OPENTS_PS4_HOST_BIND_IP")?"255.0.0.0":"255.255.255.0");else return -1;return 0;}
int32_t sceNetInetPton(int family,const char*text,void*value){return inet_pton(family,text,value);}
OrbisNetId sceNetSocket(const char*,int family,int kind,int protocol){return translate(socket(family,kind,protocol));}
int32_t sceNetSocketClose(OrbisNetId fd){++closes;return translate(close(fd));}
int32_t sceNetBind(OrbisNetId fd,const OrbisNetSockaddr*addr,OrbisNetSocklen_t){auto a=address(addr);if(a.sin_addr.s_addr==0)if(const char*ip=std::getenv("OPENTS_PS4_HOST_BIND_IP"))inet_pton(AF_INET,ip,&a.sin_addr);return translate(bind(fd,(sockaddr*)&a,sizeof(a)));}
int32_t sceNetSetsockopt(OrbisNetId fd,int,int option,const void*value,OrbisNetSocklen_t length){
 if(option==failoption){neterror=22;return int(0x80410116u);}
 if(option==ps4net::NonBlocking)return translate(fcntl(fd,F_SETFL,fcntl(fd,F_GETFL)|O_NONBLOCK));
 int native=option==ps4net::Broadcast?SO_BROADCAST:option==ps4net::SendBuffer?SO_SNDBUF:SO_RCVBUF;
 return translate(setsockopt(fd,SOL_SOCKET,native,value,length));
}
int32_t sceNetGetsockopt(OrbisNetId fd,int,int,void*value,OrbisNetSocklen_t*length){socklen_t n=*length;int result=getsockopt(fd,SOL_SOCKET,SO_ERROR,value,&n);*length=n;return translate(result);}
int32_t sceNetSendto(OrbisNetId fd,const void*bytes,size_t size,int flags,const OrbisNetSockaddr*addr,OrbisNetSocklen_t){auto a=address(addr);return translate(sendto(fd,bytes,size,flags,(sockaddr*)&a,sizeof(a)));}
int32_t sceNetRecvmsg(OrbisNetId fd,OrbisNetMsghdr*out,int flags){
 sockaddr_in a{};iovec v{out->msg_iov[0].iov_base,out->msg_iov[0].iov_len};msghdr m{};m.msg_name=&a;m.msg_namelen=sizeof(a);m.msg_iov=&v;m.msg_iovlen=1;
 int n=recvmsg(fd,&m,flags);if(n<0)return translate(n);
 ps4net::Address result{16,2,a.sin_port,a.sin_addr.s_addr,{}};std::memcpy(out->msg_name,&result,sizeof(result));out->msg_namelen=16;out->msg_flags=(m.msg_flags&MSG_TRUNC)?ps4net::Truncated:0;return n;
}
}
