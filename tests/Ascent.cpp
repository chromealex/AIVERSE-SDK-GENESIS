// Ways off a planet (src/Ascent.h): what physics forbids is forbidden, nothing comes up for less force than it has there, and unlike planets get unlike roads.
#include "../src/Ascent.h"
#include "Peoples.h"
#include <cmath>
#include <cstdio>
#include <set>
using namespace aiverse::genesis;
namespace {
int bad=0; void need(bool ok, const char* where, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",where,what); } }
weigh::Purse able(double level) { weigh::Purse p; p.year=2000; p.people=1e9; p.watts=3000; p.hand=15; p.spare=14; p.jouleWork=2e-10; p.skill.fill(level); for (int i=0;i<weigh::kStuffs;++i) p.kg[std::size_t(i)]=weigh::kMatter[i].work; return p; }
const ascent::Road* find(const std::vector<ascent::Road>& all, ascent::Hold h, ascent::Run r, int gives) { for (const auto& q:all) if (q.hold==h && q.run==r && q.gives==gives) return &q; return nullptr; }
bool can(const ascent::Road* r) { return r && r->way.option.no==weigh::No::None; }
}
int main() {
    using ascent::Hold; using ascent::Run; const auto all=peoples::all(); const auto p=able(9);
    for (const auto& q:all) {
        const auto roads=ascent::roads(q.home,q.seed,p), again=ascent::roads(q.home,q.seed,p); std::set<std::uint32_t> ids; int could=0; need(roads.size()==again.size(),q.name,"the same again");
        for (std::size_t i=0;i<roads.size();++i) { const auto& r=roads[i]; const auto& o=r.way.option; ids.insert(o.id); need(o.id>=1 && o.id<=1023,q.name,"an id Choice.h can keep"); need(o.id==again[i].way.option.id && o.cost==again[i].way.option.cost,q.name,"the same again"); need(!o.ru.empty() && !o.en.empty(),q.name,"has words"); if (o.no!=weigh::No::None) continue;
            ++could; need(std::isfinite(o.cost+o.joule+r.way.waste) && o.cost>0,q.name,"numbers"); need(r.share>0 && r.share<1,q.name,"less arrives than starts"); need(r.way.waste>1,q.name,"more force is spent than is in the orbit"); need(o.asks[int(weigh::Skill::Reckon)]>0 && o.asks[int(weigh::Skill::Sky)]>0,q.name,"nobody comes to orbit without reckoning");
            if (r.gives && r.gives<7) need(r.exhaust<=std::sqrt(2*thrust::kBond[std::size_t(r.gives-1)].joule),q.name,"no more pace than there is in the fuel"); }
        need(ids.size()==roads.size(),q.name,"every kind has its own id"); need(could>=5,q.name,"more than one way");
    }
    // The Earth: rockets as we know them. One to three parts in a hundred arrive with spirit, in some stages; one stage of powder never does.
    const auto& earth=all[3]; const auto e=ascent::roads(earth.home,earth.seed,p); const auto* gas=find(e,Hold::Nothing,Run::Nothing,2); need(can(gas) && gas->share>.01 && gas->share<.04 && gas->stages>=2,"Earth","spirit and oxygen"); need(gas && gas->rest>8500 && gas->rest<9500,"Earth","nine kilometres a second"); need(!can(find(e,Hold::Nothing,Run::Nothing,1)),"Earth","powder alone is too weak");
    if (gas) { const auto& a=gas->way.option.asks; need(a[0]==7 && a[1]==9 && a[4]==8 && a[5]==8,"Earth","a rocket asks for heat 7, fineness 9, reckoning 8, sky 8"); }
    // What holds is not everywhere: no air, no wings and no bladders; and no mountain road is stopped by it.
    { auto h=earth.home; h.ground.airPa=1; h.ground.of(); const auto r=ascent::roads(h,1,p); bool held=false; for (const auto& q:r) held=held || ((q.hold==Hold::Float || q.hold==Hold::Wing) && can(&q)); need(!held,"airless","nothing hangs on air"); const auto *a=find(r,Hold::Slope,Run::Field,2), *b=find(e,Hold::Slope,Run::Field,2); need(can(a) && b && a->handV>b->handV,"airless","a road throws faster where no air stops it"); }
    // Where a day is long, the height at which a thing stands over one place is so far out that the star takes it.
    { auto h=earth.home; h.ground.dayHours=3000; need(!can(find(ascent::roads(h,1,able(12)),Hold::Weight,Run::Climb,0)),"slow","no thread on a planet that hardly turns"); }
    { const auto& l=all[2]; const auto there=ascent::roads(l.home,l.seed,p), here=ascent::roads(earth.home,1,p); const auto *a=find(there,Hold::Weight,Run::Climb,0), *b=find(here,Hold::Weight,Run::Climb,0); need(can(a) && a->way.option.asks[3]<b->way.option.asks[3],"Lethe","a thread is easier where weight is small"); }
    // A heavy planet: no fuel that burns lifts anybody, and something else is left or nothing.
    { auto h=earth.home; h.ground.gravityG=2.2; h.ground.radius=1.7*6.371e6; h.ground.airPa=4e5; h.ground.of(); for (int g=1;g<7;++g) need(!can(find(ascent::roads(h,1,p),Hold::Nothing,Run::Nothing,g)),"heavy","fire does not lift off it"); }
    std::puts(bad ? "ascent: FAILED" : "ascent: ok"); return bad ? 1 : 0;
}
