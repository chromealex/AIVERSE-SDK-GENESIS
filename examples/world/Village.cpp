// The villages of a people reckoned on the computer of whoever flies there (Village.h), in the module of the search for houses (Homes.cpp, homes-worker.js).
//   village_open(numbers, who, year) -> 1 if they may live up in the trees; village_begin(place, size) with the ground of VillageLand.h -> 1 if there is a village to tell;
//   village_step() until 1; village_plan() -> how many plots; village_part(-1) the head of the file, 0.. a plot each, plots the tail; village_kinds() doubles of village::Kind.
//   village_seek(kind, number, trials), village_try(n) until 1, village_take() -> bytes at village_bytes().
#include "Village.h"
#include <emscripten.h>

using namespace genesis::world;
namespace {
std::unique_ptr<village::Village> here; std::string text, name; double when=0; village::Plan plan; std::vector<std::uint8_t> out;
int give(std::vector<std::uint8_t> b) { out=std::move(b); return int(out.size()); }
}
extern "C" {
/// Asked again for the same it is there at once: every worker that looks for its houses needs the hands of that people.
EMSCRIPTEN_KEEPALIVE int village_open(const char* numbers, const char* who, double year) {
    if (!here || text!=numbers || name!=who || when!=year) { here.reset(); plan={}; text=numbers; name=who; when=year; here=std::make_unique<village::Village>(text,name,year); } return here->may();
}
EMSCRIPTEN_KEEPALIVE int village_begin(const std::uint8_t* place, int size) { village::Place p; return here && village::unpack(place,std::size_t(size),p) && here->begin(std::move(p)); }
EMSCRIPTEN_KEEPALIVE int village_step() { return !here || here->step(); }
EMSCRIPTEN_KEEPALIVE int village_plan() { plan=here ? here->plan() : village::Plan{}; return int(plan.plots.size()); }
/// How many houses stand in the year asked for; of them up in the air.
EMSCRIPTEN_KEEPALIVE int village_houses(int aloft) { return aloft ? plan.aloft : plan.houses; }
EMSCRIPTEN_KEEPALIVE double village_people() { return here ? here->people() : 0; }
EMSCRIPTEN_KEEPALIVE int village_part(int which) { return give(which<0 ? plan.head : std::size_t(which)<plan.plots.size() ? plan.plots[std::size_t(which)] : plan.tail); }
EMSCRIPTEN_KEEPALIVE int village_kinds() { return int(plan.kinds.size()); }
EMSCRIPTEN_KEEPALIVE const std::uint8_t* village_kind(int which) { return reinterpret_cast<const std::uint8_t*>(&plan.kinds[std::size_t(which)]); }
EMSCRIPTEN_KEEPALIVE void village_seek(const std::uint8_t* kind, int number, int trials) { village::Kind k; std::memcpy(&k,kind,sizeof k); if (here) here->seek(k,number,trials); }
EMSCRIPTEN_KEEPALIVE int village_try(int n) { return !here || here->seek(n); }
EMSCRIPTEN_KEEPALIVE int village_take() { return give(here ? here->house() : std::vector<std::uint8_t>{}); }
EMSCRIPTEN_KEEPALIVE const std::uint8_t* village_bytes() { return out.data(); }
}
