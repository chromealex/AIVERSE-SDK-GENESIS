// Demo scene model checks (examples/scene/Herd.h), headless, in both numeric modes:
// the packaged plugin's `world` reply drives terrain, grove, herd and hunters; the herd
// mirrors the ecosystem's living individuals; everything stays on the ground; a run repeats.
#include "Herd.h"
#include "engine/platform/Plugins.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>

using namespace aiverse;
using namespace aiverse::genesis::scene;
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

struct Run { unsigned long long hash=1469598103934665603ULL; I alive=0, spawned=0, removed=0, hunters=0; double moved=0, tickUs=0; };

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
        });
        CHECK(shown==living);
        CHECK(I(shown.size())<=s.config.capacity);
    }
    out.tickUs=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t0).count()/double(ticks);
    herd.world().each<Creature,Motion>([&](Entity,Creature& c,Motion& m) {
        mix(out,c.id); mix(out,std::lround(m.x*1000)); mix(out,std::lround(m.z*1000));
    });
    herd.world().each<Hunter,Motion>([&](Entity,Hunter&,Motion& m) {
        ++out.hunters;
        CHECK(std::fabs(m.y-herd.heightAt(m.x,m.z))<1e-4f);
        mix(out,std::lround(m.x*1000));
    });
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

int main() try {
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    // Older replies without a brief still read: schema 26 shape (no traits, no predator).
    {
        const auto plain=readWorld(world(R"({"preset":"earth"})"));
        CHECK(plain.grazers>0 && plain.trees && !plain.predator);
    }
    bool rejected=false;
    try { readWorld(R"({"schema":5})"); } catch (const std::runtime_error&) { rejected=true; }
    CHECK(rejected);

    for (const char* preset:{"earth","superEarth","ocean","redStar","locked","alteredAir"}) {
        const auto spec=readWorld(world(request(preset)));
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
    std::cout<<"scene ok\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"scene failed: "<<e.what()<<'\n';
    return 1;
}
