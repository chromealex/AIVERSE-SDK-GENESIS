// Bodies that grow from genes and are chosen by their planet (src/Embryo.h, Descent.h, Flesh.h). Nothing here asks for a leg or a wing; it asks that matter adds up,
// that the same seed gives the same creatures, that all are kin, and that sizes, numbers and costs of what came out run as they do in living nature.
#include "Flesh.h"
#include "Pasture.h"
#include <chrono>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>

using namespace aiverse::genesis;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

namespace {
constexpr std::uint64_t kGolden=0x2fa73f9b8a047a26ull;
std::uint64_t mark(const descent::Descent& d) { std::uint64_t h=1469598103934665603ull; for (const auto& k:d.living) { for (const auto g:k.genome.g) { h^=std::uint8_t(g); h*=1099511628211ull; } h^=std::uint64_t(k.number); h*=1099511628211ull; h^=std::uint64_t(k.place); h*=1099511628211ull; } return h; }

struct Slope { double n=0, x=0, y=0, xx=0, xy=0; void add(double a, double b) { ++n; x+=a; y+=b; xx+=a*a; xy+=a*b; } double get() const { return (n*xy-x*y)/(n*xx-x*x); } };

void genes() {
    embryo::Dice dice(3); embryo::Genome g; for (auto& v:g.g) v=std::int8_t(dice.pick(255)-127); embryo::Genome back; CHECK(embryo::read(embryo::text(g),back) && back==g); CHECK(!embryo::read("12",back));
    // Symmetry follows from the slopes: without back and belly a ring, with them pairs.
    auto small=std::make_unique<embryo::Small>(); int rings=0, pairs=0;
    for (int i=0;i<4000;++i) { for (auto& v:g.g) v=std::int8_t(dice.pick(255)-127); g.g[embryo::gSide]=0; if (i%2) g.g[embryo::gBelly]=-1; const embryo::Whole w(g); embryo::grow(g,w,*small); CHECK(small->kg>w.kg*.999 && small->kg<w.kg*50); if (!small->limbCount) continue; if (i%2) { rings+=small->fold>1; continue; }
        if (w.belly<.02) continue; double x=0; for (int k=0;k<small->limbCount;++k) { const auto& l=small->limbs[std::size_t(k)]; pairs+=l.twin>=0; x+=small->bits[std::size_t(l.first+l.links-1)].b.x; } CHECK(std::fabs(x)<1e-6*small->limbCount*small->L*10); }
    CHECK(rings>200 && pairs>1000); }

void insides() {
    // The pump follows from the flow, its pressure and what a beat of muscle gives; measured hearts of mammals, .00588 M^.983 kg, were not used for it.
    using embryo::power; for (double M:{.03,.3,3.,30.,300.}) { const double watt=116*power(M,.79)*20.1/60, heart=viscera::pump(watt,M,1), seen=.00588*power(M,.983); std::cout<<"heart of "<<M<<" kg: "<<heart*1000<<" g, measured "<<seen*1000<<" g\n"; CHECK(heart/seen>.7 && heart/seen<1.4); }
    CHECK(viscera::lifts(2,20,1)<viscera::lifts(2,10,1) && viscera::lifts(-1,10,1)==1);       // a high head costs blood, the more the heavier the planet
    CHECK(viscera::digesting(.15)==0 || std::fabs(viscera::digesting(.15))<1e-9); CHECK(viscera::digesting(.29)>.2 && viscera::digesting(.29)<.3);       // a usual gut is already in what a body burns at rest, twice that costs a quarter more
    // Nothing in a trunk lies idle: with less gut there is more muscle.
    { embryo::Genome g; g.g[embryo::gClock]=60; auto o=std::make_unique<embryo::Small>(); const auto lean=[&](int gut) { g.g[embryo::gGut]=std::int8_t(gut); embryo::grow(g,embryo::Whole(g),*o); double kg=0; for (int i=0;i<o->n;++i) kg+=o->bits[std::size_t(i)].muscleKg; return kg/o->kg; }; CHECK(lean(-127)>lean(127)+.1); }
    // A trunk is thick where something lies in it: with the breath in front and the gut behind, the part between them is a waist.
    embryo::Genome g; g.g[embryo::gClock]=127; g.g[embryo::gBreath]=100; g.g[embryo::gLung]=127; auto o=std::make_unique<embryo::Small>(); embryo::grow(g,embryo::Whole(g),*o); const auto thick=[&](int i) { const auto& b=o->bits[std::size_t(i)]; return b.w*b.h; };
    CHECK(o->trunk>8); for (int i=2;i<o->trunk;++i) CHECK(std::fabs(thick(i)/thick(1)-1)<1e-9);
    g.g[std::size_t(embryo::direct(embryo::rAlong,embryo::dGirth))]=127; g.g[std::size_t(embryo::direct(embryo::rAlong,embryo::dSink))]=-127; embryo::grow(g,embryo::Whole(g),*o); const int S=o->trunk; double least=1e9; int waist=0; for (int i=1;i<S;++i) if (thick(i)<least) { least=thick(i); waist=i; } CHECK(waist>1 && waist<S-2 && thick(S-1)>1.5*least && thick(1)>1.2*least); }

void planets() {
    Slope field, crowd, price; double top=0; int walkers=0, planetsWithLegs=0, crawlers=0, hunters=0; std::set<int> feet;
    for (const int seed:{1,5,7,10}) {      // planets where life has left the sea by then; on others it takes longer
        const bodyplan::Environment e; const auto began=std::chrono::steady_clock::now(); descent::Descent d(descent::world(e),std::uint64_t(seed)); d.run(100000); top=std::max(top,std::chrono::duration<double>(std::chrono::steady_clock::now()-began).count()); CHECK(d.living.size()>=12); int legs=0;
        for (const auto& k:d.living) { const auto& t=k.trait; const double m=dmath::log(t.kg); CHECK(k.many>=0 && k.many<1e12 && t.needW>0 && std::isfinite(k.worth) && std::isfinite(t.best) && std::isfinite(t.run) && std::isfinite(k.hunt)); if (k.worth>-1) { field.add(m,dmath::log(t.needW)); crowd.add(m,dmath::log(std::max(k.many,1e-30))); } hunters+=k.diet[descent::flesh]>.5; if (d.world.places[std::size_t(k.place)].realm!=soma::Realm::ground) continue; crawlers+=!t.stands; if (t.stands) { ++legs; feet.insert(t.feet); price.add(m,dmath::log(t.cost)); } }
        walkers+=legs; planetsWithLegs+=legs>0;
        // A tree from no more first kinds than history begins with, forebears older than their children.
        const auto tree=descent::tree(d,std::uint64_t(seed)); std::map<int,const soma::Kind*> by; for (const auto& k:tree.kinds) by[k.number]=&k; int roots=0; std::size_t alive=0; for (const auto& k:tree.kinds) { alive+=k.alive; if (k.parent<0) { ++roots; continue; } CHECK(by.count(k.parent) && by[k.parent]->number<k.number && by[k.parent]->bornMy<=k.bornMy); embryo::Genome g; CHECK(embryo::read(k.genome,g)); } CHECK(roots>=1 && roots<=descent::kPlans && alive==d.living.size());
        // Every body of it is whole, and stands on the ground and not in it.
        for (const auto& k:tree.kinds) { const auto b=descent::body(d,k.number); const auto w=soma::wrong(b); if (!w.empty()) throw std::runtime_error("kind "+std::to_string(k.number)+": "+w); CHECK(std::fabs(b.mass/k.mass-1)<1e-9); for (const auto& r:b.rods) CHECK(std::min(r.a.y,r.b.y)>=-1e-9); double pull=0, has=0; for (const auto& m:b.muscles) pull+=m.kg; for (const auto& r:b.rods) has+=r.kg[soma::muscle]; CHECK(pull<=has*1.001); } }
    std::cout<<"energy M^"<<field.get()<<", numbers M^"<<crowd.get()<<", cost of a step M^"<<price.get()<<", on legs "<<walkers<<" kinds of "<<planetsWithLegs<<" planets, on bellies "<<crawlers<<", hunters "<<hunters<<", slowest "<<top<<" s\n";
    CHECK(field.get()>.65 && field.get()<1);           // Kleiber .75; here steeper, since most of the large keep themselves warm and most of the small do not
    CHECK(crowd.get()<-.5 && crowd.get()>-1.6);        // Damuth 1981: -.75 on land; nobody told it so. A young planet starts steeper, at -1.4; by 600 000 children it is -1.1
    CHECK(planetsWithLegs>=1 && crawlers>0 && hunters>0); }

void same() {
    const bodyplan::Environment e; descent::Descent a(descent::world(e),7), b(descent::world(e),7), c(descent::world(e),8); a.run(6000); b.run(6000); c.run(6000); CHECK(mark(a)==mark(b) && mark(a)!=mark(c)); std::cout<<"seed 7: "<<std::hex<<mark(a)<<std::dec<<'\n'; CHECK(mark(a)==kGolden);       // the same creatures on every machine
    // Years go by tries of a line, not by tries of the planet: the more kinds, the more children a year.
    descent::Descent d(descent::world(e),7); d.until(10); CHECK(d.ageMy>=10 && d.ageMy<10+1/descent::kPace && d.tries>long(10*descent::kPace) && d.tries<=long(10*descent::kPace*descent::Descent::kMost)); for (const auto& k:d.living) CHECK(k.born<=d.ageMy); }

void history() {
    // A history that was kept goes on from where it was: the same kinds in the same places, and by the seed the same or another way from there.
    const auto w=descent::world(bodyplan::Environment{}); descent::Descent d(w,7); d.run(12000); const auto text=d.kept(); descent::Descent a(w,text,1), b(w,text,1), c(w,text,2); CHECK(a.ageMy==d.ageMy); std::map<int,std::string> was; for (const auto& k:d.living) was[k.number]=embryo::text(k.genome);
    CHECK(a.living.size()*10>=d.living.size()*8); for (const auto& k:a.living) CHECK(was.at(k.number)==embryo::text(k.genome)); a.run(3000); b.run(3000); c.run(3000); CHECK(mark(a)==mark(b) && mark(a)!=mark(c)); const auto tree=descent::tree(a); for (const auto& k:tree.kinds) CHECK(k.parent<k.number);
    for (const std::string& bad:{std::string("descent 1"),std::string("other"),text.substr(0,text.size()/2)}) { bool refused=false; try { descent::Descent x(w,bad,1); } catch (const std::invalid_argument&) { refused=true; } CHECK(refused); } }

// A stump with a bone in it holds no grass, fingers do, and so does a soft arm long enough to wind round it.
void grips() {
    static descent::Small o; o.bits[0]={}; o.bits[0].w=o.bits[0].h=.02; embryo::Limb l{}; l.first=0; l.links=1; l.ends=0; l.length=.3; o.bits[0].q=.1; CHECK(descent::detail::grips(o,l)==0); l.ends=3; CHECK(descent::detail::grips(o,l)==1); l.ends=0; o.bits[0].q=0; CHECK(descent::detail::grips(o,l)==1); l.length=.04; CHECK(descent::detail::grips(o,l)<.3);
}
// Of four feet one can be lifted while the weight lies between the others; of two in one line, one before and one behind, none can. Every bit of height opens the view through grass, and nothing jumps at its tips.
void steps() {
    using descent::detail::Foot; Foot f[4]; f[0].at={-1,0,-2}; f[1].at={1,0,-2}; f[2].at={-1,0,2}; f[3].at={1,0,2}; const auto out=[&](int n, int up, double x, double z) { return descent::detail::outside(f,n,up,{x,0,z}); };
    CHECK(out(4,0,.2,.5)==0 && std::fabs(out(2,0,0,-2)-1)<1e-9 && out(4,0,-.5,-1.5)>1); f[1].at={-1,0,2}; CHECK(out(2,0,-1,0)>1.99);
    descent::Trait t; t.veil=.5; t.clear=.4; double was=0; for (int i=0;i<20;++i) { const double now=descent::shows(t,.05*i,.1); CHECK(now>was); was=now; } CHECK(std::fabs(descent::shows(t,.4999,.1)/descent::shows(t,.5001,.1)-1)<.01);
}
// A mite opens no nut and a squirrel does; a hazelnut asks for as much force as was measured.
void shells() {
    const auto heaviest=[](double kg, double bite) { return descent::nuts(kg,bite); }; CHECK(std::fabs(heaviest(1,480)-3.4e-3)<1e-9 && heaviest(1e-7,480)<=1e-7); CHECK(heaviest(1,50)>5e-5 && heaviest(1,35)<8e-5);       // a sunflower's of .06 g breaks at 35 to 65 N
    CHECK(descent::opens(heaviest(1e-7,.01),3e-4)<.01 && descent::opens(3e-4,3e-4)==.5 && descent::opens(heaviest(.5,480),3e-4)>.8);
}
void plans() {
    // What the first kinds are laid out as: the swimmer has two girdles apart from each other and from the head with its two eyes, the crawler more pairs of legs, the ring no left and right.
    auto o=std::make_unique<embryo::Small>(); const auto grown=[&](const embryo::Genome& g) { embryo::grow(g,embryo::Whole(g),*o); }; grown(descent::founder(0)); CHECK(o->limbCount==0 && o->eyeCount==0);
    auto g=descent::founder(1); grown(g); CHECK(o->eyeCount==2 && o->eyes[0].row==0 && o->limbCount==4 && o->limbs[0].twin>=0 && o->limbs[0].row>2 && o->limbs[3].row-o->limbs[0].row>4);
    // An eye on a stalk sits at its end, and both stalks are alike.
    const double before=o->kg; g.g[embryo::gStalk]=90; grown(g); CHECK(o->eyes[0].stalk>=o->trunk && o->eyes[1].stalk>=0 && o->bits[std::size_t(o->eyes[0].stalk)].twin==o->eyes[1].stalk && std::fabs(o->kg/before-1)<1e-9 && o->bits[std::size_t(o->eyes[0].stalk)].L>0);
    grown(descent::founder(2)); CHECK(o->limbCount==8 && o->eyeCount==2); grown(descent::founder(3)); CHECK(o->limbCount==8 && o->limbs[0].row==0 && o->eyes[0].row>0); grown(descent::founder(4)); CHECK(o->fold==5 && !o->eyeCount); }

void gravity() {
    // The same body weighs more on its legs where gravity is stronger.
    bodyplan::Environment e; auto small=std::make_unique<embryo::Small>(); int n=0; for (int seed=1;seed<=6 && !n;++seed) { descent::Descent d(descent::world(e),std::uint64_t(seed)); d.run(100000); auto heavy=d.world; heavy.g*=2; for (const auto& k:d.living) if (k.trait.stands && !descent::wet(d.world.places[std::size_t(k.place)].realm)) { const embryo::Whole w(k.genome); embryo::grow(k.genome,w,*small); const auto t=descent::judge(heavy,heavy.places[std::size_t(k.place)],*small,w); CHECK(std::fabs(t.load/k.trait.load-2)<1e-6); ++n; } } CHECK(n>0); }      // not every planet has somebody on legs: the first of six that has
}

