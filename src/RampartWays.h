#pragma once
// GENESIS, the wall round a town as numbers that travel: how high, how thick and of what it is, from which year on. Rampart.h finds them out; the scene only needs this.
//   std::vector<std::uint8_t> o; rampart::write(all,o);   rampart::read(all,bytes,size,at);      // "WAL1", how many, the walls
//   if (const Rampart* w=rampart::on(all,year))            // null: no wall pays in that year
#include <cmath>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

namespace aiverse::genesis::rampart {
enum class How : std::uint8_t { None, Posts, Heap };      // trunks side by side in the ground; stone or earth laid up, thinner towards the top
struct Rampart { float year=0, high=0, base=0, top=0, buried=0, walk=0, walkWide=0, tooth=0, gap=0, gate=0, gateHigh=0, leaf=0; std::uint8_t how=0, of=0, leafOf=0, spare=0; };      // metres; base, top: how thick (trunks: base is one of them); walk: how high those stand who hold it, 0: nobody stands up there; tooth: how high what covers them rises over the edge, as broad as gap leaves between two; gate: its breadth; leaf: how thick what shuts it is; of, leafOf: a fabric::Kind
static_assert(sizeof(Rampart)==52 && std::is_trivially_copyable_v<Rampart>);
inline constexpr std::uint32_t kWall=0x314C4157u;      // "WAL1"
inline const Rampart* on(const std::vector<Rampart>& all, double year) { const Rampart* o=nullptr; for (const auto& w:all) if (w.year<=year) o=&w; return o && o->how ? o : nullptr; }
inline void write(const std::vector<Rampart>& all, std::vector<std::uint8_t>& o) { if (all.empty()) return; const std::uint32_t head[]{kWall,std::uint32_t(all.size())}; const auto put=[&](const void* v, std::size_t n) { const auto* b=static_cast<const std::uint8_t*>(v); o.insert(o.end(),b,b+n); }; put(head,sizeof head); put(all.data(),all.size()*sizeof(Rampart)); }
/// false: damaged. Without the mark nothing is read and nothing is wrong.
inline bool read(std::vector<Rampart>& all, const std::uint8_t* from, std::size_t size, std::size_t& at) {
    all.clear(); std::uint32_t head[2]{}; if (size<at || size-at<sizeof head) return true; std::memcpy(head,from+at,sizeof head); if (head[0]!=kWall) return true; if (head[1]>4000 || (size-at-sizeof head)/sizeof(Rampart)<head[1]) return false; at+=sizeof head; all.resize(head[1]); if (head[1]) std::memcpy(all.data(),from+at,head[1]*sizeof(Rampart)); at+=head[1]*sizeof(Rampart);
    const auto in=[](float v, float least, float most) { return v>=least && v<=most; }; for (const auto& w:all) if (!std::isfinite(w.year) || w.how>2 || w.of>=64 || w.leafOf>=64 || (w.how && (!in(w.high,.05f,60) || !in(w.base,.005f,20) || !in(w.top,.005f,w.base) || !in(w.buried,0,30) || !in(w.walk,0,w.high) || !in(w.walkWide,0,20) || !in(w.tooth,0,20) || !in(w.gap,0,20) || !in(w.gate,.02f,40) || !in(w.gateHigh,.02f,40) || !in(w.leaf,0,2)))) { all.clear(); return false; } return true; }
} // namespace aiverse::genesis::rampart
