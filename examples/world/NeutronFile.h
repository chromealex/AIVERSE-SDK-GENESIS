#pragma once
// A star of neutrons.json (tools/world/neutrons.py) as the layer takes it. The page hands the same fields to the module.
#include "Neutrons.h"
#include "engine/data/Json.h"

namespace genesis::world {
inline NeutronSpec neutronOf(const aiverse::Json& q) {
    NeutronSpec s; const double rad=kPi/180; s.radius=q["radiusKm"].toDouble(12)*1e3; s.metre=1476.625*q["massSun"].toDouble(1.4); s.turn=q["ms"].toDouble(0)/1e3; s.lean=q["lean"].toDouble(40)*rad; s.kelvin=q["kelvin"].toDouble(1e6);
    s.magnetar=q["gauss"].toDouble(0)>=1e14; s.field=s.turn>0 || q["gauss"].toDouble(0)>0; s.dim=q["dim"].boolean() ? .25 : 1; for (char c:q["id"].str()) s.seed=s.seed*131+std::uint8_t(c);
    for (const auto& p:q["spots"].items()) { if (s.count==4) break; const auto at=[&](std::size_t i) { return p[i].toDouble(); }; s.spots[std::size_t(s.count++)]={at(0)*rad,at(1)*rad,at(2)*rad,at(3),at(4)*rad}; }
    if (q.has("nebula")) { const auto& n=q["nebula"]; const auto kind=n["kind"].str(); s.nebula.kind=kind=="crab" ? NebulaSpec::Threads : kind=="shell" ? NebulaSpec::Shell : NebulaSpec::Rings;
        s.nebula.along=n["pc"][std::size_t(0)].toDouble(1); s.nebula.across=n["pc"][std::size_t(1)].toDouble(1); s.nebula.ring=n["ring"].toDouble(); s.nebula.torus=n["torus"].toDouble(); }
    return s;
}
} // namespace genesis::world
