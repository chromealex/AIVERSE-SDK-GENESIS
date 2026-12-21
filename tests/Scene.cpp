// Demo scene model checks (examples/scene/Herd.h), headless, in both numeric modes:
// the packaged plugin's `world` reply drives terrain, grove, herd and hunters; the herd
// mirrors the ecosystem's living individuals; everything stays on the ground; a run repeats.
// Every niche behaves from its planet plan (src/Behavior.h): grazers herd and flee, predators
// stalk and chase, flyers stay in the air and land on dry ground, swimmers stay in water,
// crawlers on land. With a path argument the planet's behaviour parameters are written there,
// and CTest compares the files of the two numeric modes.
#include "Herd.h"
#include "Lineage.h"
#include "engine/platform/Plugins.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>

using namespace aiverse;
using namespace aiverse::genesis::scene;
namespace bodyplan=aiverse::genesis::bodyplan;
namespace behavior=aiverse::genesis::behavior;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

namespace {
std::string world(const std::string& args) {
    int calls=0;
    plugins::Result result;
    plugins::call("genesis","world",args,[&](const auto& r){ ++calls; result=r; });
    plugins::pump();
    plugins::pump();
    CHECK(calls==1 && result.ok);
    return result.data;
}

std::string request(const char* preset) {
    return std::string(R"({"preset":")")+preset+
        R"(","creatures":[{"role":"producer"},{"role":"grazer"},{"role":"predator"}]})";
}

struct Run {
    unsigned long long hash=1469598103934665603ULL;
    I alive=0, spawned=0, removed=0, hunters=0, flyers=0, swimmers=0, crawlers=0;
    I chases=0, catches=0, flushes=0, scatters=0, flights=0, landings=0;
    double moved=0, tickUs=0, fled=0;
};

void mix(Run& r,long long x) { for (int i=0;i<8;++i) { r.hash^=(x>>(8*i))&255; r.hash*=1099511628211ULL; } }

