#pragma once
// A layer of the world viewer: what moves in a settlement besides its people (docs/town-life.md): the carriers of Haul.h with their masts, threads and burrows, the smoke
// and steam over the fires, motes of living light, and the small lights that are all one sees of the traffic from afar. Who walks beside a carrier is a Beast of Herd.h.
//
//   auto b=std::make_unique<Bustle>(sun, air, height); b->set(body, radius, up, east, north, craft, haul.strong(), haul.body());
//   b->haul=&haul; b->reeks=...; b->wind={2,1};                    once a frame; metres of the town, x east, z north
#include "Air.h"
#include "Haul.h"
#include "Layer.h"
#include "Reeks.h"
#include "Shade.h"
#include "Suns.h"
#include "Volume.h"
#include "BorneForm.h"
#include "engine/render/Shaders.h"
#include <cstring>
#include <functional>
#include <string>

namespace genesis::world {
namespace borne=aiverse::genesis::borne;
namespace gfx=aiverse::gfx;

class Bustle final : public Layer {
public:
    using Height=std::function<double(int body, Vec direction)>;      // of the ground over the radius, m; NaN while nobody knows
    const Haul* haul=nullptr; std::vector<Reek> reeks; std::vector<Dwellers::Held> held; nation::Point wind{1.4,.6}; std::array<float,3> glow{.4,1,.6};      // wind: m/s; glow: of the motes
    static constexpr double kSeen=9000;                               // metres from which on nothing of this is drawn
    Bustle(std::function<void()> sun, std::function<const Air*(int)> air, Height height, bool lean=false, bool paged=false) : sun_(std::move(sun)), air_(std::move(air)), height_(std::move(height)), lean_(lean), paged_(paged) {}
    const char* name() const override { return "bustle"; }
    const std::string& error() const { return error_; }
    int host() const override { return body_; }
    void set(int body, double radius, Vec up, Vec east, Vec north, nation::Craft craft, bool strong, double size, const cart::Cart& cart={}) { const bool other=craft!=craft_ || strong!=strong_ || cart.id!=cart_.id || cart.loadKg!=cart_.loadKg || cart.wheelM!=cart_.wheelM || cart.hull!=cart_.hull || cart.way!=cart_.way; cart_=cart; body_=body; radius_=radius; up_=planet::normalize(up); x_=east; y_=north; size_=size; craft_=craft; strong_=strong; stale_|=other; }
    /// What the people carry by hand in this year (src/BorneWays.h), as tall as they are.
    void bear(const std::vector<borne::Burden>& all, double year, double tall) { for (int k=0;k<borne::kLoads;++k) { const auto* b=borne::on(all,year,borne::Load(k)); const auto now=b ? *b : borne::Burden{}; auto& was=burdens_[std::size_t(k)]; stale_|=std::memcmp(&now,&was,sizeof now)!=0 || tall!=tall_; was=now; } tall_=tall; }
    std::size_t triangles() const { return drawn_; }

