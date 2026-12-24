#pragma once
// What the places of Levels.h are made of and what lights them. Each text follows the tools of DeckLayer.h and gives
//   Look lookAt(p,n,px)      the wall at p          vec3 lightAt(p,n,s)      light of the lamps on it; s: with shadows
//   vec3 along(p,n)          along the wall         vec4 air(e)              colour of the haze, and how far one sees
//   vec3 rays(e,d,t)         light in the air
#include "Levels.h"

namespace genesis::world {
// Shared by them: the side of a wall that runs along x or z, a lamp that throws shadows, a plain passage.
inline constexpr const char* kPlainGlsl=R"(
vec3 along(vec3 p,vec3 n){ vec3 a=abs(n); return a.x>a.y&&a.x>a.z?vec3(0.,0.,1.):vec3(1.,0.,0.); }
vec3 rays(vec3 e,vec3 d,float t){ return vec3(0.); }
float gKeep=0.;
vec3 lampAt(vec3 p,vec3 n,vec3 at,vec3 tone,float wide,bool s,float soft){ vec3 v=at-p; float d=length(v); v/=max(d,.05); float c=dot(n,v); if(c<=0.) return vec3(0.); float k=wide/(d*d+wide)*(s?shade(p+n*(.02+gNear),v,max(d-.45,.1),soft):1.); if(k*c>gKeep){ gKeep=k*c; gTo=v; gLit=tone*k; } return tone*(k*c); }
vec3 passageLight(vec3 p,vec3 n,float a,float x){ gTo=normalize(vec3(-x,2.9-p.y,-p.z*.8)); gLit=COOL*.8; return COOL*a*a*(.40+.55/(1.+x*x*1.2)*(.6+.4*abs(n.z)))*(.72+.28*n.y+.2*abs(n.z)); }
Look passageLook(vec3 p,vec3 n,float px,float x){ Look m; m.shine=vec3(0.); m.gloss=0.; m.bend=vec2(0.); m.sheen=.16; m.sharp=60.; vec3 a=abs(n); vec2 k=plates(p.xy,vec2(1.5,1.),px,111); m.color=vec3(.30,.31,.325)*(1.+k.x*.35)*(1.-.55*k.y);
  if(n.y>.7){ m.color=vec3(.032)*(1.+k.x*.5)*(1.+worn(p.xz*1.4,px*1.4,117)); m.gloss=.75; return m; } if(n.y<-.7){ m.shine=COOL*mark(max(abs(p.z)-.36,abs(x)-.60),.03,px)*1.9; return m; }
  dress(m,p.xy,vec2(1.5,1.),px,115,.55); m.color*=1.+.3*worn(p.xy*2.,px*2.,116); if(a.z>.5) m.shine=COOL*mark(max(abs(x)-.09,abs(p.y-1.6)-.80),.03,px)*2.4; return m; }
)";

