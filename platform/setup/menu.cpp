/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "menu.h"
#include "setup.h"
#include "../ps4/pad_input.h"
#include "../launch/path_glyphs.h"
#include <algorithm>
#include <strings.h>
#include <cstdio>
#include <stdexcept>
#include <dirent.h>
#ifdef OPENTS_PS4_VIDEO_TEST
#include "../../tests/setup_native_stubs.h"
#elif !defined(OPENTS_PS4_HOST_TEST)
#include <orbis/VideoOut.h>
#include <orbis/libkernel.h>
#endif
namespace otsetup {
static constexpr int width=1920,height=1080;
static void text(uint32_t*p,int w,int h,int x,int y,const std::string&s,uint32_t color,int scale=3){
 for(char c:s){if(c>='a'&&c<='z')c-=32;int g=0;while(chars[g]&&chars[g]!=c)g++;if(chars[g])for(int row=0;row<7;row++)for(int col=0;col<5;col++)if(glyph[g][row]&(16>>col))for(int dy=0;dy<scale;dy++)for(int dx=0;dx<scale;dx++){int xx=x+col*scale+dx,yy=y+row*scale+dy;if(xx>=0&&xx<w&&yy>=0&&yy<h)p[yy*w+xx]=color;}x+=scale*6;}
}
static void wrap(uint32_t*p,int w,int h,int y,std::string s,uint32_t color,int lines){
 for(int i=0;i<lines&&!s.empty();i++){size_t n=std::min<size_t>(92,s.size());if(n<s.size()){auto space=s.rfind(' ',n);if(space!=std::string::npos&&space>n/2)n=space;}text(p,w,h,110,y+i*33,s.substr(0,n),color);s.erase(0,n);while(!s.empty()&&s[0]==' ')s.erase(0,1);}
}
static int setupLanguage=0;
// PS4 startup glyphs support plain Latin capitals only.
static std::string localized(const std::string& value){
 if(!setupLanguage)return value;
 static const char* const phrases[][4]={
  {"OPENTS PS4 - INSTALL GAME FILES", "OPENTS PS4 - INSTALAR ARCHIVOS", "OPENTS PS4 - SPIEL INSTALLIEREN", "OPENTS PS4 - INSTALLER LE JEU"},
  {"Choose your game language. Download freeware files or import an installation folder or ZIP. Settings and saves are kept.", "Elige idioma. Descarga los archivos o importa una carpeta o ZIP. Para el idioma usa traduccion_ts-client.rar en USB. Se conservan ajustes y partidas.", "Sprache waehlen. Spieldaten laden oder Ordner bzw. ZIP importieren. Einstellungen und Spielstaende bleiben erhalten.", "Choisissez la langue. Telechargez les fichiers ou importez un dossier ou un ZIP. Les parametres et sauvegardes sont conserves."},
  {"DPAD: SELECT    CROSS: CONFIRM    CIRCLE: BACK OR CANCEL", "CRUCETA: ELEGIR    CRUZ: CONFIRMAR    CIRCULO: VOLVER O CANCELAR", "STEUERKREUZ: AUSWAHL    KREUZ: OK    KREIS: ZURUECK ODER ABBRUCH", "CROIX DIRECTIONNELLE: CHOIX    CROIX: VALIDER    ROND: RETOUR OU ANNULER"},
  {"Install game files", "Instalar archivos", "Spieldaten installieren", "Installer le jeu"},
  {"Game language: ", "Idioma: ", "Sprache: ", "Langue: "},
  {"Download freeware game files", "Descargar archivos gratuitos", "Kostenlose Spieldaten laden", "Telecharger les fichiers gratuits"},
  {"Choose folder - storage", "Elegir carpeta - unidad", "Ordner - Speicher", "Dossier - stockage"},
  {"Choose ZIP - storage", "Elegir ZIP/RAR - unidad", "ZIP - Speicher", "ZIP - stockage"},
  {"Choose ZIP", "Elegir ZIP/RAR", "ZIP waehlen", "Choisir un ZIP"},
  {"Choose folder", "Elegir carpeta", "Ordner waehlen", "Choisir un dossier"},
  {"Back", "Volver", "Zurueck", "Retour"},
  {"Install to: ", "Destino: ", "Ziel: ", "Destination: "},
  {"Select USB storage or internal storage", "Elige USB o almacenamiento interno", "USB oder internen Speicher waehlen", "Choisir le stockage USB ou interne"},
  {"Use this installation folder", "Usar esta carpeta", "Diesen Ordner verwenden", "Utiliser ce dossier"},
  {"Parent folder", "Carpeta superior", "Eine Ebene zurueck", "Dossier parent"},
  {"Folder: ", "Carpeta: ", "Ordner: ", "Dossier: "},
  {"Download Espanol game data", "Descargar datos en espanol", "Deutsch", "Francais"},
  {"Download Deutsch game data", "Espanol", "Deutsche Spieldaten laden", "Francais"},
  {"Download Francais game data", "Espanol", "Deutsch", "Telecharger les donnees en francais"},
  {"Use a network connection and keep this screen open.", "Conecta a Internet y manten esta pantalla abierta.", "Internetverbindung und dieses Fenster offen lassen.", "Restez en ligne et gardez cet ecran ouvert."},
  {"Download and install", "Descargar e instalar", "Laden und installieren", "Telecharger et installer"},
  {"About 1.69 GB download. Allow 4 GB free. Spanish community translation.", "Descarga de 1.69 GB. Reserva 4 GB. Traduccion de la comunidad.", "1.69 GB", "1.69 Go"},
  {"About 2.05 GB download. Allow 4.5 GB free.", "2.05 GB", "Download 2.05 GB. 4.5 GB freier Speicher erforderlich.", "2.05 Go"},
  {"About 1.68 GB download. Allow 3.5 GB free.", "1.68 GB", "1.68 GB", "Telechargement de 1.68 Go. Prevoir 3.5 Go libres."},
  {"Game files installed", "Archivos instalados", "Spieldaten installiert", "Jeu installe"},
  {"Start game", "Iniciar juego", "Spiel starten", "Lancer le jeu"},
  {"Close using the PS menu", "Cerrar desde el menu PS", "Im PS-Menue schliessen", "Fermer via le menu PS"},
  {"Setup complete. Cross starts the game. Settings and saves were kept.", "Instalacion completa. Pulsa cruz para iniciar. Se conservaron ajustes y partidas.", "Installation abgeschlossen. Mit Kreuz starten. Einstellungen und Spielstaende erhalten.", "Installation terminee. Croix pour jouer. Parametres et sauvegardes conserves."},
  {"Installing game files", "Instalando archivos", "Installation laeuft", "Installation du jeu"},
  {"Please keep this screen open", "Manten esta pantalla abierta", "Fenster offen lassen", "Gardez cet ecran ouvert"},
  {"Choose an installed copy. Executables and saves are excluded.", "Elige una instalacion o traduccion_ts-client.rar. No se copian ejecutables ni partidas.", "Installation waehlen. Programme und Spielstaende werden ausgelassen.", "Choisissez une installation. Executables et sauvegardes exclus."},
  {"Download cancelled", "Descarga cancelada", "Download abgebrochen", "Telechargement annule"},
  {"Invalid Spanish RAR", "RAR incorrecto. Elige traduccion_ts-client.rar.", "Ungueltige RAR-Datei", "RAR non valide"},
  {"Retrying download...", "Reintentando...", "Neuer Versuch...", "Nouvel essai..."},
  {"Checking download checksum...", "Verificando...", "Pruefe Download...", "Verification..."},
  {"Reading compressed game data...", "Leyendo archivos...", "Lese Spieldaten...", "Lecture des fichiers..."},
  {"Finding game files...", "Buscando archivos...", "Suche Dateien...", "Recherche des fichiers..."},
  {"Finding Spanish download...", "Buscando la traduccion...", "Suche Paket...", "Recherche..."},
  {"Installing ", "Instalando ", "Installiere ", "Installation: "},
  {"Finishing ", "Finalizando ", "Abschluss: ", "Finalisation: "},
  {"Downloading: ", "Descargando: ", "Download: ", "Telechargement: "},
  {"Logs: ", "Registro: ", "Protokoll: ", "Journal: "}
 };
 for(auto& row:phrases){
  std::string key=row[0];
  if(value==key)return row[setupLanguage];
  if(key.back()==' '&&value.rfind(key,0)==0){
   auto rest=value.substr(key.size());
   if(key=="Downloading: ")rest=rest.substr(0,rest.find('%'))+" / 100";
   return row[setupLanguage]+rest;
  }
 }
 return value;
}
void draw_menu(uint32_t*p,int w,int h,const MenuView&v){
 std::fill(p,p+size_t(w)*h,0xff101a12);text(p,w,h,100,72,localized("OPENTS PS4 - INSTALL GAME FILES"),0xffa8e89a,5);
 wrap(p,w,h,150,localized("Choose your game language. Download freeware files or import an installation folder or ZIP. Settings and saves are kept."),0xffd8e8d4,2);
 text(p,w,h,110,245,localized(v.title),0xffffd080,4);wrap(p,w,h,300,localized(v.path),0xffa8c89a,2);
 int first=v.selected>=8?v.selected-7:0;
 for(int i=first;i<int(v.rows.size())&&i<first+8;i++){
  int y=395+(i-first)*52;if(i==v.selected)for(int yy=y-10;yy<y+34&&yy<h;yy++)for(int x=95;x<std::min(w,1810);x++)if(yy>=0)p[yy*w+x]=0xff294a30;
  text(p,w,h,120,y,localized(v.rows[i]).substr(0,90),i==v.selected?0xfff8fff0:0xffa8e89a);
 }
 wrap(p,w,h,845,localized(v.status),0xffffd080,3);
 text(p,w,h,110,985,localized("DPAD: SELECT    CROSS: CONFIRM    CIRCLE: BACK OR CANCEL"),0xffa8e89a);
}
class Display {
public:
 uint32_t*p=nullptr;
#if defined(OPENTS_PS4_HOST_TEST) && !defined(OPENTS_PS4_VIDEO_TEST)
 SDL_Window*window=nullptr;SDL_Surface*surface=nullptr;
 Display(){if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER))throw std::runtime_error(SDL_GetError());window=SDL_CreateWindow("OpenTS PS4 game files",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,width,height,SDL_WINDOW_SHOWN);if(!window)throw std::runtime_error(SDL_GetError());surface=SDL_CreateRGBSurfaceWithFormat(0,width,height,32,SDL_PIXELFORMAT_ARGB8888);if(!surface)throw std::runtime_error(SDL_GetError());p=(uint32_t*)surface->pixels;}
 void update(){SDL_BlitScaled(surface,nullptr,SDL_GetWindowSurface(window),nullptr);SDL_UpdateWindowSurface(window);}
 ~Display(){if(surface)SDL_FreeSurface(surface);if(window)SDL_DestroyWindow(window);SDL_QuitSubSystem(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER);}
