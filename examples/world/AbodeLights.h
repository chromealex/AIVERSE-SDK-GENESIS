#pragma once
// The lights on the ways of a settlement, as its people came to them (src/Lamps.h): carried in the file of its houses (Found.h, "LMP1") and in the town, and put along every way by how many pass it in a night.
//   along(town, year, unit, form, stand, lit);        nothing where nothing was reckoned, and nothing where it does not pay them
#include "AbodeForm.h"

namespace genesis::world::abode {
/// What a body so hot looks like, the brightest of the three at one; 0: cells that shine, as those of the sea do.
inline Rgb warm(double kelvin) { if (kelvin<=0) return {.16,1.,.78}; const auto at=[&](double nm) { return 1/(std::pow(nm/550,5)*(std::exp(1.4388e7/(nm*kelvin))-1)); }; const double day[]{1/(std::pow(610/550.,5)*(std::exp(1.4388e7/(610*6500.))-1)),1/(std::exp(1.4388e7/(550*6500.))-1),1/(std::pow(465/550.,5)*(std::exp(1.4388e7/(465*6500.))-1))}; Rgb c{at(610)/day[0],at(550)/day[1],at(465)/day[2]}; const double most=std::max({c[0],c[1],c[2]}); for (auto& v:c) v/=most; return c; }

// GIVEN(lamp-look): how a lamp is made: a bowl two hands wide, a pane round a wick, a hood over what a current lights, a bead of tissue. By the crafts of the people, as its houses are.
inline Form light(const lamps::Light& l, const Style& s) {
    using Kind=aiverse::genesis::fabric::Kind; Form f; const double u=s.unit, h=l.high, r=std::max<double>(l.thick,.015); const auto glow=lamps::Glow(l.glow); const auto hold=lamps::Hold(l.hold); const auto kind=Kind(l.of); const Rgb c=warm(l.kelvin); const Colour shine{float(c[0]),float(c[1]),float(c[2]),1}, dark{.09f,.095f,.10f,.5f}; const bool iron=kind==Kind::Metal; const Colour body=iron ? dark : tone(kind==Kind::Bone ? Rgb{.72,.67,.56} : s.timber); const Stuff of=iron ? kIron : kind==Kind::Bone ? kShell : kind==Kind::Timber ? kLog : kRind;
    const double size=glow==lamps::Glow::Bowl ? .20 : glow==lamps::Glow::Wick ? .13 : glow==lamps::Glow::Living ? .10+.03*l.lumen : .10+.03*std::sqrt(l.lumen/400), arm=glow==lamps::Glow::Current && h>2.5 ? std::min(.18*h,1.2) : 0;
    for (int far=0;far<2;++far) { Mesh& m=far ? f.far : f.near; const int n=far ? 3 : 8; m.lit(1,0,.4,.3); V at{0,0,h};
        if (hold==lamps::Hold::Line) { const double half=1.6*u; for (int g:{-1,1}) m.pipe({0,g*half,-.4},{0,g*half,h+.15},r,body,as(of),n); m.pipe({0,-half,h+.1},{0,half,h+.1},.012,tone({.2,.18,.15}),as(kRope),far ? 3 : 4); }
        else if (hold!=lamps::Hold::Low) { if (far) m.pipe({0,0,-.4},{0,0,h},r,body,as(of),n); else m.turned({0,0,0},{0,0,1},{{r,-.5},{r,.1*h},{r*.8,.5*h},{r*.6,h}},n,body,as(of)); if (arm>0) { at={arm,0,h+.15*arm}; m.pipe({0,0,h-.02},at,r*.5,body,as(of),far ? 3 : 5); } }
        if (far) { m.block(at+V{0,0,size*.6},{size,size,size*.6},shine,as(kLamp)); continue; }
        switch (glow) {
            case lamps::Glow::Bowl: m.turned(at,{0,0,1},{{size*.3,-.02},{size,.10},{size*1.1,.16}},n,iron ? dark : tone({.34,.20,.13}),as(iron ? kIron : kClay)); m.turned(at+V{0,0,.12},{0,0,1},{{size*.9,0},{size*.55,.12},{0,.34}},6,shine,as(kLamp)); break;
            case lamps::Glow::Wick: m.turned(at,{0,0,1},{{size*.8,-.02},{size,.03},{size,.05}},n,dark,as(kIron)); m.turned(at+V{0,0,.05},{0,0,1},{{size*.75,0},{size*.9,.2}},n,shine,as(kLamp)); m.turned(at+V{0,0,.25},{0,0,1},{{size*1.25,0},{0,.14}},n,dark,as(kIron)); break;
            case lamps::Glow::Living: m.turned(at,{0,0,1},{{size*.4,-.03},{size,size*.6},{size*.9,size*1.4},{0,size*2.2}},n,shine,as(kGlow)); break;
            default: m.turned(at,{0,0,1},{{size*.4,size*.9},{size*1.7,size*.1},{size*1.7,0}},n,dark,as(kIron)); m.turned(at,{0,0,1},{{0,-size*.55},{size*.8,-size*.3},{size*.9,size*.1}},n,shine,as(kLamp)); } }
    f.high=h+.4; f.until=60; f.least=5; return f; }

/// How strongly it lights the map of the town, where 1 is a lamp of some eight hundred lumens.
// GIVEN(lamp-map): the map of light spans less than the eye does: it goes with the third root, not with the light itself. By the exposure of the scene.
inline double strong(const lamps::Light& l) { return std::clamp(std::cbrt(double(l.lumen)/800),.12,1.5); }

/// Along every way there is in that year, on its sides by turns. A path has a third of the crowd of a common way, one that is paved or wider thrice as much.
// GIVEN(way-crowd): those shares. By who goes where, once the ways of a town tell how many pass them.
template<class Make, class Stand, class Lit> void along(const Town& t, double year, const Style& s, Make&& form, Stand&& stand, Lit&& lit) {
    if (t.lights.empty()) return; const lamps::Light* first=nullptr; for (const auto& l:t.lights) if (l.year<=year) first=&l; if (!first) return; const double each=std::max(5.,kPi*t.radius*t.radius/std::max(t.population,1.)), common=lamps::passes(first->trips,each,t.population); constexpr double share[]{1/3.,1,3,3};
    for (const auto& w:t.ways) { if (year<w.built || year>=w.gone) continue; const lamps::Light* l=lamps::on(t.lights,year,common*share[std::clamp(w.grade,0,3)]); if (!l) continue; const std::string key="light"+std::to_string(l-t.lights.data()); const int k=form(key,[&,l] { return light(*l,s); }); double left=l->apart*.4; int side=1; const bool across=lamps::Hold(l->hold)==lamps::Hold::Line;
        for (std::size_t i=0;i+1<w.line.size();++i) { const auto a=w.line[i], b=w.line[i+1]; const double len=std::hypot(b[0]-a[0],b[1]-a[1]), dx=(b[0]-a[0])/std::max(len,1e-6), dy=(b[1]-a[1])/std::max(len,1e-6); while (left<len) { const double out=across ? 0 : w.width/2+.4, x=a[0]+dx*left-dy*side*out, y=a[1]+dy*left+dx*side*out; if (std::hypot(x,y)<t.radius) { stand(k,x,y,std::atan2(-dx*side,dy*side),.1,.1,chance(i,unsigned(left))); lit({x,y,strong(*l),l->high},l->kelvin); } left+=l->apart; side=-side; } left-=len; } } }
} // namespace genesis::world::abode
