// Ecology as gameplay (src/Ecology.h in src/Living.h), headless, both numeric modes: the
// integer balance of every preset and a scripted cell history (compared across modes), a world
// that stays at its balance, the cascade after the predators are gone (grazers multiply, the
// forest is eaten down, more herds appear), the reverse after the grazers are culled, and the
// share one kill by the player takes.
#include "Wild.h"
#include "engine/platform/Plugins.h"
#include <algorithm>
#include <chrono>
#include <map>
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

// Compare species and member ids independent of the order of reused herd slots.
using Census=std::vector<std::pair<int,std::uint64_t>>;
Census population(World& w) {
    std::vector<living::Instance> members;
    living::View view;
    view.lodPx={0,0,0,0};
    w.collect(view,members);
    Census ids;
    for (const auto& a:members) ids.emplace_back(a.species,a.id);
    std::sort(ids.begin(),ids.end());
    CHECK(std::adjacent_find(ids.begin(),ids.end())==ids.end());
    return ids;
}

std::string settlement(const Spec& s) {
    auto sp=wildSpecies(s,{});
    sp.resize(2);
    for (auto& a:sp) {
        a.perKm2=8000;
        a.groupMin=a.groupMax=1;
        a.social={};
    }
    sp[1].social.territoryMm=7000;
    living::Config cfg;
    cfg.ecology=false;
    cfg.hotM=0;
    cfg.loadM=35;
    cfg.unloadM=42;
    living::Ground plain;
    plain.height=[](float,float) { return 1.f; };
    living::Player p;
    p.active=false;
    p.z=32;  // two adjacent 64 m regions, one on each side of x=0
    auto full=plain;
    full.settlement=[](Niche,float,float) { return 1000; };
    auto split=plain;
    split.settlement=[](Niche n,float x,float) { return (n==Niche::grazer)==(x<0) ? 1000 : 0; };
    World control(cfg,sp,plain,13), all(cfg,sp,full,13), w(cfg,sp,split,13);
    for (auto* a:{&control,&all,&w}) { a->setPlayer(p); a->step(); }
    const auto original=population(control), selected=population(w);
    CHECK(control.digest()==all.digest() && population(all)==original);
    CHECK(control.digest()!=w.digest() && selected.size()<original.size());
    CHECK(std::includes(original.begin(),original.end(),selected.begin(),selected.end()));
    CHECK(w.stats().regions==2);
    for (int i:{0,1}) {
        const auto homes=w.homes(i);
        CHECK(!homes.empty() && homes.size()<control.homes(i).size());
        for (auto h:homes) CHECK((h[0]<0)==(i==0));
    }
    auto far=p;
    far.x=3000;
    w.setPlayer(far); w.step();
    CHECK(w.stats().unloaded==2);
    World restored(cfg,sp,split,13);
    CHECK(restored.restore(w.snapshot()));
    for (auto* a:{&w,&restored}) {
        a->setPlayer(p); a->step();
        CHECK(population(*a)==selected);
    }
    CHECK(w.digest()==restored.digest());

    // Real atlas: compare the very same candidates before seasonal movement.
    auto absent=s;
    absent.planned=false;
    CHECK(!forageGround(absent).settlement);
    const auto ground=cachedGround(forageGround(s));
    CHECK(bool(ground.settlement));
    auto unfiltered=ground;
    unfiltered.settlement={};
    auto field=wildConfig(s);
    field.hotM=0;
    field.loadM=450;
    field.loadPerTick=512;
    field.yearS=1e7f;  // hold the season fixed across the reload
    const auto species=wildSpecies(s,{});
    World before(field,species,unfiltered,0x57494c44ULL), after(field,species,ground,0x57494c44ULL);
    before.step(); after.step();
    const auto old=population(before), now=population(after);
    CHECK(!now.empty() && now.size()<old.size() && before.digest()!=after.digest());
    CHECK(std::includes(old.begin(),old.end(),now.begin(),now.end()));
    int partial=0;
    for (int i=0;i<int(species.size());++i) {
        const auto n=species[i].niche;
        const auto homes=after.homes(i);
        CHECK(!homes.empty() && homes.size()<=before.homes(i).size());
        std::printf("Earth %s homes %zu -> %zu\n",bodyplan::name(n),before.homes(i).size(),homes.size());
        for (const auto h:homes) {
            const auto share=ground.settlement(n,h[0],h[1]);
            CHECK(share>0 && share<=1000);
            partial+=share<1000;
        }
    }
    CHECK(partial>0);
    const auto start=after.player();
    after.setPlayer(far); after.step();
    after.setPlayer(start); after.step();
    CHECK(population(after)==now);
    std::uint64_t ids=0;
    for (auto [role,id]:now) ids=living::detail::mix(ids^id^std::uint64_t(role));
    return "settlement "+std::to_string(original.size())+" -> "+std::to_string(selected.size())+
           ", Earth "+std::to_string(old.size())+" -> "+std::to_string(now.size())+" ids="+std::to_string(ids)+"\n";
}

