#pragma once
// What the ground is made of, close up: up to twelve materials of a body laid over its tiles, from metres down to single grains.
// The shapes above a centimetre are the sheets of examples/world/materials, the grains below are MACRO of the engine: its own
// profiles and shader (docs/macro-materials.md). The heights stay those of the tiles: this changes the light of a pixel only.
//
//   Macro macro; macro.init(device);
//   for (auto& name : macro.add(body, globeJson, layersJson)) ...   // names whose NAME_form.webp and NAME_look.webp to fetch
//   macro.give(device, body, name, form, look);                     // both as 512 x 1024 RGBA8 straight alpha, as they are in the files
//   macro.bind(device, frame, texture, block);                      // before the ground of frame.body is drawn
//   fragment = ... + Macro::glsl(texture, block, lean) + ... macroGround(...)
#include "Layer.h"
#include "../../tools/macro/EngineGlsl.h"
#include "engine/data/Json.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace genesis::world {
namespace gfx=aiverse::gfx;

class Macro {
public:
    static constexpr int kTextures=2, kSlots=12, kSize=512, kMips=10;
    /// Loose ground, plain ground, bare rock, snow, meadow, litter under trees, moss, twigs; the skin of set lava: ropes, blocks, glass, pillows.
    enum Slot { Loose, Plain, Bare, Snow, Meadow, Litter, Moss, Twigs, Ropes, Blocks, Glass, Pillows };
    using Names=std::array<std::string,kSlots>;

    /// Which material lies where, by the numbers of the planet: the rule of `where` in library.json. Empty: none.
    static Names pick(const aiverse::Json& g, const aiverse::Json& layers) {
        const auto& G=g["ground"]; const auto& P=g["plants"];
        const double warm=number(g["surfaceC"],15), press=number(g["pressurePa"],0), rain=number(g["rainMm"],0);
        const auto rock=colour(G["rock"]), soil=colour(G["soil"]);
        const bool life=P["canopy"].isObject() || P["ground"].isObject(), water=g.getStr("sea")=="water", air=press>=60;
        Names out;
        if (!air) out={"regolith","regolith","rock","","","","",""};
        else if (g.getBool("overcast")) out={"dust","dust","rock","","","","",""};
        const std::map<std::string,double> flag{{"air",air},{"life",life},{"wet",water},{"shore",water},{"dry",!water && !life},{"hot",warm>300},{"cold",warm< -20},
            {"volcanic",g.getBool("volcanic")},{"drysea",!water && air && warm>-20 && warm<120}},
            range{{"rain",rain},{"warm",warm},{"dark",1-std::min(1.0,light(rock)/.30)},{"rust",std::clamp((soil[0]/std::max(soil[2],.004)-1.6)/5,0.0,1.0)}};
        const auto leafName=P["canopy"].getStr("leaf"); const bool needle=leafName.find("needle")!=std::string::npos || leafName.find("scale")!=std::string::npos || leafName.find("spine")!=std::string::npos;
        std::array<double,kSlots> best{};
        for (const auto& [name,m]:layers.members()) {
            const auto& where=m["where"]; const auto slot=where.getStr("slot");
            const int to=slot=="loose" ? Loose : slot=="plain" ? Plain : slot=="bare" ? Bare : slot=="snow" ? Snow : slot=="meadow" ? Meadow : slot!="forest" ? -1 : name=="moss" ? Moss : name=="twigs" ? Twigs : Litter;
            if (to<0 || (to<Snow && !out[std::size_t(to)].empty() && best[std::size_t(to)]==0)) continue;
            double fit=1;
            for (const auto& [k,v]:where.members()) {
                if (k=="slot") continue;
                if (k=="leaf") { fit=(v.str()=="needle")==needle ? fit+2 : 0; }
                else if (v.isArray()) { const auto i=range.find(k); const double x=i==range.end() ? 0 : i->second; fit=x>=v[0].toDouble(0) && x<=v[1].toDouble(0) ? fit+1.5 : 0; }
                else { const auto i=flag.find(k); fit=i!=flag.end() && i->second==v.toDouble(0) ? fit+(k=="shore" ? -.5 : 1) : 0; }
                if (fit<=0) break;
            }
            if (fit<=0) continue;
            // Of materials that fit equally well the planet's own name chooses.
            std::uint32_t h=2166136261u; for (const char c:name+g.getStr("name")) h=(h^std::uint8_t(c))*16777619u;
            fit+=double(h%997)/1994;
            if (fit>best[std::size_t(to)]) { best[std::size_t(to)]=fit; out[std::size_t(to)]=name; }
        }
        if (out[Loose].empty()) out[Loose]="sand";
        if (out[Plain].empty()) out[Plain]=life ? "soil" : "pebbles";
        if (out[Bare].empty()) out[Bare]="rock";
        if (out[Snow].empty()) out[Snow]="snow";
        if (!P["canopy"].isObject()) out[Litter]=out[Moss]=out[Twigs]="";
        if (P["ground"].isObject() && out[Meadow].empty()) out[Meadow]=rain<500 ? "straw" : "turf";
        // Flows lie wherever the ground says so (Cover::lava): `volcanic` in globe.json, and on the bed of every sea.
        if (water || g.getBool("volcanic")) { out[Ropes]="lava"; out[Blocks]="lava_aa"; out[Glass]="lava_glass"; if (water) out[Pillows]="lava_pillow"; }
        return out;
    }

