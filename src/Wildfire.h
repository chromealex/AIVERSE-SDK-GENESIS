#pragma once
// GENESIS wildfire: fires that start, run with the wind and burn the land the ecology grows.
//
// The map is a sparse grid of cells (10 m by default). Only cells that burn or have burnt exist.
//
//   ignition   a lightning strike, an eruption, a camp fire or the player put fire to a cell; it
//              takes if the cell has fuel and the ground is dry enough (Weather.h dryness)
//   spread     every fire step a burning cell tries its eight neighbours: the chance grows with
//              the neighbour's fuel, the dryness, the wind blowing that way (Rothermel's shape:
//              downwind runs fast, upwind creeps) and the slope (fire runs uphill); rain damps
//              it and a downpour puts it out
//   burning    a cell burns for a time that grows with its fuel, then is burnt: a scorch the
//              renderer darkens and the ecology loses its plants on (Ecology.h vegetation);
//              the scorch fades as the plants come back (Config::scorchMs)
//   bounds     cells farther than Config::reachMm from the focus burn out (the simulated area
//              follows the players), and at most Config::maxBurning cells burn at once
//
// The fuel of a cell comes from a callback (Realm.h: ecology vegetation times plant cover, none
// in water or snow). Integer state in an ordered map, a seeded hash per cell and step: the same
// fire in both numeric modes and on every platform.
#include "Valid.h"
#include "Fire.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <vector>

namespace aiverse::genesis::wildfire {
using I=std::int64_t;

enum class Cause : std::uint8_t { lightning, player, camp, eruption, spread };
inline const char* name(Cause c) {
    static const char* n[]={"lightning","player","camp","eruption","spread"};
    return n[int(c)];
}

struct Config {
    I cellMm=10000;            // side of a fire cell
    I stepMs=500;              // one fire step
    I burnMs=24000;            // burn time of a cell at full fuel
    I scorchMs=1800000;        // a burnt cell's scorch fades over this (half an Earth game year)
    I reachMm=700000;          // cells farther than this from the focus burn out
    I maxBurning=4000;
    I spreadPermille=25;       // chance per step to a full-fuel neighbour on dry, still, flat ground (about 0.5 m/s; 8 m/s downwind: about 4 m/s)
};

// The conditions of a fire step (from the weather).
struct Air {
    I dryness=500;             // permille, Weather.h
    I rainPermille=0;
    I windMmS=0, windTenths=2700;   // speed and direction the wind blows FROM
    // Oxygen of the air, dry permille. Plant fuel does not keep burning below about 16 % O2
    // (Belcher & McElwain 2008, Science 321, 1197): on such a planet nothing takes.
    I oxygenPermille=210;
};
inline constexpr I kFireOxygenPermille=fire::burnPermille;   // one rule for the SDK (Fire.h)

struct Cell {
    I x=0, z=0;                // cell index
    bool burning=false;
    I fuel=0;                  // permille, at ignition
    I startMs=0, endMs=0;      // burning from / burns out (or burnt at)
    Cause cause=Cause::spread;
};

struct Burnt { I xMm=0, zMm=0, areaMm2=0, fuel=0; };      // a cell that just burnt out
struct Ignition { I xMm=0, zMm=0; Cause cause=Cause::spread; bool took=false; };

namespace detail {
inline std::uint64_t mix(std::uint64_t x) {
    x+=0x9e3779b97f4a7c15ULL; x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL; x=(x^(x>>27))*0x94d049bb133111ebULL; return x^(x>>31);
}
inline I floorDiv(I a,I b) { return a>=0 ? a/b : -((-a+b-1)/b); }
inline std::uint64_t key(I x,I z) { return (std::uint64_t(std::uint32_t(std::int32_t(x)))<<32)|std::uint32_t(std::int32_t(z)); }
// cos of an angle in tenths of a degree, x1000, for the eight neighbour directions only.
inline I cos8(int k) { static constexpr I c[8]={1000,707,0,-707,-1000,-707,0,707}; return c[k&7]; }
} // namespace detail

class Fire {
public:
    using Fuel=std::function<I(I xMm,I zMm)>;     // permille of a full fuel load
    using Height=std::function<I(I xMm,I zMm)>;   // ground height, mm

