// For what a people needs a carrier, src/Errand.h: every errand is met or walked, each within its own bounds, and one people does not do all of them with one. Run with a word to see all of it.
#include "../src/Errand.h"
#include "../src/Carried.h"
#include "../src/CartOf.h"
#include "Peoples.h"

#include <cstdio>
#include <set>
#include <string>

namespace er=aiverse::genesis::errand; namespace go=aiverse::genesis::goods; namespace cr=aiverse::genesis::carriage; using cr::Bear; using cr::Way; using aiverse::genesis::weigh::No;

int main(int argc, char**) {
    int bad=0; const auto need=[&](bool ok, const std::string& who, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",who.c_str(),what); } }; std::set<int> kinds; int stands=0;
    for (const auto& q:peoples::all()) { const auto home=aiverse::genesis::phenomena::with(q.home,q.seed); const auto story=aiverse::genesis::choice::live(home,-10000,9000); const go::Years years(home,story,q.seed); go::Frame f; f.massKg=q.home.ground.bodyKg; f.heightM=1.7*std::cbrt(f.massKg/65); f.gravityG=q.home.ground.gravityG; f.loadKg=22*std::pow(f.massKg/66,.67)/f.gravityG; std::size_t most=0;
        for (double year=-9000;year<=8000;year+=1000) { const auto t=years.at(year); const er::Town town{t.craft()<2 ? 800. : 60000.,t.craft()<2 ? 120. : 1400.,3.5,0,t.craft()>=3}; const auto all=er::of(t,f,town); std::set<int> how; for (int e=0;e<er::kErrands;++e) { const auto& r=all[std::size_t(e)]; const std::string who=std::string(q.name)+" "+std::to_string(int(year))+", "+r.name.en; const auto w=cr::ways(t,f,r); need(!w.empty() && w[0].no==No::None,who,"nothing does it"); if (w.empty() || w[0].no!=No::None) continue; const auto& c=w[0];
                if (argc>1) std::printf("%-46s knows %4.1f: %6.0f kg, %5.1f m/s, %s\n",who.c_str(),t.craft(),c.loadKg,c.mps,cr::told(c,false).c_str()); how.insert(int(c.bear)*100+int(c.way)); kinds.insert(int(aiverse::genesis::carried::kindOf(c,false)));
                need(c.loadKg>=r.leastKg-1e-6 || c.bear==Bear::Back,who,"it has to take the piece apart"); if (r.folk && c.bear!=Bear::Back) need(c.loadKg>=f.massKg,who,"one of them has no room in it"); if (r.wild) for (const auto& k:w) if (k.no==No::None) need(k.way!=Way::Rail && k.way!=Way::Thread && k.way!=Way::Tube && k.way!=Way::Coils && k.bear!=Bear::Wing,who,"a way is laid for what goes there once"); }
            most=std::max(most,how.size());
            // What it stands on is borne by the ground, and a belt presses it less than wheels do. The form of what was found holds the load.
            { namespace un=aiverse::genesis::under; const auto ground=un::soil(t); const un::Ask ask{1500,2,5000,1.4,2.5,1.7,0,0}; un::Under wheel; for (int g=0;g<un::kGears;++g) { const auto u=un::seek(t,ground,un::Gear(g),ask,f.gravityG); if (!u.known) continue; const std::string who=std::string(q.name)+" "+std::to_string(int(year))+", "+un::kGearSaid[std::size_t(g)].en; need(u.pressPa<=ground.most && u.sinkM<u.radiusM && u.kg>0 && u.kg<ask.kg,who,"the ground gives way"); need(u.drag>=un::kLoss[std::size_t(g)] && u.drag<1,who,"goes for nothing"); if (g==0) wheel=u; if (g==1 && wheel.known) need(u.pressPa<wheel.pressPa,who,"a belt that presses harder than wheels"); } }
            for (int e=0;e<er::kErrands;++e) { cr::Carrier by; const auto c=aiverse::genesis::cart::cartOf(t,f,town,&by,er::Errand(e)); if (!c.cabin.known || c.under.count<1 || !c.under.known) continue; ++stands; need(c.wheels==0 || c.wheelM==c.under.radiusM,q.name,"wheels nobody found"); need(aiverse::genesis::cabin::detail::cut(c.cabin.bend).fills*c.longM*c.wideM*c.highM*all[std::size_t(e)].kgM3>=c.loadKg*.999,q.name,"the load does not fit"); }
            // A thread bears all that hangs from it by its strength and stands on masts: a km of it is no cheaper than its stuff (docs/cart.md).
            for (const auto& c:cr::ways(t,f,all[0])) if (c.no==No::None && c.way==Way::Thread) { const auto& m=t.of(c.road); const double pull=(c.loadKg+c.tareKg)*f.gravityG*9.80665*6.25, kg=2000*pull/(m.pa/aiverse::genesis::cabin::kSafe)*m.dense; need(c.tonKm*all[0].tons/all[0].net>=kg*m.price*(1/m.lasts+1/t.patience),std::string(q.name)+" "+std::to_string(int(year)),"a thread cheaper than what it is made of"); } }
        need(most>=3,q.name,"one carrier for everything"); }
    need(stands>20,"all","hardly anything stands on what was found"); need(kinds.size()>=8,"all","hardly any kinds"); if (argc<2) std::puts(bad ? "errand: FAILED" : "errand: ok"); return bad ? 1 : 0;
}
