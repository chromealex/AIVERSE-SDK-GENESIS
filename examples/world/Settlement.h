#pragma once
// A layer of the world viewer: the farm in the ground, the rusty machine beside it and the port town of a desert planet of a film (docs/film-planets.md, Tatooine), and our town of ShellTown.h in the bowl of Arrakis.
// FarmForm.h, CrawlerForm.h and TownForm.h count every form from numbers when somebody comes near; planet/Sites.h has levelled the land for them and dug the pits.
// One form is drawn once for all places it stands at, so a town of a thousand houses takes some dozens of calls. Everything goes when he has left.
#include "Air.h"
#include "CrawlerForm.h"
#include "CrawlerRooms.h"
#include "FarmForm.h"
#include "HamletKit.h"
#include "Layer.h"
#include "Shade.h"
#include "ShellTown.h"
#include "Suns.h"
#include "TownForm.h"
#include "engine/render/Shaders.h"
#include <cstring>
#include <functional>
#include <string>
#include <vector>

namespace genesis::world {
namespace gfx=aiverse::gfx;

struct SettlementSpec { double lat=0, lon=0, turn=0; bool bowl=false;      // bowl: not the farm and its neighbours but the town of ShellTown.h in planet/Basin.h, turned by `turn` radians
    float soil[3]{.47f,.315f,.185f}; };

class Settlement final : public Layer {
public:
    using Height=std::function<double(int body, Vec direction)>;        // of the ground over the radius, m; NaN while nobody knows
    static constexpr double kSeen=60000;
    enum Which { kFarm, kCrawler, kTown, kShells, kSites };
    Settlement(std::function<void()> sun, std::function<const Air*(int)> air, Height height, bool lean=false, bool paged=false) : sun_(std::move(sun)), air_(std::move(air)), height_(std::move(height)), lean_(lean), paged_(paged) {}
    const char* name() const override { return "settlement"; }
    void set(int body, double radius, const SettlementSpec& s) {
        body_=body; spec_=s; radius_=radius; const auto f=planet::Sites::frame(s.lat,s.lon), t=planet::Sites::town(f,radius); const auto put=[&](Which w, const planet::Sites::Frame& o, double x, double y, double turn, double reach, double mx, double my) {
            auto& q=sites_[w]; const double c=std::cos(turn), k=std::sin(turn); q=Place{}; q.up=planet::normalize(o.up*radius+o.east*x+o.north*y); const Vec e=o.east*c+o.north*k; q.x=planet::normalize(e-q.up*planet::dot(e,q.up)); q.y=planet::cross(q.up,q.x); q.reach=reach; q.mark={mx,my}; };
        for (auto& q:sites_) q=Place{}; if (s.bowl) { put(kShells,f,0,0,s.turn,1500,0,0); return; }
        const auto& c=planet::sites::kCrawler; put(kFarm,f,0,0,0,130,0,60); put(kCrawler,f,c[0],c[1],c[2]*planet::kPi/180,30,0,0); put(kTown,t,0,0,0,planet::sites::kTownReach*1.6,0,0);
    }
    int body() const { return body_; }
    const std::string& error() const { return error_; }
    std::size_t bytes() const { std::size_t n=0; for (const auto& s:sites_) for (const auto& f:s.forms) n+=f.bytes; return n+rooms_.bytes(); }

    /// Drawn for the picture, without shadows.
    std::size_t triangles() const { std::size_t n=0; for (const auto& s:sites_) if (s.shown) for (std::size_t k=0;k<s.forms.size();++k) for (int l=0;l<2;++l) n+=s.drawn[k][l].size()*s.forms[k].count[l]/3; return n; }

