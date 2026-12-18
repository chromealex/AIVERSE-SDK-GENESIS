// The animals of genesis_wild heard (examples/scene/WildSound.h), headless, both numeric modes:
// the player walks into a herd; its alarms become plays of the planet's own voice bank at each
// animal's place and pitch; every cue names a sound of the bank; larger animals call lower;
// the same run gives the same cues. Writes the cues to a file for mode parity.
#include "Wild.h"
#include "WildSound.h"
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace aiverse;
using namespace aiverse::genesis;
using namespace aiverse::genesis::scene;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": "+#test); } while(false)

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
std::vector<eco::Genome> lines(const Spec& s) {
    Herd h(s,"sound-test");
    std::vector<eco::Genome> out;
    h.world().each<Creature>([&](Entity,Creature& c) { out.push_back(c.genes); });
    return out;
}
living::Player landing(const living::World& w) {
    living::Player p;
    for (int r=0;r<400;r+=4) for (int a=0;a<16;++a) {
        const float x=r*std::cos(a*.39f), z=r*std::sin(a*.39f);
        if (w.height(x,z)>w.sea()+1) { p.x=x; p.z=z; p.y=w.height(x,z); return p; }
    }
    return p;
}

// Walk the player through the nearest grazer herd and collect the cues of the events.
std::vector<Cue> run(const Spec& s,const std::vector<eco::Genome>& L,const std::vector<voice::Kit>& kits) {
    living::Config cfg;
    living::World w(cfg,wildSpecies(s,L),wildGround(s),11);
    w.setPlayer(landing(w));
    for (int i=0;i<200;++i) w.step();
    w.takeEvents();
    std::vector<Cue> out;
    for (int t=0;t<60*60;++t) {
        // Toward the nearest grazer, at a run.
        float best=1e9f, tx=w.player().x, tz=w.player().z;
        for (const auto& a:w.agents()) {
            if (w.species()[a.species].niche!=bodyplan::Niche::grazer) continue;
            const float d=std::hypot(a.x-w.player().x,a.z-w.player().z);
            if (d<best) { best=d; tx=a.x; tz=a.z; }
        }
        auto p=w.player();
        const float dx=tx-p.x, dz=tz-p.z, d=std::hypot(dx,dz);
        if (d>1e-3f) { const float sp=std::min(4.f,d/living::World::kDt); p.vx=dx/d*sp; p.vz=dz/d*sp; p.x+=p.vx*living::World::kDt; p.z+=p.vz*living::World::kDt; }
        p.y=w.height(p.x,p.z);
        w.setPlayer(p);
        w.step();
        for (auto& c:cues(w.takeEvents(),w,kits)) out.push_back(std::move(c));
    }
    return out;
}
} // namespace

int main(int argc,char** argv) try {
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    const auto s=readWorld(world(R"({"preset":"earth","creatures":[{"role":"producer"},{"role":"grazer"},{"role":"predator"}]})"));
    const auto L=lines(s);
    const auto kits=wildKits(s);
    const auto bank=plugins::json::parseOr(wildBank(s));
    CHECK(bank["sounds"].isObject() && !bank["sounds"].obj.empty());

    // Pitch from size: a larger animal calls lower, the plan's own size is 1.
    for (const auto& k:kits) if (!k.silent) {
        CHECK(voice::pitchPermille(k.organ,1000)==1000);
        CHECK(voice::pitchPermille(k.organ,1250)<1000 && voice::pitchPermille(k.organ,800)>1000);
    }
    // Larynx M^-0.4 with M ~ L^3: 1.25 x longer -> 1.25^-1.2 = 0.765.
    CHECK(std::abs(voice::pitchPermille(voice::Organ::larynx,1250)-765)<=3);

    const auto a=run(s,L,kits), b=run(s,L,kits);
    CHECK(!a.empty() && a.size()==b.size());
    int alarms=0, calls=0, threats=0;
    float lo=10, hi=0;
    std::string dump;
    for (std::size_t i=0;i<a.size();++i) {
        CHECK(a[i].sound==b[i].sound && a[i].animal==b[i].animal && a[i].pitch==b[i].pitch && a[i].x==b[i].x);
        CHECK(bank["sounds"].find(a[i].sound));   // every cue is a sound of the bank
        CHECK(a[i].pitch>=.5f && a[i].pitch<=2.f);
        alarms+=a[i].sound.find(".alarm")!=std::string::npos;
        calls+=a[i].sound.find(".call")!=std::string::npos;
        threats+=a[i].sound.find(".threat")!=std::string::npos;
        lo=std::min(lo,a[i].pitch); hi=std::max(hi,a[i].pitch);
        char line[160];
        std::snprintf(line,sizeof line,"%s %llu %.3f %.2f %.2f\n",a[i].sound.c_str(),(unsigned long long)a[i].animal,a[i].pitch,a[i].x,a[i].z);
        dump+=line;
    }
    CHECK(alarms>0);
    CHECK(hi>lo);   // the herd's animals differ in size, so in pitch
    std::printf("  %zu cues while the player runs at the herd: %d alarms, %d threats, %d calls; pitch %.3f..%.3f\n",a.size(),alarms,threats,calls,lo,hi);
    if (argc>1) std::ofstream(argv[1],std::ios::binary)<<dump;
    std::cout<<"wildsound ok\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
