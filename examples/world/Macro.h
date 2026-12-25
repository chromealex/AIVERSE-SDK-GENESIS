#pragma once
// What the ground is made of, close up: up to twelve materials of a body laid over its tiles, from metres down to single grains.
// The shapes above a centimetre are the sheets of examples/world/materials, the grains below are MACRO of the engine: its own
#include "Etc.h"
// profiles and shader (docs/macro-materials.md). The heights stay those of the tiles: this changes the light of a pixel only.
//
//   Macro macro; macro.init(device);
//   for (auto& name : macro.add(body, globeJson, layersJson)) ...   // names whose NAME_form.webp and NAME_look.webp to fetch
//   macro.give(device, body, name, form, look);                     // both as 512 x 1024 RGBA8 straight alpha, as they are in the files
//   macro.bind(device, frame, texture, block);                      // before the ground of frame.body is drawn
//   fragment = ... + Macro::glsl(texture, block, lean) + ... macroGround(...)
#include "Etc.h"
#include "Grains.h"
#include "Lying.h"
#include "Layer.h"
#include "Leaves.h"
#include "Litter.h"
#include "../../tools/macro/EngineGlsl.h"
#include "../planet/Strata.h"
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
    static constexpr int kTextures=2, kSlots=12, kBeds=3, kSize=512, kMips=10;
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
        else if (g.getStr("climate")=="titan") out={"sand_organic","soil_organic","rock","","","","",""};
        else if (g.getBool("overcast")) out={"dust_basalt","dust_basalt","rock","","","","",""};
        const std::map<std::string,double> flag{{"air",air},{"life",life},{"wet",water},{"shore",water},{"dry",!water && !life},{"hot",warm>300},{"cold",warm< -20},
            {"volcanic",g.getBool("volcanic")},{"drysea",!water && air && warm>-20 && warm<120}},
            range{{"rain",rain},{"warm",warm},{"dark",1-std::min(1.0,light(rock)/.30)},{"rust",std::clamp((soil[0]/std::max(soil[2],.004)-1.6)/5,0.0,1.0)}};
        const auto leafName=P["canopy"].getStr("leaf"); const bool needle=leafName.find("needle")!=std::string::npos || leafName.find("scale")!=std::string::npos || leafName.find("spine")!=std::string::npos || (P["canopy"].getStr("habit")=="columnar" && leafName!="frond");   // as ForestPlan::of
        const std::string shed=needle ? "needle" : leafName.find("frond")!=std::string::npos ? "frond" : "broad";       // what a tree drops
        std::array<double,kSlots> best{};
        for (const auto& [name,m]:layers.members()) {
            const auto& where=m["where"]; const auto slot=where.getStr("slot");
            const int to=slot=="loose" ? Loose : slot=="plain" ? Plain : slot=="bare" ? Bare : slot=="snow" ? Snow : slot=="meadow" ? Meadow : slot!="forest" ? -1 : name=="moss" ? Moss : name=="twigs" ? Twigs : Litter;
            if (to<0 || (to<Snow && !out[std::size_t(to)].empty() && best[std::size_t(to)]==0)) continue;
            double fit=1;
            for (const auto& [k,v]:where.members()) {
                if (k=="slot") continue;
                if (k=="leaf") { fit=v.str()==shed ? fit+2 : 0; }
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
        if (!air && G.getStr("kind")=="ice") out[Snow]="frost";        // nothing ever melts it or packs it by wind: crystals with whole faces
        if (out[Snow].empty()) out[Snow]="snow";
        if (!P["canopy"].isObject()) out[Litter]=out[Moss]=out[Twigs]="";
        if (P["ground"].isObject() && out[Meadow].empty()) out[Meadow]=rain<500 ? "straw" : "turf";
        if (g["camp"].isObject() && out[Meadow].empty()) out[Meadow]="turf";       // people brought it (planet/Verdure.h)
        if (P["ground"]["agoMa"].toDouble(0)>30) out[Meadow]="moss";      // before the grasses: under the ferns
        if (P["ground"].getStr("habit")=="mat") out[Meadow]="moss";   // a crust without blades
        // Flows lie wherever the ground says so (Cover::lava): `volcanic` in globe.json, and on the bed of every sea.
        if (water || g.getBool("volcanic")) { out[Ropes]="lava"; out[Blocks]="lava_aa"; out[Glass]="lava_glass"; if (water) out[Pillows]="lava_pillow"; }
        return out;
    }

    /// The stone of a bed (planet/Strata.h) as a material of its own, 0..2; -1: the rock of the body, as where nobody knows the beds.
    static int stoneOf(int rock) {
        static constexpr int kStone[]={-1, 0, 2, 1, 1, 1, 1, 0, 0, 0, 2, 0, 0, 1, 0, 1, 1, -1};      // shale has the form of slate; the colour of every bed is the ground's own
        static_assert(std::size(kStone)==planet::Strata::kRocks.size()); return kStone[std::clamp(rock,0,int(std::size(kStone))-1)];
    }
    static const std::string& stoneName(int stone) { static const std::array<std::string,kBeds> kNames{"sandstone","limestone","slate"}; return kNames[std::size_t(stone)]; }

    /// `layers`: layers.json, whole; bedded: near a place whose beds are known, their stones too. Returns the materials to fetch.
    std::vector<std::string> add(int body, const std::string& globe, const std::string& layers, bool bedded=false) {
        const auto g=aiverse::Json::parse(globe); if (!table_.isObject()) table_=aiverse::Json::parse(layers)["layers"];
        auto& b=bodies_[body]; b=Body{}; b.names=pick(g,table_); b.bedded=bedded;
        std::vector<std::string> ask;
        const auto fill=[&](Uniforms& u, int i, const std::string& name) {
            const auto& m=table_[name]; if (name.empty() || !m.isObject()) return;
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
            const auto bed=[&](std::size_t n) { return m["bed"].isArray() ? m["bed"][n].toDouble(0) : 0.; }; set(u.bedA[i],bed(0),bed(1),bed(2),bed(3)); set(u.bedB[i],bed(4),bed(5),bed(6),bed(7)); set(u.bedC[i],bed(8),bed(9),bed(10),bed(11));
            const auto fallen=[&](std::size_t n) { return m["leaves"].isArray() ? m["leaves"][n].toDouble(0) : 0.; }; set(u.leafA[i],fallen(0),fallen(1),fallen(2),fallen(3)); set(u.leafB[i],fallen(4),fallen(5),fallen(6),0);
            for (std::size_t k=0;k<16;++k) { const auto& t=m[k<8 ? "steady" : "steadyLean"]; u.steady[std::size_t(i)*4+k/4][k%4]=float(t.isArray() ? number(t[k%8],1) : 1.); }
            if (std::find(ask.begin(),ask.end(),name)==ask.end()) ask.push_back(name);
        };
        for (int i=0;i<kSlots;++i) fill(b.u,i,b.names[std::size_t(i)]);
        if (bedded) { b.rocks.assign(1+kBeds,Uniforms{}); copy(b.rocks[0],b.u,Bare); for (int k=0;k<kBeds;++k) { fill(b.rocks[std::size_t(k)+1],Bare,stoneName(k)); b.rocks[std::size_t(k)+1].leafB[Bare][3]=float(used(b)+k-Bare); } }
        b.left=int(ask.size()); b.all=b.left; return ask;
    }
    const Names& names(int body) const { static const Names none; const auto i=bodies_.find(body); return i==bodies_.end() ? none : i->second.names; }

    /// What the pictures of the first three slots show, for the stones that stand on them; empty: nothing is known yet.
    std::vector<Lying::Kind> lying(int body) const {
        std::vector<Lying::Kind> out; const auto i=bodies_.find(body); if (i==bodies_.end()) return out;
        for (std::size_t s=0;s<3;++s) { const auto& m=table_[i->second.names[s]]; auto& k=out.emplace_back(); if (!m.isObject()) continue; k.patch=m.getStr("patch"); k.side=number(m["metres"],1); k.even=m["bed"].isArray(); k.low=colour(m["palette"][0]); k.middle=colour(m["palette"][1]); k.high=colour(m["palette"][2]); k.mean=colour(m["mean"]); for (auto& c:k.mean) c*=number(m["light"],.2); }
        return out;
    }
    bool init(gfx::Device&) { return true; }
    /// Whether the stones of the beds were asked for along with the rest.
    bool bedded(int body) const { const auto i=bodies_.find(body); return i!=bodies_.end() && i->second.bedded; }
    /// The bed the eye is at, by stoneOf(). The form of the old stone sinks away and that of the new one rises in a second; the colour does not change.
    void bed(int body, int stone, double now) {
        const auto i=bodies_.find(body); if (i==bodies_.end() || !i->second.bedded) return; auto& b=i->second; const double past=std::clamp(now-b.told,0.,.1); b.told=now;
        const int want=stone>=0 && b.stones[std::size_t(stone)] ? stone : -1;
        b.risen=std::clamp(b.risen+(want==b.stone ? past : -past)*2,0.,1.); if (want!=b.stone && b.risen<=0) b.stone=want;
        const auto& from=b.rocks[std::size_t(b.stone+1)]; copy(b.u,from,Bare); const float up=float(b.risen*b.risen*(3-2*b.risen)); b.u.form[Bare][1]*=up; b.u.form[Bare][3]*=up;
    }
    /// Both pictures of a material, 512 x 1024 x RGBA8: the mip of size s in the left corner at the row 1024 - 2 s.
    bool give(gfx::Device& dev, int body, const std::string& name, const std::uint8_t* form, const std::uint8_t* look) {
        const auto i=bodies_.find(body); if (i==bodies_.end()) return false; auto& b=i->second;
        if (!b.form.valid()) { const int n=used(b)+(b.bedded ? kBeds : 0); b.form=sheets(dev,"macro forms",n); b.look=sheets(dev,"macro looks",n); if (b.form.valid() && b.look.valid()) slanted(dev,b,n); }
        if (!b.form.valid() || !b.look.valid()) return false;
        bool any=false, good=true;
        for (int s=0;s<layersOf(b);++s) if (nameOf(b,s)==name && !(b.came>>s&1)) {
            for (int level=0,size=kSize;level<kMips;++level,size/=2) for (int k=0;k<2;++k) {
                gfx::TextureUploadDesc d; d.mipLevel=level; d.arrayLayer=s; d.width=d.height=size; d.rowPitchBytes=kSize*4; d.data=(k ? look : form)+std::size_t(2*kSize-2*size)*kSize*4;
                good=dev.updateTextureRegion(k ? b.look : b.form,d) && good;
            }
            b.came|=1u<<s; arrived(b,s); any=true;
        }
        if (any) --b.left;
        return any && good;
    }
    /// The same packed (Etc.h), look, then form: the arrays are made once a second and a half from what has come, and once more when all have.
    bool give(gfx::Device& dev, int body, const std::string& name, const std::uint8_t* bytes, std::size_t size, double now) {
        const auto i=bodies_.find(body); if (i==bodies_.end()) return false; auto& b=i->second;
        if (!b.stack.on()) b.stack.start(kSize,std::max(layersOf(b),2));
        bool any=false; for (int s=0;s<layersOf(b);++s) if (nameOf(b,s)==name && !(b.came>>s&1)) { if (!b.stack.put(s,bytes,size)) return false; b.came|=1u<<s; any=true; }
        if (any) --b.left;
        if (!b.stack.due(now,b.left<=0)) return any;
        gfx::TextureHandle t[2]{b.look,b.form}; const bool good=b.stack.build(dev,now,t,"macro, packed"); b.look=t[0]; b.form=t[1]; if (b.left<=0) b.stack.stop();
        if (good) for (int s=0;s<layersOf(b);++s) if (b.came>>s&1) arrived(b,s);
        return good;
    }
    double ready(int body) const { const auto i=bodies_.find(body); return i==bodies_.end() || !i->second.all ? 1 : 1-double(i->second.left)/i->second.all; }
    void drop(gfx::Device& dev, int body) { const auto i=bodies_.find(body); if (i==bodies_.end()) return; if (auto& b=i->second; b.form.valid()) { for (auto& v:b.views) if (v.valid()) dev.destroyTextureView(v); if (b.slant.valid()) dev.destroySampler(b.slant); dev.destroyTexture(b.form); dev.destroyTexture(b.look); } bodies_.erase(i); }
    void shutdown(gfx::Device& dev) { while (!bodies_.empty()) drop(dev,bodies_.begin()->first); }

    /// Everything counts from the eye, so a tile needs nothing of its own. Without materials the shader leaves the ground alone.
    /// 0: everything. 1: two populations of grains instead of three. 2: one, without the shadows of grains and with one material a pixel.
    /// For a moving picture on a card that is behind; a still one gets everything.
    /// 0: all that there is, 1 and 2: less that nobody misses in motion, 3: no single grains at all, only the pictures of the ground.
    void thrift(int level) { thrift_=level; }
    /// Of a body that hangs over itself the ground does not lie across the way to its middle: `stands` is the upright of the ground by the eye, `chart` the
    /// side of the cube along which the tile in hand lies. There are at most six such charts in a picture, so neighbours of one side join.
    void bind(gfx::Device& dev, const Frame& f, int texture, int block, Vec stands={}, int chart=-1) {
        static const Uniforms none{};
        const auto i=bodies_.find(f.body);
        if (i==bodies_.end() || !i->second.form.valid()) { dev.setTexture(texture,{}); dev.setTexture(texture+1,{}); dev.setUniforms(block,&none,sizeof none); return; }
        auto& b=i->second; auto& u=b.u;
        double x, y; const int face=chart<0 ? planet::faceOf(f.eye,x,y) : chart; const auto& F=planet::kFaces[face];
        Vec up=planet::normalize(f.eye);
        if (chart>=0) {         // the nearest direction to that upright which still belongs to the side
            const double out=planet::dot(stands,F.out), a=planet::dot(stands,F.across), b=planet::dot(stands,F.along), k=std::max({out,std::fabs(a),std::fabs(b),1e-6});
            up=out>=k ? stands : planet::normalize(F.out*k+F.across*a+F.along*b); x=std::atan(planet::dot(up,F.across)/planet::dot(up,F.out))*4/planet::kPi; y=std::atan(planet::dot(up,F.along)/planet::dot(up,F.out))*4/planet::kPi;
        }
        const Vec axis[3]={F.across,F.along,F.out};
        for (int k=0;k<3;++k) {
            const auto a=f.toSceneAxis(axis[k]); const double at=planet::dot(f.eye,axis[k]), n=std::floor(at/macro::kBlock);
            set(u.axis[k],a.x,a.y,a.z,at-n*macro::kBlock); u.block[k]=std::int32_t(n);
        }
        u.block[3]=1; u.thrift[0]=thrift_>2 ? 0 : thrift_>1 ? 1 : thrift_>0 ? 2 : 3; u.thrift[1]=thrift_>1 ? 0 : 1; u.thrift[2]=thrift_>1 ? 0 : 1;
        // Metres of the level ground against metres of the cube's face, as x = u/A, y = (v - x B)/C.
        const Vec t1=planet::normalize(F.across-up*planet::dot(up,F.across)), t2=planet::cross(up,t1);
        const auto s1=f.toSceneAxis(t1), s2=f.toSceneAxis(t2), s3=f.toSceneAxis(up);
        set(u.flat[0],s1.x,s1.y,s1.z,planet::dot(t1,F.across)); set(u.flat[1],s2.x,s2.y,s2.z,planet::dot(t1,F.along)); set(u.flat[2],s3.x,s3.y,s3.z,planet::dot(t2,F.along));
        // Grains need a chart without stretch, or they all lie one way: the level plane at the middle of the square of about a kilometre the eye is in.
        { const double squares=chart>=0 ? 5 : std::max(1.,std::round(f.radius*planet::kPi/2/std::min(1000.,f.radius/60))), i=(std::floor((x+1)*.5*squares)+.5)/squares, j=(std::floor((y+1)*.5*squares)+.5)/squares;
          const Vec up0=planet::onFace(face,std::min(i,1.)*2-1,std::min(j,1.)*2-1), a0=planet::normalize(F.across-up0*planet::dot(up0,F.across)), near_[3]={a0,planet::cross(up0,a0),up0}, away=f.eye-up0*f.radius;
          for (int k=0;k<3;++k) { const auto a=f.toSceneAxis(near_[k]); const double at=planet::dot(away,near_[k]), n=std::floor(at/macro::kBlock); set(u.near_[k],a.x,a.y,a.z,at-n*macro::kBlock); u.nearBlock[k]=std::int32_t(n); } u.nearBlock[3]=0; }
        set(u.more,f.unit,f.sun.x,f.sun.y,f.sun.z);
        etcBind(dev,texture,b.form,b.views[0],b.slant); etcBind(dev,texture+1,b.look,b.views[1],b.slant); dev.setUniforms(block,&u,sizeof u);
    }

    /// Asks for highp floats. macroGround(): p the place in the scene (from the eye), up the normal of the sphere there, `lie` the
    /// shares sand, rock, snow, clean ice, `grow` the shares of grass and trees. Changed in place: alb, the linear colour of the
    /// ground without light, and n, its normal. Out: rough, sky (openness, 1 on a plain), lit (sun left by neighbouring grains).
    /// lean: for phones, one picture where the full shader lays three, no shadows of grains. grains: false leaves out all that draws
    /// single bodies, two thirds of the text; for ground too far off to show them, see far().
    static std::string glsl(int texture, int block, bool lean=false, bool grains=true) {
        const auto t=[&](int i) { return "tex"+std::to_string(texture+i); };
        return std::string("#define MC_P ")+(lean ? "mediump" : "highp")+"\nuniform MC_P sampler2DArray "+t(0)+";\nuniform MC_P sampler2DArray "+t(1)+";\n#define MC_FORM "+t(0)+"\n#define MC_LOOK "+t(1)+"\n#define MC_LEAN "+(lean ? "1" : "0")+
            "\nlayout(std140) uniform U"+std::to_string(block)+" { vec4 mcAxis[3]; ivec4 mcBlock; vec4 mcFlat[3]; vec4 mcMore; vec4 mcReady[3]; vec4 mcForm[12]; vec4 mcMean[12]; vec4 mcOwn[12];"
            " vec4 uMcA[12]; vec4 uMcB[12]; vec4 uMcG[12]; vec4 uMcS[12]; vec4 uMcT[12]; uvec4 uMcK[12]; vec4 uMcL[108]; vec4 mcBedA[12]; vec4 mcBedB[12]; vec4 mcBedC[12]; vec4 mcLeafA[12]; vec4 mcLeafB[12]; vec4 mcNear[3]; ivec4 mcNearBlock; ivec4 mcThrift; vec4 mcSteady[48]; };\n"+"#define MC_STEPS "+(lean ? "2" : "4")+"\n"+"#define MC_POPULATIONS "+(lean ? "1" : "3")+"\n"+(grains ? "#define MC_GRAINS 1\n"+macro::engineGlsl(true)+skin() : kHash)+kGround;
    }

    /// How far from the eye a single grain or leaf may still show, m; pixel: the angle of one.
    double far(int body, double pixel, bool lean) const {
        const auto i=bodies_.find(body); bool leaves=false; if (i!=bodies_.end()) leaves=fallen(i->second);
        return 1.3*(lean ? leaves ? .002 : .0011 : leaves ? .03 : .005)/pixel;
    }
    /// The share of far() that is enough where no trees stand: leaves show six times as far as grains, and the shader that draws both is the dearest of the ground.
    double bare(int body, bool lean) const { const auto i=bodies_.find(body); return i==bodies_.end() || !fallen(i->second) ? 1 : lean ? .55 : 1./6; }
private:
    struct alignas(16) Uniforms {
        float axis[3][4]; std::int32_t block[4]; float flat[3][4], more[4], ready[3][4], form[kSlots][4], mean[kSlots][4], own[kSlots][4];
        float mcA[kSlots][4], mcB[kSlots][4], mcG[kSlots][4], mcS[kSlots][4], mcT[kSlots][4]; std::uint32_t mcK[kSlots][4]; float mcL[kSlots*9][4], bedA[kSlots][4], bedB[kSlots][4], bedC[kSlots][4], leafA[kSlots][4], leafB[kSlots][4], near_[3][4]; std::int32_t nearBlock[4], thrift[4]; float steady[kSlots*4][4];
    };
    struct Body { Names names; Uniforms u{}; gfx::TextureHandle form, look; gfx::TextureViewHandle views[2]; gfx::SamplerHandle slant; int left=0, all=0; EtcStack stack; unsigned came=0;
        bool bedded=false; std::array<bool,kBeds> stones{}; std::vector<Uniforms> rocks; int stone=-1; double risen=1, told=0; };      // rocks: what the slot Bare holds for the body's own rock and for the stones of beds
    /// Slots that have a layer of the pictures; the stones of beds lie behind them.
    static int used(const Body& b) { int n=0; for (int s=0;s<kSlots;++s) if (!b.names[std::size_t(s)].empty()) n=s+1; return n; }
    static int layersOf(const Body& b) { return used(b)+(b.bedded ? kBeds : 0); }
    static const std::string& nameOf(const Body& b, int layer) { const int n=used(b); return layer<n ? b.names[std::size_t(layer)] : stoneName(layer-n); }
    static void arrived(Body& b, int layer) { const int n=used(b); if (layer<n) b.u.ready[layer/4][layer%4]=1; else b.stones[std::size_t(layer-n)]=true; }
    /// Leaves that lie one by one; moss (kind 5) stands as bodies of its own, Moss.h.
    static bool fallen(const Body& b) { for (int k=0;k<kSlots;++k) if (b.u.leafA[k][0]>0 && b.u.leafA[k][0]<4.5f && b.u.ready[k/4][k%4]>.5f) return true; return false; }
    static void copy(Uniforms& to, const Uniforms& from, int slot) {
        const auto one=[&](auto& a, const auto& b, int rows=1) { std::memcpy(a[slot*rows],b[slot*rows],sizeof(a[0])*std::size_t(rows)); };
        one(to.form,from.form); one(to.mean,from.mean); one(to.own,from.own); one(to.mcA,from.mcA); one(to.mcB,from.mcB); one(to.mcG,from.mcG); one(to.mcS,from.mcS); one(to.mcT,from.mcT); one(to.mcK,from.mcK); one(to.mcL,from.mcL,9);
        one(to.bedA,from.bedA); one(to.bedB,from.bedB); one(to.bedC,from.bedC); one(to.leafA,from.leafA); one(to.leafB,from.leafB); one(to.steady,from.steady,4);
    }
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
    /// Whoever stands on the ground sees most of it at a sharp slant: with one sample a pixel all of it from two or three metres on was a smear along the ground.
    static void slanted(gfx::Device& dev, Body& b, int layers) {
        gfx::SamplerDesc s; s.addressU=s.addressV=gfx::SamplerAddressMode::Repeat; s.maxAnisotropy=8; b.slant=dev.createSampler(s); if (!b.slant.valid()) return;
        gfx::TextureViewDesc v; v.dimension=gfx::TextureDimension::Texture2DArray; v.mipLevelCount=kMips; v.arrayLayerCount=std::max(layers,2); b.views[0]=dev.createTextureView(b.form,v); b.views[1]=dev.createTextureView(b.look,v);
    }
    static gfx::TextureHandle sheets(gfx::Device& dev, const char* label, int layers) {
        gfx::TextureDesc d; d.width=d.height=kSize; d.repeat=true; d.dimension=gfx::TextureDimension::Texture2DArray; d.arrayLayers=std::max(layers,2); d.mipLevels=kMips; d.mipmaps=true; d.label=label;
        return dev.createTexture(d);
    }
    /// The engine's hash alone, for the shader without grains.
    inline static const std::string kHash=R"glsl(
uint macroMix32(uint x){ x^=x>>16u; x*=0x7feb352du; x^=x>>15u; x*=0x846ca68bu; x^=x>>16u; return x; }
float macroHash(uint seed,ivec2 cell,uint channel){ uint h=macroMix32(seed^macroMix32(uint(cell.x))^macroMix32(uint(cell.y)^0xa942d51bu)^macroMix32(channel)); return float(h>>8u)*(2.0/16777215.0)-1.0; }
)glsl";
    /// The populations of grains are asked one after another: what lies behind the one in sight is left out.
    static std::string skin() { std::string s=kSkin; macro::swap(s,"MacroRayHit one=macroTraceGrains(","macroTop=top; MacroRayHit one=macroTraceGrains("); 
        // Where grains fade into the picture of them they cast no shadow that is seen, and the last of the fading is none at all.
        macro::swap(s,"T.x*macroShade)","uMcG[i].x*big>px*2.?T.x*macroShade:0.)"); macro::swap(s,"px<uMcG[i].x*1.5","px<uMcG[i].x*1.25"); macro::swap(s,"px>uMcG[i].x*big*1.5","px>uMcG[i].x*big*1.25");
        macro::swap(s,"vec3 f=vec3(0); for(int j=0;j<three;j++) f=vec3(f.yz,mgMorphField(way+vec2(j==1?e:0.,j==2?e:0.),kind,u,v,a.w,b.x,b.y,seed,along,fade));","vec3 f=mcMorph3(way,e,kind,u,v,a.w,b.x,b.y,seed,along,fade);"); return kMorph3+s; }
    inline static const std::string kMorph3=R"glsl(
