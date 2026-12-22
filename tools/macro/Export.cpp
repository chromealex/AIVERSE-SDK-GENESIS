// The MACRO materials of the AIVERSE engine for the planet viewer of the site.
//
//   genesis_macro examples/atlas/macro            writes engine.js and materials.json
//   genesis_macro examples/atlas/macro --check    says whether they are what the engine and library.json give
//
// library.json holds the materials. The block `aiverseMacro` of a material is the one the engine reads from a glTF
// file or its material library, and `surface` lists nodes of the engine's Texture Graph; both are read here by the
// engine's own code, so a material that the engine would refuse is refused here. The shader is the engine's as well:
// this program only takes away what WebGL has no use for (the uniform block and the normal map under a grain) and
// lets the lattice of the grains start anywhere on a planet.
// GPU-TWIN: exempt — offline asset authoring only.
#include "EngineGlsl.h"
#include "engine/render/MacroAnalytic.h"
#include "engine/render/MacroMaterial.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

namespace m=aiverse::render::macro;
namespace g=aiverse::render::texture_graph;
using aiverse::Json;

constexpr double Block=genesis::macro::kBlock;

static std::string read(const std::filesystem::path& p) {
    std::ifstream f(p,std::ios::binary); if (!f) throw std::runtime_error("cannot read "+p.string());
    std::stringstream s; s<<f.rdbuf(); return s.str();
}
static std::string num(double v) { char b[32]; std::snprintf(b,sizeof b,"%.7g",v); return b; }
template<class T> static std::string list(const T* v,size_t n) { std::string s="["; for (size_t i=0;i<n;++i) s+=(i ? "," : "")+num(double(v[i])); return s+"]"; }

static std::string material(const std::string& name,const Json& j) {
    m::MaterialProfile p; std::string why; const auto bad=[&](const std::string& s) { return std::runtime_error(name+": "+s); };
    if (!m::parseMaterialProfile(j["aiverseMacro"],-1,p,&why)) throw bad(why);
    // A whole number of cells in a block: the lattice then runs on over its edge.
    const double cells=std::round(Block/p.grain.cellMetres); p.grain.cellMetres=float(Block/cells); p.grain.maxDiameter=std::min(p.grain.maxDiameter,2*p.grain.cellMetres);
    if (p.grain.layoutVersion>=4 && p.grain.layoutVersion<10) p.grain.maxDiameter=std::min(p.grain.maxDiameter,p.grain.cellMetres);
    m::AnalyticGpuParams q; const bool grains=p.mode==m::MaterialMode::Granular;
    if (grains && !m::packAnalyticGpu(p,{0,0,1},true,true,q)) throw bad("the engine draws no grains with this profile");
    if (!grains) m::packAppearanceGpu(p,0,q.appearance);
    std::string s="{\"grains\":"+num(grains ? cells : 0)+",\"scales\":"+list(q.appearance.metric+2,2)+",\"detail\":"+list(q.appearance.detail,4)+",\"keys\":["; char hex[16];
    for (int i=0;i<4;++i) { std::snprintf(hex,sizeof hex,"%u",q.appearance.keys[i]); s+=(i ? "," : "")+std::string(hex); }
    s+="],\"grain\":"+list(q.grain,4)+",\"shape\":"+list(q.shape,2)+",\"pigment\":"+list(q.pigment,3)+",\"surface\":["; bool first=true;
    if (j.has("surface")) for (const auto& layer:j["surface"].items()) {
        const auto op=layer.getStr("op",""); const auto spec=g::macroMorphSpec(op,layer); if (spec.kind<0) throw bad("the Texture Graph has no node "+op);
        const auto height=g::macroHeightSpec(layer); const int u=int(std::lround(spec.periodU/spec.tileU)),v=int(std::lround(spec.periodV/spec.tileV)); if (u<1 || v<1) throw bad("a node of the surface is larger than a metre");
        s+=std::string(first ? "" : ",")+"["+std::to_string(spec.kind)+","+std::to_string(u)+","+std::to_string(v)+","+num(spec.width)+","+num(spec.jitter)+","+num(spec.density)+","+std::to_string(spec.seed%65536)+","+(spec.alongU ? "1" : "0")+","+num(height.amplitude)+","+num(layer["tone"].toDouble(0))+"]"; first=false;
    }
    return s+"]}";
}

int main(int argc,char** argv) try {
    if (argc<2) { std::cerr<<"usage: genesis_macro DIR [--check]\n"; return 2; }
    const std::filesystem::path dir=argv[1]; const Json lib=Json::parse(read(dir/"library.json"));
    std::string table="{\n"; int n=0;
    for (const auto& [name,j]:lib["materials"].members()) table+=(n++ ? ",\n\"" : "\"")+name+"\":"+material(name,j);
    table+="\n}\n";
    const std::string code="/* Written by tools/macro/Export.cpp from the MACRO shaders of the AIVERSE engine (MIT). Do not edit. */\nglobalThis.GenesisMacroEngine={block:"+num(Block)+",glsl:`"+genesis::macro::engineGlsl()+"`};\n";
    if (argc>2 && std::string(argv[2])=="--check") {
        if (read(dir/"materials.json")!=table || read(dir/"engine.js")!=code) { std::cerr<<"genesis_macro: materials.json or engine.js is out of date, run genesis_macro "<<"examples/atlas/macro\n"; return 1; }
    } else { std::ofstream(dir/"materials.json",std::ios::binary)<<table; std::ofstream(dir/"engine.js",std::ios::binary)<<code; }
    std::cout<<n<<" materials, "<<code.size()/1024<<" KB of shader\n"; return 0;
} catch (const std::exception& x) { std::cerr<<"genesis_macro: "<<x.what()<<"\n"; return 1; }