    bool init(gfx::Device& dev) override {
        // With several suns every one throws its own shadow (Suns.h), and near the eye the shadows are the virtual maps of the ground.
        const bool many=paged_ || Suns::many>0; air_at_=many ? 4 : 1; const std::string apart=Suns::many ? "#define SUNS_APART\n" : "", v=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+apart+airGlsl(air_at_)+kBlock+kVertex, f=std::string(AIVERSE_GLSL_FRAME)+apart+airGlsl(air_at_)+kBlock+(many ? pagedShadowGlsl()+sunsShade("cAt.w") : std::string(kShadowGlsl))+kFragment, c=std::string(kBlock)+kCast;
        gfx::ShaderDesc d; d.uniformSlots=many ? kSunUniforms : 3; d.textureSlots=many ? kSunTextures : 4; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.label="settlement"; shader_=dev.createShader(d); if (!shader_.valid()) { error_="settlement: "+std::string(dev.lastError()); return false; }
        d.uniformSlots=1; d.textureSlots=0; d.glslVertex=c.c_str(); d.glslFragment="void main() {}\n"; d.label="settlement, shadow"; cast_=dev.createShader(d); if (!cast_.valid()) { error_="settlement, shadow: "+std::string(dev.lastError()); return false; }
        gfx::PipelineDesc p; p.shader=shader_; p.stride=sizeof(hamlet::Point); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="settlement"; p.attrCount=5;
        p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4,12}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,16}; p.attrs[3]={3,gfx::VertexFormat::Float2,20}; p.attrs[4]={4,gfx::VertexFormat::UByte4N,28};
        pipe_=dev.createPipeline(p); { auto q=p; q.blend=gfx::BlendMode::Premultiplied; q.depthWrite=false; q.label="settlement, panes"; panePipe_=dev.createPipeline(q); } p.shader=cast_; p.attrCount=1; p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; p.label="settlement, shadow"; castPipe_=dev.createPipeline(p); if (!pipe_.valid() || !castPipe_.valid() || !panePipe_.valid()) return false; if (!rooms_.init(dev,lean_)) { error_=rooms_.error(); return false; } return true;
    }

    bool suns(gfx::Device& dev) override { dev.waitIdle(); drop(dev); return init(dev); }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return; share_=1; close_=1e300; const double pixel=2*std::tan(f.camera.fovY*.5)/f.height; bool made=false; double known=0, all=0;
        for (int w=0;w<kSites;++w) { auto& s=sites_[w]; s.shown=false; if (s.reach<=0) continue; const double off=planet::length(f.eye-s.up*planet::length(f.eye)), far=std::max(off,f.altitude); if (far>kSeen || (s.reach/std::max(far-s.reach,1.))<pixel*3) continue;
            ++all; if (s.forms.empty()) { if (made) continue; made=true; build(w); } if (!s.known) { std::size_t n=0; for (auto& form:s.forms) if (!form.points[0].valid() && n<3'000'000) n+=load(dev,form); s.known=!n; if (!s.known) continue; }
            const double h=height_(body_,over(s,s.mark[0],s.mark[1])); const double low=w==kShells ? planet::Basin::lie(0,0) : 0; if (std::isfinite(h) && (!s.stands || std::fabs(h-low-s.level)>.004)) { s.level=h-low; s.at=s.up*(radius_+s.level); s.moved=s.stands; s.stands=true; } if (!s.stands) continue;
            if (s.steps>1) { const Vec g=s.at+s.x*s.gate.x+s.y*s.gate.y+s.up*s.gate.z; const double d=planet::length(g-f.eye), was=s.open; if (d<s.gate.open) s.wide=true; else if (d>s.gate.shut) s.wide=false; if (s.met && !s.wide && !s.arm.away()) s.open=1; else s.open=std::clamp(was+(s.wide ? 1 : -1)*(!s.met ? 1. : std::min<double>(f.dt,.1)/kSwing),0.,1.); if (std::lround(was*(s.steps-1))!=std::lround(s.open*(s.steps-1))) s.moved=true; s.met=true; s.working=s.arm.go(std::min<double>(f.dt,.1),s.wide,s.open); for (std::size_t k=0;k<s.forms.size();++k) if (const int part=s.forms[k].part) { const auto p=s.arm.at(part); auto& o=s.list[k][0]; o.x=float(p.x); o.y=float(p.y); o.z=float(p.z); } }
            ++known; s.shown=true; sort(s,f,pixel); if (w==kCrawler) { CrawlerRooms::Place q; q.at=s.at; q.x=s.x; q.y=s.y; q.up=s.up; q.open=s.open; std::copy(spec_.soil,spec_.soil+3,q.soil); const auto e=inCrawler(f.eye); rooms_.prepare(dev,f,q,e); if (hamlet::rooms::roomAt(e)>=0) close_=.2; } }
        if (all>0) share_=known/all;
    }
    void casts(const Frame& f, Casts& out) override {
        if (f.body!=body_) return; for (int w=0;w<kSites;++w) if (auto& s=sites_[w]; s.shown) { if (s.moved) { log_.again(std::uint64_t(w)); s.moved=false; } if (planet::length(s.at-f.eye)<s.reach+5000 && log_.tell(std::uint64_t(w),f.eye,300)) out.changed.push_back({s.at,s.reach+30}); }
        movers(f,out.moving); log_.sweep();
    }
    void movers(const Frame& f, std::vector<Casts::Ball>& out) const override {
        if (f.body==body_) for (const auto& s:sites_) if (s.shown && s.steps>1 && s.met && planet::length(s.at-f.eye)<600) out.push_back({s.at+s.x*13.5+s.up*8,9});
    }
    void shadow(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return; dev.setPipeline(castPipe_);
        for (auto& s:sites_) if (s.shown && f.column.meets(s.at-f.eye,s.reach+40)) for (std::size_t k=0;k<s.forms.size();++k) { some_.clear(); const auto& m=s.forms[k]; int lod=f.column.texel>.12 && (&s!=&sites_[kShells] || m.size<40) ? 1 : 0;      // a great thing throws the shadow of the form that is drawn: the light one would lie on it in patches
            if (!s.now(m) || m.glass || !(m.part ? f.column.moves() : f.column.still())) continue; if (!m.count[1]) lod=0;
            for (const auto& o:s.list[k]) { const Vec mid=s.at+s.x*o.x+s.y*o.y+s.up*(o.z+m.mid.z*o.scale); const double r=m.size*o.scale; if (r>f.column.texel*.75 && planet::length(mid-f.eye)<5000 && f.column.meets(mid-f.eye,r)) some_.push_back(o); }
            put(dev,f,s,m,lod,some_,f.sunClip); }
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return; const Air* a=air_(body_); if (!a || !a->sheets) return; bool any=false;
        for (auto& s:sites_) if (s.shown) for (std::size_t k=0;k<s.forms.size();++k) if (!s.forms[k].glass) for (int l=0;l<2;++l) if (!s.drawn[k][l].empty()) { if (!any) { any=true; dev.setPipeline(pipe_); sun_(); a->bind(dev,air_at_); } put(dev,f,s,s.forms[k],l,s.drawn[k][l],{}); }
        rooms_.draw(dev,f,sun_,*a);
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return; const Air* a=air_(body_); if (!a || !a->sheets) return; bool any=false;
        for (auto& s:sites_) if (s.shown) for (std::size_t k=0;k<s.forms.size();++k) if (s.forms[k].glass && !s.drawn[k][0].empty()) { if (!any) { any=true; dev.setPipeline(panePipe_); sun_(); a->bind(dev,air_at_); } put(dev,f,s,s.forms[k],0,s.drawn[k][0],{}); }
    }
    double nearest(int body, Vec, double) override { return body==body_ ? std::max(close_,.12) : 1e300; }
    bool roams(int body) const override { return body==body_; }
    int host() const override { return body_; }
    double ready() const override { return share_; }
    /// A place of the body in the metres of CrawlerPlan.h.
    hamlet::V inCrawler(Vec p) const { const auto& s=sites_[kCrawler]; const Vec q=p-s.at; return {planet::dot(q,s.x),planet::dot(q,s.y),planet::dot(q,s.up)}; }
    Vec ofCrawler(hamlet::V p) const { const auto& s=sites_[kCrawler]; return s.at+s.x*p.x+s.y*p.y+s.up*p.z; }
    /// Is the machine there with its nose open, so that one can go in?
    bool open(int body) const { const auto& s=sites_[kCrawler]; return body==body_ && s.shown && s.open>.5; }
    /// A place for an eye with this much room round it: out of the walls of the machine, inside and outside.
    Vec outOfWalls(int body, Vec p, double room) const { const auto& s=sites_[kCrawler]; if (body!=body_ || !s.stands || planet::length(p-s.at)>60) return p; const auto q=inCrawler(p), w=hamlet::rooms::pass(hamlet::rooms::Hull{},q,room); return hamlet::rooms::far2(q,w)>0 ? ofCrawler(w) : p; }
    /// Metres over the radius of what the machine puts under this place: a deck, the ramp. False: only the ground.
    bool floor(int body, Vec p, double& h, double into=.3) const { const auto& s=sites_[kCrawler]; if (body!=body_ || !s.stands || s.open<=.5 || planet::length(p-s.at)>60) return false; auto q=inCrawler(p); if (!hamlet::rooms::floor(q,q.z,into)) return false; h=planet::length(ofCrawler(q))-radius_; return true; }
    /// Where the machine stands and where its nose points, in the axes of the body; whether anything of it is there yet or not.
    std::pair<Vec,Vec> facing() const { return {sites_[kCrawler].up,sites_[kCrawler].x}; }
    /// The rooms of the machine that are in the picture, a bit for each.
    unsigned rooms(int body) const { return body==body_ ? rooms_.seen() : 0; }
    Vec front(double metres) const { return over(sites_[kCrawler],metres,0); }
    /// The room the eye is in, -1: none.
    int room(int body, Vec p) const { const auto& s=sites_[kCrawler]; return body==body_ && s.stands && planet::length(p-s.at)<60 ? hamlet::rooms::roomAt(inCrawler(p)) : -1; }
    /// The camera goes round walls.
    double solidHit(int body, Vec eye, Vec dir, double far) const override {
        if (body!=body_) return -1; double best=-1;
        for (const auto& s:sites_) { if (!s.shown) continue; const Vec q=eye-s.at; const double o[3]{planet::dot(q,s.x),planet::dot(q,s.y),planet::dot(q,s.up)}, d[3]{planet::dot(dir,s.x),planet::dot(dir,s.y),planet::dot(dir,s.up)}; if (std::hypot(o[0],o[1])>s.reach+far+60) continue;
            if (&s==&sites_[kCrawler] && s.open>.5) { const double t=hamlet::rooms::hit(hamlet::rooms::Hull{},{o[0],o[1],o[2]},{d[0],d[1],d[2]},best>0 ? best : far); if (t>0) best=t; }
            for (std::size_t k=0;k<s.forms.size();++k) for (const auto& p:s.list[k]) { const auto& m=s.forms[k]; if (m.walls.empty() || !s.now(m)) continue; const double r=m.size*p.scale+far, x=o[0]-p.x, y=o[1]-p.y; if (x*x+y*y>r*r*4) continue;
                for (const auto& w:m.walls) if (const double t=hit(w,p,x,y,o[2]-p.z,d); t>0 && t<(best>0 ? best : far)) best=t; } }
        return best;
    }
    void rest(gfx::Device& dev, int body) override { if (body!=body_) return; for (auto& s:sites_) release(dev,s); rooms_.release(dev); }
    void shutdown(gfx::Device& dev) override {
        for (auto& s:sites_) release(dev,s); drop(dev);
    }