inline constexpr const char* kWardLook=R"(
const vec3 RED=vec3(1.,.16,.07), PALE=vec3(1.,.93,.82);
Look lookAt(vec3 p,vec3 n,float px){
  Look m; m.shine=vec3(0.); m.gloss=0.; m.bend=vec2(0.); m.sheen=.12; m.sharp=30.; if(lift(p,n,px,m)) return m; vec3 a=abs(n); vec2 q=flat_(p,n); float z=abs(p.z);
  if(p.y<-9.6&&p.z>10.5){                                                   // ---- the press: rust, water, rubbish
    float r=haze2(q*1.3,131)*.6+haze2(q*5.,132)*.4; vec2 k=plates(q,vec2(2.4,1.65),px,133); m.color=mix(vec3(.17,.16,.145),vec3(.165,.090,.050),smoothstep(.48,.80,r)*.85)*(1.+.4*k.x)*(1.-.6*k.y)*(1.-.45*runs(q,134)); dress(m,q,vec2(2.4,1.65),px,135,.8);
    if(n.y>.7&&p.y<-16.9){ float f=haze2(p.xz*2.2+vec2(dSize.z*.06,0.),136)*.6+haze2(p.xz*7.-vec2(dSize.z*.05,dSize.z*.03),137)*.4; vec2 w=vec2(haze2(p.xz*3.+dSize.z*.35,138),haze2(p.zx*3.-dSize.z*.30,139))-.5; m.bend=w*.10; m.color=mix(vec3(.018,.020,.012),vec3(.20,.19,.13),smoothstep(.50,.95,f)*.30); m.gloss=mix(1.2,.45,smoothstep(.45,.95,f)); m.sheen=.4; m.sharp=90.; return m; }
    float tooth=4.2-dRoom.y*2.4-abs(p.z-15.); if(p.x<73.&&tooth>.1&&tooth<.4&&a.z>.6){ m.color=mix(m.color,vec3(.30,.29,.27),.55*(1.-.5*r)); m.sheen=.35; }      // the teeth are rubbed bright
    if(p.x>73.05&&hatch(p,1.35,1.15,.42)<.42){ vec2 z=p.zy; m.bend*=.4; m.color=mix(vec3(.21,.21,.20),vec3(.16,.09,.05),smoothstep(.5,.8,r)*.6)*(1.-.35*runs(z,142)); m.sheen=.3; if(p.x>73.7&&a.x>.6) m.color*=.75*(1.-.6*mark(abs(hatch(p,1.12,.92,.32)+.12),.02,px)); }      // the door
    m.color*=mix(.45,1.,smoothstep(-17.,-15.2,p.y)); if(n.y<-.7&&max(abs(every(p.x-67.2,5.))-.9,abs(p.z-15.)-.5)<0.) m.shine=vec3(.80,.95,.72)*1.5*(.55+.45*step(.25,abs(fract(p.x*2.5)-.5))); return m; }
  if(p.z>1.95&&p.x>58.){ m.color=vec3(.20)*(1.+.5*worn(vec2(p.y,p.x)*2.,px*2.,141))*(1.-.6*mark(abs(every(p.y,1.1)),.02,px)); m.sheen=.4; return m; }      // the chute
  if(p.x<10.9||(p.x<13.&&z>2.4)){                                         // ---- the guards
    vec2 k=plates(q,vec2(1.4,1.85),px,121); m.color=vec3(.20,.21,.225)*(1.+.4*k.x)*(1.-.6*k.y);
    if(n.y>.7&&p.y<.05){ m.color=vec3(.030)*(1.+.6*k.x)*(1.+worn(p.xz,px,122)); m.gloss=.75; return m; }
    if(n.y<-.7&&p.y>3.6){ vec2 g=vec2(every(p.x-6.9,2.4),every(p.z,2.4)); m.shine=COOL*mark(max(abs(g.x),abs(g.y))-.46,.03,px)*1.6; m.color*=.6; return m; }
    if(p.x>4.9&&p.x<8.8&&z<2.&&p.y<1.5){ m.color=vec3(.13,.135,.145)*(1.+.3*worn(q*2.,px*2.,123)); m.sheen=.25; vec2 b=q*vec2(8.,8.), i=floor(b), f=abs(fract(b)-.5); float h=dLuck(int(i.x),int(i.y),124); if(n.y>.7&&p.y<1.2){ if(h>.55) m.shine=(h>.93?RED:h>.80?vec3(.35,.7,1.):h>.72?vec3(1.,.75,.25):vec3(.85))*mark(max(f.x,f.y)/8.,.040,px)*.9; }
      else if(p.y>1.05&&a.x>.6&&n.x>0.){ float y=(p.y-1.21)/.17; m.color=vec3(.01); m.gloss=.6; m.shine=mix(vec3(.10,.35,.55),RED*.6,step(.7,dLuck(int(floor(p.z/.85+.5)),1,125)))*(.35+.65*step(.5,fract(p.y*42.)))*step(abs(y),.9)*step(abs(every(p.z,.85)),.36)*(.5+.5*dLuck(int(floor(p.z*22.)),int(floor(p.y*42.)),126)); } return m; }
    if(p.y>2.9&&p.x>8.9){ m.color=vec3(.035); m.sheen=.3; if(length(vec2(p.y-3.18,z-3.6))<.075&&p.x<9.35) m.shine=RED*.9; return m; }
    dress(m,q,vec2(1.4,1.85),px,127,.8); m.color*=1.+.35*worn(q,px,128); float w=a.z>a.x?p.x-7.:p.z; if(a.y<.5) m.shine=COOL*mark(max(abs(every(w,2.8))-.07,abs(p.y-1.75)-1.05),.025,px)*2.2; if(p.x>10.8&&z<2.2) m.color*=.6; return m; }
  if(p.z<-2.55&&p.x<43.&&p.x>39.8){                                       // ---- the cell that stands open: white, with a pattern pressed into its walls
    m.color=vec3(.50,.51,.52)*(1.+.12*worn(q,px,151)); m.sheen=.25; if(n.y>.7&&p.y<1.3){ m.color=vec3(.05); m.gloss=.5; return m; } if(n.y<-.7){ m.shine=COOL*mark(abs(length(vec2(p.x-41.4,p.z+4.3))-.55),.07,px)*2.; return m; }
    if(p.y<1.8&&p.z<-4.9){ m.color=vec3(.035); m.sheen=.5; return m; } if(a.y<.5){ vec2 b=(q-vec2(0.,1.24))/vec2(.62,.615); vec2 f=(fract(b)-.5)*.62; float w=max(abs(f.x),abs(f.y)); if(abs(w-.20)<.022) m.bend=(abs(f.x)>abs(f.y)?vec2(sign(f.x),0.):vec2(0.,sign(f.y)))*.9; m.color*=1.-.45*mark(abs(w-.225),.012,px)-.10*step(w,.2); } return m; }
  // ---- the cells: black ribs, a grating with light under it, doors in deep frames
  float ex=p.x-cell(p.x), e=abs(ex); vec2 k=plates(vec2(p.x,p.y),vec2(1.2,.6),px,161); m.color=vec3(.115,.115,.12)*(1.+.5*k.x)*(1.-.6*k.y);
  if(n.y>.7){ if(p.x<13.){ m.color=vec3(.09)*(1.+.4*worn(p.xz,px,162)); float s=every(p.x-10.9,.36); m.shine=PALE*mark(abs(s-.03),.02,px)*step(z,1.6)*.9; return m; }
    if(p.y<1.){ vec2 g=abs(vec2(every(p.x,.10),every(p.z,.30))); float bar=max(mark(.05-g.x,.016,px),mark(.15-g.y,.022,px)), far_=smoothstep(.02,.12,px); bar=mix(bar,.45,far_); m.color=vec3(.05); m.gloss=.25*bar; m.shine=PALE*(1.-bar)*(.55+.55*exp(-ex*ex*1.2))*smoothstep(1.32,1.05,z)*1.25; return m; } m.color=vec3(.10); return m; }
  if(n.y<-.7&&p.y>3.8){ m.shine=PALE*mark(max(abs(e-1.62)-.03,z-.7),.02,px)*.8; m.color*=.7; return m; }
  if(z>1.95||(e<.62&&z>1.5&&a.z<.5)){ bool door=a.z>.6&&z>2.2; m.color=vec3(.16,.155,.15)*(1.+.35*worn(vec2(p.x+p.z,p.y)*2.,px*2.,163))*(1.-.4*runs(p.xy,164)); if(door){ float y=p.y-1.24; m.color*=1.-.6*mark(abs(every(y,.30)),.014,px); m.color*=1.-.7*mark(max(abs(e)-.20,abs(y-1.38)-.055),.012,px); m.shine=RED*mark(max(abs(e-.44)-.035,abs(y-.95)-.05),.01,px)*1.4; } else if(n.y<-.5) m.shine=RED*mark(max(e-.30,abs(z-2.05)-.06),.02,px)*2.2; return m; }
  dress(m,vec2(p.x,p.y),vec2(1.2,.6),px,165,.8); m.color*=1.+.4*worn(p.xy*2.,px*2.,166); if(a.z>.4){ vec2 b=vec2((e-1.02)*7.,(p.y-2.55)*7.), i=floor(b+.5), f=abs(b-i); float h=dLuck(int(floor(p.x/3.6))*9+int(i.x),int(i.y)+(p.z>0.?20:0),167); if(abs(i.x)<1.5&&abs(i.y)<2.5&&h>.4) m.shine=(h>.9?RED:PALE)*mark(max(f.x,f.y)/7.,.035,px)*.8; }
  if(p.x>77.){ m.color=vec3(.12)*(1.+k.x*.5); m.shine=PALE*mark(max(abs(z-.8)-.05,abs(p.y-2.4)-1.),.02,px)*1.4; } return m; }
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

