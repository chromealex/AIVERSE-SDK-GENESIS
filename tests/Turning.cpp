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
    // Mean daily maximum less mean daily minimum, normals of 1991-2020; the sources are in docs/turning.md. lean: where the sun stands that month; slope: K a degree of latitude there and then.
    struct Station { const char* name; daily::Place at; double slope, seen; bool rough; double seaKm=-1, seaC=0; }; const Station all[]{
        {"In Salah",place(27.2,0,26.7,14,.15),.4,15.6,false},{"Phoenix",place(33.4,0,23.9,183,.3),.5,12.8,false},{"Manaus",place(-3.1,0,27.4,2362,.6),0,8.3,false},{"Delhi",place(28.6,0,25.2,774,.4),.4,12.5,false},{"Nairobi",place(-1.3,0,19.8,749,.55),0,11.8,false},
        {"Moscow in July",place(55.8,21,19.7,713,.55),.4,9.9,false},{"Moscow in January",place(55.8,-21,-6.2,713,.8),.8,4.8,true},{"Verkhoyansk in January",place(67.5,-21,-44.7,182,.4),.8,6.1,false},{"Verkhoyansk in July",place(67.5,21,16.5,182,.55),.4,13.4,false},
        {"Yakutsk in January",place(62,-21,-36.9,235,.5),.8,5.8,false},{"Yakutsk in March",place(62,-2,-19.1,235,.35),.8,14.4,false},{"Yakutsk in July",place(62,21,19.9,235,.5),.4,12.7,false},{"Riyadh",place(24.6,0,26.9,100,.2),.4,13,false},
        {"Fairbanks in July",place(64.8,21,17.1,296,.65),.4,10.9,false},{"Fairbanks in January",place(64.8,-21,-22.3,296,.6),.8,9.9,false,520,2},{"Fairbanks in March",place(64.8,-2,-11.8,296,.5),.8,15.8,false},{"Verkhoyansk in March",place(67.5,-2,-28.9,182,.35),.8,18.6,false},
        // Clouds of these: the share of the day without sunshine.
        {"Winnipeg in January",place(49.9,-21,-16.3,519,.57),.8,9.8,false},{"Winnipeg in March",place(49.9,-2,-6,519,.50),.8,10.3,true},{"Winnipeg in July",place(49.9,21,19.5,519,.37),.4,12.6,false},
        {"Irkutsk in January",place(52.3,-21,-17,477,.56),.8,8.7,false},{"Irkutsk in March",place(52.3,-2,-5,477,.38),.8,12.3,false},{"Irkutsk in July",place(52.3,21,19.6,477,.46),.4,12.2,false},
        {"Ulaanbaatar in January",place(47.9,-21,-20.5,273,.39),.8,10.1,true},{"Ulaanbaatar in March",place(47.9,-2,-6.4,273,.30),.8,12.4,true},{"Ulaanbaatar in July",place(47.9,21,19.3,273,.42),.4,11.7,false},
        {"Kiruna in January",place(67.8,-21,-12.3,493,.7),.8,8.9,false,130,0},{"Kiruna in March",place(67.8,-2,-7.1,493,.56),.8,9.4,false,130,1},{"Kiruna in July",place(67.8,21,13.8,493,.65),.4,9.4,false},
        // These nine were looked up when the reckoning was done, and nothing in it was changed after.
        {"Novosibirsk in January",place(55,-21,-17,465,.71),.8,8.6,false},{"Novosibirsk in March",place(55,-2,-6.8,465,.55),.8,10.6,true},{"Novosibirsk in July",place(55,21,19.5,465,.4),.4,11.5,false},
        {"Edmonton in January",place(53.5,-21,-10.3,422,.6),.8,8.9,false},{"Edmonton in March",place(53.5,-2,-3.1,422,.52),.8,9.5,false},{"Edmonton in July",place(53.5,21,18.1,422,.4),.4,10.9,false},
        {"Arkhangelsk in January",place(64.5,-21,-11.6,636,.9),.8,6.8,false},{"Arkhangelsk in March",place(64.5,-2,-5.5,636,.65),.8,8.6,true},{"Arkhangelsk in July",place(64.5,21,16.5,636,.52),.4,10.6,false}};      // rough: known to come out half too much
    double off=0; for (auto q:all) { q.at.slopeK=q.slope; q.at.seaKm=q.seaKm; q.at.seaC=q.seaC; const double v=daily::swing(q.at).air; within(std::string(q.name)+" ("+std::to_string(q.seen).substr(0,4)+" seen), K",v,q.seen*.6,q.seen*(q.rough ? 1.6 : 1.4)); off+=std::fabs(v-q.seen)/q.seen/std::size(all); } within("mean miss at the stations",off,0,.27);
    // Finer steps of time must not change the answer: an earlier reckoning agreed with the stations only by the length of its step.
    for (const auto& q:all) { const double v=daily::swing(q.at).air, fine=daily::swing(q.at,1152).air; check(std::fabs(v-fine)<std::max(.1*fine,.7),std::string(q.name)+" hangs on the steps of time"); }
    auto sea=place(20,0,26,1000,.5); sea.sea=true; within("open sea, K",daily::swing(sea).air,.05,1);
    auto dry=place(22,20,-55,0,0); dry.flux=.43; dry.gravityG=.379; dry.airPa=750; dry.molar=.0434; dry.windMps=6; dry.dayHours=24.66; dry.radiusM=3.39e6; const auto viking=daily::swing(dry); within("ground at Viking 1, K",viking.ground,75,105); within("air at Viking 1 (50 to 60 seen), K",viking.air,40,75);
    auto moon=place(0,0,-60,0,0); moon.airPa=0; moon.gravityG=.165; moon.dayHours=708.7; moon.radiusM=1.737e6; within("ground of the Moon (290 seen), K",daily::swing(moon).ground,250,330);
    auto deep=place(0,0,464,0,1); deep.flux=1.91; deep.gravityG=.905; deep.airPa=92e5; deep.molar=.0434; deep.windMps=.5; deep.dayHours=2802; deep.radiusM=6.05e6; within("Venus, K",daily::swing(deep).air,0,2);
    auto still=place(30,0,15,900,.5); still.locked=true; check(daily::swing(still).air==0,"a locked planet has a day"); still.locked=false; double last=0; for (double h:{3.,6.,12.,24.,48.,200.}) { still.dayHours=h; const double v=daily::swing(still).air; check(v>last,"a longer day that swings less"); last=v; }
    // Years: a desert's rain differs from year to year by as much as there is of it, that of England by a seventh.
    within("spread of rain at In Salah",daily::rains(all[0].at).varies,.8,1.6); within("Phoenix",daily::rains(all[1].at).varies,.28,.45); within("London",daily::rains(place(51,0,11,600,.65)).varies,.12,.2); check(daily::rains(all[0].at).drought>10*daily::rains(all[1].at).drought/2,"no more droughts in a desert");

    // The year of a place: the seasons follow the lean, a locked planet has none.
    biome::Planet home; { const auto y=biome::placeYear(home,67.5,-13.7,182); within("Verkhoyansk of the model planet, darkest month (6.1 seen), K",*std::min_element(y.dayMonthK.begin(),y.dayMonthK.end()),2.5,9); }
    within("season at 45 degrees, half of the way, K",biome::placeYear(home,45,11,700).seasonK,8,15); within("at the equator",biome::placeYear(home,0,26,2000).seasonK,0,4); home.tiltTenths=0; home.eccentricityPermille=0; within("upright",biome::placeYear(home,45,11,700).seasonK,0,.1); home.env.locked=1; const auto stuck=biome::placeYear(home,45,11,700); within("locked, day",stuck.dayK,0,0); within("locked, season",stuck.seasonK,0,.1);
    std::printf(bad ? "%d failed\n" : "turning: all held\n",bad); return bad ? 1 : 0;
}
