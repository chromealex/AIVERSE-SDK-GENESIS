#pragma once
// A layer of the world viewer: waves as high as mountains that go round a planet of nothing but shallow sea, one after another, along its meridians.
// Miller's planet of "Interstellar" has them (docs/film-planets.md). The film gives how high and how often; how wide, how steep and how fast is ours.
//
// Between two crests the sea is that of Sea.h over the bed of planet/Shoals.h. A wave is a mesh of its own over it, finest under the eye and at the
// crest: it stands in the sheet of the ground too, so the sea ends at its foot and clouds end at its slope, as at a mountain. The air a crest runs into
// tears spray off it, which hangs behind (blend()); what the still sea before it mirrors, and the shadow that lies on it, are laid over that sea there.
// Where a wave is depends on nothing but the date, so the camera, the page and the picture agree: crest(), heightAt().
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
    double height=1200;         // m, of the highest crest over the still sea
    double hours=1;             // from one crest to the next at one place
    int ridges=99;              // round the planet
    double front=640, back=2300;// m: in so many the slope before the crest, and the one behind it, falls e times
};

class Surge final : public Layer {
public:
    explicit Surge(std::function<const Air*(int)> air, bool phone=false) : air_(std::move(air)), phone_(phone), nx_(phone ? 88 : 132), ny_(phone ? 160 : 320) {}
    const char* name() const override { return "surge"; }
    void set(int body, double radius, const SurgeSpec& s) { body_=body; radius_=radius; spec_=s; }
    int body() const { return body_; }
    const std::string& error() const { return error_; }

    /// Ways of the crests to the west, 0..1 of the way from one to the next.
    double phase(double jd) const { const double t=(jd-2451545)*24/spec_.hours; return t-std::floor(t); }
    /// Longitude of the crest nearest to a longitude, both radians.
    double crest(double longitude, double jd) const { const double step=2*planet::kPi/spec_.ridges, p=phase(jd); return (std::round(longitude/step+p)-p)*step; }
    /// Metres the sea has drawn back by, below zero, before the crest that comes: shoals fall dry. The same as waveEbb() below.
    double ebb(Vec up, double jd) const { const double s=-before(up,jd), lat=std::asin(std::clamp(up.y,-1.,1.)); return s>0 ? 0 : -4*ease(-13000,-6000,s)*(1-ease(.87,1.26,std::fabs(lat))); }
    double speed() const { return 2*planet::kPi*radius_/spec_.ridges/(spec_.hours*3600); }        // m/s at the equator
    /// Metres of a wave over the still sea; 0 between them.
    double heightAt(Vec up, double jd) const {
        const double lat=std::asin(std::clamp(up.y,-1.,1.)), lon=planet::longitude(up)*planet::kPi/180, y=lat*radius_, s=(lon-crest(lon,jd))*radius_*std::cos(lat)-aside(y);
        return std::max(tall(lat)*bell(s)-kSink,0.);
    }
    /// Metres to the west of the nearest crest that comes this way; below zero: it has just passed.
    double before(Vec up, double jd) const { const double lat=std::asin(std::clamp(up.y,-1.,1.)), lon=planet::longitude(up)*planet::kPi/180; return (crest(lon,jd)-lon)*radius_*std::cos(lat)+aside(lat*radius_); }

    bool init(gfx::Device& dev) override {
        const std::string shape=std::string(kPlaceGlsl)+"#define COLUMNS "+std::to_string(nx_/4+1)+"\n#define ROWS "+std::to_string(ny_/4+1)+"\n"+kBlock+kShape, air=shape+airGlsl(0)+(phone_ ? "#define OCTAVES 7\n#define WALK 7\n" : "#define OCTAVES 11\n#define WALK 14\n")+kLightGlsl;
        enum class Kind { Lit, Sheet, Blend };
        const auto make=[&](const std::string& v, const std::string& f, int textures, int blocks, Kind kind, const char* label) {
            gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.textureSlots=textures; s.uniformSlots=blocks; s.label=label;
            gfx::PipelineDesc d; d.shader=dev.createShader(s); if (!d.shader.valid()) { error_=std::string(label)+": "+dev.lastError(); return gfx::PipelineHandle{}; } shaders_.push_back(d.shader);
            d.stride=8; d.indexType=gfx::IndexType::UInt16; d.cull=gfx::CullMode::None; d.label=label; d.attrs[0]={0,gfx::VertexFormat::Float2,0}; d.attrCount=1;
            if (kind==Kind::Sheet) { d.colorFormat=gfx::PixelFormat::RGBA16F; d.colorAttachmentCount=2; d.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; }
            if (kind==Kind::Blend) { d.blend=gfx::BlendMode::Premultiplied; d.depthWrite=false; }
            const auto h=dev.createPipeline(d); if (!h.valid()) error_=std::string(label)+": "+dev.lastError(); return h; };
        const std::string wave=shape+kVertex, sea=shape+"#define STILL\n"+kVertex, spray=shape+"#define SPRAY\n"+kVertex;
        lit_=make(wave,air+kLit,CloudAir::kTextures,3,Kind::Lit,"giant wave"); bare_=make(wave,shape+kSheet,0,1,Kind::Sheet,"giant wave, sheet");
        still_=make(sea,air+"uniform sampler2D tex"+std::to_string(CloudAir::kTextures)+";\n#define tBed tex"+std::to_string(CloudAir::kTextures)+"\n"+kStill,CloudAir::kTextures+1,3,Kind::Blend,"giant wave in the sea before it"); spray_=make(spray,air+kSpray,CloudAir::kTextures,3,Kind::Blend,"giant wave, spray");
        std::vector<float> v; std::vector<std::uint16_t> k;
        for (int j=0;j<=ny_;++j) for (int i=0;i<=nx_;++i) { v.push_back(float(i)); v.push_back(float(j)); }
        for (int j=0;j<ny_;++j) for (int i=0;i<nx_;++i) { const int a=j*(nx_+1)+i; for (int q:{a,a+1,a+nx_+2,a,a+nx_+2,a+nx_+1}) k.push_back(std::uint16_t(q)); }
        gfx::BufferDesc b; b.size=v.size()*4; b.data=v.data(); b.label="giant wave"; points_=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=k.size()*2; b.data=k.data(); index_=dev.createBuffer(b); count_=std::uint32_t(k.size());
        return lit_.valid() && bare_.valid() && still_.valid() && spray_.valid() && points_.valid() && index_.valid();
    }

