// The ridge where flight 123 fell in 1985: the small flat place with its stone is tools/landmarks/osutaka.py. The forest of the climate stops before it, here
// spruces and birches close the ring round it. None is a tree of the map: where each stands is drawn.
#pragma once
namespace genesis::town::places {
/// Metres to the right of whoever looks up the slope, and up it: 244 degrees from north.
inline constexpr Spot osutakaAt(double right, double up) { return {-.4384*right-.8988*up,.8988*right-.4384*up}; }
inline constexpr Spot kOsutaka[]={osutakaAt(-34,-26),osutakaAt(34,-26),osutakaAt(34,34),osutakaAt(-34,34)};
inline void osutaka(Dresser& d) {
    std::uint32_t s=123; const auto any=[&] { s=s*1664525u+1013904223u; return double(s>>8)/double(1u<<24); };
    for (double up=-24;up<34;up+=4.6) for (double right=-33;right<34;right+=4.6) {
        const double x=right+(any()-.5)*3.6, y=up+(any()-.5)*3.6, age=.35+any()*.6, kind=any();
        if (std::abs(x)<14 && y<9) continue;            // the flat place and the view from the valley
        const Spot p=osutakaAt(x,y); d.tree(p.e,p.n,float(age),kind<.62 ? 2 : kind<.85 ? 1 : 0);
    }
}
}
