#pragma once
// A layer of the world viewer: one thin pillar of basalt on level ground, the hand of a sundial for a planet of several suns (docs/film-planets.md, M6-117).
// The two far suns stand within 12 degrees of each other, so their shadows part only behind a thing at least five times higher than it is wide.
// Ours, not of the film. Made of numbers when somebody comes near, 20 kB on the video card, gone when he has left.
#include "Air.h"
#include "CampForm.h"
#include "Layer.h"
#include "Shade.h"
#include "Suns.h"
#include "engine/render/Shaders.h"
#include <cstring>
#include <functional>
#include <string>

namespace genesis::world {
namespace gfx=aiverse::gfx;

struct PillarSpec { double lat=0, lon=0, tall=8; float soil[3]{.3f,.2f,.13f}; };

class Pillar final : public Layer {
public:
    using Height=std::function<double(int body, Vec direction)>;        // of the ground over the radius, m; NaN while nobody knows
    static constexpr double kSeen=20000, kDeep=.8, kWide=.044;          // metres: from here on it is less than a dot; of it below the ground; half its width in heights
    Pillar(std::function<void()> sun, std::function<const Air*(int)> air, Height height) : sun_(std::move(sun)), air_(std::move(air)), height_(std::move(height)) {}
    const char* name() const override { return "pillar"; }
    void set(int body, double radius, const PillarSpec& s) {
        body_=body; spec_=s; radius_=radius; z_=planet::direction(s.lat,s.lon); const double lo=s.lon*planet::kPi/180; x_={-std::sin(lo),0,-std::cos(lo)}; y_=planet::cross(z_,x_);
        stands_=told_=false; stale_=true; form_=form(s.tall);
    }
    const PillarSpec& spec() const { return spec_; }
    /// Basalt cools into six-sided columns and cracks across them: drums a little out of line with each other, the uppermost broken aslant.
    static camp::Mesh form(double tall) {
        using camp::V; camp::Mesh m; const camp::Colour stone{.088,.083,.078,.25}; const auto draw=[](int i) { const double s=std::sin(i*127.1+3.7)*43758.5453; return s-std::floor(s); };
        const double wide=tall*kWide; double z=-kDeep; const int drums=int(std::ceil(tall/.95)); const double step=(tall+kDeep)/drums;
        for (int d=0;d<drums;++d) {
            const double t=(z+step*.5)/tall, r=wide*(1.12-.30*std::max(t,0.)), dx=(draw(d*7)-.5)*wide*.16, dy=(draw(d*7+1)-.5)*wide*.16, turn=(draw(d*7+2)-.5)*.10, cut=std::min(.028,r*.12), top=z+step;
            const auto at=[&](int i, double h, double in) { i%=6; const double a=i*planet::kPi/3+turn+(draw(i+50)-.5)*.22, q=(r-in)*(1+(draw(i+60)-.5)*.16), aslant=d+1==drums && h>z+step*.5 ? std::cos(a-.8)*wide*1.3 : 0; return V{dx+std::cos(a)*q,dy+std::sin(a)*q,h+aslant}; };
            for (int i=0;i<6;++i) {
                m.quad(at(i,z,cut),at(i+1,z,cut),at(i+1,z+cut,0),at(i,z+cut,0),stone,camp::kPaint); m.quad(at(i,z+cut,0),at(i+1,z+cut,0),at(i+1,top-cut,0),at(i,top-cut,0),stone,camp::kPaint);
                m.quad(at(i,top-cut,0),at(i+1,top-cut,0),at(i+1,top,cut),at(i,top,cut),stone,camp::kPaint);
            }
            for (int i=1;i<5;i+=2) m.quad(at(0,top,cut),at(i,top,cut),at(i+1,top,cut),at((i+2)%6,top,cut),stone,camp::kPaint);
            if (d) for (int i=1;i<5;i+=2) m.quad(at(0,z,cut),at((i+2)%6,z,cut),at(i+1,z,cut),at(i,z,cut),stone,camp::kPaint);
            z=top;
        }
        return m;
    }

