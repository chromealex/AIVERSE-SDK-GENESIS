#pragma once
// A layer of the world viewer: volcanoes at work on land (planet/Fires.h), on invented planets and on the Earth.
//
//   lava       laid over the ground that is drawn: a lake in the crater, crust in plates that drift and founder; flows that run down the flank,
//              yellow where they leave the vent, red, then black with glowing cracks; what stands near takes its light. The look is Lava.h
//   fountain   some thousand clots that fly as thrown: speed from the height, gravity of the planet, cooling on the way
//   plume      steam and ash, the recorded gas of Gas.h marched by Volume.h, lit from below by the melt
//   lightning  in smoke that is nearly all ash: grains that rub and break charge each other, as over Sakurajima and Eyjafjallajokull. Bolts of some
//              hundred metres in the lower half of the column, and the smoke round them lit from inside
//   glow       every other volcano of the planet as a point of light, seen from orbit on the night side; brighter than it would be, as town lights are
//
// Only the nearest volcano is drawn whole. The worker's rule is planet::growFires().
#include "../planet/Fires.h"
#include "../planet/Lake.h"
#include "Air.h"
#include "Gas.h"
#include "GasGrow.h"
#include "Lava.h"
#include "Volume.h"
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <utility>

namespace genesis::world {

class Eruptions final : public Layer {
public:
    /// Height of the ground over the radius; NAN while it is not known.
    using Height=std::function<double(int, Vec)>;
    /// land: has this body a ground that may hold volcanoes nobody has listed.
    Eruptions(Height height, std::function<const Air*(int)> air, std::function<bool(int)> land, bool phone=false) : height_(std::move(height)), air_(std::move(air)), land_(std::move(land)), phone_(phone) {}
    const char* name() const override { return "eruptions"; }
    void earth(int body) { earth_=body; auto& h=hosts_[body]; h.asked=true; h.fires.clear(); for (const auto& e:planet::kEarthFires) h.fires.push_back(e.fire); }
    void instant(bool on) { instant_=on; }              // everything at once, for stills
    /// The place whose card is open: what is shown only as it was, is there while it is.
    void choose(std::string_view id) { chosen_=-1; for (std::size_t i=0;i<std::size(planet::kEarthFires);++i) if (planet::kEarthFires[i].id==id) chosen_=int(i); }
    const std::string& error() const { return error_; }
    /// For stills: lightning stands in the smoke, struck so many seconds ago; below 0: as it comes.
    void strike(double ago) { struck_=ago; }
    /// What the layer shows whole now, -1: nothing.
    int shown() const { return on_ ? at_ : -1; }
    /// What the camera stands on over the ground at `ground` metres: the skin of the near lake of lava, not its bed.
    double skin(int body, Vec dir, double ground) const { const auto h=on_ && body==body_ && away_<kLavaFar ? hosts_.find(body) : hosts_.end(); return h==hosts_.end() ? ground : planet::fires::skin(h->second.fires[std::size_t(at_)],dir,radius_,level_,ground); }
    /// Lava lies there, or stands in a crater: nothing grows on it and no stone lies on it. Of the nearest volcano alone, as it is drawn. changes grows when an answer may be another one.
    unsigned changes=0;
    bool covers(int body, Vec dir) const {
        if (body!=mapOf_.first || cover_.empty()) return false; const Vec d=dir-seat_.up; if (planet::dot(dir,seat_.up)<.9) return false;
        const double x=planet::dot(d,seat_.east)*radius_, y=planet::dot(d,seat_.north)*radius_; if (x*x+y*y<lake_*lake_) return true; if (!runs_) return false;
        constexpr int S=planet::FireMap::kSide; const double u=((x-frame_.x)/frame_.half*.5+.5)*S-.5, v=((y-frame_.y)/frame_.half*.5+.5)*S-.5; if (!(u>=0 && v>=0 && u<S-1 && v<S-1)) return false;
        const int i=int(u), j=int(v); const double a=u-i, b=v-j; const auto at=[&](int p, int q) { return double(cover_[std::size_t(q*S+p)]); };
        return at(i,j)*(1-a)*(1-b)+at(i+1,j)*a*(1-b)+at(i,j+1)*(1-a)*b+at(i+1,j+1)*a*b>.38*255;      // the ragged edge of the shader lies at .42, give or take
    }
    /// For stills: everything of the place is in the picture.
    bool settled() const { return on_ && !lava_.waits() && !(at_>=0 && !smoky_ && away_<kSmokeFar); }

