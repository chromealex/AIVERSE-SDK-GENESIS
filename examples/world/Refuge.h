#pragma once
// A layer of the world viewer: the refuge from the dawn that burns (Orthros, docs/alien-systems.md). RefugeForm.h counts its forms when somebody comes near, about
// 5 MB on the video card. Its gate and its clock go by the wall itself (planet/DawnFront.h): ten minutes before it the leaves close, after dark they open again.
#include "Air.h"
#include "Layer.h"
#include "RefugeForm.h"
#include "Shade.h"
#include "Suns.h"
#include "engine/render/Shaders.h"
#include <cstring>
#include <functional>
#include <string>

namespace genesis::world {
namespace gfx=aiverse::gfx;

struct RefugeSpec { double lat=0, lon=0, turn=90; float soil[3]{.12f,.1f,.08f}; };      // turn: where one looks who goes in, degrees from the north to the east

class Refuge final : public Layer {
public:
    using Height=std::function<double(int body, Vec direction)>;        // of the ground over the radius, m; NaN while nobody knows
    struct Hour { double wait=1e9, sun=-1; };                           // seconds until the wall is there, below zero: it has passed; the sine of the star's height
    static constexpr double kSeen=40000;
    Refuge(std::function<void()> sun, std::function<const Air*(int)> air, Height height, std::function<Hour(int, Vec)> hour) : sun_(std::move(sun)), air_(std::move(air)), height_(std::move(height)), hour_(std::move(hour)) {}
    const char* name() const override { return "refuge"; }
    void set(int body, double radius, double daySeconds, const RefugeSpec& s) {
        body_=body; spec_=s; radius_=radius; day_=daySeconds; z_=planet::direction(s.lat,s.lon); const double la=s.lat*planet::kPi/180, lo=s.lon*planet::kPi/180, a=s.turn*planet::kPi/180; const Vec east{-std::sin(lo),0,-std::cos(lo)}, north{-std::sin(la)*std::cos(lo),std::cos(la),std::sin(la)*std::sin(lo)};
        y_=north*std::cos(a)+east*std::sin(a); x_=planet::cross(y_,z_); stands_=false; stale_=true; ++changes;
    }
    int body() const { return body_; }
    const RefugeSpec& spec() const { return spec_; }
    const std::string& error() const { return error_; }
    double opened() const { return open_; }
    unsigned changes=0;      // grows when paved() may answer differently
    /// Its way and all under its roof: no stones of the ground lie there.
    bool paved(int body, Vec d) const { if (body!=body_ || !stands_) return false; const auto p=own(d*(radius_+level_)); return p.y>-57 && p.y<134 && std::fabs(p.x)<(p.y<0 ? 7 : 30); }
    bool near() const { return near_ && close_<400; }
    /// Is an eye within the hall while the gate is not open? Then nothing of the weather outside reaches it.
    bool shelters(Vec eye) const { if (!stands_ || open_>=1) return false; const auto p=own(eye); return p.y>refuge::kGateY && p.y<refuge::kLong+3 && std::fabs(p.x)<refuge::wide(p.y)+1 && p.z>-1 && p.z<refuge::high(p.y)+1; }