inline constexpr const char* kWellLook=R"(
const vec3 ICE=vec3(.55,.80,1.);
Look lookAt(vec3 p,vec3 n,float px){
  Look m; m.shine=vec3(0.); m.gloss=0.; m.bend=vec2(0.); m.sheen=.14; m.sharp=30.; if(lift(p,n,px,m)) return m; vec3 a=abs(n); vec2 q=flat_(p,n); float z=abs(p.z);
  if((p.x<20.05||(p.x>32.95&&p.x<51.95))&&z<1.9&&p.y>-.05&&p.y<3.3&&a.x<=.7) return passageLook(p,n,px,every(p.x-3.5,3.));
  if(p.x<34.){                                                            // ---- the chasm
    if(p.y>-.4&&p.y<.05&&z<.9){ m.color=vec3(.07)*(1.+.5*worn(p.xz*2.,px*2.,171)); m.sheen=.4; if(n.y>.7){ m.gloss=.45; vec2 g=abs(vec2(every(p.x,.65),every(p.z,.41))); m.color*=1.-.5*mark(min(g.x,g.y),.010,px); m.shine=ICE*mark(abs(z-.74),.022,px)*1.5; } else m.shine=ICE*mark(abs(p.y+.14),.03,px)*.8; return m; }
    vec2 w=a.x>.6?p.zy:p.xy; vec2 k=plates(w,vec2(3.,4.),px,172), k2=plates(w+.7,vec2(.9,1.3),px,173); m.color=vec3(.215,.225,.24)*(1.+.7*k.x+.3*k2.x)*(1.-.6*max(k.y,.5*k2.y)); dress(m,w,vec2(1.5,2.),px,174,1.); dress(m,w+.3,vec2(.5,.66),px,175,.6); m.color*=(1.+.5*worn(w,px,176))*(1.-.35*runs(w,177));
    if(a.x>.6){ float ez=abs(every(p.z,5.)); m.shine=ICE*mark(max(abs(ez-1.2)-.05,abs(every(p.y-9.5,19.))-7.2),.03,px)*1.9; vec2 b=vec2(p.z*1.6,p.y/2.4), i=floor(b), f=(b-i-.5)*vec2(.625,2.4); float h=dLuck(int(i.x)+(p.x>26.?50:0),int(i.y),178); if(ez>1.8&&h>.72) m.shine+=mix(COOL,vec3(1.,.82,.55),step(.90,h))*mark(max(abs(f.x)-.17,abs(f.y)-.42),.02,px)*1.3;
      if(p.y>-.1&&p.y<3.7&&z<3.3){ m.color=vec3(.26,.27,.285)*(1.+.3*worn(w,px,179)); m.bend=vec2(0.); m.shine=vec3(1.,.60,.18)*mark(max(abs(z-2.25)-.03,abs(p.y-1.5)-1.),.02,px)*1.6; } }
    return m; }
  float x=p.x-74., r=length(vec2(x,p.z)), t=atan(p.z,x);                  // ---- the column of the tractor beam
  if(r<4.9||(z<.8&&p.y<.05&&p.y>-.4)){ vec2 w=vec2(t*r,p.y); m.color=vec3(.235,.245,.26)*(1.+.4*worn(w,px,181)); if(n.y>.7){ m.color=vec3(.075)*(1.+.6*worn(p.xz*1.6,px*1.6,182)); m.gloss=.5; if(p.y<.1){ float e=r<4.9?4.55-r:.72-z; if(r>4.2&&r<4.9&&z<.72&&x<0.) e=1.; m.shine=ICE*mark(abs(e-.10),.025,px)*1.4; vec2 g=abs(vec2(every(r,.5),every(t*3.8197186,1.)*r*.26)); m.color*=1.-.5*mark(min(g.x,g.y),.010,px); } return m; }
    if(p.y>.78&&p.y<1.9&&r>3.2){ float q1=t*.6366198; q1=(q1-floor(q1+.5))*1.5707963*r; vec2 b=vec2(q1*7.,(p.y-1.32)*7.), i=floor(b), f=abs(fract(b)-.5); float h=dLuck(int(i.x),int(i.y),183+int(floor(t*.6366198+.5))); m.color=vec3(.10); m.sheen=.4;      // boxes of switches; the lever in the middle turns the beam off
      if(abs(q1)<.62&&abs(p.y-1.32)<.44){ if(abs(q1)<.10) m.shine=vec3(1.,.22,.08)*(.25+.75*mark(abs(p.y-1.32-.16*sin(dSize.z*.35)),.05,px))*1.5; else if(h>.38) m.shine=(h>.9?vec3(1.,.3,.12):h>.66?ICE:vec3(.9))*mark(max(f.x,f.y)/7.,.045,px)*1.1; } return m; }
    float c=every(p.y+5.,7.5); vec2 k=plates(w,vec2(1.3,2.5),px,184); m.color*=(1.+.4*k.x)*(1.-.6*k.y); dress(m,w,vec2(.65,1.25),px,185,.9); m.shine=ICE*(mark(abs(abs(c)-.72),.06,px)*2.6*step(r,3.2)+mark(max(abs(every(t*1.9098593,1.))*r*.5236-.07,abs(c-3.75*sign(c))-2.2),.03,px)*1.9*step(3.8,abs(p.y-1.6)+step(p.y,-.5)*9.)); return m; }
  if(r<17.5){ vec2 w=vec2(t*14.,p.y); m.color=vec3(.20,.21,.225)*(1.+.4*worn(w,px,186))*(1.-.5*mark(abs(every(p.y,2.75)),.03,px)); float c=every(p.y-3.,11.); m.shine=ICE*mark(abs(abs(c)-1.15),.10,px)*2.8; m.sheen=.25; return m; }
  vec2 w=vec2(t*r,p.y), k=plates(w,vec2(5.7596,5.5),px,187), k2=plates(w+1.3,vec2(1.44,1.83),px,188); m.color=vec3(.21,.22,.235)*(1.+.7*k.x+.3*k2.x)*(1.-.6*max(k.y,.5*k2.y)); if(a.y<.6){ dress(m,w,vec2(2.88,2.75),px,189,1.); m.color*=(1.+.5*worn(w,px,190))*(1.-.35*runs(w,191)); float ey=every(p.y-11.,22.); vec2 b=vec2(w.x*.7,p.y/3.), i=floor(b), f=(b-i-.5)*vec2(1.43,3.); float h=dLuck(int(i.x),int(i.y),192); m.shine=ICE*mark(max(abs(ey)-.12,20.3-r),.04,px)*2.; if(h>.72&&r>21.) m.shine+=mix(COOL,vec3(1.,.8,.5),step(.9,h))*mark(max(abs(f.x)-.34,abs(f.y)-.12),.03,px)*1.5; }
  if(x<-20.&&z<3.&&p.y>-.2&&p.y<3.6&&a.x>.4){ m.color=vec3(.24); m.shine=vec3(1.,.60,.18)*mark(max(abs(z-2.1)-.03,abs(p.y-1.5)-1.),.02,px)*1.6; } return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  gKeep=0.; gLit=vec3(0.); float a=s?open(p,n):.75, z=abs(p.z); if(p.x<2.1) return liftLight(p,n);
  if((p.x<20.||(p.x>33.&&p.x<52.))&&z<2.&&p.y>-.05&&p.y<3.3) return passageLight(p,n,a,every(p.x-3.5,3.));
  if(p.x<34.){ float y=every(p.y-9.5,19.), side=abs(every(p.z,5.)), e=min(p.x-20.,33.-p.x); vec3 v=vec3(p.x<26.5?32.-p.x:21.-p.x,clamp(y,-7.,7.)-y,1.2*sign(every(p.z,5.))-every(p.z,5.)); vec3 L=COOL*a*a*(.055+.02*n.y); float d=length(v); v/=d; L+=ICE*a*max(dot(n,v)*.8+.2,0.)*7./(d*d+22.)*(s?mix(.35,1.,shade(p+n*.03,v,d-1.,4.)):.8); gTo=v; gLit=ICE*20./(d*d+22.);
    L+=ICE*a*.55*exp(-abs(side-1.2)*1.6)*step(e,1.5)*smoothstep(9.,6.5,abs(y)); return L; }
  float x=p.x-74., r=length(vec2(x,p.z)); vec3 L=COOL*a*a*(.06+.025*n.y); vec2 out_=vec2(x,p.z)/max(r,.1);
  if(r<13.){ float t=atan(p.z,x)*.9549297; t=(floor(t)+.5)*1.0471976; vec3 at=vec3(74.+12.4*cos(t),4.2+11.*floor((p.y-3.)/11.+.5),12.4*sin(t)); L+=lampAt(p,n,at,ICE*1.9,42.,s,6.); at.y-=11.; L+=lampAt(p,n,at,ICE*1.5,42.,false,6.); L+=ICE*a*.14; }
  float c=every(p.y+5.,7.5); vec3 v=vec3(-out_.x,0.,-out_.y)*max(r-3.,.3); v.y=-c; float d=length(v); v/=d; float m2=max(dot(n,v),0.)*(s?shade(p+n*.05,v,max(d-1.,.1),4.):1.); L+=ICE*1.5*m2*38./(d*d+60.); if(r>8.||gKeep<=0.){ gTo=v; gLit=ICE*1.2*38./(d*d+60.); }
  if(r>13.&&r<20.) { float cy=every(p.y-3.,11.); L+=ICE*a*.5*exp(-abs(abs(cy)-1.15)*1.2); } return L; }
