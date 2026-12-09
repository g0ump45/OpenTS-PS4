/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "setup.h"
#include "download_errors.h"
#include <ctime>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <unistd.h>
#include <vector>
#ifdef OPENTS_PS4_HTTP_TEST
#include "../../tests/setup_native_stubs.h"
#elif !defined(OPENTS_PS4_HOST_TEST)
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
#if !defined(OPENTS_PS4_HOST_TEST) || defined(OPENTS_PS4_HTTP_TEST)
#include "trust/bundle.inc"
static int http=-1,pool=-1,ssl=-1;
[[noreturn]] static void failure(const char*operation,int result){
 char code[16];snprintf(code,sizeof(code),"0x%08X",unsigned(result));
 fprintf(stderr,"PS4_SETUP_NATIVE_ERROR %s code=%s\n",operation,code);
 auto now=std::time(nullptr);char clock[32]{};auto*utc=std::gmtime(&now);
 if(utc)std::strftime(clock,sizeof(clock),"%Y-%m-%dT%H:%M:%SZ",utc);
 fprintf(stderr,"PS4_SETUP_CLOCK utc=%s\n",utc?clock:"unavailable");
 std::string message=std::string(operation)+": "+code+" - "+download_error_help(uint32_t(result));
 throw std::runtime_error(message);
}
static void load_trust(int context){
 static std::vector<std::string> pems;static std::vector<SslPem> records;static std::vector<SslPem*> pointers;
 if(pems.empty()){
  pems.reserve(setup_ca_count);const std::string bundle=setup_ca_bundle;size_t start=0;
  while((start=bundle.find("-----BEGIN CERTIFICATE-----",start))!=std::string::npos){auto end=bundle.find("-----END CERTIFICATE-----",start);if(end==std::string::npos)throw std::runtime_error("Invalid bundled CA certificate");end+=25;pems.push_back(bundle.substr(start,end-start)+"\r\n");start=end;}
  if(pems.size()!=setup_ca_count)throw std::runtime_error("Incomplete bundled CA certificates");
  records.reserve(pems.size());pointers.reserve(pems.size());
  for(auto&pem:pems)records.push_back({pem.data(),pem.size()+1});
  for(auto&record:records)pointers.push_back(&record);
 }
 int rc=sceHttpsLoadCert(context,int(pointers.size()),pointers.data(),nullptr,nullptr);
 fprintf(stderr,"PS4_SETUP_TRUST certificates=%zu load=0x%08x\n",pointers.size(),unsigned(rc));
 if(rc<0)failure("Load trusted certificates",rc);
}
static void init(){
 if(http>=0)return;
 sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_NET);
 sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_SSL);
 sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_HTTP);
 sceNetInit();if(pool<0)pool=sceNetPoolCreate("OpenTS setup",4*1024*1024,0);
 if(pool<0)failure("Network pool initialization",pool);
 if(ssl<0)ssl=sceSslInit(4*1024*1024);if(ssl<0)failure("TLS initialization",ssl);
 int context=sceHttpInit(pool,ssl,4*1024*1024);if(context<0)failure("HTTP initialization",context);
 try{load_trust(context);}catch(...){sceHttpTerm(context);throw;}
 http=context;
}
struct Request {
 int t=-1,c=-1,r=-1,status=0;
 ~Request(){if(r>=0)sceHttpDeleteRequest(r);if(c>=0)sceHttpDeleteConnection(c);if(t>=0)sceHttpDeleteTemplate(t);}
 void open(const std::string& url,uint64_t offset){
  if(url.rfind("https://",0)!=0)throw std::runtime_error("HTTPS download required");
  init();t=sceHttpCreateTemplate(http,"OpenTS-PS4/0.4.9",ORBIS_HTTP_VERSION_1_1,0);
  if(t<0)failure("Create HTTP template",t);
  // Retain custom certificate trust on firmware paths that lose it for a
  // non-keepalive connection. Ownership still ends after each request/hop.
  int rc=sceHttpsEnableOption(t,0xbd);if(rc<0)failure("Enable verified HTTPS",rc);
  sceHttpSetConnectTimeOut(t,30000000);sceHttpSetResolveTimeOut(t,30000000);
  sceHttpSetRecvTimeOut(t,30000000);sceHttpSetSendTimeOut(t,30000000);
  if(sceHttpSetAutoRedirect(t,0)<0)throw std::runtime_error("Cannot configure HTTPS redirect handling");
  // Follow redirects explicitly below so HTTPS cannot silently downgrade.
  c=sceHttpCreateConnectionWithURL(t,url.c_str(),true);if(c<0)failure("Connect to download server",c);
  r=sceHttpCreateRequestWithURL(c,ORBIS_METHOD_GET,url.c_str(),0);if(r<0)failure("Create download request",r);
  if(offset){auto range="bytes="+std::to_string(offset)+"-";sceHttpAddRequestHeader(r,"Range",range.c_str(),0);}
  int result=sceHttpSendRequest(r,nullptr,0);fprintf(stderr,"PS4_SETUP_HTTP result=0x%x url=%s\n",result,url.c_str());
  if(result<0)failure("HTTPS request failed",result);
 }
};
static std::string header(Request& q,const std::string& key){
 char *p=nullptr;size_t n=0;int rc=sceHttpGetAllResponseHeaders(q.r,&p,&n);if(rc<0)failure("Read download headers",rc);if(!p)return {};
 std::string s(p,n),lower=s;for(auto&c:lower)if(c>='A'&&c<='Z')c+=32;
 auto pos=lower.find(key+":");if(pos==std::string::npos)return {};pos+=key.size()+1;while(pos<s.size()&&s[pos]==' ')pos++;return s.substr(pos,s.find("\r\n",pos)-pos);
}
static std::unique_ptr<Request> request(std::string url,uint64_t offset){
 for(int hop=0;hop<8;hop++){
  auto q=std::make_unique<Request>();q->open(url,offset);int status=0;int rc=sceHttpGetStatusCode(q->r,&status);if(rc<0)failure("Read download status",rc);q->status=status;
  if(status==301||status==302||status==303||status==307||status==308){url=header(*q,"location");if(url.rfind("https://",0)!=0)throw std::runtime_error("Unsafe download redirect");continue;}
  if(status!=200&&!(offset&&status==206))throw std::runtime_error(download_status_help(status));
  if(offset&&status==206&&header(*q,"content-range").rfind("bytes "+std::to_string(offset)+"-",0)!=0)throw std::runtime_error("Invalid resumed download range");return q;
 }throw std::runtime_error("Too many download redirects");
}
#endif
void download(const std::string& url,const std::string& path,uint64_t expected,Progress progress){
#if defined(OPENTS_PS4_HOST_TEST) && !defined(OPENTS_PS4_HTTP_TEST)
 (void)url;(void)path;(void)expected;(void)progress;
 throw std::runtime_error("Native HTTPS transport must be tested on PS4");
#else
 uint64_t offset=0;FILE *existing=fopen(path.c_str(),"rb");if(existing){fseek(existing,0,SEEK_END);offset=ftell(existing);fclose(existing);}
 if(offset==expected)return;if(offset>expected)throw std::runtime_error("Partial download is too large; remove its .part file");
 auto q=request(url,offset);if(offset&&q->status==200)offset=0;
 FILE *out=fopen(path.c_str(),offset?"ab":"wb");if(!out)throw std::runtime_error("Cannot write download; check free storage");
 try{unsigned char buffer[65536];for(;;){
  if(!progress("Downloading: "+std::to_string(offset*100/expected)+"% (Circle cancels)"))throw std::runtime_error("Cancelled; partial download kept");
  int n=sceHttpReadData(q->r,buffer,sizeof(buffer));if(n<0)failure("Download interrupted; retry to resume",n);if(!n)break;
  offset+=n;if(offset>expected)throw std::runtime_error("Download exceeds pinned size");if(fwrite(buffer,1,n,out)!=(size_t)n)throw std::runtime_error("Download write failed; check free storage");
 }if(offset!=expected)throw std::runtime_error("Incomplete download; retry to resume");
 if(fflush(out)||fsync(fileno(out)))throw std::runtime_error("Cannot sync download");fclose(out);
 }catch(...){fclose(out);throw;}
#endif
}
std::string download_page(const std::string& url,Progress progress){
#if defined(OPENTS_PS4_HOST_TEST) && !defined(OPENTS_PS4_HTTP_TEST)
 (void)url;(void)progress;throw std::runtime_error("Native HTTPS transport must be tested on PS4");
#else
 auto q=request(url,0);std::string result;char buffer[8192];for(;;){if(!progress("Finding Spanish download..."))throw std::runtime_error("Cancelled");int n=sceHttpReadData(q->r,buffer,sizeof(buffer));if(n<0)failure("Read Spanish download page",n);if(!n)break;if(result.size()+n>2*1024*1024)throw std::runtime_error("Spanish download page changed");result.append(buffer,n);}return result;
#endif
}
}
