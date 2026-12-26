// What carries the loads of a settlement, src/CartOf.h: it has room in the street, stops among those who walk, and nobody has more than he has come to. Run with a word to see all of it.
#include "../src/CartOf.h"
#include "Peoples.h"

#include <cstdio>
#include <string>

namespace ca=aiverse::genesis::cart; namespace go=aiverse::genesis::goods; namespace cr=aiverse::genesis::carriage; namespace na=aiverse::genesis::nation;

int main(int argc, char**) {
    int bad=0, backs=0, beasts=0, driven=0, hung=0, seated=0, cuts=0; const auto need=[&](bool ok, const std::string& who, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",who.c_str(),what); } };
    for (const auto& q:peoples::all()) { const auto home=aiverse::genesis::phenomena::with(q.home,q.seed); const auto story=aiverse::genesis::choice::live(home,-10000,9000); const go::Years years(home,story,q.seed); go::Frame f; f.massKg=q.home.ground.bodyKg; f.heightM=1.7*std::cbrt(f.massKg/65); f.gravityG=q.home.ground.gravityG; const double g=f.gravityG*9.81;
        for (double year=-9000;year<=8000;year+=1000) { const auto t=years.at(year); const ca::Streets village{300,120,2}, town{20000,900,3.5,0,true}; double had=0; for (const auto& s:{village,town}) {
            cr::Carrier by; const auto c=ca::cartOf(t,f,s,&by); const std::string who=std::string(q.name)+" "+std::to_string(int(year))+(s.people>1000 ? ", town" : ", village"); if (argc>1) std::printf("%-28s knows %4.1f: %5.0f kg in %.2f x %.2f m at %.1f m/s, %.1f under way, %s\n",who.c_str(),t.craft(),c.loadKg,c.longM,c.wideM,c.mps,c.many,cr::told(by,false).c_str());
            need(c.known && c.id>0,who,"nothing carries"); backs+=c.on==ca::On::Backs; beasts+=c.beasts>0; driven+=c.driven; if (c.on==ca::On::Backs) continue;
            need(c.beasts || c.wideM*2<=s.wideM,who,"two of them do not pass in the street"); need((c.on!=ca::On::Ground && c.on!=ca::On::Rail) || c.mps*c.mps<=2*ca::kBrakes*g*2*s.wideM+1e-9,who,"does not stop among those who walk");
            need(c.driven || c.crew>0,who,"goes by itself"); need(!c.driven || t.craft()>=5,who,"a force nobody has"); need(c.beasts==0 || c.mps<=2.2,who,"a beast that runs all day"); need((c.wheels>0)==(c.wheelM>0) && c.wheelM<c.wideM,who,"wheels"); need(c.many>0 && std::isfinite(c.many+c.tareKg+c.watts),who,"numbers"); need(c.tonsYear>had,who,"a town moves less than a village"); had=c.tonsYear;
            if (c.on==ca::On::Thread) need(c.cabin.known,who,"a thread without a cabin"); }
            // The form of a cabin, whether or not a thread is what they take: of whatever they have in that year.
            namespace cb=aiverse::genesis::cabin; int cord=-1; for (const auto m:{go::Make::Iron,go::Make::Thread}) if (t.of(m).price>0) cord=int(m); if (cord<0) continue; const std::string who=std::string(q.name)+" "+std::to_string(int(year))+", cabin"; const cb::Ask a{t.craft()<9 ? 300. : 1000.,5,1.47,3.5,20000,.001,400,go::Make(cord)}; const auto b=cb::seek(t,f,a); if (!b.known) continue; ++hung; cuts|=1<<int(b.bend); const auto& skin=t.stuff[std::size_t(b.hull)]; const auto& rope=t.stuff[std::size_t(cord)];
            need(skin.price>0 && t.stuff[std::size_t(b.frame)].price>0,who,"of what they do not have"); need(!cb::kWays[std::size_t(b.frame)].limp,who,"ribs of cloth"); need(cb::detail::cut(b.bend).fills*b.longM*b.wideM*b.highM>=a.loadKg/400*.999,who,"the load does not fit"); need(b.highM<=1.2*f.heightM+1e-9,who,"nobody reaches the top of the load");
            need(b.skinM>=cb::kWays[std::size_t(b.hull)].least && b.ribs>=2 && b.kg>0 && b.kg<a.loadKg,who,"too thin or too heavy"); need(b.doorM<b.longM,who,"a door longer than the cabin");
            { const double sag=b.sagM/b.gapM, area=3.14159*b.ropeM*b.ropeM, pull=(a.loadKg+b.kg)*g/(4*sag)+area*rope.dense*g*b.gapM/(8*sag); need(pull/area<=rope.pa/2,who,"the thread breaks under one cabin"); }
            // With people in it: their heads stay under the roof, and every row has room for its legs.
            cb::Ask with=a; with.loadKg=4*1.15*f.massKg; with.wideM=2.4; with.streetM=30; with.riders=4; with.stands=true; const auto r=cb::seek(t,f,with); if (r.known) { ++seated; const double abreast=r.wideM>.8*f.heightM ? 2 : 1; need(r.highM>=.98*f.heightM-1e-9,who,"heads through the roof"); need(r.longM>=std::ceil(4/abreast)*.6*f.heightM-1e-9,who,"no room for the legs"); } } }
    need(seated>0,"cabins","nobody can ride in one"); need(hung>0 && (cuts&(cuts-1)),"cabins","all of one form");
    need(backs>0 && beasts>0 && driven>0,"all","always the same");
    if (argc<2) std::puts(bad ? "cart: FAILED" : "cart: ok"); return bad ? 1 : 0;
}
