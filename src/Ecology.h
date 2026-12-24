#pragma once
// GENESIS ecology as gameplay: plants, grazers and predators of a map, cell by cell.
//
// Living.h draws herds at a game density; this header keeps the balance behind them, so that
// what the player does to one level shows in the others: shoot out the predators and the grazers
// multiply and eat the forest down, until they starve back; overhunt the grazers and the forest
// comes back while the predators thin out.
//
//   cells     the map is cut into square cells (128 m by default). A cell the game has never
//             touched is at the balance point; a touched cell is simulated from then on.
//   model     vegetation V (share of the cell's plant capacity), grazers G and predators P
//             (relative to their balanced game density), per planet year:
//               dV = rV V (1 - V) + rV s (1 - V) - q G f(V)        f(V) = V / (V + Kv)
//               dG = G (b f(V) - mG) - a P G / (G + 1)
//               dP = P (e a G / (G + 1) - mP)
//             plus migration between neighbouring cells (and in from untouched ones). s is a
//             seed bank: a grazed-out cell regrows when the grazers are gone.
//   balance   q, b and e are solved so that the balance point is V0 = 0.6, G = P = 1 on every
//             planet; the planet sets how fast things move: plant growth from its productivity,
//             grazer and predator turnover from their body masses (Kleiber: rate ~ M^-1/4).
//             Without predators on the planet the grazers alone hold the balance.
//   gameplay  a kill takes one animal's share of the cell; cull() and plant() let a game remove
//             predators, poison grazers or plant a forest. vegetation(x, z) is what a renderer
//             thins its trees and grass by.
//
// Integer arithmetic on millionths with a fixed number of steps per planet year, so every
// cell is identical in both numeric modes and on every platform.
#include "Valid.h"
#include "BodyPlan.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <string>
#include <unordered_map>
#include <vector>

