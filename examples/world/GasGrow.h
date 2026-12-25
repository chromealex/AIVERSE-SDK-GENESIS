#pragma once
// The worker's half of Gas.h: the engine's gas solver runs once and is written down. No renderer here: the worker is built without exceptions.
#include "../planet/Tile.h"
#include "engine/fx/SpectraVolumeGrid.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace genesis::world {
struct GasRecord {
    static constexpr int kSide=48, kFrames=48, kAcross=8;               // cells of a side; moments; moments side by side in the texture
    static constexpr std::size_t kCells=std::size_t(kSide)*kSide*kSide;
    static constexpr int kTicks=2, kWarm=110, kBlend=12;                // steps between moments, before the first, moments that pass over into the start
    static constexpr float kMouth=1.7f, kFoot=2.5f;                     // cells: radius of the mouth and its height over the floor
};

/// What a worker sends: kFrames boxes of kSide^3 bytes, x fastest, y up.
inline void growGas(std::vector<std::uint8_t>& out) {
    namespace v=aiverse::spectra::volume;
    using R=GasRecord;
    constexpr float cell=.05f, half=cell*R::kSide*.5f;
    v::Config c;
    c.dimension=R::kSide; c.pressureIterations=10; c.origin={-half,0,-half}; c.cellSize=cell;
    c.buoyancy=9; c.smokeWeight=0; c.velocityDecay=.12f; c.smokeDecay=.7f; c.temperatureDecay=.35f; c.maxVelocity=12;
    v::GasGrid gas;
    out.clear();
    if (!gas.init(c)) return;
    const auto turn=[](int n) {                         // the mouth breathes and the jet swings: a few slow turns that never meet
        const float t=float(n)*v::kTick, a=t*13.f+1.6f*std::sin(t*7.1f), r=cell*(.75f+.55f*std::sin(t*11.7f)), push=1+.45f*std::sin(t*17.f+2*std::sin(t*5.f));
        std::vector<v::Source> s(3);
        s[0].position={r*std::cos(a),cell*R::kFoot,r*std::sin(a)}; s[0].radius=cell*R::kMouth; s[0].smoke=70; s[0].temperature=34; s[0].acceleration={45*std::cos(a*1.7f),100*push,45*std::sin(a*1.7f)};
        for (int k=1;k<3;++k) {                         // eddies the solver is too coarse to start by itself
            const float b=a*(k==1 ? -1.3f : .8f)+k*2.1f, y=cell*(8.f+7.f*k), q=cell*(2.2f+1.6f*k);
            s[std::size_t(k)].position={q*std::cos(b),y,q*std::sin(b)}; s[std::size_t(k)].radius=q*1.1f; s[std::size_t(k)].acceleration={-24*std::sin(b*2.3f),14*std::sin(b*3.1f),24*std::cos(b*1.9f)};
        }
        return s; };
    int n=0;
    const auto run=[&](int steps) { for (int k=0;k<steps;++k) { gas.setSources(turn(n++)); gas.step(); } };
    run(R::kWarm);
    std::vector<float> all(R::kCells*(R::kFrames+R::kBlend));
    for (int f=0;f<R::kFrames+R::kBlend;++f) { run(R::kTicks); const auto& q=gas.cells(); for (std::size_t i=0;i<R::kCells;++i) all[std::size_t(f)*R::kCells+i]=q[i].density; }
    out.resize(R::kCells*R::kFrames);
    for (int f=0;f<R::kFrames;++f) {
        const float w=f<R::kBlend ? 1-float(f+1)/(R::kBlend+1) : 0;
        for (std::size_t i=0;i<R::kCells;++i) {
            float d=all[std::size_t(f)*R::kCells+i]; if (w>0) d+=(all[std::size_t(f+R::kFrames)*R::kCells+i]-d)*w;
            out[std::size_t(f)*R::kCells+i]=std::uint8_t(std::clamp(std::sqrt(d/2.2f)*255.f+.5f,0.f,255.f));      // the root keeps the thin smoke
        }
    }
}

/// How a layer asks for the record: a tile smaller than any there is.
inline constexpr planet::Tile kGasTape{0,30,0,0};
/// A rule of the worker for a layer that needs nothing else from it.
inline void growTape(const planet::Surface&, const planet::Tile& t, std::vector<std::uint8_t>& out) { if (t==kGasTape) growGas(out); }
} // namespace genesis::world
