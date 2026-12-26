#pragma once
// GENESIS, which storey of a tower is what, seen from outside: where many meet, who has no window, who has a place in the open, and which piece of the wall is new. Nothing is thrown for it;
// what one builder likes better than the next moves a border by a little (facade-minds in Facade.h) and is all that is left to chance.
//
//   const auto s=facade::storeys(place,look);              // of a people, a planet and a side of the wall: some ten milliseconds
//   const auto f=facade::foot(place,s,body);               // of one tower: how far up its halls go, how much of the wall is theirs, how much of a floor lies too deep for day
//
//   shut     whoever needs no day goes below (Rise.h) and away from the wall; what does not fit there comes to the wall, on the side with the least light first, and has the glass that pays for it
//   halls    one for as many as Purpose.h says; it needs no day either, stands where most of those who share it pass anyway, and is as high as it takes to see over so many heads
//   open     a place outside is worth what its hours are worth when wind and warmth let them sit there; it takes floor; high up there is more wind
//   new      sun and driven rain wear a wall, on one side more than on another and high up more than below; a gang on ropes renews as much at once as makes the least work a year
#include "Facade.h"

namespace aiverse::genesis::facade {
// GIVEN(facade-halls): seven hundred and seventy share one place to meet, one of every household of three comes, twenty times a year, and five hundred hear one voice: what src/Purpose.h of the houses finds for a great city; to be read from there once it lies beside this file.
struct Meets { double share=770, household=3, ear=500, times=20; };
inline constexpr std::array<double,4> kUp{10,40,160,640};      // metres up at which the wind and the sky are asked
struct Storeys { std::array<std::array<double,4>,3> open{}; std::array<double,4> sky{1,1,1,1}, shut{1,1,1,1}; double hallM2=0, hallShare=770, hallM=0, hallGlass=1; int hallUp=1; std::array<double,3> life{30,30,30}; double rain=.5, span=80, cradleM=6; int rows=8; double dwellM=14, nicheM=2.5; std::array<double,4> bears{}; };      // open: a place outside against what it costs, by side and height; sky, shut: glass against that of Look, by height and by how many need no day (0, 1/3, 2/3, 1); hallUp: storeys of one hall; life: years of a wall ten metres up, by side; rain: which part of its wear is driven rain; span: years between the oldest wall and the newest; dwellM: metres of wall to a household, nicheM: of them open; bears: share of their waking hours that can be spent outside
struct Body { double high=200, m2=60000, people=1500, footM2=1900, roundM=155, dark=.4, air=.05, liftMps=15; std::vector<double> decks; };
struct Foot { double core=0, hall=0, at=0; int up=0; };      // core: share of a floor with no day; hall: of the wall at the foot; at: metres up; up: storeys

namespace detail {
/// Wind at a height against the mean of the year ten metres up, as in Rise.h.
inline double aloft(double z) { return dmath::pow(std::max(z,2.)/10,.16); }
/// The sky over the roofs across a court.
inline double skyAt(const Place& p, double z) { const double over=p.houseM-z; return .55+.45*(over<=0 ? 1 : std::max(0.,1-over/std::hypot(over,p.courtM))); }
/// Share of their waking hours that somebody can sit outside on a side of the wall. GIVEN(facade-outside): the mean wind is a seventh of the storm, a niche keeps half of it off; a wind that pushes like five metres a second in our air drives them in; seven degrees off what they like is borne, and the star on the skin counts for four degrees every hundred watts.
inline double outside(const Place& p, const std::vector<Hour>& year, int side, double z) {
    const double mean=p.sky.stormMps/7*.5*aloft(z)*std::sqrt(p.sky.bars), calm=1-dmath::exp(-kPi/4*25/std::max(mean*mean,1e-6)); double can=0, all=0; for (const auto& e:year) { const auto k=std::size_t(side); const double sun=.04*std::min(600.,e.beam.straight.watts*e.on[k]+.5*e.beam.sky.watts), low=e.outC-1.5*std::min(mean,6.), high=low+sun, miss=std::max({0.,p.folk.comfortC-7-high,low-p.folk.comfortC-7}); all+=e.awake*e.hours; can+=e.awake*e.hours*dmath::exp(-miss*miss/8); } return all>0 ? calm*can/all : 0; }
}

inline Storeys storeys(const Place& p, const Look& o, const Meets& m={}) {
    using namespace detail; Storeys s; const Air air(p.sky,p.folk.eye); const auto year=detail::year(p,air); const double floor=p.floor, h=p.folk.heightM; const auto seen=[&](const Place& q, double view) { double g=0; for (int k=0;k<3;k+=2) g+=seek(q,year,o.lamp[1],k,1,view,p.seed*577+std::uint64_t(k)*31+9).glass; return g/2; }; const double full=seen(p,1);
    // Out of doors. The first hours are worth most, so a quarter of the day outside is nearly as good as all of it; what is given up is floor by the wall, less the slab that it needs anyway.
    // GIVEN(facade-niche): of the worth of a m2 by the wall half pays for building it, so that much is not lost; a rail and a door take four hours for a metre of front.
    const double deep=.9*h, eyes=p.folk.sees ? 1 : .35+.4*p.folk.smell; for (int k=0;k<3;++k) for (std::size_t z=0;z<4;++z) { const double can=outside(p,year,k,kUp[z]); s.bears[z]+=can/3; s.open[std::size_t(k)][z]=floor*deep*eyes*(1-dmath::exp(-can/.25))/(floor*deep*.5+4*p.rate*1.5); }
    s.dwellM=std::max(m.household*p.roomM2/(2.6*p.storeyM),o.bayM); s.nicheM=std::min(m.household*h*.44*h/deep,s.dwellM*.6);      // as much as they need to lie down side by side
    // Glass, where less of the sky is seen and where some need no day.
    if (p.folk.sees && full>.01) { for (std::size_t z=0;z<4;++z) { const double v=skyAt(p,kUp[z]); s.sky[z]=v>.999 ? 1 : std::clamp(seen(p,v)/full,0.,2.); } for (std::size_t i=1;i<4;++i) { Place q=p; q.dark=p.dark+(1-p.dark)*double(i)/3; s.shut[i]=std::clamp(seen(q,1)/full,0.,1.); } }
    // A hall: whoever sits behind has to see over the heads before him, so the voice stands higher the deeper it is.
    const double w=.29*h, stand=1.5*.35*h*w+.3*w*w, seats=std::min(m.share/m.household,m.ear); s.hallShare=m.share; s.hallM2=seats*1.6*stand; const double raise=p.folk.sees ? std::sqrt(s.hallM2)*.07*h/(.53*h) : 0; s.hallM=raise+1.35*h; s.hallUp=std::max(1,int(std::ceil(s.hallM/p.storeyM-1e-9)));
    if (p.folk.sees && full>.01) { Place q=p; q.storeyM=p.storeyM*s.hallUp; q.roomM2=std::max(2.,1.6*stand/(m.times*2/365)); q.folk.need*=.5; q.dark=std::min(.9,p.dark*1.5); s.hallGlass=std::clamp(seen(q,skyAt(p,3))/full,0.,3.); }      // GIVEN(facade-hall-light): who listens needs half the light of who works, and half of what day adds
    // Wear. What bleaches and what is washed by driven rain (Lacy: a fifth of wind times rain) take half each of a wall of ours in the middle of the Earth's lands.
    static const auto mean=[] { const Place e; const Air a(e.sky,e.folk.eye); double sun=0; for (const auto& q:detail::year(e,a)) for (std::size_t k=0;k<3;++k) sun+=q.hours*(q.beam.straight.watts*q.on[k]+.5*q.beam.sky.watts)/3; return sun; }();
    const double wet=p.sky.stormMps/35*std::sqrt(p.sky.bars)*dmath::pow(std::max(p.sky.rainMm,0.)/800,.88); double lasts=0, sum=0; for (std::size_t i=0;i<p.coats.size() && i<o.share.size();++i) { lasts+=o.share[i]/std::max(p.coats[i].lasts,1.); sum+=o.share[i]; } lasts=sum>0 ? sum/lasts : 30; double suns=0; for (std::size_t k=0;k<3;++k) { double sun=0; for (const auto& q:year) sun+=q.hours*(q.beam.straight.watts*q.on[k]+.5*q.beam.sky.watts); s.life[k]=std::clamp(lasts/std::max(.5*sun/mean+.5*wet,.05),3.,400.); suns+=.5*sun/mean/3; } s.rain=.5*wet/std::max(.5*wet+suns,1e-9);
    // GIVEN(facade-ages): their hands do two hundredths more every year, so glass was five times the work (facade-once) eighty years ago.
    s.span=dmath::log(5.)/.02;
    // GIVEN(facade-ropes): to hang a cradle six metres wide takes forty hours, a bay of a storey eight; lives of like pieces differ by a fifth, and the first that fails calls the gang.
    double least=1e300; const double bays=std::max(1.,std::floor(s.cradleM/std::max(o.bayM,.3))); for (int r=1;r<=30;++r) { const double n=bays*r, c=(40/n+8)/std::max(.1,1-.2*std::sqrt(2*dmath::log(std::max(n,1.)))); if (c<least) { least=c; s.rows=r; } }      // how long a coat lasts is told for a wall that is done as a whole
    return s;
}

/// Who needs no day, at a share of the height: as in Rise.h.
inline double below(double dark, double t) { return std::clamp(dark*2*(1-t),std::min(dark,.04),.96); }
inline Foot foot(const Place& p, const Storeys& s, const Body& b, const Meets& m={}) {
    Foot o; const double reach=2.6*p.storeyM, r=2*b.footM2/std::max(b.roundM,1.); o.core=std::clamp(1-reach/std::max(r,.1),0.,1.); o.core*=o.core;
    // Where the halls stand: hours a year of all who go there, against floor that has day. Whoever comes by land passes the foot, whoever comes by air the nearest deck.
    const auto ride=[&](double d) { return d<1 ? 0 : (30+2*d/std::max(b.liftMps,.5))/3600; }; std::vector<double> at{0}; for (double d:b.decks) at.push_back(d); double least=1e300; const double each=b.people*m.times/m.household*2; for (double z:at) { double way=(1-b.air)*ride(z); double far=0; for (double d:at) far+=ride(std::fabs(d-z))/double(at.size()); way+=b.air*far; const double none=below(b.dark,z/b.high), rent=(b.people/m.share)*s.hallM2*s.hallUp*p.floor*std::max(0.,1-none)*.2, c=each*way+rent; if (c<least) { least=c; o.at=z; } }
    const double halls=std::max(0.,std::floor(b.people/m.share+.5)), part=halls*s.hallM2/std::max(b.footM2*.9,1.); if (halls<1) return o; const int tiers=std::max(1,int(std::ceil(part))); const double one=part/tiers, none=below(b.dark,o.at/b.high), over=std::max(0.,one+none*(1-one)-o.core)/std::max(1-o.core,.05); o.up=tiers*s.hallUp; o.hall=std::clamp(over*one/std::max(one+none*(1-one),1e-9),0.,1.); return o;
}
} // namespace aiverse::genesis::facade
