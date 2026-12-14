// Ecology as gameplay (src/Ecology.h in src/Living.h), headless, both numeric modes: the
// integer balance of every preset and a scripted cell history (compared across modes), a world
// that stays at its balance, the cascade after the predators are gone (grazers multiply, the
// forest is eaten down, more herds appear), the reverse after the grazers are culled, and the
// share one kill by the player takes.
#include "Wild.h"
#include "engine/platform/Plugins.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <memory>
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
Spec spec(const char* preset) {
    return readWorld(world(std::string(R"({"preset":")")+preset+
        R"(","creatures":[{"role":"producer"},{"role":"grazer"},{"role":"predator"}]})"));
}
using living::World;
using bodyplan::Niche;
using ecology::I;

void steps(World& w,int n) { for (int i=0;i<n;++i) w.step(); }
living::Player landing(const World& w) {
    living::Player p;
    for (int r=0;r<400;r+=4) for (int a=0;a<16;++a) {
        const float x=r*std::cos(a*.39f), z=r*std::sin(a*.39f);
        if (w.height(x,z)>w.sea()+1) { p.x=x; p.z=z; p.y=w.height(x,z); return p; }
    }
    return p;
}
// Animals of a niche loaded around the player (warm and hot).
int count(World& w,Niche n) {
    std::vector<living::Instance> v;
    living::View view; view.x=w.player().x; view.y=30; view.z=w.player().z; view.lodPx={0,0,0,0};
    w.collect(view,v);
    int k=0;
    for (auto& i:v) k+=w.species()[i.species].niche==n;
    return k;
}
// A spectator world with a short game year (one planet year in 120 s).
// (Held by pointer: a World is not meant to be copied or moved.)
std::unique_ptr<World> make(const Spec& s,std::uint64_t seed) {
    living::Config cfg=wildConfig(s);
    cfg.yearS=120;
    auto w=std::make_unique<World>(cfg,wildSpecies(s,{}),wildGround(s),seed);
    auto p=landing(*w); p.active=false; w->setPlayer(p);
    steps(*w,300);
    return w;
}
// Leave for 3 km and come back: the regions regenerate from the cells as they are now.
void reload(World& w) {
    const auto home=w.player();
    auto far=home; far.x+=3000;
    w.setPlayer(far); steps(w,60);
    w.setPlayer(home); steps(w,300);
}

std::string trace(const ecology::Params& p) {
    // A scripted history of one 5x5 patch: the predators shot out, then two years later the
    // grazers poisoned; digest and centre cell every half year.
    ecology::Map m(p,128000);
    for (int z=-2;z<=2;++z) for (int x=-2;x<=2;++x) m.touch(x*128000,z*128000);
    m.cull(0,0,400000,'p',1000);
    std::string out;
    char line[200];
    for (int k=0;k<=8;++k) {
        if (k==4) m.cull(0,0,400000,'g',800);
        const auto c=m.at(0,0);
        std::snprintf(line,sizeof line,"  t=%d/2y V=%lld G=%lld P=%lld digest=%016llx\n",k,(long long)c.v,(long long)c.g,(long long)c.p,
            (unsigned long long)m.digest());
        out+=line;
        for (int i=0;i<ecology::kSteps/2;++i) m.step();
    }
    return out;
}

void balance(const Spec& s) {
    auto wp=make(s,3); auto& w=*wp;
    const auto p0=w.player();
    const int g0=count(w,Niche::grazer), q0=count(w,Niche::predator);
    steps(w,30*120);       // one planet year
    const float v=w.vegetation(p0.x,p0.z), g=w.grazersAt(p0.x,p0.z), q=w.predatorsAt(p0.x,p0.z);
    const int g1=count(w,Niche::grazer), q1=count(w,Niche::predator);
    std::printf("  balance: after a year vegetation %.2f, grazers %.2f, predators %.2f; animals %d->%d grazers, %d->%d predators, %zu cells\n",
        v,g,q,g0,g1,q0,q1,w.ecology().cells());
    CHECK(std::fabs(v-1)<.05f && std::fabs(g-1)<.05f && std::fabs(q-1)<.05f);
    CHECK(std::abs(g1-g0)<=g0/20+2 && w.ecology().cells()>10);
}

