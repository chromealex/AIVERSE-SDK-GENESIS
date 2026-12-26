// Joints for limbs that grew straight (src/SkeletonLimbs.h), tried on kinds that came out of the selection and on one body built by hand.
#include "../src/Flesh.h"
#include "../src/SkeletonHead.h"
#include "../src/SkeletonJaw.h"
#include "../src/SkeletonLimbs.h"
#include "../src/SkeletonTrunk.h"
#include <iostream>
#include <map>
#include <string>
using namespace aiverse::genesis;
#define CHECK(x) do { if (!(x)) { std::cerr<<"FAILED: " #x "\n"; return 1; } } while (0)

static bool same(double a, double b, double eps=1e-9) { return std::fabs(a-b)<=eps*std::max({1e-30,std::fabs(a),std::fabs(b)}); }

/// A box of a trunk on two pairs of straight legs, `k` times as long as a metre.
static soma::Body table(double k, double shell) {
    soma::Body b; const auto rod=[&](int parent, int chain, soma::V a, soma::V e, double r, double muscle, int twin) { soma::Rod q; q.parent=parent; q.chain=chain; q.order=chain ? 1 : 0; q.at=chain ? .5 : 0; q.a=a*k; q.b=e*k; q.wideA=q.wideB=q.highA=q.highB=r*k; q.twin=twin; const soma::V way=soma::unit(e-a); q.side=soma::unit(soma::cross(std::fabs(way.y)>.9 ? soma::V{0,0,1} : soma::V{0,1,0},way)); q.up=soma::cross(way,q.side); q.axis=q.side; q.low=-1.1; q.high=1.1; const double kg=1060*soma::kPi*r*r*soma::len(e-a)*k*k*k; q.kg[soma::muscle]=muscle*kg; q.kg[soma::hard]=.12*kg; q.kg[soma::soft]=kg-q.kg[soma::muscle]-q.kg[soma::hard]; q.mass=kg; q.shell=shell; q.hardR=(shell>.5 ? .95 : .4)*r*k; q.hardT=.1*r*k; q.strong=1.5e8; q.stiff=1.5e10; q.centre=(q.a+q.b)*.5; b.mass+=kg; b.rods.push_back(q); b.coats.push_back({}); };
    rod(-1,0,{0,.8,.6},{0,.8,-.6},.18,.4,-1); int c=0; for (double z:{.45,-.45}) for (double x:{-.12,.12}) { ++c; rod(0,c,{x,.7,z},{x,0,z},.05,.6,x<0 ? c+1 : c-1); b.ground.push_back({c,{x*k,0,z*k},1e-3*k*k,0}); } b.mouth.look={0,0,1}; b.length=1.3*k; b.height=k; return b; }
/// How far the knee of the first leg stands off the line from its root to its foot, of that line.
static double bow(const soma::Body& b) { std::vector<soma::V> p; for (const auto& r:b.rods) if (r.chain==1) { if (p.empty()) p.push_back(r.a); p.push_back(r.b); } const auto c=p.back()-p[0]; double o=0; for (const auto& q:p) { const auto d=q-p[0]; o=std::max(o,soma::len(d-c*(soma::dot(d,c)/soma::dot(c,c)))); } return o/soma::len(c); }