// The engine's mgMorphField at p, at p+(e,0) and at p+(0,e) at once: the three stand in the same cells nearly always, so every cell is drawn by lot once,
// not three times over, and one that lies too far to be felt draws no lots beyond its place. To the last bit the same numbers.
int mcRound(int x,int n){ return x<0?x+n:x>=n?(x-n>=n?x%n:x-n):x; }
float mcLot(uint cell,uint channel){ return float(mgMix(cell^mgMix(channel))>>8u)*(1./16777215.); }
vec3 mcMorph3(vec2 p,float e,int kind,int pu,int pv,float width,float jitter,float density,uint seed,bool alongU,float fade){
  vec3 x=fract(vec3(p.x,p.x+e,p.x))*float(pu), y=fract(vec3(p.y,p.y,p.y+e))*float(pv), X=floor(x), Y=floor(y), fx=x-X, fy=y-Y, mask=vec3(0); int ix=int(X.x), iy=int(Y.x);
  // How many cells the shifted places stand further on; over the edge of the chart the count begins anew.
  int sx=int(X.y)-ix, sy=int(Y.z)-iy; if(sx<0) sx+=pu; if(sy<0) sy+=pv;
  if(kind==1||kind==3||kind==7){ int row=alongU?iy:ix, shift=alongU?sy:sx; vec3 along=alongU?fx:fy, across=alongU?fy:fx, wave=abs(along-.5)*2., move=kind==3?.35*wave:kind==1?.12*jitter*wave:vec3(0), to=alongU?vec3(0,0,shift):vec3(0,shift,0);
    for(int k=-1;k<=1+shift;k++){ int r=row+k; uint line=seed^(alongU?mgMix(uint(mcRound(r,pv))^0xa942d51bu):mgMix(uint(mcRound(r,pu)))), cell=line^(alongU?0u:mgMix(0xa942d51bu)); if(density<1.&&mcLot(cell,0u)>=density) continue;
      vec3 at=float(k)-to, off=across-at-(.5+(mcLot(cell,1u)-.5)*jitter*.5), ridge=1.-smoothstep(vec3(0),vec3(width),abs(off-move));
      if(kind==3) ridge=max(ridge,(1.-smoothstep(vec3(0),vec3(width*.65),abs(off+move)))*.75);
      ridge*=step(abs(at),vec3(1.5)); if(max(ridge.x,max(ridge.y,ridge.z))<=0.) continue;
      if(kind==7){ vec3 len; for(int j=0;j<3;j++) len[j]=j>0&&(alongU?X[j]==X.x:Y[j]==Y.x)?len.x:.24+.24*mcLot(line^(alongU?mgMix(uint(X[j])):mgMix(uint(Y[j])^0xa942d51bu)),2u); ridge*=1.-smoothstep(len*.65,len,abs(along-.5)); }
      mask=max(mask,ridge); }
  } else { bool cracks=kind==2||kind==4; int reach=!cracks&&width+jitter*.25<.5?0:1; vec3 d1=vec3(10), d2=vec3(10), tx=vec3(0,sx,0), ty=vec3(0,0,sy); float most=float(reach)+.5;
    for(int dx=-reach;dx<=reach+sx;dx++){ uint column=seed^mgMix(uint(mcRound(ix+dx,pu))); vec3 ax=float(dx)-tx;
      for(int dy=-reach;dy<=reach+sy;dy++){ vec3 ay=float(dy)-ty, in_=step(abs(ax),vec3(most))*step(abs(ay),vec3(most)); if(in_.x+in_.y+in_.z<.5) continue;
        uint cell=column^mgMix(uint(mcRound(iy+dy,pv))^0xa942d51bu); vec3 cx=ax+.5+(mcLot(cell,1u)-.5)*jitter*.5-fx, cy=ay+.5+(mcLot(cell,2u)-.5)*jitter*.5-fy, d=sqrt(cx*cx+cy*cy)+(1.-in_)*1e3;
        if(cracks){ d2=min(d2,max(d1,d)); d1=min(d1,d); continue; }
        if(min(d.x,min(d.y,d.z))>=width||density<1.&&mcLot(cell,0u)>=density) continue;
        float radius=width*(.6+.4*mcLot(cell,3u)); vec3 q=d/radius, shape=kind==6?max(vec3(0),1.-(abs(cx)+abs(cy))/radius)*in_:kind==5?max(vec3(0),1.-q*q):sqrt(max(vec3(0),1.-q*q)); mask=max(mask,shape*(.55+.45*mcLot(cell,4u))); } }
    if(cracks){ vec3 inside=smoothstep(vec3(0),vec3(width),max(vec3(0),d2-d1)); mask=(kind==2?inside:1.-inside)*density; } }
  return clamp(mask*fade,0.,1.); }
)glsl";
    inline static const std::string kSkin=