    Fire()=default;
    Fire(const Config& c,Fuel fuel,Height height,std::uint64_t seed)
        : cfg_(c), fuel_(std::move(fuel)), height_(std::move(height)), seed_(seed) {
        cfg_.cellMm=std::max<I>(cfg_.cellMm,1000);
        cfg_.stepMs=std::max<I>(cfg_.stepMs,50);
        cfg_.burnMs=std::max<I>(cfg_.burnMs,cfg_.stepMs*2);
    }

    const Config& config() const { return cfg_; }
    I cellOf(I mm) const { return detail::floorDiv(mm,cfg_.cellMm); }
    I centre(I c) const { return c*cfg_.cellMm+cfg_.cellMm/2; }

    // Put fire to a point. Takes if the cell has fuel and the ground is dry enough.
    Ignition ignite(I xMm,I zMm,Cause cause,const Air& air,I ms) {
        Ignition r{xMm,zMm,cause,false};
        const I cx=cellOf(xMm), cz=cellOf(zMm);
        const auto k=detail::key(cx,cz);
        if (const auto it=cells_.find(k); it!=cells_.end() && (it->second.burning || ms<it->second.endMs+cfg_.scorchMs/2)) return r;
        const I f=fuelAt(cx,cz);
        // A player's torch or a camp fire is held to the fuel; lightning needs drier ground.
        const I needDry=cause==Cause::lightning ? 450 : cause==Cause::eruption ? 100 : 250;
        if (f<150 || air.dryness<needDry || air.rainPermille>=400 || air.oxygenPermille<kFireOxygenPermille) return r;
        if (int(burningCount_)>=cfg_.maxBurning) return r;
        light(cx,cz,f,cause,ms);
        r.took=true;
        ignitions_.push_back(r);
        return r;
    }

    // Advance to a game time; `focus` is where the simulated area is centred.
    void advance(I ms,const Air& air,I focusXMm,I focusZMm) {
        while (stepAt_+cfg_.stepMs<=ms) {
            stepAt_+=cfg_.stepMs;
            step(stepAt_,air,focusXMm,focusZMm);
        }
    }

    // Cells burnt out since the last call (the realm takes their plants from the ecology).
    std::vector<Burnt> takeBurnt() { std::vector<Burnt> b; b.swap(burnt_); return b; }
    std::vector<Ignition> takeIgnitions() { std::vector<Ignition> b; b.swap(ignitions_); return b; }

    // Burning cells: for a renderer (flames, smoke, light) and for animals that flee.
    template <class F> void eachBurning(F&& f) const { for (const auto& [k,c]:cells_) if (c.burning) f(c); }
    std::size_t burning() const { return burningCount_; }
    std::size_t cells() const { return cells_.size(); }
    I burntTotalMm2() const { return burntTotal_; }

    // Scorch at a point: 0 none, 1000 freshly burnt (and burning cells: 1000).
    I scorch(I xMm,I zMm,I ms) const {
        const auto it=cells_.find(detail::key(cellOf(xMm),cellOf(zMm)));
        if (it==cells_.end()) return 0;
        if (it->second.burning) return 1000;
        return std::clamp<I>(1000-(ms-it->second.endMs)*1000/std::max<I>(cfg_.scorchMs,1),0,1000);
    }
    bool burningAt(I xMm,I zMm) const {
        const auto it=cells_.find(detail::key(cellOf(xMm),cellOf(zMm)));
        return it!=cells_.end() && it->second.burning;
    }
    // The nearest burning cell within a radius (false: none).
    bool nearestBurning(I xMm,I zMm,I radiusMm,I& outX,I& outZ) const {
        I best=radiusMm*radiusMm+1;
        bool found=false;
        for (const auto& [k,c]:cells_) {
            if (!c.burning) continue;
            const I dx=centre(c.x)-xMm, dz=centre(c.z)-zMm, d=dx*dx+dz*dz;
            if (d<best) { best=d; outX=centre(c.x); outZ=centre(c.z); found=true; }
        }
        return found;
    }

