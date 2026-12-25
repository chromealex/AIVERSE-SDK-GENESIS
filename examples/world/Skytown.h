#pragma once
// A layer of the world viewer: the city in the clouds of a giant planet one can breathe on (docs/eola.md). SkytownForm.h counts its hulls, terraces and houses from
// numbers when somebody comes near; they go when he has left. A giant has no sheets of air (Air.h), so the light is worked out here: the star through the air
// over the city, the sky, light from the clouds below, and the shade of hulls and terraces as solids, without a shadow map.
#include "Layer.h"
#include "SkytownForm.h"
#include "engine/render/Shaders.h"
#include <cstring>
#include <functional>
#include <string>

namespace genesis::world {
namespace gfx=aiverse::gfx;

struct SkytownSpec { double lat=0, lon=0, turn=0, height=0; float sky[3]{.30f,.45f,.70f}, cloud[3]{.92f,.80f,.70f}; };      // turn: degrees from east to the arc; height: metres from the level of 1 bar

class Skytown final : public Layer {
public:
    static constexpr double kSeen=90000, kFine=900;      // metres: a dot from here on; rails, beams and trees below this
    /// level: metres from the ball of the mean radius to the level of 1 bar under a direction (Giant::level).
    explicit Skytown(std::function<double(int, Vec)> level) : level_(std::move(level)) {}
    const char* name() const override { return "skytown"; }
    void set(int body, double radius, const SkytownSpec& s) {
        body_=body; spec_=s; up_=planet::direction(s.lat,s.lon); const double la=s.lat*planet::kPi/180, lo=s.lon*planet::kPi/180, a=s.turn*planet::kPi/180;
        const Vec east{-std::sin(lo),0,-std::cos(lo)}, north{-std::sin(la)*std::cos(lo),std::cos(la),std::sin(la)*std::sin(lo)}; x_=east*std::cos(a)+north*std::sin(a); y_=planet::cross(up_,x_); at_=up_*(radius+level_(body,up_)+s.height);
    }
    int body() const { return body_; }
    const std::string& error() const { return error_; }
    std::size_t bytes() const { std::size_t n=links_.bytes; for (const auto& m:made_) n+=m[0].bytes+m[1].bytes; return n; }
    /// From the axes of the city to those of the body, metres from its centre, and back.
    Vec out(skytown::V p) const { return at_+x_*p.x+y_*p.y+up_*p.z; }
    skytown::V in(Vec p) const { const Vec q=p-at_; return {planet::dot(q,x_),planet::dot(q,y_),planet::dot(q,up_)}; }