vec4 air(vec3 e){ return e.x>52.?vec4(ICE*.045,150.):e.x>20.&&e.x<33.?vec4(ICE*.035,140.):vec4(COOL*.08,300.); }
)";

inline constexpr const char* kDockLook=R"(
Look lookAt(vec3 p,vec3 n,float px){
  Look m; m.shine=vec3(0.); m.gloss=0.; m.bend=vec2(0.); m.sheen=.14; m.sharp=22.; if(p.x>263.9&&lift(vec3(266.-p.x,p.y,-p.z),vec3(-n.x,n.y,-n.z),px,m)) return m; vec3 a=abs(n); vec2 q=flat_(p,n); float z=abs(p.z), ez=70.-z; bool floor_=n.y>.8, wall=a.y<.6;
  if(p.x>250.) return passageLook(p,n,px,every(p.x-250.,3.));
  float bx=place(p.x), ry=rise(p.y); vec3 f=vec3(p.x-bx,p.y-ry,abs(z-56.)); if(z>50.&&max(max(abs(f.x)-3.6,abs(f.y)-4.3),f.z-3.4)<0.&&ship(f)<.05+gNear*2.){ fighterLook(m,f,a,px); return m; }
  if(abs(p.x-150.)<13.&&z<8.&&(p.y>.3||max(abs(p.x-151.5)-1.7,abs(z-1.7)-.6)<0.)&&shuttle(p)<.05+gNear*2.){      // the shuttle: white paint, grey seams, black glass at its head
    vec2 w=a.y>.6?p.xz:p.xy; vec2 k=plates(w,vec2(1.7,1.1),px,201); m.color=vec3(.92,.93,.94)*(1.+.12*k.x)*(1.-.5*k.y)*(1.+.22*worn(w,px,202))*(1.-.22*runs(w,203)); m.sheen=.22; m.sharp=30.; if(p.y>6.&&a.z>.5) dress(m,w,vec2(3.4,2.2),px,204,.35);
    if(p.x<139.6&&p.y>4.0&&p.y<4.62&&abs(every(p.z,.62))<.26){ m.color=vec3(.008); m.gloss=1.; m.bend=vec2(0.); } if(p.x>158.9&&a.x>.6&&abs(p.y-4.3)<.9&&z<1.7){ m.color=vec3(.05); m.shine=vec3(.35,.6,1.)*.10*step(abs(every(p.z,1.1)),.42); } if(p.y<2.9) m.color*=.45; return m; }
  vec2 k=plates(q,vec2(5.,4.),px,205), k2=plates(q+1.1,vec2(1.25,1.),px,206); m.color=vec3(.40,.41,.425)*(1.+k.x*.26+k2.x*.08)*(1.-.55*max(k.y,.16*k2.y));
  if(floor_&&p.y<.1+gNear){ float dirt=worn(p.xz,px,207), tread=smoothstep(.62,.8,haze2(vec2(p.x*.05,p.z*1.7),208))*smoothstep(40.,12.,z); vec2 s=plates(p.xz,vec2(6.,6.),px,209); m.color=vec3(.036,.038,.042)*(1.+s.x*.55)*(1.-.4*s.y)*(1.+.9*dirt); m.gloss=clamp(.75*(1.-.5*s.y)*(1.+.55*dirt+.25*s.x)*(1.-.45*tread),.1,1.); m.sheen=.25; m.sharp=120.;
    float lane=max(mark(abs(z-24.),.16,px),mark(max(z-.16,abs(every(p.x,6.))-1.8),.03,px)*step(20.,abs(p.x-150.)))*step(4.,p.x)*step(p.x,236.), ring=length(vec2(p.x-150.,p.z)); m.color=mix(m.color,vec3(.42,.43,.42),lane*.8); float hem=mark(abs(ring-17.),.30,px); m.color=mix(m.color,mix(vec3(.03),vec3(.62,.44,.06),step(.5,fract(atan(p.z,p.x-150.)*9.5493))),hem);
    float num=max(abs(every(p.x-34.,15.))-.10,abs(z-44.)-3.2); m.color=mix(m.color,vec3(.42,.43,.42),mark(num,.06,px)*.7*step(26.,p.x)*step(p.x,222.)); m.shine=COOL*mark(abs(z-47.5),.05,px)*1.3*step(4.,p.x)*step(p.x,244.); return m; }
  if(!floor_){ dress(m,q,vec2(5.,4.),px,211,.8); dress(m,q+1.1,vec2(1.25,1.),px,212,.7); m.color*=(1.+.45*worn(q,px,213))*(1.-(wall?.38*runs(q,214):0.)); if(wall) m.color*=1.-.35*exp(-max(p.y,0.)*.9); }
  float e15=every(p.x-11.5,15.); if(n.y<-.8&&p.y>45.){ m.shine=COOL*mark(max(abs(e15)-.7,abs(every(p.z,17.5))-6.6),.06,px)*3.2; m.color*=.6; return m; }
  if(p.x<2.2&&n.x>.7){ float g=max(max(z-46.,p.y-40.),-p.y); m.shine=vec3(.45,.72,1.)*mark(abs(g-.9),.20,px)*3.; crest(m,vec2(z-57.,p.y-20.),5.,px); return m; }
  if(p.x>243.&&p.x<248.&&p.y>17.5&&n.x<-.5){ float w=max(abs(p.y-21.5)-2.3,z-20.), c=abs(every(p.z,3.)); if(w<0.){ float bar=mark(c,.12,px); m.bend=vec2(0.); m.sheen=.35; m.sharp=160.; m.color=mix(vec3(.004,.005,.006),vec3(.05),bar); m.gloss=mix(1.25,.1,bar); m.shine=(1.-bar)*vec3(.010,.013,.017)*(1.-smoothstep(19.5,23.,p.y)); } return m; }
  if(wall&&a.z>.6&&ez<2.2&&abs(abs(e15)-3.)<1.) m.shine=COOL*mark(max(abs(abs(e15)-3.)-.22,abs(every(p.y-8.5,13.))-4.),.06,px)*2.4;
  if(ez<6.4&&ez>5.2&&a.z>.6){ m.color=vec3(.24); m.shine=COOL*mark(abs(every(p.y-15.1,13.)),.05,px)*1.4; }
  if(a.x>.6&&p.x>248.&&z>8.) m.shine=COOL*mark(max(abs(every(p.z-12.,9.))-.24,abs(p.y-8.)-4.),.06,px)*2.4; return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  float a=s?open(p,n):.8, z=abs(p.z); if(p.x>264.) return liftLight(vec3(266.-p.x,p.y,-p.z),vec3(-n.x,n.y,-n.z)); if(p.x>250.) return passageLight(p,n,a,every(p.x-250.,3.));
  vec3 q=p+n*(.03+gNear), to=vec3(11.5+15.*floor((p.x-11.5)/15.+.5)+(p.x>125.?-5.:5.),45.2,clamp(p.z*.80,-52.,52.))-p; float d=length(to); vec3 l=to/d; float sh=s?shade(q,l,max(d-9.,.1),5.):1.;
  float fall=1500./(d*d+760.); vec3 L=COOL*a*a*(.16+.08*n.y+.06*abs(n.z))+vec3(.93,.97,1.)*fall*max(dot(n,l),0.)*sh; gTo=l; gLit=vec3(1.1)*fall*sh;
  if(z>46.){ float x=every(p.x-11.5,15.), y=every(p.y-8.5,13.); y-=clamp(y,-4.,4.); vec3 v=vec3((x>0.?3.:-3.)-x,-y,(69.5-z)*sign(p.z)); float d2=dot(v,v); L+=COOL*1.3*a*max(.3+.7*dot(n,v/sqrt(max(d2,.01))),0.)/(1.+d2*.12); }
  return L+sunIn(p,q,n,s); }
