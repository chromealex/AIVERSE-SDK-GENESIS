// What is high or wide (src/Tall.h, docs/tall.md). Nobody tells it what a tower or a vault is, so here is asked only whether what comes out stands, leaves free what must stay free, and
// answers as it should to the stuff, the weight and the price of the land.
//   c++ -std=c++20 -O2 -Isrc tests/Tall.cpp -o tall && ./tall [OUT.mass YEARS]
#include "Tall.h"
#include <cstdio>
#include <thread>

using namespace aiverse::genesis;
namespace {
int bad=0; void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s: %g, %g\n",what,a,b); } }
using K=fabric::Kind;
tall::Site town(std::initializer_list<K> of, K cover, double mjHours, double people, double mps) { tall::Site s; for (const K k:of) s.have.push_back(tall::stuff(k,mjHours)); s.cover=tall::stuff(cover,mjHours); tall::amid(s,people,40,mps); return s; }
void told(const char* name, const tall::Tall& m) { const auto& o=m.sum; std::printf("%-22s %5d cells, %7.0f m2, %4.0f m high, %5.0f kg/m2, load %.2f, cracked %.2f\n",name,o.cells,o.m2,o.high,o.kg/std::max(o.m2,1.),o.worst,o.cracked); }
}
int main() {
    { const double a=tall::land(1e4,40,1.2), b=tall::land(1e6,40,1.2), c=tall::land(1e6,40,8); check(b>a*5 && c<b/5,"land costs more in a bigger town, less where they ride",b/a,b/c); }
    { const auto s=tall::stuff(K::Metal,.002); check(tall::detail::takes(s,1e8)>1.5*1e8/s.press*.99 && tall::detail::takes(s,1e3)>1.5*1e3/s.press*3,"a thin strut bows out before it is crushed",tall::detail::takes(s,1e3)); }
    tall::Tall m[6]; auto stone=town({K::Rubble,K::Ashlar,K::Timber},K::Timber,.05,1e6,1.2), steel=town({K::Concrete,K::Reinforced,K::Metal},K::Reinforced,.002,3e7,8), heavy=steel, bare=town({K::Rubble,K::Ashlar},K::Rubble,.05,1e6,1.2);
    stone.c=3; stone.wide=stone.deep=18; stone.high=14; steel.c=5; steel.wide=steel.deep=16; steel.high=40; steel.liftMps=5; steel.liftHoursJ=1e-9; heavy=steel; heavy.gravity*=3; bare.c=1.5; auto frame=bare; frame.have={tall::stuff(K::Timber,.05)}; frame.c=2;
    std::thread hands[]{std::thread([&] { m[0]=tall::grow(stone,3,60); }),std::thread([&] { m[1]=tall::grow(steel,3,60); }),std::thread([&] { m[2]=tall::grow(heavy,3,60); }),std::thread([&] { m[3]=tall::span(bare,{18,18},100); }),std::thread([&] { m[4]=tall::span(frame,{24,32},80); }),std::thread([&] { m[5]=tall::grow(stone,3,60); })}; for (auto& h:hands) h.join();
    const char* names[]{"stone and timber","concrete and steel","the same, three g","a hall of stone","a hall of timber"}; for (int i=0;i<5;++i) told(names[i],m[i]);
    for (int i=0;i<5;++i) check(m[i].sum.cells>50 && m[i].sum.worst<1.3,names[i],m[i].sum.worst);
    check(m[0].sum.high>=9 && m[0].sum.high<=42,"a town that climbs on foot",m[0].sum.high); check(m[1].sum.high>m[0].sum.high*2,"steel and a lift go higher",m[1].sum.high,m[0].sum.high);
    check(m[2].sum.kg/m[2].sum.m2>m[1].sum.kg/m[1].sum.m2,"weight costs matter",m[2].sum.kg/m[2].sum.m2,m[1].sum.kg/m[1].sum.m2);
    check(m[3].sum.cracked<.1,"stone that is pulled",m[3].sum.cracked);
    // Nothing stands in the way of those who came, and over every one of them there is something.
    for (int i=3;i<5;++i) { const auto& q=m[i]; const int e=3, low=int(std::ceil(5/q.c)); int stands=0, open=0; for (int y=e;y<q.ny-e;++y) for (int x=e;x<q.nx-e;++x) { bool over=false; for (int z=0;z<q.nz;++z) { const bool on=q.fill[std::size_t(q.at(x,y,z))]>0; if (z<low) stands+=on; else over|=on; } open+=!over; } check(!stands && open<(q.nx-2*e)*(q.ny-2*e)/8,"a hall",stands,open); }
    check(m[5].use==m[0].use && m[5].fill==m[0].fill,"the same seed, another town"); std::printf("%d faults\n",bad); return bad!=0;
}
