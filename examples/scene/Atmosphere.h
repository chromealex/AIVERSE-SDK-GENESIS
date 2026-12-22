#pragma once
// The planet's sky in the scene: src/Sky.h (the planet's air in numbers) -> PRISMA's physical
// sky (render::PhysicalSky: Rayleigh + Mie sky, clouds, sun disk, light shafts through the
// crowns from the sun shadow map) and the forward renderer's light (sun colour through the air,
// sky / ground ambient and fog matched to the drawn sky).
//
// The engine pass is the renderer; this file only chooses its numbers. Engines whose
// PhysicalSkySettings has planetRadius/rayleighHeight/mieHeight/mieTint (AIVERSE PR 591) get the
// planet's own radius, scale heights and dust colour (GENESIS_SKY_PLANET, set by CMake when the
// pinned engine has them). Older engines get the same optical depth through the Earth-shaped
// column: rayleigh = column, mie = aerosol column, and dust only in the fog colour.
//
// colour() is the CPU twin of the pass's clear-sky single scattering (the same model as
// PhysicalSkyShaders.h skyAtmosphere / render::physicalSkyRadiance), so the fog and ambient
// of lit geometry follow the sky one sees above it.
#include "Sky.h"
#include "engine/render/PhysicalSky.h"
#include "engine/render/Renderer3D.h"
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::scene::atmosphere {
namespace gs=aiverse::genesis::sky;
using aiverse::render::float3;

struct Model {
    float rayleigh=1, mie=1, hr=8000, hm=1200, r0=6360000, r1=6460000;
    float3 tint{1,1,1};
};
inline Model model(const gs::Air& a) {
    Model m;
    m.rayleigh=float(a.rayleighPermille)*1e-3f;
    m.mie=float(a.miePermille)*1e-3f;
    m.hr=float(a.rayleighHeightM); m.hm=float(a.mieHeightM);
    m.r0=float(a.planetRadiusKm)*1000.f; m.r1=m.r0+std::max(100000.f,6.f*m.hr);
    m.tint={float(a.mieTint[0])*1e-3f,float(a.mieTint[1])*1e-3f,float(a.mieTint[2])*1e-3f};
    return m;
}

namespace detail {
inline float3 cmul(float3 a,float3 b) { return {a.x*b.x,a.y*b.y,a.z*b.z}; }
inline float3 ex(float3 t) { return {std::exp(-t.x),std::exp(-t.y),std::exp(-t.z)}; }
inline void sphere(float3 o,float3 v,float r,float& t0,float& t1) {
    const float b=dot(o,v), c=dot(o,o)-r*r, h=b*b-c;
    if (h<0) { t0=1; t1=-1; return; }
    const float q=std::sqrt(h); t0=-b-q; t1=-b+q;
}
inline const float3 betaR{5.802e-6f,13.558e-6f,33.1e-6f};
constexpr float betaM=3.996e-6f;
// Optical depth (Rayleigh, Mie) from p along v to the top of the air; negative: hits the ground.
inline bool depth(const Model& m,float3 p,float3 v,int steps,float& odR,float& odM) {
    float t0,t1,g0,g1;
    sphere(p,v,m.r0,g0,g1);
    if (g0>0) return false;
    sphere(p,v,m.r1,t0,t1);
    const float ds=std::max(t1,0.f)/float(steps);
    odR=odM=0;
    for (int j=0;j<steps;++j) {
        const float h=std::max(length(p+v*((float(j)+.5f)*ds))-m.r0,0.f);
        odR+=std::exp(-h/m.hr)*ds; odM+=std::exp(-h/m.hm)*ds;
    }
    return true;
}
} // namespace detail

// Sunlight left after the air between the top and the ground (per channel, 0..1).
inline float3 transmission(const Model& m,float3 sun) {
    using namespace detail;
    float odR,odM;
    const float3 p{0,m.r0+2.f,0};
    if (!depth(m,p,normalize(sun),12,odR,odM)) return {0,0,0};
    return ex(betaR*(m.rayleigh*odR)+float3{1,1,1}*(betaM*1.1f*m.mie*odM));
}

// Clear-sky radiance towards `dir` from the ground for a unit sun (before its colour); maxReach
// limits the path (the air light in front of a distant hill rather than the whole sky).
inline float3 colour(const Model& m,float3 sun,float3 dir,int steps=16,float maxReach=1e9f) {
    using namespace detail;
    const float3 d=normalize(dir), s=normalize(sun), o{0,m.r0+2.f,0};
    float a0,a1,g0,g1;
    sphere(o,d,m.r1,a0,a1);
    sphere(o,d,m.r0,g0,g1);
    const float reach=std::min(g0>0 ? std::min(a1,g0) : a1,maxReach), ds=reach/float(steps);
    float odR=0,odM=0; float3 sumR{},sumM{};
    for (int i=0;i<steps;++i) {
        const float3 p=o+d*((float(i)+.5f)*ds);
        const float h=std::max(length(p)-m.r0,0.f), dr=std::exp(-h/m.hr), dm=std::exp(-h/m.hm);
        odR+=dr*ds*.5f; odM+=dm*ds*.5f;
        float lr,lm;
        if (depth(m,p,s,4,lr,lm)) {
            const float3 tr=ex(betaR*(m.rayleigh*(odR+lr))+float3{1,1,1}*(betaM*1.1f*m.mie*(odM+lm)));
            sumR+=tr*(dr*ds); sumM+=tr*(dm*ds);
        }
        odR+=dr*ds*.5f; odM+=dm*ds*.5f;
    }
    const float mu=dot(d,s), g=.76f;
    const float phase=(1-g*g)/(12.566371f*std::pow(std::max(1+g*g-2*g*mu,.001f),1.5f));
    return cmul(sumR,betaR*m.rayleigh)*(.0596831f*(1+mu*mu))+cmul(sumM,m.tint*(betaM*m.mie))*phase;
}

// The star as the eye sees it after adapting: the physical colour (Sky.h) pulled 55 % of the
// way to white in log space, normalised to luminance 1. A red dwarf still reads orange, a blue
// star cold, but neither paints the whole frame one colour.
inline float3 adaptedStar(const gs::Air& a) {
    float3 c{std::pow(std::max(float(a.star[0])*1e-3f,.02f),.45f),std::pow(std::max(float(a.star[1])*1e-3f,.02f),.45f),
             std::pow(std::max(float(a.star[2])*1e-3f,.02f),.45f)};
    const float y=.2126f*c.x+.7152f*c.y+.0722f*c.z;
    return c*(1.f/std::max(y,1e-3f));
}

// Air the scene draws as an overcast glow rather than PRISMA's single-scattering sky: a cloud deck,
// or a Rayleigh column over 30x Earth's (single scattering of it is black at the ground).
inline bool thick(const gs::Air& a) { return a.deckPermille>0 || a.columnPermille>30000; }
// The colour of that glow, luminance 1: Sky.h `ground`, its hue softened a little by adaptation.
inline float3 glow(const gs::Air& a) {
    float3 c{std::pow(std::max(float(a.ground[0])*1e-3f,1e-4f),.6f),std::pow(std::max(float(a.ground[1])*1e-3f,1e-4f),.6f),
             std::pow(std::max(float(a.ground[2])*1e-3f,1e-4f),.6f)};
    const float y=.2126f*c.x+.7152f*c.y+.0722f*c.z;
    return c*(1.f/std::max(y,1e-4f));
}

// PRISMA's physical sky for the planet. Clouds need water: none on a dry world, more on a wet one.
// `ground`: linear albedo of the land beyond the drawn terrain (rays below the horizon).
inline aiverse::render::PhysicalSkySettings settings(const gs::Air& a,const aiverse::genesis::bodyplan::Environment& e,float latitude=45,
                                                    float3 ground={.12f,.14f,.08f}) {
    aiverse::render::PhysicalSkySettings s;
    s.enabled=true;
    s.godRays=true;
    s.latitude=latitude;
#if defined(GENESIS_SKY_PLANET)
    const Model m=model(a);
    // The pass scatters light once; the real sky sends most of what the long horizontal path takes out
    // back in by further scattering. Its horizon would be yellow by day under Earth's column and red under
    // four of them, so the column is drawn thinner, the more so the deeper, and the sun over it brighter.
    const float column=std::min(m.rayleigh,8.f), drawn=.45f*std::min(column,1.5f)+.1f*std::max(column-1.5f,0.f);
    s.rayleigh=drawn;
    s.sunRadiance*=1+.9f*(1-drawn/std::max(column,.01f));
    s.mie=std::min(m.mie,8.f);
    s.planetRadius=m.r0; s.atmosphereHeight=m.r1-m.r0;
    s.rayleighHeight=m.hr; s.mieHeight=m.hm;
    s.mieTint={m.tint.x,m.tint.y,m.tint.z};
    // The forward-lit terrain is darker than the pass's radiance units: 40 % keeps the far land
    // below the horizon at the brightness of the drawn hills.
    s.groundAlbedo={ground.x*.4f,ground.y*.4f,ground.z*.4f};
#else
    (void)ground;
    s.rayleigh=std::min(float(a.columnPermille)*1e-3f,8.f);
    s.mie=std::min(float(a.miePermille)*1e-3f*float(a.mieHeightM)/1200.f,8.f);
#endif
    // The pass hazes geometry too (extinction + sunlit in-scatter): the ground haze does the aerial
    // perspective, so hills kilometres away fade into the horizon and the next grove stays green.
    s.haze=std::clamp(1.1f*float(a.hazeMicroPerM)*1e-6f,0.f,.002f);
    s.rayDistance=7000;
    const float water=std::clamp(float(std::min<long long>(a.vapourPermille,2500))/1000.f,0.f,2.5f);
    const float rain=std::clamp(float(e.rain_mm)/1500.f,0.f,1.2f);
    s.coverage=water<.05f ? 0.f : std::clamp(.12f+.28f*rain+.08f*water,0.f,.75f);
    s.clouds=s.coverage>0;
    // The pass lights clouds by single scattering: a dense, wide deck turns black underneath where a
    // real one is grey from light scattered many times inside it. Wetter skies get more, thinner clouds.
    if (s.coverage>.45f) s.extinction*=std::clamp(1.f-(s.coverage-.45f)*2.2f,.4f,1.f);
    // Clouds form where the air cools to its dew point: lower in humid air, scaled by the column.
    s.cloudBase=std::clamp(1500.f*float(a.rayleighHeightM)/8000.f*(1.2f-.3f*std::min(water,1.5f)),300.f,8000.f);
    // An overcast glow is drawn by the forward fog (light()), not by single scattering.
    if (thick(a)) s.enabled=false;
    return s;
}

// The forward renderer's light under that sky: sun colour after the air at its elevation,
// sky and ground ambient and fog from the sky's colour, scaled so Earth at a high sun keeps the
// engine's default palette. Night (moonlight, twilight) stays the caller's.
inline void light(aiverse::render::Lighting& l,const gs::Air& a,float3 sunDir,bool skyPass=true) {
    using namespace detail;
    const aiverse::render::Lighting def;
    const Model m=model(a), earth=model(gs::Air{});
    const float3 star=adaptedStar(a);
    const float3 sun=normalize(float3{sunDir.x,std::max(sunDir.y,.02f),sunDir.z});
    const float3 noon=normalize(float3{.3f,.9f,.2f});
    // Sun: star colour times what the air lets through, relative to Earth's noon.
    const float3 tr=transmission(m,sun), trNoon=transmission(earth,noon);
    float3 sunCol=cmul(cmul(def.sunColor,star),{tr.x/trNoon.x,tr.y/trNoon.y,tr.z/trNoon.z});
    const float peak=std::max({sunCol.x,sunCol.y,sunCol.z});
    if (peak>1.15f) sunCol=sunCol*(1.15f/peak);
    l.sunColor=sunCol;
    // Sky ambient: the zenith; fog: the air light of 30 km of air along the ground (mean of four
    // azimuths): what fogs a far hill, not the sky beyond it (single scattering to the horizon of
    // a thick atmosphere would be blood red; the real one is lit by multiple scattering).
    auto ratio=[](float3 v,float3 ref) { return float3{v.x/std::max(ref.x,1e-9f),v.y/std::max(ref.y,1e-9f),v.z/std::max(ref.z,1e-9f)}; };
    const float3 zen=colour(m,sun,{0,1,0}), zenEarth=colour(earth,noon,{0,1,0});
    float3 hor{},horEarth{};
    for (float3 d:{float3{1,.03f,0},float3{-1,.03f,0},float3{0,.03f,1},float3{0,.03f,-1}}) {
        hor+=colour(m,sun,d,12,30000.f); horEarth+=colour(earth,noon,d,12,30000.f);
    }
    auto clampc=[](float3 c,float hi) { return float3{std::clamp(c.x,0.f,hi),std::clamp(c.y,0.f,hi),std::clamp(c.z,0.f,hi)}; };
    auto cap=[](float3 c,float hi) {   // keep the hue, limit the brightest channel
        const float p=std::max({c.x,c.y,c.z});
        return p>hi ? c*(hi/p) : c;
    };
    l.skyColor=cap(cmul(cmul(def.skyColor,ratio(zen,zenEarth)),star),1.2f);
    l.fogColor=cap(cmul(cmul(def.fogColor,ratio(hor,horEarth)),star),1.1f);
    // The ground bounces the sun and the sky it sees.
    const float lum=(.2126f*sunCol.x+.7152f*sunCol.y+.0722f*sunCol.z)/(.2126f*def.sunColor.x+.7152f*def.sunColor.y+.0722f*def.sunColor.z);
    l.groundColor=clampc(cmul(def.groundColor,star)*std::clamp(.35f+.65f*lum,.2f,1.3f),1.f);
    // Fog thickens with the haze (Earth 120 per Mm -> the scene's 0.0018 per metre).
    // With PRISMA's sky on, that pass does most of the haze and the forward fog only a ninth.
    l.fogDensity=(skyPass ? .0002f : .0018f)*std::clamp(float(a.hazeMicroPerM)/120.f,.35f,5.f);
    if (thick(a)) {
        // Under a cloud deck or a column tens of times Earth's (Venus) the star's disk is gone and
        // single scattering goes black: the light is the multiply scattered glow that reaches the
        // ground (Sky.h `ground`), reddened by the deep Rayleigh column. The eye adapts to its
        // brightness (a few percent of the star's) but not to its colour.
        const float3 g=glow(a);
        const float3 tint=cmul(g,star);
        l.sunColor=tint*(.25f+.75f*float(a.direct[1])*1e-3f);
        l.skyColor=cap(tint*1.05f,1.2f);
        l.fogColor=cap(tint*.85f,1.1f);
        l.groundColor=clampc(cmul(def.groundColor,tint),1.f);
        l.fogDensity=.0025f;
    }
}
} // namespace aiverse::genesis::scene::atmosphere