    std::uint64_t digest() const {
        std::uint64_t h=0x84222325cbf29ce4ULL^seed_;
        auto u=[&](std::uint64_t v) { h^=v; h*=0x100000001b3ULL; };
        u(std::uint64_t(stepAt_)); u(std::uint64_t(burntTotal_));
        for (const auto& [k,c]:cells_) { u(k); u(std::uint64_t(c.burning)|std::uint64_t(c.cause)<<8); u(std::uint64_t(c.fuel)); u(std::uint64_t(c.startMs)); u(std::uint64_t(c.endMs)); }
        return h;
    }

    // Snapshot fields (src/Snapshot.h): the cells and the totals; config, fuel, height and seed come
    // from the constructor.
    template<class A> void io(A& a) {
        a.map("cells",cells_,[](A& a,Cell& c) { a("x",c.x); a("z",c.z); a("burning",c.burning); a("fuel",c.fuel); a("startMs",c.startMs); a("endMs",c.endMs); a("cause",c.cause); });
        std::uint64_t n=burningCount_; a("burningCount",n); burningCount_=std::size_t(n);
        a("stepAt",stepAt_); a("burntTotal",burntTotal_);
        a.list("burnt",burnt_,[](A& a,Burnt& b) { a("xMm",b.xMm); a("zMm",b.zMm); a("areaMm2",b.areaMm2); a("fuel",b.fuel); });
        a.list("ignitions",ignitions_,[](A& a,Ignition& g) { a("xMm",g.xMm); a("zMm",g.zMm); a("cause",g.cause); a("took",g.took); });
    }

    // Whether read state can be used (Valid.h); gameMs: the clock advance() is called with.
    bool valid(I gameMs) const {
        namespace v=aiverse::genesis::valid;
        std::size_t burning=0;
        for (const auto& [k,c]:cells_) {
            if (k!=detail::key(c.x,c.z) || !v::whole(c.x,v::kFarMm/cfg_.cellMm+1) || !v::whole(c.z,v::kFarMm/cfg_.cellMm+1)) return false;
            if (c.fuel<0 || c.fuel>1000 || !v::whole(c.startMs,v::kMs) || !v::whole(c.endMs,v::kMs) || !v::known(c.cause,int(Cause::spread)+1)) return false;
            burning+=c.burning;
        }
        for (const auto& b:burnt_) if (!v::place(b.xMm,b.zMm) || !v::whole(b.areaMm2) || !v::whole(b.fuel,1000)) return false;
        for (const auto& g:ignitions_) if (!v::place(g.xMm,g.zMm) || !v::known(g.cause,int(Cause::spread)+1)) return false;
        return burning==burningCount_ && burntTotal_>=0 && burntTotal_<=(I(1)<<60) && v::whole(stepAt_,v::kMs) && gameMs-stepAt_<=v::kBehindMs;
    }

private:
    I fuelAt(I cx,I cz) const { return fuel_ ? std::clamp<I>(fuel_(centre(cx),centre(cz)),0,1000) : 0; }
    I heightAt(I cx,I cz) const { return height_ ? height_(centre(cx),centre(cz)) : 0; }

    void light(I cx,I cz,I f,Cause cause,I ms) {
        Cell c;
        c.x=cx; c.z=cz; c.burning=true; c.fuel=f; c.startMs=ms; c.cause=cause;
        // Light fuel (grass) flashes through, a full forest load burns long.
        c.endMs=ms+std::max<I>(cfg_.burnMs*(300+f*700/1000)/1000,cfg_.stepMs*2);
        cells_[detail::key(cx,cz)]=c;
        ++burningCount_;
    }

