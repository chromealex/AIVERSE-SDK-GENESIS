#pragma once
// GENESIS, what a life in the dark under ice can pay for. No engine and no pictures here; how thick the ice is and what the water weighs at the bottom: Abodes.h.
//
//   const auto l=minds::ventLiving(world, underIce, radiusEarth, bodyKg);      // l.lives: so many that they last can be fed; if not, l.no says what is lacking
//   l.oxygen, l.town, l.fields, l.people                                      // is there any to breathe; how many one field of springs feeds; how many fields; all of them
//   l.gardens, l.houses, l.drives, l.ships                                    // what they can pay for
//
// There is no light. All food comes of hydrogen, which hot rock gives off where water meets it: 2.7e11 mol a year for the whole Earth (Lingam, Loeb 2018,
// arXiv:1711.09908), elsewhere by the surface and by the heat from below. What a mole of it is worth hangs on what it can be burnt with. Rays of the salts and
// rocks split water, 2.7e9 mol of oxygen a year for every kilometre of an ocean of our width (the same work); half a mole of hydrogen's worth is eaten by the
// springs first. A deep ocean over a cool floor keeps some, a shallow one none. With oxygen a tenth of 237 kJ gets into food. Without it there is only carbon
// dioxide: 3 g of cells a mole of methane, that is .75 g a mole of hydrogen (Thauer and others 2008, doi:10.1038/nrmicro1931), and whoever eats them can but ferment them,
// 418 kJ a mole of sugar and not 2870: 2.3 MJ a kilogram.
//
// Fire there is none, but force there is: hot water rises and turns wheels, and copper comes out of the springs by itself. What is short is hands: see `ships`.
// No animal of the Earth larger than a millimetre is known to live without any oxygen: that a body with a brain can is assumed, GIVEN(airless).
#include "Abodes.h"
#include <cstdint>

namespace aiverse::genesis::minds {

struct VentLiving {
    enum class No : std::uint8_t { None, Food, Thin };      // Food: what the planet feeds is too few to last; Thin: it is spread too wide to be gathered
    bool lives=false, oxygen=false, gardens=false, houses=false, drives=false, ships=false; No no=No::None;
    double foodW=0, needW=0, fieldW=0, wattsEach=0, wheelM2=0;      // food of the whole planet; upkeep, brain and the next generation of one; food of one field; all the power one of them has; how much wheel would feed one more by splitting water
    double fields=0, people=0; int town=0;
};
/// Does an ocean under ice keep oxygen: more is born than the springs eat. fallsMol: what comes down through the ice, mol a m2 a year (World::fallsMol).
inline bool oxygenUnderIce(const World& w, const UnderIce& ice) { constexpr double earthM2=5.1e14; return 2.7e9*ice.waterKm+w.fallsMol*earthM2>.5*2.7e11*ice.heatWm2/.087; }
inline double radiusByPull(double gravityG) { return std::pow(std::max(gravityG,.003),.69); }      // in ours, where nobody says it: true of the Earth, Europa and Enceladus within a tenth or so
/// air: the oxygen of an open sky gets into the water, whatever the springs eat. waterC: of the water by the springs; a floor of a hot sea is hotter than ten degrees, and bodies burn more there.
inline VentLiving ventLiving(const World& w, const UnderIce& ice, double radiusEarth, double bodyKg=60, bool air=false, double waterC=10) {
    VentLiving o; constexpr double year=3.156e7; const double hot=ice.heatWm2/.087, size=radiusEarth*radiusEarth; o.oxygen=air || oxygenUnderIce(w,ice);
    const double hydrogen=2.7e11*size*hot, foodJkg=o.oxygen ? 16e6 : 2.3e6, worthJ=o.oxygen ? 237e3*.1 : .75e-3*foodJkg; o.foodW=hydrogen*worthJ/year;
    // As in Adrift.h: a cold-blooded body spends half as much for every ten degrees less, a brain five watts, and in twenty years one of them has to have made one more.
    const double warm=ice.roof ? 0 : waterC; o.needW=5+.4*std::pow(bodyKg,.75)*std::pow(2,(warm-25)/10)+bodyKg*3*foodJkg/(20*year);
    // GIVEN(net): who gathers what grows wild gets a twentieth of it, who hangs nets for it into the rising water a quarter; the rest goes with the stream.
    // GIVEN(fields): the springs of the Earth lie in some 1300 fields (Beaulieu and others 2015, doi:10.1016/j.dsr2.2015.05.001); elsewhere as many by the surface and the heat, each as large.
    constexpr double wild=.05, tended=.25; o.fields=1300*size*hot; o.fieldW=o.foodW/std::max(o.fields,1e-9);
    const double gathered=o.foodW*wild/o.needW, grown=o.fieldW*tended/o.needW; if (gathered<500) { o.no=VentLiving::No::Food; return o; }      // GIVEN(kin): fewer than five hundred do not last, they are too near of kin
    // Over the vault food is spread as wide as the ocean, so there it takes far more heat than the Earth's and oxygen from above to live: at a hundredth of a head a km2, as few as the hunters of the far north, one goes round no more. GIVEN(range).
    if (ice.roof && gathered/(5.1e8*size)<.01) { o.no=VentLiving::No::Thin; return o; }
    o.lives=true; o.people=gathered; o.town=40; o.wattsEach=std::max(o.needW,1.);
    if (ice.roof || grown<20) return o;      // under the ice there is no stream to hang a net into: what grows there is spread over the whole vault, and they go after it
    // Stone settles out of the water of springs by itself, a chimney of it grows by centimetres a day: walls cost only the leading of the water.
    // Hot water rises half a metre a second; a wheel takes a third of what goes through it. GIVEN(wheel): one keeps four square metres of wheel in order.
    const double streamWm2=.5*1030*.5*.5*.5*.3; o.gardens=o.houses=o.drives=true; o.town=int(std::min(grown,20000.)); o.people=o.fields*o.town; o.wattsEach=o.fieldW*tended/o.town+4*streamWm2;
    o.wheelM2=o.needW/worthJ*237e3/.6/streamWm2;      // to feed one more on hydrogen split from water by the wheels
    // The way out: a shaft through the ice and a ship on hydrogen and oxygen split from water take one village some tens of years of all its wheels, so force is not what stops them.
    // GIVEN(hands): the smallest people that has built a carrier of its own were 4.4 millions, Israel in 1988, and it traded with the whole world.
    o.ships=o.people>=4.4e6; return o;
}

} // namespace aiverse::genesis::minds
