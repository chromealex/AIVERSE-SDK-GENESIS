#pragma once
// A swarm of collectors round a star, up to a whole Dyson sphere: what one gives on its orbit, what it costs in matter and in work, how the swarm grows
// year by year, and what it does to the light of the planets. Nothing here says that a people wants one or when: whoever decides asks for the numbers.
//
//   const Sun sun=sunOf(5600,.93,.96);
//   const Sheet sheet=sheetOf(Make::Mirror,4,900);                  // g/m2 and the heat it bears: nation::means() of a people
//   const Orbit o=bestOrbit(sun,sheet);                              // o.wattsM2, o.costJM2, o.paysBackDays, o.kelvin; o.au 0: it bears no orbit
//   Swarm s; s.au=o.au;                                              // then every year: how much force and how many machines are given to it
//   grow(s,sun,sheet,bodies,{.years=1,.gaveW=1e13,.gaveKg=1e5,.wantW=1e20});
//   s.powerW, s.cover, s.held (what holds it back), homeLight(s,.3)  // and swarmLook(sun,sheet,s) for a picture
//
// A solid shell does not hold: it has no pull on the star inside it and drifts into it, and no stuff bears its own weight at that size. So these are free
// sheets, each on its own orbit. The balance of light, heat, weight and light pressure is physics. How long machines take to make their own weight, what
// making a kilogram costs and how long a sheet lasts are estimates (docs/star-swarm.md). No engine, no renderer, no files, the same on every machine.
#include "DetMath.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace aiverse::genesis::starswarm {

inline constexpr double kAu=1.495978707e11, kSunW=3.828e26, kSunGM=1.32712440018e20, kSunR=6.957e8, kLight=299792458, kSigma=5.670374419e-8, kPi=3.14159265358979323846, kYear=31557600;

struct Sun { double kelvin=5772, radiusM=kSunR, watts=kSunW, gm=kSunGM; double flux(double au) const { const double r=au*kAu; return watts/(4*kPi*r*r); } };
inline Sun sunOf(double kelvin, double radiusSun, double massSun) { Sun s; const double t=kelvin/5772; s.kelvin=kelvin; s.radiusM=radiusSun*kSunR; s.watts=kSunW*radiusSun*radiusSun*t*t*t*t; s.gm=kSunGM*massSun; return s; }

/// Poured mirrors of metal and glass that feed an engine; living leaves; sails of carbon thread.
enum class Make : std::uint8_t { Mirror, Leaf, Sail };
struct Sheet {
    Make make=Make::Mirror; double kgM2=.004, hotK=900;
    double dark=.9, sheds=.9;               // share of the light it takes in; how well both its faces give off heat
    double turns=.3, fades=.0003;           // share of the light it takes in that becomes power at 300 K, and what every kelvin more takes from that
    double makeJkg=6e7, doubles=4, lasts=60, again=.9;      // work for a kilogram of sheet; years in which machines make their own weight; years a sheet serves; share of a worn one that is made into a new one
    double metal=.35, glass=.65, carbon=0;  // of its weight
};
inline Sheet sheetOf(Make make, double gramsM2, double hotK) {
    Sheet s; s.make=make; s.kgM2=std::max(gramsM2,.05)/1000; s.hotK=hotK;
    if (make==Make::Leaf) { s.dark=.85; s.turns=.12; s.fades=.0004; s.makeJkg=4e7; s.doubles=3; s.lasts=25; s.again=.97; s.metal=.01; s.glass=.04; s.carbon=.45; }      // the rest of a leaf is water, which ice has in plenty
    if (make==Make::Sail) { s.dark=.92; s.turns=.2; s.fades=.0002; s.makeJkg=2e8; s.doubles=6; s.lasts=90; s.again=.95; s.metal=0; s.glass=.02; s.carbon=.95; }
    return s;
}