#include "MacroSkin.inc"
    ;
    inline static const std::string kGround=std::string("float mcSunny=1.;    // share of starlight that comes to this pixel at all, set before macroGround(): where grass shades the ground, leaves and grains need no shadows of their own\n#ifdef MC_GRAINS\n#define MC_SEAT\n")+kGrainGlsl+"#endif\n"+R"glsl(
#if MC_LEAN
// A phone multiplies whole numbers slowly and keeps arrays that are read by a counted index in slow memory: the lean kind asks a shorter hash and has neither arrays nor loops.
uint mcRoll(ivec2 c,uint k){ uint h=(uint(c.x)*0x9E3779B1u)^(uint(c.y)*0x85EBCA77u+(k<<20)+k); h^=h>>15; h*=0x2C1B3C6Du; return h^(h>>13); }
float mcHash(ivec2 c,uint k){ return float(mcRoll(c,k)>>8)*(2./16777215.)-1.; }
#else
float mcHash(ivec2 c,uint k){ return macroHash(k,c,0u); }
#endif
float mcNoise(ivec2 b,vec2 p,float size,uint k){ int m=int(8./size+.5); vec2 q=p/size,c=floor(q),f=q-c; f=f*f*(3.-2.*f); ivec2 a=b*m+ivec2(c); return mix(mix(mcHash(a,k),mcHash(a+ivec2(1,0),k),f.x),mix(mcHash(a+ivec2(0,1),k),mcHash(a+ivec2(1,1),k),f.x),f.y); }
)glsl"+"#ifdef MC_GRAINS\n"+kLeafGlsl+kLitterGlsl+"#endif\n"+R"glsl(
// One copy of a sheet round a corner of the lattice, turned and shifted by the corner's own number; seen from above it is what was photographed, not its
// mirror image, so the stones of Lying.h stand on their own pictures: it casts the same dice. Loose ground only turns a little: one wind laid its ripples. fit: metres of the chart to metres of the ground.
vec2 mcUp=vec2(0.);    // the upright of the place on the plane in hand; none on level ground
void mcLay(int i,ivec2 id,vec2 d,mat2 fit,vec2 gx,vec2 gy,MC_P float w,inout MC_P vec4 form,inout MC_P vec4 look){
#if MC_LEAN
  uint roll=mcRoll(id,71u); vec3 own=vec3(uvec3(roll,roll>>10,roll>>20)&1023u)/512.-1.;
#else
  vec3 own=vec3(mcHash(id,71u),mcHash(id,72u),mcHash(id,73u));
#endif
  if(mcLeafB[i].w>0.&&dot(mcUp,mcUp)>.1) own.x=(own.x-.5)*.02+atan(mcUp.x,mcUp.y)*.15915494;       // the stone of a bed (w: its own layer of the pictures) lies level in a wall and keeps the colour that Strata.h gives it
  float a=i==0?(own.x-.5)*.5:own.x*6.2831853,c=cos(a),s=sin(a),side=mcForm[i].x; mat2 R=mat2(c,-s,-s,-c)*fit; vec2 uv=R*d/side+own.yz; mat2 G=R/side;
  MC_P vec4 f=textureGrad(MC_FORM,vec3(uv,float(i)+mcLeafB[i].w),G*gx,G*gy),l=textureGrad(MC_LOOK,vec3(uv,float(i)+mcLeafB[i].w),G*gx,G*gy);
  MC_P vec2 t=(f.xy*255.-127.5)/127.5*mcForm[i].w; form+=w*vec4(vec2(c*t.x-s*t.y,-s*t.x-c*t.y),(f.z-mcForm[i].z)*mcForm[i].y,f.w); look+=w*vec4(mix(mcMean[i].rgb,4.*l.rgb*l.rgb,mcLeafB[i].w>0.?.3:1.),l.a); }
