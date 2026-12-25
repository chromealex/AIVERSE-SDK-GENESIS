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
        const char* walls[]={kFrontGlsl,kWardGlsl,kWellGlsl,kDockGlsl,kBayGlsl,kCommandGlsl,kDuctGlsl,kCoreGlsl,kGunGlsl,kSevenGlsl,kWaysGlsl}; const char* looks[]={kFrontLook,kWardLook,kWellLook,kDockLook,kBayLook,kCommandLook,kDuctLook,kCoreLook,kGunLook,kSevenLook,kWaysLook}; const bool port=level==6, own=level==0 || port || level==7, dock=level==3 || level==4;
        const std::string first=port ? std::string("#define room wayRoom\n")+kCoreGlsl+"\n#undef room\n" : "", then=port ? std::string("#define lookAt wayLook\n#define lightAt wayLight\n#define along wayAlong\n#define air wayAir\n#define rays wayRays\n")+kCoreLook+"\n#undef lookAt\n#undef lightAt\n#undef along\n#undef air\n#undef rays\n" : "";      // the port leads into the shaft of level 7
        const std::string text=std::string(kPlaceGlsl)+kBlock+n("STEPS",phone_ ? 80 : 130)+n("SHADE",phone_ ? 14 : 34)+n("MIRROR",phone_ ? 36 : 72)+n("EDGE",phone_ ? 3 : 4)+(phone_ ? "#define SHARP .3\n" : "#define SHARP .15\n")+kLiftGlsl+"\n"+kLockGlsl+"\n"+kCommonGlsl+"\n"+first+(dock ? kCraftGlsl : level==0 ? kVisitorGlsl : "")+"\n"+walls[level]+"\n"+"float deck(vec3 p){ return locks(room(p),p); }\n"+kMetalGlsl+kTools+kLiftLook+(own ? "" : kPlainGlsl)+then+(dock ? kCraftLook : level==0 ? kVisitorLook : "")+kLockLook+looks[level]+kDraw;
        if (!p.init(dev,"inside the Death Star",{text,1,1,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,false,false,behind_,false,true})) { error_=p.error(); lost_=true; return false; } return true;
    }
    bool ready(gfx::Device& dev, int level) { return want(dev,level) && rooms_[level].ready(dev); }
    /// Gives back the levels nobody is on or going to.
    void keep(gfx::Device& dev, int a, int b, int c) { for (int i=0;i<deck::kLevels;++i) if (i!=a && i!=b && i!=c && rooms_[i].valid() && !rooms_[i].broken()) { rooms_[i].shutdown(dev); rooms_[i]={}; } }
    bool broken() const { if (lost_) return true; for (const auto& p:rooms_) if (p.broken()) return true; return false; }
    const std::string& error() const { if (error_.empty()) for (const auto& p:rooms_) if (p.broken()) return p.error(); return error_; }
    static bool whole(const deck::Way& w) { return w.on() && w.eye().x>=0 && !w.gate(); }
    /// Where the camera is in the rooms; another way to look at them than walking there is from outside through the opening.
    struct Place {
        Vec eye; deck::Way::Turn axes; int hall=0; double from=0, middle=79000, rush=0; int level=0; deck::vec4 state{}, panel{8,.118f,-1,0}, lift{0,-1,-1,0}; Vec cab{}; std::array<deck::vec4,2> lock{{{0,0,0,-1},{0,0,0,-1}}};
        static Place of(const deck::Way& w) { return {w.eye(),w.axes(),w.hall(),w.from(),w.middle(),w.rush(),w.level(),w.state(),w.panel(),w.lamps(),w.inCabin(w.eye()),w.locks()}; }
    };
    void prepare(const deck::Way& w, const Frame& f, Vec sun, Rim rim={}) { prepare(Place::of(w),f,sun,rim); }
    /// sun: to the Sun in the axes of the rooms. covers: how much of the picture; the last look at a room one has left at once fades with it.
    void prepare(const Place& w, const Frame& f, Vec sun, Rim rim={}, double covers=1) {
        Frame g=f; const auto& t=w.axes; g.turn[0]={1,0,0}; g.turn[1]={0,1,0}; g.turn[2]={0,0,1};
        Lens l=Lens::of(g); l.x=t.right; l.y=t.up; l.z=t.back; Block& u=u_; const auto pack=[](Vec v, double w) { return float4{float(v.x),float(v.y),float(v.z),float(w)}; };
        u.x=pack(l.x,0); u.y=pack(l.y,0); u.z=pack(l.z,0); std::copy(l.wide,l.wide+4,&u.lens.x);
        Vec e=w.eye; e.x-=w.from; u.eye=pack(e,w.rush); u.plan={float(w.hall),float(w.from),float(w.middle),float(std::fmod(f.seconds*60,64))}; u.sun=pack(sun,sun.x<-.02 ? 1 : 0);
        level_=w.level; u.room={w.state.x,w.state.y,w.state.z,w.state.w}; u.panel={w.panel.x,w.panel.y,w.panel.z,w.panel.w}; u.lift={w.lift.x,w.lift.y,w.lift.z,w.lift.w}; u.cab=pack(w.cab,0); u.lockA={w.lock[0].x,w.lock[0].y,w.lock[0].z,w.lock[0].w}; u.lockB={w.lock[1].x,w.lock[1].y,w.lock[1].z,w.lock[1].w}; const auto& g_=deck::kGates[w.level]; u.gate=w.hall ? float4{} : float4{float(g_.wide),float(g_.high),float(g_.deep),w.level==6 ? 1.f : 0.f}; u.rim={float(rim.up),float(rim.right),float(rim.from),float(std::max(rim.soft,.01))};
        u.size={float(2*l.wide[1]/f.height),float(f.width)/float(f.height),float(std::fmod(f.seconds,3600)),float(std::clamp(covers,0.,1.))};
    }
    void draw(gfx::Device& dev) { if (u_.size.w<=0) return; rooms_[level_].use(dev); dev.setTexture(0,words(dev)); dev.setUniforms(0,&u_,sizeof u_); dev.draw(3); }
    void shutdown(gfx::Device& dev) { for (auto& p:rooms_) p.shutdown(dev); if (words_.valid()) dev.destroyTexture(words_); words_={}; }
    /// The names of the levels for the board of the lift (Lift.h): kWide x kHigh*kWords pixels, one byte each, a row a button.
    void write(std::vector<std::uint8_t> names) { names_=std::move(names); fresh_=true; }