    void prepare(gfx::Device&, const Frame& f) override {
        if (f.body!=body_) return;
        shown_.clear(); over_.clear(); const double r=planet::length(f.eye), high=std::max(r-f.radius,0.); if (high>kGone || f.pixels<200) return;
        jd_=f.julianDay; const Vec up=f.eye*(1/r); const double lat=std::asin(std::clamp(up.y,-1.,1.)), lon=planet::longitude(up)*planet::kPi/180, step=2*planet::kPi/spec_.ridges, near=crest(lon,jd_);
        const double sight=std::min((std::sqrt(2*f.radius*high+high*high)+std::sqrt(2*f.radius*spec_.height))*1.05,f.radius*1.2), round=f.radius*std::max(std::cos(lat),.2);
        const double grow=1-ease(std::log(.35*kGone),std::log(kGone),std::log(std::max(high,1.)));
        Uniforms u{}; const Vec east=planet::normalize(planet::cross({0,1,0},up)), north=planet::cross(up,east);
        const auto axis=[&](Vec v, double w) { const auto q=f.toSceneAxis(v); return float4{q.x,q.y,q.z,float(w)}; };
        u.x=axis(east,f.radius); u.y=axis(north,f.unit); u.z=axis(up,high); u.at={float(std::sin(lat)),float(std::cos(lat)),float(lat*f.radius),float(sight)};
        u.form={float(spec_.height*grow),float(spec_.front),float(spec_.back),float(2*std::tan(double(f.camera.fovY)*.5)/f.height)};
        // Water stays where it is while a wave goes through it: ripples belong to places, not to the wave. Counted from the eye, or single floats would shake.
        const double e=lon*round, n=lat*f.radius; for (int i=0;i<10;++i) { const double cell=kCell/double(1<<i), run=std::sqrt(9.81*cell/(2*planet::kPi))*std::fmod(f.seconds,36000.), turn=.7+i*2.4; const auto in=[&](double v) { return float(v-std::floor(v/kCell)*kCell); };
            (&u.drift[i/2].x)[i%2*2]=in(e+run*std::cos(turn)); (&u.drift[i/2].x)[i%2*2+1]=in(n+run*std::sin(turn)); }
        u.place={float(e-std::floor(e/kCell)*kCell),float(n-std::floor(n/kCell)*kCell),float(std::fmod(f.seconds,36000.)),0};
        for (int k=-kMost;k<=kMost;++k) {
            const double off=near+k*step-lon, far=std::fabs(off)*round; if (far>sight+spec_.back*8 || std::fabs(off)>1.4) continue;
            const double at=-off*round-aside(n); u.ridge={float(off),float(at),0,0};
            const double lo=-spec_.front*7, hi=spec_.back*7, away=std::max({lo-at,at-hi,0.}), dist=std::hypot(away,at>lo && at<hi ? high*.3 : high);
            spread(u.rows,ny_,-sight,sight,[&](double t) { return std::max(.05*std::hypot(t,dist),.5); });
            const auto columns=[&](double a, double b) { spread(u.columns,nx_,a,b,[&](double s) { return std::min(std::max(.03*std::hypot(s-at,high*.3),.4),14+.1*std::fabs(s)); }); };
            columns(lo,hi); shown_.push_back(u);
            if (grow<1 || far>1.6e5) continue;
            Over o{u,u,at<lo+4000}; std::swap(o.still,u); columns(-spec_.height*22,lo*.35); std::swap(o.still,u);
            spread(u.columns,nx_,-160,kBanner,[](double s) { return 20+.12*std::fabs(s); }); o.spray=u; over_.push_back(o);
        }
        std::sort(shown_.begin(),shown_.end(),[](const Uniforms& a, const Uniforms& b) { return std::fabs(a.ridge.x)<std::fabs(b.ridge.x); });
        std::sort(over_.begin(),over_.end(),[](const Over& a, const Over& b) { return std::fabs(a.spray.ridge.x)>std::fabs(b.spray.ridge.x); });
    }
    void sheet(gfx::Device& dev, const Frame& f, const aiverse::render::mat4& clip) override { if (f.body==body_) for (auto& u:shown_) one(dev,bare_,clip,nullptr,u); }
    void opaque(gfx::Device& dev, const Frame& f) override { if (const Air* a=lights(f)) for (auto& u:shown_) one(dev,lit_,clipOf(dev,f),a,u); }
    void blend(gfx::Device& dev, const Frame& f) override {
        const Air* a=lights(f); if (!a) return;
        for (auto& o:over_) { if (o.before) { dev.setTexture(CloudAir::kTextures,f.groundSheet); o.still.lens={1.f/float(f.width),1.f/float(f.height),0,0}; one(dev,still_,clipOf(dev,f),a,o.still); } one(dev,spray_,clipOf(dev,f),a,o.spray); }
    }
    int host() const override { return body_; }
    bool moves() const { return !shown_.empty(); }
    void shutdown(gfx::Device& dev) override {
        for (auto* p:{&lit_,&bare_,&still_,&spray_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; }
        for (auto s:shaders_) dev.destroyShader(s);
        shaders_.clear(); for (auto* b:{&points_,&index_}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; }
    }

private:
    static constexpr double kGone=3e5, kSink=1.5, kCell=512, kBanner=4200;    // m: from here up no wave is seen; its foot lies so deep in the sea; the longest ripple; so far behind the crest its spray hangs
    static constexpr int kMost=4;
    struct Uniforms { float clip[16]; float4 x, y, z, at, form, ridge, drift[5], place, lens; float columns[34*4], rows[81*4]; };
    struct Over { Uniforms still, spray; bool before; };
    static double ease(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    // The same three as in kShape below. Steepest just under the crest, hollow towards the foot: a slope that falls e times in so many metres, its top rounded.
    static double bell(double s, double front, double back) { const double w=s<0 ? front : back, r=s<0 ? 110 : 420; return std::exp(-(std::sqrt(s*s+r*r)-r)/w); }
    double bell(double s) const { return bell(s,spec_.front,spec_.back); }
    static double aside(double y) { return 1500*std::sin(y/47000)+420*std::sin(y/13000+2)+130*std::sin(y/2900+1)+60*std::sin(y/1070+4)+26*std::sin(y/330+1.4*std::sin(y/900)); }
    double tall(double lat) const { const double y=lat*radius_; return spec_.height*(1-ease(.87,1.26,std::fabs(lat)))*(.74+.03*std::sin(y/31000)+.035*std::sin(y/9300+1)+.065*std::sin(y/2600+2.1*std::sin(y/7100))+.075*std::sin(y/870+1.7*std::sin(y/2300)+3)+.036*std::sin(y/310+1.9*std::sin(y/810))+.014*std::sin(y/118+1.6*std::sin(y/290))); }

    /// n+1 places from a to b, as far apart as `wide` says, all by one factor.
    template<class F> void spread(float* to, int n, double a, double b, F wide) {
        way_.assign(1,{a,0.}); for (double s=a;s<b;) { const double w=wide(s)*.5; s=std::min(s+w,b); way_.push_back({s,way_.back().second+std::min(w/wide(s),1.)}); }
        const double all=way_.back().second; std::size_t k=1;
        for (int i=0;i<=n;++i) { const double want=all*i/n; while (k+1<way_.size() && way_[k].second<want) ++k; const auto& p=way_[k-1]; const auto& q=way_[k]; to[i]=float(p.first+(q.first-p.first)*std::clamp((want-p.second)/std::max(q.second-p.second,1e-12),0.,1.)); }
    }
    const Air* lights(const Frame& f) const { const Air* a=f.body==body_ ? air_(body_) : nullptr; return a && a->sheets ? a : nullptr; }
    static aiverse::render::mat4 clipOf(gfx::Device& dev, const Frame& f) { return f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view(); }
    void one(gfx::Device& dev, gfx::PipelineHandle pipe, const aiverse::render::mat4& clip, const Air* air, Uniforms& u) {
        if (!pipe.valid()) return;
        dev.setPipeline(pipe); if (air) air->bind(dev,0); dev.setVertexBuffer(points_,0); dev.setIndexBuffer(index_);
        std::copy(clip.m,clip.m+16,u.clip); dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(count_);
    }

    std::function<const Air*(int)> air_; bool phone_; int nx_, ny_, body_=-1; double radius_=1, jd_=0; SurgeSpec spec_; std::vector<Uniforms> shown_; std::vector<Over> over_; std::vector<std::pair<double,double>> way_; std::string error_;
    gfx::PipelineHandle lit_, bare_, still_, spray_; std::vector<gfx::ShaderHandle> shaders_; gfx::BufferHandle points_, index_; std::uint32_t count_=0;

    // sX, sY, sZ: east, north, up at the eye in the scene; w: radius, metres in a scene unit, height of the eye. sAt: sine and cosine of its latitude, metres
    // from the equator, metres to the north and south that are drawn. sForm: height, front, back, a pixel at one metre. sRidge: the crest from the eye, radians of
    // longitude; the eye from the crest, m. sDrift: the ripples. sColumns, sRows: metres from the crest and from the eye's own parallel of the points of the mesh.
    static constexpr const char* kBlock="layout(std140) uniform U0 { mat4 sClip; vec4 sX,sY,sZ,sAt,sForm,sRidge,sDrift[5],sPlace,sLens,sColumns[34],sRows[81]; };\n";
    static constexpr const char* kShape=R"(
float waveAside(float y){ return 1500.*sin(y/47000.)+420.*sin(y/13000.+2.)+130.*sin(y/2900.+1.)+60.*sin(y/1070.+4.)+26.*sin(y/330.+1.4*sin(y/900.)); }
float waveTall(float y){ return sForm.x*(1.-smoothstep(.87,1.26,abs(y)/sX.w))*(.74+.03*sin(y/31000.)+.035*sin(y/9300.+1.)+.065*sin(y/2600.+2.1*sin(y/7100.))+.075*sin(y/870.+1.7*sin(y/2300.)+3.)+.036*sin(y/310.+1.9*sin(y/810.))+.014*sin(y/118.+1.6*sin(y/290.))); }
float waveBell(float s){ float r=s<0.?110.:420.; return exp(-(sqrt(s*s+r*r)-r)/(s<0.?sForm.y:sForm.z)); }
// The sea draws back before a crest, as before a tsunami: its level, m.
float waveEbb(float s){ return -4.*smoothstep(-13000.,-6000.,s); }
float waveHigh(float s,float y){ return waveTall(y)*waveBell(s)-1.5; }
float sprayTop(float s){ return 260.*smoothstep(-160.,60.,s)*(1.-smoothstep(1800.,4200.,s)); }
)";
    // Metres from the eye without big numbers: half angles.
    static constexpr const char* kVertex=R"(
layout(location=0) in vec2 aAt; out vec3 vPos; out vec4 vWave;
void main(){
  int i=int(aAt.x+.5), j=int(aAt.y+.5); float s=sColumns[i>>2][i&3], t=sRows[j>>2][j&3], y=clamp(sAt.z+t,-1.28*sX.w,1.28*sX.w), h=waveHigh(s,y), dp=(y-sAt.z)/sX.w, cp=cos(y/sX.w), dl=sRidge.x+(s+waveAside(y))/(sX.w*cp);
#ifdef STILL
  h=.35+.0006*length(vec2(t,s-sRidge.y));
#endif
#ifdef SPRAY
  h+=sprayTop(s);
#endif
  float r=sX.w+h, a=sin(dp*.5), b=sin(dl*.5), k=2.*cp*b*b; vec3 q=vec3(r*cp*sin(dl),r*(sin(dp)+sAt.x*k),-r*(2.*a*a+sAt.y*k)+h-sZ.w);
  vWave=vec4(s,y-sAt.z,h,dl*sX.w*sAt.y); vPos=(sX.xyz*q.x+sY.xyz*q.y+sZ.xyz*q.z)/sY.w; gl_Position=sClip*vec4(place(vPos),1.); }
)";
    static constexpr const char* kSheet=R"(
in vec3 vPos; in vec4 vWave; layout(location=0) out vec4 o; layout(location=1) out vec4 oMarks;
void main(){ if(vWave.z<.3) discard; o=vec4(.03,.04,.04,vWave.z); oMarks=vec4(0.); }
)";
    static constexpr const char* kLightGlsl=R"(
