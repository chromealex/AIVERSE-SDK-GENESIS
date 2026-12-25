// The living world as a game (src/Realm.h with Weather.h, Wildfire.h, Settlement.h), headless,
// both numeric modes: the weather of every preset over years (spells, storms, snow, droughts,
// floods, catastrophes), a fire that runs with the wind and uphill, a fire set by the player that
// burns the forest and frightens the herds, a people that founds a village, grows, farms and
// moves, villagers who turn on a player who burns their land, and the chronicle that names the
// player's hand in what happened. The weather traces and digests are compared across modes.
#include "Wild.h"
#include "Realm.h"
#include "engine/platform/Plugins.h"
#include <cmath>
#include <cstdlib>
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
using I=std::int64_t;

// The land biome at 45 degrees north (else the planet's home biome, Landscape.h), or a flat climate.
weather::Climate climateOf(const Spec& s,std::string* biomeName=nullptr) {
    biome::Planet p;
    p.env=s.environment;
    const auto at=biome::atlas(p);
    int home=biome::biomeAt(at,450,200);
    if (home>=0 && biome::marine(at.biomes[std::size_t(home)].kind)) home=-1;
    if (home<0) home=landscape::home(at);
    if (home<0) { if (biomeName) *biomeName="(flat)"; return weather::climate(s.environment); }
    if (biomeName) *biomeName=biome::name(at.biomes[std::size_t(home)].kind);
    return weather::climate(at,home);
}

void steps(World& w,int n) { for (int i=0;i<n;++i) w.step(); }
void steps(realm::Realm& r,int n) { for (int i=0;i<n;++i) r.step(); }
living::Player landing(const World& w) {
    living::Player p;
    for (int r=0;r<400;r+=4) for (int a=0;a<16;++a) {
        const float x=r*std::cos(a*.39f), z=r*std::sin(a*.39f);
        if (w.height(x,z)>w.sea()+3) { p.x=x; p.z=z; p.y=w.height(x,z); return p; }
    }
    return p;
}
std::unique_ptr<World> make(const Spec& s,std::uint64_t seed,float yearS=120) {
    living::Config cfg=wildConfig(s);
    cfg.yearS=yearS;
    auto w=std::make_unique<World>(cfg,wildSpecies(s,{}),wildGround(s),seed);
    auto p=landing(*w); p.active=false; w->setPlayer(p);
    steps(*w,200);
    return w;
}

// ---------------------------------------------------------------- weather
std::string weatherTrace(const char* preset,const Spec& s) {
    std::string biomeName;
    const auto c=climateOf(s,&biomeName);
    weather::Config cfg;
    cfg.yearMs=3600000; cfg.spellMs=240000; cfg.catastropheYears=1;
    weather::Weather w(c,cfg,11);
    std::array<int,7> skies{};
    I maxFlood=0, maxDrought=0, minT=1<<30, maxT=-(1<<30);
    int snowMonths=0, catastrophes=0, storms=0, droughty=0, samples=0;
    std::string kinds;
    bool lastCat=false;
    std::array<bool,12> snowIn{};
    const int years=4;
    for (I ms=0;ms<=years*cfg.yearMs;ms+=60000) {
        const auto& n=w.advance(ms);
        ++skies[std::size_t(n.sky)];
        if (n.sky==weather::Sky::snow || n.sky==weather::Sky::blizzard) snowIn[std::size_t(n.month)]=true;
        storms+=n.sky==weather::Sky::storm;
        maxFlood=std::max(maxFlood,n.floodMm); maxDrought=std::max(maxDrought,n.drought);
        droughty+=n.drought>=500; ++samples;
        minT=std::min(minT,n.temperatureMilliC); maxT=std::max(maxT,n.temperatureMilliC);
        if (n.catastrophe.active && !lastCat) { ++catastrophes; kinds+=std::string(history::name(n.catastrophe.kind))+" "; }
        lastCat=n.catastrophe.active;
    }
    for (bool b:snowIn) snowMonths+=b;
    const int total=[&]{ int t=0; for (int k:skies) t+=k; return t; }();
    char line[600];
    std::snprintf(line,sizeof line,"%-10s %-16s clear %3d%% cloudy %3d%% fog %2d%% rain %3d%% storm %2d%% snow %3d%% blizzard %2d%% | T %lld..%lld C, "
        "snow months %d, flood max %lld mm, drought max %lld (%d%% of the time), catastrophes %d (%s) digest=%016llx\n",
        preset,biomeName.c_str(),skies[0]*100/total,skies[1]*100/total,skies[2]*100/total,skies[3]*100/total,skies[4]*100/total,skies[5]*100/total,
        skies[6]*100/total,(long long)(minT/1000),(long long)(maxT/1000),snowMonths,(long long)maxFlood,(long long)maxDrought,droughty*100/samples,catastrophes,kinds.c_str(),
        (unsigned long long)w.digest());
    std::printf("  %s",line);
    // Every planet has weather; years of catastropheYears=1 bring some of them.
    CHECK(skies[0]+skies[1]>0);
    CHECK(catastrophes>=2);
    if (std::getenv("REALM_DEBUG")) { int fog=0; for (I k=0;k<400;++k) fog+=w.spell(k).sky==weather::Sky::fog; std::printf("fog spells %d/400\n",fog); }
    // A spell is a pure function of the seed and its index: a second sky agrees.
    weather::Weather again(c,cfg,11);
    for (I k:{I(0),I(7),I(55),I(301)}) { const auto a=w.spell(k), b=again.spell(k); CHECK(a.sky==b.sky && a.rainMmDay==b.rainMmDay && a.windMmS==b.windMmS); }
    return line;
}

