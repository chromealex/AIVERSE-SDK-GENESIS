#pragma once
// The city of a people as wide as their planet, seen from orbit: what nation::Megacity (src/Megacity.h) counts, drawn over the ground of the scene. Every town is
// the middle of a quarter that turns round it by the way of its craft: plates between rays with melt in the seams, cups of a sunflower with veins of living
// light, a web with sails. From Era::Woven on they are lights in the dark; then they grow, meet at lit gorges and cover the land. Rings stand over the air.
// Everything is counted in the shader from a list of middles: no pictures are loaded. Close to the ground the houses take over and this fades (kLow).
//
//   world.js: view.shell(id, nation.shell, year)     alien/nations.json, shellTold() of NationLand.h
#include "Air.h"
#include "Volume.h"
#include <array>
#include <cstring>
#include <vector>

namespace genesis::world {

class CityShell final : public Layer {
public:
    static constexpr int kHubs=160, kRings=4;
    static constexpr double kLow=1.2e4, kFull=2e4;        // metres over the ground: gone below the first, whole above the second
    /// What the page sends, in its order. to: number of the middle a way leads to, -1: none.
    struct State {
        float craft=0, reachKm=0, built=0, sea=0, grown=0, along=0, night=0, clouds=1, rings=0, hubs=0, craftless=0, spare=0;
        struct Ring { float overKm, wideKm, tilt, node, built, tethers, docks, still; } ring[kRings]{};
        struct Hub { float x, y, z, to; } hub[kHubs]{};
    };
    using Bind=std::function<void(gfx::Device&, int body, int first)>;
    /// maps: of a body that stands at another age (Epoch.h): its heights, 0, and clouds, 2; none: the ground of the scene is there.
    struct Aged { gfx::TextureHandle heights, clouds, noise; float level=0, wet=1, seconds=0; };
    CityShell(bool lean, Bind air, std::function<bool(int, Aged&)> aged) : lean_(lean), air_(std::move(air)), aged_(std::move(aged)) {}
    const char* name() const override { return "city"; }

