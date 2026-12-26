// The reckoning of who comes to think (src/Thought.h) against beasts of the Earth, and on made-up planets. Masses and brains are textbook means of grown animals; what each eats and how it holds is
// marked by hand here, so a brain guessed within a factor of 1.6 says that the two marks explain much, not that nothing is left to explain. Sources: docs/thought.md.
#include "../src/Bestiary.h"
#include "../src/Flesh.h"
#include <cstdio>
#include <cstring>
#include <map>
using namespace aiverse::genesis; using namespace thought;

struct Beast { const char* name; double kg, brainKg; Realm realm; double meat; int tips; double grip, trees; Pack pack; };
static constexpr Beast beasts[]{{"mouse",.03,.0004,Realm::ground,.2,4,.3,.3,Pack::loose},{"rat",.3,.0018,Realm::ground,.2,4,.35,.3,Pack::loose},{"rabbit",3,.0091,Realm::ground,0,4,.05,.3,Pack::loose},{"capybara",48,.0755,Realm::ground,0,4,.05,.5,Pack::loose},{"ferret",.8,.0054,Realm::ground,1,4,.15,.5,Pack::loose},{"cat",3.5,.035,Realm::ground,1,4,.15,.3,Pack::loose},
    {"raccoon",6.2,.039,Realm::ground,.4,5,.5,.5,Pack::loose},{"dog",25,.085,Realm::ground,.8,4,.1,.3,Pack::loose},{"pig",100,.064,Realm::ground,.1,2,.15,.5,Pack::loose},{"kudu",220,.307,Realm::ground,0,2,0,.3,Pack::loose},{"giraffe",470,.537,Realm::ground,0,2,.05,.3,Pack::loose},{"elephant",4000,4.6,Realm::ground,0,1,.6,.3,Pack::loose},
    {"marmoset",.36,.0078,Realm::crowns,.2,5,.7,1,Pack::close},{"capuchin",3,.052,Realm::crowns,.2,5,.95,1,Pack::close},{"macaque",4.5,.087,Realm::crowns,.05,5,.95,.5,Pack::close},{"baboon",12,.151,Realm::ground,.05,5,.95,.2,Pack::close},{"orangutan",55,.37,Realm::crowns,0,5,1,1,Pack::close},{"gorilla",125,.486,Realm::ground,0,5,.95,1,Pack::close},{"chimpanzee",45,.39,Realm::crowns,.05,5,1,.8,Pack::close},
    {"raven",1.2,.0141,Realm::air,.5,2,.5,.3,Pack::closest},{"macaw",1.0,.0207,Realm::air,0,2,.6,1,Pack::closest},{"pigeon",.35,.0022,Realm::air,0,2,.1,.3,Pack::closest},{"chicken",2.5,.0029,Realm::ground,.1,2,.1,.5,Pack::closest}};

static int bad=0; static void check(bool ok, const char* what) { if (!ok) { ++bad; std::printf("wrong: %s\n",what); } }
static Place where(double trees) { Place p; p.trees=trees; p.lean=.2+.3*(1-trees); return p; }
static Wit seen(const Kind& k, const Place& p, double grip, Pack pack) { const double A=pays(k,p,hard(k,p,grip),grip); return wit(k,p,kPurse*A/(1+A),grip,pack); }

