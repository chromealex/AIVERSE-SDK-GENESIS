#pragma once
// A layer of the world viewer: hollow towers of baked earth on one planet and the flock that lives in them (docs/film-planets.md, M6-117). Their form and the way
// of every animal are in SpireForm.h. The towers are one mesh of 1.5 MB, made when somebody comes near; the animals are drawn in two calls, nine thousand of them.
// They fear light: they come out only while no sun shines at the place, in an eclipse or at night.
#include "Air.h"
#include "Layer.h"
#include "Shade.h"
#include "SpireForm.h"
#include "Suns.h"
#include "engine/render/Shaders.h"
#include <chrono>
#include <cstring>
#include <functional>
#include <string>

namespace genesis::world {
namespace gfx=aiverse::gfx;

struct SpireSpec { double lat=0, lon=0; std::uint32_t seed=1; int flock=9000; float soil[3]{.3f,.2f,.13f}, sand[3]{.44f,.3f,.185f}; };

/// Baked earth for the towers and for the caves under them: skin() is the height of its surface in metres, `foot` the size of a dot there.
inline constexpr const char* kEarthGlsl=R"(
float dice(vec3 i){ i=mod(i,289.); return fract(sin(dot(i,vec3(127.1,311.7,74.7)))*4375.8547); }
float speck(vec3 p){ vec3 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(mix(dice(i),dice(i+vec3(1,0,0)),f.x),mix(dice(i+vec3(0,1,0)),dice(i+vec3(1,1,0)),f.x),f.y),mix(mix(dice(i+vec3(0,0,1)),dice(i+vec3(1,0,1)),f.x),mix(dice(i+vec3(0,1,1)),dice(i+vec3(1,1,1)),f.x),f.y),f.z); }
float seen(float size,float foot){ return smoothstep(size*.6,size*.15,foot); }
// Turned from size to size, so that the lattice of the noise never shows.
const mat3 TURN=mat3(.36,.48,-.80,-.80,.60,.0,.48,.64,.60);
// Height of the skin in metres.
float skin(vec3 p,float foot){
  float h=.12*(speck(TURN*p*vec3(1.5)+2.)-.5), k=seen(.30,foot); if(k<=0.) return h;
  vec3 q=TURN*(TURN*p*vec3(1.,1.,.62)); float bed=p.z*2.1+2.6*speck(q*.6); h+=k*(.028*abs(fract(bed)-.5)+.085*(speck(q*3.7+7.)-.5)); k=seen(.10,foot); if(k<=0.) return h;
  vec3 r=TURN*q; float pit=speck(r*6.3+3.)*.62+speck(TURN*r*13.)*.38; h-=k*.040*smoothstep(.56,.80,pit); h+=k*.026*(speck(TURN*r*15.)-.5); k=seen(.025,foot); if(k<=0.) return h;
  vec3 s=TURN*(TURN*r); return h+k*(.0085*(speck(s*47.)-.5)+.0045*(speck(TURN*s*118.)-.5));
}
)";

