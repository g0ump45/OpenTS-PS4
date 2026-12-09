/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "user_tools.h"
#include "gamedirs.h"
#include <filesystem>
#include <fstream>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <stdexcept>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <ctime>
#include <cerrno>
#include <cstring>
#include <dirent.h>
#include <algorithm>
namespace {
namespace fs=std::filesystem;
std::mutex mutex;std::string last;
std::vector<fs::path> Roots(){
#ifdef OPENTS_PS4_HOST_TEST
    if(auto *root=std::getenv("OPENTS_PS4_TOOLS_USB"))return {fs::path(root)};
    return {};
#else
    return {"/mnt/usb0","/mnt/usb1"};
#endif
}
void Directory(fs::path const &path){
    auto status=fs::symlink_status(path);
    if(fs::is_symlink(status))throw std::runtime_error("Export folder is a symbolic link");
    if(fs::exists(status)&&!fs::is_directory(status))throw std::runtime_error("Export path is not a folder");
    if(!fs::exists(status))fs::create_directory(path);
}
fs::path USB(){
    for(auto const &root:Roots())if(fs::is_directory(root)){
        auto folder=root/"opents-ps4";Directory(folder);Directory(folder/"exports");return folder/"exports";
    }
    throw std::runtime_error("No USB drive is visible. Insert it and reopen the app.");
}
void Write(fs::path const &path,std::string const &text){
    auto temp=path;temp+=".tmp";
    int fd=open(temp.c_str(),O_WRONLY|O_CREAT|O_TRUNC|O_NOFOLLOW,0600);
    if(fd<0)throw std::runtime_error("Cannot open export file");
    fchmod(fd,0600);bool ok=true;size_t offset=0;
    while(ok&&offset<text.size()){auto n=write(fd,text.data()+offset,text.size()-offset);if(n<=0)ok=false;else offset+=n;}
    if(ok)ok=fsync(fd)==0;if(close(fd))ok=false;
    if(!ok){unlink(temp.c_str());throw std::runtime_error("Cannot finish export; check free space");}
    if(rename(temp.c_str(),path.c_str())){unlink(temp.c_str());throw std::runtime_error("Cannot commit export file");}
}
void Copy(fs::path const &source,fs::path const &target,uint64_t &total){
    if(!fs::is_regular_file(fs::symlink_status(source)))throw std::runtime_error("Backup source is not a plain file");
    auto size=fs::file_size(source);if(size>64*1024*1024||total+size>512*1024*1024)throw std::runtime_error("Backup size limit exceeded");
    std::ifstream input(source,std::ios::binary);if(!input)throw std::runtime_error("Cannot read save for backup");
    int fd=open(target.c_str(),O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW,0600);if(fd<0)throw std::runtime_error("Cannot create backup file");
    bool ok=true;uint64_t copied=0;std::array<char,65536> buffer{};
    while(input){input.read(buffer.data(),buffer.size());auto count=input.gcount();size_t offset=0;
        if(copied+count>size){ok=false;break;}
        while(offset<size_t(count)){auto n=write(fd,buffer.data()+offset,size_t(count)-offset);if(n<=0){ok=false;break;}offset+=n;}
        if(!ok)break;copied+=count;
    }
    ok=ok&&input.eof()&&copied==size&&fsync(fd)==0;if(close(fd))ok=false;
    if(!ok){unlink(target.c_str());throw std::runtime_error("Backup interrupted; original saves were kept");}total+=size;
}
}
std::string PS4_Export_Public_Text(std::string const &name,std::string const &text){
    std::lock_guard lock(mutex);
    if((name!="room-code.txt"&&name!="chat-report.txt")||text.size()>65536)throw std::runtime_error("Invalid support export");
    auto internal=User_File_Write_Name(name.c_str());Write(internal,text);last=internal;
    try{auto target=USB()/name;Write(target,text);last=target.string();}catch(std::exception const &e){std::fprintf(stderr,"PS4_EXPORT_USB unavailable: %s\n",e.what());}
    std::fprintf(stderr,"PS4_EXPORT path=%s\n",last.c_str());return last;
}
std::string PS4_Last_Export(){std::lock_guard lock(mutex);return last;}
namespace {
// OpenOrbis libc++ filesystem status uses fstatat, which returns ENOSYS on the
// tested console. Keep report recovery on the working C file/directory APIs.
bool Report_Name(std::string const &name){
 return name.rfind("SYNC_H",0)==0&&name.size()<=120&&name.size()>4&&name.substr(name.size()-4)==".LOG"&&
  name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_.-")==std::string::npos;
}
void Report_Directory(std::string const &path){
 int fd=::open(path.c_str(),O_RDONLY|O_NOFOLLOW);
 if(fd<0&&errno==ENOENT){if(::mkdir(path.c_str(),0777)&&errno!=EEXIST)throw std::runtime_error("Cannot create report folder");fd=::open(path.c_str(),O_RDONLY|O_NOFOLLOW);}
 if(fd<0)throw std::runtime_error("Cannot open plain report folder");
 struct stat info{};bool ok=::fstat(fd,&info)==0&&S_ISDIR(info.st_mode);::close(fd);
 if(!ok)throw std::runtime_error("Report path is not a plain folder");
}
std::string Report_USB(){
 for(auto const &root:Roots()){
  // Opening the existing mount never creates a fake /mnt/usbN directory.
  DIR *dir=::opendir(root.c_str());if(!dir)continue;::closedir(dir);
  auto folder=(root/"opents-ps4").string();Report_Directory(folder);
  folder+="/exports";Report_Directory(folder);folder+="/desync";Report_Directory(folder);return folder;
 }
 throw std::runtime_error("No USB drive is visible");
}
struct Report_File {int fd=-1;~Report_File(){if(fd>=0)::close(fd);}};
void Report_To_Main_Log(int input,std::string const &path){
 if(::lseek(input,0,SEEK_SET)<0)return;
 std::fprintf(stderr,"\nPS4_DESYNC_REPORT_CONTENT_BEGIN source=%s limit=2097152\n",path.c_str());
 char bytes[8192];size_t total=0;
 while(total<2*1024*1024){auto n=::read(input,bytes,std::min(sizeof(bytes),size_t(2*1024*1024-total)));if(n<=0)break;std::fwrite(bytes,1,size_t(n),stderr);total+=size_t(n);}
 std::fprintf(stderr,"\nPS4_DESYNC_REPORT_CONTENT_END bytes=%zu\n",total);std::fflush(stderr);
}
}
void PS4_Export_Sync_Report(std::string const &path) noexcept {
 try {
  std::lock_guard lock(mutex);auto name=fs::path(path).filename().string();
  if(!Report_Name(name)||fs::path(path).lexically_normal()!=fs::path(User_File_Write_Name(name.c_str())).lexically_normal())
   throw std::runtime_error("Invalid desync report path");
  Report_File input;input.fd=::open(path.c_str(),O_RDONLY|O_NOFOLLOW);
  struct stat info{};if(input.fd<0||::fstat(input.fd,&info)||!S_ISREG(info.st_mode)||info.st_size<0||info.st_size>64*1024*1024)
   throw std::runtime_error("Desync report is not a bounded plain file");
  // The user's main log must remain useful even if USB export fails again.
  Report_To_Main_Log(input.fd,path);
  try {
   auto target=Report_USB()+"/"+name;Report_File output;output.fd=::open(target.c_str(),O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW,0600);
   if(output.fd<0){if(errno==EEXIST){std::fprintf(stderr,"PS4_DESYNC_REPORT USB file already exists; internal retained: %s\n",target.c_str());return;}throw std::runtime_error("Cannot create USB report");}
   bool ok=::lseek(input.fd,0,SEEK_SET)>=0;uint64_t total=0;char bytes[65536];
   while(ok){auto n=::read(input.fd,bytes,sizeof(bytes));if(n<0){ok=false;break;}if(!n)break;size_t offset=0;
    while(offset<size_t(n)){auto written=::write(output.fd,bytes+offset,size_t(n)-offset);if(written<=0){ok=false;break;}offset+=size_t(written);}total+=size_t(n);
   }
   ok=ok&&total==uint64_t(info.st_size)&&::fsync(output.fd)==0;
   if(::close(output.fd))ok=false;output.fd=-1;
   if(!ok){::unlink(target.c_str());throw std::runtime_error("USB report copy interrupted");}
   last=target;std::fprintf(stderr,"PS4_DESYNC_REPORT usb=%s bytes=%llu transport=posix\n",target.c_str(),static_cast<unsigned long long>(total));
  }catch(std::exception const &e){std::fprintf(stderr,"PS4_DESYNC_REPORT USB export unavailable: %s; internal report=%s\n",e.what(),path.c_str());}
 }catch(std::exception const &e){std::fprintf(stderr,"PS4_DESYNC_REPORT failed: %s; internal report=%s\n",e.what(),path.c_str());}
 catch(...){std::fprintf(stderr,"PS4_DESYNC_REPORT failed; internal report retained\n");}
}
void PS4_Recover_Sync_Reports() noexcept {
 try {
  auto folder=User_File_Write_Name("");DIR *dir=::opendir(folder.c_str());if(!dir)return;
  std::vector<std::pair<time_t,std::string>> names;
  while(auto *entry=::readdir(dir)){if(Report_Name(entry->d_name)&&names.size()<256){struct stat info{};auto path=User_File_Write_Name(entry->d_name);if(!::stat(path.c_str(),&info))names.emplace_back(info.st_mtime,entry->d_name);}}
  ::closedir(dir);std::sort(names.rbegin(),names.rend());
  std::fprintf(stderr,"PS4_DESYNC_RECOVERY found=%zu exporting_latest_limit=3\n",names.size());
  for(size_t i=0;i<std::min(size_t(3),names.size());++i)PS4_Export_Sync_Report(User_File_Write_Name(names[i].second.c_str()));
 }catch(...){std::fprintf(stderr,"PS4_DESYNC_RECOVERY failed; internal reports retained\n");}
}
std::string PS4_Import_Room_Code(){
    std::lock_guard lock(mutex);std::vector<fs::path> paths;
    for(auto const &root:Roots()){paths.push_back(root/"opents-ps4/room-code.txt");paths.push_back(root/"opents-ps4/exports/room-code.txt");}
    paths.push_back(User_File_Write_Name("room-code.txt"));
    for(auto const &path:paths){
        auto status=fs::symlink_status(path);if(!fs::exists(status))continue;
        if(!fs::is_regular_file(status)||fs::file_size(path)>128)throw std::runtime_error("Room-code file must be a small plain text file");
        std::ifstream file(path,std::ios::binary);char bytes[129]{};file.read(bytes,sizeof(bytes));
        if(file.gcount()>128)throw std::runtime_error("Room-code file is too large");
        std::string code(bytes,size_t(file.gcount()));
        auto first=code.find_first_not_of(" \r\n\t"),end=code.find_last_not_of(" \r\n\t");code=first==std::string::npos?"":code.substr(first,end-first+1);
        for(auto &c:code)if(c>='A'&&c<='F')c+='a'-'A';
        if(code.size()!=32||code.find_first_not_of("0123456789abcdef")!=std::string::npos)throw std::runtime_error("Room code must contain 32 hexadecimal characters");
        return code;
    }
    throw std::runtime_error("Put the code in USB:/opents-ps4/room-code.txt, or enter it onscreen");
}
std::string PS4_Backup_Saves(){
    std::lock_guard lock(mutex);auto root=USB();fs::path folder;
    for(int n=0;n<100;n++){folder=root/("saves-"+std::to_string(std::time(nullptr))+"-"+std::to_string(n));if(fs::create_directory(folder))break;folder.clear();}
    if(folder.empty())throw std::runtime_error("Cannot create a new backup folder");
    uint64_t total=0;int count=0;
    try{
        auto saves=fs::path(Saved_Game_Name("")).parent_path();
        for(auto const &entry:fs::directory_iterator(saves)){
            auto ext=entry.path().extension().string();for(auto &c:ext)if(c>='A'&&c<='Z')c+='a'-'A';
            if(ext!=".sav")continue;if(++count>128)throw std::runtime_error("Backup limit: 128 saves per export");
            Copy(entry.path(),folder/entry.path().filename(),total);
        }
        Write(folder/"README.txt","OpenTS-PS4 save backup\nCopy .sav files to /data/opents-ps4/user/Saved Games/ using a file manager while the game is closed. Keep existing saves. Save format compatibility must match the engine build. Profile keys and game data are excluded.\n");
        Write(folder/"COMPLETE.txt",std::to_string(count)+" saves, "+std::to_string(total)+" bytes\n");
    }catch(...){Write(folder/"INCOMPLETE.txt","Backup did not finish. Original saves were kept. Retry to create a fresh folder.\n");throw;}
    last=folder.string();return last;
}
std::vector<std::string> PS4_USB_Updates(){
    std::vector<std::string> files;
    for(auto const &root:Roots())if(fs::is_directory(root))for(auto const &entry:fs::directory_iterator(root)){
        auto name=entry.path().filename().string();if(name.rfind("OpenTS-PS4-",0)!=0||entry.path().extension()!=".pkg"||!fs::is_regular_file(entry.symlink_status()))continue;
        std::ifstream file(entry.path(),std::ios::binary);unsigned char magic[4]{};file.read(reinterpret_cast<char*>(magic),4);
        if(file.gcount()==4&&magic[0]==0x7f&&magic[1]=='C'&&magic[2]=='N'&&magic[3]=='T')files.push_back(name);
        if(files.size()>=32)return files;
    }
    return files;
}
void PS4_Request_Setup(){Write(User_File_Write_Name("setup-request.txt"),"Reopen game-file setup on next launch\n");}
bool PS4_Setup_Requested(){return fs::is_regular_file(User_File_Write_Name("setup-request.txt"));}
