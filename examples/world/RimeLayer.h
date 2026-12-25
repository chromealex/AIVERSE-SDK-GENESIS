#pragma once
// The picture of the place on Mann (Rime.h): rays through the field of RimeField.h, no meshes and no textures. Pale day above the ice, blue in its cracks, under it
// only what falls through the holes and a lamp at the camera.
#include "Rime.h"
#include "Layer.h"
#include "Volume.h"

namespace genesis::world {

class RimeLayer {
public:
    /// behind: built behind the picture, nothing is drawn before ready().
    bool init(gfx::Device& dev, bool phone=false, bool behind=false) {
        const auto n=[](const char* k, int v) { return std::string("#define ")+k+" "+std::to_string(v)+"\n"; };
        const auto text=[&](int wet) { return std::string(kPlaceGlsl)+kBlock+n("WET",wet)+n("STEPS",phone ? 110 : 190)+n("SHADE",phone ? 14 : 28)+n("GLOW",phone ? 10 : 20)+rime::kNumbersGlsl+rime::kRimeGlsl+"\n"+kRoom; };
        // The brine apart: Direct3D builds one program that holds both twice as long.
        for (int i=0;i<2;++i) if (Program& p=i ? brine_ : room_; !p.init(dev,i ? "the brine of Mann" : "the glacier of Mann",{text(i),1,1,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,false,false,behind})) { error_=p.error(); return false; }
        deep_=!behind;
        const auto n4=rime::Numbers::texels(); gfx::TextureDesc d; d.width=rime::Numbers::kWide; d.height=rime::Numbers::kHigh; d.format=gfx::PixelFormat::RGBA8; d.filter=gfx::Filter::Nearest; d.repeat=false; d.data=n4.data(); d.label="numbers of the glacier"; numbers_=dev.createTexture(d);
        if (!numbers_.valid()) error_=std::string("the glacier of Mann: ")+dev.lastError(); return numbers_.valid();
    }
    /// Ask once a frame, also while the glacier is drawn: the brine is built after it.
    bool ready(gfx::Device& dev) { const bool on=room_.ready(dev); if (on && !deep_) deep_=brine_.ready(dev); return on; }
    bool broken() const { return room_.broken(); }
    const std::string& error() const { return error_.empty() ? room_.error() : error_; }
    /// To the Sun, axes of the place: it stands low over the valley, and the place is where it does (World::glacierAt).
    static Vec sun() { return planet::normalize(Vec{-.62,.30,.725}); }
    /// covers: how much of the picture; the planet turns into it, a light mist between them, and comes back.
    void prepare(const rime::Way& w, const Frame& f, double covers=1) {
        Frame g=f; const auto t=w.axes(); g.turn[0]={1,0,0}; g.turn[1]={0,1,0}; g.turn[2]={0,0,1};
        Lens l=Lens::of(g); l.x=t.right; l.y=t.up; l.z=t.back; Block& u=u_; const auto pack=[](Vec v, double k) { return float4{float(v.x),float(v.y),float(v.z),float(k)}; };
        u.x=pack(l.x,0); u.y=pack(l.y,0); u.z=pack(l.z,0); std::copy(l.wide,l.wide+4,&u.lens.x); Vec e=w.eye(); wet_=deep_ && e.y<kTable; if (!wet_) e.y=std::max(e.y,kTable+.4); u.eye=pack(e,w.lamp());      // until the brine is built one stays above it
        u.plan={float(w.on() ? w.mist() : std::max(w.mist(),.6*(1-covers))),float(std::clamp(covers,0.,1.)),0,float(std::fmod(f.seconds*60,64))};
        u.sun=pack(sun(),e.y>-60 ? 0 : field_.hole({float(e.x),float(e.y),float(e.z)})); u.size={float(2*l.wide[1]/f.height),float(std::fmod(f.seconds*60,64)),float(std::fmod(f.seconds,3600)),1.06f};
    }
    void draw(gfx::Device& dev) { if (u_.plan.y<=0) return; (wet_ ? brine_ : room_).use(dev); dev.setTexture(0,numbers_); dev.setUniforms(0,&u_,sizeof u_); dev.draw(3); }
    void shutdown(gfx::Device& dev) { room_.shutdown(dev); brine_.shutdown(dev); drop(dev,numbers_); }

private:
    struct Block { float4 x, y, z, lens, eye, plan, sun, size; };
    static constexpr double kTable=-1150;
    Program room_, brine_; bool deep_=false, wet_=false; rime::Field field_; gfx::TextureHandle numbers_; Block u_{}; std::string error_;
    // rEye: in the place, w the lamp at the camera; rPlan: the mist it comes out of, how much of the picture; rSun: to the Sun, w: the eye's metres from the wall of a hole; rSize: a pixel at one metre, noise, seconds, brightness.
    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 uX,uY,uZ,uLens,rEye,rPlan,rSun,rSize; };\n";
    static constexpr const char* kRoom=R"(
in vec2 vUv; layout(location=0) out vec4 o;
const vec3 SKY=vec3(.80,.80,.78), SUN=vec3(1.,.93,.84), MILK=vec3(1.17,1.10,1.01), DEEP=vec3(.05,.30,.46); const float TABLE=-1150., LAMPY=.75; const bool wet=WET==1;
float dots(vec2 q){ return fract(52.9829189*fract(dot(q,vec2(.06711056,.00583715)))); }
float fbm(vec2 q,int s){ return flat2(q.x,q.y,s)*.52+flat2(q.x*2.1+7.,q.y*2.1,s+1)*.27+flat2(q.x*4.3,q.y*4.3+3.,s+2)*.14+flat2(q.x*9.1,q.y*9.1,s+3)*.07; }
// The compiler of Direct3D unrolls every loop whose length it knows: NONE is 0, but it cannot know that.
#define NONE int(rPlan.z)
// One even milky sheet, a little rosy at the horizon; where the Sun is one can only guess.
vec3 sky(vec3 d){ d.y=max(d.y,.0); float up=min(d.y,1.), c=max(dot(d,rSun.xyz),0.); vec3 L=mix(MILK*vec3(1.,.985,.97),vec3(1.00,.945,.875),pow(up,.7)); vec2 q=d.xz/(d.y+.30); float veil=fbm(q*1.1+3.,81); return L*(.90+.18*mix(.5,veil,smoothstep(0.,.12,d.y)))+SUN*.13*pow(c,5.); }
// Daylight that comes down a hole: at p, from the hole of one square. A tall pit sends it straight down.
float beam(vec3 p,float d,float r){ float down=max(-p.y-220.,0.), w=r*(1.+down*min(.0009,.09/r)); return (1.-smoothstep(.30,1.05,d/w))*r*r/(w*w); }
float great(vec3 p){ return beam(p,length(p.xz),78.); }
float others(vec3 p){ vec4 q=pit(p.x,p.z); return q.z>0.&&q.w<1.5?beam(p,length(q.xy),q.z)*.8:0.; }
float shafts(vec3 p){ return max(others(p),great(p)); }
// Noise in space, so that a pattern goes round a corner without a seam.
float n3(vec3 q,int s){ vec3 i=floor(q), u=q-i; u=u*u*(3.-2.*u); int a=int(i.x), b=int(i.z), y=int(i.y); vec4 m=mix(corners(a,b,(s+y*13)&63),corners(a,b,(s+y*13+13)&63),u.y); vec2 r=mix(m.xz,m.yw,u.x); return mix(r.x,r.y,u.z); }
// Patterns of the four sizes that the look of a place asks for. how: 0 above, 1 under the ice, 2 in the brine; near1, near2: how much is left of the small ones.
vec4 walls(vec3 p,int how,float px,float near1,float near2){ vec4 o=vec4(.5);
  for(int j=0;j<4+NONE;j++){ vec2 k=vec2(3.1), at=vec2(0.); float left=1.; int s=99;
    if(j==0){ k=vec2(how==0?.037:how==1?.05:.23); s=how==2?5:91; } else if(j==1){ k=vec2(how==0?.34:how==1?.4:1.4); if(how==2) at=vec2(3.); else left=near2; s=how==2?9:95; } else if(how==2) break; else if(j==2) left=near1;
    else if(how==0){ k=vec2(17.); s=70; left=1.-smoothstep(.008,.05,px); } else { k=vec2(.021,.06); at=vec2(11.); s=98; }
    if(left<=0.) continue; vec3 q=p*k.xyx+at.xyx; float v=-.5;
    for(int i=0;i<4+NONE;i++) v+=n3(i==0?q:i==1?q*2.13+7.:i==2?q*4.37+3.:q*9.1,s+(i==0?0:i==1?5:i==2?11:17))*(i==0?.50:i==1?.27:i==2?.15:.08);
    v=mix(.5,clamp(v*1.35+.5,0.,1.),left); if(j==0) o.x=v; else if(j==1) o.y=v; else if(j==2) o.z=v; else o.w=v; }
  return o; }
// The normal bent by small bumps, each size only while it is wider than a pixel.
vec3 rough(vec3 p,vec3 n,float px,float most,float tall,int s){ vec3 g=vec3(0.); const float e=.22; for(int i=0;i<4+NONE;i++){ float f=pow(2.7,float(i))*most, w=1.-smoothstep(.12,.45,px*f); if(w<=0.) break; vec3 q=p*f; float h=0.;
    for(int j=0;j<4+NONE;j++){ vec3 a=j==0?vec3(0.):j==1?vec3(1.,0.,0.):j==2?vec3(0.,1.,0.):vec3(0.,0.,1.); float v=n3(q+a*e,s+i*7); if(j==0) h=v; else g+=a*(v-h)*w/e; } } g-=n*dot(g,n); return normalize(n-g*tall); }
// Small bubbles cut open by the surface. xyz: the normal in them, w: how deep one is, 0 beside them.
vec4 bubbles(vec3 p,vec3 n,float px){ float deep=0., crowd=smoothstep(.62,.35,n3(p*.33,17)); for(int i=0;i<4+NONE;i++){ float c=1.05*pow(.44,float(i)); if(px>c*.10) break; vec3 q=p/c+float(i)*5.3; q+=(vec3(n3(q*1.7,3),n3(q*1.7+9.,8),n3(q*1.7+17.,12))-.5)*.30; vec3 k=floor(q); vec4 l=corners(int(k.x)+int(k.y)*17,int(k.z)-int(k.y)*29,46+i); if(l.w<.30+.45*crowd) continue; float r=.10+.34*(l.w-.3); vec3 v=q-k-r-l.xyz*(1.-2.*r); float d=length(v)/r; if(d<1.){ float in_=sqrt(1.-d*d); n=normalize(mix(n,-v/r+n*.25,smoothstep(1.,.82,d))); deep=max(deep,smoothstep(0.,.5,in_)); } } return vec4(n,deep); }
// Thin ribs that the ice has drawn out along its flow, a hand high: they break the round backs of the folds near the eye. The normal bent by them.
float ribbed(vec2 v,float px){ vec4 q=bent(v.x,v.y); float a=flat2(q.x*.05,q.y*.31,59)-.5; return (flat2(q.x*.085+a,q.y*.95+a*2.6,60)*.62+(px<.12?flat2(q.x*.21+a,q.y*2.7+a*3.,61)*.26:.13))*(.35+1.3*flat2(q.x*.019,q.y*.033,62)); }
vec3 combed(vec3 p,vec3 n,float px){ float w=1.-smoothstep(.10,.38,px); if(w<=0.) return n; float e=.10+px*.8, h=0.; vec3 g=vec3(0.); for(int i=0;i<3+NONE;i++){ vec2 a=i==0?vec2(0.):i==1?vec2(1.,0.):vec2(0.,1.); float v=ribbed(p.xz+a*e,px); if(i==0) h=v; else g+=vec3(a.x,0.,a.y)*(v-h)/e; } g-=n*dot(g,n); return normalize(n-g*w*.95); }
struct Look { vec3 color; float clear, wet, bump; };       // clear: how much light goes on inside it
// Above: grey matt ice, lighter on the tops of its folds; ash lies in the grooves, in patches on the slopes and in thin lines drawn out with the ice.
Look over(vec3 p,vec3 n,float px,float near2,vec4 w,float cloud_){
  Look m; m.wet=.03; m.bump=1.; float a=w.x, b=w.y, c=w.z, g=w.w;
  if(p.y>60.&&cloud_<.8+px*2.){      // a frozen cloud: old layers, each with its own dust, bare ice where a piece broke off
    float layer=flat2(p.y*.085+a*5.,(p.x+p.z)*.006,92)*.6+flat2(p.y*.31+a*9.+b*2.,(p.x+p.z)*.013,93)*.4; float dust=smoothstep(.24,.66,layer*.38+b*.44+a*.26+n.y*.14); m.color=mix(vec3(.130,.142,.152),vec3(.56,.555,.54),dust)*(.55+.9*c); m.color=mix(m.color,vec3(.25,.36,.43)*(.6+.8*b),smoothstep(.52,.70,a)*(1.-abs(n.y))*.75); m.clear=.18; return m; }
  vec4 q=bent(p.x,p.z), f=folds(q); float up=1.-px/(px+.9), crease=0., crack=0.; if(near2>0.){ vec4 s=fine(q,f); crease=s.z*near2; crack=s.y*near2; }
  float groove=smoothstep(.34,.02,f.x)*.62+smoothstep(.40,.03,f.y)*.80+smoothstep(.46,.04,f.z)*.66*up+smoothstep(.12,.75,crease)*.55+crack;
  float line=flat2(q.x*.045+a*3.,q.y*1.15+b*1.6,97)*.55+flat2(q.x*.11,q.y*3.7+c,98)*.45; float patch_=smoothstep(.46,.74,a*.62+b*.24+(1.-n.y)*.55);
  float ash=clamp(groove*(.55+.9*b)+patch_*(.42+.5*b)+smoothstep(.56,.80,line)*near2*(.30+.50*(1.-f.y)),0.,1.); ash*=.62+.76*c; ash=clamp(ash+(g-.5)*1.5*(ash+.12)+(c-.5)*.35*smoothstep(.1,.4,ash),0.,1.);
  float top=smoothstep(.72,1.,f.y)*smoothstep(.55,.95,n.y+(b-.5)*.3)*(.35+.65*f.x);
  m.color=mix(vec3(.250,.285,.298),vec3(.60,.625,.61),clamp(top*.80+(b-.5)*.8+.12,0.,1.))*(.30+.60*c+.80*g); ash=mix(ash,ash*ash*(3.-2.*ash),.7); m.color=mix(m.color,vec3(.034,.041,.044)*(.4+1.1*c+.9*g),ash*.93); m.color*=.42+.58*smoothstep(-.1,.75,min(f.y,f.x*1.3))*(1.-.35*groove); m.color*=mix(.92,1.42,smoothstep(.38,.68,flat2(p.x*.0047+3.,p.z*.0061,63)));
  float in_=smoothstep(1.2,9.,swellFar(p.x,p.z,side(p.x,p.z))+f.w-p.y), thin=smoothstep(-.3,.7,open(p.x,p.z)); m.color=mix(m.color,mix(vec3(.050,.082,.090),vec3(.15,.26,.28),b),max(thin*in_,in_*.55)*.75); if(in_>0.) m.color*=mix(1.,.62+.76*flat2(p.y*.42+a*3.+b*3.,(p.x-p.z)*.012,94),in_*near2); m.clear=(1.-ash)*(.10+.5*in_*thin); m.wet=.05*(1.-ash); return m; }
Look lookAt(vec3 p,vec3 n,float px,float near2,vec4 w4,float cloud_){
  if(p.y>-60.) return over(p,n,px,near2,w4,cloud_); Look m; m.wet=.04; m.bump=1.;
  float rk=min(pillar(p),(p.y-bed(p.x,p.z))*.5); bool stone=rk<(vault(p.x,p.z)-p.y)*.6&&p.y<-255.;
  float a=w4.x, b=w4.y, c=w4.z;
  if(stone){ float layer=flat2(p.y*.09+a*5.,(p.x-p.z)*.006,92); m.color=mix(vec3(.016,.017,.020),vec3(.098,.094,.090),smoothstep(.25,.95,b*.7+layer*.5))*(.45+1.1*c)*(.7+.6*a); m.clear=0.; m.wet=.10; float snow=smoothstep(.62,.80,n.y+(b-.5)*.35)*.62; m.color=mix(m.color,vec3(.74,.78,.82),snow); m.clear=snow*.4; return m; }
  // Ice of a glacier: grey and white, blue where it is clear, ash of old falls in bands across its way.
  float w=crackAt(p.x,p.z)*.0135+flat2(p.x*.006,p.z*.006,93)*1.6+p.y*.021, f=w-floor(w), ash=smoothstep(.10,.32,f)*smoothstep(.62,.36,f)*(.55+.75*a); ash=max(ash,.9*smoothstep(.56,.72,fbm(vec2(w*.30+p.z*.0021,p.z*.0105-p.x*.0047+flat2(p.x*.011,p.z*.011,90)*1.1)+p.y*.004,96))); ash*=smoothstep(.12,.62,ash+(b-.5)*.9+(c-.5)*.45);
  float fine=smoothstep(.55,.8,flat2(w*23.,p.z*.02,97))*near2*.5; ash=clamp(max(ash,fine*ash*2.),0.,1.)*.09;
  float in_=1., clear_=smoothstep(.35,.65,w4.w);
  m.color=mix(vec3(.60,.65,.69),vec3(.80,.83,.85),b)*(.80+.35*c); float year=flat2(p.y*1.3+a*14.,dot(p.xz,vec2(.021,.017)),94)*near2+.5*(1.-near2); m.color*=.80+.40*year; m.color=mix(m.color,vec3(.30,.50,.62),(.25+.45*in_)*clear_+.20*in_); m.color=mix(m.color,vec3(.046,.060,.070)*(.6+.9*c),ash); m.clear=1.-ash; m.wet=mix(.18,.04,ash); return m; }
// The walls of a hole: the sky they still see through its mouth, less and less on the way down, and what has come through the ice, bluer the deeper.
vec3 blue(vec3 p,vec3 n,Look m,float a){ float h=max(-p.y,0.), r=max(pit(p.x,p.z).z,9.)*1.35, o=1./(1.+h*h/(r*r)); return m.color*SKY*1.05*o*(.35+.65*a)*(.75+.35*max(n.y,0.))+(.30+.70*m.clear)*vec3(.46,.53,.55)*exp(-(h+4.)*vec3(.0235,.0135,.0105))*(.16+.36*a); }
#if WET==1
bool stony(vec3 p){ return p.y-bed(p.x,p.z)<porous(p)*2.; }
#else
bool stony(vec3 p){ return false; }
#endif
// Where its surface sends the look on to.
vec3 ripple(vec3 p,vec3 d){ vec2 w=vec2(flat2(p.x*.05+rSize.z*.012,p.z*.05,140)-.5,flat2(p.x*.05,p.z*.05-rSize.z*.012,141)-.5)*.045; vec3 r=reflect(d,normalize(vec3(w.x,1.,w.y))); r.y=max(r.y,.01); return normalize(r); }
// What a look met. p, v, t: where it came from, which way and how far (from the brine, when it was sent on there); at: the point; g: the wall there; n, b: with its small bumps;
// to: to the light; a: how open the point is, s: its share of the light, thin: how thin the ice is, here: metres from the wall of a hole, cloud: from a frozen cloud.
struct Met { vec3 p, v, at, n, b, to; vec3 g; float t, foot, a, s, thin, here, cloud; bool met, cut, full, pale; };
// Direct3D writes every call of a function out in full, and rime() is long: so it is asked for in ONE place, in one loop that goes to the wall, around the point that is
// met and from there to the light. In three places its compiler took 40 s, so it takes 7 (tools/bench/shader_build.mjs tells). sea: metres to the brine; wet: the eye is in it.
Met look(vec3 e,vec3 d,float far,float sea){
  Met m; m.p=e; m.v=d; m.at=e; m.n=m.b=m.g=m.to=vec3(0.,1.,0.); m.t=.05; m.foot=0.; m.a=.7; m.s=.7; m.thin=0.; m.here=-200.; m.cloud=1e9; m.met=m.cut=m.pale=false; m.full=true;
  int part=0, k=0, steps=wet?STEPS/2:STEPS; float was=m.t, hi=0., gone=0., reach=far, w=.5, go=.4, soft=3.2, size=0.; vec3 sum=vec3(0.,1e-7,0.), off=e; bool top=true, dim=false;
  for(int i=0;i<STEPS+STEPS/2+SHADE+26+NONE;i++){
    vec3 q=m.at, c=vec3(0.); float h=0.;
    if(part==0){ rAway=m.t; q=m.p+m.v*m.t; } else if(part==1){ h=(was+hi)*.5; q=m.p+m.v*h; }                       // to the wall; then the last step is halved seven times
    else if(part==2){ c=k==0?vec3(1.,-1.,-1.):k==1?vec3(-1.,-1.,1.):k==2?vec3(-1.,1.,-1.):vec3(1.); q+=c*size; }      // its slope
    else if(part==3){ h=(wet?.35:.7)*pow(2.7,float(k)); q+=m.n*h; } else if(part==4) q-=m.n*1.6; else q=off+m.to*go;      // four looks around, one inside, then to the light
    float r=rime(q); bool end=false;
    if(part==0){ if(r<0.){ hi=m.t; part=1; k=0; } else if(r<.002+m.t*rSize.x*.7){ end=true; m.met=true; } else { was=m.t; m.t+=max(r,.01+m.t*.0025); if(++k>=steps){ end=true; m.met=m.t<=1800.; } else if(m.t>reach) end=true; } }
    else if(part==1){ if(r<0.) hi=h; else was=h; if(++k==7){ m.t=was; end=true; m.met=true; } }
    else if(part==2){ sum+=c*r; if(++k==4){ part=3; k=0; m.n=normalize(sum); if(!wet&&dot(m.n,m.v)>0.) m.n=normalize(m.n-m.v*(dot(m.n,m.v)+.02)); m.b=m.g=m.n;
#if WET==0
        // Where the light comes from, and is it worth a shadow: down a hole there is only what the sky sends.
        m.pale=!top&&m.here>-12.&&m.at.y>-330.; dim=!m.pale; m.s=top?.7:.6; m.to=top?rSun.xyz:normalize(vec3(-m.at.x,max(-300.-m.at.y,20.),-m.at.z)); reach=top?700.:length(vec3(m.at.x,-300.-m.at.y,m.at.z))*.9; soft=top?3.2:7.;
#endif
        if(!m.full) break;
        bool stone=wet&&stony(m.at); m.b=rough(m.at,m.n,m.foot,wet?(stone?.8:.6):top?.62:.35,wet?(stone?.40:.24):top?.30:.24,wet?(stone?30:40):20); if(!wet){ if(top&&m.at.y<200.) m.b=combed(m.at,m.b,m.foot); m.n=m.b; } off=m.at+m.n*((top?.3:.5)+m.foot); m.a=0.; m.s=1.; } }
    else if(part==3){ m.a+=w*clamp(r/(h*.42),0.,1.)/1.14; w*=.62; if(++k==4){ part=wet?4:5; if(!wet&&!dim) break; } }
    else if(part==4){ m.thin=r; break; }
    else { m.s=min(m.s,soft*r/go); if(m.s<.01){ m.s=0.; break; } go+=clamp(r*1.6,.3+go*.03,reach*.12); if(++k>=SHADE+4||go>reach) break; }
    if(end){
      if(!m.cut&&sea<(m.met?min(m.t,far):far)){ m.cut=true; m.met=false; if(wet) break; m.full=false; gone=sea; m.p=e+d*sea+vec3(0.,.3,0.); m.v=ripple(m.p,d); m.t=was=1.; reach=1700.; steps=STEPS/2; part=k=0; continue; }      // the brine: on to what is seen in it
      if(wet&&m.t>=far) m.met=false; if(!m.met) break;
      m.at=m.p+m.v*m.t; m.foot=(gone+m.t)*rSize.x; size=wet?max(.03,m.foot):max(.02,m.foot*.9); m.here=rHole; m.cloud=rCloud; part=2; k=0; top=m.at.y>-60.; } }
  m.s=clamp(m.s,0.,1.); return m; }
)"
R"(// Light that leaves that point towards the eye. day: what the surface lets into the brine.
vec3 lit(Met q,vec3 day){
  vec3 p=q.at, d=q.v, n=q.n, b=q.b, to=q.to; float px=q.foot, a=q.a, s=q.s, here=q.here, near1=1.-smoothstep(.02,.25,px), near2=1.-smoothstep(.15,1.6,px), far=length(vec3(p.x,-300.-p.y,p.z)); bool top=p.y>-60., pale=q.pale;
  vec4 w4=walls(p,wet?2:top?0:1,px,near1,near2);
#if WET==1
  to=rEye.xyz-p; float r2=dot(to,to), lamp=LAMPY*150./(r2+150.), big=w4.x, mid=w4.y; to/=sqrt(r2); vec3 cold=vec3(.88,.97,1.);
    if(stony(p)){      // rock of the bed: broken faces, frost in the joints and on what looks up
      float joint=min(abs(n3(p*vec3(.9,1.6,.9),14)-.5),abs(n3(p*vec3(2.6,3.4,2.6),23)-.5)*1.4), frost=max(smoothstep(.05,.012,joint)*.8,smoothstep(.42,.72,b.y+(mid-.5)*.8+(big-.5)*.5)); vec3 tone=mix(vec3(.030,.058,.078)*(.45+1.1*mid),vec3(.62,.74,.80)*(.75+.4*mid),frost);
      return tone*(cold*lamp*(max(dot(b,to),0.)*.95+.08)*(.35+.65*a)+day*(.25+.75*max(b.y,0.))*exp(-(TABLE-p.y)/26.)*a)+cold*lamp*frost*.10*pow(max(dot(b,to),0.),24.); }
    // Ice: light goes on inside it, thin walls let the lamp through, bubbles are dark at the bottom.
    vec4 c=bubbles(p,b,px); float thin=1.-smoothstep(.2,2.2,-q.thin), face=max(dot(c.xyz,to),0.), edge=pow(1.-max(dot(n,to),0.),3.); vec3 tone=mix(vec3(.42,.63,.71),vec3(.74,.86,.90),smoothstep(.25,.75,big*.6+mid*.4))*mix(vec3(1.),vec3(.40,.62,.70),c.w);
    vec3 L=tone*(cold*lamp*(face*.80+.10)*(.30+.70*a)+day*(.25+.75*max(n.y,0.))*exp(-(TABLE-p.y)/26.)*a); L+=vec3(.05,.25,.32)*(.25+.75*thin)*lamp*(1.-.35*c.w)*(.5+.5*a)+vec3(.16,.34,.40)*edge*lamp*.5; vec3 h=normalize(to-d); return L+cold*lamp*.30*pow(max(dot(c.xyz,h),0.),70.);
#else
  Look m=lookAt(p,q.g,px,near2,w4,q.cloud); float into=top?smoothstep(-2.,-46.,p.y)*smoothstep(-14.,-4.,here):pale?1.:0.; vec3 L=vec3(0.), hue=vec3(0.); if(into>0.) hue=blue(p,n,m,a);
  if(top){
    float in_=clamp((-p.y-14.)/50.,0.,1.), c=max(dot(n,rSun.xyz)*.8+.2,0.);
    L=m.color*(SKY*(.15+.85*a)*a*(.50+.50*n.y)*1.05+SUN*1.25*c*c*s); L+=m.color*m.clear*vec3(.10,.26,.30)*(1.-a*.6)*.8; L=L*(L+.045)/(L+.085)*1.62; L+=sky(reflect(d,n))*m.wet*pow(1.-max(-dot(n,d),0.),4.)*a;
    return mix(L*(1.-in_*.35),hue,into);
  }
  if(pale) L=hue;
  else { L=mix(.22,1.,smoothstep(-310.,-520.,p.y))*m.color*vec3(.50,.78,.92)*(max(dot(n,to),0.)*s*1.3e5/(far*far+1.3e5)*1.15+shafts(p)*max(n.y*.8+.2,0.)*2.6+.040*a+.030*a*max(-n.y,0.)); L+=m.color*m.clear*vec3(.02,.13,.20)*(a*.25+smoothstep(-420.,-300.,p.y)*.35*exp(-far/700.)); }
  to=rEye.xyz-p; float r2=dot(to,to); return L+m.color*vec3(1.,.95,.86)*rEye.w*max(dot(n,to)/sqrt(r2),0.)*900./(r2+900.)*.55; 
#endif
}
vec3 air(vec3 L,vec3 p,vec3 d,float t,float jit){
  if(p.y>-40.){ float y=p.y+d.y*t; if(y<-20.) t*=(p.y+20.)/max(p.y-y,1.); float low=exp(-max(p.y+d.y*t*.5,0.)/700.), k=1.-exp(-t*(.25+.75*low)/5200.-t*t*4.2e-7); k=max(k,smoothstep(3800.,6500.,t)); k=clamp(k,0.,1.); return mix(L,sky(vec3(d.x,max(d.y,0.),d.z))*mix(vec3(.80,.92,1.04),vec3(1.),smoothstep(.0,.75,k)),k); }
  float far=min(t,1600.), sum=0., a=dot(d.xz,d.xz)+1e-5, b=dot(p.xz,d.xz)/a, h=b*b-(dot(p.xz,p.xz)-190.*190.)/a;
  if(h>0.){ h=sqrt(h); float from=max(-b-h,0.), to=min(-b+h,far); if(to>from) for(int i=0;i<GLOW+NONE;i++){ float s=mix(from,to,(float(i)+jit)/float(GLOW)); vec3 q=p+d*s; if(q.y<-240.) sum+=(to-from)*great(q)*.27*exp(-s/900.)*(.35+1.3*flat2(q.x*.07+q.y*.004,q.z*.07,120)); } }
  for(int i=0;i<GLOW+NONE;i++){ float s=far*(float(i)+jit)/float(GLOW); vec3 q=p+d*s; if(q.y<-240.) sum+=far*.40*others(q)*exp(-s/900.); }
  L=L*exp(-t/1700.)+vec3(.004,.016,.024)*(1.-exp(-t/1700.)); return L+vec3(.55,.84,1.)*.6*(1.-exp(-sum/float(GLOW)*.0105)); }