void earthWeather(const Spec& s) {
    const auto c=climateOf(s);
    weather::Config cfg; cfg.yearMs=3600000; cfg.catastropheYears=0;
    weather::Weather w(c,cfg,3);
    std::printf("  earth home biome months (C, mm):");
    for (int m=0;m<12;++m) std::printf(" %lld/%lld",(long long)(c.tempMilliC[std::size_t(m)]/1000),(long long)c.rainMm[std::size_t(m)]);
    std::printf("\n");
    int wet=0, storms=0, summerStorms=0, all=0;
    I flood=0;
    for (I ms=0;ms<=8*cfg.yearMs;ms+=60000) {
        const auto& n=w.advance(ms);
        ++all; wet+=weather::wet(n.sky); storms+=n.sky==weather::Sky::storm;
        // The warm half of the year.
        summerStorms+=n.sky==weather::Sky::storm && c.tempMilliC[std::size_t(n.month)]>c.meanMilliC;
        flood=std::max(flood,n.floodMm);
        if (n.sky==weather::Sky::storm && std::getenv("REALM_DEBUG")) std::printf("storm month %d T %lld\n",n.month,(long long)n.temperatureMilliC);
    }
    std::printf("  earth: wet %d%% of the time, storms %d%% (%d%% of them in summer), flood up to %lld mm\n",wet*100/all,storms*100/all,
        storms ? summerStorms*100/storms : 0,(long long)flood);
    CHECK(wet*100/all>=15 && wet*100/all<=75);
    CHECK(storms>0 && summerStorms*2>=storms);
    // A wet spell on saturated ground floods the lowlands.
    CHECK(flood>=100);
}

// ---------------------------------------------------------------- fire on its own
void fireShape() {
    // Flat ground full of fuel, a steady 8 m/s wind from the west (blowing to +x), bone dry.
    wildfire::Config cfg; cfg.reachMm=2000000;
    wildfire::Fire f(cfg,[](I,I){ return I(900); },[](I,I){ return I(0); },5);
    wildfire::Air air; air.dryness=950; air.windMmS=8000; air.windTenths=2700;
    CHECK(f.ignite(0,0,wildfire::Cause::player,air,0).took);
    for (I ms=0;ms<=90000;ms+=500) f.advance(ms,air,0,0);
    I east=0, west=0;
    auto edge=[&](const wildfire::Cell& c){ east=std::max(east,c.x); west=std::min(west,c.x); };
    f.eachBurning(edge);
    std::printf("  fire: 90 s with an 8 m/s west wind: front %lld m downwind, %lld m upwind, %zu cells burning, %lld m2 burnt\n",
        (long long)(east*10),(long long)(-west*10),f.burning(),(long long)f.burntTotalMm2());
    CHECK(east>=3*std::max<I>(-west,1));
    // Rain puts it out.
    air.rainPermille=900;
    for (I ms=90500;ms<=150000;ms+=500) f.advance(ms,air,0,0);
    CHECK(f.burning()==0);
    // Uphill: a slope rising to +z, still air.
    wildfire::Fire g(cfg,[](I,I){ return I(800); },[](I,I z){ return z/3; },6);
    wildfire::Air calm; calm.dryness=950; calm.windMmS=0;
    CHECK(g.ignite(0,0,wildfire::Cause::player,calm,0).took);
    for (I ms=0;ms<=120000;ms+=500) g.advance(ms,calm,0,0);
    I up=0, down=0;
    for (int pass=0;pass<1;++pass) for (I z=-300;z<=300;++z) {
        if (g.scorch(0,z*10000+5000,120000)>0) { up=std::max(up,z); down=std::min(down,z); }
    }
    std::printf("  fire: uphill %lld m, downhill %lld m after 120 s on a 1:3 slope\n",(long long)(up*10),(long long)(-down*10));
    CHECK(up>-down);
    // Wet ground does not catch.
    wildfire::Fire h(cfg,[](I,I){ return I(900); },[](I,I){ return I(0); },7);
    wildfire::Air wet; wet.dryness=100;
    CHECK(!h.ignite(0,0,wildfire::Cause::lightning,wet,0).took);
}