    bool init(gfx::Device& dev) override {
        const std::string head=std::string(kPlaceGlsl)+kBlock+airGlsl(4)+kLensGlsl, over=head+kCity+kOver; const auto of=[&](std::string f) { Program::Desc d; d.fragment=(lean_ ? "#define LEAN\n" : "")+std::move(f); d.textures=4+CloudAir::kTextures; d.uniforms=3; d.colors={gfx::PixelFormat::RGBA8}; d.blend=gfx::BlendMode::Premultiplied; d.depthTest=true; d.behind=true; d.scene=true; return d; };
        const bool a=over_.init(dev,"city from orbit",of(over)), b=aged_ground_.init(dev,"city from orbit, another age",of("#define AGED\n"+over)), c=rings_.init(dev,"rings of a city",of(head+kCity+kRing)); error_=over_.error()+aged_ground_.error()+rings_.error(); return a && b && c;
    }
    /// n: floats of a State; nothing for this body otherwise.
    void set(int body, const float* p, int n) {
        body_=body; hubs_=0; if (body<0 || !p || n<int(offsetof(State,hub)/4)) { body_=-1; return; } State s; std::memcpy(&s,p,std::min(std::size_t(n)*4,sizeof s)); const int many=std::clamp(int(s.hubs),0,std::min(kHubs,(n-int(offsetof(State,hub)/4))/4));
        bool same=many==count_; for (int i=0;same && i<many;++i) same=s.hub[i].x==now_.hub[i].x && s.hub[i].y==now_.hub[i].y && s.hub[i].z==now_.hub[i].z; now_=s; hubs_=count_=many; if (!same) stale_=true;
    }
    int body() const { return body_; }
    bool shown(const Frame& f) const { return body_>=0 && f.body==body_ && hubs_>0 && f.pixels>12; }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (!shown(f)) return; time_=std::fmod(time_+std::min(double(f.dt),.1),3600.); (void)over_.ready(dev); (void)aged_ground_.ready(dev); (void)rings_.ready(dev); if (stale_) sort(dev);
    }
    /// The city itself, before the clouds.
    void blend(gfx::Device& dev, const Frame& f) override {
        if (!shown(f) || !ids_.valid()) return; const double k=std::clamp((f.altitude-kLow)/(kFull-kLow),0.,1.); if (k<=0) return; Aged a; const bool old=aged_ && aged_(f.body,a); Program& p=old ? aged_ground_ : over_; if (!p.ready(dev)) return;
        Block u=block(f,a); u.more.w=float(k*k*(3-2*k)); p.use(dev); dev.setTexture(0,old ? a.heights : f.groundSheet); dev.setTexture(1,ids_); if (old) { dev.setTexture(2,a.clouds); dev.setTexture(3,a.noise); } else { dev.setTexture(2,ids_); dev.setTexture(3,ids_); } air_(dev,f.body,4); dev.setUniforms(0,&u,sizeof u); dev.draw(3);
    }
    /// Rings and threads, after the clouds and the air: World calls it for the body in view.
    void rings(gfx::Device& dev, const Frame& f) {
        if (!shown(f) || now_.rings<1 || !ids_.valid() || !rings_.ready(dev)) return; Aged a; Block u=block(f,a); u.more.w=1; rings_.use(dev); for (int i=0;i<4;++i) dev.setTexture(i,ids_); air_(dev,f.body,4); dev.setUniforms(0,&u,sizeof u); dev.draw(3);
    }
    void rest(gfx::Device& dev, int body) override { if (body==body_) { drop(dev,ids_); stale_=true; } }
    void shutdown(gfx::Device& dev) override { drop(dev,ids_); for (auto* p:{&over_,&aged_ground_,&rings_}) p->shutdown(dev); }
    const std::string& error() const { return error_; }

private:
    struct Block { float lens[4]; float4 x, y, z; float clip[4]; float4 turn[3]; float4 eye, sun; float4 size, grown, more, old; float4 ringA[kRings], ringN[kRings]; float4 hub[kHubs]; };
    Block block(const Frame& f, const Aged& a) const {
        Block u{}; const Lens l=Lens::of(f); std::copy(l.wide,l.wide+4,u.lens); std::copy(l.clip,l.clip+4,u.clip); const auto turned=[&](Vec v) { const auto q=f.toSceneAxis(v); return float4{q.x,q.y,q.z,0}; }; u.x=turned(l.x); u.y=turned(l.y); u.z=turned(l.z);
        for (int i=0;i<3;++i) u.turn[i]=pack(f.turn[i]); u.eye=pack(f.eye*(1/f.radius),f.radius); u.sun=pack(planet::normalize(f.toBodyAxis(f.sun)),float(2*l.wide[1]/f.height)); const auto& s=now_; int rings=0; float side=0;
        u.size={float(f.radius/1000),s.reachKm,s.built,s.sea}; u.grown={s.grown,s.along,float(time_),s.craft}; u.old={a.level,a.wet,a.seconds,0};
        for (int i=0;i<std::min(int(s.rings),kRings);++i) if (const auto& r=s.ring[i]; r.built>.001f) { u.ringA[rings]={1+r.overKm*1000/float(f.radius),r.wideKm*500/float(f.radius),r.tethers,r.built}; u.ringN[rings]={std::sin(r.tilt)*std::cos(r.node),std::cos(r.tilt),std::sin(r.tilt)*std::sin(r.node),0}; ++rings; } (void)side;
        u.more={s.night,s.clouds,float(rings),1}; for (int i=0;i<hubs_;++i) u.hub[i]={s.hub[i].x,s.hub[i].y,s.hub[i].z,s.hub[i].to}; return u;
    }
    /// For every place the four middles next to it: the shader asks those alone.
    void sort(gfx::Device& dev) {
        const int w=lean_ ? 256 : 512, h=w/2; std::vector<std::uint8_t> at(std::size_t(w*h)*4); std::array<float,kHubs> near{};
        for (int j=0;j<h;++j) { const double la=(.5-(j+.5)/h)*planet::kPi; for (int i=0;i<w;++i) { const double lo=((i+.5)/w-.5)*2*planet::kPi; const float x=float(std::cos(la)*std::cos(lo)), y=float(std::sin(la)), z=float(std::cos(la)*std::sin(lo));
            for (int k=0;k<hubs_;++k) near[std::size_t(k)]=now_.hub[k].x*x+now_.hub[k].y*y+now_.hub[k].z*z; auto* o=&at[std::size_t(j*w+i)*4];
            for (int n=0;n<4;++n) { int best=0; for (int k=1;k<hubs_;++k) if (near[std::size_t(k)]>near[std::size_t(best)]) best=k; o[n]=std::uint8_t(best); if (n+1<hubs_) near[std::size_t(best)]=-2; } } }
        drop(dev,ids_); gfx::TextureDesc d; d.width=w; d.height=h; d.format=gfx::PixelFormat::RGBA8; d.filter=gfx::Filter::Nearest; d.data=at.data(); d.label="city middles"; ids_=dev.createTexture(d); stale_=false;
    }
    bool lean_, stale_=true; Bind air_; std::function<bool(int, Aged&)> aged_; State now_{}; int body_=-1, hubs_=0, count_=-1; double time_=0; gfx::TextureHandle ids_; Program over_, aged_ground_, rings_; std::string error_;

    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { vec4 uLens, uX, uY, uZ, uClip, uTurn[3], cEye, cSun, cSize, cGrown, cMore, cOld, cRingA[4], cRingN[4], uHub[160]; };
#define uKm cSize.x
#define uReach cSize.y
#define uBuilt cSize.z
#define uSeaShare cSize.w
#define uGrown cGrown.x
#define uAlong cGrown.y
#define uTime cGrown.z
#define uCraft int(cGrown.w+.5)
#define uRings int(cMore.z+.5)
in vec2 vUv; layout(location=0) out vec4 o;
uniform highp sampler2D tex0; uniform sampler2D tex1,tex2;
#ifdef AGED
uniform highp sampler3D tex3;
#else
uniform sampler2D tex3;
#endif
vec3 inBody(vec3 v){ return uTurn[0].xyz*v.x+uTurn[1].xyz*v.y+uTurn[2].xyz*v.z; }
)";
    // Lengths in km upon the ground, `px`: km that a pixel covers there. Lattices fade before a pixel can no longer tell their cells apart.
    static constexpr const char* kCity=R"(