class Spires final : public Layer {
public:
    using Height=std::function<double(int body, Vec direction)>;        // of the ground over the radius, m; NaN while nobody knows
    static constexpr double kSeen=30000, kFlock=5000, kReach=125, kTall=42;     // metres: towers are drawn from here on, animals; the towers stand within so much of the middle; the highest
    static constexpr double kDark=.14;                                  // of the light of a clear noon: less, and they come out
    static constexpr float kClose=26; static constexpr std::size_t kFine=500; static constexpr int kRow=128;   // metres: nearer ones have fingers and a head; as many at most; animals in a row of their picture
    /// light: how much of it falls on a place, as World::lightAt().
    Spires(std::function<void()> sun, std::function<const Air*(int)> air, Height height, std::function<double(int, Vec)> light, bool lean) : sun_(std::move(sun)), air_(std::move(air)), height_(std::move(height)), light_(std::move(light)), lean_(lean) {}
    const char* name() const override { return "spires"; }
    void set(int body, double radius, const SpireSpec& s) {
        body_=body; spec_=s; radius_=radius; z_=planet::direction(s.lat,s.lon); const double lo=s.lon*planet::kPi/180; x_={-std::sin(lo),0,-std::cos(lo)}; y_=planet::cross(z_,x_);
        towers_=spire::towers(s.seed); feet_.assign(towers_.size(),0); flock_.set(towers_,lean_ ? s.flock*2/5 : s.flock,s.seed); stands_=told_=false; stale_=true;
    }
    int body() const { return body_; }
    const SpireSpec& spec() const { return spec_; }
    int out() const { return near_ ? flock_.out() : 0; }        // animals in the air
    int drawn() const { return int(many_[0]+many_[1]); }
    /// As if it had been dark for so many seconds more, for a picture that cannot wait.
    void skip(double seconds) { for (double t=seconds;t>0;t-=.1) flock_.step(.1f,now_-t,true); }
    /// Where it stands on the body, its axes; how much light falls there, whether the flock takes it for dark, and the seconds since it did (for the caves under it).
    bool stands() const { return stands_; }
    Vec foot() const { return at_; }
    Vec east() const { return x_; }
    Vec north() const { return y_; }
    Vec up() const { return z_; }
    double light() const { return light_ ? light_(body_,z_) : 1; }
    bool dark() const { return light()<kDark; }
    double since() const { return flock_.time(); }
    void since(double seconds) { flock_.clock(float(seconds)); }
    double took() const { return took_; }                       // ms of the processor for the flock, of the last frame

