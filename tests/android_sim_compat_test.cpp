/* SPDX-License-Identifier: GPL-3.0-or-later */
#undef NDEBUG
#include "../platform/ps4/android_sim_compat.h"
#include <cassert>
#include <cmath>
#include <initializer_list>
#include <cstdio>
int main(){
    int old_differences=0;
    for(double v:{0.0,0.1,1.0,3.141592653589793,100000.125}){
        assert(ps4_android::Sin(v)==double(::sinf(float(v))));
        assert(ps4_android::Cos(v)==double(::cosf(float(v))));
        assert(ps4_android::Atan2(v,2.1)==double(::atan2f(float(v),float(2.1))));
        old_differences+=std::sin(v)!=ps4_android::Sin(v);
    }
    assert(old_differences>0);
    // Binary-reference regression: retaining 47843 instead of wrapping it
    // to -17693 moves this infantry southwest to y=16000, not y=16001.
    double heading=std::atan2(-32.0,-254.0);
    double radians=ps4_android::Walking_Radians(heading);
    assert(int(13685+std::cos(radians)*8)==13677);
    assert(int(16000-std::sin(radians)*8)==16000);
    constexpr double step=(360.0/65534.0)*0.01745329251994329576923690768489f;
    double wrapped=(-17693-16383)*-step;
    assert(int(16000-std::sin(wrapped)*8)==16001);
    double pi=3.141592653589793;
    int old_height=int(80+2*std::sin(pi)),android_height=int(80+2*double(::sinf(float(pi))));
    assert(old_height!=android_height&&int(80+2*ps4_android::Sin(pi))==android_height);
    // Price 90, base 100, bias 0.8 previously granted a unit on PS4 only.
    assert(90>ps4_android::Free_Unit_Threshold(false,13,100,0.8));
    assert(!(90>ps4_android::Free_Unit_Threshold(true,13,100,0.8)));
    assert(ps4_android::Free_Unit_Threshold(true,12,100,0.8)==80);
    // Preserve the established PS4 single-player cost-bias behavior.
    assert(ps4_android::Free_Unit_Threshold(false,13,100,1.2)==120);
    assert(ps4_android::Free_Unit_Threshold(true,13,100,1.2)==100);
    std::printf("PASS Android float math; old/new hover height %d/%d; network free-unit threshold matches reference, single-player retained\n",old_height,android_height);
}