    bool init(gfx::Device& dev) override {
        const std::string head=std::string(AIVERSE_GLSL_FRAME)+kBlock, v=head+kPlaceGlsl+kVertex, f=head+kFragment; gfx::ShaderDesc d; d.uniformSlots=2; d.textureSlots=0; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.label="skytown"; shader_=dev.createShader(d); if (!shader_.valid()) { error_="skytown: "+std::string(dev.lastError()); return false; }
        gfx::PipelineDesc p; p.shader=shader_; p.stride=sizeof(camp::Point); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="skytown"; p.attrCount=4;
        p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4,12}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,16}; p.attrs[3]={3,gfx::VertexFormat::Float2,20}; pipe_=dev.createPipeline(p); return pipe_.valid();
    }
    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return;
        share_=1; near_=planet::length(f.eye-at_)<kSeen; if (!near_) return; const auto e=in(f.eye); bool built=false; int have=0;
        const auto want=[&](Made& m, auto&& form) { if (m.count) return true; if (built) return false; built=true; fill(dev,m,form()); return true; };      // one form a frame
        have+=want(links_,[] { return skytown::links(); }); for (int k=0;k<skytown::kHulls;++k) have+=want(made_[k][0],[&] { return skytown::hull(k,false); });
        for (int k=0;k<skytown::kHulls;++k) { const auto& h=skytown::kPlan[k]; const double d=std::sqrt(camp::dot(e-camp::V{h.x,h.y,h.z},e-camp::V{h.x,h.y,h.z}))-h.r; if (d<kFine) { want(made_[k][1],[&] { return skytown::hull(k,true); }); } else if (d>kFine*1.6) drop(dev,made_[k][1]); fine_[k]=d<kFine*1.3 && made_[k][1].count; }
        share_=double(have)/(skytown::kHulls+1);
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || !near_) return; Block b{}; const auto set=[&](float* o, Vec v, double last, double k=1) { const auto q=f.toSceneAxis(v); o[0]=float(q.x*k); o[1]=float(q.y*k); o[2]=float(q.z*k); o[3]=float(last); };
        set(b.x,x_,f.unit,1/f.unit); set(b.y,y_,2*std::tan(f.camera.fovY*.5)/f.height,1/f.unit); set(b.z,up_,std::fmod(f.seconds,3600.),1/f.unit); const auto o=f.toScene(at_); b.at[0]=o.x; b.at[1]=o.y; b.at[2]=o.z;
        const Vec s=f.turn[0]*double(f.sun.x)+f.turn[1]*double(f.sun.y)+f.turn[2]*double(f.sun.z); const double mu=planet::dot(s,up_), day=ease(-.10,.12,mu), air=1/std::max(mu+.06,.06); const float tau[3]{.02f,.10f,.26f}, *star=&f.sunColor.x;      // the star through the air over the city, redder the lower it stands
        b.sun[0]=float(planet::dot(s,x_)); b.sun[1]=float(planet::dot(s,y_)); b.sun[2]=float(mu); b.sun[3]=float(1-day); for (int c=0;c<3;++c) { b.star[c]=star[c]*float(std::exp(-tau[c]*std::min(air,14.))*ease(-.03,.03,mu)); b.sky[c]=star[c]*spec_.sky[c]*float(.50*day+.004); b.cloud[c]=star[c]*spec_.cloud[c]*float(.36*day*(.35+.65*std::max(mu,0.))+.002); }
        dev.setPipeline(pipe_); dev.setUniforms(0,&b,sizeof b); draw(dev,links_); for (int k=0;k<skytown::kHulls;++k) draw(dev,made_[k][fine_[k] ? 1 : 0]);
    }
    double nearest(int body, Vec eye, double) override { return body==body_ && near_ ? std::max(skytown::solid(in(eye)),.15) : 1e300; }
    /// Metres to what one cannot pass, for a place in the axes of the body.
    double gap(Vec eye) const { return skytown::solid(in(eye)); }
    double away(Vec eye) const { return planet::length(eye-at_); }
    Vec turn(skytown::V d) const { return x_*d.x+y_*d.y+up_*d.z; }
    skytown::V turned(Vec d) const { return {planet::dot(d,x_),planet::dot(d,y_),planet::dot(d,up_)}; }
    bool roams(int body) const override { return body==body_; }
    int host() const override { return body_; }
    double ready() const override { return share_; }
    /// The camera goes round it: small steps along the look, each as long as nothing stands in the way.
    double solidHit(int body, Vec eye, Vec dir, double far) const override {
        if (body!=body_ || !near_) return -1; const auto e=in(eye); const camp::V d{planet::dot(dir,x_),planet::dot(dir,y_),planet::dot(dir,up_)}; double t=0;
        for (int i=0;i<160 && t<far;++i) { const double g=skytown::solid(e+d*t); if (g<.02) return std::max(t,.01); t+=g; } return -1;
    }
    void rest(gfx::Device& dev, int body) override { if (body==body_) empty(dev); }
    void shutdown(gfx::Device& dev) override { empty(dev); if (pipe_.valid()) dev.destroyPipeline(pipe_); if (shader_.valid()) dev.destroyShader(shader_); pipe_={}; shader_={}; }

