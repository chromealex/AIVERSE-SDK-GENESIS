#pragma once
// A tile of ground as it travels from a worker of the page to the viewer.
#include "../planet/Tile.h"

namespace genesis::world {
// Metal keeps a picture of 129 texels as if it were 192: 121 fit into 128 and take less than half of the memory.
inline constexpr int kGrid=120;                 // steps of the ground across a tile, one texel each
inline constexpr int kMesh=40;                  // quads of the mesh across a tile; its half is a multiple of four, for the quarters and their bounds
inline constexpr int kTexels=kGrid+1;
inline constexpr std::uint8_t kCrown[3]={46,56,38};      // look of a common wood from above, square root of linear
struct Knot { float at[3], morph, sea; };       // from the tile's centre, body axes, m; way to the parent's mesh; sea level over the ground
inline constexpr int kKnots=(kMesh+1)*(kMesh+1)+4*(kMesh+1);        // the skirt after the grid
struct Sheet {
    double centre[3];                           // body axes, m
    double across[3], along[3];                 // unit axes of the tile at its centre
    float reach, low, high, slope;              // of the mesh from the centre; heights; the scale of the normals
    float seen;                                 // above 0: the colour is a satellite's own picture (planet/Scars.h), crowns and all
    Knot knots[kKnots];
    std::uint8_t form[kTexels*kTexels*4];       // normal across and along, trees, depth of the sea: 128 at the shore, 2 steps of the ground is 127 away; on a body without a sea half the open part of the sky
    std::uint8_t look[kTexels*kTexels*4];       // colour, snow
    std::uint8_t kind[kTexels*kTexels*4];       // sand, ice, rock, grass; the rest is soil or regolith; sand + rock over 255: skin of lava
};
} // namespace genesis::world
