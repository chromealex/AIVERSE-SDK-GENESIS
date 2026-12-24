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
        const char* walls[]={kDeckGlsl,kWardGlsl,kWellGlsl,kDockGlsl,kBayGlsl,kCouncilGlsl,kDuctGlsl}; const char* looks[]={kWay,kWardLook,kWellLook,kDockLook,kBayLook,kCouncilLook,kDuctLook};
        const std::string first=level==6 ? std::string("#define deck wayDeck\n")+kDeckGlsl+"\n#undef deck\n" : "", then=level==6 ? std::string("#define lookAt wayLook\n#define lightAt wayLight\n#define along wayAlong\n#define air wayAir\n#define rays wayRays\n")+kWay+"\n#undef lookAt\n#undef lightAt\n#undef along\n#undef air\n#undef rays\n" : "";      // the port leads into the tunnel of level 0
        const std::string text=std::string(kPlaceGlsl)+kBlock+n("STEPS",phone_ ? 80 : 130)+n("SHADE",phone_ ? 14 : 34)+n("MIRROR",phone_ ? 36 : 72)+n("EDGE",phone_ ? 3 : 4)+(phone_ ? "#define SHARP .3\n" : "#define SHARP .15\n")+kCommonGlsl+"\n"+first+walls[level]+"\n"+(level ? "float deck(vec3 p){ return room(p); }\n" : "")+kMetalGlsl+kTools+(level && level!=6 ? kPlainGlsl : "")+then+looks[level]+kDraw;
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
// In the tunnel and not in the shaft, whose wall reaches past the mouth of the tunnel.
bool inTunnel(vec3 p){ return dPlan.x>.5||p.x>259.&&length(p.yz-vec2(4.,0.))<9.1; }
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
vec2 flat_(vec3 p,vec3 n){ vec3 a=abs(n); return a.x>a.y&&a.x>a.z?p.zy:a.y>a.z?p.xz:p.xy; }
vec3 gTo=vec3(0.,1.,0.), gLit=vec3(0.);      // the lamp that counts at a point, for the sheen
// A fighter: blue-grey paint, black plates, a round window of eight panes. f: from its middle, z to either side; a: size of the normal.
void fighterLook(inout Look m,vec3 f,vec3 a,float px){
    m.color=vec3(.29,.32,.35)*(1.+.35*worn(vec2(f.x+f.z,f.y)*2.,px*2.,19)); m.sheen=.30; m.sharp=40.; float e=plate(f.x,f.y), r1=length(f.xy), u=length(f.yz);
    if(f.z>2.9&&a.z>.7&&e<-.24&&min(abs(f.y),abs(abs(f.x)-abs(f.y)*.40))>.085&&r1>1.0){ float g=every(f.x*.42+abs(f.y),.34); m.color=vec3(.013,.014,.017)*(1.+.5*worn(f.xy*3.,px*3.,20)); m.color=mix(m.color,vec3(.05),mark(abs(g),.012,px)*.7); m.sheen=.55; m.sharp=90.; }
    else if(f.x<-1.2&&u<1.0&&f.z<1.2){ float t=atan(f.y,f.z)*1.2732395, w=min(abs(every(t+.5,1.))*u*.785,abs(u-.36)); if(u<.9&&w>.045&&!(u<.36&&u>.30)){ m.color=vec3(.006); m.gloss=.9; m.shine=vec3(.9,.25,.12)*.05*smoothstep(.9,.2,u); } }
    else { vec2 w=vec2(atan(f.z,f.x)*1.7,f.y); if(u<1.8) dress(m,w,vec2(.6,.5),px,21,.8); } }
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
    static constexpr const char* kWay=R"(