private:
    gfx::TextureHandle words(gfx::Device& dev) {
        if (!fresh_ && words_.valid()) return words_; fresh_=false; if (words_.valid()) dev.destroyTexture(words_);
        const std::size_t whole=std::size_t(deck::lift::kWide*deck::lift::kHigh*deck::lift::kWords); if (names_.size()!=whole) names_.assign(whole,0);
        gfx::TextureDesc t; t.width=deck::lift::kWide; t.height=deck::lift::kHigh*deck::lift::kWords; t.format=gfx::PixelFormat::R8; t.data=names_.data(); t.mipmaps=true; t.label="lift words"; return words_=dev.createTexture(t);
    }
    gfx::TextureHandle words_; std::vector<std::uint8_t> names_; bool fresh_=true;
    struct Block { float4 x, y, z, lens, eye, plan, sun, size, room, gate, rim, panel, lift, cab, lockA, lockB; };
    Program rooms_[deck::kLevels]; int level_=0; bool phone_=false, behind_=false, lost_=false; Block u_{}; std::string error_;
    // dEye: in its room, w how fast; dPlan: the room, where its x counts from, the middle of the station, noise; dSun: to the Sun, w whether it can shine in; dSize: a pixel at one
    // metre, shape of the picture, seconds, cover; dRoom: Way::state(); dGate: half the width of the opening, its height, how far in the room behind it ends, 0 without one, w 1: it is round. dRim: Rim.
    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 uX,uY,uZ,uLens,dEye,dPlan,dSun,dSize,dRoom,dGate,dRim,dPanel,dLift,dCab,dLockA,dLockB; };\n";