using Origins=std::map<std::uint64_t,int>;
Origins origins(World& w) {
    std::vector<living::Instance> members;
    living::View view;
    view.lodPx={0,0,0,0};
    w.collect(view,members);
    Origins result;
    for (const auto& a:members) CHECK(result.emplace(a.id,a.biome).second);
    return result;
}

std::string localForms(const Spec& s) {
    // One region straddles the boundary. All four members share the exact
    // settlement site even if some are now standing on the other side.
    auto sp=wildSpecies(s,{});
    sp.resize(1);
    sp[0].perKm2=20000;
    sp[0].groupMin=sp[0].groupMax=4;
    sp[0].social={};
    living::Config cfg;
    cfg.ecology=false; cfg.hotM=0; cfg.loadM=8; cfg.unloadM=42;
    living::Ground g;
    g.height=[](float,float) { return 1.f; };
    World control(cfg,sp,g,7);
    int calls=0;
    g.biome=[&](float x,float) { ++calls; return x<32 ? 1 : 2; };
    living::Player p;
    p.active=false; p.x=p.z=32;
    World w(cfg,sp,g,7);
    for (auto* a:{&control,&w}) { a->setPlayer(p); a->step(); }
    const auto homes=w.homes(0);
    CHECK(w.stats().regions==1 && calls==int(homes.size()));
    const auto original=origins(w);
    CHECK(w.digest()==control.digest() && w.snapshot()==control.snapshot());
    for (auto [id,biome]:origins(control)) CHECK(biome==-1 && original.count(id));
    std::vector<living::Instance> members;
    living::View view;
    view.lodPx={0,0,0,0};
    w.collect(view,members);
    CHECK(members.size()==4*homes.size());
    std::size_t left=0;
    for (std::size_t i=0;i<homes.size();++i) {
        const int expected=homes[i][0]<32 ? 1 : 2;
        left+=expected==1;
        for (int j=0;j<4;++j) CHECK(members[4*i+j].biome==expected);
    }
    CHECK(left && left<homes.size());
    for (int i=0;i<5;++i) { w.step(); CHECK(origins(w)==original); }
    CHECK(calls==int(homes.size()));
    calls=0;
    World replay(cfg,sp,g,7);
    CHECK(replay.restore(w.snapshot()) && origins(replay)==original && calls==int(homes.size()));
    auto far=p;
    far.x=3000;
    w.setPlayer(far); w.step();
    CHECK(w.stats().unloaded==1);
    w.setPlayer(p); w.step();
    CHECK(origins(w)==original);
    return "regional herds "+std::to_string(left)+" + "+std::to_string(homes.size()-left)+"\n";
}

// Informational timings only. Interleave both configurations after warming
// the same terrain cache. The numeric parity report contains no clock values.
void localCost(const Spec& s) {
    std::shared_ptr<const biome::Atlas> atlas;
    auto regional=cachedGround(forageGround(s,&atlas));
    CHECK(atlas && regional.biome);
    auto plain=regional;
    plain.biome={};
    auto cfg=wildConfig(s);
    cfg.hotM=0; cfg.loadM=450; cfg.loadPerTick=512;
    const auto species=wildSpecies(s,{});
    using Clock=std::chrono::steady_clock;
    std::array<std::array<double,9>,4> timings;
    std::size_t herds=0;
    for (int trial=-1;trial<9;++trial) for (int j=0;j<2;++j) {
        const int mode=(trial+1+j)%2;
        World w(cfg,species,mode ? regional : plain,0x57494c44ULL);
        const auto start=Clock::now();
        w.step();
        const auto settled=Clock::now();
        const auto before=origins(w);
        const auto state=w.snapshot();
        const auto resume=Clock::now();
        CHECK(w.restore(state));
        const auto restored=Clock::now();
        CHECK(origins(w)==before);
        if (trial<0) {
            for (int i=0;i<int(species.size());++i) if (mode) herds+=w.homes(i).size();
            continue;
        }
        timings[mode][trial]=std::chrono::duration<double,std::micro>(settled-start).count();
        timings[2+mode][trial]=std::chrono::duration<double,std::micro>(restored-resume).count();
    }
    for (auto& t:timings) std::sort(t.begin(),t.end());
    std::printf("regional %zu herds median us, load %.0f -> %.0f, restore %.0f -> %.0f\n",
                herds,timings[0][4],timings[1][4],timings[2][4],timings[3][4]);
}

