#pragma once
// The clouds over the giant waves of Surge.h. Air goes over a crest as over a ridge, and the clouds with it: without this a crest, higher than the bottom
// of the clouds, cut the layer like a knife. Only the smooth shape of a wave counts here, wider than the water, so that the layer bends and does not break.
#include "Volume.h"

namespace genesis::world {

/// The waves round an eye for the clouds, block U1 of Clouds.h; all zero: none.
struct SurgeLift {
    float4 east{0,0,0,0};       // east at the eye in the axes of the body; how high the layer goes at most, m, 0: there is no wave
    float4 at{0,1,0,0};         // sine and cosine of the latitude of the eye, radius, not used
    float4 wave[3]{};           // of the nearest three: radians of longitude from the eye to where the crest would be without its bends; where its two bends are at the eye; its share of `east.w`
    static constexpr double kShare=.8, kFront=1500, kBack=3000, kRound=500;       // of the water's height; m: how the lift falls before the crest and behind it, how round it is at the top
    /// Share of the lift so many metres from the crest, below zero before it. The same as in kGlsl.
    static double bell(double s) { return std::exp(-(std::sqrt(s*s+kRound*kRound)-kRound)/(s<0 ? kFront : kBack)); }
    /// Metres the layer has gone up at a place, metres from the eye in the axes of the body; as cloudLift() below, for the eye `e`.
    double over(Vec e, Vec p) const {
        if (east.w<=0) return 0;
        const Vec w=e+p, u=planet::normalize(w), E{east.x,east.y,east.z}, F{-E.z,0,E.x};
        const double lat=std::asin(std::clamp(u.y,-1.,1.)), y=(lat-std::asin(std::clamp(double(at.x),-1.,1.)))*at.z, lon=std::atan2(planet::dot(w,E),planet::dot(w,F)), up=lat*at.z; double best=0;
        for (const auto& k:wave) { const double s=(lon-k.x)*at.z*std::cos(lat)-(6e4*std::sin(k.y+y/1.1e6)+3.4e4*std::sin(k.z+y/4.2e5))*std::cos(lat)-1500*std::sin(up/47000)-420*std::sin(up/13000+2); best=std::max(best,k.w*bell(s)); }
        return best*east.w;
    }
    /// cLift: the words of the block. cloudLift(p): metres the layer has gone up over the place p; the angles are series, for atan of some cards is out by a kilometre.
    static constexpr const char* kGlsl=R"(
float cloudLift(vec3 p){ if(cLift[0].w<=0.) return 0.; vec3 w=cEye.xyz+p; float r=length(w), z=w.y/r, c=sqrt(max(1.-z*z,1e-4)), v=z*cLift[1].y-c*cLift[1].x, dy=(v+v*v*v/6.)*cLift[1].z, q=w.z*cLift[0].x-w.x*cLift[0].z; if(q<=0.) return 0.;
  q=dot(w,cLift[0].xyz)/q; if(abs(q)>.3) return 0.; q-=q*q*q*(1./3.-.2*q*q); float k=cLift[1].z*c, best=0., side=1e9;
  for(int i=0;i<3;i++){ vec4 a=cLift[2+i]; float x=(q-a.x)*k; if(abs(x)>1.2e5) continue; x-=(6e4*sin(a.y+dy/1.1e6)+3.4e4*sin(a.z+dy/4.2e5))*c; if(abs(x)>1.6e4) continue;
    if(side>1e8){ float y=cLift[1].w+dy; side=1500.*sin(y/47000.)+420.*sin(y/13000.+2.); } x-=side; best=max(best,a.w*exp(-(sqrt(x*x+2.5e5)-500.)/(x<0.?1500.:3000.))); }
  return best*cLift[0].w; }
)";
};

} // namespace genesis::world
