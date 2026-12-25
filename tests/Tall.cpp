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
    stone.c=3; stone.wide=stone.deep=18; stone.high=14; steel.c=5; steel.wide=steel.deep=16; steel.high=40; steel.liftMps=5; steel.liftHoursJ=1e-9; steel.rim=2; heavy=steel; heavy.gravity*=3; bare.c=1.5; auto frame=bare; frame.have={tall::stuff(K::Timber,.05)}; frame.c=2;
    std::thread hands[]{std::thread([&] { m[0]=tall::grow(stone,3,20,900); }),std::thread([&] { m[1]=tall::grow(steel,3,20,900); }),std::thread([&] { m[2]=tall::grow(heavy,3,20,900); }),std::thread([&] { m[3]=tall::span(bare,{18,18},100); }),std::thread([&] { m[4]=tall::span(frame,{24,32},80); }),std::thread([&] { m[5]=tall::grow(stone,3,20,900); })}; for (auto& h:hands) h.join();
    const char* names[]{"stone and timber","concrete and steel","the same, three g","a hall of stone","a hall of timber"}; for (int i=0;i<5;++i) told(names[i],m[i]);
    for (int i=0;i<5;++i) check(m[i].sum.cells>50 && m[i].sum.worst<1.3,names[i],m[i].sum.worst);
    check(m[0].sum.high>=9 && m[0].sum.high<=42,"a town that climbs on foot",m[0].sum.high); check(m[1].sum.high>m[0].sum.high*2,"steel and a lift go higher",m[1].sum.high,m[0].sum.high);
    // The same quarter with three times its weight: what bears it costs more. (Two quarters grown apart differ more by their form than by that.)
    { double hours[2]; for (int k=0;k<2;++k) { auto q=m[1]; tall::detail::Town t(k ? heavy : steel,q,1); for (int i=0;i<8;++i) t.bear(150,.8); hours[k]=t.hours; } check(hours[1]>hours[0]*1.05,"weight costs work",hours[1],hours[0]); }
    check(m[3].sum.cracked<.1,"stone that is pulled",m[3].sum.cracked);
    // Nothing stands in the way of those who came, and over every one of them there is something.
    for (int i=3;i<5;++i) { const auto& q=m[i]; const int e=3, low=int(std::ceil(5/q.c)); int stands=0, open=0; for (int y=e;y<q.ny-e;++y) for (int x=e;x<q.nx-e;++x) { bool over=false; for (int z=0;z<q.nz;++z) { const bool on=q.fill[std::size_t(q.at(x,y,z))]>0; if (z<low) stands+=on; else over|=on; } open+=!over; } check(!stands && open<(q.nx-2*e)*(q.ny-2*e)/8,"a hall",stands,open); }
    // The ways between the quarters go straight through; no tower slips by more than what cracks a wall; a box hangs plumb down to the ground.
    { const auto& q=m[1]; int shut=0, hung=0, boxes=0; for (int z=0;z<q.nz;++z) for (int y=0;y<q.ny;++y) for (int x=0;x<q.nx;++x) { const auto i=std::size_t(q.at(x,y,z)); shut+=z<2 && q.use[i] && (x<2 || y<2 || x>=q.nx-2 || y>=q.ny-2); if (q.box[i]) { ++boxes; hung+=z && !q.box[i-std::size_t(q.nx*q.ny)]; } } check(!shut,"a street is built over",shut); check(q.sum.leans<1.1,"a tower that sways",q.sum.leans); check(boxes>q.nz/8 && hung<=int(q.links.size())*12,"boxes",boxes,hung); }
    // A round shell, reckoned a second time by the text book: thrust of a flat dome q R/2, which has to stay under what crushes and what bows it in, and the pull in its foot q a^2/(4 f) a.
    { const auto h=tall::hall(steel,9400); const double R=(h.radius*h.radius+h.rise*h.rise)/(2*h.rise); const tall::Stuff* own=nullptr; for (const auto& t:steel.have) if (t.kind==h.shell) own=&t; check(own && h.radius*h.radius*shelter::kPi>=9400*.89 && h.doors*8*60*1.3*2.2>=9400,"room and doors for all",h.radius,h.doors);
      if (own) { const double q=1600+h.thick*own->dense*steel.gravity, press=q*R/2/h.thick, bows=.24*own->stiff*1e9*2*h.thick*h.thick/(R*R); check(press<own->press/1.4 && bows>q*.8,"a shell that holds",press,bows/q); } check(tall::hall(steel,2000).kg<h.kg*.4,"a small hall costs less",tall::hall(steel,2000).kg,h.kg); }
    check(m[5].use==m[0].use && m[5].fill==m[0].fill,"the same seed, another town"); std::printf("%d faults\n",bad); return bad!=0;
}
