#pragma once
// One settlement as the page's ground worker hands it to the scene (docs/town-life.md): the plan of the houses and roads, how its people are and live, what the houses are
// made of. The worker has the whole ground and the history of the people (TownshipOf.h); the scene has neither, only these bytes. Both are built from the same source, so
// what is plain memory goes over as it lies.
//   const auto bytes=t.packed();      Township t; if (t.unpack(bytes, size)) ...
#include "Aloft.h"
#include "Walks.h"
#include "../planet/Delve.h"
#include "../../src/Cart.h"
#include "../../src/Dig.h"
#include "../../src/Kindred.h"
#include "../../src/Manner.h"
#include "../../src/Mat.h"
#include "../../src/Nation.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>
#include <vector>

namespace genesis::world {
namespace nation=aiverse::genesis::nation; namespace kindred=aiverse::genesis::kindred; namespace mat=aiverse::genesis::mat;

/// A pit with its heap, on the plane of the town: metres east and north. dug, set, heaped: m3 in the ground, in walls, loose on the heap; hours: of one of them for a cubic metre; crew: at work in the season.
struct Digging { int pit=-1, heap=-1; double x=0, z=0, gateX=0, gateZ=0, heapX=0, heapZ=0, floorX=0, floorZ=0; double dug=0, set=0, heaped=0, hours=0; int crew=0, node=-1; double rim=0; int spots=0; std::array<nation::Point,8> spot{}; };      // node: of the plan, at the foot of the ramp; rim: metres from the middle to where the grass is whole; spots: at the foot of the walls, straight to go to from the ramp

/// Where the town takes its soil (Diggings.h): the node at the foot of the ramp, how many go there, the pit with the metres to the grass round it, where the ramp begins, the heap, places at the wall;
/// used: the share of the soil that is good for walls and goes to the town, the rest goes to the heap.
struct Quarry { int node=-1, crew=0; double x=0, z=0, rim=0, gateX=0, gateZ=0, heapX=0, heapZ=0, heap=0, used=0; int spots=0; std::array<nation::Point,8> spot{}; };

/// The living cover of its ground (src/Mat.h, MatBed.h): what the model said of it, and where it lies, on the plane of the town. why: mat::Why; map: mat::Bed::map, empty where there is none.
struct Sod { bool any=false, lit=false; int why=0; double net=0, share=0, wet=0, quick=0, frontM=0, m2=0, years=0, half=0, deepM=0, veinM=0, reachM=0, tideM=-1e6; std::array<double,aiverse::genesis::mat::kGains> hours{}; std::array<float,3> tint{.2f,.1f,.07f}; std::vector<std::uint8_t> map; };

/// The same for a page.
inline std::string told(const Sod& s) {
    static constexpr const char* by[]{"food","drag","drink","dust","warmth","feeding","footing","sickness","shared"}; static_assert(std::size(by)==std::size_t(mat::kGains)); const auto num=[](double v) { char b[32]; std::snprintf(b,sizeof b,"%.3g",v); return std::string(b); }; const auto w=mat::kWhySaid[std::size_t(std::clamp(s.why,0,int(mat::Why::count)-1))];
    std::string o=std::string("{\"any\":")+(s.any ? "true" : "false")+",\"why\":{\"ru\":\""+w.ru+"\",\"en\":\""+w.en+"\"},\"hours\":{"; for (std::size_t i=0;i<std::size(by);++i) o+=std::string(i ? "," : "")+"\""+by[i]+"\":"+num(s.hours[i]);
    for (const auto& [n,v]:{std::pair{"net",s.net},{"share",s.share},{"wet",s.wet},{"quick",s.quick},{"frontM",s.frontM},{"m2",s.m2},{"years",s.years},{"reachM",s.reachM},{"deepM",s.deepM},{"veinM",s.veinM}}) o+=std::string(n[0]=='n' ? "}" : "")+",\""+n+"\":"+num(v); return o+"}";
}

struct Township {
    /// The pit that is worked now, for those who go there.
    Quarry pit() const { for (const auto& d:digs) if (d.crew>0 && d.node>=0 && d.spots>0) return {d.node,d.crew,d.x,d.z,d.rim,d.gateX,d.gateZ,d.heapX,d.heapZ,works[std::size_t(d.heap)].along,d.dug>0 ? d.set/d.dug : 0,d.spots,d.spot}; return {}; }
    static constexpr std::uint32_t kMark=0x4C535754u;      // "TWSK": another one with every change of what is written
    enum Who { Man, Woman, Elder, Child, Tame, kWho };
    nation::Town plan; nation::Era era=nation::Era::Rooted; nation::Ways ways; kindred::Traits folk; double year=0, dayHours=24; bool locked=false, castes=false; aiverse::genesis::Manner manner;      // castes: Man, Woman and Elder of kinds are who digs, who guards and who nurses; manner: how they behave near by, told by their body
    abode::Town homes; abode::Land land; abode::Folk build;
    std::array<int,kWho> kinds{-1,-1,-1,-1,-1}; std::array<double,kWho> speeds{1.3,1.3,1,1.2,.8}; double wings=0;      // numbers of the bodies in the bestiary of the planet, gen:PLANET:NUMBER; wings: metres a second through the air (aloft::speed), 0: they have none
    static constexpr int kWorn=1024; static constexpr double kRound=1.15;      // the map of what feet have worn: its side, and its half against the radius of the town
    std::vector<std::uint8_t> worn;                                            // Dwellers::worn(); empty: too large a town for it
    walks::Paths walks;                                                        // of those whom Dwellers.h does not tell one by one; empty where it tells all

