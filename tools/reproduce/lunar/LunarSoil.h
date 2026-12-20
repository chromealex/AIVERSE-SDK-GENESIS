// GPU-TWIN: exempt — shared Renderer3D material configuration.
#pragma once
#include "engine/render/MacroProjectedDetail.h"

namespace lunar::regolith {
namespace r = aiverse::render;
inline r::macro::MaterialProfile soil() {
    using namespace r::macro;
    auto p = microstructurePreset(MicrostructurePreset::Sand);
    p.tileMetresU = p.tileMetresV = 3.2768f;
    p.maxDisplacementMetres = .000020f;
    p.grain.layoutVersion = 10; // overlapping, oriented, faceted sites
    p.grain.seed = 0x9aca1abc;
    p.grain.cellMetres = .000025f;
    p.grain.minDiameter = .000010f;
    p.grain.maxDiameter = .000045f;
    p.grain.maxHeight = .000010f;
    p.grain.microShadowStrength = .35f;
    p.appearance.strength = .70f;
    p.appearance.firstScaleMetres = .0008f;
    p.appearance.maxOctaves = 6;
    p.appearance.persistence = .50f;
    p.appearance.chroma = .075f;
    p.appearance.grainMix = .90f;
    p.density = .98f;
    return p;
}

// Do not let a broad draw crossing the eye plane promote a whole
// landscape to analytic grains. Use the engine mask on output pixels,
// allowing twice the target pixel density for the nearer foreground.
// GPU-TWIN: exempt — view-level material selection for Renderer3D.
inline bool resolveGrains(double distance,double fovY,int height) {
    const double density=height/(distance*std::tan(fovY*.5));
    return (r::macro::projectedDetailMask(soil(),density,0,0)&r::macro::screenDetailGrains)!=0;
}
}
