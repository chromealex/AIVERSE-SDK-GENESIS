#pragma once
// What the places of Levels.h are made of and what lights them. Each text follows the tools of DeckLayer.h and gives
//   Look lookAt(p,n,px)      the wall at p          vec3 lightAt(p,n,s)      light of the lamps on it; s: with shadows
//   vec3 along(p,n)          along the wall         vec4 air(e)              colour of the haze, and how far one sees
//   vec3 rays(e,d,t)         light in the air
#include "Levels.h"

namespace genesis::world {
// Shared by them: the side of a wall that runs along x or z, a lamp that throws shadows, a plain passage.
inline constexpr const char* kPlainGlsl=R"(
vec3 along(vec3 p,vec3 n){ vec3 a=abs(n); a.x*=1.05; return a.x>a.y&&a.x>a.z?vec3(0.,0.,1.):vec3(1.,0.,0.); }
vec3 rays(vec3 e,vec3 d,float t){ return vec3(0.); }
float gKeep=0.;
vec3 lampAt(vec3 p,vec3 n,vec3 at,vec3 tone,float wide,bool s,float soft){ vec3 v=at-p; float d=length(v); v/=max(d,.05); float c=dot(n,v); if(c<=0.) return vec3(0.); float k=wide/(d*d+wide)*(s?shade(p+n*(.02+gNear),v,max(d-.45,.1),soft):1.); if(k*c>gKeep){ gKeep=k*c; gTo=v; gLit=tone*k; } return tone*(k*c); }
vec3 passageLight(vec3 p,vec3 n,float a,float x){ gTo=normalize(vec3(-x,2.9-p.y,-p.z*.8)); gLit=COOL*.8; return COOL*a*a*(.26+.80/(1.+x*x*1.2)*(.6+.4*abs(n.z)))*(.72+.28*n.y+.2*abs(n.z)); }
Look passageLook(vec3 p,vec3 n,float px,float x){ Look m; m.shine=vec3(0.); m.gloss=0.; m.bend=vec2(0.); m.sheen=.16; m.sharp=60.; vec3 a=abs(n); vec2 k=plates(p.xy,vec2(1.5,1.),px,111); m.color=vec3(.215,.22,.23)*(1.+k.x*.45)*(1.-.65*k.y);
  if(n.y>.7){ m.color=vec3(.022)*(1.+k.x*.5); m.gloss=.75; return m; } if(n.y<-.7){ m.shine=COOL*mark(max(abs(p.z)-.36,abs(x)-.60),.03,px)*1.9; return m; }
  later(p.xy,vec2(1.5,1.),115,.75); if(a.z>.5) m.shine=COOL*mark(max(abs(x)-.09,abs(p.y-1.6)-.80),.03,px)*2.4; return m; }
)";

