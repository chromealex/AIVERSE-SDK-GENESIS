#pragma once
// GENESIS, the ways between houses that hang in trees, as numbers that travel: of how many ropes, how thick, how deep they sag, for gaps of so many metres, from which year on. Hangway.h finds them out; the scene only needs this.
//   std::vector<std::uint8_t> o; hangway::write(all,o);   hangway::read(all,bytes,size,at);      // "HNG1", how many, the ways
//   if (const Hang* w=hangway::on(all,year,gap))            // null: they climb down and up again
#include <cmath>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

namespace aiverse::genesis::hangway {
enum class How : std::uint8_t { None, One, Two, Deck };      // a rope to go along by hands and feet; one for the feet and one for the hands; planks on two ropes between two more
inline constexpr int kGaps=6; inline constexpr float kGap[kGaps]{4,7,11,17,27,42};      // metres from house to house
inline int nearest(double gap) { int k=-1; for (int i=0;i<kGaps;++i) if (gap<=kGap[i]*1.27) { k=i; break; } return gap<1 ? -1 : k; }
struct Hang { float year=0, sag=0, rope=0, hand=0, wide=0, rail=0, plank=0; std::uint8_t gap=0, how=0, of=0, deck=0; };      // sag: against its length; rope, hand: radius of what bears and of what is held; wide: between the two; rail: how high what is held hangs over it; plank: thickness; of, deck: a fabric::Kind
static_assert(sizeof(Hang)==32 && std::is_trivially_copyable_v<Hang>);
inline constexpr std::uint32_t kHang=0x31474E48u;      // "HNG1"
inline const Hang* on(const std::vector<Hang>& all, double year, double gap) { const int k=nearest(gap); const Hang* o=nullptr; if (k>=0) for (const auto& w:all) if (w.year<=year && w.gap==k) o=&w; return o && o->how ? o : nullptr; }
inline void write(const std::vector<Hang>& all, std::vector<std::uint8_t>& o) { if (all.empty()) return; const std::uint32_t head[]{kHang,std::uint32_t(all.size())}; const auto put=[&](const void* v, std::size_t n) { const auto* b=static_cast<const std::uint8_t*>(v); o.insert(o.end(),b,b+n); }; put(head,sizeof head); put(all.data(),all.size()*sizeof(Hang)); }
/// false: damaged. Without the mark nothing is read and nothing is wrong.
inline bool read(std::vector<Hang>& all, const std::uint8_t* from, std::size_t size, std::size_t& at) {
    all.clear(); std::uint32_t head[2]{}; if (size<at || size-at<sizeof head) return true; std::memcpy(head,from+at,sizeof head); if (head[0]!=kHang) return true; if (head[1]>4000 || (size-at-sizeof head)/sizeof(Hang)<head[1]) return false; at+=sizeof head; all.resize(head[1]); if (head[1]) std::memcpy(all.data(),from+at,head[1]*sizeof(Hang)); at+=head[1]*sizeof(Hang);
    const auto in=[](float v, float least, float most) { return v>=least && v<=most; }; for (const auto& w:all) if (!std::isfinite(w.year) || w.how>3 || w.gap>=kGaps || w.of>=64 || w.deck>=64 || (w.how && (!in(w.sag,.001f,.5f) || !in(w.rope,.0005f,.5f) || !in(w.hand,0,.5f) || !in(w.wide,0,10) || !in(w.rail,0,10) || !in(w.plank,0,.5f)))) { all.clear(); return false; } return true; }
} // namespace aiverse::genesis::hangway