    bool init(gfx::Device& dev) override {
        const std::string apart=Suns::many ? "#define SUNS_APART\n" : "", v=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+apart+airGlsl(4)+kBlock+kVertex, f=std::string(AIVERSE_GLSL_FRAME)+apart+airGlsl(4)+kBlock+pagedShadowGlsl()+sunsShade("cAt.w")+kFragment, c=std::string(kBlock)+kCast;
        gfx::ShaderDesc d; d.uniformSlots=kSunUniforms; d.textureSlots=kSunTextures; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.label="refuge"; shader_=dev.createShader(d); if (!shader_.valid()) { error_="refuge: "+std::string(dev.lastError()); return false; }
        d.uniformSlots=1; d.textureSlots=0; d.glslVertex=c.c_str(); d.glslFragment="void main() {}\n"; d.label="refuge, shadow"; cast_=dev.createShader(d); if (!cast_.valid()) { error_="refuge, shadow: "+std::string(dev.lastError()); return false; }
        gfx::PipelineDesc p; p.shader=shader_; p.stride=sizeof(camp::Point); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="refuge"; p.attrCount=4;
        p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4,12}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,16}; p.attrs[3]={3,gfx::VertexFormat::Float2,20};
        pipe_=dev.createPipeline(p); p.shader=cast_; p.attrCount=1; p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; p.label="refuge, shadow"; castPipe_=dev.createPipeline(p); return pipe_.valid() && castPipe_.valid();
    }
    bool suns(gfx::Device& dev) override { dev.waitIdle(); drop(dev); return init(dev); }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return; near_=false; close_=1e300; share_=1; if (planet::length(f.eye-z_*planet::length(f.eye))>kSeen || f.altitude>kSeen) return;
        const double h=height_(body_,z_); if (!std::isfinite(h)) { share_=stands_; if (!stands_) return; } else if (!stands_ || std::fabs(h-level_)>.003) { level_=h; at_=z_*(radius_+h); told_=false; ++changes; } stands_=near_=true;
        if (stale_) { release(dev); const refuge::Mesh m[4]{refuge::rock(),refuge::works(),refuge::leaf(1),refuge::leaf(-1)}; for (int i=0;i<4;++i) make(dev,parts_[i],m[i]); stale_=false; }
        const Hour t=hour_(body_,z_); wait_=t.wait; const double want=refuge::open(t.wait,t.sun>-.03), was=open_; open_=want; if (std::fabs(was-want)>1e-4) told_=false;
        const auto p=own(f.eye); const bool in=p.y>-1 && p.y<refuge::kLong && std::fabs(p.x)<refuge::wide(p.y)+.5 && p.z<refuge::high(p.y)+.5;
        close_=in ? std::max(.15,std::min({refuge::wide(p.y)-std::fabs(p.x)-.8,refuge::high(p.y)-p.z,p.z})*.6) : std::max({std::fabs(p.x)-42.,-3.3-p.y,p.y-133,p.z-21,.15});
        if (p.y<0 && p.y>-54 && std::fabs(p.x)<9) close_=std::max(.15,std::min(close_,std::max(p.z-1.6,.2)));      // the lamps of the way
    }
    void casts(const Frame& f, Casts& out) override { if (f.body==body_ && near_ && !told_) { out.changed.push_back({mid(),75}); told_=true; } }
    void shadow(gfx::Device& dev, const Frame& f) override { if (f.body!=body_ || !near_ || f.column.moving || !f.column.meets(mid()-f.eye,75)) return; dev.setPipeline(castPipe_); all(dev,f,f.sunClip); }
    void opaque(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || !near_ || f.needed(mid(),75)<1) return; const Air* a=air_(body_); if (!a || !a->sheets) return; dev.setPipeline(pipe_); sun_(); a->bind(dev,4); all(dev,f,{});
    }
    double nearest(int body, Vec, double) override { return body==body_ ? close_ : 1e300; }
    bool roams(int body) const override { return body==body_; }
    int host() const override { return body_; }
    double ready() const override { return share_; }
    /// The camera goes round the rock and through the gate while that is open.
    double solidHit(int body, Vec eye, Vec dir, double far) const override {
        if (body!=body_ || !stands_) return -1; const auto p=own(eye); const camp::V d{planet::dot(dir,x_),planet::dot(dir,y_),planet::dot(dir,z_)}; if (refuge::solid(p,open_)) return -1;      // who is in it already is let out
        const double r=std::sqrt(camp::dot(p,p)); for (double t=r>180 ? r-170 : .1;t<far && t<r+180;t+=.35) if (refuge::solid(p+d*t,open_)) return t; return -1;
    }
    void rest(gfx::Device& dev, int body) override { if (body!=body_) return; release(dev); near_=stands_=told_=false; stale_=true; }
    void shutdown(gfx::Device& dev) override { release(dev); drop(dev); }

