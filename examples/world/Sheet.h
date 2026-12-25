#pragma once
// A tile of ground as it travels from a worker of the page to the viewer.
#include "../planet/Tile.h"
#include <algorithm>

namespace genesis::world {
// Metal keeps a picture of 129 texels as if it were 192: 121 fit into 128 and take less than half of the memory.
inline constexpr int kGrid=120;                 // steps of the ground across a tile, one texel each
inline constexpr int kMesh=40;                  // quads of the mesh across a tile; its half is a multiple of four, for the quarters and their bounds
inline constexpr int kTexels=kGrid+1;
inline constexpr std::uint8_t kCrown[3]={46,56,38};      // look of a common wood from above, square root of linear
struct Knot { float at[3], morph, sea, was=0; };       // from the tile's centre, body axes, m; way to the parent's mesh; sea level over the ground, or the upright of a folded body, packUp(); way to the ground that was drawn there before (Ground::arrive)
inline constexpr int kKnots=(kMesh+1)*(kMesh+1)+4*(kMesh+1);        // the skirt after the grid
struct Sheet {
    double centre[3];                           // body axes, m
    double across[3], along[3];                 // unit axes of the tile at its centre
    float reach, low, high, slope;              // of the mesh from the centre; heights; the scale of the normals
    float folded;                               // 1: a body that hangs over itself (planet::Surface::folded), `low` and `high` are then ways from its middle less the radius
    float coast;                                // above 0: the sea stands over some of it, a basin that no sea reaches does not count
    float beds;                                 // above 0: the rock lies in beds that are seen in a wall (planet::Surface::ledged)
    float seen;                                 // above 0: the colour is a satellite's own picture (planet/Scars.h), crowns and all
    float mire;                                 // how much of it is, where it is most, a bog or a swamp (planet/Marsh.h), 0..1
    float water[7];                             // of the sea and the lakes at the middle: above 0 measured; colour, linear; how thick 0..1; shares of silt, algae (planet/Murk.h). Peat is the rest
    Knot knots[kKnots];
    float deep[(kMesh+1)*(kMesh+1)];            // metres of a river or a lake over its bed, whose mesh lies at the water; on the banks below 0, how far they stand over it; -1e9: nobody knows of any there
    std::uint8_t murk[(kMesh+1)*(kMesh+1)];     // how thick that water is with silt (planet/Turbid.h), 0 clear .. 255
    std::uint8_t form[kTexels*kTexels*4];       // normal across and along, trees, depth of the sea: 128 at the shore, 2 steps of the ground is 127 away; on a body without a sea half the open part of the sky
    std::uint8_t look[kTexels*kTexels*4];       // colour, snow
    std::uint8_t kind[kTexels*kTexels*4];       // sand, ice, rock, grass; the rest is soil or regolith; sand + rock over 255: skin of lava
};
/// A unit direction in one number of 24 bits, on an octahedron: finer than a thousandth. The ground's vertex shader reads it back.
inline float packUp(planet::Vec d) {
    const double k=1/(std::fabs(d.x)+std::fabs(d.y)+std::fabs(d.z)); double u=d.x*k, v=d.z*k;
    if (d.y<0) { const double w=u; u=(1-std::fabs(v))*(w<0 ? -1 : 1); v=(1-std::fabs(w))*(v<0 ? -1 : 1); }
    return float(std::floor((u*.5+.5)*4095+.5)*4096+std::floor((v*.5+.5)*4095+.5));
}
inline planet::Vec unpackUp(float q) {
    const double a=std::floor(q/4096.), u=a/4095*2-1, v=(q-a*4096)/4095*2-1, y=1-std::fabs(u)-std::fabs(v), t=std::max(-y,0.);
    return planet::normalize({u+(u<0 ? t : -t),y,v+(v<0 ? t : -t)});
}
} // namespace genesis::world
