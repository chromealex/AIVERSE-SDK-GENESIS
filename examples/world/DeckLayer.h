#pragma once
// The picture inside the Death Star (Deck.h): rays walk through the field of DeckField.h, for its rooms have ceilings and overhangs that no tile of ground can have.
// Nothing is loaded and nothing is baked: walls, plates, lamps and shadows come out of the same few formulas.
//
//   layer.init(dev, phone);   layer.want(dev, level) for the levels that are near;   each frame: layer.prepare(way, frame, sun);  inside the main pass: layer.draw(dev);
// Each level has a program of its own, built when it is wanted for the first time: want(), then ready(). The lift stays shut until then.
//
// frame needs only its camera, size, time and dt. From outside the rooms are seen through the opening of the hangar alone; whole() says that nothing outside is seen.
#include "Metal.h"
#include "Deck.h"
#include "LevelsLook.h"
#include "Layer.h"
#include "Volume.h"

namespace genesis::world {

/// The edge of a shadow over the opening: light where y*up+z*right+from is above zero, `soft` metres of half light to either side.
struct Rim { double up=0, right=0, from=1, soft=.5; };
class DeckLayer {
public:
    void init(bool phone=false, bool behind=false) { phone_=phone; behind_=behind; }
    /// Asks for the program of a level. False: it could not be made.
    bool want(gfx::Device& dev, int level) {
        Program& p=rooms_[level]; if (p.valid() || p.broken()) return !p.broken();
        const auto n=[](const char* k, int v) { return std::string("#define ")+k+" "+std::to_string(v)+"\n"; }; using namespace deck;
        const char* walls[]={kFrontGlsl,kWardGlsl,kWellGlsl,kDockGlsl,kBayGlsl,kCommandGlsl,kDuctGlsl,kCoreGlsl,kGunGlsl}; const char* looks[]={kFrontLook,kWardLook,kWellLook,kDockLook,kBayLook,kCommandLook,kDuctLook,kCoreLook,kGunLook}; const bool port=level==6, own=level==0 || port || level==7, dock=level==3 || level==4;
        const std::string first=port ? std::string("#define room wayRoom\n")+kCoreGlsl+"\n#undef room\n" : "", then=port ? std::string("#define lookAt wayLook\n#define lightAt wayLight\n#define along wayAlong\n#define air wayAir\n#define rays wayRays\n")+kCoreLook+"\n#undef lookAt\n#undef lightAt\n#undef along\n#undef air\n#undef rays\n" : "";      // the port leads into the shaft of level 7
        const std::string text=std::string(kPlaceGlsl)+kBlock+n("STEPS",phone_ ? 80 : 130)+n("SHADE",phone_ ? 14 : 34)+n("MIRROR",phone_ ? 36 : 72)+n("EDGE",phone_ ? 3 : 4)+(phone_ ? "#define SHARP .3\n" : "#define SHARP .15\n")+kCommonGlsl+"\n"+first+(dock ? kCraftGlsl : "")+"\n"+walls[level]+"\n"+"float deck(vec3 p){ return room(p); }\n"+kMetalGlsl+kTools+(own ? "" : kPlainGlsl)+then+(dock ? kCraftLook : "")+looks[level]+kDraw;
        if (!p.init(dev,"inside the Death Star",{text,0,1,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,false,false,behind_})) { error_=p.error(); lost_=true; return false; } return true;
    }
    bool ready(gfx::Device& dev, int level) { return want(dev,level) && rooms_[level].ready(dev); }
    /// Gives back the levels nobody is on or going to.
    void keep(gfx::Device& dev, int a, int b, int c) { for (int i=0;i<deck::kLevels;++i) if (i!=a && i!=b && i!=c && rooms_[i].valid() && !rooms_[i].broken()) { rooms_[i].shutdown(dev); rooms_[i]={}; } }
    bool broken() const { if (lost_) return true; for (const auto& p:rooms_) if (p.broken()) return true; return false; }
    const std::string& error() const { if (error_.empty()) for (const auto& p:rooms_) if (p.broken()) return p.error(); return error_; }
    static bool whole(const deck::Way& w) { return w.on() && w.eye().x>=0 && !w.gate(); }
    /// Where the camera is in the rooms; another way to look at them than walking there is from outside through the opening.
    struct Place {
        Vec eye; deck::Way::Turn axes; int hall=0; double from=0, middle=79000, rush=0; int level=0; deck::vec4 state{};
        static Place of(const deck::Way& w) { return {w.eye(),w.axes(),w.hall(),w.from(),w.middle(),w.rush(),w.level(),w.state()}; }
    };
    void prepare(const deck::Way& w, const Frame& f, Vec sun, Rim rim={}) { prepare(Place::of(w),f,sun,rim); }
    /// sun: to the Sun in the axes of the rooms. covers: how much of the picture; the last look at a room one has left at once fades with it.
    void prepare(const Place& w, const Frame& f, Vec sun, Rim rim={}, double covers=1) {
        Frame g=f; const auto& t=w.axes; g.turn[0]={1,0,0}; g.turn[1]={0,1,0}; g.turn[2]={0,0,1};
        Lens l=Lens::of(g); l.x=t.right; l.y=t.up; l.z=t.back; Block& u=u_; const auto pack=[](Vec v, double w) { return float4{float(v.x),float(v.y),float(v.z),float(w)}; };
        u.x=pack(l.x,0); u.y=pack(l.y,0); u.z=pack(l.z,0); std::copy(l.wide,l.wide+4,&u.lens.x);
        Vec e=w.eye; e.x-=w.from; u.eye=pack(e,w.rush); u.plan={float(w.hall),float(w.from),float(w.middle),float(std::fmod(f.seconds*60,64))}; u.sun=pack(sun,sun.x<-.02 ? 1 : 0);
        level_=w.level; u.room={w.state.x,w.state.y,w.state.z,w.state.w}; const auto& g_=deck::kGates[w.level]; u.gate=w.hall ? float4{} : float4{float(g_.wide),float(g_.high),float(g_.deep),w.level==6 ? 1.f : 0.f}; u.rim={float(rim.up),float(rim.right),float(rim.from),float(std::max(rim.soft,.01))};
        u.size={float(2*l.wide[1]/f.height),float(f.width)/float(f.height),float(std::fmod(f.seconds,3600)),float(std::clamp(covers,0.,1.))};
    }
    void draw(gfx::Device& dev) { if (u_.size.w<=0) return; rooms_[level_].use(dev); dev.setUniforms(0,&u_,sizeof u_); dev.draw(3); }
    void shutdown(gfx::Device& dev) { for (auto& p:rooms_) p.shutdown(dev); }

private:
    struct Block { float4 x, y, z, lens, eye, plan, sun, size, room, gate, rim; };
    Program rooms_[deck::kLevels]; int level_=0; bool phone_=false, behind_=false, lost_=false; Block u_{}; std::string error_;
    // dEye: in its room, w how fast; dPlan: the room, where its x counts from, the middle of the station, noise; dSun: to the Sun, w whether it can shine in; dSize: a pixel at one
    // metre, shape of the picture, seconds, cover; dRoom: Way::state(); dGate: half the width of the opening, its height, how far in the room behind it ends, 0 without one, w 1: it is round. dRim: Rim.
    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 uX,uY,uZ,uLens,dEye,dPlan,dSun,dSize,dRoom,dGate,dRim; };\n";
    static constexpr const char* kTools=R"(
in vec2 vUv; layout(location=0) out vec4 o;
const vec3 COOL=vec3(.86,.94,1.), WARM=vec3(1.,.90,.74), CORE=vec3(.62,.84,1.);
float gThin=9.;       // how near to an edge the ray passed on its way, in pixels
float gFree=0.;       // so far the rays beside this one are free too
float gBent=0.;       // 0 on a flat wall, more where a wall ends or two meet within the pixel
float gNear=0.;       // how far from the wall a ray may have stopped, metres
float dots(vec2 q){ return fract(52.9829189*fract(dot(q,vec2(.06711056,.00583715)))); }
float sq(float x){ return x*x; }
// A line or a lamp of half width w at distance x, never sharper than a pixel; its light stays the same when it gets thinner than that.
float mark(float x,float w,float px){ float e=max(px*.75,.0015); return (1.-smoothstep(w-e,w+e,x))*min(1.,w/(e*.75)); }
// A mirror ray leaves a floor, which would hold it back for long: its steps grow with its way, and a step too far is taken back.
float back(vec3 p,vec3 d,float was,float t){ for(int j=0;j<9;j++){ float m=(was+t)*.5; if(deck(p+d*m)<.001) t=m; else was=m; } return was; }
// Steps are longer than the free ball by three quarters; where the next ball does not touch the last one, the step is taken back.
float walk(vec3 p,vec3 d,float t,float far,int steps){ float was=t, last=0., k=1.75, near=1e9, may=9.; bool free=true; for(int i=0;i<steps;i++){ float r=deck(p+d*t);
  if(t-was>last+max(r,0.)&&last>0.){ t=was+last; last=0.; k=1.; continue; }
  { float w=t-was, a=(w*w+near*near-r*r)/(2.*max(w,1e-5)); if(near<1e8&&a>0.&&a<w) may=min(may,mix(sqrt(max(near*near-a*a,0.)),max(near+r-w,0.)*.5,.6)/((was+a)*dSize.x)); if(r>near) gThin=min(gThin,min(may,near/(was*dSize.x))), may=9.; near=r; }      // an edge between two steps: how near the ray came to it, counted once it is past
  if(free&&r>t*dSize.x*3.) gFree=was; else free=false;
  if(r<0.) return back(p,d,was,t); if(r<.0012+t*dSize.x*.7) return t+r; if(t>far) return 1e9; was=t; last=max(r,.003+t*.0025); t+=last*k; k=1.75; } return t; }
float glance(vec3 p,vec3 d,float far){ float t=.3, was=.02, k=mix(.06,.012,smoothstep(.04,.25,d.y)); for(int i=0;i<MIRROR;i++){ if(t>far) return 1e9; float r=deck(p+d*t); if(r<.002) return max(back(p,d,was,t),.02); was=t; float h=d.y*t; if(h>.8) return walk(p,d,t,far,STEPS); t+=max(r,min(.02+k*(.7+t),(.82-h)/max(d.y,1e-4))); } return t; }
vec3 facing(vec3 p,float e){ const vec2 q=vec2(1.,-1.); vec3 g=q.xyy*deck(p+q.xyy*e)+q.yyx*deck(p+q.yyx*e)+q.yxy*deck(p+q.yxy*e)+q.xxx*deck(p+q.xxx*e); return normalize(g); }
float shade(vec3 p,vec3 v,float far,float soft){ float s=1., t=.06+far*.002; for(int i=0;i<SHADE;i++){ if(t>far) break; float d=deck(p+v*t); s=min(s,soft*d/t); if(s<.01) return 0.; t+=clamp(d,.03+t*.02,far*.12); } return clamp(s,0.,1.); }
float open(vec3 p,vec3 n){ float a=0., k=.5; for(int i=0;i<4;i++){ float h=.12*pow(2.6,float(i)); a+=k*clamp(deck(p+n*h)/h,0.,1.); k*=.62; } return a/1.14; }
// Plates of a wall in two sizes: tone, and how dark the seam is. q metres on the wall.
vec2 plates(vec2 q,vec2 size,float px,int seed){ vec2 k=q/size, c=floor(k), f=(k-c)*size; f=min(f,size-f); float l=dLuck(int(c.x),int(c.y),seed); float seam=mark(min(f.x,f.y),.022,px);
  if(l>.5){ vec2 s=size*vec2(.25,.5), k2=q/s, c2=floor(k2), g=(k2-c2)*s; g=min(g,s-g); seam=max(seam,mark(min(g.x,g.y),.012,px)*.7); l=.5+.5*dLuck(int(c2.x),int(c2.y),seed+7); } return vec2((l-.5)*(1.-smoothstep(.2,.8,px/size.y)),seam); }
struct Look { vec3 color, shine; float gloss; vec2 bend; float sheen, sharp; };     // shine: light of lamps set into the wall; bend: slope of what is fixed to it; sheen, sharp: how it gives a lamp back
void dress(inout Look m,vec2 q,vec2 size,float px,int seed,float much){ vec4 f=fixture(q,size,px,seed); m.bend+=f.xy*much; m.color*=(1.-f.z*.8*much)*(1.+f.w*much); }
void crest(inout Look m,vec2 z,float r,float px){ float d=length(z)/r, e=px/r; if(d>1.06) return; float t=atan(z.y,z.x)*.95492966, s=abs(every(t,1.))*d*1.0471976, on=mark(abs(d-.93),.055,e); on=max(on,mark(abs(d-.30),.10,e)); on=max(on,mark(s-.085*(1.2-d),.02,e)*step(.3,d)*step(d,.72)); on=max(on,mark(abs(d-.72),.035,e)*step(.18,s));
  m.bend*=.15; m.color=mix(vec3(.10,.105,.115),vec3(.60,.61,.63),on)*(1.+.25*worn(z,px,39)); m.sheen=.2; m.shine=vec3(0.); }
vec2 flat_(vec3 p,vec3 n){ vec3 a=abs(n); a.x*=1.05; return a.x>a.y&&a.x>a.z?p.zy:a.y>a.z?p.xz:p.xy; }
// The last coat of a wall or a floor. gOn: metres on it where the wall is round, gOn.x under -1e8: it has its own. scale: under 1 for what is large. up: metres over the floor.
vec2 gOn=vec2(1e9), gFix=vec2(0.), gSize=vec2(1.); float gMuch=0.; int gSeed=0; bool gMirror=false;      // gMirror: seen in a floor, where the wear does not show
// dress() for finish() to do: one place in the program for all walls of a level, for its text is long and a card is slow to build it.
void later(vec2 q,vec2 size,int seed,float much){ gFix=q; gSize=size; gSeed=seed; gMuch=much; }
void finish(inout Look m,vec3 p,vec3 n,float px,float up,int s,float much,float scale){ vec2 q=gOn; if(gMirror||q.x<-1e8||dot(m.shine,m.shine)>3.) return; if(gMuch>0.) dress(m,gFix,gSize,px,gSeed,gMuch); if(q.x>1e8) q=flat_(p,n);
  if(n.y>.7&&m.gloss>.28) trodden(m.color,m.gloss,m.bend,p.xz,px,s); else aged(m.color,m.sheen,m.bend,q*scale,abs(n.y)<.7?up:9.,px*scale,s,much); }
vec3 gTo=vec3(0.,1.,0.), gLit=vec3(0.);      // the lamp that counts at a point, for the sheen
// The lift. q, n: in its own axes. dRoom.z: how fast it goes, .w: how far it has gone; the lamps of the shaft run by behind its corners.
bool lift(vec3 q,vec3 n,float px,inout Look m){
  if(q.x>2.05||abs(q.z)>1.3||q.x<-1.4) return false; vec3 a=abs(n); m.bend=vec2(0.); m.sheen=.2; m.sharp=50.; vec2 w=a.x>a.z?vec2(q.z,q.y):vec2(q.x,q.y);
  if(q.x>1.24){ if(abs(q.x-1.36)<.09&&a.x>.6){ vec2 z=vec2(abs(q.z)-.90*dRoom.x,q.y); m.color=vec3(.30,.31,.325)*(1.+.25*worn(w*2.,px*2.,91))*(1.-.8*mark(abs(z.x),.012,px)); float g=max(abs(z.x-.44)-.26,abs(q.y-1.28)-.62); m.color*=1.-.35*mark(abs(g),.02,px); m.shine=COOL*mark(max(abs(q.y-2.12)-.02,z.x-.75),.012,px)*1.1; }
    else { m.color=vec3(.20,.21,.22)*(1.+.2*worn(w,px,92)); if(n.y>.7) m.color=vec3(.06); m.shine=vec3(1.,.55,.18)*mark(max(abs(q.x-1.72)-.025,abs(q.y-1.4)-.55),.012,px)*step(.6,a.z)*1.3; } return true; }
  if(n.y>.7){ m.color=q.y>.5?vec3(.03):vec3(.035)*(1.+.5*worn(q.xz*2.,px*2.,93)); m.gloss=.6; return true; }
  if(n.y<-.7){ float r=length(q.xz-vec2(.05,0.)); m.color=vec3(.12); if(q.y>2.) m.shine=COOL*(mark(abs(r-.62),.05,px)*2.4+mark(r,.18,px)*1.6); return true; }
  vec2 k=plates(w+vec2(.3,.0),vec2(.62,.85),px,94); m.color=vec3(.17,.175,.185)*(1.+.25*k.x)*(1.-.6*k.y)*(1.+.25*worn(w*3.,px*3.,95)); if(abs(q.y-1.02)<.09){ m.color=vec3(.30); m.sheen=.6; return true; }
  if(a.x>.4&&a.z>.4){ float y=q.y+dRoom.w, s=mark(abs(abs(q.x-.05)-abs(q.z)-.05),.10,px)*step(.18,q.y)*step(q.y,2.36); float still=.65, run=smoothstep(.75,.45,abs(every(y,2.2)))*1.9+.10; m.shine=COOL*s*mix(still,run,dRoom.z)*1.6; }
  else if(a.x>.6&&q.x<0.){ vec2 b=vec2(q.z*9.,(q.y-1.45)*9.), i=floor(b); float h=dLuck(int(i.x),int(i.y),96); b=abs(fract(b)-.5); if(abs(q.z)<.34&&abs(q.y-1.45)<.28) { m.color=vec3(.03); m.shine=(h>.8?vec3(1.,.25,.10):h>.5?vec3(.35,.7,1.):vec3(.8))*step(.35,h)*mark(max(b.x,b.y)/9.,.030,px)*1.1; } }
  return true; }
vec3 liftLight(vec3 q,vec3 n){ vec3 v=vec3(.05,2.5,0.)-q; float d=length(v); gTo=v/max(d,.05); gLit=COOL*1.1; float go=mix(1.,.72+.28*sin(dRoom.w*2.856),dRoom.z); return COOL*(.30+.16*abs(n.x*n.z)*2.+1.15*max(dot(n,gTo),0.)/(1.+.32*d*d))*go; }
// How far in the opening a point (y,z) of its plane is, metres, and how much of the Sun comes to it past what stands outside.
float within(vec3 g){ return dGate.w>.5?dGate.x-length(vec2(g.y-dGate.y*.5,g.z)):min(min(g.y,dGate.y-g.y),dGate.x-abs(g.z)); }
float shone(vec3 g){ return smoothstep(-dRim.w,dRim.w,dRim.x*g.y+dRim.y*g.z+dRim.z); }
// The Sun through the opening. q: a hand off the wall.
vec3 sunIn(vec3 p,vec3 q,vec3 n,bool s){ if(dGate.x<=0.||dSun.w<.5) return vec3(0.); float c=dot(n,dSun.xyz), t=-p.x/dSun.x; vec3 g=p+dSun.xyz*t; float e_=dGate.w>.5?.02:.12, in_=smoothstep(-e_,e_,within(g))*shone(g); return c>0.&&in_>0.?vec3(3.3,3.05,2.7)*c*in_*(s?shade(q+n*.2,dSun.xyz,t,26.):1.):vec3(0.); }
)";
    static constexpr const char* kDraw=R"(