std::string migrations(const Spec& s) {
    auto sp=wildSpecies(s,{});
    sp.resize(1);
    sp[0].social.territoryMm=0;
    sp[0].perKm2=8000;
    auto cfg=wildConfig(s);
    cfg.hotM=0;
    cfg.loadM=150;
    cfg.yearS=10;
    cfg.loadPerTick=128;
    living::Ground g;
    g.height=[](float,float) { return 1.f; };
    g.sea=0;
    g.forage=[](float x,float,I phase) { return (x>=0)==(phase<500) ? 10000 : 100; };
    g.biome=[](float x,float){return x<0 ? 1 : 2;};
    World w(cfg,sp,g,7);
    steps(w,1);
    const auto natal=origins(w);
    auto before=w.homes(0);
    steps(w,125);
    auto rich=w.homes(0);
    CHECK(before.size()==rich.size());
    int east=0,west=0;
    for (std::size_t i=0;i<rich.size();++i) {
        east+=before[i][0]<0 && rich[i][0]>=0;
        CHECK(rich[i][0]>=before[i][0]);
    }
    CHECK(east>0);
    World replay(cfg,sp,g,7);
    CHECK(replay.restore(w.snapshot()));
    steps(w,165); steps(replay,165);
    CHECK(w.digest()==replay.digest() && w.homes(0)==replay.homes(0));
    CHECK(origins(w)==origins(replay));
    for (auto [id,biome]:origins(w)) if (natal.count(id)) CHECK(biome==natal.at(id));
    const auto winter=w.homes(0);
    for (std::size_t i=0;i<rich.size();++i) west+=rich[i][0]>=0 && winter[i][0]<0;
    CHECK(west>0);
    // A flooded strip between otherwise attractive ranges blocks crossing.
    g.height=[](float x,float) { return std::abs(x)<10 ? -1.f : 1.f; };
    World blocked(cfg,sp,g,7);
    steps(blocked,1);
    const auto bank=blocked.homes(0);
    steps(blocked,125);
    CHECK(bank==blocked.homes(0));
    // A vegetation loss alone, on otherwise equal food-web inputs.
    g.height=[](float,float) { return 1.f; };
    g.forage=[](float,float,I) { return 10000; };
    World dry(cfg,sp,g,7);
    steps(dry,1);
    const auto prior=dry.homes(0);
    dry.cullCell('v',1,1,1000);
    steps(dry,32);
    const auto after=dry.homes(0);
    int left=0;
    for (std::size_t i=0;i<prior.size();++i) if (prior[i]!=after[i]) {
        CHECK(dry.vegetation(after[i][0],after[i][1])>dry.vegetation(prior[i][0],prior[i][1]));
        ++left;
    }
    CHECK(left>0);
    // The real atlas survives copying the ground into the scene height cache.
    auto ground=cachedGround(forageGround(s));
    CHECK(bool(ground.forage));
    I lo=1000000000,hi=0;
    for (int z=-400;z<=400;z+=50) for (int x=-400;x<=400;x+=50) {
        const auto food=ground.forage(x,z,500);
        lo=std::min<I>(lo,food); hi=std::max<I>(hi,food);
    }
    CHECK(hi>lo);
    // Keep Earth species and terrain intact, compress only the year and use the
    // warm tier. Forage is constant within one biome at any given season. A
    // higher intake at the same phase proves a move across a map boundary.
    auto field=wildConfig(s);
    field.hotM=0;
    field.loadM=450;
    field.loadPerTick=512;
    field.yearS=10;
    World earth(field,wildSpecies(s,{}),ground,7);
    auto observer=landing(earth);
    observer.active=false;
    earth.setPlayer(observer);
    steps(earth,12);
    auto homes=earth.homes(0);
    int crossings=0;
    for (int tick=0;tick<300;++tick) {
        earth.step();
        auto next=earth.homes(0);
        CHECK(next.size()==homes.size());
        const I phase=I(earth.yearPhase()*1000);
        for (std::size_t i=0;i<std::min(next.size(),homes.size());++i) if (homes[i]!=next[i]) {
            const auto oldFood=ground.forage(homes[i][0],homes[i][1],phase);
            const auto newFood=ground.forage(next[i][0],next[i][1],phase);
            if (newFood>oldFood) ++crossings;
        }
        homes=std::move(next);
    }
    std::printf("Earth biome crossings to better forage %d\n",crossings);
    CHECK(crossings>0);
    return "forage east="+std::to_string(east)+" west="+std::to_string(west)+" depleted="+std::to_string(left)+" peak="+std::to_string(hi)+" crossings="+std::to_string(crossings)+"\n";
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
        out+=settlement(spec("earth"));
        out+=localForms(spec("earth"));
        localCost(spec("earth"));
        out+=migrations(spec("earth"));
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