/// cover: the share of the star's light that the swarm takes, 0..1.
struct Orbit {
    double au=0, flux=0, kelvin=0, turns=0;
    double wattsM2=0;                       // power out of a square metre, at the swarm
    double costJM2=0, paysBackDays=0;       // work to make it, without lifting it off a body, and how soon it gives that back
    double push=0, days=0;                  // the push of light against the pull of the star: from 1 on it needs no orbit at all, it hangs or leaves; its year
    bool holds=false;                       // it bears the heat
};
/// The heat a sheet gives off inwards falls on the swarm again, so the denser it is, the hotter all of them are.
inline Orbit orbitAt(const Sun& sun, const Sheet& sheet, double au, double cover=0) {
    Orbit o; o.au=au; o.flux=sun.flux(au); double turns=sheet.turns;
    for (int i=0;i<24;++i) { o.kelvin=std::sqrt(std::sqrt(o.flux*sheet.dark*(1-turns)/(kSigma*sheet.sheds*(2-std::clamp(cover,0.,1.))))); turns=.5*(turns+std::clamp(sheet.turns*(1-sheet.fades*(o.kelvin-300)),0.,.6)); }
    o.turns=turns; o.wattsM2=o.flux*sheet.dark*turns; o.costJM2=sheet.kgM2*sheet.makeJkg; o.paysBackDays=o.wattsM2>0 ? o.costJM2/o.wattsM2/86400 : 1e9; o.holds=o.kelvin<=sheet.hotK;
    o.push=sun.watts*(2-sheet.dark)/(4*kPi*kLight*sun.gm*sheet.kgM2); const double r=au*kAu, pull=sun.gm*std::max(1-o.push,0.); o.days=pull>0 ? 2*kPi*std::sqrt(r*r*r/pull)/86400 : 0; return o;
}
/// Where a square metre gives most and still bears the heat when the swarm is as dense as `cover`. Not within three radii of the star: its wind and flares.
inline Orbit bestOrbit(const Sun& sun, const Sheet& sheet, double cover=.5) {
    Orbit best; const double near=3*sun.radiusM/kAu; for (double au=near;au<40;au*=1.01) if (const Orbit o=orbitAt(sun,sheet,au,cover);o.holds && o.wattsM2>best.wattsM2) best=o; return best;
}

/// A body that may be taken apart. Leave out those that are lived on.
struct Body {
    double radiusM=1e6, gravity=1.6; bool icy=false;        // m/s2 at its ground
    double wellJkg=0;                       // moons: from their orbit out of the pull of the planet, GM/a/2
    double mass() const { return gravity*radiusM*radiusM/6.67430e-11; }
    double liftJkg() const { return gravity*radiusM+wellJkg; }      // from the ground to where only the star pulls
};
/// Share of a body that can go into such sheets. Rock: a third metal, hardly any carbon; ice of the outer worlds: carbon as in the darkest meteorites.
inline double usable(const Body& b, const Sheet& s) {
    const double metal=b.icy ? .09 : .30, glass=b.icy ? .35 : .60, carbon=b.icy ? .03 : .0005; double o=1; if (s.metal>0) o=std::min(o,metal/s.metal); if (s.glass>0) o=std::min(o,glass/s.glass); if (s.carbon>0) o=std::min(o,carbon/s.carbon); return std::min(o,.9);
}
/// The most that can be thrown off a body, kg of sheet a second. Half of the work stays behind as heat, and its ground must not get hotter than the machines bear.
inline double digs(const Body& b, const Sheet& s) { constexpr double hot=600; const double sheds=4*kPi*b.radiusM*b.radiusM*.9*kSigma*hot*hot*hot*hot; return sheds/(b.liftJkg()/usable(b,s)); }

/// What holds the growth back in the year that was counted last.
enum class Held : std::uint8_t { Nothing, Done, Force, Machines, Heat, Matter, Hot };        // Done: it gives what was wanted; Force: too little power is given; Heat: the bodies cannot be dug faster; Matter: nothing left to dig; Hot: it bears no heat at this orbit
inline constexpr std::array<const char*,7> kHeldNames{"nothing","done","force","machines","heat","matter","hot"};
struct Swarm {
    double au=0, years=0, machinesKg=0, m2=0, cover=0, powerW=0, kelvin=0; Held held=Held::Nothing;
    double spentJ=0, madeKg=0; std::vector<double> dug;     // dug: kg taken from every body of the list
};
struct Give {
    double years=1, gaveW=0, gaveKg=0;      // power from home, and machines sent a year
    double wantW=0, mostCover=1;            // it grows no further than either
    double back=.5;                         // share of its own power that goes into its growth
};
inline double coverOf(double m2, double au) { const double r=au*kAu; return 1-dmath::exp(-m2/(4*kPi*r*r)); }        // sheets on crossing orbits stand in one another's shade
inline double m2Of(double cover, double au) { const double r=au*kAu; return -dmath::log(std::max(1-cover,1e-12))*4*kPi*r*r; }
/// What a swarm of that cover gives, W.
inline double powerOf(const Sun& sun, const Sheet& sheet, double au, double cover) { return sun.watts*cover*sheet.dark*orbitAt(sun,sheet,au,cover).turns; }