    std::vector<std::uint8_t> packed() const { std::vector<std::uint8_t> o; Pen p{&o}; auto mark=kMark; p(mark); const_cast<Township*>(this)->each(p); return o; }
    bool unpack(const std::uint8_t* from, std::size_t size) { Pen p{nullptr,from,from+size}; std::uint32_t mark=0; p(mark); if (mark!=kMark) return false; each(p); return p.good && p.at==p.end; }

    std::vector<planet::Work> works;                                           // pits and heaps for the ground (Diggings.h); every worker carries them out
    std::vector<Digging> digs; aiverse::genesis::dig::Ways house; aiverse::genesis::cart::Cart cart;               // cart: what carries its loads (Tooling.h); house: hours a common house costs on the ground and in it
    Sod sod;
    std::vector<float> goes;                                                   // of a city whose ways are in the air: how many are under way at each hour of its day, of the thickest one; else empty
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
        void operator()(mass::Mass& m) { (*this)(m.seed); (*this)(m.cell); (*this)(m.nx); (*this)(m.ny); (*this)(m.nz); (*this)(m.x0); (*this)(m.y0); (*this)(m.z0); std::vector<std::uint32_t> q; if (out) q=m.packed(); (*this)(q); if (!out && good && !q.empty()) good=m.unpack(q); }      // without cells: away (abode::Town)
        void operator()(mass::Raised& r) { std::vector<std::uint8_t> q; if (out && !r.empty()) r.write(q); (*this)(q); std::size_t from=0; if (!out && good && !q.empty()) good=r.read(q.data(),q.size(),from); }
        void operator()(walks::Stream& s) { (*this)(s.errand); (*this)(s.next); (*this)(s.out); (*this)(s.by); }
        void operator()(abode::Fence& w) { (*this)(w.line); (*this)(w.height); (*this)(w.gates); (*this)(w.built); (*this)(w.gone); }
    };
    template<class P> void each(P& p) {
        const auto all=[&](auto&... v) { (p(v),...); };
        { auto& t=plan; all(t.id,t.body,t.dir,t.founded,t.ended,t.population,t.radius,t.material,t.capital,t.port,t.wealth,t.power,t.stock,t.needs,t.jobs,t.version,t.nodes,t.plots,t.roads,t.walls,t.districts); }
        { auto& f=folk; all(f.present,f.no,f.seed,f.gravity,f.warmC,f.heightM,f.headM,f.massKg,f.fingers,f.girth,f.limbs,f.fur,f.snout,f.dark,f.bigEyes,f.longEars,f.wideNose,f.warmBlooded,f.day,f.fire,f.settled,f.food,f.stage,f.band,f.lifeYears,f.grownYears,f.foodKgDay,f.loadKg,f.walkMps,f.coldC,f.hotC,f.awakened,f.epochs,f.hive,f.oneMother,f.senses.light,f.sensed,f.sense.see,f.sense.hear,f.sense.smell,f.sense.touch,f.sense.field,f.sense.need,f.sense.dark); }
        { auto& t=homes; all(t.id,t.up,t.radius,t.whole,t.hall,t.population,t.power,t.material,t.era,t.seed,t.version,t.since,t.plots,t.ways,t.walls,t.districts,t.masses,t.raised,t.works,t.trunks,t.hangs,t.away,t.dress); }
        all(era,ways,manner,year,dayHours,locked,land,build,kinds,speeds,wings,castes,worn,works,digs,house,cart); { auto& s=sod; all(s.any,s.lit,s.why,s.net,s.share,s.wet,s.quick,s.frontM,s.m2,s.years,s.half,s.deepM,s.veinM,s.reachM,s.tideM,s.hours,s.tint,s.map); } { auto& w=walks; all(w.nodes,w.links,w.errands,w.streams,w.loadKg,w.bodyM,w.people); } all(goes);
    }
};

} // namespace genesis::world
