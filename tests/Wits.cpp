// Where the mind of a people lives (src/Wits.h) and the bodies that come of it (src/MindBand.h): the reckoning gives the numbers it promises, every one of the
// four answers comes up among invented planets, each with its reasons and within its bounds, the same twice; the bodies stay whole: no more bones than a skin
// may know, clips that turn and do not stretch, nothing far under the ground, copies for a distance.
#include "src/Bestiary.h"
#include <cstdio>
#include <future>
#include <stdexcept>
#include <string>
#include <vector>

using namespace aiverse::genesis;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(std::string(#test)+" at line "+std::to_string(__LINE__)); } while(false)

namespace {
constexpr int kPlanets=8;
bestiary::Input planet(int i) {
    static constexpr int gravity[kPlanets]{420,700,900,1000,1300,1800,2100,2400}, warm[]{16,4,31,-12}, rain[]{150,700,1800}; bestiary::Input in; in.seed=std::uint64_t(i)*7919+17; auto& e=in.planet.env;
    e.gravity_mg=gravity[i]; e.temperature_C=warm[i%4]; e.rain_mm=rain[i%3]; e.pressure_Pa=101325*(i==1 ? 9 : 1+i%2); in.airKg=1.2*double(e.pressure_Pa)/101325; in.starK=i%2 ? 3600 : 5800; return in;
}
/// The beasts of every planet are worked out once, side by side; who lives there depends on the guest too.
const std::vector<minds::Forebear>& beasts(int i) {
    static const auto all=[] { std::vector<std::future<std::vector<minds::Forebear>>> work; for (int k=0;k<kPlanets;++k) work.push_back(std::async(std::launch::async,[k] { return bestiary::forebears(bestiary::make(planet(k))); })); std::vector<std::vector<minds::Forebear>> out; for (auto& w:work) out.push_back(w.get()); return out; }(); return all[std::size_t(i)];
}
std::string guest(int i) { return "guest"+std::to_string(i); }
minds::Shape people(int i) { const auto in=planet(i%kPlanets); return minds::look(in.planet,own::seed(in.seed,guest(i)),in.starK,in.ageGyr,in.airKg,beasts(i%kPlanets)); }

void reckoning() {
    CHECK(std::fabs(minds::wits::feeds(20,.24)-71)<1 && std::fabs(minds::wits::feeds(20,.60)-21)<1);
    const auto air=minds::wits::link({},false,false), sea=minds::wits::link({},true,false), lit=minds::wits::link({},false,true);
    CHECK(air.metres>8 && air.metres<9 && sea.metres>37 && sea.metres<38 && lit.metres>air.metres);
    minds::Causes heavy; heavy.G=2; CHECK(std::fabs(minds::wits::flies({})-16)<.1 && std::fabs(minds::wits::flies(heavy)-2)<.1);
}

struct Found { int count[4]{}, at[4]{-1,-1,-1,-1}; };
Found many() {
    Found f; for (int i=0;i<1600;++i) { const auto m=people(i), again=people(i); if (!m.present) continue; const int k=int(m.wits); ++f.count[k]; if (f.at[k]<0) f.at[k]=i;
        CHECK(m.wits==again.wits && m.massKg==again.massKg && m.swarm==again.swarm && m.why.size()==again.why.size()); CHECK(m.massKg>0 && std::isfinite(m.massKg) && m.heightM>0 && std::isfinite(m.heightM)); for (const auto& r:m.why) CHECK(!r.trait.empty() && !r.reason.empty());
        if (m.wits==minds::Wits::pack) CHECK(m.swarm>=3 && m.swarm<=11 && m.unitKg<minds::wits::feeds(20,.24) && m.lift<=0 && m.linkM>0 && m.keeps<m.swarm && m.why[0].trait.starts_with("Один ум на"));
        if (m.wits==minds::Wits::colony) CHECK(m.colony==m.zooids[0]+m.zooids[1]+m.zooids[2]+m.zooids[3] && m.zooids[0]>0 && m.zooids[2]>0 && m.zooids[3]>0 && (m.still || m.zooids[1]>0) && m.swarm==1 && (m.lift<=0 || m.bagM3>0));
        if (m.wits==minds::Wits::pair) CHECK(m.mate.size()==1 && m.mate[0].mate.empty() && m.massKg>m.mate[0].massKg*2); else CHECK(m.mate.empty()); }
    return f;
}

void whole(int at) {
    auto in=planet(at%kPlanets); in.who=guest(at); auto alone=in; in.strange=true; const auto kin=bestiary::kindredFor(in,bestiary::make(alone)); CHECK(!kin.empty()); const auto& g=kin[0].genome; const auto b=creature::make(g);
    CHECK(b.bones.size()<=64 && b.bones[0].parent<0 && b.copies.size()>1); for (std::size_t i=1;i<b.bones.size();++i) CHECK(b.bones[i].parent>=0 && b.bones[i].parent<int(i));
    for (const auto& c:b.clips) { CHECK(c.turns.size()==b.bones.size()); for (const auto& t:c.turns) for (const auto& q:t) CHECK(std::fabs(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w-1)<1e-3); }
    for (const auto& copy:b.copies) for (const auto& s:copy) for (const auto& p:s.points) { CHECK(std::isfinite(p.p.x+p.p.y+p.p.z+p.n.x+p.n.y+p.n.z)); CHECK(p.p.y>(s.what<10 ? -.04 : -.12)*g.trunk); double sum=0; for (int j=0;j<4;++j) { CHECK(p.joint[j]<b.bones.size()); sum+=p.weight[j]; } CHECK(std::fabs(sum-1)<1e-3); }
}
} // namespace

int main() try {
    reckoning(); const auto f=many(); std::printf("one %d, pack %d, colony %d, pair %d\n",f.count[0],f.count[1],f.count[2],f.count[3]); CHECK(f.count[0]>f.count[1]+f.count[2]+f.count[3]); std::vector<std::future<void>> work; for (int k=1;k<4;++k) { CHECK(f.at[k]>=0); work.push_back(std::async(std::launch::async,whole,f.at[k])); } for (auto& w:work) w.get(); std::puts("wits ok"); return 0;
} catch (const std::exception& e) { std::fprintf(stderr,"wits: %s\n",e.what()); return 1; }
