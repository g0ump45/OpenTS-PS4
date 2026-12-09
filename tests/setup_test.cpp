/* SPDX-License-Identifier: GPL-3.0-or-later */
#define OPENTS_PS4_HOST_TEST
#include "setup.h"
#include <cstdio>
#include <stdexcept>
#include <string>
int main(int argc,char**argv){
 if(argc<3)return 2;
 auto progress=[](const std::string&){return true;};
 try{
  std::string operation=argv[1];
  if(operation=="hash")printf("%s\n",otsetup::sha256(argv[2],progress).c_str());
  else if(operation=="name")printf("%s\n",otsetup::destination_name(argv[2]).c_str());
  else if(operation=="ready")printf("%d\n",otsetup::ready(argv[2]));
  else if(operation=="download"&&argc==5)otsetup::download(argv[2],argv[3],std::stoull(argv[4]),progress);
  else if(operation=="install"&&argc==4)otsetup::install(argv[2],argv[3],progress);
  else if(operation=="install-core"&&argc==4)otsetup::install(argv[2],argv[3],progress,false);
  else if(operation=="raw"&&argc==6)otsetup::test_raw(argv[2],argv[3],std::stoull(argv[4]),std::stoul(argv[5]));
  else if(operation=="import"&&argc==4)otsetup::import_data(argv[2],argv[3],"en",progress);
  else if(operation=="cancel"&&argc==4)otsetup::import_data(argv[2],argv[3],"en",[](const std::string&){return false;});
  else return 2;
 }catch(const std::exception&e){fprintf(stderr,"%s\n",e.what());return 1;}return 0;
}