inline constexpr const char* kWardLook=R"(
const vec3 RED=vec3(1.,.16,.07), PALE=vec3(1.,.93,.82);
Look wallAt(vec3 p,vec3 n,float px){
  Look m; m.shine=vec3(0.); m.gloss=0.; m.bend=vec2(0.); m.sheen=.12; m.sharp=30.; if(lift(p,n,px,m)) return m; vec3 a=abs(n); vec2 q=flat_(p,n); float z=abs(p.z);
  if(p.y<-9.6&&p.z>10.5){                                                   // ---- the press: rust, water, rubbish
    float r=haze2(q*1.3,131)*.6+haze2(q*5.,132)*.4; vec2 k=plates(q,vec2(2.4,1.65),px,133); m.color=mix(vec3(.17,.16,.145),vec3(.165,.090,.050),smoothstep(.48,.80,r)*.85)*(1.+.4*k.x)*(1.-.6*k.y)*(1.-.45*runs(q,134)); later(q,vec2(2.4,1.65),135,.8);
    if(n.y>.7&&p.y<-16.9){ gMuch=0.; float f=haze2(p.xz*2.2+vec2(dSize.z*.06,0.),136)*.6+haze2(p.xz*7.-vec2(dSize.z*.05,dSize.z*.03),137)*.4; vec2 w=vec2(haze2(p.xz*3.+dSize.z*.35,138),haze2(p.zx*3.-dSize.z*.30,139))-.5; m.bend=w*.10; m.color=mix(vec3(.018,.020,.012),vec3(.20,.19,.13),smoothstep(.50,.95,f)*.30); m.gloss=mix(1.2,.45,smoothstep(.45,.95,f)); m.sheen=.4; m.sharp=90.; return m; }
    float tooth=4.2-dRoom.y*2.4-abs(p.z-15.); if(p.x<73.&&tooth>.1&&tooth<.4&&a.z>.6){ m.color=mix(m.color,vec3(.30,.29,.27),.55*(1.-.5*r)); m.sheen=.35; }      // the teeth are rubbed bright
    if(p.x>73.05&&hatch(p,1.35,1.15,.42)<.42){ vec2 z=p.zy; m.bend*=.4; gMuch*=.3; m.color=mix(vec3(.21,.21,.20),vec3(.16,.09,.05),smoothstep(.5,.8,r)*.6)*(1.-.35*runs(z,142)); m.sheen=.3; if(p.x>73.7&&a.x>.6) m.color*=.75*(1.-.6*mark(abs(hatch(p,1.12,.92,.32)+.12),.02,px)); }      // the door
    m.color*=mix(.45,1.,smoothstep(-17.,-15.2,p.y)); if(n.y<-.7&&max(abs(every(p.x-67.2,5.))-.9,abs(p.z-15.)-.5)<0.) m.shine=vec3(.80,.95,.72)*1.5*(.55+.45*step(.25,abs(fract(p.x*2.5)-.5))); return m; }
  if(p.z>1.95&&p.x>58.){ m.color=vec3(.20)*(1.+.5*worn(vec2(p.y,p.x)*2.,px*2.,141))*(1.-.6*mark(abs(every(p.y,1.1)),.02,px)); m.sheen=.4; return m; }      // the chute
  if(p.x<10.9||(p.x<13.&&z>2.4)){                                         // ---- the guards
    vec2 k=plates(q,vec2(1.4,1.85),px,121); m.color=vec3(.20,.21,.225)*(1.+.4*k.x)*(1.-.6*k.y);
    if(n.y>.7&&p.y<.05){ m.color=vec3(.030)*(1.+.6*k.x)*(1.+worn(p.xz,px,122)); m.gloss=.75; return m; }
    if(n.y<-.7&&p.y>3.6){ vec2 g=vec2(every(p.x-6.9,2.4),every(p.z,2.4)); m.shine=COOL*mark(max(abs(g.x),abs(g.y))-.46,.03,px)*1.6; m.color*=.6; return m; }
    if(p.x>4.9&&p.x<8.8&&z<2.&&p.y<1.5){ m.color=vec3(.13,.135,.145)*(1.+.3*worn(q*2.,px*2.,123)); m.sheen=.25; vec2 b=q*vec2(8.,8.), i=floor(b), f=abs(fract(b)-.5); float h=dLuck(int(i.x),int(i.y),124); if(n.y>.7&&p.y<1.2){ if(h>.55) m.shine=(h>.93?RED:h>.80?vec3(.35,.7,1.):h>.72?vec3(1.,.75,.25):vec3(.85))*mark(max(f.x,f.y)/8.,.040,px)*.9; }
      else if(p.y>1.05&&a.x>.6&&n.x>0.){ float y=(p.y-1.21)/.17; m.color=vec3(.01); m.gloss=.6; m.shine=mix(vec3(.10,.35,.55),RED*.6,step(.7,dLuck(int(floor(p.z/.85+.5)),1,125)))*(.35+.65*step(.5,fract(p.y*42.)))*step(abs(y),.9)*step(abs(every(p.z,.85)),.36)*(.5+.5*dLuck(int(floor(p.z*22.)),int(floor(p.y*42.)),126)); } return m; }
    if(p.y>2.9&&p.x>8.9){ m.color=vec3(.035); m.sheen=.3; if(length(vec2(p.y-3.18,z-3.6))<.075&&p.x<9.35) m.shine=RED*.9; return m; }
    later(q,vec2(1.4,1.85),127,.8); m.color*=1.+.35*worn(q,px,128); float w=a.z>a.x?p.x-7.:p.z; if(a.y<.5&&abs(a.z-a.x)>.1) m.shine=COOL*mark(max(abs(every(w,2.8))-.07,abs(p.y-1.75)-1.05),.025,px)*2.2; if(p.x>10.8&&z<2.2) m.color*=.6; return m; }
  if(p.z<-2.55&&p.x<43.&&p.x>39.8){                                       // ---- the cell that stands open: white, with a pattern pressed into its walls
    m.color=vec3(.50,.51,.52)*(1.+.12*worn(q,px,151)); m.sheen=.25; if(n.y>.7&&p.y<1.3){ m.color=vec3(.05); m.gloss=.5; return m; } if(n.y<-.7){ m.shine=COOL*mark(abs(length(vec2(p.x-41.4,p.z+4.3))-.55),.07,px)*2.; return m; }
    if(p.y<1.8&&p.z<-4.9){ m.color=vec3(.035); m.sheen=.5; return m; } if(a.y<.5){ vec2 b=(q-vec2(0.,1.24))/vec2(.62,.615); vec2 f=(fract(b)-.5)*.62; float w=max(abs(f.x),abs(f.y)); if(abs(w-.20)<.022) m.bend=(abs(f.x)>abs(f.y)?vec2(sign(f.x),0.):vec2(0.,sign(f.y)))*.9; m.color*=1.-.45*mark(abs(w-.225),.012,px)-.10*step(w,.2); } return m; }
  // ---- the cells: black ribs, a grating with light under it, doors in deep frames
  float ex=p.x-cell(p.x), e=abs(ex); vec2 k=plates(vec2(p.x,p.y),vec2(1.2,.6),px,161); m.color=vec3(.115,.115,.12)*(1.+.5*k.x)*(1.-.6*k.y);
  if(n.y>.7){ if(p.x<13.){ m.color=vec3(.09)*(1.+.4*worn(p.xz,px,162)); float s=every(p.x-10.9,.36); m.shine=PALE*mark(abs(s-.03),.02,px)*step(z,1.6)*.9; return m; }
    if(p.y<1.){ vec2 g=abs(vec2(every(p.x,.10),every(p.z,.30))); float bar=max(mark(.05-g.x,.016,px),mark(.15-g.y,.022,px)), far_=smoothstep(.02,.12,px); bar=mix(bar,.45,far_); m.color=vec3(.05); m.gloss=.25*bar; m.shine=PALE*(1.-bar)*(.55+.55*exp(-ex*ex*1.2))*smoothstep(1.32,1.05,z)*1.25; return m; } m.color=vec3(.10); return m; }
  if(n.y<-.7&&p.y>3.8){ m.shine=PALE*mark(max(abs(e-1.62)-.03,z-.7),.02,px)*.8; m.color*=.7; return m; }
  if(z>1.95||(e<.62&&z>1.5&&a.z<.5)){ bool door=a.z>.6&&z>2.2; m.color=vec3(.16,.155,.15)*(1.+.35*worn(vec2(p.x+p.z,p.y)*2.,px*2.,163))*(1.-.4*runs(p.xy,164)); if(door){ float y=p.y-1.24; m.color*=1.-.6*mark(abs(every(y,.30)),.014,px); m.color*=1.-.7*mark(max(abs(e)-.20,abs(y-1.38)-.055),.012,px); m.shine=RED*mark(max(abs(e-.44)-.035,abs(y-.95)-.05),.01,px)*1.4; } else if(n.y<-.5) m.shine=RED*mark(max(e-.30,abs(z-2.05)-.06),.02,px)*2.2; return m; }
  later(vec2(p.x,p.y),vec2(1.2,.6),165,.8); m.color*=1.+.4*worn(p.xy*2.,px*2.,166); if(a.z>.4){ vec2 b=vec2((e-1.02)*7.,(p.y-2.55)*7.), i=floor(b+.5), f=abs(b-i); float h=dLuck(int(floor(p.x/3.6))*9+int(i.x),int(i.y)+(p.z>0.?20:0),167); if(abs(i.x)<1.5&&abs(i.y)<2.5&&h>.4) m.shine=(h>.9?RED:PALE)*mark(max(f.x,f.y)/7.,.035,px)*.8; }
  if(p.x>77.){ m.color=vec3(.12)*(1.+k.x*.5); m.shine=PALE*mark(max(abs(z-.8)-.05,abs(p.y-2.4)-1.),.02,px)*1.4; } return m; }
