// What goes without touching the ground, src/Hover.h, and who comes to it: the cushion bears its weight, magnets hold more than hangs on them, and nobody has a field he cannot make.
#include "../src/CartOf.h"
#include "Peoples.h"

#include <cstdio>
#include <string>

using namespace aiverse::genesis;
int main(int argc, char**) {
    int bad=0, cushions=0, fields=0; const auto need=[&](bool ok, const std::string& who, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",who.c_str(),what); } };
    for (const auto& q:peoples::all()) { const auto home=phenomena::with(q.home,q.seed); const auto story=choice::live(home,-10000,9000); const goods::Years years(home,story,q.seed); goods::Frame f; f.massKg=q.home.ground.bodyKg; f.heightM=1.7*std::cbrt(f.massKg/65); f.gravityG=q.home.ground.gravityG; const double g=f.gravityG*9.80665;
        for (const double year:{-6000.,-2000.,0.,1500.,2200.,3000.,7000.}) { const auto t=years.at(year); const std::string who=std::string(q.name)+" "+std::to_string(int(year)); const auto can=afloat::can(t,f); const auto route=errand::hung(carriage::routes(t)[3],t,f); bool any=false; for (const auto& h:route.hang) any|=h.can;
            for (const auto& c:carriage::ways(t,f,route)) { if (c.no!=weigh::No::None || c.bear!=carriage::Bear::Field) continue; ++fields; need(any && c.hang>=0 && route.hang[std::size_t(c.hang)].can,who,"hangs by a magnet nobody can make"); if (c.hang<0) continue; const auto& h=route.hang[std::size_t(c.hang)]; need(c.mps>=h.fromMps,who,"hangs before it is quick enough"); need(c.watts>=h.wattKg*(c.loadKg+.3*c.tareKg),who,"is held up for nothing");
                const hover::Ask a{c.loadKg+c.tareKg,c.mps,4,1.3,4,t.state.ground.air,g,c.drag,.0005,f.heightM}; const auto m=hover::magnets(t,c.hang,h,a); need(m.pressPa*2*m.shoes*m.shoeM*m.wideM>=a.kg*g*1.2,who,"falls off its beam"); need(m.gapM<.2 && m.beamM>0 && m.stemM>0,who,"a beam that is none"); if (argc>1) std::printf("%s: magnets %d at %.0f m/s\n",who.c_str(),c.hang,c.mps); }
            if (t.state.ground.air>.05) { hover::Ask a{700,20,3,1.3,2.6,t.state.ground.air,g,.1,.0005,f.heightM}; const auto s=hover::cushion(t,a); auto two=a; two.kg*=3; const auto h=hover::cushion(t,two); if (s.kind!=hover::Kind::Cushion) continue; ++cushions; need(std::fabs(s.pressPa*s.longM*s.wideM/(a.kg*g)-1)<.12,who,"a cushion that bears another weight"); need(s.wideM<=a.roomM+1e-9 && s.skirtM<=hover::kSteady*s.wideM+1e-9,who,"too broad or it tips over"); need(h.watts>s.watts && h.pressPa>s.pressPa,who,"three times as heavy for no more air"); need(s.flowM3s/(hover::kPi*s.fanM*s.fanM)<=hover::kFan*1.15,who,"a fan that howls"); } } }
    need(cushions>0 && fields>0,"all","nobody hovers"); std::puts(bad ? "hover: FAILED" : "hover: ok"); return bad ? 1 : 0;
}
