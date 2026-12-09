/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
// Test-only API contracts. These fixtures do not emulate TLS or PS4 scanout.
#include <cstddef>
#include <cstdint>
#include <sys/types.h>
struct SslPem {char*ptr;size_t size;};
enum {ORBIS_SYSMODULE_INTERNAL_NET=1,ORBIS_SYSMODULE_INTERNAL_SSL=2,ORBIS_SYSMODULE_INTERNAL_HTTP=3,ORBIS_HTTP_VERSION_1_1=2,ORBIS_METHOD_GET=0,ORBIS_VIDEO_USER_MAIN=-1,ORBIS_VIDEO_OUT_BUS_MAIN=0,ORBIS_VIDEO_OUT_FLIP_VSYNC=1};
int sceSysmoduleLoadModuleInternal(int);int sceNetInit();int sceNetPoolCreate(const char*,int,int);int sceSslInit(size_t);int sceHttpInit(int,int,size_t);int sceHttpTerm(int);
int sceHttpsLoadCert(int,int,void*,void*,void*);int sceHttpsEnableOption(int,uint32_t);
int sceHttpCreateTemplate(int,const char*,int,int);int sceHttpDeleteTemplate(int);int sceHttpCreateConnectionWithURL(int,const char*,bool);int sceHttpDeleteConnection(int);
int sceHttpCreateRequestWithURL(int,int,const char*,uint64_t);int sceHttpDeleteRequest(int);int sceHttpAddRequestHeader(int,const char*,const char*,int);
int sceHttpSetAutoRedirect(int,int);int sceHttpSetConnectTimeOut(int,uint32_t);int sceHttpSetResolveTimeOut(int,uint32_t);int sceHttpSetRecvTimeOut(int,uint32_t);int sceHttpSetSendTimeOut(int,uint32_t);
int sceHttpSendRequest(int,const void*,size_t);int sceHttpReadData(int,void*,uint32_t);int sceHttpGetStatusCode(int,int*);int sceHttpGetAllResponseHeaders(int,char**,size_t*);
struct OrbisVideoOutBufferAttribute {int unused;};
struct OrbisVideoOutFlipStatus {int64_t flipArg;int numFlipPending,currentBuffer;};
int sceVideoOutOpen(int,int,int,const void*);int sceVideoOutClose(int);int sceVideoOutRegisterBuffers(int,int,void*const*,int,const OrbisVideoOutBufferAttribute*);int sceVideoOutUnregisterBuffers(int,int);
void sceVideoOutSetBufferAttribute(void*,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t);
int sceVideoOutSubmitFlip(int,int,uint32_t,int64_t);int sceVideoOutGetFlipStatus(int,OrbisVideoOutFlipStatus*);
size_t sceKernelGetDirectMemorySize();int sceKernelAllocateDirectMemory(off_t,off_t,size_t,size_t,int,off_t*);int sceKernelMapDirectMemory(void**,size_t,int,int,off_t,size_t);int sceKernelReleaseDirectMemory(off_t,size_t);int sceKernelMunmap(void*,size_t);int sceKernelUsleep(unsigned);
