// The body for a load, src/Load.h: it holds what it is for, is of what they have, gives way to nothing that lies in it, and is emptied by what they can. Run with a word to see all of it.
#include "../src/Load.h"
#include "Peoples.h"

#include <cstdio>
#include <string>

namespace ld=aiverse::genesis::load; namespace go=aiverse::genesis::goods; namespace ac=aiverse::genesis::actuate;

int main(int argc, char**) {
    int bad=0, ways=0, lifts=0, seen=0; const auto need=[&](bool ok, const std::string& who, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",who.c_str(),what); } };
    for (const auto& q:peoples::all()) { const auto home=aiverse::genesis::phenomena::with(q.home,q.seed); const auto story=aiverse::genesis::choice::live(home,-10000,9000); const go::Years years(home,story,q.seed); go::Frame f; f.massKg=q.home.ground.bodyKg; f.heightM=1.7*std::cbrt(f.massKg/65); f.gravityG=q.home.ground.gravityG; const double g=f.gravityG*9.80665;
        for (double year=-6000;year<=4000;year+=1000) { const auto t=years.at(year); for (int k=0;k<ld::kKinds;++k) for (double kg:{800.,6000.}) { const bool driven=t.craft()>7; const ld::Ask a{.kg=kg,.tonsYear=3000,.wideM=2.4,.carry=t.hand/3000*.02,.driven=driven,.current=t.craft()>9}; const auto b=ld::seek(t,f,ld::Kind(k),a); const std::string who=std::string(q.name)+" "+std::to_string(int(year))+", "+std::to_string(int(kg))+" kg of "+std::string(ld::kKindSaid[std::size_t(k)].en); if (!b.known) continue; ++seen; ways|=1<<int(b.empties);
            if (argc>1) std::printf("%-46s %.2f x %.2f x %.2f m of %s, %.0f kg, %s %s\n",who.c_str(),b.longM,b.wideM,b.highM,std::string(t.stuff[std::size_t(b.make)].name.en).c_str(),b.kg,ld::kEmptiesSaid[std::size_t(b.empties)].en,b.lift.can() ? ac::kKindSaid[std::size_t(b.lift.kind)].en : "");
            need(t.stuff[std::size_t(b.make)].price>0 && t.stuff[std::size_t(b.frame)].price>0,who,"of what they do not have"); need(b.wideM<=a.wideM && b.longM<=a.longM && b.highM<=1.1*f.heightM+1e-9,who,"too large for its way or for them"); need(b.kg>0 && b.kg<kg,who,"heavier than its load"); need(b.skinM>0 && b.ribs>=2,who,"numbers");
            if (ld::Kind(k)==ld::Kind::Liquid) need(b.longM*b.wideM*b.highM*b.of.dense>=kg && (t.stuff[std::size_t(b.make)].tight || go::Make(b.make)==go::Make::Timber),who,"it runs out"); if (ld::Kind(k)==ld::Kind::Long) need(b.longM>=.85*b.of.longM,who,"shorter than what lies on it");
            if (b.empties==ld::Empties::Tips) { need(b.lift.can() && std::tan(b.tipRad)>b.of.leans && b.liftAt<=b.longM,who,"tipped too flat, or by nothing"); need(b.lift.newton>=.99*kg*g*b.longM/2/b.liftAt,who,"too weak to lift it"); lifts|=1<<int(b.lift.kind); } } } }
    const auto many=[](int set) { return (set&(set-1))!=0; }; need(seen>50 && many(ways),"all","always the same way out"); need(many(lifts),"all","always lifted by the same");
    if (argc<2) std::puts(bad ? "load: FAILED" : "load: ok"); return bad ? 1 : 0;
}