vec3 S0(){ return aTo.xyz; }
// Share of the star's rays that pass the crest on their way to a place s before it, h over the still sea: the top hangs in spray, so the edge of the shadow is soft.
float waveClear(float s,float h,float y,vec3 up,vec3 east){ if(s>=-20.) return 1.; float mu=dot(S0(),up), e=dot(S0(),east); if(e<=.01) return 1.; float over=h-s/e*mu, T=waveTall(y); return smoothstep(T-15.,T+95.,over); }
// How much of what a ray along `to`, from a place s before the crest and h over the sea, meets is the slope of the wave; soft: slopes too small to see. waveWall: what comes from there.
float waveMet(vec3 to,float s,float h,float y,vec3 up,vec3 east,float soft){ float z=dot(to,up), l=max(length(to-up*z),1e-3), way=dot(to,east)/l; if(s>-60.||way<.02) return 0.; return smoothstep(-soft,soft,(waveTall(y)-h)*way/(60.-s)-z/l-soft*.4); }
vec3 waveWall(vec3 E,vec3 sky,vec3 up,vec3 east){ return (vec3(.030,.044,.046)*(E*max(dot(normalize(up-east),S0()),0.)+sky*.75)+sky*.06)*.3183; }
vec2 rnd(ivec2 c){ uvec2 q=uvec2(c); uint h=q.x*374761393u+q.y*668265263u; h=(h^(h>>13))*1274126177u; h^=h>>16; float a=float(h&65535u)*9.5873799e-5; return vec2(cos(a),sin(a)); }
// Metres north and east of the eye. Near it out of the place itself: a thin long triangle of the mesh carries its numbers so roughly that every strip had ripples of its own.
vec2 wavePlace(vec3 at,vec4 wave){ vec3 q=vec3(dot(at,sX.xyz),dot(at,sY.xyz),dot(at,sZ.xyz))*sY.w; float r=sX.w+sZ.w+q.z;
  return mix(vec2(sX.w*(q.y/r-.5*q.x*q.x/(r*r)*sAt.x/sAt.y),q.x*sX.w*sAt.y/(r*sAt.y-q.y*sAt.x)),wave.yw,smoothstep(1500.,3000.,length(q))); }
