#pragma once
// The patches of the Earth's ground (Patches.h): what stands in examples/places/earth.json and is not as the climate and the open heights would have it.
#include "Landmarks.h"
#include "Patches.h"

namespace genesis::planet {
inline constexpr std::int32_t kPompeiiGround[]{
#include "PompeiiGround.inc"
};

/// The excavations: the ground the model was built on, dust and dry grass between its walls.
class PompeiiPatch final : public NetPatch {
public:
    PompeiiPatch() : NetPatch(40.7497,14.4848,{kPompeiiGround,116,62,-720,-480,16},70) {}
    double lay(double x, double y, double step, double h, Cover* c) const override {
        h=NetPatch::lay(x,y,step,h,c);
        if (c && x>-600 && x<970 && y>-230 && y<430) if (const double in=ramp(4,-3,beyond(town::kPompeii,x,y)+3*cloud(x,y,9,5)); in>0) {
            const double green=std::clamp(.42+.75*clouds(x,y,46,step,11),0.,1.), tone=1+.22*clouds(x,y,7,step,23);
            lie(*c,{.10,.9-.55*green,0,0,green*.55,0},in); tint(*c,{(.270-.165*green)*tone,(.222-.092*green)*tone,(.152-.097*green)*tone},in);
        }
        return h;
    }
};

inline std::vector<std::unique_ptr<Patch>> earthPatches() { std::vector<std::unique_ptr<Patch>> all; all.push_back(std::make_unique<PompeiiPatch>()); return all; }
} // namespace genesis::planet