Look lookAt(vec3 p,vec3 n,float px){
  Look m; m.shine=vec3(0.); m.gloss=0.; m.bend=vec2(0.); m.sheen=.05; m.sharp=22.; vec3 a=abs(n); vec2 q=flat_(p,n); bool floor_=n.y>.8, wall=a.y<.6;
  if(dPlan.x>1.5&&!(p.x<-866.&&length(p.yz-vec2(4.,0.))<9.6)){                // ---- the hall of the reactor
    float l=length(p), t=atan(p.z,p.x)*.15915494; vec2 w=vec2(t*6.2831853*max(length(p.xz),30.),p.y); vec2 k=plates(w,vec2(24.,16.),px,41), k2=plates(w+5.,vec2(6.,4.),px,43); m.color=vec3(.30,.315,.33)*(1.+k.x*.7+k2.x*.35)*(1.-.6*max(k.y,k2.y*.6)); if(l>152.){ dress(m,w,vec2(24.,16.),px,61,1.); dress(m,w+3.,vec2(6.,4.),px,63,.8); m.color*=1.+.45*worn(w*.12,px*.12,65); m.sheen=.12; }
    if(l<152.){ float b=asin(clamp(p.y/l,-1.,1.)); vec2 c=vec2(t*48.,b*14.), f=abs(fract(c)-.5); float g=smoothstep(.47,.36,f.x)*smoothstep(.47,.38,f.y), pulse=.86+.14*sin(dSize.z*1.7+b*9.)+.10*sin(dSize.z*3.1+t*31.); float boil=haze2(vec2(t*96.+dSize.z*.35,b*22.-dSize.z*.6),67)*.6+haze2(vec2(t*288.-dSize.z*.8,b*60.+dSize.z*.5),68)*.4; m.color=vec3(.02); m.shine=mix(CORE,vec3(1.),smoothstep(.45,.8,boil)*.7)*(.05+g*(.45+1.5*boil*boil))*pulse*3.*(.45+.55*smoothstep(1.4,.2,abs(b))); return m; }
    if(l>860.){ vec2 c=vec2(t*24.*18.,p.y/12.), i=floor(c), f=(c-i-.5)*vec2(13.,12.); float h=dLuck(int(i.x),int(i.y),45); if(h>.55) m.shine=mix(WARM,COOL,step(.8,h))*mark(max(abs(f.x)-2.2*h,abs(f.y)-.5),.4,px)*1.5; m.color*=.8; }
    else if(length(p.xz)<330.-14.&&abs(p.y)>150.){ float e=abs(every(abs(p.y)-40.,90.)); m.shine=CORE*mark(abs(e-7.2),.8,px)*1.8; float s=abs(every(t*24.,1.)); m.shine+=CORE*mark(s*length(p.xz)*.26,.7,px)*step(12.,e)*.9; }
    else if(abs(p.y)<9.5&&wall){ vec2 f=vec2(every(w.x,9.),abs(p.y)-1.); m.shine=WARM*mark(max(abs(f.x)-2.2,abs(f.y)),.35,px)*1.4; }
    if(floor_&&p.x<-855.){ m.color=vec3(.10); m.gloss=.25; }
    return m; }
  if(inTunnel(p)){                                                                     // ---- the tunnel
    float e=dPlan.x>1.5?p.x+900.:dPlan.x>.5?p.x:p.x-264., f=abs(every(e,24.)), r=length(vec2(p.y-4.,p.z)), g=atan(p.y-4.,abs(p.z)), rush=dEye.w; vec2 k=plates(vec2(e,g*9.),vec2(6.,3.),px,21); k*=1.-rush;
    m.color=vec3(.24,.25,.265)*(1.+k.x*.8)*(1.-.6*k.y); if(rush<.5){ dress(m,vec2(e,g*9.),vec2(3.,1.5),px,71,1.-rush); m.color*=1.+.5*worn(vec2(e,g*9.),px,72)*(1.-rush); } m.sheen=.12; if(p.y<.06&&floor_){ m.bend=vec2(0.); m.color=vec3(.055)*(1.+k.x*.4)*(1.+.8*worn(p.xz,px,73)); m.gloss=.35; }
    float ring=mark(max(f-.35,abs(r-8.1)-.25),.12,px)*step(.7,-dot(n,vec3(0.,p.y-4.,p.z)/max(r,.01))); m.shine=COOL*mix(ring*2.6,.12,rush);
    float line=mark(abs(g-.30)*9.,.09,px)*step(8.6,r); m.shine+=COOL*line*2.2*mix(step(abs(every(e,4.)),1.55),.78,rush); return m; }
  if(p.x>193.){                                                                                 // ---- the shaft
    float x=p.x-230., r=length(vec2(x,p.z)), t=atan(p.z,x), ey=every(p.y+.4,24.); vec2 w=vec2(t*r,p.y), k=plates(w,vec2(5.,6.),px,31), k2=plates(w+1.7,vec2(1.3,3.),px,33); m.color=vec3(.27,.28,.295)*(1.+k.x*.7+k2.x*.3)*(1.-.6*max(k.y,.5*k2.y)); if(wall){ dress(m,w,vec2(2.5,3.),px,81,1.); dress(m,w+.4,vec2(.625,.75),px,83,.7); m.color*=(1.+.55*worn(w,px,85))*(1.-.35*runs(w,87)); } m.sheen=.14;
    if(r<9.8&&r>6.5||abs(p.z)<2.1&&abs(p.y+.3)<.6){ m.color=vec3(.13)*(1.+.3*k.x)*(1.+.5*worn(q,px,88)); m.sheen=.2; if(floor_){ m.bend=vec2(0.); float dirt=worn(p.xz*1.5,px*1.5,89); vec2 g=abs(vec2(every(p.x,.9),every(p.z,.9))); m.color=vec3(.055)*(1.+.9*dirt)*(1.-.5*mark(min(g.x,g.y),.012,px)); m.gloss=.4*(1.+.7*dirt); float side=r<10.?9.2-r:1.85-abs(p.z); m.shine=COOL*mark(abs(side-.12),.035,px)*1.6; } return m; }
    if(r<6.6){ float c=every(p.y-6.,24.), s=abs(every(t*2.5464791,1.))*r*.3927; m.shine=CORE*(mark(max(abs(abs(c)-1.6)-.10,0.),.08,px)*step(r,5.2)*3.+mark(max(s-.10,abs(c-12.*sign(c))-6.5),.05,px)*2.4); m.color*=.8; return m; }
    if(wall){ float col=floor(t*2.5464791*4.), f=(t*2.5464791*4.-col-.5)*r*.098, row=floor(p.y/3.), g=p.y-row*3.-1.5; float h=dLuck(int(col),int(row),35); if(h>.62) m.shine=mix(COOL,WARM,step(.86,h))*mark(max(abs(f)-.5*h,abs(g)-.10),.05,px)*1.7;
      m.shine+=COOL*mark(max(abs(ey)-.16,31.75-r-.2),.05,px)*step(r,31.8)*2.; }
    return m; }
  if(p.x>110.){                                                                                 // ---- the corridor
    if(p.z>1.72&&lift(vec3(3.95-p.z,p.y,p.x-150.),vec3(-n.z,n.y,n.x),px,m)) return m;
    float e=every(p.x-114.,4.); vec2 k=plates(vec2(p.x,p.y),vec2(2.,1.15),px,11); m.color=vec3(.34,.35,.365)*(1.+k.x*.35)*(1.-.55*k.y); m.sheen=.16; m.sharp=60.; if(wall){ dress(m,vec2(p.x,p.y),vec2(2.,1.15),px,15,.55); m.color*=1.+.30*worn(p.xy*2.,px*2.,16); }
    if(floor_){ m.bend=vec2(0.); float dirt=worn(p.xz*1.4,px*1.4,17); m.color=vec3(.032)*(1.+k.x*.5)*(1.+dirt); m.gloss=.75*(1.+.35*dirt); return m; } if(n.y<-.8){ m.shine=COOL*mark(max(abs(p.z)-.42,abs(every(p.x-114.,2.))-.78),.03,px)*1.9; return m; }
    if(wall&&a.z>.5) m.shine=COOL*mark(max(abs(e)-.11,abs(p.y-1.72)-.88),.03,px)*2.6; float f=max(abs(abs(e)-1.05)-.24,abs(p.y-1.25)-.22); if(a.z>.5&&dLuck(int(floor(p.x/2.)),p.z>0.?1:0,12)>.6){ m.color*=1.-.7*mark(f,.05,px); vec2 b=vec2(fract(p.x*12.),fract(p.y*12.)); float h=dLuck(int(floor(p.x*12.)),int(floor(p.y*12.)),13); m.shine+=step(f,0.)*step(.62,h)*mark(max(abs(b.x-.5),abs(b.y-.5))/12.,.022,px)*(h>.9?vec3(1.,.18,.08):h>.8?vec3(.25,.6,1.):vec3(.9)); }
    return m; }
  // ---- the hangar: smooth steel, black glass under foot, rods of light. Its relief is in the field; nothing is painted on but tone and lamps.
  float ez=42.-abs(p.z), back=110.-p.x; bool rear=back<ez; float u=rear?abs(p.z)-4.:p.x, e=rear?back:ez; m.sheen=.22; m.sharp=34.; m.gloss=.22;
  m.color=vec3(.118,.124,.134);
  if(floor_&&abs(p.y)<.05+gNear){ m.color=vec3(.010,.011,.012); m.gloss=.55; m.sheen=.5; m.sharp=260.; float pit=max(abs(p.x-54.)-14.,abs(p.z)-12.); vec2 s=abs(vec2(every(p.x-2.,6.),every(p.z,6.))); m.gloss*=1.-.35*mark(min(s.x,s.y),.012,px);
    // Arrows to the pit, the nearer to space the closer and the narrower.
    float c=p.x+abs(p.z)*.55, v=log(1.+max(c,0.)/16.)*11., w=px*11./(16.+max(c,0.)), on=mark(abs(every(v,1.)),.095,w)*step(4.2,p.x)*step(abs(p.z),21.)*step(pit,1e3)*step(1.6,pit)*step(p.x,38.5); m.color=mix(m.color,vec3(.62,.64,.66),max(on,mark(abs(pit-.45),.14,px))); m.gloss*=1.-.6*on; return m; }
  if(p.y<-.05){ float pit=min(14.-abs(p.x-54.),12.-abs(p.z)); if(floor_){ float r=length(p.xz-vec2(54.,0.)); m.color=vec3(.055)+vec3(.45)*max(mark(abs(r-8.),.16,px),mark(max(min(abs(p.x-54.),abs(p.z))-.10,abs(r-9.2)-.9),.03,px)); m.gloss=.9; return m; }
    vec2 k=vec2(every(a.x>.6?p.z:p.x-54.,4.),p.y); m.color*=(.8+.4*dLuck(int(floor(q.x/4.)),int(floor(p.y/3.)),61))*(1.-.7*mark(min(abs(abs(k.x)-2.),abs(every(p.y,3.))),.03,px)); m.shine=COOL*mark(length(vec2(k.x,p.y+4.5-clamp(p.y+4.5,-2.2,2.2))),.11,px)*2.2+COOL*mark(abs(p.y+.35),.05,px)*1.3; return m; }
  float o=portal(p); if(p.x<3.75&&o>-.1&&o<2.7){ float in_=1.-smoothstep(1.35,1.6,o); m.color=mix(vec3(.10),vec3(.7),in_); m.shine=mix(vec3(.55,.76,1.),vec3(1.),smoothstep(0.,.45,o))*in_*2.6; if(p.x<.1) m.shine=vec3(.80,.90,1.)*2.; return m; }      // it glows white, bluish at its edge
  if(p.x>102.&&p.x<108.7&&p.y>12.&&p.y<19.6&&abs(p.z)<17.1){ float w=max(abs(p.y-16.)-1.75,abs(p.z)-15.6), c=abs(every(p.z,3.9)); if(n.x<-.5&&w<0.){ float bar=mark(c,.09,px), i=floor(p.z/3.9+.5); m.sheen=.35; m.sharp=160.; m.color=mix(vec3(.004,.005,.006),vec3(.05),bar); m.gloss=mix(1.25,.1,bar);      // black glass: the hangar in it, and a trace of the desks behind
      vec2 g=vec2(p.z*3.1,(p.y-14.9)*5.); float h=dLuck(int(floor(g.x)),int(floor(g.y)),9); g=abs(fract(g)-.5); m.shine=(1.-bar)*(vec3(.016,.021,.028)*(1.-smoothstep(14.5,17.4,p.y))*(.5+dLuck(int(i),3,9))+(h>.9?vec3(.30,.05,.03):vec3(.10,.13,.17))*step(.80,h)*step(p.y,15.3)*step(14.7,p.y)*mark(max(g.x,g.y)*.3,.05,px)*.6); } else m.shine=COOL*mark(abs(w-.35),.05,px)*step(n.x,-.5)*.5; return m; }
  if(n.y<-.8&&p.y>25.){ m.gloss=0.; m.color=vec3(.05); m.shine=COOL*mark(max(abs(every(p.x-8.,12.))-.42,abs(every(p.z,14.))-4.6),.05,px)*3.; return m; }
  if(p.y>24.2){ m.gloss=0.; m.color=vec3(.07); return m; }
  if(e>1.9){ if(p.y<3.2&&ez>4.){ float h=dLuck(int(floor(p.x/10.)),p.z>0.?1:0,6); m.color=mix(vec3(.10,.105,.115),h>.6?vec3(.17,.17,.165):vec3(.075,.08,.09),.8); m.color*=1.-.5*mark(abs(every(p.y,.52)),.012,px)*step(.5,a.y+a.x+a.z)*step(n.y,.5); } return m; }
  float r=rod(u,p.y); if(r<.28&&e<.34&&e>-.32){ m.shine=vec3(.95,.98,1.)*3.; m.color=vec3(.8); m.gloss=0.; return m; }      // a lamp, and its hollow full of its light
  if(r<.52&&e<.05){ m.gloss=0.; m.color=vec3(.30); m.shine=COOL*.9*smoothstep(.52,.26,r); return m; }
  float door=doorway(every(u-20.,24.),p.y); if(door<.02&&e<-.6){ m.color=vec3(.085,.09,.098); float x=abs(every(u-20.,24.)); m.color*=1.-.6*mark(min(abs(x-1.6),abs(p.y-2.9)),.03,px); m.shine=vec3(1.,.16,.08)*mark(max(abs(x-.55)-.12,abs(p.y-2.2)-.04),.02,px)*1.5; return m; }
  if(door<.56&&e>.3){ m.color=vec3(.15,.157,.168); m.shine=COOL*mark(abs(door-.28),.028,px)*step(.5,rear?a.x:a.z)*.9; return m; }
  if(e>.42){ m.color=vec3(.135,.142,.153); m.shine=COOL*mark(abs(p.y-10.95),.045,px)*step(.8,e)*step(1.05,abs(every(u-2.,12.)))*1.3; return m; }      // piers and ledge
  { vec2 c=floor(vec2(u/4.,p.y/2.75)); float l=dLuck(int(c.x),int(c.y),51); m.color*=.78+.44*dLuck(int(c.x),int(c.y),57); if(l>.52&&e>.14){ vec2 s=l>.80?vec2(1.,1.375):vec2(2.,.6875), i=floor(vec2(u,p.y)/s), f=(vec2(u,p.y)/s-i-.5)*s; float k=dLuck(int(i.x),int(i.y),53); m.color*=.86+.28*k; 
      if(k>.86&&(rear?a.x:a.z)>.7){ vec2 g=vec2(every(f.x,.16),every(f.y,.16)); float in_=max(abs(f.x)-.24,abs(f.y)-.16), h=dLuck(int(floor(u/.16+.5)),int(floor(p.y/.16+.5)),58); m.color*=1.-.6*mark(in_,.02,px); m.shine=(h>.8?vec3(1.,.18,.08):vec3(.9,.95,1.))*step(.45,h)*step(in_,-.02)*mark(max(abs(g.x),abs(g.y)),.036,px)*1.2; } } }
  return m; }
