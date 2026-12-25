#pragma once
// The engines a people has come to (src/Thrust.h) handed to those who build its ships: src/Shipwright.h between planets, src/Starflight.h between stars.
// Nothing is added to them here but what the ship has to know: how such an engine looks, where more of what it throws lies, whether its rays need a wall.
// An engine that another beats in everything is left out, so that the search stays short. docs/engines.md, docs/starfaring.md.
#include "Shipwright.h"
#include "Starflight.h"
#include "Thrust.h"

namespace aiverse::genesis::fit {
/// The year a people first lives away from its planet, in the calendar of its story; what it has then goes into its first ships. 1e30: never.
inline double leaves(const choice::Story& s, choice::Room where) { for (const auto& c:s.choices) if (c.what.kind==choice::Kind::Room && c.what.form==int(where) && !c.learnt) return c.year; return 1e30; }

inline std::vector<shipwright::Engine> planets(const std::vector<thrust::Engine>& all) {
    using shipwright::Drive; using E=shipwright::Engine; std::vector<E> out; for (const auto& q:all) {
        if (q.no || q.from==thrust::From::Beam || q.store==thrust::Store::Pair) continue; E e; e.id=q.id; e.own=q.from==thrust::From::Own; e.nuclear=e.own && q.store!=thrust::Store::Bond; e.exhaust=q.exhaust; e.watts=q.wattsPerKg; e.pull=q.thrustPerKg; e.eff=q.efficiency; e.tank=q.tank; e.work=q.fuelWork; e.sheet=q.sheetKgM2+.0015;
        const int thrown=q.id/10%10; e.from=thrown<2 ? E::Ice : E::Brought;      // water and hydrogen; Thrown of Thrust.h
        switch (q.push) {
            case thrust::Push::Nozzle: if (q.store==thrust::Store::Bond) { e.drive=Drive::Fire; e.from=thrown==4 ? E::Ice : E::Brought; } else e.drive=thrown==1 ? Drive::Hydrogen : Drive::Steam; break;
            case thrust::Push::Field: case thrust::Push::Cross: e.drive=Drive::Ions; break;
            case thrust::Push::Coil: e.drive=Drive::Grains; e.from=E::Rock; break;
            case thrust::Push::Bounce: e.drive=Drive::Sail; break;
            case thrust::Push::Wind: e.drive=Drive::Wind; break;
            case thrust::Push::Flash: case thrust::Push::Shards: e.drive=Drive::Flash; if (q.push==thrust::Push::Shards) e.from=E::Brought; break;
            default: continue; }      // the glow is too weak between planets, a wire and a scoop need a planet
        const auto beats=[](const E& a, const E& b) { return a.drive==b.drive && a.own==b.own && a.from==b.from && std::fabs(a.exhaust/std::max(b.exhaust,1.)-1)<.2 && a.watts>=b.watts*.98 && a.pull>=b.pull*.98 && a.eff>=b.eff*.98 && a.tank<=b.tank+.01 && a.work<=b.work*1.02+1e-6 && a.sheet<=b.sheet; };
        bool worse=false; for (const auto& o:out) worse=worse || beats(o,e); if (!worse) { std::erase_if(out,[&](const E& o) { return beats(e,o); }); out.push_back(e); } }
    return out;
}
/// Between stars: only what throws faster than a hundred kilometres a second. The work of a year is paid with the joules one of them spends in it (joulesYear).
inline void stars(starflight::Might& m, const std::vector<thrust::Engine>& all, double joulesYear) {
    using E=starflight::Engine; m.engines.clear(); m.sheets=false; for (const auto& q:all) { if (q.no) continue;
        if (q.push==thrust::Push::Bounce) { m.sheets=true; m.film=q.sheetKgM2; m.hotK=q.hotK; continue; } if (q.from!=thrust::From::Own || q.exhaust<1e5) continue;
        const E e{q.id,q.exhaust,q.wattsPerKg,q.thrustPerKg,q.fuelWork*joulesYear,q.tank,q.store==thrust::Store::Pair}; const auto beats=[](const E& a, const E& b) { return a.exhaust>=b.exhaust && a.watts>=b.watts && a.pull>=b.pull && a.joules<=b.joules && a.tank<=b.tank && a.deadly<=b.deadly; };
        bool worse=false; for (const auto& o:m.engines) worse=worse || beats(o,e); if (!worse) { std::erase_if(m.engines,[&](const E& o) { return beats(e,o); }); m.engines.push_back(e); } }
}
} // namespace aiverse::genesis::fit
