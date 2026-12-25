// The engine plays what GENESIS renders: every synth of the Earth kits parses
// with the AIVERSE synth parser (audio/Synth.h) and its float renderer gives
// the same waveform as the integer `voice::render` used for WAV export.
#include "Voice.h"
#include "engine/audio/Synth.h"
#include "engine/data/Json.h"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

namespace vc=aiverse::genesis::voice;
namespace bp=aiverse::genesis::bodyplan;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

int main() try {
    int sounds=0;
    double worst=1;
    for (const auto& p:bp::fauna(bp::Environment{})) {
        const auto k=vc::kit(p,vc::Atmosphere{},1000);
        for (const auto& s:k.sounds) {
            std::vector<aiverse::audio::SynthLayer> layers;
            std::string error;
            const auto j=aiverse::Json::parse(vc::synth(s.layers));
            if (!aiverse::audio::parseSynth(j,layers,error)) throw std::runtime_error(error);
            CHECK(layers.size()==s.layers.size());
            const std::uint32_t seed=vc::seedOf(k,s.name);
            const auto engine=aiverse::audio::renderSynth(layers,44100,seed);
            const auto ours=vc::render(s.layers,44100,seed);
            CHECK(std::llabs((long long)engine.size()-(long long)ours.size())<=2);
            const std::size_t n=std::min(engine.size(),ours.size());
            double ab=0,aa=0,bb=0;
            for (std::size_t i=0;i<n;++i) { ab+=double(engine[i])*ours[i]; aa+=double(engine[i])*engine[i]; bb+=double(ours[i])*ours[i]; }
            const double corr=ab/std::sqrt(std::max(aa*bb,1.0));
            const double rms=std::sqrt(bb/std::max(aa,1.0));
            std::cout<<bp::name(p.niche)<<"."<<s.name<<" corr "<<corr<<" rms "<<rms<<"\n";
            CHECK(rms>0.9 && rms<1.1);
            CHECK(corr>0.9);
            worst=std::min(worst,corr);
            ++sounds;
        }
    }
    CHECK(sounds>=15);
    std::cout<<"voice engine ok: "<<sounds<<" sounds, worst correlation "<<worst<<"\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"voice engine failed: "<<e.what()<<"\n";
    return 1;
}
