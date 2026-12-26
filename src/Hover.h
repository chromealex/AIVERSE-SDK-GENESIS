#pragma once
// GENESIS, what a carrier needs to go without touching what lies under it, by the two ways that are neither blades nor wings: air pressed under it, or magnets over a way of metal (Afloat.h). How broad the
// cushion, how much air runs out round its rim and what fan brings it back; how large the magnets, how thick their iron, how high the beam they hold on to. Nothing else holds a thing up: no force is made up here.
// docs/cart.md
//
//   const auto h=hover::cushion(then, {.kg=700, .mps=20, .longM=3, .wideM=1.4, .roomM=2.4, .airKgM3=1.2, .gravity=9.8, .drag=.1});      // h.pressPa, h.fanM, h.skirtM
//   const auto h=hover::magnets(then, hang, {...});                                                                                      // hang: carriage::Hanging, of the way that won
#include "Carriage.h"

namespace aiverse::genesis::hover {
using goods::Make;
enum class Kind : std::uint8_t { None, Cushion, Pulled, Pushed, Frozen };      // the last three in the order of afloat::Way
struct Ask { double kg=500, mps=20, longM=3, wideM=1.4, roomM=2.4, airKgM3=1.2, gravity=9.8, drag=.1, watt=.0005, tallM=1.7; };      // roomM: it may be no broader; drag: share of its weight that has to be pushed; watt: work of a year for a watt
struct Form {
    Kind kind=Kind::None; int skirt=0, iron=0, coil=0, beam=0; double pressPa=0, gapM=0, longM=0, wideM=0, watts=0;      // longM, wideM: of the cushion, or of all the magnets on one side
    double aftM=0, skirtM=0, flowM3s=0, fanM=0, fanTurns=0, pushN=0, propM=0; int props=0;                                           // of a cushion: room behind the cabin for what blows, how high its skirt, radius of the fan that fills it and of what pushes it
    int shoes=0; double shoeM=0, yokeM=0, gaugeM=0, sheetM=0, beamM=0, stemM=0;                                             // of magnets: on each side, how long each is, how thick what leads the field back; of the way: between its edges, sheet, how high its beam is and how thick what it stands on
};
// GIVEN(hover-rim): the fingers of a skirt let the air out through a gap of a centimetre, a hole passes six tenths of what it should; a skirt is steady up to a quarter of its breadth and climbs over what is as high as seven tenths of it; a fan moves its air at thirty metres a second.
inline constexpr double kRim=.01, kHole=.6, kSteady=.25, kFan=30, kPi=3.14159265358979;
inline Form cushion(const goods::Then& t, const Ask& a) {
    Form best; double least=1e30; const double N=a.kg*a.gravity; int skin=-1; double thin=1e30; for (const Make m:{Make::Film,Make::Thread,Make::Hide}) { const auto& s=t.of(m); if (s.price>0 && s.price*(1/std::max(s.lasts,.3)+1/t.patience)<thin) { thin=s.price*(1/std::max(s.lasts,.3)+1/t.patience); skin=int(m); } } if (skin<0 || a.airKgM3<=0) return best;
    for (double over=0;over<=.61;over+=.05) { Form f; f.kind=Kind::Cushion; f.skirt=skin; f.gapM=kRim; f.wideM=a.wideM+2*over; if (f.wideM>a.roomM && over>0) break;
        // What pushes it: as large as there is room behind the cabin, for a large round throws much air slowly and asks less for the same push; two side by side turn against each other and steer.
        f.props=f.wideM>.8*a.tallM ? 2 : 1; f.propM=std::min(f.wideM/(2.2*f.props),.42*a.tallM); f.fanM=.25; for (int i=0;i<4;++i) { f.aftM=2.3*f.fanM+.5*f.propM+.1; f.longM=a.longM+2*over*.6+f.aftM; f.skirtM=std::min(kSteady*f.wideM,.35*a.tallM); const double corner=(1-kPi/4)*.6*f.wideM*.6*f.wideM; f.pressPa=N/std::max(f.longM*f.wideM-corner,.1); const double jet=std::sqrt(2*f.pressPa/a.airKgM3), rim=2*(f.longM+f.wideM)*.9; f.flowM3s=kHole*rim*f.gapM*jet; f.fanM=std::max(std::sqrt(f.flowM3s/(kPi*kFan)),.08); }
        f.watts=f.pressPa*f.flowM3s/.65; const double rim=2*(f.longM+f.wideM)*.9; f.fanTurns=std::sqrt(4*f.pressPa/a.airKgM3+900)/(2*kPi*f.fanM); f.pushN=a.drag*N; const double kg=rim*f.skirtM*1.6*1.2+over*2*(f.longM+f.wideM)*4, cost=f.watts*a.watt+kg*thin; if (cost<least) { least=cost; best=f; } }
    if (best.kind==Kind::None) return best; { const double A=best.props*kPi*best.propM*best.propM, v=a.mps, u=-v/2+std::sqrt(v*v/4+best.pushN/(2*a.airKgM3*A)); best.watts+=best.pushN*(v+u)/.75; } return best;
}
/// Magnets as long as the carrier, on both sides. Iron leads the field back, half as thick as a pole is broad where the field is half of what iron bears.
inline Form magnets(const goods::Then& t, int way, const carriage::Hanging& h, const Ask& a) {
    Form f; if (way<0 || h.pa<=0) return f; f.kind=Kind(int(Kind::Pulled)+way); const double N=a.kg*a.gravity; f.gapM=h.gapM; f.pressPa=h.pa; f.longM=.92*a.longM; f.shoes=std::max(2,int(f.longM/.9+.5)); f.shoeM=f.longM/f.shoes*.92; f.wideM=std::max(1.3*N/(h.pa*2*f.shoes*f.shoeM),.04); f.yokeM=std::max(.35*f.wideM,.012); f.iron=int(Make::Iron); f.coil=t.of(Make::Copper).price>0 ? int(Make::Copper) : int(Make::Light); f.watts=h.wattKg*a.kg+h.dragged*(way==0 ? a.mps/50 : 50/std::max(a.mps,1.))*N*a.mps;
    f.gaugeM=.86*a.wideM; f.sheetM=way==0 ? std::max(.25*f.wideM,.01) : .01; double least=1e30; for (const Make m:{Make::Earth,Make::Timber,Make::Iron,Make::Light,Make::Carbon}) { const auto& s=t.of(m); if (s.price<=0 || s.pa<=0) continue; const double thick=std::max(std::sqrt(6*(N/a.longM)*.5*f.gaugeM*.5*cabin::kSafe/(s.pa*(m==Make::Earth ? .2 : 1))),.03), cost=thick*s.dense*s.price*(1/std::max(s.lasts,.3)+1/t.patience); if (cost<least) { least=cost; f.beam=int(m); f.beamM=thick; } }      // what is baked bears a fifth of its strength where it is pulled
    f.stemM=std::max(.34*f.gaugeM,.08); return f;
}
} // namespace aiverse::genesis::hover