    bool init(gfx::Device& dev) override {
        const std::string apart=Suns::many ? "#define SUNS_APART\n" : "", v=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+apart+airGlsl(4)+kBlock+kVertex, f=std::string(AIVERSE_GLSL_FRAME)+apart+airGlsl(4)+kBlock+pagedShadowGlsl()+sunsShade("cAt.w")+kEarthGlsl+kFragment, c=std::string(kBlock)+kCast;
        gfx::ShaderDesc d; d.uniformSlots=kSunUniforms; d.textureSlots=kSunTextures; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.label="spires"; shader_=dev.createShader(d); if (!shader_.valid()) return false;
        d.uniformSlots=1; d.textureSlots=0; d.glslVertex=c.c_str(); d.glslFragment=kCastFragment; d.label="spires, shadow"; cast_=dev.createShader(d); if (!cast_.valid()) return false;
        const std::string bv=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+airGlsl(1)+kBirdBlock+kBirdVertex, bf=std::string(AIVERSE_GLSL_FRAME)+airGlsl(1)+kBirdBlock+kBirdFragment;
        d.uniformSlots=4; d.textureSlots=5; d.glslVertex=bv.c_str(); d.glslFragment=bf.c_str(); d.label="spires, flock"; bird_=dev.createShader(d); if (!bird_.valid()) return false;
        gfx::PipelineDesc p; p.shader=shader_; p.stride=sizeof(spire::Point); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="spires"; p.attrCount=3;
        p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4,12}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,16};
        pipe_=dev.createPipeline(p); p.shader=cast_; p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; p.label="spires, shadow"; castPipe_=dev.createPipeline(p);
        gfx::PipelineDesc b; b.shader=bird_; b.indexType=gfx::IndexType::UInt16; b.cull=gfx::CullMode::None; b.label="spires, flock"; birdPipe_=dev.createPipeline(b); return pipe_.valid() && castPipe_.valid() && birdPipe_.valid();
    }
    bool suns(gfx::Device& dev) override { dev.waitIdle(); drop(dev); return init(dev); }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return; near_=false; close_=1e300; share_=1; many_[0]=many_[1]=0; const double away=planet::length(f.eye-z_*planet::length(f.eye)); if (away>kSeen || f.altitude>kSeen) return;
        // Each stands on the lowest ground under its foot; finer ground that comes later moves it.
        const double mid=height_(body_,z_); if (!std::isfinite(mid)) { share_=stands_; if (!stands_) return; } else if (!stands_ || std::fabs(mid-level_)>.01) { level_=mid; told_=false; } at_=z_*(radius_+level_);
        if (f.seconds>=ask_ || !stands_) { ask_=f.seconds+.5; for (std::size_t i=0;i<towers_.size();++i) { const auto& t=towers_[i]; double low=1e300; for (int k=0;k<4;++k) { const double a=k*planet::kPi/2, h=height_(body_,planet::normalize(z_*radius_+x_*(t.x+std::cos(a)*t.wide*.8)+y_*(t.y+std::sin(a)*t.wide*.8))); if (std::isfinite(h)) low=std::min(low,h); }
            if (low<1e299 && std::fabs(low-level_-feet_[i])>.01) { feet_[i]=float(low-level_); told_=false; } } }
        stands_=near_=true; if (stale_) make(dev);
        const Vec d=f.eye-at_; eye_={float(planet::dot(d,x_)),float(planet::dot(d,y_)),float(planet::dot(d,z_))};
        for (std::size_t i=0;i<towers_.size();++i) { const auto& t=towers_[i]; const float z=eye_[2]-feet_[i]; const auto ax=t.axis(std::clamp(z,0.f,t.tall)); close_=std::min(close_,double(std::hypot(std::max(std::fabs(std::hypot(eye_[0]-ax[0],eye_[1]-ax[1])-t.round(z))-.5f,0.f),std::max(z-t.tall*1.06f,0.f)))); }
        if (away<kFlock && f.altitude<kFlock) fly(dev,f); else flock_.rest();
    }
    void casts(const Frame& f, Casts& out) override { if (f.body==body_ && near_ && !told_) { out.changed.push_back({mid(),kReach}); told_=true; } }
    void shadow(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || !near_ || f.column.moving || !f.column.meets(mid()-f.eye,kReach)) return; dev.setPipeline(castPipe_); put(dev,f,f.sunClip);
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || !near_) return; const Air* a=air_(body_); if (!a || !a->sheets) return;
        if (f.needed(mid(),kReach)>=1) { dev.setPipeline(pipe_); sun_(); a->bind(dev,4); put(dev,f,{}); }
        if (!many_[0] && !many_[1]) return; dev.setPipeline(birdPipe_); sun_(); a->bind(dev,1); dev.setTexture(4,places_);
        for (int k=0;k<2;++k) if (many_[k]) { BirdBlock b=block_; b.misc[2]=k ? float(many_[0]) : 0; std::copy(body_of_[k].points.begin(),body_of_[k].points.end(),b.points.begin()); dev.setUniforms(0,&b,sizeof b); dev.setIndexBuffer(birdIndex_[k]); dev.drawIndexed(std::uint32_t(body_of_[k].index.size()),0,0,many_[k]); }
    }
    double nearest(int body, Vec, double) override { return body==body_ ? std::max(close_,.15) : 1e300; }
    bool roams(int body) const override { return body==body_; }
    int host() const override { return body_; }
    double ready() const override { return share_; }
    void rest(gfx::Device& dev, int body) override { if (body!=body_) return; release(dev); near_=stands_=told_=false; stale_=true; flock_.rest(); }
    void shutdown(gfx::Device& dev) override { release(dev); drop(dev); }

