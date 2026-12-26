#pragma once
// GENESIS, places to live other than dry land and a sea in the light: an ocean under ice, the clouds of a giant without ground, the dark of the deep; and what
// light alone can feed. No engine and no pictures here. Who comes of it is reckoned in Minds.h, the bodies are in MindBody.h.
//
// Nothing here names a body. Each place is a few numbers from physics: how thick the ice is, what the water weighs at the bottom, at which depth of a giant water
// is liquid and what a cubic metre of gas lifts there. What we had to assume is marked GIVEN.
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::minds {

/// What a planet is, where the numbers of its surface do not say it. rock: as before, everything follows from the surface.
struct World {
    enum Kind { rock, shell, giant } kind=rock;      // shell: an ocean closed by ice; giant: gas all the way down
    double radiusKm=0;                               // with the gravity it tells the density and so the rock (Salts.h), and the pull of a shell; 0: not known, reckoned from the pull, and the rock is as the Earth's
    double barK=165, mu=2.3;                         // of a giant: warmth at one bar, kelvin, and the mean weight of its gas
    double bar=0;                                    // of a giant: the pressure where its gas is 15 C warm, if it is known; 0: reckoned from barK
    bool seeds=true;                                 // of a giant: there is a world by the same star where life could begin on wet rock, and stones struck off it bring it here. In gas alone nobody has shown a way for it to begin
    double fallsMol=0;                               // of a shell: oxygen that comes down through the ice, mol a m2 a year, as over Europa, where the giant's rays make it (5e-4 or so); 0: none known
    double heatWm2=0, waterKm=0;                     // of a shell: heat from below and depth of ice and water together; 0: not known, reckoned from the pull
};

/// The ocean under ice.
struct UnderIce { double iceKm=0, waterKm=0, bottomMPa=0, heatWm2=0; bool roof=false; };      // roof: the bottom crushes flesh, they live under the ice
/// The ice conducts all the heat from below: q d = 567 ln(273/T). Flesh as we know it fails near 110 MPa, where the deepest shrimps of the Earth live.
inline UnderIce underIce(const World& w, double gravityG, double surfaceC, double sea) {
    UnderIce o; const double g=gravityG*9.80665, T=std::clamp(surfaceC+273.15,40.,272.); o.heatWm2=w.heatWm2>0 ? w.heatWm2 : .087*gravityG;      // GIVEN(heat): as much from below as on the Earth, by the pull
    const double all=w.waterKm>0 ? w.waterKm : 3.7*std::max(.1,sea)/.71; o.iceKm=std::min(567*std::log(273/T)/o.heatWm2/1000,all*.95); o.waterKm=all-o.iceKm; o.bottomMPa=(920*o.iceKm+1030*o.waterKm)*g/1000; o.roof=o.bottomMPa>110; return o; }

/// The level of a giant where water is liquid, and what the gas lifts there.
struct Clouds { bool level=false; double bar=0, airKg=0, liftKg=0, light=0; };      // level: there is one; who can live there: living() of Adrift.h
inline constexpr double kLivedK=288;
/// Dry air of hydrogen warms downwards as p^0.29, heavier gas more slowly. Nothing is lighter than hydrogen, so what lifts is the helium, and all that is heavier, left out of the bag; the warmth in it adds little.
inline Clouds clouds(const World& w, double lightPermille) {
    Clouds o; o.bar=w.bar>0 ? w.bar : std::pow(kLivedK/std::max(20.,w.barK),w.mu/2.3/.29); o.level=w.kind==World::giant && o.bar>.3 && o.bar<200; o.airKg=o.bar*1e5*w.mu*1e-3/(8.314*kLivedK); o.liftKg=o.airKg*(1-2.016/w.mu);
    o.light=lightPermille/1000*std::exp(-.30*std::sqrt(o.bar)); return o; }      // GIVEN(haze): what the clouds above let through
/// The bag that carries so much: its radius in metres when there are n of them, and what they weigh themselves. radius 0: no size of it flies.
struct Bags { double radiusM=0, skinKg=0; };
inline Bags bags(double liftKg, double loadKg, int n=1) {
    constexpr double skin=.12;      // GIVEN(skin): kilograms of a square metre of living skin, a tenth of a millimetre thick
    Bags o; double lo=3*skin/std::max(liftKg,1e-6), hi=400; const auto over=[&](double r) { return n*(4./3*3.14159265*r*r*r*liftKg-4*3.14159265*r*r*skin)-loadKg; }; if (over(hi)<0) return o; for (int i=0;i<60;++i) { const double m=(lo+hi)/2; (over(m)<0 ? lo : hi)=m; } o.radiusM=hi; o.skinKg=n*4*3.14159265*hi*hi*skin; return o; }

/// How much skin in the sun keeps one who thinks alive, square metres; the body is as thick as a hand is broad.
/// Leaves keep a twentieth of the light that falls; a cold-blooded body of M kilograms spends 0.4 M^0.75 watts at 25 degrees, twice as much for every ten more, a brain of half a kilogram five.
inline double skinInSun(double lightPermille, double warmC, bool locked) {
    const double keeps=9.4*lightPermille/1000*(locked ? 2 : 1), warm=std::pow(2,(warmC-25)/10); double A=.05; while (A<60 && keeps*A<5+.4*std::pow(40*A,.75)*warm) A*=1.03; return A; }

/// How strong the planet's own magnetic field is beside ours. GIVEN(field): stirred by the turning, larger where the core is.
inline double field(double gravityG, double dayHours, bool locked) { return std::clamp(std::pow(gravityG,1.5)*(locked ? .15 : std::sqrt(24/std::max(4.,dayHours))),0.,6.); }

} // namespace aiverse::genesis::minds