// With the wear of years on it.
Look lookAt(vec3 p,vec3 n,float px){ gOn=vec2(1e9); gMuch=0.; Look m=wallAt(p,n,px); bool press=p.y<-9.6&&p.z>10.5; finish(m,p,n,px,press?p.y+16.9:p.x>10.9?p.y-.9:p.y,311,press?.55:p.z<-2.55&&p.x<43.&&p.x>39.8?.35:.95,1.); return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  gKeep=0.; gLit=vec3(0.); float a=s?open(p,n):.75;
  if(p.x<2.1) return liftLight(p,n);
  if(p.y<-8.&&p.z>10.){ vec3 L=vec3(.70,.85,.62)*a*a*(.10+.05*n.y); float x=67.2+5.*clamp(floor((p.x-67.2)/5.+.5),-1.,1.); L+=lampAt(p,n,vec3(x,-10.6,15.),vec3(1.7,1.9,1.45),9.,s,7.); return L; }
  if(p.z>1.95&&p.x>58.) return vec3(.5,.6,.45)*a*(.07+.35*smoothstep(-6.,-12.,p.y)+.35*smoothstep(-1.,1.6,p.y));
  if(p.x<11.4){ vec3 L=COOL*a*a*(.26+.10*n.y); L+=lampAt(p,n,vec3(clamp(p.x,4.5,9.3)*.6+2.76,3.55,p.z*.55),vec3(1.0,1.06,1.12),7.,s,6.); return L; }
  if(p.z<-2.5) { vec3 L=COOL*a*a*(.42+.12*n.y); L+=lampAt(p,n,vec3(41.4,3.6,-4.3),vec3(1.3),3.5,s,5.); return L; }
  float ex=p.x-cell(p.x), up=p.y-.9; vec3 L=PALE*a*(.075+.035*n.y); vec3 v=vec3(-ex*.6,-up-.25,-p.z*.9); float d=length(v); v/=d; float c=max(dot(n,v)*.75+.25,0.); L+=PALE*a*c*1.15/(1.+d*d*.55); gTo=v; gLit=PALE*.9/(1.+d*d*.4); float z=abs(p.z);      // light comes up through the floor
  vec3 w=vec3(-ex,2.98-p.y,(z>1.9?2.05:1.95)-z); w.z*=sign(p.z); float r=dot(w,w); L+=RED*a*.55*max(dot(n,w/sqrt(r+.001))*.7+.3,0.)/(1.+9.*r); return L; }
