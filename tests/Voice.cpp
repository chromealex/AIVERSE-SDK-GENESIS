// Voices follow the body and the air: big animals call lower, dense air is
// lower and louder, thin air quiet and dull, vacuum silent, the sea carries
// fish grunts. Writes the replies and PCM hashes to a file for mode parity.
#include "Voice.h"
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace aiverse;
namespace vc=aiverse::genesis::voice;
namespace bp=aiverse::genesis::bodyplan;
using vc::I;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

namespace {
using V=plugins::json::Value;
std::string dumped;

V voice(const std::string& args,bool expected=true) {
    plugins::Result result;
    int calls=0;
    plugins::call("genesis","voice",args,[&](const plugins::Result& r) { result=r; ++calls; });
    plugins::pump();
    CHECK(calls==1 && result.ok==expected);
    if (!expected) return V{};
    dumped+=args+"\n"+result.data+"\n";
    const auto v=plugins::json::parseOr(result.data);
    CHECK(v["schema"].i64()==1 && v["experiment"].str()=="voice");
    return v;
}
const V& kitOf(const V& reply,const char* niche) {
    for (const auto& k:reply["kits"].arr) if (k["niche"].str()==niche) return k;
    throw std::runtime_error(std::string("no niche ")+niche);
}
const V* soundOf(const V& kit,const char* name) {
    for (const auto& s:kit["sounds"].arr) if (s["name"].str()==name) return &s;
    return nullptr;
}
std::uint64_t fnv(const std::string& s) {
    std::uint64_t h=1469598103934665603ull;
    for (unsigned char c:s) { h^=c; h*=1099511628211ull; }
    return h;
}

void math() {
    CHECK(vc::log2q(vc::one)==0);
    CHECK(vc::log2q(8*vc::one)==3*vc::one);
    CHECK(std::abs(vc::exp2q(vc::one/2)-92682)<=2);          // sqrt 2
    CHECK(std::abs(vc::fromLog(vc::lg(1000))-1000*vc::one)<=1000*vc::one/2000);
    CHECK(vc::tenthsDb(vc::lg(10))==99 || vc::tenthsDb(vc::lg(10))==100);
    CHECK(vc::detail::sinq(0)==0 && vc::detail::sinq(1u<<30)>=32760 && vc::detail::sinq(3u<<30)<=-32760);
}

void earth() {
    const auto e=voice(R"({"preset":"earth","seed":7})");
    const auto& air=e["media"]["air"];
    CHECK(std::abs(air["soundMmps"].i64()-340000)<3000);
    CHECK(std::abs(air["densityGm3"].i64()-1225)<15);
    CHECK(air["levelTenthsDb"].i64()>=-3 && air["levelTenthsDb"].i64()<=3);
    CHECK(e["media"]["water"]["kind"].str()=="water");
    const auto& grazer=kitOf(e,"grazer");
    CHECK(grazer["organ"].str()=="larynx" && grazer["medium"].str()=="air");
    const I f0=grazer["fundamentalMilliHz"].i64();
    std::cout<<"earth grazer f0 "<<f0/1000<<" Hz, steps "<<grazer["stepMilliHz"].i64()<<" mHz\n";
    CHECK(f0>60000 && f0<400000);
    CHECK(grazer["formantsMilliHz"].arr.size()==3);
    CHECK(soundOf(grazer,"call") && soundOf(grazer,"alarm") && soundOf(grazer,"threat") && soundOf(grazer,"step"));
    const auto& call=*soundOf(grazer,"call");
    CHECK(call["levelTenthsDb"].i64()>850 && call["levelTenthsDb"].i64()<1150);
    CHECK(call["rangeMm"].i64()>300000);                       // a deer is heard hundreds of metres away
    CHECK(grazer["stepMilliHz"].i64()>1000 && grazer["stepMilliHz"].i64()<8000);
    const auto& flyer=kitOf(e,"flyer");
    std::cout<<"earth flyer "<<flyer["organ"].str()<<" f0 "<<flyer["fundamentalMilliHz"].i64()/1000
             <<" Hz, flap "<<flyer["flapMilliHz"].i64()<<" mHz\n";
    CHECK(flyer["organ"].str()=="syrinx");
    CHECK(flyer["fundamentalMilliHz"].i64()>f0*3);
    CHECK(flyer["flapMilliHz"].i64()>1500 && flyer["flapMilliHz"].i64()<20000);
    CHECK(soundOf(flyer,"wing") && (*soundOf(flyer,"wing"))["repeatMilliHz"].i64()==flyer["flapMilliHz"].i64());
    const auto& crawler=kitOf(e,"crawler");
    std::cout<<"earth crawler "<<crawler["organ"].str()<<" flap "<<crawler["flapMilliHz"].i64()<<" mHz\n";
    CHECK(crawler["organ"].str()=="stridulation");
    const auto& swimmer=kitOf(e,"swimmer");
    CHECK(swimmer["organ"].str()=="swimbladder" && swimmer["medium"].str()=="water");
    CHECK(!soundOf(swimmer,"step") && !soundOf(swimmer,"wing"));
    // The bank is an audio.json fragment the engine reads as it is.
    const auto& bank=e["audio"];
    CHECK(std::abs(std::atof(bank["spatial"]["speedOfSound"].s.c_str())-340)<3);
    CHECK(bank["sounds"].isObject() && bank["sounds"].find("genesis.grazer.call"));
    CHECK(bank["sounds"]["genesis.grazer.call"]["synth"].arr.size()>=3);
    // Same request, same reply.
    CHECK(plugins::json::dump(voice(R"({"preset":"earth","seed":7})"))==plugins::json::dump(e));
}

// The same Earth bodies in other gases isolate the effect of the medium.
void media() {
    const auto plans=bp::fauna(bp::Environment{});
    const auto& deer=plans[0];
    vc::Atmosphere earth;
    const auto base=vc::kit(deer,earth,1000);
    auto dense=earth; dense.pressure_Pa=5*101325;
    const auto d=vc::kit(deer,dense,1000);
    CHECK(d.fundamentalMilliHz<base.fundamentalMilliHz);       // lower
    CHECK(d.sounds[0].levelTenths>base.sounds[0].levelTenths+60);   // about +7 dB
    CHECK(d.formantsMilliHz[0]==base.formantsMilliHz[0]);     // same gas, same speed of sound
    auto co2=earth; co2.nitrogen_ppm=30000; co2.oxygen_ppm=0; co2.argon_ppm=0; co2.carbon_ppm=970000;
    const auto c=vc::kit(deer,co2,1000);
    CHECK(c.medium.soundMmps<280000 && c.formantsMilliHz[0]<base.formantsMilliHz[0]*85/100);
    auto mars=co2; mars.pressure_Pa=600; mars.temperature_C=-60;
    const auto m=vc::kit(deer,mars,380);
    std::cout<<"mars medium "<<m.medium.levelTenths<<" tenths dB, cutoff "<<vc::airCutoff(m.medium)<<" Hz\n";
    CHECK(m.medium.levelTenths<-180 && m.medium.levelTenths>-260);
    CHECK(vc::airCutoff(m.medium)<vc::airCutoff(base.medium)/5);
    CHECK(m.sounds[0].rangeMm<base.sounds[0].rangeMm/5);
    auto vacuum=earth; vacuum.pressure_Pa=0;
    const auto v=vc::kit(deer,vacuum,1000);
    CHECK(v.silent && v.sounds.empty());
    const auto fish=vc::kit(plans[4],vacuum,1000);           // the sea still carries sound
    CHECK(!fish.silent && !fish.sounds.empty());
    // Heavier world: louder and quicker steps.
    const auto heavy=vc::kit(deer,earth,2000);
    const auto stepOf=[](const vc::Kit& k){ for (const auto& s:k.sounds) if (s.name=="step") return s; throw std::runtime_error("no step"); };
    CHECK(stepOf(heavy).levelTenths>=stepOf(base).levelTenths+25);
    CHECK(heavy.stepMilliHz>base.stepMilliHz*13/10);
    // Denser air slows wingbeats.
    const auto bird=vc::kit(plans[2],earth,1000), thick=vc::kit(plans[2],dense,1000);
    CHECK(thick.flapMilliHz<bird.flapMilliHz);
    // Bigger body, lower voice.
    auto big=deer; big.massMg*=20;
    CHECK(vc::kit(big,earth,1000).fundamentalMilliHz<base.fundamentalMilliHz/2);
}

void planets() {
    const auto heavy=voice(R"({"preset":"earth","seed":7,"gravityMilliG":2500,"pressurePa":400000})");
    const auto earth=voice(R"({"preset":"earth","seed":7})");
    CHECK(kitOf(heavy,"grazer")["fundamentalMilliHz"].i64()!=kitOf(earth,"grazer")["fundamentalMilliHz"].i64());
    CHECK(heavy["media"]["air"]["levelTenthsDb"].i64()>50);
    const auto empty=voice(R"({"preset":"earth","seed":7,"pressurePa":0})",true);
    CHECK(kitOf(empty,"grazer")["silent"].boolean() && kitOf(empty,"grazer")["sounds"].arr.empty());
    CHECK(empty["media"]["air"]["kind"].str()=="none");
}

// PCM is integer, so the hash is the same in both modes and on every platform.
std::string pcm() {
    std::string out;
    const auto plans=bp::fauna(bp::Environment{});
    for (const auto& p:plans) {
        const auto k=vc::kit(p,vc::Atmosphere{},1000);
        for (const auto& s:k.sounds) {
            const auto samples=vc::render(s.layers,44100,vc::seedOf(k,s.name));
            CHECK(!samples.empty());
            I peak=0;
            for (auto x:samples) peak=std::max<I>(peak,std::abs(I(x)));
            CHECK(peak>500 && peak<32767);
            const auto file=vc::wav(samples,44100);
            CHECK(file.size()==44+samples.size()*2 && file.compare(0,4,"RIFF")==0);
            out+=std::string(bp::name(p.niche))+"."+s.name+" "+std::to_string(samples.size())+" "+
                 std::to_string(fnv(file))+"\n";
        }
    }
    return out;
}
} // namespace

int main(int argc,char** argv) {
    try {
        plugins::configureGame(R"({"plugins":{"genesis":{}}})");
        CHECK(plugins::available("genesis"));
        math();
        earth();
        media();
        planets();
        voice(R"({"preset":"earth","seed":-1})",false);
        dumped+=pcm();
        if (argc>1) std::ofstream(argv[1],std::ios::binary)<<dumped;
        std::cout<<"voice ok\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"voice failed: "<<e.what()<<"\n";
        return 1;
    }
}
