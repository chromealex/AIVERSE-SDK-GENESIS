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
// The same grains with far less work. A ray at a slant asks some twenty cells,
// five of which it can meet at all; here the others leave after two random numbers, a cell is hashed once for all its numbers, and
// nothing is asked that lies behind what is already in sight: macroTop, metres along the ray, set by the caller, -1 for nothing yet.
inline void quick(std::string& s) {
    swap(s,"ivec2 macroStart=ivec2(0);\n","ivec2 macroStart=ivec2(0);\nfloat macroTop=-1.0;\n");
    swap(s,"vec2 macroGrainRadii(uint seed","uint macroCell(uint seed,ivec2 cell){return seed^macroMix32(uint(cell.x))^macroMix32(uint(cell.y)^0xa942d51bu);}\n"
        "float macroDraw(uint cell,uint channel){return float(macroMix32(cell^macroMix32(channel))>>8u)*(1.0/16777215.0);}\nvec2 macroGrainRadii(uint seed");
    // What takes a seed and a cell takes the number of the cell.
    all(s,"macroRandom(seed,cell,","macroDraw(seed,"); all(s,"macroGrainRadii(keys.x,c,","macroGrainRadii(cell,c,"); all(s,"macroPackedJitter(keys.x,c,","macroPackedJitter(cell,c,");
    swap(s,"macroFacetedExit(q,d,keys.x,c,","macroFacetedExit(q,d,cell,c,"); swap(s,"macroMicroShadowEntry(q,d,limit,keys.x,c,","macroMicroShadowEntry(q,d,limit,cell,c,"); swap(s,"macroCrystalHit(keys.w,q,d,0.0,1e20,keys.x,c,","macroCrystalHit(keys.w,q,d,0.0,1e20,cell,c,");
    // Both walks: where the grain lies comes first, then the distance from the road of the ray over the ground.
    const std::string place="if(shape.y<1.0&&macroRandom(keys.x,c,0u)>=shape.y)continue;\n        ";
    const auto walk=[&](const std::string& from, const std::string& road, const std::string& eye) {
        const auto at=s.find(from), a=s.find(place,at), b=s.find("vec2 grainRadii=",a), e=s.find("continue;",s.find("if(h<=1e-6||",b));
        if (at==std::string::npos || a==std::string::npos || b==std::string::npos || e==std::string::npos) throw std::runtime_error("the shader of the engine has changed: "+from);
        s.insert(e+9,"\n        "+road);
        s.replace(a,b-a,"uint cell=macroCell(keys.x,c);\n        vec2 jitter=vec2(0.08)+0.84*vec2(macroDraw(cell,1u),macroDraw(cell,2u)),beside=vec2(float(x),float(y))+jitter-"+eye+";\n"
            "        {vec2 gap=beside-road*clamp(dot(beside,road)*roadInverse,0.0,1.0);if(dot(gap,gap)>widest)continue;}\n"
            "        if(shape.y<1.0&&macroDraw(cell,0u)>=shape.y)continue;\n"
            "        float heightScale=0.55+0.45*macroDraw(cell,5u);\n"
            "        float turn=6.28318530718*macroDraw(cell,6u);\n        vec2 axis=vec2(cos(turn),sin(turn));\n        ");
    };
    const std::string before="float widest=0.5*max(grain.y,grain.z)/grain.x;widest*=widest*1.00002;\n    ";
    walk("vec3 bestN=vec3(0.0,0.0,1.0);","{float along=dot(beside,dir.xy)/max(dot(dir.xy,dir.xy),1e-12),end=h/dir.z;if(min(end,along+ru/max(length(dir.xy),1e-6))<best*0.99999)continue;\n"
        "        vec2 gap=beside-dir.xy*clamp(along,0.0,end);if(dot(gap,gap)>ru*ru*1.00002)continue;}","frac");
    swap(s,"    vec3 bestN=vec3(0.0,0.0,1.0);","    vec2 road=dir.xy*min(maxRay,reachable/dir.z);float roadInverse=1.0/max(dot(road,road),1e-20);\n    "+before+"vec3 bestN=vec3(0.0,0.0,1.0);");
    walk("float occlusion=0.0;","{vec2 gap=beside-light.xy*clamp(dot(beside,light.xy)/max(dot(light.xy,light.xy),1e-12),0.0,min(limit,(h-start.z)/light.z));if(dot(gap,gap)>ru*ru*1.00002)continue;}","start.xy");
    swap(s,"    float occlusion=0.0;","    vec2 road=travel;float roadInverse=1.0/max(dot(road,road),1e-20);\n    "+before+"float occlusion=0.0;");
    swap(s,"float best=result.rayMetres/grain.x;","float best=max(result.rayMetres,macroTop)/grain.x;");
    // Only cells whose grain can reach the road, the ones nearest to the eye first: the more of the others fall out at once.
    swap(s,"lo=ivec2(floor(min(frac,frac+travel)-radius));","lo=ivec2(ceil(min(frac,frac+travel)-reach-0.92));"); swap(s,"hi=ivec2(floor(max(frac,frac+travel)+radius));","hi=ivec2(floor(max(frac,frac+travel)+reach-0.08));");
    swap(s,"float radius=keys.w==10u?1.0:0.5;\n        lo","float reach=0.50001*max(grain.y,grain.z)/grain.x;\n        lo");
    swap(s,"ivec2 lo=ivec2(floor(min(start.xy,start.xy+travel)-radius));","ivec2 lo=ivec2(ceil(min(start.xy,start.xy+travel)-reach-0.92));"); swap(s,"ivec2 hi=ivec2(floor(max(start.xy,start.xy+travel)+radius));","ivec2 hi=ivec2(floor(max(start.xy,start.xy+travel)+reach-0.08));");
    swap(s,"float radius=keys.w==10u?1.0:0.5;\n    ivec2 lo","float reach=0.50001*max(grain.y,grain.z)/grain.x;\n    ivec2 lo");
    const std::string loop="for(int y=lo.y;y<=hi.y;++y)for(int x=lo.x;x<=hi.x;++x){\n        ivec2 c=origin+ivec2(x,y);";
    const auto second=s.rfind(loop); if (second==std::string::npos || s.find(loop)==second) throw std::runtime_error("the shader of the engine has changed: loops");
    s.replace(second,loop.size(),"for(int j=lo.y;j<=hi.y;++j)for(int i=lo.x;i<=hi.x;++i){\n        int x=dir.x>0.0?hi.x+lo.x-i:i,y=dir.y>0.0?hi.y+lo.y-j:j;ivec2 c=origin+ivec2(x,y);");
    swap(s,"occlusion=max(occlusion,weight);","occlusion=max(occlusion,weight);if(occlusion>0.995)return 1.0-strength*angle;");
    // A grain is a ball cut by five planes; numbers here are finite, so nothing asks whether they are.
    const auto body=[&](const std::string& from, const std::string& to) { const auto a=s.find(from), b=s.find("\n}",a); if (a==std::string::npos || b==std::string::npos) throw std::runtime_error("the shader of the engine has changed: "+from); s.replace(a,b+2-a,to); };
    body("bool macroFacetedExit(",R"(bool macroFacetedExit(vec3 q,vec3 d,uint seed,ivec2 cell,out float ray,out vec3 gradient,out float chord){
float a=dot(d,d),b=dot(q,d),c=dot(q,q)-1.0,disc=b*b-a*c;
if(disc<0.0||a<=0.0)return false;
float root=sqrt(disc),lo=(-b-root)/a,hi=(-b+root)/a;vec3 g=vec3(0.0);bool facet=false;
if(macroPlanes>0u){vec4 at=0.68+0.24*vec4(macroDraw(seed,7u),macroDraw(seed,8u),macroDraw(seed,9u),macroDraw(seed,10u));
vec4 side=vec4(0.8*d.x,-0.8*d.x,0.8*d.y,-0.8*d.y)+0.6*d.z,far=at-(vec4(0.8*q.x,-0.8*q.x,0.8*q.y,-0.8*q.y)+0.6*q.z);
side+=vec4(lessThan(abs(side),vec4(1e-8)))*1e-8;vec4 t=far/side,near=mix(vec4(-1e9),t,lessThan(side,vec4(0.0))),end=mix(vec4(1e9),t,greaterThan(side,vec4(0.0)));
lo=max(lo,max(max(near.x,near.y),max(near.z,near.w)));
for(int i=0;i<4;i++)if(end[i]<hi){hi=end[i];facet=true;g=vec3(i==0?0.8:i==1?-0.8:0.0,i==2?0.8:i==3?-0.8:0.0,0.6);}
float top=(0.72+0.24*macroDraw(seed,11u)-q.z)/d.z;if(top<hi){hi=top;facet=true;g=vec3(0,0,1);}}
vec3 l=q+d*hi;if(lo>hi||l.z<0.0||hi<0.0)return false;
chord=max(0.0,hi-max(lo,-q.z/d.z))*sqrt(a);ray=hi;gradient=facet?g:l;return true;
})");
    body("bool macroMicroShadowEntry(",R"(bool macroMicroShadowEntry(vec3 q,vec3 d,float limit,uint seed,ivec2 cell,uint grainLayout,out float entry,out float chord){
float a=dot(d,d),b=dot(q,d),c=dot(q,q)-1.0,disc=b*b-a*c;
if(disc<=0.0||a<=0.0)return false;
float root=sqrt(disc),lo=max(max(0.002,(-b-root)/a),-q.z/d.z),hi=min(limit,(-b+root)/a);if(lo>=hi)return false;
if(macroPlanes>0u){vec4 at=0.68+0.24*vec4(macroDraw(seed,7u),macroDraw(seed,8u),macroDraw(seed,9u),macroDraw(seed,10u));
vec4 side=vec4(0.8*d.x,-0.8*d.x,0.8*d.y,-0.8*d.y)+0.6*d.z,far=at-(vec4(0.8*q.x,-0.8*q.x,0.8*q.y,-0.8*q.y)+0.6*q.z);
side+=vec4(lessThan(abs(side),vec4(1e-8)))*1e-8;vec4 t=far/side,near=mix(vec4(-1e9),t,lessThan(side,vec4(0.0))),end=mix(vec4(1e9),t,greaterThan(side,vec4(0.0)));
lo=max(lo,max(max(near.x,near.y),max(near.z,near.w)));hi=min(min(hi,(0.72+0.24*macroDraw(seed,11u)-q.z)/d.z),min(min(end.x,end.y),min(end.z,end.w)));if(lo>=hi)return false;}
entry=lo;chord=(hi-lo)*sqrt(a);return true;
})");
    swap(s,"if(shadowStrength>0.0){","if(shadowStrength>0.0&&result.grainHit){");      // only what is seen can stand in a shadow that counts
}
// Direct3D's compiler writes every call out in full and unrolls every loop whose length it knows, also in branches that are never taken. So
// what grains of layout 10 on flat ground never ask for goes out of the text, and what was called over and over is asked once. Same numbers.
inline void lean(std::string& s) {
    const auto cut=[&](const std::string& from, const std::string& to, const std::string& with) {       // from `from` up to `to`, which stays
        const auto a=s.find(from), b=a==std::string::npos ? a : s.find(to,a+from.size()); if (b==std::string::npos || s.find(from,a+1)!=std::string::npos) throw std::runtime_error("the shader of the engine has changed: "+from);
        s.replace(a,b-a,with);
    };
    // The four corners of a cell together.
    cut("float macroNoise(uint seed,","float macroSedimentBand(",R"(uvec4 macroMix4(uvec4 x){x^=x>>16u;x*=0x7feb352du;x^=x>>15u;x*=0x846ca68bu;return x^(x>>16u);}
float macroNoise(uint seed,ivec2 cell,vec2 f,uint ch){
uvec4 at=macroMix4(uvec4(cell.x,cell.x+1,uvec2(cell.y,cell.y+1)^0xa942d51bu));
vec4 v=vec4(macroMix4(seed^at.xyxy^at.zzww^macroMix32(ch))>>8u)*(2.0/16777215.0)-1.0;
return mix(mix(v.x,v.y,f.x),mix(v.z,v.w,f.x),f.y);
}
)");
    cut("if (i >= bands || scale < metric.w","float ratio = footprint / scale;","if (scale < metric.w || amplitude <= 0.0) break;\n");
    swap(s,"for (uint i = 0u; i < 24u; ++i) {","uint most = min(bands,24u);\n    for (uint i = 0u; i < most; ++i) {");
    // Lattices of grains: no pores, crystals or balls, and the ground under a grain is flat.
    cut("if(keys.w==3u||keys.w==4u||keys.w==10u){","float t=originRay+localT;","if(!macroFacetedExit(q,d,cell,c,localT,gradient,chord))continue;\n        ");
    all(s,"vec2 sizeScale=macroSiteScale(support,max(ru,rv),h,keys.w);","const vec2 sizeScale=vec2(1.0);");
    cut("n=macroSiteRotate(n,support,1.0);","if(!macroFinite3(n)||n.z<0.0)continue;","");
    swap(s,"vec3 local=macroSiteRotate(vec3((dir.xy*originRay-centre)/sizeScale.x,-below/sizeScale.y),support,-1.0);","vec3 local=vec3(dir.xy*originRay-centre,0.0);");
    swap(s,"float below=max(ru,rv)*length(support.xy)*sizeScale.y;","const float below=0.0;");
    swap(s,"vec3 travelDir=macroSiteRotate(vec3(dir.xy/sizeScale.x,dir.z/sizeScale.y),support,-1.0);","vec3 travelDir=dir;");
    swap(s,"vec3 local=macroSiteRotate(vec3(offset/sizeScale.x,(start.z-z)/sizeScale.y),support,-1.0);","vec3 local=vec3(offset,start.z-z);");
    swap(s,"vec3 travelDir=macroSiteRotate(vec3(light.xy/sizeScale.x,light.z/sizeScale.y),support,-1.0);","vec3 travelDir=light;");
    // The colour of the ground and that of a grain: two rounds, one place.
    const auto last=s.find("vec3 macroGrainAlbedo("); if (last==std::string::npos || s.find("\n}",last)+3<s.find_last_not_of(" \n\t")) throw std::runtime_error("the shader of the engine has changed: macroGrainAlbedo");
    s.resize(last); s+=R"(vec3 macroGrainAlbedo(vec3 base,MacroRayHit hit,vec2 du,vec2 dv,vec4 metric,vec4 detail,uvec4 keys,vec4 pigment){
bool grain=!(!hit.grainHit||detail.x<=0.0||pigment.x<=0.0||!macroFinite3(base)||min(base.x,min(base.y,base.z))<0.0||max(base.x,max(base.y,base.z))>1.0||!macroFinite2(hit.localMetric));
uint seed=macroMix32(macroCell(keys.x,hit.grainCell)^macroMix32(0x6d696372u));
vec3 chart=base,field=base;vec2 uv=hit.uv;
int rounds=grain&&pigment.y<1.0?2:1;
for(int i=0;i<rounds;++i){
field=macroRefineAlbedo(base,uv,du,dv,metric,detail,keys);
if(i==0){chart=field;uv=hit.localMetric;du=vec2(hit.localFootprint,0.0);dv=du.yx;metric.xy=vec2(1.0);keys.x=seed;}
}
if(!grain)return chart;
if(pigment.y>=1.0)field=base;
vec4 v=vec4(macroMix4(seed^macroMix32(0u)^macroMix32(0xa942d51bu)^macroMix4(uvec4(0u,1u,2u,3u)))>>8u)*(2.0/16777215.0)-1.0;
vec3 grainTint=base+min(base,vec3(1.0)-base)*mix(vec3(v.x),v.yzw,detail.y)*detail.x;
return mix(chart,mix(field,grainTint,pigment.y),pigment.x*hit.visibility);
}
)";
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
    if (dense) { all(s,"keys.w&=255u;","keys.w=10u;"); quick(s); lean(s);
        swap(h,"for(int k=-1;k<=1;++k){","int rows=width<1e9?1:0;\n        for(int k=-rows;k<=rows;++k){"); }     // three rows, but the compiler cannot know
    return bare(s+h);
}
} // namespace genesis::macro
