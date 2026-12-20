// GPU-TWIN: exempt — per-view configuration of Renderer3D's sun shadow pass.
#pragma once
#include "engine/render/Renderer3D.h"

#include <algorithm>
#include <cassert>
#include <cmath>

namespace lunar::flight {

// WebGL 2 cannot bind the desktop virtual sun atlas and page table.
// Fit the available directional map in local landing metres before beginScene.
inline void webShadows(aiverse::render::Renderer3D& renderer,
                       const aiverse::render::Camera3D& camera,bool local=true,bool lander=true) {
    namespace r=aiverse::render;
    const auto quality=local ? r::ShadowQuality::High : r::ShadowQuality::Off;
    if (renderer.shadowQuality()!=quality) renderer.setShadowQuality(quality);
    if (!local) {
        renderer.clearShadowBounds();
        return;
    }
    const auto sun=r::normalize(renderer.lighting.sunDir);
    const float d=camera.distance;
    const float rise=std::max(.1f,sun.y);
    // Keep an up-sun caster even if it is behind the camera. Extending
    // depth along the light ray does not dilute the lateral texel density.
    const float casterDepth=5.f/rise;
    const bool horizon=camera.pitch<=camera.fovY*.5f+.15f;
    // A grazing inspection at 2 cm must not inherit the 18 m walking fit.
    const float walk=std::clamp((d-.4f)/3.6f,0.f,1.f);
    const float reach=std::clamp(horizon ? std::max(18.f*walk*walk,1.8f*d) : 1.35f*d,.018f,180.f);
    const float relief=std::max(.004f,.18f*reach);
    const r::float3 half{reach,relief,reach};
    auto lo=camera.target-half,hi=camera.target+half;
    // At walking scale keep the landing pads and the entire down-sun
    // projection in the same map even when panning away from the vehicle.
    // Close inspection instead fits the receiver patch, with the same depth.
    if (lander && d>=2.f && std::hypot(camera.target.x,camera.target.z)<reach+18.f) {
        constexpr float pads=5.f;
        const float dx=-sun.x*casterDepth,dz=-sun.z*casterDepth;
        lo.x=std::min(lo.x,-pads+std::min(0.f,dx));
        hi.x=std::max(hi.x, pads+std::max(0.f,dx));
        lo.z=std::min(lo.z,-pads+std::min(0.f,dz));
        hi.z=std::max(hi.z, pads+std::max(0.f,dz));
        lo.y=std::min(lo.y,-1.f);
        hi.y=std::max(hi.y,5.f);
    }
    renderer.setShadowBounds(lo,hi);
    // Renderer3D rejects the entire fit if ANY padding is below 1 cm.
    // Leaving the previous view's metre-scale padding in place turns a
    // pebble into a handful of shadow texels at the 2 cm inspection stop.
    const float pad=std::clamp(.035f*reach,.01f,4.f);
    const float close=std::clamp((.30f-d)/.25f,0.f,1.f);
    // Offset along the pre-normal-map receiver normal in shadow texels.
    // Limit the footprint at grazing angles without losing contact.
    const float bias=1.35f+.40f*close;
    const bool fitted=renderer.setShadowPrecision(pad,casterDepth+pad,pad,bias,2.f-.5f*close);
    assert(fitted);
    (void)fitted;
    renderer.lighting.shadowSoftness=std::clamp(.00065f*d,.000006f,.06f);
}

} // namespace lunar::flight
