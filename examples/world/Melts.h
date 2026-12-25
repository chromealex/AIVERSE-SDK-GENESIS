#pragma once
// A layer of the world viewer: rivers, falls and seas of molten rock of a planet that has them everywhere (planet/Melt.h).
//
//   melt    laid over the ground that is drawn, which is flat there: yellow and thin in the middle of the stream, rafts of black skin that ride on it and
//           part, a crust that clings to the banks; it falls where the ground does. From orbit the great rivers stay as threads of light
//   light   what the melt throws on the rock beside it, by the ground's own colour, and into the ash that hangs over it
//
// What lies where comes from a worker as seven maps round the eye, each four times as wide as the last (planet::growMelt); they stand in one picture.
#include "../planet/Lake.h"
#include "../planet/Melt.h"
#include "Air.h"
#include "Lava.h"
#include "Volume.h"
#include <cstring>
#include <functional>
#include <string>
#include <utility>

namespace genesis::world {

class Melts final : public Layer {
public:
    /// here: has this body rivers of melt.
    Melts(std::function<const Air*(int)> air, std::function<bool(int)> here, bool phone=false) : air_(std::move(air)), here_(std::move(here)), phone_(phone) {}
    /// Where the shore of a sea of melt lies on a body, as Look::meltSea; without it there is none.
    std::function<float(int)> sea;
    const char* name() const override { return "melts"; }
    const std::string& error() const { return error_; }
    bool settled() const { return body_>=0 && full() && !pass_.waits(); }

