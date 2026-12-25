// The houses of a people, looked for on the computer of whoever flies there: the searches of src/Cells.h and src/Frames.h in a worker of the page (homes-worker.js), a few trials at a time.
// A module of its own, so that the workers of the ground stay free. Nothing here knows the scene: a house goes out as the bytes of src/Mass.h, and behind them those of src/Raised.h where it was raised out of poles and sheets.
#include "ShelterSite.h"
#include "Cells.h"
#include "Frames.h"
#include "Means.h"
#include "Own.h"
#include "Pieces.h"
#include "True.h"
#include <emscripten.h>
#include <memory>

using namespace aiverse::genesis; namespace gw=genesis::world;
namespace {
struct People { std::string text; double to=0; gw::ShelterSite at; std::unique_ptr<means::People> all; }; std::unique_ptr<People> people; std::string name;
cells::Site site; std::unique_ptr<cells::Home> life; std::unique_ptr<truing::Truer> truer; std::unique_ptr<frames::Life> raising; std::vector<std::uint8_t> bytes; std::uint64_t luck=0; bool over=false;
constexpr int kAsk=300;      // questions at making it true, about half a second each in fine cells: most are through with fewer, a few would go on for ten minutes
constexpr double kFine=2;      // the rough house found is gone over in cells half as wide, where it pays
/// Into how many a cell is cut for the scene: as small in metres whether it was found in rough cells or in fine ones, smaller where there is a gap to show.
int parts(const cells::Site& s, const cells::Block& b) { int n=2; for (const int k:b.s) if (k) { const auto& m=s.have[std::size_t(k-1)]; if (m.from && !(m.moves && !m.in)) n=4; } return std::max(1,int(n/b.fine+.5)); }
void drop() { life.reset(); truer.reset(); raising.reset(); }
}
extern "C" {
/// The same name as homes_people() gives, and nothing that is being looked for is disturbed.
EMSCRIPTEN_KEEPALIVE const char* homes_name(const char* numbers, const char* who) {
    static std::string o; const std::string text(numbers); const auto of=[&](const gw::ShelterSite& at) { o=at.present ? own::key(at.seed,who) : ""; }; if (people && people->text==text) of(people->at); else of(gw::shelterSite(genesis::planet::Json(text))); return o.c_str();
}
/// numbers: the JSON of the planet; who: a visitor (Own.h). Under what name a page keeps the houses of their people; empty: nobody lives there.
EMSCRIPTEN_KEEPALIVE const char* homes_people(const char* numbers, const char* who) {
    const std::string text(numbers); drop(); if (!people || people->text!=text) { people.reset(); auto p=std::make_unique<People>(); p->text=text; p->at=gw::shelterSite(genesis::planet::Json(text)); people=std::move(p); } name=people->at.present ? own::key(people->at.seed,who) : ""; return name.c_str();
}
/// A try of their own at a house of that year, after homes_people(). Each has luck of its own, stirred: seek::Race steps its dozen beginnings evenly, and tries set apart by the same step would share eleven of them and come to one house. The even ones raise poles and sheets, the odd ones lay cells and make them true; both are weighed by cells::judge() in hours a year. trials: 0 as many as it takes. Seconds for the first year of a people, then none. Returns for how many a house is.
EMSCRIPTEN_KEEPALIVE int homes_begin(const char* who, double year, int attempt, int trials) {
    if (!people || !people->at.present) return 0; const auto& at=people->at; if (!people->all || people->to<year) { people->to=std::max(year,300.); people->all=std::make_unique<means::People>(gw::shelterHome(at),at.seed,at.folk,people->to); }
    const auto m=people->all->at(year); site=cells::Site{}; site.place=at.place; site.body=at.body; site.time=m.time; site.light=at.work.ground.flux; site.eyes=at.folk.bigEyes*(at.folk.day ? 1 : 3); site.people=std::min(at.folk.band,30); site.have=cells::stuffs(m.hands,site.body.heightM/4.5,site.time.fuelHours,site.soil,site.place.rainMm); pieces::lay(site,m.hands,site.body.heightM/4.5);
    over=false; luck=own::seed(own::seed(at.seed,who,own::Of::houses),std::to_string(attempt),own::Of::houses); drop(); if (attempt%2==0) raising=std::make_unique<frames::Life>(site,m.hands,luck,trials>0 ? trials : 4000); else life=std::make_unique<cells::Home>(site,cells::ground(site,22),luck,trials>0 ? trials : 1500,trials>0 ? trials/15 : 100,kFine); return site.people;
}
/// So many trials more; 1 when nothing better will come.
EMSCRIPTEN_KEEPALIVE int homes_step(int n) {
    if (raising) over=raising->step(n); else if (truer) over=truer->step(n); else if (!life) over=true; else if (life->step(n)) { truer=std::make_unique<truing::Truer>(life->site(),life->kept(),kAsk); over=truer->done(); } return over;
}
/// Hours of labour a year that the best so far saves all of them; 0: nothing that stands yet, or poles that are not cut to measure before the end.
EMSCRIPTEN_KEEPALIVE double homes_found() { return raising ? over ? std::max(0.,raising->kept().verdict.net) : 0 : truer ? std::max(0.,truer->made().house.verdict.net) : life ? life->found() : 0; }
/// The best so far; without one the bare block, which tells how much ground it will take. Returns how many bytes lie at homes_bytes().
EMSCRIPTEN_KEEPALIVE int homes_take() {
    bytes.clear(); if (!life && !raising) return 0; if (!(homes_found()>0)) { const auto b=cells::ground(site,22); gw::mass::Mass m; m.seed=std::uint32_t(luck); const double w=b.nx*b.c; m.make(w,-w/2,-w/2,0,1,1,1); m.write(bytes); }
    else if (raising) { frames::dug(raising->kept(),std::uint32_t(luck)).write(bytes); frames::raised(raising->yard(),raising->kept()).write(bytes); } else { const auto& s=truer ? truer->made().site : life->site(); const auto& b=truer ? truer->made().house.block : life->best(); cells::mass(s,b,std::uint32_t(luck),parts(s,b)).write(bytes); }
    return int(bytes.size());
}
EMSCRIPTEN_KEEPALIVE const std::uint8_t* homes_bytes() { return bytes.data(); }
}
int main() { return 0; }
