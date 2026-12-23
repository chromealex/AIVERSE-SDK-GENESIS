#pragma once
// A layer of the world viewer: what rises into the air at single places of the Earth, as bodies one can walk up to, marched by Volume.h.
//
//   Jet      water and gas out of a pipe: Lake Nyos, whose deep water lifts itself (4.6 m in March 2014, 45 m in January 2001)
//   Steam    white gas over a crater, laid over by the wind: Anak Krakatau between its eruptions
//   Trail    dust a meteor left in the stratosphere, some minutes after it: Chelyabinsk, 15 February 2013
//
// The way steam rolls is a record of the engine's own gas solver (Gas.h). Only the nearest place is drawn. A place that shows one past
// moment is there only while its card is open: choose(). What is measured and what is drawn: docs/volcanoes.md, "На суше и в небе".
#include "Air.h"
#include "Gas.h"
#include "Volume.h"
#include <functional>
#include <string>
#include <string_view>
#include <utility>

namespace genesis::world {

struct SmokePlace {
    enum Kind { Jet, Steam, Trail };
    std::string_view id; Kind kind; double lat, lon, up;    // up: of the mouth over the ground or the water, m
    double wide, tall, speed, lean;                         // radius of the mouth; m it reaches; m/s there; how far the wind has laid it over at the top, in heights
    double far;                                             // m from which it is drawn
    bool past;                                              // one moment of the past, only with its card
};
inline constexpr SmokePlace kSmokePlaces[]{
    {"nyos",SmokePlace::Jet,6.439207,10.295241,1.9,.07,4.6,9,.06,2500,false},
    {"krakatoa",SmokePlace::Steam,-6.102495,105.42291,0,13,260,5,.62,30000,false},
    {"chelyabinsk",SmokePlace::Trail,54.836,61.455,31700,0,0,0,0,900000,true},
};
/// The trail of Chelyabinsk. Places: CBET 3423, between them straight lines. Radii: Borovička et al. 2013 (10.1038/nature12671): dust from
/// 68 km down, a radius of 1.0 to 1.8 km between 60 and 26 km, a thin trail to 21.5 and a very thin one to 18 km.
struct TrailPoint { double lat, lon, high, wide, thick; };  // km, km, share of the full density
inline constexpr TrailPoint kTrail[]{
    {54.6392,63.1636,68,.35,.05},{54.6833,62.7931,60,1.0,.45},{54.788,61.913,41,1.4,.9},{54.836,61.455,31.7,1.8,1.},{54.8660,61.1684,26,1.1,.8},{54.8890,60.9403,21.5,.35,.35},{54.9065,60.7630,18,.15,.10}};

class Smokes final : public Layer {
public:
    /// Height of the ground (of the water on a lake) over the radius; NAN while it is not known.
    using Height=std::function<double(int, Vec)>;
    Smokes(Height height, std::function<const Air*(int)> air, bool phone=false) : height_(std::move(height)), air_(std::move(air)), phone_(phone) {}
    const char* name() const override { return "smokes"; }
    void body(int b) { body_=b; }
    void instant(bool on) { instant_=on; }              // everything at once, for stills
    /// The place whose card is open; an empty name: none. True: it has something that is shown only then.
    bool choose(std::string_view id) { chosen_=id; for (const auto& p:kSmokePlaces) if (p.past && p.id==id) return true; return false; }
    const SmokePlace* shown() const { return drawn_ ? at_ : nullptr; }
    const std::string& error() const { return error_; }