// Soft noise that repeats after n cells, a power of two, and its slopes. Counted in whole numbers: a card may divide 512 by a cell a hair wrong.
vec3 ripple(vec2 p,vec2 n){ vec2 i=floor(p), f=p-i, u=f*f*f*(f*(f*6.-15.)+10.), du=30.*f*f*(f*(f-2.)+1.); ivec2 I=ivec2(i), m=ivec2(n+.5)-1, i0=I&m, i1=(I+1)&m;
  vec2 a=rnd(i0), b=rnd(ivec2(i1.x,i0.y)), c=rnd(ivec2(i0.x,i1.y)), d=rnd(i1); float A=dot(a,f), B=dot(b,f-vec2(1.,0.)), C=dot(c,f-vec2(0.,1.)), D=dot(d,f-1.), k=A-B-C+D;
  return vec3(A+u.x*(B-A)+u.y*(C-A)+u.x*u.y*k, a+u.x*(b-a)+u.y*(c-a)+u.x*u.y*(a-b-c+d)+du*(vec2(B-A,C-A)+u.yx*k)); }
// The same in cells of `cell` metres, north and east; 512 of both have to be whole cells.
float drawn(vec2 cell,vec2 at){ return ripple(at/cell,512./cell).x; }
uint mixed(uvec3 q){ uint h=q.x*374761393u+q.y*668265263u+q.z*2246822519u; h=(h^(h>>13))*1274126177u; return h^(h>>16); }
float grain(vec3 p){ vec3 i=floor(p), f=p-i; f=f*f*(3.-2.*f); uvec3 q=uvec3(ivec3(i)); vec4 a, b; for(int k=0;k<4;k++){ uvec3 c=uvec3(uint(k&1),uint(k>>1),0u); a[k]=float(mixed(q+c)&65535u); b[k]=float(mixed(q+c+uvec3(0u,0u,1u))&65535u); }
  vec4 m=mix(a,b,f.z)/65535.; vec2 n=mix(m.xz,m.yw,f.x); return mix(n.x,n.y,f.y); }
)";
    static constexpr const char* kLit=R"(