private:
    struct Block { float right[4], ahead[4], up[4], at[4], soil[4], sand[4], clip[16], feet[spire::kMostTowers]; };
    struct BirdBlock { float right[4], ahead[4], up[4], at[4], misc[4]; std::array<std::array<float,4>,96> points; };
    Vec mid() const { return at_+z_*(kTall*.45); }
    void release(gfx::Device& dev) { for (auto* b:{&points_,&index_,&birdIndex_[0],&birdIndex_[1]}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; } if (places_.valid()) dev.destroyTexture(places_); places_={}; }
    void drop(gfx::Device& dev) { for (auto* p:{&pipe_,&castPipe_,&birdPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto* s:{&shader_,&cast_,&bird_}) { if (s->valid()) dev.destroyShader(*s); *s={}; } }
    void make(gfx::Device& dev) {
        release(dev); spire::Mesh m; for (std::size_t i=0;i<towers_.size();++i) spire::build(m,towers_[i],int(i),lean_ ? 1.6f : 1.f); count_=std::uint32_t(m.index.size());
        gfx::BufferDesc b; b.type=gfx::BufferType::Vertex; b.size=m.points.size()*sizeof(spire::Point); b.data=m.points.data(); b.label="spires"; points_=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=m.index.size()*4; b.data=m.index.data(); index_=dev.createBuffer(b); stale_=false;
    }
    /// The way of all for this moment; only those in the picture go to the video card.
    void fly(gfx::Device& dev, const Frame& f) {
        const auto start=std::chrono::steady_clock::now(); const bool dark=light_ && light_(body_,z_)<kDark; now_=f.seconds; flock_.step(std::min(f.dt,.1f),now_,dark); if (!flock_.out()) return;
        if (!places_.valid()) {
            for (int k=0;k<2;++k) { body_of_[k]=spire::body(k==0); gfx::BufferDesc b; b.type=gfx::BufferType::Index; b.size=body_of_[k].index.size()*2; b.data=body_of_[k].index.data(); b.label="spires, flock"; birdIndex_[k]=dev.createBuffer(b); }
            gfx::TextureDesc d; d.width=kRow*2; d.height=(flock_.count()+kRow-1)/kRow; d.format=gfx::PixelFormat::RGBA32F; d.filter=gfx::Filter::Nearest; d.label="spires, flock"; places_=dev.createTexture(d); }
        const auto set=[&](float* o, Vec v) { const auto q=f.toSceneAxis(v); o[0]=float(q.x/f.unit); o[1]=float(q.y/f.unit); o[2]=float(q.z/f.unit); }; auto& b=block_; set(b.right,x_); set(b.ahead,y_); set(b.up,z_); const auto o=f.toScene(at_); b.at[0]=o.x; b.at[1]=o.y; b.at[2]=o.z; b.at[3]=float(f.unit);
        const float dot=float(2*std::tan(f.camera.fovY*.5)/f.height); b.misc[0]=dot; b.misc[1]=float(Dot::size(f.height));
        // Planes of the picture in the axes of the place.
        const auto v=f.camera.view(); const auto axis=[&](int r) { const Vec d=f.toBodyAxis({v.at(r,0),v.at(r,1),v.at(r,2)}); return std::array<float,3>{float(planet::dot(d,x_)),float(planet::dot(d,y_)),float(planet::dot(d,z_))}; }; const auto X=axis(0), Y=axis(1), Z=axis(2);
        const float ty=float(std::tan(f.camera.fovY*.5)*(1+std::fabs(f.camera.lensShift.y))), tx=float(std::tan(f.camera.fovY*.5)*f.width/f.height*(1+std::fabs(f.camera.lensShift.x))); near_list_.clear(); far_list_.clear();
        for (std::size_t i=0;i<std::size_t(flock_.count());++i) { if (!flock_.flies(i)) continue; auto p=flock_.at(i); const float own=feet_[std::size_t(flock_.tower(i))]; const float x=p[0]-eye_[0], y=p[1]-eye_[1], z=p[2]+own-eye_[2], c=-(Z[0]*x+Z[1]*y+Z[2]*z); if (c<.3f) continue;
            if (std::fabs(X[0]*x+X[1]*y+X[2]*z)>c*tx+1.5f || std::fabs(Y[0]*x+Y[1]*y+Y[2]*z)>c*ty+1.5f) continue; auto q=flock_.bird(i,f.seconds); q.at[2]+=own; (c<kClose && near_list_.size()<kFine ? near_list_ : far_list_).push_back(q); }
        // Two texels an animal: a stream per instance is not there on WebGL. First the near ones, then the others.
        many_[0]=std::uint32_t(near_list_.size()); many_[1]=std::uint32_t(far_list_.size()); near_list_.insert(near_list_.end(),far_list_.begin(),far_list_.end()); if (near_list_.empty()) return;
        const int rows=int(near_list_.size()+kRow-1)/kRow; near_list_.resize(std::size_t(rows)*kRow); dev.updateTexture(places_,0,0,kRow*2,rows,near_list_.data(),kRow*int(sizeof(spire::Bird)));
        took_=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    }
    void put(gfx::Device& dev, const Frame& f, const aiverse::render::mat4& clip) {
        if (!points_.valid()) return; Block b{}; const auto set=[&](float* o, Vec v) { const auto q=f.toSceneAxis(v); o[0]=float(q.x/f.unit); o[1]=float(q.y/f.unit); o[2]=float(q.z/f.unit); };
        const auto o=f.toScene(at_); set(b.right,x_); set(b.ahead,y_); set(b.up,z_); b.at[0]=o.x; b.at[1]=o.y; b.at[2]=o.z; b.at[3]=float(f.unit); std::copy(spec_.soil,spec_.soil+3,b.soil); std::copy(spec_.sand,spec_.sand+3,b.sand); b.soil[3]=float(2*std::tan(f.camera.fovY*.5)/f.height); std::memcpy(b.clip,clip.m,sizeof b.clip);
        std::copy(feet_.begin(),feet_.end(),b.feet); dev.setUniforms(0,&b,sizeof b); dev.setVertexBuffer(points_); dev.setIndexBuffer(index_); dev.drawIndexed(count_,0);
    }

    std::function<void()> sun_; std::function<const Air*(int)> air_; Height height_; std::function<double(int, Vec)> light_; bool lean_=false; int body_=-1; double radius_=1, level_=0, close_=1e300, share_=1, ask_=0, took_=0, now_=0; SpireSpec spec_; Vec x_, y_, z_, at_; std::array<float,3> eye_{};
    std::vector<spire::Tower> towers_; std::vector<float> feet_; spire::Flock flock_; spire::Body body_of_[2]; std::vector<spire::Bird> near_list_, far_list_; std::uint32_t many_[2]{}, count_=0; BirdBlock block_{};
    bool stands_=false, near_=false, told_=false, stale_=true; gfx::BufferHandle points_, index_, birdIndex_[2]; gfx::TextureHandle places_; gfx::ShaderHandle shader_, cast_, bird_; gfx::PipelineHandle pipe_, castPipe_, birdPipe_;

    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { vec4 cRight, cAhead, cUp, cAt, cSoil, cSand; mat4 cClip; vec4 cFeet[16]; };
vec3 scene(vec3 p,float who){ int i=int(who+.5); return cAt.xyz+cRight.xyz*p.x+cAhead.xyz*p.y+cUp.xyz*(p.z+cFeet[i>>2][i&3]); }
)";
    static constexpr const char* kCast=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_more; out float v_hole;