    bool init(gfx::Device& dev) override {
        const std::string apart=Suns::many ? "#define SUNS_APART\n" : "", v=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+apart+airGlsl(4)+kBlock+kVertex, f=std::string(AIVERSE_GLSL_FRAME)+apart+airGlsl(4)+kBlock+pagedShadowGlsl()+sunsShade("cAt.w")+kFragment, c=std::string(kBlock)+kCast;
        gfx::ShaderDesc d; d.uniformSlots=kSunUniforms; d.textureSlots=kSunTextures; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.label="pillar"; shader_=dev.createShader(d); if (!shader_.valid()) return false;
        d.uniformSlots=1; d.textureSlots=0; d.glslVertex=c.c_str(); d.glslFragment="void main() {}\n"; d.label="pillar, shadow"; cast_=dev.createShader(d); if (!cast_.valid()) return false;
        gfx::PipelineDesc p; p.shader=shader_; p.stride=sizeof(camp::Point); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="pillar"; p.attrCount=2;
        p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4,12};
        pipe_=dev.createPipeline(p); p.shader=cast_; p.attrCount=1; p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; p.label="pillar, shadow"; castPipe_=dev.createPipeline(p); return pipe_.valid() && castPipe_.valid();
    }
    bool suns(gfx::Device& dev) override { dev.waitIdle(); drop(dev); return init(dev); }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return; near_=false; close_=1e300; share_=1; if (planet::length(f.eye-z_*planet::length(f.eye))>kSeen || f.altitude>kSeen) return;
        // It stands on the lowest ground under its rim; finer ground that comes later moves it.
        double low=1e300; for (int i=0;i<4;++i) { const double a=i*planet::kPi/2, h=height_(body_,planet::normalize(z_*radius_+x_*(std::cos(a)*.3)+y_*(std::sin(a)*.3))); if (!std::isfinite(h)) { share_=stands_; if (!stands_) return; low=level_; break; } low=std::min(low,h); }
        if (!stands_ || std::fabs(low-level_)>.003) { level_=low; at_=z_*(radius_+low); told_=false; } stands_=near_=true;
        if (stale_) { release(dev); gfx::BufferDesc b; b.type=gfx::BufferType::Vertex; b.size=form_.points.size()*sizeof(camp::Point); b.data=form_.points.data(); b.label="pillar"; points_=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=form_.index.size()*4; b.data=form_.index.data(); index_=dev.createBuffer(b); stale_=false; }
        const Vec d=f.eye-at_; const double h=planet::dot(d,z_), s=std::hypot(planet::dot(d,x_),planet::dot(d,y_)); close_=std::hypot(std::max(s-spec_.tall*.045,0.),std::max(h-spec_.tall*1.03,0.));
    }
    void casts(const Frame& f, Casts& out) override { if (f.body==body_ && near_ && !told_) { out.changed.push_back({mid(),spec_.tall*.6+kDeep}); told_=true; } }
    void shadow(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || !near_ || f.column.moving || !f.column.meets(mid()-f.eye,spec_.tall*.6)) return; dev.setPipeline(castPipe_); put(dev,f,f.sunClip);
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || !near_ || f.needed(mid(),spec_.tall*.6)<1) return; const Air* a=air_(body_); if (!a || !a->sheets) return; dev.setPipeline(pipe_); sun_(); a->bind(dev,4); put(dev,f,{});
    }
    double nearest(int body, Vec, double) override { return body==body_ ? std::max(close_,.15) : 1e300; }
    bool roams(int body) const override { return body==body_; }
    int host() const override { return body_; }
    double ready() const override { return share_; }
    void rest(gfx::Device& dev, int body) override { if (body!=body_) return; release(dev); near_=stands_=told_=false; stale_=true; }
    void shutdown(gfx::Device& dev) override { release(dev); drop(dev); }

private:
    struct Block { float right[4], ahead[4], up[4], at[4], soil[4], clip[16]; };
    Vec mid() const { return at_+z_*(spec_.tall*.5); }
    void release(gfx::Device& dev) { for (auto* b:{&points_,&index_}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; } }
    void drop(gfx::Device& dev) { for (auto* p:{&pipe_,&castPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto* s:{&shader_,&cast_}) { if (s->valid()) dev.destroyShader(*s); *s={}; } }
    void put(gfx::Device& dev, const Frame& f, const aiverse::render::mat4& clip) {
        if (!points_.valid()) return; Block b{}; const auto set=[&](float* o, Vec v) { const auto q=f.toSceneAxis(v); o[0]=float(q.x/f.unit); o[1]=float(q.y/f.unit); o[2]=float(q.z/f.unit); };
        const auto o=f.toScene(at_); set(b.right,x_); set(b.ahead,y_); set(b.up,z_); b.at[0]=o.x; b.at[1]=o.y; b.at[2]=o.z; b.at[3]=float(f.unit); std::copy(spec_.soil,spec_.soil+3,b.soil); b.soil[3]=float(2*std::tan(f.camera.fovY*.5)/f.height); std::memcpy(b.clip,clip.m,sizeof b.clip);
        dev.setUniforms(0,&b,sizeof b); dev.setVertexBuffer(points_); dev.setIndexBuffer(index_); dev.drawIndexed(std::uint32_t(form_.index.size()),0);
    }

    std::function<void()> sun_; std::function<const Air*(int)> air_; Height height_; int body_=-1; double radius_=1, level_=0, close_=1e300, share_=1; PillarSpec spec_; Vec x_, y_, z_, at_; camp::Mesh form_;
    bool stands_=false, near_=false, told_=false, stale_=true; gfx::BufferHandle points_, index_; gfx::ShaderHandle shader_, cast_; gfx::PipelineHandle pipe_, castPipe_;

    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { vec4 cRight, cAhead, cUp, cAt, cSoil; mat4 cClip; };
vec3 scene(vec3 p){ return cAt.xyz+cRight.xyz*p.x+cAhead.xyz*p.y+cUp.xyz*p.z; }
)";
    static constexpr const char* kCast=R"(