private:
    static constexpr int kBatch=96; static constexpr double kSwing=7;       // seconds a gate takes
    struct Made { gfx::BufferHandle points[2], index[2]; std::uint32_t count[2]{}; std::size_t bytes=0; camp::V mid; double size=1, until=250; std::vector<hamlet::Wall> walls; hamlet::Form form; int step=-1, part=0, pose=-1; bool glass=false; };
    struct One { float x, y, z, turn, scale, seed; };
    struct Place { Vec up, x, y, at; double reach=0, level=0; std::array<double,2> mark{}; bool known=false, stands=false, shown=false, moved=false; std::vector<Made> forms; std::vector<std::vector<One>> list; std::vector<std::array<std::vector<One>,2>> drawn; hamlet::Gate gate; int steps=0; double open=0; bool wide=false, met=false, working=false; hamlet::crane::Arm arm; bool now(const Made& m) const { return (m.step<0 || m.step==int(std::lround(open*(steps-1)))) && (m.pose<0 || m.pose==arm.pose()); } };
    struct Block { float right[4], ahead[4], up[4], at[4], soil[4], more[4], clip[16], one[kBatch][4], two[kBatch][4]; };

    void build(int w) {
        auto& s=sites_[w]; hamlet::Site q=w==kFarm ? hamlet::farm() : w==kCrawler ? hamlet::crawler() : w==kShells ? shelltown::town() : hamlet::town(); s.forms.resize(q.forms.size()); s.list.assign(q.forms.size(),{}); s.drawn.assign(q.forms.size(),{});
        for (std::size_t i=0;i<q.forms.size();++i) { auto& m=s.forms[i]; m.form=std::move(q.forms[i]); const auto& n=m.form.near; m.mid=(n.low+n.high)*.5; const auto h=(n.high-n.low)*.5; m.size=std::sqrt(camp::dot(h,h)); m.until=lean_ ? m.form.until*.5 : m.form.until; m.walls=m.form.walls; m.step=m.form.step; m.part=m.form.part; m.pose=m.form.pose; m.glass=m.form.glass; s.steps=std::max(s.steps,m.step+1); } s.gate=q.gate;
        unsigned seed=1; for (const auto& o:q.stands) { double z=o.z-(o.x*o.x+o.y*o.y)/(2*radius_); s.list[std::size_t(o.form)].push_back({float(o.x),float(o.y),float(z),float(o.turn*planet::kPi/180),float(o.scale),float(hamlet::dice(seed++,5)*100)}); }
    }
    std::size_t load(gfx::Device& dev, Made& m) {
        std::size_t all=0; for (int l=0;l<2;++l) { auto& q=l ? m.form.far : m.form.near; if (q.index.empty()) continue; const auto p=q.packed(); gfx::BufferDesc b; b.type=gfx::BufferType::Vertex; b.size=p.size()*sizeof(hamlet::Point); b.data=p.data(); b.label="settlement"; m.points[l]=dev.createBuffer(b); all+=b.size;
            b.type=gfx::BufferType::Index; b.size=q.index.size()*4; b.data=q.index.data(); m.index[l]=dev.createBuffer(b); all+=b.size; m.count[l]=std::uint32_t(q.index.size()); }
        m.bytes=all; m.form=hamlet::Form{}; return all;
    }
    void drop(gfx::Device& dev) { for (auto* p:{&pipe_,&castPipe_,&panePipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto* s:{&shader_,&cast_}) { if (s->valid()) dev.destroyShader(*s); *s={}; } rooms_.shutdown(dev); }
    static void release(gfx::Device& dev, Place& s) { for (auto& m:s.forms) for (int l=0;l<2;++l) for (auto* b:{&m.points[l],&m.index[l]}) if (b->valid()) dev.destroyBuffer(*b); drain(s.forms); drain(s.list); drain(s.drawn); s.known=s.stands=s.shown=s.met=s.wide=false; s.open=0; }
    Vec over(const Place& s, double x, double y) const { return planet::normalize(s.up*radius_+s.x*x+s.y*y); }
    void sort(Place& s, const Frame& f, double pixel) {
        for (std::size_t k=0;k<s.forms.size();++k) { const auto& m=s.forms[k]; for (auto& l:s.drawn[k]) l.clear(); if (!s.now(m)) continue;
            for (const auto& o:s.list[k]) { const double c=std::cos(o.turn), q=std::sin(o.turn), mx=m.mid.x*o.scale, my=m.mid.y*o.scale, r=m.size*o.scale; const Vec mid=s.at+s.x*(o.x+mx*c-my*q)+s.y*(o.y+mx*q+my*c)+s.up*(o.z+m.mid.z*o.scale); const double d=std::max(planet::length(mid-f.eye)-r,0.); close_=std::min(close_,d<.5 ? .3 : d);
                if (2*r/std::max(d,1.)/pixel<.8 || f.needed(mid,r)<1) continue; s.drawn[k][d>m.until && m.count[1] ? 1 : 0].push_back(o); } }
    }
    static double hit(const hamlet::Wall& w, const One& p, double x, double y, double z, const double d[3]) {
        const double a=p.turn, c=std::cos(a), s=std::sin(a), k=p.scale; const double px=(x*c+y*s)/k-w.mid.x, py=(y*c-x*s)/k-w.mid.y, pz=z/k-w.mid.z, dx=(d[0]*c+d[1]*s)/k, dy=(d[1]*c-d[0]*s)/k, dz=d[2]/k;
        if (w.half.y<=0) { const double A=dx*dx+dy*dy, B=px*dx+py*dy, C=px*px+py*py-w.half.x*w.half.x, D=B*B-A*C; if (C<=0 || A<1e-15 || D<0) return -1; const double t=(-B-std::sqrt(D))/A; return t>0 && std::fabs(pz+dz*t)<w.half.z ? t : -1; }
        const double b=w.turn, e=std::cos(b), g=std::sin(b), o[3]{px*e+py*g,py*e-px*g,pz}, v[3]{dx*e+dy*g,dy*e-dx*g,dz}, h[3]{w.half.x,w.half.y,w.half.z}; double lo=-1e300, hi=1e300;
        for (int i=0;i<3;++i) { if (std::fabs(v[i])<1e-12) { if (std::fabs(o[i])>h[i]) return -1; continue; } const double t0=(-h[i]-o[i])/v[i], t1=(h[i]-o[i])/v[i]; lo=std::max(lo,std::min(t0,t1)); hi=std::min(hi,std::max(t0,t1)); } return lo>0 && lo<hi ? lo : -1;
    }
    void put(gfx::Device& dev, const Frame& f, const Place& s, const Made& m, int l, const std::vector<One>& all, const aiverse::render::mat4& clip) {
        if (all.empty() || !m.points[l].valid()) return; Block b{}; const auto set=[&](float* o, Vec v) { const auto q=f.toSceneAxis(v); o[0]=float(q.x/f.unit); o[1]=float(q.y/f.unit); o[2]=float(q.z/f.unit); };
        const auto o=f.toScene(s.at); set(b.right,s.x); set(b.ahead,s.y); set(b.up,s.up); b.at[0]=o.x; b.at[1]=o.y; b.at[2]=o.z; b.at[3]=float(f.unit); std::copy(spec_.soil,spec_.soil+3,b.soil); b.more[1]=&s==&sites_[kTown] ? 1.f : &s==&sites_[kShells] ? -1.f : -.6f; b.more[3]=&s==&sites_[kShells] ? 1.f : 0.f; b.more[2]=m.glass ? 1.f : 0.f; b.more[0]=float(2*std::tan(f.camera.fovY*.5)/f.height); std::memcpy(b.clip,clip.m,sizeof b.clip);
        dev.setVertexBuffer(m.points[l]); dev.setIndexBuffer(m.index[l]);
        for (std::size_t i=0;i<all.size();i+=kBatch) { const auto n=std::min<std::size_t>(kBatch,all.size()-i); for (std::size_t j=0;j<n;++j) { const auto& q=all[i+j]; const float one[4]{q.x,q.y,q.z,q.scale}, two[4]{std::cos(q.turn),std::sin(q.turn),q.seed,0}; std::copy(one,one+4,b.one[j]); std::copy(two,two+4,b.two[j]); } dev.setUniforms(0,&b,sizeof b); dev.drawIndexed(m.count[l],0,0,std::uint32_t(n)); }
    }

    std::function<void()> sun_; std::function<const Air*(int)> air_; Height height_; bool lean_=false, paged_=false; int air_at_=1, body_=-1; CrawlerRooms rooms_; double radius_=1; SettlementSpec spec_; std::string error_; std::array<Place,kSites> sites_; std::vector<One> some_; CastLog log_; double share_=1, close_=1e300;
    gfx::ShaderHandle shader_, cast_; gfx::PipelineHandle pipe_, castPipe_, panePipe_;

    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { vec4 cRight, cAhead, cUp, cAt, cSoil, cMore; mat4 cClip; vec4 cOne[96], cTwo[96]; };
)";
    static constexpr const char* kCast=R"(
