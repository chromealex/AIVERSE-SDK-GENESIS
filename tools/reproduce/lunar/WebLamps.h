// GPU-TWIN: exempt — camera-relative light setup. Renderer3D handles shading.
#pragma once
#include "WebLocation.h"
#include "engine/render/Renderer3D.h"
#include <algorithm>
#include <cmath>

namespace lunar::flight {
// One inspection beam on the night side. Ramp in by physical eye
// clearance independently of zoom radius and renderer unit changes.
inline float webLamps(aiverse::render::Renderer3D& renderer,
                      const aiverse::render::Camera3D& camera,float units,
                      double eyeHeight,float daylight,float mouseU,float mouseV,float aspect) {
    namespace r=aiverse::render;
    const auto fade=[](float x) {
        x=std::clamp(x,0.f,1.f);
        return x*x*(3-2*x);
    };
    constexpr double start=150000.,full=40000.; // metres above terrain
    const float power=fade(1-daylight)*fade(float((start-eyeHeight)/(start-full)));
    if (power<=0.f) return 0;
    const auto eye=camera.eye();
    const auto axis=WebLocation::cursorRay(camera,mouseU,mouseV);
    const float clearance=float(eyeHeight)*units;
    // The light map fits the y=0 plane. Use the actual ground below the
    // observer as this plane on a magnified view; only XZ is stored in
    // the map. This precedes the first and only light submission.
    if (units>1.f) {
        auto fit=camera;
        fit.target.y-=eye.y-clearance;
        renderer.lights.begin(fit,aspect);
    }
    // Keep the optical axis through the cursor at every distance. The
    // shared projector has a minimum source height of 0.1 scene units.
    // Back up along that same ray at macro scale instead of aiming down.
    const float setback=std::max(0.f,.12f-clearance)/std::max(.35f,-axis.y);
    r::PointLight beam{};
    beam.key=0x4c4d01u;
    beam.pos=eye-axis*setback;
    beam.groundY=eye.y-clearance;
    beam.radius=std::max(3.f*camera.distance,8.f*std::max(.24f,clearance));
    beam.color={1.f,.985f,.96f};
    beam.intensity=power;
    // makeSpot accepts the full opening angle in degrees. Its smooth
    // cosine falloff is evaluated in both the light map and pixel shading.
    beam.makeSpot(axis,camera.fovY*(.72f*180.f/3.14159265f),.52f);
    beam.shadowMode=r::ShadowVisibilityMode::Off;
    renderer.lights.add(beam);
    return power;
}
}
