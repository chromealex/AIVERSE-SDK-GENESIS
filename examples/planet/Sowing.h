#pragma once
// The plants of a planet chosen a stretch at a time (src/Verdure.h), for whoever has other things to do meanwhile: the page (examples/world/Sowing.cpp) and the tool that does it beforehand (tools/verdure/sow.cpp).
#include "Herbs.h"
#include <cstdint>
#include <memory>

namespace genesis::planet {
struct Sowing {
    /// So many children try to live; fewer than half a million, and few woods have closed (docs/verdure.md).
    static constexpr long kTries=600000;
    green::Verdure life; long most; std::size_t rested=0;
    Sowing(const Json& j, long tries) : life(green::world(planetOf(j)),seedOf(j)), most(tries>0 ? tries : kTries) {}
    /// What the planet's numbers give, and the same for everybody who comes: whose planet it is does not matter here (docs/own.md).
    static std::uint64_t seedOf(const Json& j) { return std::strtoull(j.word("seed").c_str(),nullptr,10)*0x9e3779b97f4a7c15ull^0x5eed; }
    /// So many children more; true at the end.
    bool step(int n) { if (life.living.empty() || rested>=life.stands.size()) return true; if (life.tries<most) { life.go(std::min<long>(n,most-life.tries)); return false; } life.rest(rested++,60); return rested>=life.stands.size(); }
    /// Under what name the outcome is kept: the numbers it comes from, and the rules. A change of either makes it another planet.
    static constexpr int kRules=1;
    static std::string name(const Json& j) {
        if (!flourishes(j) || beneath(j)) return {}; std::uint64_t h=1469598103934665603ull; const auto add=[&](std::uint64_t v) { for (int i=0;i<8;++i) { h^=v>>(8*i)&255; h*=1099511628211ull; } }; const auto P=planetOf(j); const auto& e=P.env;
        add(kRules); add(seedOf(j)); for (const auto v:{e.gravity_mg,e.pressure_Pa,e.oxygen_permille,e.temperature_C,e.light_permille,e.red_permille,e.ocean_permille,e.rain_mm,e.carbon_ppm,e.locked,P.tiltTenths,P.dayHours,P.orbitMilliAU,P.eccentricityPermille}) add(std::uint64_t(std::int64_t(v)));
        char s[24]; std::snprintf(s,sizeof s,"%016llx",static_cast<unsigned long long>(h)); return s; }
};
} // namespace genesis::planet
