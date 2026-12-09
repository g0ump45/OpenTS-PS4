/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "random.h"
#include <cstddef>
#include <cstdio>
#include <stdexcept>
#include <mutex>
#include <orbis/Sysmodule.h>
#define sceRandomGetRandomNumber ot_untyped_random
#include <orbis/Random.h>
#undef sceRandomGetRandomNumber
extern "C" int32_t sceRandomGetRandomNumber(uint8_t*,size_t);
uint32_t PS4_Random_Word(){
    static std::once_flag loaded;
    std::call_once(loaded,[]{int rc=sceSysmoduleLoadModule(ORBIS_SYSMODULE_RANDOM);
        if(rc<0&&sceSysmoduleIsLoaded(ORBIS_SYSMODULE_RANDOM)<0)throw std::runtime_error("PS4 random service unavailable");
    });
    uint32_t value=0;int rc=sceRandomGetRandomNumber(reinterpret_cast<uint8_t*>(&value),sizeof(value));
    if(rc<0){std::fprintf(stderr,"PS4_NET_RANDOM failed=0x%x\n",unsigned(rc));throw std::runtime_error("PS4 random generation failed");}
    return value;
}
