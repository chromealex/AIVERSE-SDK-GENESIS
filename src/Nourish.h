#pragma once
// GENESIS, what a field eats. No fertilizer and no works for it are named here, only the count of what a harvest carries off and the ways by which air gives it back.
//
//   nourish::takes(harvestJ)          // kg of nitrogen that has to be in the ground for so many joules of food
//   nourish::comes(living)            // kg a year for a square metre that come by themselves, and with plants that feed the ground
//   nourish::spark()                  // out of the air by an arc: joules for a kilogram, at what heat
//   nourish::press(700,atm)           // out of the air with hydrogen over a metal that opens it: share that joins at one pass
//   nourish::cheapest(sparks,splits,level)   // the best of those they can do, 0: none
//
// Air is four fifths nitrogen and a leaf starves in it, for its two atoms hold each other by three hands, 945 kJ a mole. Few things open them: lightning, and some small life at the roots of some plants.
// So whoever crops a field each year lives off what comes by itself, and no better seed helps beyond that. Two ways are left, and both follow from how strongly atoms hold (Fuels.h):
//   heat    at three thousand kelvin a few of a hundred join with oxygen; nearly all the force goes into warming air for nothing.
//   crowd   with hydrogen it gives heat, but four become two, so warmth drives them apart again and a crush holds them together; cold they would join by themselves, but then nothing opens the three hands.
// Physics: the strength of bonds, order lost with each mole of gas. No engine, no files, no chance.
#include "Fuels.h"

namespace aiverse::genesis::nourish {
namespace atoms=thrust::atoms;
constexpr double kGas=8.314, kMole=.014007;
// GIVEN(harvest): a ninth of the force in food is flesh-making, 16 of 100 of it nitrogen, half as much again stands in the straw; of what is in the ground six tenths get into the plant. Grain of the Earth.
constexpr double kHarvest=1.6e-9, kTaken=.6;
/// kg of nitrogen that must be in the ground for a harvest of so many joules that can be eaten.
constexpr double takes(double joule) { return joule*kHarvest/kTaken; }
// GIVEN(roots): rain, lightning and small life in the ground give a gram for a square metre in a year, on wet warm ground; every third year under plants that feed the ground gives eight; who picks seed for some thousand years has picked these too. Measured on fields of the Earth that were never fed.
inline double comes(double living) { return 1e-3*(1+2.7*std::clamp((living-2)/2,0.,1.)); }

struct Made { double joule=0, kelvin=0, atm=1, share=0; bool spark=false; };       // joule: for a kilogram of nitrogen, 0: not at all
/// Two moles of one kind out of one of each of the others: it costs what the bonds do not give back, and order speaks for it: a piece with two unlike ends lies in twice as many ways, and has four states of its own against three.
inline double joins(double kelvin) { constexpr double kUnlike=631; const double dH=(atoms::kHold[atoms::N][atoms::N][2]+atoms::kHold[atoms::O][atoms::O][1]-2*kUnlike)*1e3, dS=kGas*dmath::log(4*16/3.), K=dmath::exp((dS-dH/kelvin)/kGas); double lo=0, hi=.41; for (int i=0;i<60;++i) { const double x=.5*(lo+hi); (x*x<K*(.78-.5*x)*(.21-.5*x) ? lo : hi)=x; } return lo; }      // unlike: two atoms with a hand and a half more between them than one: measured. The share of the air that has joined.
/// An arc blown through air: hot enough to join them, then cold so fast that they stay so.
inline Made spark() { Made best; for (double T=2000;T<=3600;T+=100) { const double x=joins(T)*.5, joule=36*(T-300)/(x*kMole); /* half falls apart on the way down */ if (best.joule<=0 || joule<best.joule) best={joule,T,1,x,true}; } return best; }
/// Share of one part of nitrogen and three of hydrogen that has joined at rest, so hot and so crushed.
inline double crushed(double kelvin, double atm) {
    const double cold=(atoms::kHold[atoms::N][atoms::N][2]+3*atoms::kHold[atoms::H][atoms::H][0]-6*atoms::kHold[atoms::H][atoms::N][0])*1e3, dH=cold-32*(kelvin-298), dS=-198-32*dmath::log(kelvin/298), K=dmath::exp((dS-dH/kelvin)/kGas);      // two moles of gas fewer, some 99 J/K each; the new stuff takes up 32 J/K less than what it was made of
    double lo=0, hi=1; for (int i=0;i<60;++i) { const double y=.5*(lo+hi), left=1-y, n=.25*left, h=.75*left; (y*y<K*atm*atm*n*h*h*h ? lo : hi)=y; } return lo; }      // y: share of the gas that is the new stuff
// GIVEN(opens): at 700 K a clean metal opens the three hands often enough; colder nothing happens in a lifetime. To come out of how metals hold gases.
constexpr double kOpens=700;
/// Over a metal, in a vessel. What does not join goes round again, so the hydrogen is all the force it takes, and a tenth for the crush.
inline Made press(double atm) { const double water=(2*atoms::kHold[atoms::H][atoms::O][0]-atoms::kHold[atoms::H][atoms::H][0]-.5*atoms::kHold[atoms::O][atoms::O][1])*1e3; Made m; m.kelvin=kOpens; m.atm=atm; m.share=crushed(kOpens,atm); m.joule=1.5*water/.65*1.1/kMole; return m; }
constexpr double kEnough=.15;      // a seventh at a pass, or most of the work is to send it round
/// Atmospheres that have to be held, hot, for that.
inline double needs() { double p=1; while (p<1e4 && crushed(kOpens,p)<kEnough) p*=1.05; return p; }
/// What they can do. sparks: they know the spark, splits: that a current takes water apart; level: of their craft of heat.
// GIVEN(vessel): the levels of the craft of heat at which an arc is kept burning and at which a vessel bears heat, crush and hydrogen together, which eats iron: we had the one in 1903 and the other in 1911. To come out of what hydrogen does to metals.
constexpr double kArc=7.2, kVessel=7.3;
inline Made cheapest(bool sparks, bool splits, double level) { Made m; if (sparks && level>=kArc) m=spark(); static const double atm=needs(); if (splits && level>=kVessel) { const auto q=press(atm); if (m.joule<=0 || q.joule<m.joule) m=q; } return m; }
} // namespace aiverse::genesis::nourish
