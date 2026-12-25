// The model of choices (src/Choice.h with src/Phenomena.h) on made-up planets, by the hundred: does it hold, how unlike are the ways of peoples, where do all come to one end.
// choice_worlds [how many] [table] [years]: a line for each people with `table`; `years` with land that tires, bad years and lore that is lost (src/Decline.h). The planets are drawn at random from their physics, the bodies come out of evolution (src/Kindred.h).
#include "../src/Decline.h"
#include "../src/Phenomena.h"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <thread>
using namespace aiverse::genesis; using namespace aiverse::genesis::choice;
namespace {
struct Draw { std::uint64_t x; double operator()(double a, double b) { x+=0x9e3779b97f4a7c15ull; std::uint64_t z=x; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return a+(b-a)*double((z^z>>31)>>11)*0x1p-53; } };
struct World { std::uint64_t seed=0; Home home; kindred::Traits body; double starMass=1; };
/// The draws stand in a list, whose order is fixed; that of the arguments of a call is up to the compiler, and two of them would draw two worlds.
struct Lump { double km, density, farKm, hostEarths; };
Rock rock(const Lump& q) { const double km=q.km, density=q.density, farKm=q.farKm, hostEarths=q.hostEarths; Rock r; r.name="m"; r.radiusM=km*1000; r.icy=density<2500; r.kg=density*4/3*3.14159265*r.radiusM*r.radiusM*r.radiusM; r.liftJkg=6.6743e-11*r.kg/r.radiusM+hostEarths*3.986004e14/(farKm*1000)/2; return r; }
/// A planet somebody could live on, and what stands round its star. False: nobody upright came to think there.
bool draw(std::uint64_t seed, World& w) {
    Draw d{seed*0x2545f4914f6cdd1dull+77}; w.seed=seed; const double M=d(.6,1.25), L=std::pow(M,3.9), Rs=std::pow(M,.85), K=5772*std::pow(L/(Rs*Rs),.25); w.starMass=M; auto& h=w.home; h.sun=starswarm::sunOf(K,Rs,M);
    auto& g=h.ground; g.flux=d(.5,1.35); h.au=std::sqrt(L/g.flux); const double mass=std::exp(d(std::log(.12),std::log(3.))), R=std::pow(mass,.275)*d(.95,1.06); g.radius=R*6.371e6; g.gravityG=mass/(R*R); g.ageGyr=d(4,std::min(9.,10*M/L*.9)); if (10*M/L*.9<4) return false;
    g.airPa=101325*std::exp(d(std::log(.35),std::log(3.5)))*std::pow(mass,.3); g.oxygenPermille=d(120,340); g.molar=.02897; g.cloud=d(.12,.8); g.warmC=278.5*std::pow(g.flux*(1-.08-.37*g.cloud)/1.,.25)-273.15+d(18,42)*std::pow(g.airPa/101325,.25); if (g.warmC<-12 || g.warmC>42) return false;
    g.sea=d(.12,.95); g.rainMm=std::clamp(2600*g.sea*(.25+g.cloud)*std::exp((g.warmC-15)*.03)*d(.35,1.1),60.,4000.); g.dayHours=std::exp(d(std::log(9.),std::log(70.))); g.red=d(1.1,4.5);
    { const double wet=nation::Ground::ramp(150,1100,g.rainMm); g.trees=d(0,1)<.6 ? wet*d(.2,.9) : 0; g.grass=d(0,1)<.5 ? d(.1,.6) : 0; g.mats=g.trees+g.grass<.2 ? 1 : 0; } g.homeC=g.warmC; g.ice=nation::Ground::ramp(2,-10,g.warmC)*.4; g.shore=.15+.3*g.sea; g.haze=1.2e-4*std::pow(g.airPa/101325/g.gravityG,.3)*d(.7,1.4); g.seed=seed; h.land=1-g.sea; h.starsLy=d(3,11);
    biome::Planet p; auto& e=p.env; e.gravity_mg=std::int64_t(g.gravityG*1000); e.pressure_Pa=std::int64_t(g.airPa); e.oxygen_permille=std::int64_t(g.oxygenPermille); e.temperature_C=std::int64_t(g.warmC); e.light_permille=std::int64_t(g.flux*1000); e.red_permille=std::clamp<std::int64_t>(std::int64_t(500+(5772-K)*.12),300,900); e.ocean_permille=std::int64_t(g.sea*1000); e.rain_mm=std::int64_t(g.rainMm); e.nitrogen_permille=990-e.oxygen_permille; e.day_hours=std::int64_t(g.dayHours); p.dayHours=e.day_hours;
    w.body=kindred::look(p,seed,K,g.ageGyr); if (!w.body.present) return false; g.bodyKg=w.body.massKg; g.ember=w.body.fire; const double earths=mass;
    const int moons=int(d(0,3)); g.moons=moons; for (int i=0;i<moons;++i) h.bodies.push_back(rock({d(200,1900),d(1800,3400),d(1.2e5,6e5),earths})); if (d(0,1)<.6) h.bodies.push_back(rock({d(2200,5800),d(3700,5300),1e12,0}));
    const int giants=d(0,1)<.8 ? int(d(1,3)) : 0; for (int i=0;i<giants;++i) { const double m=std::exp(d(std::log(12.),std::log(900.))); const int n=int(d(0,6)); for (int k=0;k<n;++k) h.bodies.push_back(rock({d(150,2600),d(1200,3000),d(2e5,2.5e6),m})); Rock big; big.name="g"; big.giant=true; big.radiusM=6.371e6*std::min(11.5,2.4*std::pow(m,.28)); big.kg=m*5.972e24; big.liftJkg=6.6743e-11*big.kg/big.radiusM; h.bodies.push_back(big); }
    g.of(); h.folk=folkOf(w.body,g.rainMm); ores(h,seed); return true;
}
/// What a life came to: the years of its turns, what gave the most force from one time to the next, and why it stopped.
struct Row { World w; double garden=1e9, herds=1e9, force=1e9, up=1e9, star=1e9, tenth=1e9, knew=1e9, ships=1e9, cover=0, people=0, home=0, peak=0; Held ends=Held::Growing; std::string way, main, rise, sheet; decline::Tale tale; bool sane=true; };
std::string plain(std::string s) { for (std::size_t i;(i=s.find(" ("))!=std::string::npos;) { const auto j=s.find(')',i); s.erase(i,j-i+1); } const auto c=s.find(": "), a=s.rfind("→ "); return c!=std::string::npos && a!=std::string::npos ? s.substr(0,c)+" → "+s.substr(a+4) : s; }
Row run(World w, bool years) {
    Row r; r.w=w; auto h=phenomena::with(w.home,w.seed); if (years) h=decline::with(h,w.seed,&r.tale); const auto s=live(h,-10000,14000); r.up=upYear(s); r.knew=s.knew; r.ends=s.ends; const auto& e=s.years.back(); r.cover=e.cover; r.people=e.people; r.home=e.homeW;
    for (const auto& c:s.choices) if (!c.learnt) { const auto k=c.what.kind; if (k==Kind::Food && (c.what.form&1)) r.garden=std::min(r.garden,c.year); if (k==Kind::Food && (c.what.form&8)) r.herds=std::min(r.herds,c.year); if (k==Kind::Power) { if (c.what.place==Place::Star) { if (c.year<r.star) { r.star=c.year; r.sheet=told(s,c.what.key(),false); } } else r.force=std::min(r.force,c.year); } if (k==Kind::Rise) r.rise=told(s,c.what.key(),false); if (k==Kind::Room && c.what.form==1) r.ships=c.year; }
    std::string at; int stays=0; for (const auto& y:s.years) { r.sane=r.sane && std::isfinite(y.people+y.homeW+y.awayW+y.cover+y.spare+y.hand) && y.people>1 && y.homeW>=0 && y.away<=y.people*1.0001; if (y.cover>.1 && r.tenth>1e8) r.tenth=y.year; if (y.year<=r.up) r.peak=std::max(r.peak,y.people); if (y.year>r.up || y.force<0) continue; const auto n=plain(told(s,y.force,false)); if (n!=at) { at=n; stays=0; } if (++stays==8 && r.main!=n) { r.main=n; r.way+=(r.way.empty() ? "" : " | ")+n; } }
    return r;
}
}
int main(int argc, char** argv) {
    const int want=argc>1 ? std::atoi(argv[1]) : 40; bool table=false, years=false; for (int i=2;i<argc;++i) (std::strcmp(argv[i],"years") ? table : years)=true; std::vector<World> all; for (std::uint64_t seed=1;int(all.size())<want;++seed) { World w; if (draw(seed,w)) all.push_back(std::move(w)); }
    std::vector<Row> rows(all.size()); std::atomic<std::size_t> next{0}; std::vector<std::thread> crew; const unsigned hands=std::clamp(std::thread::hardware_concurrency(),1u,8u);
    for (unsigned k=0;k<hands;++k) crew.emplace_back([&] { for (std::size_t i;(i=next++)<all.size();) rows[i]=run(all[i],years); }); for (auto& c:crew) c.join();
    int bad=0, up=0, spheres=0, content=0, planted=0; const auto need=[&](bool ok, std::uint64_t seed, const char* what) { if (!ok) { ++bad; std::printf("FAILED world %llu: %s\n",(unsigned long long)seed,what); } }; std::map<std::string,int> ends, rises, last; std::set<std::string> ways;
    if (table) std::puts("world\tgravity\tradius\twarm\tair\tcloud\train\tsea\tgrow\tbody\tband\tcalms\tgardens\tforce\tup\tstar\ttenth\tknew\tships\tcover\tpeople\tends\trise\tsheet\tway");
    for (const auto& r:rows) {
        const auto& g=r.w.home.ground; const auto seed=r.w.seed; need(r.sane,seed,"numbers"); need(r.up>1e8 || r.force<r.up,seed,"leaves the planet without force"); need(r.star>1e8 || r.up<r.star,seed,"at the star before it left the planet"); need(r.tenth>1e8 || r.star<r.tenth,seed,"a sphere out of nothing"); need(g.grow<.3 || r.garden<1e8 || r.herds<1e8 || r.peak*14000<6e9,seed,"neither plants nor keeps beasts on fertile ground");      // a few on small islands do not live six billion years between them (the planting of Choice.h)
        up+=r.up<1e8; spheres+=r.tenth<1e8; content+=r.ends==Held::Content; planted+=r.garden<1e8; ++ends[kHeldSaid[int(r.ends)].en]; if (!r.rise.empty()) ++rises[r.rise]; if (!r.main.empty()) ++last[r.main]; ways.insert(r.way);
        if (table) std::printf("%llu\t%.2f\t%.2f\t%.0f\t%.2f\t%.2f\t%.0f\t%.2f\t%.2f\t%.0f\t%d\t%.2f\t%.0f\t%.0f\t%.0f\t%.0f\t%.0f\t%.0f\t%.0f\t%.2g\t%.2g\t%s\t%s\t%s\t%s\n",(unsigned long long)seed,g.gravityG,g.radius/6.371e6,g.warmC,g.airPa/101325,g.cloud,g.rainMm,g.sea,g.grow,g.bodyKg,r.w.body.band,r.w.home.folk.calms,r.garden,r.force,r.up,r.star,r.tenth,r.knew,r.ships,r.cover,r.people,kHeldSaid[int(r.ends)].en,r.rise.c_str(),r.sheet.c_str(),r.way.c_str());
    }
    std::printf("%d peoples: %d plant, %d leave their planet, %d gather a tenth of their star, %d have enough; %d ways to have force\n",want,planted,up,spheres,content,int(ways.size())); for (const auto* m:{&ends,&rises,&last}) { for (const auto& q:*m) std::printf("  %3d %s\n",q.second,q.first.c_str()); std::puts(""); }
    if (years) { int fell=0, words=0, silent=0; std::map<std::string,int> why, worn, stuff; for (const auto& r:rows) { int f=0; bool wrote=false; int sheet=-1; for (const auto& e:r.tale.events) { if (e.what==decline::What::Fell) { ++f; ++why[decline::kWhySaid[std::size_t(e.why)].en]; ++worn[decline::kWhySaid[std::size_t(e.worn)].en]; } if (e.what==decline::What::Words && !wrote) { wrote=true; sheet=e.stuff; } if (e.what==decline::What::Sheet) sheet=e.stuff; } if (sheet>=0) ++stuff[weigh::kMatter[sheet].name.en]; fell+=f>0; words+=wrote; silent+=!wrote; }
        std::printf("great towns fell with %d peoples; %d set down what they know, %d never do\n",fell,words,silent); for (const auto* m:{&why,&worn,&stuff}) { for (const auto& q:*m) std::printf("  %5d %s\n",q.second,q.first.c_str()); std::puts(""); } if (want>=40) { need(fell>0,0,"no town ever falls"); need(words>0,0,"nobody writes"); need(why.size()>=2,0,"all towns fall by one cause"); } }
    // Not all may come to one end: nobody told them what to become.
    if (want>=40) { need(ends.size()>=4,0,"all come to one end"); need(ways.size()*4>=rows.size(),0,"all go one way"); need(spheres>0 && spheres*2<want,0,"a sphere for nobody or for most"); need(content>0,0,"nobody has enough"); need(last.size()>=4,0,"all live by one force"); }
    std::puts(bad ? "choice worlds: FAILED" : "choice worlds: ok"); return bad ? 1 : 0;
}
