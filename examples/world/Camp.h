#pragma once
// A layer of the world viewer: a small camp of settlers on a planet where one can breathe (docs/film-planets.md, Edmunds). CampForm.h counts every form
// from numbers when somebody comes near, about 5 MB on the video card; they go when he has left. Each thing stands on the ground under it.
#include "Air.h"
#include "CampForm.h"
#include "Layer.h"
#include "Shade.h"
#include "engine/render/Shaders.h"
#include <cstring>
#include <functional>
#include <string>
#include <vector>

namespace genesis::world {
namespace gfx=aiverse::gfx;

/// Which forms, where they stand (degrees of turn, side of the noon star), which of them stop the camera and which are too small to be seen from afar.
struct CampSet {
    const char* name="camp"; int kinds=camp::kKinds;
    std::function<camp::Mesh(int kind, double tilt)> form=[](int k, double tilt) { return camp::form(camp::Kind(k),tilt); };
    std::function<std::vector<camp::Stand>(double turn, double south)> plan=[](double turn, double south) { return camp::plan(turn,south); };
    std::function<bool(int)> solid=[](int k) { return k<=camp::kGreen || k==camp::kTank || k==camp::kRover || (k>=camp::kCrateA && k<=camp::kCrateC); };
    std::function<bool(int)> small=[](int k) { return k>=camp::kWeather && k!=camp::kLander; };
    double shades=4000;      // metres: from here on nothing of it throws a shadow
};
struct CampSpec { double lat=0, lon=0, turn=0; float soil[3]{.3f,.2f,.13f}; };

class Camp final : public Layer {
public:
    using Height=std::function<double(int body, Vec direction)>;        // of the ground over the radius, m; NaN while nobody knows
    static constexpr double kReach=75, kSeen=60000;                     // metres: half the camp; from here on it is less than a dot
    /// sun: puts the maps of the sun into their slot, bindSun() of Shade.h.
    Camp(std::function<void()> sun, std::function<const Air*(int)> air, Height height, CampSet set={}) : sun_(std::move(sun)), air_(std::move(air)), height_(std::move(height)), set_(std::move(set)), made_(std::size_t(set_.kinds)) {}
    const char* name() const override { return set_.name; }
    void set(int body, double radius, const CampSpec& s) {
        body_=body; spec_=s; radius_=radius; up_=planet::direction(s.lat,s.lon); const double la=s.lat*planet::kPi/180, lo=s.lon*planet::kPi/180;
        east_={-std::sin(lo),0,-std::cos(lo)}; north_={-std::sin(la)*std::cos(lo),std::cos(la),std::sin(la)*std::sin(lo)};
        things_.clear(); for (const auto& p:set_.plan(s.turn,s.lat>=0 ? -1 : 1)) things_.push_back({p}); for (auto& m:made_) m.known=false;
    }
    int body() const { return body_; }
    const CampSpec& spec() const { return spec_; }
    const std::string& error() const { return error_; }
    std::size_t bytes() const { std::size_t n=0; for (const auto& m:made_) n+=m.bytes; return n; }
    /// From the middle of the planet through a place of the camp, metres to the east and north.
    Vec over(double x, double y) const { return planet::normalize(up_*radius_+east_*x+north_*y); }