private:
    struct Part { gfx::BufferHandle points, index; std::uint32_t count=0; };
    struct Block { float right[4], ahead[4], up[4], at[4], soil[4], more[4], clock[4], clip[16]; };
    camp::V own(Vec v) const { const Vec d=v-at_; return {planet::dot(d,x_),planet::dot(d,y_),planet::dot(d,z_)}; }
    Vec mid() const { return at_+y_*50+z_*8; }
    static void make(gfx::Device& dev, Part& p, const refuge::Mesh& q) { gfx::BufferDesc b; b.type=gfx::BufferType::Vertex; b.size=q.points.size()*sizeof(camp::Point); b.data=q.points.data(); b.label="refuge"; p.points=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=q.index.size()*4; b.data=q.index.data(); p.index=dev.createBuffer(b); p.count=std::uint32_t(q.index.size()); }
    void release(gfx::Device& dev) { for (auto& p:parts_) for (auto* b:{&p.points,&p.index}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; } }
    void drop(gfx::Device& dev) { for (auto* p:{&pipe_,&castPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto* s:{&shader_,&cast_}) { if (s->valid()) dev.destroyShader(*s); *s={}; } }
    void all(gfx::Device& dev, const Frame& f, const aiverse::render::mat4& clip) {
        for (int i=0;i<4;++i) { const auto& p=parts_[i]; if (!p.points.valid()) continue; Block b{}; const auto set=[&](float* o, Vec v) { const auto q=f.toSceneAxis(v); o[0]=float(q.x/f.unit); o[1]=float(q.y/f.unit); o[2]=float(q.z/f.unit); };
            const double slide=i<2 ? 0 : (i==2 ? 1 : -1)*(refuge::kGateHalf+1.2)*open_; const auto o=f.toScene(at_+x_*slide); set(b.right,x_); set(b.ahead,y_); set(b.up,z_); b.at[0]=o.x; b.at[1]=o.y; b.at[2]=o.z; b.at[3]=float(f.unit);
            std::copy(spec_.soil,spec_.soil+3,b.soil); b.soil[3]=float(2*std::tan(f.camera.fovY*.5)/f.height); b.more[0]=float(open_); b.more[1]=float(slide); b.more[2]=wait_>=0 && wait_<refuge::kShuts ? 1.f : 0.f; b.more[3]=float(std::fmod(f.seconds,64.));
            // Hours, minutes and seconds until the next wall, two figures each.
            const double left=std::min(wait_<0 ? wait_+day_ : wait_,359999.); const int s=int(left); b.clock[0]=float(s/3600); b.clock[1]=float(s/60%60); b.clock[2]=float(s%60); std::memcpy(b.clip,clip.m,sizeof b.clip);
            dev.setUniforms(0,&b,sizeof b); dev.setVertexBuffer(p.points); dev.setIndexBuffer(p.index); dev.drawIndexed(p.count,0); }
    }

    std::function<void()> sun_; std::function<const Air*(int)> air_; Height height_; std::function<Hour(int, Vec)> hour_; int body_=-1; double radius_=1, day_=86400, level_=0, close_=1e300, share_=1, open_=1, wait_=1e9; RefugeSpec spec_; Vec x_, y_, z_, at_; std::string error_;
    bool stands_=false, near_=false, told_=false, stale_=true; Part parts_[4]; gfx::ShaderHandle shader_, cast_; gfx::PipelineHandle pipe_, castPipe_;

    // cMore: how far the gate stands open, how far this piece has been moved to the right, alarm, seconds. cClock: hours, minutes, seconds.
    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { vec4 cRight, cAhead, cUp, cAt, cSoil, cMore, cClock; mat4 cClip; };
vec3 scene(vec3 p){ return cAt.xyz+cRight.xyz*p.x+cAhead.xyz*p.y+cUp.xyz*p.z; }
)";
    static constexpr const char* kCast=R"(