// Run 120 s of scene time and check the invariants after every ecosystem window.
// clocked: a whole year and four days pass in the run (migrations, nights).
Run run(const Spec& spec,const std::string& seed,bool clocked=false) {
    Herd herd(spec,seed);
    Run out;
    const auto t0=std::chrono::steady_clock::now();
    constexpr I ticks=3600;
    for (I t=0;t<ticks;++t) {
        if (clocked) herd.setClock(t*1000/ticks,t*1000/900);
        herd.tick();
        // Distance walked by the herd, per individual on average.
        double sum=0; I n=0;
        herd.world().each<Creature,Motion>([&](Entity,Creature&,Motion& m) { sum+=m.speed*Herd::kDt; ++n; });
        if (n) out.moved+=sum/double(n);
        if (herd.stats().ticks%Herd::kTicksPerWindow) continue;
        // The visible herd is exactly the ecosystem's living individuals, with their genes.
        const auto& s=herd.population();
        std::set<I> living;
        for (const auto& l:s.life) living.insert(l.id);
        std::set<I> shown;
        herd.world().each<Creature,Motion>([&](Entity,Creature& c,Motion& m) {
            CHECK(living.count(c.id) && shown.insert(c.id).second);
            for (const auto& n:s.nodes) if (n.id==c.id) CHECK(n.genes==c.genes);
            // On the ground, inside the arena, above deep water.
            CHECK(std::fabs(m.y-herd.heightAt(m.x,m.z))<1e-4f);
            CHECK(std::fabs(m.x)<=Herd::kArena && std::fabs(m.z)<=Herd::kArena);
            CHECK(m.y>=herd.seaLevel()-.4f);
            CHECK(c.scale>.5f && c.scale<1.5f && c.legScale>=.75f && c.legScale<=1.25f);
            CHECK(c.stamina>=0.f && c.stamina<=1.f && c.alarm>=0.f && c.alarm<=3.f);
            out.fled+=c.alarm>0;
            CHECK(!(c.away && c.resting));
        });
        // The other niches stay in their medium.
        herd.world().each<Critter,Motion>([&](Entity,Critter& c,Motion& m) {
            const float ground=herd.heightAt(m.x,m.z), sea=herd.seaLevel();
            CHECK(std::isfinite(m.x) && std::isfinite(m.y) && std::isfinite(m.z));
            switch (c.niche) {
                case bodyplan::Niche::flyer:
                    CHECK(m.y>=ground-1e-4f);
                    if (c.mode==Mode::perched) { CHECK(std::fabs(m.y-ground)<1e-4f && ground>sea); ++out.landings; }
                    if (c.mode==Mode::cruise) out.flights+=m.y>std::max(ground,sea)+1.f;
                    break;
                case bodyplan::Niche::swimmer:
                    CHECK(m.y<sea && m.y>herd.floorAt(m.x,m.z) && sea-herd.floorAt(m.x,m.z)>=.3f);
                    CHECK(std::fabs(m.x)<=Herd::kSea && std::fabs(m.z)<=Herd::kSea);
                    break;
                default:
                    CHECK(std::fabs(m.y-ground)<1e-4f && ground>=sea);
                    break;
            }
        });
        CHECK(shown==living);
        CHECK(I(shown.size())<=s.config.capacity);
    }
    out.tickUs=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t0).count()/double(ticks);
    herd.world().each<Creature,Motion>([&](Entity,Creature& c,Motion& m) {
        mix(out,c.id); mix(out,std::lround(m.x*1000)); mix(out,std::lround(m.z*1000));
    });
    herd.world().each<Hunter,Motion>([&](Entity,Hunter& k,Motion& m) {
        ++out.hunters;
        CHECK(std::fabs(m.y-herd.heightAt(m.x,m.z))<1e-4f);
        CHECK(k.stamina>=0.f && k.stamina<=1.f);
        mix(out,std::lround(m.x*1000));
    });
    herd.world().each<Critter,Motion>([&](Entity,Critter& c,Motion& m) {
        out.flyers+=c.niche==bodyplan::Niche::flyer;
        out.swimmers+=c.niche==bodyplan::Niche::swimmer;
        out.crawlers+=c.niche==bodyplan::Niche::crawler;
        mix(out,std::lround(m.x*1000)); mix(out,std::lround(m.y*1000)); mix(out,std::lround(m.z*1000));
    });
    const auto& st=herd.stats();
    out.chases=st.chases; out.catches=st.catches; out.flushes=st.flushes; out.scatters=st.scatters;
    out.alive=herd.stats().alive;
    out.spawned=herd.stats().spawned;
    out.removed=herd.stats().removed;
    CHECK(herd.stats().windows==ticks/Herd::kTicksPerWindow);
    return out;
}
// The grove is the planet's plant plans: every viable layer is planted where it can grow. With
// biomes (Landscape.h) every plant is its own biome's plan of that layer, grown inside that biome
// or its ecotone; without, the world reply's plans everywhere.
void grove(const Spec& spec) {
    CHECK(!spec.plants.empty() && spec.plant("ground"));
    Place flat;
    flat.biomes=false;
    for (const Place& place:{Place{},flat}) {
        Herd herd(spec,"scene-check",place);
        const bool biomes=herd.atlas()!=nullptr;
        const std::size_t kinds=biomes ? herd.flora().size() : spec.plants.size();
        std::vector<I> count(kinds,0);
        const float sea=herd.seaLevel();
        I far=0, total=0;
        herd.world().each<Tree>([&](Entity,Tree& t) {
            CHECK(t.layer>=0 && std::size_t(t.layer)<kinds);
            ++count[std::size_t(t.layer)];
            const auto& p=biomes ? herd.flora()[std::size_t(t.layer)].plant : spec.plants[std::size_t(t.layer)];
            CHECK(std::fabs(t.y-herd.heightAt(t.x,t.z))<1e-4f);
            if (p.layer=="aquatic") CHECK(t.y<sea);
            else CHECK(t.y>=sea+.4f);
            if (biomes) {
                // Inside its biome, or within the ecotone of a border with it.
                const int b=herd.flora()[std::size_t(t.layer)].biome;
                bool near=herd.biomeAt(t.x,t.z)==b;
                for (float dx=-4.f;dx<=4.f && !near;dx+=2.f) for (float dz=-4.f;dz<=4.f && !near;dz+=2.f) near=herd.biomeAt(t.x+dx,t.z+dz)==b;
                far+=!near;
                ++total;
            }
        });
        if (biomes) {
            CHECK(far*20<=total);   // the ecotone jitter is 3.5 m: almost all within 4 m of their biome
            I trees=0;
            for (std::size_t i=0;i<kinds;++i) if (herd.flora()[i].plant.layer=="canopy") trees+=count[i];
            CHECK(trees>0);
        } else
            for (std::size_t i=0;i<spec.plants.size();++i)
                if (spec.plants[i].layer!="aquatic") CHECK(count[i]>0);
    }
}
} // namespace