    /// `layers`: layers.json, whole. Returns the materials to fetch.
    std::vector<std::string> add(int body, const std::string& globe, const std::string& layers) {
        const auto g=aiverse::Json::parse(globe); if (!table_.isObject()) table_=aiverse::Json::parse(layers)["layers"];
        auto& b=bodies_[body]; b=Body{}; b.names=pick(g,table_); auto& u=b.u;
        std::vector<std::string> ask;
        for (int i=0;i<kSlots;++i) {
            const auto& name=b.names[std::size_t(i)]; const auto& m=table_[name]; if (name.empty() || !m.isObject()) continue;
            const float ownShare=i==Litter || i==Twigs ? 1.f : i==Moss ? .85f : i==Meadow ? .5f : i>=Ropes ? .85f : 0.f;       // lava is dark whatever rock the planet has
            set(u.form[i],number(m["metres"],1),number(m["deep"],0),number(m["middle"],.5),number(m["steep"],1));
            const auto mean=colour(m["mean"]); set(u.mean[i],mean[0],mean[1],mean[2],ownShare);
            auto own=tied(i==Twigs || i>=Ropes ? aiverse::Json() : m,mean,g); if (i>=Ropes) for (std::size_t k=0;k<3;++k) own[k]=mean[k]*number(m["light"],.04); if (i==Twigs || i==Moss) for (std::size_t k=0;k<3;++k) { const double wild=mean[k]*number(m["light"],.2); own[k]=i==Twigs ? wild : own[k]*.5+wild*.35; } set(u.own[i],own[0],own[1],own[2],number(m["roughness"],.9));
            const auto& p=m["packed"]; const auto at=[&](const char* k, std::size_t n) { return p[k][n].toDouble(0); };
            const double grains=number(p["grains"],0);
            set(u.mcA[i],at("scales",0),at("scales",1),at("grain",0),grains); set(u.mcB[i],at("detail",0),at("detail",1),at("detail",2),at("detail",3));
            set(u.mcG[i],at("grain",0),at("grain",1),at("grain",2),at("grain",3)); set(u.mcS[i],at("shape",0),at("shape",1),at("pigment",0),at("pigment",1));
            const std::size_t nodes=std::min<std::size_t>(p["surface"].size(),3); set(u.mcT[i],at("pigment",2),number(m["roughness"],.9),double(nodes),number(m["soft"],0));
            for (std::size_t k=0;k<4;++k) u.mcK[i][k]=std::uint32_t(at("keys",k));
            for (std::size_t l=0;l<nodes;++l) { const auto& f=p["surface"][l]; const auto v=[&](std::size_t n) { return f[n].toDouble(0); }; auto* to=u.mcL[(std::size_t(i)*3+l)*3];
                set(to,v(0)+8*v(7),v(1),v(2),v(3)); set(to+4,v(4),v(5),v(6),v(8)); to[8]=float(v(9)); }
            if (m["grit"].isArray()) { u.mcL[std::size_t(i)*9+2][1]=float(m["grit"][0].toDouble(0)); u.mcL[std::size_t(i)*9+2][2]=float(macro::kBlock/std::round(macro::kBlock/m["grit"][1].toDouble(.004))); }
            if (std::find(ask.begin(),ask.end(),name)==ask.end()) ask.push_back(name);
        }
        b.left=int(ask.size()); b.all=b.left; return ask;
    }
    const Names& names(int body) const { static const Names none; const auto i=bodies_.find(body); return i==bodies_.end() ? none : i->second.names; }

