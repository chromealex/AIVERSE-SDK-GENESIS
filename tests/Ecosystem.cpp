// Ecosystem runtime checks: Core 2.1 parity, ledger invariants, ECS ticking
// and the packaged plugin method. Runs in both numeric modes.
#include "Ecosystem.h"
#include "engine/platform/Plugins.h"
#include "engine/platform/PluginJson.h"
#include <cstdio>
#include <iostream>
#include <stdexcept>

using namespace aiverse;
namespace eco=genesis::ecosystem;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

namespace {
struct Hash {
    unsigned long long h=1469598103934665603ULL;
    void add(long long x) { for (int i=0;i<8;++i) { h^=(x>>(8*i))&255; h*=1099511628211ULL; } }
};
struct Golden { const char* variant; const char* pair; long capacity, births, deaths; unsigned long long hash; };
// Produced by the Core 2.1 owners at 6cfd16a2 (src/Core21Integration.h,
// chemical_J=0, solar_J=81920, 4096 windows). See docs/ecosystem.md.
constexpr Golden golden[]={
    {"baseline","v19p00",8,4,6,0x34422c17e37e2f6bULL},
    {"baseline","v19p00",16,4,6,0xb188363268a342ebULL},
    {"baseline","v19p42",8,4,6,0x098427a0058a6f82ULL},
    {"baseline","v19p42",16,4,6,0x52b91ade74ca0de2ULL},
    {"metabolism","v19p00",8,107,109,0xe5e61434f8a57830ULL},
    {"metabolism","v19p00",16,138,140,0x4289eaa91eb7efd3ULL},
    {"metabolism","v19p42",8,6,8,0xe0622bcb359adec6ULL},
    {"metabolism","v19p42",16,6,8,0x43c791f0edbc6190ULL},
    {"competition","v19p00",8,121,123,0x84cbcd69fd65f4c9ULL},
    {"competition","v19p00",16,15,17,0x455108968ba69abcULL},
    {"competition","v19p42",8,76,78,0xef6777cc4220f9fdULL},
    {"competition","v19p42",16,22,24,0x3dc14708144f484eULL},
    {"reproduction","v19p00",8,4,6,0x34422c17e37e2f6bULL},
    {"reproduction","v19p00",16,4,6,0xb188363268a342ebULL},
    {"reproduction","v19p42",8,4,6,0x098427a0058a6f82ULL},
    {"reproduction","v19p42",16,4,6,0x52b91ade74ca0de2ULL},
    {"lifecycle","v19p00",8,263,265,0x1520eaf16381cce0ULL},
    {"lifecycle","v19p00",16,1043,1045,0x1b82e548b53e92ebULL},
    {"lifecycle","v19p42",8,464,466,0x06bd62aed8218f21ULL},
    {"lifecycle","v19p42",16,912,914,0xf0297b606e7b0030ULL},
};

eco::Config core21(const Golden& g) {
    eco::Config c;
    c.seed=std::string("C21/")+g.pair;
    c.capacity=g.capacity;
    c.windows=4096;
    c.solar_J=81920;
    const std::string v=g.variant;
    c.enabled={v=="metabolism",v=="metabolism",v=="competition",v=="reproduction",v=="lifecycle"};
    return c;
}

void checkParity() {
    for (const auto& g:golden) {
        World w;
        auto e=w.create();
        w.add<eco::State>(e,eco::opening(core21(g)));
        Hash h;
        for (int i=0;i<4096;++i) {
            eco::commit(w,e);
            const auto& s=w.get<eco::State>(e);
            h.add(s.heat_J);
            h.add(s.spill_J);
            for (std::size_t k=0;k<s.nodes.size();++k) {
                const auto& n=s.nodes[k];
                h.add(n.id); h.add(n.parent); h.add(n.energy_J); h.add(n.sleep);
                h.add(n.bits.bias+2*n.bits.share+4*n.bits.tag);
                h.add(s.life[k].damage); h.add(s.life[k].patch);
            }
        }
        const auto& s=w.get<eco::State>(e);
        if (s.births!=g.births || s.deaths!=g.deaths || h.h!=g.hash) {
            std::cerr<<g.variant<<' '<<g.pair<<' '<<g.capacity<<'\n';
            CHECK(!"Core 2.1 parity");
        }
    }
}

void checkLedger() {
    for (auto light:{eco::Light::flat,eco::Light::pulse,eco::Light::season,eco::Light::combined})
    for (bool renewable:{false,true})
    for (long capacity:{2L,16L,64L}) {
        eco::Config c;
        c.capacity=capacity;
        c.windows=3000;
        c.renewable=renewable;
        c.light=light;
        c.peak_J=capacity>=16 ? 160 : 80;
        World w;
        auto e=w.create();
        w.add<eco::State>(e,eco::opening(c));
        for (int i=0;i<c.windows;++i) {
            const auto before=w.get<eco::State>(e);
            const auto t=eco::commit(w,e);
            const auto& s=w.get<eco::State>(e);
            CHECK(eco::total(s)==s.supplied_J+100);
            CHECK(s.nodes.size()<=std::size_t(capacity));
            CHECK(t.light_J==t.solarUsed_J+t.spill_J);
            CHECK(t.patches_J[0]+t.patches_J[1]<=t.light_J && t.patches_J[0]>=0 && t.patches_J[1]>=0);
            if (!renewable) CHECK(s.solar_J==before.solar_J-t.light_J);
            for (const auto& r:t.rows) CHECK(r.light<=r.demand && r.demand<=eco::maxPackets);
        }
    }
    // A steady star keeps a population alive past the finite reserve.
    eco::Config c;
    c.renewable=true;
    c.windows=8192;
    World w;
    auto e=w.create();
    w.add<eco::State>(e,eco::opening(c));
    for (int i=0;i<c.windows;++i) eco::commit(w,e);
    CHECK(!w.get<eco::State>(e).nodes.empty());
    // A finite reserve runs out and the population ends.
    c.renewable=false;
    World f;
    auto g=f.create();
    f.add<eco::State>(g,eco::opening(c));
    for (int i=0;i<c.windows;++i) eco::commit(f,g);
    CHECK(f.get<eco::State>(g).nodes.empty() && f.get<eco::State>(g).solar_J==0);
    // Windows are bounded, configs are validated.
    bool threw=false;
    try { eco::commit(f,g); } catch (const std::invalid_argument&) { threw=true; }
    CHECK(threw);
    for (auto bad:{eco::Config{.capacity=1},eco::Config{.peak_J=15},eco::Config{.solar_J=-10},
                   eco::Config{.seed=""}}) {
        threw=false;
        try { (void)eco::opening(bad); } catch (const std::invalid_argument&) { threw=true; }
        CHECK(threw);
    }
}

void checkWorld() {
    // tick() advances every ecosystem in a world independently and matches commit().
    World a,b;
    std::vector<Entity> ea,eb;
    for (const char* seed:{"north","south","east"}) {
        eco::Config c;
        c.seed=seed;
        c.renewable=true;
        c.capacity=32;
        c.peak_J=160;
        c.windows=500;
        ea.push_back(a.create());
        a.add<eco::State>(ea.back(),eco::opening(c));
        eb.push_back(b.create());
        b.add<eco::State>(eb.back(),eco::opening(c));
    }
    for (int i=0;i<600;++i) eco::tick(a);
    for (auto e:eb) for (int i=0;i<500;++i) eco::commit(b,e);
    for (std::size_t k=0;k<ea.size();++k) {
        const auto& x=a.get<eco::State>(ea[k]);
        const auto& y=b.get<eco::State>(eb[k]);
        CHECK(x.index==500 && y.index==500 && x.births==y.births && x.heat_J==y.heat_J &&
              x.nodes.size()==y.nodes.size());
    }
    CHECK(a.get<eco::State>(ea[0]).births!=a.get<eco::State>(ea[1]).births ||
          a.get<eco::State>(ea[0]).heat_J!=a.get<eco::State>(ea[1]).heat_J);
}

plugins::Result invoke(const std::string& method,const std::string& args,bool expected=true) {
    int calls=0;
    plugins::Result result;
    plugins::call("genesis",method,args,[&](const auto& r){ ++calls; result=r; });
    plugins::pump();
    plugins::pump();
    CHECK(calls==1 && result.ok==expected);
    return result;
}

void checkPlugin() {
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    CHECK(plugins::available("genesis"));
    const std::string args=R"({"seed":"demo","capacity":32,"windows":4096,"renewable":true,"peak_J":160,"every":256,"individuals":true})";
    const auto text=invoke("ecosystem",args).data;
    CHECK(invoke("ecosystem",args).data==text);
    auto doc=plugins::json::parseOr(text);
    CHECK(doc["schema"].str()=="genesis.ecosystem/1");
    CHECK(doc["windows"].num()==4096 && doc["energyResidual_J"].num()==0);
    CHECK(doc["series"].arr.size()==16 && doc["alive"].num()>0);
    CHECK(doc["individuals"].arr.size()==std::size_t(doc["alive"].num()));
    auto summary=plugins::json::parseOr(invoke("ecosystem",R"({"seed":"C21/v19p00","capacity":16,"windows":4096,"metabolism":false,"mutation":false,"competition":false,"reproduction":false,"lifecycle":true,"every":0})").data);
    CHECK(summary["births"].num()==1043 && summary["deaths"].num()==1045 && summary["extinct"].num()>0);
    for (const char* bad:{R"({"capacity":1})",R"({"light":"dark"})",R"({"windows":70000})",
                          R"({"chemical_J":960})",R"({"climate":true})",R"({"renewable":1})",
                          R"({"every":1,"windows":8192})","[]"})
        invoke("ecosystem",bad,false);
}
} // namespace

int main() try {
    checkParity();
    checkLedger();
    checkWorld();
    checkPlugin();
    std::cout<<"ecosystem ok\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"ecosystem failed: "<<e.what()<<'\n';
    return 1;
}