// Baked breeds (Lineage.h): one per grazer founder line and one per other viable plan, cache keys stable and integer-derived (the parity file compares them across
// numeric modes, so both modes share one cache), and an individual's look is its genes relative to its line.
void breedChecks(const Spec& spec,const char* preset,std::string& parity) {
    const auto list=breeds(spec,"genesis-scene-0");
    const auto again=breeds(spec,"genesis-scene-0");
    CHECK(list.size()==again.size());
    std::set<std::string> keys;
    int lines=0;
    for (std::size_t i=0;i<list.size();++i) {
        const auto& b=list[i];
        CHECK(b.key==again[i].key && b.key.size()==16);
        CHECK(b.key==bakeKey(b.vector,b.seed,b.gravityMilliG,b.walk,b.loft,b.coat));
        // Flyers with feathers wear the plumage of their planet's coat (Coat.h); the others the plan colour.
        const bool feathered=b.niche==bodyplan::Niche::flyer && bodyplan::design(b.niche,spec.environment).cover==bodyplan::Cover::feathers;
        CHECK(b.coat.empty()!=feathered);
        if (feathered) CHECK(b.coat.find("\"cover\":\"feathers\"")!=std::string::npos && b.key!=bakeKey(b.vector,b.seed,b.gravityMilliG,b.walk,b.loft));
        CHECK(b.loft==(b.niche==bodyplan::Niche::flyer));
        CHECK(keys.insert(b.key).second);   // no two breeds share a body
        CHECK(b.walk==(b.niche!=bodyplan::Niche::swimmer));
        CHECK(b.vector.rfind("{\"version\":\"morphospace/1\"",0)==0);   // bodyplan_forms checks these plans
        if (b.niche==bodyplan::Niche::grazer) {
            ++lines;
            CHECK(b.vector==eco::vector(b.genes,ecosystemConfig(spec,"genesis-scene-0").planet));
        } else CHECK(b.vector==bodyplan::vector(bodyplan::design(b.niche,spec.environment)));
        parity+=std::string(preset)+" breed "+bodyplan::name(b.niche)+" "+std::to_string(b.line)+" "+b.key+"\n";
    }
    CHECK(lines==2);   // two founders, two baked grazer bodies
    CHECK(list.back().niche!=bodyplan::Niche::grazer || !spec.predator);
    bool hunter=false;
    for (const auto& b:list) hunter|=b.niche==bodyplan::Niche::predator;
    CHECK(hunter==spec.predator);
    auto visual=list;
    useWorldBody(visual,bodyplan::Niche::grazer,"grazer-0.glb");
    useWorldBody(visual,bodyplan::Niche::predator,"predator-0.glb");
    CHECK(visual.size()+1==list.size());
    CHECK(visual.front().worldGlb=="grazer-0.glb");
    CHECK(visual.front().key==list.front().key && list.front().worldGlb.empty());
    for (const auto& b:visual) {
        if (b.niche==bodyplan::Niche::grazer) CHECK(b.line==0);
        else if (b.niche==bodyplan::Niche::predator) CHECK(hunter && b.worldGlb=="predator-0.glb");
        else CHECK(b.worldGlb.empty());
    }
    std::vector<Breed> absent;
    useWorldBody(absent,bodyplan::Niche::grazer,"grazer-0.glb");
    CHECK(absent.empty());
    // Another gravity is another gait, so another bake.
    auto heavier=spec;
    heavier.gravityMilliG+=200;
    CHECK(breeds(heavier,"genesis-scene-0")[0].key!=list[0].key);
    // Look: the line's own genes change nothing; bigger, longer-legged, brighter individuals show it.
    const auto& line=list[0].genes;
    const auto color=spec.plan(bodyplan::Niche::grazer).color;
    CHECK(color==bodyplan::design(bodyplan::Niche::grazer,spec.environment).color);   // the reply's plan colour reads back
    const auto same=look(line,line,color);
    CHECK(same.scale==1.f && same.legs==1.f && same.tint[0]==1.f && same.tint[1]==1.f && same.tint[2]==1.f);
    auto big=line;
    big[eco::size]=std::min(line[eco::size]+40,255); big[eco::limbs]=std::min(line[eco::limbs]+40,255);
    big[eco::pattern]=std::min(line[eco::pattern]+40,255);
    const auto l=look(big,line,color);
    CHECK(l.scale>1.f && l.legs>1.f && l.tint[0]+l.tint[1]+l.tint[2]>3.f);   // brighter coat
    // Every individual of a run stays a plausible variation of its line's body.
    Herd herd(spec,"genesis-scene-0");
    for (int t=0;t<900;++t) herd.tick();
    herd.world().each<Creature>([&](Entity,Creature& c) {
        CHECK(c.founder==0 || c.founder==1);
        const auto& g=list[std::size_t(c.founder)];
        CHECK(g.line==int(c.founder));
        const auto v=look(c.genes,g.genes,color);
        CHECK(v.scale>.6f && v.scale<1.6f && v.legs>.7f && v.legs<1.4f);
        for (float x:v.tint) CHECK(x>.5f && x<2.f);
    });
}

