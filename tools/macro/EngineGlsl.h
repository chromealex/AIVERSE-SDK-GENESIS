#pragma once
// The MACRO shader of the AIVERSE engine as plain GLSL ES 3.00 functions: without its uniform block and the normal map under a
// grain, and with a lattice that may start anywhere on a planet (macroStart). Used by genesis_macro and the world viewer.
#include "engine/render/MacroAnalyticShaders.h"
#include "engine/render/graph/TextureGraphMacroSurface.h"
#include <cctype>
#include <sstream>
#include <stdexcept>
#include <string>

namespace genesis::macro {
inline constexpr double kBlock=8;   // metres: the chart starts anew this often, so that a float is enough for a grain

inline void swap(std::string& s,const std::string& a,const std::string& b) {
    const auto at=s.find(a); if (at==std::string::npos || s.find(a,at+1)!=std::string::npos) throw std::runtime_error("the shader of the engine has changed: "+a);
    s.replace(at,a.size(),b);
}
inline void all(std::string& s,const std::string& a,const std::string& b) {
    size_t at=s.find(a); if (at==std::string::npos) throw std::runtime_error("the shader of the engine has changed: "+a);
    for (;at!=std::string::npos;at=s.find(a,at+b.size())) s.replace(at,a.size(),b);
}
// The code without comments and indents.
inline std::string bare(const std::string& s) {
    std::stringstream in(s); std::string line,out;
    while (std::getline(in,line)) {
        const auto c=line.find("//"); if (c!=std::string::npos) line.erase(c);
        const auto a=line.find_first_not_of(" \t"),b=line.find_last_not_of(" \t\r"); if (a!=std::string::npos) out+=line.substr(a,b-a+1)+"\n";
    }
    return out;
}
// dense: only grains of layout 10; the other shapes fall out, and the shader is built many times faster.
inline std::string engineGlsl(bool dense=false) {
    std::string s=std::string(aiverse::render::macro::kAppearanceGlsl)+std::string(aiverse::render::macro::kAnalyticGlsl);
    swap(s,"layout(std140) uniform U6 { vec4 macro_metric; vec4 macro_detail; uvec4 macro_keys; };\n","ivec2 macroStart=ivec2(0);\nuint macroPlanes=5u;\n");
    const auto a=s.find("vec3 macroSiteNormal("),b=s.find("\n}",a); if (a==std::string::npos || b==std::string::npos) throw std::runtime_error("the shader of the engine has changed: macroSiteNormal");
    s.replace(a,b+2-a,"vec3 macroSiteNormal(vec2 uv,float h){return vec3(0,0,1);}");
    all(s,"macroSiteNormal(supportTex,normalOptions,","macroSiteNormal("); all(s,",highp sampler2D supportTex,vec2 normalOptions",""); all(s,",supportTex,normalOptions","");
    swap(s,"ivec2 origin=ivec2(floored);","ivec2 origin=ivec2(floored)+macroStart;");
    all(s,"plane<5u","plane<macroPlanes");    // 0: a round grain
    std::string h=aiverse::render::texture_graph::macroMorphShader; all(h,"float2","vec2"); 
    for (size_t i=1;i<h.size();) {      // 1.5f of MSL is 1.5 here
        const auto c=(unsigned char)h[i-1], n=(unsigned char)(i+1<h.size() ? h[i+1] : ' ');
        if (h[i]=='f' && (std::isdigit(c) || c=='.') && !std::isalnum(n) && n!='_') h.erase(i,1); else ++i;
    }
    if (dense) all(s,"keys.w&=255u;","keys.w=10u;");
    return bare(s+h);
}
} // namespace genesis::macro
