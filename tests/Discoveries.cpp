// The tree of discoveries is read off a history (src/Discoveries.h): nothing rests on what came later or never, each planet has a tree of its own, and what a planet does not have has a reason.
#include "../examples/world/ChoicePeople.h"
#include "../src/Discoveries.h"
#include <cstdio>
#include <map>
#include <set>
#include <string>

using namespace aiverse::genesis; namespace ph=phenomena; using discoveries::kNever;
static int bad=0; static void need(bool ok, const std::string& who, const char* what) { if (!ok) { std::printf("FAILED %s: %s\n",who.c_str(),what); ++bad; } }

int main() {
    std::set<std::string> trees; std::map<std::string,std::map<std::string,nation::Found>> all;
    for (const auto& p:genesis::world::people::peoples()) {
        const auto h=ph::with(p.home,p.seed); const auto s=choice::live(h,-10000,6000); const auto finds=discoveries::of(h,s,p.seed); auto& by=all[p.name]; std::string order; int came=0, never=0, edges=0; double last=-1e9;
        for (const auto& f:finds) { need(by.emplace(f.id,f).second,p.name,"two of one thing"); need(!f.ru.empty() && !f.en.empty(),p.name,"a thing without a name"); need(f.year>=last,p.name,"out of order"); last=f.year; if (f.year<kNever) { ++came; order+=f.id+" "; } else { ++never; need(!f.whyRu.empty() && !f.whyEn.empty() && f.needs.empty(),p.name,"never came, and nobody says why"); } }
        for (const auto& f:finds) for (const auto& n:f.needs) { ++edges; const auto at=by.find(n); need(at!=by.end() && at->second.year<=f.year,p.name,("rests on what came later: "+f.en).c_str()); }
        std::printf("%-6s came %d, never %d, edges %d\n",p.name,came,never,edges); need(came>30 && edges>30,p.name,"hardly any tree"); trees.insert(order);
        const auto again=discoveries::of(h,s,p.seed); bool same=again.size()==finds.size(); for (std::size_t i=0;same && i<finds.size();++i) same=again[i].id==finds[i].id && again[i].year==finds[i].year && again[i].needs==finds[i].needs; need(same,p.name,"not the same twice");
    }
    need(trees.size()==all.size(),"five peoples","share a tree"); need(discoveries::of(genesis::world::people::peoples()[3].home,{},1).empty(),"no years","have a tree");
    // On the Earth melts rest on fire; without fire and ore they rest on something else, or are not there.
    const auto rests=[&](const char* who, ph::Body b, ph::Turn t) { const auto& f=all[who][discoveries::idOf(b)]; for (const auto& n:f.needs) if (n==discoveries::idOf(t)) return true; return false; };
    need(rests("Earth",ph::Body::Iron,ph::Turn::Burn) && rests("Earth",ph::Body::Glass,ph::Turn::Burn),"Earth","melts without fire");
    { auto& q=all["Lethe"]; need(q[discoveries::idOf(ph::Turn::Burn)].year>=kNever && q[discoveries::idOf(ph::Body::Iron)].year>=kNever && !q[discoveries::idOf(ph::Body::Iron)].whyRu.empty(),"Lethe","has fire and iron"); need(q[discoveries::idOf(ph::Body::Glass)].year>=kNever || !rests("Lethe",ph::Body::Glass,ph::Turn::Burn),"Lethe","melts glass with the fire it does not have"); }
    std::puts(bad ? "discoveries: FAILED" : "discoveries: ok"); return bad ? 1 : 0;
}
