// How a carrier is put together out of what its people have come to, src/Rig.h: nobody has what they cannot make yet, it stops where it has to, and with what comes later the device changes. Run with a word to see all of it.
#include "../src/CartOf.h"
#include "Peoples.h"

#include <cstdio>
#include <string>

namespace ca=aiverse::genesis::cart; namespace go=aiverse::genesis::goods; namespace rg=aiverse::genesis::rig; namespace me=aiverse::genesis::mechanism; namespace er=aiverse::genesis::errand;

int main(int argc, char**) {
    int bad=0, halts=0, turns=0, shod=0, gives=0, runs=0; const auto need=[&](bool ok, const std::string& who, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",who.c_str(),what); } };
    for (const auto& q:peoples::all()) { const auto home=aiverse::genesis::phenomena::with(q.home,q.seed); const auto story=aiverse::genesis::choice::live(home,-10000,9000); const go::Years years(home,story,q.seed); go::Frame f; f.massKg=q.home.ground.bodyKg; f.heightM=1.7*std::cbrt(f.massKg/65); f.gravityG=q.home.ground.gravityG;
        for (double year=-6000;year<=4000;year+=1000) { const auto t=years.at(year); const auto can=me::can(t,f); for (int e:{0,2,3,4}) { const auto c=ca::cartOf(t,f,{20000,900,3.5,0,true},nullptr,er::Errand(e)); const auto& r=c.rig; if (!r.bearing.balls) continue; const std::string who=std::string(q.name)+" "+std::to_string(int(year))+", errand "+std::to_string(e); using me::Part;
            if (argc>1) std::printf("%-30s %5.0f kg %4.1f m/s: %s, %s, %s, %s, %s, %s\n",who.c_str(),c.loadKg,c.mps,rg::kRunsSaid[int(r.bearing.how)].en,rg::kShodSaid[int(r.tyre.how)].en,rg::kGivesSaid[int(r.spring.how)].en,rg::kHaltsSaid[int(r.brake.how)].en,rg::kTurnsSaid[int(r.steer.how)].en,rg::kDrivesSaid[int(r.drive.how)].en);
            halts|=1<<int(r.brake.how); turns|=1<<int(r.steer.how); shod|=1<<int(r.tyre.how); gives|=1<<int(r.spring.how); runs|=1<<int(r.bearing.how); using rg::Halts; using rg::Turns; using rg::Drives;
            need((r.brake.how!=Halts::Liquid && r.steer.how!=Turns::Liquid && r.drive.how!=Drives::Liquid && r.spring.how!=rg::Gives::Strut) || can.has(Part::Fluid),who,"a liquid nobody can hold"); need(r.brake.how!=Halts::Gas || can.has(Part::Gas),who,"a gas nobody can press"); need((r.brake.how!=Halts::Current && r.steer.how!=Turns::Current && r.drive.how!=Drives::Hub) || can.has(Part::Motor),who,"a motor nobody has"); need(r.drive.how!=Drives::Teeth || can.has(Part::Gear),who,"teeth nobody can cut"); need(r.bearing.how!=rg::Runs::Balls || can.fineM<=3e-6,who,"balls that are not round");
            need(r.brake.stops,who,"does not stop"); need(r.brake.how!=Halts::Nothing || !c.driven,who,"drives without a brake"); need(r.tyre.how==rg::Shod::Bare || (c.on!=ca::On::Rail && r.tyre.thickM<.5*c.wheelM),who,"a tyre on a rail, or no rim in it"); need((r.drive.how!=Drives::None)==c.driven,who,"a drive without a force"); need(c.on!=ca::On::Rail || r.steer.how==Turns::None,who,"steers on a rail"); need(r.brake.boreM<.2 && r.steer.boreM<.2 && r.spring.travelM<.5*std::max(c.wheelM,.2),who,"larger than its wheel"); } } }
    // The same carrier for the same people: with what a liquid gives taken away the brake is another one, and costs more.
    { const auto q=peoples::all().front(); const auto home=aiverse::genesis::phenomena::with(q.home,q.seed); const auto story=aiverse::genesis::choice::live(home,-10000,9000); const go::Years years(home,story,q.seed); const auto t=years.at(2000); go::Frame f; auto can=me::can(t,f); rg::Ask a; a.kg=12000; a.mps=8; a.stopM=15; a.watts=20000; a.radiusM=.5; const auto with=rg::seek(t,can,a); can.parts[std::size_t(me::Part::Fluid)].no=me::No::Learn; const auto without=rg::seek(t,can,a); can.parts[std::size_t(me::Part::Gas)].no=me::No::Learn; const auto bare=rg::seek(t,can,a);
      need(with.brake.how==rg::Halts::Liquid && without.brake.how!=rg::Halts::Liquid,"a heavy one","a liquid makes no difference"); need(with.work<without.work && without.work<=bare.work,"a heavy one","knowing more costs more"); need(with.brake.stops && (!bare.brake.stops || bare.brake.pushN>0) && with.brake.boreM>0,"a heavy one","numbers"); }
    const auto many=[](int set) { return (set&(set-1))!=0; }; need(many(halts) && many(turns) && many(shod) && many(gives) && many(runs),"all","always the same device");
    if (argc<2) std::puts(bad ? "rig: FAILED" : "rig: ok"); return bad ? 1 : 0;
}
