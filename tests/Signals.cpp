// By what a body tells how it feels (src/Signals.h), against beasts of the Earth. What is known of them is put down from memory of what is commonly written of each, several answers where
// the books give several. The fourteen of the first list set the table of meanings; the fifteen of the second were put down before the first run and are only counted.
#include "../src/Signals.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
using namespace aiverse::genesis; using namespace aiverse::genesis::manners; using P=Part;
static int failed=0;
#define CHECK(x) do { if (!(x)) { std::printf("line %d: %s\n",__LINE__,#x); ++failed; } } while (0)
static const char* kSaid[]{"stance","face","ears","crest","ruff","colour","light","arms","weapon","tail","wings","feelers","voice","scent","touch","current"};
static const char* kLooks[]{"ahead","aside","sway","stalks","round","listen","nose"};

struct Beast { const char* name; double kg, tall, head, speed, foeKg, foodKg, search, apart; senses::Site at; signals::Body b; int face; std::vector<P> anger, greet; Gaze gaze; bool facets=false; bool flies=false; };      // face: 1 it moves, 0 it does not, -1 not settled
static signals::Body whole(const Beast& k) { auto b=k.b; b.site=k.at; b.tall=k.tall; b.kg=k.kg; b.head=k.head; b.speed=k.speed; b.foe=k.foeKg/k.kg; senses::Life l; l.kg=k.kg; l.head=k.head; l.speed=k.speed; l.foeKg=k.foeKg; l.foeSpeed=12; l.foodKg=k.foodKg; l.search=k.search; l.apart=k.apart; l.eyes=std::max(2,b.eyes); l.warm=b.warm; l.coat=b.ears>0; l.facets=k.facets; l.flies=k.flies; b.sense=senses::grown(k.at,l); if (!b.eyes) b.sense.eye=0; b.share=senses::shares(b.sense); return b; }
struct Score { int face=0, faces=0, anger=0, greet=0, gaze=0, n=0; };
static Score judge(const std::vector<Beast>& all) {
    Score s; for (const auto& k:all) { const auto b=whole(k); const auto m=signals::manner(b); const auto in=[](const std::vector<P>& v, P p) { return std::find(v.begin(),v.end(),p)!=v.end(); }; const bool moves=m.face>.4, f=k.face<0 || moves==(k.face==1), a=in(k.anger,m.first[1]), g=in(k.greet,m.first[0]), z=m.gaze==k.gaze; ++s.n; s.faces+=k.face>=0; s.face+=k.face>=0 && f; s.anger+=a; s.greet+=g; s.gaze+=z;
        std::printf("%-12s face %.2f%s  anger %s, %s%s  greets by %s, %s%s  fear %s  play %s  looks %s%s  shy %.2f\n",k.name,m.face,f ? "" : " (!)",kSaid[int(m.first[1])],kSaid[int(m.second[1])],a ? "" : " (!)",kSaid[int(m.first[0])],kSaid[int(m.second[0])],g ? "" : " (!)",kSaid[int(m.first[2])],kSaid[int(m.first[3])],kLooks[int(m.gaze)],z ? "" : " (!)",m.shy); }
    if (std::getenv("SHOW")) for (const auto& k:all) { const auto b=whole(k); const auto t=signals::told(b); std::printf("%-11s see %.2f hear %.2f smell %.2f touch %.2f\n",k.name,b.share.see,b.share.hear,b.share.smell,b.share.touch); for (int m=0;m<4;++m) { std::printf("   "); for (int p=0;p<kParts;++p) if (t.worth[m][p]>.02) std::printf(" %s %.2f",kSaid[p],t.worth[m][p]); std::printf("\n"); } }
    std::printf("of %d: faces %d of %d, anger %d, greeting %d, gaze %d\n\n",s.n,s.face,s.faces,s.anger,s.greet,s.gaze); return s;
}
int main() {
    senses::Site land, open, hot, sea; open.trees=.03; hot.trees=.03; hot.C=28; sea.water=true; sea.sound=1500; sea.depth=8; sea.air=1025; sea.C=15;
    const auto body=[](auto f) { signals::Body b; f(b); return b; };
    const std::vector<Beast> set{
        {"man",65,1.7,.23,7,60,.2,.8,2,land,body([](auto& b) { b.arms=.7; b.grips=true; b.band=150; }),1,{P::Face,P::Voice,P::Stance,P::Arms},{P::Face,P::Touch,P::Voice},Gaze::Ahead},
        {"wolf",40,1.1,.26,16,0,60,1,5,land,body([](auto& b) { b.ears=.11; b.tail=.4; b.teeth=.03; b.crest=.06; b.band=8; b.off=.35; }),1,{P::Weapon,P::Voice,P::Face,P::Crest},{P::Scent,P::Tail},Gaze::Ahead},
        {"horse",450,2.2,.55,18,150,1,.12,6,open,body([](auto& b) { b.ears=.17; b.tail=.8; b.teeth=.02; b.band=12; b.off=1.2; }),1,{P::Ears,P::Weapon,P::Face},{P::Scent},Gaze::Aside},
        {"cat",4,.45,.09,12,20,.05,1,300,land,body([](auto& b) { b.ears=.06; b.tail=.28; b.teeth=.012; b.crest=.03; b.band=2; b.off=.2; }),-1,{P::Voice,P::Stance,P::Ears,P::Weapon,P::Crest},{P::Scent,P::Touch},Gaze::Ahead},
        {"chimpanzee",45,1.2,.22,8,60,.1,.8,4,land,body([](auto& b) { b.arms=.7; b.grips=true; b.teeth=.03; b.crest=.05; b.band=50; }),1,{P::Face,P::Voice,P::Arms,P::Stance,P::Weapon},{P::Face,P::Touch,P::Voice},Gaze::Ahead},
        {"elephant",4000,4.,1.,6,0,60,.3,10,hot,body([](auto& b) { b.ears=1.2; b.tail=1; b.horns=1; b.feelers=1.8; b.grips=true; b.band=12; b.off=.95; }),-1,{P::Ears,P::Voice,P::Weapon},{P::Scent,P::Touch,P::Feelers},Gaze::Aside},
        {"robin",.02,.14,.025,9,.3,.0002,.8,40,land,body([](auto& b) { b.soft=false; b.tail=.05; b.wings=.1; b.band=2; b.off=1.1; }),0,{P::Voice,P::Stance},{P::Voice},Gaze::Aside,false,true},
        {"cuttlefish",2,.35,.08,1.5,40,.05,.8,5,sea,body([](auto& b) { b.warm=false; b.paint=1; b.feelers=.12; b.grips=true; b.voice=false; b.band=3; b.off=1.1; }),0,{P::Colour},{P::Colour},Gaze::Aside},
        {"ant",1e-5,.008,.0015,.03,1e-4,1e-6,.8,.02,land,body([](auto& b) { b.warm=b.soft=false; b.claws=.0008; b.feelers=.003; b.grips=true; b.voice=false; b.band=5000; b.off=1.2; }),0,{P::Weapon},{P::Scent,P::Touch,P::Feelers},Gaze::Aside,true},
        {"anole",.006,.16,.018,3,.3,.0003,.8,8,hot,body([](auto& b) { b.warm=false; b.soft=false; b.tail=.1; b.ruff=.02; b.crest=.006; b.paint=.3; b.voice=false; b.band=3; b.off=1.1; }),0,{P::Ruff,P::Colour,P::Stance,P::Crest},{P::Ruff,P::Colour,P::Stance,P::Crest},Gaze::Aside},
        {"crab",.3,.18,.04,1,5,.001,.6,3,sea,body([](auto& b) { b.warm=b.soft=false; b.claws=.07; b.shell=.1; b.feelers=.02; b.stalks=true; b.voice=false; b.band=2; }),0,{P::Weapon},{P::Weapon,P::Touch,P::Scent},Gaze::Stalks},
        {"dolphin",200,2.5,.35,8,900,.5,1,10,sea,body([](auto& b) { b.soft=false; b.teeth=.015; b.tail=.6; b.band=60; b.off=1.1; }),0,{P::Voice,P::Weapon},{P::Voice,P::Touch},Gaze::Aside},
        {"cow",600,2.3,.5,11,150,1,.12,8,land,body([](auto& b) { b.ears=.21; b.tail=.9; b.horns=.4; b.band=30; b.off=1.1; }),-1,{P::Weapon,P::Stance},{P::Scent},Gaze::Aside},
        {"mole",.1,.14,.04,1,2,.002,.8,50,land,body([](auto& b) { b.eyes=0; b.teeth=.004; b.arms=.02; b.band=1; }),0,{P::Weapon,P::Voice,P::Scent},{P::Scent,P::Touch},Gaze::Nose}};
    const std::vector<Beast> fresh{
        {"macaque",7,.55,.12,8,50,.05,.7,3,land,body([](auto& b) { b.arms=.35; b.grips=true; b.teeth=.02; b.tail=.2; b.band=40; }),1,{P::Face,P::Weapon,P::Voice},{P::Face,P::Touch,P::Voice},Gaze::Ahead},
        {"sheep",50,1.1,.24,14,45,1,.15,3,open,body([](auto& b) { b.ears=.11; b.horns=.3; b.tail=.1; b.band=30; b.off=1.1; }),1,{P::Weapon,P::Stance},{P::Scent,P::Voice},Gaze::Aside},
        {"rat",.3,.22,.045,3,3,.001,.6,1,land,body([](auto& b) { b.ears=.02; b.tail=.18; b.teeth=.005; b.band=20; b.off=.9; }),-1,{P::Weapon,P::Voice,P::Stance},{P::Scent,P::Touch},Gaze::Aside},
        {"lion",170,1.9,.35,16,0,150,1,6,hot,body([](auto& b) { b.ears=.1; b.tail=.8; b.teeth=.07; b.ruff=.3; b.band=8; b.off=.25; }),1,{P::Weapon,P::Voice,P::Face,P::Ruff},{P::Touch,P::Scent},Gaze::Ahead},
        {"crow",.5,.45,.07,14,2,.005,.8,5,land,body([](auto& b) { b.soft=false; b.tail=.17; b.wings=.42; b.crest=.02; b.band=30; b.off=1.; }),0,{P::Voice,P::Wings,P::Crest},{P::Voice},Gaze::Aside,false,true},
        {"cobra",1.5,.6,.04,1.5,3,.1,1,200,hot,body([](auto& b) { b.warm=b.soft=false; b.ruff=.07; b.teeth=.007; b.band=1; b.off=1.; }),0,{P::Ruff},{P::Scent,P::Touch},Gaze::Aside},
        {"octopus",3,.7,.1,1.5,40,.1,.8,30,sea,body([](auto& b) { b.warm=false; b.paint=.9; b.arms=.5; b.grips=true; b.voice=false; b.band=1; b.off=1.3; }),0,{P::Colour,P::Stance},{P::Touch,P::Scent,P::Colour},Gaze::Aside},
        {"honeybee",1e-4,.013,.0035,7,.02,1e-5,.8,.03,land,body([](auto& b) { b.warm=b.soft=false; b.teeth=.0008; b.feelers=.004; b.grips=true; b.wings=.009; b.band=30000; b.off=1.2; }),0,{P::Weapon,P::Scent},{P::Scent,P::Touch,P::Feelers},Gaze::Aside,true,true},
        {"frilled",.6,.5,.06,5,3,.001,.8,30,hot,body([](auto& b) { b.warm=b.soft=false; b.ruff=.13; b.tail=.35; b.teeth=.006; b.voice=false; b.band=2; b.off=1.; }),0,{P::Ruff},{P::Ruff,P::Colour,P::Stance},Gaze::Aside},
        {"sea lion",150,1.9,.25,7,900,.5,1,3,open,body([](auto& b) { b.ears=.03; b.teeth=.03; b.feelers=.12; b.band=60; b.off=.6; }),-1,{P::Voice,P::Weapon},{P::Voice,P::Scent},Gaze::Ahead},
        {"hyena",55,1.2,.28,14,170,40,.8,5,hot,body([](auto& b) { b.ears=.1; b.tail=.25; b.teeth=.035; b.crest=.12; b.band=40; b.off=.35; }),1,{P::Weapon,P::Voice,P::Crest,P::Face,P::Tail},{P::Scent},Gaze::Ahead},
        {"owl",.5,.38,.07,8,0,.03,1,600,land,body([](auto& b) { b.soft=false; b.wings=.45; b.tail=.15; b.band=2; b.off=.25; }),0,{P::Wings,P::Voice},{P::Voice},Gaze::Ahead,false,true},
        {"cockatoo",.8,.48,.08,14,4,.01,.7,3,land,body([](auto& b) { b.soft=false; b.wings=.45; b.tail=.17; b.crest=.13; b.band=60; b.off=1.; }),0,{P::Crest,P::Wings,P::Voice},{P::Voice,P::Crest},Gaze::Aside,false,true},
        {"knifefish",.1,.3,.03,.5,5,.001,.8,2,sea,body([](auto& b) { b.warm=b.soft=false; b.field=1; b.tail=.1; b.voice=false; b.band=4; b.off=1.2; }),0,{P::Current},{P::Current},Gaze::Aside},
        {"lobster",.8,.35,.06,1,20,.01,.6,10,sea,body([](auto& b) { b.warm=b.soft=false; b.claws=.14; b.feelers=.3; b.grips=true; b.shell=.3; b.stalks=true; b.voice=false; b.band=1; }),0,{P::Weapon},{P::Scent,P::Touch,P::Feelers},Gaze::Stalks}};
    const auto a=judge(set);
    CHECK(a.face>=a.faces-1 && a.anger>=11 && a.greet>=11 && a.gaze>=13);
    const auto f=judge(fresh); CHECK(f.face>=f.faces-1 && f.anger>=12 && f.greet>=10 && f.gaze>=14);      // as it came out the first time
    return failed!=0;
}
