// The animals of genesis_wild heard (examples/scene/WildSound.h), headless, both numeric modes:
// the player walks into a herd; its alarms become plays of the planet's own voice bank at each
// animal's place and pitch; every cue names a sound of the bank; larger animals call lower;
// the same run gives the same cues. Writes the cues to a file for mode parity.
#include "Wild.h"
#include "WildSound.h"
#include "SceneSound.h"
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

struct Run { std::vector<Cue> cues, steps; int loops=0; };

// Walk the player through the nearest grazer herd and collect the cues of the events, and the
// footfalls and wingbeats of the animals drawn around the player.
Run run(const Spec& s,const std::vector<eco::Genome>& L,const std::vector<voice::Kit>& kits) {
    living::Config cfg;
    living::World w(cfg,wildSpecies(s,L),wildGround(s),11);
    w.setPlayer(landing(w));
    for (int i=0;i<200;++i) w.step();
    w.takeEvents();
    Run out;
    Footfalls motion;
    std::vector<living::Instance> seen;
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
        for (auto& c:cues(w.takeEvents(),w,kits)) out.cues.push_back(std::move(c));
        living::View v;
        v.x=p.x; v.y=p.y+1.7f; v.z=p.z;
        w.collect(v,seen);
        const auto h=motion.update(seen,w.species(),kits,p.x,p.z);
        for (const auto& c:h.plays) out.steps.push_back(c);
        out.loops+=int(h.start.size());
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

    const auto ra=run(s,L,kits), rb=run(s,L,kits);
    const auto& a=ra.cues; const auto& b=rb.cues;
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

    // Steps in time with the gait: every footfall is a step sound of the bank, the same in
    // both runs; a stride of a quadruped gives four.
    for (const auto& k:kits) {
        const auto t=tread(k);
        std::printf("  %s: %s beats %d range %.0f m size^%.1f\n",bodyplan::name(k.niche),t.sound.empty() ? "-" : t.sound.c_str(),t.beats,t.rangeM,t.sizeExp);
        if (!t.sound.empty()) CHECK(bank["sounds"].find(t.sound));
    }
    CHECK(!ra.steps.empty() && ra.steps.size()==rb.steps.size());
    float slo=10, shi=0;
    for (std::size_t i=0;i<ra.steps.size();++i) {
        const auto& c=ra.steps[i];
        CHECK(c.motion && c.sound==rb.steps[i].sound && c.animal==rb.steps[i].animal && c.pitch==rb.steps[i].pitch);
        CHECK(bank["sounds"].find(c.sound));
        slo=std::min(slo,c.pitch); shi=std::max(shi,c.pitch);
        char line[160];
        std::snprintf(line,sizeof line,"%s %llu %.3f %.2f %.2f\n",c.sound.c_str(),(unsigned long long)c.animal,c.pitch,c.x,c.z);
        dump+=line;
    }
    CHECK(shi>slo);
    std::printf("  %zu footfalls and wingbeats near the player, pitch %.3f..%.3f, %d loops started\n",ra.steps.size(),slo,shi,ra.loops);

    // One animal walking past: footfalls per stride, a loop follows and stops. The second set
    // makes the flyer a buzzing insect (a held loop) to check loops on this planet too.
    auto buzz=kits;
    for (auto& k:buzz) if (k.niche==bodyplan::Niche::flyer) {
        k.flapMilliHz=50000;
        for (auto& snd:k.sounds) if (snd.name=="wing") { snd.loop=true; snd.repeatMilliHz=0; }
    }
    int loopsChecked=0;
    for (const auto* set:std::vector<const std::vector<voice::Kit>*>{&kits,&buzz}) {
        const auto& kits=*set;
        std::vector<living::Species> sp(1);
        for (const auto& k:kits) {
            const auto t=tread(k);
            if (t.sound.empty() || t.rangeM<6) continue;   // a beetle's feet are not heard 5 m away
            sp[0].niche=k.niche;
            Footfalls m;
            living::Instance in; in.id=7; in.speed=1; in.scale=1;
            int plays=0, starts=0, moves=0;
            for (int f=0;f<=100;++f) {   // two cycles, 50 frames each
                in.phase=float(f%50)/50.f; in.x=float(f)*.05f;
                const auto h=m.update({in},sp,kits,0,0);
                plays+=int(h.plays.size()); starts+=int(h.start.size()); moves+=int(h.move.size());
                for (const auto& c:h.plays) CHECK(c.pitch==1.f && c.sound==t.sound);
            }
            if (t.beats>0) CHECK(plays==2*t.beats && starts==0);
            else CHECK(plays==0 && starts==1 && moves==100); loopsChecked+=t.beats==0;
            in.speed=0;
            const auto h=m.update({in},sp,kits,0,0);
            CHECK(h.plays.empty() && h.stop.size()==(t.beats>0 ? 0u : 1u) && m.held.empty());
            // Twice the size: a lower footfall or wingbeat.
            in.speed=1; in.scale=2;
            Footfalls m2; in.phase=.99f; m2.update({in},sp,kits,0,0);
            in.phase=.01f; const auto h2=m2.update({in},sp,kits,0,0);
            const float p2=t.beats>0 ? (h2.plays.empty() ? 1.f : h2.plays[0].pitch) : m2.held.at(7).pitch;
            CHECK(p2<1.f);
        }
    }
    CHECK(loopsChecked==1);
    // The demo scene's herd (SceneSound.h): alarms, chases and births of the Herd's entities and
    // the steps of everything that moves, heard from the middle of the meadow.
    {
        auto runScene=[&]() {
            Herd h(s,"sound-test");
            SceneSound ss;
            std::vector<Cue> calls, steps;
            for (int t=0;t<30*240;++t) {
                h.tick();
                const auto out=ss.update(h,kits,0,0);
                for (const auto& c:out.calls) calls.push_back(c);
                for (const auto& c:out.motion.plays) steps.push_back(c);
            }
            return std::make_pair(calls,steps);
        };
        const auto sa=runScene(), sb=runScene();
        int sAlarm=0, sThreat=0, sCall=0;
        for (std::size_t i=0;i<sa.first.size();++i) {
            const auto& c=sa.first[i];
            CHECK(bank["sounds"].find(c.sound) && c.pitch>=.5f && c.pitch<=2.f);
            CHECK(c.sound==sb.first[i].sound && c.animal==sb.first[i].animal);
            sAlarm+=c.sound.find(".alarm")!=std::string::npos;
            sThreat+=c.sound.find(".threat")!=std::string::npos;
            sCall+=c.sound.find(".call")!=std::string::npos;
            char line[160];
            std::snprintf(line,sizeof line,"scene %s %llu %.3f\n",c.sound.c_str(),(unsigned long long)c.animal,c.pitch);
            dump+=line;
        }
        for (const auto& c:sa.second) CHECK(bank["sounds"].find(c.sound));
        CHECK(sa.second.size()==sb.second.size() && sa.first.size()==sb.first.size());
        CHECK(!sa.second.empty());
        dump+="scene steps "+std::to_string(sa.second.size())+"\n";
        std::printf("  demo scene herd, 4 minutes: %d alarms, %d threats, %d births heard; %zu footfalls and wingbeats\n",sAlarm,sThreat,sCall,sa.second.size());
    }
    if (argc>1) std::ofstream(argv[1],std::ios::binary)<<dump;
    std::cout<<"wildsound ok\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