int main() {
    // ---- how many
    CHECK(skeleton::links(skeleton::Hold::bone,.8,.05)==2); CHECK(skeleton::links(skeleton::Hold::shell,.1,.005)==3); CHECK(skeleton::links(skeleton::Hold::fluid,1,.05)==7 && skeleton::links(skeleton::Hold::fluid,.1,.05)==4);
    // ---- a small one crouches, a heavy one stands on columns
    skeleton::Place earth; earth.g=9.81; earth.fluid=1.2; double last=1; for (double k:{.05,.5,1.5,4.}) { auto b=table(k,0); CHECK(soma::wrong(b).empty()); const auto d=skeleton::jointed(b,earth); CHECK(soma::wrong(b).empty()); CHECK(d.split==4 && d.bowed==4 && b.rods.size()==9); const double h=bow(b); std::cout<<"length "<<1.3*k<<" m, "<<b.mass<<" kg: knee "<<h<<'\n'; CHECK(h<=last+1e-9); last=h; } CHECK(last<.1);
    { auto b=table(1,0); skeleton::jointed(b,earth); CHECK(b.rods[1].b.z<b.rods[1].a.z && b.rods[5].b.z>b.rods[5].a.z); CHECK(b.rods[1].kg[soma::muscle]>1.5*b.rods[2].kg[soma::muscle]); CHECK(b.rods[1].a.y>.7); }       // elbows back, knees ahead; flesh above; the root in the trunk
    { auto b=table(1,0), c=table(1,0); skeleton::Place light=earth; light.g=1.6; auto heavy=earth; heavy.g=25; skeleton::jointed(b,light); skeleton::jointed(c,heavy); CHECK(bow(b)>=bow(c)); }
    { auto b=table(.02,1); skeleton::jointed(b,earth); CHECK(b.rods.size()==13); }
    // ---- soles and teeth against beasts of the Earth
    { const auto horse=skeleton::sole(500*9.81*2.5/4,skeleton::ground(0)); std::cout<<"horse: sole "<<horse.radius<<" m, hoof "<<horse.hoof<<" m\n"; CHECK(horse.radius>.035 && horse.radius<.09 && horse.hoof>.006 && horse.hoof<.02); }
    // ---- the same head for a hunter and for a grazer: temples or cheeks, fangs only past the lips
    { soma::Body b; b.mass=190; soma::Rod head; head.a={0,1,1}; head.b={0,1,1.3}; head.wideA=head.wideB=head.highA=head.highB=.1; b.rods.push_back(head); b.mouth.jaws=2; b.mouth.wide=.1; b.mouth.gape=.13; b.mouth.bite=3500; b.life.spanY=12; b.life.diet[6]=1;
      const auto scene=[](double r) { integument::Form f; integument::Bone h; h.a={0,1,1}; h.b={0,1,1.3}; h.ra=h.rb=r; f.bones.push_back(h); f.mouth.bone=0; return f; };
      auto f=scene(.1); const auto lion=skeleton::headed(f,b); CHECK(lion.temple>lion.cheek && lion.temple>.03 && lion.temple<.09 && lion.jaw>.005 && f.mouth.bites && f.horns.empty() && f.muscles.size()==6 && f.bones[0].rb<f.bones[0].ra);
      auto sabre=b; sabre.mouth.gape=.25; sabre.mouth.bite=9000; f=scene(.1); const auto cat=skeleton::headed(f,sabre); CHECK(cat.fang>.01 && f.horns.size()==2);
      auto horse=b; horse.life.diet={}; horse.life.diet[3]=1; horse.life.spanY=25; f=scene(.1); f.mouth.bites=true; const auto grazer=skeleton::headed(f,horse); CHECK(grazer.cheek>grazer.temple && !f.mouth.bites && f.horns.empty());
      f=scene(.1); f.mouth.ring=true; CHECK(skeleton::headed(f,b).jaw==0 && f.muscles.empty()); }
    { soma::Body lion; lion.mass=190; soma::Rod head; head.wideA=head.highA=.12; lion.rods.push_back(head); lion.mouth.jaws=2; lion.mouth.wide=.12; lion.mouth.gape=.13; lion.mouth.bite=3500; lion.life.spanY=12; lion.life.diet[6]=1; const auto l=skeleton::teeth(lion); std::cout<<"lion: fang "<<l.fang<<" m, radius "<<l.thick<<" m\n"; CHECK(l.kind==skeleton::Bites::holds && l.fang>.04 && l.fang<.08 && l.thick>.006 && l.thick<.015 && !l.shows); auto sabre=lion; sabre.mouth.gape=.2; sabre.mouth.bite=9000; CHECK(skeleton::teeth(sabre).shows);
      auto horse=lion; horse.life.diet={}; horse.life.diet[3]=1; horse.life.spanY=25; horse.mouth.bite=1500; const auto h=skeleton::teeth(horse); std::cout<<"horse: crown "<<h.crown<<" m\n"; CHECK(h.kind==skeleton::Bites::grinds && h.crown>.05 && h.crown<.1 && !h.shows); auto deer=horse; deer.life.diet={}; deer.life.diet[4]=1; CHECK(skeleton::teeth(deer).crown<.5*h.crown); auto worm=lion; worm.mouth.jaws=0; CHECK(skeleton::teeth(worm).kind==skeleton::Bites::none); }
    // ---- a trunk on legs: a head, a thinner neck, a deep chest
    { soma::Body b=table(1,0); b.rods[0].a={0,.8,1.1}; b.rods[0].b={0,.8,-.6}; b.rods[0].kg[soma::organ]=.3*b.rods[0].mass; b.rods[0].kg[soma::soft]-=.3*b.rods[0].mass; b.mouth.at=b.rods[0].a; b.mouth.jaws=2; b.mouth.wide=.2; b.mouth.gape=.15; b.mouth.bite=1500; const double kg=b.mass; const auto o=skeleton::shaped(b,earth); std::cout<<"head "<<o.head<<" neck "<<o.neck<<" chest "<<o.chest<<" belly "<<o.belly<<'\n'; CHECK(soma::wrong(b).empty() && same(b.mass,kg) && o.parts==10 && o.neck>0 && o.neck<.8*o.chest); }
    // ---- on whatever the selection makes
    long bodies=0, split=0, bowed=0, sunk=0, pairs=0, shaped=0; for (int seed=11;seed<15;++seed) { bodyplan::Environment e; if (seed==13) e.gravity_mg=300; if (seed==14) e.ocean_permille=1000; descent::Descent d(descent::world(e),std::uint64_t(seed)); d.run(20000);
        for (const auto& k:d.living) { const auto was=descent::body(d,k); auto b=was; if (!soma::wrong(was).empty()) continue; skeleton::Place at; at.g=d.world.g; at.fluid=descent::wet(d.world.places[std::size_t(k.place)].realm) ? 1025 : d.world.air; shaped+=skeleton::shaped(b,at).parts>0; CHECK(soma::wrong(b).empty()); (void)skeleton::teeth(b); const auto did=skeleton::jointed(b,at); ++bodies; split+=did.split; bowed+=did.bowed; sunk+=did.sunk;
            const auto bad=soma::wrong(b); if (!bad.empty()) std::cerr<<"kind "<<k.number<<" of "<<seed<<": "<<bad<<'\n'; CHECK(bad.empty()); CHECK(b.coats.size()==b.rods.size() && b.ground.size()==was.ground.size() && b.senses.size()==was.senses.size());
            for (int t=0;t<soma::tissueCount;++t) { double x=0, y=0; for (const auto& r:was.rods) x+=r.kg[std::size_t(t)]; for (const auto& r:b.rods) y+=r.kg[std::size_t(t)]; CHECK(same(x,y)); }
            // Feet and ends stay where they were; links count on; a joint begins where the link before it ends; what mirrored still mirrors.
            std::map<int,soma::V> tip; for (const auto& r:was.rods) if (r.order==1) tip[r.chain]=r.b; std::map<int,int> link; std::map<int,soma::V> now; for (std::size_t i=0;i<b.rods.size();++i) { const auto& r=b.rods[i]; if (r.order!=1) continue; CHECK(r.link==link[r.chain]++); now[r.chain]=r.b; if (r.link) CHECK(r.parent==int(i)-1 && soma::len(r.a-b.rods[i-1].b)<1e-9*b.length+1e-15);  } for (const auto& [c,v]:tip) CHECK(soma::len(v-now[c])<1e-9*b.length+1e-15);
            const auto apart=[](const soma::Body& q) { double o=0; for (const auto& r:q.rods) if (r.twin>=0 && r.order==1) { const auto& t=q.rods[std::size_t(r.twin)]; for (int e=0;e<2;++e) { const auto x=e ? r.b : r.a, y=e ? t.b : t.a; o=std::max(o,soma::len({x.x+y.x,x.y-y.y,x.z-y.z})); } } return o; }; if (apart(was)<1e-6*b.length) { ++pairs; CHECK(apart(b)<1e-5*b.length); }
            for (const auto& m:b.muscles) CHECK(std::isfinite(m.fibre) && m.tendon>=-1e-12 && m.kg>0); } }
    std::cout<<bodies<<" bodies: "<<split<<" limbs cut, "<<bowed<<" bent, "<<sunk<<" roots sunk, "<<shaped<<" trunks shaped, "<<pairs<<" bodies mirror themselves\n"; CHECK(pairs>0 && shaped>0 && split>0 && bowed>0);
    std::cout<<"skeleton limbs ok\n"; return 0; }