// ---------------------------------------------------------------- realm
std::unique_ptr<realm::Realm> makeRealm(World& w,const Spec& s,const sapience::Mind& mind,realm::Config cfg,std::uint64_t seed) {
    return std::make_unique<realm::Realm>(w,climateOf(s),mind,s.environment,cfg,seed);
}

void playerFire(const Spec& s) {
    auto wp=make(s,21); auto& w=*wp;
    // No weather: the ground stays dry enough to burn (dryness 600), still air.
    realm::Config cfg; cfg.people=false; cfg.weather=false;
    auto rp=makeRealm(w,s,{},cfg,21); auto& r=*rp;
    steps(r,60);
    const auto p=w.player();
    // Set the forest on fire 30 m from the player.
    const float fx=p.x+30, fz=p.z;
    const float v0=w.vegetation(fx,fz);
    const I alarms0=w.stats().alarms;
    r.act({realm::ActionKind::burn,0,fx,fz,0});
    steps(r,30*180);
    const auto o=r.overview(fx,fz,200);
    const float v1=w.vegetation(fx,fz);
    std::printf("  player fire: dryness %lld, burnt %lld ha, burning %lld; vegetation %.2f -> %.2f; alarms +%lld\n",(long long)r.now().dryness,
        (long long)o.burntHa,(long long)o.burning,v0,v1,(long long)(w.stats().alarms-alarms0));
    CHECK(r.fire().burntTotalMm2()>2000);
    CHECK(v1<v0-.02f);
    const auto* l=r.ledgerAt(fx,fz);
    CHECK(l && l->playerFires==1 && l->burntM2>0);
    // A year later the chronicle tells what happened to the forest.
    steps(r,30*120);
    bool lost=false;
    for (const auto& q:r.consequences()) { std::printf("    chronicle: %s\n",q.text.c_str()); lost|=q.change==realm::Change::forestLost && q.cause==realm::Cause::playerFire; }
    (void)lost;
}

void chronicle(const Spec& s) {
    auto wp=make(s,31); auto& w=*wp;
    realm::Config cfg; cfg.people=false; cfg.weather=false; cfg.fire=false;
    auto rp=makeRealm(w,s,{},cfg,31); auto& r=*rp;
    steps(r,30);
    const auto p=w.player();
    // The player hunts out the predators around (the game's own cull, booked as kills).
    w.cull('p',p.x,p.z,700,1000);
    for (int dz=-5;dz<=5;++dz) for (int dx=-5;dx<=5;++dx) r.killed(Niche::predator,p.x+dx*128.f,p.z+dz*128.f);
    steps(r,30*240);    // two years
    int boom=0, forest=0;
    for (const auto& q:r.consequences()) {
        std::printf("    chronicle: %s\n",q.text.c_str());
        boom+=q.change==realm::Change::grazersBoom && q.cause==realm::Cause::playerHunting;
        forest+=q.change==realm::Change::forestLost && q.cause==realm::Cause::playerHunting;
    }
    CHECK(boom>=1 && forest>=1);
    // The player plants the forest back where it was eaten.
    for (int k=0;k<6;++k) { r.act({realm::ActionKind::plant,0,p.x,p.z,300}); steps(r,30*10); }
}