public:
    // ShipLayer.h draws the rooms of the ship with the same two texts. SHIP: an opening may lie in the floor too, and a door gives on another room, whose picture lies under this one.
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
#ifdef SHIP
// The hangar of the ship holds a shuttle and fighters in its field, and every place the field stands in costs a browser five seconds at the first building: so the halving
// goes through the loop of the steps, and the taps round a point (probe) stand in one.
float walk(vec3 p,vec3 d,float t,float far,int steps){ float was=t, last=0., k=1.75, near=1e9, may=9., end=0.; int halves=0; bool free=true; for(int i=0;i<steps+9;i++){ float r=deck(p+d*t);
  if(halves>0){ if(r<.001) end=t; else was=t; if(++halves>9) return was; t=(was+end)*.5; continue; } if(i>=steps) return t;
  if(t-was>last+max(r,0.)&&last>0.){ t=was+last; last=0.; k=1.; continue; }
  { float w=t-was, a=(w*w+near*near-r*r)/(2.*max(w,1e-5)); if(near<1e8&&a>0.&&a<w) may=min(may,mix(sqrt(max(near*near-a*a,0.)),max(near+r-w,0.)*.5,.6)/((was+a)*dSize.x)); if(r>near) gThin=min(gThin,min(may,near/(was*dSize.x))), may=9.; near=r; }      // an edge between two steps: how near the ray came to it, counted once it is past
  if(free&&r>t*dSize.x*3.) gFree=was; else free=false;
  if(r<0.){ end=t; halves=1; t=(was+t)*.5; continue; } if(r<.0012+t*dSize.x*.7) return t+r; if(t>far) return 1e9; was=t; last=max(r,.003+t*.0025); t+=last*k; k=1.75; } return t; }
float leave(vec3 p,vec3 d,float far,out bool on){ on=false; float t=.3, was=.02, end=0.; int halves=0; float k=mix(.06,.012,smoothstep(.04,.25,d.y)); for(int i=0;i<MIRROR+9;i++){ if(halves==0&&(t>far||i>=MIRROR)) return t>far?1e9:t; if(false) return 1e9; float r=deck(p+d*t); if(halves>0){ if(r<.001) end=t; else was=t; if(++halves>9) return max(was,.02); t=(was+end)*.5; continue; } if(r<.002){ end=t; halves=1; t=(was+t)*.5; continue; } was=t; float h=d.y*t; if(h>.8){ on=true; return t; } t+=max(r,min(.02+k*(.7+t),(.82-h)/max(d.y,1e-4))); } return t; }
// here: the field at p; b: how it turns within the pixel; the normal from four taps e away.
vec3 probe(vec3 p,float e,float px,out float here,out vec2 b){ vec3 g=vec3(0.); here=0.; b=vec2(0.); for(int i=0;i<9;i++){ vec3 q=vec3(0.); if(i<4) q=vec3(i==0||i==3?1.:-1.,i==2||i==3?1.:-1.,i==1||i==3?1.:-1.); else if(i>4) q=(i<7?uX.xyz:uY.xyz)*(i==5||i==7?px*.6:-px*.6);
  float r=deck(p+(i<4?q*e:q)); if(i<4) g+=q*r; else if(i==4) here=r; else if(i<7) b.x+=r; else b.y+=r; } b-=2.*here; return normalize(g); }