    bool init(gfx::Device& dev) override {
        const std::string head=std::string(kPlaceGlsl)+kBlock, air=airGlsl(3), hooks="uniform highp sampler3D tex0; uniform highp sampler2D tex1; uniform highp sampler3D tex2;\n"+GasTape::glsl("tex2")+airGlsl(3)+kSmokeBlock+kSmoke;
        const std::string lava=head+kLensGlsl+"in vec2 vUv; layout(location=0) out vec4 o;\nuniform highp sampler2D tex0,tex1,tex2;\n"+air+planet::kLakeGlsl+kLavaGlsl+kGround;
        const std::string heat="vec3 lavaLight(float k){ float x=clamp((k-680.)/770.,0.,1.); return vec3(1.,.055+.36*x*x,.003+.10*x*x*x*x)*exp(-9000.*(1./max(k,300.)-1./1450.))*smoothstep(560.,760.,k); }\n";
        const auto pipe=[&](gfx::PipelineHandle& out, const std::string& v, const std::string& f, int textures, gfx::BlendMode blend, bool depth, const char* label) {
            gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.textureSlots=textures; s.uniformSlots=3; s.label=label;
            const auto h=dev.createShader(s); if (!h.valid()) { error_=std::string(label)+": "+std::string(dev.lastError()); return false; } shaders_.push_back(h);
            gfx::PipelineDesc p; p.shader=h; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.blend=blend; p.depthTest=depth; p.depthWrite=false; p.label=label;
            out=dev.createPipeline(p); if (!out.valid()) error_=std::string(label)+": "+std::string(dev.lastError()); return out.valid(); };
        ok_=noise_.init(dev,64) && march_.init(dev,hooks,2+CloudAir::kTextures,true) &&
            lava_.init(dev,"lava on the ground",{lava,3+CloudAir::kTextures,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true,false,true}) &&
            place_.init(dev,"smoke of a volcano",{std::string(kPlaceGlsl)+kPutBlock+kLensGlsl+VolumePass::kAtGlsl+air+kPut,3+CloudAir::kTextures,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true}) &&
            pipe(clots_,head+heat+kClotAt,head+kLensGlsl+kClot,1,gfx::BlendMode::Premultiplied,true,"fountain of lava") && pipe(bolt_,head+kBoltBlock+kLensGlsl+kBoltAt,head+kLensGlsl+kBolt,1,gfx::BlendMode::Premultiplied,true,"lightning in smoke") && pipe(glow_,head+kGlowBlock+kLensGlsl+kGlowAt,kGlow,1,gfx::BlendMode::Premultiplied,false,"glow of volcanoes");
        if (!ok_ && error_.empty()) error_="eruptions: "+noise_.error()+march_.error()+place_.error()+lava_.error();
        return ok_;
    }
    void wants(std::vector<Want>& list) override {
        if (body_<0) return; auto& h=hosts_[body_];
        if (!h.asked) { list.push_back({body_,planet::fires::list(),1}); return; }
        if (body_!=earth_ && !(part_==h.part)) list.push_back({body_,part_,1});
        if (at_<0) return;
        if (mapOf_!=std::pair{body_,at_}) list.push_back({body_,body_==earth_ ? planet::fires::holds(h.fires[std::size_t(at_)],radius_) : planet::fires::map(h.fires[std::size_t(at_)]),.9});
        if (h.fires[std::size_t(at_)].plume>0 && !tape_.ready()) list.push_back({body_,kGasTape,.8});
    }
    void give(gfx::Device& dev, int body, const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) override {
        using namespace planet; if (t==kGasTape) { tape_.take(dev,bytes,size); return; }
        if (t==fires::list()) { hosts_[body].asked=true; join(body,bytes,size); return; }
        if (t.level==fires::kLevel && t.y==fires::kNear) { hosts_[body].part=t; join(body,bytes,size); return; }
        const auto i=hosts_.find(body); if (i==hosts_.end()) return; int which=-1; for (std::size_t k=0;k<i->second.fires.size();++k) if ((body==earth_ ? fires::holds(i->second.fires[k],radius_) : fires::map(i->second.fires[k]))==t) which=int(k); if (which<0) return;
        drop(dev,map_); mapOf_={body,which}; frame_={}; cover_.clear(); ++changes; if (size!=sizeof(Fire)+sizeof(FireMap)+FireMap::kBytes) return;
        std::memcpy(&frame_,bytes+sizeof(Fire),sizeof frame_); gfx::TextureDesc d; d.width=FireMap::kSide; d.height=2*FireMap::kSide; d.format=gfx::PixelFormat::RGBA8; d.data=bytes+sizeof(Fire)+sizeof(FireMap); d.label="lava on the ground"; map_=dev.createTexture(d);
        const auto& q=i->second.fires[std::size_t(which)]; seat_=fires::seat(q); lake_=q.lake*1.1; runs_=q.runs>0; const auto* p=bytes+sizeof(Fire)+sizeof(FireMap); cover_.resize(FireMap::kBytes/8); for (std::size_t k=0;k<cover_.size();++k) cover_[k]=p[k*4];
    }
    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) { if (f.altitude>f.radius*12 || !land_(f.body)) return; body_=f.body; at_=-1; fresh_=true; }
        on_=smoky_=false; if (!ok_) return; if (f.altitude<3e5) part_=planet::fires::near(f.eye); else if (const auto h=hosts_.find(body_); h!=hosts_.end()) part_=h->second.part;
        const auto host=hosts_.find(body_); if (host==hosts_.end() || host->second.fires.empty()) return; const auto& all=host->second.fires; radius_=f.radius;
        int best=-1; double close=kFar; for (std::size_t i=0;i<all.size();++i) { if (all[i].past && int(i)!=chosen_) continue; if (const double r=planet::length(planet::direction(all[i].lat,all[i].lon)*(f.radius+std::max(all[i].level,0.f))-f.eye); r<close) { close=r; best=int(i); } }
        if (best!=at_ || of_!=body_) { at_=best; of_=body_; fresh_=true; } if (at_<0) return;
        const auto& q=all[std::size_t(at_)]; const auto s=planet::fires::seat(q); double level=q.level; if (level<=planet::kAsk) { level=height_(body_,s.up); if (std::isnan(level)) return; level+=.4; }
        // The mouth of the flow stands on the triangles that are drawn.
        double vent=height_(body_,planet::normalize(s.up+s.east*(q.east/f.radius)+s.north*(q.north/f.radius))); vent=std::isnan(vent) ? 0 : vent-level; const Vec to=f.eye-s.up*(f.radius+level); close=planet::length(to); const Lens l=Lens::of(f);
        const auto turned=[&](Vec v, double w) { const auto k=f.toSceneAxis(v); return float4{k.x,k.y,k.z,float(w)}; }; const auto part=[](double v) { return float(v-512*std::floor(v/512)); }; auto& u=u_;
        std::copy(l.wide,l.wide+4,u.lens); std::copy(l.clip,l.clip+4,u.clip); u.x=turned(l.x,0); u.y=turned(l.y,0); u.z=turned(l.z,0); const double e=planet::dot(to,s.east), n=planet::dot(to,s.north), t=std::fmod(f.seconds,3600.), a=q.seed%628*.01, own=q.lake>0 ? q.lake*.42 : 0;
        u.east=turned(s.east,q.lake); u.north=turned(s.north,q.mouth); u.up=turned(s.up,f.radius+level); u.eye={float(e),float(n),float(planet::dot(to,s.up)),float(t)}; u.fine={part(e),part(n),float(2*l.wide[1]/f.height),phone_ ? 1.f : 0.f};
        const bool laid=mapOf_==std::pair{body_,at_} && map_.valid(); u.map={frame_.x,frame_.y,frame_.half,laid && q.runs>0 ? 1.f : 0.f}; u.vent={q.east,q.north,float(vent),q.spatter}; u.burn={q.fountain,float(std::max(laid ? frame_.top-level : 0.,q.mouth*.2)),q.beat,float(q.seed%997)};
        u.sun=f.sun.x*f.sun.x+f.sun.y*f.sun.y+f.sun.z*f.sun.z>0 ? float4{f.sun.x,f.sun.y,f.sun.z,float(gravity(f.radius))} : float4{0,1,0,9.8f}; u.more={float(own*std::cos(a)),float(own*std::sin(a)),.12f,float(std::clamp((kFar-close)/(kFar*.3),0.,1.))};
        away_=close; level_=level; on_=true; lava_.ready(dev);
        const Air* air=air_(body_); const double kept=hold ? hold(body_) : 1; if (q.plume<=0 || kept<=0 || !air || !air->sheets || close>kSmokeFar) { fresh_=true; return; }
        if (!noise_.step(dev,instant_ ? 1<<20 : 6) || !march_.ready(dev) || !place_.ready(dev) || !tape_.ready()) return;
        SmokeBlock v{}; const float lee=q.fountain*.25f; v.at={u.eye.x-u.more.x*.5f-lee,u.eye.y-u.more.y*.5f-lee*.45f,u.eye.z,float(t)};      // down the wind of the fountain, which it would hide
        v.east=pack(s.east,q.wide); v.north=pack(s.north,q.plume); v.up=pack(s.up,5+q.plume*.004); v.sun=pack(planet::normalize(f.toBodyAxis(f.sun)),.38+.3*(q.seed%7)/7.); v.eye=pack(f.eye,q.ash); v.heat={q.lake>0 ? q.lake : 6.f,q.fountain,q.beat,u.burn.w}; v.thin={float(kept),0,0,0};
        VolumePass::Shot shot; shot.lens=l; shot.move=fresh_ ? Vec{} : f.eye-was_; shot.reset=fresh_; const double small=phone_ ? 3 : 2; shot.width=std::max(2,int(f.width/small)); shot.height=std::max(2,int(f.height/small)); shot.steps=phone_ ? 30 : 64;
        for (int i=instant_ ? 12 : 1;i>0;--i) { smoky_=march_.draw(dev,noise_,shot,[&] { dev.setTexture(1,f.groundDepth); dev.setTexture(2,tape_.texture()); air->bind(dev,3); dev.setUniforms(1,&v,sizeof v); }); shot.move={}; shot.reset=false; }
        was_=f.eye; fresh_=false; if (kept>.5) charge(q,v,f.seconds); else flash_={0,0,0,0};
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || !ok_) return; const Air* air=air_(body_); if (!air || !air->sheets) return;
        if (on_) {
            const auto& q=hosts_[body_].fires[std::size_t(at_)];
            if (away_<kLavaFar && lava_.ready(dev)) { lava_.use(dev); dev.setTexture(0,f.groundDepth); dev.setTexture(1,map_.valid() ? map_ : f.groundSheet); dev.setTexture(2,f.groundSheet); air->bind(dev,3); dev.setUniforms(0,&u_,sizeof u_); dev.draw(3); }
            if (away_<kClotFar && q.fountain+q.spatter>0) { dev.setPipeline(clots_); dev.setUniforms(0,&u_,sizeof u_); dev.draw(std::uint32_t(phone_ ? 1200 : 7200)*6); }
        }
        glows(dev,f);
        if (on_ && smoky_) {
            const Lens l=Lens::of(f); const auto turned=[&](Vec v) { const auto q=f.toSceneAxis(v); return float4{q.x,q.y,q.z,0}; };
            struct { float lens[4]; float4 x, y, z; float clip[4]; float4 lit, shine; } v{}; std::copy(l.wide,l.wide+4,v.lens); std::copy(l.clip,l.clip+4,v.clip); v.x=turned(l.x); v.y=turned(l.y); v.z=turned(l.z);
            if (flash_.w>0) { const auto axis=[](const float4& a,const float4& b,const float4& c,float x,float y,float z) { return float4{a.x*x+b.x*y+c.x*z,a.y*x+b.y*y+c.y*z,a.z*x+b.z*y+c.z*z,0}; }; v.lit=axis(u_.east,u_.north,u_.up,flash_.x-charge_.at.x,flash_.y-charge_.at.y,flash_.z-charge_.at.z); v.lit.w=charge_.bolt.y*.8f; v.shine={flash_.w,0,0,0}; }
            place_.use(dev); dev.setTexture(0,march_.color()); dev.setTexture(1,march_.far()); dev.setTexture(2,f.groundDepth); air->bind(dev,3); dev.setUniforms(0,&v,sizeof v); dev.draw(3);
            if (flash_.w>0) { dev.setPipeline(bolt_); dev.setUniforms(0,&u_,sizeof u_); dev.setUniforms(1,&charge_,sizeof charge_); dev.draw(kBoltParts*6); }
        }
    }
    int host() const override { return body_; }
    void rest(gfx::Device& dev, int body) override { if (mapOf_.first==body) { drop(dev,map_); mapOf_={-1,-1}; cover_.clear(); ++changes; } if (body_==body) { body_=-1; at_=-1; on_=smoky_=false; } }
    void shutdown(gfx::Device& dev) override {
        noise_.shutdown(dev); tape_.shutdown(dev); march_.shutdown(dev); place_.shutdown(dev); lava_.shutdown(dev); drop(dev,map_); mapOf_={-1,-1}; cover_.clear(); ++changes; for (auto* p:{&clots_,&glow_,&bolt_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto s:shaders_) dev.destroyShader(s); shaders_.clear(); ok_=on_=smoky_=false;
    }
    /// Gravity of the body under the eye, m/s2; the fountains fall by it.
    std::function<double(int)> pull;
    /// How far the air of a body keeps smoke together, 0..1 (planet::Fumes::holds): without air there is no plume and no lightning in it. Not set: as on the Earth.
    std::function<double(int)> hold;
    /// Where the lava lies that is drawn now, for what rises from it (Fumes.h); fire: null when there is none. level: of the lake over the radius, m; vent: of the mouth of the flow over that.
    struct Lava { const planet::Fire* fire=nullptr; planet::fires::Seat seat; double level=0, vent=0, away=0; planet::FireMap frame; gfx::TextureHandle map; };
    Lava lava(int body) const {
        const auto h=hosts_.find(body); if (!on_ || body!=body_ || h==hosts_.end() || at_<0) return {}; const auto& q=h->second.fires[std::size_t(at_)];
        Lava l; l.fire=&q; l.seat=planet::fires::seat(q); l.level=level_; l.vent=u_.vent.z; l.away=away_; l.frame=frame_; if (q.runs>0 && mapOf_==std::pair{body_,at_}) l.map=map_; return l;
    }

private:
    static constexpr double kFar=planet::fires::kReach, kSmokeFar=9e4, kLavaFar=6e4, kClotFar=1.2e4;
    static constexpr int kGlows=planet::fires::kMost;
    struct Host { std::vector<planet::Fire> fires; bool asked=false; planet::Tile part{0,0,0,0}; };
    void join(int body, const std::uint8_t* bytes, std::size_t size) { auto& to=hosts_[body].fires; for (std::size_t i=0;i+sizeof(planet::Fire)<=size;i+=sizeof(planet::Fire)) { planet::Fire f; std::memcpy(&f,bytes+i,sizeof f); if (std::none_of(to.begin(),to.end(),[&](const auto& q) { return q.square==f.square; })) to.push_back(f); } }
    struct Block { float lens[4]; float4 x, y, z; float clip[4]; float4 east, north, up, eye, fine, map, vent, burn, sun, more; };
    /// at: the eye from the mouth, as in SmokeBlock; bolt: how high its middle hangs, half its length, luck, light 0..1; side: of its middle from the mouth, and its lean.
    struct Charge { float4 at, bolt, side; };
    struct SmokeBlock { float4 at, east, north, up, sun, eye, heat, thin; };
    double gravity(double) const { return pull ? std::max(pull(body_),.3) : 9.8; }
    Height height_; std::function<const Air*(int)> air_; std::function<bool(int)> land_; bool phone_, instant_=false, ok_=false, on_=false, smoky_=false, fresh_=true;
    std::map<int,Host> hosts_; int earth_=-2, body_=-1, of_=-1, at_=-1, chosen_=-1; double radius_=1, away_=0, level_=0; std::pair<int,int> mapOf_{-1,-1}; planet::FireMap frame_; gfx::TextureHandle map_; planet::fires::Seat seat_{}; double lake_=0; bool runs_=false; std::vector<std::uint8_t> cover_;
    Noise noise_; GasTape tape_; VolumePass march_; Program place_, lava_; gfx::PipelineHandle clots_, glow_, bolt_; std::vector<gfx::ShaderHandle> shaders_; Block u_{}; Vec was_{}; planet::Tile part_{0,0,0,0}; std::string error_;
    Charge charge_{}; float4 flash_{0,0,0,0}; double struck_=-1;

    /// Lightning is a matter of the clock alone: every kTurn seconds holds one stroke or none, of three flashes in a third of a second.
    void charge(const planet::Fire& q, const SmokeBlock& v, double seconds) {
        constexpr double kTurn=1.7; flash_={0,0,0,0}; const double strong=std::clamp((q.ash-.76)/.12,0.,1.); if (strong<=0) return;
        const double turn=std::floor(seconds/kTurn); std::uint32_t r=std::uint32_t(std::int64_t(turn))*2654435761u^q.seed*0x9E3779B1u; r^=r>>15; r*=0x85EBCA77u; r^=r>>13; const auto roll=[&] { return planet::fires::dice(r)/65535.; };
        const double come=roll(), when=roll()*(kTurn-.5), ago=struck_>=0 ? struck_ : seconds-turn*kTurn-when; if (struck_<0 && (come>strong*.6 || ago<0 || ago>.45)) return;
        double light=0; for (double t:{0.,.09+.05*roll(),.21+.06*roll()}) if (ago>=t) light+=std::exp(-(ago-t)/.035); light=std::min(light,1.); if (light<.01) return;
        // On the side of the column that is seen: a bolt deep inside is only a glow.
        const double H=q.plume, z=H*(.10+.38*roll()), W=q.wide+.17*z, h=std::pow(z/H,1.4)*v.sun.w*H, look=std::atan2(v.at.y-h*.45,v.at.x-h)+(roll()-.5)*1.5, off=W*(.75+.35*roll());
        charge_.at=v.at; charge_.side={float(h+std::cos(look)*off),float(h*.45+std::sin(look)*off),float((roll()-.5)*2.2),0}; charge_.bolt={float(z),float(std::clamp(W*(.8+.9*roll()),60.,900.)),float(r%977u),float(light)};
        flash_={charge_.side.x,charge_.side.y,float(z),float(light)};
    }

    /// Points of light: those that are up to the horizon and on the dark side; the near one as a halo in the air over its crater.
    void glows(gfx::Device& dev, const Frame& f) {
        const auto host=hosts_.find(body_); if (host==hosts_.end() || host->second.fires.empty()) return;
        Block b{}; float4 lights[kGlows]{}; const Lens l=Lens::of(f); const auto turned=[&](Vec q, double w) { const auto k=f.toSceneAxis(q); return float4{k.x,k.y,k.z,float(w)}; };
        std::copy(l.wide,l.wide+4,b.lens); std::copy(l.clip,l.clip+4,b.clip); b.x=turned(l.x,0); b.y=turned(l.y,0); b.z=turned(l.z,0); b.fine={0,0,float(2*l.wide[1]/f.height),0}; const Vec sun=planet::normalize(f.toBodyAxis(f.sun)); int n=0;
        for (std::size_t i=0;i<host->second.fires.size() && n<kGlows;++i) {
            const auto& q=host->second.fires[i]; if (q.past && int(i)!=chosen_) continue; const Vec up=planet::direction(q.lat,q.lon); const bool near=int(i)==at_ && on_; const double level=near ? u_.up.w-f.radius : q.level>planet::kAsk ? q.level : 1500., over=near ? 60+q.fountain*.4 : 400; const Vec p=up*(f.radius+level+over)-f.eye; const double r=planet::length(p);
            if (planet::dot(p,up)>r*.02) continue;       // under the horizon
            const double dark=std::clamp((.06-planet::dot(up,sun))/.16,0.,1.), hot=(q.lake>0 ? 3.1416*q.lake*q.lake*.10 : 0.)+q.fountain*q.fountain*.05+q.runs*9; const double power=hot*(.05+.95*dark*dark)*(near ? std::clamp((away_-3000)/2e4,0.,1.) : 1.);
            if (power<=0) continue; lights[n++]=turned(p,power);
        }
        if (!n) return; dev.setPipeline(glow_); dev.setTexture(0,f.groundDepth); dev.setUniforms(0,&b,sizeof b); dev.setUniforms(1,lights,sizeof lights); dev.draw(std::uint32_t(n)*6);
    }

    // Scene axes, metres from the eye. fEast.w lake; fNorth.w crater; fUp.w level of the melt from the middle of the planet; fEye: the eye from the middle of
    // the lake, east, north, up, and seconds; fFine: the first two modulo 512, a pixel at a metre, a phone; fMap: middle, half, there; fVent: the vent, spatter;
    // fBurn: fountain, top of the rim over the melt, beat, luck; fSun.w: gravity; fMore: where the fountain stands, the wind, how much is shown.
    // A browser draws nothing at all with a block that is larger than what it was given, and says so only in its console: what one program alone reads stands in a block of its own.
    static_assert(sizeof(Block)==15*16);
    static constexpr const char* kGlowBlock="layout(std140) uniform U1 { vec4 gAt[48]; };\n"; static_assert(kGlows==48);
    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,fEast,fNorth,fUp,fEye,fFine,fMap,fVent,fBurn,fSun,fMore; };\n"
        "float fireBeat(float t){ if(fBurn.z>0.) return exp(-mod(t+fBurn.w,fBurn.z)*.33); return .62+.20*sin(t*.31+fBurn.w)+.12*sin(t*.83+fBurn.w*2.)+.06*sin(t*2.3); }\n";
    static constexpr const char* kGround=R"(