void main(){ v_hole=a_more.x; gl_Position=cClip*vec4(scene(a_at,a_n.w),1.); }
)";
    static constexpr const char* kCastFragment="in float v_hole; void main(){ if(v_hole<.33) discard; }\n";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_more;
out vec3 v_pos; out vec3 v_n; out vec3 v_own; out vec4 v_more; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky;
void main(){ vec3 s=scene(a_at,a_n.w), n=a_n.xyz/127.5-1.; vec3 up=normalize(cAt.xyz*cAt.w+aEye.xyz); float mu=dot(up,aTo.xyz);
#ifdef SUNS
  airUp=up;
#endif
  v_pos=s; v_own=a_at; v_more=a_more; v_n=cRight.xyz*n.x+cAhead.xyz*n.y+cUp.xyz*n.z; v_sun=airSun(max(length(s*cAt.w+aEye.xyz),aSize.x),mu)*.31830989; v_sky=airSky(mu)*.31830989;
  airThrough(normalize(s),length(s)*cAt.w,v_haze,v_left); gl_Position=u_viewProj*vec4(place(s),1.); }
)";
    // Earth that dried in beds: streaks down the walls, a pale crust, pits, grains; every size fades before it is finer than a dot.
    static constexpr const char* kFragment=R"(
in vec3 v_pos; in vec3 v_n; in vec3 v_own; in vec4 v_more; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky;
layout(location=0) out vec4 o_color;
void main(){
  if(v_more.x<.33) discard;
  vec3 up=normalize(cAt.xyz*cAt.w+aEye.xyz), v=-normalize(v_pos), face=normalize(v_n); if(dot(face,v)<-.35) face=-face; float foot=length(v_pos)*cAt.w*cSoil.w, mu=dot(up,aTo.xyz), inside=v_more.w;
  float e=max(foot*1.5,.004), h=skin(v_own,foot); vec3 tilt=vec3(skin(v_own+vec3(e,0,0),foot),skin(v_own+vec3(0,e,0),foot),skin(v_own+vec3(0,0,e),foot))-h; tilt/=e;
  vec3 slope=(cRight.xyz*tilt.x+cAhead.xyz*tilt.y+cUp.xyz*tilt.z)*cAt.w; vec3 n=normalize(face-(slope-face*dot(slope,face))*.85);
  float a=speck(v_own*vec3(.8,.8,.5)), streak=speck(vec3(v_own.xy*3.2,v_own.z*.22)+5.), bed=speck(vec3(v_own.xy*.18,v_own.z*1.9+1.4*a)), grain=speck(v_own*38.);
  vec3 base=mix(cSoil.rgb*.80,mix(cSoil.rgb,cSand.rgb,.45),.15+.55*bed); base=mix(base,cSoil.rgb*vec3(.42,.36,.34),smoothstep(.45,.80,streak)*.72); base=mix(base,cSand.rgb*.95,smoothstep(.66,.88,speck(v_own*vec3(1.1,1.1,.55)+21.))*.38);
  base*=(.70+.36*v_more.z)*(.84+.28*a)*mix(1.,.80+.40*grain,seen(.05,foot)); base*=1.+clamp(h*3.4,-.38,.25);       // hollows are darker
  float dust=(1.-inside)*clamp(smoothstep(1.3,.0,v_own.z+.9*(a-.5))*.9+smoothstep(.55,.95,dot(n,up))*.45,0.,.95); base=mix(base,mix(cSoil.rgb,cSand.rgb,.55),dust); if(aSeason.x>0.) base=snowed(base,n,up,1.);
  float open=v_more.y, nl=max(dot(n,aTo.xyz),0.)*smoothstep(-.05,.12,dot(face,aTo.xyz)), shade=nl>0.?sunShade(v_pos,face):0., lift=dot(n,up); vec3 back=mix(cSoil.rgb,cSand.rgb,.5)*(v_sun*max(mu,0.)+v_sky);
  // Inside only what comes in at the mouth and thrown from wall to wall, so it is redder with the depth.
  vec3 wall=mix(vec3(1.),base*1.9,inside*.8); vec3 col=base*(v_sun*nl*shade*smoothstep(-.02,.05,mu)+(v_sky*(.5+.5*lift)+back*(.5-.5*lift))*open*wall);
#ifdef SUNS
  col+=base*moreLight(v_pos,n,face,v,.12,1.,1.);
#endif
  if(aTorch.x>0.) col+=base*torchOn(v_pos,n,face,cAt.w)*(.35+.65*open);
  o_color=vec4(rtsEncodeScene(col*v_left+v_haze),1.);
}
)";
    static constexpr const char* kBirdBlock="layout(std140) uniform U0 { vec4 cRight, cAhead, cUp, cAt, cMisc; vec4 cBody[96]; };\n";
    static constexpr const char* kBirdVertex=R"(
