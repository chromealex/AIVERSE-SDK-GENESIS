#pragma once
// GENESIS, what gives force by uniting and what can be thrown back: common ground of the engines (Thrust.h) and of the ways off a planet (Upways.h). No fuel is listed. Written down is
// what a chemist looks up: how fast two atoms hold one another, how heavy they are, what it takes to part one from its charge. Out of that:
//
//   molecules()   all short chains of carbon, nitrogen and oxygen whose hands are full, with hydrogen on those that are free
//   burn()        what comes of one with oxygen: the flame, what the gas loses by falling apart, the pace it widens to; the mix is the one that throws fastest
//   bond(i)       of each way to keep and carry a fuel the best, six in all: what holds its own oxygen; a liquid that sap ferments to; a chain so long that it stays liquid; a gas that has to be
//                 cooled; the lightest there is; a metal
//   thrown(i)     what is easiest to throw of each kind: by heat, by charge, by coils
//
// Against ours: hydrogen 4440 m/s, oil 3300-3500, powder 1400 (tests/Fuels.cpp). No engine, no files, no chance.
#include "DetMath.h"
#include "Weigh.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace aiverse::genesis::thrust {
using nation::Said;
constexpr double kC=299792458, kGas=8.314462, kU=1.66054e-27, kE=1.602177e-19;

enum class Proof : std::uint8_t { Flown, Tried, Physics };        // on the Earth of today
inline constexpr std::array<Said,3> kProofSaid{{{"летало","has flown"},{"испытано на земле","tried on the ground"},{"известно только физике","known to physics alone"}}};

/// Unions of stuffs: joule in a kilogram of both; share that becomes pace in a good throat; tank: kg for a kg. flameK; dense: kg/m3 of both; coldK: the coldest it is kept at; oxygen: kg for one of fuel; carbon...: atoms of one molecule of it.
struct Bond { Said name; double joule, share, work, tank; int fine; bool living, metal; double flameK=0, dense=0, coldK=300, oxygen=0; int carbon=0, hydrogen=0, nitrogen=0, oxygens=0; };
/// What can be thrown. u: mass of one piece; eV: to charge it; cp: J/kg/K when hot, 0: does not make a gas to speak of; work: for a kilogram by hand; Proof: of throwing it.
struct Thrown { Said name; double u, eV, cp, work, tank; Proof proof; int atom=0; };