int main() {
    double sum=0, spread=0, mean=0; std::map<std::string,Wit> of; std::vector<double> logs;
    for (const auto& b:beasts) { const auto p=where(b.trees); Kind k; k.mass=b.kg; k.life.warm=1; k.realm=b.realm; k.meat=b.meat; k.eyes=2; k.limbs.assign(4,soma::Limb{0,true,0,0,0,b.tips,false}); if (!std::strcmp(b.name,"elephant")) k.limbs.push_back({9,false,0,0,0,2,true});
        const auto w=seen(k,p,b.grip,b.pack); of[b.name]=w; const double real=brainW(b.brainKg,1)/rest(k,p), off=std::log(w.share/real); sum+=off*off; logs.push_back(std::log(real)); std::printf("%-10s brain %.4f kg, measured %.4f; finds lost %.2f\n",b.name,w.brainKg,b.brainKg,w.lost); check(w.lost>kGather,b.name); }
    for (double l:logs) mean+=l/double(logs.size()); for (double l:logs) spread+=(l-mean)*(l-mean); const double off=std::exp(std::sqrt(sum/double(logs.size()))), wide=std::exp(std::sqrt(spread/double(logs.size()))); std::printf("off by %.2f, beasts differ by %.2f\n",off,wide); check(off<1.6 && off<wide*.8,"the share of the brain is explained");
    // None of these had a say in the numbers of the brain.
    { const auto p=where(.25); Kind k; k.eyes=2; k.mass=3; k.meat=1; k.realm=Realm::bed; for (int i=0;i<8;++i) k.limbs.push_back({i,i<4,0,0,0,1,true}); const auto w=seen(k,p,.9,Pack::close); std::printf("octopus: finds lost %.2f, %.1f years\n",w.lost,w.spanY); check(w.lost>.95,"an octopus lives too short a life, and alone"); }
    { const auto p=where(.25); Kind k; k.eyes=2; k.mass=150; k.meat=1; k.realm=Realm::open; k.life.warm=1; const auto w=seen(k,p,0,Pack::loose); check(w.lost>.99,"a dolphin has nothing to hold with"); }
    { const auto p=where(.25); Kind k; k.eyes=2; k.mass=40; k.meat=.1; k.realm=Realm::ground; k.life.warm=1; k.limbs.assign(4,soma::Limb{0,true,0,0,0,5,false}); const auto w=seen(k,p,1,Pack::close); std::printf("walking ape: finds lost %.2f\n",w.lost); check(w.lost<kGather,"an ape on two legs in open land passes"); Kind paws=k; paws.limbs.assign(4,soma::Limb{0,true,0,0,0,1,false}); check(hold(paws)<.2,"hooves hold nothing"); Place heavy=p; heavy.G=2.5; check(empty(k,heavy)==0,"nobody rises on two legs under 2.5 g"); }
    // The tree of the bodies that a planet chose (Descent.h): a kind names its forebear by its number there, not by its place in the list.
    { const biome::Planet earth; descent::Descent d(descent::world(earth.env),9); d.run(20000); const auto t=descent::tree(d,9); const auto m=find(t,place(earth,1.2)); bool kin=!m.line.empty(); for (std::size_t i=0;i<m.line.size();++i) kin&=t.kinds[std::size_t(m.line[i])].parent==(i ? t.kinds[std::size_t(m.line[i-1])].number : -1); check(kin,"the line runs from forebear to child up to the first animal"); check(!m.why.empty(),"and says why"); }
    { Kind k; k.mass=100; k.realm=Realm::ground; k.life.restW=100; k.limbs={{0,true,1,1,1e4,6,false},{1,true,1,1,1e4,6,false},{2,false,1,1,0,6,false}}; check(hold(k)==0,"who walks on two holds nothing with its legs, nor with a limb without strength"); k.limbs[2].grip=1e3; check(hold(k)==1 && empty(k,where(.25))==1,"a free strong one is a hand"); }
    { Kind k; k.mass=1.4e4; k.realm=Realm::bed; k.eyes=8; k.life.restW=80; k.life.bodyC=15; k.life.spanY=13; k.life.matureY=11; k.life.diet={0,.6,.4}; k.limbs.assign(7,soma::Limb{0,false,5,5,5e4,6,true}); const auto w=seen(k,where(.25),1,Pack::close); check(w.lost>kGather,"a cold grazer of fourteen tonnes does not think"); }
    // Planets: rare where the air is ours, nobody where it is thin; the same numbers give the same answer.
    const auto many=[](biome::Planet P, int n) { int k=0; for (int s=1;s<=n;++s) { const auto d=thought::descent(P,std::uint64_t(s),1.2,4.6); k+=d.mind.present; if (d.mind.why.empty() || (d.mind.present && (d.mind.line.empty() || d.mind.line.back()!=d.mind.kind))) return -1; } return k; };
    biome::Planet P; const int ours=many(P,200); P.env.oxygen_permille=100; const int thin=many(P,100); std::printf("who think: %d of 200 like the Earth, %d of 100 with thin air\n",ours,thin); check(ours>0 && ours<60,"minds are rare, not absent"); check(thin==0,"no minds in thin air");
    { int alive=0, same=0, empty_=0; for (int s=1;s<=140;++s) { bestiary::Input in; in.seed=std::uint64_t(s); in.who="test"; in.upright=in.strange=in.lineage=true; in.planet.env.rain_mm=2000; in.planet.env.gravity_mg=700; const auto d=thought::descent(in.planet,in.seed,in.airKg,in.ageGyr); const auto a=bestiary::kindredFor(in), b=bestiary::kindredFor(in); if (!d.mind.present) { empty_+=a.empty(); continue; } ++alive; same+=a.size()==4 && b.size()==4 && a[0].massKg==b[0].massKg && std::fabs(a[0].massKg-d.massKg)<1e-6*d.massKg && a[0].why.size()>4; if (d.alike!=(a[0].genome.face.kin==creature::hominid::Upright)) --same; }
        std::printf("peoples: %d, of the size and build of their branch: %d, planets with nobody: %d\n",alive,same,empty_); check(alive>0 && same==alive && alive+empty_==140,"a people takes after its branch"); }
    std::printf(bad ? "%d wrong\n" : "all right\n",bad); return bad ? 1 : 0;
}
