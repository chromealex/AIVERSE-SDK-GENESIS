#pragma once
// Level 9 of the station: the hall of the seven blades, where its ruler receives. A room of our own, not one of a film: its plan, its shapes, its colours and its name are invented here.
// x and z from the middle of the lift, y up from the deck. A low way opens into a nave like a ship turned over: walls that lean together over bronze ribs. A causeway leads between two
// black pools to a round floor sunk by three steps; there, below whoever comes in, stands a seat of pale stone split from top to foot. Behind it seven slots of unequal height, the blades, let the sky in.
#include "DeckField.h"

namespace genesis::world::deck {
GENESIS_LEVEL(Seven,kSevenGlsl,
    float foyer(vec3 p) { float z=1.7f-abs(p.z); float d=min(min(p.x-1.9f,9.6f-p.x),min(min(p.y,2.9f-p.y),z)); return min(d,max(abs(every(p.x-3.1f,1.5f))-.10f,min(z,2.9f-p.y)-.12f)); }
    // Metres to the leaning wall.
    float lean(vec3 p) { return (11.f-abs(p.z)-.30f*p.y)*.9578263f; }
    // How high a blade reaches; i from -3 to 3, left to right.
    float tip(float i) { return i<-2.5f?8.f:i<-1.5f?12.6f:i<-.5f?17.4f:i<.5f?13.8f:i<1.5f?16.2f:i<2.5f?10.4f:6.6f; }
    float blade(vec3 p) { float i=clamp(floor(p.z/2.1f+.5f),-3.f,3.f); float z=abs(p.z-i*2.1f); return min(.60f-z,min(p.y-1.1f,(tip(i)-p.y-z*1.6f)*.53f)); }
    float seat(vec3 p) {
        float x=p.x-37.f; float far=max(max(abs(x)-1.6f,abs(p.z)-1.6f),p.y-3.9f); if (far>.8f) return far-.1f;
        float z=abs(p.z); float k=abs(x-.75f-.06f*p.y)-.20f; float d=max(max(k,abs(p.z+.52f)-.45f),(p.y-3.6f-p.z*.55f)*.87f);      // the two halves of the stone, one higher
        d=min(d,max(max(k,abs(p.z-.52f)-.45f),(p.y-2.5f+p.z*.55f)*.87f));
        d=min(d,max(max(abs(x)-.62f,z-.62f),abs(p.y+.95f)-.25f)); d=min(d,max(max(abs(x-.05f)-.55f,z-.56f),abs(p.y+.655f)-.045f));
        return min(d,max(max(abs(x-.02f)-.60f,abs(p.z-.80f)-.12f),p.y+.36f)); }      // one arm to lean on
    float nave(vec3 p) {
        float w=lean(p); float x=p.x-36.f; float r=sqrt(x*x+p.z*p.z); float d=min(min(p.x-8.f,22.f-p.y),w); d=min(d,max(50.f-p.x,min(blade(p),51.3f-p.x)));
        d=min(d,max(abs(every(p.x-11.f,5.5f))-.24f,w-.95f)*.96f); d=min(d,max(abs(every(p.x-13.75f,5.5f))-.08f,w-.30f)*.96f);      // the ribs
        d=min(d,p.y+1.2f); d=min(d,max(p.y+.35f,p.x-26.f)); float o_=min(abs(p.z)-1.6f,min(p.x-11.5f,25.f-p.x)); d=min(d,max(p.y,max(o_,7.8f-r)));      // the pools and the causeway
        d=min(d,max(p.y+.4f,6.9f-r)); d=min(d,max(p.y+.8f,6.f-r));                                   // the steps down
        float t=atan(p.z,x)*1.2732395f; t=(t-floor(t)-.5f)*.7853982f; float a=r*sin(t); float b=r*cos(t)-6.4f; d=min(d,max(sqrt(a*a+b*b)-.055f,5.2f-p.y));      // eight rods that hang over the edge of the round
        return min(d,seat(p)); }
    float room(vec3 p) { float d=cabin(p); if (p.x>1.3f && p.x<11.f) d=max(d,foyer(p)); if (p.x>6.5f) d=max(d,nave(p)); return min(d,leaves(p)); }
)
} // namespace genesis::world::deck