#else
// A mirror ray leaves a floor, which would hold it back for long: its steps grow with its way, and a step too far is taken back.
float back(vec3 p,vec3 d,float was,float t){ for(int j=0;j<9;j++){ float m=(was+t)*.5; if(deck(p+d*m)<.001) t=m; else was=m; } return was; }
// Steps are longer than the free ball by three quarters; where the next ball does not touch the last one, the step is taken back.
float walk(vec3 p,vec3 d,float t,float far,int steps){ float was=t, last=0., k=1.75, near=1e9, may=9.; bool free=true; for(int i=0;i<steps;i++){ float r=deck(p+d*t);
  if(t-was>last+max(r,0.)&&last>0.){ t=was+last; last=0.; k=1.; continue; }
  { float w=t-was, a=(w*w+near*near-r*r)/(2.*max(w,1e-5)); if(near<1e8&&a>0.&&a<w) may=min(may,mix(sqrt(max(near*near-a*a,0.)),max(near+r-w,0.)*.5,.6)/((was+a)*dSize.x)); if(r>near) gThin=min(gThin,min(may,near/(was*dSize.x))), may=9.; near=r; }      // an edge between two steps: how near the ray came to it, counted once it is past
  if(free&&r>t*dSize.x*3.) gFree=was; else free=false;
  if(r<0.) return back(p,d,was,t); if(r<.0012+t*dSize.x*.7) return t+r; if(t>far) return 1e9; was=t; last=max(r,.003+t*.0025); t+=last*k; k=1.75; } return t; }
// The first steps of a mirror ray, beside the floor it leaves. on: it is free of it and walks on from here.
float leave(vec3 p,vec3 d,float far,out bool on){ on=false; float t=.3, was=.02, k=mix(.06,.012,smoothstep(.04,.25,d.y)); for(int i=0;i<MIRROR;i++){ if(t>far) return 1e9; float r=deck(p+d*t); if(r<.002) return max(back(p,d,was,t),.02); was=t; float h=d.y*t; if(h>.8){ on=true; return t; } t+=max(r,min(.02+k*(.7+t),(.82-h)/max(d.y,1e-4))); } return t; }
vec3 facing(vec3 p,float e){ vec3 g=vec3(0.); for(int i=0;i<4;i++){ vec3 q=vec3(i==0||i==3?1.:-1.,i==2||i==3?1.:-1.,i==1||i==3?1.:-1.); g+=q*deck(p+q*e); } return normalize(g); }
#endif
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
// How far in the opening a point (y,z) of its plane is, metres, and how much of the Sun comes to it past what stands outside.
#ifdef SHIP
// dGate: half the width of the opening, its height or its length along x, where it starts there, w 1: it lies in the floor. dPlan.x 1: the room is seen through its door, z: how bright.
bool beyond(vec3 q){ return dGate.x>0.&&(dGate.w>.5?q.y<0.:q.x<0.); }
float within(vec3 g){ return dGate.w>.5?min(min(g.x-dGate.z,dGate.z+dGate.y-g.x),dGate.x-abs(g.z)):min(min(g.y,dGate.y-g.y),dGate.x-abs(g.z)); }
float shone(vec3 g){ return 1.; }
float gateAt(vec3 e,vec3 d){ return dGate.w>.5?-e.y/d.y:-e.x/d.x; }
// Where a ray leaves the room: by an open door or by the opening.
float leaves_(vec3 e,vec3 d){ float t=doorOut(e,d); if(dGate.x>0.&&!beyond(e)&&(dGate.w>.5?d.y<0.:d.x<0.)) t=min(t,gateAt(e,d)); return t; }
vec3 sunIn(vec3 p,vec3 q,vec3 n,bool s){ if(dGate.x<=0.||dSun.w<.5) return vec3(0.); float c=dot(n,dSun.xyz), t=gateAt(p,dSun.xyz); if(c<=0.||t<=0.) return vec3(0.); float in_=smoothstep(-.12,.12,within(p+dSun.xyz*t)); return in_>0.?vec3(3.3,3.05,2.7)*c*in_*(s?shade(q+n*.05,dSun.xyz,t,26.):1.):vec3(0.); }
#else
bool beyond(vec3 q){ return dGate.x>0.&&q.x<0.; }
float within(vec3 g){ return dGate.w>.5?dGate.x-length(vec2(g.y-dGate.y*.5,g.z)):min(min(g.y,dGate.y-g.y),dGate.x-abs(g.z)); }
float shone(vec3 g){ return smoothstep(-dRim.w,dRim.w,dRim.x*g.y+dRim.y*g.z+dRim.z); }
// The Sun through the opening. q: a hand off the wall.
vec3 sunIn(vec3 p,vec3 q,vec3 n,bool s){ if(dGate.x<=0.||dSun.w<.5) return vec3(0.); float c=dot(n,dSun.xyz), t=-p.x/dSun.x; vec3 g=p+dSun.xyz*t; float e_=dGate.w>.5?.02:.12, in_=smoothstep(-e_,e_,within(g))*shone(g); return c>0.&&in_>0.?vec3(3.3,3.05,2.7)*c*in_*(s?shade(q+n*.2,dSun.xyz,t,26.):1.):vec3(0.); }
#endif
)";
    static constexpr const char* kDraw=R"(