vec4 air(vec3 e){ return vec4(COOL*.10,1100.); }
)";

inline constexpr const char* kBayLook=R"(
const vec3 AMBER=vec3(1.,.72,.38);
Look lookAt(vec3 p,vec3 n,float px){
  Look m; m.shine=vec3(0.); m.gloss=0.; m.bend=vec2(0.); m.sheen=.14; m.sharp=22.; if(p.x>53.9&&lift(vec3(56.-p.x,p.y,-p.z),vec3(-n.x,n.y,-n.z),px,m)) return m; vec3 a=abs(n); vec2 q=flat_(p,n); float z=abs(p.z), ez=17.-z; bool floor_=n.y>.8, wall=a.y<.6;
  if(p.x>44.) return passageLook(p,n,px,every(p.x-44.,3.));
  vec3 f=vec3(p.x-24.,p.y-4.7,z); if(max(max(abs(f.x)-3.6,abs(f.y)-4.3),z-3.4)<0.&&p.y>.6&&ship(f)<.04+gNear*2.){ fighterLook(m,f,a,px); return m; }
  vec2 k=plates(q,vec2(3.,2.2),px,221), k2=plates(q+.7,vec2(.75,.55),px,222); m.color=vec3(.34,.345,.35)*(1.+k.x*.3+k2.x*.1)*(1.-.55*max(k.y,.2*k2.y));
  if(floor_&&p.y<.06+gNear){ float dirt=worn(p.xz,px,223); vec2 s=plates(p.xz,vec2(3.,3.),px,224); m.color=vec3(.045,.046,.048)*(1.+s.x*.55)*(1.-.4*s.y)*(1.+1.2*dirt); m.gloss=clamp(.6*(1.-.5*s.y)*(1.+.7*dirt),.05,1.); m.sheen=.25; m.sharp=100.; float w=max(abs(p.x-24.)-5.5,z-5.5), hem=mark(abs(w),.16,px); m.color=mix(m.color,mix(vec3(.03),vec3(.62,.44,.06),step(.5,fract((p.x+p.z)*.8))),hem); m.color=mix(m.color,vec3(.40),mark(abs(z-9.5),.07,px)*step(3.,p.x)*step(p.x,42.)*.8); return m; }
  if(abs(p.x-24.)<6.&&z<4.&&p.y<3.){ m.color=mix(vec3(.24,.17,.05),vec3(.12),step(.35,p.y)*step(z,2.))*(1.+.4*worn(q*2.,px*2.,225)); m.sheen=.3; if(p.x>28.&&p.y>1.) m.shine=AMBER*mark(max(abs(p.y-1.45)-.06,z-.3),.02,px)*1.3; return m; }
  if(ez<5.2&&ez>.95&&p.y<3.){ float h=dLuck(int(floor(p.x/5.)),p.z>0.?1:0,226); m.color=(h>.7?vec3(.20,.12,.07):h>.35?vec3(.20,.215,.23):vec3(.10,.11,.13))*(1.+k2.x*.4)*(1.-.5*k2.y); dress(m,q,vec2(1.1,.8),px,227,.7); return m; }
  if(!floor_){ dress(m,q,vec2(3.,2.2),px,228,.8); dress(m,q+.7,vec2(.75,.55),px,229,.7); m.color*=(1.+.5*worn(q,px,230))*(1.-(wall?.45*runs(q,231):0.)); }
  if(n.y<-.8&&p.y>12.6){ m.shine=COOL*mark(max(abs(every(p.x,6.))-.22,abs(every(p.z,8.5))-2.4),.04,px)*2.6; m.color*=.6; return m; }
  if(p.x<2.2&&n.x>.7){ float g=max(max(z-10.,p.y-9.),-p.y); m.shine=vec3(.45,.72,1.)*mark(abs(g-.45),.10,px)*3.; return m; }
  if(wall&&a.z>.6&&ez<.9) m.shine=AMBER*mark(max(abs(every(p.x,6.))-.55,abs(p.y-4.4)-.10),.03,px)*2.2; if(a.x>.6&&p.x>43.&&z>4.) m.shine=COOL*mark(max(abs(every(p.z-5.8,4.))-.12,abs(p.y-3.4)-1.6),.03,px)*2.2; return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  float a=s?open(p,n):.8, z=abs(p.z); if(p.x>54.) return liftLight(vec3(56.-p.x,p.y,-p.z),vec3(-n.x,n.y,-n.z)); if(p.x>44.) return passageLight(p,n,a,every(p.x-44.,3.));
  vec3 q=p+n*(.02+gNear), to=vec3(6.*floor(p.x/6.+.5)+(p.x>24.?-1.5:1.5),12.6,clamp(p.z*.75,-11.,11.))-p; float d=length(to); vec3 l=to/d; float sh=s?shade(q,l,max(d-2.6,.1),5.):1., fall=110./(d*d+80.); vec3 L=COOL*a*a*(.12+.06*n.y)+vec3(.93,.97,1.)*.85*fall*max(dot(n,l),0.)*sh; gTo=l; gLit=vec3(1.)*fall*sh;
  vec3 v=vec3(-every(p.x,6.),4.4-p.y,(16.4-z)*sign(p.z)); float d2=dot(v,v); L+=AMBER*1.1*a*max(.3+.7*dot(n,v/sqrt(max(d2,.01))),0.)/(1.+d2*.22); return L+sunIn(p,q,n,s); }