const float PI=3.14159265;
float dice1(float n) { return fract(sin(n*127.1)*43758.5453); }
float dice2(vec2 p) { vec3 q=fract(vec3(p.xyx)*.1031); q+=dot(q,q.yzx+33.33); return fract((q.x+q.y)*q.z); }
float told(float cell, float px) { return smoothstep(.75,.22,px/cell); }
float blurred(vec2 p) { vec2 i=floor(p), f=fract(p); f=f*f*(3.-2.*f); return mix(mix(dice2(i),dice2(i+vec2(1,0)),f.x),mix(dice2(i+vec2(0,1)),dice2(i+vec2(1,1)),f.x),f.y); }
// quarters that never sleep and quarters that do
float busy(vec2 p, float seed) { p+=seed*37.; float a=blurred(p/140.), b=blurred(p/46.+9.), c=blurred(p/15.+5.); return .16+3.6*a*b*(.35+c)+1.6*pow(c*b,4.); }
struct City { float cover, high, shine; vec3 tone, glow; float gloss; };
// km from a line of a lattice of period 1 scaled to `cell`
float lineOf(float u, float cell) { return abs(fract(u+.5)-.5)*cell; }
float threadAt(float km, float wide, float px) { float w=max(wide,px*.6); return smoothstep(w,w*.25,km)*min(1.,wide/w*1.5); }

