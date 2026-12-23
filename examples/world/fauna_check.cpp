// The rules of the fauna without a picture, on a made-up planet: places do not hang on the camera, everybody stands in its own land
// and on its own ground, no foot slides, no two animals stand in one another, every kind is found.
//   c++ -std=c++20 -O2 -I. examples/world/fauna_check.cpp -o fauna_check && ./fauna_check examples/world/fauna.json [BODY ...]
#include "FaunaTable.h"
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <sstream>

using namespace genesis;
using namespace genesis::world;

namespace {
int bad=0;
void check(bool ok, const std::string& what) { if (!ok && ++bad<=20) std::printf("FAIL %s\n",what.c_str()); }

/// Broad belts of forest, grass, sand and snow, a sea in the hollows, gentle hills.
struct Toy final : planet::Surface {
    double radius() const override { return 6371000; }
    double sea() const override { return 0; }
    double height(Vec d, double) const override { return 300+900*std::sin(d.x*7+1)*std::cos(d.z*9)+12*std::sin(d.y*9000)*std::cos(d.x*7000); }
    double warmth(Vec d) const override { return 30-45*d.y*d.y; }
    void fill(const planet::Tile& t, int n, double* h, planet::Cover* c) const override {
        for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) { const Vec d=t.at(double(i)/n,double(j)/n); *h++=height(d,1); planet::Cover q; const double v=.5+.5*std::sin(d.x*50)*std::sin(d.z*43); q.trees=std::uint8_t(230*v); q.grass=std::uint8_t(220*(1-v*.6)); q.sand=v<.3 ? 120 : 0; q.snow=std::fabs(d.y)>.97 ? 200 : 0; *c++=q; } }
};
/// Answers at once instead of the workers.
void answer(Fauna& f, const planet::Surface& s) { const auto asks=f.asks(); std::vector<std::uint8_t> b; for (const auto& a:asks) { b.clear(); growFauna(s,a.tile,b); f.give(a.tile,b.data(),b.size()); } }
double metres(Vec a, Vec b) { return length(a-b)*6371000; }
}

