#pragma once
// GENESIS, the light on a way as numbers that travel: which one so many who pass in a night are worth, from which year on. Lamps.h finds them out; the scene only needs this.
//   std::vector<std::uint8_t> o; lamps::write(lights,o);   lamps::read(lights,bytes,size,at);      // "LMP1", how many, the lights
//   if (const Light* l=lamps::on(lights,year,crowd))       // null: no light on such a way
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

namespace aiverse::genesis::lamps {
enum class Glow : std::uint8_t { None, Bowl, Wick, Living, Current };      // a fire of wood in a bowl; a wick in fat; tissue that shines by itself; a net
enum class Hold : std::uint8_t { Low, Post, Wall, Line };                  // on the ground, on a post, on an arm from the wall of a house, on a line across the way
inline constexpr int kLevels=8; inline constexpr double level(int k) { double v=3; while (k-->0) v*=3; return v; }      // 3, 9 .. 6561 who pass in a night
inline int nearest(double crowd) { return crowd<level(0)/1.7320508 ? -1 : std::clamp(int(std::lround(std::log(crowd/level(0))/1.0986123)),0,kLevels-1); }      // -1: too few for any light
/// How many pass one metre of a common way in a night, in a town of so many heads: half of its width is as far as they go. trips: ways a head goes in the dark; eachM2: land of the town to a head; ways lie sixty metres from each other.
inline double passes(double trips, double eachM2, double heads) { return trips*.5*std::sqrt(heads*eachM2/3.14159265358979)*30/eachM2; }

struct Light { float year=0, trips=1, high=0, apart=0, lumen=0, thick=.05f, kelvin=1900; std::uint8_t level=0, glow=0, hold=0, of=0; };      // metres; thick: radius of the post at the ground; kelvin: 0 for tissue; of: the stuff of what holds it, a fabric::Kind; glow 0: from then on none
static_assert(sizeof(Light)==32 && std::is_trivially_copyable_v<Light>);
inline constexpr std::uint32_t kLit=0x31504D4Cu;      // "LMP1"
inline const Light* on(const std::vector<Light>& all, double year, double crowd) { const int k=nearest(crowd); const Light* o=nullptr; if (k>=0) for (const auto& l:all) if (l.year<=year && l.level==k) o=&l; return o && o->glow ? o : nullptr; }
inline void write(const std::vector<Light>& all, std::vector<std::uint8_t>& o) { if (all.empty()) return; const std::uint32_t head[]{kLit,std::uint32_t(all.size())}; const auto put=[&](const void* v, std::size_t n) { const auto* b=static_cast<const std::uint8_t*>(v); o.insert(o.end(),b,b+n); }; put(head,sizeof head); put(all.data(),all.size()*sizeof(Light)); }
/// false: damaged. Without the mark nothing is read and nothing is wrong.
inline bool read(std::vector<Light>& all, const std::uint8_t* from, std::size_t size, std::size_t& at) {
    all.clear(); std::uint32_t head[2]{}; if (size<at || size-at<sizeof head) return true; std::memcpy(head,from+at,sizeof head); if (head[0]!=kLit) return true; if (head[1]>4000 || (size-at-sizeof head)/sizeof(Light)<head[1]) return false; at+=sizeof head; all.resize(head[1]); if (head[1]) std::memcpy(all.data(),from+at,head[1]*sizeof(Light)); at+=head[1]*sizeof(Light);
    for (const auto& l:all) if (!std::isfinite(l.year) || !(l.trips>=0 && l.trips<1000) || l.level>=kLevels || l.glow>4 || l.hold>3 || (l.glow && (!(l.high>.05f && l.high<30) || !(l.apart>1 && l.apart<500) || !(l.lumen>0 && l.lumen<1e6f) || !(l.thick>0 && l.thick<5) || !(l.kelvin>=0 && l.kelvin<20000)))) { all.clear(); return false; } return true; }
} // namespace aiverse::genesis::lamps
