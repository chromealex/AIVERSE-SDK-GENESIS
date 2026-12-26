#pragma once
// Trees that a people plants along its streets, where they pay: whoever walks in the sun of a hot noon gets on slower, and a crown over the way gives those hours back. No renderer; tests/Avenue.cpp.
//   const auto r=avenue::row(folk, busy, wideM);      busy: hours a day that all of them together spend on one metre of the street
//   if (r.everyM>0) ...                        a tree r.highM high with a crown r.crownM across stands every r.everyM metres
// Nothing is told about a climate: in the cold, under water, among those who live on light, and where hardly anybody goes, no tree pays for its pit.
#include "Later.h"
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::avenue {

struct Row { double everyM=0, highM=0, crownM=0, girthM=0, gives=0, costs=0; };      // gives, costs: hours a year for one tree

/// Share of their pace the heat takes; sun: 0 in the shade .. 1 under a clear noon like ours.
// GIVEN(avenue-heat): work in the heat goes by the wet bulb with the globe beside it (ISO 7243): the wet bulb stands 2 degrees under the air where it rains all year and 11 where it never does, full sun adds 4; from 26 degrees on they slow down, at 34 two thirds of the pace are gone; who lives in a warmer land bears .55 of what it is warmer than ours.
inline double slowed(const later::Folk& f, double airC, double sun) {
    const auto& p=f.place; const double wet=airC-2-9*std::clamp((1400-p.rainMm)/1300,0.,1.), feels=.7*wet+.3*airC+4*sun; return .67*std::clamp((feels-26-.55*(p.warmC-15))/8,0.,1.);
}
/// Hours lost by one who spends an hour of daylight in the open, over the whole year: under the sky less in the shade.
inline double lost(const later::Folk& f) {
    const auto& p=f.place; const double pi=3.14159265358979, clear=f.light*(.4+.6*p.clear), low=dmath::cos(p.latDeg*pi/180); double sum=0;
    for (int s=0;s<12;++s) for (int h=0;h<8;++h) { const double a=(h+.5)/8*pi, C=p.warmC+p.seasonC*dmath::cos((s+.5)/12*2*pi)+p.dayC*dmath::sin(a), sun=std::clamp(clear*low*dmath::sin(a),0.,1.6); const auto takes=[](double v) { return v/(1-v); }; sum+=takes(slowed(f,C,sun))-takes(slowed(f,C,0)); }
    return std::max(0.,sum/96);
}
// GIVEN(avenue-tree): the crown is .55 of the height across, the trunk a thirtieth of it thick; seven tenths of those who pass under it find its shade, half of them on each side; it is planted in 8 hours of bare hands and asks for 1.5 a year, lives 60 years and gives nothing for a time in proportion to its height; below 500 mm of rain a year the rest is brought to it, .004 hours a litre. Not over .6 of what the tallest plants of the land reach.
/// wideM: of the street; a row stands on each side of it, and a crown reaches half over the way.
inline Row row(const later::Folk& f, double busy, double wideM) {
    Row best; const auto& p=f.place; if (!(busy>0) || !(p.grow>.05) || p.still || f.who.basks || f.who.moves==hollows::Moves::Floats || f.who.moves==hollows::Moves::Swims) return best; const double each=lost(f); if (!(each>0)) return best;
    const double tallest=.6*(p.treeM>0 ? p.treeM : 25*p.grow), hand=std::sqrt(std::max(1.,f.hand)); double most=0;
    for (int k=1;k<=6;++k) { const double high=tallest*k/6, crown=.55*high; if (high<1.6*f.who.highM) continue; const double grows=std::min(.8,.02*high/std::max(.2,p.grow)), dry=std::max(0.,500-p.rainMm)*.785*crown*crown;
        const double gives=.5*.7*std::min(1.,crown/std::max(wideM,.5))*(1-grows)*365*busy*crown*each, costs=((8+.5*high)/60+1.5+.05*high+.004*dry)/hand; if (const double v=(gives-costs)/crown; v>most) { most=v; best={1.15*crown,high,crown,high/30,gives,costs}; } }
    return best;
}

} // namespace aiverse::genesis::avenue
