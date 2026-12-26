// The wood of a planet in the hands of its people (src/Lumber.h): what the plants there are made of is what poles, boards, beams and living walls are made of.
#include "../src/Lumber.h"
#include "../src/Frames.h"
#include "../src/Later.h"
#include "../src/Verdure.h"
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace aiverse::genesis; using fabric::Kind;
namespace {
void check(bool ok, const char* what) { if (!ok) throw std::runtime_error(what); }
bool near(double a, double b, double part) { return std::fabs(a/b-1)<part; }
fodder::Belt wood(double dense, double hollow=0) { fodder::Belt b; b.trunkM=.4; b.tallM=20; b.forest=.6; b.trunkDense=dense; b.trunkHollow=hollow; b.trunkStiffPa=verdure::stiff(dense); b.trunkStrongPa=verdure::strong(dense); return b; }
nation::Ground home() { nation::Ground g; g.trees=.5; g.treeM=20; g.footM=.4; return g; }
shelter::Place of(const fodder::Belt& b) { auto g=home(); lumber::grown(g,b); return shelter::place(g); }
cells::Hands hands() { cells::Hands h; h.trees=h.plants=true; h.heat=3; h.hotK=1500; h.fire=true; return h; }
poles::Rod trunk(const shelter::Place& p) { const auto h=hands(); shelter::Body b; shelter::Time t; for (const auto& r:poles::rods(h,p,t,poles::tools(h,t,b))) if (r.kind==Kind::Timber) return r; throw std::runtime_error("no pole"); }

void same() {      // wood of 550 kg/m3 by the law of the plants is the timber the houses always had
    const auto p=of(wood(550)); const auto& e=fabric::kPhysics[std::size_t(Kind::Timber)]; const auto q=p.of(Kind::Timber); check(near(q.dense,e.dense,1e-9) && near(q.stiff,e.stiff,.005) && near(q.pull,e.pull,.005) && near(q.leads,e.leads,.005),"wood like ours is ours");
    const auto r=trunk(p); check(near(r.stiff,1e10,.005) && near(r.dense,550,1e-9) && r.wall==0,"a pole is of the same wood");
    nation::Ground g=home(); check(!shelter::place(g).timber && shelter::place(g).walls[std::size_t(Kind::Timber)].dense==1,"nobody has said: as before"); }

void heavy() {
    const auto a=of(wood(250)), b=of(wood(1000)); const auto x=a.of(Kind::Timber), y=b.of(Kind::Timber); check(y.press>3*x.press && y.stiff>3*x.stiff && y.leads>2*x.leads,"heavy wood is strong and cold"); check(near(b.of(Kind::Woven).dense/a.of(Kind::Woven).dense,4,1e-9),"its boughs are of it");
    check(near(a.of(Kind::Fired).press,b.of(Kind::Fired).press,1e-9),"brick knows nothing of wood"); check(near(woods::thickens(a)/woods::thickens(b),4,1e-9),"the same growth makes four times the girth of light wood");
    check(trunk(b).stiff>3*trunk(a).stiff,"and so are the poles"); }

void pipes() {
    const auto p=of(wood(700,.8)); const auto r=trunk(p); check(near(r.wall,.1,1e-9),"a pipe is a pipe"); auto full=r; full.wall=0; check(r.area(.1)<.4*full.area(.1) && r.bends(.1)>.55*full.bends(.1),"most of the stiffness for a third of the weight"); check(r.press<=.067*r.stiff*.2*1.0001,"but it folds"); }

void none() {      // stalks are no timber
    fodder::Belt b=wood(60); b.trunkM=.06; auto g=home(); lumber::grown(g,b); check(g.trees==0 && g.woodDense==0,"what only its water keeps firm is no wood"); b=wood(600); b.trunkM=.02; g=home(); lumber::grown(g,b); check(g.trees==0,"nor is a stalk"); g=home(); lumber::grown(g,wood(600),false); check(g.trees==.5 && g.treeM==20 && g.woodDense==600,"only the wood, not the size"); }

void nearest() { const auto w=verdure::world(biome::Planet{}); for (std::size_t i=0;i<w.places.size();++i) if (w.places[i].ground==verdure::Ground::land) check(lumber::nearest(w.places,w.places[i].C,w.places[i].rain)==int(i),"every land is nearest to itself"); }
}
int main() { try { same(); heavy(); pipes(); none(); nearest(); std::cout<<"lumber: ok\n"; return 0; } catch (const std::exception& e) { std::cerr<<"FAILED: "<<e.what()<<'\n'; return 1; } }