    bool init(gfx::Device& dev) override {
        const std::string v=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+airGlsl(1)+kBlock+kVertex, f=std::string(AIVERSE_GLSL_FRAME)+airGlsl(1)+kShadowGlsl+kBlock+kFragment, c=std::string(kBlock)+kCast;
        gfx::ShaderDesc d; d.uniformSlots=3; d.textureSlots=4; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.label="camp"; shader_=dev.createShader(d); if (!shader_.valid()) { error_="camp: "+std::string(dev.lastError()); return false; }
        d.uniformSlots=1; d.textureSlots=0; d.glslVertex=c.c_str(); d.glslFragment="void main() {}\n"; d.label="camp, shadow"; cast_=dev.createShader(d); if (!cast_.valid()) { error_="camp, shadow: "+std::string(dev.lastError()); return false; }
        gfx::PipelineDesc p; p.shader=shader_; p.stride=sizeof(camp::Point); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="camp"; p.attrCount=4;
        p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4,12}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,16}; p.attrs[3]={3,gfx::VertexFormat::Float2,20};
        pipe_=dev.createPipeline(p); p.shader=cast_; p.attrCount=1; p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; p.label="camp, shadow"; castPipe_=dev.createPipeline(p); return pipe_.valid() && castPipe_.valid();
    }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return;
        draw_.clear(); share_=1; close_=1e300; const double far=planet::length(f.eye-up_*planet::length(f.eye)); if (far>kSeen || f.altitude>kSeen) return;
        const double pixel=2*std::tan(f.camera.fovY*.5)/f.height; std::size_t stood=0; bool built=false;
        for (std::size_t i=0;i<things_.size();++i) {
            auto& t=things_[i]; auto& m=made_[std::size_t(t.of.kind)]; const double off=planet::length(over(t.of.x,t.of.y)*planet::length(f.eye)-f.eye); if (off>4000 && set_.small(t.of.kind)) continue;
            if (!m.known) { if (built) { share_=0; continue; } make(dev,m,set_.form(t.of.kind,std::clamp(std::fabs(spec_.lat),12.,55.))); built=true; }       // one form a frame
            stand(t,m); if (!t.stands) continue; ++stood; const auto& b=m; const Vec mid=t.at+t.x*b.mid.x+t.y*b.mid.y+t.z*b.mid.z; const double d=std::max(planet::length(mid-f.eye)-b.size,0.);
            if (2*b.size/std::max(d,1.)/pixel<.7) continue;
            close_=std::min(close_,gap(t,m,f.eye)); draw_.push_back({i,mid,d,f.needed(mid,b.size)>=1});
        }
        if (!things_.empty() && share_>0) share_=far<4000 ? double(stood)/double(things_.size()) : 1;
    }
    void casts(const Frame& f, Casts& out) override {
        if (f.body==body_) for (const auto& d:draw_) { auto& t=things_[d.thing]; if (t.moved) { log_.again(d.thing); t.moved=false; } if (d.distance<set_.shades && log_.tell(d.thing,f.eye)) out.changed.push_back({d.mid,made_[std::size_t(t.of.kind)].size}); }
        log_.sweep();
    }
    void shadow(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || draw_.empty() || f.column.moving) return;
        dev.setPipeline(castPipe_); for (const auto& d:draw_) if (const double r=made_[std::size_t(things_[d.thing].of.kind)].size; d.distance<set_.shades && f.column.meets(d.mid-f.eye,r)) put(dev,f,d,f.sunClip);
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || draw_.empty()) return; const Air* a=air_(body_); if (!a || !a->sheets) return;
        dev.setPipeline(pipe_); sun_(); a->bind(dev,1); for (const auto& d:draw_) if (d.seen) put(dev,f,d,{});
    }
    double nearest(int body, Vec, double) override { return body==body_ ? std::max(close_,.15) : 1e300; }
    bool roams(int body) const override { return body==body_; }
    int host() const override { return body_; }
    double ready() const override { return share_; }
    /// The camera goes round walls: the boxes of what is larger than a man.
    double solidHit(int body, Vec eye, Vec dir, double far) const override {
        if (body!=body_) return -1; double best=-1;
        for (const auto& t:things_) { const auto& m=made_[std::size_t(t.of.kind)]; if (!t.stands || !set_.solid(t.of.kind)) continue;
            const Vec q=eye-t.at; const double o[3]{planet::dot(q,t.x),planet::dot(q,t.y),planet::dot(q,t.z)}, d[3]{planet::dot(dir,t.x),planet::dot(dir,t.y),planet::dot(dir,t.z)}, lo[3]{m.low.x,m.low.y,m.low.z}, hi[3]{m.high.x,m.high.y,m.high.z}; double a=-1e300, b=best>0 ? best : far;
            for (int k=0;k<3 && a<b;++k) { if (std::fabs(d[k])<1e-12) { if (o[k]<lo[k] || o[k]>hi[k]) a=1e300; continue; } const double p=(lo[k]-o[k])/d[k], r=(hi[k]-o[k])/d[k]; a=std::max(a,std::min(p,r)); b=std::min(b,std::max(p,r)); }
            if (a>0 && a<b) best=a; }
        return best;
    }
    void rest(gfx::Device& dev, int body) override { if (body!=body_) return; draw_.clear(); for (auto& m:made_) drop(dev,m); for (auto& t:things_) t.stands=false; }
    void shutdown(gfx::Device& dev) override {
        for (auto& m:made_) drop(dev,m);
        for (auto* p:{&pipe_,&castPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; }
        for (auto* s:{&shader_,&cast_}) { if (s->valid()) dev.destroyShader(*s); *s={}; }
    }
    /// Without a video card, for checks: the forms and the ground they stand on.
    std::size_t settle() { std::size_t n=0; for (auto& t:things_) { auto& m=made_[std::size_t(t.of.kind)]; if (!m.known) measure(m,set_.form(t.of.kind,std::clamp(std::fabs(spec_.lat),12.,55.))); stand(t,m); n+=t.stands; } return n; }

private:
    struct Made { bool known=false; gfx::BufferHandle points, index; std::uint32_t count=0; std::size_t bytes=0; camp::V low, high, mid; double size=1; };
    struct Thing { camp::Stand of; bool stands=false, moved=false; Vec at, x, y, z; double level=0; };
    struct Drawn { std::size_t thing; Vec mid; double distance; bool seen; };
    struct Block { float right[4], ahead[4], up[4], at[4], soil[4], more[4], clip[16]; };

    static void measure(Made& m, const camp::Mesh& q) { m.known=true; m.low=q.low; m.high=q.high; m.mid=(q.low+q.high)*.5; const auto h=(q.high-q.low)*.5; m.size=std::sqrt(camp::dot(h,h)); m.count=std::uint32_t(q.index.size()); }
    static void make(gfx::Device& dev, Made& m, const camp::Mesh& q) {
        measure(m,q); gfx::BufferDesc b; b.type=gfx::BufferType::Vertex; b.size=q.points.size()*sizeof(camp::Point); b.data=q.points.data(); b.label="camp"; m.points=dev.createBuffer(b); m.bytes=b.size;
        b.type=gfx::BufferType::Index; b.size=q.index.size()*4; b.data=q.index.data(); m.index=dev.createBuffer(b); m.bytes+=b.size;
    }
    static void drop(gfx::Device& dev, Made& m) { for (auto* b:{&m.points,&m.index}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; } m.known=false; m.count=0; m.bytes=0; }
    /// On the ground that is there now; a finer one that comes later moves it.
    void stand(Thing& t, const Made& m) {
        const double wide=t.of.lies ? .8 : std::clamp(std::min(m.high.x-m.low.x,m.high.y-m.low.y)*.35,.3,3.); double h[5]; static constexpr int at[5][2]{{0,0},{1,0},{-1,0},{0,1},{0,-1}}; double sum=0;
        for (int i=0;i<5;++i) { h[i]=height_(body_,over(t.of.x+at[i][0]*wide,t.of.y+at[i][1]*wide)); if (!std::isfinite(h[i])) return; sum+=h[i]*.2; }
        if (t.stands && std::fabs(sum-t.level)<.003) return;
        const Vec up=over(t.of.x,t.of.y), e=planet::normalize(east_-up*planet::dot(east_,up)), n=planet::cross(up,e); const double a=t.of.turn*planet::kPi/180;
        t.z=t.of.lies ? planet::normalize(up-e*((h[1]-h[2])/(2*wide))-n*((h[3]-h[4])/(2*wide))) : up;
        const Vec x=e*std::cos(a)+n*std::sin(a); t.x=planet::normalize(x-t.z*planet::dot(x,t.z)); t.y=planet::cross(t.z,t.x);
        t.moved=t.stands || t.moved; t.stands=true; t.level=sum; t.at=up*(radius_+sum);
    }
    static double gap(const Thing& t, const Made& m, Vec eye) {
        const Vec q=eye-t.at; const double x=planet::dot(q,t.x), y=planet::dot(q,t.y), z=planet::dot(q,t.z);
        return std::sqrt(std::pow(std::max({m.low.x-x,x-m.high.x,0.}),2)+std::pow(std::max({m.low.y-y,y-m.high.y,0.}),2)+std::pow(std::max({m.low.z-z,z-m.high.z,0.}),2));
    }
    void put(gfx::Device& dev, const Frame& f, const Drawn& d, const aiverse::render::mat4& clip) {
        const auto& t=things_[d.thing]; const auto& m=made_[std::size_t(t.of.kind)]; if (!m.points.valid()) return; Block b{};
        const auto set=[&](float* o, Vec v, double last) { const auto q=f.toSceneAxis(v); o[0]=float(q.x/f.unit); o[1]=float(q.y/f.unit); o[2]=float(q.z/f.unit); o[3]=float(last); };
        const auto o=f.toScene(t.at); set(b.right,t.x,0); set(b.ahead,t.y,0); set(b.up,t.z,0); b.at[0]=o.x; b.at[1]=o.y; b.at[2]=o.z; b.at[3]=float(f.unit);
        std::copy(spec_.soil,spec_.soil+3,b.soil); b.soil[3]=float(d.thing); b.more[0]=float(2*std::tan(f.camera.fovY*.5)/f.height); std::memcpy(b.clip,clip.m,sizeof b.clip);
        dev.setUniforms(0,&b,sizeof b); dev.setVertexBuffer(m.points); dev.setIndexBuffer(m.index); dev.drawIndexed(m.count,0);
    }

    std::function<void()> sun_; std::function<const Air*(int)> air_; Height height_; CampSet set_; int body_=-1; double radius_=1; CampSpec spec_; Vec up_, east_, north_; std::string error_;
    std::vector<Thing> things_; std::vector<Made> made_; std::vector<Drawn> draw_; CastLog log_; double share_=1, close_=1e300;
    gfx::ShaderHandle shader_, cast_; gfx::PipelineHandle pipe_, castPipe_;

    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { vec4 cRight, cAhead, cUp, cAt, cSoil, cMore; mat4 cClip; };
vec3 scene(vec3 p){ return cAt.xyz+cRight.xyz*p.x+cAhead.xyz*p.y+cUp.xyz*p.z; }
)";
    static constexpr const char* kCast=R"(
