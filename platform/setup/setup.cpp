/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "setup.h"
#include <archive.h>
#include <archive_entry.h>
#include <lzma.h>
#include <zlib.h>
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <sys/stat.h>
#include <unistd.h>
namespace otsetup {
static constexpr uint64_t limit=8ULL*1024*1024*1024;
struct Entry {const char *path,*name;uint64_t offset,bytes;uint32_t crc;};
struct Package {const char *language,*name,*url;uint64_t bytes;const char *hash;uint64_t offset,packed;unsigned properties,dictionary;const Entry *entries;size_t count;};
#include "manifest.inc"
using File=std::unique_ptr<FILE,decltype(&fclose)>;
static File open(const std::string& p,const char *mode){File f(fopen(p.c_str(),mode),fclose);if(!f)throw std::runtime_error("Cannot open "+p);return f;}
static void checkpoint(Progress& p,const std::string& message){if(!p(message))throw std::runtime_error("Cancelled; existing settings and saves kept");}
static bool exists(const std::string& p){FILE*f=fopen(p.c_str(),"rb");if(!f)return false;fclose(f);return true;}
static uint64_t size(const std::string& p){auto f=open(p,"rb");if(fseek(f.get(),0,SEEK_END))throw std::runtime_error("Cannot read file size");auto n=ftell(f.get());if(n<0)throw std::runtime_error("Cannot read file size");return n;}
static void mkdir_checked(const std::string& p){if(mkdir(p.c_str(),0777)&&errno!=EEXIST)throw std::runtime_error("Cannot create storage: "+p);DIR*d=opendir(p.c_str());if(!d)throw std::runtime_error("Storage is not a folder: "+p);closedir(d);}
static std::string upper(std::string s){for(char&c:s)if(c>='a'&&c<='z')c-=32;return s;}
static std::string normal(std::string path){
 std::replace(path.begin(),path.end(),'\\','/');
 if(path.empty()||path[0]=='/'||path.find(':')!=std::string::npos||path.find('\0')!=std::string::npos)throw std::runtime_error("Unsafe data path");
 size_t start=0;while(start<path.size()){auto end=path.find('/',start);auto part=path.substr(start,end-start);if(part=="."||part=="..")throw std::runtime_error("Unsafe data path");if(end==std::string::npos)break;start=end+1;}return path;
}
std::string destination_name(std::string path){
 path=normal(path);auto slash=path.rfind('/');auto name=upper(path.substr(slash==std::string::npos?0:slash+1));
 if(name.empty()||!((name[0]>='A'&&name[0]<='Z')||(name[0]>='0'&&name[0]<='9')))return {};
 for(char c:name)if(!((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='.'||c==' '||c=='-'))return {};
 if(name=="SUN.INI"||name=="KEYBOARD.INI"||name=="DDRAW.INI"||name.rfind("SPAWN",0)==0||name.rfind("QUEST_",0)==0)return {};
 if(name=="LANGUAGE.DLL")return name;
 static const std::set<std::string> extensions={"MIX","VQA","AUD","INI","PKT","MPR","MAP","PAL","PCX","SHP","VXL","HVA","TEM","SNO"};
 auto dot=name.rfind('.');return dot!=std::string::npos&&extensions.count(name.substr(dot+1))?name:std::string();
}
std::vector<Item> browse(const std::string& directory,bool zip){
 DIR*d=opendir(directory.c_str());if(!d)throw std::runtime_error("Cannot open folder");std::vector<Item> result;
 while(auto*e=readdir(d)){
  std::string n=e->d_name;if(n.empty()||n[0]=='.')continue;
  if(e->d_type==DT_LNK)continue;
  bool isdir=e->d_type==DT_DIR;
  if(e->d_type==DT_UNKNOWN){DIR*t=opendir((directory+"/"+n).c_str());if(t){isdir=true;closedir(t);}else continue;}
  if(isdir||(zip&&upper(n).size()>4&&(upper(n).substr(n.size()-4)==".ZIP"||upper(n).substr(n.size()-4)==".RAR")))result.push_back({n,isdir});
  if(result.size()>=10000){closedir(d);throw std::runtime_error("Too many folder entries");}
 }closedir(d);std::sort(result.begin(),result.end(),[](auto&a,auto&b){return a.directory!=b.directory?a.directory>b.directory:a.name<b.name;});return result;
}
bool ready(const std::string& directory){
 if(exists(directory+"/.opents-setup-pending"))return false;
 bool tib=false;DIR*d=opendir(directory.c_str());if(!d)return false;
 // The freeware installers keep LOCAL.MIX inside TIBSUN.MIX. Requiring a
 // loose LOCAL.MIX would reject the same downloads Android accepts.
 while(auto*e=readdir(d)){if(upper(e->d_name)=="TIBSUN.MIX")try{tib=size(directory+"/"+e->d_name)>0;}catch(...){} }
 closedir(d);return tib;
}
static std::map<std::string,std::string> plan(const std::vector<std::string>& paths){
 std::set<std::string> roots;size_t depth=~size_t(0);
 for(auto path:paths){path=normal(path);auto slash=path.rfind('/');auto leaf=path.substr(slash==std::string::npos?0:slash+1);if(upper(leaf)!="TIBSUN.MIX")continue;
  auto root=path.substr(0,slash==std::string::npos?0:slash+1);if(root.size()>=4&&upper(root.substr(root.size()-4))=="MIX/")root.resize(root.size()-4);
  auto n=std::count(root.begin(),root.end(),'/');if(size_t(n)<depth){depth=n;roots.clear();}if(size_t(n)==depth)roots.insert(root);
 }
 if(roots.empty())throw std::runtime_error("No TIBSUN.MIX found; choose an installed game folder or ZIP");
 if(roots.size()!=1)throw std::runtime_error("Multiple installations found; choose one game folder");
 auto root=*roots.begin();std::map<std::string,std::string> result;std::map<std::string,int> priorities;std::vector<std::pair<std::string,int>> candidates;
 for(auto path:paths){path=normal(path);if(path.rfind(root,0)!=0)continue;auto name=destination_name(path);if(name.empty())continue;
  auto relative=path.substr(root.size());auto slash=relative.find('/');int priority=slash==std::string::npos?0:2;
  if(slash!=std::string::npos&&relative.find('/',slash+1)==std::string::npos){auto dir=upper(relative.substr(0,slash));if(dir=="INI"||dir=="MIX"||dir=="MOVIES")priority=1;}
  candidates.push_back({path,priority});auto it=priorities.find(name);if(it==priorities.end()||priority<it->second){priorities[name]=priority;result[name]=path;}
 }
 for(auto&candidate:candidates){auto name=destination_name(candidate.first);if(priorities[name]==candidate.second&&result[name]!=candidate.first)throw std::runtime_error("Conflicting copies of "+name);}return result;
}
static void walk(const std::string& root,const std::string& relative,std::vector<std::string>& paths,unsigned depth,Progress& p){
 if(depth>12)throw std::runtime_error("Folder nesting exceeds 12 levels");checkpoint(p,"Finding game files...");
 DIR*d=opendir((root+"/"+relative).c_str());if(!d)throw std::runtime_error("Cannot read installation folder");
 try{while(auto*e=readdir(d)){std::string n=e->d_name;if(n.empty()||n[0]=='.')continue;auto path=relative.empty()?n:relative+"/"+n;
  if(e->d_type==DT_LNK)throw std::runtime_error("Links are not allowed in imports");
  if(e->d_type==DT_DIR)walk(root,path,paths,depth+1,p);else if(e->d_type==DT_REG){normal(path);paths.push_back(path);if(paths.size()>10000)throw std::runtime_error("Too many files in import");}
  else throw std::runtime_error("Unsupported filesystem entry; use a ZIP instead");
 }}catch(...){closedir(d);throw;}closedir(d);
}
struct Archive {
 archive*a=archive_read_new();File input;char buffer[65536];
 explicit Archive(const std::string& path):input(open(path,"rb")){
  archive_read_support_format_zip(a);archive_read_support_format_rar(a);archive_read_support_format_rar5(a);
  // ZIP's central directory contains Unix link/type metadata. A seekable
  // reader is required to validate it before treating entries as files.
  archive_read_set_seek_callback(a,[](archive*,void*opaque,la_int64_t offset,int whence)->la_int64_t{auto&s=*static_cast<Archive*>(opaque);if(fseek(s.input.get(),offset,whence))return ARCHIVE_FATAL;auto position=ftell(s.input.get());return position<0?ARCHIVE_FATAL:position;});
  if(archive_read_open(a,this,nullptr,[](archive*,void*opaque,const void**out)->la_ssize_t{auto&s=*static_cast<Archive*>(opaque);*out=s.buffer;auto n=fread(s.buffer,1,sizeof(s.buffer),s.input.get());return ferror(s.input.get())?-1:la_ssize_t(n);},nullptr)!=ARCHIVE_OK){archive_read_free(a);a=nullptr;throw std::runtime_error("Cannot read archive");}
 }
 ~Archive(){if(a)archive_read_free(a);}
 bool next(archive_entry**e){int n=archive_read_next_header(a,e);if(n==ARCHIVE_EOF)return false;if(n!=ARCHIVE_OK)throw std::runtime_error("Archive is corrupt or unsupported");return true;}
};
template<class Read>static void copy(Read read,const std::string& target,uint64_t expected,uint32_t crc,bool checkcrc,Progress& p,uint64_t&total){
 auto temp=target+".part";auto out=open(temp,"wb");uint64_t count=0;uint32_t sum=crc32(0,nullptr,0);char buffer[65536];
 try{for(;;){checkpoint(p,"Installing "+target.substr(target.rfind('/')+1)+"...");auto n=read(buffer,sizeof(buffer));if(n<0)throw std::runtime_error("Archive read failed");if(!n)break;
  count+=n;total+=n;if(count>expected||total>limit)throw std::runtime_error("Import exceeds allowed size");sum=crc32(sum,(Bytef*)buffer,n);if(fwrite(buffer,1,n,out.get())!=size_t(n))throw std::runtime_error("Storage full or write failed");
 }if(count!=expected||!count||(checkcrc&&sum!=crc))throw std::runtime_error("File failed size or CRC check");
 if(fflush(out.get())||fsync(fileno(out.get())))throw std::runtime_error("Cannot sync imported file");out.reset();if(rename(temp.c_str(),target.c_str()))throw std::runtime_error("Cannot install file");
 }catch(...){out.reset();unlink(temp.c_str());throw;}
}
static void record(const std::string& path,const std::string& value){auto temp=path+".part";auto f=open(temp,"wb");if(fwrite(value.data(),1,value.size(),f.get())!=value.size()||fflush(f.get())||fsync(fileno(f.get())))throw std::runtime_error("Cannot save setup state");f.reset();if(rename(temp.c_str(),path.c_str()))throw std::runtime_error("Cannot save setup state");}
static void commit(const std::string& stage,const std::string& dest,const std::string& language,Progress& p,bool managed,bool preserve_english_movies=false){
 if(!ready(stage))throw std::runtime_error("Installation is incomplete: TIBSUN.MIX is required");
 record(dest+"/.opents-setup-pending","Setup incomplete. Retry installation.\n");
 DIR*d=opendir(stage.c_str());if(!d)throw std::runtime_error("Cannot read setup storage");std::set<std::string> names;
 while(auto*e=readdir(d)){std::string n=e->d_name;if(n[0]!='.'&&destination_name(n)==n)names.insert(n);}closedir(d);
 for(auto&n:names){checkpoint(p,"Finishing "+n+"...");if(rename((stage+"/"+n).c_str(),(dest+"/"+n).c_str()))throw std::runtime_error("Cannot finish install; retry setup");}
 bool keep_movies=false;if(preserve_english_movies){auto f=File(fopen((dest+"/.opents-game-language").c_str(),"rb"),fclose);if(f){char code[8]{};fgets(code,sizeof(code),f.get());keep_movies=std::string(code)=="en\n";}}
 if(managed){auto f=File(fopen((dest+"/.opents-language-managed").c_str(),"rb"),fclose);if(f){char line[512];while(fgets(line,sizeof(line),f.get())){std::string n=line;n.erase(n.find_last_not_of("\r\n")+1);if(!n.empty()&&destination_name(n)==n&&!names.count(n)){
   if(keep_movies&&(n=="MOVIES01.MIX"||n=="MOVIES02.MIX"||n=="MOVIES03.MIX")&&exists(dest+"/"+n))names.insert(n);
   else if(unlink((dest+"/"+n).c_str())&&errno!=ENOENT)throw std::runtime_error("Cannot replace previous language file: "+n);
  }}}
  std::string list;for(auto&n:names)list+=n+"\n";record(dest+"/.opents-language-managed",list);
 }
 record(dest+"/.opents-game-language",language+"\n");if(unlink((dest+"/.opents-setup-pending").c_str()))throw std::runtime_error("Cannot complete setup; retry");
}
static void install_impl(const std::string&,const std::string&,Progress,bool,const std::string&);
void import_data(const std::string& source,const std::string& dest,const std::string& lang,Progress p){
 if(source.size()>4&&upper(source.substr(source.size()-4))==".RAR"){
  struct stat info{};
  if(!stat(source.c_str(),&info)&&S_ISREG(info.st_mode)){
   if(lang!="es")throw std::runtime_error("Select Spanish for RAR");
   for(auto& pack:packages)if(std::string(pack.language)=="es"){
    if(size(source)!=pack.bytes||sha256(source,p)!=pack.hash)throw std::runtime_error("Invalid Spanish RAR");
    install_impl(dest,lang,p,true,source);return;
   }
  }
 }
 mkdir_checked(dest);auto pattern=dest+"/.opents-import-XXXXXX";std::vector<char>tmp(pattern.begin(),pattern.end());tmp.push_back(0);if(!mkdtemp(tmp.data()))throw std::runtime_error("Cannot create import storage");std::string stage=tmp.data();
 try{
  DIR*d=opendir(source.c_str());bool folder=d;if(d)closedir(d);std::vector<std::string> paths;
  if(folder)walk(source,"",paths,0,p);else{Archive zip(source);archive_entry*e;while(zip.next(&e)){auto n=normal(archive_entry_pathname(e));if(archive_entry_symlink(e)||archive_entry_hardlink(e))throw std::runtime_error("Archive links are not allowed");if(archive_entry_filetype(e)==AE_IFREG)paths.push_back(n);else if(archive_entry_filetype(e)!=AE_IFDIR)throw std::runtime_error("Unsupported archive entry");if(paths.size()>10000)throw std::runtime_error("Too many archive entries");}}
  if(std::set<std::string>(paths.begin(),paths.end()).size()!=paths.size())throw std::runtime_error("Duplicate archive entries");
  auto mapping=plan(paths);uint64_t total=0;
  if(folder){for(auto&[name,path]:mapping){auto input=open(source+"/"+path,"rb");auto bytes=size(source+"/"+path);copy([&](char*b,size_t n)->int64_t{auto k=fread(b,1,n,input.get());return ferror(input.get())?-1:int64_t(k);},stage+"/"+name,bytes,0,false,p,total);}}
  else{Archive zip(source);archive_entry*e;std::map<std::string,std::string> wanted;for(auto&[name,path]:mapping)wanted[path]=name;
   while(zip.next(&e)){auto n=normal(archive_entry_pathname(e));auto it=wanted.find(n);if(it==wanted.end())continue;auto bytes=archive_entry_size(e);if(bytes<=0||uint64_t(bytes)>limit)throw std::runtime_error("Invalid archive size");copy([&](char*b,size_t n){return archive_read_data(zip.a,b,n);},stage+"/"+it->second,bytes,0,false,p,total);}
  }
  commit(stage,dest,lang,p,false);
 }catch(...){DIR*d=opendir(stage.c_str());if(d){while(auto*e=readdir(d)){std::string n=e->d_name;if(n!="."&&n!="..")unlink((stage+"/"+n).c_str());}closedir(d);}rmdir(stage.c_str());throw;}
 rmdir(stage.c_str());
}
class RawLzma {
 File input;lzma_stream stream=LZMA_STREAM_INIT;uint64_t remaining;unsigned char buffer[65536];
public:
 RawLzma(const std::string& path,const Package& pack):input(open(path,"rb")),remaining(pack.packed){
  lzma_options_lzma options{};unsigned prop=pack.properties;options.lc=prop%9;prop/=9;options.lp=prop%5;options.pb=prop/5;options.dict_size=pack.dictionary;
  lzma_filter filters[]={{LZMA_FILTER_LZMA1,&options},{LZMA_VLI_UNKNOWN,nullptr}};
  if(lzma_raw_decoder(&stream,filters)!=LZMA_OK)throw std::runtime_error("Cannot initialize installer decoder");if(fseek(input.get(),pack.offset,SEEK_SET)){lzma_end(&stream);throw std::runtime_error("Cannot seek installer");}
 }
 ~RawLzma(){lzma_end(&stream);}
 int64_t read(char*out,size_t n){stream.next_out=(uint8_t*)out;stream.avail_out=n;
  while(stream.avail_out){if(!stream.avail_in&&remaining){size_t count=fread(buffer,1,std::min<uint64_t>(remaining,sizeof(buffer)),input.get());if(!count)throw std::runtime_error("Truncated installer");remaining-=count;stream.next_in=buffer;stream.avail_in=count;}
   auto before=stream.avail_out;auto inputbefore=stream.avail_in;auto result=lzma_code(&stream,LZMA_RUN);if(result==LZMA_STREAM_END)break;if(result!=LZMA_OK)throw std::runtime_error("Installer decompression failed");if(before==stream.avail_out&&inputbefore==stream.avail_in)throw std::runtime_error("Truncated installer stream");
  }return n-stream.avail_out;
 }
};
static void extract_raw(const std::string& path,const Package& pack,const std::string& stage,Progress& p){
 RawLzma input(path,pack);uint64_t position=0,total=0;char buffer[65536];
 for(size_t i=0;i<pack.count;i++){auto&e=pack.entries[i];if(e.offset<position)throw std::runtime_error("Invalid installer manifest");while(position<e.offset){checkpoint(p,"Reading compressed game data...");auto n=input.read(buffer,std::min<uint64_t>(sizeof(buffer),e.offset-position));if(n<=0)throw std::runtime_error("Truncated installer");position+=n;}
  uint64_t remaining=e.bytes;copy([&](char*b,size_t n)->int64_t{if(!remaining)return 0;auto k=input.read(b,std::min<uint64_t>(n,remaining));remaining-=k;return k;},stage+"/"+e.name,e.bytes,e.crc,true,p,total);position+=e.bytes;
 }
}
#ifdef OPENTS_PS4_HOST_TEST
void test_raw(const std::string& source,const std::string& destination,uint64_t bytes,uint32_t crc){
 Entry e={"TIBSUN.MIX","TIBSUN.MIX",7,bytes,crc};Package p={"en","fixture","",0,"",0,size(source),93,1048576,&e,1};auto progress=[](const std::string&){return true;};Progress callback=progress;extract_raw(source,p,destination,callback);
}
#endif
static void extract_archive(const std::string& path,const Package& pack,const std::string& stage,Progress& p){
 std::map<std::string,const Entry*>wanted;for(size_t i=0;i<pack.count;i++)wanted[upper(pack.entries[i].path)]=&pack.entries[i];std::set<std::string>seen;uint64_t total=0;
 Archive zip(path);archive_entry*e;while(zip.next(&e)){auto name=upper(normal(archive_entry_pathname(e)));auto it=wanted.find(name);if(it==wanted.end())continue;auto&w=*it->second;
  if(!seen.insert(name).second||archive_entry_size(e)!=int64_t(w.bytes)||archive_entry_symlink(e)||archive_entry_hardlink(e)||archive_entry_filetype(e)!=AE_IFREG)throw std::runtime_error("Language archive entry changed");
  if(std::string(pack.language)=="de"&&std::string(w.name)=="GMENU.MIX")continue;
  copy([&](char*b,size_t n){return archive_read_data(zip.a,b,n);},stage+"/"+w.name,w.bytes,w.crc,w.crc!=0,p,total);
 }if(seen.size()!=wanted.size())throw std::runtime_error("Language archive is incomplete");
}
static std::string spanish(Progress& p,const std::string& page){
 std::string url=page;
 for(int hop=0;hop<3;hop++){auto html=download_page(url,p);auto pos=html.find("id=\"downloadButton\"");if(pos==std::string::npos)pos=html.find("id='downloadButton'");if(pos==std::string::npos)throw std::runtime_error("Spanish download page changed; import its folder instead");auto start=html.rfind('<',pos),end=html.find('>',pos);auto tag=html.substr(start,end-start);auto href=tag.find("href=");if(href==std::string::npos)throw std::runtime_error("Spanish download link unavailable");char quote=tag[href+5];auto finish=tag.find(quote,href+6);url=tag.substr(href+6,finish-href-6);
  if(url.rfind("https://download",0)==0){auto slash=url.find('/',8);auto host=url.substr(8,slash-8);auto suffix=host.find(".mediafire.com");if(suffix!=std::string::npos&&suffix+14==host.size()&&suffix>8&&host.substr(8,suffix-8).find_first_not_of("0123456789")==std::string::npos)return url;}
  if(url.rfind("https://www.mediafire.com/",0)!=0)throw std::runtime_error("Unexpected Spanish download host");
 }throw std::runtime_error("Spanish download unavailable; retry later");
}
void install(const std::string& dest,const std::string& lang,Progress p,bool include_movies){
 install_impl(dest,lang,p,include_movies,"");
}
static void install_impl(const std::string& dest,const std::string& lang,Progress p,bool include_movies,const std::string& local){

 if(lang!="en"&&lang!="es"&&lang!="de"&&lang!="fr")throw std::runtime_error("Unsupported language");mkdir_checked(dest);
 auto work=dest+"/.opents-downloads-"+lang,stage=work+"/stage";mkdir_checked(work);mkdir_checked(stage);
 for(auto&pack:packages){bool use=lang==pack.language||((lang=="es"||lang=="de")&&std::string(pack.language)=="en"&& &pack<packages+3);if(lang=="en"&&!include_movies&& &pack>=packages+3)use=false;if(!use)continue;
  auto marker=work+"/"+pack.hash+".complete";bool done=exists(marker)&&std::string(pack.language)!="de";if(done){for(size_t i=0;i<pack.count;i++)if(!exists(stage+"/"+pack.entries[i].name)||size(stage+"/"+pack.entries[i].name)!=pack.entries[i].bytes){done=false;break;}}if(done)continue;
  auto path=work+"/"+pack.name+".part";bool es=std::string(pack.language)=="es";
  if(es&&!local.empty())path=local;
  else for(int attempt=0;attempt<3;attempt++){
   try{
    if(!exists(path)||size(path)!=pack.bytes)download(es?spanish(p,pack.url):std::string(pack.url),path,pack.bytes,p);
    break;
   }catch(const std::runtime_error& error){
    std::string m=error.what();
    if(m.find("Cancelled")!=std::string::npos)throw;
    bool transient=false;
    for(auto prefix:{"Download interrupted","Incomplete download","Connection timed out","Network communication failed","Download server address lookup failed","Download server returned HTTP 5","Download server returned HTTP 408","Download server returned HTTP 429"})
     if(m.find(prefix)!=std::string::npos)transient=true;
    if(!transient||attempt==2){
     if(es)throw std::runtime_error("Usa Elegir ZIP/RAR con traduccion_ts-client.rar en USB. "+m);
     throw;
    }
    for(int i=0;i<10*(attempt+1);i++){checkpoint(p,"Retrying download...");usleep(100000);}
   }
  }
  if(size(path)!=pack.bytes||sha256(path,p)!=pack.hash){if(path!=local)unlink(path.c_str());throw std::runtime_error("Download checksum failed; retry downloads");}
  if(pack.packed)extract_raw(path,pack,stage,p);else extract_archive(path,pack,stage,p);
  record(marker,"Verified and extracted\n");if(path!=local)unlink(path.c_str());
 }
 commit(stage,dest,lang,p,true,lang=="en"&&!include_movies);
 for(auto&pack:packages)unlink((work+"/"+pack.hash+".complete").c_str());rmdir(stage.c_str());rmdir(work.c_str());
}
}
