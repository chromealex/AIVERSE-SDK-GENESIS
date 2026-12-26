// What a people can put into a machine: nothing before what it stands on, limits that the stuffs bear, and other planets that go another way.
#include "Peoples.h"
#include "../src/Mechanism.h"

#include <cstdio>

using namespace aiverse::genesis; namespace mx=mechanism; using mx::Part;

int main() {
    int bad=0; const auto need=[&](bool ok, const char* who, const char* what, double v) { if (!ok) { ++bad; std::printf("FAILED mechanism, %s: %s (%g)\n",who,what,v); } };
    // A gap ten times as wide leaks a thousand times as much; a wheel out of true by a hundredth of a millimetre may turn ten times as fast as one out by a millimetre.
    need(std::fabs(mx::detail::leaks(1e-5,.03)/mx::detail::leaks(1e-4,.03)-1000)<1,"physics","leak goes with the cube of the gap",mx::detail::leaks(1e-4,.03));
    const auto all=peoples::all(); std::array<double,4> liquid{}; int at=0;
    for (const auto& p:all) {
        const auto home=phenomena::with(p.home,p.seed); const auto story=choice::live(home,-10000,3000); const goods::Years years(home,story,p.seed); goods::Frame body; body.gravityG=p.home.ground.gravityG; const auto life=devise::unfold(years,body,-10000,3000);
        const auto finds=mx::unfold(years,body,&life), free=mx::unfold(years,body); const auto when=[&](const std::vector<mx::Find>& f, Part q) { for (const auto& x:f) if (x.part==q) return x.year; return 1e9; }; std::printf("%s\n",p.name);
        for (const auto& x:finds) std::printf("  %6.0f %s, %.3g Pa, %.3g W/kg\n",x.year,mx::kPartSaid[std::size_t(x.part)].en,x.first.pa,x.first.wattKg);
        // What stands on another part is never there before it, and need cannot bring a thing before it is possible.
        for (const auto& [late,early]:{std::pair{Part::Fluid,Part::Seal},std::pair{Part::Gas,Part::Seal},std::pair{Part::Steam,Part::Seal},std::pair{Part::Burn,Part::Seal},std::pair{Part::Rule,Part::Seal},std::pair{Part::Gear,Part::Bearing}}) need(when(finds,late)>=when(finds,early),p.name,mx::kPartSaid[std::size_t(late)].en,when(finds,late));
        for (int i=0;i<mx::kParts;++i) need(when(finds,Part(i))>=when(free,Part(i)),p.name,"found before it could be",i);
        for (double y=-3000;y<=3000;y+=250) { const auto then=years.at(y); const auto d=life.at(y); const auto c=mx::can(then,body,&d); need(c.sealPa<=c.tubePa+1,p.name,"a seal holds more than its tube",y); if (c.has(Part::Fluid)) need(c.of(Part::Fluid).pa<=3e8/5,p.name,"no tube bears that",c.sealPa);
            for (const auto& l:c.parts) { need(l.keep>=0 && l.keep<=1,p.name,"work out of nothing",l.keep); need(l.no==weigh::No::None || (l.pa==0 && l.wattKg==0),p.name,"what is not there has no limits",y); } if (c.rule>=2) need(c.has(Part::Fluid) || c.has(Part::Motor),p.name,"nothing to move it by itself",y); }
        liquid[std::size_t(at++)]=when(finds,Part::Fluid);
        if (&p==&all[3]) { const auto year=[&](Part q, double lo, double hi) { const double y=when(finds,q); need(y>=lo && y<=hi,"Earth",mx::kPartSaid[std::size_t(q)].en,y); }; year(Part::Fluid,1600,1850); year(Part::Steam,1600,1800); year(Part::Burn,1725,1900); year(Part::Motor,1725,1875);
            // Presses of 1900 worked at some 20 MPa, machines of 2000 at 20 to 35.
            const auto d=life.at(2000); const auto c=mx::can(years.at(2000),body,&d); need(c.sealPa>1.5e7 && c.sealPa<4.5e7,"Earth","pressure of oil",c.sealPa); need(c.of(Part::Fluid).wattKg>300 && c.of(Part::Fluid).wattKg<6000,"Earth","W a kilogram of pump",c.of(Part::Fluid).wattKg); need(c.of(Part::Motor).wattKg>200 && c.of(Part::Motor).wattKg<3000,"Earth","W a kilogram of motor",c.of(Part::Motor).wattKg); need(c.rule==3,"Earth","machines reckon by 2000",c.rule); }
    }
    need(liquid[0]!=liquid[3] && liquid[2]!=liquid[3],"peoples","each comes in its own time",liquid[0]);
    std::printf(bad ? "mechanism: FAILED\n" : "mechanism: ok\n"); return bad ? 1 : 0;
}
