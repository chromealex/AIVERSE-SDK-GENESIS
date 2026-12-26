// Skeleton.h against bodies that live on Earth, and what has to follow elsewhere.
#include "../src/Salts.h"
#include "../src/SkeletonSoma.h"
#include <cstdio>
#include <cstdlib>
using namespace aiverse::genesis; using namespace aiverse::genesis::skeleton;
static void check(bool ok, const char* what) { if (!ok) { std::fprintf(stderr,"skeleton: %s\n",what); std::exit(1); } }
static double turning(const Place& p, double from=1e-5) { for (double m=from;m<1e5;m*=1.1) if (weigh(likely(m),p).best==Hold::bone) return m; return 1e5; }      // kg at which bone takes over from the shell

int main() {
    const Place land; Place sea; sea.fluid=1025; sea.hunter=1000; Place moon=land; moon.g=.3*kG; Place heavy=land; heavy.g=2*kG;
    // ---- what holds a body up
    { const double a=turning(land), b=turning(sea), c=turning(moon), d=turning(heavy); std::printf("bone from %.3g kg on land, %.3g kg in the sea, %.3g kg at a third of our pull, %.3g kg at twice\n",a,b,c,d);
      check(a>.003 && a<4,"on land a shell pays for beetles and up to a coconut crab, not for a dog"); check(b>15 && b<1000,"in the sea a shell pays for a lobster of twenty kilograms, not for a whale"); check(c>3*a && a>1.5*d,"the weaker the pull, the larger the bodies in a shell"); }
    { const auto s=shelly(likely(70),land); check(s.lies,"nobody of seventy kilograms stands up in a soft skin on Earth"); check(!shelly(likely(.001),land).lies,"a beetle does"); check(shelly(likely(1),sea).lime || shelly(likely(1),sea).watts<=shelly(likely(1),sea,true).watts,"the cheaper of two stuffs is taken"); }
    { const auto horse=bony(likely(500),land), man=bony(likely(70),land); check(horse.core>.015 && horse.core<.040,"a horse's cannon bone is about 25 mm in radius"); check(man.kg>.04*70 && man.kg<.20*70,"a skeleton weighs about a tenth of a body"); check(bony(likely(5000),land).kg/5000>man.kg/70,"the larger the body, the larger the share of bone [Prange 1979]"); }
    { const auto beetle=shelly(likely(.001),land); check(beetle.wall>3e-5 && beetle.wall<3e-4,"a beetle of a gram has a wall of about a tenth of a millimetre"); }
    { const auto s=wet(likely(3),sea), l=wet(likely(3000),land); check(s.can && s.watts<1.25*bony(likely(3),sea).watts,"in the sea an octopus of three kilograms is as good as a fish"); check(!l.can || l.watts>5*bony(likely(3000),land).watts,"no elephant without bones"); check(wet(likely(.005),land).can,"a slug can"); }
    { Place sour=sea; sour.lime=.1; check(shelly(likely(5),sour,true).watts>shelly(likely(5),sea,true).watts,"lime is dearer in a sour sea"); }
    // ---- who eats it
    { Place calm=land, wild=land; calm.hunter=0; wild.hunter=5000; check(bitten(likely(500),land)>.15*.098 && bitten(likely(500),land)<.35*.098 && bitten(likely(5000),land)<.001,"lions kill a quarter of the buffaloes and no elephants"); check(weigh(likely(.001),calm).best!=Hold::shell,"where nobody bites a shell is not worth its price"); check(bitten(likely(500),wild)>3*bitten(likely(500),land),"larger hunters make larger bodies wary"); }
    // ---- stuffs of the planet
    { bodyplan::Environment e; const auto a=salts::look(e,4.5,false), b=salts::look(e,4.5,true); check(std::fabs(a.lime-1)<.15 && std::fabs(a.phosphate-1)<.05 && std::fabs(b.lime-1)<.15 && b.pH>7.9 && b.pH<8.4 && std::fabs(b.phosphate-1)<.05,"the Earth is the measure"); check(salts::cheapest(b).of==salts::Mineral::lime,"our sea builds with lime");
      auto q=e; q.carbon_ppm=100000; const auto sour=salts::look(q,4.5,true); check(sour.pH<7.2 && sour.lime<.7,"carbon dioxide makes lime dear"); q=e; q.ocean_permille=1000; check(salts::look(q,4.5,true).phosphate<.3,"a sea without land is poor in phosphorus"); q=e; q.rain_mm=4000; check(salts::look(q,4.5,false).lime<a.lime && salts::look(q,4.5,false).silica>a.silica,"rain washes lime out"); q=e; q.oxygen_permille=0; check(salts::cheapest(salts::look(q,3,true)).of==salts::Mineral::iron,"iron where there is no oxygen"); }
    // ---- plates and rings
    { const double r=.07; check(slabAt(r,0,2)<.5*slabAt(r,r,2),"plates are short at a joint and long away from it"); check(slabsAlong(.4,r,2)>slabsAlong(.4,r,.2),"a joint that turns more has more plates"); const int lobster=rings(6,1,1.5); check(lobster>=5 && lobster<=9,"a lobster's tail has six rings"); check(rings(6,1,3)>lobster,"who curls up has more"); check(crust(fall(70,1.6,2*kG),.1)>crust(fall(70,1.6,kG),.1),"a heavier fall needs a thicker crust"); }
    // ---- fingers and toes
    { const Hand man; int n[7]{}; for (int i=0;i<100;++i) ++n[fingers(man,70,(i+.5)/100)]; std::printf("a hand like ours: 3 fingers %d, 4 %d, 5 %d, 6 %d of 100\n",n[3],n[4],n[5],n[6]); check(n[4]+n[5]+n[6]>85 && n[5]>=n[4],"a hand like ours has four fingers or five, seldom three"); check(finger(man,5)>.006 && finger(man,5)<.012,"a finger of ours is 8 to 9 mm in radius"); check(finger(man,3)>finger(man,5),"fewer fingers are thicker");
      Hand paw=man; paw.load=3000; paw.reach=.09; paw.cover=.03; check(handWorth(paw,3,150)-handWorth(paw,5,150)>handWorth(man,3,70)-handWorth(man,5,70),"a hand that also bears the body in a crust wants fewer"); check(room(.01,0)==3 || room(.01,0)==2,"three thick fingers at most meet on a needle"); check(room(.008,.035)>=5,"five go round a handle"); }
    { const Body horse=likely(500), man=likely(60); check(toes(pushes(horse,land),horse.leg,ground(0))==1,"one hoof on dry turf"); check(toes(pushes(horse,land),horse.leg,ground(.5))>=2,"two or more where it is soft"); check(toes(pushes(horse,land),horse.leg,ground(1))>=4,"four or more on wet ground"); check(toes(pushes(man,land),man.leg,ground(1))<=toes(pushes(horse,land),horse.leg,ground(1)),"a lighter body needs no more of them"); }
    // ---- a grown body
    { soma::Body b; b.mass=60; b.height=1.5; b.length=1; for (int i=0;i<4;++i) { soma::Rod r; r.parent=i-1; r.a={0,1.2-.3*i,0}; r.b={0,.9-.3*i,0}; r.wideA=r.wideB=r.highA=r.highB=i ? .03 : .15; r.order=i ? 1 : 0; r.chain=i ? 1 : 0; r.link=i ? i-1 : 0; r.hardR=.012; r.hardT=.005; r.strong=1.5e8; r.kg[soma::hard]=1; r.kg[soma::soft]=14; r.mass=15; b.rods.push_back(r); } b.coats.resize(4); b.ground.push_back({3,{0,0,0},.01,0});
      check(holds(b)==Hold::bone && frame(b).legs==1,"bones are seen"); const auto h=hand(b,1,400,.008,.035); check(h.hold==Hold::bone && h.digits>=3 && h.digits<=6 && h.enough,"a hand with fingers"); check(!hand(b,1,40000,.008,.35).enough,"no hand for a load that breaks the bone");
      for (auto& r:b.rods) r.shell=1; check(holds(b)==Hold::shell && hand(b,1,400,.008,.035).digits==2,"a claw in a shell"); check(wrongly(b,land)>3,"sixty kilograms in a shell on land"); for (auto& r:b.rods) { r.hardR=r.hardT=0; r.kg[soma::soft]=15; r.kg[soma::hard]=0; } check(holds(b)==Hold::fluid && hand(b,1,100,.008,.035).digits==0,"a limb that winds"); check(foot(b,1,900,ground(.5)).digits==0,"a sole without toes"); check(hand(b,7,100,.008,.035).digits==0,"no such limb"); }
    std::puts("skeleton: ok"); return 0; }