// Material i over a plane of the chart: three turned copies meet, so no repeat shows. keen, 0..1: how narrow the strip is where they meet: a pixel in it pays for two copies or three.
void mcCoat(int three,int i,ivec2 b,vec2 p,mat2 fit,vec2 gx,vec2 gy,MC_P float keen,out MC_P vec4 form,out MC_P vec4 look){
  float n=max(1.,floor(8./(mcForm[i].x*.62)+.5)),cell=8./n; vec2 q=p/cell,c=floor(q),f=q-c; ivec2 a=b*int(n)+ivec2(c); form=look=vec4(0);
  bool low=f.x+f.y<1.; MC_P vec3 w=low?vec3(1.-f.x-f.y,f.x,f.y):vec3(f.x+f.y-1.,1.-f.x,1.-f.y); ivec2 o=low?ivec2(0):ivec2(1),u=low?ivec2(1,0):ivec2(0,1),v=low?ivec2(0,1):ivec2(1,0);
  // The lean kind takes one copy, and two in the narrow strip where they meet: with one alone the ripples of sand end along straight lines.
#if MC_LEAN
  w*=w; w*=w; w*=w*w; w/=w.x+w.y+w.z; w=max(w-.12,0.); w/=w.x+w.y+w.z;
  if(w.x>0.) mcLay(i,a+o,(f-vec2(o))*cell,fit,gx,gy,w.x,form,look);
  if(w.y>0.) mcLay(i,a+u,(f-vec2(u))*cell,fit,gx,gy,w.y,form,look);
  if(w.z>0.) mcLay(i,a+v,(f-vec2(v))*cell,fit,gx,gy,w.z,form,look);
#else
  w=pow(w,vec3(5.+7.*keen)); w/=w.x+w.y+w.z; w=max(w-.03-.05*keen,0.); w/=w.x+w.y+w.z;
  for(int k=0;k<three;k++) if(w[k]>0.){ ivec2 e=k==0?o:k==1?u:v; mcLay(i,a+e,(f-vec2(e))*cell,fit,gx,gy,w[k],form,look); }
#endif
}
// Patches of tens of metres, the same from every eye: size in whole blocks of 8 m.
float mcBroad(ivec2 b,vec2 p,int size,uint k){ ivec2 c=ivec2(floor(vec2(b)/float(size))); vec2 f=(vec2(b-c*size)+p/8.)/float(size); f=f*f*(3.-2.*f); return mix(mix(mcHash(c,k),mcHash(c+ivec2(1,0),k),f.x),mix(mcHash(c+ivec2(0,1),k),mcHash(c+ivec2(1,1),k),f.x),f.y); }
vec3 mcSlope=vec3(0);    // the lie of the ground over a hand's breadth, set before macroGround(); without it every pixel asks its own normal
vec3 mcLie=vec3(0);      // the ground without the cracks drawn into its normal: a sheet that turned with them would be drawn out down the side
float mcSpread=0.;  // -1..1, the caller's: what tells one place from the next on a phone, where no trees grow and a noise of its own costs too much
float mcSea=-1.;    // metres of water over the ground, set before macroGround(); lava that came out there lies in pillows
// bed_: single bright stones of a sheet are drawn as bodies near by, so the sheet only keeps its broad tones.
vec3 mcEven(vec3 c){ float l=dot(c,vec3(.33333)); c=mix(c,vec3(l),.55); return c*(min(l,1.+.20*(1.-exp(-max(l-1.,0.)*2.5)))/max(l,.001)); }
bool mcHas(int i){ vec4 r=mcReady[i>>2]; int k=i&3; return (k<1?r.x:k<2?r.y:k<3?r.z:r.w)>.5; }      // not by a second index: beside a vector of the shader's own asked so, Direct3D refuses the whole program
#ifdef MC_GRAINS
// Clumps of grains: round heaps and hollows of random size strewn over a lattice, from 6 mm down to a pixel. A lattice of noise would show its lines.
vec3 mcClump(ivec2 b,vec2 p,float px,uint k){ vec3 sum=vec3(0); float size=.00625,much=1.; for(int o=0;o<5;o++){ float on=smoothstep(2.,5.,size/px); if(on<=0.) break; float N=floor(8./size+.5); vec2 q=p/size,c=floor(q),f=q-c;
    for(int e=0;e<9;e++){ ivec2 at=ivec2(e%3-1,e/3-1); vec4 r=mcBytes(mcDice(ivec2(c)+at+b*int(N),k+uint(o)).x); vec2 d=f-vec2(at)-r.xy; float R=.55+.45*r.z,g=1.-dot(d,d)/(R*R); if(g>0.){ float a=(r.w-.5)*2.; sum+=vec3(d*(4.*a*g/(R*R)*.35),a*g*g)*much*on; } } size*=.5; much*=.8; } return sum; }
