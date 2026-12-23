#pragma once
// Shores of the lava lakes of Io, once for the relief (C++) and once for the lava that lies in it (GLSL): the same numbers and the same
// noise, so the melt ends where the wall begins.
//
//   shoreOfLake(x, y, reach, loki)     metres into the lake from its shore, x to the east and y to the north of its middle; below 0 on land
//   kLakeGlsl                          float lakeShore(vec2 p, float reach, bool loki), and fine(), the noise under it
//
// Loki Patera: outer shore and island read off the picture of the surface by Voyager 1 and Galileo (USGS), 64 ways round, 3 km a pixel.
// What is finer is drawn. Small islands: about 3 km wide, some 10 km apart (Juno, arXiv 2410.10686).
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace genesis::planet {

#define GENESIS_LOKI_SHORE 87.5,86.5,87.5,87.5,87.0,88.0,88.5,89.0,89.0,89.5,93.5,94.5,96.5,99.5,110.0,112.5,\
    120.0,122.0,114.5,98.0,96.0,95.8,98.8,96.6,91.9,87.4,86.2,85.2,84.7,84.2,84.9,85.5,\
    87.8,90.2,89.0,89.5,90.0,92.0,96.5,102.5,107.0,109.0,107.0,102.0,100.0,101.0,99.5,97.5,\
    97.5,97.5,95.5,94.5,96.0,99.0,99.5,98.5,98.0,100.5,99.0,98.0,96.0,94.5,92.5,90.0
#define GENESIS_LOKI_ISLAND 36.0,35.5,35.5,36.0,37.0,38.0,40.5,42.5,44.0,48.5,51.5,54.5,57.5,60.0,61.5,61.5,\
    62.0,62.0,61.0,60.5,60.0,61.8,64.0,64.7,64.5,63.9,63.2,62.2,61.2,60.1,58.8,57.5,\
    56.6,55.8,55.3,53.0,47.0,41.0,37.0,34.5,34.0,34.5,35.5,37.5,40.0,42.5,44.0,44.5,\
    46.0,47.0,47.0,49.5,52.0,55.0,57.0,55.0,52.5,51.5,52.0,52.5,50.5,44.0,40.0,37.5
#define GENESIS_TEXT_(...) #__VA_ARGS__
#define GENESIS_TEXT(...) GENESIS_TEXT_(__VA_ARGS__)

namespace lake {
inline constexpr double kShore[64]={GENESIS_LOKI_SHORE}, kIsland[64]={GENESIS_LOKI_ISLAND};      // km from the middle; from 9 km west and 6 km north of it
inline std::uint32_t mixed(std::int32_t x, std::int32_t y, std::uint32_t s) {
    std::uint32_t h=s*0x9E3779B1u; h=(h^std::uint32_t(x))*0x85EBCA77u; h^=h>>15; h=(h^std::uint32_t(y))*0xC2B2AE3Du; h^=h>>13; h*=0x27D4EB2Fu; return h^(h>>16);
}
/// Value noise, 0..1.
inline double fine(double x, double y, std::uint32_t s) {
    const double bx=std::floor(x), by=std::floor(y); double u=x-bx, v=y-by; const auto i=std::int32_t(bx), j=std::int32_t(by);
    const auto at=[&](int a, int b) { return (mixed(i+a,j+b,s)&0xffffu)/65535.; }; const auto fade=[](double t) { return t*t*t*(t*(t*6-15)+10); }; u=fade(u); v=fade(v);
    const double a=at(0,0)+(at(1,0)-at(0,0))*u, b=at(0,1)+(at(1,1)-at(0,1))*u; return a+(b-a)*v;
}
inline double round(const double* t, double x, double y) { const double a=std::atan2(y,x)*(32/3.14159265358979)+64, b=std::floor(a), f=a-b; const int k=int(b)&63; return t[k]*(1-f)+t[(k+1)&63]*f; }
} // namespace lake

/// `step`: waves of the shore that a mesh of this step cannot show are left out.
inline double shoreOfLake(double x, double y, double reach, bool loki, double step=0) {
    using lake::fine; double e, k=1; const double r=std::hypot(x,y);
    if (loki) {
        const double ix=x+9000, iy=y-6000; e=std::min(lake::round(lake::kShore,x,y)*1000+1500-r,std::hypot(ix,iy)-lake::round(lake::kIsland,ix,iy)*1000+500);
        e=std::min(e,std::min(std::hypot(x+54000,y-66000)-3800,std::hypot(x+42500,y-69000)-3900));
        const double cx=std::floor(x/10000), cy=std::floor(y/10000); const auto h=lake::mixed(std::int32_t(cx),std::int32_t(cy),77u);
        if (h%100u<27u) { const double ax=(cx+.28+.44*((h>>8)&255u)/255.)*10000, ay=(cy+.28+.44*((h>>16)&255u)/255.)*10000; e=std::min(e,std::hypot(x-ax,y-ay)-600-1100*(h>>24)/255.); }
    } else { k=std::min(1.,reach/9000); e=reach*(1+.8*(fine(x/reach*1.1,y/reach*1.1,5u)-.5)+.4*(fine(x/reach*2.7,y/reach*2.7,6u)-.5))-r; }
    double size=2600; for (std::uint32_t i=0;i<7;++i,size*=.27) { if (size<step*2) break; e+=(fine(x/size,y/size,11u+i)-.5)*size*.62*k; }
    return e;
}

inline constexpr const char* kLakeGlsl=
"const float kShore[64]=float[64](" GENESIS_TEXT(GENESIS_LOKI_SHORE) ");\nconst float kIsland[64]=float[64](" GENESIS_TEXT(GENESIS_LOKI_ISLAND) ");\n"
R"(uint h2(ivec2 p,uint s){ uvec2 q=uvec2(p); uint h=s*0x9E3779B1u; h=(h^q.x)*0x85EBCA77u; h^=h>>15; h=(h^q.y)*0xC2B2AE3Du; h^=h>>13; h*=0x27D4EB2Fu; return h^(h>>16); }
float fine(vec2 p,uint s){ vec2 b=floor(p), f=p-b; f=f*f*f*(f*(f*6.-15.)+10.); ivec2 c=ivec2(b); vec4 v=vec4(h2(c,s)&0xffffu,h2(c+ivec2(1,0),s)&0xffffu,h2(c+ivec2(0,1),s)&0xffffu,h2(c+ivec2(1,1),s)&0xffffu)/65535.; return mix(mix(v.x,v.y,f.x),mix(v.z,v.w,f.x),f.y); }
float lakeShore(vec2 p,float reach,bool loki,float foot){ float e, k=1., r=length(p);
  if(loki){ vec2 i=p+vec2(9000.,-6000.); float a=atan(p.y,p.x)*10.18591636+64., b=atan(i.y,i.x)*10.18591636+64.; int m=int(floor(a)), n=int(floor(b));
    e=min(mix(kShore[m&63],kShore[(m+1)&63],fract(a))*1000.+1500.-r,length(i)-mix(kIsland[n&63],kIsland[(n+1)&63],fract(b))*1000.+500.);
    e=min(e,min(length(p-vec2(-54000.,66000.))-3800.,length(p-vec2(-42500.,69000.))-3900.));
    vec2 c=floor(p/10000.); uint h=h2(ivec2(c),77u); if(h%100u<27u) e=min(e,length(p-(c+.28+.44*vec2((h>>8)&255u,(h>>16)&255u)/255.)*10000.)-600.-1100.*float(h>>24)/255.);
  } else { k=min(1.,reach/9000.); e=reach*(1.+.8*(fine(p/reach*1.1,5u)-.5)+.4*(fine(p/reach*2.7,6u)-.5))-r; }
  float size=2600.; for(int i=0;i<7;i++,size*=.27){ if(size<foot) break; e+=(fine(p/size,11u+uint(i))-.5)*size*.62*k; } return e; }
)";
} // namespace genesis::planet