in vec3 vPos; in vec4 vWave; layout(location=0) out vec4 o;
void main(){
  vec2 way=wavePlace(vPos,vWave); float s=vWave.x, y=way.x, Y=y+sAt.z, h=vWave.z; if(h<.3) discard;
  float dist=length(vPos)*sY.w; vec3 d=normalize(vPos), up=normalize(vPos*sY.w+aEye.xyz), V=-d, S=S0();
  vec3 north=normalize(sY.xyz-up*dot(sY.xyz,up)), east=cross(north,up);
  float T=waveTall(Y), B=waveBell(s), w=s<0.?sForm.y:sForm.z, r0=s<0.?110.:420., hs=-T*B*s/(sqrt(s*s+r0*r0)*w), my=(1500./47000.)*cos(Y/47000.)+(420./13000.)*cos(Y/13000.+2.)+(130./2900.)*cos(Y/2900.+1.)+(60./1070.)*cos(Y/1070.+4.)+26.*cos(Y/330.+1.4*sin(Y/900.))*(1./330.+1.4/900.*cos(Y/900.)),
    ty=sForm.x*((.03/31000.)*cos(Y/31000.)+(.035/9300.)*cos(Y/9300.+1.)+.065*cos(Y/2600.+2.1*sin(Y/7100.))*(1./2600.+2.1/7100.*cos(Y/7100.))+.075*cos(Y/870.+1.7*sin(Y/2300.)+3.)*(1./870.+1.7/2300.*cos(Y/2300.))+.036*cos(Y/310.+1.9*sin(Y/810.))*(1./310.+1.9/810.*cos(Y/810.))+.014*cos(Y/118.+1.6*sin(Y/290.))*(1./118.+1.6/290.*cos(Y/290.))), hy=B*ty-hs*my;
  float steep=clamp(abs(hs)/1.1,0.,1.), pixel=dist*sForm.w/max(abs(dot(V,normalize(up-east*hs-north*hy))),.15);
  vec2 g=vec2(0.), at=vec2(way.y,y); float cell=512., rough=0., lost=0., amp=.010;
  for(int i=0;i<OCTAVES;i++){ float n=512./cell, k=1.-smoothstep(.2,.65,pixel/cell); int m=min(i,9); vec2 D=m%2==0?sDrift[m/2].xy:sDrift[m/2].zw; if(k<=0.){ lost+=amp*amp*.5; cell*=.5; amp*=1.27; continue; }
    vec3 r=ripple((at+D)/cell,vec2(n)); g+=r.yz*amp*k*1.6; lost+=(1.-k)*amp*amp*.5; if(i>1&&i<8) rough+=r.x*k*(i<5?.9:.6); cell*=.5; amp*=1.27; }
  // Furrows and folds the water is drawn into on its way up, tens and hundreds of metres apart: the relief one sees from kilometres away.
  vec2 a0=vec2(y,way.y); vec2 sway=vec2(ripple((a0+sDrift[2].yx)/256.,vec2(2.)).x*70.,0.); vec3 fold=ripple((a0+sDrift[0].yx+sway)/vec2(128.,512.),vec2(4.,1.))*(1.-smoothstep(20.,60.,pixel)), furrow=ripple((a0+sDrift[1].yx+fold.x*vec2(26.,0.))/vec2(32.,256.),vec2(16.,2.))*(1.-smoothstep(6.,16.,pixel));
  float drawnOut=steep*(s<0.?1.:.35); g+=(vec2(fold.z*.25,fold.y)*.15+vec2(furrow.z*.12,furrow.y)*.10)*drawnOut;
  vec3 N=normalize(up-east*(hs+g.x)-north*(hy+g.y)); float nv=clamp(dot(N,V),.02,1.);
  float r=length(vPos*sY.w+aEye.xyz), mu=dot(up,S), lit=cloudLit(vPos,waveClear(s,h,Y,up,east)); vec3 E=airSunAt(r,mu)*lit, sky=airSky(mu);
  // The slope before the crest leans over what lies under it and sees half of the sky at most.
  float open=.5+.5*dot(normalize(up-east*hs),up); vec3 Ed=E*max(dot(N,S),0.)*.95+sky*open;
  // The mirror of the sky, brighter to the horizon; what looks down is the sea before the wave.
  vec3 R=reflect(d,N); float rise=dot(R,up), fr=.02+.98*pow(1.-nv,5.)/(1.+30.*lost); vec3 mirror=mix(sky,vec3(dot(sky,vec3(.33))),.4)*.3183*mix(1.35,.75,smoothstep(0.,.8,rise))*mix(.25,1.,smoothstep(-.35,.05,rise));
  float met=waveMet(R,s,h,Y,up,east,.12); mirror=mix(mirror,waveWall(airSunAt(r,mu)*cloudLit(vPos,1.),sky,up,east),met);
  vec3 H=normalize(V+S); float a2=.03+lost*2., ch=max(dot(N,H),1e-3), c2=ch*ch, Dg=exp(-(1.-c2)/(c2*a2))/(3.14159*a2*c2*c2), F=.02+.98*pow(1.-max(dot(V,H),0.),5.), ns=max(dot(N,S),0.); vec3 glit; { float g0=F*Dg/(4.*max(nv,.1)*max(ns,.1)+.004)*ns*(.55+.9*smoothstep(-.35,.45,rough+drawn(vec2(64.,16.),vec2(y,way.y)+sDrift[1].yx))); glit=E*g0*.32/(g0+.32); }
  // Cold grey-green water that carries the silt it has torn off the bed; only the last metres under the crest are thin enough to glow with the star behind them.
  float q=clamp(h/max(T,1.),0.,1.), back=max(dot(d,S),0.), sun=cloudLit(vPos,1.); vec3 Es=airSunAt(r,mu)*sun, body=vec3(.020,.034,.036)/3.14159*Ed;
  body+=Es*.3183*vec3(.012,.055,.050)*smoothstep(.965,1.,q)*(s<90.?1.:0.)*(.15+.85*back*back)*(1.-.5*ns);
  // Foam. Caps of the small waves, each some ten metres: they tell how high the slope is. Webs the slope has drawn out downwards. The top, torn into spray.
  vec2 web=vec2(y+sDrift[1].y,way.y+sDrift[1].x), f=vec2(0.); float patches=drawn(vec2(256.,256.),a0+sDrift[0].yx)+.6*drawn(vec2(64.,128.),a0+sDrift[1].wz), bend=drawn(vec2(128.,256.),a0+sDrift[0].wz);
  float fine=smoothstep(9.,2.5,pixel), finer=smoothstep(3.,.8,pixel), caps=drawn(vec2(32.,4.),a0+sDrift[2].yx+bend*20.)*.75+.45*drawn(vec2(16.,2.),a0+sDrift[3].yx)*fine+.35*drawn(vec2(4.,1.),a0+sDrift[4].yx)*finer;
  float cap=smoothstep(.40,.60,caps+patches*.32+rough*.06)*fine, wide=drawn(vec2(32.,128.),web+bend*vec2(60.,0.)), thinner=drawn(vec2(8.,64.),web+bend*vec2(34.,0.));
  float net=(smoothstep(.10,.0,abs(wide))*.6*fine+smoothstep(.14,.0,abs(thinner))*.5*finer)*smoothstep(.0,.55,patches+.12);
  // From afar the webs run together into pale bands that hang down from the crest.
  float some=drawn(vec2(512.,512.),a0+sDrift[0].yx*.5+bend*90.), bands=smoothstep(.0,.6,fold.x*.8+furrow.x*.6+patches*.45+some*.9-.05)*smoothstep(.10,.85,q)*steep*(.55+.45*(1.-fine));
  float front=s<0.?1.:.45, torn=drawn(vec2(64.,32.),web)+.6*drawn(vec2(16.,16.),a0+sDrift[2].wz)*fine, top=smoothstep(.93,1.,q+torn*.035)*(s<0.?1.:smoothstep(900.,60.,s));
  float white=clamp(mix(.035,cap*.6,fine)*(.35+.65*steep)*front+net*.34*steep*front+bands*.20*front+(s<0.?smoothstep(5.,.8,h+torn*3.)*(.15+.6*smoothstep(-.1,.45,torn+rough*.2)):0.)+top*(.35+.5*smoothstep(-.35,.35,torn)),0.,.92);
  vec3 L=mix(body*(1.-fr)+mirror*fr+glit,vec3(.80,.83,.84)*.3183*(E*max(dot(N,S)*.7+.2,0.)+Es*.16*back*back*top+sky*open),white);
  vec3 hL,hT; airThrough(d,dist,hL,hT); L=L*hT+hL; if(any(equal(floatBitsToUint(L)&uvec3(0x7f800000u),uvec3(0x7f800000u)))) L=sky*.02;
  o=vec4(rtsEncodeScene(L),1.); }
)";
    // What the wave does to the flat sea before it: that sea knows of nothing but the sky. Its mirror shows the dark slope, and the shadow takes the rays off water and bed.
    static constexpr const char* kStill=R"(