// Biomes on the map, day and night, seasons (Landscape.h on the Biome.h atlas). The map's
// biome grid, the flora, the route and the activity hours are integers: they go to the parity file.
void biomes(const Spec& spec,const char* preset,std::string& parity) {
    namespace ls=aiverse::genesis::landscape;
    Herd herd(spec,"scene-check");
    const auto* at=herd.atlas();
    if (!at) { parity+=std::string(preset)+" biomes none\n"; return; }
    const int home=herd.homeBiome();
    CHECK(home>=0 && !genesis::biome::marine(at->biomes[std::size_t(home)].kind));
    CHECK(at->biomes[std::size_t(home)].animals[std::size_t(bodyplan::Niche::grazer)].present);
    for (const auto& p:herd.homePatches()) CHECK(herd.biomeAt(p.first,p.second)==home);
    // The map is a mosaic: the home biome and its neighbours, borders warped.
    std::set<int> seen;
    std::string grid;
    for (float z=-Herd::kArena;z<=Herd::kArena;z+=5.f) {
        for (float x=-Herd::kArena;x<=Herd::kArena;x+=5.f) {
            const int b=herd.biomeAt(x,z);
            seen.insert(b);
            grid+=char(b<0 ? '.' : 'A'+b%26);
        }
        grid+='|';
    }
    CHECK(seen.count(home) && seen.size()>=2);
    parity+=std::string(preset)+" biomes home="+genesis::biome::name(at->biomes[std::size_t(home)].kind)+" grid="+grid+"\n";
    for (const auto& f:herd.flora()) parity+=std::string(preset)+" flora "+std::to_string(f.biome)+" "+f.plant.layer+" "+
        std::to_string(f.plant.heightMm)+" "+std::to_string(f.plant.coverPermille)+"\n";
    // Ground looks follow the season: a biome with frost months has snow then and none in its warmest.
    const auto* map=herd.map();
    for (int b:seen) {
        if (b<0) continue;
        const auto& bio=at->biomes[std::size_t(b)];
        for (int m=0;m<12;++m) {
            const auto g=map->ground(b,m);
            CHECK(g.coverPermille>=0 && g.coverPermille<=1000 && g.snowPermille>=0 && g.snowPermille<=1000);
            if (bio.tempMilliC[std::size_t(m)]>2000 && bio.kind!=genesis::biome::Kind::ice) CHECK(g.snowPermille==0);
            parity+=std::string(preset)+" ground "+std::to_string(b)+" "+std::to_string(m)+" "+std::to_string(g.coverPermille)+" "+
                std::to_string(g.snowPermille)+" "+std::to_string(g.dryPermille)+"\n";
        }
    }
    // Active hours: the window the atlas gives, sampled over a day, adds up to its length.
    for (auto n:bodyplan::niches) {
        const auto& a=at->biomes[std::size_t(home)].animals[std::size_t(n)];
        if (!a.present) continue;
        I on=0;
        for (I d=0;d<1000;++d) on+=ls::active(a,at->planet.dayHours,d);
        const I want=a.activeHoursTenths*1000/std::max<I>(at->planet.dayHours*10,1);
        CHECK(std::abs(on-std::min<I>(want,1000))<=25);
        parity+=std::string(preset)+" active "+bodyplan::name(n)+" "+a.activity+" "+std::to_string(on)+"\n";
    }
    // Night: the herd lies down at its meadow; noon: it is up. Hunters keep their own hours.
    const auto night=[&](I day,bool withHunters=true) {
        auto sp=spec;
        sp.predator&=withHunters;
        Herd h(sp,"scene-check");
        h.setClock(at->biomes[std::size_t(home)].hemisphere<0 ? 750 : 250,day);
        for (int t=0;t<3600;++t) h.tick();
        I rest=0, all=0, perched=0, flyers=0, lying=0, hunters=0;
        h.world().each<Creature>([&](Entity,Creature& c) { rest+=c.resting; ++all; });
        h.world().each<Hunter>([&](Entity,Hunter& k) { lying+=k.resting; ++hunters; });
        h.world().each<Critter,Motion>([&](Entity,Critter& c,Motion& m) { if (c.niche==bodyplan::Niche::flyer) { ++flyers; perched+=c.mode==Mode::perched; } });
        return std::array<I,6>{rest,all,perched,flyers,lying,hunters};
    };
    const auto& grazer=at->biomes[std::size_t(home)].animals[std::size_t(bodyplan::Niche::grazer)];
    const auto& hunter=at->biomes[std::size_t(home)].animals[std::size_t(bodyplan::Niche::predator)];
    const auto& flyer=at->biomes[std::size_t(home)].animals[std::size_t(bodyplan::Niche::flyer)];
    const I midnight=0, noon=500;
    if (spec.grazerLiving && !ls::active(grazer,at->planet.dayHours,midnight) && ls::active(grazer,at->planet.dayHours,noon)) {
        const auto dark=night(midnight), day=night(noon), calm=night(midnight,false);
        std::printf("%-10s night: %lld/%lld grazers asleep (%lld/%lld without hunters), %lld/%lld flyers roosting, %lld/%lld hunters lying up; noon: %lld asleep, %lld lying up\n",
            preset,(long long)dark[0],(long long)dark[1],(long long)calm[0],(long long)calm[1],(long long)dark[2],(long long)dark[3],(long long)dark[4],(long long)dark[5],
            (long long)day[0],(long long)day[4]);
        CHECK(calm[0]*10>=calm[1]*6);      // most of the herd asleep (night hunters wake it up again and again)
        CHECK(day[0]==0);
        // The flock roosts too; night hunters flush it, so it is measured without them then.
        const auto& roost=hunter.present && ls::active(hunter,at->planet.dayHours,midnight) ? calm : dark;
        if (roost[3] && flyer.present && !ls::active(flyer,at->planet.dayHours,midnight)) CHECK(roost[2]*10>=roost[3]*7);
        if (dark[5] && hunter.present) {
            if (!ls::active(hunter,at->planet.dayHours,noon)) CHECK(day[4]>0);   // a nocturnal or crepuscular pack lies up by day
            if (ls::active(hunter,at->planet.dayHours,midnight)) CHECK(dark[4]==0);
        }
    }
    // Seasons: the herd leaves for its lean-season biome and comes back.
    if (const auto* r=herd.route(); r && spec.grazerLiving) {
        parity+=std::string(preset)+" route "+std::to_string(r->from)+" "+std::to_string(r->to)+" "+std::to_string(r->leave)+" "+
            std::to_string(r->back)+" offmap="+std::to_string(int(herd.routeOffMap()))+"\n";
        // Without hunters, so no chase scatters the herd while it is measured.
        auto calm=spec;
        calm.predator=false;
        Herd h(calm,"scene-check");
        const I leave=(I(r->leave)*1000+500)/12, back=(I(r->back)*1000+500)/12;
        h.setClock(leave,noon);
        CHECK(h.migrating() && h.stats().departures==1 && h.hereBiome()==r->to);
        for (int t=0;t<3600;++t) { h.setClock(leave,noon); h.tick(); }
        I there=0, away=0, all=0;
        const auto lean=h.leanPatches();
        h.world().each<Creature,Motion>([&](Entity,Creature& c,Motion& m) {
            ++all; away+=c.away;
            const auto& q=lean[std::size_t(c.patch)];
            there+=(m.x-q.first)*(m.x-q.first)+(m.z-q.second)*(m.z-q.second)<20.f*20.f;
            if (!h.routeOffMap()) CHECK(!c.away);
        });
        if (h.routeOffMap()) CHECK(away*10>=all*7);
        else CHECK(there*10>=all*7);
        for (const auto& q:lean) if (!h.routeOffMap()) CHECK(h.biomeAt(q.first,q.second)==r->to);
        h.setClock(back,noon);
        CHECK(!h.migrating() && h.stats().returns==1 && h.hereBiome()==home);
        for (int t=0;t<3600;++t) { h.setClock(back,noon); h.tick(); }
        I home2=0, all2=0;
        const auto homes=h.homePatches();
        h.world().each<Creature,Motion>([&](Entity,Creature& c,Motion& m) {
            ++all2; CHECK(!c.away);
            const auto& q=homes[std::size_t(c.patch)];
            home2+=(m.x-q.first)*(m.x-q.first)+(m.z-q.second)*(m.z-q.second)<20.f*20.f;
        });
        CHECK(home2*10>=all2*7);
        std::printf("%-10s migration %s -> %s (months %d..%d, %s): %lld/%lld there, %lld/%lld back home\n",preset,
            genesis::biome::name(at->biomes[std::size_t(r->from)].kind),genesis::biome::name(at->biomes[std::size_t(r->to)].kind),
            r->leave,r->back,h.routeOffMap() ? "off the map" : "on the map",(long long)(h.routeOffMap() ? away : there),(long long)all,
            (long long)home2,(long long)all2);
    }
}