    bool init(gfx::Device&) { return true; }
    /// Both pictures of a material, 512 x 1024 x RGBA8: the mip of size s in the left corner at the row 1024 - 2 s.
    bool give(gfx::Device& dev, int body, const std::string& name, const std::uint8_t* form, const std::uint8_t* look) {
        const auto i=bodies_.find(body); if (i==bodies_.end()) return false; auto& b=i->second;
        if (!b.form.valid()) { int n=0; for (int s=0;s<kSlots;++s) if (!b.names[std::size_t(s)].empty()) n=s+1; b.form=sheets(dev,"macro forms",n); b.look=sheets(dev,"macro looks",n); }
        if (!b.form.valid() || !b.look.valid()) return false;
        bool any=false, good=true;
        for (int s=0;s<kSlots;++s) if (b.names[std::size_t(s)]==name && b.u.ready[s/4][s%4]==0) {
            for (int level=0,size=kSize;level<kMips;++level,size/=2) for (int k=0;k<2;++k) {
                gfx::TextureUploadDesc d; d.mipLevel=level; d.arrayLayer=s; d.width=d.height=size; d.rowPitchBytes=kSize*4; d.data=(k ? look : form)+std::size_t(2*kSize-2*size)*kSize*4;
                good=dev.updateTextureRegion(k ? b.look : b.form,d) && good;
            }
            b.u.ready[s/4][s%4]=1; any=true;
        }
        if (any) --b.left;
        return any && good;
    }
    double ready(int body) const { const auto i=bodies_.find(body); return i==bodies_.end() || !i->second.all ? 1 : 1-double(i->second.left)/i->second.all; }
    void drop(gfx::Device& dev, int body) { const auto i=bodies_.find(body); if (i==bodies_.end()) return; if (i->second.form.valid()) { dev.destroyTexture(i->second.form); dev.destroyTexture(i->second.look); } bodies_.erase(i); }
    void shutdown(gfx::Device& dev) { while (!bodies_.empty()) drop(dev,bodies_.begin()->first); }