// Poured of the ground: plates and halls between rays and rings, melt that runs in the seams, fins.
void cast_(vec2 p, float r, float seed, float px, inout City c) {
    float a=atan(p.y,p.x)/(2.*PI)+dice1(seed)*.3, lv=max(0.,floor(log2(r/55.+1.))), n=12.*exp2(lv), ring=r/ (26.+10.*lv); vec2 cell=vec2(floor(a*n),floor(ring)); float wide=2.*PI*r/n; vec2 f=vec2(fract(a*n),fract(ring)); float deep=26.+10.*lv;
    float id=dice2(cell+seed*7.), hall=.35+.65*id*id; vec2 e=min(f,1.-f)*vec2(wide,deep); float edge=min(e.x,e.y);
    float body=smoothstep(0.,4.,edge-1.6); c.high=hall*body;
    // smaller blocks upon the plate, three sizes
    float s=9.; vec2 q=vec2(a*n*floor(max(wide/s,1.)),ring*floor(deep/s)); float g=dice2(floor(q)+seed*3.); vec2 k=abs(fract(q)-.5); float in1=smoothstep(.48,.40,max(k.x,k.y)); c.high+=.26*(g-.4)*in1*body*told(9.,px);
    vec2 q2=q*4.; float g2=dice2(floor(q2)+seed); k=abs(fract(q2)-.5); c.high+=.16*(g2-.4)*smoothstep(.48,.38,max(k.x,k.y))*body*told(2.4,px);
    if (id>.72) c.high+=.10*sin(f.y*PI*2.*floor(deep/3.))*body*told(3.,px);
    float main_=lineOf(a*12.,2.*PI*r/12.), way=threadAt(main_,2.6,px)*1.5+threadAt(min(e.x,e.y),.9,px)*(.10+1.1*pow(dice2(cell.yx+3.),2.));
    float win=step(.62,g2)*in1*body*told(2.4,px)+(1.-told(2.4,px))*.42*body*step(.3,id); float lit=dice2(floor(q)*1.7+9.);
    c.glow=vec3(1.,.30,.05)*way*3.2+mix(vec3(1.,.55,.20),vec3(1.,.80,.55),lit)*win*(.12+1.5*step(.45,lit)*g*step(.35,id))*.9; c.tone=mix(vec3(.045,.042,.042),vec3(.16,.125,.105),id*.7+.3*mix(.5,g,told(9.,px))); if (id>.72) c.tone=vec3(.20,.17,.15); float glassy=step(.80,g)*in1*told(9.,px)+.10*(1.-told(9.,px)); c.tone=mix(c.tone,vec3(.46,.44,.40),glassy*.8); c.gloss=.4+2.2*glassy;       // fields of mirrors: what they melt with
}
// Grown: cups and leaves of many tiers that wind out of a heart by the angle of a sunflower, veins of living light.
void grown_(vec2 p, float r, float seed, float px, inout City c) {
    float a=atan(p.y,p.x)/(2.*PI)+dice1(seed), l=log(max(r,4.)/4.); float hue=dice1(seed*3.3+.7); vec3 vein=mix(vec3(.10,1.,.62),vec3(.16,.62,1.),hue), warm=mix(vec3(.75,1.,.35),vec3(1.,.55,.85),hue);
    c.high=0.; c.glow=vec3(0); float rim=0.; float turn=floor(log2(r/110.+1.)); vec2 at=turn<1. ? vec2(21.,13.) : turn<2. ? vec2(34.,21.) : turn<3. ? vec2(55.,34.) : vec2(89.,55.); float size=r*2.*PI/length(at); float amp=.62; float idA=0.;
    for (int i=0;i<3;++i) {      // two families of spirals, crossing at right angles
        float k=length(at)/(2.*PI); vec2 q=vec2(at.x*a+l*at.y/(2.*PI)*1.0,-at.y*a+l*at.x/(2.*PI)*1.0); vec2 f=fract(q)-.5, id=floor(q); float id_=dice2(mod(id,vec2(987.))+seed); if (i==0) idA=id_;
        // a petal: high towards the heart of the rose, its lip turned out
        float out_=(f.x+f.y), side=(f.x-f.y); float shape=1.-smoothstep(.30,.50,max(abs(f.x),abs(f.y))+.06*cos(side*6.)); float lift=(.55+.45*id_)*(1.-.55*(out_+.5))*shape; float v=told(size,px); c.high+=amp*lift*v;
        float gap=(.5-max(abs(f.x),abs(f.y)))*size; float lip=threadAt(abs(gap-.05*size),.012*size+.25,px)*smoothstep(-.35,.45,out_); float rib=threadAt(abs(side)*size,.006*size+.15,px)*shape; 
        float on=.15+1.7*id_*id_*id_; c.glow+=vein*(lip*(i==0 ? 1.5 : .8)+rib*(i==0 ? .7 : .35))*v*on; rim+=lip; c.glow+=warm*threadAt(gap,.010*size+.2,px)*.45*v*(1.7-on)*step(.5,id_); c.glow+=mix(vein,warm,id_)*shape*step(.86,id_)*.55*v;
        at=floor(at*4.23607+.5); size/=4.23607; amp*=.42; }
    float heart=exp(-r*r/(18.*18.)), core=exp(-r/90.); c.high=c.high*(.75+.6*core)+.9*heart; c.glow+=vec3(.75,1.,.90)*heart*1.6+vein*core*.35;
    vec2 w=p/3.2; float g=dice2(floor(w)+seed), n=dice2(floor(w*3.)+seed); c.glow+=mix(vein,warm,step(.6,g))*(step(.80,n)*told(1.1,px)*1.4+.28*(1.-told(1.1,px)))*(.4+g)*.55; c.high+=.05*g*told(3.2,px);
    c.tone=mix(vec3(.10,.19,.17),vec3(.42,.50,.44),smoothstep(.2,1.,c.high)*(.5+.5*idA)); c.tone=mix(c.tone,vec3(.34,.27,.33),.30*step(.88,idA)); c.gloss=.45;
}
// Hung on threads: rays, sagging rounds between them, sails, and the same again within each field.
void spun_(vec2 p, float r, float seed, float px, inout City c) {
    float a=atan(p.y,p.x)/(2.*PI)+dice1(seed)*.4; float lv=max(0.,floor(log2(r/120.+1.))), n=16.*exp2(lv); float f=fract(a*n)-.5, sector=floor(a*n); float step_=46.; float wide=2.*PI*r/n; float u=(r+wide*.20*(1.-4.*f*f)*-1.)/step_; float band=floor(u), v=fract(u);
    float id=dice2(vec2(sector,band)+seed*5.); float ray=(.5-abs(f))*wide, round_=min(v,1.-v)*step_; vec2 q=vec2(f+.5,v);
    float up=(.5-abs(f)); float sail=smoothstep(.25,.6,id); float belly=4.*q.x*(1.-q.x)*4.*q.y*(1.-q.y); c.high=.35*sail*belly+.55*threadAt(ray,2.4,max(px,1.))+.3*threadAt(round_,1.6,max(px,1.));
    vec2 s=q*6.; vec2 sf=abs(fract(s)-.5); vec2 cell=vec2(wide,step_)/6.; float fine=min((.5-sf.x)*cell.x,(.5-sf.y)*cell.y); float vis=told(6.,px); float sid=dice2(floor(s)+vec2(sector,band)*6.); c.high+=.14*(sid-.3)*vis*smoothstep(0.,1.2,fine);
    float knot=smoothstep(max(3.,px*1.1),0.,length(vec2(ray,round_)))*min(1.,5./px)*(.35+.65*step(.6,id)); 
    c.glow=vec3(.70,.66,1.)*(threadAt(ray,1.2,px)*1.1+threadAt(round_,.8,px)*.65)*(.3+1.2*id*id)+vec3(1.,.78,.52)*sail*belly*.35*step(.55,dice1(id*17.))+vec3(1.,.86,.62)*knot*2.6+vec3(.75,.70,1.)*threadAt(fine,.25,px)*.25*vis; float n2=dice2(floor(s*4.)+seed+vec2(sector,band)*24.); c.glow+=mix(vec3(1.,.84,.6),vec3(.62,.72,1.),sid)*(step(.80,n2)*told(1.6,px)*1.3+.26*(1.-told(1.6,px)))*(.25+sid)*(.35+.65*(1.-sail))*.8;
    c.tone=mix(vec3(.17,.17,.19),mix(vec3(.62,.60,.58),vec3(.55,.50,.66),dice1(id*91.)),sail)*(.85+.25*belly); c.gloss=.3;
}
// Laid in straight streets: quarters turned a little against each other, blocks in blocks between avenues, towers in clumps, domes.
void laid_(vec2 p, float r, float seed, float px, inout City c) {
    vec2 far=floor(p/180.+.5); float t0=(dice2(far+seed)-.5)*.9; vec2 q=mat2(cos(t0),-sin(t0),sin(t0),cos(t0))*p; float mid=1e3, way=0.; c.high=0.; float lit=0., cell=52., amp=.42, id=.5; vec2 at=q;
    for(int i=0;i<4;++i){      // the same street plan at four sizes, each block cut its own way
        vec2 g=at/cell, k=floor(g), f=fract(g); float h=dice2(k+seed*3.+float(i)*17.), cut=.35+.3*h; vec2 size=vec2(cell); if(h>.5){ float left=step(f.x,cut); size.x*=mix(1.-cut,cut,left); f.x=mix((f.x-cut)/(1.-cut),f.x/cut,left); k.x+=left*.37; } else { float left=step(f.y,cut); size.y*=mix(1.-cut,cut,left); f.y=mix((f.y-cut)/(1.-cut),f.y/cut,left); k.y+=left*.37; }
        vec2 e=min(f,1.-f)*size; float edge=min(e.x,e.y), v=told(cell*.4,px); id=dice2(k*1.7+seed+float(i)); c.high+=amp*(.35+.65*id)*smoothstep(0.,cell*.06,edge)*v; way+=threadAt(edge,cell*.022,px)*(i==0?1.5:i==1?.75:.30)*(.35+.9*dice2(k.yx+5.)); if(i>0) lit+=smoothstep(0.,cell*.08,edge)*id*id*.45*mix(.45,1.,v); at+=vec2(37.3,11.9)*id; cell*=.27; amp*=.55; }
    float crowd=smoothstep(.52,.80,blurred(p/38.+seed)); vec2 w=q/1.7; float n=dice2(floor(w)+seed), top=step(.80-.35*crowd,n); c.high+=.55*crowd*top*told(1.7,px)+.16*crowd;
    float spark=step(.62,dice2(floor(q/.8)+seed))*told(.8,px)*1.9+.55*(1.-told(.8,px)); c.glow=vec3(1.,.70,.40)*way*1.5+mix(vec3(1.,.72,.42),vec3(.86,.92,1.),step(.66,id)*.8)*(lit*.75+crowd*.9*mix(.5,n,told(1.7,px)))*spark; c.tone=mix(vec3(.13,.125,.12),vec3(.30,.275,.24),clamp(c.high,0.,1.))*(.85+.3*id); c.gloss=.3;
}
// One place of the city. land: 1 on dry ground, 0 on the sea; shore: 0..1 how near the land is there.
City cityAt(vec3 d, float land, float shore, float px) {
    City c; c.cover=0.; c.high=0.; c.shine=0.; c.tone=vec3(.1); c.glow=vec3(0); c.gloss=.3; vec2 uv=vec2(atan(d.z,d.x)/(2.*PI)+.5,acos(clamp(d.y,-1.,1.))/PI); ivec2 sz=textureSize(tex1,0); vec4 ids=texelFetch(tex1,ivec2(min(uv*vec2(sz),vec2(sz)-1.)),0)*255.;
    int one=-1; float a=9., b=9.; vec3 hub=vec3(0); float along=0.;
    for (int i=0;i<4;++i) { int k=int(ids[i]+.5); vec3 q=uHub[k].xyz; float s=length(q-d); if (s<a) { b=a; a=s; one=k; hub=q; } else if (s<b) b=s;
        if (uAlong>0.) { int t=int(uHub[k].w); if (t>=0) { vec3 e=uHub[t].xyz, m=normalize(cross(q,e)); float off=abs(dot(d,m))*uKm; vec3 x=normalize(d-m*dot(d,m)); float in_=step(dot(q,e),min(dot(x,q),dot(x,e))); float wob=1.; along=max(along,in_*(threadAt(off,1.3,px)+.35*uAlong*smoothstep(14.*uAlong+px,0.,off))); } } }
    float seam=1e6; for (int i=0;i<4;++i) { vec3 q=uHub[int(ids[i]+.5)].xyz; float apart=length(q-hub), e=length(q-d); if (apart*uKm>160.) seam=min(seam,(e*e-a*a)/(2.*apart)*uKm); }      // km to the line half way to the next town; two side by side are one middle
    if(uReach<px*2.5&&uBuilt<=0.){ float w=max(uReach,px*.75), g=exp(-a*uKm*a*uKm/(w*w))*land*min(1.,.35+uReach/w); vec3 lamp=uCraft==3?vec3(1.,.74,.44):uCraft==0?vec3(1.,.52,.18):uCraft==2?vec3(.95,.88,1.):vec3(.35,1.,.72); c.glow=lamp*(g*1.7+along*.5); c.cover=max(g*.8*smoothstep(1.5,12.,uReach),along*.3); c.tone=uCraft==2?vec3(.45):vec3(.12); return c; }
    float ragged=1.+.16*(sin(d.x*61.+3.*sin(d.y*47.))+sin(d.z*83.+2.*sin(d.x*71.))*.6), r=a*uKm; float edge=smoothstep(uReach*1.08,uReach*.92,r*ragged); if (uBuilt>.9) edge=1.;
    edge*=mix(clamp(uSeaShare*10.,0.,1.)*smoothstep(.55,.8,shore),1.,land); vec3 E=normalize(vec3(hub.z,0.,-hub.x)+vec3(1e-6)), N=cross(hub,E); vec3 v=d-hub; vec2 p=vec2(dot(v,E),dot(v,N))*uKm; float seed=float(one)+1.;
    if (edge>0.) { if (uCraft==0) cast_(p,r,seed,px,c); else if (uCraft==3) laid_(p,r,seed,px,c); else if (uCraft==2) spun_(p,r,seed,px,c); else grown_(p,r,seed,px,c); c.glow*=busy(p,seed);
        // Where two towns meet a gorge is left for the great ways, lit from below.
        float g=smoothstep(9.,2.5,seam); c.high*=1.-g; c.glow=mix(c.glow,(uCraft==3 ? vec3(1.,.74,.46) : uCraft==0 ? vec3(1.,.42,.10) : uCraft==2 ? vec3(1.,.9,.72) : vec3(.55,1.,.85))*1.7,g*.85); float core=exp(-r/(60.+.15*uReach)); c.high*=.55+.75*core; c.glow*=.45+1.3*core; }
    c.cover=edge; c.glow*=edge; vec3 lane=uCraft==3 ? vec3(1.,.76,.48) : uCraft==0 ? vec3(1.,.45,.14) : uCraft==2 ? vec3(.9,.85,1.) : vec3(.3,1.,.75); c.glow+=lane*along*(1.-edge)*1.3; c.cover=max(c.cover,along*.6*(1.-edge)); return c;
}
)";
    static constexpr const char* kOver=R"(