float back(ivec2 i){ return 1.-texelFetch(tex0,clamp(i,ivec2(0),textureSize(tex0,0)-1),0).r; }
float metres(ivec2 i,out vec3 p){ vec2 z=vec2(textureSize(tex0,0)); vec3 d=lensRay((vec2(i)+.5)/z); float t=lensFar(back(i),lensAlong(d)); p=d*t; return t; }
// The ground is drawn half as fine: between its points the inverse of the way runs straight on a plane.
float meets(vec3 d,out vec3 n){ vec2 z=vec2(textureSize(tex0,0)), g=vUv*z-.5, f=fract(g); ivec2 b=ivec2(floor(g)); vec3 p0,p1,p2,p3; vec4 t=vec4(metres(b,p0),metres(b+ivec2(1,0),p1),metres(b+ivec2(0,1),p2),metres(b+ivec2(1,1),p3));
  vec3 a=p1-p0, c=p2-p0; float far=max(max(t.x,t.y),max(t.z,t.w)), near=min(min(t.x,t.y),min(t.z,t.w)); n=normalize(cross(a,c)); if(dot(n,d)>0.) n=-n;
  if(far>near*1.3||far>1e29){ ivec2 k=ivec2(step(.5,f)); n=fUp.xyz; return k.y==0?(k.x==0?t.x:t.y):(k.x==0?t.z:t.w); }
  vec4 k=1./t; return 1./mix(mix(k.x,k.y,f.x),mix(k.z,k.w,f.x),f.y); }