    bool init(gfx::Device& dev) override {
        const std::string f=std::string(kPlaceGlsl)+kBlock+kLensGlsl+"in vec2 vUv; layout(location=0) out vec4 o;\nuniform highp sampler2D tex0,tex1,tex2;\n"+airGlsl(3)+planet::kLakeGlsl+kLavaGlsl+kMelt;
        ok_=pass_.init(dev,"rivers of melt",{f,3+CloudAir::kTextures,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true,false,true}); if (!ok_) error_="melts: "+pass_.error(); return ok_;
    }
    void wants(std::vector<Want>& list) override {
        if (body_<0) return; for (int i=kRings-1;i>=0;--i) if (!(ask_[i]==held_[i])) list.push_back({body_,ask_[i],1-.05*(kRings-1-i)});
    }
    void give(gfx::Device& dev, int body, const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) override {
        const int k=t.x/4000000; if (body!=body_ || t.level!=planet::MeltMap::kLevel || k>=kRings || !(t==ask_[k])) return; held_[k]=t; if (size!=sizeof(planet::MeltMap)+planet::MeltMap::kBytes) { there_[k]=false; return; }
        constexpr int S=planet::MeltMap::kSide; if (!maps_.valid()) { gfx::TextureDesc d; d.width=S*kRings; d.height=S*2; d.label="rivers of melt"; const std::vector<std::uint8_t> none(std::size_t(d.width*d.height)*4); d.data=none.data(); maps_=dev.createTexture(d); }
        std::memcpy(&heads_[k],bytes,sizeof heads_[k]); dev.updateTexture(maps_,k*S,0,S,2*S,bytes+sizeof heads_[k],S*4); there_[k]=true;
        int top=0; for (std::size_t i=std::size_t(S*S)*4;i<planet::MeltMap::kBytes;i+=4) top=std::max(top,int(bytes[sizeof heads_[k]+i+1])); top_[k]=heads_[k].level+(top-128)*heads_[k].rise;
    }
    void prepare(gfx::Device&, const Frame& f) override {
        on_=false; if (!ok_ || !here_(f.body)) return;
        if (f.body!=body_) { body_=f.body; for (int i=0;i<kRings;++i) { held_[i]={}; there_[i]=false; } }
        // A ring moves on only when the eye has left the middle of its square well behind, so that it does not go to and fro at the border of two.
        const float shore=sea ? sea(f.body) : 2; const bool wet=shore<=1; for (int i=0;i<kRings;++i) { const auto t=planet::MeltMap::round(f.eye,i,f.radius,wet); if (ask_[i].level!=planet::MeltMap::kLevel || planet::length(planet::MeltMap::middle(ask_[i],f.radius,wet)-planet::normalize(f.eye))*f.radius>planet::MeltMap::reach(i,f.radius,wet)*(wet && i==kRings-1 ? .30 : .52)) ask_[i]=t; }
        const Lens l=Lens::of(f); const auto turned=[&](Vec v, double w) { const auto k=f.toSceneAxis(v); return float4{k.x,k.y,k.z,float(w)}; }; auto& u=u_; std::copy(l.wide,l.wide+4,u.lens); std::copy(l.clip,l.clip+4,u.clip); u.x=turned(l.x,0); u.y=turned(l.y,0); u.z=turned(l.z,0);
        const Vec up=planet::normalize(f.eye); const double r=planet::length(f.eye); u.up=turned(up,r-f.radius); u.sun=float4{f.sun.x,f.sun.y,f.sun.z,float(std::fmod(f.seconds,4096.))}; u.fine={float(2*l.wide[1]/f.height),phone_ ? 1.f : 0.f,float(f.radius),glow_};
        for (int i=0;i<kRings;++i) { const auto& m=heads_[i]; const Vec at{m.x,m.y,m.z}, e=planet::normalize(std::fabs(at.y)>.9999 ? Vec{0,0,1} : planet::cross({0,1,0},at)), n=planet::cross(at,e); u.east[i]=turned(e,planet::dot(f.eye,e)); u.north[i]=turned(n,planet::dot(f.eye,n)); u.map[i]={m.half,float(m.level),m.rise,there_[i] ? 1.f : 0.f}; }
        // Where the skin of the melt counts its waves from: a corner far off that seldom changes, or they would leap under the eye.
        { double a, b; const int face=planet::faceOf(up,a,b); constexpr double kGrid=48; const Vec c=planet::onFace(face,(std::floor((a+1)*.5*kGrid)+.5)/kGrid*2-1,(std::floor((b+1)*.5*kGrid)+.5)/kGrid*2-1), e=planet::normalize(std::fabs(c.y)>.9999 ? Vec{0,0,1} : planet::cross({0,1,0},c)), n=planet::cross(c,e); ownE_=e; ownN_=n; u.ownE=turned(e,planet::dot(f.eye,e)); u.ownN=turned(n,planet::dot(f.eye,n)); }
        u.sea=turned({1,0,0},shore);
        on_=maps_.valid() && there_[kRings-1];
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        if (!on_ || f.body!=body_ || !pass_.ready(dev)) return; const Air* air=air_(body_); if (!air || !air->sheets) return;
        pass_.use(dev); dev.setTexture(0,f.groundDepth); dev.setTexture(1,maps_); dev.setTexture(2,f.groundSheet); air->bind(dev,3); dev.setUniforms(0,&u_,sizeof u_); dev.draw(3);
    }
    /// How much light the ash over the melt gives back, 1: as on a windless hour.
    void ash(float k) { glow_=k; }
    /// Where the melt lies, for what rises from it (Fumes.h): the maps, their heads, which are there, the highest melt of each, m over the radius; the plane the skin is counted on.
    struct Field { gfx::TextureHandle maps; const planet::MeltMap* heads=nullptr; const bool* there=nullptr; const double* top=nullptr; Vec east, north; };
    Field field(int body) const { return on_ && body==body_ ? Field{maps_,heads_,there_,top_,ownE_,ownN_} : Field{}; }
    int host() const override { return body_; }
    void rest(gfx::Device& dev, int body) override { if (body==body_) { drop(dev,maps_); body_=-1; on_=false; for (int i=0;i<kRings;++i) { ask_[i]=held_[i]={}; there_[i]=false; } } }
    void shutdown(gfx::Device& dev) override { pass_.shutdown(dev); drop(dev,maps_); ok_=on_=false; body_=-1; }

private:
    static constexpr int kRings=planet::MeltMap::kRings;
    struct Block { float lens[4]; float4 x, y, z; float clip[4]; float4 up, sun, fine, ownE, ownN, sea, east[kRings], north[kRings], map[kRings]; };
    static_assert(sizeof(Block)==(11+3*kRings)*16);        // a browser draws nothing with a block larger than what it was given
    bool full() const { for (int i=0;i<kRings;++i) if (!(ask_[i]==held_[i])) return false; return true; }
    std::function<const Air*(int)> air_; std::function<bool(int)> here_; bool phone_, ok_=false, on_=false; int body_=-1; float glow_=1;
    planet::Tile ask_[kRings]{}, held_[kRings]{}; bool there_[kRings]{}; double top_[kRings]{}; Vec ownE_{1,0,0}, ownN_{0,0,1}; planet::MeltMap heads_[kRings]{}; gfx::TextureHandle maps_; Program pass_; Block u_{}; std::string error_;

