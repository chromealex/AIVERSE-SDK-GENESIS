#pragma once
// A layer of the world viewer: steam and smoke that rise from open lava wherever it lies (planet/Fumes.h says how much, by the air of the place).
//
//   where    over the lakes and flows of the volcano at hand (Eruptions::lava()) and over the rivers and seas of melt (Melts::field()): the same maps the lava is
//            drawn from, so a puff stands on its lava, whoever draws the skin
//   steam    white, where there is water: a wet climate, rain, snow, a flow that comes to the sea
//   smoke    thin and bluish over every melt; the wind lays both over
//   light    of the star and the sky; from below the red of the melt, which is most of it at night
//   cost     one march at two fifths of the resolution within 5 km (a phone: a quarter, 2.5 km); none where there is no air, no lava, or the card is behind: effort()
//
// Airless bodies get nothing: the lakes of Io (Plumes.h) stay clear, its gas flies apart. Lava under water has its own smoke in Vents.h.
#include "../planet/Fumes.h"
#include "Eruptions.h"
#include "Melts.h"

namespace genesis::world {

struct FumesQuality { double scale=.4, reach=5000; int steps=40; static FumesQuality phone() { return {.25,2500,22}; } };

class LavaFumes final : public Layer {
public:
    struct Hooks {
        std::function<const Air*(int)> air;
        std::function<planet::FumesAir(int)> place;     // the air where the eye is
        const Eruptions* fires=nullptr; const Melts* melts=nullptr;
    };
    explicit LavaFumes(Hooks h, FumesQuality q={}) : hooks_(std::move(h)), quality_(q) {}
    const char* name() const override { return "fumes"; }
    int host() const override { return body_; }
    void instant(bool on) { instant_=on; }
    /// Share of the work a slow card is asked for, as of the clouds (Tempo::effort()): fewer steps, below half nothing at all.
    void effort(double k) { effort_=k; }
    bool drawn() const { return drawn_; }
    const planet::Fumes& now() const { return now_; }
    const std::string& error() const { return error_; }

