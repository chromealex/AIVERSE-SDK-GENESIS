#pragma once
// Where icebergs of the Earth go, in any season. The map of the sea ice does not know: bergs come from glaciers and ice shelves, not from
// frozen sea, they outlive the pack by years and drift with the currents to where the sea never freezes, off Newfoundland for one.
// Laid by hand after the known ways: the currents along Greenland, Baffin Island and Labrador (International Ice Patrol), the coastal current
// round Antarctica and the way out of the Weddell Sea past the South Orkneys to South Georgia.
#include "Tile.h"
#include <algorithm>
#include <cmath>

namespace genesis::planet {

/// many: how full the cells of kBergCells are, 1 as full as inside the pack, over 2 where hardly one is empty; great: the same of the great ones.
struct Haunt { double many=0, great=0; };
inline Haunt bergHaunt(const Vec& up) {
    struct Way { double lat, lon, toLat, toLon, wideKm, many, great; };          // a straight piece; it thins out over its width
    static constexpr Way ways[]={
        // West Greenland: from the glaciers of Disko Bay and Melville Bay, round by Baffin Island, down to Labrador and the Grand Banks.
        {69.2,-51.4,69.05,-53.4,55,2.6,1.6}, {69.0,-53.6,71.5,-57.5,120,.6,.45}, {71.5,-57.5,75.6,-61.5,130,.9,.7}, {75.6,-61.5,76.3,-70,110,.8,.6}, {76.3,-70,72.0,-73.0,110,.6,.4},
        {72.0,-73.0,67.0,-61.0,100,.6,.35}, {67.0,-61.0,61.0,-62.0,110,.55,.3}, {61.0,-62.0,55.5,-57.0,110,.55,.3}, {55.5,-57.0,51.5,-53.5,110,.6,.35}, {51.5,-53.5,48.0,-51.0,130,.6,.35}, {48.0,-51.0,44.5,-49.0,110,.25,.08},
        // East Greenland, Scoresby Sund to Cape Farewell.
        {79.0,-16.0,74.5,-17.0,90,.6,.4}, {74.5,-17.0,70.4,-21.0,90,.7,.5}, {70.4,-21.0,65.6,-36.5,80,.7,.5}, {65.6,-36.5,59.8,-42.5,80,.7,.4}, {59.8,-42.5,61.5,-49.5,70,.5,.2},
        // Out of the Weddell Sea.
        {-64.0,-54.0,-61.0,-46.0,300,.8,.9}, {-61.0,-46.0,-55.2,-35.0,260,.6,.7}, {-55.2,-35.0,-51.0,-22.0,260,.3,.3},
        // Before the great shelves: Ronne and Filchner, Brunt, Ross, Amery, Larsen, the glaciers of the Amundsen Sea.
        {-74.8,-60.0,-76.8,-34.0,170,1.6,1.5}, {-76.0,-30.0,-71.0,-10.0,150,1,1}, {-77.6,-170.0,-76.8,170.0,200,1,1}, {-68.2,71.0,-66.8,78.0,200,1,1}, {-66.0,-59.0,-70.5,-59.5,150,1,1}, {-73.8,-102.0,-72.8,-116.0,170,1,1}};
    const auto smooth=[](double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.0,1.0); return t*t*(3-2*t); };
    // The coastal current carries them all round Antarctica; north of sixty few are left, and more of them in the Atlantic.
    const double lat=latitude(up), ring=smooth(-58,-65,lat); Haunt o{.55*ring,.45*ring};
    if (lat>-48 && lat<43) return o;
    for (const auto& w:ways) {
        if (std::fabs(lat-(w.lat+w.toLat)*.5)>std::fabs(w.lat-w.toLat)*.5+w.wideKm/55.+2) continue;
        const Vec a=direction(w.lat,w.lon), b=direction(w.toLat,w.toLon), way=b-a; const double t=std::clamp(dot(up-a,way)/dot(way,way),0.0,1.0), km=length(up-normalize(a+way*t))*6371, k=smooth(w.wideKm,w.wideKm*.45,km);
        o.many=std::max(o.many,w.many*k); o.great=std::max(o.great,w.great*k);
    }
    return o;
}

} // namespace genesis::planet