// ----- loose matter, a grain at a time: whole bodies at their own heights, turned every way, cut by the ray from the eye. The engine's layer of caps
// that stand on one plane reads as scales from the side. mcBedA: width of a grain in metres, share of coarse ones, how angular, how flat;
// mcBedB: how much light goes through, share of dust that buries them, granules of millimetres on top, how the faces glint;
// mcBedC: shares of dark, amber and pale grains; the rest have the colour of the ground, and so has their mean; how grey the dark and the amber are.
// lay: how much of it lies here, 1 where it is the ground itself; less: over the border of another ground, single grains and stones, ever fewer. own: their colour.
// Every bed throws the same dice, so a stone on the border of two of them is one stone.
// alb, n, rough, sky, lit: what the larger relief gives, changed in place; h: the normal in the chart, v to the eye, sun to the star.
vec3 mcLevel=vec3(0,0,1);      // size of a grain, share of dust and `lay` of the bed in hand
float mcDust(ivec2 block,vec2 p,out float swell){ swell=mcNoise(block,p,.015625,41u)*.6+mcNoise(block,p,.00390625,42u)*.4; return mcLevel.x*mix(-.6,mix(-1.8,1.5,smoothstep(0.,1.,mcLevel.y+(swell-.5)*.9*mcLevel.y)),mcLevel.z); }
float mcFloor(ivec2 block,vec2 p){ float s; return max(mcDust(block,p,s),-.15*mcLevel.x-.45*mcLevel.x*(1.-mcLevel.z)); }
void mcBed(vec4 A,vec4 B,vec4 M,float lay,vec3 own,ivec2 block,vec2 p,float px,vec3 v,vec3 sun,inout vec3 alb,inout vec3 h,inout float rough,inout float sky,inout float lit){
  float D=A.x; if(D<=0.) return; px*=mix(1.,sqrt(max(v.z,.1)),.7);      // seen aslant a grain is as wide as ever, if not as long
  const uint key=7919u; vec3 w=normalize(vec3(v.xy,max(v.z,.16)));
  float fine=smoothstep(1.4,3.6,D/px),some=smoothstep(1.4,3.6,D*1.7/px),gran=smoothstep(1.6,4.,.0011/px);
  // Grains too small to be seen one by one still lie in clumps, so the ground does not turn smooth where they end.
  vec3 heaps=mcClump(block,p,px,key+90u)*lay,clump=heaps*(1.-fine*.85); h=normalize(h+vec3(clump.xy*.16,0)); alb*=1.+clump.z*.16;
  // Between the sheet, whose finest mark is a millimetre, and the grain: loose ground is rough at every size, so it does not blur on the way down.
  { vec3 q=macroGrit(key+95u,block,p,.0024,px)*(lay*(1.-.7*fine)); h=normalize(h+vec3(q.xy*.07,0)); alb*=1.+q.z*.13; }
  if(gran<=0.) return;
  McHit hit=McHit(-1e9,vec3(0,0,1),uvec2(0),0.,0.); float far=.02;
  // Dust fills the bed up to a level that rises and falls.
  mcLevel=vec3(D,B.y,lay); float swell,level=mcDust(block,p,swell);
  hit.t=level/w.z; float bare=hit.t; bool grain=false; float seen=0.,shade=1.,cast_=1.,e=D*.10,foot=0.; vec3 at,grit;
  // Five kinds of bodies on the ray from the eye, then four of them again on the way to the star: one place in the program walks every pile. Written out one after
  // another they made it many times longer, and a card pays for that in every pixel. The number of rounds is not known to the compiler, so it leaves them a loop.
  McHit met=hit; vec3 o=vec3(p,0),ray=w; float from=-far; const mat2 T=mat2(.6,-.8,.8,.6); bool sunny=sun.z>.02&&mcSunny>.004; int rounds=(sunny?9:5)*mcBlock.w; mcFoot=0.;
  for(int j=0;j<=rounds;j++){
    if(j==5){      // the eye has met what it meets
      hit=met; grain=hit.t>bare; seen=grain?smoothstep(1.4,3.6,2.*hit.r/px):0.; foot=mcFoot; at=vec3(p,0)+w*hit.t; grit=macroGrit(key+77u,block,at.xy,D*1.2,px); met=McHit(e,vec3(0),uvec2(0),0.,0.); ray=normalize(vec3(sun.xy,max(sun.z,.2))); o=at+hit.n*D*.03; from=e; }
    if(j==7){ if(met.t>e&&met.id!=hit.id) shade=max(B.x*.55,.30); met.t=e; }      // the star reaches it past its neighbours?
    if(j==rounds) break;
    int k=j<5?j:8-j; if(k<2?B.z<=0.:k==2?(j<5?some<=0.:fine<=0.||met.t>e):fine<=0.||k==4&&met.t>=0.) continue;
    bool turned=k==2||k==4; float cell=k==0?.0088:k==1?.0034:k==2?D*1.9:k==3?D*1.02:D*.90,keep=k==0?B.z*.5:k==1?B.z:(k==2?.38+A.y*.5:k==3?.74:1.)*lay*(k==4?lay:1.);
    vec4 how=k==0?vec4(.10,.30,-.6*D/cell,1.5*D/cell+.12):k==1?vec4(.10,.30,-.6*D/cell,1.5*D/cell+.12):k==2?vec4(.17,.44,-.24,.14):k==3?vec4(.28,.60,-.42,.18):vec4(.40,.62,-.95,-.45);
    // Turned by the angle of a triangle 3, 4, 5: see mcPileTurned.
    McHit one=met; mcPitch=turned?1.6:8.; mcSeat=k<2?1:k==2?2:0; mcGrow=k<2?.05:lay<1.?.12:0.; mcPile(turned?ivec2(3*block.x+4*block.y,3*block.y-4*block.x):block,cell,keep,how.xy,how.zw,j<5?A.z*(k==0?.7:k==1?.8:1.)*smoothstep(1.,2.5,cell*how.y/px):-.97,A.w,key+11u+uint(k),turned?vec3(T*o.xy,o.z):o,turned?vec3(T*ray.xy,ray.z):ray,from,far,one);
    if(one.t!=met.t){ if(turned) one.n.xy=one.n.xy*T; met=one; } }
  mcPitch=8.; if(sunny){ if(met.t>e&&met.id!=hit.id) cast_=0.; if(grain&&hit.r>D*1.2) cast_*=smoothstep(-.02,.42,dot(hit.n,sun)); cast_=max(cast_,B.x*.85); }
  float deep=clamp((at.z-max(level,-D*.8))/(D*.9)+.10,0.,1.),open=mix(.42,1.,deep);
  // A stone darkens the ground it lies on, and its own foot.
  open*=1.-.55*gran*(grain&&hit.r>D*1.2?1.-smoothstep(0.,hit.r*.7,at.z-level):foot);
  if(grain){ vec4 e=mcBytes(hit.id.y*0x9E3779B1u^hit.id.x); float c1=M.x,c2=c1+M.y,c3=c2+M.z; vec3 K1=mix(vec3(.70,.68,.66),vec3(.62),M.w),K2=mix(vec3(1.22,1.01,.86),vec3(1.16,1.12,1.04),M.w); const vec3 K3=vec3(1.50,1.45,1.36); vec3 k=e.y<c1?K1:e.y<c2?K2:e.y<c3?K3:vec3(1); k/=1.+(K1-1.)*M.x+(K2-1.)*M.y+(K3-1.)*M.z; if(hit.r>D*1.1) k=mix(k,vec3(dot(k,vec3(.3333))),.35)*.5+.5; float body=.86+.28*e.x;
    vec3 stone=own*k*body*(1.+grit.z*.5); alb=mix(alb,stone,seen); vec3 N=normalize(hit.n+vec3(grit.xy*.34,0)); N=normalize(mix(N,sun,B.x*.30)); h=normalize(mix(h,N,seen)); rough=mix(rough,mix(.88,.34,B.w*step(.45,e.z)),seen); }
  else { h=normalize(h+vec3(grit.xy*.10*gran*lay+heaps.xy*.16*fine,0)); alb*=mix(1.,.92+.16*swell,gran*B.y*lay)*(1.+heaps.z*.18*fine); }
  float all_=grain?seen:max(fine*lay,foot*gran); sky*=mix(1.,open,all_); lit*=mix(1.,shade,grain?seen:fine*lay)*mix(1.,cast_,gran); alb/=max(1.,max(alb.r,max(alb.g,alb.b))/.97); }