    bool init(gfx::Device& dev) override {
        const std::string hooks="uniform highp sampler3D tex0; uniform highp sampler2D tex1,tex2,tex3;\n"+airGlsl(4)+kBlock+"#define PUFF "+std::to_string(kPuff)+"\n"+kFumes; ok_=noise_.init(dev,64) && march_.init(dev,hooks,3+CloudAir::kTextures,true);
        Program::Desc d{std::string(kPlaceGlsl)+kLensBlock+kLensGlsl+VolumePass::kAtGlsl+airGlsl(3)+kPut,3+CloudAir::kTextures,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true}; d.behind=d.scene=true;
        ok_=ok_ && place_.init(dev,"fumes of lava",d); if (!ok_) error_="fumes: "+noise_.error()+march_.error()+place_.error(); return ok_;
    }
    void prepare(gfx::Device& dev, const Frame& f) override {
        const auto lava=hooks_.fires ? hooks_.fires->lava(f.body) : Eruptions::Lava{}; const auto field=hooks_.melts ? hooks_.melts->field(f.body) : Melts::Field{};
        const bool fire=lava.fire && lava.away<quality_.reach+std::max(lava.fire->runs,lava.fire->mouth), melt=field.heads && f.altitude<quality_.reach;
        if (!ok_ || (!fire && !melt) || effort_<.5) { if (f.body==body_) { drawn_=false; body_=-1; } return; }
        drawn_=false; if (f.body!=body_) { body_=f.body; fresh_=true; }
        const Air* air=hooks_.air(body_); now_=planet::Fumes::of(hooks_.place(body_)); if (!air || !air->sheets || !air->airy || !now_.any()) { fresh_=true; return; }
        if (!noise_.step(dev,instant_ ? 1<<20 : 6) || !march_.ready(dev) || !place_.ready(dev)) return;
        // One wind for a volcano, its plume and what lies round it.
        const Vec up=planet::normalize(f.eye), sun=planet::normalize(f.toBodyAxis(f.sun)); const auto turn=[](double v) { return float(v-std::floor(v)); }; const double H=now_.tall; Block u{};
        u.eye=pack(f.eye,H); u.up=pack(up,planet::length(f.eye)-f.radius); u.sun=pack(sun,f.radius); u.gas={float(now_.steam),float(now_.smoke),float(now_.shore),float(now_.rain)};
        { const double go=f.seconds*now_.rise/(H*kPuff); u.drift={turn(go*now_.lean*kEast),turn(go*now_.lean*kNorth),turn(go),0}; }
        u.time={0,turn(f.seconds/420),float(now_.lean),float(quality_.reach)}; double low=1e30, high=-1e30;      // turns of the noise, whole at every wrap: no leap
        if (fire) {
            const auto& q=*lava.fire; const Vec to=f.eye-lava.seat.up*(f.radius+lava.level); const bool laid=lava.map.valid();
            u.fEast=pack(lava.seat.east,q.lake); u.fNorth=pack(lava.seat.north,q.mouth); u.fAt={float(planet::dot(to,lava.seat.east)),float(planet::dot(to,lava.seat.north)),float(planet::dot(to,lava.seat.up)),1};
            u.fMap={lava.frame.x,lava.frame.y,lava.frame.half,laid ? 1.f : 0.f}; u.fHigh={float(lava.frame.low-lava.level),lava.frame.rise*255,float(std::max(lava.frame.sea-lava.level,-1e8)),0}; u.fVent={q.east,q.north,float(lava.vent),q.spatter};
            low=lava.level; high=lava.level; if (laid) low=std::min<double>(low,lava.frame.low), high=std::max<double>(high,lava.frame.low+lava.frame.rise*255);
        }
        if (melt) {
            u.mEast=pack(field.east,planet::dot(f.eye,field.east)); u.mNorth=pack(field.north,planet::dot(f.eye,field.north));
            for (int i=0;i<kRings;++i) { const auto& m=field.heads[i]; const Vec at{m.x,m.y,m.z}, e=planet::normalize(std::fabs(at.y)>.9999 ? Vec{0,0,1} : planet::cross({0,1,0},at)), n=planet::cross(at,e); u.east[i]=pack(e,planet::dot(f.eye,e)); u.north[i]=pack(n,planet::dot(f.eye,n)); u.map[i]={m.half,float(m.level),m.rise,field.there[i] ? 1.f : 0.f};
                if (field.there[i] && i<3) high=std::max(high,field.top[i]); }
            low=-1e6;
        }
        u.band={float(low-u.up.w-H),float(high-u.up.w+H*kTop),melt ? 1.f : 0.f,0};
        const Lens lens=Lens::of(f); VolumePass::Shot s; s.lens=lens; s.move=fresh_ ? Vec{} : f.eye-was_; s.reset=fresh_ || planet::length(s.move)>std::max(f.altitude,30.)*.6; s.width=std::max(2,int(f.width*quality_.scale)); s.height=std::max(2,int(f.height*quality_.scale)); s.steps=std::max(10,int(quality_.steps*std::min(effort_,1.))); s.most=.88f;
        for (int i=instant_ ? 12 : 1;i>0;--i) { drawn_=march_.draw(dev,noise_,s,[&] { dev.setTexture(1,f.groundDepth); dev.setTexture(2,lava.map.valid() ? lava.map : f.groundSheet); dev.setTexture(3,melt ? field.maps : f.groundSheet); air->bind(dev,4); dev.setUniforms(1,&u,sizeof u); }); s.move={}; s.reset=false; }
        was_=f.eye; fresh_=false;
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        if (!drawn_ || f.body!=body_) return; const Air* air=hooks_.air(body_); if (!air || !air->sheets) return;
        const Lens l=Lens::of(f); const auto turned=[&](Vec v) { const auto q=f.toSceneAxis(v); return float4{q.x,q.y,q.z,0}; };
        struct { float lens[4]; float4 x, y, z; float clip[4]; } v{}; std::copy(l.wide,l.wide+4,v.lens); std::copy(l.clip,l.clip+4,v.clip); v.x=turned(l.x); v.y=turned(l.y); v.z=turned(l.z);
        place_.use(dev); dev.setTexture(0,march_.color()); dev.setTexture(1,march_.far()); dev.setTexture(2,f.groundDepth); air->bind(dev,3); dev.setUniforms(0,&v,sizeof v); dev.draw(3);
    }
    void rest(gfx::Device&, int body) override { if (body==body_) { body_=-1; drawn_=false; fresh_=true; } }
    void shutdown(gfx::Device& dev) override { noise_.shutdown(dev); march_.shutdown(dev); place_.shutdown(dev); ok_=drawn_=false; body_=-1; }

private:
    static constexpr int kRings=planet::MeltMap::kRings; static constexpr double kTop=2.6, kPuff=1.1, kEast=.912, kNorth=.410;      // no puff is higher; size of the noise they are cut from; both in heights. The wind, as of the plume in Eruptions.h
    struct Block { float4 eye, up, sun, gas, time, drift, band, fEast, fNorth, fAt, fMap, fHigh, fVent, mEast, mNorth, east[kRings], north[kRings], map[kRings]; };
    static_assert(sizeof(Block)==(15+3*kRings)*16 && kRings==7);
    Hooks hooks_; FumesQuality quality_; bool instant_=false, ok_=false, drawn_=false, fresh_=true; int body_=-1; double effort_=1; planet::Fumes now_; Noise noise_; VolumePass march_; Program place_; Vec was_{}; std::string error_;

