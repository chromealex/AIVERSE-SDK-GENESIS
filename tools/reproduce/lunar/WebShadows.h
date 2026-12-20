// GPU-TWIN: exempt — per-view configuration of Renderer3D's sun shadow pass.
#pragma once
#include "engine/render/Renderer3D.h"

#include <algorithm>
#include <cassert>
#include <cmath>

namespace lunar::flight {

// GPU-TWIN: exempt — one view-level sunlight control using the existing
// terrain height query. Per-fragment local shadows stay in Renderer3D.
template<class Height>
inline float distantSunVisibility(double x,double z,double distance,
                                   aiverse::render::float3 sun,Height height) {
    if (distance>=650. || sun.y<=0.f) return 1.f;
    const double base=height(x,z);
    // One ray to the distant horizon. Do not duplicate the near map's
    // contact shadows. Sample at approximately the radial mesh pitch.
    double obscured=0.;
    for (double t=1000.;t<=40000.;t*=1.0125) {
        const double above=height(x+t*sun.x,z+t*sun.z)-base-t*sun.y;
        // A partial obstruction of the solar disc softens the transition.
        // Leave ambiguous edges to the map when the view is wide.
        obscured=std::max(obscured,(above+.00465*t)/(.0093*t+.5*distance));
        if (obscured>=1.) break;
    }
    const auto smooth=[](double t) {
        t=std::clamp(t,0.,1.);
        return t*t*(3.-2.*t);
    };
    return float(1.-smooth(obscured)*smooth((650.-distance)/350.));
}

// WebGL 2 cannot bind the desktop virtual sun atlas and page table.
// Fit the available directional map in local landing metres before beginScene.
template<class Sites>
inline void webShadows(aiverse::render::Renderer3D& renderer,
                       const aiverse::render::Camera3D& view,
                       bool local,const Sites& sites,bool virtualSun,float units,float regional) {
    namespace r=aiverse::render;
    const auto quality=local ? r::ShadowQuality::High : r::ShadowQuality::Off;
    if (renderer.shadowQuality()!=quality) renderer.setShadowQuality(quality);
    // The desktop stable disk evaluates up to 128 bilinear comparisons per
    // shaded fragment, twice during chart fades. Bound both Web backends to
    // the engine's fixed 12-tap disk without changing depth-map resolution.
    renderer.setMobileShadowFilter(true);
    renderer.lighting.shadowContactHardening=virtualSun;
    if (!local) {
        renderer.clearShadowBounds();
        return;
    }
    const auto sun=r::normalize(renderer.lighting.sunDir);
    const auto smooth=[](float x) {
        const float u=std::clamp(x,0.f,1.f);
        return u*u*(3.f-2.f*u);
    };
    // Orbiting over a crater changes eye clearance even at fixed orbit
    // radius. Fitting every new clearance moves the whole shadow lattice.
    // Use the fixed orbit footprint for aerial views, while retaining the
    // whole eye-to-target segment in the fit at low pitch.
    const float metric=regional>0.f ? units : 1.f;
    const float survey=virtualSun ? 0.f :
        smooth((view.distance/metric-30.f)/60.f);
    const float fit=view.distance;
    // Keep a fixed light lattice during the polar crater approach.
    // The blend only ever widens the receiver region.
    const float polar=regional*smooth((.10f-std::abs(sun.y))/.075f)*
        smooth((fit/metric-600.f)/2200.f);
    const float d=std::lerp(fit,std::max(fit,24000.f*metric),polar);
    const float rise=std::max(.1f,sun.y);
    // Keep an up-sun caster even if it is behind the view. Extending
    // depth along the light ray does not dilute the lateral texel density.
    const float casterDepth=5.f*metric/rise;
    const float topAngle=view.pitch-view.fovY*.5f;
    // A continuous transition avoids resizing the projection on a single
    // mouse step. The full grazing fit starts as the horizon enters view.
    const float u=std::clamp((.42f-topAngle)/.42f,0.f,1.f);
    const float grazing=virtualSun ? (topAngle<=.15f ? 1.f : 0.f) : u*u*(3.f-2.f*u);
    // A grazing inspection at 2 cm must not inherit the 18 m walking fit.
    const float walk=std::clamp((d-.4f)/3.6f,0.f,1.f);
    // Cover the lateral rays across the first few metres of ground
    // even at a grazing angle. Keep the 2 cm contact map fine.
    const float inspection=smooth((d/units-.04f)/.48f)*(1.f-smooth((d/units-2.f)/4.f));
    const float low=std::max(18.f*metric*walk*walk,(1.8f+2.2f*inspection)*d);
    // The local model remains visible until the orbital shell completely
    // covers it. Scale with the camera throughout that interval instead of
    // clipping to a fixed landing square or switching off at a zoom stop.
    const float reach=std::max(.018f,std::lerp(std::lerp(1.35f*d,low,grazing),1.48f*d,survey));
    // At dawn a single depth-map cell can project several metres along
    // the ground. Keep the fine contact fit for small objects and for VSM,
    // whose page projections already have their own sampling footprint.
    const float shallow=virtualSun ? 0.f :
        smooth((.38f-sun.y)/.28f)*smooth((d/metric-4.f)/32.f);
    const float relief=std::max(.004f,.18f*reach);
    const r::float3 half{reach,relief,reach};
    auto centre=view.target;
    // The eye lies at most d behind the target. Shift only the wasted rear
    // portion of the footprint toward the visible slope. At full grazing,
    // 1.8d - .75d still covers the eye. Translate in the light plane so
    // the depth interval and up-sun caster coverage are unchanged.
    const auto offset=view.target-view.eye();
    const r::float3 flat{offset.x,0.f,offset.z};
    const float macro=std::clamp((.5f-d)/.35f,0.f,1.f);
    if (!virtualSun) {
        // Keep the eye in the fit but cover more of the far slope as the
        // upper view ray approaches the horizon. Translate in light space.
        // Use yaw alone for the survey footprint. Pitch must not drag
        // the map boundary through a stationary crater or resize texels.
        const auto forward=flat*(1.f/std::max(.000001f,r::length(flat)));
        const auto shift=flat*(.75f*macro*grazing*(1.f-survey))+forward*(.34f*d*survey);
        centre=centre+shift-sun*r::dot(shift,sun);
    }
    auto lo=centre-half,hi=centre+half;
    // A close receiver can be only centimetres wide when looking along
    // the ground. Include nearby vehicles independently of eye clearance.
    // Parallel light rays project the body and its shadow to the same UVs.
    if (!virtualSun && view.distance<60.f*units) {
        for (const auto& site:sites) {
            if (!site.near || !site.family || !site.family->mesh) continue;
            const auto& mesh=*site.family->mesh;
            const auto a=mesh.boundsMin,b=mesh.boundsMax;
            const float radius=std::max(.25f,.5f*r::length(b-a))*units;
            const auto mid=(site.position+site.attitude.transformPoint((a+b)*.5f))*units;
            const auto delta=mid-view.target;
            const auto lateral=delta-sun*r::dot(delta,sun);
            // Fade only outside the projected silhouette. Bound the depth
            // as well so a distant aligned vehicle cannot dilute contact.
            const float margin=radius+std::min(view.distance,4.f*units);
            const float weight=(1.f-smooth((r::length(lateral)/margin-1.5f)/1.5f))*
                (1.f-smooth((r::length(delta)/margin-4.f)/4.f))*
                (1.f-smooth((view.distance/units-30.f)/30.f));
            if (weight<=0.f) continue;
            for (int i=0;i<8;++i) {
                const r::float3 corner{i&1?b.x:a.x,i&2?b.y:a.y,i&4?b.z:a.z};
                const auto p=(site.position+site.attitude.transformPoint(corner))*units;
                const auto q=centre+(p-centre)*weight;
                lo={std::min(lo.x,q.x),std::min(lo.y,q.y),std::min(lo.z,q.z)};
                hi={std::max(hi.x,q.x),std::max(hi.y,q.y),std::max(hi.z,q.z)};
            }
        }
    }
    // Renderer3D rejects the entire fit if ANY padding is below 1 cm.
    // Leaving the previous view's metre-scale padding in place turns a
    // pebble into a handful of shadow texels at the 2 cm inspection stop.
    const float pad=std::clamp(.035f*reach,.01f,4.f);
    if (survey>0.f && renderer.shadowMapSize()>0) {
        // Renderer3D fits a square to this AABB in its light frame. Its
        // internal snap is relative to the moving box centre. Align the
        // centre itself in that frame to keep the grid fixed during WASD.
        const r::float3 up=std::abs(sun.y)>.99f ? r::float3{0,0,1} : r::float3{0,1,0};
        const auto right=r::normalize(r::cross(up,sun));
        const auto vertical=r::cross(sun,right);
        const auto span=hi-lo;
        const auto projected=[&](r::float3 axis) {
            return std::abs(axis.x)*span.x+std::abs(axis.y)*span.y+std::abs(axis.z)*span.z;
        };
        const float texel=(std::max(projected(right),projected(vertical))+pad)/renderer.shadowMapSize();
        const auto middle=(lo+hi)*.5f;
        const auto correction=[&](r::float3 axis) {
            const float p=r::dot(axis,middle);
            return axis*(std::round(p/texel)*texel-p);
        };
        const auto shift=(correction(right)+correction(vertical))*survey;
        lo=lo+shift;
        hi=hi+shift;
    }
    renderer.setShadowBounds(lo,hi);
    const float close=std::clamp((.30f-d)/.25f,0.f,1.f);
    // Offset along the pre-normal-map receiver normal in shadow texels.
    // At low incidence grow the blocker search gradually. The near
    // and far margins are independent of lateral resolution: keep ridges
    // outside the receiver patch in the same STRATA selection and avoid
    // clipping their shadows halfway across a crater.
    // Include the distant sunward wall even when the target is deep
    // inside a shadow. Padding along the light costs no lateral texels.
    const float upSun=std::min(100.f,casterDepth+pad+(shallow+survey)*reach+100.f*regional);
    const float downSun=std::min(100.f,pad+(shallow+survey)*reach);
    const float bias=1.35f+.40f*close+.45f*shallow;
    const float filter=2.f-.5f*close+1.25f*shallow;
    const bool fitted=renderer.setShadowPrecision(pad,upSun,downSun,bias,filter);
    assert(fitted);
    (void)fitted;
    // Bound the penumbra by the Sun's angular radius (~0.00465 rad)
    // at one view distance. PCSS narrows it again at contact. Keep the
    // disk within the renderer's six-texel blocker search.
    const float contact=std::clamp(.00065f*d,.000006f,.06f);
    renderer.lighting.shadowSoftness=std::lerp(contact,.00465f*d,shallow);
}

} // namespace lunar::flight
