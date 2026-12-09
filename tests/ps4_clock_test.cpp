/* SPDX-License-Identifier: GPL-3.0-or-later */
#undef NDEBUG
#include <cassert>
#include <chrono>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <thread>
#include <condition_variable>
#include <mutex>
#include <sys/syscall.h>
#include <unistd.h>
#include <time.h>
static int last_id=-1;
extern "C" uint64_t sceKernelGetProcessTime(){timespec t{};assert(syscall(SYS_clock_gettime,CLOCK_MONOTONIC,&t)==0);return uint64_t(t.tv_sec)*1000000+t.tv_nsec/1000;}
extern "C" int32_t sceKernelClockGettime(int id,timespec *t){last_id=id;int host=id==4?CLOCK_MONOTONIC:id==0||id==10?CLOCK_REALTIME:id==15?CLOCK_PROCESS_CPUTIME_ID:CLOCK_THREAD_CPUTIME_ID;
 return syscall(SYS_clock_gettime,host,t);}
int main(){
 auto start=std::chrono::steady_clock::now();std::this_thread::sleep_for(std::chrono::milliseconds(100));
 auto elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count();
 assert(elapsed>=90&&elapsed<1000);timespec t{};
 assert(clock_gettime(CLOCK_MONOTONIC_RAW,&t)==0&&t.tv_nsec>=0&&t.tv_nsec<1000000000);
 assert(clock_gettime(CLOCK_MONOTONIC_COARSE,&t)==0);
 std::mutex mutex;std::condition_variable cv;std::unique_lock lock(mutex);
 start=std::chrono::steady_clock::now();assert(cv.wait_for(lock,std::chrono::milliseconds(100))==std::cv_status::timeout);
 auto waited=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count();assert(waited>=90&&waited<1000);
 assert(clock_gettime(CLOCK_REALTIME,&t)==0&&last_id==0);
 assert(clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t)==0&&last_id==15);
 assert(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t)==0&&last_id==14);
 assert(clock_gettime(CLOCK_REALTIME_COARSE,&t)==0&&last_id==10);
 assert(clock_gettime(999,&t)==-1&&errno==EINVAL);
 std::printf("PASS SDK clock-ID translation; steady clock advanced %lld ms during 100 ms idle, no cursor input\n",(long long)elapsed);
}
