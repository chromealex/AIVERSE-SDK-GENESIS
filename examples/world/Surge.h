#pragma once
// A layer of the world viewer: waves as high as mountains that go round a planet of nothing but sea, one after another, along its meridians.
// Miller's planet of "Interstellar" has them (docs/film-planets.md). The film gives how high and how often; how wide, how steep and how fast is ours.
//
// Between two crests the sea is that of Sea.h. A wave is a mesh of its own over it, finest under the eye: it stands in the sheet of the ground too, so
// the sea ends at its foot and clouds end at its slope, as at a mountain. Where it is depends on nothing but the date, so the camera, the page and
// the picture agree: crest(), heightAt().
#include "Air.h"
#include "Layer.h"
#include "Volume.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <vector>

namespace genesis::world {

struct SurgeSpec {
    double height=1200;         // m, of the crest over the still sea
    double hours=1;             // from one crest to the next at one place
    int ridges=99;              // round the planet
    double front=900, back=2600;// m: the slope the wave drives before itself and the long one behind
};

class Surge final : public Layer {
public:
    explicit Surge(std::function<const Air*(int)> air, bool phone=false) : air_(std::move(air)), phone_(phone) {}
    const char* name() const override { return "surge"; }
    void set(int body, double radius, const SurgeSpec& s) { body_=body; radius_=radius; spec_=s; }
    int body() const { return body_; }
    const std::string& error() const { return error_; }

    /// Ways of the crests to the west, 0..1 of the way from one to the next.
    double phase(double jd) const { const double t=(jd-2451545)*24/spec_.hours; return t-std::floor(t); }
    /// Longitude of the crest nearest to a longitude, both radians.
    double crest(double longitude, double jd) const { const double step=2*planet::kPi/spec_.ridges, p=phase(jd); return (std::round(longitude/step+p)-p)*step; }
    double speed() const { return 2*planet::kPi*radius_/spec_.ridges/(spec_.hours*3600); }        // m/s at the equator
    /// Metres of a wave over the still sea; 0 between them.
    double heightAt(Vec up, double jd) const {
        const double lat=std::asin(std::clamp(up.y,-1.,1.)), lon=planet::longitude(up)*planet::kPi/180, y=lat*radius_, s=(lon-crest(lon,jd))*radius_*std::cos(lat)-aside(y);
        return std::max(tall(lat)*bell(s)-kSink,0.);
    }
    /// Metres to the west of the nearest crest that comes this way; below zero: it has just passed.
    double before(Vec up, double jd) const { const double lat=std::asin(std::clamp(up.y,-1.,1.)), lon=planet::longitude(up)*planet::kPi/180; return (crest(lon,jd)-lon)*radius_*std::cos(lat)+aside(lat*radius_); }

    bool init(gfx::Device& dev) override {
        const std::string head=std::string(kPlaceGlsl)+kBlock+kShape, air=airGlsl(0);
        const auto make=[&](const std::string& v, const std::string& f, int textures, int blocks, bool sheet, const char* label) {
            gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.textureSlots=textures; s.uniformSlots=blocks; s.label=label;
            gfx::PipelineDesc d; d.shader=dev.createShader(s); if (!d.shader.valid()) { error_=std::string(label)+": "+dev.lastError(); return gfx::PipelineHandle{}; } shaders_.push_back(d.shader);
            d.stride=8; d.indexType=gfx::IndexType::UInt16; d.cull=gfx::CullMode::None; d.label=label; d.attrs[0]={0,gfx::VertexFormat::Float2,0}; d.attrCount=1;
            if (sheet) { d.colorFormat=gfx::PixelFormat::RGBA16F; d.colorAttachmentCount=2; d.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; }
            const auto h=dev.createPipeline(d); if (!h.valid()) error_=std::string(label)+": "+dev.lastError(); return h; };
        lit_=make(head+kVertex,std::string(kPlaceGlsl)+kBlock+kShape+air+(phone_ ? "#define OCTAVES 6\n" : "#define OCTAVES 10\n")+kLit,CloudAir::kTextures,3,false,"giant wave");
        bare_=make(head+kVertex,std::string(kBlock)+kSheet,0,1,true,"giant wave, sheet");
        const int nx=phone_ ? 96 : 160, ny=phone_ ? 72 : 112; std::vector<float> v; std::vector<std::uint16_t> k;
        for (int j=0;j<=ny;++j) for (int i=0;i<=nx;++i) { v.push_back(float(i)*2/nx-1); v.push_back(float(j)*2/ny-1); }
        for (int j=0;j<ny;++j) for (int i=0;i<nx;++i) { const int a=j*(nx+1)+i; for (int q:{a,a+1,a+nx+2,a,a+nx+2,a+nx+1}) k.push_back(std::uint16_t(q)); }
        gfx::BufferDesc b; b.size=v.size()*4; b.data=v.data(); b.label="giant wave"; points_=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=k.size()*2; b.data=k.data(); index_=dev.createBuffer(b); count_=std::uint32_t(k.size());
        return lit_.valid() && bare_.valid() && points_.valid() && index_.valid();
    }