// Which way the melt runs, from the lower half of the map; by hand, since a card's own mixing goes in steps of a 256th of a point.
vec2 wayOf(ivec2 i){ return texelFetch(tex1,clamp(i,ivec2(0),ivec2(319))+ivec2(0,320),0).rg*2.-1.; }
vec2 ways(vec2 u){ vec2 g=u*320.-.5, b=floor(g), f=g-b; f=f*f*(3.-2.*f); ivec2 i=ivec2(b); vec2 w=mix(mix(wayOf(i),wayOf(i+ivec2(1,0)),f.x),mix(wayOf(i+ivec2(0,1)),wayOf(i+ivec2(1,1)),f.x),f.y); return w/max(length(w),.35); }
// Dark skin that rides on the open melt, drawn out along its way: in squares of three points, each with a way of its own, one passing into the next.
float rafts(vec2 u,float cell,float gone,float foot){ vec2 g=u*320./3.-.5, b=floor(g), f=g-b; f=f*f*(3.-2.*f); float sum=0.; for(int k=0;k<4;k++){ ivec2 i=ivec2(k&1,k>>1), t=ivec2(b)+i; vec2 w=wayOf(t*3+1); w=w/max(length(w),.05); vec2 p=(g-b-vec2(i))*3.*cell, q=vec2(dot(p,w)-gone,dot(p,vec2(-w.y,w.x)))+vec2(h2(t,5u)&0xffffu,h2(t,6u)&0xffffu)*.01;
  float n=fine(q*vec2(.055,.16),78u)*.55+fine(q*vec2(.17,.5),79u)*.29+.16*(foot<1.?fine(q*vec2(.9,2.2),80u):.5); sum+=n*(i.x==1?f.x:1.-f.x)*(i.y==1?f.y:1.-f.y); } return clamp((sum-.5)*1.7+.5,0.,1.); }
