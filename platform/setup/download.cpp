/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "setup.h"
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <unistd.h>
#ifndef OPENTS_PS4_HOST_TEST
#include <orbis/Net.h>
#include <orbis/Ssl.h>
#define sceHttpSetAutoRedirect ot_sdk_untyped_auto_redirect
#define sceHttpSetRecvTimeOut ot_sdk_untyped_receive_timeout
#include <orbis/Http.h>
#undef sceHttpSetAutoRedirect
#undef sceHttpSetRecvTimeOut
extern "C" int32_t sceHttpSetAutoRedirect(int32_t,int32_t);
extern "C" int32_t sceHttpSetRecvTimeOut(int32_t,uint32_t);
#include <orbis/Sysmodule.h>
#endif
namespace otsetup {
#ifndef OPENTS_PS4_HOST_TEST
static int http=-1,pool=-1,ssl=-1;
static void init(){
 if(http>=0)return;
 sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_NET);
 sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_SSL);
 sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_HTTP);
 sceNetInit();if(pool<0)pool=sceNetPoolCreate("OpenTS setup",4*1024*1024,0);
 if(pool<0)throw std::runtime_error("Network pool failed. Check USB log");
 if(ssl<0)ssl=sceSslInit(4*1024*1024);if(ssl<0)throw std::runtime_error("TLS initialization failed");
 http=sceHttpInit(pool,ssl,4*1024*1024);if(http<0)throw std::runtime_error("HTTP initialization failed");
}
struct Request {
 int t=-1,c=-1,r=-1,status=0;
 ~Request(){if(r>=0)sceHttpDeleteRequest(r);if(c>=0)sceHttpDeleteConnection(c);if(t>=0)sceHttpDeleteTemplate(t);}
 void open(const std::string& url,uint64_t offset){
  if(url.rfind("https://",0)!=0)throw std::runtime_error("HTTPS download required");
  init();t=sceHttpCreateTemplate(http,"OpenTS-PS4/0.4.8",ORBIS_HTTP_VERSION_1_1,0);
  if(t<0)throw std::runtime_error("Cannot create HTTP template");
  sceHttpSetConnectTimeOut(t,30000000);sceHttpSetResolveTimeOut(t,30000000);
  sceHttpSetRecvTimeOut(t,30000000);sceHttpSetSendTimeOut(t,30000000);
  if(sceHttpSetAutoRedirect(t,0)<0)throw std::runtime_error("Cannot configure HTTPS redirect handling");
  // Follow redirects explicitly below so HTTPS cannot silently downgrade.
  c=sceHttpCreateConnectionWithURL(t,url.c_str(),false);if(c<0)throw std::runtime_error("Cannot connect to download server");
  r=sceHttpCreateRequestWithURL(c,ORBIS_METHOD_GET,url.c_str(),0);if(r<0)throw std::runtime_error("Cannot create download request");
  if(offset){auto range="bytes="+std::to_string(offset)+"-";sceHttpAddRequestHeader(r,"Range",range.c_str(),0);}
  int result=sceHttpSendRequest(r,nullptr,0);fprintf(stderr,"PS4_SETUP_HTTP result=0x%x url=%s\n",result,url.c_str());
  if(result<0)throw std::runtime_error("HTTPS request failed. Check network and USB log");
 }
};
static std::string header(Request& q,const std::string& key){
 char *p=nullptr;size_t n=0;if(sceHttpGetAllResponseHeaders(q.r,&p,&n)<0||!p)return {};
 std::string s(p,n),lower=s;for(auto&c:lower)if(c>='A'&&c<='Z')c+=32;
 auto pos=lower.find(key+":");if(pos==std::string::npos)return {};pos+=key.size()+1;while(pos<s.size()&&s[pos]==' ')pos++;return s.substr(pos,s.find("\r\n",pos)-pos);
}
static std::unique_ptr<Request> request(std::string url,uint64_t offset){
 for(int hop=0;hop<8;hop++){
  auto q=std::make_unique<Request>();q->open(url,offset);int status=0;sceHttpGetStatusCode(q->r,&status);q->status=status;
  if(status==301||status==302||status==303||status==307||status==308){url=header(*q,"location");if(url.rfind("https://",0)!=0)throw std::runtime_error("Unsafe download redirect");continue;}
  if(status!=200&&!(offset&&status==206))throw std::runtime_error("Download server returned HTTP "+std::to_string(status));
  if(offset&&status==206&&header(*q,"content-range").rfind("bytes "+std::to_string(offset)+"-",0)!=0)throw std::runtime_error("Invalid resumed download range");return q;
 }throw std::runtime_error("Too many download redirects");
}
#endif
void download(const std::string& url,const std::string& path,uint64_t expected,Progress progress){
#ifdef OPENTS_PS4_HOST_TEST
 (void)url;(void)path;(void)expected;(void)progress;
 throw std::runtime_error("Native HTTPS transport must be tested on PS4");
#else
 uint64_t offset=0;FILE *existing=fopen(path.c_str(),"rb");if(existing){fseek(existing,0,SEEK_END);offset=ftell(existing);fclose(existing);}
 if(offset==expected)return;if(offset>expected)throw std::runtime_error("Partial download is too large; remove its .part file");
 auto q=request(url,offset);if(offset&&q->status==200)offset=0;
 FILE *out=fopen(path.c_str(),offset?"ab":"wb");if(!out)throw std::runtime_error("Cannot write download; check free storage");
 try{unsigned char buffer[65536];for(;;){
  if(!progress("Downloading: "+std::to_string(offset*100/expected)+"% (Circle cancels)"))throw std::runtime_error("Cancelled; partial download kept");
  int n=sceHttpReadData(q->r,buffer,sizeof(buffer));if(n<0)throw std::runtime_error("Download interrupted; choose download to resume");if(!n)break;
  offset+=n;if(offset>expected)throw std::runtime_error("Download exceeds pinned size");if(fwrite(buffer,1,n,out)!=(size_t)n)throw std::runtime_error("Download write failed; check free storage");
 }if(offset!=expected)throw std::runtime_error("Incomplete download; retry to resume");
 if(fflush(out)||fsync(fileno(out)))throw std::runtime_error("Cannot sync download");fclose(out);
 }catch(...){fclose(out);throw;}
#endif
}
std::string download_page(const std::string& url,Progress progress){
#ifdef OPENTS_PS4_HOST_TEST
 (void)url;(void)progress;throw std::runtime_error("Native HTTPS transport must be tested on PS4");
#else
 auto q=request(url,0);std::string result;char buffer[8192];for(;;){if(!progress("Finding Spanish download..."))throw std::runtime_error("Cancelled");int n=sceHttpReadData(q->r,buffer,sizeof(buffer));if(n<0)throw std::runtime_error("Spanish page unavailable");if(!n)break;if(result.size()+n>2*1024*1024)throw std::runtime_error("Spanish download page changed");result.append(buffer,n);}return result;
#endif
}
}
