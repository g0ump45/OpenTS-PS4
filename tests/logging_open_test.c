/* SPDX-License-Identifier: GPL-3.0-or-later */
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
int __real_open(const char *,int,...);
int __wrap_open(const char *path,int flags,...){
 if(getenv("OPENTS_TEST_FORBID_HISTORY")&&(flags&O_ACCMODE)==O_RDONLY)
  assert(!strstr(path,"/menu.log")&&!strstr(path,"/boot.log"));
#ifdef O_SYNC
 assert((flags&O_SYNC)==0 && "per-write USB sync would stall startup");
#endif
 if(flags&O_CREAT){va_list args;va_start(args,flags);int mode=va_arg(args,int);va_end(args);return __real_open(path,flags,mode);}
 return __real_open(path,flags);
}