layout(location=0) in vec3 a_at;
void main(){ gl_Position=cClip*vec4(scene(a_at),1.); }
)";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_c; layout(location=3) in vec2 a_uv;
out vec3 v_pos; out vec3 v_n; out vec3 v_own; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky; out vec4 v_c; out vec2 v_uv; flat out float v_stuff;
void main(){ vec3 s=scene(a_at), n=a_n.xyz/127.5-1.; float dist=length(s)*cAt.w; vec3 up=normalize(cAt.xyz*cAt.w+aEye.xyz);
  v_pos=s; v_own=a_at; v_n=normalize(cRight.xyz*n.x+cAhead.xyz*n.y+cUp.xyz*n.z); v_c=vec4(a_c.rgb*a_c.rgb,a_c.a); v_uv=a_uv; v_stuff=a_n.w;
  float mu=dot(up,aTo.xyz); v_sun=airSunAt(max(length(s*cAt.w+aEye.xyz),aSize.x),mu)*.31830989; v_sky=airSky(mu)*.31830989; airThrough(normalize(s),dist,v_haze,v_left); gl_Position=u_viewProj*vec4(place(s),1.); }
)";
    // Stuffs of CampForm.h: 0 paint, 1 cloth, 2 cells, 3 glass, 4 lamp, 5 metal, 6 rubber, 7 film of the greenhouse, 8 plaster of the ground of the place (ShellTown.h).
    static constexpr const char* kFragment=R"(
