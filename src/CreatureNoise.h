#pragma once
// GENESIS creature, the luck of its skin: noise and scattered cells in space, the same on every machine. The body (Creature.h) and its pictures
// (CreatureSkin.h) ask the same functions, so that a scute stands out where it is painted.
#include <cmath>
#include <cstdint>

namespace aiverse::genesis::creature::detail {
inline std::uint32_t hash(int x, int y, int z, std::uint32_t s) { std::uint32_t h=std::uint32_t(x)*0x8da6b343u^std::uint32_t(y)*0xd8163841u^std::uint32_t(z)*0xcb1ab31fu^s; h^=h>>15; h*=0x2c1b3c6du; h^=h>>12; h*=0x297a2d39u; return h^h>>15; }
inline float unitOf(std::uint32_t h) { return float(h>>8)*(1.f/16777216.f); }
/// -1..1
inline float noise(float x, float y, float z, std::uint32_t s) {
    const float fx=std::floor(x), fy=std::floor(y), fz=std::floor(z); const int i=int(fx), j=int(fy), k=int(fz); x-=fx; y-=fy; z-=fz; const auto e=[](float t) { return t*t*(3-2*t); }; const float u=e(x), v=e(y), w=e(z);
    const auto g=[&](int a, int b, int c) { return unitOf(hash(i+a,j+b,k+c,s)); }; const auto l=[](float a, float b, float t) { return a+(b-a)*t; };
    return 2*l(l(l(g(0,0,0),g(1,0,0),u),l(g(0,1,0),g(1,1,0),u),v),l(l(g(0,0,1),g(1,0,1),u),l(g(0,1,1),g(1,1,1),u),v),w)-1;
}
inline float flat(float x, float y, std::uint32_t s) { const float fx=std::floor(x), fy=std::floor(y); const int i=int(fx), j=int(fy); x-=fx; y-=fy; const float u=x*x*(3-2*x), v=y*y*(3-2*y); const auto g=[&](int a, int b) { return unitOf(hash(i+a,j+b,7,s)); }; return 2*((g(0,0)*(1-u)+g(1,0)*u)*(1-v)+(g(0,1)*(1-u)+g(1,1)*u)*v)-1; }
/// Distance to the nearest of scattered points and to the second one; who: a number of the nearest.
inline void scatter(float x, float y, float z, std::uint32_t s, float& a, float& b, float& who) {
    const int i=int(std::floor(x)), j=int(std::floor(y)), k=int(std::floor(z)); a=b=9; for (int n=0;n<27;++n) { const int p=i+n%3-1, q=j+n/3%3-1, r=k+n/9-1; const auto h=hash(p,q,r,s); const float dx=float(p)+float(h&1023)/1023.f-x, dy=float(q)+float(h>>10&1023)/1023.f-y, dz=float(r)+float(h>>20&1023)/1023.f-z, d=dx*dx+dy*dy+dz*dz; if (d<a) { b=a; a=d; who=float(h&4095)/4095.f; } else if (d<b) b=d; } a=std::sqrt(a); b=std::sqrt(b); }
/// The same with one point near the middle of every cell: a quarter of the work, and no cell is much larger than another.
inline void cells(float x, float y, float z, std::uint32_t s, float& a, float& b, float& who) {
    const float fx=std::floor(x), fy=std::floor(y), fz=std::floor(z); const int i=int(fx)-(x-fx<.5f), j=int(fy)-(y-fy<.5f), k=int(fz)-(z-fz<.5f); a=b=9; for (int n=0;n<8;++n) { const int p=i+(n&1), q=j+(n>>1&1), r=k+(n>>2); const auto h=hash(p,q,r,s); const auto at=[](int c, std::uint32_t v) { return float(c)+.22f+.56f*float(v&1023)/1023.f; }; const float dx=at(p,h)-x, dy=at(q,h>>10)-y, dz=at(r,h>>20)-z, d=dx*dx+dy*dy+dz*dz; if (d<a) { b=a; a=d; who=float((h^h>>13)&4095)/4095.f; } else if (d<b) b=d; } a=std::sqrt(a); b=std::sqrt(b); }
} // namespace aiverse::genesis::creature::detail
