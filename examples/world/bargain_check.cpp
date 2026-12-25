// Whether strange beasts can live by what the text says of them: light, heat and food in watts (src/Bargain.h), first against numbers known from the Earth,
// then for every kind of every planet with animals.
//   world_bargain examples/site/alien/systems.json
#include "Made.h"
#include <cstdio>
#include <fstream>
#include <iterator>

namespace A=aiverse::genesis::bargain; using namespace genesis; using namespace genesis::world;
int main(int argc, char** argv) {
    int bad=0; const auto check=[&](bool ok, const char* what, double v) { std::printf("%s %-78s %.4g\n",ok ? "ok  " : "FAIL",what,v); bad+=!ok; }; const auto in=[](double v, double a, double b) { return v>=a && v<=b; };
    const A::Climate earth; const double day=A::light(earth), sun=A::usable(earth), hare=A::spends({3,true},earth), cow=A::spends({500,true},earth), lizard=A::spends({1,false},{1361,5772,750,25});
    check(in(day,160,200),"light on a square metre of the Earth, W (measured: 170 to 188)",day); check(in(sun,.36,.55),"share of sunlight a leaf can use (about .45)",sun); check(in(day*sun*A::kLeaf/day,.01,.02),"of all sunlight a leaf keeps (fields: .01 to .02)",sun*A::kLeaf);
    check(in(hare,15,30),"a hare of 3 kg spends, W",hare); check(in(cow,700,1200),"a cow of 500 kg spends, W",cow); check(in(lizard,.7,1.5),"a lizard of 1 kg spends, W",lizard); check(in(A::gut({500,true}),.7,.76),"of its food a cow has from microbes",A::gut({500,true})); check(in(A::gut({2,true}),.15,.35),"and a rabbit",A::gut({2,true}));
    const A::Climate steppe{1361,5772,750,-5}; const auto mammoth=A::leaves({5000,true},steppe,6); check(mammoth.brings()<.01,"a mammoth would have from six square metres of leaves",mammoth.brings()); check(mammoth.net()<0,"and with the heat they lose",mammoth.net());
    const A::Climate shore{1361,5772,750,24}; const auto slug=A::algae({.002,false},shore,.0012); check(in(slug.brings(),.08,1.),"a slug of 2 g has from algae in its skin",slug.brings()); check(A::freezes({.1,false},steppe),"bare cold-blooded parts freeze on the steppe",1); const A::Climate dim{1361,3100,750,15}; check(A::usable(dim)<.5*sun,"a red star gives a leaf less than half as much",A::usable(dim));
    std::ifstream f(argc>1 ? argv[1] : "examples/site/alien/systems.json"); const std::string all{std::istreambuf_iterator<char>(f),{}}; int leaves=0, skins=0, furs=0, pipes=0, woolly=0, planets=0; double least=1, most=0;
    for (std::size_t at=0;(at=all.find("\"numbers\"",at))!=std::string::npos;) {
        const std::size_t from=all.find('{',at); at+=9; int deep=0; bool text=false; std::size_t to=from; for (;to<all.size();++to) { const char c=all[to]; if (text) { if (c=='\\') ++to; else if (c=='"') text=false; } else if (c=='"') text=true; else if (c=='{' || c=='[') ++deep; else if ((c=='}' || c==']') && !--deep) break; }
        const std::string own=all.substr(from,to-from+1); const planet::Json j(own); made::List l; if (j.word("stage")!="animals" || j.has("cast") || !made::read(j,l.in)) continue; ++planets; l.kinds=made::kinds(l.in);
        for (const auto& s:l.kinds) { const auto& c=s.genome; const bool warm=c.cover==made::C::Cover::fur || c.cover==made::C::Cover::feathers || (c.cover==made::C::Cover::skin && s.massKg>60); const auto air=A::climate(l.in.planet.env,l.in.starK,l.in.airKg,s.airC); woolly+=c.coat>0; skins+=s.gift==6; furs+=s.gift==7;
            if (c.fans) { ++leaves; const auto d=A::leaves({s.massKg,warm},air,c.fans*2*.42*c.fan*c.fan); least=std::min(least,d.net()); most=std::max(most,d.net()); if (d.net()<.10 || warm || c.coat>0) check(false,"a beast wears leaves that do not feed it",d.net()); }
            if (c.pipes) { ++pipes; if (A::breath({s.massKg,warm},air,c.pipes*2*made::C::kPi*std::min(c.pipe*.17,c.trunk*.055)*c.pipe).net()<=0) check(false,"pipes lose more than they save",s.massKg); }
            if ((c.sac>0 || (c.feelers && c.coat<=0)) && !warm && s.airC<3) check(false,"a bare thin part would freeze",s.airC); } }
    std::printf("%d planets: %d kinds with leaves (they give %.0f to %.0f %% of the food), %d with algae in the skin, %d in the fur, %d with pipes, %d woolly\n",planets,leaves,100*least,100*most,skins,furs,pipes,woolly);
    check(leaves>0 && skins>0 && furs>0 && pipes>0 && woolly>0,"every bargain is struck somewhere",leaves); return bad!=0;
}