uniform highp sampler2D tex4;
out vec3 v_pos; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky; out vec3 v_own;
vec3 axis(vec3 p){ return cRight.xyz*p.x+cAhead.xyz*p.y+cUp.xyz*p.z; }
void main(){ int who=gl_InstanceID+int(cMisc.z+.5); ivec2 cell=ivec2((who&127)*2,who>>7); vec4 a_at=texelFetch(tex4,cell,0), a_way=texelFetch(tex4,cell+ivec2(1,0),0), q=cBody[gl_VertexID]; vec3 to=normalize(a_way.xyz+vec3(0,0,1e-4)), side=cross(to,vec3(0,0,1)); float l=length(side); side=l>.05?side/l:vec3(1,0,0); vec3 top=cross(side,to);
  vec3 middle=cAt.xyz+axis(a_at.xyz); float far=length(middle)*cAt.w, size=max(a_at.w,far*cMisc.x*cMisc.y*2.2);        // never finer than two dots, else it flickers
  // The wing beats from the shoulder, its end comes after.
  float beat=a_way.w*6.2831853, s=abs(q.w), up=sin(beat)*.75+.16, late=sin(beat-1.1)*.55, turn=up+late*max(s-.45,0.), y=q.y-(.5+.5*cos(beat))*.05*s; vec3 p=vec3(q.x*cos(turn),y,q.z+abs(q.x)*sin(turn)-.05*sin(beat));
  v_own=vec3(q.xy,s); vec3 w=(side*p.x+to*p.y+top*p.z)*size, c=middle+axis(w); vec3 at=normalize(middle*cAt.w+aEye.xyz); float mu=dot(at,aTo.xyz);
#ifdef SUNS
  airUp=at;
#endif
  v_pos=c; v_sun=airSun(max(length(middle*cAt.w+aEye.xyz),aSize.x),mu)*.31830989*smoothstep(-.02,.05,mu); v_sky=airSky(mu)*.31830989; airThrough(normalize(c),length(c)*cAt.w,v_haze,v_left); gl_Position=u_viewProj*vec4(place(c),1.); }
)";
    static constexpr const char* kBirdFragment=R"(