int main(int argc, char** argv) {
    std::ifstream in(argc>1 ? argv[1] : "examples/world/fauna.json"); std::stringstream text; text<<in.rdbuf(); const std::string all=text.str(); const planet::Json table(all);
    const Toy toy; const Fauna::Height ground=[&](Vec d, double& h) { h=toy.height(d,1); return true; };
    int seen=0;
    const std::vector<const char*> bodies=argc>2 ? std::vector<const char*>(argv+2,argv+argc) : std::vector<const char*>{"earth","kepler-452b","planet-of-an-f-star-hypothetical","super-earth-of-a-k-star-hypothetical","life-aera","life-nox","life-grava","life-lethe","life-vihor","life-quartz"};
    for (const char* body:bodies) {
        auto kinds=faunaKinds(table,body); if (kinds.empty()) { check(false,std::string(body)+" has nobody"); continue; } check(kinds.size()>=(argc>2 ? 1u : 3u),std::string(body)+": no kinds"); for (std::size_t i=0;i<kinds.size();++i) kinds[i].beast=int(i);
        const auto lands=kinds; const auto home=lands.empty() || lands[0].lands.empty() || argc<3 ? Fauna::Land{-5,-5,33,33} : lands[0].lands[0]; const double homeLat=(home.south+home.north)/2, homeLon=(home.west+home.east)/2; Fauna f; f.set(toy.radius(),7,kinds);
        for (int k=0;k<f.kinds();++k) {
            const std::string name=std::string(body)+" "+table.word("planets."+std::string(body)+".kinds."+std::to_string(k)+".file");
            f.seek(k,planet::direction(10,20)); Fauna::Found at; int turns=0;
            while (!f.found(at) && ++turns<4000) { f.step(planet::direction(10,20),planet::direction(10,20),1e6,0,ground); answer(f,toy); }
            check(at.kind==k,name+" is not found"); if (at.kind!=k) continue;
            ++seen; const auto& kind=lands[std::size_t(k)];
            if (!kind.lands.empty()) { const double a=planet::latitude(at.dir), o=planet::longitude(at.dir); check(std::any_of(kind.lands.begin(),kind.lands.end(),[&](const auto& l) { return a>=l.south && a<=l.north && o>=l.west && o<=l.east; }),name+" is out of its land"); }
            check(toy.height(at.dir,1)>1.5,name+" stands in the sea");
            // Two minutes beside them.
            std::map<std::uint32_t,Beast> last; double slip=0; std::set<Deed> deeds; const double dt=1/30.;
            for (int i=0;i<3600;++i) {
                const auto& list=f.step(at.dir,at.dir,5,dt,ground); answer(f,toy); if (i<3) { last.clear(); for (const auto& b:list) last[b.id]=b; continue; }
                bool here=false; for (const auto& b:list) { if (b.kind!=k) continue; here=true; deeds.insert(b.act); check(std::isfinite(b.dir.x+b.heading+b.phase+b.lift) && (b.size>.4 || kind.rooted()) && b.size<1.2,name+": numbers");
                    const auto l=last.find(b.id); if (l!=last.end()) { const double way=metres(b.dir,l->second.dir); if (kind.flies()) { check(metres(b.dir,at.dir)>1300 || way<kind.speed*dt*1.5+.01,name+" jumps"); check(b.lift>=1.5 && b.lift<kind.top+60,name+" flies too low or too high"); } else slip=std::max(slip,std::fabs(way-(b.phase-l->second.phase)*kind.stride*b.size)); } }
                check(here,name+" is gone"); last.clear(); for (const auto& b:list) last[b.id]=b; }
            check(slip<.004,name+": feet slide "+std::to_string(slip)); check(kind.rooted() || deeds.size()>=2,name+" does one thing only");
            if (kind.rooted()) { double low=1e9, high=0; int n=0; for (const auto& [id,b]:last) if (b.kind==k && metres(b.dir,at.dir)<kind.spread) { ++n; low=std::min(low,metres(b.dir,at.dir)); high=std::max(high,metres(b.dir,at.dir)); check(b.act==Deed::Stand,name+" does not stand"); }
                check(n>=kind.least/2 && low<.1 && high>kind.spread*.6,name+": a grove of "+std::to_string(n)+" from "+std::to_string(low)+" to "+std::to_string(high)); }
            if (!kind.flies()) { double least=1e9; std::vector<Beast> own; for (const auto& [id,b]:last) if (b.kind==k) own.push_back(b); for (std::size_t i=0;i<own.size();++i) for (std::size_t j=0;j<i;++j) least=std::min(least,metres(own[i].dir,own[j].dir)/kind.length); check(least>.3,name+": one stands in another "+std::to_string(least)); }
        }
        // Coming down from sixty kilometres: who stands below is known, and so are the models to fetch, before anybody can be seen.
        {
            Fauna c; c.set(toy.radius(),7,kinds); const Vec g=planet::direction(homeLat,homeLon); double known=0, first=0; std::set<std::uint32_t> ids;
            for (double h=70000;h>20;h*=.97) { const auto& list=c.step(g,g,h,1/30.,ground); answer(c,toy); if (!known && !c.present().empty()) known=h;
                for (const auto& e:list) if (ids.insert(e.id).second) { const double far=std::hypot(metres(e.dir,g),h), pixels=e.size*.5*std::hypot(std::max(lands[std::size_t(e.kind)].length,1.2),lands[std::size_t(e.kind)].tall)*1.1/far/.0006; if (!first) first=h; check(pixels<2.5,std::string(body)+": somebody comes before the eye, "+std::to_string(pixels)+" pixels"); } }
            check(known>50000 && first>0 && first<Fauna::kFar+300,std::string(body)+": known from "+std::to_string(known)+", seen from "+std::to_string(first));
        }
        // From another side and height the same herds stand in the same places.
        Fauna a, b; a.set(toy.radius(),7,kinds); b.set(toy.radius(),7,kinds); const Vec p=planet::direction(homeLat,homeLon), q=planet::direction(homeLat-.006,homeLon+.007);
        for (int i=0;i<3;++i) { a.step(p,p,20,0,ground); answer(a,toy); b.step(q,q,900,0,ground); answer(b,toy); }
        std::set<std::pair<int,long long>> x, y; const auto put=[&](auto& s, const std::vector<Beast>& l) { for (const auto& e:l) if (metres(e.dir,p)<1000) s.insert({e.kind,std::llround(e.dir.x*6371000*10)*1000003+std::llround(e.dir.y*6371000*10)}); };
        put(x,a.step(p,p,20,0,ground)); put(y,b.step(q,q,900,0,ground)); check(x==y,std::string(body)+": the herds hang on the camera");
    }
    std::printf("%d kinds found and followed, %d faults\n",seen,bad); return bad!=0;
}
