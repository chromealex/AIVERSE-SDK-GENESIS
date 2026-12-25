#pragma once
// A layer of the world viewer: the settlements of a thinking people (docs/folk-houses.md). AbodePlan.h says how they build, AbodeForm.h counts the forms when somebody
// comes near; one form is drawn once for all places it stands at. Roads, fields, yards and the light of lamps are no meshes: they are laid over whatever ground is there
// by its depth, from one map of the town, so they never float and never sink, and the same map is the town seen from orbit, by day and by night.
//
//   auto l=std::make_unique<Abodes>(sun, air, height); l->set(body, radius, land, folk, towns);  again with other towns or another year: only what changed is made anew
//   l->year=-120; l->awake=.4;                          what stands and what burns
//   l->houses(town), l->spots(town)                     where the people live, for whoever moves them
#include "AbodeFabric.h"
#include "AbodeCity.h"
#include "AbodeHomes.h"
#include "AbodeStreets.h"
#include "AbodeCarpet.h"
#include "AbodeTall.h"
#include "AbodeMass.h"
#include "AbodeParts.h"
#include "AbodeSunken.h"
#include "AbodeHall.h"
#include "Air.h"
#include "Layer.h"
#include "Matter.h"
#include "Shade.h"
#include "Suns.h"
#include "Volume.h"
#include "engine/render/Shaders.h"
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <tuple>

namespace genesis::world {
namespace gfx=aiverse::gfx;

class Abodes final : public Layer {
public:
    using Height=std::function<double(int body, Vec direction)>;        // of the ground over the radius, m; NaN while nobody knows
    static constexpr double kStands=9000;                               // metres over the town up to which houses are things; above only its map is left
    static constexpr int kMap=1024, kWide=2048, kLight=512, kFields=48;       // side of the map of a town, of a city, of its light
    double awake=.6;            // share of the houses with a light in the window
    Abodes(std::function<void()> sun, std::function<const Air*(int)> air, Height height, bool lean=false, bool paged=false) : sun_(std::move(sun)), air_(std::move(air)), height_(std::move(height)), lean_(lean), paged_(paged) {}
    const char* name() const override { return "abodes"; }
    const std::string& error() const { return error_; }
    int host() const override { return body_; }
    bool roams(int body) const override { return body==body_ && !sites_.empty(); }
    double ready() const override { return share_; }
    std::size_t bytes() const { std::size_t n=0; for (const auto& s:sites_) { for (const auto& m:s.forms) n+=m.bytes; n+=s.map.valid() ? std::size_t(s.side)*s.side*16/3+kLight*kLight*16/3 : 0; } return n; }
    std::size_t triangles() const { std::size_t n=0; for (const auto& s:sites_) for (const auto& m:s.forms) for (int l=0;l<2;++l) n+=m.drawn[l].size()*m.count[l]/3; return n; }
    std::size_t calls() const { std::size_t n=0; for (const auto& s:sites_) for (const auto& m:s.forms) for (int l=0;l<2;++l) n+=(m.drawn[l].size()+kBatch-1)/kBatch; return n; }

    /// The house a people thought of itself (src/Building.h) for a plot so wide, 0..2 large, the own-th of its sort; no parts: one of the bodies of AbodeHomes.h. Set before set().
    std::function<building::Building(const abode::Town&, double, int, unsigned)> think;
    /// The same, but as matter (src/Mass.h): it comes first; one without cells leaves the house to the others.
    std::function<mass::Mass(const abode::Town&, double, int, unsigned)> heap;
    void set(int body, double radius, const abode::Land& land, const abode::Folk& folk, std::vector<abode::Town> towns, double year=0) {
        const bool same=body==body_ && land_.soil==land.soil && folk_.seed==folk.seed && folk_.tall==folk.tall; std::vector<Site> old; old.swap(sites_); body_=body; radius_=radius; land_=land; folk_=folk; year_=year; way_=abode::manner(land,folk);
        for (auto& t:towns) { Site* was=nullptr; if (same) for (auto& o:old) if (o.town.id==t.id && o.town.version==t.version && o.town.era==t.era && o.year==year) was=&o; if (was) { sites_.push_back(std::move(*was)); was->town.id=~0ull; was->forms.clear(); was->map={}; was->light={}; continue; }
            Site s; s.town=std::move(t); s.year=year; s.up=planet::normalize(s.town.up); s.x=planet::normalize(planet::cross(std::fabs(s.up.y)<.9999 ? Vec{0,1,0} : Vec{1,0,0},s.up)); s.y=planet::cross(s.up,s.x); s.half=std::max(s.town.radius*1.15,s.town.whole); sites_.push_back(std::move(s)); }
        for (auto& o:old) if (!o.forms.empty() || o.map.valid()) trash_.push_back(std::move(o));
    }

