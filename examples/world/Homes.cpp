// The houses of a people, looked for on the computer of whoever flies there: the search of src/Cells.h in a worker of the page (homes-worker.js), a few trials at a time.
// A module of its own, so that the workers of the ground stay free. Nothing here knows the scene: a house goes out as the bytes of src/Mass.h.
#include "ShelterSite.h"
#include "Cells.h"
#include "Means.h"
#include "Own.h"
#include "Pieces.h"
#include <emscripten.h>
#include <memory>

using namespace aiverse::genesis; namespace gw=genesis::world;
namespace {
struct People { std::string text; double to=0; gw::ShelterSite at; std::unique_ptr<means::People> all; }; std::unique_ptr<People> people; std::string name;
cells::Site site; std::unique_ptr<cells::Home> life; std::vector<std::uint8_t> bytes; std::uint64_t luck=0; bool over=false;
}
extern "C" {
/// The same name as homes_people() gives, and nothing that is being looked for is disturbed.
EMSCRIPTEN_KEEPALIVE const char* homes_name(const char* numbers, const char* who) {
    static std::string o; const std::string text(numbers); const auto of=[&](const gw::ShelterSite& at) { o=at.present ? own::key(at.seed,who) : ""; }; if (people && people->text==text) of(people->at); else of(gw::shelterSite(genesis::planet::Json(text))); return o.c_str();
}
/// numbers: the JSON of the planet; who: a visitor (Own.h). Under what name a page keeps the houses of their people; empty: nobody lives there.
EMSCRIPTEN_KEEPALIVE const char* homes_people(const char* numbers, const char* who) {
    const std::string text(numbers); life.reset(); if (!people || people->text!=text) { people.reset(); auto p=std::make_unique<People>(); p->text=text; p->at=gw::shelterSite(genesis::planet::Json(text)); people=std::move(p); } name=people->at.present ? own::key(people->at.seed,who) : ""; return name.c_str();
}
/// A try of their own at a house of that year, after homes_people(). Each has luck of its own, stirred: seek::Race steps its dozen beginnings evenly, and tries set apart by the same step would share eleven of them and come to one house. trials: 0 as many as it takes. Seconds for the first year of a people, then none. Returns for how many a house is.
EMSCRIPTEN_KEEPALIVE int homes_begin(const char* who, double year, int attempt, int trials) {
    if (!people || !people->at.present) return 0; const auto& at=people->at; if (!people->all || people->to<year) { people->to=std::max(year,300.); people->all=std::make_unique<means::People>(gw::shelterHome(at),at.seed,at.folk,people->to); }
    const auto m=people->all->at(year); site=cells::Site{}; site.place=at.place; site.body=at.body; site.time=m.time; site.light=at.work.ground.flux; site.eyes=at.folk.bigEyes*(at.folk.day ? 1 : 3); site.people=std::min(at.folk.band,30); site.have=cells::stuffs(m.hands,site.body.heightM/4.5,site.time.fuelHours,site.soil,site.place.rainMm); pieces::lay(site,m.hands,site.body.heightM/4.5);
    over=false; luck=own::seed(own::seed(at.seed,who,own::Of::houses),std::to_string(attempt),own::Of::houses); life=trials>0 ? std::make_unique<cells::Home>(site,cells::ground(site,22),luck,trials,trials/20) : std::make_unique<cells::Home>(site,cells::ground(site,22),luck); return site.people;
}
/// So many trials more; 1 when nothing better will come.
EMSCRIPTEN_KEEPALIVE int homes_step(int n) { over=!life || life->step(n); return over; }
/// Hours of labour a year that the best so far saves all of them; 0: nothing that stands yet.
EMSCRIPTEN_KEEPALIVE double homes_found() { return !life ? 0 : over ? std::max(0.,life->kept().verdict.net) : life->found(); }
/// The best so far; without one the bare block, which tells how much ground it will take. Returns how many bytes lie at homes_bytes().
EMSCRIPTEN_KEEPALIVE int homes_take() {
    bytes.clear(); if (!life) return 0; if (homes_found()>0) cells::mass(site,over ? life->kept().block : life->best(),std::uint32_t(luck),2).write(bytes); else { const auto b=cells::ground(site,22); gw::mass::Mass m; m.seed=std::uint32_t(luck); const double w=b.nx*b.c; m.make(w,-w/2,-w/2,0,1,1,1); m.write(bytes); } return int(bytes.size());
}
EMSCRIPTEN_KEEPALIVE const std::uint8_t* homes_bytes() { return bytes.data(); }
}
int main() { return 0; }