namespace aiverse::genesis::ecology {
using I=std::int64_t;
inline constexpr I kOne=1000000;        // the balanced level of every quantity
inline constexpr I kV0=600000;          // balanced vegetation
inline constexpr I kKv=300000;          // half-saturation of grazing
inline constexpr I kSeed=30;            // seed bank, permille of rV
inline constexpr I kSteps=100;          // steps per planet year

struct Params {
    bool present=false;      // false: no grazers on the planet (nothing to balance)
    bool predators=false;
    I rV=4000;               // vegetation regrowth per year, permille
    I q=0, b=0;              // grazing pressure and grazer gain (permille), solved for the balance
    I mG=300, mP=500;        // grazer and predator turnover per year, permille
    I a=2000, e=0;           // predation rate and conversion (permille)
    I migrateG=300, migrateP=1000;   // share of the difference to neighbours exchanged per year, permille
};

// Fourth root of a mass in kilograms, permille.
inline I root4(I massMg) {
    const I r2=bodyplan::isqrt(std::clamp<I>(massMg,1,I(1)<<40));
    return std::max<I>(bodyplan::isqrt(r2*1000000)*1000/31623,1);
}

// productivityPermille: the planet's plant productivity (bodyplan factors, Earth 1000).
inline Params derive(I productivityPermille,I grazerMassMg,I predatorMassMg,bool grazers,bool predators) {
    Params p;
    p.present=grazers;
    p.predators=grazers && predators;
    p.rV=std::clamp<I>(4000*std::clamp<I>(productivityPermille,150,3000)/1000,600,12000);
    p.mG=std::clamp<I>(300*root4(70000000)/root4(grazerMassMg),50,3000);
    p.mP=std::clamp<I>(500*root4(31000000)/root4(std::max<I>(predatorMassMg,1)),80,4000);
    const I f0=kV0*kOne/(kV0+kKv);                                  // f(V0), millionths
    // Plants at balance: regrowth plus seed bank equals grazing.
    const I grow=p.rV*(kV0/1000)*((kOne-kV0)/1000)/1000+p.rV*kSeed*(kOne-kV0)/kOne;   // micro per year
    p.q=grow*1000/(f0/1000)/1000;                                  // permille: q * 1 * f0 = grow
    // Predation at balance: a P G / (G + 1) = a / 2.
    const I pred=p.predators ? p.a/2 : 0;
    p.b=(p.mG+pred)*kOne/f0;                                        // b f0 = mG + a/2
    p.e=p.predators ? p.mP*2000/p.a : 0;                            // e a / 2 = mP
    return p;
}

struct Cell { I v=kV0, g=kOne, p=kOne; };

inline Cell balance(const Params& p) { Cell c; if (!p.predators) c.p=0; if (!p.present) c.g=0; return c; }

// One step (1/kSteps of a year) of one cell, given the mean of its neighbours.
inline Cell step(const Params& p,const Cell& c,const Cell& around) {
    Cell n=c;
    if (!p.present) return n;
    const I V=c.v, G=c.g, P=c.p;
    const I f=V*kOne/(V+kKv);
    const I dV=p.rV*(V/1000)*((kOne-V)/1000)/1000+p.rV*kSeed*(kOne-V)/kOne-p.q*(G/1000)*(f/1000)/1000;
    const I pred=p.predators ? p.a*(P/1000)*(G*1000/(G+kOne))/1000 : 0;     // micro per year (P G/(G+1))
    const I dG=G/1000*((p.b*f/kOne)-p.mG)-pred+p.migrateG*((around.g-G)/1000);
    const I dP=p.predators ? (P/1000)*(p.e*p.a/1000*(G*1000/(G+kOne))/1000-p.mP)+p.migrateP*((around.p-P)/1000) : 0;
    n.v=std::clamp<I>(V+dV/kSteps,0,kOne);
    n.g=std::clamp<I>(G+dG/kSteps,0,8*kOne);
    n.p=std::clamp<I>(P+dP/kSteps,0,8*kOne);
    return n;
}

inline std::string describe(const Params& p) {
    char line[240];
    std::snprintf(line,sizeof line,"present=%d predators=%d rV=%lld q=%lld b=%lld mG=%lld mP=%lld a=%lld e=%lld migrate=%lld/%lld",
        int(p.present),int(p.predators),(long long)p.rV,(long long)p.q,(long long)p.b,(long long)p.mG,(long long)p.mP,(long long)p.a,
        (long long)p.e,(long long)p.migrateG,(long long)p.migrateP);
    return line;
}

// The cells of a map. Cells are created on first touch at the balance point; every tick of the
// game advances the integer clock, and the simulated cells step kSteps times per game year.
class Map {
public:
    Map()=default;
    Map(Params p,I cellMm) : p_(p), cellMm_(std::max<I>(cellMm,1000)) {}

    const Params& params() const { return p_; }
    I cellMm() const { return cellMm_; }
    std::size_t cells() const { return cells_.size(); }
    I steps() const { return steps_; }

    static std::uint64_t key(I cx,I cz) { return (std::uint64_t(std::uint32_t(std::int32_t(cx)))<<32)|std::uint32_t(std::int32_t(cz)); }
    I cellOf(I mm) const { return mm>=0 ? mm/cellMm_ : -((-mm+cellMm_-1)/cellMm_); }

