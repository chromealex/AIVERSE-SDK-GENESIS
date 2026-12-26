// The cloak of thirty animals of the Earth (src/Cloak.h): bodies and places are given, the cover is not.
#include "../src/Cloak.h"
#include <cstdio>
#include <string>
using namespace aiverse::genesis; using namespace cloak;

struct Known { const char* name; Beast b; Place p; Hide from; const char* cover; };      // cover: the names that are right, one after another
static Hide bare() { return {}; }
static Hide beast() { Hide h; h.hair=.004; h.dense=.01; h.horn=1.5e-5; h.wax=.6; return h; }             // the first beasts and birds had a thin coat already
static Hide bird() { Hide h=beast(); h.branch=.7; return h; }
static Hide reptile() { Hide h; h.horn=3e-5; h.wax=.8; return h; }
static Beast body(double kg, double warm, double run, double rubs, double hunted) { Beast b; b.kg=kg; b.area=.1*std::cbrt(kg*kg); b.length=.45*std::cbrt(kg); b.round=.055*std::cbrt(kg); b.warm=warm; b.bodyC=warm>0 ? 37 : 20; b.restW=(warm>0 ? 3.4 : .12)*std::pow(kg,.75); b.fieldW=(warm>0 ? 2.6 : 2)*b.restW; b.run=run; b.rubs=rubs; b.hunted=hunted; return b; }
static Place land(double C, double dry, double year, double trees, double grass, double snow=0) { Place p; p.C=C; p.dry=dry; p.day=3+5*dry; p.year=year; p.trees=trees; p.grass=grass; p.snow=snow; p.tall=trees>.4 ? 20 : 4; return p; }
static Place water(double C, double depth) { Place p; p.C=C; p.dry=0; p.day=0; p.year=5; p.depth=depth; p.light=std::exp(-depth*.05); p.oxygen=.21; return p; }

static std::vector<Known> earth() {
    std::vector<Known> a; const auto put=[&](const char* n, Beast b, Place p, Hide f, const char* c) { b.seed=std::uint64_t(a.size()+1)*7919; for (const char* q:{"wolf","fox","bear","lion","eagle","rattlesnake","crocodile","penguin"}) if (std::string(n).find(q)!=std::string::npos) b.seeks=1; for (const char* q:{"rain forest snake","frog"}) if (std::string(n).find(q)!=std::string::npos) b.leaves=.9; a.push_back({n,b,p,f,c}); return &a.back(); };
    const Place savanna=land(25,.6,3,.1,.7), jungle=land(26,0,1,.85,.3), wood=land(9,.2,10,.6,.4), tundra=land(-12,.4,16,0,.3,.7), desert=land(24,1,9,0,.05), steppe=land(8,.5,13,0,.8);
    put("mouse",body(.02,1,3,.2,.9),wood,beast(),"fur"); put("wolf",body(40,1,16,0,.05),wood,beast(),"fur"); put("arctic fox",body(4,1,13,0,.3),tundra,beast(),"fur"); put("polar bear",body(400,1,11,0,0),tundra,beast(),"fur")->b.fat=.05;
    put("lion",body(180,1,20,0,.05),savanna,beast(),"fur"); put("antelope",body(50,1,24,0,.8),savanna,beast(),"fur"); put("elephant",body(4500,1,7,0,.05),savanna,beast(),"skin"); put("rhinoceros",body(2000,1,12,0,.05),savanna,beast(),"skin"); put("hippopotamus",body(1500,1,8,0,.05),land(25,.2,3,.2,.6),beast(),"skin slime")->p.shore=.7; a.back().b.fat=.04;
    put("sea otter",body(28,1,3,0,.4),water(11,8),beast(),"fur")->p.shore=1; put("dolphin",body(150,1,10,0,.2),water(18,20),beast(),"skin slime")->b.fat=.03; put("whale",body(30000,1,10,0,.05),water(6,50),beast(),"skin slime")->b.fat=.15; put("mole",body(.09,1,1,.7,.4),wood,beast(),"fur");
    { auto* k=put("armadillo",body(5,1,4,.35,.7),savanna,beast(),"plates scales"); k->b.hunterKg=50; }
    { auto* k=put("bat",body(.02,1,8,0,.4),wood,beast(),"fur"); k->b.night=1; }
    { Beast b=body(.03,1,12,0,.7); b.flies=true; b.bodyC=40; put("sparrow",b,wood,bird(),"feathers"); } { Beast b=body(4,1,20,0,.1); b.flies=true; b.bodyC=40; put("eagle",b,steppe,bird(),"feathers"); } { Beast b=body(25,1,8,0,.4); b.fat=.02; Place p=land(-15,.4,10,0,0,1); p.shore=.5; p.depth=-1; put("penguin",b,p,bird(),"feathers"); } { Beast b=body(100,1,18,0,.3); put("ostrich",b,savanna,bird(),"feathers"); }
    put("desert lizard",body(.05,0,4,.3,.8),desert,reptile(),"scales"); put("rattlesnake",body(1,0,1,1,.5),desert,reptile(),"scales"); put("rain forest snake",body(1,0,1,1,.5),jungle,reptile(),"scales"); { auto* k=put("crocodile",body(300,0,4,.4,.2),land(27,.1,2,.4,.4),reptile(),"plates scales"); k->p.shore=.6; } { auto* k=put("tortoise",body(3,0,.15,.1,.9),savanna,reptile(),"plates"); k->b.hunterKg=50; k->b.years=30; }
    put("frog",body(.03,0,1.5,0,.8),jungle,bare(),"slime skin")->p.shore=.4; { auto* k=put("tree frog",body(.01,0,1.5,0,.8),jungle,bare(),"slime skin"); k->b.night=1; } put("salamander",body(.02,0,.3,.2,.8),wood,bare(),"slime skin")->b.night=.8; put("slug",body(.01,0,.002,1,.5),wood,bare(),"slime")->b.night=.7; { auto* k=put("earthworm",body(.004,0,.01,1,.6),wood,bare(),"slime skin"); k->b.night=.9; k->p.dry=0; }
    put("eel",body(1,0,1,.3,.5),water(14,5),bare(),"slime")->p.open=0; { auto* k=put("carp",body(2,0,2,0,.7),water(15,2),bare(),"slime scales"); k->b.years=5; k->p.open=0; } put("mackerel",body(.5,0,6,0,.9),water(14,15),bare(),"slime scales skin");
    return a; }