in vec3 v_pos; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; in vec3 v_own; layout(location=0) out vec4 o_color;
void main(){ vec3 v=-normalize(v_pos), n=cross(dFdx(v_pos),dFdy(v_pos)); n=dot(n,n)>0.?normalize(n):v; if(dot(n,v)<0.) n=-n; vec3 up=normalize(cAt.xyz*cAt.w+aEye.xyz);
  float skin=smoothstep(.03,.12,v_own.z), bone=smoothstep(.02,.0,abs(fract(v_own.z*4.2+v_own.y*1.5)-.5)*.2); vec3 base=mix(vec3(.105,.098,.095),vec3(.17,.125,.10),skin)*(1.-.45*bone*skin);
  float nl=dot(n,aTo.xyz), gloss=pow(max(dot(n,normalize(v+aTo.xyz)),0.),40.)*(1.-skin)*.5; vec3 col=base*(v_sun*(max(nl,0.)+max(-nl,0.)*.35*skin)+v_sky*(.6+.4*dot(n,up)))+v_sun*gloss*.2;
  if(aTorch.x>0.){ col+=base*(torchLight(v_pos*cAt.w,n)+torchBack(v_pos*cAt.w,n))*1.2+torchShine(v_pos*cAt.w,n,30.)*(1.-.6*skin); }
  o_color=vec4(rtsEncodeScene(col*v_left+v_haze),1.); }
)";
};

} // namespace genesis::world
