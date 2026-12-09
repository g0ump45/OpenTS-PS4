// SPDX-License-Identifier: GPL-3.0-or-later
// Android v1.4.1 relay framing, directory and profile adapter for Linux handhelds.
#include "android_relay_socket.h"
#include "gamedirs.h"
#include "json.hpp"
#ifdef OPENTS_PS4
#include "../../platform/ps4/tls.h"
#include "../../platform/ps4/user_tools.h"
#include "../../platform/ps4/net_api.h"
#define RAND_bytes PS4_Relay_Random
#define SHA1 PS4_Relay_SHA1
#define EVP_EncodeBlock PS4_Relay_Base64
#else
#include <openssl/ssl.h>
#include <openssl/rand.h>
#include <openssl/sha.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <poll.h>
#include <sys/socket.h>
#endif
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <atomic>
#include <chrono>
#include <deque>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <regex>
#include <thread>
#include <sstream>
#include <cctype>

namespace {
using Json = nlohmann::json;
using Clock = std::chrono::steady_clock;
bool Hex(std::string const & value, size_t size)
{
    return value.size() == size && value.find_first_not_of("0123456789abcdef") == std::string::npos;
}
std::string Random_Hex(size_t size)
{
    std::vector<unsigned char> bytes((size + 1) / 2);
    if (RAND_bytes(bytes.data(), int(bytes.size())) != 1) throw std::runtime_error("Secure random unavailable");
    std::string result;
    for (auto b : bytes) { result += "0123456789abcdef"[b >> 4]; result += "0123456789abcdef"[b & 15]; }
    return result.substr(0, size);
}
std::string Display(std::string value)
{
    for (auto & ch : value) if (static_cast<unsigned char>(ch) < 32 || static_cast<unsigned char>(ch) > 126) ch = ' ';
    return value;
}
std::string Origin()
{
    if (auto * override = std::getenv("OPENTS_RELAY_URL")) return override;
    std::ifstream file(User_File_Write_Name("multiplayer.cfg"));
    std::string value;
    std::getline(file, value);
    if (!value.empty() && value.back() == '\r') value.pop_back();
    return value.empty() ? "https://opents-a-game-relay.g0ump45digital.workers.dev" : value;
}
std::mutex ProfileMutex;
Json Profiles()
{
    std::ifstream file(std::filesystem::path(User_File_Write_Name("multiplayer-profiles.json")));
    auto data = Json::parse(file, nullptr, false);
    return data.is_object() ? data : Json{{"selected", ""}, {"profiles", Json::object()}};
}
bool Save_Profiles(Json const & profiles)
{
    auto path = std::filesystem::path(User_File_Write_Name("multiplayer-profiles.json"));
    auto temporary = path.string() + ".tmp";
    int fd = open(temporary.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, 0600);
    if (fd < 0) return false;
    fchmod(fd, 0600);
    auto text = profiles.dump();
    size_t offset = 0;
    while (offset < text.size()) {
        auto count = write(fd, text.data() + offset, text.size() - offset);
        if (count <= 0) { close(fd); unlink(temporary.c_str()); return false; }
        offset += size_t(count);
    }
    bool ok = fsync(fd) == 0;
    close(fd);
    if (ok) ok = rename(temporary.c_str(), path.c_str()) == 0;
    if (!ok) unlink(temporary.c_str());
    return ok;
}

// Nonblocking sockets keep cancellation and every network operation bounded.
// OpenSSL verifies both the certificate chain and the requested DNS hostname.
#ifdef OPENTS_PS4
using Tls = ps4net::Tls;
#else
class Tls {
    int Fd = -1;
    SSL_CTX * Context = nullptr;
    SSL * Stream = nullptr;
public:
    std::string Host;
    ~Tls() { if (Stream) SSL_free(Stream); if (Context) SSL_CTX_free(Context); if (Fd >= 0) close(Fd); }
    void Wait(int events, Clock::time_point deadline, std::atomic<bool> const * stop = nullptr)
    {
        for (;;) {
            if ((stop && *stop) || Clock::now() >= deadline) throw std::runtime_error("Network operation timed out");
            pollfd p{Fd, short(events), 0};
            int n = poll(&p, 1, 50);
            if (n > 0) {
                if (p.revents & (POLLERR | POLLHUP | POLLNVAL)) throw std::runtime_error("Connection closed");
                if (p.revents & events) return;
            } else if (n < 0 && errno != EINTR) throw std::runtime_error("Network poll failed");
        }
    }
    void Connect(std::string const & origin, std::atomic<bool> const * stop = nullptr)
    {
        std::smatch match;
        if (!std::regex_match(origin, match, std::regex("https://([A-Za-z0-9.-]+)(:([0-9]{1,5}))?")))
            throw std::runtime_error("Set an HTTPS relay origin in user/multiplayer.cfg");
        Host = match[1];
        std::string port = match[3].matched ? match[3].str() : "443";
        if (std::stoi(port) < 1 || std::stoi(port) > 65535) throw std::runtime_error("Invalid relay port");
        addrinfo hint{}, * list = nullptr;
        hint.ai_socktype = SOCK_STREAM;
        // DNS uses the system resolver; socket connect/TLS/read/write have deadlines.
        if (getaddrinfo(Host.c_str(), port.c_str(), &hint, &list)) throw std::runtime_error("Relay DNS lookup failed");
        std::unique_ptr<addrinfo, decltype(&freeaddrinfo)> addresses(list, freeaddrinfo);
        auto deadline = Clock::now() + std::chrono::seconds(5);
        bool connected = false;
        for (auto * a = list; a; a = a->ai_next) {
            if (Fd >= 0) close(Fd);
            Fd = socket(a->ai_family, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
            if (Fd < 0) continue;
            int result = connect(Fd, a->ai_addr, a->ai_addrlen);
            if (result < 0 && errno != EINPROGRESS) continue;
            try { if (result < 0) Wait(POLLOUT, deadline, stop); } catch (...) { continue; }
            int error = 0; socklen_t length = sizeof(error);
            if (!getsockopt(Fd, SOL_SOCKET, SO_ERROR, &error, &length) && !error) { connected = true; break; }
        }
        if (!connected) throw std::runtime_error("Could not connect to relay");
        Context = SSL_CTX_new(TLS_client_method());
        if (!Context) throw std::runtime_error("TLS initialization failed");
        SSL_CTX_set_min_proto_version(Context, TLS1_2_VERSION);
        SSL_CTX_set_verify(Context, SSL_VERIFY_PEER, nullptr);
        SSL_CTX_set_default_verify_paths(Context);
        // The test package carries a CA bundle for handhelds without a system bundle.
        SSL_CTX_load_verify_locations(Context, "lib/ca-certificates.crt", nullptr);
        Stream = SSL_new(Context);
        if (!Stream || !SSL_set_fd(Stream, Fd) || !SSL_set_tlsext_host_name(Stream, Host.c_str()) || !SSL_set1_host(Stream, Host.c_str()))
            throw std::runtime_error("TLS hostname setup failed");
        for (;;) {
            int result = SSL_connect(Stream);
            if (result == 1) break;
            int error = SSL_get_error(Stream, result);
            if (error != SSL_ERROR_WANT_READ && error != SSL_ERROR_WANT_WRITE) throw std::runtime_error("Relay TLS verification failed");
            Wait(error == SSL_ERROR_WANT_READ ? POLLIN : POLLOUT, deadline, stop);
        }
        if (match[3].matched) Host += ":" + port;
    }
    int Read(void * data, int size, Clock::time_point deadline, std::atomic<bool> const * stop = nullptr)
    {
        for (;;) {
            int n = SSL_read(Stream, data, size);
            if (n > 0) return n;
            int error = SSL_get_error(Stream, n);
            if (error != SSL_ERROR_WANT_READ && error != SSL_ERROR_WANT_WRITE) throw std::runtime_error("Connection closed");
            Wait(error == SSL_ERROR_WANT_READ ? POLLIN : POLLOUT, deadline, stop);
        }
    }
    void Write(void const * data, size_t size, std::atomic<bool> const * stop = nullptr)
    {
        auto * bytes = static_cast<unsigned char const *>(data);
        auto deadline = Clock::now() + std::chrono::seconds(5);
        while (size) {
            int n = SSL_write(Stream, bytes, int(std::min(size, size_t(16384))));
            if (n > 0) { bytes += n; size -= n; continue; }
            int error = SSL_get_error(Stream, n);
            if (error != SSL_ERROR_WANT_READ && error != SSL_ERROR_WANT_WRITE) throw std::runtime_error("Relay write failed");
            Wait(error == SSL_ERROR_WANT_READ ? POLLIN : POLLOUT, deadline, stop);
        }
    }
    bool Available() const { pollfd p{Fd,POLLIN,0}; return SSL_pending(Stream) > 0 || poll(&p,1,0) > 0; }
};
#endif

struct Response { int Status = 0; std::map<std::string,std::string> Headers; std::string Pending; };
Response Headers(Tls & tls, std::atomic<bool> const * stop = nullptr)
{
    Response response;
    std::string data;
    auto deadline = Clock::now() + std::chrono::seconds(5);
    while (data.find("\r\n\r\n") == std::string::npos) {
        char buffer[2048]; data.append(buffer, tls.Read(buffer, sizeof(buffer), deadline, stop));
        if (data.size() > 16384) throw std::runtime_error("HTTP headers too large");
    }
    size_t end = data.find("\r\n\r\n");
    response.Pending = data.substr(end + 4);
    std::istringstream lines(data.substr(0,end));
    std::string line;
    std::getline(lines,line);
    if (line.compare(0,9,"HTTP/1.1 ") && line.compare(0,9,"HTTP/1.0 ")) throw std::runtime_error("Invalid HTTP response");
    response.Status = std::stoi(line.substr(9,3));
    while (std::getline(lines,line)) {
        auto colon = line.find(':');
        if (colon == std::string::npos) continue;
        auto key = line.substr(0,colon);
        for (auto & c : key) c = char(std::tolower(static_cast<unsigned char>(c)));
        auto value = line.substr(colon+1);
        auto begin = value.find_first_not_of(" \t");
        value = begin == std::string::npos ? "" : value.substr(begin);
        if (!value.empty() && value.back() == '\r') value.pop_back();
        response.Headers[key] = value;
    }
    return response;
}
std::pair<int,std::string> Request(std::string const & method, std::string const & path, std::string const & token, Json const & data = nullptr, std::string const & origin = "")
{
    Tls tls; tls.Connect(origin.empty()?Origin():origin);
    std::string body = data.is_null() ? "" : data.dump();
    std::string request = method + " " + path + " HTTP/1.1\r\nHost: " + tls.Host + "\r\nConnection: close\r\nAccept: application/json\r\n";
    if (!token.empty()) request += "Authorization: Bearer " + token + "\r\n";
    request += "Content-Type: application/json\r\nContent-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body;
    tls.Write(request.data(),request.size());
    auto response = Headers(tls);
    std::string raw = std::move(response.Pending);
    auto deadline = Clock::now() + std::chrono::seconds(5);
    size_t offset = 0;
    auto more = [&] {
        char buffer[4096]; raw.append(buffer,tls.Read(buffer,sizeof(buffer),deadline));
        if (raw.size() > 131072) throw std::runtime_error("HTTP response too large");
    };
    auto ensure = [&](size_t size) { if (size > 131072) throw std::runtime_error("HTTP body too large"); while (raw.size() < size) more(); };
    std::string result;
    if (response.Headers["transfer-encoding"] == "chunked") {
        for (;;) {
            size_t line;
            while ((line = raw.find("\r\n",offset)) == std::string::npos) more();
            auto text = raw.substr(offset,line-offset);
            size_t consumed = 0;
            auto length = std::stoul(text,&consumed,16);
            if (!consumed || (consumed < text.size() && text[consumed] != ';') || length > 65536-result.size()) throw std::runtime_error("Invalid HTTP chunk");
            offset = line+2;
            if (!length) break;
            ensure(offset+length+2);
            if (raw.compare(offset+length,2,"\r\n")) throw std::runtime_error("Invalid HTTP chunk ending");
            result.append(raw,offset,length); offset += length+2;
        }
    } else if (response.Headers.count("content-length")) {
        size_t length = std::stoul(response.Headers["content-length"]);
        if (length > 65536) throw std::runtime_error("HTTP body too large");
        ensure(length); result = raw.substr(0,length);
    } else if (response.Status != 204) {
        throw std::runtime_error("HTTP response requires a bounded body");
    }
    return {response.Status,result};
}

class LinuxRelay final : public RelayConnection {
    std::atomic<int> LocalSeat{-1};
    std::atomic<bool> Stop{false};
    mutable std::mutex Mutex;
    std::deque<std::vector<unsigned char>> Incoming[2];
    struct Packet { unsigned Op; std::vector<unsigned char> Bytes; };
    std::deque<Packet> Outgoing;
    size_t QueuedBytes = 0;
    unsigned TraceSent[2]{}, TraceReceived[2]{};
    std::thread Worker;
    bool Queue(unsigned op, void const * data, size_t size)
    {
        std::lock_guard lock(Mutex);
        if (Stop || LocalSeat < 0 || size > 1402 || QueuedBytes+size > 128*1024 || Outgoing.size() >= 256) return false;
        auto * bytes = static_cast<unsigned char const *>(data);
        Outgoing.push_back({op,{bytes,bytes+size}}); QueuedBytes += size; return true;
    }
    void Frame(Tls & tls, unsigned op, std::vector<unsigned char> const & bytes)
    {
        std::vector<unsigned char> frame{static_cast<unsigned char>(0x80|op)};
        if (bytes.size() < 126) frame.push_back(0x80|bytes.size());
        else { frame.push_back(0xfe); frame.push_back(bytes.size()>>8); frame.push_back(bytes.size()); }
        unsigned char mask[4];
        if (RAND_bytes(mask,4) != 1) throw std::runtime_error("WebSocket masking failed");
        frame.insert(frame.end(),mask,mask+4);
        for (size_t i=0;i<bytes.size();++i) frame.push_back(bytes[i]^mask[i%4]);
        tls.Write(frame.data(),frame.size(),&Stop);
    }
    void Run(std::string origin, std::string room, std::string token, std::string key, bool host)
    {
        try {
            Tls tls; tls.Connect(origin,&Stop);
            unsigned char random[16];
            if (RAND_bytes(random,sizeof(random)) != 1) throw std::runtime_error("WebSocket key failed");
            unsigned char encoded[25]{}; EVP_EncodeBlock(encoded,random,sizeof(random));
            std::string nonce(reinterpret_cast<char *>(encoded));
            std::string request="GET /relay/"+room+" HTTP/1.1\r\nHost: "+tls.Host+"\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Version: 13\r\nSec-WebSocket-Key: "+nonce+"\r\nAuthorization: Bearer "+token+"\r\n";
            if (host) request += "X-Relay-Role: host\r\nX-Relay-Join-Key: "+key+"\r\n";
            request += "\r\n"; tls.Write(request.data(),request.size(),&Stop);
            auto response=Headers(tls,&Stop);
            auto hashInput=nonce+"258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
            unsigned char digest[20],accept[29]{};
            SHA1(reinterpret_cast<unsigned char const *>(hashInput.data()),hashInput.size(),digest);
            EVP_EncodeBlock(accept,digest,20);
            if(response.Status!=101 || response.Headers["sec-websocket-accept"]!=reinterpret_cast<char *>(accept))
                throw std::runtime_error("Relay WebSocket handshake rejected");
            std::vector<unsigned char> buffer(response.Pending.begin(),response.Pending.end()),fragment;
            unsigned fragmentOp=0;
            auto nextPing=Clock::now()+std::chrono::seconds(20);
            auto lastData=Clock::now();
            while(!Stop) {
                for(int i=0;i<32;++i) {
                    Packet packet;
                    { std::lock_guard lock(Mutex); if(Outgoing.empty())break; packet=std::move(Outgoing.front());Outgoing.pop_front();QueuedBytes-=packet.Bytes.size(); }
                    Frame(tls,packet.Op,packet.Bytes);
                }
                if(Clock::now()>=nextPing) { Frame(tls,9,{});nextPing=Clock::now()+std::chrono::seconds(20); }
                if(Clock::now()-lastData>std::chrono::seconds(60))throw std::runtime_error("Relay stopped responding");
                if(tls.Available()) {
                    unsigned char bytes[4096];int count=tls.Read(bytes,sizeof(bytes),Clock::now()+std::chrono::seconds(5),&Stop);
                    buffer.insert(buffer.end(),bytes,bytes+count);lastData=Clock::now();
                }
                while(buffer.size()>=2) {
                    unsigned op=buffer[0]&15;bool fin=buffer[0]&128;size_t size=buffer[1]&127,header=2;
                    if((buffer[0]&0x70)||(buffer[1]&0x80)||size==127)throw std::runtime_error("Invalid relay frame");
                    if(size==126) { if(buffer.size()<4)break;size=size_t(buffer[2])*256+buffer[3];header=4; }
                    if(size>16384||(op>=8&&(!fin||size>125)))throw std::runtime_error("Oversized relay frame");
                    if(buffer.size()<header+size)break;
                    std::vector<unsigned char> data(buffer.begin()+header,buffer.begin()+header+size);
                    buffer.erase(buffer.begin(),buffer.begin()+header+size);
                    if(op==8) { Frame(tls,8,data);throw std::runtime_error("Relay closed"); }
                    if(op==9) { Frame(tls,10,data);continue; }
                    if(op==10)continue;
                    if(op==0) { if(!fragmentOp)throw std::runtime_error("Unexpected continuation"); }
                    else if(op==1||op==2) { if(fragmentOp)throw std::runtime_error("Nested relay frame");fragmentOp=op; }
                    else throw std::runtime_error("Unknown relay opcode");
                    fragment.insert(fragment.end(),data.begin(),data.end());
                    if(fragment.size()>16384)throw std::runtime_error("Relay message too large");
                    if(!fin)continue;
                    if(fragmentOp==1 && LocalSeat==-1) {
                        auto assignment=Json::parse(fragment.begin(),fragment.end());
                        int seat=assignment.at("seat");if(seat<0||seat>7)throw std::runtime_error("Invalid relay seat");LocalSeat=seat;
                    } else if(fragmentOp==2 && fragment.size()>=3 && fragment.size()<=1402 && fragment[0]<8 && fragment[0]!=LocalSeat && fragment[1]<2) {
                        std::lock_guard lock(Mutex);auto & queue=Incoming[fragment[1]];
                        if(queue.size()==256)queue.pop_front();queue.push_back(fragment);
                    }
                    fragment.clear();fragmentOp=0;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
        } catch(std::exception const & error) { fprintf(stderr,"Multiplayer relay: %s\n",error.what()); }
        LocalSeat=-2;Stop=true;
    }
public:
    LinuxRelay(std::string origin,std::string room,std::string token,std::string key,bool host)
        :Worker([this,origin,room,token,key,host]{Run(origin,room,token,key,host);}){}
    ~LinuxRelay() override { Stop=true;if(Worker.joinable())Worker.join(); }
    int Seat() const override {return LocalSeat;}
    bool Connected() const override {return LocalSeat>=0&&!Stop;}
    bool Send(unsigned channel,unsigned seat,void const * bytes,int length) override
    {
        if(channel>1||seat>7||seat==unsigned(LocalSeat)||!bytes||length<1||length>1400)return false;
        if(std::getenv("OPENTS_NETWORK_TRACE") && TraceSent[channel]++ < 4)
            fprintf(stderr,"Relay send: local=%d channel=%u peer=%u length=%d\n",int(LocalSeat),channel,seat,length);
        std::vector<unsigned char> data{static_cast<unsigned char>(seat),static_cast<unsigned char>(channel)};
        auto * p=static_cast<unsigned char const *>(bytes);data.insert(data.end(),p,p+length);
        return Queue(2,data.data(),data.size());
    }
    TransferResult Receive(unsigned channel,void * bytes,int capacity,unsigned & seat) override
    {
        if(channel>1||!bytes||capacity<1)return{SocketError::MESSAGE_SIZE,0};
        std::lock_guard lock(Mutex);auto & queue=Incoming[channel];
        if(queue.empty()||Stop)return{SocketError::WOULD_BLOCK,0};
        auto packet=std::move(queue.front());queue.pop_front();
        if(packet.size()-2>size_t(capacity))return{SocketError::MESSAGE_SIZE,0};
        seat=packet[0];
        if(std::getenv("OPENTS_NETWORK_TRACE") && TraceReceived[channel]++ < 4)
            fprintf(stderr,"Relay receive: local=%d channel=%u peer=%u length=%zu\n",int(LocalSeat),channel,seat,packet.size()-2);
        memcpy(bytes,packet.data()+2,packet.size()-2);return{SocketError::NONE,int(packet.size()-2)};
    }
    bool Match_Event(char const * type,char const * first,char const * second) override
    {
        Json message{{"type",type}};
        if(std::string(type)=="started") {
            std::lock_guard lock(ProfileMutex);auto profiles=Profiles();auto id=profiles.value("selected",std::string());
            message["map"]=first;message["spectator"]=std::string(second)=="yes";message["profile"]=id;
            message["profileKey"]=profiles["profiles"].contains(id)?profiles["profiles"][id].value("key",""):"";
        } else if(std::string(type)=="result") {message["outcome"]=first;message["reason"]=second;}
        else return false;
        auto text=message.dump();return Queue(1,text.data(),text.size());
    }
};
}

bool Android_Has_Relay(){return !Origin().empty();}
std::shared_ptr<RelayConnection> Android_Open_Relay(std::string const & origin,std::string const & room,
    std::string const & token,std::string const & joinKey,bool host)
{
    if(!Hex(room,32)||!Hex(token,64)||(host&&!Hex(joinKey,64)))return{};
    return std::make_shared<LinuxRelay>(origin.empty()?Origin():origin,room,token,joinKey,host);
}

std::string Android_Room_Request(std::string const & method,std::string const & id,std::string const & token,
    std::string const & name,std::string const & map,int protocol,int players,int capacity)
{
    try {
        #ifdef OPENTS_PS4
        if(method=="CHAT_COPY_ROOM") {PS4_Export_Public_Text("room-code.txt",name+"\n");return "";}
#endif
        if(method=="CHAT_REPORT") {
#ifdef OPENTS_PS4
            PS4_Export_Public_Text("chat-report.txt",name);return "";
#else
            auto path=std::filesystem::path(User_File_Write_Name("chat-report.txt"));
            std::ofstream file(path);file<<name;return file?"":"!Could not save chat report.";
#endif
        }
        if(method.rfind("PROFILE_",0)==0) {
            std::lock_guard lock(ProfileMutex);auto profiles=Profiles();auto selected=profiles.value("selected",std::string());
            auto & saved=profiles["profiles"];
            if(!saved.is_object())throw std::runtime_error("Invalid saved profiles");
            if(method=="PROFILE_ID")return selected;
            if(method=="PROFILE_SELECTED")return saved.contains(selected)?saved[selected].value("name",""):"";
            if(method=="PROFILE_LIST") {std::string list;for(auto it=saved.begin();it!=saved.end();++it)list+=it.key()+"\t"+Display(it.value().value("name",""))+"\n";return list;}
            if(method=="PROFILE_SELECT") {if(!Hex(name,32)||!saved.contains(name))return "!Unknown saved profile.";profiles["selected"]=name;return Save_Profiles(profiles)?"":"!Could not save selected profile.";}
            bool create=method=="PROFILE_CREATE",update=create||method=="PROFILE_SAVE",lookup=method=="PROFILE_LOOKUP";
            std::string profileId=lookup?name:create?Random_Hex(32):selected;
            std::string key=create?Random_Hex(64):saved.contains(selected)?saved[selected].value("key",""):"";
            if(!Hex(profileId,32)||(!lookup&&!Hex(key,64)))return "!No public profile selected.";
            auto [status,body]=Request(update?"PUT":"GET","/profiles/"+profileId,lookup?"":key,update?Json{{"name",name}}:Json());
            if(status!=200)return "!Profile service returned HTTP "+std::to_string(status)+".";
            if(update) {saved[profileId]={{"key",key},{"name",name}};profiles["selected"]=profileId;return Save_Profiles(profiles)?"":"!Could not save profile.";}
            auto data=Json::parse(body);
            if(!lookup) {saved[profileId]={{"key",key},{"name",data.at("name")}};if(!Save_Profiles(profiles))return "!Could not save profile.";}
            auto outcomes=data.at("outcomes"),exits=data.at("exits");
            std::string result=Display(data.at("name"))+"\nID "+profileId+"\n";
            for(auto const * field:{"win","loss","draw","unresolved"})result+=std::string(field)+" "+std::to_string(outcomes.value(field,0))+"  ";
            result+='\n';for(auto const * field:{"surrender","disconnect","desync","aborted"})result+=std::string(field)+" "+std::to_string(exits.value(field,0))+"  ";
            result+='\n';for(auto const & match:data.at("history"))result+=Display(match.at("map"))+" / "+Display(match.at("outcome"))+" / "+Display(match.at("exit_reason"))+"\n";
            return result;
        }
        if(method!="GET"&&method!="PUT"&&method!="DELETE")return "!Unsupported multiplayer request.";
        if(method!="GET"&&(!Hex(id,32)||!Hex(token,64)))return "!Invalid room credentials.";
        auto [status,body]=Request(method,"/rooms"+(method=="GET"?std::string():"/"+id),token,
            method=="PUT"?Json{{"name",name},{"map",map},{"protocol",protocol},{"players",players},{"capacity",capacity}}:Json());
        if(status<200||status>=300)return "!Room directory returned HTTP "+std::to_string(status)+".";
        if(method!="GET")return "";
        auto rooms=Json::parse(body);if(!rooms.is_array())return "!Invalid room directory response.";
        std::string result;
        for(auto const & room:rooms) {
            int count=room.at("players"),maximum=room.at("capacity");std::string host=room.at("host"),roomId=room.at("id");

            if(room.at("protocol")!=protocol||count<1||maximum<2||maximum>8||count>=maximum)continue;
            if(host=="relay") {if(!Hex(roomId,32))continue;host="relay:"+roomId;}
            else {
#ifdef OPENTS_PS4
                uint32_t ipv4{};if(sceNetInetPton(2,host.c_str(),&ipv4)!=1)continue;
#else
                in_addr ipv4{};if(inet_pton(AF_INET,host.c_str(),&ipv4)!=1)continue;
#endif
            }
            result+=host+"\t"+Display(room.at("name"))+" / "+Display(room.at("map"))+" ("+std::to_string(count)+"/"+std::to_string(maximum)+")\n";
        }
        return result;
    }catch(std::exception const & error){return std::string("!")+error.what();}
}

#ifdef OPENTS_PS4
std::string PS4_Public_Address(){
    try{
        auto [status,body]=Request("GET","/?format=json","",nullptr,"https://api.ipify.org");
        if(status!=200)throw std::runtime_error("Public address service returned HTTP "+std::to_string(status));
        auto ip=Json::parse(body).at("ip").get<std::string>();uint32_t address{};
        if(sceNetInetPton(2,ip.c_str(),&address)!=1)throw std::runtime_error("Invalid public IPv4 response");return ip;
    }catch(std::exception const &e){return std::string("!")+e.what();}
}
#endif