/// Worn sheets are replaced first. Of the rest machines make machines, until there are enough of them to end the work in ten years or so, or more than the
/// bodies can feed. When they lack power they make sheets, for a sheet gives its work back in minutes or days.
inline void grow(Swarm& s, const Sun& sun, const Sheet& sheet, const std::vector<Body>& bodies, const Give& g) {
    s.dug.resize(bodies.size(),0.); if (s.au<=0) { s.held=Held::Hot; return; }
    std::vector<std::size_t> order(bodies.size()); for (std::size_t i=0;i<order.size();++i) order[i]=i;
    const auto lift=[&](std::size_t i) { return bodies[i].liftJkg()/usable(bodies[i],sheet); }; std::stable_sort(order.begin(),order.end(),[&](std::size_t a, std::size_t b) { return lift(a)<lift(b); });
    constexpr double serves=40; const int steps=std::max(1,int(g.years*4+.5)); const double dt=g.years/steps, sec=dt*kYear;       // serves: years of a machine
    for (int n=0;n<steps;++n) {
        s.years+=dt; s.machinesKg+=g.gaveKg*dt; s.cover=coverOf(s.m2,s.au); s.powerW=powerOf(sun,sheet,s.au,s.cover); const double each=orbitAt(sun,sheet,s.au,s.cover).wattsM2*(s.m2>0 ? s.cover/(s.m2/(4*kPi*s.au*s.au*kAu*kAu)) : 1);
        double lacks=g.wantW>s.powerW ? (g.wantW-s.powerW)/each : 0; lacks=sheet.kgM2*std::min(lacks,std::max(m2Of(std::min(g.mostCover,.999),s.au)-s.m2,0.));      // kg of new sheets that are wanted
        const double has=(g.gaveW+g.back*s.powerW)*sec, can=s.machinesKg*(dt/sheet.doubles), worn=s.m2*sheet.kgM2*std::min(dt/sheet.lasts,1.), old=std::min(worn*sheet.again,can), broken=s.machinesKg*(dt/serves);
        double feeds=0; bool any=false; for (std::size_t i=0;i<bodies.size();++i) if (const double rest=(bodies[i].mass()-s.dug[i])*usable(bodies[i],sheet);rest>bodies[i].mass()*1e-9) { any=true; feeds+=std::min(rest,digs(bodies[i],sheet)*sec); }
        const double mend=std::min(worn-worn*sheet.again,can-old), left=can-old-mend, keeps=1.5*sheet.doubles*(s.m2*sheet.kgM2+lacks)/sheet.lasts;       // keeps: machines that a finished swarm needs for its worn sheets
        const bool dark=order.empty() || can*(sheet.makeJkg+2*lift(order[0]))>has, sheets=lacks<=left*10/dt || can>feeds+old || dark;
        double toMachines=std::min(left,s.machinesKg<keeps || !sheets ? broken : 0.), toSheets=0; if (sheets) toSheets=std::min(left-toMachines,lacks); else toMachines=left;
        Held held=lacks<=0 ? Held::Done : Held::Machines; const double fresh=mend+toMachines+toSheets;
        double force=has, again=std::min(old,force/sheet.makeJkg), wants=fresh, made=0; bool poor=again<old; force-=again*sheet.makeJkg;
        for (const std::size_t i:order) { if (wants<=0 || poor) break; const Body& b=bodies[i]; const double u=usable(b,sheet), costs=sheet.makeJkg+2*b.liftJkg()/u; double q=std::min({wants,std::max(b.mass()-s.dug[i],0.)*u,digs(b,sheet)*sec});
            if (q*costs>force) { q=force/costs; poor=true; } force-=q*costs; s.dug[i]+=q/u; made+=q; wants-=q; }
        if (poor) held=Held::Force; else if (wants>fresh*1e-6) held=any ? Held::Heat : Held::Matter;
        const double mended=std::min(made,mend), rest=made-mended, part=toMachines+toSheets>0 ? toMachines/(toMachines+toSheets) : 0;
        s.m2+=(again+mended+rest*(1-part)-worn)/sheet.kgM2; s.machinesKg+=rest*part-broken; s.spentJ+=has-force; s.madeKg+=again+made; s.held=held;
    }
    s.cover=coverOf(s.m2,s.au); s.powerW=powerOf(sun,sheet,s.au,s.cover); s.kelvin=orbitAt(sun,sheet,s.au,s.cover).kelvin; if (s.m2>0 && s.kelvin>sheet.hotK*1.001) s.held=Held::Hot;
}

