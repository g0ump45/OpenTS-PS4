#include <stddef.h>
#include <stdint.h>
typedef struct {int type,targetId,useIconImageUri;char message[1024];} OrbisNotificationRequest;
enum {NotificationRequest=0};
int sceKernelSendNotificationRequest(int,OrbisNotificationRequest*,size_t,int);
int sceKernelMkdir(const char*,unsigned);
int sceKernelOpen(const char*,int,unsigned);
size_t sceKernelWrite(int,const void*,size_t);
int sceKernelFsync(int);
int64_t sceKernelLseek(int,int64_t,int);
size_t sceKernelRead(int,void*,size_t);
int sceKernelClose(int);
int sceKernelSleep(unsigned);