#endif
// What brings a material back to the brightness it has from afar, for pixels of 32, 8, 2, 1/2, 1/8, 1/16, 1/32 and 1/64 mm; from 128 mm on it needs nothing.
bool mcFalls(int i){ float k=mcLeafA[i].x; return k>0.&&k<4.5||k>5.5; }      // something lies on it as bodies; 5: moss, which stands
float mcSame(int i,float px){ float t=log2(.032/max(px,1e-7)),far=clamp(1.+t*.5,0.,1.); t=clamp(t<8.?t*.5:t-4.,0.,7.);
#ifdef MC_GRAINS
  bool near_=mcThrift.x>0;
#ifdef MC_PLAIN
  near_=near_&&mcBedA[i].x>0.;
#endif
  if(!near_)
#endif
  t=min(t,1.5); int k=i*4+MC_LEAN*2; vec4 a=max(1.-abs(t-vec4(0,1,2,3)),0.),b=max(1.-abs(t-vec4(4,5,6,7)),0.); return mix(1.,dot(mcSteady[k],a)+dot(mcSteady[k+1],b),far); }
void macroGround(vec3 p,vec3 up,vec4 lie,vec2 grow,inout vec3 alb,inout vec3 n,out float rough,out float sky,out float lit){
  float flow=clamp(lie.x+lie.y-1.,0.,1.); lie.xy-=flow; rough=.92; sky=1.; lit=1.; vec3 d=p*mcMore.x, gx3=dFdx(d), gy3=dFdy(d); float px=max(length(gx3),length(gy3)); if(mcBlock.w==0||px>(MC_LEAN==1?.06:.4)) return;
  mat3 A=mat3(mcAxis[0].xyz,mcAxis[1].xyz,mcAxis[2].xyz); vec3 at=d*A+vec3(mcAxis[0].w,mcAxis[1].w,mcAxis[2].w), gx=gx3*A, gy=gy3*A, whole=floor(at/8.); at-=whole*8.; ivec3 b=mcBlock.xyz+ivec3(whole);
  // On a steep side the sheet stands upright, on the side of the cube's own axes that faces it most: far from the middle of a face they all lean, and a sheet chosen by the upright of the place was drawn out several times.
  vec3 T1=mcFlat[0].xyz,T2=mcFlat[1].xyz,T3=mcFlat[2].xyz,seen=n,side=dot(mcLie,mcLie)>0.?mcLie:n; float steep=1.-smoothstep(.62,.74,dot(side,up)); vec3 planes=vec3(1,0,0); bool wall=steep>.5; if(steep>0.){ vec3 t=side*A; t*=t; t*=t; t*=t; t/=t.x+t.y+t.z; float o=smoothstep(.5,1.,steep)*t.z,l=max(1.-2.*steep,0.); planes=vec3(l+o,(1.-l-o)*vec2(t.y,t.x)/max(t.x+t.y,1e-6)); }
  float a0=mcFlat[0].w,b0=mcFlat[1].w,c0=mcFlat[2].w; mat2 fit=wall?mat2(1.):mat2(1./a0,-b0/(a0*c0),0.,1./c0); if(wall){ T1=A[0]; T2=A[1]; }
  // What lies here.
  ivec2 bb=b.xy; vec2 q=at.xy;
#if MC_LEAN
  planes=planes.x>=planes.y&&planes.x>=planes.z?vec3(1,0,0):planes.y>=planes.z?vec3(0,1,0):vec3(0,0,1);
  MC_P float n0=(grow.y>.02?mcNoise(bb,q,2.,11u):mcSpread)*.55,rag=px<.009?(mcNoise(bb,q,.03125,20u)*.26+(px<.0035?mcNoise(bb,q,.0078125,21u)*.34*smoothstep(.0035,.0012,px):0.))*smoothstep(.009,.004,px):0.,n1=.2+n0,n2=.2-n0,
#else
  float n1=mcNoise(bb,q,2.,11u)*.45+mcNoise(bb,q,.5,12u)*.35+mcNoise(bb,q,.125,15u)*.2,n2=mcNoise(bb,q,4.,13u)*.45+mcNoise(bb,q,.8,14u)*.35+mcNoise(bb,q,.16,16u)*.2,
#endif
  free=1.-lie.z-lie.w-flow,wood=smoothstep(.08,.72,grow.y+(n1-.5)*.3*step(.02,grow.y))*(1.-.8*lie.y)*max(free,0.),green=grow.x*(1.-wood)*max(free,0.),left=max(1.-wood-green*.9,0.);
#if MC_LEAN
  // rag: the border is torn down to centimetres. Every kind of ground reads the noise its own way, so no two of them meet along a smooth line.
#define MC_PICK(k,r,x,m) v=(x)*max(.75+.5*(m)+rag*float((k*5)%7-3)*.4,.05); if(r>.5&&v>wi){ j=i; wj=wi; pure.t=pure.s; slow.t=slow.s; i=k; wi=v; pure.s=(x); slow.s=(x)*(.75+.5*(m)); } else if(r>.5&&v>wj){ j=k; wj=v; pure.t=(x); slow.t=(x)*(.75+.5*(m)); }
  int i=-1,j=-1; vec2 pure=vec2(0.),slow=vec2(0.); float wi=0.,wj=0.,v; MC_PICK(0,mcReady[0].x,lie.x*left,n1) MC_PICK(1,mcReady[0].y,max(1.-lie.x-lie.y-lie.z-lie.w-flow,0.)*left,n2) MC_PICK(2,mcReady[0].z,lie.y*left,n1) MC_PICK(3,mcReady[0].w,lie.z,n2) MC_PICK(4,mcReady[1].x,green,n1)
  if(wood>0.){ float moss=mcHas(6)?smoothstep(.46,.68,n1):0.,twig=mcHas(7)?smoothstep(.50,.72,n2)*(1.-moss):0.; MC_PICK(5,mcReady[1].y,wood*(1.-moss)*(1.-twig),n2) MC_PICK(6,mcReady[1].z,wood*moss,n1) MC_PICK(7,mcReady[1].w,wood*twig,n2) }
  if(flow>.01){ float t=mcBroad(bb,q,12,16u)*.62+mcBroad(bb,q,3,17u)*.38+(n1-.5)*.16,g=mcBroad(bb,q,2,18u)*.5+mcNoise(bb,q,4.,19u)*.3+n2*.2,wet=mcHas(11)?smoothstep(0.,.5,mcSea):0.,rough_=smoothstep(.55,.60,t),skin=smoothstep(.55,.62,g);
)glsl"
R"glsl(    float w8=flow*(1.-wet)*(1.-rough_)*(1.-skin); float w9=flow*(1.-wet)*rough_+flow*wet*smoothstep(.70,.74,t)*(1.-skin); float w10=flow*skin*mix(1.-rough_,smoothstep(.60,.66,t),wet); float w11=flow*wet*(1.-smoothstep(.70,.74,t))*(1.-skin*smoothstep(.60,.66,t));
    MC_PICK(8,mcReady[2].x,w8,n1) MC_PICK(9,mcReady[2].y,w9,n2) MC_PICK(10,mcReady[2].z,w10,n1) MC_PICK(11,mcReady[2].w,w11,n2) }
#if defined(MC_FLOW)||defined(MC_UNDER)
#ifdef MC_FLOW
  i=8+MC_FLOW;      // macro_check: one alone, as below
#else
  i=5+MC_UNDER;
#endif
  j=-1; wi=1.; wj=0.; pure=slow=vec2(1,0);
#endif
#else
  float w[12]; w[0]=lie.x*left; w[1]=max(1.-lie.x-lie.y-lie.z-lie.w-flow,0.)*left; w[2]=lie.y*left; w[3]=lie.z; w[4]=green; float moss=mcHas(6)?smoothstep(.46,.68,n1):0.,twig=mcHas(7)?smoothstep(.50,.72,n2)*(1.-moss):0.; w[5]=wood*(1.-moss)*(1.-twig); w[6]=wood*moss; w[7]=wood*twig;
  // Set lava. In the air fluid flows with ropes and a skin of glass, and rough ones of blocks; under water pillows, and sheets of glass where it ran fast.
  w[8]=w[9]=w[10]=w[11]=0.; if(flow>.01){ float t=mcBroad(bb,q,12,16u)*.62+mcBroad(bb,q,3,17u)*.38+(n1-.5)*.16,g=mcBroad(bb,q,2,18u)*.5+mcNoise(bb,q,4.,19u)*.3+n2*.2,wet=mcHas(11)?smoothstep(0.,.5,mcSea):0.,rough_=smoothstep(.55,.60,t),skin=smoothstep(.55,.62,g);
    w[8]=flow*(1.-wet)*(1.-rough_)*(1.-skin); w[9]=flow*(1.-wet)*rough_+flow*wet*smoothstep(.70,.74,t)*(1.-skin); w[10]=flow*skin*mix(1.-rough_,smoothstep(.60,.66,t),wet); w[11]=flow*wet*(1.-smoothstep(.70,.74,t))*(1.-skin*smoothstep(.60,.66,t));
#ifdef MC_FLOW
    for(int k=8;k<12;k++) w[k]=k==8+MC_FLOW?flow:0.;      // macro_check: one kind of lava alone
#endif
  }
