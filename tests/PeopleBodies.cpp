// Peoples whose world is not ground under air (src/Abodes.h, src/Minds.h, src/MindBody.h): places of the solar system give what is known of them, and
// the bodies they raise are whole, stand on their ground and can feel and speak in the way their place allows.
#include "../src/Bestiary.h"
#include <cstdio>
#include <set>
using namespace aiverse::genesis; using minds::Home; using minds::Speech;
static int failed=0;
#define CHECK(x) do { if (!(x)) { std::printf("line %d: %s\n",__LINE__,#x); ++failed; } } while (0)

int main() {
    using minds::World;
    { World w; w.kind=World::shell; w.heatWm2=.04; w.waterKm=100; const auto e=minds::underIce(w,.134,-171,1); CHECK(e.roof && e.iceKm>5 && e.iceKm<30 && e.bottomMPa>110 && e.bottomMPa<160); }      // Europa
    { World w; w.kind=World::shell; w.heatWm2=.1; w.waterKm=40; const auto e=minds::underIce(w,.0113,-198,1); CHECK(!e.roof && e.bottomMPa<10); }                                                        // Enceladus
    // Jupiter has the level and too little light at it: no bag that holds feeds a body with a brain. Twice the light and it can be; nothing of all that when no world with life is near, and dust that divides more slowly than it falls feeds nobody.
    { World w; w.kind=World::giant; w.barK=165; w.mu=2.3; const auto j=minds::clouds(w,37); CHECK(j.level && j.bar>4 && j.bar<12); const auto one=minds::bags(j.liftKg,30,1), four=minds::bags(j.liftKg,30,4); CHECK(one.radiusM>3 && one.radiusM<12 && four.radiusM<one.radiusM); using No=minds::Living::No;
        CHECK(minds::living(w,37,2.53).no==No::Light); w.barK=211; w.mu=2.42; const auto l=minds::living(w,74,1.43); CHECK(l.lives && l.gotW>=l.needW && l.pullMPa<=1 && l.helium<.14 && l.warmer<3 && l.siftDays<30 && l.massKg<=4.19*l.radiusM*l.radiusM*l.radiusM*l.liftKg*1.001); CHECK(l.houses && l.drives && l.town>500 && l.town<20000 && l.wattsEach<1000);
        CHECK(minds::living(w,37,1.43).wattsEach<l.wattsEach || !minds::living(w,37,1.43).lives); CHECK(minds::living(w,2,1.43).no==No::Falls); auto far=w; far.seeds=false; CHECK(minds::living(far,74,1.43).no==No::Seed); far=w; far.bar=1e6; CHECK(minds::living(far,74,1.43).no==No::Level); }

    // Under the ice hydrogen of the springs is all there is. Oxygen stays in a deep ocean over a cool floor and in none that is shallow; a shallow one feeds hamlets, never enough hands for a ship.
    // Enceladus feeds too few to last; over Europa what there is lies too thin; with ten times its heat and enough oxygen from above they can gather it.
    { World w; w.kind=World::shell; w.waterKm=5.35; using V=minds::VentLiving; auto ice=minds::underIce(w,.52,-83,1); const auto l=minds::ventLiving(w,ice,.62); CHECK(l.lives && !l.oxygen && l.drives && !l.ships && l.town>=50 && l.town<=500 && l.people<2e5 && l.fields>100 && l.wheelM2>100 && l.wattsEach<200); CHECK(minds::ventLiving(w,ice,.62,400).town<l.town); auto open=minds::ventLiving(w,ice,.62,60,true); CHECK(open.oxygen && open.town>5*l.town);
        w.heatWm2=.1; w.waterKm=40; ice=minds::underIce(w,.0113,-198,1); CHECK(minds::ventLiving(w,ice,.04).no==V::No::Food); w.heatWm2=.04; w.waterKm=100; ice=minds::underIce(w,.134,-171,1); CHECK(minds::oxygenUnderIce(w,ice) && minds::ventLiving(w,ice,.245).no==V::No::Thin); w.heatWm2=.5; w.fallsMol=.002; ice=minds::underIce(w,.134,-171,1); const auto roof=minds::ventLiving(w,ice,.245); CHECK(ice.roof && roof.lives && roof.oxygen && !roof.gardens);
        CHECK(std::fabs(minds::radiusByPull(.134)/.245-1)<.1 && std::fabs(minds::radiusByPull(1)-1)<1e-9); }

    const auto input=[](double g, double t, double bar, double o2, double sea, std::uint64_t seed) { bestiary::Input in; auto& e=in.planet.env; e.gravity_mg=std::llround(g*1000); e.temperature_C=std::llround(t); e.pressure_Pa=std::llround(bar*1e5); e.oxygen_permille=std::llround(o2*1000); e.light_permille=1200; e.ocean_permille=std::llround(sea*1000); e.rain_mm=700; e.carbon_ppm=400; in.planet.dayHours=24; in.seed=seed; in.who="test"; in.strange=true; in.airKg=1.2*bar; in.starK=5700; in.ageGyr=6; return in; };
    int peoples=0, tall=0, tiny=0;
    const auto meet=[&](const bestiary::Input& in) { const auto m=minds::look(in.planet,own::seed(in.seed,in.who),in.starK,in.ageGyr,in.airKg,{},in.world); if (!m.present) return m; ++peoples; { const auto f=minds::feels(m); for (double v:{f.see,f.hear,f.smell,f.touch,f.field}) CHECK(v>=0 && v<=1); CHECK((f.see>0)==(m.eyes>0) && (f.need>0)==(m.eyes>0)); CHECK(f.see+f.hear+f.smell+f.touch+f.field>.5); if (m.electric) CHECK(f.field>.5); if (!m.eyes) CHECK(f.hear>.5 || f.field>.5); }
        for (const auto& s:bestiary::kindredFor(in)) { const auto b=creature::make(s.genome); const double H=s.genome.trunk; double low=1e9; bool whole=!b.copies.empty() && !b.bones.empty() && b.bones.size()<=80; for (const auto& q:b.copies[0]) if (q.what<10) for (const auto& p:q.points) { whole&=std::fabs(p.p.x)+std::fabs(p.p.y)+std::fabs(p.p.z)<400; low=std::min(low,p.p.y/H); } for (double r:b.balls) whole&=r>0; CHECK(whole); CHECK(low>-.05); if (m.home==Home::land && !m.legs && m.lift<=0) CHECK(low<.08); break; }
        return m; };
    for (std::uint64_t k=1;k<=6;++k) {
        auto moon=input(.13,-170,.001,0,1,k*7919); moon.airKg=0; moon.world.kind=World::shell; moon.world.heatWm2=.5; moon.world.fallsMol=.002; moon.world.waterKm=100; const auto a=meet(moon); CHECK(a.present && a.home==Home::ice && a.roof && a.iceKm>.5 && (a.speech==Speech::light || a.speech==Speech::current) && (a.speech==Speech::current)==(a.eyes==0));
        auto deep=moon; deep.planet.env.gravity_mg=520; deep.planet.env.temperature_C=-83; deep.world.waterKm=5; deep.world.heatWm2=deep.world.fallsMol=0; const auto b=meet(deep); CHECK(b.present && b.home==Home::seabed && !b.roof); deep.planet.env.gravity_mg=11; deep.world.waterKm=40; deep.world.heatWm2=.1; deep.world.fallsMol=0; CHECK(!minds::look(deep.planet,own::seed(deep.seed,deep.who),deep.starK,deep.ageGyr,deep.airKg,{},deep.world).present);
        auto giant=input(2.5,-108,1,0,0,k*104729); giant.world.kind=World::giant; giant.world.barK=165; giant.world.mu=2.3; const auto c=meet(giant); CHECK(c.present && c.home==Home::clouds && c.bags>=1 && c.bagM>1 && c.pattern>0 && !c.legs);
        const auto light=meet(input(.2,18,.7,.3,.4,k*15485863)), heavy=meet(input(3,18,1.4,.18,.4,k*32452843)); tall+=light.present && light.heightM>2.5; tiny+=heavy.present && heavy.heightM<1; CHECK(!heavy.present || heavy.home!=Home::land || heavy.heightM<1.6);      // water carries those who live in it, whatever the pull
    }
    // Those who stand as we do and have wings can go from house to house through the air: the body lies forward, the legs trail behind.
    int winged=0; for (std::uint64_t k=1;k<=60 && winged<4;++k) { auto in=input(.35,20,2.5,.25,.4,k*49979687); in.strange=false; in.upright=true; for (const auto& s:bestiary::kindredFor(in)) { const auto b=creature::make(s.genome); const creature::Clip* fly=nullptr; int flights=0; for (const auto& c:b.clips) if (c.name=="Fly") { fly=&c; ++flights; } CHECK(flights==(s.genome.wings>0)); if (!fly) continue; winged+=s.genome.guise==creature::hominid::Man;
        const double H=s.genome.trunk; CHECK(fly->turns.size()==b.bones.size()); for (const auto& bone:fly->turns) for (const auto& q:bone) CHECK(std::fabs(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w-1)<1e-6); for (const auto& r:fly->root) CHECK(r.y>.25*H); } }
    CHECK(winged>=2);
    // Hot, dark and under nine bars, where the beasts are built in a ring: no eyes, a crust of slabs that shares the whole body, slits it hears with, limbs all alike, and a gait that sinks on every footfall.
    minds::Forebear beast; beast.kind=minds::Forebear::radial; beast.legs=5; beast.eyes=0; const std::vector<minds::Forebear> ringed(6,beast);
    int stone=0, blind=0; for (std::uint64_t k=1;k<=200 && stone<3;++k) { auto in=input(1.45,58,9,.025,.28,k*104729); in.planet.env.light_permille=60; in.airKg=7.6; const auto seed=own::seed(in.seed,in.who); const auto m=minds::look(in.planet,seed,in.starK,in.ageGyr,in.airKg,ringed,in.world); if (!m.present || !(m.rock>0 && m.alike && m.axis==0)) continue; if (stone==2 && !blind && m.eyes>0) continue;
        const auto s=bestiary::strangeOf(in,m,upright::look(in.planet,seed,in.starK,in.ageGyr,in.airKg),creature::hominid::Man); ++stone; blind+=m.eyes==0; CHECK(m.legs+m.arms>=5);
        const auto b=creature::make(s.genome); const double H=s.genome.trunk; std::set<int> slabs; int slits=0; double low=1e9; for (const auto& q:b.copies.front()) { slits+=q.limb==creature::hominid::kDrum; if (q.limb<creature::hominid::kStone || q.limb>=creature::hominid::kStone+1000) continue; slabs.insert(q.limb); for (const auto& p:q.points) low=std::min(low,p.p.y); }
        CHECK(slabs.size()>60 && (m.eyes>0 || slits>=4) && low>-.03*H && low<.03*H);
        for (const auto& c:b.clips) { CHECK(c.turns.size()==b.bones.size()); for (const auto& bone:c.turns) for (const auto& q:bone) CHECK(std::fabs(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w-1)<1e-6);
            if (c.name=="Walk") { double lo=1e9, hi=-1e9; for (const auto& r:c.root) { lo=std::min(lo,r.y); hi=std::max(hi,r.y); } CHECK(hi-lo>.004*H && hi-lo<.12*H); } } }
    CHECK(stone==3 && blind>=1);
    // Those with a shell: rings round the body and a tube to every segment of a limb, all bound to bones, none of them a point at rest under the ground.
    int shelled=0; for (std::uint64_t k=1;k<=200 && shelled<3;++k) { auto in=input(1.1,20,1.5,.24,.4,k*15485863); const auto seed=own::seed(in.seed,in.who); minds::Forebear crab; crab.kind=minds::Forebear::walker; crab.legs=8; crab.hard=true; const auto m=minds::look(in.planet,seed,in.starK,in.ageGyr,in.airKg,std::vector<minds::Forebear>(6,crab),in.world); if (!m.present || m.legKind!=3 || m.rock>0 || m.glass>0 || m.swarm>1) continue;
        const auto s=bestiary::strangeOf(in,m,upright::look(in.planet,seed,in.starK,in.ageGyr,in.airKg),creature::hominid::Man); ++shelled; const auto b=creature::make(s.genome); const double H=s.genome.trunk; int rings=0, tubes=0; double low=1e9; for (const auto& q:b.copies.front()) { if (q.limb<creature::hominid::kMail || q.limb>creature::hominid::kMail+9) continue; rings+=q.limb==creature::hominid::kMail; tubes+=q.limb>=creature::hominid::kMail+2 && q.limb<=creature::hominid::kMail+4; for (const auto& p:q.points) { low=std::min(low,p.p.y); CHECK(std::isfinite(p.p.x+p.p.y+p.p.z)); } } CHECK(rings==1 && tubes==3*m.legs && low>-.02*H); }
    CHECK(shelled==3);
    CHECK(tall>=2 && tiny>=3); std::printf("people bodies: %d peoples, %d tall at 0.2 g, %d tiny at 3 g, %d faults\n",peoples,tall,tiny,failed); return failed!=0;
}