    bool init(gfx::Device& dev) override {
        const bool many=paged_ || Suns::many>0; at_=many ? 4 : 1; const std::string apart=Suns::many ? "#define SUNS_APART\n" : "", head=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+apart, v=head+airGlsl(at_)+kBlock+kVertex, f=std::string(AIVERSE_GLSL_FRAME)+apart+airGlsl(at_)+kBlock+(many ? pagedShadowGlsl()+sunsShade("cAt.w") : std::string(kShadowGlsl))+kFragment, c=std::string(kBlock)+kCast;
        gfx::ShaderDesc d; d.uniformSlots=many ? kSunUniforms : 3; d.textureSlots=many ? kSunTextures : 4; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.label="bustle"; shader_=dev.createShader(d); if (!shader_.valid()) return fail(dev,"bustle");
        d.uniformSlots=1; d.textureSlots=0; d.glslVertex=c.c_str(); d.glslFragment="void main(){}\n"; d.label="bustle, shadow"; cast_=dev.createShader(d); if (!cast_.valid()) return fail(dev,"bustle, shadow");
        const std::string pv=head+airGlsl(1)+kPuffBlock+kPuffVertex, pf=std::string(AIVERSE_GLSL_FRAME)+kPuffBlock+kPuffFragment; d.uniformSlots=3; d.textureSlots=4; d.glslVertex=pv.c_str(); d.glslFragment=pf.c_str(); d.label="bustle, smoke"; puff_=dev.createShader(d); if (!puff_.valid()) return fail(dev,"bustle, smoke");
        gfx::PipelineDesc p; p.shader=shader_; p.stride=sizeof(hamlet::Point); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="bustle"; p.attrCount=5;
        p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4,12}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,16}; p.attrs[3]={3,gfx::VertexFormat::Float2,20}; p.attrs[4]={4,gfx::VertexFormat::UByte4N,28}; pipe_=dev.createPipeline(p);
        p.shader=cast_; p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; p.label="bustle, shadow"; castPipe_=dev.createPipeline(p);
        gfx::PipelineDesc q; q.shader=puff_; q.stride=8; q.indexType=gfx::IndexType::UInt32; q.cull=gfx::CullMode::None; q.blend=gfx::BlendMode::Premultiplied; q.depthWrite=false; q.label="bustle, smoke"; q.attrCount=1; q.attrs[0]={0,gfx::VertexFormat::Float2,0}; puffPipe_=dev.createPipeline(q); if (!pipe_.valid() || !castPipe_.valid() || !puffPipe_.valid()) return fail(dev,"bustle: pipelines");
        static constexpr float corners[8]{-1,-1,1,-1,1,1,-1,1}; static constexpr std::uint32_t order[6]{0,1,2,0,2,3}; gfx::BufferDesc b; b.size=sizeof corners; b.data=corners; b.label="bustle, smoke"; corners_=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=sizeof order; b.data=order; order_=dev.createBuffer(b); stale_=true; return true;
    }
    bool suns(gfx::Device& dev) override { dev.waitIdle(); drop(dev); return init(dev); }
    void shutdown(gfx::Device& dev) override { drop(dev); }
    void rest(gfx::Device& dev, int body) override { if (body==body_) { release(dev); stale_=true; } }

    void prepare(gfx::Device& dev, const Frame& f) override {
        for (auto& l:list_) l.clear(); lights_.clear(); smoke_.clear(); drawn_=0; if (f.body!=body_) return; const double off=planet::length(f.eye-up_*radius_); if (off>kSeen+radius_*.02+(haul ? haul->town().radius : 0)) return; pixel_=2*std::tan(f.camera.fovY*.5)/f.height;
        if (stale_) { release(dev); for (int p=0;p<kAll;++p) load(dev,p); stale_=false; }
        if (haul) { for (const auto& w:haul->all()) if (w.out>.01) carrier(f,w); still(f); }
        for (const auto& h:held) { const int part=kBorne+2*int(h.what)+h.full; if (reach_[std::size_t(part)]>0) add(f,part,{h.x,h.z,ground(h.x,h.z)+h.lift},about({0,0,1},planet::kPi/2-h.turn),h.size,h.size,float(Haul::dice(h.id,41)),0,true); }
        puffs(f);
    }
    void casts(const Frame& f, Casts& out) override { movers(f,out.moving); }
    void movers(const Frame& f, std::vector<Casts::Ball>& out) const override { if (f.body==body_) for (const auto& l:list_) for (const auto& o:l) if (o.moves && o.away<900) out.push_back({o.at,o.size}); }
    void shadow(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return; bool any=false; for (int p=0;p<kAll;++p) { some_.clear(); for (const auto& o:list_[std::size_t(p)]) if ((o.moves ? f.column.moves() : f.column.still()) && o.size>f.column.texel*.75 && f.column.meets(o.at-f.eye,o.size)) some_.push_back(&o); if (some_.empty()) continue; if (!any) { any=true; dev.setPipeline(castPipe_); } put(dev,f,p,f.sunClip); }
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return; const Air* a=air_(body_); if (!a || !a->sheets) return; bool any=false; for (int p=0;p<kAll;++p) { some_.clear(); for (const auto& o:list_[std::size_t(p)]) if (o.seen) some_.push_back(&o); if (some_.empty()) continue; if (!any) { any=true; dev.setPipeline(pipe_); sun_(); a->bind(dev,at_); } drawn_+=put(dev,f,p,{}); }
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || (smoke_.empty() && lights_.empty())) return; const Air* a=air_(body_); if (!a || !a->sheets) return; dev.setPipeline(puffPipe_); sun_(); a->bind(dev,1); dev.setVertexBuffer(corners_); dev.setIndexBuffer(order_); PuffBlock b{}; const auto set=[&](float* o, Vec v) { const auto q=f.toSceneAxis(v); o[0]=float(q.x/f.unit); o[1]=float(q.y/f.unit); o[2]=float(q.z/f.unit); };
        set(b.up,up_); set(b.wind,x_*wind.x+y_*wind.z); b.up[3]=float(std::fmod(f.seconds,3600.)); b.wind[3]=float(f.unit); for (int i=0;i<3;++i) b.hue[i]=glow[std::size_t(i)]; b.hue[3]=float(pixel_); const auto tint=wain::hues(craft_).glow; b.lamp[0]=float(tint.r); b.lamp[1]=float(tint.g); b.lamp[2]=float(tint.b);
        const auto go=[&](const std::vector<Puff>& all, int each) { b.lamp[3]=float(each); for (std::size_t i=0;i<all.size();i+=kPlumes) { const auto n=std::min<std::size_t>(kPlumes,all.size()-i); for (std::size_t j=0;j<n;++j) { std::copy(all[i+j].at,all[i+j].at+4,b.one[j]); std::copy(all[i+j].how,all[i+j].how+4,b.two[j]); } dev.setUniforms(0,&b,sizeof b); dev.drawIndexed(6,0,0,std::uint32_t(n)*std::uint32_t(each)); } }; go(smoke_,lean_ ? 14 : 26); go(lights_,1);
    }
    double nearest(int body, Vec eye, double) override { if (body!=body_) return 1e300; double d=1e300; for (const auto& l:list_) for (const auto& o:l) d=std::min(d,planet::length(o.at-eye)-o.size); return std::max(d,.25); }

    /// What was drawn within `r` metres of a place in the last picture, from its side, `turn`: the way it goes, radians from the north to the east. For a press: the parts are made once more.
    Outline side(Vec at, double r, double turn) const {
        std::vector<std::array<double,2>> all; const Vec along=x_*std::sin(turn)+y_*std::cos(turn); const auto near=[&](const One& o) { return o.size<=r && planet::length(o.at-at)<=r; };
        for (int p=0;p<wain::kParts;++p) { const auto& list=list_[std::size_t(p)]; if (std::none_of(list.begin(),list.end(),near)) continue; const auto m=wain::make(wain::Part(p),craft_,strong_); for (const auto& o:list) { if (!near(o)) continue;
            for (const auto i:m.index) { const auto& q=m.points[i]; const V v=spun(o.turn,V{double(q.x)*o.scale,double(q.y)*o.scale,double(q.z)*o.stretch}); const Vec w=o.at-at+x_*v.x+y_*v.y+up_*v.z; all.push_back({planet::dot(w,along),planet::dot(w,up_)}); } } }
        return Outline::of(all.size(),[&](std::size_t i) { return all[i]; });
    }

