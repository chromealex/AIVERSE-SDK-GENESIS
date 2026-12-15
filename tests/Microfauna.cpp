// Background small life follows the planet: Earth's rainforest has fireflies at
// dusk and pollinators by day all year, the tundra a short summer of midge
// clouds, warm reefs glow at night, cold seas carry krill swarms. On a heavy
// world the warm biomes' crawlers cannot fly: no midges or pollinators there,
// and the glowing beetles stay on the ground. Particles are a pure function of seed, tile and time.
#include "Microfauna.h"
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace aiverse;
namespace mi=aiverse::genesis::micro;
namespace bm=aiverse::genesis::biome;
using I=std::int64_t;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

namespace {
plugins::Result invoke(const std::string& method,const std::string& args,bool expected=true) {
    plugins::Result result;
    int calls=0;
    plugins::call("genesis",method,args,[&](const plugins::Result& r) { result=r; ++calls; });
    plugins::pump();
    CHECK(calls==1 && result.ok==expected);
    return result;
}
using V=plugins::json::Value;
std::string dumped;
V reply(const std::string& args) {
    const auto data=invoke("microfauna",args).data;
    dumped+=args+"\n"+data+"\n";
    const auto v=plugins::json::parseOr(data);
    CHECK(v["schema"].i64()==1 && v["experiment"].str()=="microfauna");
    return v;
}
const V* biome(const V& r,const std::string& kind,int hemisphereSign=0) {
    (void)hemisphereSign;
    for (const auto& b:r["biomes"].arr) if (b["kind"].str()==kind) return &b;
    return nullptr;
}
const V* swarm(const V& b,const char* kind) {
    for (const auto& s:b["swarms"].arr) if (s["kind"].str()==kind) return &s;
    return nullptr;
}
bool active(const V& b,const char* kind) {
    for (const auto& a:b["active"].arr) if (a["kind"].str()==kind && a["strengthPermille"].i64()>0) return true;
    return false;
}

void earth() {
    const auto e=reply(R"({"preset":"earth"})");
    const auto* rain=biome(e,"rainforest");
    const auto* tundra=biome(e,"tundra");
    const auto* reef=biome(e,"reef");
    const auto* ice=biome(e,"sea-ice");
    CHECK(rain && tundra && reef && ice);
    // Rainforest: fireflies flashing faster than in cooler places, pollinators all year.
    const auto* ff=swarm(*rain,"fireflies");
    CHECK(ff && (*ff)["months"].i64()==12 && (*ff)["glow"].arr[1].i64()>=900);
    CHECK((*ff)["flashPeriodMs"].i64()<5500);
    CHECK(swarm(*rain,"pollinators") && (*swarm(*rain,"pollinators"))["months"].i64()==12);
    // Midges are about 2 mm and beat their wings hundreds of times a second.
    const auto* mid=swarm(*rain,"midges");
    CHECK(mid && (*mid)["sizeMm"].i64()<=4 && (*mid)["wingHz"].i64()>=300 && (*mid)["clusterRadiusMm"].i64()>0);
    // Tundra: a short summer of midge clouds, no fireflies, no butterflies.
    const auto* tm=swarm(*tundra,"midges");
    CHECK(tm && (*tm)["months"].i64()<=5 && !swarm(*tundra,"fireflies") && !swarm(*tundra,"butterflies"));
    // Warm reefs glow blue at night; cold seas carry krill by day.
    const auto* sp=swarm(*reef,"sea-sparkle");
    CHECK(sp && (*sp)["glow"].arr[2].i64()>(*sp)["glow"].arr[0].i64() && (*sp)["hours"].str()=="night");
    CHECK(swarm(*ice,"krill"));
    CHECK(!swarm(*biome(e,"ice"),"ants"));
    // The clock: fireflies at dusk, not at noon; pollinators at noon, not at midnight.
    const auto noon=reply(R"({"month":3,"hourTenths":120})");
    const auto dusk=reply(R"({"month":3,"hourTenths":190})");
    const auto night=reply(R"({"month":3,"hourTenths":10})");
    CHECK(active(*biome(noon,"rainforest"),"pollinators") && !active(*biome(noon,"rainforest"),"fireflies"));
    CHECK(active(*biome(dusk,"rainforest"),"fireflies"));
    CHECK(!active(*biome(night,"rainforest"),"pollinators") && active(*biome(night,"rainforest"),"moths"));
    CHECK(active(*biome(night,"reef"),"sea-sparkle") && !active(*biome(noon,"reef"),"sea-sparkle"));
    invoke("microfauna",R"({"month":12})",false);
    invoke("microfauna",R"({"hourTenths":10})",false);
}

void planets() {
    const auto e=reply(R"({"preset":"earth"})");
    // Heavy world: warm-land crawlers lose their wings, glowing beetles stay on the
    // ground. (Cold, dense, calm air can still carry small wings: bodyplan winds.)
    const auto heavy=reply(R"({"gravityMilliG":2000})");
    bool glowworms=false;
    for (const auto& b:heavy["biomes"].arr) glowworms=glowworms || swarm(b,"glow-worms");
    CHECK(glowworms && !swarm(*biome(heavy,"rainforest"),"fireflies"));
    CHECK(!swarm(*biome(heavy,"rainforest"),"midges") && !swarm(*biome(heavy,"rainforest"),"pollinators"));
    // A red star: the glow shifts towards orange.
    const auto red=reply(R"({"redPermille":900})");
    const auto* fr=swarm(*biome(red,"rainforest"),"fireflies");
    const auto* fe=swarm(*biome(e,"rainforest"),"fireflies");
    CHECK(fr && fe && (*fr)["glow"].arr[0].i64()>(*fe)["glow"].arr[0].i64() && (*fr)["glow"].arr[1].i64()<(*fe)["glow"].arr[1].i64());
}

// Particles: the same seed, tile and time give the same positions; budgets hold.
void particles() {
    bm::Planet p;
    const auto at=bm::atlas(p);
    int forest=-1;
    for (const auto& b:at.biomes) if (b.kind==bm::Kind::rainforest) { forest=b.id; break; }
    CHECK(forest>=0);
    const auto f=mi::field(at,at.biomes[std::size_t(forest)]);
    const auto act=mi::now(at,f,3,190);
    std::vector<mi::Particle> a, b, c, d;
    mi::particles(f,act,7,3,-2,32000,5000,1000,100000,a);
    mi::particles(f,act,7,3,-2,32000,5000,1000,100000,b);
    mi::particles(f,act,8,3,-2,32000,5000,1000,100000,c);
    mi::particles(f,act,7,3,-2,32000,5000,1000,200,d);
    CHECK(!a.empty() && a.size()==b.size() && d.size()==200);
    bool same=true, differs=false, glow=false;
    for (std::size_t i=0;i<a.size();++i) {
        same=same && a[i].xMm==b[i].xMm && a[i].yMm==b[i].yMm && a[i].zMm==b[i].zMm;
        CHECK(a[i].xMm>=0 && a[i].xMm<32000 && a[i].yMm>=0 && a[i].yMm<32000);
        glow=glow || a[i].glowPermille>0;
        if (i<c.size()) differs=differs || a[i].xMm!=c[i].xMm;
    }
    CHECK(same && differs && glow);
    // Half quality, about half the particles.
    std::vector<mi::Particle> half;
    mi::particles(f,act,7,3,-2,32000,5000,500,100000,half);
    CHECK(half.size()*10>=a.size()*4 && half.size()*10<=a.size()*6);
    // Particles move with time.
    std::vector<mi::Particle> later;
    mi::particles(f,act,7,3,-2,32000,5700,1000,100000,later);
    bool moved=false;
    for (std::size_t i=0;i<a.size() && i<later.size();++i) moved=moved || a[i].xMm!=later[i].xMm;
    CHECK(moved);
    std::string s;
    for (const auto& q:a) s+=std::to_string(q.swarm)+" "+std::to_string(q.xMm)+" "+std::to_string(q.yMm)+" "+
                             std::to_string(q.zMm)+" "+std::to_string(q.glowPermille)+"\n";
    dumped+=s;
}
} // namespace

int main(int argc,char** argv) {
    try {
        earth();
        planets();
        particles();
        if (argc>1) { std::ofstream(argv[1],std::ios::binary)<<dumped; }
    } catch (const std::exception& e) {
        std::cerr<<"microfauna failed: "<<e.what()<<"\n";
        return 1;
    }
    std::cout<<"microfauna ok\n";
    return 0;
}