// Folds of the crust: its slope along east and north, and how deep a place lies in it.
vec3 folds(vec2 q,float foot,float age){ if(foot>.6) return vec3(0.); float k=max(foot*1.2,.0015), h=lavaLift(q,foot,age); vec2 s=vec2(lavaLift(q+vec2(k,0.),foot,age)-h,lavaLift(q+vec2(0.,k),foot,age)-h)/k; return vec3(s*smoothstep(.6,.2,foot),h); }
vec3 crust(Lava m,vec3 d,vec3 n,vec3 v,float dark,vec3 sun,vec3 sky){ float up=max(dot(v,fSun.xyz),0.)*smoothstep(-.05,.1,dot(n,fSun.xyz)); vec3 h=normalize(fSun.xyz-d); float nh=max(dot(v,h),0.), r=.06, x=nh*nh*(r-1.)+1., s=up>0.?r/(3.1416*x*x)*(.045+.955*pow(1.-max(dot(-d,h),0.),5.))*.22:0.;
  return (m.skin*up+vec3(s)*step(1e-4,up))*sun*.3183*dark+m.skin*sky*.3183*(.35+.65*dark)+m.glow*2.6*mix(1.,.6+.4*dark,.5); }
void main(){ vec3 d=lensRay(vUv), n, A, T; float along=lensAlong(d), g=meets(d,n), t=g, R=fEast.w, Rf=fUp.w, time=fEye.w, burst=fireBeat(time); vec3 E=fEast.xyz*fEye.x+fNorth.xyz*fEye.y+fUp.xyz*fEye.z; vec2 ray=vec2(dot(d,fEast.xyz),dot(d,fNorth.xyz)); vec4 c=vec4(0.); float hit=1e30;
  // The level of the melt is a ball; close by the ray is walked down through the crust.
  float lit=0.; if(R>0.){ float B=dot(E,d)+Rf*dot(fUp.xyz,d), C=2.*Rf*fEye.z+dot(E,E), D=B*B-C; if(C>0.&&B<0.&&D>0.){ float s=C/(-B+sqrt(D)); vec2 p=fEye.xy+ray*s; if(s<g*1.004+.5&&dot(p,p)<R*R*3.){ float down=max(-dot(d,fUp.xyz),.03), foot=fFine.z*s/max(down,.12); float e=lakeShore(p,R,false,foot);
      if(e>-foot){ vec2 q=fFine.xy+ray*s, run=vec2(cos(fBurn.w),sin(fBurn.w))*time*.35;
        // Plates drift away from where the melt wells up and are swallowed at the far wall; where a fountain falls the skin never closes.
        float r=length(p-fMore.xy), old=fine((p-run)/(R*.45)+fBurn.w,61u)*.7+fine((p-run)/(R*.13),62u)*.3, age=8.+900.*old*old*old, boil=fBurn.x>0.?fBurn.x*.16+4.:0., stir=.30+.6*exp(-max(e,0.)/9.); if(boil>0.) age=min(age,2.+r*r/(boil*boil)*30.);
        if(foot<.05&&fEye.z>.05){ float top=.17, k0=max(s*(1.-top/fEye.z),.02), k1=s*(1.+.42/fEye.z), was=k0; for(int i=1;i<=24;i++){ float k=mix(k0,k1,float(i)/24.); float y=fEye.z+dot(d,fUp.xyz)*k; if(y<lavaLift(fFine.xy+ray*k-run,foot,age)){ s=mix(was,k,.5); break; } was=k; s=k; } p=fEye.xy+ray*s; q=fFine.xy+ray*s; }
        Lava m=lavaAt(p-run,q-run,foot,age,stir); vec3 w=folds(q-run,foot,age), v=normalize(fUp.xyz-fEast.xyz*w.x-fNorth.xyz*w.y); float dark=foot<.6?clamp(1.+w.z*2.6,.25,1.):1.;
        m.glow+=vec3(1.,.30,.05)*(.9*exp(-max(e,0.)/(1.2+foot))*smoothstep(.35,.7,fine(p/14.+time*.05,63u))+(boil>0.?.9*burst*exp(-r*r/(boil*boil)):0.));
        vec3 a=E+d*s+fUp.xyz*Rf; float mu=dot(normalize(a),fSun.xyz); c=vec4(crust(m,d,fUp.xyz,v,dark,airSunAt(Rf,mu)*smoothstep(-.02,.03,mu),airSky(mu)),1.)*smoothstep(-foot,foot*.3+.05,e); hit=s; } } } }
  if(c.a<.995&&g<1e29){ vec3 P=E+d*g; vec2 p=fEye.xy+ray*g; float z=dot(P,fUp.xyz)+dot(p,p)*.5/Rf, foot=fFine.z*g/max(-dot(d,n),.15), mu=dot(normalize(P+fUp.xyz*Rf),fSun.xyz); vec4 f=vec4(0.);
    vec3 E1=vec3(0.);      // the light that falls on this place from what glows, as if it were white
    if(fMap.w>0.){ vec2 u=(p-fMap.xy)/fMap.z*.5+.5; vec2 in_=min(u,1.-u); if(min(in_.x,in_.y)>.004){ vec2 px=vec2(1./320.); float cell=fMap.z/160., warp=smoothstep(cell*1.5,cell*.3,foot);
        vec2 w=(vec2(fine(p/(cell*1.3),71u),fine(p/(cell*1.3),72u))-.5)*1.5*warp+(vec2(fine(p/(cell*.31),73u),fine(p/(cell*.31),74u))-.5)*.5*warp; float lod=0.; vec4 m=texture(tex1,vec2(u.x+w.x*px.x,min((u.y+w.y*px.y)*.5,.4985))); E1+=vec3(1.,.27,.05)*m.a*m.a*2.;
        float grain=foot<3.?(lavaFine(fFine.xy+ray*g,8.,75u)-.5)*.16+(lavaFine(fFine.xy+ray*g,2.,76u)-.5)*.09:0., lies=m.r+grain-.42, cover=smoothstep(-.02-min(foot/cell,1.1)*.35,.02+min(foot/cell,1.1)*.35,lies);
        if(cover>0.){ vec2 way=ways(u);
          // An open channel in the middle, banks that have set on both sides; farther down the skin closes over it.
          float core=smoothstep(.30,.86,m.b+grain*.5)*smoothstep(.0,.35,lies+.10), far=m.g, open_=core*exp(-far*3.4), age=mix(26000.,14.,pow(open_,.55))*(1.+5.*far*far), stir=clamp(.16+.75*core*(1.-far*.8),0.,1.); vec2 q=fFine.xy+ray*g; Lava L;
          // The crust has set: its plates and cracks lie where they lie. Only the open melt moves, with the rafts on it. Its cracks do not shine through the rafts: they would stand still under them. Two pictures of the crust that slid and passed into each other were other cracks every 0.7 s.
          L=lavaAt(p*4.,q*4.,foot*4.,age,stir);
          // Where it runs open: melt from bank to bank, rafts of dark skin on it that ride along, more of them with every hundred metres.
          float open2=smoothstep(.42,.80,core+(fine(p/(cell*.5),77u)-.5)*.35)*smoothstep(.85,.15,far); if(open2>0.){ 
            float raft=rafts(u,cell,3.*time,foot), bare=smoothstep(.36+.30*far,.20+.30*far,raft-.30*open2+.12), K=1400.-430.*far-150.*raft; L.glow=mix(L.glow,lavaLight(K)*(.12+.88*bare),open2); }
          vec3 b=folds(q,foot,max(age,300.)), v=n; if(foot<.6){ vec3 e1=normalize(fEast.xyz-n*dot(fEast.xyz,n)), e2=cross(n,e1); if(dot(e2,fNorth.xyz)<0.) e2=-e2; v=normalize(n-e1*b.x*1.4-e2*b.y*1.4); } float dark=foot<.6?clamp(1.+b.z*2.6,.25,1.):1.;
          float rim=smoothstep(.0,.10,lies)*smoothstep(.34,.14,lies); L.skin*=1.-.25*rim; f=vec4(crust(L,d,n,v,dark,airSunAt(Rf,mu)*smoothstep(-.02,.03,mu),airSky(mu)),1.)*cover; } } }
    // The lake lights the walls it sees, the fountain what lies round it; over the rim only as much of it as stands higher.
    if(R>0.){ vec3 l=fEast.xyz*(-p.x)+fNorth.xyz*(-p.y)-fUp.xyz*z; float s2=dot(l,l)+R*R*.4, in_=smoothstep(fNorth.w*1.35,fNorth.w*.9,length(p))*smoothstep(fBurn.y+15.,fBurn.y-25.,z); l=normalize(l); E1+=vec3(1.,.27,.05)*.85*R*R/s2*max(dot(n,l)+.12,0.)*max(-dot(l,fUp.xyz)+.25,0.)*in_; }
    float H=fBurn.x*burst; if(H>1.){ vec3 l=fEast.xyz*(fMore.x-p.x)+fNorth.xyz*(fMore.y-p.y)+fUp.xyz*(H*.45-z); float s2=dot(l,l), out_=smoothstep(fNorth.w*.8,fNorth.w*1.3,length(p)), seen_=mix(1.,R>0.?clamp((H-fBurn.y)/H,0.,1.)+.10:1.,out_); E1+=vec3(1.,.30,.06)*1.3*H*H*.5/(s2+H*H*.08)*max(dot(n,normalize(l))*.9+.1,0.)*seen_; }
    if(fVent.w>0.){ vec3 l=fEast.xyz*(fVent.x-p.x)+fNorth.xyz*(fVent.y-p.y)+fUp.xyz*(fVent.z+fVent.w*.6-z); E1+=vec3(1.,.30,.06)*1.2*fVent.w*fVent.w/(dot(l,l)+fVent.w*fVent.w*.2)*max(dot(n,normalize(l))*.9+.1,0.); }
    vec3 rock=clamp(texture(tex2,vUv).rgb,0.,.6); f+=vec4(E1*mix(2.5,.6,smoothstep(-.05,.15,mu))*rock*(1.-f.a),0.);      // an eye used to the dark sees more of it than the scene's exposure gives
    c+=f*(1.-c.a); if(hit>1e29) hit=g; }
  c*=fMore.w; if(c.a<.002&&max(c.r,c.g)<.0006) discard; airThrough(d,hit,A,T); gl_FragDepth=lensDepth(hit*(1.-4e-3)-.01,along); o=vec4(rtsEncodeScene(c.rgb*T+A*c.a),c.a); }
)";

    // A clot: where it is after so many seconds, drawn as long as it flies in a thirtieth of one.
    static constexpr const char* kClotAt=R"(