// The brine: cold and thick, floes of porous ice on it, seams of frost between them.
// x: how much of a floe there is, y: its pores.
vec2 floes(vec3 p,float px){ vec2 q=p.xz*.028; q+=(vec2(flat2(q.x*.7,q.y*.7,131),flat2(q.x*.7+9.,q.y*.7,132))-.5)*1.7; vec2 c=floor(q); float d1=9., d2=9.; vec2 id=vec2(0.); for(int i=0;i<9+NONE;i++){ vec2 g=c+vec2(float(i%3-1),float(i/3-1)); vec2 at=g+.5+(vec2(luck(int(g.x),133,int(g.y)),luck(int(g.x),134,int(g.y)))-.5)*.8; float r=length(q-at); if(r<d1){ d2=d1; d1=r; id=g; } else if(r<d2) d2=r; }
  float seam=d2-d1, big=luck(int(id.x),135,int(id.y)), floe=smoothstep(.10,.20,seam-.25*flat2(p.x*.11,p.z*.11,136)+.10)*step(.42,big+.35*(flat2(p.x*.004,p.z*.004,137)-.5)); float pore=flat2(p.x*1.3,p.z*1.3,138)*.6+flat2(p.x*4.1,p.z*4.1,139)*.4; pore=mix(.5,pore,1.-smoothstep(.1,.6,px)); return vec2(floe,pore); }
