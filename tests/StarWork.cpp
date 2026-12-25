// What a people hangs about its star (src/StarWork.h): against numbers worked out by hand and by others, then what three peoples come to.
#include "../src/HeatScale.h"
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
    const double G=9.80665; const auto moon=[&](double km, double g, double farKm, double earths) { return starswarm::Body{km*1000,g*G,true,earths*3.986004e14/(farKm*1000)/2}; };
    Can can; can.skill={8,12,4,6,14,14}; Can lethe=can, aera=can;
    can.bodies={moon(958,.0819,534800,210),moon(1040,.0889,1075000,210),moon(1180,.1009,1717000,210),moon(1138,.0973,2743000,210),moon(1162,.0994,6096000,210),moon(585,.05,229400,19),moon(703,.0601,332500,19),moon(515,.044,524700,19)};
    aera.bodies={moon(669,.0572,461400,60),moon(663,.0567,781500,60),moon(642,.0549,1248000,60),moon(1141,.0976,1994000,60),moon(558,.0477,208400,14),moon(686,.0587,291700,14),moon(556,.0476,458200,14),moon(272,.0233,2078000,14)};
    lethe.bodies={moon(1277,.1092,466500,95),moon(884,.0756,735800,95),moon(995,.0851,1173000,95),moon(1014,.0867,1875000,95)};
     lethe.mirrors=lethe.magnets=lethe.seams=false; return {{"Vihor",starswarm::sunOf(5600,.93,.96),21.9,can},{"Aera",starswarm::sunOf(4900,.81,.78),25.1,aera},{"Lethe",starswarm::sunOf(5200,.85,.88),24.8,lethe}};
}
void tell(const Design& d) {
    if (d.no!=No::None) { std::printf("  %s, %s, %s: %s\n",kMatter[int(d.stuff)].name.en,kWaySaid[int(d.way)].en,kBearSaid[int(d.bears)].en,kNoSaid[int(d.no)].en); return; }
    std::printf("  %s, %s, %s: %.2f g/m2, %.3f au, %.0f K, push %.2f, useful %.2f, serves %.0f years, a sheet of %.0f km, cold plates %.1f m2 at %.0f K, stops %.2f, %.2g kg, %.2g of what there is, for %.2g years, whole in %.0f years, %.2g W, worth %.3g\n",kMatter[int(d.stuff)].name.en,kWaySaid[int(d.way)].en,kBearSaid[int(d.bears)].en,d.gramsM2,d.au,d.kelvin,d.push,d.turns,d.lasts,d.pieceM/1000,d.coldM2,d.coldK,d.cover,d.sheetKg,d.stock,d.runsOut,d.years,d.powerW,d.worth);
}
}

int main(int argc, char** argv) {
    const Sun sun; Can can; can.skill={14,14,14,14,14,14}; can.bodies={{1.2e6,1,true,1e7},{1e6,.8,true,1e7}}; const Need need; const auto one=[&](Stuff s, Way w, Bears b, double g, double au, double cold=500) { return weighed(sun,can,need,s,w,b,g,au,cold); };
    // Black light bears 0.77 g/m2 at the Sun, at any distance (Forward's hanging sail has 0.78); what throws light back bears more.
    { const auto a=one(Stuff::Carbon,Way::Makes,Bears::Light,.3,1), b=one(Stuff::Carbon,Way::Makes,Bears::Light,.3,.3), c=one(Stuff::Light,Way::Throws,Bears::Light,.3,.3); check(near(a.gramsM2/1.1,.767,.01) && near(a.gramsM2,b.gramsM2,1e-9),"0.77 g/m2 hangs at the Sun"); check(near(a.push,1,1e-9) && c.gramsM2>a.gramsM2*1.2,"a mirror may be heavier"); }
    check(one(Stuff::Glass,Way::Throws,Bears::Light,50,.3).no==No::Heavy || one(Stuff::Glass,Way::Throws,Bears::Light,50,.3).no==No::None,"it answers");
    for (int s=0;s<kStuffs;++s) for (double au:{.1,1.,4.}) check(one(Stuff(s),Way::Makes,Bears::Stiff,100,au).no!=No::None,"no stuff bears itself round a star, "+std::string(kMatter[s].name.en));       // Dyson's own answer to the solid shell
    check(one(Stuff::Glass,Way::Makes,Bears::Falls,3,.03).no==No::Hot,"too near is too hot"); check(one(Stuff::Iron,Way::Makes,Bears::Falls,3,.3).no==No::Idle,"iron makes no current of light");
    { const auto d=one(Stuff::Iron,Way::Throws,Bears::Falls,1000,1); check(near(d.pieceM,std::sqrt(8*double(kMatter[int(Stuff::Iron)].strong)/4/(3*double(kMatter[int(Stuff::Iron)].dense)))/29784.7*1.495978707e11,.01),"the tide tears a sheet of iron at a million kilometres"); }
    { Can poor=can; poor.skill={0,0,0,0,14,14}; for (const auto& d:think(sun,poor,{.step=1.5})) check(d.no!=No::None || d.stuff==Stuff::Earth,"who can make nothing hangs nothing"); }
    // Matter: none, nothing; little, less light; what grows never shrinks and ends where the design does. Where no world lives they may take nearly all.
    { const auto p=peoples()[0]; Can few=p.can; few.bodies={{2e4,.01,true,1e6}}; const Need n; const auto a=think(p.sun,p.can,{.step=1.4})[0], b=think(p.sun,few,{.step=1.4})[0]; check(b.no!=No::None || b.cover<.5*a.cover,"a system with one small rock has no sphere"); few.bodies.clear(); check(think(p.sun,few,{.step=1.5})[0].no!=No::None,"out of nothing nothing is made");
      double last=0; for (double y:{0.,20.,80.,100.,150.,300.,1e4}) { const auto c=coverIn(a,n,y); check(c.share>=last && c.kg<=a.sheetKg*1.0001,"it only grows"); last=c.share; } check(near(last,a.cover,1e-3),"it is whole in the end"); check(coverIn(a,n,a.years+a.runsOut+5*a.fades).share<.01*a.cover && a.runsOut>1e4,"when nothing is left to mend it with, the star comes back"); check(near(madeIn(yearsFor(1e19,1e12,4,1e10),1e12,4,1e10),1e19,1e-6),"years and matter agree");
      const auto wild=cover(p.can,n,.5,false,1e4), home=cover(p.can,n,.5,true,1e4); check(wild.share>.8 && home.share>.8 && wild.heatK>250 && wild.heatK<900,"with or without life a star may go nearly dark");
      Need little; little.wantW=1e17; little.homeM2=1e30; little.step=1.4; const auto shy=think(p.sun,p.can,little)[0]; check(shy.no==No::None && shy.cover<.31,"small works leave their planet its light"); little.homeM2=1.28e14; const auto few2=think(p.sun,p.can,little)[0]; check(few2.no==No::None && few2.cover<1e-6 && few2.powerW<1.1e17,"no more is hung than is wanted"); }
    { using namespace heatscale; double last=-1; for (double k=20;k<9000;k*=1.1) { const auto c=colour(k); const double l=.2126*c[0]+.7152*c[1]+.0722*c[2]; check(l>=last,"hotter is never darker"); last=l; } check(at(40)==0 && at(6000)==1,"the ends of the scale"); }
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