layout(location=0) in vec3 a_at;
void main(){ vec4 o=cOne[gl_InstanceID], t=cTwo[gl_InstanceID]; vec3 p=a_at*o.w; p=vec3(p.x*t.x-p.y*t.y,p.x*t.y+p.y*t.x,p.z)+o.xyz; gl_Position=cClip*vec4(cAt.xyz+cRight.xyz*p.x+cAhead.xyz*p.y+cUp.xyz*p.z,1.); }
)";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_c; layout(location=3) in vec2 a_uv; layout(location=4) in vec4 a_l;
out vec3 v_pos; out vec3 v_n; out vec3 v_own; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky; out vec4 v_c; out vec4 v_l; out vec2 v_uv; flat out vec2 v_stuff; flat out vec2 v_turn;
void main(){ vec4 o=cOne[gl_InstanceID], t=cTwo[gl_InstanceID]; vec3 p=a_at*o.w, n=a_n.xyz/127.5-1.; p=vec3(p.x*t.x-p.y*t.y,p.x*t.y+p.y*t.x,p.z)+o.xyz; n=vec3(n.x*t.x-n.y*t.y,n.x*t.y+n.y*t.x,n.z);
  vec3 s=cAt.xyz+cRight.xyz*p.x+cAhead.xyz*p.y+cUp.xyz*p.z, up=normalize(cAt.xyz*cAt.w+aEye.xyz); float mu=dot(up,aTo.xyz);
#ifdef SUNS
  airUp=up;
#endif
  v_pos=s; v_own=a_at*o.w; v_n=normalize(cRight.xyz*n.x+cAhead.xyz*n.y+cUp.xyz*n.z); v_c=vec4(a_c.rgb*a_c.rgb,a_c.a); v_l=a_l; v_uv=a_uv*o.w; v_stuff=vec2(a_n.w,t.z); v_turn=t.xy;
  v_sun=airSun(max(length(s*cAt.w+aEye.xyz),aSize.x),mu)*.31830989; v_sky=airSky(mu)*.31830989; airThrough(normalize(s),length(s)*cAt.w,v_haze,v_left); gl_Position=u_viewProj*vec4(place(s),1.); }
)";
    // Stuffs of HamletKit.h: 0 plaster, 1 stone, 2 rust, 3 metal, 4 rubber, 5 paint, 6 cloth, 7 glass, 8 lamp, 9 earth, 10 wood, 11 dark.
    static constexpr const char* kFragment=R"(
