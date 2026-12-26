// Peoples whose world is not ground under air (src/Abodes.h, src/Minds.h, src/MindBody.h): places of the solar system give what is known of them, and
// the bodies they raise are whole, stand on their ground and can feel and speak in the way their place allows.
#include "../src/Bestiary.h"
#include <cstdio>
using namespace aiverse::genesis; using minds::Home; using minds::Speech;
static int failed=0;
#define CHECK(x) do { if (!(x)) { std::printf("line %d: %s\n",__LINE__,#x); ++failed; } } while (0)

int main() {
    using minds::World;
    { World w; w.kind=World::shell; w.heatWm2=.04; w.waterKm=100; const auto e=minds::underIce(w,.134,-171,1); CHECK(e.roof && e.iceKm>5 && e.iceKm<30 && e.bottomMPa>110 && e.bottomMPa<160); }      // Europa
    { World w; w.kind=World::shell; w.heatWm2=.1; w.waterKm=40; const auto e=minds::underIce(w,.0113,-198,1); CHECK(!e.roof && e.bottomMPa<10); }                                                        // Enceladus
    { World w; w.kind=World::giant; w.barK=165; w.mu=2.3; const auto j=minds::clouds(w,37); CHECK(j.lives && j.bar>4 && j.bar<12); const auto one=minds::bags(j.liftKg,30,1), four=minds::bags(j.liftKg,30,4); CHECK(one.radiusM>3 && one.radiusM<8 && four.radiusM<one.radiusM); }      // Jupiter

    const auto input=[](double g, double t, double bar, double o2, double sea, std::uint64_t seed) { bestiary::Input in; auto& e=in.planet.env; e.gravity_mg=std::llround(g*1000); e.temperature_C=std::llround(t); e.pressure_Pa=std::llround(bar*1e5); e.oxygen_permille=std::llround(o2*1000); e.light_permille=1200; e.ocean_permille=std::llround(sea*1000); e.rain_mm=700; e.carbon_ppm=400; in.planet.dayHours=24; in.seed=seed; in.who="test"; in.strange=true; in.airKg=1.2*bar; in.starK=5700; in.ageGyr=6; return in; };
    int peoples=0, tall=0, tiny=0;
    const auto meet=[&](const bestiary::Input& in) { const auto m=minds::look(in.planet,own::seed(in.seed,in.who),in.starK,in.ageGyr,in.airKg,{},in.world); if (!m.present) return m; ++peoples; { const auto f=minds::feels(m); for (double v:{f.see,f.hear,f.smell,f.touch,f.field}) CHECK(v>=0 && v<=1); CHECK((f.see>0)==(m.eyes>0) && (f.need>0)==(m.eyes>0)); CHECK(f.see+f.hear+f.smell+f.touch+f.field>.5); if (m.electric) CHECK(f.field>.5); if (!m.eyes) CHECK(f.hear>.5 || f.field>.5); }
        for (const auto& s:bestiary::kindredFor(in)) { const auto b=creature::make(s.genome); const double H=s.genome.trunk; double low=1e9; bool whole=!b.copies.empty() && !b.bones.empty() && b.bones.size()<=80; for (const auto& q:b.copies[0]) if (q.what<10) for (const auto& p:q.points) { whole&=std::fabs(p.p.x)+std::fabs(p.p.y)+std::fabs(p.p.z)<400; low=std::min(low,p.p.y/H); } for (double r:b.balls) whole&=r>0; CHECK(whole); CHECK(low>-.05); if (m.home==Home::land && !m.legs && m.lift<=0) CHECK(low<.08); break; }
        return m; };
    for (std::uint64_t k=1;k<=6;++k) {
        auto moon=input(.13,-170,.001,0,1,k*7919); moon.airKg=0; moon.world.kind=World::shell; moon.world.heatWm2=.04; moon.world.waterKm=100; const auto a=meet(moon); CHECK(a.present && a.home==Home::ice && a.roof && a.iceKm>5 && (a.speech==Speech::light || a.speech==Speech::current) && (a.speech==Speech::current)==(a.eyes==0));
        auto deep=moon; deep.planet.env.gravity_mg=11; deep.world.waterKm=40; const auto b=meet(deep); CHECK(b.present && b.home==Home::seabed && !b.roof);
        auto giant=input(2.5,-108,1,0,0,k*104729); giant.world.kind=World::giant; giant.world.barK=165; giant.world.mu=2.3; const auto c=meet(giant); CHECK(c.present && c.home==Home::clouds && c.bags>=1 && c.bagM>1 && c.pattern>0 && !c.legs);
        const auto light=meet(input(.2,18,.7,.3,.4,k*15485863)), heavy=meet(input(3,18,1.4,.18,.4,k*32452843)); tall+=light.present && light.heightM>2.5; tiny+=heavy.present && heavy.heightM<1; CHECK(!heavy.present || heavy.home!=Home::land || heavy.heightM<1.6);      // water carries those who live in it, whatever the pull
    }
    // Those who stand as we do and have wings can go from house to house through the air: the body lies forward, the legs trail behind.
    int winged=0; for (std::uint64_t k=1;k<=60 && winged<4;++k) { auto in=input(.35,20,2.5,.25,.4,k*49979687); in.strange=false; in.upright=true; for (const auto& s:bestiary::kindredFor(in)) { const auto b=creature::make(s.genome); const creature::Clip* fly=nullptr; int flights=0; for (const auto& c:b.clips) if (c.name=="Fly") { fly=&c; ++flights; } CHECK(flights==(s.genome.wings>0)); if (!fly) continue; winged+=s.genome.guise==creature::hominid::Man;
        const double H=s.genome.trunk; CHECK(fly->turns.size()==b.bones.size()); for (const auto& bone:fly->turns) for (const auto& q:bone) CHECK(std::fabs(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w-1)<1e-6); for (const auto& r:fly->root) CHECK(r.y>.25*H); } }
    CHECK(winged>=2);
    CHECK(tall>=2 && tiny>=3); std::printf("people bodies: %d peoples, %d tall at 0.2 g, %d tiny at 3 g, %d faults\n",peoples,tall,tiny,failed); return failed!=0;
}