int main(int argc,char** argv) try {
    std::string parity;   // behaviour parameters of every plan, compared across numeric modes
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    // Older replies without a brief still read: schema 26 shape (no traits, no predator).
    {
        const auto plain=readWorld(world(R"({"preset":"earth"})"));
        CHECK(plain.grazers>0 && plain.trees && !plain.predator);
    }
    bool rejected=false;
    try { readWorld(R"({"schema":5})"); } catch (const std::runtime_error&) { rejected=true; }
    CHECK(rejected);
    // The planet's atlas rides along with a catalogue planet (AtlasPick.h): the scene's species, plants
    // and baked bodies are the atlas species of its place, with their atlas ids and mesh vectors.
    {
        plugins::json::Value doc;
        const std::string reply=world(R"({"planet":"kepler-452b"})");
        CHECK(plugins::json::parse(reply,doc) && doc.find("atlas") && doc["atlas"]["species"].isArray());
        const auto spec=readWorld(reply);
        CHECK(spec.fromAtlas && spec.atlasLand>=0 && spec.grazerLiving && !spec.plants.empty());
        const auto list=breeds(spec,"genesis-scene-0");
        int matched=0;
        for (const auto& sp:doc["atlas"]["species"].arr) {
            if (sp["kingdom"].str()!="animal") continue;
            const auto n=bodyplan::niche(sp["group"].str());
            if (spec.atlasId[std::size_t(n)]!=sp["id"].str()) continue;
            CHECK(spec.atlasVector[std::size_t(n)]==plugins::json::dump(sp["vector"]));
            CHECK(spec.plan(n).massMg==sp["massMg"].i64(0) && spec.plan(n).legPairs==int(sp["legPairs"].i64(-1)));
            bool baked=false;
            for (const auto& b:list) if (b.niche==n && b.vector==spec.atlasVector[std::size_t(n)]) baked=true;
            CHECK(baked);
            ++matched;
            parity+="atlas "+sp["id"].str()+" "+sp["mesh"].str()+" "+std::to_string(spec.plan(n).massMg)+"\n";
        }
        CHECK(matched>=3);
        // Off by request; presets only on request.
        CHECK(!readWorld(world(R"({"planet":"kepler-452b","atlas":0})")).fromAtlas);
        CHECK(!readWorld(world(R"({"preset":"earth"})")).fromAtlas);
        CHECK(readWorld(world(R"({"preset":"earth","atlas":true})")).fromAtlas);
        // A plants-only planet: atlas plants, no animals.
        const auto plants=readWorld(world(R"({"planet":"kepler-442b"})"));
        CHECK(plants.fromAtlas && plants.noAnimals && !plants.plants.empty());
        std::printf("scene: atlas of kepler-452b in the scene, %d animal species of the atlas baked\n",matched);
    }

    std::string bakeVector;   // the Earth predator, for the scene_bake check (fast to mesh)
    for (const char* preset:{"earth","superEarth","ocean","redStar","locked","alteredAir"}) {
        const auto spec=readWorld(world(request(preset)));
        breedChecks(spec,preset,parity);
        if (std::string(preset)=="earth")
            for (const auto& b:breeds(spec,"genesis-scene-0")) if (b.niche==bodyplan::Niche::predator) bakeVector=b.vector;
        CHECK(spec.preset==preset);
        CHECK(spec.anatomy.legMm>0 && spec.anatomy.trunkMm>0);
        grove(spec);
        biomes(spec,preset,parity);
        const auto a=run(spec,"scene-check"), b=run(spec,"scene-check");
        // A clocked year keeps every invariant and repeats.
        const auto ya=run(spec,"scene-check",true), yb=run(spec,"scene-check",true);
        CHECK(ya.hash==yb.hash);
        CHECK(a.hash==b.hash && a.alive==b.alive);           // same seed, same scene
        // The scene's deer rig walks under this gravity: a real stride, hooves planted.
        genesis::gait::Options o;
        o.gravity=double(spec.gravityMilliG)/1000.;
        const auto g=genesis::gait::solve(deerRig(spec.anatomy),o);
        const double leg=double(spec.anatomy.legMm)*.001;
        CHECK(g.pattern=="lateral-walk" && g.stride>.5*leg && g.checks.minContacts>=2);
        CHECK(g.checks.maxStanceSlip<.01*leg && g.checks.maxLengthError<1e-3);
        std::printf("%-10s gait stride=%.2fm cycle=%.2fs reachLimited=%d unreachable=%d\n",preset,g.stride,g.cycle,
                    int(g.reachLimited),g.checks.unreachable);
        if (spec.grazerLiving) {
            CHECK(run(spec,"scene-check-2").hash!=a.hash);   // another seed, another herd
            CHECK(a.alive>=4 && a.spawned>2);                // the herd lives and breeds
            CHECK(a.moved>20.0);                             // and walks (metres per individual)
        }
        CHECK((a.hunters>0)==(spec.predator && spec.grazerLiving));
        // Behaviour of every niche comes from its plan: integers, identical in both modes.
        Herd probe(spec,"scene-check");
        for (auto n:bodyplan::niches) {
            const auto& b=probe.behavior(n);
            const auto& plan=spec.plan(n);
            CHECK(b.niche==n && b.cruiseMmS>0 && b.sprintMmS>=b.cruiseMmS && b.activityPermille>0);
            CHECK(b.present==(plan.viable && (n!=bodyplan::Niche::flyer || plan.wingPairs>0)));
            // The planet's own mapping (plan legs, no deer anatomy) is integer-only, so it must match
            // across modes. The scene runs themselves are not compared: the deer anatomy of the
            // fauna recipe is not bit-identical across modes on every preset (redStar).
            parity+=std::string(preset)+" "+behavior::json(behavior::derive(plan,spec.environment))+"\n";
        }
        if (spec.grazerLiving) {
            const auto& fly=probe.behavior(bodyplan::Niche::flyer);
            CHECK((a.flyers>0)==fly.present);
            if (fly.present) CHECK(a.flights>0 && a.landings>0);   // they fly and come down
            CHECK((a.crawlers>0)==probe.behavior(bodyplan::Niche::crawler).present);
            CHECK((a.swimmers>0)==probe.behavior(bodyplan::Niche::swimmer).present);   // every map has a sea
            if (spec.predator) CHECK(a.chases>0 && a.fled>0);      // hunts happen, the herd runs
        }
        std::printf("%-10s niches flyers=%lld (%s) swimmers=%lld crawlers=%lld chases=%lld catches=%lld flushes=%lld "
                    "scatters=%lld\n",preset,(long long)a.flyers,behavior::name(probe.behavior(bodyplan::Niche::flyer).tactic),
                    (long long)a.swimmers,(long long)a.crawlers,(long long)a.chases,(long long)a.catches,(long long)a.flushes,
                    (long long)a.scatters);
        std::printf("%-10s status=%-11s capacity=%2lld alive=%2lld spawned=%3lld removed=%3lld hunters=%lld "
                    "walked=%.0fm walk=%.2fm/s tick=%.1fus\n",preset,spec.status.c_str(),(long long)herdCapacity(spec),
                    (long long)a.alive,(long long)a.spawned,(long long)a.removed,(long long)a.hunters,a.moved,
                    Herd(spec).walkSpeed(),a.tickUs);
    }
    // Gravity reaches the walk: a heavier planet makes the same legs faster (Froude scaling),
    // and the ecosystem selects against it through Config::planet.
    auto heavy=readWorld(world(R"({"preset":"earth","gravityMilliG":2000})"));
    auto light=readWorld(world(R"({"preset":"earth","gravityMilliG":600})"));
    CHECK(ecosystemConfig(heavy,"x").planet.gravity_mg==2000);
    CHECK(terrainSettings(heavy).reliefCm<terrainSettings(light).reliefCm);
    // Planet numbers move behaviour, never a preset name: heavy gravity flies fast and flaps,
    // light gravity soars; cold slows cold-blooded crawlers; less oxygen shortens the herd's sprint.
    {
        const auto at=[](const char* args,bodyplan::Niche n) { return behaviors(readWorld(world(args)))[std::size_t(n)]; };
        const auto fly2=at(R"({"preset":"earth","gravityMilliG":2000})",bodyplan::Niche::flyer);
        const auto fly06=at(R"({"preset":"earth","gravityMilliG":600})",bodyplan::Niche::flyer);
        CHECK(fly2.glidePermille<fly06.glidePermille && fly2.beatMilliHz>fly06.beatMilliHz);
        const auto warm=at(R"({"preset":"earth","temperatureC":28})",bodyplan::Niche::crawler);
        const auto cold=at(R"({"preset":"earth","temperatureC":2})",bodyplan::Niche::crawler);
        CHECK(cold.activityPermille<warm.activityPermille);
        const auto dense=at(R"({"preset":"earth"})",bodyplan::Niche::grazer);
        const auto thin=at(R"({"preset":"earth","oxygenPermille":150})",bodyplan::Niche::grazer);
        CHECK(thin.enduranceMs<dense.enduranceMs);
    }
    // A hot world makes the predator cold-blooded: it waits at a meadow and lunges instead of
    // running prey down with a pack. The scene keeps every invariant with that tactic too.
    {
        const auto hot=readWorld(world(R"({"preset":"earth","temperatureC":34,"creatures":[{"role":"producer"},{"role":"grazer"},{"role":"predator"}]})"));
        const auto earth=readWorld(world(request("earth")));
        CHECK(behaviors(earth)[std::size_t(bodyplan::Niche::predator)].tactic==behavior::Tactic::pursue);
        CHECK(behaviors(hot)[std::size_t(bodyplan::Niche::predator)].tactic==behavior::Tactic::ambush);
        if (hot.grazerLiving && hot.predator) {
            const auto r=run(hot,"scene-check");
            CHECK(r.hunters>0);
            std::printf("hot (34 C) ambush: chases=%lld catches=%lld\n",(long long)r.chases,(long long)r.catches);
        }
    }
    if (argc>1) {
        std::ofstream out(argv[1],std::ios::binary);
        out<<parity;
        CHECK(bool(out));
    }
    if (argc>2) {
        CHECK(!bakeVector.empty());
        std::ofstream out(argv[2],std::ios::binary);
        out<<bakeVector;
        CHECK(bool(out));
    }
    std::cout<<"scene ok\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"scene failed: "<<e.what()<<'\n';
    return 1;
}
