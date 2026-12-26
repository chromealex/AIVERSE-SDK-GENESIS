#pragma once
// The square of ground a village is reckoned on (src/Dwell.h) as bytes: the worker that has the maps of the planet reads it off once, another one reckons on it (Village.h).
#include "DwellSite.h"
#include <cstring>
#include <type_traits>

namespace genesis::world::village {
inline constexpr int kCells=140; inline constexpr double kCell=5;      // as dwell_told
inline constexpr int kMost=1500;      // people that are told house by house (dwell::People::most); a larger town is no village
/// people: how many the history of the planet has in that town in that year, of them lived there a hundred years before.
/// lat, lon: the middle of the square, degrees.
struct Place { aiverse::genesis::dwell::Land land; double people=0, before=0, lat=0, lon=0; };
namespace detail {
template<class F> void each(Place& p, F&& f) { f(p.people); f(p.before); f(p.lat); f(p.lon); f(p.land.n); f(p.land.c); f(p.land.table); f(p.land.far); f(p.land.high); f(p.land.wet); f(p.land.east); f(p.land.north); f(p.land.stands); f(p.land.wood); }
template<class T> inline constexpr bool list=false; template<class T> inline constexpr bool list<std::vector<T>> =true;
}
inline std::vector<std::uint8_t> pack(Place p) {
    std::vector<std::uint8_t> o; const auto put=[&](const void* from, std::size_t n) { const auto* b=static_cast<const std::uint8_t*>(from); o.insert(o.end(),b,b+n); };
    detail::each(p,[&](auto& v) { using T=std::remove_cvref_t<decltype(v)>; if constexpr (detail::list<T>) { const auto n=std::uint32_t(v.size()); put(&n,4); put(v.data(),v.size()*sizeof v[0]); } else put(&v,sizeof v); }); return o;
}
/// False: damaged.
inline bool unpack(const std::uint8_t* from, std::size_t size, Place& p) {
    std::size_t at=0; bool good=true; const auto get=[&](void* to, std::size_t n) { if (!good || size-at<n) { good=false; return; } if (n) std::memcpy(to,from+at,n); at+=n; };
    detail::each(p,[&](auto& v) { using T=std::remove_cvref_t<decltype(v)>; if constexpr (detail::list<T>) { std::uint32_t n=0; get(&n,4); if (!good || (size-at)/sizeof v[0]<n) { good=false; return; } v.resize(n); get(v.data(),n*sizeof v[0]); } else get(&v,sizeof v); });
    const auto& l=p.land; if (!good || at!=size || l.n<8 || l.n>1024 || !(l.c>0)) return false; const auto N=std::size_t(l.n)*std::size_t(l.n); return l.high.size()==N && l.wet.size()==N && l.east.size()==N && l.north.size()==N && l.stands.size()==N && (l.wood.empty() || l.wood.size()==N);
}
} // namespace genesis::world::village