// One ray. at: from the middle of the pixel, in pixels.
#ifdef SHIP
#define lookAll lookAt      // the rooms of a ship have no locks (Lock.h)
#define lightAll lightAt
#endif
vec4 look(vec2 at,float from){
  gThin=9.; vec2 c=(vUv*2.-1.-uLens.zw)*uLens.xy+at*dSize.x; vec3 d=normalize(uX.xyz*c.x+uY.xyz*c.y-uZ.xyz), e=dEye.xyz; float t0=.02, cover=dSize.w, jit=dots(gl_FragCoord.xy+dPlan.w*5.588);
#ifdef SHIP
  gl_FragDepth=0.; if(dPlan.x>.5){ t0=doorIn(e,d); if(t0<0.) return vec4(0.); t0+=.001; }
  else if(beyond(e)){ float in_=dGate.w>.5?d.y:d.x; if(in_<1e-4) return vec4(0.); t0=gateAt(e,d); float px=t0*dSize.x; in_=within(e+d*t0); cover*=smoothstep(-px,px,in_); if(cover<=0.) return vec4(0.); gl_FragDepth=lensDepth(t0,lensAlong(d)); t0+=.001; }      // as far as the opening: what stands before it hides the room
#else
  if(dGate.x>0.&&e.x<0.){ if(d.x<1e-4) return vec4(0.); t0=-e.x/d.x; vec3 q=e+d*t0; float px=t0*dSize.x, in_=within(q); cover*=smoothstep(-px,px,in_); if(cover<=0.) return vec4(0.); }
#endif
  float far=dPlan.x>1.5?17000.:1500.;
#ifdef SHIP
  float out_=leaves_(e,d);
#else
  float out_=dGate.x>0.&&d.x<0.?-e.x/d.x:1e9; if(e.x<0.) out_=1e9;
#endif
  vec3 L=vec3(0.), E=e, D=d, N=vec3(0.,1.,0.); float t=1e9, thin=9., free=0., bent=0., fr=0.; bool away_=false;
  // Twice the same way: what the ray meets, then what a polished floor gives back of it. Every wall and lamp stands once in the program; written out twice and more, it took a card minutes to build.
  for(int k=0;k<2;k++){ bool first=k==0, on=true; float u=max(t0,from); if(!first) u=leave(E,D,220.,on); if(on&&u<1e8) u=walk(E,D,u,first?min(far+t0,out_):220.,STEPS);
    if(first){ thin=gThin; free=gFree; t=u; away_=out_<far&&(t>=out_-.02||t>1e8); if(away_) t=out_; }      // through the opening: the scene outside stands there already
    if(u>1e8||away_) break; vec3 p=E+D*u; if(!first&&beyond(p)) break; float px=u*dSize.x;
    if(first){ gNear=px; for(int i=0;i<12;i++){ float r=deck(p); p+=D*max(r,0.); if(r<px*.06) break; } }     // along a wall seen edge on the last hand's breadth is metres long
#ifdef SHIP
    float here; vec2 b; vec3 n=probe(p,first?max(.002,px*.7):.02+px,px,here,b); bool lost=here>(first?.08+u*.004:.05+u*.01); float cs=1.;
    if(first){
#else
    float here=deck(p); bool lost=here>(first?.08+u*.004:.05+u*.01); vec3 n=facing(p,first?max(.002,px*.7):.02+px); float cs=1.;
    if(first){ vec2 b=vec2(-2.*here); for(int i=0;i<4;i++){ float o_=deck(p+(i<2?uX.xyz:uY.xyz)*(i==0||i==2?px*.6:-px*.6)); if(i<2) b.x+=o_; else b.y+=o_; }
#endif
      bent=max(abs(b.x),abs(b.y))/px; if(dot(n,D)>0.) n=normalize(n-D*(dot(n,D)+.02)); if(n.y>.995) n=vec3(0.,1.,0.); cs=max(-dot(n,D),.05); }
    gMirror=!first; Look m=lookAll(p,n,first?px/mix(1.,cs,.6):(t+u*2.2)*dSize.x*1.6+u*.006); gMirror=false; if(lost){ n=N; m.color=vec3(.33); m.shine=vec3(0.); m.sheen=m.gloss=0.; m.bend=vec2(0.); }
    vec3 n1=n; if(first&&dot(m.bend,m.bend)>0.){ vec3 T=along(p,n), B=abs(n.y)>.6?vec3(0.,0.,1.):vec3(0.,1.,0.); n1=normalize(n-T*m.bend.x-B*m.bend.y); }
    vec3 l=m.color*lightAll(p,n1,first&&!lost)+m.shine; if(!first){ L+=l*fr*1.15; break; } L=l; if(m.sheen>0.){ vec3 h=normalize(gTo-D); L+=gLit*m.sheen*pow(max(dot(n1,h),0.),m.sharp)*(m.sharp+8.)*.03*max(dot(n,gTo),0.); }
    // A polished floor gives the lamps back.
    fr=min(m.gloss*(.045+.955*pow(1.-cs,5.)),1.); if(fr<=.012) break; L*=1.-fr; N=n; E=p+n*.01; D=reflect(D,n1)+n*((jit-.5)*min(.013,.15/max(t,1.))); if(D.y*n.y<.004) D.y=.004*n.y; }
  // A thin haze: how far one sees tells how large it is.
  vec4 haze_=air(e); float mist=1.-exp(-(t<1e8?t-t0:far)/haze_.w); vec3 glow=haze_.rgb; if(!away_) L=mix(L,glow,mist);
  L+=rays(e,d,t);
#ifndef SHIP
  if(dGate.x>0.&&dSun.w>.5&&e.x<dGate.z){ float s=0., far_=min(t<1e8?t:1e9,t0+130.); for(int i=0;i<10;i++){ vec3 q=e+d*(t0+(far_-t0)*(float(i)+jit)*.1); float u=-q.x/dSun.x; vec3 g=q+dSun.xyz*u; if(q.x>0.&&u>0.) s+=smoothstep(-.6,.6,within(g))*shone(g); } L+=vec3(1.,.95,.86)*s*.1*(far_-t0)*.0011*(away_?smoothstep(4.,70.,e.x)*.6:1.); }      // near the opening the sky is as black as outside
#else
  L*=dPlan.z;
#endif
  L/=1.+.28*max(L.r,max(L.g,L.b)); if(!away_) L+=(jit-.5)*.0012; gThin=thin; gFree=free; gBent=bent; 
#ifdef SHIP
  if(away_) return vec4(vec3(0.),1.-dPlan.z)*cover;
#endif
  return vec4(rtsEncodeScene(max(L,vec3(0.))),away_?0.:1.)*cover; }
// Where a wall ends or turns within the pixel one ray would flicker with every move of the camera: there it is the mean of EDGE rays.
void main(){
  vec4 sum=vec4(0.); float n=0., from=0.; vec2 at=vec2(0.);
  for(int i=0;i<EDGE;i++){ sum+=look(at,from); if(i==0) from=gFree; n+=1.; if(i==0&&gThin>2.&&gBent<.05&&dot(fwidth(sum.rgb),vec3(1.))<SHARP) break; float a=float(i)*2.0943951+.4; at=vec2(cos(a),sin(a))*.38; }
  o=sum/n; }
)";
};
} // namespace genesis::world