private:
    static double ease(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    struct Made { gfx::BufferHandle points, index; std::uint32_t count=0; std::size_t bytes=0; };
    struct Block { float x[4], y[4], z[4], at[4], sun[4], star[4], sky[4], cloud[4]; };
    static void fill(gfx::Device& dev, Made& m, const camp::Mesh& q) {
        gfx::BufferDesc b; b.type=gfx::BufferType::Vertex; b.size=q.points.size()*sizeof(camp::Point); b.data=q.points.data(); b.label="skytown"; m.points=dev.createBuffer(b); m.bytes=b.size; b.type=gfx::BufferType::Index; b.size=q.index.size()*4; b.data=q.index.data(); m.index=dev.createBuffer(b); m.bytes+=b.size; m.count=std::uint32_t(q.index.size());
    }
    static void drop(gfx::Device& dev, Made& m) { for (auto* b:{&m.points,&m.index}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; } m.count=0; m.bytes=0; }
    static void draw(gfx::Device& dev, const Made& m) { if (!m.count) return; dev.setVertexBuffer(m.points); dev.setIndexBuffer(m.index); dev.drawIndexed(m.count,0); }
    void empty(gfx::Device& dev) { drop(dev,links_); for (auto& m:made_) for (auto& q:m) drop(dev,q); std::fill(std::begin(fine_),std::end(fine_),false); near_=false; }

    std::function<double(int, Vec)> level_; int body_=-1; SkytownSpec spec_; Vec up_, x_, y_, at_; std::string error_; Made links_, made_[skytown::kHulls][2]; bool fine_[skytown::kHulls]{}, near_=false; double share_=1; gfx::ShaderHandle shader_; gfx::PipelineHandle pipe_;

    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { vec4 tX, tY, tZ, tAt, tSun, tStar, tSky, tCloud; };
vec3 scene(vec3 p){ return tAt.xyz+tX.xyz*p.x+tY.xyz*p.y+tZ.xyz*p.z; }
)";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_c; layout(location=3) in vec2 a_uv;
out vec3 v_own; out vec3 v_n; out vec3 v_scene; out vec4 v_c; out vec2 v_uv; flat out float v_stuff;
void main(){ vec3 s=scene(a_at); v_own=a_at; v_n=a_n.xyz/127.5-1.; v_scene=s; v_c=vec4(a_c.rgb*a_c.rgb,a_c.a); v_uv=a_uv; v_stuff=a_n.w; gl_Position=u_viewProj*vec4(place(s),1.); }
)";
    // Stuffs of SkytownForm.h: 0 skin, 1 rib, 2 wood, 3 wall with windows, 4 roof, 5 leaf, 6 lamp, 7 sail, 8 goods and lime, 9 the floor of the hall.
    static constexpr const char* kFragment=R"(
in vec3 v_own; in vec3 v_n; in vec3 v_scene; in vec4 v_c; in vec2 v_uv; flat in float v_stuff; layout(location=0) out vec4 o_color;
const vec4 HULL[7]=vec4[7](vec4(-1130.,250.,-46.,95.),vec4(-830.,118.,-22.,130.),vec4(-452.,30.,4.,170.),vec4(0.,0.,30.,210.),vec4(452.,30.,8.,170.),vec4(830.,118.,-26.,130.),vec4(1130.,250.,-40.,95.)); const float HALF[7]=float[7](44.,58.,74.,92.,74.,58.,44.); const int DECKS[7]=int[7](2,3,3,4,3,3,2);
float hash(vec3 p){ p=fract(p*.1031); p+=dot(p,p.zyx+31.32); return fract((p.x+p.y)*p.z); }
float noise(vec3 p){ vec3 i=floor(p),f=p-i; f=f*f*(3.-2.*f); return mix(mix(mix(hash(i),hash(i+vec3(1.,0.,0.)),f.x),mix(hash(i+vec3(0.,1.,0.)),hash(i+vec3(1.,1.,0.)),f.x),f.y),mix(mix(hash(i+vec3(0.,0.,1.)),hash(i+vec3(1.,0.,1.)),f.x),mix(hash(i+vec3(0.,1.,1.)),hash(i+1.),f.x),f.y),f.z); }
float many(vec3 p){ return noise(p)*.5+noise(p*2.1+7.)*.3+noise(p*4.3+3.)*.2; }
// How much of the star's disc is left behind hulls and terraces; soft: the edge of a shade grows wider with the way.
float shade(vec3 p,vec3 d){ float open=1.; for(int k=0;k<7;k++){ vec3 c=HULL[k].xyz-p; float r=HULL[k].w,along=dot(c,d),off=dot(c,c)-along*along; if(off>r*r*1.9||along<-r) continue;
    vec3 s=vec3(1./(r*1.01),1./(r*1.01),1./(HALF[k]*.94)),o=-c*s,q=d*s; float a=dot(q,q),b=dot(o,q),h=b*b-a*(dot(o,o)-1.); if(-b>0.){ float near=sqrt(max(dot(o,o)-b*b/a,0.)); open=min(open,smoothstep(.985,1.015,near)); }
    if(d.z>.002) for(int e=0;e<DECKS[k];e++){ float w=r*(.86-.17*float(e)),z=HULL[k].z-HALF[k]*.62-26.-float(e)*21.-2.5,t=(z-p.z)/d.z; if(t<.6) continue; float g=length(p.xy+d.xy*t-HULL[k].xy),edge=.05+t*.006; open=min(open,1.-smoothstep(w+edge,w-edge,g)*smoothstep(w-r*.30-edge,w-r*.30+edge,g)); } } return open; }