    bool init(gfx::Device& dev) override {
        if (!matter_.init(dev,lean_)) return fail(dev,"abodes: matter"); const bool many=paged_ || Suns::many>0; at_=many ? 4 : 1; const std::string apart=Suns::many ? "#define SUNS_APART\n" : "", head=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+apart, v=head+airGlsl(at_)+kBlock+kVertex, f=std::string(AIVERSE_GLSL_FRAME)+apart+airGlsl(at_)+kBlock+(many ? pagedShadowGlsl()+sunsShade("cAt.w") : std::string(kShadowGlsl))+kGrain+Matter::glsl(kMatter,lean_)+"uniform highp sampler2D tex10,tex11;\n"+footing::glsl()+kFragment, c=std::string(kBlock)+kCast;
        gfx::ShaderDesc d; d.uniformSlots=many ? kSunUniforms : 3; d.textureSlots=many ? std::max<int>(kSunTextures,kMatter+4) : kMatter+4; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.label="abodes"; shader_=dev.createShader(d); if (!shader_.valid()) return fail(dev,"abodes");
        d.uniformSlots=1; d.textureSlots=0; const std::string cf=std::string(kBlock)+kCastCut; d.glslVertex=c.c_str(); d.glslFragment=cf.c_str(); d.label="abodes, shadow"; cast_=dev.createShader(d); if (!cast_.valid()) return fail(dev,"abodes, shadow");
        gfx::PipelineDesc p; p.shader=shader_; p.stride=sizeof(hamlet::Point); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="abodes"; p.attrCount=5;
        p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4,12}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,16}; p.attrs[3]={3,gfx::VertexFormat::Float2,20}; p.attrs[4]={4,gfx::VertexFormat::UByte4N,28}; pipe_=dev.createPipeline(p);
        p.shader=cast_; p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; p.label="abodes, shadow"; castPipe_=dev.createPipeline(p); if (!pipe_.valid() || !castPipe_.valid()) return fail(dev,"abodes: pipelines");
        const std::string l=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+airGlsl(5)+kShadowGlsl+kLandBlock+kLensGlsl+kGrain+Matter::glsl(kMatter,true)+kLay; if (!lay_.init(dev,"abodes, ground",{l,kMatter+2,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true,false,false,false,true})) { error_=lay_.error(); return false; } return true;
    }
    /// The pictures the walls are made of: names of examples/world/materials; NAME_form.webp and NAME_look.webp of each, opened, go to sheet(). Until then walls are plain.
    static std::vector<std::string> sheets(bool lean=false) { std::vector<std::string> o; for (const auto& s:Matter::kSheets) if (!lean || int(o.size())<Matter::kFew) o.emplace_back(s.name); return o; }
    std::vector<std::string> wants() const { return sheets(lean_); }
    /// What its first town is made of and where that comes from, for a page (told() of src/Fabric.h); empty: nobody looked.
    std::string built() const { if (!land_.known || sites_.empty() || way_==abode::Manner::Hive) return {}; const auto& t=sites_.front().town; return abode::fabric::told(abode::clad(abode::style(land_,folk_,t.material,t.era),land_,folk_).fabric); }
    bool sheet(gfx::Device& dev, const std::string& name, const std::uint8_t* form, const std::uint8_t* look) { const int i=Matter::sheet(name); if (i<0) return false; matter_.lay(dev,i,form,look); return true; }
    const Matter& matter() const { return matter_; }
    /// The houses as they stand, for who lives there: metres from the middle of the town, x east, y north, z over its middle; out: the way out of the door, radians from the east against the clock.
    struct Home { double x, y, turn, wide; bool stands; std::array<double,3> door; double out; std::array<double,3> smoke; };
    std::vector<Home> homes(std::uint64_t town) const {
        std::vector<Home> o; for (const auto& s:sites_) if (s.town.id==town && s.planned) for (const auto& m:s.forms) { if (m.flat || m.form.doors.empty()) continue; for (const auto& q:m.all) { const double c=std::cos(q.turn), k=std::sin(q.turn); const auto at=[&](camp::V p) { return std::array<double,3>{q.x+(p.x*c-p.y*k)*q.scale,q.y+(p.x*k+p.y*c)*q.scale,q.z+p.z*q.scale}; }; const auto& [sill,way]=m.form.doors.front(); o.push_back({q.x,q.y,q.turn,2*std::max(q.rx,q.ry),q.stands && q.state>.99,at(sill),q.turn+std::atan2(way.y,way.x),at(m.form.smoke.empty() ? camp::V{0,0,m.high} : m.form.smoke.front())}); } } return o;
    }
    bool suns(gfx::Device& dev) override { dev.waitIdle(); drop(dev); return init(dev); }

    void prepare(gfx::Device& dev, const Frame& f) override {
        for (auto& o:trash_) release(dev,o); trash_.clear(); share_=1; close_=1e300; if (f.body!=body_) return; const double pixel=2*std::tan(f.camera.fovY*.5)/f.height; bool made=false; double known=0, all=0;
        for (auto& s:sites_) { s.shown=s.laid=false; for (auto& m:s.forms) m.drawn[0].clear(), m.drawn[1].clear(); const double off=planet::length(f.eye-s.up*radius_), far=std::max(off-s.half,1.); if (s.half*2/far/pixel<1.2 || planet::dot(f.eye-s.up*radius_,s.up)<-.02*radius_) continue; ++all;
            if (!s.planned) { if (made) continue; made=true; plan(s); } if (!s.map.valid()) { if (made && all>1) continue; made=true; paint(dev,s); } s.laid=true; level(s); if (far>kStands) { ++known; continue; }
            if (!s.loaded) { std::size_t n=0; for (auto& m:s.forms) if (!m.points[0].valid() && !m.points[1].valid() && n<4'000'000) n+=load(dev,m); if (n) continue; s.loaded=true; }
            settle(s,f); known+=s.settled ? 1 : .5; if (!s.stands) continue; s.shown=true; sort(s,f,pixel); grow(dev,s); }
        if (all>0) share_=known/all;
    }
    void casts(const Frame& f, Casts& out) override { if (f.body!=body_) return; std::uint64_t k=0; for (auto& s:sites_) { ++k; if (!s.shown) continue; if (s.moved) { log_.again(k); s.moved=false; } if (planet::length(s.at-f.eye)<s.half+5000 && log_.tell(k,f.eye,250)) out.changed.push_back({s.at,s.half+60}); } log_.sweep(); }
    void shadow(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || !f.column.still()) return; dev.setPipeline(castPipe_);
        for (auto& s:sites_) if (s.shown && f.column.meets(s.at-f.eye,s.half+60)) for (auto& m:s.forms) { if (m.flat) continue; some_.clear(); const int lod=m.count[1] && (f.column.texel>.10 || !m.count[0]) ? 1 : 0; for (const auto& o:m.all) { if (!o.stands || (m.band && close(s,o,f)!=(m.band==1))) continue; const Vec mid=place(s,o,m); const double r=m.size*o.scale; if (r>f.column.texel*.75 && planet::length(mid-f.eye)<4000 && f.column.meets(mid-f.eye,r)) some_.push_back(&o); } put(dev,f,s,m,lod,some_,f.sunClip,true); }
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return; const Air* a=air_(body_); if (!a || !a->sheets) return;
        if (f.groundDepth.valid()) for (auto& s:sites_) if (s.laid) lay(dev,f,s,*a);
        bool any=false; for (auto& s:sites_) if (s.shown) for (auto& m:s.forms) for (int l=0;l<2;++l) if (!m.drawn[l].empty()) { if (!any) { any=true; dev.setPipeline(pipe_); sun_(); a->bind(dev,at_); matter_.bind(dev,kMatter); if (f.groundSheet.valid()) dev.setTexture(kMatter+2,f.groundSheet); } put(dev,f,s,m,l,m.drawn[l],{}); }
    }
    double nearest(int body, Vec, double) override { return body==body_ ? std::max(close_,.12) : 1e300; }
    /// The camera goes round walls.
    double solidHit(int body, Vec eye, Vec dir, double far) const override {
        if (body!=body_) return -1; double best=-1; for (const auto& s:sites_) { if (!s.shown) continue; const Vec q=eye-s.at; const double o[3]{planet::dot(q,s.x),planet::dot(q,s.y),planet::dot(q,s.up)}, d[3]{planet::dot(dir,s.x),planet::dot(dir,s.y),planet::dot(dir,s.up)}; if (std::hypot(o[0],o[1])>s.half+far) continue;
            for (const auto& m:s.forms) { if (m.walls.empty()) continue; for (const auto& p:m.all) { const double r=m.size*p.scale+far, x=o[0]-p.x, y=o[1]-p.y; if (!p.stands || x*x+y*y>r*r) continue; for (const auto& w:m.walls) if (const double t=hit(w,p,x,y,o[2]-p.z,d); t>0 && t<(best>0 ? best : far)) best=t; } } }
        return best;
    }
    void rest(gfx::Device& dev, int body) override { if (body==body_) for (auto& s:sites_) { release(dev,s); s.planned=s.loaded=s.settled=s.stands=false; } }
    void shutdown(gfx::Device& dev) override { for (auto& s:sites_) release(dev,s); for (auto& s:trash_) release(dev,s); sites_.clear(); trash_.clear(); drop(dev); }
    /// A city laid over all the land hides the ground at that place and `round` metres about it: no tree stands there, and the ground is not drawn.
    bool roofed(int body, Vec d, double round=0) const { if (body!=body_ || way_!=abode::Manner::Built) return false; for (const auto& s:sites_) if (s.town.whole>0 && s.stands && planet::length(d-s.up)*radius_+round<s.town.whole*(lean_ ? .57 : .95)) return true; return false; }
    /// What the ground of a town is at a place: nothing grows on a road, in a yard or in a field.
    int ground(int body, Vec d) const {
        if (body!=body_) return 0; if (roofed(body,d)) return 1; for (const auto& s:sites_) { if (s.paint.empty()) continue; const double u=planet::dot(d,s.up); if (u<.5) continue; const double x=planet::dot(d,s.x)*radius_/u, y=planet::dot(d,s.y)*radius_/u; if (std::max(std::fabs(x),std::fabs(y))>=s.half) continue; const int i=int((x/s.half*.5+.5)*s.side), j=int((y/s.half*.5+.5)*s.side); const auto* p=&s.paint[std::size_t((std::min(j,s.side-1)*s.side+std::min(i,s.side-1))*4)]; if (p[0]>122 || p[2]) return 1; if (p[1]>90) return 3; } return 0;
    }
    std::vector<std::uint8_t> worn;      // how bare the feet of its people have made the ground of the first town, kMap squared over the same square as its own map (Dwellers::worn); before set()
    unsigned changes=0;      // grows when ground() may answer differently
    const abode::Style& manner(std::size_t town) const { return sites_[town].style; }