/// What a planet outside the swarm gets. Sheets that pass before it turn their edge to it: the cone of its light is so narrow that this costs the swarm
/// nothing. But the swarm glows with the heat it sheds, and all of that falls on the planet too. To keep it as warm as before they must let through less light.
struct Light { double sees=1, heat=0, warmK=0; };           // sees: starlight against before; heat: from the swarm, in the same measure; warmK: what the planet warms if they let all the light through
inline Light homeLight(const Sheet& sheet, const Swarm& s, double albedo=.3, double planetK=255) {
    Light o; o.heat=s.cover*(1-sheet.dark*sheet.turns); o.sees=std::max(0.,1-o.heat/(1-albedo)); o.warmK=planetK*(std::sqrt(std::sqrt(1+o.heat/(1-albedo)))-1); return o;
}
/// The densest swarm that leaves a planet outside it `keep` of its starlight at the same warmth.
inline double coverFor(const Sheet& sheet, double keep=.7, double albedo=.3) { return std::min(1.,(1-keep)*(1-albedo)/(1-sheet.dark*sheet.turns)); }

/// For a picture. The star as it is seen from outside, and the bands of orbits that the sheets keep to.
struct Band { double au=0, tilt=0, node=0, wide=0, cover=0, built=1, turnDays=0; };      // tilt, node, wide: radians; wide: half of its width seen from the star; cover: of the ground of the band; built: how much of its round has sheets
struct Look { double visible=1, heatK=0, heatW=0; std::vector<Band> bands; };       // visible: light of the star that comes through
inline Look swarmLook(const Sun& sun, const Sheet& sheet, const Swarm& s, std::uint64_t seed) {
    Look o; o.visible=1-s.cover; o.heatK=s.kelvin; o.heatW=sun.watts*s.cover*(1-sheet.dark*orbitAt(sun,sheet,s.au,s.cover).turns); if (s.m2<=0) return o;
    const auto chance=[&](std::uint64_t k) { std::uint64_t z=seed+k*0x9e3779b97f4a7c15ull; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return double((z^z>>31)>>11)*0x1p-53; };
    const auto tilted=[](double c) { return dmath::atan2(std::sqrt(std::max(1-c*c,0.)),c); }; const double year=orbitAt(sun,sheet,s.au,s.cover).days;
    // Mirrors stand in close ranks and fill one ring after another; leaves drift in crowds at any tilt; sails cross like the threads of a web. The light
    // that n bands stop together is 1-exp(-sum of sin(wide)*cover*built), for a band is over sin(wide) of the ball.
    const double depth=-dmath::log(std::max(1-s.cover,1e-12)), dense=sheet.make==Make::Mirror ? .9 : sheet.make==Make::Leaf ? .55 : .75; constexpr int most=40; double wide=sheet.make==Make::Mirror ? .03 : sheet.make==Make::Leaf ? .10 : .035;
    if (const double all=most*dense*dmath::sin(wide);depth>all) wide=std::min(depth/all*wide,.45);
    const double each=dmath::sin(wide)*dense; const int n=std::clamp(sheet.make==Make::Leaf ? int(most*std::sqrt(s.cover)*1.2)+1 : int(std::ceil(depth/each)),std::min(most,int(std::ceil(depth/each-1e-9))),most); double left=depth;
    for (int i=0;i<n;++i) { Band b; b.tilt=sheet.make==Make::Leaf ? tilted(1-chance(2*std::uint64_t(i)+1)) : sheet.make==Make::Sail && i%2 ? -tilted(1-(i+.5)/most) : tilted(1-(i+.5)/most); b.node=sheet.make==Make::Leaf ? 2*kPi*chance(2*std::uint64_t(i)+2) : i*2.399963229728653; b.wide=wide; b.au=s.au*(1+.004*i); b.turnDays=year*(1+.006*i);
        if (sheet.make==Make::Leaf) b.cover=std::min(depth/n/dmath::sin(wide),1.); else { b.cover=std::min(std::max(dense,depth/n/dmath::sin(wide)),1.); b.built=std::clamp(left/(dmath::sin(wide)*b.cover),0.,1.); } left-=dmath::sin(wide)*b.cover*b.built; o.bands.push_back(b); }
    return o;
}
}
