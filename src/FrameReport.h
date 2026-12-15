#pragma once
// GENESIS frame report: what one run of a living world cost on this machine, as a small JSON file.
//
// The host feeds every drawn frame (CPU time, the real frame interval, triangles, draw calls and the
// living world's own costs) and a few device readings (resident memory, thermal state). write() gives
// percentiles, hitches and maxima, so runs on a phone, a weak laptop and the cloud compare line by line
// (genesis_wild: GENESIS_WILD_REPORT=<file>; tools/bench/wild_tiers.sh runs every quality tier).
// Engine-free and renderer-free.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

namespace aiverse::genesis::report {

struct Frame {
    double cpuMs=0;            // the frame's CPU work (simulation, collection, submission, render encode)
    double intervalMs=0;       // real time since the previous frame (what the player sees)
    std::int64_t triangles=0, drawCalls=0, drawn=0;
    double simUs=0, collectUs=0, submitUs=0;
    int governorLevel=0;
};

class FrameReport {
public:
    int warmup=60;             // frames left out of the percentiles (loading, first tiles, shader compiles)
    double hitchMs=0;          // an interval above this is a hitch (0: twice the budget)

    void add(const Frame& f) { frames_.push_back(f); }
    void memory(double rssMiB) { if (rssMiB>rssMax_) rssMax_=rssMiB; }
    void thermal(int state) { thermalMax_=std::max(thermalMax_,state); }
    // Free-form numbers and strings that end up as they are (tier, device, budgets, loads...).
    void set(const std::string& key,double v) { num_[key]=v; }
    void set(const std::string& key,const std::string& v) { str_[key]=v; }
    std::size_t frames() const { return frames_.size(); }

    static double percentile(std::vector<double> v,double p) {
        if (v.empty()) return 0;
        std::sort(v.begin(),v.end());
        const double r=p*double(v.size()-1);
        const std::size_t i=std::size_t(r);
        const double t=r-double(i);
        return i+1<v.size() ? v[i]+(v[i+1]-v[i])*t : v[i];
    }

    std::string json(double budgetMs) const {
        std::vector<double> cpu, interval, tri, calls, sim, collect, submit;
        int hitches=0, levelMax=0;
        const double hitch=hitchMs>0 ? hitchMs : budgetMs*2;
        for (std::size_t i=0;i<frames_.size();++i) {
            const auto& f=frames_[i];
            levelMax=std::max(levelMax,f.governorLevel);
            if (int(i)<warmup) continue;
            cpu.push_back(f.cpuMs); interval.push_back(f.intervalMs); tri.push_back(double(f.triangles));
            calls.push_back(double(f.drawCalls)); sim.push_back(f.simUs); collect.push_back(f.collectUs); submit.push_back(f.submitUs);
            hitches+=f.intervalMs>hitch;
        }
        std::string out="{\n";
        auto put=[&](const std::string& k,const std::string& v) { out+="  \""+k+"\": "+v+",\n"; };
        auto num=[](double v) { char b[48]; std::snprintf(b,sizeof b,std::fabs(v-std::round(v))<1e-9 && std::fabs(v)<1e15 ? "%.0f" : "%.3f",v); return std::string(b); };
        auto stats=[&](const std::vector<double>& v) {
            double mean=0, mx=0;
            for (double x:v) { mean+=x; mx=std::max(mx,x); }
            mean/=double(std::max<std::size_t>(v.size(),1));
            return "{\"mean\": "+num(mean)+", \"p50\": "+num(percentile(v,.5))+", \"p95\": "+num(percentile(v,.95))+
                   ", \"p99\": "+num(percentile(v,.99))+", \"max\": "+num(mx)+"}";
        };
        for (const auto& [k,v]:str_) {
            std::string e;
            for (char c:v) { if (c=='"' || c=='\\') e+='\\'; if (std::uint8_t(c)>=0x20) e+=c; }
            put(k,"\""+e+"\"");
        }
        for (const auto& [k,v]:num_) put(k,num(v));
        put("frames",num(double(frames_.size())));
        put("measuredFrames",num(double(cpu.size())));
        put("budgetMs",num(budgetMs));
        put("cpuMs",stats(cpu));
        put("intervalMs",stats(interval));
        put("hitches",num(hitches));
        put("hitchMs",num(hitch));
        put("triangles",stats(tri));
        put("drawCalls",stats(calls));
        put("simUs",stats(sim));
        put("collectUs",stats(collect));
        put("submitUs",stats(submit));
        put("governorLevelMax",num(levelMax));
        put("rssMiBMax",num(rssMax_));
        out+="  \"thermalMax\": "+num(thermalMax_)+"\n}\n";
        return out;
    }
    bool write(const std::string& path,double budgetMs) const {
        FILE* f=std::fopen(path.c_str(),"wb");
        if (!f) return false;
        const auto s=json(budgetMs);
        const bool ok=std::fwrite(s.data(),1,s.size(),f)==s.size();
        return std::fclose(f)==0 && ok;
    }

private:
    std::vector<Frame> frames_;
    std::map<std::string,double> num_;
    std::map<std::string,std::string> str_;
    double rssMax_=0;
    int thermalMax_=0;
};

} // namespace aiverse::genesis::report