in vec3 v_pos; in vec3 v_n; in vec3 v_own; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; in vec4 v_c; in vec4 v_l; in vec2 v_uv; flat in vec2 v_stuff; flat in vec2 v_turn;
layout(location=0) out vec4 o_color;
float dice(vec3 i){ i=mod(i,289.); return fract(sin(dot(i,vec3(127.1,311.7,74.7)))*4375.8547); }
float speck(vec3 p){ vec3 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(mix(dice(i),dice(i+vec3(1,0,0)),f.x),mix(dice(i+vec3(0,1,0)),dice(i+vec3(1,1,0)),f.x),f.y),mix(mix(dice(i+vec3(0,0,1)),dice(i+vec3(1,0,1)),f.x),mix(dice(i+vec3(0,1,1)),dice(i+vec3(1,1,1)),f.x),f.y),f.z); }
float many(vec3 p){ return speck(p)*.55+speck(p*2.13+7.)*.28+speck(p*4.7+3.)*.17; }
float line(float x,float step,float w,float foot){ float d=abs(fract(x/step+.5)-.5)*step, a=max(foot,w); return smoothstep(a,a*.35,d)*min(w/a,1.); }
float kFoot;
// Where plaster has come off and the bricks of mud show, 0..1; `old`: how old the house is.
float fell(vec3 p,float old){ return smoothstep(.745-.09*cMore.y-.075*old,.775-.09*cMore.y-.075*old,many(p*.75+40.)+.10*(speck(p*6.3)-.5)); }
float bricks(vec3 p){ float r=floor(p.z/.13), x=(p.x+p.y*1.013)/.36+.5*mod(r,2.)+.1*dice(vec3(r,1.,7.)); vec2 e=abs(fract(vec2(p.z/.13,x))-.5)*vec2(.13,.36); return smoothstep(.0,.016,min(.065-e.x,.18-e.y)); }
// The skin of each stuff as a height in metres at a place of the thing; its slope tilts the normal.
float skin(int s,vec3 p,float near,float close){ float h=0.;
  if(s==0||s==1||s==9){ h=.022*many(p*1.7)+near*.007*speck(p*9.)+close*(.0022*speck(p*46.)+.0008*speck(p*140.)); if(cMore.w>.5&&s<2&&kFoot<.06) { vec3 q=vec3(p.x*.8+p.y*.6,p.y*.8-p.x*.6+p.z*.31,p.z*1.4); h-=smoothstep(.06,.02,kFoot)*(.010*smoothstep(.52,.92,many(q*4.1))+.006*smoothstep(.55,.95,many(q*12.7+5.))); } if(s==0&&kFoot<.05){ float f=fell(p,fract(v_stuff.y*5.31)); h+=smoothstep(.05,.015,kFoot)*f*(-.035+.012*bricks(p)); } }
  else if(s==2){ h=.010*speck(p*.8)+near*.004*many(p*7.)+close*.0012*speck(p*60.); }
  else if(s==5||s==3) h=.002*speck(p*1.6)+close*.0005*speck(p*50.);
  else if(s==6) h=.05*speck(p*vec3(3.,3.,.8))+close*.001*speck(p*90.);
  else if(s==10) h=near*.004*speck(p*vec3(26.,26.,2.));
  return h; }