namespace atoms {
/// kJ/mol by which two atoms hold: hydrogen, carbon, nitrogen, oxygen; one hand, two, three. Measured; 0: they do not.
enum Atom { H, C, N, O }; inline constexpr std::array<double,4> kMass{1.008,12.011,14.007,15.999}; inline constexpr std::array<int,4> kHands{1,4,3,2};
inline constexpr double kHold[4][4][3]={{{436,0,0},{413,0,0},{391,0,0},{463,0,0}},{{413,0,0},{346,614,839},{305,615,887},{358,745,0}},{{391,0,0},{305,615,887},{163,418,945},{201,607,0}},{{463,0,0},{358,745,0},{201,607,0},{146,498,0}}};
/// What a flame leaves: kJ/mol that hold it, J/mol/K on the way to 3000 K, g/mol.
struct Ash { double holds, cp, mass; }; inline constexpr Ash kWater{926,47,18.015}, kCarbonic{1608,57,44.009}, kCarbonOne{1072,34.6,28.01}, kHydrogen{436,33.5,2.016}, kNitrogen{945,34.4,28.014}, kOxygen{498,37,31.998};
struct Molecule { int c=0, h=0, n=0, o=0; double holds=0; bool sour=false, loose=false; double mass() const { return c*kMass[C]+h*kMass[H]+n*kMass[N]+o*kMass[O]; } int heavy() const { return c+n+o; }      // sour: a hydrogen on oxygen, by which they cling to one another; loose: two of nitrogen or oxygen by one hand
    // Two atoms take 28 cm3 in a mole, more of them seven each; the cold in which they are liquid goes with how many cling.
    double dense() const { return mass()/std::max(28.,7.*(c+h+n+o))*1000; } double boilsK() const { return heavy()==0 ? 20 : 111*dmath::exp(.65*dmath::log(double(heavy())))+(sour ? 200 : n ? 130 : 0); } };
/// Chains of up to three, and one of twelve carbons as they lie in the ground.
inline std::vector<Molecule> molecules() {
    std::vector<Molecule> o; { Molecule m; m.h=2; m.holds=436; o.push_back(m); }
    const auto make=[&](const std::vector<int>& chain, const std::vector<int>& hands) { Molecule m; for (std::size_t i=0;i<chain.size();++i) { int left=kHands[std::size_t(chain[i])]; if (i) left-=hands[i-1]; if (i+1<chain.size()) left-=hands[i]; if (left<0) return; (chain[i]==C ? m.c : chain[i]==N ? m.n : m.o)++; m.h+=left; m.holds+=left*kHold[H][chain[i]][0]; if (left && chain[i]==O) m.sour=true; if (i) { const double k=kHold[chain[i-1]][chain[i]][hands[i-1]-1]; if (k<=0) return; m.holds+=k; if (chain[i-1]!=C && chain[i]!=C && hands[i-1]==1) m.loose=true; } } o.push_back(m); };
    for (int a=C;a<=O;++a) make({a},{}); for (int a=C;a<=O;++a) for (int b=a;b<=O;++b) for (int x=1;x<4;++x) make({a,b},{x}); for (int a=C;a<=O;++a) for (int b=C;b<=O;++b) for (int c=a;c<=O;++c) for (int x=1;x<4;++x) for (int y=1;y<4;++y) make({a,b,c},{x,y});
    make(std::vector<int>(12,C),std::vector<int>(11,1)); return o;
}
/// J/kg that it gives when it falls apart into what holds best, with no other: what is held loosely goes off by itself.
inline double alone(const Molecule& m) { double o=m.o, c=m.c, h=m.h, out=m.n/2.*945; const double w=std::min(o,h/2); out+=w*926; o-=w; h-=2*w; const double x=std::min(c,o/2); out+=x*1608; c-=x; o-=2*x; out+=h/2*436+c*717+o/2*498; return (out-m.holds)/m.mass()*1e6; }

struct Flame { double joule=0, share=0, exhaust=0, flameK=0, mix=0; };      // mix: kg of oxygen for one of fuel
/// Burnt with `x` moles of oxygen for one, at a hundred times the pressure of our air, and widened until it presses three thousand times less.
inline Flame burn(const Molecule& m, double x) {
    Flame f; const double O2=x, ox=m.o+2*O2, c=m.c, h2=m.h/2.; if (ox<c) return f; const double full=2*c+h2; double co2, co, w, h, o2=0; if (ox>=full) { co2=c; co=0; w=h2; h=0; o2=(ox-full)/2; }
    else { /* CO + H2O against CO2 + H2: in a flame the first stand seven to one */ constexpr double K=7; double lo=std::max(0.,ox-c-h2), hi=std::min(c,ox-c); for (int i=0;i<60;++i) { const double q=(lo+hi)/2, a=c-q, b=ox-c-q; (a*b>K*q*(h2-b) ? lo : hi)=q; } co2=(lo+hi)/2; co=c-co2; w=ox-c-co2; h=h2-w; }
    const double moles=co2+co+w+h+o2+m.n/2., mass=m.mass()+O2*kOxygen.mass, given=(co2*kCarbonic.holds+co*kCarbonOne.holds+w*kWater.holds+h*kHydrogen.holds+o2*kOxygen.holds+m.n/2.*kNitrogen.holds-m.holds-O2*kOxygen.holds)*1000-9e3*(1+O2), cp=co2*kCarbonic.cp+co*kCarbonOne.cp+w*kWater.cp+h*kHydrogen.cp+o2*kOxygen.cp+m.n/2.*kNitrogen.cp;      // 9 kJ to warm and boil each of them
    if (given<=0) return f; double lo=300, hi=7000; const double apart=(w*250e3+co2*283e3); const auto broken=[&](double T) { return 1/(1+dmath::exp(12*(4000/T-1))); }; for (int i=0;i<60;++i) { const double T=(lo+hi)/2; (cp*(T-300)+apart*broken(T)<given ? lo : hi)=T; }      // at 4000 K half of the steam has come apart
    f.flameK=lo; f.joule=given/mass*1000; const double widens=1-dmath::exp(-kGas*moles/cp*8), kept=cp*(lo-300)+.9*(given-cp*(lo-300)); f.exhaust=std::sqrt(2*kept*widens*.95/mass*1000); f.mix=O2*kOxygen.mass/m.mass(); return f;      // nine tenths of what came apart join again on the way; 0.95: friction and what flies aside
}
inline Flame best(const Molecule& m) { Flame b; for (int i=1;i<=200;++i) { const auto f=burn(m,(m.c+m.h/4.+.5)*1.1*i/200); if (f.exhaust>b.exhaust) b=f; } b.share=b.joule>0 ? b.exhaust*b.exhaust/2/b.joule : 0; return b; }
} // namespace atoms