vec2 ballOf(vec3 e,vec3 r,float R){ float b=dot(e,r), c=dot(e,e)-R*R, D=b*b-c; if(D<0.) return vec2(1e9); D=sqrt(D); return vec2(-b-D,-b+D); }
float ringShade(vec3 p){ float s=1.; for(int i=0;i<uRings;i++){ float t=-dot(p,cRingN[i].xyz)/dot(cSun.xyz,cRingN[i].xyz); if(t>0.) s*=1.-.5*cRingA[i].w*smoothstep(cRingA[i].y,cRingA[i].y*.4,abs(length(p+cSun.xyz*t)-cRingA[i].x)); } return s; }
#ifdef AGED
// The clouds of Epoch.h, as they stand there.
float ns(vec3 p){ vec3 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return textureLod(tex3,(i+f+.5)/64.,0.).r; }
float fbm(vec3 p,int n){ float s=0.,a=.5,w=0.; for(int i=0;i<n;i++){ s+=a*ns(p); w+=a; a*=.52; p=p*2.03+vec3(17.1,3.7,9.2); } return s/w; }
vec2 uvOf(vec3 n){ return vec2(atan(-n.z,n.x)/(2.*PI)+.5,acos(clamp(n.y,-1.,1.))/PI); }
vec4 mapAt(sampler2D t,vec2 u){ float e=.5/float(textureSize(t,0).y); return textureLod(t,vec2(u.x,clamp(u.y,e,1.-e)),0.); }
float veil(vec3 n){ float a=cOld.z*.012, c=cos(a), s=sin(a); vec3 m=vec3(c*n.x+s*n.z,n.y,-s*n.x+c*n.z); float k=mapAt(tex2,uvOf(m)+(vec2(ns(n*11.),ns(n*11.+7.))-.5)*.012).r; vec3 w=m*7.+2.2*vec3(fbm(m*4.+cOld.z*.01,3),fbm(m*4.+9.,3),fbm(m*4.-cOld.z*.008,3)); float f=fbm(w*2.2,5); return smoothstep(.30,.95,k*.92+(f-.5)*1.9*smoothstep(.02,.35,k)); }
float highAt(vec3 n){ return mapAt(tex0,uvOf(n)).r-cOld.x+(1.-cOld.y)*9000.; }
#endif
void main(){
  vec3 r0=lensRay(vUv), r=inBody(r0); vec2 g=ballOf(cEye.xyz,r,1.); if(g.x>1e8||g.x<=0.) discard; float along=lensAlong(r0), t=g.x*cEye.w; vec3 d=normalize(cEye.xyz+r*g.x);
#ifdef AGED
  float high=highAt(d);
#else
  float high=textureLod(tex0,vUv,0.).a; if(high>59000.) discard;
#endif
  float land=smoothstep(-20.,20.,high), shore=clamp(1.+high/1250.,0.,1.), px=g.x*cSun.w*uKm/max(abs(dot(d,r)),.12);
  City c=cityAt(d,land,shore,px); if(c.cover<.002&&dot(c.glow,vec3(1.))<.002) discard;
  vec3 E=normalize(vec3(d.z,0.,-d.x)+1e-6), N=cross(d,E), nor=d; float mu=dot(d,cSun.xyz);
#ifdef LEAN
  { float dx=dFdx(c.high*c.cover), dy=dFdy(c.high*c.cover), k=5.5/(px*max(abs(dot(d,r)),.12)); vec3 X=inBody(uX.xyz), Y=inBody(uY.xyz); vec3 q=X*dx+Y*dy; nor=normalize(d-(q-d*dot(q,d))*k); }
#else
  if(mu>-.12){ float st=max(px*.9,.5)/uKm; City a=cityAt(normalize(d+E*st),land,shore,px), b=cityAt(normalize(d+N*st),land,shore,px); float h=c.high*c.cover; nor=normalize(d-(E*(a.high*a.cover-h)+N*(b.high*b.cover-h))*(5.5/(st*uKm))); }
#endif
  float day=smoothstep(-.10,.22,mu), cl=0.;
#ifdef AGED
  cl=clamp(veil(d)*1.6,0.,.96)*cMore.y;
#endif
  vec3 sun=airSunAt(aSize.x,mu)*.31830989*ringShade(d), sky=airSky(mu)*.31830989; vec3 h=normalize(cSun.xyz-r); float ao=mix(1.,.45+.75*clamp(c.high,0.,1.),c.cover);
  vec3 lit=c.tone*ao*(sun*max(dot(nor,cSun.xyz),0.)*smoothstep(-.08,.12,mu)*(1.-.6*cl)+sky)+sun*(pow(max(dot(nor,h),0.),60.)*c.gloss*.18*smoothstep(-.05,.1,mu));
  // Lamps are thousands of times weaker than the star; they are drawn as an eye used to the dark sees them.
  float lamps=(.30+.70*sqrt(clamp(cMore.x,0.,1.)))*mix(.07,1.9,(1.-day)*(1.-day)); vec3 white=AIR_WHITE, glow=c.glow*lamps*dot(white,vec3(.3333));
  vec3 L,T; airThrough(r0,t,L,T); float a=clamp(c.cover,0.,1.)*cMore.w*(1.-cl); vec3 q=(lit*a+glow*cMore.w*(1.-cl*.72))*T+L*a;
  gl_FragDepth=lensDepth(max(t-1.5e4,t*.9),along); o=vec4(rtsEncodeScene(q),a);
}
)";
    static constexpr const char* kRing=R"(