void cascade(const Spec& s) {
    auto wp=make(s,5); auto& w=*wp;
    const auto p0=w.player();
    const int g0=count(w,Niche::grazer), q0=count(w,Niche::predator);
    // All predators within 700 m shot out.
    w.cull('p',p0.x,p0.z,700,1000);
    steps(w,30);
    const int q1=count(w,Niche::predator);
    float vMin=10, gMax=0;
    for (int half=0;half<4;++half) {
        steps(w,30*60);
        const float v=w.vegetation(p0.x,p0.z), g=w.grazersAt(p0.x,p0.z);
        std::printf("  cascade: +%.1f y vegetation %.2f, grazers %.2f, predators %.2f\n",.5f*(half+1),v,g,w.predatorsAt(p0.x,p0.z));
        vMin=std::min(vMin,v); gMax=std::max(gMax,g);
    }
    reload(w);
    const int g2=count(w,Niche::grazer);
    std::printf("  cascade: predators %d -> %d after the cull; grazers %d -> %d after two years (peak %.2f), vegetation down to %.2f\n",
        q0,q1,g0,g2,gMax,vMin);
    CHECK(q0>0 && q1*10<q0);
    CHECK(gMax>1.6f && vMin<.35f);
    CHECK(g2>g0*13/10);
}

void reverse(const Spec& s) {
    auto wp=make(s,7); auto& w=*wp;
    const auto p0=w.player();
    // The grazers within 700 m poisoned: four in five die.
    w.cull('g',p0.x,p0.z,700,800);
    steps(w,30);
    const int g1=count(w,Niche::grazer);
    steps(w,30*120);
    const float v=w.vegetation(p0.x,p0.z), q=w.predatorsAt(p0.x,p0.z);
    std::printf("  reverse: %d grazers left nearby; a year later vegetation %.2f, predators %.2f\n",g1,v,q);
    CHECK(v>1.25f && q<.8f);
}

void share(const Spec& s) {
    // One wolf shot by the player: the cell loses one wolf's share of its predators.
    living::Config cfg=wildConfig(s);
    World w(cfg,wildSpecies(s,{}),wildGround(s),13);
    w.setPlayer(landing(w));
    steps(w,200);
    for (int t=0;t<30*600;++t) {
        living::Instance q{};
        float best=400;
        for (auto& a:w.agents()) if (w.species()[a.species].niche==Niche::predator) {
            const float d=std::hypot(a.x-w.player().x,a.z-w.player().z);
            if (d<best) { best=d; q=a; }
        }
        auto p=w.player();
        if (best<400) {
            const float dx=q.x-p.x, dz=q.z-p.z, d=std::hypot(dx,dz)+1e-3f, v=std::min(6.f,d/World::kDt);
            p.vx=dx/d*v; p.vz=dz/d*v; p.x+=p.vx*World::kDt; p.z+=p.vz*World::kDt;
        } else { p.vx=6; p.x+=6*World::kDt; }
        p.health=1000; p.y=w.height(p.x,p.z);
        w.setPlayer(p);
        const float before=best<2.3f ? w.predatorsAt(q.x,q.z) : -1;
        if (best<2.3f) w.command({living::CommandKind::strike});
        w.step();
        for (auto& e:w.takeEvents()) if (e.kind==living::EventKind::killed) {
            const float after=w.predatorsAt(e.x,e.z);
            const float per=float(w.species()[1].perKm2)*w.config().ecoCellM*w.config().ecoCellM*1e-6f;
            std::printf("  share: one wolf of %.1f per cell takes predators %.3f -> %.3f\n",per,before,after);
            CHECK(before>0 && std::fabs((before-after)-1.f/per)<.02f);
            return;
        }
    }
    CHECK(false);
}
} // namespace

int main(int argc,char** argv) {
    try {
        std::string out;
        for (const char* preset:{"earth","superEarth","ocean","redStar","locked","alteredAir"}) {
            const auto s=spec(preset);
            const auto sp=wildSpecies(s,{});
            const auto p=ecology::derive(bodyplan::factors(s.environment).productivity,sp[0].massMg,sp[1].massMg,sp[0].present,sp[1].present);
            out+=std::string("# ")+preset+"\n"+ecology::describe(p)+"\n"+trace(p);
        }
        std::cout<<out;
        if (argc>1) std::ofstream(argv[1])<<out;
        const auto earth=spec("earth");
        balance(earth);
        cascade(earth);
        reverse(earth);
        share(earth);
        std::cout<<"ecology ok\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"ecology: "<<e.what()<<"\n";
        return 1;
    }
}