private:
    static constexpr int kBatch=96, kPlumes=48, kLevels=3; static constexpr double kCells[kLevels]{0,24,9};      // kCells: corners along half of a thing, from the finest level on; 0: as it was made
    struct Turn { double w=1, x=0, y=0, z=0; };
    struct One { Vec at; Turn turn; double scale=1, stretch=1, size=1, away=0; float seed=0, light=0; bool moves=true, seen=true; };
    struct Block { float right[4], ahead[4], up[4], at[4], more[4], clip[16], one[kBatch][4], two[kBatch][4], three[kBatch][4]; };
    struct Puff { float at[4], how[4]; };
    struct PuffBlock { float up[4], wind[4], hue[4], lamp[4], one[kPlumes][4], two[kPlumes][4]; };
    using V=camp::V;

    bool fail(gfx::Device& dev, const char* what) { error_=std::string(what)+": "+std::string(dev.lastError()); return false; }
    void release(gfx::Device& dev) { for (int p=0;p<kAll;++p) for (auto* b:{&points_[p],&index_[p]}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; } }
    void drop(gfx::Device& dev) { release(dev); for (auto* b:{&corners_,&order_}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; } for (auto* p:{&pipe_,&castPipe_,&puffPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto* s:{&shader_,&cast_,&puff_}) { if (s->valid()) dev.destroyShader(*s); *s={}; } }
    void load(gfx::Device& dev, int p) { const bool own=p>=kBorne; if (own) { reach_[std::size_t(p)]=0; count_[std::size_t(p)]={}; if (!burdens_[std::size_t((p-kBorne)/2)].any) return; } auto m=own ? wain::borneBy(burdens_[std::size_t((p-kBorne)/2)],tall_,(p-kBorne)%2) : wain::make(wain::Part(p),craft_,strong_,cart_); if (m.index.empty()) return; const auto q=m.packed(); gfx::BufferDesc b; b.type=gfx::BufferType::Vertex; b.size=q.size()*sizeof(hamlet::Point); b.data=q.data(); b.label="bustle"; points_[p]=dev.createBuffer(b); double r=0; for (const auto& o:m.points) r=std::max(r,std::sqrt(double(o.x)*o.x+double(o.y)*o.y+double(o.z)*o.z)); reach_[std::size_t(p)]=r;
        auto all=m.index; auto& part=count_[std::size_t(p)]; part[0]={0,std::uint32_t(all.size())}; for (int k=1;k<kLevels;++k) { const auto less=wain::coarse(m,r/kCells[k]); part[std::size_t(k)]={std::uint32_t(all.size()),std::uint32_t(less.size())}; all.insert(all.end(),less.begin(),less.end()); }
        b.type=gfx::BufferType::Index; b.size=all.size()*4; b.data=all.data(); index_[p]=dev.createBuffer(b); }
    /// How finely a thing is drawn: a corner less where two of them would fall into one pixel.
    int level(const One& o) const { const double wide=2*o.size/std::max(o.away,.1)/pixel_; int k=0; while (k+1<kLevels && wide<2*kCells[k+1]) ++k; return k; }

    static Turn times(Turn a, Turn b) { return {a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z,a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w}; }
    static Turn about(V axis, double a) { const double s=std::sin(a/2); return {std::cos(a/2),axis.x*s,axis.y*s,axis.z*s}; }
    static V spun(Turn q, V p) { using namespace camp; const V u{q.x,q.y,q.z}, t=cross(u,p)*2.; return p+t*q.w+cross(u,t); }
    /// The turn that lays the x axis along `to`.
    static Turn along(V to) { to=camp::unit(to); const double yaw=std::atan2(to.y,to.x), pitch=std::asin(std::clamp(to.z,-1.,1.)); return times(about({0,0,1},yaw),about({0,1,0},-pitch)); }
    double ground(double x, double z) const { const double h=height_(body_,planet::normalize(up_*radius_+x_*x+y_*z)); return std::isfinite(h) ? h : 0; }
    /// A point of the town in the axes of the body: metres east and north, height over the radius.
    Vec at(double x, double z, double h) const { return planet::normalize(up_*radius_+x_*x+y_*z)*(radius_+h); }
    /// p: metres of the town, z their height over the radius.
    One* add(const Frame& f, int part, V p, Turn q, double scale, double stretch, float seed, float light, bool moves, double big=0) {
        One o; o.at=at(p.x,p.y,p.z); o.turn=q; o.scale=scale; o.stretch=stretch; o.size=big>0 ? big : reach_[std::size_t(part)]*std::max(scale,stretch); o.away=std::max(planet::length(o.at-f.eye)-o.size,0.); if (2*o.size/std::max(o.away,1.)/pixel_<1.6) return nullptr; o.seen=f.needed(o.at,o.size)>=1; if (!o.seen && o.away>400) return nullptr; o.seed=seed; o.light=light; o.moves=moves; list_[std::size_t(part)].push_back(o); return &list_[std::size_t(part)].back();
    }
    void light(const Frame& f, V p, double wide, double bright) { const Vec a=at(p.x,p.y,p.z); if (f.needed(a,2)<1) return; const auto s=f.toScene(a); lights_.push_back({{s.x,s.y,s.z,float(wide)},{3,float(bright),0,0}}); }

    void carrier(const Frame& f, const Haul::Wain& w) {
        using C=nation::Carry; const double base=w.level ? 0 : ground(w.x,w.z), k=w.size; const Turn yaw=about({0,0,1},planet::kPi/2-w.turn), q=times(times(yaw,about({0,1,0},-w.pitch)),about({1,0,0},w.roll)); const V o{w.x,w.z,base+w.lift}; const float seed=float(Haul::dice(w.id,40)); const auto on=[&](V p) { using namespace camp; return o+spun(q,p*k); }; const auto part=[&](int p, V p0, Turn t, double much=1) { return add(f,p,on(p0),t,k*much,k*much,seed,1,true); };
        V lamp{.95,0,.8}; double wide=.16; switch (w.kind) {
        case C::Hoops: { const double R=wain::kRimR+.02; const Turn stand=times(yaw,about({1,0,0},w.roll)); const V mid{0,0,R}; part(wain::kRim,mid,times(stand,about({0,1,0},w.walked/(R*k)))); part(wain::kHoop,mid,times(stand,about({0,1,0},.05*std::sin(w.walked*1.3)-.10*std::clamp(w.pace/3,0.,1.)))); lamp={.95,0,R+.3}; break; }
        case C::Striders: if (w.led) { if (w.load>0) part(wain::kBaskets,{0,0,1.13+.025*std::sin(w.walked*6/k)},q,.92); lamp={0,0,1.2}; wide=0; break; } legs(f,w,o,yaw,k,seed); lamp={1.45,0,1.4}; break;
        case C::Threadway: part(wain::kPod,{0,0,0},times(q,about({1,0,0},.05*std::sin(f.seconds*1.1+seed*9)))); lamp=cart_.known && cart_.id ? V{cart_.longM*.51,0,-.55-cart_.highM*.33} : V{0,0,-2.6}; break;
        case C::Gliders: part(wain::kGlider,{0,0,.55+.05*std::sin(f.seconds*1.7+seed*9)},q); lamp={.6,0,1}; wide=.22; break;
        case C::Burrows: { const double u=w.out*w.out*(3-2*w.out); const V p{-3.1+4.3*u,0,-1.75*(1-u)*(1-u)-.02}; part(wain::kCapsule,p,times(q,about({0,1,0},-.62*(1-u)))); lamp={p.x+1.3,0,p.z+.62}; if (u<.4) wide=0; break; }
        case C::Skids: part(wain::kSled,{0,0,0},q); if (w.load>0) add(f,wain::kCargo,on({-.12,0,.42}),q,k*(.8+.3*w.load),k*(.8+.3*w.load),seed,1,true); lamp={1.5,0,.7}; if (w.led) { Haul::Point b; if (haul->beast(w,b)) for (int s:{-1,1}) { const V p=on({1.62,s*.28,.66}), e{b.x-std::sin(w.turn)*.25*k-std::cos(w.turn)*s*.3*k,b.z-std::cos(w.turn)*.25*k+std::sin(w.turn)*s*.3*k,ground(b.x,b.z)+.85*k}; rope(f,p,e,.016*k,true,seed); } } break;
        case C::Wheels: { auto c=cart_; if (!c.known) { c.wideM=1; c.longM=2.2; c.highM=.9; c.wheelM=.45; c.wheels=4; } const auto b=wain::bedOf(c); part(wain::kBed,{0,0,0},q); for (int i=0;i<c.wheels;++i) add(f,wain::kWheel,on({(c.wheels>2 ? (i<2 ? 1 : -1)*b.axle : 0),(i%2 ? 1 : -1)*b.side,c.wheelM}),times(q,about({0,1,0},w.walked/(c.wheelM*k))),c.wheelM*k,c.wheelM*k,seed,0,true);
            if (w.load>0) { const double s=c.wideM*(.95+.2*w.load); add(f,wain::kCargo,on({0,0,b.floor+.03}),q,k*s,k*s,seed,1,true); } lamp={c.longM/2+.15*c.wideM,0,b.floor+.3*c.highM}; wide=.12+.05*c.wideM; break; }
        case C::Floats: part(wain::kHull,{0,0,0},q); if (w.load>0) add(f,wain::kCargo,on({-.25,0,.10}),q,k*.95,k*.95,seed,1,true); part(wain::kSail,{.55,0,.12},times(q,about({0,0,1},.55*std::sin(seed*20+f.seconds*.05)))); lamp={1.5,0,1.0}; break;
        }
        const V l=on(lamp); if (wide>0) light(f,l,wide*k,w.driven ? 1 : .45);
    }
    /// Six legs, three on the ground at any time. A foot stands still while it bears, then swings on.
    void legs(const Frame& f, const Haul::Wain& w, V o, Turn yaw, double k, float seed) {
        using namespace camp; const double step=1.15, high=1.30; double low=0; const Turn q=times(yaw,about({0,1,0},-w.pitch)); const double bob=.03*std::sin(w.walked/(step*k)*4*planet::kPi); const V mid=o+V{0,0,(high+bob)*k}; add(f,wain::kBody,mid,q,k,k,seed,1,true); if (w.load>0) add(f,wain::kCargo,mid+spun(q,V{-.12,0,.32}*k),q,k*1.15,k*1.15,seed,1,true); (void)low;
        for (int i=0;i<6;++i) { const int side=i%2 ? 1 : -1, row=i/2; const double u=w.walked/(step*k)*.5+((row+(side>0))%2)*.5+.03*row, t=u-std::floor(u), bear=.56, lift=w.moving ? 1 : 0; double x, up=0; if (t<bear) x=.5-t/bear; else { const double s=(t-bear)/(1-bear); x=-.5+s*s*(3-2*s); up=.34*std::sin(planet::kPi*s)*lift; } const double hx=.72-.72*row; const V hip=mid+spun(q,V{hx,side*.42,-.02}*k); const V flat=spun(yaw,V{hx*1.35+x*step*bear*1.0,side*1.12,0}*k); V foot=o+flat; foot.z=ground(foot.x,foot.y)+up*k;
            const V d=foot-hip; const double l=std::sqrt(dot(d,d)), a=.88*k, b=1.22*k, m=std::clamp(l,std::fabs(a-b)+.02,a+b-.01), c=std::clamp((a*a+m*m-b*b)/(2*a*m),-1.,1.); const V to=unit(d), out=spun(yaw,V{.25*(1-row),double(side),0}); V bend=V{0,0,1.6}+out*.7; bend=unit(bend-to*dot(bend,to)); const V knee=hip+to*(a*c)+bend*(a*std::sqrt(std::max(0.,1-c*c)));
            const auto bone=[&](V p, V e, double thick) { const V r=e-p; add(f,wain::kLeg,p,along(r),k*thick,std::sqrt(dot(r,r)),seed,1,true,k); }; bone(hip,knee,1.1); bone(knee,foot,.8); add(f,wain::kFoot,foot,yaw,k,k,seed,1,true); }
    }
    void rope(const Frame& f, V a, V b, double thick, bool moves, float seed) { using namespace camp; const V d=b-a; const double l=std::sqrt(dot(d,d)); const V m=(a+b)*.5; const double away=planet::length(at(m.x,m.y,m.z)-f.eye), t=std::max(thick,away*pixel_*.42); if (t>thick*14) return; add(f,wain::kRod,a,along(d),t,l,seed,0,moves,l); }
    void still(const Frame& f) {
        const double k=size_; for (const auto& m:haul->masts()) { const double c=std::cos(m.turn), s=std::sin(m.turn), top=m.foot+m.high; const Turn yaw=about({0,0,1},planet::kPi/2-m.turn); const V foot{m.x,m.z,m.foot-.8*k}, head{m.x-c*m.arm,m.z+s*m.arm,top}; if (planet::length(at(m.x,m.z,m.foot)-f.eye)>(lean_ ? 900 : 2200)) continue;
            V p=foot; const V knee{m.x+c*.12*k,m.z-s*.12*k,top-1.3*k}, neck{m.x-c*m.arm*.55,m.z+s*m.arm*.55,top+.35*k}, end{head.x,head.y,top+.55*k}; const V way[]{knee,neck,end}; const double thick[]{.105,.075,.055}; for (int i=0;i<3;++i) { const V d=way[i]-p; const double l=std::sqrt(camp::dot(d,d)); add(f,wain::kRod,p,along(d),thick[i]*k,l,.3f,0,false,l*.6); p=way[i]; } add(f,wain::kArm,head,yaw,haul->lane()/.85,haul->lane()/.85,.3f,1,false); light(f,{head.x,head.y,top+.44*k},.12*k,.8); }
        for (const auto& s:haul->spans()) rope(f,{s.ax,s.az,s.ay+.0},{s.bx,s.bz,s.by},(cart_.known && cart_.on==cart::On::Rail ? .045 : .021)*k,false,.5f);
        for (const auto& m:haul->mouths()) { const double k=haul->wide(); add(f,wain::kMouth,{m.x,m.z,ground(m.x,m.z)},about({0,0,1},planet::kPi/2-m.turn),k,k,.2f,1,false); light(f,{m.x,m.z,ground(m.x,m.z)+.7*k},.16*k,.7); }
    }
    void puffs(const Frame& f) {
        struct Far { double d; Puff p; }; std::vector<Far> all; for (const auto& p:reeks) { const Vec a=at(p.x,p.z,ground(p.x,p.z)+p.lift); const double d=planet::length(a-f.eye); if (d>kSeen || p.much<.02 || f.needed(a,p.sort==Reek::Motes ? 14 : 45)<1) continue; const auto s=f.toScene(a); all.push_back({d,{{s.x,s.y,s.z,float(p.wide)},{float(p.sort),float(p.much),float(Haul::dice(p.id,71)),0}}}); }
        std::sort(all.begin(),all.end(),[](const Far& a, const Far& b) { return a.d>b.d; }); if (all.size()>(lean_ ? 60u : 260u)) all.erase(all.begin(),all.end()-(lean_ ? 60 : 260)); for (const auto& q:all) smoke_.push_back(q.p);
    }
    /// Those of some_, as many triangles as it says.
    std::size_t put(gfx::Device& dev, const Frame& f, int p, const aiverse::render::mat4& clip) {
        std::size_t drawn=0;
        Block b{}; const auto set=[&](float* o, Vec v) { const auto q=f.toSceneAxis(v); o[0]=float(q.x/f.unit); o[1]=float(q.y/f.unit); o[2]=float(q.z/f.unit); }; set(b.right,x_); set(b.ahead,y_); set(b.up,up_); b.at[3]=float(f.unit); b.more[0]=float(pixel_); b.more[2]=float(std::fmod(f.seconds,3600.)); std::memcpy(b.clip,clip.m,sizeof b.clip); dev.setVertexBuffer(points_[p]); dev.setIndexBuffer(index_[p]);
        for (int k=0;k<kLevels;++k) { alike_.clear(); for (const auto* o:some_) if (level(*o)==k) alike_.push_back(o); const auto part=count_[std::size_t(p)][std::size_t(k)]; if (!part.count) continue; drawn+=alike_.size()*part.count/3;
            for (std::size_t i=0;i<alike_.size();i+=kBatch) { const auto n=std::min<std::size_t>(kBatch,alike_.size()-i); for (std::size_t j=0;j<n;++j) { const auto& o=*alike_[i+j]; const auto s=f.toScene(o.at); const float one[4]{s.x,s.y,s.z,float(o.scale)}, two[4]{float(o.turn.x),float(o.turn.y),float(o.turn.z),float(o.turn.w)}, three[4]{float(o.stretch),o.seed,o.light,0}; std::copy(one,one+4,b.one[j]); std::copy(two,two+4,b.two[j]); std::copy(three,three+4,b.three[j]); } dev.setUniforms(0,&b,sizeof b); dev.drawIndexed(part.count,part.from,0,std::uint32_t(n)); } }
        return drawn;
    }

    static constexpr int kBorne=wain::kParts, kAll=kBorne+2*borne::kLoads; std::array<borne::Burden,borne::kLoads> burdens_{}; double tall_=1.7;      // of each load the empty vessel and the full one
    std::function<void()> sun_; std::function<const Air*(int)> air_; Height height_; bool lean_=false, paged_=false, strong_=false, stale_=true; int at_=1, body_=-1; cart::Cart cart_; nation::Craft craft_=nation::Craft::Cast; double radius_=1, size_=1, pixel_=1e-3; Vec up_{0,1,0}, x_{1,0,0}, y_{0,0,1}; std::size_t drawn_=0; std::string error_;
    std::array<std::vector<One>,kAll> list_; std::vector<const One*> some_, alike_; std::vector<Puff> smoke_, lights_; std::array<double,kAll> reach_{}; struct Some { std::uint32_t from=0, count=0; }; std::array<std::array<Some,kLevels>,kAll> count_{}; gfx::BufferHandle points_[kAll], index_[kAll], corners_, order_; gfx::ShaderHandle shader_, cast_, puff_; gfx::PipelineHandle pipe_, castPipe_, puffPipe_;

#include "BustleLook.inc"
};

} // namespace genesis::world