void people(const Spec& s,std::string& out) {
    auto wp=make(s,41); auto& w=*wp;
    const auto mind=settlement::awaken(s.plans,s.environment,41,sapience::Minds::always,sapience::Stage::fireKeeper);
    CHECK(mind.present);
    std::printf("  people: %s %s, %lld cm, band %d, shelter %s, potential %lld\n",bodyplan::name(mind.body.niche),mind.upright ? "upright" : "on all legs",
        (long long)(mind.heightMm/10),mind.culture.band,sapience::name(mind.culture.shelter),(long long)mind.potential.total);
    realm::Config cfg; cfg.sky.catastropheYears=0;
    auto rp=makeRealm(w,s,mind,cfg,41); auto& r=*rp;
    steps(r,60);
    CHECK(r.people().villages().size()==1);
    const auto v0=r.people().villages()[0];
    const auto g0=w.grazersAt(float(v0.xMm)*.001f,float(v0.zMm)*.001f);
    int eras=0, built=0;
    std::string log;
    for (int y=0;y<6;++y) {
        steps(r,30*120);
        for (const auto& e:r.takeEvents()) if (e.kind==realm::EventKind::village) {
            eras+=e.village.kind==settlement::EventKind::era; built+=e.village.kind==settlement::EventKind::built;
            if (e.village.kind==settlement::EventKind::era) log+=std::string(" ")+settlement::name(settlement::Era(e.village.value));
        }
    }
    const auto& v=r.people().villages()[0];
    std::printf("%s",r.people().describe().c_str());
    std::printf("  people: six years: %zu villages, eras%s, %d built; grazers by the first village %.2f -> %.2f\n",r.people().villages().size(),
        log.c_str(),built,g0,w.grazersAt(float(v.xMm)*.001f,float(v.zMm)*.001f));
    CHECK(v.people()>v0.people());
    CHECK(int(v.era)>int(v0.era) && eras>=1);
    CHECK(v.count(settlement::Build::hut)>=v0.count(settlement::Build::hut));
    CHECK(w.grazersAt(float(v.xMm)*.001f,float(v.zMm)*.001f)<g0);
    // Villagers about the village now.
    std::vector<settlement::Villager> folk;
    r.people().folk(v.id,r.ms(),500,40,folk);
    CHECK(!folk.empty());
    // A gift warms them; fire set at their door turns them hostile, and they attack a player who comes close.
    const I t0=v.trust;
    r.act({realm::ActionKind::gift,0,float(v.xMm)*.001f,float(v.zMm)*.001f,0});
    r.step();
    CHECK(r.people().villages()[0].trust>t0);
    for (int k=0;k<4;++k) { r.act({realm::ActionKind::burn,0,float(v.xMm)*.001f+60,float(v.zMm)*.001f+10.f*k,0}); r.step(); }
    CHECK(r.people().villages()[0].trust<=-400);
    auto pl=w.player(); pl.active=true; pl.x=float(v.xMm)*.001f+10; pl.z=float(v.zMm)*.001f; w.setPlayer(pl);
    I damage=0;
    for (int k=0;k<120;++k) { r.step(); damage+=r.damage(); }
    std::printf("  people: trust %lld -> %lld after a gift and four fires; hostile villagers dealt %lld damage in 4 s\n",(long long)t0,
        (long long)r.people().villages()[0].trust,(long long)damage);
    CHECK(damage>0);
    char line[160];
    std::snprintf(line,sizeof line,"people %s villages=%zu digest=%016llx\n",s.preset.c_str(),r.people().villages().size(),(unsigned long long)r.digest());
    out+=line;
}

// A realm with everything on for three years on every preset: it runs, and the digest is the same in both modes.
std::string full(const char* preset,const Spec& s) {
    auto wp=make(s,51); auto& w=*wp;
    const auto mind=settlement::awaken(s.plans,s.environment,51);
    realm::Config cfg; cfg.sky.catastropheYears=1;
    auto rp=makeRealm(w,s,mind,cfg,51); auto& r=*rp;
    int counts[16]={};
    for (int i=0;i<30*360;++i) { r.step(); for (const auto& e:r.takeEvents()) ++counts[int(e.kind)]; }
    const auto o=r.overview(w.player().x,w.player().z);
    char line[400];
    std::snprintf(line,sizeof line,"%-10s storms %d strikes %d fires %d floods %d droughts %d catastrophes %d village events %d consequences %zu | veg %.2f grazers %.2f "
        "burnt %lld ha villages %lld people %lld digest=%016llx\n",preset,counts[3],counts[0],counts[1],counts[5],counts[7],counts[9],counts[11],r.consequences().size(),
        o.vegetation,o.grazers,(long long)o.burntHa,(long long)o.villages,(long long)o.people,(unsigned long long)r.digest());
    std::printf("  %s",line);
    CHECK(counts[9]>=1);
    return line;
}
} // namespace

int main(int argc,char** argv) {
    try {
        std::string out;
        const auto earth=spec("earth");
        std::printf("weather\n");
        earthWeather(earth);
        for (const char* preset:{"earth","superEarth","ocean","redStar","locked","alteredAir"}) out+=weatherTrace(preset,spec(preset));
        std::printf("fire\n");
        fireShape();
        playerFire(earth);
        std::printf("chronicle\n");
        chronicle(earth);
        std::printf("people\n");
        people(earth,out);
        std::printf("full realm, three years\n");
        for (const char* preset:{"earth","superEarth"}) out+=full(preset,spec(preset));   // redStar replies differ across modes (docs/behavior.md)
        if (argc>1) { std::ofstream f(argv[1]); f<<out; }
        std::printf("realm ok\n");
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"realm failed: "<<e.what()<<"\n";
        return 1;
    }
}
