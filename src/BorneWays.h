#pragma once
// GENESIS, what somebody carries by hand, as numbers that travel: how much of what, in what and how it is held, from which year on. Borne.h finds them out; the scene only needs this.
//   std::vector<std::uint8_t> o; borne::write(all,o);   borne::read(all,bytes,size,at);      // "BRN1", how many, the burdens
//   if (const Burden* b=borne::on(all,year,Load::Water))      // null: nobody carries that by hand in this year
#include <cmath>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

namespace aiverse::genesis::borne {
enum class Load : std::uint8_t { Water, Food, Fuel, Earth, Build, count }; inline constexpr int kLoads=int(Load::count);      // Build: what the next house is made of
enum class By : std::uint8_t { Hands, Back, Head, Shoulder, Yoke, Under, Tow, Top, count };               // before the body; on the back by a strap; on the head; lying over a shoulder; two on a pole; hung below one who flies; drawn along by one who swims; lying on the back of who goes on many legs
enum class In : std::uint8_t { Bare, Tied, Pot, Bag, Weave, count };                                      // as it is; bound with a cord; stiff walls; soft walls; walls with gaps
struct Burden { float year=0, kg=0, radius=0, high=0, wall=0, pole=0; std::uint8_t load=0, by=0, in=0, of=0; std::uint8_t any=0, neck=100, many=1, holds=0; };      // metres; kg: of what is brought; radius, high: of one vessel, or of a bundle and how long it is; pole: how long the pole over the shoulders is; of: a goods::Make, of the vessel or the cord; neck: its mouth in hundredths of its width; many: pieces in a bundle; holds: the goods::Make of what is in it
static_assert(sizeof(Burden)==32 && std::is_trivially_copyable_v<Burden>);
inline constexpr std::uint32_t kBorne=0x314E5242u;      // "BRN1"
inline const Burden* on(const std::vector<Burden>& all, double year, Load load) { const Burden* o=nullptr; for (const auto& b:all) if (b.load==std::uint8_t(load) && b.year<=year) o=&b; return o && o->any ? o : nullptr; }
inline void write(const std::vector<Burden>& all, std::vector<std::uint8_t>& o) { if (all.empty()) return; const std::uint32_t head[]{kBorne,std::uint32_t(all.size())}; const auto put=[&](const void* v, std::size_t n) { const auto* b=static_cast<const std::uint8_t*>(v); o.insert(o.end(),b,b+n); }; put(head,sizeof head); put(all.data(),all.size()*sizeof(Burden)); }
/// false: damaged. Without the mark nothing is read and nothing is wrong.
inline bool read(std::vector<Burden>& all, const std::uint8_t* from, std::size_t size, std::size_t& at) {
    all.clear(); std::uint32_t head[2]{}; if (size<at || size-at<sizeof head) return true; std::memcpy(head,from+at,sizeof head); if (head[0]!=kBorne) return true; if (head[1]>4000 || (size-at-sizeof head)/sizeof(Burden)<head[1]) return false; at+=sizeof head; all.resize(head[1]); if (head[1]) std::memcpy(all.data(),from+at,head[1]*sizeof(Burden)); at+=head[1]*sizeof(Burden);
    for (const auto& b:all) if (!std::isfinite(b.year) || b.load>=kLoads || b.any>1 || (b.any && (!(b.kg>0 && b.kg<5000) || !(b.radius>.001f && b.radius<5) || !(b.high>.001f && b.high<12) || !(b.wall>=0 && b.wall<1) || !(b.pole>=0 && b.pole<12) || b.by>=int(By::count) || b.in>=int(In::count) || b.of>=15 || b.holds>=15 || !b.neck || b.neck>100 || !b.many))) { all.clear(); return false; } return true; }
} // namespace aiverse::genesis::borne
