#pragma once
// GENESIS quality profiles: how much of the living world (src/Living.h) a machine simulates and draws.
//
// Five tiers, from a weak phone to a desktop with a discrete GPU. A profile has two halves:
//   Sim   what is simulated: streaming radius, the hot (per-animal agent) radius, the game density, the
//         cap on hot agents and the promotion budget. It is chosen once, when a world is created, and
//         never changes with frame time: the simulation stays a pure function of (seed, inputs), so two
//         machines on the same Sim settings run the same world (lockstep multiplayer needs equal Sim).
//   Look  what is drawn: render LOD thresholds, how many animals at most, real skinned bodies, terrain
//         view distance and its spacing rings, trees, shadows and post effects. The Governor below may
//         lower and raise it at run time from measured frame times; it never touches Sim.
// pick() chooses a tier from what the host knows about the device (GPU name, cores, memory); a game
// or GENESIS_QUALITY=mobile|low|medium|high|ultra overrides it.
//
// Engine-free and renderer-free: the host maps Look onto its own renderer (examples/scene/WildScene.cpp).
#include "Living.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <string_view>

namespace aiverse::genesis::quality {
using I=std::int64_t;

enum class Tier : std::uint8_t { mobile, low, medium, high, ultra };
inline const char* name(Tier t) {
    static const char* n[]={"mobile","low","medium","high","ultra"};
    return n[int(t)];
}
inline bool parse(std::string_view s,Tier& out) {
    for (int i=0;i<5;++i) if (s==name(Tier(i))) { out=Tier(i); return true; }
    return false;
}

struct Sim {
    float loadM=420, unloadM=520;     // region streaming radius and its hysteresis
    float hotM=110, coolM=140;        // herds become per-animal agents inside hotM, formations beyond coolM
    int promotePerTick=4, loadPerTick=6;
    int maxAgents=2500;               // hot agents at most; nearer herds are promoted first
    I densityPermille=1000;           // game density scale (living::density)
    float crowdM=260;                 // warm herds inside move member by member (LivingCrowd.h); 0: rigid formations
};

struct Look {
    std::array<float,4> lodPx{140,40,10,2};   // projected height (px) for render LOD 0..3
    int maxDrawn=20000;               // animals drawn at most per view (the largest on screen win)
    int maxSkinned=64;                // real skinned bodies at LOD 0 per frame (the rest use crowd LODs)
    int bodyBudgetMb=384;             // GPU memory for real creature bodies (src/Residency.h); the rest stand-ins
    float terrainM=900;               // terrain tiles drawn to this distance
    std::array<float,3> terrainRingM{220,420,650};   // tile vertex spacing 1, 2, 4 m inside these, 8 m beyond
    int tilesPerFrame=6;              // terrain tiles (re)built per frame
    float treeM=320;                  // tree detail scale: the forest's detail ranges are 25/60/120 m at 320 (set when the world is built)
    int grassRing=7;                  // 5 m meadow patches drawn this many rings around the camera
    int grassPermille=1000;           // meadow blade density
    int grassBlades=3072;             // meadow blades per 5 m patch at full density (set when the world is built)
    int grassSegments=3;              // bends per blade, 1..4 (set when the world is built)
    int shadows=2;                    // 0 off, 1 low, 2 medium, 3 high (render::ShadowQuality order)
    bool post=true;                   // HDR, bloom, grading, FXAA
    float renderScale=1;              // render resolution, a share of the device's own (engine platform::setRenderScaleFactor, >= .5)
    int maxCatchUpSteps=4;            // simulation steps one frame may run to catch up with real time
    float frameBudgetMs=16.7f;        // the frame time the governor aims for
    std::int64_t maxTriangles=3000000;   // model triangles per frame the governor keeps under (0: no cap)
};

struct Profile { Tier tier=Tier::high; Sim sim; Look look; };

inline Profile profile(Tier t) {
    Profile p;
    p.tier=t;
    auto& s=p.sim;
    auto& l=p.look;
    switch (t) {
        case Tier::ultra:
            s={520,620,140,170,6,8,4000,1500,420};
            l.lodPx={100,28,6,1.5f}; l.maxDrawn=40000; l.maxSkinned=128; l.bodyBudgetMb=768; l.terrainM=1100; l.terrainRingM={280,520,800};
            l.tilesPerFrame=8; l.treeM=420; l.shadows=3; l.maxTriangles=6000000; l.grassRing=8; break;
        case Tier::high: break;   // the defaults above: the world as genesis_wild was tuned
        case Tier::medium:
            s={360,440,90,115,3,4,1200,800,180};
            l.lodPx={180,55,14,3}; l.maxDrawn=10000; l.maxSkinned=32; l.bodyBudgetMb=192; l.terrainM=700; l.terrainRingM={180,340,520};
            l.tilesPerFrame=4; l.treeM=240; l.shadows=2; l.maxTriangles=1500000; l.grassRing=5; l.grassPermille=800; break;
        case Tier::low:
            s={300,370,70,90,2,3,600,600,110};
            l.lodPx={240,80,20,4}; l.maxDrawn=5000; l.maxSkinned=12; l.bodyBudgetMb=96; l.terrainM=520; l.terrainRingM={140,260,400};
            l.tilesPerFrame=3; l.treeM=160; l.shadows=1; l.post=false; l.maxCatchUpSteps=2; l.frameBudgetMs=33.3f; l.maxTriangles=700000; l.grassRing=4; l.grassPermille=600; l.grassBlades=1536; l.grassSegments=2; break;
        case Tier::mobile:
            s={240,300,55,70,2,2,300,400,0};
            l.lodPx={320,110,28,6}; l.maxDrawn=2500; l.maxSkinned=6; l.bodyBudgetMb=48; l.terrainM=380; l.terrainRingM={100,200,300};
            l.tilesPerFrame=2; l.treeM=110; l.shadows=0; l.post=false; l.maxCatchUpSteps=2; l.frameBudgetMs=33.3f; l.maxTriangles=350000; l.grassRing=3; l.grassPermille=400; l.grassBlades=1024; l.grassSegments=2; break;
    }
    return p;
}

// What the host knows about the machine. Fill what you have; unknown fields stay 0 / false.
struct Device {
    std::string gpu;          // renderer name (gfx::DeviceInfo::name)
    bool mobileGpu=false;     // phone or tablet GPU family (gfx::isMobileGpu)
    bool weakGpu=false;       // entry-level mobile GPU (gfx::isWeakMobileGpu)
    bool softwareGpu=false;   // llvmpipe, lavapipe, SwiftShader, WARP (gfx::GpuExecutionKind::Software)
    int cores=0;              // hardware threads
    I memoryMb=0;             // system memory
};

namespace detail {
inline bool has(const std::string& s,std::string_view k) { return s.find(k)!=std::string::npos; }
}

// Tier for a device. Conservative: when nothing is known, `high` (the tuned default).
inline Tier pick(const Device& d) {
    using detail::has;
    const std::string& g=d.gpu;
    const bool software=d.softwareGpu || has(g,"llvmpipe") || has(g,"lavapipe") || has(g,"SwiftShader") || has(g,"Microsoft Basic");
    if (d.weakGpu) return Tier::mobile;
    if (software) return Tier::low;
    if (d.mobileGpu) return (d.memoryMb>=8000 && d.cores>=8) ? Tier::medium : Tier::low;
    if ((d.cores>0 && d.cores<=4) || (d.memoryMb>0 && d.memoryMb<8000)) return Tier::medium;
    // Integrated desktop GPUs other than Apple silicon: medium; Apple M Pro/Max/Ultra and discrete GPUs: high or ultra.
    const bool integrated=has(g,"Intel") || (has(g,"AMD") && (has(g,"Radeon(TM) Graphics") || has(g,"Vega"))) || has(g,"Mali") || has(g,"Adreno");
    const bool appleBig=has(g,"Apple M") && (has(g,"Pro") || has(g,"Max") || has(g,"Ultra"));
    const bool discrete=has(g,"NVIDIA") || has(g,"GeForce") || has(g,"RTX") || has(g,"Radeon RX") || has(g,"Arc");
    if (integrated && !has(g,"Arc")) return Tier::medium;
    if ((discrete || appleBig) && d.cores>=12 && d.memoryMb>=32000) return Tier::ultra;
    return Tier::high;
}

// The profile of a tier on a device. A phone GPU shades every blade near the camera at full cost:
// on an Adreno 610 the medium meadow (3072 blades per patch, 3 bends) was ~200 of a 480 ms frame,
// a third of the blades ~120 ms less (docs/bench/android). Phone GPUs draw at most the mobile meadow (TerraWeave GrassTier::Mobile: 1024 blades, 2 bends).
// An entry-level phone GPU pays for every pixel: on the Adreno 610 one full-screen layer of lit ground or
// sea is ~27 ms at 1200x540, whatever is drawn on it. It starts at three quarters of the device's resolution
// (the host's resolution governor may take that down to half).
inline Profile profile(Tier t,const Device& d) {
    Profile p=profile(t);
    if (d.mobileGpu || d.weakGpu) {
        const auto phone=profile(Tier::mobile).look;
        p.look.grassBlades=std::min(p.look.grassBlades,phone.grassBlades);
        p.look.grassSegments=std::min(p.look.grassSegments,phone.grassSegments);
    }
    if (d.weakGpu) p.look.renderScale=.75f;
    return p;
}

// pick(), unless GENESIS_QUALITY names a tier.
inline Tier choose(const Device& d,const char* env="GENESIS_QUALITY") {
    Tier t=pick(d);
    if (const char* v=std::getenv(env); v && *v) parse(v,t);
    return t;
}

// Living world settings of a profile (the Sim half; Config::worldM and regrowS are the game's).
inline living::Config config(const Sim& s,living::Config base={}) {
    base.loadM=s.loadM; base.unloadM=s.unloadM; base.hotM=s.hotM; base.coolM=s.coolM;
    base.promotePerTick=s.promotePerTick; base.loadPerTick=s.loadPerTick; base.maxAgents=s.maxAgents; base.crowdM=s.crowdM;
    return base;
}
inline void apply(const Look& l,living::View& v) { v.lodPx=l.lodPx; v.maxDrawn=l.maxDrawn; }

// Frame-time governor for the living world's look: steps it down when frames run over budget and back up
// when there is room. It complements the engine's render::QualityGovernor (shadows, lights, materials,
// resolution), which the host runs next to it. Presentation only; deterministic for a given sequence of
// frame times. Level 0 is the profile as is; every level draws about a fifth less (higher LOD thresholds,
// fewer animals and bodies, nearer terrain and trees). Up to kLevels levels below the profile.
// Two more inputs, both for phones and other machines whose frame interval hides the cost:
//   triangles  the frame's model triangles: over Look::maxTriangles counts like a slow frame (with vsync a
//              GPU near its limit still shows a steady interval until it suddenly does not);
//   thermal    the platform's thermal state (engine platform::thermalState(): 0 nominal, 1 fair,
//              2 serious, 3 critical): serious holds the look at least 2 levels down, critical at the
//              bottom, so a hot phone draws less before it throttles itself.
class Governor {
public:
    static constexpr int kLevels=4;
    static constexpr int kDownFrames=45, kUpFrames=180;   // sustained frames before a change

