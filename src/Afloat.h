#pragma once
// GENESIS, great cold, strong magnets and what they can hold in the air. Physics alone: nobody is told that a cart can float.
//
// Three ways a body hangs over a road and touches nothing. All three want a road of metal or of magnets: over bare ground none of them works, for the field of a planet
// pulls with a thousandth of a pascal.
//   Pulled    a coil pulls itself up to iron and would strike it; something that feels the gap a thousand times a second keeps it a centimetre off. Hangs also when it stands.
//   Pushed    a steady magnet runs over a sheet of metal, and the currents it wakes there push it off. Only at speed; it lies on wheels below that.
//   Frozen    a current that meets no resistance: the field is ten times as strong and stays by itself, but the coil must be kept cold.
//
// How dear the cold is goes with how far it is from the air outside, (T - t)/t for each watt that leaks in. Where the air itself is colder than ninety kelvins baked
// earths carry current for nothing, and nobody has to cool them at all.
//
//   const auto a=afloat::can(years.at(2000),body); if (a.of(afloat::Way::Frozen).no==weigh::No::None) ...
//
// No engine, no files, no chance. Estimates: docs/afloat.md.
#include "Mechanism.h"

namespace aiverse::genesis::afloat {
using goods::Make; using goods::Then; using goods::Frame; using mechanism::Part; using nation::Said; using weigh::No; namespace ph=phenomena;
inline constexpr double kMu=1.25663706e-6;

enum class Way : std::uint8_t { Pulled, Pushed, Frozen }; inline constexpr int kWays=3;
inline constexpr std::array<Said,kWays> kWaySaid{{{"тянется к железу, и зазор держит счёт","pulls itself to iron, and reckoning keeps the gap"},{"магнит бежит над металлом","a magnet runs over metal"},{"ток без сопротивления в холоде","a current without resistance, kept cold"}}};
/// pa: what a square metre of magnet carries; gapM: over the road; wattKg: W to hold a kilogram up, cold and all; dragged: share of the weight that pulls back at 50 m/s; fromMps: it hangs from this speed on.
struct Hang { No no=No::Learn; double pa=0, gapM=0, wattKg=0, dragged=0, fromMps=0; };
struct Can {
    double year=0, airK=288, coldK=288, coldWork=0;      // airK: outside; coldK: the greatest cold they can hold; coldWork: W for each W that leaks into it
    double steadyT=0, freeT=0, freeK=0, freeWork=0;      // tesla of a magnet that needs nothing; of a coil without resistance, at which cold, and W for each W that leaks in there: 0 where the air is cold enough
    std::array<Hang,kWays> ways{}; const Hang& of(Way w) const { return ways[std::size_t(w)]; }
};

namespace detail {
/// Work for each watt taken out at t when the air is at T: no engine does better than (T-t)/t, and real ones reach a sixth of that.
inline double chill(double T, double t) { return T<=t ? 0 : (T-t)/t*6; }
/// Pull of a field on a square metre.
inline double pull(double tesla) { return tesla*tesla/(2*kMu); }
/// Speed at which what is pushed off a sheet is as much as what is dragged by it. sigma: S/m, thick: m.
inline double slow(double sigma, double thick) { return 2/(kMu*sigma*thick); }
// GIVEN(cold): from which craft gases are made liquid one after another, magnets are cooked of rare earths and wires are drawn of alloys that lose resistance; after the Earth of 1895 to 1987. To come out of trials with what the ground holds.
inline constexpr double kAir=9.5, kWaterGas=9.6, kSunGas=9.7, kAlloy=10.03, kBaked=10.12, kBakedOpen=8, kRare=10.04;
} // namespace detail

inline Can can(const Then& t, const Frame& f, const devise::Can* found=nullptr) {
    using namespace detail; Can o; o.year=t.year; const auto m=mechanism::can(t,f,found); const double c=m.craft; const auto& g=t.state.ground; o.airK=std::max(3.,273.15+(f.wet ? std::max(g.homeC,-2.) : g.homeC)); const auto knows=[&](ph::Turn x) { return t.knows(x); };
    // Cold: a squeezed gas cools when it swells, and cools the next that comes; so one gas after another is made liquid.
    o.coldK=o.airK; if (m.has(Part::Gas)) { o.coldK=std::min(o.airK,o.airK*.75); if (c>=kAir) o.coldK=std::min(o.coldK,78.); if (c>=kWaterGas && knows(ph::Turn::Split)) o.coldK=std::min(o.coldK,20.); if (c>=kSunGas) o.coldK=std::min(o.coldK,4.2); } o.coldWork=chill(o.airK,o.coldK);
    // Magnets that need nothing: quenched iron, then cooked alloys.
    const bool iron=t.of(Make::Iron).price>0, current=knows(ph::Turn::Drive) && (t.of(Make::Copper).price>0 || t.of(Make::Light).price>0); o.steadyT=!iron ? 0 : c>=kRare ? 1.2 : c>=9.8 ? .5 : c>=4 ? .1 : .03;
    // Currents without resistance. An alloy loses it below nine kelvins and bears a strong field at four; baked earths lose it at ninety, and bear a strong field only at thirty. Whoever has such air outside meets it in the first baked earths he sends a current through.
    const bool open=o.airK<85, baked=current && (open ? c>=kBakedOpen : c>=kBaked && o.coldK<80), alloy=current && c>=kAlloy && o.coldK<=4.3;
    if (alloy) { o.freeT=5; o.freeK=4.2; o.freeWork=chill(o.airK,4.2); } if (baked) { const double k=open ? o.airK : o.coldK<=20 ? 30 : 78, T=k<=35 ? 5 : 1; const double w=chill(o.airK,k); if (o.freeT<=0 || w<o.freeWork) { o.freeT=T; o.freeK=k; o.freeWork=w; } }
    const double G=std::max(.01,g.gravityG)*9.807; const auto put=[&](Way w, No no, Hang h) { h.no=no; if (no!=No::None) h=Hang{no}; o.ways[std::size_t(w)]=h; };
    const double sigma=t.of(Make::Light).price>0 ? 3.5e7 : 5.8e7, w=slow(sigma,.01); const auto run=[&](double lift, Hang& h) { h.dragged=w/50; h.fromMps=std::max(w,w*std::sqrt(std::max(0.,1/std::max(lift-1,.05)))); };
    // Pulled: a thousand looks a second and a hundred steps of reckoning for each. Iron takes a tesla and a half, coils in the air less; a kilogram of coil at a tesla takes some watts for the copper it is of.
    { Hang h; h.pa=pull(.7); h.gapM=.01; h.wattKg=1.7*(G/9.807); h.dragged=.02; put(Way::Pulled,!iron ? No::Absent : f.wet ? No::Way : !m.has(Part::Motor) || m.rule<3 || reach::reckonOf(c)<1e5 ? No::Learn : No::None,h); }
    // Pushed: half of the field is left a centimetre off; a tenth of the weight may be magnet.
    { Hang h; h.gapM=.02; const double T=o.steadyT*.5; h.pa=pull(T)*.8; h.wattKg=0; const double kg=.05*7500*G; /* weight of five centimetres of magnet */ const double lift=h.pa/std::max(kg*10,1.); run(lift*2,h); put(Way::Pushed,!iron ? No::Absent : !current ? No::Learn : lift<1 ? No::Weak : No::None,h); }
    // Frozen: a coil in its cold box lets in a fiftieth of a watt for each kilogram it carries.
    { Hang h; h.gapM=.1; h.pa=pull(o.freeT*.2); h.wattKg=.02*o.freeWork; run(10,h); put(Way::Frozen,!current ? No::Learn : o.freeT<=0 ? No::Learn : No::None,h); }
    return o;
}

/// When each way came.
struct Find { double year=0; Way way=Way::Pulled; Hang first; };
inline std::vector<Find> unfold(const goods::Years& y, const Frame& f, const devise::Life* life=nullptr, double from=-10000, double to=3000, double step=25) {
    std::vector<Find> o; std::array<bool,kWays> had{}; for (double year=from;year<=to;year+=step) { devise::Can d; if (life) d=life->at(year); const auto c=can(y.at(year),f,life ? &d : nullptr); for (int i=0;i<kWays;++i) if (!had[std::size_t(i)] && c.ways[std::size_t(i)].no==No::None) { had[std::size_t(i)]=true; o.push_back({year,Way(i),c.ways[std::size_t(i)]}); } } return o;
}
} // namespace aiverse::genesis::afloat
