// What the people of a visitor builds once it has kilns and engines, reckoned on the computer of whoever flies there (LaterYard.h), in the module of the search for houses (Homes.cpp, homes-worker.js).
//   later_open(numbers,who,moons) -> 1 if towns of theirs are in the scene; later_step() until 1; later_ages() -> how many; later_age(i) -> bytes of that town, as many as later_size(): they say all that a building asks for.
//   later_seek(town, number, trials): 0-3 a house, 4 the hall, 5 the vats, 6 the water (LaterWorks.h); later_try(turns) until 1, later_take() -> bytes at later_bytes(), 0: nothing that stands; later_told(k): 0 since what year, 1 with engines, 2 hours it gives a year for a m2 of land, 3 heads, 4 metres high, 5 wide, 6 m2 of land, 7 what it is: 0 a house, 1 the hall, 2 the vats, 3 the water, 8 how many of it a quarter has, 9 heads of that quarter, 10 years till it is grown and of use, 11 whether walls are planted since that year, 12 what who lives there has against the mean, 13 since when it can stand, 14 how much of the sky its neighbours leave it.
#include "LaterYard.h"
#include <cstring>
#include <emscripten.h>

using namespace genesis::world; namespace lamps=aiverse::genesis::lamps; namespace borne=aiverse::genesis::borne;
namespace { std::unique_ptr<later_yard::Yard> yard; std::unique_ptr<later_yard::Rise> rise; std::unique_ptr<later_yard::Works> works; std::unique_ptr<later_yard::Kin> kin; later_yard::Root root; constexpr int kHouses=4; later_yard::Age age; std::vector<std::uint8_t> lit; std::array<double,4> kit_{}; }
extern "C" {
EMSCRIPTEN_KEEPALIVE int later_open(const char* numbers, const char* who, int moons) { rise.reset(); works.reset(); kin.reset(); yard=std::make_unique<later_yard::Yard>(numbers,who,moons); return yard->may(); }
EMSCRIPTEN_KEEPALIVE int later_step() { return !yard || yard->step(); }
EMSCRIPTEN_KEEPALIVE int later_ages() { return yard ? int(yard->ages.size()) : 0; }
/// The lights on their ways and what they carry by hand, a head for a file of Found.h; what it returns lies at later_lit().
EMSCRIPTEN_KEEPALIVE int later_lights() { lit.clear(); if (yard) { lamps::write(yard->lights,lit); borne::write(yard->burdens,lit); aiverse::genesis::rampart::write(yard->ramparts,lit); } return int(lit.size()); }
EMSCRIPTEN_KEEPALIVE const std::uint8_t* later_lit() { return lit.data(); }
EMSCRIPTEN_KEEPALIVE int later_size() { return int(sizeof(later_yard::Age)); }
EMSCRIPTEN_KEEPALIVE int later_folk() { return int(offsetof(later_yard::Age,folk)); }      // where in an age it is told who they are, and in how many bytes
EMSCRIPTEN_KEEPALIVE int later_folk_size() { return int(sizeof(later_yard::Age::folk)); }
EMSCRIPTEN_KEEPALIVE const std::uint8_t* later_age(int i) { return reinterpret_cast<const std::uint8_t*>(&yard->ages[std::size_t(i)]); }
/// What stands under the sky beside the houses of an age, as later_kits() kinds: bytes at later_lit(), 0: nothing pays; then later_kit_told(k): 0 its use as Found.h counts them, 1 metres wide, 2 high, 3 how many for each head.
EMSCRIPTEN_KEEPALIVE int later_kits() { return later_yard::Yard::kKits; }
EMSCRIPTEN_KEEPALIVE int later_kit(int i, int number) { auto k=yard->kit(yard->ages[std::size_t(i)],number); lit=std::move(k.file); kit_={double(k.use),k.wideM,k.highM,k.share}; return int(lit.size()); }
EMSCRIPTEN_KEEPALIVE double later_kit_told(int k) { return kit_[std::size_t(k)]; }
/// The years of a people take some 40 MB: whoever goes on to a building needs them no more.
EMSCRIPTEN_KEEPALIVE void later_seek(const std::uint8_t* town, int number, int trials) { yard.reset(); std::memcpy(&age,town,sizeof age); rise.reset(); works.reset(); kin.reset(); if (number<kHouses) rise=std::make_unique<later_yard::Rise>(age,number,trials); else works=std::make_unique<later_yard::Works>(age,late::Use(number-kHouses+1)); }
/// The same way to build for others: root: what later_root() gave of the house that was found, number: for whom (later::need).
EMSCRIPTEN_KEEPALIVE void later_kin(const std::uint8_t* town, const std::uint8_t* from, int number) { yard.reset(); rise.reset(); works.reset(); std::memcpy(&age,town,sizeof age); std::memcpy(&root,from,sizeof root); kin=std::make_unique<later_yard::Kin>(age,root,number); }
EMSCRIPTEN_KEEPALIVE const std::uint8_t* later_root() { if (!rise || !rise->stands()) return nullptr; root=rise->root(); return reinterpret_cast<const std::uint8_t*>(&root); }
EMSCRIPTEN_KEEPALIVE int later_root_size() { return int(sizeof root); }
EMSCRIPTEN_KEEPALIVE int later_try(int turns) { return kin ? kin->step(turns) : works ? works->step(turns) : !rise || rise->step(turns); }
EMSCRIPTEN_KEEPALIVE int later_take() { return kin ? kin->stands() ? int(kin->file().size()) : 0 : works ? int(works->file().size()) : rise && rise->stands() ? int(rise->file().size()) : 0; }
EMSCRIPTEN_KEEPALIVE const std::uint8_t* later_bytes() { return kin ? kin->file().data() : works ? works->file().data() : rise->file().data(); }
EMSCRIPTEN_KEEPALIVE double later_told(int k) { if (k<0 || k>14) return 0; if (k>11) return kin ? k==12 ? kin->need().means : k==13 ? kin->built() : kin->need().sky : k==13 ? age.from : 1;
    if (kin) { const auto& s=kin->kept().sum; const double o[]{age.from,age.engines,s.net,s.heads,s.high,kin->wide(),s.landM2,0,1,kin->site().unitHeads,s.growsY,age.grown}; return o[k]; } if (works) { const auto& w=works->told(); const double o[]{age.from,age.engines,w.net,w.heads,w.highM,w.wideM,w.wideM*w.wideM,double(int(w.use)),double(w.count),works->heads(),w.growsY,age.grown}; return o[k]; }
    if (!rise) return 0; const auto& s=rise->kept().sum; const double o[]{age.from,age.engines,s.net,s.heads,s.high,rise->wide(),s.landM2,0,1,rise->site().unitHeads,s.growsY,age.grown}; return o[k]; }
}
