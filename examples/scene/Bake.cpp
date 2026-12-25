// genesis_bake: one creature of the demo scene, morphospace/1 vector -> skinned, walking GLB.
//
//   genesis_bake <vector.json> <out.glb> [--seed N] [--gravity G] [--start K] [--no-walk] [--coat coat.json] [--loft] [--blend] [--no-lods] [--plant] [--faces] [--fur]
//
// Writes out.glb and out.glb.json (the sidecar of Bake.h: gait stride and speed, leg nodes, ground),
// both through a temporary file and a rename, so a reader never sees half a file. Exit 0 on success,
// 1 when no rung of the resolution ladder works from rung K on. The scene (Creatures.h) runs this
// out of process and retries a crashed bake from the next rung.
#include "Bake.h"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

namespace {
void put(const std::string& path,const std::string& bytes) {
    const std::string tmp=path+".part";
    {
        std::ofstream out(tmp,std::ios::binary);
        out<<bytes;
        if (!out) throw std::runtime_error("cannot write "+tmp);
    }
    std::filesystem::rename(tmp,path);
}
} // namespace

int main(int argc,char** argv) try {
    using namespace aiverse::genesis::scene;
    if (argc<3) {
        std::cerr<<"usage: genesis_bake <vector.json> <out.glb> [--seed N] [--gravity G] [--start K] [--no-walk] [--coat coat.json] [--loft] [--blend] [--no-lods] [--plant] [--faces] [--fur]\n";
        return 2;
    }
    bake::Options o;
    o.live=true;   // every clip the scene picks from by behaviour (src/Animate.h)
    for (int i=3;i<argc;++i) {
        const std::string a=argv[i];
        if (a=="--seed" && i+1<argc) o.seed=std::uint32_t(std::stoul(argv[++i]));
        else if (a=="--gravity" && i+1<argc) o.gravity=std::stod(argv[++i]);
        else if (a=="--start" && i+1<argc) o.start=std::stoi(argv[++i]);
        else if (a=="--no-walk") o.walk=false;
        else if (a=="--coat" && i+1<argc) {
            // The `coat` method's reply: painted pattern and cover tiles (MorphCoat.h).
            std::ifstream f(argv[++i],std::ios::binary);
            std::stringstream t;
            t<<f.rdbuf();
            aiverse::plugins::json::Value doc;
            if (!aiverse::plugins::json::parse(t.str(),doc)) { std::cerr<<"genesis_bake: coat JSON\n"; return 2; }
            o.coat=aiverse::genesis::morph::parseCoat(doc);
        }
        else if (a=="--loft") { o.loft=true; o.motion=true; o.manoeuvres=true; }
        else if (a=="--blend") { o.blend=true; o.anatomy=true; o.lods=true; o.motion=true; o.manoeuvres=true; }
        else if (a=="--no-lods") o.lods=false;   // after --blend: the caller makes its own levels (Crowd.h)
        else if (a=="--plant") { o.tubes=true; o.walk=false; o.motion=true; o.crown=true; o.lods=true; }
        else if (a=="--faces") o.faces=true;   // blendshape face on one skin (MorphFace.h)
        else if (a=="--fur") o.fur=true;       // fur shells / feather cards from --coat (MorphFur.h)
        else { std::cerr<<"genesis_bake: unknown option "<<a<<"\n"; return 2; }
    }
    std::ifstream in(argv[1],std::ios::binary);
    if (!in) { std::cerr<<"genesis_bake: cannot read "<<argv[1]<<"\n"; return 2; }
    std::stringstream text;
    text<<in.rdbuf();
    o.progress=std::string(argv[2])+".rung";
    const auto r=bake::bake(text.str(),o);
    std::filesystem::remove(o.progress);
    for (const auto& f:r.failures) std::cerr<<"genesis_bake: "<<f<<"\n";
    const std::string out=argv[2];
    put(out,r.glb);
    put(out+".json",bake::meta(r));
    std::cerr<<"genesis_bake: "<<out<<" resolution "<<r.resolution<<" faces "<<r.faces<<(r.lodFaces.empty() ? std::string() : " lods "+[&]{ std::string t; for (int n:r.lodFaces) t+=(t.empty() ? "" : "/")+std::to_string(n); return t; }())<<" unfold passes "<<r.repaired
             <<(r.walking ? " gait "+r.pattern : std::string(" no gait"))<<" mesh "<<int(r.meshMs)<<" ms export "
             <<int(r.exportMs)<<" ms\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"genesis_bake: "<<e.what()<<"\n";
    return 1;
}
