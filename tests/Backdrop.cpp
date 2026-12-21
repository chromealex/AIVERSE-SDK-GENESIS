// The backdrop of a place (src/Backdrop.h) on synthetic maps: swarms stay in their biome, month
// and hours and near the ground or the surface; deep swimmers stay in their zone between bed and
// surface, and some rise at night; reefs stand only where their builders have light, vents only on
// the deep floor; a frame is a pure function of place and time. Then the bodies genesis_wild draws
// (examples/scene/RegionalForms.h): each biome's evolved line, and the zones' own swimmers.
#include "Backdrop.h"
#include "RegionalForms.h"
#include "Wild.h"
#include "engine/platform/Plugins.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>

using namespace aiverse;
namespace g=aiverse::genesis;
namespace bd=g::backdrop;
namespace bm=g::biome;
namespace dp=g::depths;
using I=std::int64_t;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(std::string(#test)+" at line "+std::to_string(__LINE__)); } while(false)

namespace {
std::string dumped;
void note(const std::string& name,I a,I b,I c) {
    dumped+=name+" "+std::to_string(a)+" "+std::to_string(b)+" "+std::to_string(c)+"\n";
}
bool same(const bd::Mote& a,const bd::Mote& b) {
    return a.xMm==b.xMm && a.yMm==b.yMm && a.zMm==b.zMm && a.kind==b.kind && a.salt==b.salt && a.glowPermille==b.glowPermille;
}

// A slope from a beach at x = 0 down to 9 m at x = 90 m, land rising to the west.
I slope(I x,I) { return std::clamp<I>(-x/10,-9000,4000); }

// A map whose latitude is that of a biome of this kind, so the sea or the land under x is that biome.
bd::Backdrop at(const bm::Atlas& a,bm::Kind kind,int& id) {
    id=-1;
    for (const auto& b:a.biomes) if (b.kind==kind) { id=b.id; break; }
    CHECK(id>=0);
    const auto* cell=g::landscape::anchor(a,id);
    CHECK(cell);
    g::landscape::Layout l;
    l.originLatTenths=cell->latTenths;
    l.tenthsPerKm=1;                       // one latitude over the whole map
    l.baseElevationM=std::max<I>(cell->elevationM,0);
    l.baseHeightMm=1000;
    l.planetMetresPerMetre=bm::marine(kind) ? 100 : 1;
    if (kind==bm::Kind::ocean || kind==bm::Kind::seaIce) l.planetMetresPerMetre=1000;
    if (cell->ground==bm::Ground::leeward) l.leewardXMm=-100000000;
    return bd::Backdrop(a,g::landscape::Map(a,l),bd::basin(0,100000,5000,slope));
}

void swarms(const bm::Atlas& a) {
    int id=0;
    const auto forest=at(a,bm::Kind::rainforest,id);
    CHECK(forest.basinMm()==9000 && !forest.column(id));
    const I day=a.planet.dayHours*10;
    auto kinds=[&](const bd::Backdrop& drop,I x,int month,I hour) {
        std::vector<bd::Mote> out;
        drop.motes(x,0,26000,month,hour,123456,1000,900,slope,out);
        std::map<g::micro::Kind,int> n;
        for (const auto& m:out) {
            ++n[m.kind];
            const I ground=slope(m.xMm,m.zMm);
            CHECK(drop.map().biome(m.xMm,m.zMm,ground)==m.biome);
            if (bm::marine(a.biomes[std::size_t(m.biome)].kind)) CHECK(m.yMm<drop.seaMm() && m.yMm>ground);
            else CHECK(m.yMm>=ground && m.yMm<ground+6000);
            CHECK(std::abs(m.dxMm)<2000 && std::abs(m.dzMm)<2000);
        }
        CHECK(out.size()<=900);
        note("swarms",month,hour,I(out.size()));
        return n;
    };
    using K=g::micro::Kind;
    auto noon=kinds(forest,-30000,3,day/2), dusk=kinds(forest,-30000,3,day*79/100), night=kinds(forest,-30000,3,0);
    CHECK(noon[K::ants]>0 && noon[K::butterflies]>0 && noon[K::midges]==0 && noon[K::moths]==0);
    CHECK(dusk[K::midges]>50 && dusk[K::fireflies]>10);
    CHECK(night[K::moths]>0 && night[K::ants]==0 && night[K::butterflies]==0);
    // The reef sparkles at night only; cold seas carry krill by day.
    const auto reef=at(a,bm::Kind::reef,id);
    CHECK(kinds(reef,40000,3,0)[K::seaSparkle]>50 && kinds(reef,40000,3,day/2)[K::seaSparkle]==0);
    const auto ice=at(a,bm::Kind::seaIce,id);
    I krill=0;
    for (int m=0;m<12;++m) krill+=kinds(ice,40000,m,day/2)[K::krill];
    CHECK(krill>50);
    // The tundra is empty in winter.
    const auto tundra=at(a,bm::Kind::tundra,id);
    std::set<I> months;
    for (int m=0;m<12;++m) { I n=0; for (const auto& [k,c]:kinds(tundra,-30000,m,day/2)) n+=c; if (n>0) months.insert(m); }
    CHECK(!months.empty() && months.size()<=8);
    // The same moment twice is the same frame, and a moment later nothing has jumped.
    std::vector<bd::Mote> one, two, later;
    forest.motes(-30000,0,20000,3,day/2,5000,1000,900,slope,one);
    forest.motes(-30000,0,20000,3,day/2,5000,1000,900,slope,two);
    forest.motes(-30000,0,20000,3,day/2,5050,1000,900,slope,later);
    CHECK(!one.empty() && one.size()==two.size() && std::equal(one.begin(),one.end(),two.begin(),same));
    std::map<std::uint32_t,bd::Mote> by;
    for (const auto& m:later) by[m.salt]=m;
    int followed=0, on=0;
    for (const auto& m:one) if (const auto it=by.find(m.salt); it!=by.end()) {
        ++followed;
        on+=it->second.xMm==m.xMm+m.dxMm && it->second.zMm==m.zMm+m.dzMm;
    }
    CHECK(followed*10>int(one.size())*9 && on*10>followed*9);
    // A budget is kept, and what it keeps is the nearest.
    forest.motes(-30000,0,20000,3,day*79/100,5000,1000,40,slope,two);
    CHECK(two.size()==40);
}

void zones(const bm::Atlas& a) {
    int id=0;
    const auto sea=at(a,bm::Kind::seaIce,id);
    const auto* c=sea.column(id);
    CHECK(c && c->layers.size()==4);
    // The column fills the basin.
    CHECK(sea.planetM(*c,9000)==c->floorM && sea.mapMm(*c,c->floorM)==9000);
    // Light only falls with depth, red goes first.
    I last=1001;
    for (I d=0;d<=9000;d+=300) {
        const auto w=sea.water(id,d);
        CHECK(w.lightPermille<=last && w.color[0]<=w.color[1] && w.color[1]<=w.color[2]);
        last=w.lightPermille;
    }
    CHECK(sea.water(id,0).lightPermille==1000 && last==0);
    std::vector<bd::Dweller> noon, night;
    std::map<dp::Zone,int> n;
    std::set<std::uint64_t> ids;
    int risen=0, glowing=0;
    for (I z=-200000;z<=200000;z+=50000) {
        sea.dwellers(80000,z,30000,500,777000,400,slope,noon);
        sea.dwellers(80000,z,30000,0,777000,400,slope,night);
        for (const auto& w:noon) {
            ++n[w.zone];
            glowing+=w.glows;
            ids.insert(w.id);
            const I bed=slope(w.xMm,w.zMm);
            CHECK(!w.risen && w.yMm>bed && w.yMm<sea.seaMm());
            const auto& l=sea.column(w.biome)->layers[std::size_t(w.layer)];
            CHECK(l.zone==w.zone && w.zone!=dp::Zone::sunlit);
            const I deep=sea.planetM(*sea.column(w.biome),sea.seaMm()-w.yMm), slack=sea.planetM(*c,200);
            if (w.zone!=dp::Zone::floor) CHECK(deep>=l.topM-slack && deep<=l.bottomM+slack);
            else CHECK(w.yMm-bed<400);
        }
        for (const auto& w:night) risen+=w.risen;
    }
    note("zones",n[dp::Zone::twilight],n[dp::Zone::dark],n[dp::Zone::floor]);
    note("night",risen,glowing,I(ids.size()));
    CHECK(n[dp::Zone::twilight]>10 && n[dp::Zone::dark]>10 && n[dp::Zone::floor]>5 && risen>5 && glowing>10);
    // No sea on the hill.
    sea.dwellers(-300000,0,30000,500,0,400,slope,noon);
    CHECK(noon.empty());
}

void stands(const bm::Atlas& a) {
    int id=0;
    const auto reef=at(a,bm::Kind::reef,id);
    const auto* c=reef.column(id);
    CHECK(c && c->reef.present);
    std::vector<bd::Stand> out;
    int corals=0;
    for (I x=0;x<=90000;x+=15000) {
        reef.stands(x,0,20000,400,slope,out);
        for (const auto& s:out) {
            CHECK(s.kind!=bd::Growth::vent && s.yMm==slope(s.xMm,s.zMm) && s.yMm+s.heightMm<reef.seaMm());
            CHECK(reef.planetM(*c,reef.seaMm()-s.yMm)<=c->reef.builderDepthM);
            ++corals;
        }
    }
    const auto ocean=at(a,bm::Kind::ocean,id);
    int vents=0;
    for (I z=-600000;z<=600000;z+=40000) {
        ocean.stands(120000,z,30000,400,slope,out);
        for (const auto& s:out) { CHECK(s.kind==bd::Growth::vent && ocean.seaMm()-s.yMm>=5400); ++vents; }
    }
    note("stands",corals,vents,0);
    CHECK(corals>50 && vents>5);
}

// What genesis_wild draws: bodies only, never who lives where.
void bodies() {
    namespace sc=g::scene;
    using N=g::bodyplan::Niche;
    // A dense, oxygen-rich world and a light one: there evolution's lines differ from the cheapest plans.
    int differ=0;
    for (const auto& [mg,pa]:std::vector<std::pair<I,I>>{{1000,101325},{380,101325},{1000,300000}}) {
        bm::Planet p;
        p.env.gravity_mg=mg; p.env.pressure_Pa=pa;
        if (pa>200000) { p.env.temperature_C=18; p.env.oxygen_permille=300; }
        const auto a=bm::atlas(p);
        const auto e=sc::evolvedForms(a);
        CHECK(e.lines>20 && e.atlas.biomes.size()==a.biomes.size());
        for (std::size_t i=0;i<a.biomes.size();++i) for (auto n:g::bodyplan::niches) {
            const auto& was=a.biomes[i].animals[std::size_t(n)];
            const auto& is=e.atlas.biomes[i].animals[std::size_t(n)];
            CHECK(is.present==was.present && is.densityMilli==was.densityMilli && is.intakeMgM2==was.intakeMgM2);
            if (is.present) CHECK(is.plan.viable);
        }
        note("evolved",mg,e.lines,e.differ);
        differ+=e.differ;
    }
    CHECK(differ>0);
    // Earth's request through the plugin: the palette holds local bodies and those of the deep zones.
    plugins::Result world;
    plugins::call("genesis","world",R"({"preset":"earth","creatures":[{"role":"producer"},{"role":"grazer"},{"role":"predator"}]})",
                  [&](const plugins::Result& r) { world=r; });
    plugins::pump();
    CHECK(world.ok);
    const auto spec=sc::readWorld(world.data);
    std::shared_ptr<const bm::Atlas> atlas;
    g::landscape::Map map;
    const auto ground=sc::forageGround(spec,&atlas,&map);
    CHECK(atlas && map.valid() && &map.atlas()==atlas.get());
    const auto height=[&](I x,I z) { return I(std::lround(ground.height(float(x)*.001f,float(z)*.001f)*1000.f)); };
    const bd::Backdrop drop(*atlas,map,bd::basin(map.layout().seaHeightMm,600000,24000,height));
    const auto seas=drop.seas(600000,24000,height);
    CHECK(!seas.empty());
    auto breeds=sc::breeds(spec,"genesis-scene-0");
    const auto base=breeds.size();
    sc::RegionalForms forms;
    forms.append(breeds,spec,sc::evolvedForms(*atlas).atlas);
    const auto local=breeds.size();
    forms.appendSea(breeds,spec,*atlas,drop,seas);
    CHECK(local>base && breeds.size()>local && breeds.size()<=local+std::size_t(sc::RegionalForms::seaForms));
    std::set<int> used;
    for (int b:seas) for (int k=0;k<4;++k) {
        const int form=forms.seaBiome(b,k);
        CHECK(form<0 || std::size_t(form)>=atlas->biomes.size());
        if (form<0) continue;
        const int slot=forms.slot(N::swimmer,form);
        CHECK(slot>=0 && breeds[std::size_t(slot)].niche==N::swimmer && forms.slot(N::grazer,form)<0);
        used.insert(slot);
    }
    CHECK(used.size()>=2 && forms.seaBiome(-1,1)<0 && forms.seaBiome(map.biome(0,0,height(0,0)),1)<0);
    note("palette",I(base),I(local-base),I(breeds.size()-local));
}
} // namespace

int main(int argc,char** argv) {
    try {
        plugins::configureGame(R"({"plugins":{"genesis":{}}})");
        const auto earth=bm::atlas({});
        swarms(earth);
        zones(earth);
        stands(earth);
        bodies();
        if (argc>1) std::ofstream(argv[1])<<dumped;
        std::cout<<dumped;
    } catch (const std::exception& e) { std::cerr<<e.what()<<"\n"; return 1; }
    return 0;
}
