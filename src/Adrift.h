#pragma once
// GENESIS, what a life in the clouds of a giant can pay for. No engine and no pictures here; the level it hangs at and the lift of the gas: Abodes.h.
//
//   const auto l=minds::living(clouds, gravityG, loadKg, bags);      // l.lives: a body of that load with a brain can be; if not, l.no says what is lacking
//   l.gardens, l.houses, l.drives                                    // what else they can pay for; l.town: how many can keep together; l.wattsEach: all the power one of them has
//
// There is no oxygen, so nothing here breathes it. Leaves make their stuff of methane and water and give hydrogen back, CH4 + H2O -> CH2O + 2 H2 (Bains, Seager,
// Zsom 2014, doi:10.3390/life4040716); whoever eats takes the same way back and gets 135 kJ from a mole of carbon, against 478 kJ with oxygen. So a kilogram of
// food gives 4.5 MJ, not 16: there is energy for a brain, but every kilogram eaten counts for less. All of it comes from the light that gets down to them.
//
// What is reckoned: light, food, the bag with its leak, the pull on its skin, the upkeep of body and brain, the building of the next generation, of gardens and
// houses, phosphorus and sulphur out of the gas. What had to be assumed is marked GIVEN and told in docs/peoples.md. That life began at all is not reckoned.
#include "Abodes.h"
#include <cstdint>

namespace aiverse::genesis::minds {

inline constexpr double kFoodJkg=4.5e6;         // from the reaction above, by the energies of formation
inline constexpr double kBuildJkg=3*kFoodJkg;   // GIVEN(growth): a kilogram of tissue holds a third of what its making takes, as in animals of the Earth
inline constexpr double kYear=3.156e7;

struct Living {
    enum class No : std::uint8_t { None, Level, Seed, Falls, Light };      // Level: nowhere is water liquid; Seed: no world near to come from; Falls: the living dust sinks into the heat before it has divided; Light: no bag that holds carries and feeds a body with a brain
    bool lives=false, gardens=false, houses=false, drives=false; No no=No::None;
    double wattsM2=0, growDays=0;               // what leaves keep of a square metre of sky; how long the dust takes to double
    double radiusM=0, skinKgM2=0, massKg=0, liftKg=0, warmer=0, helium=0;      // one bag: radius, skin, the whole body; what a cubic metre lifts; by how much the bag is warmer; helium that has leaked in, a share of the gas
    double pullMPa=0, needW=0, gotW=0, siftDays=0;      // pull in the skin; upkeep, brain and the next generation; what its own leaves give; how long it sifts the gas for the phosphorus and sulphur of one body
    double houseW=0, wattsEach=0, gardenM2=0; int town=0;      // a house, by the head; all the power of one of them; of gardens to each; how many can keep together
};
inline Living living(const World& w, const Clouds& sky, double gravityG, double loadKg=25, int bags=1) {
    Living o; constexpr double kPi=3.14159265358979; if (!sky.level) { o.no=Living::No::Level; return o; } if (!w.seeds) { o.no=Living::No::Seed; return o; }
    o.wattsM2=9.4*sky.light; const double sun=340*sky.light;      // as in skinInSun(); the sun over the whole Earth, day and night
    // A cell a thousandth of a millimetre thick takes a twentieth of the light that falls on it. Dust falls out of the clouds in a month or two (Sagan, Salpeter 1976, doi:10.1086/190414).
    o.growDays=.3/std::max(sky.light,1e-9); if (o.growDays>45) { o.no=Living::No::Falls; return o; }
    o.warmer=sun*.6/(4*2);                      // GIVEN(wrap): a double skin with still gas in it loses 2 W/m2 a degree; it takes in six tenths of the light
    const double He=.14, brain=5, sift=.01;     // GIVEN(sift): a hundredth of the phosphorus and sulphur in the gas that streams past is caught
    const auto upkeep=[](double kg) { return .2*std::pow(kg,.75); };      // of the cold-blooded at 15 degrees, see skinInSun()
    for (double t:{.12,.2,.35,.6,1.}) {         // kilograms of a square metre: the skin may be thicker, then it leaks less, holds more and weighs more
        // GIVEN(wax): helium gets in through a skin as tight as good wax or polyester, 1 barrer. What leaves give off as hydrogen flushes it out again.
        const double in=3.35e-11/(t/1000)*sky.bar, out=o.wattsM2/4/135e3*2, he=He*in/(in+out), lift=sky.airKg*(1-(2.016+he*1.987)/w.mu*kLivedK/(kLivedK+o.warmer)); if (lift<=0) continue;
        for (double r=.3;r<60;r*=1.02) {
            const double skin=4*kPi*r*r*t*bags, M=loadKg+skin, pull=lift*gravityG*9.80665*2*r*r/(2*t/1000)/1e6; if (pull>1 || (o.radiusM>0 && r>=o.radiusM)) break;      // living skin tears at some 10 MPa; a tenth of it is left for gusts and wounds
            const double got=o.wattsM2*kPi*r*r*bags, need=brain+upkeep(M)+M*kBuildJkg/(20*kYear); if (4./3*kPi*r*r*r*lift*bags<M || got<need) continue;      // GIVEN(brood): in twenty years one of them has to have made one more
            o.lives=true; o.radiusM=r; o.skinKgM2=t; o.massKg=M; o.liftKg=lift; o.helium=he; o.pullMPa=pull; o.gotW=got; o.needW=need; break;
        }
    }
    if (!o.lives) { o.no=Living::No::Light; return o; }
    // They drift by their own strength no faster than two watts drive them, so a town is as wide as the way of an hour to its middle. GIVEN(hour): as in the towns of the Earth.
    const double r=o.radiusM, side=kPi*r*r*bags, fast=std::cbrt(2/(.5*sky.airKg*.3*side));
    // Phosphorus and sulphur, three thousandths of a body each. The heavier the gas, the more of all that is not hydrogen and helium is in it.
    { const double rich=std::clamp((w.mu-2.287)/(17-w.mu)/1.7e-3,1.,120.), mol=5.2e-7*rich, gas=sky.bar*1e5/(8.314*kLivedK)*side*fast*sift; o.siftDays=.003*o.massKg/.031/(gas*mol)/86400; }
    // Gardens are bags too, of the thinnest skin, renewed every three years; one of them tends five hundred square metres. GIVEN(garden): half of what a hand tills on the Earth.
    const double kept=o.wattsM2-4*.12*kBuildJkg/(3*kYear); o.gardens=kept>.5*(o.wattsM2-kept); if (!o.gardens) { o.wattsEach=o.gotW; return o; } o.gardenM2=500;
    const double spare=o.gotW-o.needW+kept*o.gardenM2; o.wattsEach=o.gotW+kept*o.gardenM2;
    // A house by the head: a floor of net, a curtain and stores, twenty kilograms, and the bag that carries them, renewed every three years. GIVEN(house).
    const double bare=1-3*o.skinKgM2/(r*o.liftKg); o.houseW=bare>.05 ? 20/bare*kBuildJkg/(3*kYear) : 1e9; o.houses=spare>=o.houseW;
    // To have wheels and sails turned they feed living muscle that does a body's work again: 25 W of it eat 100.
    o.drives=spare>=o.houseW+100; const double plot=4*r*r*bags+o.gardenM2, wide=fast*3600; o.town=int(std::clamp(wide*wide/plot,20.,20000.)); return o;
}
inline Living living(const World& w, double lightPermille, double gravityG, double loadKg=25, int bags=1) { return living(w,clouds(w,lightPermille),gravityG,loadKg,bags); }

} // namespace aiverse::genesis::minds