    /// Everything counts from the eye, so a tile needs nothing of its own. Without materials the shader leaves the ground alone.
    /// 0: everything. 1: two populations of grains instead of three. 2: one, without the shadows of grains and with one material a pixel.
    /// For a moving picture on a card that is behind; a still one gets everything.
    /// 0: all that there is, 1 and 2: less that nobody misses in motion, 3: no single grains at all, only the pictures of the ground.
    void thrift(int level) { thrift_=level; }
    void bind(gfx::Device& dev, const Frame& f, int texture, int block) {
        static const Uniforms none{};
        const auto i=bodies_.find(f.body);
        if (i==bodies_.end() || !i->second.form.valid()) { dev.setTexture(texture,{}); dev.setTexture(texture+1,{}); dev.setUniforms(block,&none,sizeof none); return; }
        auto& b=i->second; auto& u=b.u;
        double x, y; const auto& F=planet::kFaces[planet::faceOf(f.eye,x,y)];
        const Vec axis[3]={F.across,F.along,F.out}, up=planet::normalize(f.eye);
        for (int k=0;k<3;++k) {
            const auto a=f.toSceneAxis(axis[k]); const double at=planet::dot(f.eye,axis[k]), n=std::floor(at/macro::kBlock);
            set(u.axis[k],a.x,a.y,a.z,at-n*macro::kBlock); u.block[k]=std::int32_t(n);
        }
        u.block[3]=1; u.thrift[0]=thrift_>2 ? 0 : thrift_>1 ? 1 : thrift_>0 ? 2 : 3; u.thrift[1]=thrift_>1 ? 0 : 1; u.thrift[2]=thrift_>1 ? 0 : 1;
        // Metres of the level ground against metres of the cube's face, as x = u/A, y = (v - x B)/C.
        const Vec t1=planet::normalize(F.across-up*planet::dot(up,F.across)), t2=planet::cross(up,t1);
        const auto s1=f.toSceneAxis(t1), s2=f.toSceneAxis(t2), s3=f.toSceneAxis(up);
        set(u.flat[0],s1.x,s1.y,s1.z,planet::dot(t1,F.across)); set(u.flat[1],s2.x,s2.y,s2.z,planet::dot(t1,F.along)); set(u.flat[2],s3.x,s3.y,s3.z,planet::dot(t2,F.along));
        set(u.more,f.unit,f.sun.x,f.sun.y,f.sun.z);
        dev.setTexture(texture,b.form); dev.setTexture(texture+1,b.look); dev.setUniforms(block,&u,sizeof u);
    }

    /// Asks for highp floats. macroGround(): p the place in the scene (from the eye), up the normal of the sphere there, `lie` the
    /// shares sand, rock, snow, clean ice, `grow` the shares of grass and trees. Changed in place: alb, the linear colour of the
    /// ground without light, and n, its normal. Out: rough, sky (openness, 1 on a plain), lit (sun left by neighbouring grains).
    /// lean: for phones, one picture where the full shader lays three, no shadows of grains.
    static std::string glsl(int texture, int block, bool lean=false) {
        const auto t=[&](int i) { return "tex"+std::to_string(texture+i); };
        return "uniform highp sampler2DArray "+t(0)+";\nuniform highp sampler2DArray "+t(1)+";\n#define MC_FORM "+t(0)+"\n#define MC_LOOK "+t(1)+"\n#define MC_LEAN "+(lean ? "1" : "0")+
            "\nlayout(std140) uniform U"+std::to_string(block)+" { vec4 mcAxis[3]; ivec4 mcBlock; vec4 mcFlat[3]; vec4 mcMore; vec4 mcReady[3]; vec4 mcForm[12]; vec4 mcMean[12]; vec4 mcOwn[12];"
            " vec4 uMcA[12]; vec4 uMcB[12]; vec4 uMcG[12]; vec4 uMcS[12]; vec4 uMcT[12]; uvec4 uMcK[12]; vec4 uMcL[108]; ivec4 mcThrift; };\n"+"#define MC_POPULATIONS "+(lean ? "1" : "3")+"\n"+macro::engineGlsl(true)+skin()+kGround;
    }

private:
    struct alignas(16) Uniforms {
        float axis[3][4]; std::int32_t block[4]; float flat[3][4], more[4], ready[3][4], form[kSlots][4], mean[kSlots][4], own[kSlots][4];
        float mcA[kSlots][4], mcB[kSlots][4], mcG[kSlots][4], mcS[kSlots][4], mcT[kSlots][4]; std::uint32_t mcK[kSlots][4]; float mcL[kSlots*9][4]; std::int32_t thrift[4];
    };
    struct Body { Names names; Uniforms u{}; gfx::TextureHandle form, look; int left=0, all=0; };
    int thrift_=0; std::map<int,Body> bodies_; aiverse::Json table_;