    void prepare(gfx::Device&, const Frame& f) override {
        if (f.body!=body_) return;
        shown_.clear(); const double r=planet::length(f.eye), high=std::max(r-f.radius,0.); if (high>kGone || f.pixels<200) return;
        jd_=f.julianDay; const Vec up=f.eye*(1/r); const double lat=std::asin(std::clamp(up.y,-1.,1.)), lon=planet::longitude(up)*planet::kPi/180, step=2*planet::kPi/spec_.ridges, near=crest(lon,jd_);
        const double sight=std::sqrt(2*f.radius*high+high*high)+std::sqrt(2*f.radius*spec_.height), round=f.radius*std::max(std::cos(lat),.2);
        const double grow=1-ease(std::log(.35*kGone),std::log(kGone),std::log(std::max(high,1.)));
        Uniforms u{}; const Vec east=planet::normalize(planet::cross({0,1,0},up)), north=planet::cross(up,east);
        const auto axis=[&](Vec v, double w) { const auto q=f.toSceneAxis(v); return float4{q.x,q.y,q.z,float(w)}; };
        u.x=axis(east,f.radius); u.y=axis(north,f.unit); u.z=axis(up,high); u.at={float(std::sin(lat)),float(std::cos(lat)),float(lat*f.radius),float(std::min(sight*1.05,f.radius*1.2))};
        u.form={float(spec_.height*grow),float(spec_.front),float(spec_.back),float(2*std::tan(double(f.camera.fovY)*.5)/f.height)};
        // Water stays where it is while a wave goes through it: ripples belong to places, not to the wave. Counted from the eye, or single floats would shake.
        const double e=lon*round, n=lat*f.radius; for (int i=0;i<10;++i) { const double cell=kCell/double(1<<i), run=std::sqrt(9.81*cell/(2*planet::kPi))*std::fmod(f.seconds,36000.), turn=.7+i*2.4; const auto in=[&](double v) { return float(v-std::floor(v/kCell)*kCell); };
            (&u.drift[i/2].x)[i%2*2]=in(e+run*std::cos(turn)); (&u.drift[i/2].x)[i%2*2+1]=in(n+run*std::sin(turn)); }
        for (int k=-kMost;k<=kMost;++k) {
            const double off=near+k*step-lon, far=std::fabs(off)*round; if (far>sight+spec_.back*5 || std::fabs(off)>1.4) continue;
            u.ridge={float(off),float(-off*round-aside(n)),0,0}; shown_.push_back(u);
        }
        std::sort(shown_.begin(),shown_.end(),[](const Uniforms& a, const Uniforms& b) { return std::fabs(a.ridge.x)<std::fabs(b.ridge.x); });
    }
    void sheet(gfx::Device& dev, const Frame& f, const aiverse::render::mat4& clip) override { if (f.body==body_) all(dev,f,bare_,clip,nullptr); }
    void opaque(gfx::Device& dev, const Frame& f) override {
        const Air* a=f.body==body_ ? air_(body_) : nullptr; if (!a || !a->sheets) return;
        all(dev,f,lit_,f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view(),a);
    }
    int host() const override { return body_; }
    bool moves() const { return !shown_.empty(); }
    void shutdown(gfx::Device& dev) override {
        for (auto* p:{&lit_,&bare_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; }
        for (auto s:shaders_) dev.destroyShader(s);
        shaders_.clear(); for (auto* b:{&points_,&index_}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; }
    }

private:
    static constexpr double kGone=3e5, kSink=1.5, kCell=512;    // m: from here up no wave is seen; its foot lies so deep in the sea; the longest ripple
    static constexpr int kMost=4;
    struct Uniforms { float clip[16]; float4 x, y, z, at, form, ridge, drift[5]; };
    static double ease(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    // The same three as in kShape below.
    static double bell(double s, double front, double back) { const double c=1/std::cosh(std::clamp(s/(s<0 ? front : back),-20.,20.)); return c*c; }
    double bell(double s) const { return bell(s,spec_.front,spec_.back); }
    static double aside(double y) { return 1500*std::sin(y/47000)+420*std::sin(y/13000+2); }
    double tall(double lat) const { const double y=lat*radius_; return spec_.height*(1-ease(.87,1.26,std::fabs(lat)))*(.86+.10*std::sin(y/31000)+.04*std::sin(y/9300+1)); }

    void all(gfx::Device& dev, const Frame&, gfx::PipelineHandle pipe, const aiverse::render::mat4& clip, const Air* air) {
        if (shown_.empty() || !pipe.valid()) return;
        dev.setPipeline(pipe); if (air) air->bind(dev,0); dev.setVertexBuffer(points_,0); dev.setIndexBuffer(index_);
        for (auto& u:shown_) { std::copy(clip.m,clip.m+16,u.clip); dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(count_); }
    }

    std::function<const Air*(int)> air_; bool phone_; int body_=-1; double radius_=1, jd_=0; SurgeSpec spec_; std::vector<Uniforms> shown_; std::string error_;
    gfx::PipelineHandle lit_, bare_; std::vector<gfx::ShaderHandle> shaders_; gfx::BufferHandle points_, index_; std::uint32_t count_=0;

    // sX, sY, sZ: east, north, up at the eye in the scene; w: radius, metres in a scene unit, height of the eye. sAt: sine and cosine of its latitude, metres
    // from the equator, metres to the north and south that are drawn. sForm: height, front, back, a pixel at one metre. sRidge: the crest from the eye, radians of
    // longitude; the eye from the crest, m. sDrift: the ripples.
    static constexpr const char* kBlock="layout(std140) uniform U0 { mat4 sClip; vec4 sX,sY,sZ,sAt,sForm,sRidge,sDrift[5]; };\n";
    static constexpr const char* kShape=R"(
float waveAside(float y){ return 1500.*sin(y/47000.)+420.*sin(y/13000.+2.); }
float waveTall(float y){ return sForm.x*(1.-smoothstep(.87,1.26,abs(y)/sX.w))*(.86+.10*sin(y/31000.)+.04*sin(y/9300.+1.)); }
float waveBell(float s){ float c=1./cosh(clamp(s/(s<0.?sForm.y:sForm.z),-20.,20.)); return c*c; }
float waveHigh(float s,float y){ return waveTall(y)*waveBell(s)-1.5; }
)";
    // The mesh is finest at the eye and reaches to the foot of the wave and to the horizon. Metres from the eye without big numbers: half angles.
    static constexpr const char* kVertex=R"(
layout(location=0) in vec2 aAt; out vec3 vPos; out vec4 vWave;
void main(){
  float lo=-4.*sForm.y, hi=4.*sForm.z, near=clamp(sRidge.y,lo*.9,hi*.9), far=max(abs(sRidge.y-near)/3000.,sZ.w/4000.), p=mix(1.9,1.,clamp(far,0.,1.)), s=near+(aAt.x<0.?near-lo:hi-near)*sign(aAt.x)*pow(abs(aAt.x),p);
  float t=sAt.w*sign(aAt.y)*pow(abs(aAt.y),3.), y=clamp(sAt.z+t,-1.28*sX.w,1.28*sX.w), h=waveHigh(s,y), dp=(y-sAt.z)/sX.w, cp=cos(y/sX.w), dl=sRidge.x+(s+waveAside(y))/(sX.w*cp), r=sX.w+h;
  float a=sin(dp*.5), b=sin(dl*.5), k=2.*cp*b*b; vec3 q=vec3(r*cp*sin(dl),r*(sin(dp)+sAt.x*k),-r*(2.*a*a+sAt.y*k)+h-sZ.w);
  vWave=vec4(s,y-sAt.z,h,dl*sX.w*sAt.y); vPos=(sX.xyz*q.x+sY.xyz*q.y+sZ.xyz*q.z)/sY.w; gl_Position=sClip*vec4(place(vPos),1.); }
)";
    static constexpr const char* kSheet=R"(
in vec3 vPos; in vec4 vWave; layout(location=0) out vec4 o; layout(location=1) out vec4 oMarks;
void main(){ if(vWave.z<.3) discard; o=vec4(.004,.010,.012,vWave.z); oMarks=vec4(0.); }
)";
    static constexpr const char* kLit=R"(
in vec3 vPos; in vec4 vWave; layout(location=0) out vec4 o;
vec2 rnd(vec2 c){ uvec2 q=uvec2(ivec2(c)); uint h=q.x*374761393u+q.y*668265263u; h=(h^(h>>13))*1274126177u; h^=h>>16; float a=float(h&65535u)*9.5873799e-5; return vec2(cos(a),sin(a)); }
// Soft noise that repeats after n cells, and its slopes.
vec3 ripple(vec2 p,vec2 n){ vec2 i=floor(p), f=p-i, u=f*f*f*(f*(f*6.-15.)+10.), du=30.*f*f*(f*(f-2.)+1.); vec2 i0=mod(i,n), i1=mod(i+1.,n);
  vec2 a=rnd(i0), b=rnd(vec2(i1.x,i0.y)), c=rnd(vec2(i0.x,i1.y)), d=rnd(i1); float A=dot(a,f), B=dot(b,f-vec2(1.,0.)), C=dot(c,f-vec2(0.,1.)), D=dot(d,f-1.), k=A-B-C+D;
  return vec3(A+u.x*(B-A)+u.y*(C-A)+u.x*u.y*k, a+u.x*(b-a)+u.y*(c-a)+u.x*u.y*(a-b-c+d)+du*(vec2(B-A,C-A)+u.yx*k)); }
void main(){
  float s=vWave.x, y=vWave.y, Y=y+sAt.z, h=vWave.z; if(h<.3) discard;
  float dist=length(vPos)*sY.w; vec3 d=normalize(vPos), up=normalize(vPos*sY.w+aEye.xyz), V=-d, S=aTo.xyz;
  vec3 north=normalize(sY.xyz-up*dot(sY.xyz,up)), east=cross(north,up);
  float T=waveTall(Y), B=waveBell(s), w=s<0.?sForm.y:sForm.z, hs=-2.*T*B*tanh(s/w)/w, my=(1500./47000.)*cos(Y/47000.)+(420./13000.)*cos(Y/13000.+2.), hy=-hs*my;
  float steep=clamp(abs(hs)/.9,0.,1.), pixel=dist*sForm.w/max(abs(dot(V,normalize(up-east*hs-north*hy))),.15);
  vec2 g=vec2(0.), at=vec2(vWave.w,y); float cell=512., foam=0., lost=0., amp=.012;
  for(int i=0;i<OCTAVES;i++){ float n=512./cell, k=1.-smoothstep(.12,.4,pixel/cell); vec2 D=i%2==0?sDrift[i/2].xy:sDrift[i/2].zw; if(k<=0.){ lost+=amp*amp*.5; cell*=.5; amp*=1.28; continue; }
    vec3 r=ripple((at+D)/cell,vec2(n)); g+=r.yz*amp*k*1.6; lost+=(1.-k)*amp*amp*.5; if(i>1&&i<8) foam+=r.x*k*(i<5?.9:.6); cell*=.5; amp*=1.28; }
  vec3 N=normalize(up-east*(hs+g.x)-north*(hy+g.y)); float nv=clamp(dot(N,V),.02,1.);
  float r=length(vPos*sY.w+aEye.xyz), mu=dot(up,S), lit=cloudLit(vPos,1.); vec3 E=airSunAt(r,mu)*lit, sky=airSky(mu), Ed=E*max(dot(N,S),0.)*.95+sky*(.6+.4*dot(N,up));
  // The mirror of the sky, brighter to the horizon; what looks down is the sea before the wave.
  vec3 R=reflect(d,N); float rise=dot(R,up), fr=.02+.98*pow(1.-nv,5.)/(1.+30.*lost); vec3 mirror=sky*.3183*mix(1.35,.75,smoothstep(0.,.8,rise))*mix(.25,1.,smoothstep(-.35,.05,rise));
  vec3 H=normalize(V+S); float a2=.05+lost*3., ch=max(dot(N,H),1e-3), c2=ch*ch, Dg=exp(-(1.-c2)/(c2*a2))/(3.14159*a2*c2*c2), F=.02+.98*pow(1.-max(dot(V,H),0.),5.), ns=max(dot(N,S),0.); vec3 glit=E*min(F*Dg/(4.*max(nv,.1)*max(ns,.1)+.004)*ns,1.6);
  // Cold grey-green water over a shallow bed that is torn up; the thin top lets the light through from behind.
  float q=clamp(h/max(T,1.),0.,1.), thin=smoothstep(.72,1.,q); vec3 body=vec3(.0105,.0215,.0235)/3.14159*Ed;
  body+=E*.3183*vec3(.010,.052,.046)*(thin*thin*(.25+.75*pow(max(dot(d,S),0.),2.))+.10*steep*(s<0.?1.:0.))*(1.-.5*max(dot(N,S),0.));
  // Foam: thin threads that the slope has drawn out, spray torn off the top and hanging over it, a ragged line where the foot runs over the sea.
  float bend=ripple(vec2((y+sDrift[0].y)/256.,(vWave.w+sDrift[0].x)/512.),vec2(2.,1.)).x*46., a1=ripple(vec2((y+bend+sDrift[1].y)/32.,(vWave.w+sDrift[1].x)/512.),vec2(16.,1.)).x, b1=ripple(vec2((y+bend+sDrift[2].y)/8.,(vWave.w+sDrift[2].x)/256.),vec2(64.,2.)).x*smoothstep(4.,1.,pixel), c1=ripple(vec2((y+sDrift[3].y)/128.,(vWave.w+sDrift[3].x)/256.),vec2(4.,2.)).x;
  float streak=smoothstep(.12,.5,a1*.55+b1*.45+foam*.22+c1*.35)*steep*(s<0.?1.:.4), top=smoothstep(.965,.998,q+foam*.012+c1*.02)*(.45+.55*smoothstep(-.3,.3,foam)), foot=s<0.?smoothstep(.0,.006,q)*smoothstep(.03,.008,q+c1*.02)*smoothstep(.0,.35,foam+c1*.6):0.;
  float white=clamp(streak*.26+top*.8+foot*.4,0.,.9); vec3 L=mix(body*(1.-fr)+mirror*fr+glit,vec3(.78,.82,.83)*.3183*(E*max(dot(N,S)*.7+.2,0.)+sky),white);
  vec3 hL,hT; airThrough(d,dist,hL,hT); L=L*hT+hL; if(any(equal(floatBitsToUint(L)&uvec3(0x7f800000u),uvec3(0x7f800000u)))) L=sky*.02;
  o=vec4(rtsEncodeScene(L),1.); }
)";
};

} // namespace genesis::world
