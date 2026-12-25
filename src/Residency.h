#pragma once
// GENESIS mesh residency: which creature bodies are loaded on the GPU in an open world.
//
// A world with many biomes has many breeds; only those near the player need their meshes, LOD copies,
// textures and baked animation in memory. The host reports, every frame, the largest projected size at
// which each body is wanted (from the living world's visible instances); this class decides what to
// load, in what order and what to evict:
//   - load the wanted bodies largest on screen first, at most `loadsPerFrame` per frame;
//   - keep the loaded total under `budgetBytes`: to make room it evicts bodies not wanted for the longest
//     time, then wanted ones smaller on screen than the newcomer; a body that does not fit waits;
//   - unload a body nobody wanted for `idleFrames` frames (hysteresis against popping at the edge).
// Until a body is resident the host draws its stand-in (primitive or impostor). Engine-free and
// renderer-free; examples/scene/Crowd.h drives it for genesis_wild.
#include <algorithm>
#include <cstdint>
#include <vector>

namespace aiverse::genesis::residency {

enum class State : std::uint8_t { absent, loading, resident, failed };

struct Config {
    std::int64_t budgetBytes=512ll<<20;
    int loadsPerFrame=1;
    int idleFrames=600;        // 20 s at 30 fps
    float minPx=10;            // wanted only when drawn at least this large (below: stand-ins are enough)
};

struct Stats { int resident=0, loading=0, wanted=0, loads=0, evictions=0, waiting=0; std::int64_t bytes=0; };

class Residency {
public:
    explicit Residency(Config c={}) : cfg_(c) {}
    void configure(Config c) { cfg_=c; }
    const Config& config() const { return cfg_; }

    // Assets are numbered 0..n-1; bytes is the expected memory once loaded (an estimate is fine).
    void resize(std::size_t n) { a_.resize(n); }
    void setBytes(std::size_t id,std::int64_t bytes) { grow(id); a_[id].bytes=std::max<std::int64_t>(bytes,1); }
    State state(std::size_t id) const { return id<a_.size() ? a_[id].state : State::absent; }
    const Stats& stats() const { return stats_; }

    // This frame wants `id` drawn at `px` pixels tall (call per visible instance; the largest counts).
    void want(std::size_t id,float px) { grow(id); a_[id].px=std::max(a_[id].px,px); }

    // Host callbacks: the load finished (or failed); the body was released.
    void loaded(std::size_t id,bool ok,std::int64_t bytes=0) {
        grow(id);
        auto& x=a_[id];
        x.state=ok ? State::resident : State::failed;
        if (ok && bytes>0) x.bytes=bytes;
    }

    // Ends the frame: returns the assets to start loading and those to release now (host acts on both).
    struct Plan { std::vector<std::size_t> load, evict; };
    Plan frame() {
        Plan p;
        ++frame_;
        std::int64_t used=0;
        stats_.wanted=stats_.waiting=0;
        for (auto& x:a_) {
            const bool w=x.px>=cfg_.minPx;
            if (w) { x.last=frame_; ++stats_.wanted; }
            x.wantedNow=w;
            if (x.state==State::resident || x.state==State::loading) used+=x.bytes;
        }
        // Idle bodies go.
        for (std::size_t i=0;i<a_.size();++i) {
            auto& x=a_[i];
            if (x.state==State::resident && !x.wantedNow && frame_-x.last>std::uint64_t(cfg_.idleFrames)) {
                x.state=State::absent; used-=x.bytes; p.evict.push_back(i); ++stats_.evictions;
            }
        }
        // Wanted and absent, largest on screen first (ties: lower id).
        std::vector<std::size_t> order;
        for (std::size_t i=0;i<a_.size();++i) if (a_[i].wantedNow && a_[i].state==State::absent) order.push_back(i);
        std::sort(order.begin(),order.end(),[&](std::size_t l,std::size_t r) { return a_[l].px!=a_[r].px ? a_[l].px>a_[r].px : l<r; });
        int starts=0;
        for (std::size_t id:order) {
            if (starts>=cfg_.loadsPerFrame) { ++stats_.waiting; continue; }
            auto& x=a_[id];
            // Make room: first bodies nobody wants now (least recently wanted first), then wanted ones
            // smaller on screen than this one.
            while (used+x.bytes>cfg_.budgetBytes) {
                std::size_t victim=a_.size();
                for (std::size_t j=0;j<a_.size();++j) {
                    const auto& v=a_[j];
                    if (v.state!=State::resident || j==id) continue;
                    if (!v.wantedNow) { if (victim==a_.size() || a_[victim].wantedNow || v.last<a_[victim].last) victim=j; }
                    else if (v.px<x.px && (victim==a_.size() || (a_[victim].wantedNow && v.px<a_[victim].px))) victim=j;
                }
                if (victim==a_.size()) break;
                a_[victim].state=State::absent; used-=a_[victim].bytes; p.evict.push_back(victim); ++stats_.evictions;
            }
            if (used+x.bytes>cfg_.budgetBytes) { ++stats_.waiting; continue; }
            x.state=State::loading; used+=x.bytes; p.load.push_back(id); ++starts; ++stats_.loads;
        }
        stats_.resident=stats_.loading=0;
        for (auto& x:a_) {
            stats_.resident+=x.state==State::resident;
            stats_.loading+=x.state==State::loading;
            x.px=0;
        }
        stats_.bytes=used;
        return p;
    }

private:
    struct Asset { State state=State::absent; std::int64_t bytes=1; float px=0; std::uint64_t last=0; bool wantedNow=false; };
    void grow(std::size_t id) { if (id>=a_.size()) a_.resize(id+1); }
    Config cfg_;
    std::vector<Asset> a_;
    std::uint64_t frame_=0;
    Stats stats_;
};

} // namespace aiverse::genesis::residency