vec4 air(vec3 e){ return e.y<-8.?vec4(vec3(.05,.06,.04),70.):e.x>10.9?vec4(PALE*.05,120.):vec4(COOL*.05,300.); }
)";

// The shaft of the port: bare metal scorched by what comes up it, a ring of light behind every rib; from the end of the third tube on it is the tunnel of kWay, 168 m farther on.
inline constexpr const char* kDuctLook=R"(
const vec3 JOIN=vec3(168.,0.,0.), HOT=vec3(1.,.50,.20);
bool inWay(vec3 p){ return p.x>91.&&length(p.yz-vec2(4.,0.))<9.1; }
// The lamps begin behind the mouth: outside the shadow is black, and the first metres have the light of outside.
float waking(float x){ return .02+.98*smoothstep(3.,16.,x); }
vec4 ductAt(float x){ return x<19.9?vec4(1.,1.,2.,.07):x<51.9?vec4(1.4,2.6,4.,.22):vec4(3.4,5.2,8.,.5); }      // height of the middle, how wide, how far apart the ribs, how deep
Look lookAt(vec3 p,vec3 n,float px){
  if(inWay(p)) return wayLook(p+JOIN,n,px); vec4 u=ductAt(p.x); Look m; m.shine=vec3(0.); m.gloss=.12; m.bend=vec2(0.); m.sheen=.30; m.sharp=34.; vec2 z=p.yz-vec2(u.x,0.); float r=length(z), t=atan(z.y,z.x), e=every(p.x-u.z*.5,u.z); vec2 q=vec2(p.x,t*u.y);
  if(abs(n.x)>.7){ float ring=abs(r-u.y-.25); m.color=vec3(.17,.175,.185)*(1.+.5*worn(p.zy*2.,px*2.,171)); vec2 k=plates(vec2(t*2.,r),vec2(.785,.6),px,172); m.color*=(1.+.5*k.x)*(1.-.6*k.y); if(p.x>1.) m.shine=COOL*mark(ring,.05*u.y,px)*.8; return m; }
  vec2 k=plates(q,vec2(u.z*.5,u.y*.7853982),px,173); float soot=smoothstep(.35,.75,haze2(vec2(p.x*.35,t*2.2),174)); m.color=vec3(.20,.205,.215)*(1.+.5*k.x)*(1.-.65*k.y)*(1.+.5*worn(q*2.,px*2.,175))*(1.-.55*soot); if(r>u.y-.02) dress(m,q,vec2(u.z*.25,u.y*.3926991),px,176,.7);
  if(r<u.y-.5*u.w){ m.color=vec3(.30,.305,.32)*(1.-.4*soot); m.sheen=.6; return m; }      // the ribs, worn bright
  m.shine=mix(COOL,HOT,step(.78,dLuck(int(floor((p.x-u.z*.5)/u.z+.5)),3,177)))*mark(abs(abs(e)-.10*u.z)-.012*u.z,.010*u.z,px)*2.2*waking(p.x); return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  if(inWay(p)) return wayLight(p+JOIN,n,s); vec4 u=ductAt(p.x); float a=s?open(p,n):.8, x=every(p.x-u.z*.5,u.z); vec3 v=vec3(-x,(u.x-p.y)*.7,-p.z*.7); float d=length(v); float on=waking(p.x); gTo=v/max(d,.05); gLit=COOL*1.2*on; vec3 q=p+n*(.01+gNear);
  vec3 L=COOL*a*(.10+.95/(1.+x*x*5./(u.z*u.z))*(.35+.65*max(dot(n,gTo),0.)))*on+sunIn(p,q,n,s);
  if(dSun.w>.5) L+=vec3(1.,.96,.90)*a*.16*exp(-max(p.x,0.)*.30)*clamp(.5+.5*dRim.z,0.,1.);      // what the lit side gives back
  return L; }
vec3 along(vec3 p,vec3 n){ return inWay(p)?wayAlong(p+JOIN,n):vec3(1.,0.,0.); }
vec4 air(vec3 e){ return mix(vec4(COOL*.05,260.),vec4(COOL*.10,420.),smoothstep(60.,100.,e.x)); }
vec3 rays(vec3 e,vec3 d,float t){ return vec3(0.); }
)";
} // namespace genesis::world
