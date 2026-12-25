#pragma once
// The houses a people came to by itself, for the scene: matter without parts (src/Mass.h), where each stands and in which years. One file for a people.
//   std::vector<std::uint8_t> o; found.write(o);        world_found writes such a file out of masses and a list of places
//   Found f; if (f.read(bytes, size) && f.at(year)) f.into(town);        then these stand instead of all that is planned on the plots
#include "AbodePlan.h"
#include <cstring>

namespace genesis::world::abode {

struct Found {
    std::vector<mass::Mass> masses; std::vector<Work> works;
    /// Something of it stands in that year.
    bool at(double year) const { for (const auto& w:works) if (year>=w.from && year<w.to) return true; return false; }
    void into(Town& t) const { t.masses=masses; t.works=works; }
    void write(std::vector<std::uint8_t>& o) const { const auto put=[&](const auto& v) { const auto* b=reinterpret_cast<const std::uint8_t*>(&v); o.insert(o.end(),b,b+sizeof v); }; put(kMark); put(std::uint32_t(works.size())); put(std::uint32_t(masses.size())); for (const auto& w:works) { put(w.x); put(w.y); put(w.turn); put(w.from); put(w.to); put(std::int32_t(w.mass)); } for (const auto& m:masses) m.write(o); }
    /// Back: false if it is damaged, and nothing is kept of it.
    bool read(const std::uint8_t* from, std::size_t size) {
        std::size_t at=0; const auto get=[&](auto& v) { if (size-at<sizeof v) return false; std::memcpy(&v,from+at,sizeof v); at+=sizeof v; return true; }; masses.clear(); works.clear(); std::uint32_t mark=0, n=0, k=0; if (!get(mark) || mark!=kMark || !get(n) || !get(k) || n>kMost || k>kMost) return false;
        for (std::uint32_t i=0;i<n;++i) { Work w; std::int32_t m=0; if (!get(w.x) || !get(w.y) || !get(w.turn) || !get(w.from) || !get(w.to) || !get(m) || m<0 || std::uint32_t(m)>=k || !std::isfinite(w.x+w.y+w.turn)) { works.clear(); return false; } w.mass=m; works.push_back(w); }
        for (std::uint32_t i=0;i<k;++i) { mass::Mass m; if (!m.read(from,size,at)) { works.clear(); masses.clear(); return false; } masses.push_back(std::move(m)); } return true;
    }
    static constexpr std::uint32_t kMark=0x31444E46u, kMost=20000;      // "FND1"
};
} // namespace genesis::world::abode