/// Fifteen more, written down on 26 December 2026 before the rule was first asked about them; nothing in Cloak.h was set by them. How many come out right is told, not asked for.
static std::vector<Known> held() {
    std::vector<Known> a; const auto put=[&](const char* n, Beast b, Place p, Hide f, const char* c) { b.seed=std::uint64_t(a.size()+101)*7919; a.push_back({n,b,p,f,c}); return &a.back(); };
    const Place savanna=land(25,.6,3,.1,.7), jungle=land(26,0,1,.85,.3), wood=land(9,.2,10,.6,.4), tundra=land(-12,.4,16,0,.3,.7), desert=land(24,1,9,0,.05), soil=land(29,.3,1,0,0);
    put("reindeer",body(100,1,20,0,.5),tundra,beast(),"fur"); put("camel",body(500,1,16,0,.2),desert,beast(),"fur"); put("giraffe",body(1000,1,15,0,.2),savanna,beast(),"fur"); put("warthog",body(75,1,14,.1,.6),savanna,beast(),"skin");
    { auto* k=put("naked mole-rat",body(.035,1,.8,.7,.1),soil,beast(),"skin"); k->b.bodyC=32; k->b.night=1; k->p.day=.5; k->p.wind=.1; }
    { auto* k=put("man",body(65,1,7,0,.2),savanna,beast(),"skin"); k->b.fat=.006; } { auto* k=put("fur seal",body(50,1,5,.1,.3),water(8,15),beast(),"fur"); k->p.shore=.7; k->b.fat=.02; k->b.seeks=1; } { auto* k=put("manatee",body(500,1,4,0,.05),water(26,3),beast(),"skin slime"); k->b.fat=.02; k->p.open=0; }
    { Beast b=body(1.1,1,20,0,.7); b.flies=true; b.bodyC=41; Place p=wood; p.shore=.5; put("mallard",b,p,bird(),"feathers"); }
    { auto* k=put("gecko",body(.03,0,2,.1,.8),jungle,reptile(),"scales"); k->b.night=1; k->b.leaves=.8; } { auto* k=put("sea turtle",body(130,0,4,.05,.4),water(25,8),reptile(),"plates"); k->b.years=20; k->b.hunterKg=500; } { auto* k=put("monitor",body(60,0,5,.4,.1),savanna,reptile(),"scales plates"); k->b.seeks=1; }
    { auto* k=put("toad",body(.08,0,.5,.1,.7),wood,bare(),"skin slime"); k->b.night=.9; } { auto* k=put("pangolin",body(10,1,1.5,.4,.6),savanna,beast(),"plates scales"); k->b.night=.9; k->b.hunterKg=150; } { auto* k=put("shark",body(100,0,8,0,.1),water(18,20),bare(),"scales"); k->b.seeks=1; }
    return a; }

int main(int argc, char**) {
    int wrong=0, all=0; for (const auto& k:earth()) { const Hide h=grow(k.from,k.b,k.p,80); const auto own=std::string(name(kind(h,k.b))); const bool ok=std::string(k.cover).find(own)!=std::string::npos; ++all; wrong+=!ok; const Loss l=loss(h,k.b,k.p);
        std::printf("%-18s %-8s %s hair %6.2f mm dense %.4f branch %.2f horn %7.1f um wax %.2f slime %5.1f um | heat %.2f water %.2f breath %.2f rubs %.2f germs %.2f bites %.2f weight %.2f drag %.2f grown %.2f sun %.2f\n",k.name,own.c_str(),ok ? "  " : "??",h.hair*1e3,h.dense,h.branch,h.horn*1e6,h.wax,h.slime*1e6,l.heat,l.water,l.breath,l.rubs,l.germs,l.bites,l.weight,l.drag,l.grown,l.sun); }
    const auto hex=[](const RGB& c) { char t[8]; const auto s=[](double v) { return int(255*(v<=.0031308 ? 12.92*v : 1.055*std::pow(v,1/2.4)-.055)+.5); }; std::snprintf(t,sizeof t,"%02x%02x%02x",s(c[0]),s(c[1]),s(c[2])); return std::string(t); };
    if (argc>1) for (const auto& k:earth()) { const Hide h=grow(k.from,k.b,k.p,80); const auto c=paint(k.b,k.p,h); std::printf("COL %-18s %s %s %s %s %-8s %.2f %.3f %.2f sign %.3f seen %.2f takes %.2f %s\n",k.name,hex(c.back).c_str(),hex(c.belly).c_str(),hex(c.mark).c_str(),hex(c.sign).c_str(),name(c.marks),c.contrast,c.grain,c.share,c.signShare,c.seen,c.takes,name(c.aim)); }
    std::printf("%d of %d as on the Earth\n",all-wrong,all); return argc>1 ? 0 : wrong>4; }