vec2 ballOf(vec3 e,vec3 r,float R){ float b=dot(e,r), c=dot(e,e)-R*R, D=b*b-c; if(D<0.) return vec2(1e9); D=sqrt(D); return vec2(-b-D,-b+D); }
vec3 lampOf(){ return uCraft==0?vec3(1.,.46,.14):uCraft==2?vec3(.86,.82,1.):vec3(.30,1.,.72); }
void sides(vec3 n,out vec3 x,out vec3 z){ x=normalize(abs(n.y)<.99?cross(n,vec3(0.,1.,0.)):cross(n,vec3(1.,0.,0.))); z=cross(n,x); }
vec4 ringAt(vec3 e,vec3 r,int i,float far,out float t){
  vec3 n=cRingN[i].xyz; t=-dot(e,n)/dot(r,n); if(t<0.||t>far) return vec4(0.); vec3 p=e+r*t; float q=length(p), w=cRingA[i].y, px=t*cSun.w, ww=max(w,px*.7), in_=smoothstep(ww,ww*.8,abs(q-cRingA[i].x))*w/ww; if(in_<=0.) return vec4(0.);
  vec3 x,z; sides(n,x,z); float a=atan(dot(p,z),dot(p,x)); if(a/(2.*PI)+.5>cRingA[i].w) return vec4(0.); float km=a*q*uKm, v=(q-cRingA[i].x)/w, kpx=px*uKm; vec2 cell=vec2(floor(km/60.),floor((v+1.)*2.)), f=vec2(fract(km/60.),fract((v+1.)*2.)); float id=dice2(cell+float(i)*31.), gap=told(60.,kpx)*(1.-smoothstep(0.,.06,min(f.x,1.-f.x)));
  vec3 tone=uCraft==0?vec3(.13,.115,.105):uCraft==2?vec3(.62,.60,.62):mix(vec3(.22,.33,.28),vec3(.5,.5,.42),id); vec2 s=ballOf(p,cSun.xyz,1.); float sh=s.x<1e8&&s.y>0.?0.:1.;
  vec3 c=tone*(.6+.7*id)*(abs(dot(n,cSun.xyz))*.8+.2)*sh*AIR_WHITE; float win=mix(.38,step(.62,dice2(floor(vec2(km/6.,(v+1.)*7.))+3.)),told(6.,kpx)), run=.6+.8*step(.5,fract(km/240.-uTime*.25));
  c+=lampOf()*(win*.5+1.5*run*smoothstep(.16,0.,abs(v))+smoothstep(.10,0.,abs(abs(v)-.92)))*mix(.10,.75,1.-sh)*dot(AIR_WHITE,vec3(.3333)); return vec4(c*(1.-gap*.8),in_); }