in vec3 v_pos; in vec3 v_n; in vec3 v_own; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; in vec4 v_c; in vec2 v_uv; flat in float v_stuff;
layout(location=0) out vec4 o_color;
float speck(vec2 p){ vec2 i=floor(p), f=p-i; f=f*f*(3.-2.*f); vec4 h=fract(sin(mod(vec4(dot(i,vec2(127.1,311.7)),dot(i+vec2(1.,0.),vec2(127.1,311.7)),dot(i+vec2(0.,1.),vec2(127.1,311.7)),dot(i+1.,vec2(127.1,311.7))),6283.1853))*43758.547); return mix(mix(h.x,h.y,f.x),mix(h.z,h.w,f.x),f.y); }
float many(vec2 p){ return speck(p)*.5+speck(p*2.1+7.)*.3+speck(p*4.3+3.)*.2; }
// A thin line every `step` metres, w wide, and none where it is thinner than a dot.
float line(float x,float step,float w,float foot){ float d=abs(fract(x/step+.5)-.5)*step, a=max(foot,w); return smoothstep(a,a*.35,d)*min(w/a,1.); }
void main(){
  int s=int(v_stuff+.5); vec3 up=normalize(cAt.xyz*cAt.w+aEye.xyz), v=-normalize(v_pos), n=normalize(v_n), skew=cross(dFdx(v_pos)*cAt.w*256.,dFdy(v_pos)*cAt.w*256.), face=dot(skew,skew)>1e-24?normalize(skew):n;      // in metres: squares of scene units are too small for a float
  float foot=length(v_pos)*cAt.w*cMore.x, far=smoothstep(.012,.035,foot);      // far: a pipe is thinner than a dot, the slope told by neighbouring dots is noise
  if(dot(n,v)<0.&&far>.5) n=-n; if(far>.5) face=n; if(dot(face,v)<0.) face=-face; if(dot(n,face)<0.) n=-n;
  float mu=dot(up,aTo.xyz), night=smoothstep(.06,-.06,mu), gloss=v_c.a, metal=s==5?1.:0., rough=mix(.75,.25,gloss), deep=1., thin=0.; vec3 base=v_c.rgb; vec2 q=v_uv;
  vec3 side=normalize(cross(abs(dot(n,up))>.95?cAhead.xyz:up,n)), along=cross(n,side); vec2 b=vec2(0.);
  if(s==1||s==7){      // cloth between hoops: long folds, a seam between two sheets, the weave close by
    float near=smoothstep(.012,.003,foot); b=(vec2(speck(q*vec2(9.,1.3)),speck(q*vec2(2.,3.1)+9.))-.5)*.34; if(near>0.) b+=(vec2(many(q*vec2(38.,20.)),many(q*vec2(22.,40.)+5.))-.5)*.22*near;
    float seam=line(q.y,1.3,.006,foot); base*=1.-.35*seam; float weave=smoothstep(.0012,.0004,foot); base*=1.+weave*.22*(sin(q.x*2200.)*sin(q.y*2200.)); rough=.88; thin=s==7?.55:.10; }
  else if(s==0){ float seam=max(line(q.x,1.2,.003,foot),line(q.y,.9,.003,foot)); base*=1.-.45*seam; float chip=smoothstep(.74,.80,many(q*6.)*.6+many(q*31.)*.4); base=mix(base,vec3(.22,.21,.20),chip*smoothstep(.01,.002,foot)*.7); b=(vec2(speck(q*160.),speck(q*160.+4.))-.5)*.05*smoothstep(.004,.001,foot); }
  else if(s==2){ vec2 g=q/.158; float gap=max(line(q.x,.158,.0022,foot),line(q.y,.158,.0022,foot)), wire=max(line(q.x+.026,.0527,.0007,foot),line(q.y,.0032,.00012,foot)*.5); vec2 c=floor(g); base*=.8+.5*fract(sin(dot(c,vec2(12.9,78.2)))*437.5); base=mix(base,vec3(.45),max(gap*.55,wire*.8)); rough=.10; }
  else if(s==3) rough=.06;
  else if(s==5){ rough=mix(.55,.28,gloss)+.12*(many(q*vec2(3.,40.))-.5); b=(vec2(speck(q*vec2(8.,300.)),.5)-.5)*.05*smoothstep(.004,.001,foot); }
  else if(s==8){ float wash=many(q*vec2(.35,.12)+cSoil.w*1.7), hand=many(q*vec2(1.9,2.7)), near=smoothstep(.02,.004,foot); base*=(.78+.44*wash)*(1.+.22*(hand-.5)); base=mix(base,base*vec3(.80,.72,.66),smoothstep(.55,.8,many(vec2(q.x*1.4+cSoil.w,q.y*.16)))*.5); b=(vec2(speck(q*7.),speck(q*7.+5.))-.5)*.16*near+(vec2(speck(q*70.),speck(q*70.+5.))-.5)*.12*smoothstep(.006,.001,foot); rough=.94; }
  else if(s==6){ rough=.92; base*=.8+.4*many(q*14.); }
  n=normalize(n+side*b.x+along*b.y); rough=mix(rough,.9,far*.8); metal*=1.-.75*far; float thinned=s==5?far:0.; n=normalize(mix(n,normalize(v+up),thinned*.9));      // of a pipe far away one sees its middle light, not the side a dot happened to hit
  // The ground of the place lies on everything as dust: thick near the ground and in the lee, thin on what stands steep.
  float wind=many(v_own.xy*1.1+v_own.z*.7+cSoil.w*3.1), low=smoothstep(1.1,.0,v_own.z+.5*(wind-.5)), lies=smoothstep(.35,.95,dot(n,up)), dust=clamp(low*.75*(.5+wind)+lies*(s==2?.10:.34)*(.4+wind)+.05,0.,.92);
  if(s==4) dust*=.3; if(s==3) dust*=.5; base=mix(base,cSoil.rgb,dust); metal*=1.-dust; rough=mix(rough,.95,dust); if(aSeason.x>0.) base=snowed(base,n,up,1.);
  float nl=dot(n,aTo.xyz), nv=clamp(dot(n,v),.02,1.), day=smoothstep(-.02,.04,mu), lift=dot(n,up), shade=dot(face,aTo.xyz)>0.?sunShade(v_pos,face):0.; shade*=smoothstep(0.,.08,dot(face,aTo.xyz)); shade=mix(shade,1.,thinned*.85); nl=max(nl,0.);
  // Light from the ground around, in its colour; under a floor there is less of it.
  vec3 ground=cSoil.rgb*(v_sun*max(mu,0.)+v_sky), diffuse=v_sun*nl*shade*day+v_sky*(.5+.5*lift)+ground*(.5-.5*lift); deep=mix(1.,smoothstep(-.15,.7,v_own.z),.55*(.5-.5*lift)); diffuse*=mix(.55,1.,deep);
  if(thin>0.) diffuse+=thin*day*v_sun*max(-dot(n,aTo.xyz),0.)*vec3(1.,.93,.80)+thin*.35*v_sky;      // through the cloth
  vec3 F0=mix(vec3(.04),base,metal), h=normalize(v+aTo.xyz); float a=max(rough*rough,.006), a2=a*a, nh=max(dot(n,h),0.), D=a2/(3.14159265*pow(nh*nh*(a2-1.)+1.,2.)), k=a*.5, vis=.25/((nv*(1.-k)+k)*(max(nl,.001)*(1.-k)+k)); vec3 F=F0+(1.-F0)*pow(1.-max(dot(h,v),0.),5.);
  vec3 re=reflect(-v,n); float t=dot(re,up), wide=.05+rough*.9; vec3 seen=mix(ground,v_sky*mix(1.5,1.05,smoothstep(0.,.7,t)),smoothstep(-wide,wide,t)), Fs=F0+(max(vec3(1.-rough),F0)-F0)*pow(1.-nv,5.);
  vec3 c=base*(1.-metal)*diffuse+seen*Fs*mix(.5,1.,deep)+v_sun*3.14159265*min(D*vis,60.)*F*nl*shade*day;
  // After dark: lamps, lit panes, the greenhouse from inside, and what falls from the lamps on the walls round the yard.
  if(night>0.){ vec3 warm=vec3(1.,.72,.42); c+=base*(1.-metal*.6)*warm*night*.030*smoothstep(6.,.5,v_own.z)*(.6+.4*lift); if(s==3) c+=warm*night*.55*(.7+.3*speck(q*5.)); if(s==7) c+=vec3(1.,.80,.78)*night*.11*(.6+.4*smoothstep(3.,.4,v_own.z)); if(s==1) c+=warm*night*.012; }
  if(s==4) c=v_c.rgb*(diffuse*.6+(night*3.2+.10)*(1.-dust));
  if(aTorch.x>0.) c+=(base*(1.-metal)+F0*.4*metal)*torchOn(v_pos,n,face,cAt.w);
  o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.);
}
)";
};

} // namespace genesis::world