// Share of the sky one sees: under a hull or a floor there is little above.
float above(vec3 p,out float below){ float o=1.; below=1.; for(int k=0;k<7;k++){ float r=HULL[k].w,g=length(p.xy-HULL[k].xy); if(g>r*1.3) continue; float in_=smoothstep(r*1.15,r*.45,g); if(p.z<HULL[k].z) o=min(o,1.-.72*in_); else below=min(below,1.-.6*in_); for(int e=0;e<DECKS[k];e++){ float w=r*(.86-.17*float(e)),z=HULL[k].z-HALF[k]*.62-26.-float(e)*21.; float i=smoothstep(w+4.,w-14.,g); if(z>p.z+1.) o=min(o,1.-.80*i); else if(z<p.z-7.) below=min(below,1.-.8*i); } } return o; }
// The workshop (workshop() of SkytownForm.h) in its own axes: a to the street, o along it, z over the floor. Its light comes in by three holes and from two lamps.
const float SHOP_C=.480124,SHOP_S=-.877200,SHOP_R=127.6,FLOOR0=-53.04,FLOOR1=-74.04,FLOOR3=-116.04;
vec3 shopIn(vec3 p){ return vec3(p.x*SHOP_C+p.y*SHOP_S-SHOP_R,-p.x*SHOP_S+p.y*SHOP_C,p.z-FLOOR0); }
vec3 shopTurn(vec3 d){ return vec3(d.x*SHOP_C+d.y*SHOP_S,-d.x*SHOP_S+d.y*SHOP_C,d.z); }
float inside(vec2 p,vec4 r,float e){ vec2 a=smoothstep(r.xy-e,r.xy+e,p)*(1.-smoothstep(r.zw-e,r.zw+e,p)); return a.x*a.y; }
float bars(vec2 p,vec4 r,vec2 n,float e){ vec2 k=(p-r.xy)/(r.zw-r.xy)*n,w=(r.zw-r.xy)/n,d=abs(fract(k+.5)-.5)*w; vec2 a=smoothstep(vec2(.02),vec2(.03+e),d); return a.x*a.y; }
const vec4 FRONT=vec4(-2.2,.95,5.2,3.1),DOOR=vec4(-5.3,0.,-3.5,2.5),BACK=vec4(-3.2,1.,3.2,3.);
float sunIn(vec3 q,vec3 l){ if(abs(l.x)<.001) return 0.; float t=((l.x>0.?5.83:-5.83)-q.x)/l.x; vec2 h=q.yz+l.yz*t; float e=.012+t*.005; return l.x>0.?inside(h,FRONT,e)*bars(h,FRONT,vec2(6.,3.),e*2.)+inside(h,DOOR,e):inside(h,BACK,e)*bars(h,BACK,vec2(5.,3.),e*2.); }
float hole(vec3 q,vec3 m,vec3 at,float area){ vec3 d=at-q; float l=dot(d,d); d/=sqrt(l); return max(dot(m,d)*.85+.15,0.)*max(abs(d.x),.12)*area/(l+area*.6)*.318; }
vec3 lampAt(vec3 d,vec3 n,float k){ float l=dot(d,d); return vec3(1.,.56,.24)*k*max(dot(n,d)/sqrt(l)*.9+.1,0.)/(l+.04); }
// Lamps that light what stands round them: the rings over the hall, and one before every stall of the market.
vec3 lamps(vec3 p,vec3 n){ float r=length(p.xy); vec3 c=vec3(0.); if(r>150.||p.z>-44.||p.z<-122.) return c;
  if(r<117.){ vec3 d=vec3(0.,0.,-76.)-p; float k=1.; if(p.z<-95.&&r>46.){ float t=(-100.-p.z)/d.z; k=1.-smoothstep(45.,49.,length(p.xy+d.xy*t)); } c+=lampAt(d,n,900.)*k; }
  float z=p.z-FLOOR1,t=atan(p.y,p.x)+1.570796; if(z>-.2&&z<6.&&abs(t)<.76) for(int i=0;i<2;i++){ float R=i==0?137.6:118.,at=i==0?136.15:119.45,step_=5.2/R,k=clamp(floor((t+.72)/step_+.5),0.,floor(1.44/step_)); for(int j=-1;j<2;j++){ float a=-.72+(k+float(j))*step_-1.570796; c+=lampAt(vec3(cos(a)*at,sin(a)*at,FLOOR1+2.05)-p,n,1.1); } }
  return c; }
