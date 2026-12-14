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
Run run(const Spec& spec,const std::string& seed) {
    Herd herd(spec,seed);
    Run out;
    const auto t0=std::chrono::steady_clock::now();
    constexpr I ticks=3600;
    for (I t=0;t<ticks;++t) {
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
// The grove is the planet's plant plans: every viable layer is planted where it can grow.
void grove(const Spec& spec) {
    CHECK(!spec.plants.empty() && spec.plant("ground"));
    Herd herd(spec,"scene-check");
    std::vector<I> count(spec.plants.size(),0);
    const float sea=herd.seaLevel();
    herd.world().each<Tree>([&](Entity,Tree& t) {
        CHECK(t.layer>=0 && std::size_t(t.layer)<spec.plants.size());
        ++count[std::size_t(t.layer)];
        const auto& p=spec.plants[std::size_t(t.layer)];
        CHECK(std::fabs(t.y-herd.heightAt(t.x,t.z))<1e-4f);
        if (p.layer=="aquatic") CHECK(t.y<sea);
        else CHECK(t.y>=sea+.4f);
    });
    for (std::size_t i=0;i<spec.plants.size();++i)
        if (spec.plants[i].layer!="aquatic") CHECK(count[i]>0);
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
        CHECK(b.key==bakeKey(b.vector,b.seed,b.gravityMilliG,b.walk));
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

    std::string bakeVector;   // the Earth predator, for the scene_bake check (fast to mesh)
    for (const char* preset:{"earth","superEarth","ocean","redStar","locked","alteredAir"}) {
        const auto spec=readWorld(world(request(preset)));
        breedChecks(spec,preset,parity);
        if (std::string(preset)=="earth")
            for (const auto& b:breeds(spec,"genesis-scene-0")) if (b.niche==bodyplan::Niche::predator) bakeVector=b.vector;
        CHECK(spec.preset==preset);
        CHECK(spec.anatomy.legMm>0 && spec.anatomy.trunkMm>0);
        grove(spec);
        const auto a=run(spec,"scene-check"), b=run(spec,"scene-check");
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