    void step(I ms,const Air& air,I fx,I fz) {
        // The wind blows towards from+180 degrees; neighbour k lies at k*45 degrees (0 = +z, clockwise to +x).
        const I toTenths=(air.windTenths+1800)%3600;
        const I windMs=std::clamp<I>(air.windMmS,0,40000);
        const I rainDamp=std::clamp<I>(1000-air.rainPermille*2,0,1000);
        const I dry=std::clamp<I>((air.dryness-200)*1000/500,0,1000);
        static constexpr int dx[8]={0,1,1,1,0,-1,-1,-1}, dz[8]={1,1,0,-1,-1,-1,0,1};
        std::vector<std::pair<std::uint64_t,Cell>> fresh;
        std::vector<std::uint64_t> out;
        const I reach2=cfg_.reachMm*cfg_.reachMm;
        for (auto& [k,c]:cells_) {
            if (!c.burning) {
                if (ms-c.endMs>cfg_.scorchMs) out.push_back(k);
                continue;
            }
            const I mx=centre(c.x)-fx, mz=centre(c.z)-fz;
            const bool far=mx*mx+mz*mz>reach2;
            // A downpour puts a cell out; heavy rain shortens it.
            const auto h=detail::mix(seed_^detail::mix(k)^std::uint64_t(ms)*0x9e3779b1ULL);
            if (ms>=c.endMs || far || (air.rainPermille>=600 && h%1000<300)) {
                c.burning=false; c.endMs=ms; --burningCount_;
                const I area=cfg_.cellMm*cfg_.cellMm;
                burntTotal_+=area/1000000;
                burnt_.push_back({centre(c.x),centre(c.z),area,c.fuel});
                continue;
            }
            const I here=heightAt(c.x,c.z);
            for (int n=0;n<8;++n) {
                const I nx=c.x+dx[n], nz=c.z+dz[n];
                const auto nk=detail::key(nx,nz);
                if (cells_.count(nk)) continue;
                const I f=fuelAt(nx,nz);
                if (f<120) continue;
                // Wind: cos of the angle between the spread and the wind's heading.
                const I dirTenths=n*450;
                const I diff=((dirTenths-toTenths)%3600+3600)%3600;
                const int k8=int((diff+225)/450)&7;
                const I align=detail::cos8(k8);
                I wind=1000+windMs*align*2/10000;                 // 10 m/s downwind: x3, upwind: x0.25
                wind=std::clamp<I>(wind,250,6000);
                // Slope: fire runs uphill (rise over run, permille), damped downhill.
                const I run=n%2 ? cfg_.cellMm*1414/1000 : cfg_.cellMm;
                const I rise=(heightAt(nx,nz)-here)*1000/std::max<I>(run,1);
                const I slope=std::clamp<I>(1000+rise*3,400,4000);
                const I p=cfg_.spreadPermille*f/1000*dry/1000*wind/1000*slope/1000*rainDamp/1000;
                const auto hn=detail::mix(h^std::uint64_t(n+1)*0x2545f4914f6cdd1dULL);
                if (I(hn%1000)<p && int(burningCount_+fresh.size())<cfg_.maxBurning) {
                    Cell nc;
                    nc.x=nx; nc.z=nz; nc.burning=true; nc.fuel=f; nc.startMs=ms; nc.cause=Cause::spread;
                    nc.endMs=ms+std::max<I>(cfg_.burnMs*(300+f*700/1000)/1000,cfg_.stepMs*2);
                    bool dup=false;
                    for (const auto& fr:fresh) if (fr.first==nk) { dup=true; break; }
                    if (!dup) fresh.push_back({nk,nc});
                }
            }
        }
        for (auto k:out) cells_.erase(k);
        for (auto& [k,c]:fresh) { cells_[k]=c; ++burningCount_; }
    }

    Config cfg_{};
    Fuel fuel_;
    Height height_;
    std::uint64_t seed_=0;
    std::map<std::uint64_t,Cell> cells_;
    std::size_t burningCount_=0;
    I stepAt_=0;
    I burntTotal_=0;            // m2
    std::vector<Burnt> burnt_;
    std::vector<Ignition> ignitions_;
};

} // namespace aiverse::genesis::wildfire