    // Scene axes, metres from the eye. rUp.w: the eye over the radius; rSun.w: seconds; rFine: a pixel at a metre, a phone, the radius, light of the ash. rEast, rNorth: axes of a map,
    // in w where the eye stands on it; rMap: half its side, its level, a step of its levels, is it there. rOwnE, rOwnN: the plane the waves of the skin are counted on.
    // rSea: to the star, for a planet that shows it one side; in w the cosine where the shore of the sea lies, 2: no sea.
    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,rUp,rSun,rFine,rOwnE,rOwnN,rSea,rEast[7],rNorth[7],rMap[7]; };\n"; static_assert(kRings==7);
    static constexpr const char* kMelt=R"(
float back(ivec2 i){ return 1.-texelFetch(tex0,clamp(i,ivec2(0),textureSize(tex0,0)-1),0).r; }
float metres(ivec2 i,out vec3 p){ vec2 z=vec2(textureSize(tex0,0)); vec3 d=lensRay((vec2(i)+.5)/z); float t=lensFar(back(i),lensAlong(d)); p=d*t; return t; }
// Where a ray meets the ground; at an edge the near place, and in `far` the one behind it, else 0, and in gFar how much of the pixel that one has; near: the nearest of what stands about the pixel, for the depth.
float gFar=0.;
float meets(vec3 d,out vec3 n,out float far,out float near){ vec2 z=vec2(textureSize(tex0,0)), g=vUv*z-.5, f=fract(g); ivec2 b=ivec2(floor(g)); vec3 p0,p1,p2,p3; vec4 t=vec4(metres(b,p0),metres(b+ivec2(1,0),p1),metres(b+ivec2(0,1),p2),metres(b+ivec2(1,1),p3));
  far=max(max(t.x,t.y),max(t.z,t.w)); near=min(min(t.x,t.y),min(t.z,t.w)); n=normalize(cross(p1-p0,p2-p0)); if(dot(n,d)>0.) n=-n; vec4 k=1./t; float flat_=1./mix(mix(k.x,k.y,f.x),mix(k.z,k.w,f.x),f.y);
  if(far>1e29&&near<1e29){ n=rUp.xyz; far=0.; return near; }
  if(far>near*1.12+1.){ n=rUp.xyz; vec4 w=step(vec4(near*1.06+.5),t); gFar=mix(mix(w.x,w.y,f.x),mix(w.z,w.w,f.x),f.y); return near; } far=0.; return flat_; }
float over(vec3 p){ float a=dot(p,rUp.xyz), s=max(dot(p,p)-a*a,0.), r=rFine.z+rUp.w+a; return rUp.w+a+s/(r+sqrt(r*r+s)); }      // height over the radius
// The finest map that holds a place and is no finer than a pixel needs; -1: none.
int ringOf(vec3 p,float foot,out vec2 q){ for(int i=0;i<7;i++){ q=vec2(dot(p,rEast[i].xyz)+rEast[i].w,dot(p,rNorth[i].xyz)+rNorth[i].w)/rMap[i].x; if(rMap[i].w>.5&&max(abs(q.x),abs(q.y))<.985&&(i==6||rMap[i].x/128.>foot*.35)) return i; } return -1; }
vec4 mapAt(int i,vec2 q,float low){ vec2 u=clamp(q*.5+.5,vec2(.5/256.),vec2(1.-.5/256.)); return textureLod(tex1,vec2((u.x+float(i))/7.,(u.y+low)*.5),0.); }
float glowAt(vec3 p,float foot){ vec2 q; int i=ringOf(p,foot,q); if(i<0) return 0.; float g=mapAt(i,q,0.).g; return g*g; }
// Noise that is drawn out along the stream, much more where it falls: looks up and down it.
float drawn(vec2 p,vec2 w,float size,uint s,float fall){ float r=fine(p/size,s)*1.2, k=1.2; for(int i=1;i<4;i++){ float g=i==1?1.:fall*.9; if(g<=.02) break; vec2 o=w*size*.62*float(i); r+=(fine((p+o)/size,s)+fine((p-o)/size,s))*g; k+=2.*g; } return .5+(r/k-.5)*(1.+.5*fall); }
// How hot the skin of the melt is at a place of the stream that has gone so far, 0 black .. 1 open melt; foot: metres of a pixel.
float skin(vec2 p,vec2 w,float foot,float fall){ float a=drawn(p,w,64.,211u,fall), b=foot<10.?drawn(p+31.,w,19.,212u,fall):.5, c=foot<3.?drawn(p+77.,w,6.,213u,fall):.5, d=foot<.9?drawn(p+13.,w,1.9,214u,fall):.5, e=foot<.25?fine(p/.55,215u):.5; return .5+(a-.5)*1.05+(b-.5)*.95+(c-.5)*.62+(d-.5)*.40+(e-.5)*.18; }
// Lines where rafts part.
float seams(vec2 p,vec2 w,float size,uint s,float foot){ float on=smoothstep(.5,.15,foot/size); if(on<=0.) return 0.; vec2 v=vec2(dot(p,w),dot(p,vec2(-w.y,w.x))); p+=(vec2(fine(p/size*1.7,s+3u),fine(p/size*1.7,s+4u))-.5)*size*.9; vec3 c=lavaPlates(p,size,s,0); return on*exp(-(c.y-c.x)*13.); }
vec3 heat(float k){ return lavaLight(k)*vec3(1.,.74,.52); }
// A sea under a star so near glows by its heat alone: a black body as warm as what falls there makes it, against a white ground in that light. Shore at 1393 K, so rSea.w tells the
// heat of every place; no skin forms on it above some 1650 K. The star is counted as one of 5500 K.
float baked(vec3 up){ return rSea.w<=0.||rSea.w>1.?0.:1393.*pow(max(dot(up,rSea.xyz),1e-3)/rSea.w,.25); }
vec3 blaze(float k){ return airSunAt(rFine.z,1.)*.3183*exp(vec3(-23587.,-26160.,-30942.)*(1./k-1./5500.))*pow(5500./1393.,4.)*rSea.w; }
// The ground at p: the melt on it, with its share of the pixel, else what the melt throws on the rock.
vec4 molten(vec3 p,vec3 d,vec3 n,float t,out float share){ share=0.; float time=rSun.w, foot=t*rFine.x/max(-dot(n,d),.18); vec2 q; int i=ringOf(p,foot*.7,q);
  // Farther than the maps reach, and at the rim of the widest, where cells hang over the side of the ball, a sea is known from its shore alone, without its bays.
  if(i==6&&rSea.w<=1.&&dot(q,q)>.94) i=-1;
  if(i<0){ if(rSea.w>1.) return vec4(0.); vec3 o=normalize(p+rUp.xyz*(rFine.z+rUp.w)); float w=max(foot/rFine.z,.012), k=baked(o); share=rSea.w<=-1.?1.:smoothstep(-w,w,dot(o,rSea.xyz)-rSea.w); vec3 C=heat(1360.)*.24; if(k>1400.){ vec3 B=blaze(k); C=mix(max(C,B),B,smoothstep(1450.,1750.,k)); } return vec4(C*share,share); }
  vec4 m=mapAt(i,q,0.), l=mapAt(i,q,1.); float cell=rMap[i].x/128., e=(m.r-.5)*cell*16., wide=l.b*cell*8., h=over(p), level=(l.g*255.-128.)*rMap[i].z+rMap[i].y, mu=dot(normalize(p+rUp.xyz*(rFine.z+rUp.w)),rSun.xyz);
  vec2 a=vec2(dot(p,rOwnE.xyz)+rOwnE.w,dot(p,rOwnN.xyz)+rOwnN.w), w=m.ba*2.-1.; w/=max(length(w),.05);
  float f2=max(foot,cell*.25), rag=(fine(a/7.,201u)-.5)*3.2*smoothstep(4.,1.,foot)+(fine(a/1.7,202u)-.5)*1.1*smoothstep(1.,.2,foot); e+=rag;
  share=clamp((e+f2*.5)/f2,0.,1.)*min(1.,2.*wide/max(foot,cell)); if(cell<200.&&h>level+5.+cell*.6+max(l.r*60.,0.)) share=0.;
  // Light of the melt on the rock: strongest low over it and on faces that look at it.
  vec3 rock=clamp(texture(tex2,vUv).rgb,0.,.6); vec2 g=vec2(mapAt(i,q+vec2(.02,0.),0.).g-mapAt(i,q-vec2(.02,0.),0.).g,mapAt(i,q+vec2(0.,.02),0.).g-mapAt(i,q-vec2(0.,.02),0.).g); float gl=length(g);
  vec3 to=normalize((rEast[i].xyz*g.x+rNorth[i].xyz*g.y)/max(gl,1e-4)*min(gl*12.,1.)-rUp.xyz*.35), skinc=vec3(.030,.027,.026);
  float lit=m.g*m.g*exp(-max(h-level,0.)/55.)*(.18+1.1*max(dot(n,to),0.))*smoothstep(3e3,3e2,cell); vec4 c=vec4(vec3(1.,.27,.05)*rock*lit*5.,0.); if(share<=0.) return c;
  float mid=clamp(e/max(wide*.55,4.),0.,1.), fall=smoothstep(.12,.7,l.r), run=mix(1.6,7.,mid)+fall*16.; vec2 at=a-w*max(h-level,-80.)*step(.02,fall); vec3 sum=vec3(0.); float dark=0.;
  for(int k=0;k<2;k++){ float ph=fract(time/11.+.5*float(k)), part=1.-abs(ph*2.-1.); vec2 b=at-w*run*(ph-.5)*11.+float(k)*vec2(173.,91.); float s=skin(b,w,foot,fall);
    float open_=mix(.66,.53,mid)-.11*fall+.055*smoothstep(150.,900.,wide), hot=smoothstep(open_-.04,open_+.09,s), rim=smoothstep(open_-.10,open_-.02,s)*(1.-hot), cr=max(max(seams(b,w,95.,239u,foot),seams(b,w,23.,231u,foot)*.85),seams(b,w,5.5,235u,foot)*.55);
    // Open melt is not even: it has just come up in places, elsewhere a red skin is on it already.
    float K=mix(780.,mix(1190.,1400.,smoothstep(open_+.02,open_+.36,s)),hot); vec3 G=heat(K)*mix(.05,1.,hot)+heat(1130.)*rim*.4+heat(1230.)*(1.-hot)*cr*(.8-.5*fall); sum+=G*part; dark+=part*(1.-hot); }
  if(foot<.35&&dark>.2){ float hh=lavaFine(fract(a/512.)*512.,2.,96u); sum*=.8+.4*hh; }
  vec3 S=airSunAt(rFine.z+h,mu)*smoothstep(-.05,.06,mu)*max(mu,0.)+airSky(mu), C=sum+skinc*S*.3183*dark; if(foot>30.) C=mix(C,heat(1360.)*.24,smoothstep(30.,220.,foot));
  dark*=smoothstep(220.,30.,foot);      // from afar it is one even light
  float k=baked(normalize(p+rUp.xyz*(rFine.z+rUp.w))); if(k>1400.){ vec3 B=blaze(k); float bare=smoothstep(1450.,1750.,k); C=mix(max(C,B*(1.-dark)),B*(1.-.35*dark),bare); }
  return vec4(mix(c.rgb,C,share)+C*share*5.*smoothstep(900.,6000.,foot)*step(1.5,rSea.w),share); }      // from orbit the net of rivers is brighter than it would be, as town lights are; a sea is seen as it is
// From orbit the edge of a sea is that of a ball, to a pixel: the points of the depth are larger, and the edge would have teeth. How much of the pixel the ball has, 1 well within it; the ball stands in for the depth over all of its rim, where low points of it lie far apart.
float limb(vec3 d,inout float t,inout vec3 n,inout float far,inout float near){ if(rSea.w>1.||rUp.w<rFine.z*.05) return 1.;
  float r=rFine.z+rUp.w, b=dot(d,rUp.xyz)*r, c=rUp.w*(2.*rFine.z+rUp.w), off=length(d*b-rUp.xyz*r), w=sqrt(c)*rFine.x, on=b<0.?clamp((rFine.z-off)/w+.5,0.,1.):0.;
  if(on>0.&&(t>1e29||near>1e29||far>1e29||off>rFine.z*.9)){ t=near=-b-sqrt(max(b*b-c,0.)); far=0.; n=normalize(d*t+rUp.xyz*r); } return on; }
void main(){ vec3 d=lensRay(vUv), n, A, T; float far, near, share=0., along=lensAlong(d), t=meets(d,n,far,near), edge=limb(d,t,n,far,near), end=min(t,9e4); vec4 c=vec4(0.);
  // Ash over the melt, lit from below.
  vec3 ash=vec3(0.); if(rUp.w<2.5e4&&rFine.w>0.&&airy()){ float was=0., sum=0.; for(int i=0;i<10;i++){ float s=end*pow((float(i)+.5)/10.,2.6), next=end*pow((float(i)+1.)/10.,2.6); vec3 p=d*s; float h=over(p); vec2 q; int k=ringOf(p,s*.012+20.,q); float up=k<0?1e4:max(h-(mapAt(k,q,1.).g*255.-128.)*rMap[k].z-rMap[k].y,0.); sum+=(next-was)*glowAt(p,s*.012+20.)*exp(-up/170.)*exp(-s/2.2e4); was=next; } ash=vec3(1.,.30,.07)*sum*7.5e-5*rFine.w; }
  if(t<1e29){ c=molten(d*t,d,n,t,share); if(far>0.&&share<=0.){ vec4 b=molten(d*far,d,n,far,share); if(share>0.){ c=mix(c,b,gFar); if(gFar>.5) t=far; } } c*=edge; }      // at the depth of the near place all the same: else the ash is missing there, black strokes along every bank
  if(c.a<.002&&max(c.r,ash.r)<.0004) discard; if(t<1e29){ airThrough(d,t,A,T); gl_FragDepth=lensDepth(near*(1.-4e-3)-.01,along); } else { A=vec3(0.); T=vec3(1.); gl_FragDepth=lensDepth(1e12,along); } vec3 L=c.rgb*T+A*c.a+ash; o=vec4(rtsEncodeScene(L),c.a); }
)";
};

} // namespace genesis::world
