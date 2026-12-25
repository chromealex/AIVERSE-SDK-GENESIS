#pragma once
// One settlement as the page's ground worker hands it to the scene (docs/town-life.md): the plan of the houses and roads, how its people are and live, what the houses are
// made of. The worker has the whole ground and the history of the people (TownshipOf.h); the scene has neither, only these bytes. Both are built from the same source, so
// what is plain memory goes over as it lies.
//   const auto bytes=t.packed();      Township t; if (t.unpack(bytes, size)) ...
#include "AbodePlan.h"
#include "../../src/Kindred.h"
#include "../../src/Nation.h"
#include <array>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

namespace genesis::world {
namespace nation=aiverse::genesis::nation; namespace kindred=aiverse::genesis::kindred;

struct Township {
    static constexpr std::uint32_t kMark=0x35535754u;      // "TWS5": another one with every change of what is written
    enum Who { Man, Woman, Elder, Child, Tame, kWho };
    nation::Town plan; nation::Era era=nation::Era::Rooted; nation::Ways ways; kindred::Traits folk; double year=0, dayHours=24; bool locked=false;
    abode::Town homes; abode::Land land; abode::Folk build;
    std::array<int,kWho> kinds{-1,-1,-1,-1,-1}; std::array<double,kWho> speeds{1.3,1.3,1,1.2,.8};      // numbers of the bodies in the bestiary of the planet, gen:PLANET:NUMBER
    static constexpr int kWorn=1024; static constexpr double kRound=1.15;      // the map of what feet have worn: its side, and its half against the radius of the town
    std::vector<std::uint8_t> worn;                                            // Dwellers::worn(); empty: too large a town for it

    std::vector<std::uint8_t> packed() const { std::vector<std::uint8_t> o; Pen p{&o}; auto mark=kMark; p(mark); const_cast<Township*>(this)->each(p); return o; }
    bool unpack(const std::uint8_t* from, std::size_t size) { Pen p{nullptr,from,from+size}; std::uint32_t mark=0; p(mark); if (mark!=kMark) return false; each(p); return p.good && p.at==p.end; }

private:
    struct Pen {      // writes into `out`, or reads from at..end
        std::vector<std::uint8_t>* out=nullptr; const std::uint8_t *at=nullptr, *end=nullptr; bool good=true;
        void bytes(void* v, std::size_t n) { if (out) { const auto* p=static_cast<const std::uint8_t*>(v); out->insert(out->end(),p,p+n); } else if (!good || std::size_t(end-at)<n) good=false; else if (n) { std::memcpy(v,at,n); at+=n; } }
        template<class T> requires std::is_trivially_copyable_v<T> void operator()(T& v) { bytes(&v,sizeof v); }
        template<class T> std::size_t count(std::vector<T>& v, std::size_t least) { auto n=std::uint32_t(v.size()); (*this)(n); if (!out) { if (!good || n>std::size_t(end-at)/least) { good=false; n=0; } v.resize(n); } return n; }
        template<class T> requires std::is_trivially_copyable_v<T> void operator()(std::vector<T>& v) { const auto n=count(v,sizeof(T)); bytes(v.data(),n*sizeof(T)); }
        template<class T> requires (!std::is_trivially_copyable_v<T>) void operator()(std::vector<T>& v) { count(v,1); for (auto& q:v) (*this)(q); }
        void operator()(nation::Road& r) { (*this)(r.from); (*this)(r.to); (*this)(r.way); (*this)(r.width); (*this)(r.grade); (*this)(r.built); (*this)(r.gone); (*this)(r.bridge); }
        void operator()(nation::Wall& w) { (*this)(w.way); (*this)(w.high); (*this)(w.built); (*this)(w.gone); (*this)(w.gates); }
        void operator()(abode::Way& w) { (*this)(w.line); (*this)(w.width); (*this)(w.grade); (*this)(w.bridge); (*this)(w.built); (*this)(w.gone); }
        void operator()(mass::Mass& m) { (*this)(m.seed); (*this)(m.cell); (*this)(m.nx); (*this)(m.ny); (*this)(m.nz); (*this)(m.x0); (*this)(m.y0); (*this)(m.z0); std::vector<std::uint32_t> q; if (out) q=m.packed(); (*this)(q); if (!out && good) good=m.unpack(q); }
        void operator()(abode::Fence& w) { (*this)(w.line); (*this)(w.height); (*this)(w.gates); (*this)(w.built); (*this)(w.gone); }
    };
    template<class P> void each(P& p) {
        const auto all=[&](auto&... v) { (p(v),...); };
        { auto& t=plan; all(t.id,t.body,t.dir,t.founded,t.ended,t.population,t.radius,t.material,t.capital,t.port,t.wealth,t.power,t.stock,t.needs,t.jobs,t.version,t.nodes,t.plots,t.roads,t.walls,t.districts); }
        { auto& f=folk; all(f.present,f.no,f.seed,f.gravity,f.warmC,f.heightM,f.headM,f.massKg,f.fingers,f.girth,f.limbs,f.fur,f.snout,f.dark,f.bigEyes,f.longEars,f.wideNose,f.warmBlooded,f.day,f.fire,f.settled,f.food,f.stage,f.band,f.lifeYears,f.grownYears,f.foodKgDay,f.loadKg,f.walkMps,f.coldC,f.hotC,f.awakened,f.epochs); }
        { auto& t=homes; all(t.id,t.up,t.radius,t.whole,t.population,t.power,t.material,t.era,t.seed,t.version,t.since,t.plots,t.ways,t.walls,t.districts,t.masses,t.works); }
        all(era,ways,year,dayHours,locked,land,build,kinds,speeds,worn);
    }
};

} // namespace genesis::world
