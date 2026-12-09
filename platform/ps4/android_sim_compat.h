/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <cmath>
namespace ps4_android {
// Android's reference engine calls sinf/cosf/atan2f at these simulation sites.
// The SDK lacks std::sinf names; the float overloads preserve the same precision
// and argument conversion instead of silently selecting double arithmetic.
inline double Sin(double value){return std::sin(static_cast<float>(value));}
inline double Cos(double value){return std::cos(static_cast<float>(value));}
inline double Atan2(double y,double x){return std::atan2(static_cast<float>(y),static_cast<float>(x));}
// Mirror the shipped Android 1.4.4 ARM64 WalkLocomotionClass sequence:
// convert atan2 to a full integer, then convert that integer back to radians.
// Narrowing the floating result directly to short is undefined outside its
// range; PS4 otherwise wraps a southwest heading and moves one lepton away.
inline double Walking_Radians(double direction){
 constexpr double step=(360.0/65534.0)*0.01745329251994329576923690768489f;
 int const heading=static_cast<int>((direction-3.14159265358979323846/2.0)/-step);
 return (heading-16383)*-step;
}
inline int Free_Unit_Threshold(bool network,unsigned protocol,int raw_cost,double cost_bias){
 return network&&protocol==13?raw_cost:static_cast<int>(raw_cost*cost_bias);
}
}