#else
 int video=-1,back=0;int64_t serial=0;off_t offset=0;void*memory=nullptr;
 bool allocated=false,mapped=false,registered=false;
 static constexpr size_t stride=0x800000,allocation=2*stride;
 Display(){
  video=sceVideoOutOpen(ORBIS_VIDEO_USER_MAIN,ORBIS_VIDEO_OUT_BUS_MAIN,0,nullptr);if(video<0)throw std::runtime_error("Setup VideoOut open failed");
  int rc=sceKernelAllocateDirectMemory(0,sceKernelGetDirectMemorySize(),allocation,0x200000,3,&offset);if(rc>=0){allocated=true;rc=sceKernelMapDirectMemory(&memory,allocation,0x33,0,offset,0x200000);}
  if(rc>=0){mapped=true;p=(uint32_t*)memory;OrbisVideoOutBufferAttribute attr;sceVideoOutSetBufferAttribute(&attr,0x80000000,1,0,width,height,width);void*buffers[]={memory,(char*)memory+stride};rc=sceVideoOutRegisterBuffers(video,0,buffers,2,&attr);}
  if(rc>=0)registered=true;
  if(rc<0){fprintf(stderr,"PS4_SETUP_VIDEO error=0x%x\n",unsigned(rc));cleanup();throw std::runtime_error("Setup display initialization failed");}
 }
 void update(){
  // Finish CPU writes before the display reads this buffer. Never clear or
  // redraw a buffer while it is being scanned out by VideoOut.
  __asm__ volatile("sfence" ::: "memory");
  int rc=sceVideoOutSubmitFlip(video,back,ORBIS_VIDEO_OUT_FLIP_VSYNC,++serial);
  if(rc<0)throw std::runtime_error("Setup display flip failed: "+std::to_string(rc));
  bool complete=false;
  for(int attempt=0;attempt<2000;attempt++){
   OrbisVideoOutFlipStatus status{};rc=sceVideoOutGetFlipStatus(video,&status);
   if(rc<0)break;
   if(status.flipArg==serial&&status.numFlipPending==0&&status.currentBuffer==back){complete=true;break;}
   sceKernelUsleep(1000);
  }
  if(!complete)throw std::runtime_error("Setup display flip timed out");
  back^=1;p=(uint32_t*)((char*)memory+back*stride);
 }
 void cleanup(){if(video>=0){if(registered)sceVideoOutUnregisterBuffers(video,0);sceVideoOutClose(video);video=-1;}if(mapped){sceKernelMunmap(memory,allocation);mapped=false;}if(allocated){sceKernelReleaseDirectMemory(offset,allocation);allocated=false;}}
 ~Display(){cleanup();}
