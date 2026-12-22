#pragma once
// What the world viewer gives to everything that is drawn beside the bare ground: air, clouds, sea, forest, craft, stones.
// A layer never keeps a camera or a clock of its own and never touches the engine: only its public RHI and Renderer3D.
#include "../planet/Tile.h"
#include "engine/gfx/Gfx.h"
#include "engine/render/Math3D.h"

namespace genesis::world {
using planet::Vec;

/// One frame. The scene is in floats near the camera: scene = turn * (body point - origin) / unit, +Y is up at the camera.
struct Frame {
    Vec eye;                    // metres from the centre, body axes (they turn with the planet)
    Vec origin;                 // the scene's zero, metres, body axes
    Vec turn[3];                // rows: the scene's x, y, z in body axes
    double unit=1;              // metres in one scene unit: 1 near the ground, more from afar
    double radius=1;            // of the body, m
    double altitude=0;          // of the eye above the ground, m; below zero under water and inside a giant
    aiverse::render::Camera camera;
    aiverse::render::float3 sun{0,1,0}, sunColor{1,1,1}; // scene axes; linear, at the top of the air
    double seconds=0, julianDay=0;
    float dt=0;
    int width=1, height=1;      // pixels of the scene
    /// Depth of the ground, half the size, drawn before prepare(); same projection as the camera (no jitter).
    aiverse::gfx::TextureHandle groundDepth{};
    int groundWidth=1, groundHeight=1;

    aiverse::render::float3 toScene(Vec body) const {
        const Vec d=body-origin;
        return {float(planet::dot(turn[0],d)/unit),float(planet::dot(turn[1],d)/unit),float(planet::dot(turn[2],d)/unit)};
    }
    aiverse::render::float3 toSceneAxis(Vec v) const { return {float(planet::dot(turn[0],v)),float(planet::dot(turn[1],v)),float(planet::dot(turn[2],v))}; }
};

/// Called in this order; each may do nothing. Colours are linear HDR through rtsEncodeScene().
class Layer {
public:
    virtual ~Layer()=default;
    virtual const char* name() const=0;
    virtual bool init(aiverse::gfx::Device&) { return true; }
    virtual void prepare(aiverse::gfx::Device&, const Frame&) {}    // no pass is open: own targets, sheets, marches
    virtual void shadow(aiverse::gfx::Device&, const Frame&) {}     // inside the engine's sun shadow pass
    virtual void opaque(aiverse::gfx::Device&, const Frame&) {}     // main pass, depth written
    virtual void blend(aiverse::gfx::Device&, const Frame&) {}      // main pass after all opaque, premultiplied, far to near
    /// Share of the detail this view needs that is ready, 0..1; the page's indicator shows the least of all layers.
    virtual double ready() const { return 1; }
    virtual void shutdown(aiverse::gfx::Device&) {}
};

} // namespace genesis::world
