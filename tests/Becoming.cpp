// A people out of the tree of its own planet (src/Becoming.h). Nothing here asks for a shape; it asks that the body is whole, that the same luck gives the same people and
// another luck another, that they stay kin of the kind they came of, and that what the rest of the engine is told of them can be true.
#include "BecomingLook.h"
#include "BecomingSelves.h"
#include "ThoughtTree.h"
#include <iostream>
#include <stdexcept>

using namespace aiverse::genesis;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

int main() { try {
    int faces=0, peoples=0, handed=0, apart=0, kinds=0;
    for (int seed=1;seed<=2;++seed) {
        biome::Planet planet; descent::Descent d(descent::world(planet.env),std::uint64_t(seed)); d.run(200000); const auto tree=thought::aged(descent::tree(d,std::uint64_t(seed)),4.6); const auto place=thought::place(planet,1.2);
        const auto near=thought::find(tree,place); CHECK(near.kind>=0 && becoming::branch(tree,place,0).kind==near.kind); std::string last; int from=-1; cloak::Wardrobe wardrobe(d,cloak::sky(planet.env));
        for (std::uint64_t who=1;who<=4;++who) {
            auto p=becoming::arise(d,tree,place,who); const auto again=who==1 ? becoming::arise(d,tree,place,who) : p; CHECK(p.present==again.present); if (!p.present) { CHECK(p.no!=thought::No::none); std::cout<<"seed "<<seed<<", who "<<who<<": nobody, "<<int(p.no)<<"\n"; continue; } ++peoples; CHECK(!p.hands.empty() && p.wit.grip>=becoming::kHand);
            CHECK(p.genome==again.genome && p.body.rods.size()==again.body.rods.size() && p.body.mass==again.body.mass); const auto w=soma::wrong(p.body); if (!w.empty()) throw std::runtime_error("seed "+std::to_string(seed)+", who "+std::to_string(who)+": "+w);
            CHECK(std::fabs(std::log(p.kind.mass/p.before.mass))<=1.6+1e-9); const auto text=embryo::text(p.genome); apart+=!last.empty() && text!=last; last=text; kinds+=from!=-1 && from!=p.from; from=p.from; handed+=!p.hands.empty();
            const auto look=becoming::dress(wardrobe,p,planet,1.2); { const auto w2=soma::wrong(p.body); if (!w2.empty()) throw std::runtime_error("dressed: "+w2); } CHECK(p.body.cloaked && look.ears>=0 && std::isfinite(look.feels.callHz));
            if (p.skull>0) {      // a jaw: the mouth at its far end, and nothing beside it but what grows behind the hinge
                const auto& r=p.body.rods[0]; CHECK(p.body.mouth.rod==0 && p.body.mouth.jaws>0 && soma::len(p.body.mouth.at-r.a)<.2*soma::len(r.b-r.a)); for (const auto& q:p.body.rods) CHECK(q.order!=1 || q.link!=0 || q.parent!=0); ++faces; }
            double nerve=0; for (const auto& r:p.body.rods) nerve+=r.kg[soma::nerve]; CHECK(std::fabs(nerve-p.wit.brainKg)<1e-9 && becoming::headM(p)>0 && becoming::headM(p)<2*(p.body.height+p.body.length+p.body.width));
            const auto t=becoming::traits(p,planet,d.world,who); CHECK(t.present && t.heightM>0 && t.massKg>0 && t.lifeYears>t.grownYears && t.grownYears>0 && t.foodKgDay>0 && t.loadKg>=0 && t.loadKg<=t.massKg && t.walkMps>0 && t.coldC<t.hotC && t.band>=2 && t.settled==p.thinks);
            { const auto of=becoming::selvesOf(p,t,60); selves::People back; CHECK(of.own && of.sway[0]>.049f && of.sway[0]<.051f && of.apart>=0 && of.apart<.5f && selves::read(selves::say(of),back) && selves::say(back)==selves::say(of) && back.own); int row=0; for (int m=0;m<selves::kMeasures;++m) { double v=0; for (int k=0;k<=m;++k,++row) v+=double(of.sway[std::size_t(row)])*of.sway[std::size_t(row)]; CHECK(std::isfinite(v) && std::sqrt(v)<=.0501); } }
            for (double v:{t.heightM,t.headM,t.massKg,t.girth,t.limbs,t.foodKgDay,t.loadKg,t.lifeYears}) CHECK(std::isfinite(v)); const auto b=becoming::town(p,planet,d.world,who); CHECK(b.kg==p.kind.mass && b.heightM==p.body.height && b.legs>=0); } }
    std::cout<<"peoples "<<peoples<<", with hands "<<handed<<", unlike the one before "<<apart<<", of another branch "<<kinds<<", with a skull "<<faces<<"\n"; CHECK(peoples>=4 && apart>=peoples-3); std::cout<<"becoming ok\n"; return 0;
} catch (const std::exception& e) { std::cerr<<"FAILED: "<<e.what()<<'\n'; return 1; } }
