// genesis_voice: the planet's animal sounds as WAV files and an audio.json bank.
//
//   genesis_voice '<voice request>' <out dir> [sample rate]
//   genesis_voice '{"preset":"earth","seed":7}' sounds
//
// Calls the `voice` method of the packaged plugin, renders each sound with the
// integer synthesiser (voice::render, the same samples in every numeric mode)
// and writes <niche>.<sound>.wav next to audio.json (the reply's `audio` bank,
// which AIVERSE plays from the synth layers without the WAV files).
#include "Voice.h"
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace aiverse;
namespace vc=aiverse::genesis::voice;
namespace bp=aiverse::genesis::bodyplan;
using V=plugins::json::Value;

namespace {
// "12.345" -> 12345 at places=3, exactly.
vc::I scaled(const V& v,int places) {
    const std::string s=v.str();
    vc::I whole=0, frac=0;
    int seen=-1;
    bool neg=false;
    for (char c:s) {
        if (c=='-') neg=true;
        else if (c=='.') seen=0;
        else if (seen<0) whole=whole*10+(c-'0');
        else if (seen<places) { frac=frac*10+(c-'0'); ++seen; }
    }
    for (int i=std::max(seen,0);i<places;++i) frac*=10;
    vc::I scale=1;
    for (int i=0;i<places;++i) scale*=10;
    const vc::I r=whole*scale+frac;
    return neg ? -r : r;
}
vc::Wave wave(const std::string& s) {
    for (auto w:{vc::Wave::sine,vc::Wave::square,vc::Wave::saw,vc::Wave::triangle,vc::Wave::noise})
        if (s==vc::name(w)) return w;
    throw std::runtime_error("unknown wave "+s);
}
std::vector<vc::Layer> layers(const V& synth) {
    std::vector<vc::Layer> out;
    for (const auto& j:synth.arr) {
        vc::Layer l;
        l.wave=wave(j["wave"].str());
        l.startMilliHz=scaled(j["freq"].arr.at(0),3); l.endMilliHz=scaled(j["freq"].arr.at(1),3);
        l.durationUs=scaled(j["duration"],6); l.attackUs=scaled(j["attack"],6); l.releaseUs=scaled(j["release"],6);
        l.volumePermille=scaled(j["volume"],3);
        if (j.find("duty")) l.dutyPermille=scaled(j["duty"],3);
        if (j.find("vibrato")) { l.vibratoMilliHz=scaled(j["vibrato"].arr.at(0),3); l.vibratoPermille=scaled(j["vibrato"].arr.at(1),3); }
        if (j.find("lowpass")) l.lowpassHz=j["lowpass"].i64();
        if (j.find("delay")) l.delayUs=scaled(j["delay"],6);
        out.push_back(l);
    }
    return out;
}
} // namespace

int main(int argc,char** argv) try {
    if (argc<3) {
        std::cerr<<"usage: genesis_voice '<voice request>' <out dir> [sample rate]\n";
        return 2;
    }
    const int rate=argc>3 ? std::stoi(argv[3]) : 44100;
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    plugins::Result result;
    plugins::call("genesis","voice",argv[1],[&](const plugins::Result& r) { result=r; });
    plugins::pump();
    if (!result.ok) throw std::runtime_error(result.data);
    const auto reply=plugins::json::parseOr(result.data);
    const std::filesystem::path out=argv[2];
    std::filesystem::create_directories(out);
    std::ofstream(out/"audio.json",std::ios::binary)<<plugins::json::dump(reply["audio"]);
    int files=0;
    for (const auto& k:reply["kits"].arr) {
        vc::Kit kit;
        kit.niche=bp::niche(k["niche"].str());
        if (k["silent"].boolean()) std::cout<<k["niche"].str()<<": silent ("<<k["reason"].str()<<")\n";
        for (const auto& s:k["sounds"].arr) {
            const auto pcm=vc::render(layers(s["synth"]),rate,vc::seedOf(kit,s["name"].str()));
            const auto name=k["niche"].str()+"."+s["name"].str()+".wav";
            std::ofstream(out/name,std::ios::binary)<<vc::wav(pcm,rate);
            std::cout<<name<<"  "<<k["organ"].str()<<", "<<s["levelTenthsDb"].i64()/10<<" dB at 1 m, heard to "
                     <<s["rangeMm"].i64()/1000<<" m\n";
            ++files;
        }
    }
    std::cout<<files<<" files in "<<out.string()<<"\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"genesis_voice: "<<e.what()<<"\n";
    return 1;
}
