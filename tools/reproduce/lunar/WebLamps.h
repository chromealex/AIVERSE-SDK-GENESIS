// GPU-TWIN: exempt — camera-relative light setup. Renderer3D handles shading.
#pragma once
#include "engine/render/Renderer3D.h"
#include <algorithm>
#include <cmath>

namespace lunar::flight {
// Two inspection beams at the camera. The distant side is allowed to be dark:
// switch on only during the last few hundred metres of a night descent.
// Use clearance rather than zoom radius so a grazing view lights nearby dust.
inline float webLamps(aiverse::render::Renderer3D& renderer,
                      const aiverse::render::Camera3D& camera,float units,
                      double eyeHeight,float daylight) {
    namespace r=aiverse::render;
    const auto fade=[](float x) {
        x=std::clamp(x,0.f,1.f);
        return x*x*(3-2*x);
    };
    const float power=fade(1-daylight)*fade((320.f-float(eyeHeight))/260.f);
    if (power<.0001f) return 0;
    const auto eye=camera.eye();
    const auto aim=r::normalize(camera.target-eye);
    const auto right=r::normalize(r::cross(aim,r::float3{0,1,0}));
    // The light map is projected onto the local horizontal plane. Its
    // minimum source height is 0.1 render units. Maintain a broad overlapping
    // pool in that limit, including on the unscaled WebGL path.
    const float clearance=float(eyeHeight)*units;
    // Angle the beams down into the near field when the camera sights the
    // horizon. The shared projector has a 16-unit minimum extent and a
    // 256-square light map. Keep several texels under the beam at macro.
    const float low=fade((.65f+aim.y)/.65f);
    const float reach=std::max(.24f,clearance);
    const auto offset=r::float3{0,reach-clearance+.3f*low*reach,0};
    const auto axis=aim-r::float3{0,.74f*low,0};
    const float baseline=std::min(.15f*reach,.22f*units);
    for (int side:{-1,1}) {
        r::PointLight beam{};
        beam.key=side<0 ? 0x4c4d01u : 0x4c4d02u;
        beam.pos=eye+offset+right*(baseline*side);
        beam.groundY=eye.y-clearance;
        beam.radius=reach*(side<0 ? 6.f : 9.f);
        beam.color=side<0 ? r::float3{1.f,.965f,.92f} : r::float3{.91f,.96f,1.f};
        beam.intensity=power*(1.f+.25f*low)*(side<0 ? .66f : .45f);
        beam.makeSpot(axis+right*(.18f*side),side<0 ? 93.f : 105.f,.74f);
        // No god rays in vacuum, no extra shadow map or caster pass.
        beam.shadowMode=r::ShadowVisibilityMode::Off;
        renderer.lights.add(beam);
    }
    return power;
}
}
