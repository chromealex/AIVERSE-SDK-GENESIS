// What a people hangs about its star (src/StarWork.h): against numbers worked out by hand and by others, then what three peoples come to.
#include "../src/StarWork.h"
#include <cstdio>
#include <cstring>
#include <string>

using namespace aiverse::genesis; using namespace starwork;
namespace {
int bad=0; void check(bool ok, const std::string& what) { if (!ok) { ++bad; std::printf("BROKEN: %s\n",what.c_str()); } } bool near(double a, double b, double part) { return std::fabs(a-b)<=std::fabs(b)*part; }
struct People { const char* name; Sun sun; double patience; Can can; };
std::vector<People> peoples() {
    // Skills, patience and what they have met as Choice.h and Phenomena.h have them when the swarm begins to be seen. Lethe has no metal of its own: no mirror, no magnet, no seam that light drives.
    Can can; can.skill={8,12,4,6,14,14}; Can lethe=can; lethe.mirrors=lethe.magnets=lethe.seams=false; return {{"Vihor",starswarm::sunOf(5600,.93,.96),21.9,can},{"Aera",starswarm::sunOf(4900,.81,.78),25.1,can},{"Lethe",starswarm::sunOf(5200,.85,.88),24.8,lethe}};
}
void tell(const Design& d) {
    if (d.no!=No::None) { std::printf("  %s, %s, %s: %s\n",kMatter[int(d.stuff)].name.en,kWaySaid[int(d.way)].en,kBearSaid[int(d.bears)].en,kNoSaid[int(d.no)].en); return; }
    std::printf("  %s, %s, %s: %.2f g/m2, %.3f au, %.0f K, push %.2f, useful %.2f, serves %.0f years, a sheet of %.0f km, cold plates %.1f m2 at %.0f K, %.0f years, %.2g W, worth %.3g\n",kMatter[int(d.stuff)].name.en,kWaySaid[int(d.way)].en,kBearSaid[int(d.bears)].en,d.gramsM2,d.au,d.kelvin,d.push,d.turns,d.lasts,d.pieceM/1000,d.coldM2,d.coldK,d.years,d.powerW,d.worth);
}
}

int main(int argc, char** argv) {
    const Sun sun; Can can; can.skill={14,14,14,14,14,14}; const Need need; const auto one=[&](Stuff s, Way w, Bears b, double g, double au, double cold=500) { return weighed(sun,can,need,s,w,b,g,au,cold); };
    // Black light bears 0.77 g/m2 at the Sun, at any distance (Forward's hanging sail has 0.78); what throws light back bears more.
    { const auto a=one(Stuff::Carbon,Way::Makes,Bears::Light,.3,1), b=one(Stuff::Carbon,Way::Makes,Bears::Light,.3,.3), c=one(Stuff::Light,Way::Throws,Bears::Light,.3,.3); check(near(a.gramsM2/1.1,.767,.01) && near(a.gramsM2,b.gramsM2,1e-9),"0.77 g/m2 hangs at the Sun"); check(near(a.push,1,1e-9) && c.gramsM2>a.gramsM2*1.2,"a mirror may be heavier"); }
    check(one(Stuff::Glass,Way::Throws,Bears::Light,50,.3).no==No::Heavy || one(Stuff::Glass,Way::Throws,Bears::Light,50,.3).no==No::None,"it answers");
    for (int s=0;s<kStuffs;++s) for (double au:{.1,1.,4.}) check(one(Stuff(s),Way::Makes,Bears::Stiff,100,au).no!=No::None,"no stuff bears itself round a star, "+std::string(kMatter[s].name.en));       // Dyson's own answer to the solid shell
    check(one(Stuff::Glass,Way::Makes,Bears::Falls,3,.03).no==No::Hot,"too near is too hot"); check(one(Stuff::Iron,Way::Makes,Bears::Falls,3,.3).no==No::Idle,"iron makes no current of light");
    { const auto d=one(Stuff::Iron,Way::Throws,Bears::Falls,1000,1); check(near(d.pieceM,std::sqrt(8*5e8/4/(3*7800.))/29784.7*1.495978707e11,.01),"the tide tears a sheet of iron at a million kilometres"); }
    { Can poor; poor.skill={0,0,0,0,14,14}; for (const auto& d:think(sun,poor,{.step=1.5})) check(d.no!=No::None || d.stuff==Stuff::Earth,"who can make nothing hangs nothing"); }
    // Pictures: rounds and caps stop as much light as they should, and what is built stays in its place.
    for (const auto& p:peoples()) {
        const auto all=think(p.sun,p.can,{.patience=p.patience}); const Design& d=all[0]; check(d.no==No::None && d.powerW<p.sun.watts*d.cover,std::string(p.name)+": something pays, and gives less than it takes"); if (argc>1 && !std::strcmp(argv[1],"--tell")) { std::printf("%s\n",p.name); for (const auto& q:all) tell(q); }
        for (std::size_t i=1;i<all.size();++i) check(all[i-1].worth>=all[i].worth && (all[i].no==No::None)==(all[i].worth>0),"best first");
        double last=0; for (double c:{.001,.01,.1,.2}) { const auto o=laid(d,p.sun,c); check(o.rounds ? near(1-dmath::exp(-(o.count-1+o.built)*o.half*kLoose),c,1e-6) : near((1-o.sine)*kLoose,c,1e-6),"as much light is stopped as was told"); check(o.coldTo>=last,"the cold ring only grows"); last=o.coldTo; }
        // The numbers that are estimates, each off by up to a half more or less: how often does the same kind of thing win?
        if (argc>1 && !std::strcmp(argv[1],"--shake")) { int same=0, stuff=0, bears=0, way=0; std::array<int,kBears> which{}; const int runs=argc>2 ? std::atoi(argv[2]) : 100; std::uint64_t z=7; const auto off=[&] { z=z*6364136223846793005ull+1442695040888963407ull; return dmath::exp((double(z>>11)*0x1p-53*2-1)*.405); };
            for (int i=0;i<runs;++i) { Can c=p.can; for (auto& t:c.trait) { t.turns*=off(); t.workM*=off(); t.throwsBack=std::min(t.throwsBack*off(),.95); t.bends=std::min(t.bends*off(),.92); t.filmM*=off(); t.ice*=off(); t.doubles*=std::sqrt(off()); t.bleach*=off(); t.skin*=off(); } c.thinnest=thinnest(c)*off(); const auto q=think(p.sun,c,{.patience=p.patience*off(),.step=1.3})[0]; stuff+=q.stuff==d.stuff; bears+=q.bears==d.bears; way+=q.way==d.way; same+=q.stuff==d.stuff && q.bears==d.bears && q.way==d.way; ++which[std::size_t(q.bears)]; }
            std::printf("%s: all the same %d, stuff %d, way %d, bearer %d of %d; falls %d, stream %d, light %d\n",p.name,same,stuff,way,bears,runs,which[0],which[1],which[2]); }
    }
    if (!bad) std::puts("star work: ok"); return bad ? 1 : 0;
}
