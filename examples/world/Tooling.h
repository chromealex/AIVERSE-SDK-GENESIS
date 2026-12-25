#pragma once
// By what means a people digs, carries and lifts water in a year (docs/digging.md): what it has found by itself (src/Devise.h, src/Goods.h, src/Carriage.h), put into the
// numbers the ground asks for (src/Dig.h). No list of tools stands here and no name of one: only an edge, a force, a load and a pull. For the worker. No renderer.
//   const dig::Means m=meansOf(history, year, dig::Kind::Loam, {1,8,0});      the best of what they have for that ground and that job
#include "../../src/Carriage.h"
#include "../../src/Devise.h"
#include "../../src/Dig.h"
#include "../../src/Nation.h"
#include <memory>
#include <mutex>
#include <vector>

namespace genesis::world {
namespace dig=aiverse::genesis::dig; namespace nation=aiverse::genesis::nation; namespace devise=aiverse::genesis::devise; namespace goods=aiverse::genesis::goods; namespace choice=aiverse::genesis::choice;

/// What one people came to, year by year, on its own ground with its own hands.
struct Tooling {
    choice::Home home; choice::Story story; std::unique_ptr<goods::Years> years; goods::Frame frame; devise::Life life;
    explicit Tooling(const nation::History& h) {
        const auto& g=h.work.ground; home.ground=g; home.folk=choice::folkOf(h.folk,g.rainMm); home.land=std::clamp(h.landShare,.02,1.); home.sun.watts=std::max(g.flux,.01)*home.sun.watts; choice::ores(home,h.seed);      // the light is told; how far and how large the star is matters only to those who leave
        home=aiverse::genesis::phenomena::with(home,h.seed); story=choice::live(home,-10000,3000); years=std::make_unique<goods::Years>(home,story,h.seed); frame=goods::frameOf(h.folk); life=devise::unfold(*years,frame);
    }
    Tooling(const Tooling&)=delete; Tooling& operator=(const Tooling&)=delete;
};
/// The same history asks for it by many years, and it takes a second: the last one is kept. It follows from the history alone.
inline std::shared_ptr<const Tooling> toolingOf(const nation::History& h) {
    static std::mutex door; static std::shared_ptr<const Tooling> kept; static std::array<double,5> of{}; static std::uint64_t seed=0; const auto& g=h.work.ground; const std::array<double,5> now{h.folk.massKg,h.gravityG,g.rainMm,g.warmC,h.landShare};
    const std::lock_guard lock(door); if (!kept || seed!=h.seed || of!=now) { kept=std::make_shared<const Tooling>(h); seed=h.seed; of=now; } return kept;
}

/// Everything they may go to the ground with in that year: their hands with the best edge there is, and whatever else can push, each with every way of theirs to carry.
inline std::vector<dig::Means> kitOf(const nation::History& h, double year) {
    using devise::Need; using goods::Make; const auto all=toolingOf(h); const auto can=all->life.at(year); const auto then=all->years->at(year); const double G=std::max(h.gravityG,.05), body=dig::power({h.folk.massKg});
    // GIVEN(brittle): an edge that chips has to be as thick as one of bone, so it bites no better.
    const auto bites=[](Make m, double pa) { return m==Make::Flint || m==Make::Glass || m==Make::Earth || m==Make::Crystal ? std::min(pa,5e8) : pa; };
    double edge=3e7; for (int i=0;i<goods::kMakes;++i) if (const auto& m=then.stuff[std::size_t(i)];m.price>0 && m.pa>=2e7) edge=std::max(edge,bites(Make(i),m.hard));
    // Devise tells hours of theirs for a cubic metre, with the making, the mending and the fodder in them. The same hours as watts of a body at a spade: .36 of those reach the edge there.
    std::vector<dig::Means> dig{{edge}}; for (const auto& d:can.each[std::size_t(Need::Ground)]) if (d.row[0]>=0 && d.hours>0) { dig::Means m; m.edgePa=std::max(edge,bites(d.edge,d.edgePa)); m.watts=2.8e5*std::sqrt(G)/(d.hours*3600*.36); if (m.watts>body) dig.push_back(m); }
    // The way to the heap is the way home from the field: no road is laid for it, let alone rails.
    std::vector<dig::Means> carry{{}}; { int kinds=0; for (const auto& c:aiverse::genesis::carriage::ways(then,all->frame,aiverse::genesis::carriage::routes(then)[0])) { if (c.no!=aiverse::genesis::carriage::No::None || kinds>=3) break; if (c.bear==aiverse::genesis::carriage::Bear::Back || (c.way!=aiverse::genesis::carriage::Way::Open && c.way!=aiverse::genesis::carriage::Way::Road)) continue;
        const double crew=std::max(c.crew,.25); dig::Means m; m.loadKg=c.loadKg/crew; m.mps=c.mps; m.haulW=c.watts/crew; m.drag=c.drag; const double plain=2000/std::max(c.mps,.05)/3600*1000/std::max(m.loadKg,1.); m.haulMore=std::clamp(c.tonKm*devise::detail::kHours/plain-1,0.,4.); carry.push_back(m); ++kinds; } }
    double lift=can.bare[std::size_t(Need::Water)]; for (const auto& d:can.each[std::size_t(Need::Water)]) if (d.row[0]>=0 && d.hours>0 && d.hours<lift) lift=d.hours; const double bail=lift>0 ? 2.94e4*G/(lift*3600*.5) : 0;
    std::vector<dig::Means> o; for (const auto& a:dig) for (const auto& b:carry) { auto m=b; m.edgePa=a.edgePa; m.watts=a.watts; m.bailW=bail; o.push_back(m); } return o;
}
/// What of it a job asks for: the one with which it takes the fewest hours.
inline dig::Means meansOf(const nation::History& h, double year, dig::Kind ground, const dig::Job& job) {
    const auto all=kitOf(h,year); const dig::Folk f{h.folk.massKg,h.folk.heightM,h.folk.loadKg,h.folk.walkMps}; const auto s=dig::soil(ground); dig::Means best=all.front(); double least=1e300; for (const auto& m:all) if (const double t=dig::hours(s,f,m,job,h.gravityG).all();t<least) { least=t; best=m; } return best;
}
} // namespace genesis::world