void camps() {
    // Young that fit in the body are borne in it. Of those that do not, the food is fetched, and the farther it is the more a load is worth: a gut does near by, hands far away.
    descent::Trait t; t.kg=60; t.cost=2; t.go=.8; t.legs=30; t.crop=1; t.maw=.3; t.stands=true; t.young=.5; t.atOnce=1; const double J=3e6; CHECK(descent::rears(t,60,J,300,.4,true).way==0);
    t.young=30; t.atOnce=3; t.legs=20; const auto near=descent::rears(t,60,J,20,.4,true); CHECK(near.way>=3); auto handy=t; handy.holds=15; const double far=20000; const auto bare=descent::rears(t,60,J,far,.4,true), full=descent::rears(handy,60,J,far,.4,true);
    CHECK(bare.way==4 && full.way==5 && full.W<bare.W && bare.W>near.W); CHECK(descent::rears(handy,60,J,far,.4,false).way==3);      // grass comes only in the gut
}

void crowns() {
    // A branch bears less near its tip and where gravity is stronger; a foot that closes brings one nearer the leaves than a paw that only stands.
    CHECK(climb::bears(5*9.81)>climb::bears(.5*9.81) && climb::bears(5*9.81*2)>climb::bears(5*9.81)); CHECK(climb::broad(.15)>climb::bears(5*9.81));
    CHECK(climb::holds(10,3,false,.01,.3)>climb::holds(10,0,false,.01,.3)); CHECK(climb::holds(10,0,false,.001,.3)>climb::holds(10,0,false,.03,.3));      // a hoof is no claw
    CHECK(climb::kills(.1,climb::lands(8,9.81,.6,3600))>.1 && climb::kills(.0076,climb::lands(8,9.81,.05,100))<.1);      // an ape and a mouse out of the same tree
    CHECK(climb::follows(2,.5)<climb::follows(.5,.5) && climb::follows(2,0)==1);
    // Somebody lives up there, though nobody told them to, and holds on.
    int kinds=0, planets=0; for (int seed=1;seed<=2;++seed) { descent::Descent d(descent::world(bodyplan::Environment{}),std::uint64_t(seed)); d.run(100000); int n=0; for (const auto& k:d.living) if (d.world.places[std::size_t(k.place)].realm==soma::Realm::crowns) { ++n; if (k.worth>-1) CHECK(k.trait.climbs>0 && k.trait.perch>0); } kinds+=n; planets+=n>0; } std::cout<<"in the crowns "<<kinds<<" kinds of "<<planets<<" planets\n"; CHECK(kinds>0); }