out vec2 vQ; out vec3 vC; out float vT, vA;
uint hs(uint a,uint b){ uint h=a*0x9E3779B1u^b*0x85EBCA77u; h^=h>>15; h*=0xC2B2AE3Du; h^=h>>13; return h*0x27D4EB2Fu^(h>>16); }
float rnd(uint a,uint b){ return float(hs(a,b)>>8)/16777216.; }
void main(){ int i=gl_VertexID/6, k=gl_VertexID%6; uint id=uint(i); vQ=vec2(k==1||k==2||k==4?1.:-1.,k==2||k==4||k==5?1.:-1.); vC=vec3(0.); vT=1.; vA=0.; gl_Position=vec4(2.,2.,0.,1.);
  bool side=i%6==5&&fVent.w>0.||fBurn.x<=0.; float H=side?fVent.w:fBurn.x; if(H<=0.) return; vec3 base=side?vec3(fVent.xyz):vec3(fMore.xy,0.); float g=fSun.w, T=2.*sqrt(2.*H/g)*1.05, c=fEye.w/T+rnd(id,1u), t=fract(c)*T; uint n=id*131u+uint(floor(c)); float then=fEye.w-t;
  float beat=side?.7+.3*sin(then*1.7+fBurn.w):fireBeat(then), r=rnd(n,2u), top=H*beat*(.10+.90*pow(r,.6)); if(beat<.06) return; float v0=sqrt(2.*g*top), lean=(rnd(n,3u)+rnd(n,4u)-1.)*.5*(.30+.5*(1.-r)), turn=6.2832*rnd(n,5u);
  vec3 dir=vec3(cos(turn)*sin(lean),sin(turn)*sin(lean),cos(lean)), v=dir*v0-vec3(0.,0.,g*t), at=dir*v0*t-vec3(0.,0.,.5*g*t*t)+vec3(1.,.4,0.)*fMore.z*t*t*.5+vec3(rnd(n,6u)-.5,rnd(n,7u)-.5,0.)*H*.05; if(at.z<(side?-H*.7:-1.)) return;
  float big=rnd(n,8u), s=clamp(H*.0055,.08,.8)*(.22+1.9*big*big*big*big); at+=base-fEye.xyz; vec3 P=fEast.xyz*at.x+fNorth.xyz*at.y+fUp.xyz*at.z, V=fEast.xyz*v.x+fNorth.xyz*v.y+fUp.xyz*v.z; float D=length(P), w=max(s,D*fFine.z*.75); vec3 a=V/24.; float z=-dot(P,uZ.xyz); if(z<.3) return;
  vec3 e=P/D; vec3 along=a-e*dot(a,e); float L=length(along); vec3 u=L>1e-4?along/L:uX.xyz, q=cross(u,e); P+=u*vQ.y*(w+L*.5)+q*vQ.x*w; vQ.y*=(w+L*.5)/w; vA=(w+L*.5)/w;
  float K=1430.-t*(70.+150.*(1.-big))*clamp(9.8/g,.3,2.)*mix(.5,1.,clamp(60./H,0.,1.)); vec3 hot=lavaLight(K); float share=min(1.,s*s/(w*w)*(1.+L*.5/s)/(1.+L*.5/w)); vC=hot*2.9; vC*=share; vT=D; z=-dot(P,uZ.xyz); gl_Position=vec4((vec2(dot(P,uX.xyz),dot(P,uY.xyz))/uLens.xy)+uLens.zw*z,0.,z); }
)";
    static constexpr const char* kClot=R"(
