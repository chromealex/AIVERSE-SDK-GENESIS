#pragma once
// GENESIS, how a field is laid out, as numbers that travel: how far plant stands from plant and row from row, beds and the paths between them, how high the earth is heaped or how deep it is dug, from which year on. Tillage.h finds them out; the scene only needs this.
//   std::vector<std::uint8_t> o; tillage::write(all,o);   tillage::read(all,bytes,size,at);      // "TIL1", how many, the ways
//   if (const Till* w=tillage::on(all,year))              // null: nobody sows
#include <cmath>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

namespace aiverse::genesis::tillage {
enum class How : std::uint8_t { None, Scatter, Rows, Beds };      // strewn; in rows, between which somebody or something goes; in beds one reaches into from a path
struct Till { float year=0, high=0, apart=0, row=0, bed=0, path=0, ridge=0, cover=0; std::uint8_t how=0, spare[3]{}; };      // metres; high: of a grown plant; apart: from one to the next in its row; bed: across, path: beside it; ridge: heaped over the path, below 0 dug out under it; cover: of the ground under leaves when they are grown
static_assert(sizeof(Till)==36 && std::is_trivially_copyable_v<Till>);
inline constexpr std::uint32_t kTill=0x314C4954u;      // "TIL1"
inline const Till* on(const std::vector<Till>& all, double year) { const Till* o=nullptr; for (const auto& w:all) if (w.year<=year) o=&w; return o && o->how ? o : nullptr; }
inline void write(const std::vector<Till>& all, std::vector<std::uint8_t>& o) { if (all.empty()) return; const std::uint32_t head[]{kTill,std::uint32_t(all.size())}; const auto put=[&](const void* v, std::size_t n) { const auto* b=static_cast<const std::uint8_t*>(v); o.insert(o.end(),b,b+n); }; put(head,sizeof head); put(all.data(),all.size()*sizeof(Till)); }
/// false: damaged. Without the mark nothing is read and nothing is wrong.
inline bool read(std::vector<Till>& all, const std::uint8_t* from, std::size_t size, std::size_t& at) {
    all.clear(); std::uint32_t head[2]{}; if (size<at || size-at<sizeof head) return true; std::memcpy(head,from+at,sizeof head); if (head[0]!=kTill) return true; if (head[1]>4000 || (size-at-sizeof head)/sizeof(Till)<head[1]) return false; at+=sizeof head; all.resize(head[1]); if (head[1]) std::memcpy(all.data(),from+at,head[1]*sizeof(Till)); at+=head[1]*sizeof(Till);
    const auto in=[](float v, float least, float most) { return v>=least && v<=most; }; for (const auto& w:all) if (!std::isfinite(w.year) || w.how>3 || (w.how && (!in(w.high,.01f,20) || !in(w.apart,.005f,20) || !in(w.row,.005f,20) || !in(w.bed,0,40) || !in(w.path,0,10) || !in(w.ridge,-2,2) || !in(w.cover,0,1)))) { all.clear(); return false; } return true; }
} // namespace aiverse::genesis::tillage