layout(location=0) in vec3 a_at;
void main(){ gl_Position=cClip*vec4(scene(a_at),1.); }
)";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_c; layout(location=3) in vec2 a_uv;
out vec3 v_pos; out vec3 v_n; out vec3 v_own; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky; out vec4 v_c; out vec2 v_uv; flat out float v_stuff;
void main(){ vec3 s=scene(a_at), n=a_n.xyz/127.5-1.; vec3 up=normalize(cAt.xyz*cAt.w+aEye.xyz); float mu=dot(up,aTo.xyz);
#ifdef SUNS
  airUp=up;
#endif
  v_pos=s; v_own=a_at+vec3(cMore.y,0.,0.); v_n=normalize(cRight.xyz*n.x+cAhead.xyz*n.y+cUp.xyz*n.z); v_c=vec4(a_c.rgb*a_c.rgb,a_c.a); v_uv=a_uv; v_stuff=a_n.w; v_sun=airSun(max(length(s*cAt.w+aEye.xyz),aSize.x),mu)*.31830989; v_sky=airSky(mu)*.31830989;
  airThrough(normalize(s),length(s)*cAt.w,v_haze,v_left); gl_Position=u_viewProj*vec4(place(s),1.); }
)";
    // Stuffs of RefugeForm.h; 16 more: it stands in the hall.
    static constexpr const char* kFragment=R"(
in vec3 v_pos; in vec3 v_n; in vec3 v_own; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; in vec4 v_c; in vec2 v_uv; flat in float v_stuff;
layout(location=0) out vec4 o_color;
float dice(vec3 i){ i=mod(i,289.); return fract(sin(dot(i,vec3(127.1,311.7,74.7)))*4375.8547); }
float speck(vec3 p){ vec3 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(mix(dice(i),dice(i+vec3(1,0,0)),f.x),mix(dice(i+vec3(0,1,0)),dice(i+vec3(1,1,0)),f.x),f.y),mix(mix(dice(i+vec3(0,0,1)),dice(i+vec3(1,0,1)),f.x),mix(dice(i+vec3(0,1,1)),dice(i+vec3(1,1,1)),f.x),f.y),f.z); }
vec3 slope(vec3 q){ float b=speck(q); return vec3(speck(q+vec3(.4,0,0)),speck(q+vec3(0,.4,0)),speck(q+vec3(0,0,.4)))-b; }
// One figure of seven strokes in a box 1 by 2, p from its left lower corner.
float stroke(vec2 p,vec2 a,vec2 b){ vec2 d=b-a, q=p-a; float t=clamp(dot(q,d)/dot(d,d),0.,1.); return length(q-d*t); }
float figure(vec2 p,int k){ int lit=int[10](0x77,0x24,0x5D,0x6D,0x2E,0x6B,0x7B,0x25,0x7F,0x6F)[clamp(k,0,9)]; float d=9.; vec2 L=vec2(.12,.08), H=vec2(.88,.08);
  if((lit&1)!=0) d=min(d,stroke(p,vec2(.12,1.9),vec2(.88,1.9))); if((lit&2)!=0) d=min(d,stroke(p,vec2(.08,1.12),vec2(.08,1.8))); if((lit&4)!=0) d=min(d,stroke(p,vec2(.92,1.12),vec2(.92,1.8))); if((lit&8)!=0) d=min(d,stroke(p,vec2(.12,1.),vec2(.88,1.)));
  if((lit&16)!=0) d=min(d,stroke(p,vec2(.08,.2),vec2(.08,.88))); if((lit&32)!=0) d=min(d,stroke(p,vec2(.92,.2),vec2(.92,.88))); if((lit&64)!=0) d=min(d,stroke(p,L,H)); return d; }