    // Axes of the body, metres from the eye. gEye.w: height of a puff; gUp.w: the eye over the radius; gSun.w: the radius; gGas: steam, smoke, steam at the sea, rain; gTime: how far the
    // columns have changed, in turns of the noise, the lean, how far one sees them; gDrift: how far the puffs have gone east, north and up, in the same turns; gBand: lowest and highest from the eye, is there a field of melt. fAt: the eye from the lake,
    // east, north, up; fMap, fVent, fEast.w, fNorth.w as in Eruptions.h; fHigh: lowest ground of the map from the lake, span of its heights, the sea. mEast, mNorth, rEast..: as in Melts.h.
    static constexpr const char* kBlock="layout(std140) uniform U1 { vec4 gEye,gUp,gSun,gGas,gTime,gDrift,gBand,fEast,fNorth,fAt,fMap,fHigh,fVent,mEast,mNorth,rEast[7],rNorth[7],rMap[7]; };\n";
    static constexpr const char* kLensBlock="layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip; };\nin vec2 vUv;\n";
    static constexpr const char* kFumes=R"(
float volumeEnd(vec2 uv,vec3 d){ vec2 n=vec2(textureSize(tex1,0)); float h=1.-texelFetch(tex1,clamp(ivec2(uv*n),ivec2(0),ivec2(n)-1),0).r; return lensFar(h,lensAlong(d)); }
bool volumeSpan(vec3 d,float end,out vec2 s){ float u=dot(d,gUp.xyz); u=abs(u)<1e-4?1e-4:u; vec2 z=gBand.xy/u; s=vec2(max(min(z.x,z.y),.3),min(max(z.x,z.y),min(end,gTime.w))); if(gBand.z<.5){
    // One volcano: a round tower that holds its lake and its flow.
    vec2 a=vec2(dot(d,fEast.xyz),dot(d,fNorth.xyz)), b=fMap.xy*fMap.w-fAt.xy; float r=max(fMap.z*1.42,length(fMap.xy)+fEast.w)*fMap.w+fEast.w*1.3+gEye.w*3.,  A=max(dot(a,a),1e-7), B=dot(a,b), D=B*B-A*(dot(b,b)-r*r); if(D<=0.) return false; D=sqrt(D); s=vec2(max(s.x,(B-D)/A),min(s.y,(B+D)/A)); }
  return s.y>s.x; }

// What the lava under a place gives: smoke, steam, steam of a shore, light. Then the height over it and where on the planet it is, metres.
struct Source { vec4 gives; vec3 at; vec2 here; };      // at: the place on the lava it came from and the height; here: where it is now
vec2 lean(float h){ return vec2(.912,.410)*gTime.z*max(h,0.); }
float round_(vec2 p,float r){ return smoothstep(r*1.2,r*.75,length(p)); }
vec4 lower(vec2 p){ vec2 u=clamp((p-fMap.xy)/fMap.z*.5+.5,vec2(0.),vec2(1.)); return textureLod(tex2,vec2(u.x,.5+clamp(u.y*.5,.0016,.4984)),0.); }
vec4 upper(vec2 p){ vec2 u=(p-fMap.xy)/fMap.z*.5+.5; vec2 e=min(u,1.-u); return min(e.x,e.y)<.004?vec4(0.):textureLod(tex2,vec2(u.x,min(u.y*.5,.4984)),0.); }
float ground(vec2 p){ return length(p)<fNorth.w&&fEast.w>0.?0.:fMap.w>0.?fHigh.x+lower(p).b*fHigh.y:0.; }
Source ofFire(vec3 p){ Source s; vec3 q=fAt.xyz+vec3(dot(p,fEast.xyz),dot(p,fNorth.xyz),dot(p,cross(fEast.xyz,fNorth.xyz))); q.z+=dot(q.xy,q.xy)*.5/gSun.w; float h=q.z-ground(q.xy); vec2 b=q.xy-lean(h); h=q.z-ground(b); s.at=vec3(b,h); s.here=q.xy; s.gives=vec4(0.); if(h<0.) return s;
  if(fEast.w>0.) s.gives=vec4(.85,.8,0.,1.)*round_(b,fEast.w);
  if(fVent.w>0.) s.gives=max(s.gives,vec4(1.,.8,0.,1.)*round_(b-fVent.xy,fVent.w*1.6));
  if(fMap.w>0.){ vec4 m=upper(b); if(m.r+m.a>.02){ vec4 l=lower(b); float lies=smoothstep(.30,.60,m.r), hot=smoothstep(.10,.75,m.a), dry=smoothstep(.1,.8,fHigh.x+l.b*fHigh.y-fHigh.z);      // what has run under the sea gives nothing but its shore
      s.gives=max(s.gives,vec4(hot*(.35+.65*lies),max(hot,lies*(.22+.6*gGas.w)),0.,hot*lies)*dry); s.gives.z=max(s.gives.z,smoothstep(.05,.6,l.a)); } }
  return s; }
int ringOf(vec3 p,float foot,out vec2 q){ for(int i=0;i<7;i++){ q=vec2(dot(p,rEast[i].xyz)+rEast[i].w,dot(p,rNorth[i].xyz)+rNorth[i].w)/rMap[i].x; if(rMap[i].w>.5&&max(abs(q.x),abs(q.y))<.985&&(i==6||rMap[i].x/128.>foot*.35)) return i; } return -1; }
vec4 mapAt(int i,vec2 q,float low){ vec2 u=clamp(q*.5+.5,vec2(.5/256.),vec2(1.-.5/256.)); return textureLod(tex3,vec2((u.x+float(i))/7.,(u.y+low)*.5),0.); }
float over(vec3 p){ float a=dot(p,gUp.xyz), s=max(dot(p,p)-a*a,0.), r=gSun.w+gUp.w+a; return gUp.w+a+s/(r+sqrt(r*r+s)); }
Source ofMelt(vec3 p,float foot){ Source s; s.gives=vec4(0.); s.at=vec3(0.,0.,-1.); s.here=vec2(dot(p,mEast.xyz)+mEast.w,dot(p,mNorth.xyz)+mNorth.w); vec2 q; int i=ringOf(p,foot,q); if(i<0) return s; vec4 l=mapAt(i,q,1.); float h=over(p)-(l.g*255.-128.)*rMap[i].z-rMap[i].y; vec2 w=lean(clamp(h,0.,gEye.w*3.));
  vec3 e=normalize(cross(vec3(0.,1.,0.),gUp.xyz)); vec3 b=p-e*w.x-cross(gUp.xyz,e)*w.y; i=ringOf(b,foot,q); if(i<0) return s; vec4 m=mapAt(i,q,0.); s.at=vec3(dot(b,mEast.xyz)+mEast.w,dot(b,mNorth.xyz)+mNorth.w,h); float g=m.g*m.g, on=smoothstep(.12,.7,g); s.gives=vec4(on*(.5+.8*l.r),on,0.,on); return s; }

// Puffs: separate columns, each with a height of its own, that boil as they go up. at.xy keeps to the planet, so nothing slides under the wind.
float puffs(vec3 at,vec2 here,float strong,float foot){ float H=gEye.w, k0=at.z/H; if(k0<=0.||k0>2.6) return 0.; float c=textureLod(tex0,vec3(at.xy/(H*7.3),gTime.y),0.).a, c2=textureLod(tex0,vec3(at.yx/(H*2.9)+.37,gTime.y*2.),0.).a, patch_=smoothstep(.43,.66,c*.55+c2*.45+.12*strong), top=.35+(1.+.7*strong)*patch_, k=k0/top; if(k>1.45) return 0.;
  vec3 s=vec3(here,at.z)/(H*PUFF); float lod=max(0.,log2(foot/H*58.)), n=textureLod(tex0,s-gDrift.xyz,lod).a-.5, w=textureLod(tex0,s*2.-gDrift.xyz*2.+.3,lod+1.).g-.5, b=textureLod(tex0,s*5.+vec3(.4,.1,0.)-gDrift.xyz*5.,lod+2.3).g-.5;
  return (.07+.16*strong+.8*patch_)*smoothstep(-.10,.24,n*.75+w*.60+b*.28+.13-.40*k)*exp(-1.0*k)*smoothstep(1.45,.9,k)*smoothstep(0.,.05,k0); }
vec4 gGives=vec4(0.); float gHigh=0.;
vec2 thick(vec4 g){ return vec2(max(g.y*gGas.x,g.z*gGas.z)*.10,g.x*gGas.y*.042)*50./gEye.w; }      // steam, smoke: loss of light in a metre inside a puff
float matter(vec3 p,float foot,out float white){ white=0.; Source s; s.gives=vec4(0.); if(fAt.w>0.) s=ofFire(p); if(gBand.z>.5){ Source m=ofMelt(p,foot); if(m.gives.w+m.gives.x>s.gives.w+s.gives.x) s=m; } gGives=s.gives; gHigh=s.at.z; vec2 a=thick(s.gives); float sum=a.x+a.y; if(sum<1e-6) return 0.; white=a.x/sum;
  float r=length(p); return sum*puffs(s.at,s.here,max(s.gives.z,gGas.w*.5),foot)*smoothstep(gTime.w,gTime.w*.55,r)*smoothstep(1.,14.,r); }
float volumeStep(vec3 p,float t,float foot,float last){ float H=gEye.w, h=H*.09+t*.014; return last>1e-9?min(h,max(.45/last,foot*.5)):h*1.7; }
vec4 volumeMatter(vec3 p,float foot){ float w, D=matter(p,foot,w); return D>1e-7?vec4(mix(vec3(.60,.65,.72),vec3(.95,.955,.96),w),D):vec4(0.); }
vec3 volumeLight(vec3 p,vec3 d,vec4 m,float foot){ vec4 g=gGives; float h=max(gHigh,0.), H=gEye.w, w; vec3 c=gEye.xyz+p; float r=length(c), mu=dot(c,gSun.xyz)/r, a=dot(d,gSun.xyz), od=mu>-.12?matter(p+gSun.xyz*H*.3,foot+H*.08,w)*H*.8:0.;
  // The melt lights it from below, the more the lower it hangs; a thick puff keeps that light to its foot.
  vec3 fire=vec3(1.,.29,.055)*g.w*(.62*exp(-h/(H*.42))+.10*exp(-h/(H*1.4)))*mix(1.,.45,clamp(m.a*H*.4,0.,1.)); return airSunAt(max(r,aSize.x+2.),mu)*smoothstep(-.12,-.02,mu)*volumeMany(od,a)*1.6+airSky(mu)*.30*(.5+.5*exp(-od*.7))+fire; }
vec3 volumeGlow(vec3 p,vec4 m){ return vec3(0.); }
)";
    static constexpr const char* kPut=R"(
uniform sampler2D tex0,tex1,tex2; layout(location=0) out vec4 o;
void main(){ vec3 d=lensRay(vUv), L, T; float along=lensAlong(d), t; vec2 n=vec2(textureSize(tex2,0)); float end=lensFar(1.-texelFetch(tex2,clamp(ivec2(vUv*n),ivec2(0),ivec2(n)-1),0).r,along);
  vec4 g=volumeAt(tex0,tex1,vUv,end,t); if(t<=0.||g.a>.997) discard; airThrough(d,t,L,T); gl_FragDepth=lensDepth(t,along); o=vec4(rtsEncodeScene(g.rgb*T+L*(1.-g.a)),1.-g.a); }
)";
};

} // namespace genesis::world
