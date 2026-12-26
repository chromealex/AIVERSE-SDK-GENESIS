#pragma once
// GENESIS, a people of many bodies that decide as one (docs/hive.md): what physics lets such a people be, and what it does not. No engine, no renderer, no chance.
//
//   const auto l=hive::limits({gravityG, fluxEarth, starK, radiusKm, land});      // l.people, l.fullYears, l.towerMPa, l.cityS, l.planetH, l.oneMind, ...
//   const auto h=hive::hall({people, lieM2, hoursW});                             // h.heads, h.halfM, h.hours: the hall that is worth its price
//
// The mind itself is an invention. What is counted here is right to a factor of some: how many can be fed, how high a grown tower stands, how fast a word goes round and how
// much of a mind fits into it, what a kilogram brought from another star costs. The numbers of life are those of Earth.
#include "DetMath.h"
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::hive {
struct Place { double gravityG=1, fluxEarth=1, starK=5772, radiusKm=6371, land=.3; };      // land: share that is dry
/// How such a people decides, in the words of choice::Folk (src/Choice.h): it waits longer than any one of them lives, puts most of what is left into what comes next, and ease does not calm it.
struct Temper { double patience=70, saves=.60, births=.030, calms=.03, enough=1e5; };

struct Limits {
    double usable=0;                      // share of the light of the star that leaves can use, 0..1
    double foodW=0, people=0, fullYears=0;     // W of food off all the land at best; how many that feeds; years to get there from a hundred million
    double towerMPa=0, towerMost=0;       // stress at the foot of a tower of 1500 m; metres of one that bone would carry with a third of its strength to spare
    double sapM=0;                        // metres to which one pull lifts water: higher it goes by steps, with pumps
    double wordBits=0, brainBits=0;       // bits a second from crest to crest; between the halves of one brain
    double cityS=0, planetH=0;            // seconds for a word across a city of 15 km; hours round half the planet, from eye to eye
    bool oneMind=false;                   // whether the bodies could think as one head does
    double oreJ=0, homeJ=0;               // J to send a kilogram to the next star and stop it there at a tenth of light; to win a kilogram of metal from poor rock at home
};
/// Share of the light of a body at T between two lengths of wave, metres.
inline double band(double T, double a, double b) { double in=0; const double c2=.0143877688; const int n=400; for (int i=0;i<n;++i) { const double l=a+(b-a)*(i+.5)/n, x=c2/(l*T); in+=(b-a)/n/(l*l*l*l*l)/(dmath::exp(std::min(x,500.))-1); } return std::clamp(15/(3.14159265358979*3.14159265358979*3.14159265358979*3.14159265358979)*c2*c2*c2*c2/(T*T*T*T)*in,0.,1.); }

inline Limits limits(const Place& p) {
    constexpr double kPi=3.14159265358979, kYear=31557600, kBody=100; Limits o; const double g=9.80665*p.gravityG, R=p.radiusKm*1000;
    // Leaves of a red star are black and take what reaches them down to .9 of a micron; two thirds of the light gets through the air, tended leaves keep one part in a hundred of what they catch.
    o.usable=band(p.starK,4e-7,p.starK<4000 ? 9e-7 : 7e-7); o.foodW=kPi*R*R*1361*p.fluxEarth*.66*o.usable*p.land*.01; o.people=o.foodW*.25/kBody;      // a quarter of what grows is eaten: the rest is stems, roots and the city itself
    o.fullYears=o.people>1e8 ? dmath::log(o.people/1e8)/dmath::log(1.03) : 0;
    // A tower whose girth shrinks upwards bears about its height times weight, less what the taper takes off: two thirds here.
    constexpr double kDense=1900, kBone=150e6; o.towerMPa=kDense*g*1500*.66/1e6; o.towerMost=kBone/3/(kDense*g*.66); o.sapM=130/p.gravityG;
    // Three hundred lights on a crest, each on or off eight times a second, a quarter of them free to say something new.
    o.wordBits=300*8*.25; o.brainBits=1e9; o.oneMind=o.wordBits>o.brainBits*1e-2;
    constexpr double kHop=60, kReact=.15; o.cityS=15000/kHop*kReact; o.planetH=kPi*R/kHop*kReact/3600;
    const double v=2.998e7; o.oreJ=v*v; o.homeJ=5e8;      // up to speed and down again, half of v squared each, with a perfect engine
    (void)kYear; return o;
}

// ---- where they gather
/// Those who gather. people: of the town; lieM2: ground one lies or stands on; hoursW: hours of work a year that a watt of food costs (mat::detail::price); mps: how fast they walk; stormMps: the worst wind of a lifetime.
struct Crowd { double people=1000, lieM2=1.2, hoursW=3, mps=1.2, gravityG=1, airKg=1.2, stormMps=28, kg=65; };
struct Hall { double heads=0, halfM=0, highM=0, thickM=0, tissueKg=0, rounds=0; double hours=0, wordHours=0; };      // hours: tissue and its keep, wordHours: walking there and sitting, each a year for one of them
// GIVEN(hall-word): once a week all have to come to one mind; a round of it lasts an hour. By how often bees and people do; to come out of what a town has to settle (City.h).
inline constexpr double kRoundsYear=52, kRoundH=1;
// GIVEN(hall-tissue): a kilogram of grown shell takes 20 MJ of food to lay down, lasts fifty years and burns a hundredth of a watt; it is laid by feet no thinner than three centimetres. By bone and coral.
inline constexpr double kTissueJ=20e6, kTissueYears=50, kTissueW=.01, kTissueThin=.03;
/// How much of what one says in the middle is made out so far away, 0..1. A full voice over a crowd that keeps still; sound thins with the square of the way, larger bodies and denser air carry more.
// GIVEN(hall-voice): a body of 65 kg calls with a milliwatt, a hall that listens still murmurs at 40 dB; what is ten above it is all made out, five below it nothing. By preachers and parliaments.
inline double heard(const Crowd& c, double m) { const double watts=1e-3*dmath::pow(c.kg/65,.75)*std::sqrt(std::max(c.airKg,.05)/1.2), level=10*dmath::log(std::max(1e-30,watts*2/(4*3.14159265358979*m*m)/1e-12))/2.302585092994046, t=std::clamp((level-35)/15,0.,1.); return t*t*(3-2*t); }
/// Hours a year for one of them to come to one mind under roofs for so many each: rounds, the way there, and what has to be said again to those who did not hear it.
inline double word(const Crowd& c, double heads, double halfM) { const double rounds=std::max(1.,dmath::log(std::max(c.people,2.))/dmath::log(std::max(heads,2.))), walk=2*(.67*halfM)/std::max(c.mps,.05)/3600; double all=0; for (double at:{.35,.65,.92}) all+=at/1.92*heard(c,std::max(1.,at*halfM)); return kRoundsYear*rounds*(kRoundH/std::max(all,.02)+walk); }
/// How large a hall is worth it. All of a town have to agree. Those who fit under one roof do so in one round; a town of many halls sends speakers from each to the next round, and so on, ln people / ln heads rounds in all.
/// A larger hall saves rounds, and every body in it pays for more shell: it grows thicker with its width, for storm and weight. What is least for one of them stands.
inline Hall hall(const Crowd& c) {
    constexpr double kPi=3.14159265358979, kDense=1900, kPress=150e6/3, kStiff=1e10; const double g=9.80665*c.gravityG, all=std::max(c.people,2.); Hall best; best.hours=1e300;
    for (int i=0;i<=240;++i) { Hall h; h.heads=std::min(dmath::exp(dmath::log(8.)+i*(dmath::log(std::max(all,8.01))-dmath::log(8.))/240),all); h.halfM=std::sqrt(h.heads*c.lieM2*1.2/kPi); h.highM=std::max(.84*h.halfM,2.5);      // as high for its width as the vault that is drawn
        // The storm leans on one side: it bends by a sixty-fourth of load and span squared, a rim held all round leaves a quarter of that. Too thin a shell buckles; half of what theory gives is counted on, and threefold is asked.
        const double storm=.35*c.airKg*c.stormMps*c.stormMps*dmath::pow(std::max(h.highM,3.)/10,.3), bend=storm*(4*h.halfM*h.halfM+4*h.highM*h.highM)/64*.25; double t=kTissueThin; for (int k=0;k<30;++k) { const double load=kDense*t*g+storm; t=std::max({kTissueThin,std::sqrt(6*bend/kPress),h.halfM*std::sqrt(3*load/(.3*kStiff)),t*kDense*g*h.halfM/kPress}); } h.thickM=t;
        h.tissueKg=2*kPi*h.halfM*h.highM*t*kDense*1.25;      // a quarter more for ribs
        h.rounds=std::max(1.,dmath::log(all)/dmath::log(std::max(h.heads,2.)));
        h.hours=h.tissueKg/h.heads*(kTissueJ/(kTissueYears*31557600)+kTissueW)*c.hoursW; h.wordHours=word(c,h.heads,h.halfM); if (h.hours+h.wordHours<best.hours+best.wordHours) best=h; }
    return best;
}
/// How many of the bodies of comb the scene has (AbodeHive.h, one cell of its net) a town fills; below one they live in houses. A sleeper has the ground it lies on, a man's height over it, and twice as much again for walls, ways and stores.
inline double cells(const Crowd& c, double cellM3, double highM) { return c.people*c.lieM2*1.2*highM*3/cellM3; }
} // namespace aiverse::genesis::hive