layout(location=0) in vec3 a_at;
void main(){ gl_Position=cClip*vec4(scene(a_at),1.); }
)";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n;
out vec3 v_pos; out vec3 v_n; out vec3 v_own; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky;
void main(){ vec3 s=scene(a_at), n=a_n.xyz/127.5-1.; vec3 up=normalize(cAt.xyz*cAt.w+aEye.xyz); float mu=dot(up,aTo.xyz);
#ifdef SUNS
  airUp=up;
#endif
  v_pos=s; v_own=a_at; v_n=normalize(cRight.xyz*n.x+cAhead.xyz*n.y+cUp.xyz*n.z); v_sun=airSun(max(length(s*cAt.w+aEye.xyz),aSize.x),mu)*.31830989; v_sky=airSky(mu)*.31830989;
  airThrough(normalize(s),length(s)*cAt.w,v_haze,v_left); gl_Position=u_viewProj*vec4(place(s),1.); }
)";
    static constexpr const char* kFragment=R"(
in vec3 v_pos; in vec3 v_n; in vec3 v_own; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky;
layout(location=0) out vec4 o_color;
float dice(vec3 i){ i=mod(i,289.); return fract(sin(dot(i,vec3(127.1,311.7,74.7)))*4375.8547); }
float speck(vec3 p){ vec3 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(mix(dice(i),dice(i+vec3(1,0,0)),f.x),mix(dice(i+vec3(0,1,0)),dice(i+vec3(1,1,0)),f.x),f.y),mix(mix(dice(i+vec3(0,0,1)),dice(i+vec3(1,0,1)),f.x),mix(dice(i+vec3(0,1,1)),dice(i+vec3(1,1,1)),f.x),f.y),f.z); }
void main(){
  vec3 up=normalize(cAt.xyz*cAt.w+aEye.xyz), v=-normalize(v_pos), face=normalize(v_n), n=face; float foot=length(v_pos)*cAt.w*cSoil.w, mu=dot(up,aTo.xyz);
  // Pits and grain fade out before they are finer than a dot.
  float a=speck(v_own*5.), b=speck(v_own*23.), c=speck(v_own*110.), kb=smoothstep(.05,.012,foot), kc=smoothstep(.01,.0025,foot); vec3 q=v_own*23., tilt=(vec3(speck(q+vec3(.4,0,0)),speck(q+vec3(0,.4,0)),speck(q+vec3(0,0,.4)))-b)*kb*.9;
  n=normalize(n-(cRight.xyz*tilt.x+cAhead.xyz*tilt.y+cUp.xyz*tilt.z)*cAt.w);
  vec3 base=vec3(.088,.083,.078)*(.62+.55*a+.35*(b-.5)*kb+.5*(c-.5)*kc); base=mix(base,vec3(.15,.095,.06),smoothstep(.55,.85,speck(v_own*vec3(3.,3.,.7)+9.))*.55);      // rust that rain has washed down
  float dust=clamp(smoothstep(.9,.0,v_own.z+.5*(a-.5))*.8+smoothstep(.4,.95,dot(n,up))*.5,0.,.9); base=mix(base,cSoil.rgb,dust); if(aSeason.x>0.) base=snowed(base,n,up,1.);
  float nl=max(dot(n,aTo.xyz),0.)*smoothstep(-.05,.1,dot(face,aTo.xyz)), shade=nl>0.?sunShade(v_pos,face):0., lift=dot(n,up); vec3 back=cSoil.rgb*(v_sun*max(mu,0.)+v_sky);
  vec3 col=base*(v_sun*nl*shade*smoothstep(-.02,.05,mu)+v_sky*(.5+.5*lift)+back*(.5-.5*lift)*smoothstep(-.3,.6,v_own.z));
#ifdef SUNS
  col+=base*moreLight(v_pos,n,face,v,.12,1.,1.);
#endif
  if(aTorch.x>0.) col+=base*torchOn(v_pos,n,face,cAt.w);
  o_color=vec4(rtsEncodeScene(col*v_left+v_haze),1.);
}
)";
};

} // namespace genesis::world
