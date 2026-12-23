#pragma once
// Where the time of a picture goes on the processor: the flight recorder of the engine (PULSE) with the layers and passes of this scene as its scopes.
// view.pulse(300) records that many pictures and answers with the lines tools/pulse/analyze.py of the engine reads. Without it a scope costs one comparison.
// The card is not in it: a page in Safari has no clock of the card. Safari's own clock steps by a millisecond, so only means over many pictures tell.
#include "engine/pulse/Recorder.h"
#include <algorithm>
#include <chrono>
#include <string>
#include <utility>
#include <vector>
namespace genesis::world {
class Pulse {
public:
    using Clock=std::chrono::steady_clock;
    static double now() { return std::chrono::duration<double,std::milli>(Clock::now().time_since_epoch()).count(); }
    /// The time until it is destroyed goes to `id`; with `also` to the sum of that layer too.
    class Scope {
    public:
        Scope(Pulse* p, const char* id, const char* also) : p_(p), id_(id), also_(also), from_(p ? now() : 0) {}
        ~Scope() { if (!p_) return; const double ms=now()-from_; p_->add("",id_,ms); if (also_) p_->add("layer.",also_,ms); }
        Scope(const Scope&)=delete; Scope& operator=(const Scope&)=delete;
    private:
        Pulse* p_; const char* id_; const char* also_; double from_;
    };
    [[nodiscard]] Scope scope(const char* id, const char* also=nullptr) { return {left_>0 ? this : nullptr,id,also}; }

    /// The next `frames` pictures; whatever was recorded before goes.
    bool start(int frames) {
        recorder_.stop(); sums_.clear(); began_=-1; left_=std::clamp(frames,1,2000);
        return recorder_.start({.preFrames=std::size_t(left_),.postFrames=0,.thresholdMs=0});
    }
    int left() const { return left_; }
    /// A number that belongs to the picture just begun: what the page did before it.
    void note(const char* id, double v) { if (left_>0) add("",id,v); }
    /// At the start of every picture: the one before is complete now, from start to start. altitude in metres.
    void begin(double altitude) {
        if (left_<=0) return;
        const double t=now();
        if (began_>=0) {
            aiverse::pulse::Frame f; f.frame=++count_; f.seconds=began_/1000; f.ms=t-began_; f.bodyMs=std::min(body_,f.ms); f.region="scene"; f.hasCamera=true; f.eye={0,altitude,0};
            // The recorder holds 32 scopes a picture: the passes always, of the layers the dearest.
            std::stable_sort(sums_.begin(),sums_.end(),[](const auto& a, const auto& b) { const bool x=a.first.starts_with("layer."), y=b.first.starts_with("layer."); return x!=y ? y : a.second>b.second; });
            for (const auto& [id,ms]:sums_) if (!f.addScope(id,ms)) break;
            recorder_.record(f); if (--left_==0) recorder_.stop();
        }
        for (auto& s:sums_) s.second=0;
        began_=t; body_=0;
    }
    void end() { if (left_>0) body_=now()-began_; }
    /// Empty until all pictures are there.
    std::string text() const { std::ostringstream o; if (left_==0 && recorder_.ready()) recorder_.writeJsonl(o); return o.str(); }
private:
    void add(const char* front, const char* id, double ms) {
        std::string name=std::string(front)+id; for (auto& s:sums_) if (s.first==name) { s.second+=ms; return; }
        sums_.emplace_back(std::move(name),ms);
    }
    aiverse::pulse::Recorder recorder_; std::vector<std::pair<std::string,double>> sums_; double began_=-1, body_=0; std::uint64_t count_=0; int left_=0;
};
} // namespace genesis::world
