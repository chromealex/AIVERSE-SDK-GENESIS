// How planets turn (src/Spin.h) and what a day does to a place (src/Daily.h), against what is measured. Nothing in either header was fitted to
// the planets but where it says GIVEN. The swings of the air at stations are climate normals, set down by hand and rounded: the bounds are wide.
#include "Biome.h"
#include "Spin.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace aiverse::genesis;
namespace {
int bad=0; bool tell=false;
void within(const std::string& what, double v, double lo, double hi) { if (!(v>=lo && v<=hi)) { ++bad; std::printf("FAIL %s: %g, not %g to %g\n",what.c_str(),v,lo,hi); } else if (tell) std::printf("%s: %.4g (%g to %g)\n",what.c_str(),v,lo,hi); }
void check(bool ok, const std::string& what) { if (!ok) { ++bad; std::printf("FAIL %s\n",what.c_str()); } }
spin::World world(double au, double mass, double radius, double e=0) { spin::World w; w.semiM=au*spin::kAU; w.massKg=mass*spin::kEarthKg; w.radiusM=radius*spin::kEarthM; w.eccentricity=e; return w; }
struct Many { std::vector<double> day, tilt, lean, born, moon; int state[4]{}; double at(std::vector<double> v, double q) const { std::sort(v.begin(),v.end()); return v[std::size_t(q*double(v.size()-1))]; } };
Many many(spin::World w) { Many m; for (int i=1;i<=4000;++i) { w.seed=std::uint64_t(i); const auto s=spin::of(w); m.day.push_back(s.dayHours); m.tilt.push_back(s.tiltDeg); m.lean.push_back(s.bornTilt); m.born.push_back(s.bornHours); m.moon.push_back(s.moonKg); ++m.state[int(s.state)]; } return m; }
daily::Place place(double lat, double lean, double C, double rain, double cloud) { daily::Place p; p.latDeg=lat; p.leanDeg=lean; p.meanC=C; p.rainMm=rain; p.cloud=cloud; return p; }
}