// Light of the lamps on a wall. s: whether shadows are asked for.
vec3 lightAt(vec3 p,vec3 n,bool s){
  float a=s?open(p,n):.8; vec3 q=p+n*(.03+gNear);
  if(dPlan.x>1.5&&p.x>-868.){ float d=length(p); vec3 v=-p/d; float sh=s&&d>152.?shade(q+n*.6,v,d-153.,6.):1.; float near=226./max(d,150.); gTo=v; gLit=CORE*2.*sh*near; return CORE*(1.9*max(dot(n,v),0.)*sh*(.09+1.05*near*near)+.05*a)+COOL*.03*a*(.6+.4*n.y); }
  if(inTunnel(p)){ float e=dPlan.x>1.5?p.x+900.:dPlan.x>.5?p.x:p.x-264.; float x=every(e,24.); vec3 v=vec3(-x,4.-p.y,-p.z); float d=length(v); gTo=v/max(d,.1); gLit=COOL*2./(1.+x*x*.1)*(1.-dEye.w); return COOL*a*mix(.09+3.5/(1.+x*x*.22)*max(.25+.75*dot(n,v/max(d,.1)),0.)*.34,.55,dEye.w); }
  if(p.x>193.){ float x=p.x-230., y=every(p.y-6.,24.); vec3 v=vec3(-x,-y,-p.z); float r=length(v.xz); v.xz*=max(r-6.5,.3)/max(r,.3); float d=length(v); vec3 l=v/max(d,.1); float sh=s?shade(q,l,max(d-.6,.1),14.):1.; float y2=y>0.?y-24.:y+24.; vec3 w=vec3(v.x,-y2,v.z); float d2=length(w); gTo=l; gLit=CORE*1.6*sh*90./(d*d+90.);
    return CORE*(1.5*max(dot(n,l),0.)*sh*90./(d*d+90.)+1.2*max(dot(n,w/d2),0.)*90./(d2*d2+90.))+COOL*a*(.07+.05*n.y); }
  if(p.x>110.){ if(p.z>1.9&&abs(p.x-150.)<3.) return liftLight(vec3(3.95-p.z,p.y,p.x-150.),vec3(-n.z,n.y,n.x)); float x=every(p.x-114.,4.); gTo=normalize(vec3(-x,3.3-p.y,-p.z*.8)); gLit=COOL*.8; return COOL*a*a*(.42+.55/(1.+x*x*1.4)*(.6+.4*abs(n.z)))*(.72+.28*n.y+.2*abs(n.z)); }
  // The hangar: long lamps in the ceiling, the nearest one throws the shadows; the white frame of the opening; the rods in the walls.
  vec3 to=vec3(8.+12.*clamp(floor((p.x-2.)/12.),0.,8.)+(p.x>54.?-3.:3.),25.2,clamp(p.z*.82,-34.,34.))-p; float d=length(to); vec3 l=to/d; float sh=s?shade(q,l,max(d-5.2,.1),6.):1.;
  float fall=600./(d*d+260.); vec3 L=COOL*a*a*(.075+.04*n.y+.04*abs(n.z))+vec3(.93,.97,1.)*1.25*fall*max(dot(n,l),0.)*sh; gTo=l; gLit=vec3(1.1)*fall*sh;
  { vec3 v=vec3(1.5-p.x,10.5-p.y,clamp(p.z,-26.,26.)-p.z); float d2=dot(v,v), c=dot(n,v)/sqrt(max(d2,.01)); L+=vec3(.80,.90,1.)*1.1*a*max(.15+.85*c,0.)*320./(d2+320.); }
  { float ez=42.-abs(p.z), back=110.-p.x, e=min(ez,back), u=back<ez?abs(p.z)-4.:p.x; if(e<14.&&p.y>-.5){ float r=rod(u,p.y), g=e+.1, d2=r*r+g*g; L+=COOL*1.0*a*max(.35+.65*(back<ez?-n.x:-n.z*sign(p.z))*-g/sqrt(max(d2,.01)),.0)/(.25+d2*.55); }
    if(p.y<0.){ vec3 v=vec3(54.-p.x,-3.-p.y,-p.z); L+=COOL*.5*a*(.4+.6*max(dot(n,normalize(v)),0.)); } }
  L+=sunIn(p,q,n,s);
  return L; }
