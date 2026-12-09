/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "setup_native_stubs.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <stdexcept>
#include <string>
#include <unistd.h>
static void check(bool valid,const char*message){if(!valid)throw std::runtime_error(message);}
static bool trusted=false,keepalive=false;static uint32_t flags=0;
static std::string mode(){auto*p=getenv("OT_HTTP_MODE");return p?p:"";}
int sceSysmoduleLoadModuleInternal(int){return 0;}int sceNetInit(){return 0;}int sceNetPoolCreate(const char*,int,int){return 1;}int sceSslInit(size_t){return 2;}int sceHttpInit(int,int,size_t){return 3;}int sceHttpTerm(int){return 0;}
int sceHttpsLoadCert(int,int count,void*opaque,void*,void*){
 check(count>100,"CA list is missing");auto**records=(SslPem**)opaque;
 for(int i=0;i<count;i++){auto*p=records[i];check(p&&p->size==strlen(p->ptr)+1,"CA record has wrong size or lifetime");std::string s=p->ptr;check(s.rfind("-----BEGIN CERTIFICATE-----\r\n",0)==0&&s.find("-----END CERTIFICATE-----\r\n")!=std::string::npos,"CA record is not complete CRLF PEM");for(size_t k=0;k<s.size();k++)if(s[k]=='\n')check(k&&s[k-1]=='\r',"Bare LF in native CA record");}
 if(mode()=="trust_fail")return int(0x8095f00a);trusted=true;return 0;
}
int sceHttpsEnableOption(int,uint32_t value){flags=value;return 0;}
int sceHttpCreateTemplate(int,const char*,int,int){return 4;}int sceHttpDeleteTemplate(int){return 0;}
int sceHttpCreateConnectionWithURL(int,const char*,bool keep){keepalive=keep;return 5;}int sceHttpDeleteConnection(int){return 0;}
struct Request{std::string url,headers;FILE*file=nullptr;uint64_t offset=0;int status=0;};static std::map<int,Request> requests;static int next=10;
int sceHttpCreateRequestWithURL(int,int,const char*url,uint64_t){int id=next++;requests[id].url=url;return id;}int sceHttpDeleteRequest(int id){auto&r=requests.at(id);if(r.file)fclose(r.file);requests.erase(id);return 0;}
int sceHttpAddRequestHeader(int id,const char*key,const char*value,int){if(std::string(key)=="Range")requests.at(id).offset=std::stoull(std::string(value).substr(6));return 0;}
int sceHttpSetAutoRedirect(int,int){return 0;}int sceHttpSetConnectTimeOut(int,uint32_t){return 0;}int sceHttpSetResolveTimeOut(int,uint32_t){return 0;}int sceHttpSetRecvTimeOut(int,uint32_t){return 0;}int sceHttpSetSendTimeOut(int,uint32_t){return 0;}
int sceHttpSendRequest(int id,const void*,size_t){
 if(mode().rfind("error_",0)==0)return int(uint32_t(std::stoul(mode().substr(6),nullptr,16)));
 if(!trusted||!keepalive||(flags&0xbd)!=0xbd||mode()=="unknown_ca")return int(0x8095f00c);
 auto&r=requests.at(id);auto name=r.url.substr(r.url.rfind('/')+1);
 if(name=="redirect"){r.status=302;r.headers="Location: https://fixture/payload.bin\r\n";return 0;}
 if(name=="downgrade"){r.status=302;r.headers="Location: http://fixture/payload.bin\r\n";return 0;}
 if(name=="denied"){r.status=403;return 0;}
 if(name=="busy"){r.status=503;return 0;}
 auto*base=getenv("OT_HTTP_FILES");check(base,"No HTTP fixture files");r.file=fopen((std::string(base)+"/"+name).c_str(),"rb");if(!r.file){r.status=404;return 0;}
 if(mode()=="range_ignore")r.offset=0;r.status=r.offset?206:200;
 if(r.offset){fseek(r.file,r.offset,SEEK_SET);r.headers="Content-Range: bytes "+std::to_string(mode()=="bad_range"?r.offset+1:r.offset)+"-999/1000\r\n";}
 return 0;
}
int sceHttpReadData(int id,void*buffer,uint32_t bytes){if(mode()=="read_timeout")return int(0x80431068);auto&r=requests.at(id);return r.file?fread(buffer,1,bytes,r.file):0;}
int sceHttpGetStatusCode(int id,int*out){if(mode()=="status_fail")return int(0x80431063);*out=requests.at(id).status;return 0;}
int sceHttpGetAllResponseHeaders(int id,char**out,size_t*bytes){if(mode()=="headers_fail")return int(0x80431063);auto&r=requests.at(id);*out=r.headers.data();*bytes=r.headers.size();return 0;}
static void*mem;static void*buffers[2];static int front=-1,pending=-1,polls=0,flips=0;static int64_t serial;static uint64_t front_hash;
static uint64_t hash(void*p){uint64_t result=0;auto*words=(uint32_t*)p;for(size_t i=0;i<1920*1080;i++)result=result*33+words[i];return result;}
size_t sceKernelGetDirectMemorySize(){return 64*1024*1024;}int sceKernelAllocateDirectMemory(off_t,off_t,size_t bytes,size_t,int,off_t*out){mem=malloc(bytes);*out=0;return mem?0:-1;}int sceKernelMapDirectMemory(void**out,size_t,int,int,off_t,size_t){*out=mem;return 0;}int sceKernelReleaseDirectMemory(off_t,size_t){free(mem);return 0;}int sceKernelMunmap(void*,size_t){return 0;}int sceKernelUsleep(unsigned n){return usleep(n);}
int sceVideoOutOpen(int,int,int,const void*){return 1;}int sceVideoOutClose(int){fprintf(stderr,"PASS native presentation fixture: %d vsync flips, no visible-buffer writes\n",flips);return 0;}
int sceVideoOutRegisterBuffers(int,int,void*const*input,int count,const OrbisVideoOutBufferAttribute*){check(count==2,"Setup needs two scanout buffers");buffers[0]=input[0];buffers[1]=input[1];return 0;}int sceVideoOutUnregisterBuffers(int,int){return 0;}
void sceVideoOutSetBufferAttribute(void*,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t){}
int sceVideoOutSubmitFlip(int,int index,uint32_t,int64_t value){check(pending==-1,"A previous flip is still pending");check(index!=front,"Drawing into the visible buffer");if(front>=0)check(hash(buffers[front])==front_hash,"Visible pixels changed before vblank");pending=index;serial=value;polls=0;flips++;return 0;}
int sceVideoOutGetFlipStatus(int,OrbisVideoOutFlipStatus*out){if(++polls>=3){front=pending;pending=-1;front_hash=hash(buffers[front]);}out->flipArg=serial;out->numFlipPending=pending>=0;out->currentBuffer=front;return 0;}
