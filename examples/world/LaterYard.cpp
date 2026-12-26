// What the people of a visitor builds once it has kilns and engines, reckoned on the computer of whoever flies there (LaterYard.h), in the module of the search for houses (Homes.cpp, homes-worker.js).
//   later_open(numbers,who) -> 1 if towns of theirs are in the scene; later_step() until 1; later_ages() -> how many; later_age(i) -> bytes of that town, as many as later_size(): they say all that a building asks for.
//   later_seek(town, number, trials), later_try(turns) until 1, later_take() -> bytes at later_bytes(), 0: nothing that stands; later_told(k): 0 since what year, 1 with engines, 2 hours it gives a year for a m2 of land, 3 heads, 4 metres high, 5 wide, 6 m2 of land.
#include "LaterYard.h"
#include <cstring>
#include <emscripten.h>

using namespace genesis::world;
namespace { std::unique_ptr<later_yard::Yard> yard; std::unique_ptr<later_yard::Rise> rise; later_yard::Age age; }
extern "C" {
EMSCRIPTEN_KEEPALIVE int later_open(const char* numbers, const char* who) { rise.reset(); yard=std::make_unique<later_yard::Yard>(numbers,who); return yard->may(); }
EMSCRIPTEN_KEEPALIVE int later_step() { return !yard || yard->step(); }
EMSCRIPTEN_KEEPALIVE int later_ages() { return yard ? int(yard->ages.size()) : 0; }
EMSCRIPTEN_KEEPALIVE int later_size() { return int(sizeof(later_yard::Age)); }
EMSCRIPTEN_KEEPALIVE const std::uint8_t* later_age(int i) { return reinterpret_cast<const std::uint8_t*>(&yard->ages[std::size_t(i)]); }
/// The years of a people take some 40 MB: whoever goes on to a building needs them no more.
EMSCRIPTEN_KEEPALIVE void later_seek(const std::uint8_t* town, int number, int trials) { yard.reset(); std::memcpy(&age,town,sizeof age); rise=std::make_unique<later_yard::Rise>(age,number,trials); }
EMSCRIPTEN_KEEPALIVE int later_try(int turns) { return !rise || rise->step(turns); }
EMSCRIPTEN_KEEPALIVE int later_take() { return rise && rise->stands() ? int(rise->file().size()) : 0; }
EMSCRIPTEN_KEEPALIVE const std::uint8_t* later_bytes() { return rise->file().data(); }
EMSCRIPTEN_KEEPALIVE double later_told(int k) { if (!rise) return 0; const auto& s=rise->kept().sum; const double o[]{age.from,age.engines,s.net,s.heads,s.high,rise->wide(),s.landM2}; return k<0 || k>6 ? 0 : o[k]; }
}
