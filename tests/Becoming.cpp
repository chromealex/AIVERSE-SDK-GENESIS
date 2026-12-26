// A people out of the tree of its own planet (src/Becoming.h). Nothing here asks for a shape; it asks that the body is whole, that the same luck gives the same people and
// another luck another, that they stay kin of the kind they came of, and that what the rest of the engine is told of them can be true.
#include "Becoming.h"
#include "ThoughtTree.h"
#include <iostream>
#include <stdexcept>

using namespace aiverse::genesis;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

int main() { try {
    int peoples=0, handed=0, apart=0, kinds=0;
    for (int seed=1;seed<=3;++seed) {
        biome::Planet planet; descent::Descent d(descent::world(planet.env),std::uint64_t(seed)); d.run(60000); const auto tree=thought::aged(descent::tree(d,std::uint64_t(seed)),4.6); const auto place=thought::place(planet,1.2);
        const auto near=thought::find(tree,place); CHECK(near.kind>=0 && becoming::branch(tree,place,0).kind==near.kind); std::string last; int from=-1;
        for (std::uint64_t who=1;who<=4;++who) {
            const auto mind=becoming::branch(tree,place,who); CHECK(mind.kind>=0 && tree.kinds[std::size_t(mind.kind)].alive); const auto p=becoming::people(d,tree,mind,place,who), again=becoming::people(d,tree,mind,place,who); if (!p.present) continue; ++peoples;
            CHECK(p.genome==again.genome && p.body.rods.size()==again.body.rods.size() && p.body.mass==again.body.mass); const auto w=soma::wrong(p.body); if (!w.empty()) throw std::runtime_error("seed "+std::to_string(seed)+", who "+std::to_string(who)+": "+w);
            CHECK(p.from==tree.kinds[std::size_t(mind.kind)].number && std::fabs(std::log(p.kind.mass/p.before.mass))<=1.6+1e-9); const auto text=embryo::text(p.genome); apart+=!last.empty() && text!=last; last=text; kinds+=from!=-1 && from!=p.from; from=p.from; handed+=!p.hands.empty();
            double nerve=0; for (const auto& r:p.body.rods) nerve+=r.kg[soma::nerve]; CHECK(std::fabs(nerve-p.wit.brainKg)<1e-9 && becoming::headM(p)>0 && becoming::headM(p)<2*(p.body.height+p.body.length+p.body.width));
            const auto t=becoming::traits(p,planet,d.world,who); CHECK(t.present && t.heightM>0 && t.massKg>0 && t.lifeYears>t.grownYears && t.grownYears>0 && t.foodKgDay>0 && t.loadKg>=0 && t.loadKg<=t.massKg && t.walkMps>0 && t.coldC<t.hotC && t.band>=2 && t.settled==p.thinks);
            for (double v:{t.heightM,t.headM,t.massKg,t.girth,t.limbs,t.foodKgDay,t.loadKg,t.lifeYears}) CHECK(std::isfinite(v)); const auto b=becoming::town(p,planet,d.world,who); CHECK(b.kg==p.kind.mass && b.heightM==p.body.height && b.legs>=0); } }
    std::cout<<"peoples "<<peoples<<", with hands "<<handed<<", unlike the one before "<<apart<<", of another branch "<<kinds<<"\n"; CHECK(peoples>=8 && apart>=peoples-3); std::cout<<"becoming ok\n"; return 0;
} catch (const std::exception& e) { std::cerr<<"FAILED: "<<e.what()<<'\n'; return 1; } }
