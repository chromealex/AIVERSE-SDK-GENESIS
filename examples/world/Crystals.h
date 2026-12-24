#pragma once
// Diamond dust: small crystals of ice that hang in clear frosty air, and what they make of the star's light. Any body with air may have it, `crystals` in its `air`:
//   [depth, height, plates]   share of the star's light they scatter on the way straight down, metres in which they thin out e times, share of them that are flat
//                             plates falling level, 0..1
// Drawn: the ring at 22 degrees, red inside, and the faint one at 46; with plates the two false suns beside the star, the pillar through it and its mirror
// image under the horizon. Edges are softened by the disc of the star and by 0.4 degrees, what crystals of 80 micrometres spread light by. Not drawn: single sparkles, and the crystals are perfect, so the rings are as clear as on the best days.
//
// Under several suns (Suns.h) only the first has them.
// kCrystalsGlsl is one text for the shaders and for the test (iceRing and the rest below), angles in degrees, light against that of a grain which
// scatters evenly to all sides. The curve is laid over rays traced through 18 million prisms of ice twice as long as their radius; the test traces its own.
#include <algorithm>
#include <cmath>
#include <string>

namespace genesis::world {

struct Crystals {
    double depth=0, height=400, plates=0;
    bool any() const { return depth>0; }
};

#define GENESIS_ICE_TEXT(...) namespace ice_text { __VA_ARGS__ } inline constexpr const char* kCrystalsGlsl=#__VA_ARGS__;
namespace ice_text {
    using std::exp; using std::sqrt;
    inline float max(float a, float b) { return a>b ? a : b; }
    inline float clamp(float x, float a, float b) { return std::min(std::max(x,a),b); }
    inline float smoothstep(float a, float b, float x) { x=clamp((x-a)/(b-a),0.f,1.f); return x*x*(3.f-2.f*x); }
}
// iceRing: crystals turned every way. a: angle from the star, e, f: where the rings begin in this colour, s: radius of the star's disc.
// iceDog: crystals that lie level. x: how far past the edge of the false sun along the horizon, y: off the height of the star, both in degrees.
// iceGlass: what a flat face gives back, c: cosine to it. iceTilt: how many plates lean by t degrees.
GENESIS_ICE_TEXT(
inline float iceRing(float a,float e,float f,float s){
    return 0.18+0.42*(1.0-smoothstep(85.0,125.0,a))+0.6*exp(-a/7.0)+2.2*exp((a-180.0)/12.0)
        +15.7*smoothstep(-s,s,a-e)*exp(-max(a-e,0.0)/3.4)+1.8*smoothstep(-s,s,a-f)*exp(-max(a-f,0.0)/5.0);
}
inline float iceDog(float x,float y,float s){ float w=2.25+s*s; return 55.0*smoothstep(-s,s,x)*exp(-max(x,0.0)/8.0-0.5*y*y/w)/sqrt(max(x,0.0)*0.7+s+0.3); }
inline float iceGlass(float c){ float q=sqrt(1.0-(1.0-c*c)*0.583); float a=(c-1.31*q)/(c+1.31*q); float b=(q-1.31*c)/(q+1.31*c); return 0.5*(a*a+b*b); }
inline float iceTilt(float t){ return 83.6*exp(-0.08*t*t); }
)
#undef GENESIS_ICE_TEXT

/// How far a prism of ice bends light at the least, degrees. wedge: angle between its two faces, 60 or 90; n: refraction. Rays over the horizon cross upright
/// prisms askew, as if the ice were denser: up is the sine of the star's height, and the answer is along the horizon. Below 0: no way through.
inline double iceBend(double n, double wedge, double up=0) {
    const double r=.017453292519943295, k=std::sqrt((n*n-up*up)/std::max(1-up*up,1e-9))*std::sin(wedge*r/2);
    return k<1 ? 2*std::asin(k)/r-wedge : -1;
}
/// Refraction of ice for the red, green and blue of a screen, 610, 545 and 460 nm (Warren and Brandt 2008, doi 10.1029/2007JD009744).
inline constexpr double kIce[3]={1.3091,1.3112,1.3151};

/// The function airCrystals() of the air (CloudAir.h). Block field aDust: loss of light at the ground, 1/m, height of the eye over it, m, the height it thins out in, plates.
inline std::string crystalsGlsl() {
    std::string text=kCrystalsGlsl;
    for (std::size_t i; (i=text.find("inline "))!=std::string::npos;) text.erase(i,7);
    const auto three=[](double wedge) { std::string s="vec3("; for (int i=0;i<3;++i) s+=(i ? "," : "")+std::to_string(iceBend(kIce[i],wedge)); return s+")"; };
    return text+"\nconst vec3 kRing22="+three(60)+", kRing46="+three(90)+", kRingN=vec3("+std::to_string(kIce[0])+","+std::to_string(kIce[1])+","+std::to_string(kIce[2])+");\n"+R"(
void airCrystals(vec3 d,float t,inout vec3 L,inout vec3 T){
  float r=length(aEye.xyz), a=max(aDust.y,0.), H=aDust.z; vec3 u=aEye.xyz/r; float up=dot(u,d), mu=dot(u,aTo.xyz), s=min(t,6e4), b=max(aDust.y+up*s,0.), e=exp(-a/H), k=b-a;
  float od=aDust.x*s*(abs(k)<.02*H?e:H*(e-exp(-b/H))/k); if(od<1e-5) return;
  float disc=length(vec2(degrees(aTo.w),.4)), c=degrees(2.*asin(min(length(d-aTo.xyz)*.5,1.))); vec3 P; for(int i=0;i<3;i++) P[i]=iceRing(c,kRing22[i],kRing46[i],disc);
  if(aDust.w>0.){ float low=max(1.-mu*mu,1e-4), dogs=0.; vec3 F=vec3(0.);
    if(mu>-.05&&up*up<.999){ vec3 g=normalize(d-u*up), q=normalize(aTo.xyz-u*mu); float x=degrees(2.*asin(min(length(g-q)*.5,1.))), y=degrees(asin(clamp(up,-1.,1.))-asin(clamp(mu,-1.,1.)));
      if(abs(y)<9.) for(int i=0;i<3;i++){ float w=.5*sqrt((kRingN[i]*kRingN[i]-mu*mu)/low); if(w<1.) F[i]=iceDog(x-degrees(2.*asin(w))+60.,y,disc)*(1.-smoothstep(.6,.87,mu)); } }
    vec3 h=aTo.xyz-d; float l=length(h); if(l>1e-4){ h/=l; float z=dot(h,u), tilt=degrees(asin(min(sqrt(max(1.-z*z,0.)),1.))); if(tilt<14.) F+=1.57*iceGlass(clamp(dot(h,aTo.xyz),0.,1.))*iceTilt(tilt)/max(abs(up),.1); }
    P=mix(P,P*.4+F,aDust.w); }
  vec3 sun=aSun.rgb*airTrans(max(r,aSize.x),mu)*exp(-aDust.x*H*e/max(mu,.05))*cloudOpen(vec3(0.)).x; float keep=exp(-od);
  L=mix((sun*P*.0795775+airSky(mu)*.31830989)*vec3(.98,.99,1.),L,keep); T*=keep; }
)";
}

} // namespace genesis::world