    explicit Governor(Look base={}) : base_(base) {}
    void reset(Look base) { base_=base; level_=0; floor_=0; over_=under_=0; avgMs_=avgTri_=0; }
    int level() const { return std::max(level_,floor_); }
    float averageMs() const { return float(avgMs_); }
    double averageTriangles() const { return avgTri_; }
    const Look& base() const { return base_; }

    // Feed one measured frame time (ms, CPU or GPU, whichever is longer) and, when the host counts them,
    // the frame's model triangles. Returns true when the level changed.
    bool frame(double ms,std::int64_t triangles=-1) {
        if (!(ms>0)) return false;
        const int before=level();
        avgMs_=avgMs_<=0 ? ms : avgMs_+(ms-avgMs_)*.08;
        if (triangles>=0) avgTri_=avgTri_<=0 ? double(triangles) : avgTri_+(double(triangles)-avgTri_)*.08;
        const double budget=base_.frameBudgetMs, cap=double(base_.maxTriangles);
        const bool heavy=cap>0 && triangles>=0 && avgTri_>cap*1.05;
        // Stepping up adds about a quarter more triangles (1/0.8), so there must be room for it.
        const bool light=cap<=0 || triangles<0 || avgTri_<cap*.7;
        if (avgMs_>budget*1.1 || heavy) { ++over_; under_=0; } else if (avgMs_<budget*.7 && light) { ++under_; over_=0; } else over_=under_=0;
        if (over_>=kDownFrames && level_<kLevels) { ++level_; over_=0; avgMs_=std::min(avgMs_,budget); if (heavy) avgTri_=cap; }
        else if (under_>=kUpFrames && level_>0) { --level_; under_=0; }
        return level()!=before;
    }
    // The platform's thermal state (0 nominal .. 3 critical). Returns true when the level changed.
    bool thermal(int state) {
        const int before=level();
        floor_=state>=3 ? kLevels : state>=2 ? 2 : 0;
        return level()!=before;
    }

    // The Look at the current level.
    Look look() const {
        Look l=base_;
        const int lv=level();
        if (!lv) return l;
        float k=1;
        for (int i=0;i<lv;++i) k*=.8f;
        for (auto& px:l.lodPx) px/=k;
        l.maxDrawn=std::max(int(float(l.maxDrawn)*k),500);
        l.maxSkinned=std::max(int(float(l.maxSkinned)*k),2);
        l.terrainM=std::max(l.terrainM*(.5f+.5f*k),250.f);
        for (auto& r:l.terrainRingM) r*=.5f+.5f*k;
        l.treeM=std::max(l.treeM*k,80.f);
        l.grassPermille=std::max(int(float(l.grassPermille)*k),150);
        if (lv>=2) l.grassRing=std::max(l.grassRing-1,2);
        if (lv>=3) l.post=false;
        // Shadows, lights and resolution are the engine's render::QualityGovernor's (the host runs both).
        return l;
    }

private:
    Look base_;
    int level_=0, floor_=0, over_=0, under_=0;
    double avgMs_=0, avgTri_=0;
};

} // namespace aiverse::genesis::quality