    Cell at(I xMm,I zMm) const {
        const auto it=cells_.find(key(cellOf(xMm),cellOf(zMm)));
        return it==cells_.end() ? balance(p_) : it->second;
    }
    Cell& touch(I xMm,I zMm) {
        const auto k=key(cellOf(xMm),cellOf(zMm));
        auto it=cells_.find(k);
        if (it==cells_.end()) { it=cells_.emplace(k,balance(p_)).first; order_.push_back(k); }
        return it->second;
    }
    // Remove a share of a level in the cells within a radius (cull, poison, fire...): permille.
    void cull(I xMm,I zMm,I radiusMm,char what,I permille) {
        const I c0x=cellOf(xMm-radiusMm), c1x=cellOf(xMm+radiusMm), c0z=cellOf(zMm-radiusMm), c1z=cellOf(zMm+radiusMm);
        for (I cz=c0z;cz<=c1z;++cz) for (I cx=c0x;cx<=c1x;++cx) {
            const I mx=cx*cellMm_+cellMm_/2, mz=cz*cellMm_+cellMm_/2;
            const I dx=mx-xMm, dz=mz-zMm;
            if (dx*dx+dz*dz>radiusMm*radiusMm) continue;
            auto& c=touch(mx,mz);
            I& v=what=='v' ? c.v : what=='g' ? c.g : c.p;
            v=std::max<I>(v-v*std::clamp<I>(permille,0,1000)/1000,0);
        }
    }
    // The one cell at a point: take a share of a level (permille).
    void cullCell(I xMm,I zMm,char what,I permille) {
        auto& c=touch(xMm,zMm);
        I& v=what=='v' ? c.v : what=='g' ? c.g : c.p;
        v=std::max<I>(v-v*std::clamp<I>(permille,0,1000)/1000,0);
    }
    // Plant: add a share (permille) of the plant capacity to the cells within a radius.
    void grow(I xMm,I zMm,I radiusMm,I permille) {
        const I c0x=cellOf(xMm-radiusMm), c1x=cellOf(xMm+radiusMm), c0z=cellOf(zMm-radiusMm), c1z=cellOf(zMm+radiusMm);
        bool any=false;
        for (I cz=c0z;cz<=c1z;++cz) for (I cx=c0x;cx<=c1x;++cx) {
            const I mx=cx*cellMm_+cellMm_/2, mz=cz*cellMm_+cellMm_/2;
            const I dx=mx-xMm, dz=mz-zMm;
            if (dx*dx+dz*dz>radiusMm*radiusMm) continue;
            auto& c=touch(mx,mz);
            c.v=std::min<I>(c.v+kOne*std::clamp<I>(permille,0,1000)/1000,kOne);
            any=true;
        }
        if (!any) { auto& c=touch(xMm,zMm); c.v=std::min<I>(c.v+kOne*std::clamp<I>(permille,0,1000)/1000,kOne); }
    }
    // Advance all touched cells one step (deterministic order: by first touch).
    void step() {
        std::vector<Cell> next(order_.size());
        for (std::size_t i=0;i<order_.size();++i) {
            const auto k=order_[i];
            const I cx=I(std::int32_t(k>>32)), cz=I(std::int32_t(k&0xffffffffu));
            Cell around{0,0,0};
            for (const auto& d:std::array<std::array<I,2>,4>{{{1,0},{-1,0},{0,1},{0,-1}}}) {
                const auto it=cells_.find(key(cx+d[0],cz+d[1]));
                const Cell n=it==cells_.end() ? balance(p_) : it->second;
                around.v+=n.v/4; around.g+=n.g/4; around.p+=n.p/4;
            }
            next[i]=ecology::step(p_,cells_.at(k),around);
        }
        for (std::size_t i=0;i<order_.size();++i) cells_[order_[i]]=next[i];
        ++steps_;
    }
    // Integer digest of all cells (parity across numeric modes).
    std::uint64_t digest() const {
        std::uint64_t h=1469598103934665603ULL;
        for (auto k:order_) {
            const auto& c=cells_.at(k);
            for (I v:{I(k),c.v,c.g,c.p}) { h^=std::uint64_t(v); h*=1099511628211ULL; }
        }
        return h;
    }

    // Snapshot fields (Snapshot.h): cells in creation order and the step count; the params and
    // cell size come from the world.
    template<class A> void io(A& a) {
        a("steps",steps_);
        if constexpr (A::reading) cells_.clear();
        if constexpr (A::named) {
            a.list("cells",order_,[this](A& a,std::uint64_t& k) {
                a("key",k);
                Cell& c=cells_[k];
                a("v",c.v); a("g",c.g); a("p",c.p);
            });
        } else {
            a(order_);
            for (auto k:order_) {
                Cell& c=cells_[k];
                a(c.v); a(c.g); a(c.p);
            }
        }
    }

    // Whether read state can be stepped (Valid.h).
    bool valid() const {
        namespace v=aiverse::genesis::valid;
        if (steps_<0 || steps_>v::kCount || order_.size()!=cells_.size()) return false;   // a cell listed twice
        for (const auto& [k,c]:cells_) for (I x:{c.v,c.g,c.p}) if (x<0 || x>I(1000000000)) return false;
        return true;
    }

private:
    Params p_{};
    I cellMm_=128000;
    std::unordered_map<std::uint64_t,Cell> cells_;
    std::vector<std::uint64_t> order_;
    I steps_=0;
};

} // namespace aiverse::genesis::ecology
