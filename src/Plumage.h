#pragma once
// GENESIS: the feathers of a wing. How broad one is, how many stand side by side, how thick its shaft: what holds the air's push with the least horn. A shaft is a beam that is held at the
// arm and loaded along its whole length; a barb is a small beam that is held at the shaft and loaded from there to the edge of the vane. Broad vanes need few shafts and thick barbs, narrow
// ones many shafts and thin barbs; between the two lies the lightest wing.
//
//   auto p=plumage::wing({.kg=.3,.areaM2=.06,.spanM=.3,.chordM=.13,.g=9.81}); p.vanes, p.vaneM, p.shaftM, p.kgM2
//
// Checked in tests/Cloak.cpp against eight birds, from a hummingbird to an albatross. One number, the weight of a barb, was set by them: it moves all counts together, and how they grow from bird to bird is what is tested. Seven come out within a tenth; an albatross gets 80 instead of its 44, nobody knows yet why.
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::plumage {
/// areaM2: of all its wings, one side; spanM, chordM: of this one, from its root to its tip and from the arm to the rear edge.
struct Wing { double kg=.3, areaM2=.06, spanM=.3, chordM=.13, g=9.81; };
/// slot: 0..1, how far the outermost ones stand apart like fingers; covered: share of the chord that small feathers cover, where the flight feathers are round shafts yet and no vanes.
struct Vanes { int vanes=0; double vaneM=0, shaftM=0, kgM2=0, slot=0, covered=.35; };

// GIVEN(horn-beams): horn of 2.5 GPa and 1300 kg/m3 [Bonser & Purslow 1995]; a wing takes three times the weight of its bird; what bends by three twentieths of its length still works; barbs stand
// .3 mm apart, thin plates on edge that weigh a quarter of round ones as stiff; a shaft is filled with foam to a third and thins out to two fifths of its weight; by the horn a skin makes and by strokes followed one by one.
inline double heavy(double w, double push, double longM, double& shaft) {
    const double pi=3.141592653589793, stiff=2.5e9, bends=.15, apart=3e-4, held=std::max(longM,1e-4); shaft=std::sqrt(std::sqrt(64/(pi*.5)*push*w*held*held*held/(8*stiff*bends))); const double half=.75*w, barb=std::sqrt(std::sqrt(64/pi*push*apart*half*half*half/(8*stiff*bends)));      // neighbours cover each other by a third
    return 1300*(pi/4*shaft*shaft*.33*.4/w+pi/4*barb*barb*.23*1.5/apart); }
inline Vanes wing(const Wing& q) {
    Vanes o; if (!(q.areaM2>0) || !(q.spanM>0) || !(q.chordM>0)) return o; const double push=3*q.kg*q.g/q.areaM2; double best=1e300; for (int n=5;n<=90;++n) { const double w=q.spanM/n; double shaft=0; const double kg=heavy(w,push,q.chordM,shaft); if (kg<best) { best=kg; o.vanes=n; o.vaneM=w; o.shaftM=shaft; o.kgM2=kg; } }
    // Fingers at the tip spread the whirl that a short broad wing leaves behind it; a long narrow one has little of it, and gaps only cost it lift [Tucker 1993].
    // GIVEN(fingers): from a wing seven times as long as broad to one of four; by the whirls behind a wing followed by themselves.
    const double slender=2*q.spanM/q.chordM; o.slot=std::clamp((7-slender)/3,0.,1.); return o; }

/// A fan at the end of the trunk that holds its nose where it is when a gust lifts it: what a tail does goes by its area and by how far behind the wings it stands. longM: of its feathers; wide: of the end they grow from.
// GIVEN(rudder): area times arm a third of that of the wings times their chord, spread to 26 degrees on either side; the flight reckoned in Descent.h does not ask for it yet. By a flight held against gusts.
struct Fan { double longM=0, areaM2=0, half=.45; };
inline Fan fan(double wingsM2, double chordM, double armM, double wideM) { Fan o; if (!(wingsM2>0) || !(armM>0)) return o; for (int i=0;i<4;++i) { o.areaM2=.33*wingsM2*chordM/(armM+.5*o.longM); o.longM=(-wideM+std::sqrt(wideM*wideM+4*o.half*o.areaM2))/(2*o.half); } return o; }
} // namespace aiverse::genesis::plumage