    bool init(gfx::Device& dev) override {
        const std::string hooks="uniform highp sampler3D tex0; uniform highp sampler2D tex1; uniform highp sampler3D tex2;\n"+GasTape::glsl("tex2")+airGlsl(3)+kBlock+kSmoke;
        ok_=noise_.init(dev,64) && march_.init(dev,hooks,2+CloudAir::kTextures,true) &&
            place_.init(dev,"smokes",{std::string(kPlaceGlsl)+kLensBlock+kLensGlsl+VolumePass::kAtGlsl+airGlsl(3)+kPut,3+CloudAir::kTextures,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true});
        if (!ok_) error_="smokes: "+noise_.error()+march_.error()+place_.error();
        return ok_;
    }
    /// The record of rising gas, once. The worker's rule is growTape().
    void wants(std::vector<Want>& list) override { if (at_ && at_->kind==SmokePlace::Steam && !tape_.ready()) list.push_back({body_,kGasTape,1}); }
    void give(gfx::Device& dev, int, const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) override { if (t==kGasTape) tape_.take(dev,bytes,size); }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return;
        drawn_=false; const SmokePlace* best=nullptr; double close=1e30; Vec mouth{};
        if (ok_) for (const auto& p:kSmokePlaces) {
            if (p.past && p.id!=chosen_) continue;
            const Vec d=planet::direction(p.lat,p.lon); const double r=planet::length(d*(f.radius+p.up)-f.eye); if (r>p.far || r/p.far>=close) continue;
            double h=0; if (p.kind!=SmokePlace::Trail) { h=height_(body_,d); if (std::isnan(h)) continue; }
            close=r/p.far; best=&p; mouth=d*(f.radius+h+p.up)-f.eye;
        }
        if (best!=at_) { at_=best; fresh_=true; }
        const Air* air=best ? air_(body_) : nullptr; if (!air || !air->sheets) { fresh_=true; return; }
        if (!noise_.step(dev,instant_ ? 1<<20 : 6) || !march_.ready(dev) || !place_.ready(dev) || (best->kind==SmokePlace::Steam && !tape_.ready())) return;
        const Vec up=planet::direction(best->lat,best->lon), east=planet::normalize(planet::cross({0,1,0},up)), north=planet::cross(up,east);
        Block u{}; const Vec to=mouth*-1;
        u.at={float(planet::dot(to,east)),float(planet::dot(to,north)),float(planet::dot(to,up)),float(std::fmod(f.seconds,3600.))};
        u.east=pack(east,best->wide); u.north=pack(north,best->tall); u.up=pack(up,best->speed); u.sun=pack(planet::normalize(f.toBodyAxis(f.sun)),best->lean); u.eye=pack(f.eye,best->kind);
        if (best->kind==SmokePlace::Trail) {
            for (int i=0;i<kPoints;++i) { const auto& q=kTrail[i]; u.path[i]=pack(planet::direction(q.lat,q.lon)*(f.radius+q.high*1000)-f.eye,q.wide*1000); (&u.thick[i/4].x)[i%4]=float(q.thick); }
            const Vec way=planet::normalize(planet::direction(kTrail[kPoints-1].lat,kTrail[kPoints-1].lon)*(f.radius+18e3)-planet::direction(kTrail[0].lat,kTrail[0].lon)*(f.radius+68e3)); u.way=pack(way); u.side=pack(planet::normalize(planet::cross(way,up)));
        }
        const Lens lens=Lens::of(f); VolumePass::Shot s; s.lens=lens; s.move=fresh_ ? Vec{} : f.eye-was_; s.reset=fresh_; const double part=phone_ ? 3 : 2;
        s.width=std::max(2,int(f.width/part)); s.height=std::max(2,int(f.height/part)); s.steps=phone_ ? 30 : 60;
        for (int i=instant_ ? 12 : 1;i>0;--i) { drawn_=march_.draw(dev,noise_,s,[&] { dev.setTexture(1,f.groundDepth); dev.setTexture(2,tape_.texture()); air->bind(dev,3); dev.setUniforms(1,&u,sizeof u); }); s.move={}; s.reset=false; }
        was_=f.eye; fresh_=false;
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        if (!drawn_ || f.body!=body_) return;
        const Air* air=air_(body_); if (!air || !air->sheets) return;
        // The air of Air.h stands in the axes of the scene, and so does this lens.
        const Lens l=Lens::of(f); const auto turned=[&](Vec v) { const auto q=f.toSceneAxis(v); return float4{q.x,q.y,q.z,0}; };
        struct { float lens[4]; float4 x, y, z; float clip[4]; } v{}; std::copy(l.wide,l.wide+4,v.lens); std::copy(l.clip,l.clip+4,v.clip); v.x=turned(l.x); v.y=turned(l.y); v.z=turned(l.z);
        place_.use(dev); dev.setTexture(0,march_.color()); dev.setTexture(1,march_.far()); dev.setTexture(2,f.groundDepth); air->bind(dev,3); dev.setUniforms(0,&v,sizeof v); dev.draw(3);
    }
    int host() const override { return body_; }
    double ready() const override { return at_ && !drawn_ ? .9*noise_.share() : 1; }
    void shutdown(gfx::Device& dev) override { noise_.shutdown(dev); tape_.shutdown(dev); march_.shutdown(dev); place_.shutdown(dev); ok_=drawn_=false; at_=nullptr; }

private:
    static constexpr int kPoints=int(std::size(kTrail));
    static_assert(kPoints==7);
    struct Block { float4 at, east, north, up, sun, eye, way, side, path[kPoints], thick[2]; };
    Height height_; std::function<const Air*(int)> air_; bool phone_, instant_=false, ok_=false, drawn_=false, fresh_=true;
    int body_=-1; std::string chosen_; const SmokePlace* at_=nullptr;
    Noise noise_; GasTape tape_; VolumePass march_; Program place_; Vec was_{}; std::string error_;

