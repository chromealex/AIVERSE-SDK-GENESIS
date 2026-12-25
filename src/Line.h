#pragma once
// GENESIS, a line of houses in one place: children begin with the shape their parents lived in, put new stuffs into it and change what no longer pays. Beside it
// the same is looked for from bare ground, so it can be seen what habit costs. Nobody says when a new house comes or what it is.
//
//   Line line;  line.next(siteOfTheYear,seed,trials);      // each year one cares about, in order; Site from src/Means.h
//   line.steps.back().house                                // cells::Kept; mass() makes it ready for a scene
//
// What is handed down is the shape, not the matter: between two steps the house has been rebuilt many times, so its whole price is paid again.
#include "Cells.h"
#include "True.h"

namespace aiverse::genesis::cells {
/// The parents' block in the stuffs of the children. A stuff they no longer have becomes kneaded earth.
inline Block handed(const Block& old, const std::vector<Stuff>& had, const std::vector<Stuff>& have) {
    const auto find=[&](const Stuff& q, bool same) { for (std::size_t i=0;i<have.size();++i) if (have[i].kind==q.kind && have[i].own==q.own && (!same || (have[i].tight==q.tight && have[i].moves==q.moves && std::fabs(have[i].gap-q.gap)<.02 && (have[i].in>0)==(q.in>0) && (!q.in || had[std::size_t(q.in-1)].kind==have[std::size_t(have[i].in-1)].kind)))) return int(i)+1; return 0; };
    std::vector<std::uint8_t> to(had.size()+1,0); for (std::size_t i=0;i<had.size();++i) { int k=find(had[i],true); if (!k) k=find(had[i],false); to[i+1]=std::uint8_t(k ? k : 3); } Block b=old; for (auto& c:b.s) c=to[c]; return b;
}
struct Line {
    struct Step { Site site; Kept house; bool kept=false; double handed=0, fresh=0; };      // kept: it comes from the parents' shape; handed: what that shape is worth now, untouched; fresh: the best from bare ground
    std::vector<Step> steps;
    const Step& next(const Site& s, std::uint64_t seed, int trials=9000, int wide=22) {
        Step o; o.site=s; o.house=live(s,ground(s,wide),seed,trials,trials/3); o.fresh=o.house.verdict.net;
        if (!steps.empty()) { const auto& p=steps.back(); const Block b=cells::handed(p.house.block,p.site.have,s.have); const auto as=judge(s,b); o.handed=as.net; Kept k=live(s,b,seed+1,trials,trials/3,0); if (as.over<=0 && as.loose<=0 && as.net>k.verdict.net) { k.block=b; k.verdict=as; } if (k.verdict.net>=o.fresh) { o.house=k; o.kept=true; } }
        { auto t=truing::made(s,opened(s,tidy(s,std::move(o.house)),seed)); o.site=std::move(t.site); o.house=std::move(t.house); } steps.push_back(std::move(o)); return steps.back();
    }
};
} // namespace aiverse::genesis::cells
