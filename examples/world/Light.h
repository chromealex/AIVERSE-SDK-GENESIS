#pragma once
// The light of a place on a body for the models of the engine, the same that Ground.h takes from the sheets of CloudAir.h on the
// video card: the sun through the air, the sky above, the ground around. And the light that bounces between a model and the ground
// under it: LUMA, the engine's own indirect light, traced on the processor, so it works in WebGL 2 and on phones.
#include "CloudAir.h"
#include "engine/render/GiMainCpuBridge.h"
#include <memory>
#include <vector>

namespace genesis::world {

using aiverse::render::float3;

/// Colours of Renderer3D::lighting stand for a screen, not for light: this is what the shaders turn back into `light`.
inline float3 authored(float3 light) {
    const auto f=[](float x) { x=std::max(x,0.f); return x<=.0031308f ? 12.92f*x : 1.055f*std::pow(x,1/2.4f)-.055f; };
    return {f(light.x),f(light.y),f(light.z)};
}

/// CloudAir on the processor. Light on a white wall: what a surface of reflectance one gives back.
class Daylight {
public:
    struct Light { float3 sun, sky; };      // the sun on a surface that faces it, the sky on level ground
    /// mu: sine of the star's height. White: Frame::sunColor. Repeated calls with a slow star cost nothing.
    Light at(const CloudAir::Block& air, bool airy, float3 white, double mu);
private:
    struct Three { double r=0, g=0, b=0; };
    Three through(double r, double mu) const;
    /// What lies between a place and space along a ray: metres of gas, of haze and of ozone, as if each were as dense as at its thickest. Worked out by steps.
    Three column(double r, double mu) const;
    void columns();
    Three many(double r, double mu);
    Three sky(double mu);
    CloudAir::Block air_{};
    std::vector<Three> sheet_;              // light scattered many times, kSide x kSide
    std::vector<Three> columns_;            // logarithms of column(), kUp heights by kTilt directions over the horizon: the sheet asks for 28 thousand of them
    double mu_=9; Three sun_, dome_;
    static constexpr int kSide=12, kUp=40, kTilt=48;
};

/// The light between one thing and the ground it stands on. Everything here is in metres from the foot of the thing, along the axes
/// of the scene (east, up, south), which keep their direction near it, so the camera moves and nothing has to be traced again.
class Bounce {
public:
    using Triangles=std::vector<aiverse::render::StaticShadowGeometry::Triangle>;
    struct Thing { Triangles triangles; std::vector<float3> albedos; float3 low, high; };
    bool holds(std::uint64_t key) const { return key==key_ && bridge_.ready(); }
    /// Takes another thing. The old one's texture goes when the video card has done with it.
    bool take(aiverse::gfx::Device&, std::uint64_t key, Thing);
    /// The sun and sky, light on a white wall as in Daylight. Traces again only after a change that shows.
    void shine(float3 toSun, float3 sun, float3 sky);
    /// Lamps and searchlights with cones, their shadows by the same rays: places and radii in metres from the foot of the thing,
    /// intensity at one metre. Call it when they have visibly changed, for every ray starts anew.
    bool lamps(std::vector<aiverse::render::GiMovingLight> lights);
    /// A few rays; nothing at all once everything has been traced.
    void trace(double milliseconds);
    /// After beginScene(). foot: of the thing in the scene; unit: metres in a unit of the scene.
    void attach(aiverse::render::Renderer3D&, float3 foot, double unit);
    /// Share of the light that has arrived, 0..1.
    float ready() const { return ready_; }
    void drop();
private:
    aiverse::render::GiMainCpuBridge bridge_;
    aiverse::render::GiEnvironmentLight shone_{};
    std::uint64_t key_=0, revision_=0;
    std::size_t probes_=0;
    float3 origin_; float spacing_=1, ready_=0;
};

} // namespace genesis::world
