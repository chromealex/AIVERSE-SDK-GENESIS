#pragma once
// A building as its parts: what stands where, how large, out of what and how it is joined. Whoever thinks of the building (Shelter.h) fills it in, whoever shows it
// (examples/world/AbodeParts.h) reads it. No reasons here and no picture. Metres and radians; x forward, y to the left, z up from the ground at the middle.
#include <array>
#include <cstdint>
#include <vector>

namespace genesis::world::building {

/// Shell: a wall round a room, open or closed over it. Post: a leg, a rib, a mast. Slab: a floor or a landing. Cover: a roof on something else. Span: a way in the air
/// or a ramp. Hole: an opening in the part `of`.
enum class Kind : std::uint8_t { Shell, Post, Slab, Cover, Span, Hole };
/// How the stuff of a part is made to hold: moulded wet, laid piece on piece, woven, grown, tied, fixed (nails, rivets, welds, resin).
enum class How : std::uint8_t { Moulded, Laid, Woven, Grown, Tied, Fixed };
enum class Use : std::uint8_t { Way, Light, Smoke };

struct Part {
    Kind kind=Kind::Shell; How how=How::Moulded; int of=-1;        // of: the part it stands on or is cut in; -1: the ground
    double x=0, y=0, z=0, turn=0;                                   // the middle of its foot; a post, a span: where it begins
    double x1=0, y1=0, z1=0;                                        // a post, a span: where it ends
    // Seen from above, a shell, a slab, a cover: half its length and half its width, 0 round .. 1 with corners; lobes: that much farther or nearer out, evenly from +x to +y.
    double long_=2, wide=2, square=0; std::vector<double> lobes{};
    // From the foot up, a shell, a cover: height over z, the share of the outline it has there. The last share 0: closed. A post: height is the share of its way, then its radius in metres.
    std::vector<std::array<double,2>> profile{}; double leanX=0, leanY=0;      // lean: how far its top stands aside
    double thick=.2;                                                // of the wall, the slab, the cover; a span: half its width is `wide`
    double sag=0;                                                   // a span, a post: how far its middle hangs (+: under the line, -: over it)
    // A hole: which way it looks from the middle of the part `of` (radians), how high its middle is over that part's foot, its radius.
    double angle=0, up=1, radius=.5; Use use=Use::Way;
    int fabric=-1;                                                  // the stuff, a number of the planet's own list; -1: what the people builds with
    double age=0, wear=0;                                           // years; 0 new .. 1 falling
};
struct Building { std::uint32_t seed=1; double size=6; std::vector<Part> parts; };      // size: across, with all that sticks out

} // namespace genesis::world::building
