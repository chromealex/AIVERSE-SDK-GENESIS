#pragma once
// The rock in the walls of the canyons of Mars: lava on lava, some of it hard and most of it hidden. Orbiters saw layers from the edge of the plateau down for kilometres,
// each some metres to some tens of metres thick, whose hard ones stand out as walls with rubble under them (McEwen et al. 1999, Nature 397, 584). They show on the
// spurs; what falls from them lies in the hollows between, as steep as it rests. Which bed is hard at which height is not known, so that is drawn; the spurs and
// the hollows are measured (tools/mars/canyons.py).
#include "Ledges.h"
#include "Tile.h"

namespace genesis::planet {
struct Lavas {
    static double ramp(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    /// Whether this is the country of the canyons, from Noctis Labyrinthus to the chaos in the east; `share` fades at its edge.
    static bool at(Vec d, double& share) {
        if (d.y>.04 || d.y<-.33) return false;
        const double lat=latitude(d), lon=longitude(d); share=ramp(-18,-17,lat)*ramp(1.5,.5,lat)*ramp(-111,-110,lon)*ramp(-36,-37,lon); return share>0;
    }
    /// Something that changes with the height alone, 0..1, over `thick` metres.
    static double along(double y, double thick, int way) {
        const double a=y/thick, i=std::floor(a), p=Ledge::part(i,way); return p+(Ledge::part(i+1,way)-p)*ramp(0,1,a-i);
    }
    /// How hard the rock is `y` metres over the zero of the maps: packs of hard flows, and single ones between them.
    static double hard(double y) { return std::clamp(.12+.75*along(y,310,21)+.45*(along(y,85,22)-.5),0.,1.); }
    /// Its brightness against the wall around it, -.5...5.
    static double tone(double y, double thick, int size) { return along(y,thick,size+7)-.5; }
};
} // namespace genesis::planet
