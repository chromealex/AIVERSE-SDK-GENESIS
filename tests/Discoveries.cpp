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
        const auto h=ph::with(p.home,p.seed); const auto s=choice::live(h,-10000,6000); goods::Frame hands; hands.massKg=p.home.ground.bodyKg; hands.gravityG=p.home.ground.gravityG; const auto finds=discoveries::of(h,s,p.seed,&hands); auto& by=all[p.name]; std::string order; int came=0, never=0, edges=0; double last=-1e9;
        for (const auto& f:finds) { need(by.emplace(f.id,f).second,p.name,"two of one thing"); need(!f.ru.empty() && !f.en.empty(),p.name,"a thing without a name"); need(f.year>=last,p.name,"out of order"); last=f.year; if (f.year<kNever) { ++came; order+=f.id+" "; } else { ++never; need(!f.whyRu.empty() && !f.whyEn.empty() && f.needs.empty(),p.name,"never came, and nobody says why"); } }
        for (const auto& f:finds) for (const auto& n:f.needs) { ++edges; const auto at=by.find(n); need(at!=by.end() && at->second.year<=f.year,p.name,("rests on what came later: "+f.en).c_str()); }
        // Tools and machines: hands first, then a beast or the force of a town, which rests on that force; and nothing is found that does worse than bare hands.
        { double tool=kNever, machine=kNever; int laws=0, clocks=0; for (const auto& f:finds) { const std::string k=f.kind; if (f.year>=kNever) continue; if (k=="tool") tool=std::min(tool,f.year); if (k=="machine") { machine=std::min(machine,f.year); need(!f.needs.empty() || f.howEn.rfind("a beast",0)==0,p.name,("a machine that rests on nothing: "+f.en+", "+f.howEn).c_str()); }
          if (k=="tool" || k=="machine") need(!f.howRu.empty() && !f.howEn.empty() && (f.fineM>0 || f.times>1 || f.en=="to press"),p.name,("no better than bare hands: "+f.en+", "+f.howEn).c_str()); laws+=k=="law"; clocks+=k=="clock"; if (f.howEn.rfind("the force of the town",0)==0) { bool force=false; for (const auto& n:f.needs) force=force || by[n].kind==std::string("force"); need(force,p.name,"driven by a force they do not have"); } }
          need(tool<machine && machine<kNever && laws>=3 && clocks>=2,p.name,"machines before tools, or no laws and clocks"); }
        std::printf("%-6s came %d, never %d, edges %d\n",p.name,came,never,edges); need(came>30 && edges>30,p.name,"hardly any tree"); trees.insert(order);
        const auto again=discoveries::of(h,s,p.seed,&hands); bool same=again.size()==finds.size(); for (std::size_t i=0;same && i<finds.size();++i) same=again[i].id==finds[i].id && again[i].year==finds[i].year && again[i].needs==finds[i].needs; need(same,p.name,"not the same twice");
    }
    need(trees.size()==all.size(),"five peoples","share a tree"); need(discoveries::of(genesis::world::people::peoples()[3].home,{},1).empty(),"no years","have a tree");
    // On the Earth melts rest on fire; without fire and ore they rest on something else, or are not there.
    const auto rests=[&](const char* who, ph::Body b, ph::Turn t) { const auto& f=all[who][discoveries::idOf(b)]; for (const auto& n:f.needs) if (n==discoveries::idOf(t)) return true; return false; };
    need(rests("Earth",ph::Body::Iron,ph::Turn::Burn) && rests("Earth",ph::Body::Glass,ph::Turn::Burn),"Earth","melts without fire");
    { auto& q=all["Lethe"]; need(q[discoveries::idOf(ph::Turn::Burn)].year>=kNever && q[discoveries::idOf(ph::Body::Iron)].year>=kNever && !q[discoveries::idOf(ph::Body::Iron)].whyRu.empty(),"Lethe","has fire and iron"); need(q[discoveries::idOf(ph::Body::Glass)].year>=kNever || !rests("Lethe",ph::Body::Glass,ph::Turn::Burn),"Lethe","melts glass with the fire it does not have"); }
    // The same ground under water, by hot springs in the dark and in clouds without a floor: no fire and no sparks of rubbing in water, no light under ice, neither stone nor ore in the clouds; and what moves there is called by its name.
    { using nation::Abode; const auto p=genesis::world::people::peoples()[3]; const auto there=[&](Abode a, double light, double wild, double kept, int town) { auto h=p.home; auto& g=h.ground; g.abode=a; g.under=nation::wet(a); g.lights=g.tame=g.ember=false; g.fuel=0; g.light=light; g.sea=g.shore=g.clear=0; g.wildFed=wild; g.mostFed=kept; g.mostTown=town; choice::ores(h,p.seed); return ph::with(h,p.seed); };
      const auto tree=[&](const choice::Home& h, double to) { std::map<std::string,nation::Found> o; for (const auto& f:discoveries::of(h,choice::live(h,-10000,to),p.seed)) o[f.id]=f; return o; }; const auto came=[](std::map<std::string,nation::Found>& t, const std::string& id) { return t[id].year<kNever; };
      auto sea=tree(there(Abode::Floor,.7,0,0,0),4000), dark=tree(there(Abode::Springs,0,6000,8000,120),4000), sky=tree(there(Abode::Clouds,.35,0,0,9000),4000); std::printf("the sea floor %zu, springs %zu, clouds %zu\n",sea.size(),dark.size(),sky.size());
      for (auto* t:{&sea,&dark,&sky}) need(!came(*t,discoveries::idOf(ph::Turn::Burn)) && !came(*t,discoveries::idOf(ph::Turn::Fall)) && !came(*t,discoveries::idOf(ph::Turn::Mirror)),"no land","fire, falling water or a mirror in the sun");
      need(!came(sea,discoveries::idOf(ph::Turn::Rub)) && came(sea,discoveries::idOf(ph::Turn::Blow)) && sea[discoveries::idOf(ph::Turn::Blow)].en=="a current pushes a cloth","the sea floor","sparks in salt water, or wind"); need(!came(sky,discoveries::idOf(ph::Body::Earth)) && !came(sky,discoveries::idOf(ph::Body::Iron)) && !came(sky,discoveries::idOf(ph::Body::Glass)) && came(sky,discoveries::idOf(ph::Body::Living)),"clouds","stone, iron or glass out of nothing");
      const auto home=there(Abode::Springs,0,6000,8000,120); const auto few=choice::live(home,-10000,4000); need(few.years.back().people<9000 && choice::upYear(few)>=1e9 && few.ends==choice::Held::Few,"springs","more of them than the springs feed, or a ship"); }
    std::puts(bad ? "discoveries: FAILED" : "discoveries: ok"); return bad ? 1 : 0;
}