#endif
};
struct Input {
 bool previous[SDL_CONTROLLER_BUTTON_MAX]{};Uint32 repeat=0;
 int poll(){
  auto p=PS4_Pad_Poll();int result=-1;
  for(int i=0;i<SDL_CONTROLLER_BUTTON_MAX;i++){bool down=p.buttons[i];bool direction=i>=SDL_CONTROLLER_BUTTON_DPAD_UP&&i<=SDL_CONTROLLER_BUTTON_DPAD_RIGHT;if(down&&(!previous[i]||(direction&&Sint32(SDL_GetTicks()-repeat)>=0))){result=i;repeat=SDL_GetTicks()+180;}previous[i]=down;}
#ifdef OPENTS_PS4_HOST_TEST
  SDL_Event e;while(SDL_PollEvent(&e)){if(e.type==SDL_QUIT)return SDL_CONTROLLER_BUTTON_BACK;if(e.type==SDL_KEYDOWN){switch(e.key.keysym.sym){case SDLK_UP:result=SDL_CONTROLLER_BUTTON_DPAD_UP;break;case SDLK_DOWN:result=SDL_CONTROLLER_BUTTON_DPAD_DOWN;break;case SDLK_LEFT:result=SDL_CONTROLLER_BUTTON_DPAD_LEFT;break;case SDLK_RIGHT:result=SDL_CONTROLLER_BUTTON_DPAD_RIGHT;break;case SDLK_RETURN:result=SDL_CONTROLLER_BUTTON_A;break;case SDLK_ESCAPE:result=SDL_CONTROLLER_BUTTON_B;break;default:break;}}}
#endif
  return result;
 }
};
bool run_menu(const std::string& dest,const std::string& log){
 Display display;PS4_Pad_Open();Input input;MenuView v;int language=0;const char*codes[]={"en","es","de","fr","ru"};const char*labels[]={"English","Espanol","Deutsch","Francais","Russian"};
 FILE*f=fopen((dest+"/.opents-game-language").c_str(),"rb");if(f){char code[8]{};fgets(code,sizeof(code),f);fclose(f);for(int i=0;i<5;i++)if(std::string(code).rfind(codes[i],0)==0)language=i;}
 enum Screen{Main,Roots,Browser,Confirm,Complete};Screen screen=Main;bool zip=false;std::string path,root;std::vector<Item> entries;
 std::vector<std::pair<std::string,std::string>> roots;for(auto p:{"/mnt/usb0","/mnt/usb1","/data/opents-ps4"}){DIR*d=opendir(p);if(d){roots.push_back({p,p});closedir(d);}}
#ifdef OPENTS_PS4_HOST_TEST
 if(const char*testroot=SDL_getenv("OPENTS_PS4_SETUP_ROOT")){roots.clear();roots.push_back({"Test USB",testroot});}
#endif
 auto refresh=[&]{entries=browse(path,zip);if(language!=1)entries.erase(std::remove_if(entries.begin(),entries.end(),[](const Item&i){return !i.directory&&i.name.size()>4&&strcasecmp(i.name.c_str()+i.name.size()-4,".rar")==0;}),entries.end());v.selected=0;};
 MenuView shown;bool have_shown=false;
 auto present=[&]{
  setupLanguage=language==4?0:language;
  if(have_shown&&shown.title==v.title&&shown.path==v.path&&shown.status==v.status&&shown.rows==v.rows&&shown.selected==v.selected)return;
  draw_menu(display.p,width,height,v);display.update();shown=v;have_shown=true;
 };
 auto render=[&]{
  v.rows.clear();v.path=screen==Main||screen==Complete?"Install to: "+dest:path;
  if(screen==Main){v.title="Install game files";v.rows={std::string("Game language: ")+labels[language],language==4?"Russian - folder or ZIP only":"Download freeware game files","Choose folder","Choose ZIP","Back"};}
  if(screen==Roots){v.title=zip?"Choose ZIP - storage":"Choose folder - storage";v.path="Select USB storage or internal storage";for(auto&r:roots)v.rows.push_back(r.first);}
  if(screen==Browser){v.title=zip?"Choose ZIP":"Choose folder";if(!zip)v.rows.push_back("Use this installation folder");v.rows.push_back("Parent folder");for(auto&e:entries)v.rows.push_back((e.directory?"Folder: ":language==1?"ZIP/RAR: ":"ZIP: ")+e.name);}
  if(screen==Confirm){v.title=std::string("Download ")+labels[language]+" game data";v.path="Use a network connection and keep this screen open.";v.rows=language==0?std::vector<std::string>{"Game + campaigns + music - 147 MB","Also include campaign movies - 1.24 GB","Back"}:std::vector<std::string>{"Download and install","Back"};v.status=language==0?"All mission maps and music are included. Movies are optional. Allow 1 GB free for game files, or 3 GB with movies. Circle cancels; retry resumes.":language==1?"About 1.69 GB download. Allow 4 GB free. Spanish community translation.":language==2?"About 2.05 GB download. Allow 4.5 GB free.":"About 1.68 GB download. Allow 3.5 GB free.";}
  if(screen==Complete){v.title="Game files installed";v.rows={"Start game","Close using the PS menu"};v.status="Setup complete. Cross starts the game. Settings and saves were kept.";}
  if(!v.rows.empty())v.selected=std::clamp(v.selected,0,int(v.rows.size()-1));present();
#if defined(OPENTS_PS4_HOST_TEST) && !defined(OPENTS_PS4_VIDEO_TEST)
  static bool snapshot=false;if(!snapshot&&screen==Main)if(const char*path=SDL_getenv("OPENTS_PS4_SETUP_SNAPSHOT")){SDL_SaveBMP(display.surface,path);snapshot=true;}
#endif
 };
 auto job=[&](const std::string& source,bool downloading,bool include_movies=true){
  Uint32 last=0;auto progress=[&](const std::string& s){int button=input.poll();if(button==SDL_CONTROLLER_BUTTON_B||button==SDL_CONTROLLER_BUTTON_BACK)return false;if(SDL_GetTicks()-last>150){last=SDL_GetTicks();v.title="Installing game files";v.path="Install to: "+dest;v.rows={"Please keep this screen open"};v.selected=0;v.status=s;present();}return true;};
  try{fprintf(stderr,"PS4_SETUP_BEGIN operation=%s language=%s movies=%d source=%s destination=%s\n",downloading?"download":"import",codes[language],include_movies,source.c_str(),dest.c_str());if(downloading)install(dest,codes[language],progress,include_movies);else import_data(source,dest,codes[language],progress);screen=Complete;v.selected=0;fprintf(stderr,"PS4_SETUP_COMPLETE\n");}
  catch(const std::exception&e){screen=Main;v.selected=0;v.status=e.what();fprintf(stderr,"PS4_SETUP_ERROR %s\n",e.what());}
 };
 v.status="Logs: "+log;
 for(;;){render();int button=input.poll();if(button==SDL_CONTROLLER_BUTTON_BACK){PS4_Pad_Close();return false;}
  if(button==SDL_CONTROLLER_BUTTON_DPAD_UP&&!v.rows.empty())v.selected=(v.selected+int(v.rows.size())-1)%v.rows.size();
  if(button==SDL_CONTROLLER_BUTTON_DPAD_DOWN&&!v.rows.empty())v.selected=(v.selected+1)%v.rows.size();
  if(screen==Main&&v.selected==0&&(button==SDL_CONTROLLER_BUTTON_DPAD_LEFT||button==SDL_CONTROLLER_BUTTON_DPAD_RIGHT)){language=(language+(button==SDL_CONTROLLER_BUTTON_DPAD_LEFT?4:1))%5;}
  if(button==SDL_CONTROLLER_BUTTON_B){if(screen==Browser&&path!=root){path=path.substr(0,path.rfind('/'));try{refresh();}catch(const std::exception&e){v.status=e.what();screen=Roots;}}else if(screen==Browser)screen=Roots;else if(screen==Main){PS4_Pad_Close();return false;}else screen=Main;v.selected=0;}
  if(button==SDL_CONTROLLER_BUTTON_A)try{
   int selected=v.selected;
   if(screen==Complete){if(selected==0){PS4_Pad_Close();return true;}}
   else if(screen==Main){if(selected==0)language=(language+1)%5;else if(selected==1&&language==4){v.status="Russian requires your own game folder or ZIP.";}else if(selected==1){screen=Confirm;v.selected=0;}else if(selected==2||selected==3){zip=selected==3;screen=Roots;v.selected=0;v.status="Choose an installed copy. Executables and saves are excluded.";}else{PS4_Pad_Close();return false;}}
   else if(screen==Confirm){if(selected==0)job("",true,language!=0);else if(language==0&&selected==1)job("",true,true);else{screen=Main;v.selected=0;v.status="Download cancelled";}}
   else if(screen==Roots){if(selected<int(roots.size())){root=path=roots[selected].second;refresh();screen=Browser;}}
   else if(screen==Browser){int parent=zip?0:1;if(!zip&&selected==0)job(path,false);else if(selected==parent){if(path==root){screen=Roots;v.selected=0;}else{path=path.substr(0,path.rfind('/'));refresh();}}else{auto e=entries.at(selected-parent-1);auto choice=path+"/"+e.name;if(e.directory){path=choice;refresh();}else job(choice,false);}}
  }catch(const std::exception&e){v.status=e.what();fprintf(stderr,"PS4_SETUP_BROWSER_ERROR %s\n",e.what());}
  SDL_Delay(16);
 }
}
}