#ifdef MC_UNDER
  for(int k=0;k<12;k++) w[k]=k==5+MC_UNDER?1.:0.;      // macro_check: litter, moss or twigs alone
#endif
  // Where two kinds of ground meet the border is torn at every size down to a grain: islands of one lie in the other, and each kind reads the two noises in a
  // direction of its own, so no pair of them meets along a smooth line. mossWeight() of MossBed.h tells the same for the moss that stands as bodies.
  vec2 rag=vec2(n1,n2),broad_=rag; if(px<.02084){ vec2 e=q+.010*vec2(mcNoise(bb,q,.0625,21u),mcNoise(bb,q,.0625,22u)); float size=.03125,much=.34; for(int o=0;o<3+mcBlock.w;o++){ float on=smoothstep(1.5,4.,size/px); if(on<=0.) break; rag+=much*on*vec2(mcNoise(bb,e,size,23u+uint(o)),mcNoise(bb,e,size,27u+uint(o))); if(o==0) broad_=rag; size*=.25; much*=.8; } }
  int i=-1,j=-1; float wi=0.,wj=0.; for(int k=0;k<12;k++) if(mcHas(k)&&w[k]>0.){ float a=float(k)*2.4,v=w[k]*exp2(1.5*dot(vec2(cos(a),sin(a)),rag)); if(v>wi){ j=i; wj=wi; i=k; wi=v; } else if(v>wj){ j=k; wj=v; } }
#endif
  // Snow whose sheet is still on its way keeps its place all the same: the ground under it would come through the white, but only on tiles that draw these sheets already.
#if MC_LEAN
  if(!mcHas(3)&&lie.z*max(.75+.5*n2-rag*.8,.05)>wi) return;
#else
  if(!mcHas(3)&&w[3]*exp2(1.5*dot(vec2(cos(7.2),sin(7.2)),rag))>wi) return;
#endif
  if(i<0||wi<.02) return;
#if MC_LEAN==0
  vec2 pure=vec2(w[i],j<0?0.:w[j]),slow=pure*exp2(1.5*vec2(dot(vec2(cos(float(i)*2.4),sin(float(i)*2.4)),broad_),dot(vec2(cos(float(j)*2.4),sin(float(j)*2.4)),broad_)));
#endif
  // Fallen leaves lie over the border of their ground too, ever fewer: by the shares without the torn edge, or it would cut them.
  int fell=mcFalls(i)?i:j>=0&&mcFalls(j)?j:-1; MC_P float many=fell<0?0.:smoothstep(-.35,.75,(fell==i?pure.x-pure.y:pure.y-pure.x)/max(pure.x+pure.y,.001)+(n1-.5)*1.1); if(fell>=0&&(mcLeafA[fell].x>5.5||abs(mcLeafA[fell].x-3.)<.5)) many=smoothstep(-.35,.45,(fell==i?pure.x-pure.y:pure.y-pure.x)/max(pure.x+pure.y,.001))*(.75+.25*smoothstep(-.4,.3,n1)); bool leafy=many>.02;      // kind 5: moss, whose shoots stand as bodies, Moss.h
  // How far inside its own ground a pixel is, 0 on the border, 1 where nothing else lies: single leaves thin out towards it.
  MC_P float inside=smoothstep(0.,.55,(wi-wj)/(wi+wj)); MC_P float whose=(slow.x-slow.y)/max(slow.x+slow.y,.0001);      // the same without the finest tears, -1 to 1: single stones thin out by it on both sides of the border, and none is cut
  float cover=(1.-lie.w)*(MC_LEAN==1?1.-smoothstep(.03,.06,px):1.-smoothstep(.2,.4,px));
  MC_P vec4 F=vec4(0),L=vec4(0),Fj=vec4(0),Lj=vec4(0); vec3 N1=vec3(0),Nj=vec3(0); 
  // The second one is worked out where the blend below can come to it at all: the heights of the two differ by one at most, and from afar they do not count.
  float reach=.1143+.3214*(1.-smoothstep(.02,.2,px)); bool two=MC_LEAN==0&&mcThrift.z>0&&j>=0&&wj*(1.+reach)>wi*(1.-reach);
#if MC_LEAN
  { MC_P vec4 f,v; mcUp=planes.x>.5?vec2(dot(T3,T1),dot(T3,T2)):vec2(dot(T3,planes.y>.5?A[0]:A[1]),dot(T3,A[2])); if(planes.x>.5) mcCoat(3,i,b.xy,at.xy,fit,gx.xy,gy.xy,1.,f,v); else if(planes.y>.5) mcCoat(3,i,b.xz,at.xz,mat2(1.),gx.xz,gy.xz,1.,f,v); else mcCoat(3,i,b.yz,at.yz,mat2(1.),gx.yz,gy.yz,1.,f,v);
    F=f; L=v; N1=(planes.z>.5?A[1]:planes.y>.5?A[0]:T1)*f.x+(planes.x>.5?T2:A[2])*f.y; }
#else
  int sheets=two?2:1;
#ifdef MC_GRAINS
  if(!two&&mcThrift.x>0&&mcSwept(mcLeafA[i],px)>=1.&&dot(normalize(dot(mcSlope,mcSlope)>0.?mcSlope:n),mcNear[2].xyz)>.66){ sheets=0; F.w=1.; L=vec4(mcMean[i].rgb,.9); }      // the picture of the turf has given way to its blades: nobody would see it
#endif
  int three=2+mcBlock.w;   // always 3, but the compiler cannot know, so it does not unroll the loops: see macroSkin
  float keen=smoothstep(.006,.025,px);      // where a pebble is a pixel or two a narrow strip looks like a wide one; and the second ground of a border hides under the first one's
  for(int l=0;l<three*sheets;l++){ int k=l%3; if(planes[k]<=.02) continue; vec2 g=k==0?at.xy:k==1?at.xz:at.yz,hx=k==0?gx.xy:k==1?gx.xz:gx.yz,hy=k==0?gy.xy:k==1?gy.xz:gy.yz; ivec2 c=k==0?b.xy:k==1?b.xz:b.yz; mat2 M=k==0?fit:mat2(1.,0.,0.,1.); vec3 X=k==0?T1:A[k-1],Y=k==0?T2:A[2]; vec4 f,v; mcUp=vec2(dot(T3,X),dot(T3,Y));
    mcCoat(three,l<3?i:j,c,g,M,hx,hy,l<3?keen:1.,f,v); vec3 t=planes[k]*(X*f.x+Y*f.y); f*=planes[k]; v*=planes[k]; if(l<3){ F+=f; L+=v; N1+=t; } else { Fj+=f; Lj+=v; Nj+=t; } }
#endif
  float own=1.-smoothstep(.03,.35,px); MC_P vec3 rel=clamp(L.rgb/max(mcMean[i].rgb,.02),0.,6.),base=alb; if(mcBedA[i].x>0.) rel=mcEven(rel); float dry=clamp((base.r/max(base.g,.004)-.75)*4.,0.,1.);   // a meadow over dry ground is straw, whatever the planet's leaf; fallen leaves keep most of the ground's colour
  MC_P vec3 ci=mix(base,mcOwn[i].rgb,mcMean[i].w*own*(i==4?1.-dry:i==5?.4:1.))*rel;
  MC_P vec3 cj=mix(base,mcOwn[max(j,0)].rgb,j<0?0.:mcMean[j].w*own),pi_=ci; if(two){ cj=mix(base,mcOwn[j].rgb,mcMean[j].w*own*(j==4?1.-dry:j==5?.4:1.))*(mcBedA[j].x>0.?mcEven(clamp(Lj.rgb/max(mcMean[j].rgb,.02),0.,6.)):clamp(Lj.rgb/max(mcMean[j].rgb,.02),0.,6.)); float hi=F.z/max(mcForm[i].y,.004),hj=Fj.z/max(mcForm[j].y,.004),m=smoothstep(-.16,.16,(wj-wi)/(wj+wi)*1.4+(hj-hi)*.45*(1.-smoothstep(.02,.2,px))); ci=mix(ci,cj,m); F=mix(F,Fj,m); L=mix(L,Lj,m); N1=mix(N1,Nj,m); if(m>.5){ int o=i; i=j; j=o; vec3 t=pi_; pi_=cj; cj=t; whose=-whose; } }
#if MC_LEAN
  if(j>=0){ float whole_=mix(.2,1.,inside); N1*=whole_; ci=mix(mix(ci,cj,.5),ci,.5+.5*inside); F.w=mix(1.,F.w,whole_); }      // one sheet a pixel: the relief of both sinks towards the border