void pasture() {
    // Plants of the planet instead of the given ones: the same land, crowns only where a wood closes, and nothing eaten that did not grow.
    const bodyplan::Environment e; const auto given=descent::world(e); verdure::World w; w.places.resize(2); w.places[0].C=24; w.places[0].rain=2400; w.places[1].C=8; w.places[1].rain=600; std::vector<fodder::Belt> b(2); b[0].share=.1; b[0].forest=.6; b[0].tallM=20; b[0].at[3]={.3,.3,.02,.01}; b[0].at[1]={.1,.1,0,0}; b[1].share=.1; b[1].tallM=.5; b[1].at[1]={.2,.4,.01,0};
    const auto own=descent::pasture(e,w,b); double was=0, land=0, wood=0, eaten=0, grown=0; for (const auto& p:given.places) if (p.realm==soma::Realm::ground) was+=p.share; for (const auto& p:own.places) { if (p.realm==soma::Realm::ground) land+=p.share; if (p.realm==soma::Realm::crowns) { wood+=p.share; CHECK(p.belt==0 && p.tall==20 && p.gives[descent::leaves]>0); } if (p.realm==soma::Realm::ground || p.realm==soma::Realm::crowns) for (double g:p.gives) eaten+=g*p.share; } for (const auto& q:b) for (const auto& r:q.at) grown+=(r.leafYear*fodder::kLeafJ+r.seedYear*fodder::kSeedJ+r.fruitYear*fodder::kFruitJ)/3.156e7*land/2;
    CHECK(std::fabs(land/was-1)<.15 && std::fabs(wood/land-.3)<.02 && eaten>0 && eaten<grown); }

int main() { try { genes(); insides(); pasture(); same(); camps(); history(); plans(); grips(); steps(); shells(); crowns(); planets(); gravity(); std::cout<<"descent ok\n"; return 0; } catch (const std::exception& e) { std::cerr<<"FAILED: "<<e.what()<<'\n'; return 1; } }