in vec2 vQ; in vec3 vC; in float vT, vA; layout(location=0) out vec4 o;
void main(){ float y=max(abs(vQ.y)-(vA-1.),0.), r=vQ.x*vQ.x+y*y; if(r>1.||vA<=0.) discard; float m=smoothstep(1.,.35,r); vec3 c=vC*m*fMore.w; float peak=max(c.r,1e-5); gl_FragDepth=lensDepth(vT,1.); o=vec4(rtsEncodeScene(c),min(peak*.35,.6)); }
)";
    static constexpr int kBoltPoints=24, kBoltArms=4, kBoltParts=kBoltPoints*(kBoltArms+1);
    static constexpr const char* kBoltBlock="layout(std140) uniform U1 { vec4 bAt,bBolt,bSide; };\n";
    // One trunk and four arms of twenty-four pieces, each a ribbon that faces the eye: a bright thread in a wide faint sheath.
    static constexpr const char* kBoltAt=R"(
out float vX, vC, vT, vW;
uint hs(uint a,uint b){ uint h=a*0x9E3779B1u^b*0x85EBCA77u; h^=h>>15; h*=0xC2B2AE3Du; h^=h>>13; return h*0x27D4EB2Fu^(h>>16); }
float rnd(float a,float b){ return float(hs(uint(a),uint(b)+uint(bBolt.z)*977u)>>8)/16777216.-.5; }
float bend(float k,float s){ float v=0., a=1.; for(float f=3.;f<40.;f*=2.2){ float x=k*f, i=floor(x), t=x-i; v+=a*mix(rnd(i,s+f),rnd(i+1.,s+f),t); a*=.55; } return v; }
vec3 trunk(float k){ float L=bBolt.y; vec3 way=normalize(vec3(-bSide.y*bSide.z,bSide.x*bSide.z,length(bSide.xy)+1.)); return vec3(bSide.xy,bBolt.x)+way*L*(k*2.-1.)+vec3(bend(k,11.),bend(k,23.),bend(k,37.)*.4)*L*.34; }
vec3 place(int arm,float k){ if(arm==0) return trunk(k); float a=float(arm), k0=.18+.17*a+.1*rnd(a,71.); vec3 way=normalize(vec3(rnd(a,72.),rnd(a,73.),rnd(a,74.)*.8+.15)*2.); float L=bBolt.y*(.35+.5*abs(rnd(a,75.))); return trunk(k0)+way*L*k+vec3(bend(k,a*50.+1.),bend(k,a*50.+2.),bend(k,a*50.+3.))*L*.30*min(k*6.,1.); }
void main(){ int i=gl_VertexID/6, q=gl_VertexID%6, arm=i/24, n=i%24; float side=q==1||q==2||q==4?1.:-1., end=q==2||q==4||q==5?1.:0.; float k=(float(n)+end)/24., d=1./48.; vec3 a=place(arm,k), b=place(arm,k+d)-place(arm,k-d); a-=bAt.xyz;
  vec3 P=fEast.xyz*a.x+fNorth.xyz*a.y+fUp.xyz*a.z, B=fEast.xyz*b.x+fNorth.xyz*b.y+fUp.xyz*b.z; float D=length(P), px=D*fFine.z, w=(arm==0?1.5:.8)*(1.-.6*k*float(arm>0)); vX=side; vT=D; float wide=max(w*8.,px*3.2), core=max(w,px*.5); vW=core/wide; vC=bBolt.w*(arm==0?1.:.5*(1.-k))*min(1.,.25+w/core)*fMore.w;
  P+=normalize(cross(B,P/D))*side*wide; float z=-dot(P,uZ.xyz); gl_Position=z<.3?vec4(2.,2.,0.,1.):vec4((vec2(dot(P,uX.xyz),dot(P,uY.xyz))/uLens.xy)+uLens.zw*z,0.,z); }
)";
    static constexpr const char* kBolt=R"(
in float vX, vC, vT, vW; layout(location=0) out vec4 o;
void main(){ float x=abs(vX), k=smoothstep(vW*1.4,vW*.5,x)+.07*exp(-x*x*7.)*(1.-x); vec3 c=vec3(.66,.66,1.)*vC*k*4.; gl_FragDepth=lensDepth(vT,1.); o=vec4(rtsEncodeScene(c),0.); }
)";
    // gAt: from the eye, scene axes, metres; power: glowing square metres.
    static constexpr const char* kGlowAt=R"(
uniform highp sampler2D tex0; out vec2 vQ; out vec3 vC;
void main(){ int i=gl_VertexID/6, k=gl_VertexID%6; vQ=vec2(k==1||k==2||k==4?1.:-1.,k==2||k==4||k==5?1.:-1.); vC=vec3(0.); gl_Position=vec4(2.,2.,0.,1.); vec3 P=gAt[i].xyz; float D=length(P), z=-dot(P,uZ.xyz); if(z<=0.) return; vec2 c=vec2(dot(P,uX.xyz),dot(P,uY.xyz))/z/uLens.xy+uLens.zw; if(any(greaterThan(abs(c),vec2(1.2)))) return;
  vec2 n=vec2(textureSize(tex0,0)); vec3 d=P/D; float g=lensFar(1.-texelFetch(tex0,clamp(ivec2((c*.5+.5)*n),ivec2(0),ivec2(n)-1),0).r,lensAlong(d)); if(g<D*.97-3000.) return;
  float px=D*fFine.z, core=max(px*1.3,sqrt(gAt[i].w)*.35), peak=gAt[i].w/(6.2832*core*core); peak=max(peak,.05*smoothstep(3e7,2e6,D)*min(gAt[i].w/2e4,1.)); float wide=core*7.; vec3 q=P+uX.xyz*vQ.x*wide+uY.xyz*vQ.y*wide; z=-dot(q,uZ.xyz); vC=vec3(1.,.27,.05)*min(peak,1.6); gl_Position=vec4(vec2(dot(q,uX.xyz),dot(q,uY.xyz))/uLens.xy+uLens.zw*z,0.,z); }
)";
    static constexpr const char* kGlow=R"(
