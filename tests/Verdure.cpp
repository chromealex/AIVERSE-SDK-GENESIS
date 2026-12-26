// Plants that grow from genes and are chosen by their planet (src/Sprout.h, Verdure.h, Fodder.h). Nothing here asks for a tree or a leaf of some shape; it asks that matter adds up, that the same seed
// gives the same plants, that every kind just replaces itself, and that green, growth and height run with rain, warmth and light as they do in living nature.
// With a path as argument it also writes the plants of a planet as a picture (docs/verdure.md).
#include "Verdure.h"
#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <thread>

using namespace aiverse::genesis;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

namespace {
constexpr std::uint64_t kGolden=0x2dfa8fd29e7dffbdull;
std::uint64_t mark(const verdure::Verdure& d) { std::uint64_t h=1469598103934665603ull; for (const auto& k:d.living) { for (const auto g:k.genome.g) { h^=std::uint8_t(g); h*=1099511628211ull; } h^=std::uint64_t(k.number); h*=1099511628211ull; h^=std::uint64_t(k.place); h*=1099511628211ull; } return h; }

void genes() {
    sprout::Dice dice(3); const auto w=verdure::world(biome::Planet{}); sprout::Genome g;
    for (int i=0;i<3000;++i) {
        for (auto& v:g.g) v=std::int8_t(dice.pick(255)-127); sprout::Genome back; CHECK(sprout::read(sprout::text(g),back) && back==g);
        const auto t=verdure::judge(w,w.places[std::size_t(i)%w.places.size()],g); double last=-1e9; CHECK(t.plan.forks>=0 && t.plan.forks<=sprout::kForks);
        for (const auto& z:t.grows) { CHECK(std::isfinite(z.lnM) && z.lnM>last); last=z.lnM; CHECK(z.green>=0 && z.wood>=0 && z.leaves>=0 && z.roots>=0 && z.falls>=0 && z.pipes>=0 && z.pipes<=1 && std::isfinite(z.wears)); } }
    CHECK(!sprout::read("12",g)); }

void matter() {
    for (double d=60;d<1200;d+=20) { CHECK(verdure::stiff(d+20)>verdure::stiff(d) && verdure::strong(d+20)>verdure::strong(d)); CHECK(verdure::leads(d+20)<=verdure::leads(d)); CHECK(verdure::fresh(d,.5)>d); }
    // A naked pole that holds itself up twice over: half as high again wants its thickness to grow with the power of three halves (Greenhill 1881).
    const auto w=verdure::world(biome::Planet{}); sprout::Genome g; g.g[sprout::gStout]=60; g.g[std::size_t(sprout::direct(sprout::rOne,sprout::dDense))]=40; const auto a=verdure::judge(w,w.places[0],g); g.g[sprout::gTall]=20; const auto b=verdure::judge(w,w.places[0],g); const double power=dmath::log(b.foot/a.foot)/dmath::log(b.tall/a.tall); CHECK(power>1.4 && power<1.6);
    auto heavy=w; heavy.g*=4; const auto c=verdure::judge(heavy,heavy.places[0],g); CHECK(std::fabs(c.foot/b.foot-2)<.02);      // and with the root of the weight
}

struct Seen { biome::Planet planet; std::uint64_t seed=1; long tries=40000; std::unique_ptr<verdure::Verdure> v; double took=0; };
void look(std::vector<Seen>& all) { std::vector<std::thread> at; for (auto& s:all) at.emplace_back([&s] { const auto began=std::chrono::steady_clock::now(); s.v=std::make_unique<verdure::Verdure>(verdure::world(s.planet),s.seed); s.v->run(s.tries); s.took=std::chrono::duration<double>(std::chrono::steady_clock::now()-began).count(); }); for (auto& t:at) t.join(); }

void same() {
    std::vector<Seen> s(3); s[0].seed=s[1].seed=7; s[2].seed=8; for (auto& q:s) q.tries=6000; look(s); CHECK(!s[0].v->living.empty()); CHECK(mark(*s[0].v)==mark(*s[1].v) && mark(*s[0].v)!=mark(*s[2].v));
    std::cout<<"seed 7: "<<std::hex<<mark(*s[0].v)<<std::dec<<'\n'; CHECK(mark(*s[0].v)==kGolden); }      // the same plants on every machine

void planets() {
    std::vector<Seen> s(6); for (int i=0;i<3;++i) s[std::size_t(i)].seed=std::uint64_t(i+1); s[3].planet.env.red_permille=800; s[4].planet.env.gravity_mg=2000; s[5].planet.env.light_permille=1; look(s);
    double wet=0, dry=0, cold=0, highWarm=0, highCold=0, dim=0; int leaves=0, kinds=0, rest=0, most=0;
    for (int i=0;i<5;++i) {
        const auto& v=*s[std::size_t(i)].v; CHECK(!v.living.empty()); const auto belts=verdure::fodder_of(v); CHECK(belts.size()==v.world.places.size());
        for (const auto& k:v.living) { CHECK(k.green>=0 && k.green<30 && k.kgM2>=0 && k.kgM2<400 && k.trait.tall<130); if (k.green<.2) continue; ++most; rest+=k.worth>.6 && k.worth<1.7; ++kinds; leaves+=k.trait.plan.last().wide>k.trait.plan.last().thick || k.trait.bladeM>0; }
        for (std::size_t p=0;p<belts.size();++p) { const auto& b=belts[p]; const auto& q=v.world.places[p]; double grows=0, leaf=0; for (const auto& r:b.at) { CHECK(r.leafKg>=0 && r.leafYear>=0 && r.seedYear>=0 && r.fruitYear>=0); leaf+=r.leafKg; } for (const auto& k:v.living) if (k.place==int(p)) grows+=k.growsM2;
            CHECK(grows<=q.light*verdure::kYear*.5*.09*verdure::kDry); CHECK(b.forest>=0 && b.forest<=1.000001 && (b.kinds==0 || leaf>0)); if (b.boughM>0) CHECK(fodder::bears(b,b.boughM)>fodder::bears(b,b.boughM/8)*.9 && fodder::thick(b,b.boughM/2)<fodder::thick(b,b.boughM));      // no more than light pays for: eight photons and more for a carbon
            if (i<3) { if (p==0) { wet+=b.green; highWarm+=b.tallM; } if (p==4) dry+=b.green; if (p==3) { cold+=b.green; highCold+=b.tallM; } } if (i==3 && p==0) dim=b.green; } }
    CHECK(s[5].v->living.empty());      // in the dark nothing begins
    double top=0; for (const auto& q:s) top=std::max(top,q.took); std::cout<<"m2 of green on a m2: wet "<<wet/3<<", dry "<<dry/3<<", cold "<<cold/3<<", under a red star "<<dim<<"; tallest: warm "<<highWarm/3<<" m, cold "<<highCold/3<<" m; at rest "<<rest<<" of "<<most<<", with blades "<<leaves<<" of "<<kinds<<", slowest "<<top<<" s\n";
    CHECK(wet/3>2 && wet/3<10); CHECK(dry<wet && cold<wet && dim<wet/3); CHECK(highWarm>highCold); CHECK(rest>=most*8/10); CHECK(leaves*2>kinds); }

// ---- A picture: the two foremost kinds of every place, to one scale, beside a post of two metres.
void draw(const std::string& path) {
    std::vector<Seen> s(4); s[0].seed=3; s[1].seed=2; s[2].seed=2; s[2].planet.env.red_permille=750; s[3].seed=2; s[3].planet.env.gravity_mg=400; for (auto& q:s) q.tries=600000; look(s); std::ofstream out(path); out.precision(4);
    out<<"{\"planets\":["; bool first=true; const char* names[]{"Земля, зерно 3","Земля, зерно 2","Красная звезда","Тяжесть 0,4 g"};
    for (std::size_t i=0;i<s.size();++i) { const auto& v=*s[i].v; out<<(first ? "" : ",")<<"{\"name\":\""<<names[i]<<"\",\"places\":["; first=false; const auto belts=verdure::fodder_of(v);
        for (std::size_t p=0;p<v.world.places.size();++p) { const auto& q=v.world.places[p]; const auto& b=belts[p]; std::vector<const verdure::Kin*> k; for (const auto& x:v.living) if (x.place==int(p)) k.push_back(&x); std::sort(k.begin(),k.end(),[](auto* a, auto* c) { return a->green>c->green; }); double grows=0, kg=0; for (auto* x:k) { grows+=x->growsM2; kg+=x->kgM2; }
            out<<(p ? "," : "")<<"{\"ground\":"<<int(q.ground)<<",\"C\":"<<q.C<<",\"rain\":"<<q.rain<<",\"green\":"<<b.green<<",\"grows\":"<<grows<<",\"kg\":"<<kg<<",\"forest\":"<<b.forest<<",\"kinds\":[";
            for (std::size_t n=0;n<k.size() && n<4;++n) { const auto& t=k[n]->trait; const auto& P=t.plan; const auto axis=[&](const sprout::Axis& a) { std::ostringstream o; o<<"{\"L\":"<<a.length<<",\"many\":"<<a.many<<",\"angle\":"<<a.angle<<",\"rows\":"<<a.rows<<",\"wide\":"<<a.wide<<",\"thick\":"<<a.thick<<",\"green\":"<<a.green<<"}"; return o.str(); };
                out<<(n ? "," : "")<<"{\"green\":"<<k[n]->green<<",\"tall\":"<<t.tall<<",\"foot\":"<<t.foot<<",\"hollow\":"<<t.whole.hollow<<",\"dense\":"<<t.woodDense<<",\"lma\":"<<t.lma<<",\"N\":"<<t.nitrogen<<",\"seed\":"<<t.seedKg<<",\"evergreen\":"<<(t.evergreen ? 1 : 0)<<",\"stemGreen\":"<<P.stem.green<<",\"bladeM\":"<<t.bladeM<<",\"wideM\":"<<t.wideM<<",\"bough\":"<<t.grows[verdure::kSizes-1].bough<<",\"forks\":"<<P.forks<<",\"stem\":"<<axis(P.stem)<<",\"axis\":["; for (int f=0;f<P.forks;++f) out<<(f ? "," : "")<<axis(P.axis[std::size_t(f)]); out<<"],\"boughs\":["; for (int h=0;h<sprout::kHeights;++h) out<<(h ? "," : "")<<axis(P.bough[std::size_t(h)]); out<<"]}"; }
            out<<"]}"; } out<<"]}"; }
    out<<"]}\n"; std::cout<<"written "<<path<<'\n'; }
}

int main(int count, char** words) { try { if (count>1) { draw(words[1]); return 0; } genes(); matter(); same(); planets(); std::cout<<"verdure ok\n"; return 0; } catch (const std::exception& e) { std::cerr<<"FAILED: "<<e.what()<<'\n'; return 1; } }