namespace genesis::world {
inline constexpr const char* kSevenLook=R"(
const vec3 SKY=vec3(.36,.72,.80), EMBER=vec3(1.,.52,.20);
// What stands behind the blades, a picture of our own: stars, and low on the left the lit edge of a large world.
vec3 beyond(vec3 d){
  vec3 c=vec3(.0015,.003,.005); vec2 q=vec2(d.z,d.y)/max(d.x,.05)*150., i=floor(q), f=q-i-.5; float h=dLuck(int(i.x),int(i.y),401); if(h>.965){ float e=max(105.*dSize.x,.05); f-=(vec2(fract(h*517.),fract(h*1931.))-.5)*.6; c+=mix(vec3(1.,.82,.62),vec3(.72,.86,1.),fract(h*911.))*sq((h-.965)*28.6)*1.5*exp(-dot(f,f)/(e*e)); }
  vec3 to=normalize(vec3(1.,.10,-.16)), sun=normalize(vec3(.35,.72,.62)); float b=dot(d,to), R=.205, s=sqrt(max(1.-b*b,0.)); if(b>0.&&s<R){ vec3 n=normalize((d-to*b)/R-to*sqrt(max(1.-s*s/(R*R),0.))); float l=max(dot(n,sun),0.), y=n.y*.93+n.x*.2, g=haze2(vec2(y*13.,n.z*1.6),402)*.6+haze2(vec2(y*34.,n.z*3.),403)*.4; c=mix(vec3(.13,.30,.33),vec3(.62,.60,.50),g)*l*1.5+SKY*.22*pow(1.-max(-dot(n,d),0.),3.)*smoothstep(-.2,.5,dot(n,sun)); }
  else if(b>0.) c+=SKY*.30*exp(-(s-R)*95.)*smoothstep(-.1,.8,dot(normalize(d-to*b),sun)); return c; }
Look lookAt(vec3 p,vec3 n,float px){
  Look m; m.shine=vec3(0.); m.gloss=0.; m.bend=vec2(0.); m.sheen=.2; m.sharp=40.; m.color=vec3(.05,.058,.064); if(p.x<3.2&&lift(p,n,px,m)) return m; vec3 a=abs(n); float z=abs(p.z), x=p.x-36., r=length(vec2(x,p.z)), w=lean(p);
  if(p.x<8.){ if(n.y>.7){ m.color=vec3(.016,.019,.021); m.gloss=1.; m.shine=EMBER*mark(abs(z-1.52),.014,px)*1.4; return m; } vec2 k=plates(p.xy,vec2(1.5,1.45),px,411); m.color=vec3(.060,.070,.076)*(1.+.4*k.x)*(1.-.5*k.y); if(a.x>.6) m.color=vec3(.20,.125,.07); return m; }
  if(p.x>51.2&&n.x<-.6){ m.color=vec3(0.); m.sheen=0.; m.shine=beyond(normalize(p-dEye.xyz)); return m; }
  if(abs(x-1.)<1.8&&z<1.65&&p.y>-1.18&&p.y<4.2){                              // ---- the seat
    float v=haze2(vec2(p.z*1.1+p.y*.45,p.y*7.-p.z*3.+x*2.),412); m.color=vec3(.56,.545,.50)*(.80+.22*v+.16*haze2(vec2(p.z*3.+x*2.,p.y*31.-p.z*12.),413))*(1.+.25*worn(p.zy*2.+x,px*2.,424)); m.sheen=.25; m.sharp=70.; if(p.y>-.72&&p.y<-.60&&z<.57&&x<.62){ m.color=vec3(.045,.02,.016); m.sheen=.1; }
    if(z<.075&&a.z>.6) m.shine=EMBER*1.5; return m; }
  if(p.y>5.&&r>5.9&&r<6.9){ m.color=vec3(.30,.19,.10); m.sheen=.8; m.shine=EMBER*smoothstep(6.6,5.2,p.y)*2.6; return m; }      // the rods, their ends glow
  if(n.y>.7){ bool pool=p.x<26.&&p.y<-.2; if(pool){ vec2 q=vec2(haze2(p.xz*1.7+dSize.z*.10,414),haze2(p.zx*1.7-dSize.z*.08,415))-.5; m.color=vec3(.002,.004,.005); m.bend=q*.012; m.gloss=1.5; m.sheen=.5; m.sharp=300.; return m; }
    vec2 k=plates(p.xz,vec2(2.75,1.6),px,416); m.color=vec3(.030,.035,.038)*(1.+.5*k.x)*(1.-.6*k.y)*(1.+.4*worn(p.xz,px,417)); m.gloss=.85; m.sharp=120.; if(p.y>-.05){ float e=p.x>11.5&&p.x<25.?abs(z-1.48):9.; e=min(e,abs(r-7.95)); m.shine=EMBER*mark(e,.022,px)*1.7; }
    else m.shine=EMBER*mark(min(abs(r-7.0),abs(r-6.1)),.012,px)*.8; if(p.y<-1.15){ float t=atan(p.z,x)*3.8197186; m.shine+=SKY*mark(abs(r-2.4),.016,px)*.5; m.color*=1.-.5*mark(abs(every(t,1.))*r*.2617994,.010,px)*step(2.4,r); } return m; }
  if(n.y<-.7&&p.y>21.5){ m.color=vec3(.02); m.shine=SKY*mark(abs(z-.0),.10,px)*.9; return m; }
  if(w<1.05&&p.x<49.9){ if(w>.34||a.x>.6){ m.color=vec3(.25,.155,.085)*(1.+.5*worn(vec2(p.y,p.x)*1.4,px*1.4,418))*(1.-.4*runs(vec2(p.x,p.y),419)); m.sheen=.5; m.sharp=26.; float f=abs(every(p.x-11.,5.5)); m.shine=EMBER*mark(f,.018,px)*smoothstep(9.,.5,p.y)*step(.9,w)*.9; return m; }
    vec2 k=plates(p.xy,vec2(2.75,3.1),px,420); m.color=vec3(.052,.066,.072)*(1.+.6*k.x)*(1.-.65*k.y)*(1.+.4*worn(p.xy,px,421)); dress(m,p.xy,vec2(2.75,3.1),px,422,.35); m.sheen=.3; return m; }
  if(p.x>49.9){ m.color=vec3(.040,.050,.055); if(a.y>.4||a.z>.6) m.color=vec3(.26,.165,.09); else { vec2 k=plates(p.zy,vec2(2.1,3.1),px,423); m.color*=(1.+.5*k.x)*(1.-.5*k.y); } return m; }
  if(a.x>.4||a.z>.4) m.color=vec3(.045,.05,.053); return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  gKeep=0.; gLit=vec3(0.); float a=s?open(p,n):.75; if(p.x<1.9) return liftLight(p,n); float x=p.x-36., z=abs(p.z), r=length(vec2(x,p.z));
  if(p.x<8.) { gTo=normalize(vec3(.6,.4,0.)); gLit=SKY*.3; float e=1.52-z; return SKY*a*a*(.10+.10*max(n.x,0.))+EMBER*a*.30*max(dot(n,normalize(vec3(0.,-p.y-.05,sign(p.z)*e)))*.7+.3,0.)/(.35+p.y*p.y+e*e); }
  vec3 L=SKY*a*a*(.055+.035*n.y+.05*max(n.x,0.)); float i=clamp(floor(p.z/2.1+.5),-2.,2.);
  L+=lampAt(p,n,vec3(49.4,min(tip(i)*.55,7.5),i*2.1),SKY*2.3,60.,s,5.);                                              // the light of the sky through the blades
  L+=lampAt(p,n,vec3(33.5,17.,1.5),vec3(1.30,1.16,.96)*2.6*smoothstep(9.5,4.,r),70.,s,14.);                          // one lamp on the seat
  float t=floor(atan(p.z,x)*1.2732395)+.5; vec3 at=vec3(36.+6.4*cos(t*.7853982),5.1,6.4*sin(t*.7853982)); vec3 v=at-p; float d2=dot(v,v); L+=EMBER*a*.9*max(dot(n,v/sqrt(d2+.01))*.8+.2,0.)/(1.+d2*.6);      // the ends of the rods
  float g=abs(z-1.48); if(p.x>11.&&p.x<25.5) L+=EMBER*a*.10/(.3+g*g+p.y*p.y); if(lean(p)<1.2){ float f=every(p.x-11.,5.5); L+=EMBER*a*.16*smoothstep(10.,0.,p.y)/(.25+f*f); } return L; }
vec4 air(vec3 e){ return vec4(SKY*.028,190.); }
)";
} // namespace genesis::world