void main(){
  vec3 r0=lensRay(vUv), r=inBody(r0), e=cEye.xyz; vec2 g=ballOf(e,r,1.); float far=g.x<1e8&&g.x>0.?g.x:1e9, first=1e9; vec3 c=vec3(0.); float left=1.;
  // Near before far: two rings can cross in the picture.
  float tt[4]; vec4 qq[4]; for(int i=0;i<4;i++){ tt[i]=1e9; qq[i]=vec4(0.); if(i<uRings){ float t; qq[i]=ringAt(e,r,i,far,t); if(qq[i].a>0.) tt[i]=t; } }
  for(int k=0;k<4;k++){ int b=0; for(int i=1;i<4;i++) if(tt[i]<tt[b]) b=i; if(tt[b]>1e8) break; first=min(first,tt[b]); c+=qq[b].rgb*qq[b].a*left; left*=1.-qq[b].a; tt[b]=1e9; }
  vec3 lamp=lampOf()*dot(AIR_WHITE,vec3(.3333));
  for(int i=0;i<uRings;i++){ vec3 x,z; sides(cRingN[i].xyz,x,z); int n=int(cRingA[i].z+.5); for(int k=0;k<n;k++){ float a=(float(k)+.5)/float(n)*2.*PI*cRingA[i].w-PI; vec3 u=x*cos(a)+z*sin(a); float b=dot(r,u), c1=dot(e,r), c2=dot(e,u), m=clamp((c2-b*c1)/max(1.-b*b,1e-6),1.,cRingA[i].x), t=dot(u*m-e,r); if(t<0.||t>far) continue;
    float px=t*cSun.w, l=smoothstep(px*1.2,0.,length(e+r*t-u*m)); if(l<=0.) continue; first=min(first,t); float go=step(.92,fract((m-1.)/(cRingA[i].x-1.)*9.-uTime*.1+dice1(float(k)))); c+=lamp*l*left*(.07+.28*go); } }
  if(first>1e8) discard; gl_FragDepth=lensDepth(first*cEye.w,lensAlong(r0)); o=vec4(rtsEncodeScene(c),1.-left);
}
)";
};

} // namespace genesis::world