in vec3 vPos; in vec4 vWave; layout(location=0) out vec4 o;
void main(){ vec2 way=wavePlace(vPos,vWave); float s=vWave.x, Y=way.x+sAt.z; if(waveHigh(s,Y)>.3) discard; float dist=length(vPos)*sY.w; vec3 d=normalize(vPos), up=normalize(vPos*sY.w+aEye.xyz), north=normalize(sY.xyz-up*dot(sY.xyz,up)), east=cross(north,up);
  float z=max(-dot(d,up),1e-4), share=waveMet(d+2.*up*z,s,0.,Y,up,east,.10);
  float nv=clamp(z+.05,0.,1.), fr=.02+.98*pow(1.-nv,5.), mu=dot(S0(),up); float open=cloudLit(vPos,1.); vec3 E=airSunAt(aSize.x,mu)*open*max(mu,0.), sky=airSky(mu);
  float dir=dot(E,vec3(.33)), dif=dot(sky,vec3(.33)), mirror=fr*dif*.38, bed=(1.-fr)*.028*(dir+dif), a=share*mirror/max(mirror+bed,1e-6), dark=(1.-waveClear(s,0.,Y,up,east))*(1.-fr*.55)*dir/max(dir+dif,1e-6);
  vec3 hL,hT; airThrough(d,dist,hL,hT); float fade=smoothstep(-22.,-15.,s/sForm.x*1.), k=(1.-(1.-a)*(1.-dark))*fade; vec3 L=waveWall(airSunAt(aSize.x,mu)*open,sky,up,east)*share*fr*fade; k*=dot(hT,vec3(.33)); 
  // Where the sea has drawn back the bed lies bare: wet silt, a film of water that still runs off it, pools and froth at the edge of what is left.
  vec4 bed0=texture(tBed,gl_FragCoord.xy*sLens.xy); float over=bed0.a-waveEbb(s)*(1.-smoothstep(.87,1.26,abs(Y)/sX.w)), bare=bed0.a<0.?smoothstep(-.02,.03,over):0.; vec3 base=vec3(0.);
  if(bare>0.){ vec2 a0=vec2(way.x+sPlace.y,way.y+sPlace.x), run=vec2(0.,sPlace.z*2.2); float pixel=dist*sForm.w/max(z,.03), fine=smoothstep(8.,2.,pixel), wide=drawn(vec2(32.,128.),a0)+.6*drawn(vec2(8.,16.),a0+vec2(3.,5.))*fine, streak=drawn(vec2(2.,16.),a0-run+wide*3.)*smoothstep(1.5,.3,pixel);
    vec3 fur=ripple((a0+vec2(wide*1.5,0.))/vec2(4.,.5),vec2(128.,1024.))*smoothstep(.25,.06,pixel), grit=ripple(a0/.25,vec2(2048.))*smoothstep(.12,.03,pixel);
    float film=clamp(smoothstep(.9,.0,over)+smoothstep(-.02,.22,wide+streak*.35-fur.x*.35),0.,1.), clear=waveClear(s,0.,Y,up,east); vec3 light=E*clear+sky*(1.-.3*share), alb=bed0.rgb*mix(.62,.42,film)*(1.+(.7*fur.z*.3+grit.x*.5)*(1.-.8*film));
    float sheen=fr*mix(.35,1.,film)*(1.-.35*abs(streak)); vec3 mirror=mix(mix(sky,vec3(dif),.55)*.3183*1.1,waveWall(airSunAt(aSize.x,mu)*open,sky,up,east),share); vec3 hs=normalize(S0()-d); float glint=mix(18.,160.,film)*pow(max(dot(hs,up),0.),mix(90.,900.,film));
    base=alb*light*.3183*(1.-fr)+mirror*sheen+E*clear*min(glint*.02,.6)*film;
    float froth=(smoothstep(.16,.03,over)*smoothstep(-.1,.25,drawn(vec2(2.,4.),a0-run*.3)+.5*drawn(vec2(.5,1.),a0))*.55*smoothstep(3.,.8,pixel)+smoothstep(.55,.8,wide+streak)*smoothstep(.0,.3,fur.x*.6+drawn(vec2(1.,2.),a0-run*.3)+.6*drawn(vec2(.25,.25),a0))*.3)*fine; base=mix(base,vec3(.78,.80,.80)*.3183*light,froth); base=base*hT+hL; }
  if(max(k,bare)<.003) discard;
  o=vec4(rtsEncodeScene(L*hT)*(1.-bare)+rtsEncodeScene(base)*bare,mix(k,1.,bare)); }
)";
    // Drops hang where the wave has thrown them while it goes on at a hundred metres a second: a banner behind the crest, long streaks in it. A walk from the hull of it down the ray.
    static constexpr const char* kSpray=R"(