    // sAt: the eye from the mouth, east, north, up; seconds. In w: radius of the mouth, height, speed, lean, kind.
    static constexpr const char* kBlock="layout(std140) uniform U1 { vec4 sAt,sEast,sNorth,sUp,sSun,sEye,sWay,sSide,sPath[7],sThick[2]; };\n";
    static constexpr const char* kLensBlock="layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip; };\nin vec2 vUv;\n";
    static constexpr const char* kSmoke=R"(
vec3 here(vec3 p){ return sAt.xyz+vec3(dot(p,sEast.xyz),dot(p,sNorth.xyz),dot(p,sUp.xyz)); }
float volumeEnd(vec2 uv,vec3 d){ vec2 n=vec2(textureSize(tex1,0)); float h=1.-texelFetch(tex1,clamp(ivec2(uv*n),ivec2(0),ivec2(n)-1),0).r; return lensFar(h,lensAlong(d)); }
bool volumeSpan(vec3 d,float end,out vec2 s){
  if(sEye.w>1.5){ // a round bar about the whole way of the meteor
    vec3 a=sWay.xyz, o=-(sPath[0].xyz+sPath[6].xyz)*.5, q=o-a*dot(o,a), e=d-a*dot(d,a); float L=length(sPath[6].xyz-sPath[0].xyz)*.5+3000., R=9000., A=max(dot(e,e),1e-9), B=dot(q,e), h=B*B-A*(dot(q,q)-R*R); if(h<=0.) return false; h=sqrt(h); s=vec2((-B-h)/A,(-B+h)/A);
    float k=dot(d,a); k=abs(k)<1e-6?1e-6:k; vec2 z=(vec2(-L,L)-dot(o,a))/k; s=vec2(max(max(s.x,min(z.x,z.y)),1.),min(min(s.y,max(z.x,z.y)),end)); return s.y>s.x; }
  vec3 r=vec3(dot(d,sEast.xyz),dot(d,sNorth.xyz),dot(d,sUp.xyz)); r=mix(r,vec3(1e-6),lessThan(abs(r),vec3(1e-6))); float H=sNorth.w; vec3 lo=sEye.w<.5?vec3(-2.2,-2.2,-1.9):vec3(-.35*H,-.35*H,-2.*sEast.w), hi=sEye.w<.5?vec3(2.6,2.6,H*1.15):vec3(H*(sSun.w+.45),H*(sSun.w*.5+.40),H*1.15);
  vec3 a=(lo-sAt.xyz)/r, b=(hi-sAt.xyz)/r, m=min(a,b), M=max(a,b); s=vec2(max(max(m.x,m.y),max(m.z,.05)),min(min(M.x,M.y),min(M.z,end))); return s.y>s.x; }

// ----- the jet: a core that breaks up, foam that falls back round it
float jetTop(){ float t=sAt.w; return sNorth.w*(.93+.05*sin(t*2.3)+.03*sin(t*5.9+1.)); }
vec4 jet(vec3 q,float foot){ float H=jetTop(), h=clamp(q.z/H,0.,1.), t=sAt.w; q.xy-=vec2(1.,.4)*sSun.w*q.z*h; float r=length(q.xy); if(q.z>H*1.1||r>2.1) return vec4(0.);
  float n=textureLod(tex0,vec3(q.xy*.42,q.z*.20-t*1.25),0.).g, m=textureLod(tex0,vec3(q.xy*.8,q.z*.42+t*.95),0.).b, c=textureLod(tex0,vec3(q.xy*.22,q.z*.13+t*.35),0.).r, D=0.;
  float w0=sEast.w+.16*h+.22*h*h, w=max(w0*(.75+.7*n)*(1.-.45*smoothstep(.6,1.,h)),foot*.7); if(q.z>0.) D+=16.*exp(-r*r/(w*w))*pow(sEast.w*2./(sEast.w*2.+w0),1.1)*(.35+1.3*n)*smoothstep(H*1.08,H*.80,q.z+(n-.5)*1.3);
  float fall=.22+.80*pow(max(1.-h,0.),.7); D+=2.2*smoothstep(fall*1.35,fall*.25,r+(m-.5)*.8+(c-.5)*.7)*smoothstep(.44,.80,m*.6+n*.4+.14*h)*smoothstep(H*1.04,H*.7,q.z)*(.35+.65*smoothstep(0.,.35,r));
  D+=.7*smoothstep(1.7,.7,r)*smoothstep(-1.2,-1.8,q.z)*smoothstep(.35,.7,m*.6+c*.4);     // splash on the water
  D+=.16*smoothstep(2.1,.5,r)*smoothstep(H*1.1,H*.3,q.z)*smoothstep(.35,.8,c);
  return D>.002?vec4(.94,.96,.965,min(D,40.)):vec4(0.); }

// ----- steam: straight up from the crater, then with the wind
vec2 bent(float z){ float h=max(z,0.)/sNorth.w; return vec2(1.,.45)*sSun.w*sNorth.w*pow(h,1.35); }
float steam(vec3 q,float foot){ float H=sNorth.w, r0=sEast.w; if(q.z<-1.5*r0||q.z>H*1.1) return 0.; vec2 side=q.xy-bent(q.z); float W=gasWide(q.z,r0), r=length(side); if(r>W*2.6) return 0.;
  vec3 s=vec3(side/W,log(W)*5.88-sAt.w*sUp.w*.018)*.31;    // eddies grow with the plume, so the way up is counted in widths
  float n=textureLod(tex0,s*.9,max(0.,log2(foot/W*40.))).a-.5; side*=exp(-1.1*n); float g=gasJet(side,q.z,r0,sUp.w,sAt.w,.37);
  return .030*g*(.25+1.4*smoothstep(-.28,.30,n))*smoothstep(H*1.08,H*.35,q.z+n*60.)*smoothstep(-1.5*r0,0.,q.z); }

// ----- the trail of the meteor
// Nearest place of its way: metres over the edge (below zero: inside), radius there, share of the density; off: from the middle, along the side and up.
vec3 trail(vec3 p,out vec2 off){ float best=1e9; vec3 o=vec3(1e9,1.,0.); off=vec2(0.);
  for(int i=0;i<6;i++){ vec3 a=sPath[i].xyz, b=sPath[i+1].xyz-a; float k=clamp(dot(p-a,b)/dot(b,b),0.,1.); vec3 e=p-a-b*k; float w=mix(sPath[i].w,sPath[i+1].w,k), th=mix(sThick[i/4][i%4],sThick[(i+1)/4][(i+1)%4],k), x=dot(e,sSide.xyz), y=length(e-sSide.xyz*x)*sign(dot(e,sUp.xyz));
    float split=.86*smoothstep(400.,1200.,w), u=length(vec2(abs(x)-w*split,y*1.05))-w*mix(1.,.56,split/.86); if(u<best){ best=u; o=vec3(u,w,th); off=vec2(x,y); } }
  // The brightest burst: hot dust that has gone up three kilometres.
  vec3 c=sPath[3].xyz+sUp.xyz*2900.; vec3 e0=p-c; e0-=sWay.xyz*dot(e0,sWay.xyz)*.45; float u=length(e0)-1700.; float stem=max(length((p-c)-sUp.xyz*dot(p-c,sUp.xyz))-900.,max(dot(p-c,sUp.xyz),-dot(p-c,sUp.xyz)-2900.)); u=min(u,stem); if(u<best){ o=vec3(u,1800.,1.); off=vec2(0.,2900.); } return o; }
float dust(vec3 p,float foot){ vec2 off; vec3 e=trail(p,off); float w=e.y; if(e.x>w*.6) return 0.; float t=sAt.w; vec3 q=p-sPath[3].xyz; q=vec3(dot(q,sWay.xyz),dot(q,sSide.xyz),dot(q,cross(sWay.xyz,sSide.xyz)));
  float turn=sign(off.x)*t*2.; q.z+=turn; float l=max(0.,log2(foot/7000.*64.)); vec4 c=textureLod(tex0,q/vec3(31000.,17000.,17000.)+.6,max(0.,l-1.3)), a=textureLod(tex0,q/7000.,l), b=textureLod(tex0,q.zxy/2300.+.3,l+1.6); float n=(c.a-.5)*.45+(a.a-.5)*.55+(a.r-.5)*.45+(b.g-.5)*.40;
  return .0019*e.z*smoothstep(.04,-.42,e.x/w-n*.95)*(.45+.55*smoothstep(-.35,.25,n)); }

float matter(vec3 p,float foot){ return sEye.w>1.5?dust(p,foot):sEye.w>.5?steam(here(p),foot):jet(here(p),foot).a; }
float volumeStep(vec3 p,float t,float foot,float last){ float h;
  if(sEye.w>1.5){ vec2 off; vec3 e=trail(p,off); h=max(max(e.x-e.y*.6,0.)*.9,e.y*.16+60.); }
  else { vec3 q=here(p); if(sEye.w>.5){ float W=gasWide(q.z,sEast.w); h=max((length(q.xy-bent(q.z))-W*2.6)*.6,W*.18); } else h=max((length(q.xy)-1.6)*.7,.055); }
  h=max(h,foot*.6); return last>1e-9?min(h,max(.5/last,foot*.5)):h; }
vec4 volumeMatter(vec3 p,float foot){ float D=matter(p,foot); return D>0.?vec4(sEye.w>1.5?vec3(.90,.86,.80):sEye.w>.5?vec3(.95,.95,.94):vec3(.94,.96,.965),D):vec4(0.); }
vec3 volumeLight(vec3 p,vec3 d,vec4 m,float foot){ vec3 c=sEye.xyz+p; float r=length(c), mu=dot(c,sSun.xyz)/r, a=dot(d,sSun.xyz), od=0.;
  if(sEye.w>1.5){ for(int i=0;i<3;i++) od+=matter(p+sSun.xyz*(500.+900.*float(i)),900.)*900.; }
  else if(sEye.w>.5){ float W=gasWide(here(p).z,sEast.w); od=(matter(p+sSun.xyz*W*.35,W*.3)+matter(p+sSun.xyz*W*1.0,W*.5))*W*.65; }
  else od=min(m.a*.12,2.);
  // In the stratosphere the sky is dark; what the dust gets from below is the light of the ground and of the low air.
  float high=r-aSize.x; vec3 sky=airSky(mu)*(sEye.w>1.5?.45:1.); return airSunAt(max(r,aSize.x+2.),mu)*smoothstep(-.12,-.02,mu+(high>5000.?.1:.0))*volumeMany(od,a)*1.6+sky*.29*(.45+.55*exp(-od*.7)); }
vec3 volumeGlow(vec3 p,vec4 m){ return vec3(0.); }
)";
    static constexpr const char* kPut=R"(
uniform sampler2D tex0,tex1,tex2; layout(location=0) out vec4 o;
void main(){ vec3 d=lensRay(vUv), L, T; float along=lensAlong(d), t; vec2 n=vec2(textureSize(tex2,0)); float end=lensFar(1.-texelFetch(tex2,clamp(ivec2(vUv*n),ivec2(0),ivec2(n)-1),0).r,along);
  vec4 g=volumeAt(tex0,tex1,vUv,end,t); if(t<=0.||g.a>.997) discard; airThrough(d,t,L,T); gl_FragDepth=lensDepth(t,along); o=vec4(rtsEncodeScene(g.rgb*T+L*(1.-g.a)),1.-g.a); }
)";
};

} // namespace genesis::world
