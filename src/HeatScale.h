#pragma once
// One scale of colours for the look in infrared, for the galaxy and for what stands at a star: by kelvin, in C++ and in GLSL. Cold is dark violet, a room is
// magenta, works at 600 K orange, a red star pale yellow, the Sun white. By the logarithm of the warmth, for it goes from the 40 K of dust to a star.
#include "DetMath.h"
#include <algorithm>
#include <array>
namespace aiverse::genesis::heatscale {
inline constexpr double kColdK=40, kHotK=6000;
/// Colours, linear, at even steps of the logarithm from kColdK to kHotK.
inline constexpr std::array<std::array<float,3>,7> kStops{{{.004f,.002f,.012f},{.035f,.010f,.130f},{.190f,.012f,.270f},{.560f,.040f,.200f},{.950f,.200f,.030f},{1.f,.620f,.110f},{1.f,.970f,.840f}}};
/// Where a warmth lies on the scale, 0 to 1.
inline double at(double kelvin) { return std::clamp(dmath::log(std::max(kelvin,1e-3)/kColdK)/dmath::log(kHotK/kColdK),0.,1.); }
inline std::array<float,3> colour(double kelvin) {
    const double x=at(kelvin)*double(kStops.size()-1); const auto i=std::min(std::size_t(x),kStops.size()-2); const float f=float(x-double(i)); std::array<float,3> o{}; for (std::size_t k=0;k<3;++k) o[k]=kStops[i][k]+(kStops[i+1][k]-kStops[i][k])*f; return o;
}
/// The same for a shader: vec3 heatColour(float kelvin).
inline constexpr const char* kGlsl=R"(
vec3 heatColour(float kelvin){ const vec3 s[7]=vec3[7](vec3(.004,.002,.012),vec3(.035,.010,.130),vec3(.190,.012,.270),vec3(.560,.040,.200),vec3(.950,.200,.030),vec3(1.,.620,.110),vec3(1.,.970,.840));
  float x=clamp(log(max(kelvin,1e-3)/40.)/5.0106353,0.,1.)*6.; int i=min(int(x),5); return mix(s[i],s[i+1],x-float(i)); }
)";
}
