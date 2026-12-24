// Social life checks (src/Social.h in src/Living.h), headless, both numeric modes: the integer
// social table of every preset (compared across modes), herd composition (sexes, young at their
// mother's side, a leader), the year (births in spring, young that grow), the rut (sparring, a
// male that charges the player), mothers that defend their young from predators, and
// territories that tile the land.
#include "Wild.h"
#include "engine/platform/Plugins.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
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
using living::Act;
using bodyplan::Niche;

void steps(World& w,int n) { for (int i=0;i<n;++i) w.step(); }
living::Player landing(const World& w) {
    living::Player p;
    for (int r=0;r<400;r+=4) for (int a=0;a<16;++a) {
        const float x=r*std::cos(a*.39f), z=r*std::sin(a*.39f);
        if (w.height(x,z)>w.sea()+1) { p.x=x; p.z=z; p.y=w.height(x,z); return p; }
    }
    return p;
}
void walk(World& w,float tx,float tz,float speed) {
    auto p=w.player();
    const float dx=tx-p.x, dz=tz-p.z, d=std::hypot(dx,dz);
    if (d<1e-3f || speed<=0) { p.vx=p.vz=0; }
    else { const float s=std::min(speed,d/World::kDt); p.vx=dx/d*s; p.vz=dz/d*s; p.x+=p.vx*World::kDt; p.z+=p.vz*World::kDt; }
    p.y=w.height(p.x,p.z);
    w.setPlayer(p);
    w.step();
}
std::vector<living::Species> noPredators(std::vector<living::Species> v) { v[1].present=false; return v; }
// A world at a year phase (0 midwinter, births on Earth from 0.2 to 0.4, rut from about 0.67).
World at(const Spec& s,float phase,std::uint64_t seed,bool predators=false) {
    living::Config cfg;
    cfg.yearStart=phase;
    World w(cfg,predators ? wildSpecies(s,{}) : noPredators(wildSpecies(s,{})),wildGround(s),seed);
    auto p=landing(w);
    p.active=false;         // a spectator: animals ignore the player
    w.setPlayer(p);
    return w;
}

void table(const Spec& earth,const Spec& locked) {
    const auto e=wildSpecies(earth,{});
    const auto& deer=e[0].social;
    const auto& wolf=e[1].social;
    // A deer carries one calf for about six months and is weaned in four; births in spring.
    CHECK(deer.gestationDays>150 && deer.gestationDays<240 && deer.litter==1);
    CHECK(deer.care==social::Care::mother && deer.leader==social::Leader::matriarch && deer.display==social::Display::spar);
    CHECK(deer.birthStart>=150 && deer.birthStart<=250 && deer.birthLength<400);
    CHECK(deer.malePermille>1150 && deer.femalePermille>500 && deer.territoryMm==0);
    // Wolves: a short gestation, a litter, the pack raises it; a strict order and a territory.
    CHECK(wolf.gestationDays<deer.gestationDays/2 && wolf.litter>=4 && wolf.care==social::Care::group);
    CHECK(wolf.leader==social::Leader::alpha && wolf.rankPermille>deer.rankPermille && wolf.territoryMm>20000);
    CHECK(e[2].social.care==social::Care::both && e[2].social.display==social::Display::song);
    CHECK(e[3].social.care==social::Care::none && e[4].social.care==social::Care::none);
    // Mating comes one gestation before the births.
    CHECK(social::mod1000(deer.birthStart-deer.matingStart)==deer.gestationDays*1000/365);
    // A tidally locked world has no seasons: breeding all year round.
    for (const auto& s:wildSpecies(locked,{})) if (s.social.present) CHECK(s.social.matingLength==1000 && s.social.birthLength==1000);
}

void composition(const Spec& earth) {
    auto w=at(earth,.36f,21);      // spring: this year's calves at heel
    steps(w,30*60);
    int adults=0, males=0, young=0, heel=0, near=0;
    std::map<std::uint64_t,int> leaders;     // herd (id / 64) -> leaders
    std::map<std::uint64_t,std::pair<float,float>> lead;
    for (auto& a:w.agents()) {
        if (a.species!=0) continue;
        leaders[a.id/64]+=a.leader;
        if (a.leader) lead[a.id/64]={a.x,a.z};
        if (a.young) {
            ++young;
            const auto m=w.mother(a.id);
            living::Instance mom{};
            for (auto& b:w.agents()) if (b.id==m) mom=b;
            if (m) { ++heel; near+=std::hypot(mom.x-a.x,mom.z-a.z)<6.f; }
            CHECK(a.scale<.9f);
        } else { ++adults; males+=a.male; }
    }
    int herds=0, led=0;
    for (auto& [h,n]:leaders) { ++herds; led+=n==1; }
    std::printf("  composition: %d adults (%d males), %d young, %d/%d young within 6 m of their mother, %d/%d herds with one leader\n",
        adults,males,young,near,heel,led,herds);
    CHECK(young>0 && males>0 && males*2<adults);
    CHECK(heel>0 && near*10>=heel*8);
    CHECK(herds>0 && led==herds);
    // Members keep with their leader: the herd's members are within a few spacings of her.
    int close=0, all=0;
    for (auto& a:w.agents()) if (a.species==0 && lead.count(a.id/64)) {
        ++all; close+=std::hypot(a.x-lead[a.id/64].first,a.z-lead[a.id/64].second)<25.f;
    }
    CHECK(close*10>=all*9);
}