namespace detail {
/// Whoever holds the oxygen cold needs a sixth level of fineness, and twice the cold a level more; a flame above 3750 K eats all but the finest cooled walls. Walls of a tank go with the room it takes; hands with the cold.
inline Bond kept(Said name, const atoms::Molecule& m, bool living) {
    const auto f=atoms::best(m); Bond b{name,f.joule,f.share,0,0,6,living,false}; b.flameK=f.flameK; b.oxygen=f.mix; b.dense=(1+f.mix)/(1/m.dense()+f.mix/1141); b.coldK=std::min(90.,m.boilsK()); b.fine=6+std::max(f.flameK>3750 ? 1 : 0,int(std::lround(dmath::log(90/b.coldK)/.693147))); b.tank=.006+45/b.dense; b.work=.00035+5e-5*300/b.coldK; b.carbon=m.c; b.hydrogen=m.h; b.nitrogen=m.n; b.oxygens=m.o; return b;
}
// GIVEN(kept): the six ways to keep a fuel, the metal and the salt among them; what the walls of a tank weigh and which level cold and heat ask, by the rockets of the Earth.
inline std::array<Bond,6> unions() {
    std::array<Bond,6> o; const auto all=atoms::molecules(); const auto pick=[&](auto may, Said name, bool living) { const atoms::Molecule* best=nullptr; double pace=0; for (const auto& m:all) { if (atoms::alone(m)>3.2e6 || m.loose || !may(m)) continue; const double v=atoms::best(m).exhaust; if (v>pace) { pace=v; best=&m; } } return kept(name,*best,living); };      // what gives more than that by itself goes off in the tank
    // A salt that lets go of its oxygen, with coal: 4 KNO3 + 5 C. What holds them, kJ/mol: 494 the salt, 1151 and 394 what is left. Two fifths of it are gas, the rest only smokes, and grains and gas keep together half of the way.
    { const double given=2*1151+3*393.5-4*494.6, mass=4*101.1+5*12.011, gas=(3*44.01+2*28.014)/mass; Bond b{{"порошок, что горит без воздуха","a powder that burns without air"},given/mass*1e6,.85*gas,.0004,.12,3,false,false}; b.flameK=2300; b.dense=1800; b.carbon=5; b.nitrogen=4; b.oxygens=12; o[0]=b; }
    o[1]=pick([](const atoms::Molecule& m) { return m.c>=2 && m.sour && m.n==0 && m.h>=2*m.c+2; },{"спирт из сока и жидкий кислород","spirit of sap and liquid oxygen"},true);
    o[2]=pick([](const atoms::Molecule& m) { return m.c>4 && !m.o; },{"масло и жидкий кислород","oil and liquid oxygen"},false);
    o[3]=pick([](const atoms::Molecule& m) { return m.c==1 && m.heavy()==1; },{"газ гниения и жидкий кислород","gas of rot and liquid oxygen"},true);
    o[4]=pick([](const atoms::Molecule& m) { return m.heavy()==0; },{"водород и кислород из воды","hydrogen and oxygen out of water"},false);
    // The metal that gives most with oxygen for its weight and lies in every ground: 4 Al + 3 O2, 1676 kJ/mol. Its ash is a smoke that does not widen: only what boils of it at 3300 K drives. No pump lifts it: it lies in the chamber, as powder does, whose wall bears the whole press.
    { const double mass=2*26.98+1.5*32; Bond b{{"лёгкий металл и кислород","light metal and oxygen"},1676/mass*1e6,.25,.00052+3.1e7*8e-11,(.12+.89*(.006+45/1141.))/1.89,8,false,true}; b.flameK=3300; b.dense=(1+.89)/(1/2700.+.89/1141); b.coldK=90; b.oxygen=.89; o[5]=b; }
    return o;
}
/// Atoms by themselves: mass, eV to part it from one charge, K at which it boils, how much of it there is: of the air (closed) or of the crust.
struct Lone { const char *ru, *en; int number; double u, eV, boilsK, share; bool closed; };
inline constexpr std::array<Lone,16> kLone{{{"гелий","helium",2,4,24.59,4,5.2e-6,true},{"неон","neon",10,20.2,21.56,27,1.8e-5,true},{"аргон","argon",18,39.9,15.76,87,9.3e-3,true},{"криптон","krypton",36,83.8,14,120,1.1e-6,true},{"ксенон","xenon",54,131.3,12.13,165,8.7e-8,true},
    {"литий","lithium",3,6.94,5.39,1603,2e-5,false},{"натрий","sodium",11,23,5.14,1156,2.4e-2,false},{"магний","magnesium",12,24.3,7.65,1363,2.3e-2,false},{"калий","potassium",19,39.1,4.34,1032,2.1e-2,false},{"цинк","zinc",30,65.4,9.39,1180,7e-5,false},{"рубидий","rubidium",37,85.5,4.18,961,9e-5,false},{"кадмий","cadmium",48,112.4,8.99,1040,1.5e-7,false},{"цезий","caesium",55,132.9,3.89,944,3e-6,false},{"ртуть","mercury",80,200.6,10.44,630,8.5e-8,false},{"свинец","lead",82,207.2,7.42,2022,1.4e-5,false},{"висмут","bismuth",83,209,7.29,1837,9e-9,false}}};
inline double worth(const Lone& a) { const double e=.5*a.u*kU*9e8/kE; return e/(e+14*a.eV); }      // share that is in the jet at thirty kilometres a second: a charge costs fourteen times what holds it, for most blows only warm
inline double sift(double share) { return 4.2e-4*dmath::exp(-.42*dmath::log(share)); }      // hands for a kilogram out of so thin a mixture
// GIVEN(threads): drops, dust and what a kilogram of each costs by hand; how much of each closed atom an air holds, the same for all planets.
inline std::array<Thrown,8> throwns() {
    std::array<Thrown,8> o; const Lone *heavy=nullptr, *light=nullptr, *metal=nullptr; double a=0, b=1e9, c=0;
    for (const auto& k:kLone) { if (k.closed) { if (worth(k)>a) { a=worth(k); heavy=&k; } if (sift(k.share)/worth(k)<b) { b=sift(k.share)/worth(k); light=&k; } } else if (k.boilsK<1250) { const double v=worth(k)/(1+sift(k.share)*20); if (v>c) { c=v; metal=&k; } } }
    o[0]={{"вода","water"},18,14*12.6,1.12*atoms::kWater.cp/.018,.00002,.03,Proof::Flown}; o[1]={{"водород","hydrogen"},2,14*13.6,atoms::kHydrogen.cp/.002016,.002,.006+45/72.,Proof::Flown}; o[1].tank=.16;      // tanks of the cold gas alone are thin: it pushes little
    o[2]={{"тяжёлый газ из воздуха","heavy gas out of the air"},heavy->u,14*heavy->eV,0,sift(heavy->share),.1,Proof::Flown,heavy->number}; o[3]={{"лёгкий газ из воздуха","light gas out of the air"},light->u,14*light->eV,2.5*kGas/light->u*1000,sift(light->share),.12,Proof::Flown,light->number}; o[4]={{"летучий металл","a metal that boils"},metal->u,14*metal->eV,0,.004+sift(metal->share)/4,.02,Proof::Flown,metal->number};
    // The greatest cage that carbon closes by itself; a drop pulled off a needle; what coils throw.
    o[5]={{"сажа","soot"},60*atoms::kMass[atoms::C],14*7.6,0,.05,.02,Proof::Tried}; o[6]={{"заряженные капли","charged drops"},6000,40,0,.002,.03,Proof::Flown}; o[7]={{"каменная пыль","dust of rock"},1e9,0,0,.0004,.02,Proof::Physics}; return o;
}
} // namespace detail
inline const Bond& bond(int i) { static const auto all=detail::unions(); return all[std::size_t(i)]; } inline constexpr int kBonds=6;
inline const Thrown& thrown(int i) { static const auto all=detail::throwns(); return all[std::size_t(i)]; } inline constexpr int kThrowns=8;

/// What a hot gas reaches when it widens into nothing. Water and hydrogen fall apart at great heat and carry more; that is left out.
inline double throat(double cp, double hotK) { return std::sqrt(2*cp*hotK*.82); }
} // namespace aiverse::genesis::thrust