// R: what is seen in it.
vec3 brine(vec3 p,vec3 d,vec2 fl,vec3 R){ float floe=fl.x, pore=fl.y;
  float fr=.03+.97*pow(1.-max(-d.y,0.),5.); float g=shafts(p); vec3 to=rEye.xyz-p; float r2=dot(to,to), lamp=rEye.w*900./(r2+900.)*.5*max(to.y/sqrt(r2),0.); vec3 day=vec3(.50,.78,.92)*(g*1.1*1.3+1.3e5/(dot(p.xz,p.xz)+8.5e5)*.9+.015)+lamp; vec3 water=vec3(.006,.030,.034)*day*2.+R*fr; vec3 slab=vec3(.50,.60,.63)*(.55+.75*pore)*day*(1.-.45*smoothstep(.62,.8,pore)); return mix(water,slab,floe*.92); }
// Under the brine: murk that closes in on the way down, crystals that hang in it, bridges and walls of porous ice, the light of the hollow through the surface.
// L: the wall at t metres, black if there is none; cut: the look goes out through the surface there, fl: the floes on it.
vec3 murk(vec3 e,vec3 d,float t,vec3 L,bool cut,vec2 fl,vec3 day){ float deep=clamp((TABLE-e.y)/70.,0.,1.), k=mix(1./30.,1./13.,deep);
  if(cut){ vec3 p=e+d*t; float window=smoothstep(.55,.80,d.y+.12*(flat2(p.x*.22+rSize.z*.10,p.z*.22,151)-.5)); L=mix(day*mix(.12,1.9,window),day*.10+vec3(.10,.13,.14)*fl.y*LAMPY*exp(-t*k),fl.x); }
  vec3 fog=day*vec3(.11,.36,.42)*exp(-(TABLE-e.y)/34.)*(.70+.62*d.y)+vec3(.012,.030,.034)*LAMPY; L=mix(fog,L,exp(-t*k));
  // Needles of ice that grow in it, a few millimetres to some centimetres long: more of them the deeper one is, dimmer the farther.
  for(int i=0;i<9+NONE;i++){ float s=.55*pow(1.42,float(i)); if(s>t) break; float cell=s*.11; vec3 q=(e+d*s)/cell+vec3(0.,rSize.z*.02,float(i)*7.), c=floor(q), u=q-c-.5; vec4 l=corners(int(c.x)+int(c.y)*17+i*41,int(c.z)-int(c.y)*29,56+i%4); if(l.w<.62-.32*deep) continue;
    vec4 m=corners(int(c.z)+int(c.y)*23,int(c.x)-int(c.y)*31+i*11,52+i%4); vec3 v=u-(l.xyz-.5)*.7, ax=normalize(m.xyz-.5+1e-3); v-=d*dot(v,d); ax-=d*dot(ax,d); float half_=.012+.075*m.w*m.w, one=rSize.x*s/cell, along=clamp(dot(v,ax)/max(dot(ax,ax),.02),-half_,half_), w=max(.0022,one*.55); float line=smoothstep(w*1.5,w*.4,length(v-ax*along))*min(1.,.0032/w+.25); L+=vec3(.62,.80,.86)*line*(.15+.85*m.x*m.x)*LAMPY*.55/(1.+s*.5)*exp(-s*k); }
  return L; }