void main(){
  int s=int(v_stuff+.5); vec3 n=normalize(v_n),dx=dFdx(v_own),dy=dFdy(v_own),eye=-(inverse(mat3(tX.xyz,tY.xyz,tZ.xyz))*tAt.xyz),v=normalize(eye-v_own),L=tSun.xyz; float foot=max(length(v_scene)*tX.w*tY.w,1e-4),night=tSun.w; if(dot(n,v)<0.&&s!=5) n=-n;
  vec3 base=v_c.rgb,glow=vec3(0.),b=vec3(0.); float gloss=v_c.a,rough=mix(.85,.35,gloss),metal=s==1?.5:0.,thin=0.; vec2 q=v_uv;
  float wide=many(v_own*.035),fine=foot<.5?many(v_own*1.7):.5;
  if(s==0){ base*=.62+.76*wide; base*=.88+.24*fine; float run=noise(vec3(q.x*9.,q.y*.6,1.)); base=mix(base,base*vec3(.55,.62,.55),smoothstep(.55,.85,run)*.5); metal=.25; float seam=abs(fract(q.y*2.+.5)-.5)/2.*18.; base*=1.-.35*smoothstep(max(foot*1.2,.10),0.,seam)*min(.10/foot,1.); thin=.05; b=(vec3(noise(v_own*.6),noise(v_own*.6+9.),noise(v_own*.6+17.))-.5)*.10*smoothstep(1.2,.2,foot); }
  else if(s==2){ vec2 w=s==2&&abs(n.z)>.6?v_own.xy:vec2(q.x,v_own.z); float r=length(v_own.xy),plank=abs(n.z)>.6?q.x*1.:q.y; float line=abs(fract(plank/.24)-.5)*.24; float id=floor(plank/.24); base*=mix(1.,.72+.56*hash(vec3(id,3.,7.)),smoothstep(.25,.03,foot)); base*=1.-.7*smoothstep(.110,.120,line)*smoothstep(.06,.01,foot); base*=.75+.5*wide; if(foot<.02) base*=.8+.4*noise(vec3(q.x*30.,q.y*2.,id)); rough=.7; }
  else if(s==3){ base*=.72+.56*many(v_own*.22); base*=.9+.2*fine; float floor_=floor(v_uv.y/3.6),y=v_uv.y-floor_*3.6; float cell=floor(v_uv.x/3.),x=v_uv.x-cell*3.-1.5; vec2 a=vec2(abs(x),abs(y-1.75)); vec2 half_=vec2(.65,.95); vec2 e=a-half_; float d=max(e.x,e.y),in_=smoothstep(foot*.7,-foot*.7,d)*min(1.,1.2/foot); float frame=smoothstep(foot*.7,-foot*.7,abs(d-.06)-.07)*min(1.,.14/foot);
    float who=hash(vec3(cell,floor_,floor(v_own.x*.05)+floor(v_own.y*.05)*17.)); base=mix(base,vec3(.09,.07,.05),frame*.85); if(in_>0.){ float bar=smoothstep(foot*.6+.03,.02,min(abs(x),abs(y-1.95)))*min(1.,.05/foot); base=mix(base,vec3(.025,.035,.04),in_); rough=mix(rough,.10,in_); float lit=step(1.-mix(.16,.62,night),who); glow=vec3(1.,.56,.22)*in_*lit*(1.-bar*.8)*(.75+.5*noise(vec3(x*3.,y*2.,who*90.)))*mix(.55,1.,night); } }
  else if(s==4){ base*=.7+.6*many(v_own*.3); float line=abs(fract(q.y/.45)-.5)*.45; base*=1.-.45*smoothstep(.19,.225,line)*smoothstep(.2,.04,foot); metal=.2; }
  else if(s==5){ base*=.6+.8*hash(floor(v_own*3.)); thin=.5; rough=.8; }
  else if(s==8){ base*=.86+.28*many(v_own*3.); base*=.94+.12*fine; metal=gloss>.55&&base.r>base.b*2.2?.75:0.; rough=mix(.9,.18,gloss); }
  else if(s==9){ float r=q.x,a=q.y; float star=abs(fract(a/6.283185*14.+.5)-.5)*2.,ring=abs(r-28.); vec3 dark=vec3(.055,.028,.014),mid=vec3(.20,.105,.05),pale=vec3(.36,.24,.13); float ray=(r-12.)/24.; vec3 w=r<36.?(star<ray?mid:pale):(fract((r-36.)/7.)<.5?dark:mid); if(r>28.&&r<31.) w=dark;
    float across=r<36.?a*r:r,id=floor(across/.22); w*=.75+.5*hash(vec3(id,floor(r<36.?r/3.1:a*9.),5.)); w*=.8+.4*noise(vec3(v_own.xy*vec2(1.3),id)); float seam=abs(fract(across/.22)-.5)*.22; w*=1.-.6*smoothstep(.100,.109,seam)*smoothstep(.06,.01,foot);
    float inlay=min(min(ring,abs(r-31.)),min(abs(r-12.),abs(r-36.))); inlay=min(inlay,r<36.&&r>12.?abs(star-ray)*r*.22:9.); float cu=smoothstep(.07+foot*.7,.05,inlay); base=mix(w,vec3(.55,.27,.12),cu); metal=cu*.9; rough=mix(.30,.25,cu)+.15*noise(v_own*2.); }
  else if(s==7){ base*=.8+.4*wide; thin=.45; float line=abs(fract(q.x/6.)-.5)*6.; base*=1.-.3*smoothstep(max(foot,.05),0.,line)*min(.08/foot,1.); }
  n=normalize(n+b); float nl=dot(n,L),nv=clamp(dot(n,v),.03,1.),below,over=above(v_own+n*.5,below),sun=nl>0.||thin>0.?shade(v_own+n*.25,L):0.,up=n.z*.5+.5;
  vec3 diffuse=tStar.rgb*(max(nl,0.)*sun+thin*max(-nl,0.)*sun)*.318+(tSky.rgb*up*over+tCloud.rgb*(1.-up)*below)*(s==0?1.:.9); diffuse+=(tSky.rgb+tCloud.rgb)*.05*mix(1.,over,.6);
  vec3 warm=vec3(1.,.56,.24),lit=lamps(v_own,n); diffuse+=lit; float lampy=(1.-over)*.7+night; diffuse+=warm*lampy*(s==0?.014:.075);      // lamps along the streets, seen as one soft light
  vec3 room=shopIn(v_own+n*.06); bool shop=abs(room.x)<5.68&&abs(room.y)<6.18&&room.z>-.02&&room.z<4.4; vec3 indoor=vec3(0.);
  if(shop){ vec3 m=shopTurn(n),l=shopTurn(L); float beam=nl>0.?sunIn(room,l)*shade(v_own+n*.25,L):0.; sun=beam; vec3 day=mix(tSky.rgb,tCloud.rgb,.45);
    indoor=day*(tSky.r+tSky.g+tSky.b>0.?.26:0.)+warm*.06; diffuse=tStar.rgb*max(nl,0.)*beam*.318+day*(hole(room,m,vec3(5.8,1.5,2.),16.)+hole(room,m,vec3(5.8,-4.4,1.3),4.5)+hole(room,m,vec3(-5.8,0.,2.),12.8))*3.4+indoor+lampAt(vec3(-.3,2.05,1.25)-room,m,1.5)+lampAt(vec3(2.2,1.4,2.6)-room,m,2.6)+lampAt(vec3(-4.45,-5.3,1.)-room,m,.25); }
  vec3 F0=mix(vec3(.04),base,metal),h=normalize(v+L); float a=max(rough*rough,.01),a2=a*a,nh=max(dot(n,h),0.),D=a2/(3.14159*pow(nh*nh*(a2-1.)+1.,2.)); vec3 F=F0+(1.-F0)*pow(1.-max(dot(h,v),0.),5.); vec3 re=reflect(-v,n); vec3 seen=mix(tCloud.rgb*below,tSky.rgb*1.4*over,smoothstep(-.05-rough*.8,.05+rough*.8,re.z)); seen+=lamps(v_own,re)*.6; if(shop) seen=indoor*1.5+(re.x*SHOP_C+re.y*SHOP_S>.2?tCloud.rgb*.35:vec3(0.));
  vec3 c=base*(1.-metal)*diffuse+seen*(F0+(max(vec3(1.-rough),F0)-F0)*pow(1.-nv,5.))+tStar.rgb*min(D*.25/max(nv,.2),12.)*F*max(nl,0.)*sun+glow*1.3; if(s==6) c=warm*(1.6+2.4*night);
  float way=length(v_scene)*tX.w,left=exp(-way/42000.); c=mix(mix(tCloud.rgb,tSky.rgb,.5),c,left);
  o_color=vec4(rtsEncodeScene(c),1.);
}
)";
};

} // namespace genesis::world