    template<class A, class B, class C, class D> static void set(float* f, A a, B b, C c, D d) { f[0]=float(a); f[1]=float(b); f[2]=float(c); f[3]=float(d); }
    static double number(const aiverse::Json& j, double other) { return j.isNumber() ? j.toDouble(other) : other; }
    using Rgb=std::array<double,3>;
    static Rgb colour(const aiverse::Json& j) { Rgb c{.2,.2,.2}; if (j.isArray()) for (std::size_t i=0;i<3;++i) c[i]=j[i].toDouble(.2); return c; }
    static double light(const Rgb& c) { return c[0]*.3+c[1]*.59+c[2]*.11; }
    /// The mean colour of a material on this planet: a red forest drops red leaves.
    static Rgb tied(const aiverse::Json& m, const Rgb& mean, const aiverse::Json& g) {
        const double l=number(m["light"],.2); Rgb c{mean[0]*l,mean[1]*l,mean[2]*l}; const auto tie=m.getStr("tied");
        const auto& P=g["plants"]; const bool plant=tie=="plant" || tie=="fallen";
        const auto& want=plant ? (P["ground"].isObject() ? P["ground"] : P["canopy"])["leafColor"] : g["ground"][tie]; if (tie.empty() || !want.isArray()) return c;
        const auto w=colour(want);
        if (tie=="fallen") { const double green[3]={.3,1,.1}, most=std::max({w[0],w[1],w[2],1e-4}); for (std::size_t i=0;i<3;++i) c[i]*=std::min(1.7,.55+.45*w[i]/most/green[i]); return c; }
        const double k=plant ? 1.25 : 1; for (std::size_t i=0;i<3;++i) c[i]=std::min(.95,w[i]*k); return c;
    }
    static gfx::TextureHandle sheets(gfx::Device& dev, const char* label, int layers) {
        gfx::TextureDesc d; d.width=d.height=kSize; d.repeat=true; d.dimension=gfx::TextureDimension::Texture2DArray; d.arrayLayers=std::max(layers,2); d.mipLevels=kMips; d.mipmaps=true; d.label=label;
        return dev.createTexture(d);
    }
    /// The populations of grains are asked one after another: what lies behind the one in sight is left out.
    static std::string skin() { std::string s=kSkin; macro::swap(s,"MacroRayHit one=macroTraceGrains(","macroTop=top; MacroRayHit one=macroTraceGrains("); 
        // Where grains fade into the picture of them they cast no shadow that is seen, and the last of the fading is none at all.
        macro::swap(s,"T.x*macroShade)","uMcG[i].x*big>px*2.?T.x*macroShade:0.)"); macro::swap(s,"px<uMcG[i].x*1.5","px<uMcG[i].x*1.25"); macro::swap(s,"px>uMcG[i].x*big*1.5","px>uMcG[i].x*big*1.25"); return s; }
    inline static const std::string kSkin=
#include "MacroSkin.inc"
    ;
    inline static const std::string kGround=R"glsl(
float mcHash(ivec2 c,uint k){ return macroHash(k,c,0u); }
float mcNoise(ivec2 b,vec2 p,float size,uint k){ int m=int(8./size+.5); vec2 q=p/size,c=floor(q),f=q-c; f=f*f*(3.-2.*f); ivec2 a=b*m+ivec2(c); return mix(mix(mcHash(a,k),mcHash(a+ivec2(1,0),k),f.x),mix(mcHash(a+ivec2(0,1),k),mcHash(a+ivec2(1,1),k),f.x),f.y); }
// One copy of a sheet round a corner of the lattice, turned and shifted by the corner's own number. fit: metres of the chart to metres of the ground.
void mcLay(int i,ivec2 id,vec2 d,mat2 fit,vec2 gx,vec2 gy,float w,inout vec4 form,inout vec4 look){
  float a=mcHash(id,71u)*6.2831853,c=cos(a),s=sin(a),side=mcForm[i].x; mat2 R=mat2(c,s,-s,c)*fit; vec2 uv=R*d/side+vec2(mcHash(id,72u),mcHash(id,73u)); mat2 G=R/side;
  vec4 f=textureGrad(MC_FORM,vec3(uv,float(i)),G*gx,G*gy),l=textureGrad(MC_LOOK,vec3(uv,float(i)),G*gx,G*gy);
  vec2 t=(f.xy*255.-127.5)/127.5*mcForm[i].w; form+=w*vec4(vec2(c*t.x+s*t.y,c*t.y-s*t.x),(f.z-mcForm[i].z)*mcForm[i].y,f.w); look+=w*vec4(4.*l.rgb*l.rgb,l.a); }
// Material i over a plane of the chart: three turned copies meet, so no repeat shows.
void mcCoat(int three,int i,ivec2 b,vec2 p,mat2 fit,vec2 gx,vec2 gy,out vec4 form,out vec4 look){
  float n=max(1.,floor(8./(mcForm[i].x*.62)+.5)),cell=8./n; vec2 q=p/cell,c=floor(q),f=q-c; ivec2 a=b*int(n)+ivec2(c); form=look=vec4(0);
  bool low=f.x+f.y<1.; vec3 w=low?vec3(1.-f.x-f.y,f.x,f.y):vec3(f.x+f.y-1.,1.-f.x,1.-f.y); ivec2 o=low?ivec2(0):ivec2(1),u=low?ivec2(1,0):ivec2(0,1),v=low?ivec2(0,1):ivec2(1,0);
#if MC_LEAN
  ivec2 k=w.x>=w.y&&w.x>=w.z?o:w.y>=w.z?u:v; mcLay(i,a+k,(f-vec2(k))*cell,fit,gx,gy,1.,form,look);
#else
  w=pow(w,vec3(5.)); w/=w.x+w.y+w.z; w=max(w-.03,0.); w/=w.x+w.y+w.z;
  for(int k=0;k<three;k++) if(w[k]>0.){ ivec2 e=k==0?o:k==1?u:v; mcLay(i,a+e,(f-vec2(e))*cell,fit,gx,gy,w[k],form,look); }
#endif
}
// Patches of tens of metres, the same from every eye: size in whole blocks of 8 m.
float mcBroad(ivec2 b,vec2 p,int size,uint k){ ivec2 c=ivec2(floor(vec2(b)/float(size))); vec2 f=(vec2(b-c*size)+p/8.)/float(size); f=f*f*(3.-2.*f); return mix(mix(mcHash(c,k),mcHash(c+ivec2(1,0),k),f.x),mix(mcHash(c+ivec2(0,1),k),mcHash(c+ivec2(1,1),k),f.x),f.y); }
float mcSea=-1.;    // metres of water over the ground, set before macroGround(); lava that came out there lies in pillows
bool mcHas(int i){ return mcReady[i>>2][i&3]>.5; }
void macroGround(vec3 p,vec3 up,vec4 lie,vec2 grow,inout vec3 alb,inout vec3 n,out float rough,out float sky,out float lit){
  float flow=clamp(lie.x+lie.y-1.,0.,1.); lie.xy-=flow; rough=.92; sky=1.; lit=1.; vec3 d=p*mcMore.x, gx3=dFdx(d), gy3=dFdy(d); float px=max(length(gx3),length(gy3)); if(mcBlock.w==0||px>(MC_LEAN==1?.06:.6)) return;
  mat3 A=mat3(mcAxis[0].xyz,mcAxis[1].xyz,mcAxis[2].xyz); vec3 at=d*A+vec3(mcAxis[0].w,mcAxis[1].w,mcAxis[2].w), gx=gx3*A, gy=gy3*A, whole=floor(at/8.); at-=whole*8.; ivec3 b=mcBlock.xyz+ivec3(whole);
  // On a steep side the sheet stands upright.
  vec3 T1=mcFlat[0].xyz,T2=mcFlat[1].xyz,T3=mcFlat[2].xyz,seen=n; float steep=1.-smoothstep(.62,.74,dot(n,up)),e=smoothstep(.42,.58,abs(dot(n,T1))/(abs(dot(n,T1))+abs(dot(n,T2))+1e-4)); vec3 planes=vec3(1.-steep,steep*(1.-e),steep*e);
  float a0=mcFlat[0].w,b0=mcFlat[1].w,c0=mcFlat[2].w; mat2 fit=mat2(1./a0,-b0/(a0*c0),0.,1./c0);
  // What lies here.
  ivec2 bb=b.xy; vec2 q=at.xy;
#if MC_LEAN
  planes=planes.x>=planes.y&&planes.x>=planes.z?vec3(1,0,0):planes.y>=planes.z?vec3(0,1,0):vec3(0,0,1);
  float n1=mcNoise(bb,q,2.,11u)*.55+.2,n2=mcNoise(bb,q,.8,14u)*.55+.2,
#else
  float fine=mcNoise(bb,q,.125,15u)*.2,n1=mcNoise(bb,q,2.,11u)*.45+mcNoise(bb,q,.5,12u)*.35+fine,n2=mcNoise(bb,q,4.,13u)*.45+mcNoise(bb,q,.8,14u)*.35+fine,
#endif
  free=1.-lie.z-lie.w-flow,wood=smoothstep(.08,.72,grow.y+(n1-.5)*.3*step(.02,grow.y))*(1.-.8*lie.y)*max(free,0.),green=grow.x*(1.-wood)*max(free,0.),left=max(1.-wood-green*.9,0.);
  float w[12]; w[0]=lie.x*left; w[1]=max(1.-lie.x-lie.y-lie.z-lie.w-flow,0.)*left; w[2]=lie.y*left; w[3]=lie.z; w[4]=green; float moss=mcHas(6)?smoothstep(.46,.68,n1):0.,twig=mcHas(7)?smoothstep(.50,.72,n2)*(1.-moss):0.; w[5]=wood*(1.-moss)*(1.-twig); w[6]=wood*moss; w[7]=wood*twig;
  // Set lava. In the air fluid flows with ropes and a skin of glass, and rough ones of blocks; under water pillows, and sheets of glass where it ran fast.
  w[8]=w[9]=w[10]=w[11]=0.; if(flow>.01){ float t=mcBroad(bb,q,12,16u)*.62+mcBroad(bb,q,3,17u)*.38+(n1-.5)*.16,g=mcBroad(bb,q,2,18u)*.5+mcNoise(bb,q,4.,19u)*.3+n2*.2,wet=mcHas(11)?smoothstep(0.,.5,mcSea):0.,rough_=smoothstep(.55,.60,t),skin=smoothstep(.55,.62,g);
    w[8]=flow*(1.-wet)*(1.-rough_)*(1.-skin); w[9]=flow*(1.-wet)*rough_+flow*wet*smoothstep(.70,.74,t)*(1.-skin); w[10]=flow*skin*mix(1.-rough_,smoothstep(.60,.66,t),wet); w[11]=flow*wet*(1.-smoothstep(.70,.74,t))*(1.-skin*smoothstep(.60,.66,t));
#ifdef MC_FLOW
    for(int k=8;k<12;k++) w[k]=k==8+MC_FLOW?flow:0.;      // macro_check: one kind of lava alone
#endif
  }
  int i=-1,j=-1; float wi=0.,wj=0.; for(int k=0;k<12;k++) if(mcHas(k)&&w[k]>0.){ float v=w[k]*(.75+.5*(k%2==0?n1:n2)); if(v>wi){ j=i; wj=wi; i=k; wi=v; } else if(v>wj){ j=k; wj=v; } }
  if(i<0||wi<.04) return; float cover=(1.-lie.w)*(MC_LEAN==1?1.-smoothstep(.03,.06,px):1.);
  vec4 F=vec4(0),L=vec4(0),Fj=vec4(0),Lj=vec4(0); vec3 N1=vec3(0),Nj=vec3(0); bool two=MC_LEAN==0&&mcThrift.z>0&&j>=0&&wj>wi*.35;
  int three=2+mcBlock.w;   // always 3, but the compiler cannot know, so it does not unroll the loops: see macroSkin
  for(int l=0;l<three*(two?2:1);l++){ int k=l%3; if(planes[k]<=.02) continue; vec2 g=k==0?at.xy:k==1?at.xz:at.yz,hx=k==0?gx.xy:k==1?gx.xz:gx.yz,hy=k==0?gy.xy:k==1?gy.xz:gy.yz; ivec2 c=k==0?b.xy:k==1?b.xz:b.yz; mat2 M=k==0?fit:mat2(1.,0.,0.,1.); vec3 X=k==2?T2:T1,Y=k==0?T2:T3; vec4 f,v;
    mcCoat(three,l<3?i:j,c,g,M,hx,hy,f,v); vec3 t=planes[k]*(X*f.x+Y*f.y); f*=planes[k]; v*=planes[k]; if(l<3){ F+=f; L+=v; N1+=t; } else { Fj+=f; Lj+=v; Nj+=t; } }
  float own=1.-smoothstep(.03,.35,px); vec3 rel=clamp(L.rgb/max(mcMean[i].rgb,.02),0.,6.),base=alb; float dry=clamp((base.r/max(base.g,.004)-.75)*4.,0.,1.);   // a meadow over dry ground is straw, whatever the planet's leaf; fallen leaves keep most of the ground's colour
  vec3 ci=mix(base,mcOwn[i].rgb,mcMean[i].w*own*(i==4?1.-dry:i==5?.4:1.))*rel;
  if(two){ vec3 cj=mix(base,mcOwn[j].rgb,mcMean[j].w*own*(j==4?1.-dry:j==5?.4:1.))*clamp(Lj.rgb/max(mcMean[j].rgb,.02),0.,6.); float hi=F.z/max(mcForm[i].y,.004),hj=Fj.z/max(mcForm[j].y,.004),m=smoothstep(-.16,.16,(wj-wi)/(wj+wi)*1.4+(hj-hi)*.45*(1.-smoothstep(.02,.2,px))); ci=mix(ci,cj,m); F=mix(F,Fj,m); L=mix(L,Lj,m); N1=mix(N1,Nj,m); if(m>.5) i=j; }
  if(i>3&&i<8) L.a=mix(.6,1.,L.a);   // blades and leaves lie every way within a pixel
  alb=mix(alb,ci,cover); rough=mix(rough,L.a,cover); sky=mix(1.,F.w,cover); N1-=n*dot(N1,n); n=normalize(n-N1*cover);
  // Single grains, on the plane that faces them most.
  if(mcThrift.x>0&&px<(MC_LEAN==1?.0015:.005)){ int k=planes.x>=planes.y&&planes.x>=planes.z?0:planes.y>=planes.z?1:2; vec2 g=k==0?at.xy:k==1?at.xz:at.yz,hx=k==0?gx.xy:k==1?gx.xz:gx.yz,hy=k==0?gy.xy:k==1?gy.xz:gy.yz; ivec2 c=k==0?b.xy:k==1?b.xz:b.yz;
    vec3 X=k==2?T2:T1,Y=k==0?T2:T3,Z=cross(X,Y); if(k==0)Z=T3; else if(dot(n,Z)<0.)Z=-Z; mat3 R=mat3(X,Y,Z); vec3 S=mcMore.yzw,h=n*R,a=alb; float r=rough,l=1.,much=(MC_LEAN==1?1.-smoothstep(.0008,.0015,px):1.-smoothstep(.0025,.005,px))*cover; h.z=max(h.z,.05); h=normalize(h);
    macroMost=mcThrift.x; macroShade=float(mcThrift.y); macroSkin(i,c,g,hx,hy,1.,normalize(-d*R),normalize(S*R),a,h,r,l); float level=max(dot(n,S),0.); n=normalize(mix(n,R*h,much));
    n=normalize(n+S*max(0.,level*(i==3?.6:.32)-dot(n,S))*much*.9);   // grains pass light on: a side turned from the star gets it from its neighbours
    alb=mix(alb,a,much); rough=mix(rough,r,much); lit=mix(1.,l,much); }
}

)glsl";
};
} // namespace genesis::world
