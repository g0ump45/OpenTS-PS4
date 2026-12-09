/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "../platform/setup/setup.h"
#include <cstdio>
#include <exception>
#include <string>
int main(int argc,char**argv){
 if(argc!=5||std::string(argv[1])!="download")return 2;
 try{otsetup::download(argv[2],argv[3],std::stoull(argv[4]),[](const std::string&){return true;});}
 catch(const std::exception&e){fprintf(stderr,"%s\n",e.what());return 1;}
 return 0;
}