// One ray. at: from the middle of the pixel, in pixels.
vec4 look(vec2 at,float from){
  gThin=9.; vec2 c=(vUv*2.-1.-uLens.zw)*uLens.xy+at*dSize.x; vec3 d=normalize(uX.xyz*c.x+uY.xyz*c.y-uZ.xyz), e=dEye.xyz; float t0=.02, cover=dSize.w, jit=dots(gl_FragCoord.xy+dPlan.w*5.588);
  if(dGate.x>0.&&e.x<0.){ if(d.x<1e-4) return vec4(0.); t0=-e.x/d.x; vec3 q=e+d*t0; float px=t0*dSize.x, in_=within(q); cover*=smoothstep(-px,px,in_); if(cover<=0.) return vec4(0.); }
  float far=dPlan.x>1.5?17000.:1500., out_=dGate.x>0.&&d.x<0.?-e.x/d.x:1e9; if(e.x<0.) out_=1e9; vec3 L=vec3(0.); float t=walk(e,d,max(t0,from),min(far+t0,out_),STEPS), thin=gThin, free=gFree, bent=0.;
  bool away_=out_<far&&(t>=out_-.02||t>1e8); if(away_) t=out_;      // through the opening: the scene outside stands there already
  else if(t<1e8){
    vec3 p=e+d*t; float px=t*dSize.x; gNear=px; for(int i=0;i<12;i++){ float r=deck(p); p+=d*max(r,0.); if(r<px*.06) break; }     // along a wall seen edge on the last hand's breadth is metres long
     vec3 n=facing(p,max(.002,px*.7)); { vec3 U=uX.xyz*px*.6, V=uY.xyz*px*.6; float o_=2.*deck(p); bent=max(abs(deck(p+U)+deck(p-U)-o_),abs(deck(p+V)+deck(p-V)-o_))/px; } if(dot(n,d)>0.) n=normalize(n-d*(dot(n,d)+.02)); if(n.y>.995) n=vec3(0.,1.,0.); float cs=max(-dot(n,d),.05), foot=px/mix(1.,cs,.6); Look m=lookAt(p,n,foot); bool lost=deck(p)>.08+t*.004; if(lost) n=vec3(0.,1.,0.);
    vec3 n1=n; if(dot(m.bend,m.bend)>0.){ vec3 T=along(p,n), B=abs(n.y)>.6?vec3(0.,0.,1.):vec3(0.,1.,0.); n1=normalize(n-T*m.bend.x-B*m.bend.y); }
    L=lost?vec3(.33)*lightAt(p,n,false):m.color*lightAt(p,n1,true)+m.shine; if(!lost&&m.sheen>0.){ vec3 h=normalize(gTo-d); L+=gLit*m.sheen*pow(max(dot(n1,h),0.),m.sharp)*(m.sharp+8.)*.03*max(dot(n,gTo),0.); }
    // A polished floor gives the lamps back.
    float fr=min(m.gloss*(.045+.955*pow(1.-cs,5.)),1.); if(fr>.012&&!lost){ vec3 r=reflect(d,n1)+n*((jit-.5)*min(.013,.15/max(t,1.))); if(r.y*n.y<.004) r.y=.004*n.y; float t2=glance(p+n*.01,r,220.); vec3 R=vec3(0.); if(t2<1e8){ vec3 q=p+r*t2; if(deck(q)>.05+t2*.01) R=lightAt(q,n,false)*.33; else if(!(dGate.x>0.&&q.x<0.)){ vec3 n2=facing(q,.02+t2*dSize.x); gMirror=true; Look k=lookAt(q,n2,(t+t2*2.2)*dSize.x*1.6+t2*.006); gMirror=false; R=k.color*lightAt(q,n2,false)+k.shine; } } L=L*(1.-fr)+R*fr*1.15; } }
  // A thin haze: how far one sees tells how large it is.
  vec4 haze_=air(e); float mist=1.-exp(-(t<1e8?t-t0:far)/haze_.w); vec3 glow=haze_.rgb; if(!away_) L=mix(L,glow,mist);
  L+=rays(e,d,t);
  if(dGate.x>0.&&dSun.w>.5&&e.x<dGate.z){ float s=0., far_=min(t<1e8?t:1e9,t0+130.); for(int i=0;i<10;i++){ vec3 q=e+d*(t0+(far_-t0)*(float(i)+jit)*.1); float u=-q.x/dSun.x; vec3 g=q+dSun.xyz*u; if(q.x>0.&&u>0.) s+=smoothstep(-.6,.6,within(g))*shone(g); } L+=vec3(1.,.95,.86)*s*.1*(far_-t0)*.0011*(away_?smoothstep(4.,70.,e.x)*.6:1.); }      // near the opening the sky is as black as outside
  L/=1.+.28*max(L.r,max(L.g,L.b)); if(!away_) L+=(jit-.5)*.0012; gThin=thin; gFree=free; gBent=bent; return vec4(rtsEncodeScene(max(L,vec3(0.))),away_?0.:1.)*cover; }
// Where a wall ends or turns within the pixel one ray would flicker with every move of the camera: there it is the mean of EDGE rays.
void main(){
  vec4 sum=vec4(0.); float n=0., from=0.; vec2 at=vec2(0.);
  for(int i=0;i<EDGE;i++){ sum+=look(at,from); if(i==0) from=gFree; n+=1.; if(i==0&&gThin>2.&&gBent<.05&&dot(fwidth(sum.rgb),vec3(1.))<SHARP) break; float a=float(i)*2.0943951+.4; at=vec2(cos(a),sin(a))*.38; }
  o=sum/n; }
)";
};
} // namespace genesis::world