#endif
  if(mcLeafA[i].x>4.5&&mcLeafA[i].x<5.5){ float bodies=MC_LEAN==1?1.-smoothstep(.0007,.0018,px):1.-smoothstep(.0016,.0032,px); ci=mix(ci,dot(ci,vec3(.3,.59,.11))*vec3(1.28,.93,.59),bodies*.35)*(1.-.2*bodies); N1*=1.-.8*bodies; F.w=mix(F.w,1.,bodies*.5); }      // near by its shoots stand as bodies (Moss.h) and this is their floor: hardly darker than the crust from afar, for where winter or a road leaves none it is all there is
  if(i>3&&i<8) L.a=mix(.6,1.,L.a);   // blades and leaves lie every way within a pixel
  alb=mix(alb,ci,cover); rough=mix(rough,L.a,cover); sky=mix(1.,F.w,cover); N1-=n*dot(N1,n); n=normalize(n-N1*cover);
#ifdef MC_GRAINS
  // Single grains, on the plane that faces them most.
  if(mcThrift.x>0&&(px<(MC_LEAN==1?.0011:.005)||leafy&&px<(MC_LEAN==1?.002:.03))){ mat3 U=mat3(mcNear[0].xyz,mcNear[1].xyz,mcNear[2].xyz); at=d*U+vec3(mcNear[0].w,mcNear[1].w,mcNear[2].w); gx=gx3*U; gy=gy3*U; whole=floor(at/8.); at-=whole*8.; b=mcNearBlock.xyz+ivec3(whole); // The plane it lies on is one of 34 round the place, the nearest to the slope: a grain is never drawn out along a hillside. The turns are whole
    // numbers, so the way from the middle of the chart keeps its hundredths of a millimetre.
    vec3 m=normalize((dot(mcSlope,mcSlope)>0.?mcSlope:seen)*U),Z=vec3(0,0,1),X=vec3(1,0,0); int ring=int(acos(clamp(m.z,-1.,1.))/.62831853+.5),side=0; if(ring>0){ side=int(floor(atan(m.y,m.x)/.78539816+.5)); float s=float(side)*.78539816,t=float(ring)*.62831853; X=vec3(-sin(s),cos(s),0.); Z=vec3(cos(s)*sin(t),sin(s)*sin(t),cos(t)); }
    vec3 Y=cross(Z,X); ivec3 xi=ivec3(round(X*8192.)),yi=ivec3(round(Y*8192.)); ivec2 far=ivec2(b.x*xi.x+b.y*xi.y+b.z*xi.z,b.x*yi.x+b.y*yi.y+b.z*yi.z); vec2 g=vec2(far&8191)/1024.+vec2(dot(at,vec3(xi)),dot(at,vec3(yi)))/8192.,over=floor(g/8.),hx=vec2(dot(gx,X),dot(gx,Y)),hy=vec2(dot(gy,X),dot(gy,Y)); g-=over*8.; ivec2 c=(far>>13)+ivec2(over)+ivec2(ring*4099,side*2053);
    mat3 R=U*mat3(X,Y,Z); vec3 S=mcMore.yzw,h=n*R,a=alb; float r=rough,l=1.,much=(MC_LEAN==1?1.-smoothstep(.0006,.0011,px):1.-smoothstep(.0025,.005,px))*cover; h.z=max(h.z,.05); h=normalize(h);
    if(leafy&&mcLeafA[fell].x>5.5) mcGreen=mix(base,mcOwn[fell].rgb,mcMean[fell].w*own); else if(leafy&&fell!=i) mcGreen=cj; bool lying=leafy&&mcLeafA[fell].x>2.5&&ring<2; float bare=mcFalls(i)&&ring<2?mcSwept(mcLeafA[i],px):0.; if(bare>0.){ vec3 soil=mix(base,mcOwn[i].rgb,mcMean[i].w*own)*.62;
      // Under grass: brown earth, here and there a green film of moss.
      if(mcLeafA[i].x>5.5){ float film=smoothstep(-.50,-.05,mcNoise(c,g,.0625,61u)*.6+mcNoise(c,g,.0078125,62u)*.4); soil=mix(dot(soil,vec3(.3,.59,.11))*vec3(1.35,.95,.55),soil*1.25,film*.85); }
      else if(mcLeafA[i].x<3.5){ mcGreen=alb; soil=dot(soil,vec3(.3,.59,.11))*vec3(1.25,.98,.62); }      // under needles: dark brown earth
      if(j>=0) soil=mix(cj,soil,smoothstep(-.1,.8,whose));      // towards the border it takes the colour of the earth beyond
      a=alb=mix(alb,soil,bare); h=normalize(mix(h,seen*R,bare*.85)); sky=mix(sky,1.,bare); n=R*h; } int under=mcLeafA[i].x<4.5||mcLeafA[i].x>5.5&&bare<=0.?i:mcBedA[1].x>0.?1:mcBedA[0].x>0.?0:i; bool bed=mcBedA[under].x>0.&&(bare>0.||abs(mcLeafA[i].x-3.)>.5); vec3 V=normalize(-d*R),L=normalize(S*R); macroMost=mcThrift.x; macroShade=mcSunny>.004?float(mcThrift.y):0.; float open_=1.;
    // What lies on it, first: only where the eye passes it by is the earth worked out.
    McLeaf metLeaf; McRod metRod; bool strewn=leafy&&(ring<2||lying)&&mcLies(mcLeafA[fell],px)>0.,flat_=false,covered=false; if(strewn){ vec4 LA=mcLeafA[fell]; LA.w*=many; flat_=LA.x<2.5||LA.x>5.5; if(flat_) metLeaf=mcMet(fell,LA,mcLeafB[fell],c,g,length(d),V); else metRod=mcMetRod(fell,LA,mcLeafB[fell],c,g,length(d),V); covered=mcLies(LA,px)>=1.&&(flat_?metLeaf.t:metRod.t)>0.; }
#ifndef MC_PLAIN     // Direct3D's compiler works half a minute on the finest skin of solid rock and turf: world.js leaves it out there, loose ground keeps its grains
    if(much>0.&&!covered&&!bed&&!(lying&&fell==i)&&mcLeafA[i].x<4.5){ vec3 a0=a,h0=h; macroSkin(i,c,g,hx,hy,1.,V,L,a,h,r,l); float k=j>=0?mix(.4,1.,inside):1.; a=mix(a0,a,k); h=normalize(mix(h0,h,k)); l=mix(1.,l,k); }      // its finest relief is worn down towards the border
#endif
    // Loose ground, and next to it: its grains lie over the border on whatever is there, one by one and ever fewer; between two kinds of it the stones go over from one mixture to the other.
    int near_=j>=0&&mcBedA[j].x>0.&&mcLeafA[j].x<4.5?j:-1; MC_P float lay=bed?near_>=0||j<0||under!=i?1.:smoothstep(-.7,.05,whose):near_>=0?smoothstep(-.7,.05,-whose):0.;
    if(much>0.&&lay>.02&&!covered){ int k=bed?under:near_; vec4 A=mcBedA[k],B=mcBedB[k],M=mcBedC[k]; vec3 of=bed?near_>=0||under!=i?a:mix(mix(alb,pi_,cover),a,smoothstep(0.,.5,whose)):mix(base,cj,cover);
      if(!bed){ float over=lay*(1.-smoothstep(1.4,3.6,A.x/px))*cover; a=mix(a,of,over); h=normalize(mix(h,normalize(n*R+vec3(0,0,.6)),over)); l=mix(l,1.,over); }      // grains too small to be seen one by one cover as much
      if(bed&&near_>=0&&under==i){ float t=smoothstep(-.7,.7,whose); A.zw=mix(mcBedA[near_].zw,A.zw,t); B.yz=mix(mcBedB[near_].yz,B.yz,t); M=mix(mcBedC[near_],M,t); } if(mcLeafA[i].x>5.5&&under!=i) B.z=max(B.z,.10)*smoothstep(.00026,.00014,px); B.z*=lay;
      mcBed(A,B,M,lay,of,c,g,px,V,L,a,h,r,open_,l); } sky*=mix(1.,open_,much); float level=max(dot(n,S),0.); n=normalize(mix(n,R*h,much));
    n=normalize(n+S*max(0.,level*(i==3?.6:.32)-dot(n,S))*much*.9);   // grains pass light on: a side turned from the star gets it from its neighbours
    alb=mix(alb,a,much); rough=mix(rough,r,much); lit=mix(1.,l,much);
#ifndef VOID     // nothing falls from trees where there is no air
    if(strewn){ h=normalize(n*R); vec4 LA=mcLeafA[fell]; LA.w*=many; if(flat_) mcLitter(metLeaf,fell,LA,mcLeafB[fell],c,g,px,length(d),V,L,alb,h,rough,sky,lit); else mcFallen(metRod,fell,LA,mcLeafB[fell],c,g,px,length(d),V,L,alb,h,rough,sky,lit); n=normalize(R*h); }
#endif
    }
#endif
  // Relief and the shadows between grains take light away as they come into sight. mcSteady holds how much, measured for every material by macro_check (tools/macro/steady.py):
  // the same ground has one mean brightness from any height.
  alb*=mix(1.,mix(mcSame(max(j,0),px),mcSame(i,px),j<0?1.:.5+.5*inside),cover);
}

)glsl";
};
} // namespace genesis::world
