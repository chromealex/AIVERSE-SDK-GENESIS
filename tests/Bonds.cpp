#include "../src/Weigh.h"
#include <cstdio>
using namespace aiverse::genesis;
/// Against stuffs that were measured: within a factor of two, and the levels in the order in which the Earth came to them.
int main() {
    int bad=0; const auto need=[&](bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s\n",what); } }; using weigh::Stuff; const auto near=[](double a, double b) { return a>b/2 && a<b*2; };
    for (int i=0;i<weigh::kStuffs;++i) { const auto& m=weigh::kMatter[std::size_t(i)]; std::printf("%-16s %.2g Pa, bears %.0f K, %.2g J/kg, level %d\n",m.name.en,m.strong,m.hotK,m.joule,m.level); }
    const auto of=[](Stuff s) -> const weigh::Matter& { return weigh::kMatter[std::size_t(s)]; };
    need(near(of(Stuff::Iron).strong,5e8) && near(of(Stuff::Glass).strong,5e7) && near(of(Stuff::Light).strong,3.5e8) && near(of(Stuff::Thread).strong,6e8) && near(of(Stuff::Carbon).strong,5e9) && near(of(Stuff::Living).strong,4e7) && near(of(Stuff::Earth).strong,2e6),"strength");
    need(near(of(Stuff::Iron).joule,2.5e7) && near(of(Stuff::Glass).joule,1.2e7) && near(of(Stuff::Light).joule,2e8) && near(of(Stuff::Carbon).joule,2.2e8),"force for a kilogram");
    need(of(Stuff::Thread).level<of(Stuff::Iron).level && of(Stuff::Iron).level<of(Stuff::Glass).level && of(Stuff::Glass).level<of(Stuff::Light).level && of(Stuff::Thread).level<of(Stuff::Carbon).level,"order");
    for (int l=0;l<15;++l) need(reach::heat(reach::heatOf(l))==l && reach::fine(reach::fineOf(l)*.9999)<=l+1 && reach::fine(reach::fineOf(l)*1.0001)==l && reach::reckon(reach::reckonOf(l)*.9999)==l,"scales"); need(reach::sky(1e8)==10 && reach::spin(1e8)==15,"ends of the scales");
    std::puts(bad ? "bonds: FAILED" : "bonds: ok"); return bad ? 1 : 0;
}