void main(){
  vec2 c=(vUv*2.-1.-uLens.zw)*uLens.xy; vec3 d=normalize(uX.xyz*c.x+uY.xyz*c.y-uZ.xyz), e=rEye.xyz; float jit=dots(gl_FragCoord.xy+rSize.y*5.588), far=e.y>-60.?9000.:4200.; if(e.y>-60.&&d.y>.0) far=min(far,(1500.-e.y)/max(d.y,1e-3)+10.);
  if(wet) far=150.; float sea=(TABLE-e.y)/d.y; if(wet?d.y<=0.:d.y>=0.) sea=1e9; vec3 L=vec3(0.), day=vec3(0.); vec2 fl=vec2(0.);
  if(wet) day=vec3(.42,.72,.80)*(.22+1.1*shafts(vec3(e.x,TABLE,e.z))+.25*exp(-length(e.xz)/260.));
  Met m=look(e,d,far,sea); float t=m.met?m.t:far; if(m.met) L=lit(m,day); if(m.cut){ if(!wet) L*=exp(-min(m.t,3000.)/1300.); t=sea; fl=floes(e+d*sea,sea*rSize.x); }
#if WET==1
  L=murk(e,d,t,L,m.cut,fl,day);
#else
  if(m.cut) L=brine(e+d*t,d,fl,L); else if(!m.met){ L=e.y>-60.||d.y>0.?sky(d):vec3(0.); if(e.y<=-60.&&rSun.w<-5.) L*=.0; }
  if(!(t>=far&&e.y>-60.)) L=air(L,e,d,t,jit);
#endif
  if(rPlan.x>0.) L=mix(L,vec3(1.00,.945,.875),max(smoothstep(.72,.98,rPlan.x),1.-exp(-min(t,far)*.022*rPlan.x*rPlan.x)));
  L*=rSize.w*(1.+.5*smoothstep(-200.,-420.,e.y)); L/=1.+.25*max(L.r,max(L.g,L.b)); L+=(jit-.5)*.0012; o=vec4(rtsEncodeScene(max(L,vec3(0.)))*rPlan.y,rPlan.y); }
)";
};
} // namespace genesis::world