vec4 air(vec3 e){ return vec4(COOL*.07,500.); }
)";

inline constexpr const char* kCouncilLook=R"(
Look lookAt(vec3 p,vec3 n,float px){
  Look m; m.shine=vec3(0.); m.gloss=0.; m.bend=vec2(0.); m.sheen=.14; m.sharp=40.; if(lift(p,n,px,m)) return m; vec3 a=abs(n); vec2 q=flat_(p,n); float z=abs(p.z), x=p.x-21.;
  if(p.x<10.) return passageLook(p,n,px,every(p.x-3.4,3.));
  if(p.y<.95&&p.y>.6&&z<2.1&&abs(x)<5.8&&n.y>.5){ float g=max(abs(x)-3.4,z-.34); m.color=vec3(.010); m.gloss=1.25; m.sheen=.4; m.sharp=200.; if(p.y>.90){ m.gloss=.4; m.shine=vec3(.65,.82,1.)*mark(max(abs(every(x,.85))-.30,z-.16),.02,px)*.75; } else m.shine=COOL*mark(abs(g-.06),.012,px)*.25; return m; }
  if(p.y<.8&&z<1.5&&abs(x)<5.){ m.color=vec3(.05); return m; }
  if(p.y>.02&&p.y<2.1&&z<3.6&&abs(x)<7.4){ m.color=vec3(.020,.021,.024)*(1.+.3*worn(q*4.,px*4.,241)); m.sheen=.5; m.sharp=26.; if(p.y<.34) m.color=vec3(.15); m.color*=1.-.5*mark(abs(every(p.y,.31)),.006,px); return m; }
  if(n.y>.7){ vec2 k=plates(p.xz,vec2(1.6,1.6),px,242); float dirt=worn(p.xz,px,243); m.color=vec3(.028,.029,.032)*(1.+.4*k.x)*(1.+.4*dirt); m.gloss=(1.-.4*k.y)*(1.+.3*dirt); float tx=max(abs(x)-4.,0.), r=length(vec2(tx,p.z)); m.shine=COOL*mark(abs(r-4.6),.025,px)*1.2; return m; }
  if(n.y<-.7){ float rx=max(abs(x)-4.4,0.), r=length(vec2(rx,p.z)); vec2 k=plates(p.xz,vec2(1.6,1.6),px,244); m.color=vec3(.12)*(1.+.3*k.x)*(1.-.6*k.y); if(p.y<5.1) m.shine=vec3(.92,.97,1.)*mark(abs(r-3.1)-.28,.03,px)*3.2; else m.shine=COOL*mark(abs(r-2.2),.05,px)*.8; return m; }
  float w=a.z>a.x?x:p.z; if(a.x>.4&&a.z>.4) w=(x*sign(x)-z)*.7071; float e=every(w,3.2); vec2 k=plates(vec2(w,p.y),vec2(1.6,1.35),px,245); m.color=vec3(.115,.12,.13)*(1.+.4*k.x)*(1.-.6*k.y)*(1.+.3*worn(vec2(w,p.y),px,246)); dress(m,vec2(w,p.y),vec2(1.6,1.35),px,247,.5);
  if(p.y>.3&&p.y<5.&&p.x>10.3){ float cell_=max(abs(e)-.42,abs(p.y-2.6)-1.9), bar=max(mark(abs(every(p.y,.38)),.03,px),mark(abs(e),.02,px)); if(cell_<0.&&!(p.x>31.&&z<2.6)){ m.bend=vec2(0.); m.color=vec3(.05); m.shine=vec3(.80,.90,1.)*(1.-bar)*(.55+.35*dLuck(int(floor(w/3.2+.5)),int(floor(p.y/.38+.5)),248)); } }
  if(p.x>31.9) crest(m,vec2(p.z,p.y-3.1),1.55,px); return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  gKeep=0.; gLit=vec3(0.); float a=s?open(p,n):.75, x=p.x-21., z=abs(p.z); if(p.x<2.1) return liftLight(p,n); if(p.x<10.) return passageLight(p,n,a,every(p.x-3.4,3.));
  vec3 L=COOL*a*a*(.10+.05*n.y+.05*abs(n.z)); float ax=clamp(x,-4.4,4.4); vec2 o_=vec2(x-ax,p.z); float r=length(o_); vec2 w=r>.05?o_/r:vec2(0.,1.); vec3 at=vec3(21.+ax+w.x*3.1,4.8,w.y*3.1); L+=lampAt(p,n,at,vec3(1.15,1.2,1.27),13.,s,5.); at=vec3(21.+ax-w.x*3.1,4.8,-w.y*3.1); L+=lampAt(p,n,at,vec3(1.15,1.2,1.27),13.,s,5.)*.8;
  float edge=min(min(11.-abs(x),8.4-z),(16.2-abs(x)-z)*.7071); L+=COOL*a*.30*exp(-max(edge,0.)*.55)*(.4+.6*(1.-abs(n.y))); return L; }
vec4 air(vec3 e){ return vec4(COOL*.05,260.); }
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