// A pane the desert has blown at for years: sand along its foot and in its corners, a film with streaks of old rain, a place in the middle where a sleeve has gone round.
// v_c.rgb: width and height in metres, how dirty. Seen from both sides; premultiplied.
void pane(vec3 up,vec3 v){
  vec2 size=v_c.rg, q=v_uv, e=min(q,size-q); float seed=floor(q.x*0.+size.x*97.+v_own.y*2.+v_own.x), dirt=v_c.b, far=length(v_pos)*cAt.w; vec3 w=vec3(q,seed*3.7), out_=normalize(v_n), n=dot(out_,v)<0.?-out_:out_;
  float grain=mix(speck(w*vec3(170.,170.,1.)),.5,smoothstep(1.5,6.,far)), rough=many(w*vec3(9.,9.,1.)), wave=many(w*vec3(4.,1.,1.)+7.);
  float foot=smoothstep(.17,-.02,q.y-.20*(wave-.38)-.06*dirt), corner=smoothstep(.24,.03,length(e)-.10*(rough-.4)), rim=smoothstep(.075,.0,min(e.x,e.y)-.03*(rough-.4)), film=.09+.30*dirt*rough+.12*smoothstep(.45,.75,many(w*vec3(2.3,2.3,1.)+3.));
  float runs=smoothstep(.56,.72,speck(vec3(q.x*46.,q.y*1.6,seed))*.65+speck(vec3(q.x*15.,q.y*.7,seed+4.))*.35)*smoothstep(size.y,.35*size.y,q.y);
  vec2 c=(q-size*vec2(.50+.10*sin(seed),.57))/(size*vec2(.45,.40)); float round_=length(c)+.35*(rough-.5), wiped=smoothstep(1.12,.72,round_), arcs=smoothstep(.45,.7,speck(vec3(length(c+vec2(0.,1.6))*26.,atan(c.x,c.y+1.6)*2.,seed)));
  film=mix(film+.46*runs*(.5+dirt),.045+(.10+.22*arcs)*dirt,wiped); film+=.20*smoothstep(.10,.0,abs(round_-1.03))*(.4+dirt); float cover=clamp(1.-(1.-film)*(1.-.95*foot)*(1.-.75*corner)*(1.-.65*rim),0.,.97); cover=clamp(cover*(.82+.36*grain),0.,.98);
  float mu=dot(up,aTo.xyz), day=smoothstep(-.02,.04,mu), fall=dot(out_,aTo.xyz), shade=fall>-.2?sunShade(v_pos,out_):0.; bool within=dot(out_,v)<0.;
  vec3 ground=cSoil.rgb*(v_sun*max(mu,0.)+v_sky), sand=mix(cSoil.rgb*1.12,vec3(.23,.16,.105),.30*speck(w*vec3(5.,5.,1.)+2.)), lit=v_sun*max(fall,0.)*shade*day*(within?.55:1.)+(v_sky*(.5+.5*dot(out_,up))+ground*.45)*(within?.6:1.);
  float nv=clamp(dot(n,v),.02,1.), F=.10+.90*pow(1.-nv,5.); vec3 re=reflect(-v,normalize(n+.012*(vec3(speck(w*3.),speck(w*3.+5.),speck(w*3.+9.))-.5))), sky, T; float t=dot(re,up); airHaze(normalize(re+up*max(.02-t,0.)),1e30,sky,T);
  vec3 seen=mix(ground*1.1,sky,smoothstep(-.03,.04,t)); if(within) seen*=.12; float spot=pow(max(dot(re,aTo.xyz),0.),1400.)*shade*day; float clear=1.-cover; F*=.25+.75*clear;
  vec3 c3=sand*lit*cover+seen*F*1.25+(within?vec3(0.):v_sun*3.14159265*(spot*24.*clear+pow(max(dot(re,aTo.xyz),0.),26.)*.05*cover))+vec3(1.,.66,.36)*v_l.g*.02; float a=1.-(1.-cover)*(1.-F)*.90;
  o_color=vec4(rtsEncodeScene(c3*v_left+v_haze*a),a);
}
void main(){
  if(cMore.z>.5){ pane(normalize(cAt.xyz*cAt.w+aEye.xyz),-normalize(v_pos)); return; }
  int s=int(v_stuff.x+.5); vec3 up=normalize(cAt.xyz*cAt.w+aEye.xyz), v=-normalize(v_pos), n=normalize(v_n), skew=cross(dFdx(v_pos)*cAt.w*256.,dFdy(v_pos)*cAt.w*256.), face=dot(skew,skew)>1e-24?normalize(skew):n;
  kFoot=length(v_pos)*cAt.w*cMore.x; float foot=kFoot; if(foot>.05) face=n; if(dot(face,v)<0.) face=-face; if(dot(n,face)<0.) n=-n;
  vec3 p=v_own+vec3(v_stuff.y*3.7,v_stuff.y*1.3,0.); float near=smoothstep(.06,.015,foot), close=smoothstep(.008,.0018,foot), rough=mix(.95,.3,v_c.a), metal=0.; vec3 base=v_c.rgb;
  { float e=max(foot*1.2,.004); float h0=skin(s,p,near,close); vec3 g=(vec3(skin(s,p+vec3(e,0,0),near,close),skin(s,p+vec3(0,e,0),near,close),skin(s,p+vec3(0,0,e),near,close))-h0)/e; g=vec3(g.x*v_turn.x-g.y*v_turn.y,g.x*v_turn.y+g.y*v_turn.x,g.z); vec3 w=(cRight.xyz*g.x+cAhead.xyz*g.y+cUp.xyz*g.z)*cAt.w; n=normalize(n-(w-n*dot(w,n))*(.4+1.2*v_l.a)*smoothstep(.5,.05,foot)); }
  float lift=dot(n,up), stand=1.-smoothstep(.5,.85,abs(lift)), a=many(p*.55), b=many(p*3.1), z=v_own.z, dirt=v_l.b; float runs=speck(vec3(p.xy*5.,p.z*.35))*.6+speck(vec3(p.xy*17.,p.z*.8))*.4;
  if(s==0){      // plaster: hands of different years, stains, runs under every edge, holes to the wall behind, hair cracks
    float old=fract(v_stuff.y*5.31), hue=fract(v_stuff.y*3.77); base*=hue<.3?vec3(1.10,1.06,1.):hue<.62?vec3(.98,.93,.85):hue<.85?vec3(.90,.84,.78):vec3(1.,.86,.70); base*=.74+.44*a+.22*(b-.5);
    base=mix(base,vec3(.45,.33,.215),(.25+.5*old)*smoothstep(.42,.72,many(p*.45+11.))); base=mix(base,base*vec3(.50,.41,.33),stand*(.35+.65*dirt)*smoothstep(.50,.74,runs+.10*(a-.5))*(.35+.55*old)); base*=1.-.34*stand*smoothstep(1.5,.1,z+1.2*(b-.5))*(.4+.6*old);
    float mended=smoothstep(.66,.70,speck(vec3((p.x+p.y)*.55,3.,p.z*.6)+floor(v_stuff.y*9.))+.10*(b-.5)); base=mix(base,vec3(.60,.50,.38),mended*.30*stand*(1.-.75*cMore.w)); base*=1.-smoothstep(.55,.95,lift)*(.10+.30*smoothstep(.45,.7,many(p*.8+3.)));
    float f=fell(p,old), rim=smoothstep(.0,.4,f)*(1.-smoothstep(.6,1.,f)); vec3 mud=vec3(.40,.275,.17)*(.72+.5*speck(p*vec3(3.,3.,7.7)))*mix(1.,.55+.45*bricks(p),smoothstep(.05,.012,foot)); base=mix(base,mud,f*(.35+.65*stand)); base*=1.-.35*rim*near;
    float cv=speck(p*1.3+speck(p*7.)*.35)-.5, cr=abs(cv)/max(fwidth(cv),1e-6)*foot; base*=1.-.45*smoothstep(max(.0022,foot),.0005,cr)*smoothstep(.007,.002,foot)*smoothstep(.42,.55,a)*smoothstep(.50,.62,speck(p*2.7+9.))*(1.-f); }
  else if(s==1){ float row=floor(p.z/.42); vec2 q=vec2(p.x+p.y,0.); float j=max(line(p.z,.42,.012,foot),line(q.x+row*.37,.86,.012,foot)); base*=(.82+.3*dice(vec3(row,floor((q.x+row*.37)/.86+.5),2.)))*(.8+.4*a); base*=1.-.5*j*near; base=mix(base,base*.6,stand*dirt*smoothstep(.5,.8,runs)); }
  else if(s==2){      // iron that has rusted for a hundred years: brown, red and olive side by side, everything drawn out downwards by rain and sand, bare dark spots, rivets along the seams
    vec2 q=v_uv; vec3 tall=vec3(p.xy*1.1,p.z*.33); float fine=speck(p*7.), wide=many(tall), cloud=many(p*.33+5.); base*=.70+.62*wide; base*=.78+.44*fine*mix(.4,1.,near); base=mix(base,base*vec3(1.55,1.18,.95),smoothstep(.50,.78,many(tall*1.9+17.))*.7*stand); base=mix(base,vec3(.040,.026,.020),smoothstep(.56,.82,many(tall*1.25+31.))*.36); base*=.72+.56*smoothstep(.3,.7,cloud); base=mix(base,vec3(.43,.215,.062)*(.7+.5*fine),smoothstep(.56,.66,many(p*.42+vec3(3.,9.,21.))+.10*(fine-.5))*.62*smoothstep(8.,17.,z)*stand); base=mix(base,vec3(.17,.11,.062),smoothstep(.50,.75,many(p*.21+13.))*.20);
    base=mix(base,base*.45,smoothstep(.54,.84,runs)*.6*stand); base=mix(base,vec3(.20,.125,.075),smoothstep(.66,.84,many(p*2.7+5.))*.30); float own=dice(floor(v_c.rgb*3000.+.5)), sheet=2.3+1.1*own, cut=abs(fract(q.y/sheet+.5)-.5)*sheet, row=floor(q.y/sheet+.5); base*=1.-.62*smoothstep(.022,.006,cut)*smoothstep(.02,.006,foot); base*=.80+.40*fract(sin(floor(q.y/sheet)*37.1+own*91.)*431.); base=mix(base,base*.55,smoothstep(.9,0.,sheet*(1.-fract(q.y/sheet)))*smoothstep(.4,.7,many(vec3(p.xy*5.,row)))*.6*stand); vec2 r=vec2(q.x,abs(fract(q.y/.24+.5)-.5)*.24); float rivet=smoothstep(.016,.011,length(vec2(q.x-.07,r.y)))*smoothstep(.007,.003,foot); base=mix(base,base*1.7+.01,rivet*.6); rough=.80+.14*b; metal=.10*(1.-smoothstep(.4,.7,a)); }
  else if(s==5||s==3){ float chip=smoothstep(.56,.64,many(p*2.3)+.12*(speck(p*19.)-.5)+.25*(dirt-.4)); base*=.85+.3*a; float seam=max(line(v_uv.x,1.1,.005,foot),line(v_uv.y,.8,.005,foot)); base*=1.-.5*seam; base=mix(base,s==5?vec3(.17,.105,.07):vec3(.16,.085,.05),chip*(s==5?.85:.55)*dirt*1.6); base=mix(base,base*.55,stand*dirt*smoothstep(.5,.8,runs)*.7); metal=s==3?.75*(1.-chip):0.; rough=mix(rough,.9,chip); }
  else if(s==6) base*=.8+.35*a; else if(s==9){ base=mix(base,cSoil.rgb*1.04,.75)*(.97+.16*(a-.5)+.08*(b-.5)); rough=.97; }
  else if(s==10){ base*=.6+.6*speck(p*vec3(22.,22.,1.6)); rough=.85; } else if(s==4){ base*=.75+.5*b; rough=.93; } else if(s==7) rough=.10;
  // The dust of the place: thick at the foot, on every ledge, in the lee.
  float wind=many(p*1.1), low=smoothstep(1.3,-.1,z+.8*(wind-.5)), lies=smoothstep(.45,.95,lift); float dust=s==9?0.:clamp(low*.55*(.4+wind)+lies*.62*(.35+wind)+.05,0.,.9)*(s==8||s==7||s==11?.3:s==6?.5:1.)*mix(.45,1.,v_l.r); base=mix(base,cSoil.rgb*1.08,dust); metal*=1.-dust; rough=mix(rough,.96,dust);
  float open=v_l.r, mu=dot(up,aTo.xyz), day=smoothstep(-.02,.04,mu), night=smoothstep(.06,-.06,mu), nl=max(dot(n,aTo.xyz),0.)*smoothstep(-.02,.10,dot(face,aTo.xyz)), shade=nl>0.&&open>.02?sunShade(v_pos,face):0., nv=clamp(dot(n,v),.02,1.);
  // Pits and rooms: the sky comes in from above, the lit walls and the ground give some of it back, lamps do the rest.
  vec3 ground=cSoil.rgb*(v_sun*max(mu,0.)+v_sky), diffuse=v_sun*nl*shade*day+open*(v_sky*(.5+.5*lift)+ground*(lift<0.?.55-.02*lift-.25*lift*lift:.55-.45*lift)*(lift<0.?.72:1.)+ground*(.25+.75*smoothstep(.04,.4,open))*(1.-open));
  vec3 F0=mix(vec3(.04),base,metal), h=normalize(v+aTo.xyz); float al=max(rough*rough,.01), a2=al*al, nh=max(dot(n,h),0.), D=a2/(3.14159265*pow(nh*nh*(a2-1.)+1.,2.)), k=al*.5, vis=.25/((nv*(1.-k)+k)*(max(nl,.001)*(1.-k)+k)); vec3 F=F0+(1.-F0)*pow(1.-max(dot(h,v),0.),5.);
  vec3 re=reflect(-v,n); float t=dot(re,up), wide=.05+rough*.9; vec3 seen=mix(ground,v_sky*mix(1.5,1.05,smoothstep(0.,.7,t)),smoothstep(-wide,wide,t))*open, Fs=F0+(max(vec3(1.-rough),F0)-F0)*pow(1.-nv,5.);
  vec3 c=base*(1.-metal)*diffuse+seen*Fs*.8+v_sun*3.14159265*min(D*vis,40.)*F*nl*shade*day;
#ifdef SUNS
  c+=base*(1.-metal)*moreLight(v_pos,n,face,v,.12,1.,1.)*smoothstep(.02,.2,open);
#endif
  vec3 warm=vec3(1.,.66,.36); c+=(base*(1.-metal)+F0*.3)*warm*v_l.g*(.62-.30*night)*(.75+.25*speck(p*.7));
  if(s==8) c=v_c.rgb*(.9+2.2*night)*(1.-.5*dust); if(s==7) c+=warm*night*.35*(.6+.4*speck(p*1.3));
  if(aTorch.x>0.) c+=(base*(1.-metal)+F0*.4*metal)*torchOn(v_pos,n,face,cAt.w);
  o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.);
}
)";
};

} // namespace genesis::world