// The board as wide as it is given in `size`: hh:mm:ss, two figures each.
float board(vec2 uv,vec2 size){ float k=size.y/2.9; vec2 p=uv/k-vec2(size.x/k*.5-5.05,.45); float d=9.; for(int i=0;i<3;i++){ float x=p.x-float(i)*3.7; int n=int((i==0?cClock.x:i==1?cClock.y:cClock.z)+.5); if(x>-.3&&x<1.2) d=min(d,figure(vec2(x,p.y),n/10%10)); if(x>1.1&&x<2.7) d=min(d,figure(vec2(x-1.4,p.y),n%10)); if(i<2) d=min(d,min(length(vec2(x-3.05,p.y-.62)),length(vec2(x-3.05,p.y-1.4)))-.04); } return d; }
void main(){
  bool within=v_stuff>15.5; int s=int(v_stuff+.5)-(within?16:0); vec3 up=normalize(cAt.xyz*cAt.w+aEye.xyz), v=-normalize(v_pos), n=normalize(v_n); if(dot(n,v)<0.) n=-n; vec3 face=n;
  float foot=length(v_pos)*cAt.w*cSoil.w, mu=dot(up,aTo.xyz), night=smoothstep(.10,-.04,mu), gloss=v_c.a; vec3 base=v_c.rgb, p=v_own;
  float a=speck(p*1.3), b=speck(p*5.), c=speck(p*37.), kb=smoothstep(.10,.02,foot), kc=smoothstep(.015,.004,foot); vec3 tilt=vec3(0.);
  if(s==8){      // lava that has set: crust, blisters, rust, ash where it lies level
    tilt=slope(p*2.3)*1.3*smoothstep(.3,.05,foot)+slope(p*9.)*.9*kb+slope(p*47.)*.5*kc; base*=.55+.6*a+.5*(b-.5)*kb+.6*(c-.5)*kc; base=mix(base,vec3(.115,.060,.034),smoothstep(.55,.85,speck(p*.55+7.))*.6); }
  else if(s==10){ vec2 g=vec2(fract(p.x/1.2),fract(p.y/1.8)); float gap=1.-smoothstep(.0,.012+foot,min(min(g.x,1.-g.x)*1.2,min(g.y,1.-g.y)*1.8)); base*=(.8+.5*a)*(1.-.7*gap); vec2 t=fract(p.xy*8.); tilt=vec3(0.,0.,0.)+vec3(t.x-.5,t.y-.5,0.)*.25*kc; }
  else { base*=.80+.35*b; float worn=smoothstep(.60,.78,speck(p*3.1)*.6+speck(p*17.)*.4); base=mix(base,vec3(.10,.055,.032),worn*.55*(within?.35:1.)); tilt=slope(p*60.)*.25*kc; }
  n=normalize(n-(cRight.xyz*tilt.x+cAhead.xyz*tilt.y+cUp.xyz*tilt.z)*cAt.w); float lift=dot(n,up);
  float dust=s==4||s==9?0.:clamp(smoothstep(.8,.0,p.z+.5*(a-.5))*.6+smoothstep(.5,.95,lift)*.45,0.,.85)*(within?.25*smoothstep(26.,2.,p.y)+.05:1.); base=mix(base,cSoil.rgb*(within?.7:1.),dust);
  vec3 warm=vec3(1.,.70,.40), light, N=vec3(dot(n,cRight.xyz),dot(n,cAhead.xyz),dot(n,cUp.xyz))*cAt.w, V=vec3(dot(v,cRight.xyz),dot(v,cAhead.xyz),dot(v,cUp.xyz))*cAt.w, shine=vec3(0.); float rough=mix(.8,.3,gloss);
  vec3 alarm=vec3(1.,.10,.03)*cMore.z*(.5+.5*sin(cMore.w*4.2)); float gate=cMore.x;
  if(within||(s==5||s==0)&&p.y>3.0&&p.y<6.&&N.y>.3){      // by the lamps under the vault, the nearest four rows of them, and by what comes in through the gate
    light=vec3(.16,.125,.095); float row=clamp(floor((p.y-8.)/9.),0.,7.); for(int i=-1;i<3;i++) for(int g=-1;g<2;g+=2){ float y=row+float(i); if(y<0.||y>8.) continue; vec3 d=vec3(float(g)*2.6,8.+y*9.,7.)-p; float r2=dot(d,d)+.25, r=sqrt(r2), nl=max(dot(N,d)/r,0.), down=smoothstep(-.25,.6,d.z/r); vec3 e=warm*24.*down/r2; light+=e*(nl*.9+.10); vec3 h=normalize(d/r+V); shine+=e*pow(max(dot(N,h),0.),mix(12.,90.,gloss))*nl*(.2+gloss)*3.; }
    vec3 q=vec3(clamp(p.x,-6.,6.)*.6,0.,3.6)-p; float r2=dot(q,q)+30.; light+=gate*(v_sky*1.6+v_sun*max(mu,0.)*.5+vec3(.004))*62./r2*max(.25+.75*dot(N,q)/sqrt(r2),0.); light+=alarm*.5*exp(-p.y/30.); base=max(base,vec3(.02)); }
  else {
    float nl=max(dot(n,aTo.xyz),0.)*smoothstep(-.05,.1,dot(face,aTo.xyz)), shade=nl>0.?sunShade(v_pos,face):0.; vec3 back=cSoil.rgb*(v_sun*max(mu,0.)+v_sky); light=v_sun*nl*shade*smoothstep(-.02,.05,mu)+(v_sky*(.5+.5*lift)+back*(.5-.5*lift))*smoothstep(-1.,2.5,p.z+2.);
#ifdef SUNS
    light+=moreLight(v_pos,n,face,v,.12,1.,1.);
#endif
    // The lamps of the way, the light that falls out of the open gate, the glow of the clock.
    float k=clamp(floor((-p.y-6.)/7.5+.5),0.,6.); for(int g=-1;g<2;g+=2){ vec3 d=vec3(float(g)*(5.4+.25*k),-6.-k*7.5,1.28)-p; float r2=dot(d,d)+.06; light+=warm*4.*night/r2*(max(dot(N,d)/sqrt(r2),0.)+.06); }
    vec3 q=vec3(0.,2.,4.5)-p; float r2=dot(q,q)+8.; light+=warm*gate*night*80./r2*smoothstep(-1.,1.5,q.y)*max(dot(N,q)/sqrt(r2)+.15,0.); q=vec3(0.,-3.,10.2)-p; r2=dot(q,q)+2.; light+=(vec3(1.,.25,.04)*2.5*night+alarm*9.)/r2*max(dot(N,q)/sqrt(r2)+.1,0.); }
  vec3 col=base*light+shine*.05*(s==5||s==0||s==10?1.:.25);
  if(s==4) col=v_c.rgb*(within?3.2:mix(.10,3.,night)); if(s==4&&!within) col+=alarm*.8;
  if(s==9){ vec2 size=within?vec2(6.1,1.25):vec2(8.6,1.7); float d=board(v_uv,size), w=foot/size.y*2.9; vec3 ink=cMore.z>.5?vec3(1.,.07,.02):vec3(1.,.36,.06); col=vec3(.006,.005,.005)+ink*(smoothstep(.10+w*.6,.05-w*.3,d)*2.4+exp(-max(d,0.)*5.)*.16)*(cMore.z>.5?.75+.25*sin(cMore.w*6.28):1.); }
  if(aTorch.x>0.) col+=base*torchOn(v_pos,n,face,cAt.w);
  o_color=vec4(rtsEncodeScene(col*v_left+v_haze),1.);
}
)";
};

} // namespace genesis::world
