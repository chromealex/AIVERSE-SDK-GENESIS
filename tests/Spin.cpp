// How invented planets turn and what their ground looks like (tools/world/spin.h, docs/burden.md).
//   c++ -std=c++20 -O2 -Isrc tests/Spin.cpp -o spin && ./spin
#include "../tools/world/spin.h"
#include <cstdio>
#include <string>
static int bad=0; static void check(bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAIL %s\n",what); } }
int main() {
    using namespace peoples; Row r=rows().front(); check(spin(r).dayHours==24,"the Earth turns as the Earth does");
    // Many planets by one star: axes from all sides, days between breaking up and those of small bodies.
    std::vector<std::string> names; for (int i=0;i<2000;++i) names.push_back("planet"+std::to_string(i)); r.starK=5772; int leans=0; double lo=1e9, hi=0; for (const auto& n:names) { r.id=n.c_str(); const auto s=spin(r); check(!s.locked && s.dayHours>1.5 && s.dayHours<250 && s.tiltDeg>=0 && s.tiltDeg<=90,"a day in its bounds"); leans+=s.tiltDeg>60; lo=std::min(lo,s.dayHours); hi=std::max(hi,s.dayHours); if (bad>3) break; }
    check(leans>900 && leans<1100,"half of all axes lean by more than sixty degrees, as from all sides alike"); check(lo<4 && hi>100,"long days and short ones");
    r.id="planet1"; const auto a=spin(r), b=spin(r); check(a.dayHours==b.dayHours && a.tiltDeg==b.tiltDeg,"same name, same planet"); r.starK=3200; const auto red=spin(r); check(red.locked && red.tiltDeg==0,"close to a small red star one face stays to it");
    // Ground: rust needs oxygen, sand is lighter than soil, and it is redder where it is warm and dry than where it is cool and wet.
    Row e=rows().front(); const auto g=soil(e); check(g.sandR[0]>g.soilR[0] && g.soilR[0]>g.soilR[2],"ochre sand on brown soil"); Row airless=e; airless.oxygen=0; const auto grey=soil(airless); check(double(g.soilR[0])/double(g.soilR[2])>double(grey.soilR[0])/double(grey.soilR[2]),"no oxygen, no rust");
    Row hot=e, cool=e; hot.warmC=30; hot.rainMm=300; cool.warmC=4; cool.rainMm=1500; using M=aiverse::genesis::mineral::M; const auto h=soil(hot), c=soil(cool); const auto red_=[](const auto& q) { return double(q.soil[std::size_t(M::hematite)])/double(q.soil[std::size_t(M::hematite)]+q.soil[std::size_t(M::goethite)]); }; check(red_(h)>red_(c)+.3,"red where it is warm and dry, yellow where it is cool and wet");
    // Herbs go by rain against warmth: the same rain is plenty in the cool and little in the heat.
    hot.rainMm=cool.rainMm=500; check(verdure(cool)>.95 && verdure(hot)<.5 && verdure(cool)>verdure(hot)+.4,"half a metre of rain greens cool land, not hot land");
    std::printf(bad ? "%d failed\n" : "spin: ok\n",bad); return bad!=0;
}
