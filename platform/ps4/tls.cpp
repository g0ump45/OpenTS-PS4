/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "tls.h"
#include "net_api.h"
#include "random.h"
#include <mbedtls/ssl.h>
#include <mbedtls/x509_crt.h>
#include <mbedtls/base64.h>
#include <mbedtls/sha1.h>
#include <algorithm>
#include <cstring>
#include <mutex>
#include <regex>
#include <stdexcept>
#include <thread>

int PS4_Relay_Random(unsigned char *out,int size) {
    if(!out||size<0)return 0;
    try {for(int i=0;i<size;) {auto word=PS4_Random_Word();int n=std::min(4,size-i);std::memcpy(out+i,&word,n);i+=n;}return 1;}
    catch(...) {return 0;}
}
unsigned char *PS4_Relay_SHA1(unsigned char const *in,size_t size,unsigned char *out) {
    return mbedtls_sha1(in,size,out)==0?out:nullptr;
}
int PS4_Relay_Base64(unsigned char *out,unsigned char const *in,int size) {
    size_t count=0;return size>=0&&mbedtls_base64_encode(out,4*((size+2)/3)+1,&count,in,size)==0?int(count):-1;
}
namespace ps4net {
namespace {
#include "../setup/trust/bundle.inc"
void Check(int rc,char const *operation) {
    if(rc==0)return;
    char text[140];std::snprintf(text,sizeof(text),"%s (TLS -0x%04x)",operation,unsigned(-rc));
    throw std::runtime_error(text);
}
bool Again(int rc) {return rc==MBEDTLS_ERR_SSL_WANT_READ||rc==MBEDTLS_ERR_SSL_WANT_WRITE;}
bool WouldBlock(int rc) {int n=ErrorNumber(rc);return n==4||n==35;}
void Pause(TlsClock::time_point deadline,std::atomic<bool> const *stop) {
    if((stop&&*stop)||TlsClock::now()>=deadline)throw std::runtime_error("Relay connection cancelled or timed out");
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
}
int Entropy(void *,unsigned char *out,size_t size) {return PS4_Relay_Random(out,int(size))?0:MBEDTLS_ERR_SSL_INTERNAL_ERROR;}
int ResolverPool() {
    static std::mutex mutex;std::lock_guard lock(mutex);static int pool=-1;
    Initialize();if(pool<0)pool=sceNetPoolCreate("OpenTS relay DNS",64*1024,0);
    if(pool<0)throw std::runtime_error("Relay DNS pool unavailable");return pool;
}
struct Resolver {
    int id;
    Resolver():id(sceNetResolverCreate("OpenTS relay",ResolverPool(),0)){if(id<0)throw std::runtime_error("Relay DNS resolver unavailable");}
    ~Resolver(){sceNetResolverDestroy(id);}
};
}
struct Tls::State {
    int fd=-1;
    mbedtls_ssl_context ssl;
    mbedtls_ssl_config config;
    mbedtls_x509_crt roots;
    State(){mbedtls_ssl_init(&ssl);mbedtls_ssl_config_init(&config);mbedtls_x509_crt_init(&roots);}
    ~State(){mbedtls_ssl_free(&ssl);mbedtls_ssl_config_free(&config);mbedtls_x509_crt_free(&roots);if(fd>=0)sceNetSocketClose(fd);}
    static int Send(void *ctx,unsigned char const *bytes,size_t size){
        auto &self=*static_cast<State*>(ctx);int n=sceNetSend(self.fd,bytes,size,0);
        return n<0?(WouldBlock(n)?MBEDTLS_ERR_SSL_WANT_WRITE:MBEDTLS_ERR_SSL_INTERNAL_ERROR):n;
    }
    static int Receive(void *ctx,unsigned char *bytes,size_t size){
        auto &self=*static_cast<State*>(ctx);int n=sceNetRecv(self.fd,bytes,size,0);
        return n<0?(WouldBlock(n)?MBEDTLS_ERR_SSL_WANT_READ:MBEDTLS_ERR_SSL_INTERNAL_ERROR):n;
    }
};
Tls::Tls():state(new State){}
Tls::~Tls()=default;
void Tls::Connect(std::string const &origin,std::atomic<bool> const *stop) {
    if(state->fd>=0)throw std::runtime_error("TLS connection already used");
    std::smatch match;
    if(!std::regex_match(origin,match,std::regex("https://([A-Za-z0-9.-]+)(:([0-9]{1,5}))?")))throw std::runtime_error("Set an HTTPS relay origin in user/multiplayer.cfg");
    Host=match[1];int port=match[3].matched?std::stoi(match[3]):443;
    if(port<1||port>65535)throw std::runtime_error("Invalid relay port");
    OrbisNetInAddr ip{};
    Resolver resolver;
    // SceNet resolver timeout is in microseconds. Never use an unbounded lookup.
    if(sceNetResolverStartNtoa(resolver.id,Host.c_str(),&ip,5000000,1,0)<0)throw std::runtime_error("Relay DNS lookup failed");
    auto deadline=TlsClock::now()+std::chrono::seconds(10);
    if(stop&&*stop)throw std::runtime_error("Relay connection cancelled");
    state->fd=sceNetSocket("OpenTS TLS",ORBIS_NET_AF_INET,ORBIS_NET_SOCK_STREAM,0);
    int on=1;
    if(state->fd<0||sceNetSetsockopt(state->fd,SocketLevel,NonBlocking,&on,sizeof(on))<0)throw std::runtime_error("Relay socket unavailable");
    auto p=uint16_t(port);p=uint16_t((p>>8)|(p<<8));
    Address address{16,ORBIS_NET_AF_INET,p,ip.s_addr,{}};
    int rc=sceNetConnect(state->fd,reinterpret_cast<OrbisNetSockaddr*>(&address),sizeof(address));
    if(rc<0&&ErrorNumber(rc)!=36&&ErrorNumber(rc)!=37&&ErrorNumber(rc)!=35)throw std::runtime_error("Relay connection failed");
    // A second connect distinguishes pending from established without relying
    // on SDK-specific epoll layouts. BSD returns EISCONN (56) when complete.
    while(rc<0&&ErrorNumber(rc)!=56){
        Pause(deadline,stop);
        rc=sceNetConnect(state->fd,reinterpret_cast<OrbisNetSockaddr*>(&address),sizeof(address));
        if(rc<0&&ErrorNumber(rc)!=36&&ErrorNumber(rc)!=37&&ErrorNumber(rc)!=35&&ErrorNumber(rc)!=56)throw std::runtime_error("Relay connection failed");
    }
    Check(mbedtls_x509_crt_parse(&state->roots,reinterpret_cast<unsigned char const*>(setup_ca_bundle),sizeof(setup_ca_bundle)),"Load relay trust roots");
#ifdef OPENTS_PS4_HOST_TEST
    // Local TLS fixture only. Native packages never accept an override root.
    if(auto *path=std::getenv("OPENTS_PS4_TLS_TEST_CA")){
        FILE *file=std::fopen(path,"rb");if(!file)throw std::runtime_error("Test CA unavailable");
        std::string pem;char b[4096];size_t n;while((n=std::fread(b,1,sizeof(b),file)))pem.append(b,n);std::fclose(file);
        if(pem.size()>65536)throw std::runtime_error("Test CA too large");
        Check(mbedtls_x509_crt_parse(&state->roots,reinterpret_cast<unsigned char const*>(pem.c_str()),pem.size()+1),"Load fixture root");
    }
#endif
    Check(mbedtls_ssl_config_defaults(&state->config,MBEDTLS_SSL_IS_CLIENT,MBEDTLS_SSL_TRANSPORT_STREAM,MBEDTLS_SSL_PRESET_DEFAULT),"TLS configuration");
    mbedtls_ssl_conf_authmode(&state->config,MBEDTLS_SSL_VERIFY_REQUIRED);
    mbedtls_ssl_conf_ca_chain(&state->config,&state->roots,nullptr);
    mbedtls_ssl_conf_rng(&state->config,Entropy,nullptr);
    mbedtls_ssl_conf_min_tls_version(&state->config,MBEDTLS_SSL_VERSION_TLS1_2);
    Check(mbedtls_ssl_setup(&state->ssl,&state->config),"TLS setup");
    Check(mbedtls_ssl_set_hostname(&state->ssl,Host.c_str()),"TLS hostname");
    mbedtls_ssl_set_bio(&state->ssl,state.get(),State::Send,State::Receive,nullptr);
    while((rc=mbedtls_ssl_handshake(&state->ssl))!=0){if(!Again(rc))Check(rc,"Relay TLS verification failed");Pause(deadline,stop);}
    if(mbedtls_ssl_get_verify_result(&state->ssl))throw std::runtime_error("Relay certificate verification failed");
    if(match[3].matched)Host+=":"+std::to_string(port);
}
int Tls::Read(void *out,int size,TlsClock::time_point deadline,std::atomic<bool> const *stop){
    for(;;){int n=mbedtls_ssl_read(&state->ssl,static_cast<unsigned char*>(out),size);if(n>0)return n;if(!Again(n))throw std::runtime_error("Relay connection closed");Pause(deadline,stop);}
}
void Tls::Write(void const *in,size_t size,std::atomic<bool> const *stop){
    auto *bytes=static_cast<unsigned char const*>(in);auto deadline=TlsClock::now()+std::chrono::seconds(5);
    while(size){int n=mbedtls_ssl_write(&state->ssl,bytes,std::min(size,size_t(16384)));if(n>0){bytes+=n;size-=n;}else{if(!Again(n))throw std::runtime_error("Relay write failed");Pause(deadline,stop);}}
}
bool Tls::Available() const{
    if(mbedtls_ssl_check_pending(&state->ssl))return true;
    unsigned char byte;int n=sceNetRecv(state->fd,&byte,1,2);return n>=0||!WouldBlock(n);
}
}