int main(int argc, char**) {
    tell=argc>1;
    // The Earth: five hours at birth, as its moon asks, make our day; and five hours lie within what blows leave.
    auto earth=world(1,1,1); earth.moonKg=7.342e22; earth.bornHours=5.1; auto s=spin::of(earth); within("day of the Earth, h",s.dayHours,21,28); within("way of the Moon, 1000 km",s.moonM/1e6,350,420); check(s.state==spin::State::Free,"the Earth is locked");
    earth.moonKg=-1; earth.bornHours=0; { const auto a=many(earth); within("share of Earths with a moon of half of ours or more",double(std::count_if(a.moon.begin(),a.moon.end(),[](double kg) { return kg>.5*7.342e22; }))/4000,1./45,1./4); }
    earth.moonKg=7.342e22; const auto e=many(earth); within("shortest tenth of days at the birth of an Earth, h",e.at(e.born,.1),2.2,5.1); within("longest tenth, h",e.at(e.born,.9),60,150);
    // Any lean is as likely: half of them backwards, a quarter within 60 degrees of upright.
    within("share of planets that turn backwards",double(std::count_if(e.lean.begin(),e.lean.end(),[](double t) { return t>90; }))/4000,.45,.55); within("lean that a quarter stays under",e.at(e.lean,.25),57,63);
    // Mars, which no moon has slowed: 24.6 h is an ordinary day for it.
    auto mars=world(1.524,.1074,.532,.093); mars.moonKg=0; mars.airPa=610; mars.fluxWm2=590; const auto m=many(mars); within("a quarter of the days of Mars are shorter than, h",m.at(m.day,.25),2,24.6); within("three quarters, h",m.at(m.day,.75),24.6,150);
    // Venus: from a slow start its air holds it, backwards if it was born so. Measured: 116.75 days from noon to noon.
    auto venus=world(.7233,.815,.9499); venus.moonKg=0; venus.airPa=92e5; venus.fluxWm2=2610; venus.lit=.026; venus.bornHours=70; venus.bornTilt=120; s=spin::of(venus); check(s.state==spin::State::Air && s.tiltDeg>90,"Venus does not turn backwards under its air"); within("day of Venus, days",s.dayHours/24,85,170);
    venus.airPa=0; check(spin::of(venus).state==spin::State::Locked,"Venus without air is not locked");
    // Mercury at the eccentricity it has had for much of its life (Correia & Laskar 2004): three turns in two years; 176 days from noon to noon.
    auto mercury=world(.3871,.0553,.383,.3); mercury.moonKg=0; s=spin::of(mercury); check(s.state==spin::State::ThreeTwo,"Mercury does not turn thrice in two years"); within("day of Mercury, days",s.dayHours/24,174,178);
    // Close to a small star everything stops, whatever the blows left; its day is its year.
    auto near=world(.02925,.692,.92); near.starKg=.0898*spin::kSunKg; near.ageGyr=7.6; near.airPa=1e5; near.fluxWm2=880; const auto t=many(near); check(t.state[int(spin::State::Locked)]==4000,"TRAPPIST-1e turns"); within("day of TRAPPIST-1e, days",t.day[0]/24,6,6.2); within("its lean",t.tilt[0],0,0);
    { near.seed=5; const auto a=spin::of(near), b=spin::of(near); check(a.dayHours==b.dayHours && a.bornTilt==b.bornTilt,"the same seed, another planet"); }

    // Day against night, K, in the air at the height of a body.
    struct Station { const char* name; daily::Place at; double seen; }; const Station all[]{{"In Salah",place(27,0,26,15,.15),15},{"Phoenix",place(33,0,24,180,.3),14},{"Manaus",place(-3,0,27,2300,.65),8.5},{"London",place(51,0,11,600,.65),7.5},{"Delhi",place(28,0,25,780,.35),12},{"Nairobi",place(-1,0,18,900,.55),12},{"Moscow in July",place(55,21,19,690,.55),10}};
    double off=0; for (const auto& q:all) { const double v=daily::swing(q.at).air; within(std::string(q.name)+", K",v,q.seen*.7,q.seen*1.3); off+=std::fabs(v-q.seen)/q.seen/std::size(all); } within("mean miss at the stations",off,0,.22);
    auto sea=place(20,0,26,1000,.5); sea.sea=true; within("open sea, K",daily::swing(sea).air,.05,1);
    auto dry=place(22,20,-55,0,0); dry.flux=.43; dry.gravityG=.379; dry.airPa=750; dry.molar=.0434; dry.windMps=6; dry.dayHours=24.66; dry.radiusM=3.39e6; const auto viking=daily::swing(dry); within("ground at Viking 1, K",viking.ground,75,105); within("air at Viking 1 (50 seen), K",viking.air,33,60);
    auto moon=place(0,0,-60,0,0); moon.airPa=0; moon.gravityG=.165; moon.dayHours=708.7; moon.radiusM=1.737e6; within("ground of the Moon (290 seen), K",daily::swing(moon).ground,250,330);
    auto deep=place(0,0,464,0,1); deep.flux=1.91; deep.gravityG=.905; deep.airPa=92e5; deep.molar=.0434; deep.windMps=.5; deep.dayHours=2802; deep.radiusM=6.05e6; within("Venus, K",daily::swing(deep).air,0,2);
    auto still=place(30,0,15,900,.5); still.locked=true; check(daily::swing(still).air==0,"a locked planet has a day"); still.locked=false; double last=0; for (double h:{3.,6.,12.,24.,48.,200.}) { still.dayHours=h; const double v=daily::swing(still).air; check(v>last,"a longer day that swings less"); last=v; }
    // Years: a desert's rain differs from year to year by as much as there is of it, that of England by a seventh.
    within("spread of rain at In Salah",daily::rains(all[0].at).varies,.8,1.6); within("Phoenix",daily::rains(all[1].at).varies,.28,.45); within("London",daily::rains(all[3].at).varies,.12,.2); check(daily::rains(all[0].at).drought>10*daily::rains(all[1].at).drought/2,"no more droughts in a desert");

    // The year of a place: the seasons follow the lean, a locked planet has none.
    biome::Planet home; within("season at 45 degrees, half of the way, K",biome::placeYear(home,45,11,700).seasonK,8,15); within("at the equator",biome::placeYear(home,0,26,2000).seasonK,0,4); home.tiltTenths=0; home.eccentricityPermille=0; within("upright",biome::placeYear(home,45,11,700).seasonK,0,.1); home.env.locked=1; const auto stuck=biome::placeYear(home,45,11,700); within("locked, day",stuck.dayK,0,0); within("locked, season",stuck.seasonK,0,.1);
    std::printf(bad ? "%d failed\n" : "turning: all held\n",bad); return bad ? 1 : 0;
}
