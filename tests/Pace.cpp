// One pace of learning (choice::Home::pace) for every kind of history, against all milestones of the Earth at once: no single year may be bought by spoiling the others. docs/choice.md, "Темп учёбы".
#include "../src/Carriage.h"
#include "../src/Decline.h"
#include "Peoples.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>
using namespace aiverse::genesis; using weigh::Skill;

namespace {
struct Mark { const char* name; double year; };
/// Copper that is smelted, beasts that pull, marks that count, iron, glass, three hundred watts a head from engines, the first way up.
constexpr std::array<Mark,7> kReal{{{"copper",-5000},{"beasts",-4000},{"writing",-3300},{"iron",-1200},{"glass",-1500},{"engines",1880},{"orbit",1957}}};
struct Life { std::array<double,7> year{}; double people=0; };
Life live(const choice::Home& home, std::uint64_t seed) {
    const auto s=choice::live(home,-10000,3000); const goods::Years years(home,s,seed); Life o; o.year.fill(9e3);
    for (double y=-9900;y<3000;y+=50) { const auto t=years.at(y); int k=0; for (const auto m:{goods::Make::Copper,goods::Make::Iron,goods::Make::Glass}) { constexpr int at[3]{0,3,4}; auto& q=o.year[std::size_t(at[k++])]; if (q>8e3 && t.of(m).price>0) q=y; } }
    for (const auto& y:s.years) { if (o.year[1]>8e3 && y.skill[std::size_t(Skill::Living)]>=2) o.year[1]=y.year; if (o.year[2]>8e3 && y.skill[std::size_t(Skill::Reckon)]>=1) o.year[2]=y.year; if (o.year[5]>8e3 && y.homeW>300*std::max(y.people-y.away,1.)) o.year[5]=y.year; if (y.year<=0) o.people=y.people; }
    o.year[6]=choice::upYear(s); return o;
}
}
int main() {
    int bad=0; const auto need=[&](bool ok, const std::string& what) { if (!ok) { ++bad; std::printf("FAILED Earth: %s\n",what.c_str()); } }; const auto all=peoples::all(); const auto& earth=all[3]; const auto home=phenomena::with(earth.home,earth.seed);
    // Without years that take; with them, three lives; with neighbours, illness and war too, four lives.
    std::array<Life,8> lives; for (int half=0;half<2;++half) { std::array<std::thread,4> crew; for (int i=0;i<4;++i) crew[std::size_t(i)]=std::thread([&,i,half] { const int k=half*4+i; lives[std::size_t(k)]=live(k ? decline::with(home,earth.seed+std::uint64_t(k),nullptr,{},k>3) : home,earth.seed); }); for (auto& c:crew) c.join(); }
    std::printf("%8s",""); for (const auto& m:kReal) std::printf(" %8s",m.name); std::printf(" %8s\n%8s","off by","Earth"); for (const auto& m:kReal) std::printf(" %8.0f",m.year); std::puts(""); std::vector<double> ups;
    for (std::size_t k=0;k<lives.size();++k) { const auto& l=lives[k]; const std::string who=k==0 ? "calm" : k<4 ? "years" : "meets"; double sum=0; std::printf("%8s",who.c_str()); for (std::size_t i=0;i<kReal.size();++i) { const double off=l.year[i]-kReal[i].year; sum+=off*off; std::printf(" %8.0f",l.year[i]); } const double off=std::sqrt(sum/double(kReal.size())); std::printf(" %8.0f\n",off);
        need(off<1100,who+": milestones off by "+std::to_string(int(off))+" years"); need(l.year[0]<l.year[3] && l.year[3]<l.year[5] && l.year[5]<l.year[6],who+": out of order"); need(l.people>5e7 && l.people<4e8,who+": people in the year 0"); if (k) ups.push_back(l.year[6]); }
    // No kind of history has a pace of its own, so they may differ only by what the years took.
    std::sort(ups.begin(),ups.end()); need(std::fabs(ups[ups.size()/2]-lives[0].year[6])<500,"what the years take costs too much: "+std::to_string(int(ups[ups.size()/2])));
    // Many who do the same find the same, until each can read what another found.
    need(std::fabs(std::log(choice::detail::taught(2e7,0)/choice::detail::taught(1e7,0))/std::log(2.)-.27)<1e-6,"ten islands"); need(std::fabs(choice::detail::taught(2e7,1)/choice::detail::taught(1e7,1)-2)<1e-6,"with books"); need(choice::detail::taught(0,.5)==0,"nobody learns");
    std::puts(bad ? "pace: FAILED" : "pace: ok"); return bad ? 1 : 0;
}