private:
    static constexpr int kMatter=8, kBatch=80, kOwn=3;     // kOwn: how many builds there are of each body and size
    struct One { double x=0, y=0, z=0, turn=0, scale=1, skirt=1, seed=0, state=1, rx=1, ry=1, off=0, wide=1, ax=0, ay=0; double lean[3]{}; bool stands=false, cell=false; double cx=0, cy=0, reach=230; };      // cell: it stands on the highest ground round cx, cy with all else of its cell
         // lean: how the ground slopes along its own axes, how far its middle lies under the floor      // rx, ry: half sizes of the foot that has to stand on the ground; off: over it; wide: how many times wider than its form, along the front
    struct Made { std::string key; gfx::BufferHandle points[2], index[2]; std::uint32_t count[2]{}, casts[2]{}; std::size_t bytes=0; camp::V mid; double size=1, until=130, high=3, storey=2.6, least=1.1; std::vector<hamlet::Wall> walls; abode::Form form; std::vector<One> all; std::vector<const One*> drawn[2]; bool flat=false, cut=false; int band=0; std::function<abode::Form()> later; double wanted=1e300; std::size_t fine=0; };      // later: makes the near mesh when somebody comes near; wanted: how near, by the last picture      // band: 1 stands only while the eye is near its ax, ay, 2 only while it is not
    struct Field { double x, y, turn, hx, hy; int crop; double seed, full=.7; };
    struct Site { double deck=NAN, foot=0; abode::Town town; abode::Style style; double year=0, half=1, level=0; Vec up, x, y, at; bool planned=false, loaded=false, settled=false, stands=false, shown=false, laid=false, moved=false; std::vector<Made> forms; std::vector<Field> fields; std::vector<std::array<double,3>> lamps; std::vector<std::uint8_t> paint; gfx::TextureHandle map, light; std::unordered_map<std::int64_t,double> corners, tops; std::size_t next=0; int side=kMap; };
    struct Block { float right[4], ahead[4], up[4], at[4], soil[4], more[4], hue[4], glow[4], wet[4], sheet[4], clip[16], one[kBatch][4], two[kBatch][4], three[kBatch][4]; };
    struct Land { float lens[4]; float x[4], y[4], z[4], clip[4]; float right[4], ahead[4], up[4], more[4], soil[4], stone[4], roof[4], leaf[4], glow[4]; float field[kFields][4], fieldTwo[kFields][4]; };

    /// The light a people lives by.
    const abode::Rgb& glow() const { static constexpr abode::Rgb of[]{{1.,.50,.16},{.12,.85,.70},{.62,.70,1.},{.30,.66,1.},{1.,.72,.34},{.95,.30,.62},{.62,.95,.22},{.62,.50,1.},{1.,.70,.40}}; return of[std::size_t(way_)]; }
    bool fail(gfx::Device& dev, const char* what) { error_=std::string(what)+": "+std::string(dev.lastError()); return false; }
    void drop(gfx::Device& dev) { for (auto* p:{&pipe_,&castPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } matter_.shutdown(dev); for (auto* s:{&shader_,&cast_}) { if (s->valid()) dev.destroyShader(*s); *s={}; } lay_.shutdown(dev); }
    static void release(gfx::Device& dev, Site& s) { for (auto& m:s.forms) for (int l=0;l<2;++l) for (auto* b:{&m.points[l],&m.index[l]}) if (b->valid()) dev.destroyBuffer(*b); drain(s.forms); for (auto* t:{&s.map,&s.light}) { if (t->valid()) dev.destroyTexture(*t); *t={}; } }

    // ----- what stands where -------------------------------------------------------------------------------------------------------------------------------------
    /// The age in which something was built, by the ages of the town: old houses stay between new ones.
    void plan(Site& s) {
        using namespace abode; auto& t=s.town; s.planned=true; s.forms.clear(); s.fields.clear(); s.lamps.clear(); const bool square=way_==Manner::Built; s.style=style(land_,folk_,t.material,t.era); s.style=square ? townly(s.style,land_) : way_==Manner::Hive ? s.style : clad(s.style,land_,folk_); const double u=s.style.unit; std::map<std::pair<int,int>,Style> manners; const auto manner=[&](int material, int era) -> const Style& { const auto k=std::pair{material<0 ? int(t.material) : material,era<0 ? int(t.era) : era}; const auto [i,fresh]=manners.try_emplace(k); if (fresh) { auto& o=i->second; o=style(land_,folk_,Material(k.first),abode::Era(k.second)); if (square) o=townly(o,land_); else if (!lean_) o=clad(o,land_,folk_); else { const auto& w=s.style; o.fabric=w.fabric; o.known=w.known; if (w.known) { o.paint=w.paint; o.second=w.second; o.walls=w.walls; o.roofs=w.roofs; o.timber=w.timber; } } } /* a telephone keeps one stuff for a town: every other one would be a second set of its houses */ return i->second; };
        double storey=s.style.storey; std::map<std::string,int> known; const auto form=[&](std::string key, const std::function<Form()>& make, bool flat=false, const Style* of=nullptr, bool cut=false, std::function<Form()> later={}) { if (of && of->known) { const auto& q=of->fabric; key+="f"+std::to_string(int(q.wall.kind)*8+int(q.wall.rock))+"r"+std::to_string(int(q.roof.kind)); } const auto [i,fresh]=known.try_emplace(key,int(s.forms.size())); if (fresh) { Made m; m.key=std::move(key); m.form=make(); if (way_!=Manner::Built && way_!=Manner::Hive) abode::dress(m.form,of ? *of : s.style,way_); if (!flat && !cut && !s.town.whole && m.form.roots) root(m.form,s.style.unit,unsigned(s.forms.size()*7919+std::size_t(folk_.seed)*31),land_.rock); m.later=std::move(later); m.storey=storey; const auto& n=m.form.near.index.empty() ? m.form.far : m.form.near; m.mid=(n.low+n.high)*.5; if (!cut) m.mid.z=std::max(m.mid.z,0.); const auto h=(n.high-n.low)*.5; m.size=std::sqrt(camp::dot(h,h)); m.until=lean_ ? m.form.until*.5 : m.form.until; m.high=m.form.high; m.least=m.form.least*(lean_ ? 1.6 : 1); m.walls=m.form.walls; m.flat=flat; m.cut=cut; s.forms.push_back(std::move(m)); } return i->second; };
        const auto stand=[&](int k, double x, double y, double turn, double rx, double ry, double seed, double state=1, double scale=1, double off=0, double wide=1) { One o; o.wide=wide; o.x=x; o.y=y; o.turn=turn; o.rx=rx; o.ry=ry; o.seed=seed*100; o.state=state; o.scale=scale; o.off=off; s.forms[std::size_t(k)].all.push_back(o); };
        if (t.whole>0 && way_==Manner::Hive) { storey=5; const auto raise=[&](const Whole& w) { const auto make=[land=land_,style=s.style,kind=w.kind,own=w.own](int only) { return kind==14 ? hiveCraft(land,style,own==0,only) : kind==7 ? hiveCabin(land,style,only) : kind==6 || kind>10 ? hiveHall(land,style,kind,only) : kind==5 ? hiveFloor(land,style,only) : hiveCast(land,style,kind,own+1,only); }; stand(form("hive"+std::to_string(w.kind)+"o"+std::to_string(w.own),[&] { return make(1); },false,nullptr,false,[make] { return make(0); }),w.x,w.y,w.turn,.1,.1,chance(unsigned(w.x+90000),unsigned(w.y+90000)),1,w.scale,w.high); for (auto& m:s.forms) if (!m.all.empty() && !m.all.back().cell && m.all.back().x==w.x && m.all.back().y==w.y) { m.all.back().cell=true; m.all.back().cx=w.cx; m.all.back().cy=w.cy; m.all.back().reach=w.reach; } }; abode::hive(t.whole,t.seed,raise); if (t.whole>=kHived) for (const auto& b:berths()) raise({14,unsigned(!b.held),b.at.x,b.at.y,b.turn,1,abode::kLift+b.at.z,0,0,700});  ++changes; return; }
        if (t.whole>0 && way_==Manner::Built) { storey=10./3; const Tint c=tint(land_,s.style); abode::grownCity(lean_ ? t.whole*.6 : t.whole,t.seed,lean_ ? 2 : kTurns,[&](const abode::Stand& w) { const std::string key="city"+std::to_string(w.kind)+"o"+std::to_string(w.own); const int k=form(key,[&] { return w.kind==0 ? grownPiece(c,int(w.own)/kTurns,int(w.own)%kTurns) : w.kind==1 ? grownCoarse(c,int(w.own)) : w.kind==2 ? grownHall(c) : w.kind==3 ? grownTower(c,int(w.own)) : lane(c,w.own+1); });
                stand(k,w.x,w.y,w.turn,w.kind==0 ? 260 : w.kind==1 ? 1040 : 30,w.kind==0 ? 260 : w.kind==1 ? 1040 : 30,chance(unsigned(w.x+90000),unsigned(w.y+90000)),1,w.scale,w.high,w.wide); auto& m=s.forms[std::size_t(k)]; m.band=w.kind==0 ? 1 : w.kind==1 ? 2 : 0; m.all.back().ax=w.ax; m.all.back().ay=w.ay; }); ++changes; return; }
        if (t.whole>0) { storey=5; abode::whole(t.whole,t.seed,way_,[&](const Whole& w) { const std::string key="whole"+std::to_string(w.kind)+"o"+std::to_string(w.own); stand(form(key,[&] { return w.kind<5 ? wholeRise(way_,land_,s.style,w.kind,w.own+1) : w.kind==5 ? wholeFloor(land_,s.style) : w.kind>8 ? wholeShip(land_,s.style,w.kind-9) : wholeWay(land_,s.style,w.kind-6); }),w.x,w.y,w.turn,w.kind<5 ? 60 : w.kind==5 ? 280 : .1,w.kind<5 ? 60 : w.kind==5 ? 280 : .1,chance(unsigned(w.x+90000),unsigned(w.y+90000)),1,w.scale,w.high+(w.kind==5 ? 25 : 0)); }); ++changes; return; }
        if (way_==Manner::Built) { const Building<decltype(manner)> at{land_,s.style,manner,storey}; abode::built(t,s.year,at,form,stand,[&](std::array<double,3> l) { s.lamps.push_back(l); },[&](const Plot& p, int crop, double seed) { if (s.fields.size()>=std::size_t(kFields)) return false; s.fields.push_back({p.x,p.y,p.heading,p.depth/2,p.width/2,crop,seed}); return true; }); ++changes; return; }
        const auto quarter=[&](double v) { return std::max(1.,std::round(v/(1.2*u))*1.2*u); };
        for (const auto& w:t.works) if (s.year>=w.from && std::size_t(w.mass)<t.masses.size() && t.masses[std::size_t(w.mass)].good()) {      // what they came to by themselves stands instead of all that is planned here
            const auto& m=t.masses[std::size_t(w.mass)]; const double wide=.5*std::max(m.nx,m.ny)*m.cell; stand(form("mass"+std::to_string(w.mass),[&] { return abode::settle(m,land_,s.style,folk_); }),w.x,w.y,w.turn,wide*.7,wide*.7,chance(unsigned(w.mass),m.seed),s.year>=w.to ? 2+std::min((s.year-w.to)/120,1.) : 1); }
        for (const auto& p:t.plots) { if (!t.works.empty() && p.kind!=Kind::Field) continue; if (s.year<p.built || p.kind==Kind::Pad || p.kind==Kind::Yard) continue; const double state=s.year>=p.gone ? 2+std::min((s.year-p.gone)/120,1.) : std::clamp(p.progress,.02,1.), c=std::cos(p.heading), q=std::sin(p.heading), seed=chance(p.seed,p.id); const double w=quarter(p.width), d=quarter(p.depth); const unsigned kind=unsigned(seed*3); const Style& st=manner(p.material,p.era); storey=st.storey; const std::string size=std::to_string(int(w*10))+"x"+std::to_string(int(d*10))+"m"+std::to_string(p.material)+"e"+std::to_string(p.era)+"f"+std::to_string(p.storeys); const auto at=[&](double a, double b) { return std::array<double,2>{p.x+a*c-b*q,p.y+a*q+b*c}; };
            const unsigned v=unsigned(seed*4); const int size2=p.kind==Kind::Hall || p.kind==Kind::Market ? 2 : p.kind==Kind::Tower || p.kind==Kind::Workshop || p.storeys>1 || p.wealth>.6 ? 1 : 0; const auto key="v"+std::to_string(v)+"s"+std::to_string(size2);
            if (p.id>>63 && p.kind!=Kind::Home) {      // the great growth of a district
                const double R=p.width/2, high=p.depth; const auto big=std::to_string(int(R))+"h"+std::to_string(int(high)); if (p.kind==Kind::Market && way_==Manner::Mound) stand(form("ring"+big+key,[&] { return moundRing(land_,st,R*.86,v+1); },false,&st),p.x,p.y,p.heading,R*.5,R*.5,seed,state); else stand(form("city"+big+key,[&] { return way_==Manner::Needle ? needleCity(land_,st,R,high,v*7+t.seed%5) : way_==Manner::Grown ? grownCity(land_,st,R,high,v*7+t.seed%5) : moundCity(land_,st,R,high,v*7+t.seed%5); },false,&st),p.x,p.y,p.heading,R*.5,R*.5,seed,state); s.lamps.push_back({p.x,p.y,1.6}); continue; }
            const auto house=[&](double wide, int big, double luck) { const int b=body(way_,folk_,s.style,luck); const unsigned own=unsigned(chance(p.id,77)*kOwn); return form("home"+std::to_string(int(wide*10))+"b"+std::to_string(b)+"s"+std::to_string(big)+"o"+std::to_string(own),[&] { if (heap) if (const auto matter=heap(t,wide,big,own); matter.good()) return abode::settle(matter,land_,st,folk_); if (think) if (const auto thought=think(t,wide,big,own); !thought.parts.empty()) return assemble(thought,land_,st,abode::parts(land_,st)); return home(way_,land_,st,wide,big,b,own*5+t.seed%7+1); },false,&st); };
            switch (p.kind) {
                case Kind::Hearth: { const int k=form("heart",[&] { return heart(way_,land_,s.style,p.width); }); stand(k,p.x,p.y,p.heading,p.width*.3,p.width*.3,seed); s.lamps.push_back({p.x,p.y,1.4}); break; }
                case Kind::Field: if (s.fields.size()<std::size_t(kFields)) s.fields.push_back({p.x,p.y,p.heading,p.depth/2,p.width/2,int(seed*3),seed,std::clamp(p.wealth,0.,1.)}); break;
                case Kind::Pen: case Kind::Well: case Kind::Dock: break;
                case Kind::Shrine: case Kind::Hall: { const double W=(p.kind==Kind::Hall ? 12.5 : 9.5)*u; if (way_==Manner::Mound && p.kind==Kind::Shrine) stand(form("ringsmall",[&] { return hall(land_,st,5.5*u,3); },false,&st),p.x,p.y,p.heading,W/2,W/2,seed,state); else stand(house(W,2,.1+.6*seed),p.x,p.y,p.heading,W*.4,W*.4,seed,state); s.lamps.push_back({p.x,p.y,.8}); break; }
                default: if (p.sunk>0) { const int look=int(p.seed%3); const double a=p.width/2; stand(form("court"+std::to_string(int(std::lround(a*100)))+"d"+std::to_string(int(std::lround(p.sunk*100)))+"l"+std::to_string(look)+"m"+std::to_string(p.material),[&] { return sunken(way_,land_,st,a,p.sunk,look); },false,&st,true),p.x,p.y,p.heading,a*1.09+1.9*st.unit,a*1.09+1.9*st.unit,seed); s.lamps.push_back({p.x,p.y,.7}); break; }
                    if (p.sunk<0) { const unsigned own=unsigned(chance(p.id,77)*4); const double W2=2.9*st.unit; stand(form("hood"+std::to_string(own)+"m"+std::to_string(p.material),[&] { return hood(way_,land_,st,W2,own*7+3); }),p.x,p.y,p.heading,W2*.4,W2*.4,seed); s.lamps.push_back({p.x+std::cos(p.heading)*W2*.6,p.y+std::sin(p.heading)*W2*.6,.30}); break; }
                    { const double W=std::clamp((size2 ? 1.12 : .92)*std::max(w,d),4.8*u,12*u), q2=std::round(W/(1.5*u))*1.5*u; stand(house(q2,size2 ? 1 : 0,chance(p.id,5)),p.x,p.y,p.heading,q2*.4,q2*.4,seed,state,.97+.2*chance(p.id,6)); s.lamps.push_back({p.x+std::cos(p.heading)*q2*.6,p.y+std::sin(p.heading)*q2*.6,.35}); } } }
        // In a forest one goes from tree to tree: a hanging way from the middle of one trunk to the next.
        if (way_==Manner::Canopy && t.works.empty()) { std::vector<const Plot*> trees; for (const auto& p:t.plots) if ((p.kind==Kind::Home || p.kind==Kind::Hall || p.kind==Kind::Store || p.kind==Kind::Workshop) && s.year>=p.built && s.year<p.gone && !(p.id>>63)) trees.push_back(&p); if (trees.size()<600) for (std::size_t i=0;i<trees.size();++i) { std::array<std::pair<double,std::size_t>,2> next{{{1e9,0},{1e9,0}}}; for (std::size_t j=0;j<trees.size();++j) if (j!=i) { const std::pair<double,std::size_t> d{std::hypot(trees[j]->x-trees[i]->x,trees[j]->y-trees[i]->y),j}; if (d<next[0]) { next[1]=next[0]; next[0]=d; } else next[1]=std::min(next[1],d); }
            for (const auto& [d,j]:next) { if (d>30*u || d<6*u || (j<i && [&] { int n=0; for (std::size_t q=0;q<trees.size();++q) if (q!=j && q!=i) n+=std::hypot(trees[q]->x-trees[j]->x,trees[q]->y-trees[j]->y)<d; return n<2; }())) continue; const double L=std::max(6*u,std::round(d/(2*u))*2*u); const auto &a=*trees[i], &b=*trees[j]; stand(form("way"+std::to_string(int(L*10)),[&] { return hangway(land_,s.style,L); }),(a.x+b.x)/2,(a.y+b.y)/2,std::atan2(b.y-a.y,b.x-a.x),d/2,.7,chance(a.id,b.id),1,d/L); } } }
        // Lights along the ways: what glows by itself, on stalks no higher than a child.
        { storey=2.6; const int k=form("light",[&] { Form f; const Hues h=hues(land_,s.style); f.near.lit(1,0,.3,.5); const double H=(way_==Manner::Needle ? 3.2 : 1.5)*u; strand(f.near,{0,0,-.6},{.3*u,0,H},.15*u,.07*u,.04*u,tone(bodyOf(way_,h),.3),skinOf(way_),5,6); f.near.lit(1,1,.2,.2); f.near.turned({.3*u,0,H-.05*u},{0,0,1},{{0,0},{.15*u,.10*u},{.17*u,.26*u},{.06*u,.42*u},{0,.44*u}},9,tone({glow()[0],glow()[1],glow()[2]}),as(kGlow)); f.high=H; f.until=1e9; return f; }); if (t.era>=abode::Era::Farm) for (const auto& w:t.ways) if (s.year>=w.built && s.year<w.gone) { double left=5; int side=1; for (std::size_t i=0;i+1<w.line.size();++i) { const auto a=w.line[i], b=w.line[i+1]; const double len=std::hypot(b[0]-a[0],b[1]-a[1]), dx=(b[0]-a[0])/std::max(len,1e-6), dy=(b[1]-a[1])/std::max(len,1e-6); while (left<len) { const double x=a[0]+dx*left-dy*side*(w.width/2+.4), y=a[1]+dy*left+dx*side*(w.width/2+.4); stand(k,x,y,std::atan2(-dx*side,dy*side),.1,.1,chance(i,unsigned(left))); s.lamps.push_back({x,y,.55}); left+=(t.districts.empty() ? 13 : 22)*u; side=-side; } left-=len; } } }
        ++changes;
    }
    /// The map of the town: red how far inside a road, 1/8 texel a step round 128; green trodden ground; blue the field; alpha the grade of the road. The other: light of lamps, roofs.
    void paint(gfx::Device& dev, Site& s) {
        const int side=s.side=lean_ || s.half<700 ? side : kWide; const double cell=2*s.half/side; std::vector<float> road(std::size_t(side*side),-1e9f); auto& o=s.paint; o.assign(std::size_t(side*side*4),0); const auto span=[&](double lo, double hi, int n) { return std::array<int,2>{std::clamp(int((lo/s.half*.5+.5)*n),0,n),std::clamp(int((hi/s.half*.5+.5)*n)+1,0,n)}; };
        for (const auto& w:s.town.ways) if (s.year>=w.built && s.year<w.gone+60) for (std::size_t i=0;i+1<w.line.size();++i) { const auto a=w.line[i], b=w.line[i+1]; const double r=w.width/2+cell*17, dx=b[0]-a[0], dy=b[1]-a[1], l2=std::max(dx*dx+dy*dy,1e-9); const auto X=span(std::min(a[0],b[0])-r,std::max(a[0],b[0])+r,side), Y=span(std::min(a[1],b[1])-r,std::max(a[1],b[1])+r,side);
            for (int y=Y[0];y<Y[1];++y) for (int x=X[0];x<X[1];++x) { const double px=((x+.5)/side*2-1)*s.half, py=((y+.5)/side*2-1)*s.half, t=std::clamp(((px-a[0])*dx+(py-a[1])*dy)/l2,0.,1.); const float in=float(w.width/2-std::hypot(px-a[0]-dx*t,py-a[1]-dy*t)); const auto k=std::size_t(y*side+x); if (in>road[k]) { road[k]=in; o[k*4+3]=std::uint8_t(40+w.grade*60); } } }
        if (s.town.whole>0 && way_==abode::Manner::Hive) for (int y=0;y<side;++y) for (int x=0;x<side;++x) if (std::hypot((x+.5)/side*2-1,(y+.5)/side*2-1)*s.half<s.town.whole+220) o[std::size_t(y*side+x)*4+1]=230;      // nothing wild grows under it
        std::vector<std::uint8_t> l(std::size_t(kLight*kLight*4),0); std::vector<float> lit(std::size_t(kLight*kLight),0); const double wide=2*s.half/kLight;
        // The courts of a city are paved between the houses.
        const bool laid=way_==abode::Manner::Built; for (const auto& q:s.town.districts) if (q.built<=s.year && s.town.era>=abode::Era::Machine && !(laid && abode::park(s.town,q))) { const auto e=abode::cell(q.number); if (e.line.size()<3) continue; const auto X=span(q.x-90,q.x+90,side), Y=span(q.y-90,q.y+90,side); for (int y=Y[0];y<Y[1];++y) for (int x=X[0];x<X[1];++x) { const double px=((x+.5)/side*2-1)*s.half, py=((y+.5)/side*2-1)*s.half; double in=1e9; for (std::size_t i=0;i<e.line.size();++i) { const auto &a=e.line[i], &b=e.line[(i+1)%e.line.size()]; in=std::min(in,((b[0]-a[0])*(py-a[1])-(b[1]-a[1])*(px-a[0]))/std::max(std::hypot(b[0]-a[0],b[1]-a[1]),1e-6)); } if (in>0) { auto& g=o[std::size_t(y*side+x)*4+1]; g=std::max(g,std::uint8_t(laid ? (in<8.5 ? 255 : 128) : in<24 ? 210 : s.town.era>=abode::Era::Electric ? 120 : 90)); } } }
        for (const auto& p:s.town.plots) { if (s.year<p.built) continue; const double c=std::cos(p.heading), q=std::sin(p.heading), out=p.kind==abode::Kind::Field ? 0 : p.kind==abode::Kind::Pen ? .5 : 3.2*s.style.unit, hx=p.depth/2, hy=p.width/2, R=std::hypot(hx,hy)+out; int id=0; if (p.kind==abode::Kind::Field) for (std::size_t i=0;i<s.fields.size();++i) if (s.fields[i].x==p.x && s.fields[i].y==p.y) id=int(i)+1;
            const auto X=span(p.x-R,p.x+R,side), Y=span(p.y-R,p.y+R,side); for (int y=Y[0];y<Y[1];++y) for (int x=X[0];x<X[1];++x) { const double px=((x+.5)/side*2-1)*s.half-p.x, py=((y+.5)/side*2-1)*s.half-p.y, a=std::fabs(px*c+py*q)-hx, b=std::fabs(py*c-px*q)-hy, d=std::max(a,b); const auto k=std::size_t(y*side+x)*4; if (id) { if (laid ? d<cell : (px*c+py*q)*(px*c+py*q)/hx/hx+(py*c-px*q)*(py*c-px*q)/hy/hy<1.25) o[k+2]=std::uint8_t(id); } else { const double near=std::hypot(std::max(a,0.),std::max(b,0.))+std::min(d,0.), g=std::clamp(1-near/std::max(out,.1),0.,1.); o[k+1]=std::max(o[k+1],std::uint8_t(230*g)); } }
            if (!id && p.kind!=abode::Kind::Pen && p.kind!=abode::Kind::Hearth && s.year<p.gone) { const double g=std::max(R,wide); const auto U=span(p.x-g,p.x+g,kLight), V=span(p.y-g,p.y+g,kLight); const double cover=std::min(1.,p.width*p.depth/(wide*wide)); for (int y=V[0];y<V[1];++y) for (int x=U[0];x<U[1];++x) { const double px=((x+.5)/kLight*2-1)*s.half-p.x, py=((y+.5)/kLight*2-1)*s.half-p.y; if (std::max(std::fabs(px*c+py*q)-hx,std::fabs(py*c-px*q)-hy)<wide*.5) { auto& e=l[std::size_t(y*kLight+x)*4+1]; e=std::uint8_t(std::min(255.,e+255*cover)); } } } }
        for (const auto& p:s.lamps) { const double r=26*s.style.unit; const auto X=span(p[0]-r,p[0]+r,kLight), Y=span(p[1]-r,p[1]+r,kLight); for (int y=Y[0];y<Y[1];++y) for (int x=X[0];x<X[1];++x) { const double d=std::hypot(((x+.5)/kLight*2-1)*s.half-p[0],((y+.5)/kLight*2-1)*s.half-p[1]), g=std::max(1-d*d/(r*r),0.); lit[std::size_t(y*kLight+x)]+=float(p[2]*g*g/(1+d*d/16)); } }
        if (&s==&sites_.front() && worn.size()==std::size_t(kMap)*kMap) for (int y=0;y<side;++y) for (int x=0;x<side;++x) { auto& g=o[std::size_t(y*side+x)*4+1]; g=std::max(g,std::uint8_t(worn[std::size_t(y*kMap/side*kMap+x*kMap/side)]*.86)); }
        for (std::size_t k=0;k<road.size();++k) o[k*4]=std::uint8_t(std::clamp(128+road[k]/cell*8,0.,255.)); for (std::size_t k=0;k<lit.size();++k) { l[k*4]=std::uint8_t(std::lround(std::sqrt(std::min(lit[k]*.5f,1.f))*255)); l[k*4+3]=255; }
        gfx::TextureDesc d; d.width=d.height=side; d.mipmaps=true; d.data=o.data(); d.label="abodes, map"; s.map=dev.createTexture(d); d.width=d.height=kLight; d.data=l.data(); d.label="abodes, light"; s.light=dev.createTexture(d); ++changes;
    }
    std::size_t load(gfx::Device& dev, Made& m) {
        std::size_t all=0; for (int l=0;l<2;++l) { auto& q=l ? m.form.far : m.form.near; if (q.index.empty()) continue; const auto p=q.packed(); gfx::BufferDesc b; b.type=gfx::BufferType::Vertex; b.size=p.size()*sizeof(hamlet::Point); b.data=p.data(); b.label="abodes"; m.points[l]=dev.createBuffer(b); all+=b.size; b.type=gfx::BufferType::Index; b.size=q.index.size()*4; b.data=q.index.data(); m.index[l]=dev.createBuffer(b); all+=b.size; m.count[l]=std::uint32_t(q.index.size()); m.casts[l]=m.count[l]-std::uint32_t(std::min(m.form.quiet[l],q.index.size())); }
        m.bytes=m.count[0] && m.count[1] && m.later ? m.bytes+all : all; m.fine=m.later ? all : 0; m.form=abode::Form{}; return all;
    }
    // ----- on the ground -----------------------------------------------------------------------------------------------------------------------------------------
    void level(Site& s) { const double h=height_(body_,s.up); if (!std::isfinite(h)) { if (!s.stands) s.at=s.up*radius_; return; } if (!s.stands) { s.level=h; s.at=s.up*(radius_+h); } }
    /// Metres of the ground over the plane of the town at a place of it.
public:
    /// The floor of a hive at a place, metres over the radius; false: none there. d: unit, axes of the body.
    bool floor(int body, Vec d, double& h) const {
        if (body!=body_ || way_!=abode::Manner::Hive) return false; for (const auto& s:sites_) { const double u=planet::dot(d,s.up); if (!s.planned || u<.5) continue; const double r=radius_+s.level, x=planet::dot(d,s.x)*r/u, y=planet::dot(d,s.y)*r/u; if (std::hypot(x,y)>std::max(s.half,s.town.whole+abode::kHiveCell)) continue; double z=-1e9;
            for (const auto& m:s.forms) { const bool cell=m.key=="hive5o0", hall=m.key=="hive6o0"; if (cell || hall) for (const auto& o:m.all) { if (!o.stands) continue; const double dx=x-o.x, dy=y-o.y; if (hall) { if (std::hypot(dx/1130,dy/940)<1) z=std::max(z,o.z+abode::hallFloor(std::hypot(dx/1130,dy/940))); continue; } bool in=true; for (int k=0;k<3;++k) { const double a=o.turn+k*planet::kPi/3; in&=std::fabs(dx*std::cos(a)+dy*std::sin(a))<=abode::kHiveCell/2; } if (!in) continue; const double c=std::cos(o.turn), q=std::sin(o.turn), lx=dx*c+dy*q, ly=dy*c-dx*q; double t=0; for (int k=0;k<3;++k) t=std::max(t,std::fabs(lx*std::cos(k*planet::kPi/3)+ly*std::sin(k*planet::kPi/3))/(abode::kHiveCell/2)); z=std::max(z,o.z+.9+abode::soft(1.,.90,t)*(abode::hiveGround(lx,ly)-.9)); } }
            if (z<-1e8) continue; h=planet::length(s.at+s.x*x+s.y*y+s.up*z)-radius_; return true; } return false;
    }
    /// How deep in the hall of a hive a place is, 0..1: for aCave of Air.h. p: body axes, metres.
    double cave(Vec p) const { double d=0; for (const auto& s:sites_) if (s.planned && s.town.whole>0) for (const auto& m:s.forms) if (m.key=="hive6o0") for (const auto& o:m.all) if (o.stands) { const Vec q=p-s.at; const double x=planet::dot(q,s.x)-o.x, y=planet::dot(q,s.y)-o.y, c=std::cos(o.turn), k=std::sin(o.turn); d=std::max(d,abode::hallDepth(x*c+y*k,y*c-x*k,planet::dot(q,s.up)-o.z)); } return d; }
private:
    double over(const Site& s, double x, double y) const { const Vec d=planet::normalize(s.up*radius_+s.x*x+s.y*y); const double h=height_(body_,d); return std::isfinite(h) ? planet::dot(d,s.up)*(radius_+h)-(radius_+s.level) : NAN; }
    /// The floor of a city over all the land is told at the corners of its pieces, and level between them: over the highest ground round about, so no hill comes up through a street, and
    /// over the sea, where it stands on piles. The corners are asked again each time round, as the ground grows finer.
    double corner(Site& s, double x, double y) {
        const double g=abode::kPiece; const auto [it,fresh]=s.corners.try_emplace((std::int64_t(std::lround(x/g))<<32)^std::uint32_t(std::lround(y/g)),NAN); if (!fresh) return it->second; double top=NAN;
        for (int k=0;k<4;++k) if (const double h=highest(s,int(std::lround(x/g))-(k&1),int(std::lround(y/g))-(k>>1)); std::isfinite(h) && !(h<=top)) top=h;
        if (land_.rain>0) top=std::max(top,-s.level-(x*x+y*y)/(2*radius_)+3); return s.corners[(std::int64_t(std::lround(x/g))<<32)^std::uint32_t(std::lround(y/g))]=top;
    }
    /// The highest ground under one piece, so all four of its corners stand over any hill in it.
    double highest(Site& s, int i, int j) { const auto [it,fresh]=s.tops.try_emplace((std::int64_t(i)<<32)^std::uint32_t(j),NAN); if (!fresh) return it->second; double top=NAN; const double g=abode::kPiece; constexpr int n=6; for (int k=0;k<(n+1)*(n+1);++k) if (const double h=over(s,(i+double(k%(n+1))/n)*g,(j+double(k/(n+1))/n)*g); std::isfinite(h) && !(h<=top)) top=h; return it->second=top+4; }
    double floorOf(Site& s, double x, double y) { const double g=abode::kPiece, X=std::floor(x/g)*g, Y=std::floor(y/g)*g, u=(x-X)/g, v=(y-Y)/g; return (corner(s,X,Y)*(1-u)+corner(s,X+g,Y)*u)*(1-v)+(corner(s,X,Y+g)*(1-u)+corner(s,X+g,Y+g)*u)*v; }
    /// Some hundred things a frame take their height from the ground that is there now: it grows finer while one comes nearer.
    void settle(Site& s, const Frame&) {
        std::size_t all=0; for (const auto& m:s.forms) all+=m.all.size(); if (!all) { s.stands=s.settled=true; return; } std::size_t left=std::min<std::size_t>(all,s.settled ? 160 : 6000), at=s.next%all, seen=0; s.next=(s.next+left)%all; const bool round=at+left>=all;
        // A hive has one floor, over the highest ground and the sea under it; only where the land is too steep for that each cell stands for itself.
        if (way_==abode::Manner::Hive && s.town.whole>0 && (round || !std::isfinite(s.deck))) { double lo=1e9, hi=-1e9; int n=0; for (int k=0;k<220;++k) { const double a=k*2.39996, r=(s.town.whole+120)*std::sqrt((k+.5)/220), g=over(s,r*std::cos(a),r*std::sin(a)); if (std::isfinite(g)) { lo=std::min(lo,g); hi=std::max(hi,g); ++n; } } const double to=n>160 ? hi-lo<140 ? hi+2.5 : 1e18 : NAN; if (!(to<=s.deck && to>s.deck-3)) s.deck=to; s.foot=lo-6; }      // it does not go up and down with every finer tile
        if (s.deck<1e17) left=all;      // and all of it moves at once
        for (int turn=0;turn<2 && left;++turn, at=0, seen=0) for (auto& m:s.forms) { if (at>=seen+m.all.size()) { seen+=m.all.size(); continue; } for (std::size_t i=at-seen;i<m.all.size() && left;++i,--left,++at) { auto& o=m.all[i]; const double c=std::cos(o.turn), q=std::sin(o.turn); const bool city=s.town.whole>0 && way_==abode::Manner::Built; double h=!city ? over(s,o.x,o.y) : m.band ? 0 : floorOf(s,o.x,o.y), lo=h, hi=h, sides[4]{h,h,h,h}; if (o.cell && s.deck<1e17) { h=hi=s.deck; lo=s.foot; } else if (o.cell) { hi=-1e9; for (int k=0;k<19;++k) { const double a=k*2.39996, r=o.reach*std::sqrt((k+.0)/18), g=over(s,o.cx+r*std::cos(a),o.cy+r*std::sin(a)); hi=std::isfinite(g) ? std::max(hi,g) : NAN; } h=lo=hi; } if (!o.cell) if (!m.flat && (o.rx>.6 || o.ry>.6) && (!city || m.band)) for (int k=0;k<4;++k) { const double a=(k&1 ? 1 : -1)*o.rx, b=(k&2 ? 1 : -1)*o.ry, g=city ? corner(s,o.x+a*c-b*q,o.y+a*q+b*c) : over(s,o.x+a*c-b*q,o.y+a*q+b*c); lo=std::min(lo,g); hi=std::max(hi,g); h+=g; sides[k]=g; } if (m.cut) h=(sides[0]+sides[1]+sides[2]+sides[3])/4; if (!std::isfinite(h)) { continue; } if (m.band) { h*=.25; if (m.band==2) { double up=0; for (int k=0;k<25;++k) { const double u=(k%5)*.25-.5, v=(k/5)*.25-.5, a=u*2*o.rx, b=v*2*o.ry; up=std::max(up,corner(s,o.x+a*c-b*q,o.y+a*q+b*c)-(h+u*.5*(sides[1]+sides[3]-sides[0]-sides[2])+v*.5*(sides[2]+sides[3]-sides[0]-sides[1]))); } h+=up*.6; } } else if (!city && !o.cell && !m.flat && !m.cut && (o.rx>.6 || o.ry>.6)) h/=5; const double z=m.cut ? h : (m.band ? h : h+(hi-h)*.45)+o.off, skirt=o.off>2 ? 1 : m.cut ? 1 : m.band ? -1 : o.off>0 && s.town.whole>0 ? 1 : std::max(z-lo+.35,.4)/std::max(o.scale,.1);      // a piece of a city over all the land leans with it: its foundation is told as below nothing; a court hangs from the ground round it, whose middle is dug away
                if (!o.stands || std::fabs(z-o.z)>.02) { o.z=z; o.skirt=skirt; const auto steep=[](double v) { return std::clamp(v,-.9,.9); }; o.lean[0]=steep((sides[1]+sides[3]-sides[0]-sides[2])/std::max(4*o.rx,1.)); o.lean[1]=steep((sides[2]+sides[3]-sides[0]-sides[1])/std::max(4*o.ry,1.)); o.lean[2]=o.off>0 ? 0 : h-z; o.stands=true; if (!m.flat) s.moved=true; } } seen+=m.all.size(); }
        if (!s.stands && s.town.whole>0) ++changes; s.stands=true; if (round) s.settled=true, s.corners.clear(), s.tops.clear();
    }
    /// One near mesh a picture, of what is closest; those that nobody has been near for a while are let go on a small machine.
    void grow(gfx::Device& dev, Site& s) {
        Made* best=nullptr; for (auto& m:s.forms) { if (m.later && !m.count[0] && m.wanted<m.until && (!best || m.wanted<best->wanted)) best=&m; if (lean_ && m.later && m.count[0] && m.wanted>m.until*1.6 && m.drawn[0].empty()) { dev.destroyBuffer(m.points[0]); dev.destroyBuffer(m.index[0]); m.points[0]={}; m.index[0]={}; m.count[0]=0; m.bytes-=m.fine; } }
        if (best) { best->form=best->later(); load(dev,*best); s.moved=true; } for (auto& m:s.forms) m.wanted=1e300;
    }
    Vec place(const Site& s, const One& o, const Made& m) const { const double c=std::cos(o.turn), q=std::sin(o.turn), x=m.mid.x*o.scale, y=m.mid.y*o.scale; return s.at+s.x*(o.x+x*c-y*q)+s.y*(o.y+x*q+y*c)+s.up*(o.z+m.mid.z*o.scale); }
    /// Whether the eye is near enough to the great piece of a city that this one belongs to for its small pieces to stand instead.
    bool close(const Site& s, const One& o, const Frame& f) const { return planet::length(f.eye-s.at-s.x*o.ax-s.y*o.ay)<(lean_ ? abode::kCoarseFrom*.62 : abode::kCoarseFrom); }
    void sort(Site& s, const Frame& f, double pixel) {
        for (auto& m:s.forms) for (const auto& o:m.all) { if (!o.stands || (m.band && close(s,o,f)!=(m.band==1))) continue; const Vec mid=place(s,o,m); const double r=m.size*o.scale, d=std::max(planet::length(mid-f.eye)-r,0.); if (!m.flat) close_=std::min(close_,d<.5 ? .3 : d); if (2*r/std::max(d,1.)/pixel<(m.flat ? 9 : m.least) || (m.flat && d>(lean_ ? 45 : 110)) || f.needed(mid,r)<1) continue; m.wanted=std::min(m.wanted,d); m.drawn[m.count[1] && (d>m.until || !m.count[0]) ? 1 : 0].push_back(&o); }
    }
    static double hit(const hamlet::Wall& w, const One& p, double x, double y, double z, const double d[3]) {
        const double c=std::cos(p.turn), s=std::sin(p.turn), k=p.scale; const double g=k*p.wide, o[3]{(x*c+y*s)/k-w.mid.x,(y*c-x*s)/g-w.mid.y,z/k-w.mid.z}, v[3]{(d[0]*c+d[1]*s)/k,(d[1]*c-d[0]*s)/g,d[2]/k};
        if (w.half.y<=0) { const double A=v[0]*v[0]+v[1]*v[1], B=o[0]*v[0]+o[1]*v[1], C=o[0]*o[0]+o[1]*o[1]-w.half.x*w.half.x, D=B*B-A*C; if (C<=0 || A<1e-15 || D<0) return -1; const double t=(-B-std::sqrt(D))/A; return t>0 && std::fabs(o[2]+v[2]*t)<w.half.z ? t : -1; }
        const double h[3]{w.half.x,w.half.y,w.half.z}; double lo=-1e300, hi=1e300; for (int i=0;i<3;++i) { if (std::fabs(v[i])<1e-12) { if (std::fabs(o[i])>h[i]) return -1; continue; } const double a=(-h[i]-o[i])/v[i], b=(h[i]-o[i])/v[i]; lo=std::max(lo,std::min(a,b)); hi=std::min(hi,std::max(a,b)); } return lo>0 && lo<hi ? lo : -1;
    }
    void put(gfx::Device& dev, const Frame& f, const Site& s, const Made& m, int l, const std::vector<const One*>& all, const aiverse::render::mat4& clip, bool sunward=false) {
        if (all.empty() || !m.points[l].valid()) return; Block b{}; const auto set=[&](float* o, Vec v) { const auto q=f.toSceneAxis(v); o[0]=float(q.x/f.unit); o[1]=float(q.y/f.unit); o[2]=float(q.z/f.unit); }; const auto o=f.toScene(s.at); set(b.right,s.x); set(b.ahead,s.y); set(b.up,s.up); b.at[0]=o.x; b.at[1]=o.y; b.at[2]=o.z; b.at[3]=float(f.unit); for (int i=0;i<3;++i) { b.soil[i]=float(land_.soil[std::size_t(i)]); b.hue[i]=float(land_.leaf[std::size_t(i)]); }
        const bool under=f.groundSheet.valid() && f.groundWidth>1; b.sheet[0]=b.sheet[1]=under ? float(f.groundWidth)/float(f.width) : 0; b.sheet[2]=under; b.sheet[3]=s.map.valid() ? float(s.half) : 0; if (s.map.valid()) dev.setTexture(kMatter+3,s.map);
        b.soil[3]=float(s.style.snow); b.more[0]=float(2*std::tan(f.camera.fovY*.5)/f.height); b.more[1]=float(awake); b.more[2]=float(std::fmod(f.seconds,3600.)); b.more[3]=float(m.storey); b.right[3]=float(int(s.style.arch)); b.ahead[3]=float(s.style.window/(2.6*s.style.unit)); b.up[3]=float(s.style.unit); for (std::size_t i=0;i<3;++i) b.glow[i]=float(glow()[i]); b.glow[3]=float(int(way_)); b.wet[0]=float(way_==abode::Manner::Frozen ? 0 : std::clamp((land_.rain-450)/1300,0.,.9)); b.wet[1]=.9f; b.wet[2]=folk_.fire ? 1.f : 0.f; b.wet[3]=.7f; if (s.style.known) { const auto& q=s.style.fabric; b.wet[0]=float(q.moss); b.wet[1]=float(q.splash); b.wet[2]=float(q.soot); b.wet[3]=float(q.worn); } b.hue[3]=float(m.high); std::memcpy(b.clip,clip.m,sizeof b.clip); dev.setVertexBuffer(m.points[l]); dev.setIndexBuffer(m.index[l]);
        for (std::size_t i=0;i<all.size();i+=kBatch) { const auto n=std::min<std::size_t>(kBatch,all.size()-i); for (std::size_t j=0;j<n;++j) { const auto& q=*all[i+j]; const float one[4]{float(q.x),float(q.y),float(q.z),float(q.scale)}, two[4]{float(std::cos(q.turn)),float(std::sin(q.turn)),float(q.seed),float(q.skirt)}, three[4]{float(q.state+8*std::lround(q.wide*256)),float(q.lean[0]),float(q.lean[1]),float(q.lean[2])}; std::copy(one,one+4,b.one[j]); std::copy(two,two+4,b.two[j]); std::copy(three,three+4,b.three[j]); } dev.setUniforms(0,&b,sizeof b); dev.drawIndexed(sunward ? m.casts[l] : m.count[l],0,0,std::uint32_t(n)); }
    }
    void lay(gfx::Device& dev, const Frame& f, const Site& s, const Air& air) {
        Land u{}; const Lens l=Lens::of(f); const auto turned=[&](float* o, Vec v, double w) { const auto k=f.toSceneAxis(v); o[0]=k.x; o[1]=k.y; o[2]=k.z; o[3]=float(w); }; std::copy(l.wide,l.wide+4,u.lens); std::copy(l.clip,l.clip+4,u.clip); turned(u.x,l.x,0); turned(u.y,l.y,0); turned(u.z,l.z,0);
        const Vec e=f.eye-s.up*radius_; turned(u.right,s.x,planet::dot(e,s.x)); turned(u.ahead,s.y,planet::dot(e,s.y)); turned(u.up,s.up,planet::dot(f.eye,s.up)); u.more[0]=float(s.half); u.more[1]=float(2*std::tan(f.camera.fovY*.5)/f.height); u.more[2]=float(awake); u.more[3]=float(s.town.era>=abode::Era::Electric ? s.town.power : 0); for (std::size_t i=0;i<3;++i) { u.soil[i]=float(land_.soil[i]); u.stone[i]=float(land_.rock[i]); u.roof[i]=float(s.style.roofs[i]); u.leaf[i]=float(land_.leaf[i]); u.glow[i]=float(glow()[i]); } u.glow[3]=float(int(way_)); u.soil[3]=float(s.style.unit); u.stone[3]=float(s.half*2/s.side);
        for (std::size_t i=0;i<s.fields.size();++i) { const auto& q=s.fields[i]; const float a[4]{float(q.x),float(q.y),float(std::cos(q.turn)),float(std::sin(q.turn))}, b[4]{float(q.hx),float(q.hy),float(q.crop+.4*q.full),float(q.seed)}; std::copy(a,a+4,u.field[i]); std::copy(b,b+4,u.fieldTwo[i]); }
        lay_.use(dev); sun_(); dev.setTexture(1,f.groundDepth); dev.setTexture(2,f.groundSheet); dev.setTexture(3,s.map); dev.setTexture(4,s.light); air.bind(dev,5); matter_.bind(dev,kMatter); dev.setUniforms(0,&u,sizeof u); dev.draw(3);
    }

    std::function<void()> sun_; std::function<const Air*(int)> air_; Height height_; bool lean_=false, paged_=false; int at_=1, body_=-1; double radius_=1, year_=0, share_=1, close_=1e300; abode::Land land_; abode::Manner way_=abode::Manner::Mound; abode::Folk folk_; std::vector<Site> sites_, trash_; std::vector<const One*> some_; CastLog log_; std::string error_;
    Matter matter_; gfx::ShaderHandle shader_, cast_; gfx::PipelineHandle pipe_, castPipe_; Program lay_;

#include "AbodesLook.inc"
};

} // namespace genesis::world