vec3 along(vec3 p,vec3 n){ vec3 a=abs(n); return dPlan.x>1.5?normalize(vec3(-p.z,0.,p.x)+1e-4):p.x>193.&&!inTunnel(p)&&a.y<.6?normalize(vec3(-p.z,0.,p.x-230.)):a.x>a.y&&a.x>a.z?vec3(0.,0.,1.):vec3(1.,0.,0.); }
// The haze: its colour, and how far one sees in it.
vec4 air(vec3 e){ return dPlan.x>1.5?vec4(CORE*.07,4200.):dPlan.x>.5?vec4(COOL*.10,420.):mix(vec4(COOL*mix(.10,.03,smoothstep(188.,200.,e.x)),900.),vec4(COOL*.10,420.),smoothstep(250.,268.,e.x)); }
vec3 rays(vec3 e,vec3 d,float t){ if(dPlan.x<1.5) return vec3(0.); float b=dot(-e,d), m=length(e+d*max(b,0.)); return CORE*.55*exp(-max(m-150.,0.)/60.)*step(0.,b)*smoothstep(-20.,40.,t-b+150.)*.45; }
)";
    static constexpr const char* kDraw=R"(
// One ray. at: from the middle of the pixel, in pixels.
vec4 look(vec2 at,float from){
  gThin=9.; vec2 c=(vUv*2.-1.-uLens.zw)*uLens.xy+at*dSize.x; vec3 d=normalize(uX.xyz*c.x+uY.xyz*c.y-uZ.xyz), e=dEye.xyz; float t0=.02, cover=dSize.w, jit=dots(gl_FragCoord.xy+dPlan.w*5.588);
  if(dGate.x>0.&&e.x<0.){ if(d.x<1e-4) return vec4(0.); t0=-e.x/d.x; vec3 q=e+d*t0; float px=t0*dSize.x, in_=within(q); cover*=smoothstep(-px,px,in_); if(cover<=0.) return vec4(0.); }
  float far=dPlan.x>1.5?2100.:1500., out_=dGate.x>0.&&d.x<0.?-e.x/d.x:1e9; if(e.x<0.) out_=1e9; vec3 L=vec3(0.); float t=walk(e,d,max(t0,from),min(far+t0,out_),STEPS), thin=gThin, free=gFree, bent=0.;
  bool away_=out_<far&&(t>=out_-.02||t>1e8); if(away_) t=out_;      // through the opening: the scene outside stands there already
  else if(t<1e8){
    vec3 p=e+d*t; float px=t*dSize.x; gNear=px; for(int i=0;i<12;i++){ float r=deck(p); p+=d*max(r,0.); if(r<px*.06) break; }     // along a wall seen edge on the last hand's breadth is metres long
     vec3 n=facing(p,max(.002,px*.7)); { vec3 U=uX.xyz*px*.6, V=uY.xyz*px*.6; float o_=2.*deck(p); bent=max(abs(deck(p+U)+deck(p-U)-o_),abs(deck(p+V)+deck(p-V)-o_))/px; } if(dot(n,d)>0.) n=normalize(n-d*(dot(n,d)+.02)); if(n.y>.995) n=vec3(0.,1.,0.); float cs=max(-dot(n,d),.05), foot=px/mix(1.,cs,.6); Look m=lookAt(p,n,foot); bool lost=deck(p)>.08+t*.004; if(lost) n=vec3(0.,1.,0.);
    vec3 n1=n; if(dot(m.bend,m.bend)>0.){ vec3 T=along(p,n), B=abs(n.y)>.6?vec3(0.,0.,1.):vec3(0.,1.,0.); n1=normalize(n-T*m.bend.x-B*m.bend.y); }
    L=lost?vec3(.33)*lightAt(p,n,false):m.color*lightAt(p,n1,true)+m.shine; if(!lost&&m.sheen>0.){ vec3 h=normalize(gTo-d); L+=gLit*m.sheen*pow(max(dot(n1,h),0.),m.sharp)*(m.sharp+8.)*.03*max(dot(n,gTo),0.); }
    // A polished floor gives the lamps back.
    float fr=min(m.gloss*(.045+.955*pow(1.-cs,5.)),1.); if(fr>.012&&!lost){ vec3 r=reflect(d,n); float t2=glance(p+n*.01,r,220.); vec3 R=vec3(0.); if(t2<1e8){ vec3 q=p+r*t2; if(deck(q)>.05+t2*.01) R=lightAt(q,n,false)*.33; else if(!(dGate.x>0.&&q.x<0.)){ vec3 n2=facing(q,.02+t2*dSize.x); Look k=lookAt(q,n2,(t+t2*2.2)*dSize.x*1.6+t2*.006); R=k.color*lightAt(q,n2,false)+k.shine; } } L=L*(1.-fr)+R*fr*1.15; } }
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