in vec3 vPos; in vec4 vWave; layout(location=0) out vec4 o;
void main(){ float dist=length(vPos)*sY.w; vec3 d=normalize(vPos), up=normalize(vPos*sY.w+aEye.xyz), north=normalize(sY.xyz-up*dot(sY.xyz,up)), east=cross(north,up); if(sprayTop(vWave.x)<1.) discard;
  float Y0=vWave.y+sAt.z, ds=dot(d,east), dy=dot(d,north), dz=dot(d,up), my=(130./2900.)*cos(Y0/2900.+1.)+(60./1070.)*cos(Y0/1070.+4.)+26.*cos(Y0/330.+1.4*sin(Y0/900.))*(1./330.+1.4/900.*cos(Y0/900.))+(420./13000.)*cos(Y0/13000.+2.), H0=vWave.z, foot=dist*sForm.w;
  float reach=ds>0.?1700.:900., tau=0., t0=0., jit=fract(sin(dot(gl_FragCoord.xy,vec2(12.9898,78.233)))*43758.5); vec3 at=vec3(vWave.w+sDrift[0].x,vWave.y+sDrift[0].y,0.);
  for(int i=0;i<WALK;i++){ float u=(float(i)+1.)/float(WALK), t1=reach*u*u, t=mix(t0,t1,.25+.5*jit), dt=t1-t0; t0=t1; float s=vWave.x+(ds-my*dy)*t, y=Y0+dy*t, a=H0+dz*t-waveHigh(s,y); if(a<-12.) break; a=max(a,0.); if(s>4200.||s<-160.||a>300.) continue;
    float behind=max(s,0.), env=smoothstep(-90.,40.,s)*exp(-behind/900.)*exp(-a/(42.+.075*behind)); if(env<.004) continue; vec3 p=vec3(at.x+ds*t,at.y+dy*t,H0+dz*t);
    float gust=grain(vec3(p.y/620.,p.x/2400.,3.)), n=grain(vec3(p.x/210.,p.y/64.,p.z/46.)); float k=1.;
#if WALK>8
    float near=smoothstep(40.,8.,foot); n=mix(n,n*.62+.38*grain(vec3(p.x/62.,p.y/17.,p.z/15.)),near);
#endif
    tau+=dt*env*.030*smoothstep(.22,.85,gust)*smoothstep(.30,.80,n)*k; }
  float a=1.-exp(-tau); a*=smoothstep(60.,420.,dist); if(a<.004) discard;
  float mu=dot(S0(),up), c=dot(d,S0()), g=.62, q=1.+g*g-2.*g*c, open=cloudLit(vPos,1.); vec3 E=airSunAt(length(vPos*sY.w+aEye.xyz),mu)*open, sky=airSky(mu), L=E*(.0796*.62*(1.-g*g)/(q*sqrt(q))+.055)+sky*.29, hL, hT;
  airThrough(d,dist,hL,hT); o=vec4(rtsEncodeScene(L*hT+hL)*a,a); }
)";
};

} // namespace genesis::world