in vec2 vQ; in vec3 vC; layout(location=0) out vec4 o;
void main(){ float r=dot(vQ,vQ)*49.; if(r>49.) discard; float k=exp(-r*.5)+.09*exp(-r*.06)*(1.-r/49.); o=vec4(rtsEncodeScene(vC*k),0.); }
)";

    // sAt: the eye from the mouth, east, north, up; seconds. In w: radius of the mouth, height, speed, wind, ash. sHeat: radius of what glows below, fountain, beat, luck. sThin.x: how far the air keeps it together.
    static constexpr const char* kSmokeBlock="layout(std140) uniform U1 { vec4 sAt,sEast,sNorth,sUp,sSun,sEye,sHeat,sThin; };\n";
    static constexpr const char* kPutBlock="layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,pLit,pShine; };\nin vec2 vUv;\n";
    static constexpr const char* kSmoke=R"(
vec3 here(vec3 p){ return sAt.xyz+vec3(dot(p,sEast.xyz),dot(p,sNorth.xyz),dot(p,sUp.xyz)); }
float volumeEnd(vec2 uv,vec3 d){ vec2 n=vec2(textureSize(tex1,0)); float h=1.-texelFetch(tex1,clamp(ivec2(uv*n),ivec2(0),ivec2(n)-1),0).r; return lensFar(h,lensAlong(d)); }
vec2 bent(float z){ float h=max(z,0.)/sNorth.w; return vec2(1.,.45)*sSun.w*sNorth.w*pow(h,1.4); }
bool volumeSpan(vec3 d,float end,out vec2 s){ vec3 r=vec3(dot(d,sEast.xyz),dot(d,sNorth.xyz),dot(d,sUp.xyz)); r=mix(r,vec3(1e-6),lessThan(abs(r),vec3(1e-6))); float H=sNorth.w; vec3 lo=vec3(-.42*H,-.42*H,-sEast.w), hi=vec3(H*(sSun.w+.5),H*(sSun.w*.45+.45),H*1.15);
  vec3 a=(lo-sAt.xyz)/r, b=(hi-sAt.xyz)/r, m=min(a,b), M=max(a,b); s=vec2(max(max(m.x,m.y),max(m.z,.05)),min(min(M.x,M.y),min(M.z,end))); return s.y>s.x; }
float puff(){ return sHeat.z>0.?.35+.65*exp(-mod(sAt.w+sHeat.w,sHeat.z)*.12):1.; }
float matter(vec3 q,float foot){ float H=sNorth.w, r0=sEast.w; if(q.z<-r0||q.z>H*1.1) return 0.; vec2 side=q.xy-bent(q.z); float W=gasWide(q.z,r0), r=length(side); if(r>W*2.6) return 0.;
  vec3 s=vec3(side/W,log(W)*5.88-sAt.w*sUp.w*.012)*.31; float n=textureLod(tex0,s*.9,max(0.,log2(foot/W*40.))).a-.5, b=textureLod(tex0,s*2.3+.4,max(0.,log2(foot/W*90.))).g-.5; side*=exp(-1.2*n-.5*b); float g=gasJet(side,q.z,r0,sUp.w,sAt.w,.37+fract(sHeat.w*.137));
  return sThin.x*mix(.0050,.034,sEye.w)*puff()*g*(.20+1.5*smoothstep(-.28,.30,n+b*.4))*smoothstep(H*1.08,H*.30,q.z+n*H*.2)*smoothstep(-r0,r0*.4,q.z)*30./(r0+4.); }
float volumeStep(vec3 p,float t,float foot,float last){ vec3 q=here(p); float W=gasWide(q.z,sEast.w), h=max((length(q.xy-bent(q.z))-W*2.6)*.6,W*.16); h=max(h,foot*.6); return last>1e-9?min(h,max(.5/last,foot*.5)):h; }
vec4 volumeMatter(vec3 p,float foot){ float D=matter(here(p),foot); return D>0.?vec4(mix(vec3(.93,.93,.92),vec3(.20,.18,.165),sEye.w),D):vec4(0.); }
vec3 volumeLight(vec3 p,vec3 d,vec4 m,float foot){ vec3 c=sEye.xyz+p; float r=length(c), mu=dot(c,sSun.xyz)/r, a=dot(d,sSun.xyz); vec3 q=here(p); float W=gasWide(q.z,sEast.w); vec3 s=vec3(dot(sSun.xyz,sEast.xyz),dot(sSun.xyz,sNorth.xyz),dot(sSun.xyz,sUp.xyz));
  float od=(matter(q+s*W*.35,W*.3)+matter(q+s*W,W*.5))*W*.65;
  // The melt lights the smoke from below, the more so the lower it hangs and the harder the fountain plays.
  float beat=sHeat.z>0.?exp(-mod(sAt.w+sHeat.w,sHeat.z)*.33):.8+.2*sin(sAt.w*.31+sHeat.w), R=sHeat.x+sHeat.y*.5*beat, near=R*R/(dot(q,q)*.45+R*R); vec3 fire=vec3(1.,.27,.05)*(.9*near*(.35+.65*exp(-m.a*W*.8)));
  return airSunAt(max(r,aSize.x+2.),mu)*smoothstep(-.12,-.02,mu)*volumeMany(od,a)*1.6+airSky(mu)*.29*(.45+.55*exp(-od*.7))+fire; }
vec3 volumeGlow(vec3 p,vec4 m){ return vec3(0.); }
)";
    static constexpr const char* kPut=R"(
uniform sampler2D tex0,tex1,tex2; layout(location=0) out vec4 o;
void main(){ vec3 d=lensRay(vUv), L, T; float along=lensAlong(d), t; vec2 n=vec2(textureSize(tex2,0)); float end=lensFar(1.-texelFetch(tex2,clamp(ivec2(vUv*n),ivec2(0),ivec2(n)-1),0).r,along);
  vec4 g=volumeAt(tex0,tex1,vUv,end,t); if(t<=0.||g.a>.997) discard; if(pShine.x>0.){ vec3 q=d*t-pLit.xyz; float r=dot(q,q)/(pLit.w*pLit.w); g.rgb+=(g.rgb*3.+vec3(.10,.10,.14)*(1.-g.a))*vec3(.75,.75,1.)*pShine.x*2.2/(1.+r*r*1.4+r*2.); } airThrough(d,t,L,T); gl_FragDepth=lensDepth(t,along); o=vec4(rtsEncodeScene(g.rgb*T+L*(1.-g.a)),1.-g.a); }
)";
};

} // namespace genesis::world