void year(const Spec& earth) {
    // Young of last year are nearly grown at the end of winter; spring calves are small.
    auto late=at(earth,.15f,23), early=at(earth,.42f,23);
    steps(late,300); steps(early,300);
    auto meanYoung=[](World& w) {
        float s=0; int n=0;
        for (auto& a:w.agents()) if (a.species==0 && a.young) { s+=a.scale; ++n; }
        return n ? s/float(n) : 0.f;
    };
    const float ml=meanYoung(late), me=meanYoung(early);
    std::printf("  young size: %.2f at the end of winter, %.2f in spring\n",ml,me);
    CHECK(ml>0 && me>0 && me<ml);
    // Through the birth window calves are born into the hot herds near the player.
    auto w=at(earth,.19f,25);
    steps(w,30*300);         // 300 s = 0.083 of the 3600 s game year
    std::printf("  births in 5 min of spring: %lld, young loaded %lld of %lld animals\n",(long long)w.stats().births,
        (long long)w.stats().young,(long long)w.stats().animals);
    CHECK(w.stats().births>0);
    CHECK(w.birthing(0) && !w.mating(0));
}

void rut(const Spec& earth) {
    const auto so=wildSpecies(earth,{})[0].social;   // a copy: the list of species is gone after this line
    const float phase=float(so.matingStart+so.matingLength/4)*.001f;
    // Spectating: the top males of a herd spar now and then.
    auto w=at(earth,phase,27);
    CHECK(w.mating(0));
    steps(w,30*180);
    std::printf("  rut: %lld sparring bouts in 3 min\n",(long long)w.stats().displays);
    CHECK(w.stats().displays>0);
    // Walking at the herds: in the rut a stag charges the player; in spring (no rut, the calves'
    // mothers are lighter than the player) the herds only run.
    auto charges=[&](float ph) {
        auto v=at(earth,ph,29);
        auto p=v.player(); p.active=true; v.setPlayer(p);
        steps(v,200);
        int n=0;
        for (int t=0;t<30*240;++t) {
            living::Instance g{};
            float best=200;
            for (auto& a:v.agents()) {
                if (a.species!=0 || !a.male || a.young) continue;
                const float d=std::hypot(a.x-v.player().x,a.z-v.player().z);
                if (d<best) { best=d; g=a; }
            }
            if (best<200) walk(v,g.x,g.z,1.6f); else walk(v,v.player().x+40,v.player().z,3.f);
            for (auto& e:v.takeEvents()) n+=e.kind==living::EventKind::charged;
            if (v.player().health<=0) break;
        }
        return std::make_pair(n,v.player().health);
    };
    const auto inRut=charges(phase), spring=charges(.36f);
    std::printf("  charges at the player: %d in the rut (health %.0f), %d in spring\n",inRut.first,inRut.second,spring.first);
    CHECK(inRut.first>0 && spring.first==0);
}

void defense(const Spec& earth) {
    // Spring with wolves: hunters go for calves, mothers run at them and drive some off.
    I defended=0, preyed=0, young=0;
    for (std::uint64_t seed:{31,32,33}) {
        auto w=at(earth,.3f,seed,true);
        steps(w,30*300);
        defended+=w.stats().defended; preyed+=w.stats().preyed; young+=w.stats().young;
    }
    std::printf("  defense: %lld hunts on calves driven off by their mothers, %lld animals preyed\n",(long long)defended,(long long)preyed);
    CHECK(defended>0);
}

void territory(const Spec& earth) {
    auto w=at(earth,.5f,35,true);
    steps(w,60);
    const auto& so=w.species()[1].social;
    const float S=float(so.territoryMm)*.001f*1.7725f;
    const auto homes=w.homes(1);
    float closest=1e9f;
    for (std::size_t i=0;i<homes.size();++i) for (std::size_t j=i+1;j<homes.size();++j)
        closest=std::min(closest,std::hypot(homes[i][0]-homes[j][0],homes[i][1]-homes[j][1]));
    std::printf("  territory: %zu packs loaded, radius %.0f m, closest dens %.0f m apart\n",homes.size(),so.territoryMm*.001,closest);
    CHECK(homes.size()>3 && closest>=S*.45f);
}
} // namespace

int main(int argc,char** argv) {
    try {
        std::string out;
        for (const char* preset:{"earth","superEarth","ocean","redStar","locked","alteredAir"}) {
            out+=std::string("# ")+preset+"\n";
            for (const auto& s:wildSpecies(spec(preset),{})) out+=std::string(bodyplan::name(s.niche))+" "+social::describe(s.social)+"\n";
        }
        std::cout<<out;
        if (argc>1) std::ofstream(argv[1])<<out;
        const auto earth=spec("earth");
        table(earth,spec("locked"));
        composition(earth);
        year(earth);
        rut(earth);
        defense(earth);
        territory(earth);
        std::cout<<"social ok\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"social: "<<e.what()<<"\n";
        return 1;
    }
}
