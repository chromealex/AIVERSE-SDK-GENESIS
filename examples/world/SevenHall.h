#pragma once
// Level 9 of the station: the hall of the glass keel, where its ruler receives (kSeven and Blades in the code: its first window was seven slots). A room of our own, not one of a film: its plan, its shapes, its colours and its name are invented here.
// x and z from the middle of the lift, y up from the deck. A low way opens into a nave like a ship turned over: walls that lean together over bronze ribs. A causeway leads between two
// black pools to a round floor sunk by three steps; there, below whoever comes in, stands a seat of pale stone split from top to foot. Over the way in there are a porch, a balcony and a wave of bronze flats. Behind it the whole end of the nave is glass, from the floor to the ridge: two panes that meet in a keel, as the bow of a ship, on thin frames; round the seat the walls between the ribs are glass as well.
#include "DeckField.h"

namespace genesis::world::deck {
GENESIS_LEVEL(Seven,kSevenGlsl,
    float foyer(vec3 p) { float z=1.7f-abs(p.z); float d=min(min(p.x-1.9f,9.6f-p.x),min(min(p.y,2.9f-p.y),z)); return min(d,max(abs(every(p.x-3.1f,1.5f))-.10f,min(z,2.9f-p.y)-.12f)); }
    // Metres to the leaning wall.
    float lean(vec3 p) { return (11.f-abs(p.z)-.30f*p.y)*.9578263f; }
    // Metres to the glass: two panes that meet twelve metres before the wall's end; its frames are thin.
    float pane(vec3 p) { return (62.f-p.x-abs(p.z))*.7071068f; }
    float frames(vec3 p, float g) { float z=abs(p.z); float d=max(z-.07f,g-.34f); d=min(d,max(abs(z-5.2f)-.045f,g-.20f)); return min(d,max(abs(p.y-6.2f)-.045f,g-.20f)); }
    float seat(vec3 p) {
        float x=p.x-37.f; float far=max(max(abs(x)-1.6f,abs(p.z)-1.6f),p.y-3.9f); if (far>.8f) return far-.1f;
        float z=abs(p.z); float k=abs(x-.75f-.06f*p.y)-.20f; float d=max(max(k,abs(p.z+.52f)-.45f),(p.y-3.6f-p.z*.55f)*.87f);      // the two halves of the stone, one higher
        d=min(d,max(max(k,abs(p.z-.52f)-.45f),(p.y-2.5f+p.z*.55f)*.87f));
        d=min(d,max(max(abs(x)-.62f,z-.62f),abs(p.y+.95f)-.25f)); d=min(d,max(max(abs(x-.05f)-.55f,z-.56f),abs(p.y+.655f)-.045f));
        return min(d,max(max(abs(x-.02f)-.60f,abs(p.z-.80f)-.12f),p.y+.36f)); }      // one arm to lean on
    // The wall over the way in: a porch of three steps, a balcony across the whole wall, over it bronze flats that lean, each of its own depth, as a wave that stands still.
    float swell(float i) { float a=sin(i*.42f+.6f); return .12f+.62f*a*a; }
    float behind(vec3 p) {
        float e=p.x-8.f; if (e>3.2f) return e-2.4f; float z=abs(p.z); float d=max(max(e-2.2f,abs(p.y-5.4f)-.2f),-1.f);
        float g=max(max(z-3.5f,p.y-4.5f),e-.3f); g=min(g,max(max(z-2.9f,p.y-4.f),e-.6f)); g=min(g,max(max(z-2.3f,p.y-3.5f),e-.9f)); d=min(d,max(g,-max(z-1.75f,p.y-2.95f)));
        d=min(d,max(max(abs(z-5.6f)-.13f,p.y-5.3f),(e-2.f+(5.2f-p.y)*1.1f)*.67f));                       // what carries the balcony
        d=min(d,max(abs(e-2.1f)-.04f,abs(p.y-6.55f)-.04f)); d=min(d,max(max(abs(every(p.z,1.1f))-.025f,abs(e-2.1f)-.025f),abs(p.y-6.05f)-.5f));      // its rail
        float u=p.z+.45f*p.y; float i=floor(u/.9f); u=abs(u-(i+.5f)*.9f); float w=max(8.4f-p.y,p.y-20.2f); float own=max(max((u-.41f)*.9119215f,e-swell(i)),w);
        return min(d,min(own,max(max(e-.75f,(.45f-u)*.9119215f+.02f),w))); }
    float nave(vec3 p) {
        float w=lean(p); float x=p.x-36.f; float r=sqrt(x*x+p.z*p.z); float d=min(min(p.x-8.f,22.f-p.y),w); float g=pane(p); d=min(d,g); if (p.x>47.f) d=min(d,frames(p,g)*.7f);
        d=min(d,max(abs(every(p.x-11.f,5.5f))-.24f,max(w-.95f,p.x-50.5f))*.96f); d=min(d,max(abs(every(p.x-13.75f,5.5f))-.08f,max(w-.30f,p.x-50.5f))*.96f);      // the ribs
        d=min(d,p.y+1.2f); d=min(d,max(p.y+.35f,p.x-26.f)); float o_=min(abs(p.z)-1.6f,min(p.x-11.5f,25.f-p.x)); d=min(d,max(p.y,max(o_,7.8f-r)));      // the pools and the causeway
        d=min(d,max(p.y+.4f,6.9f-r)); d=min(d,max(p.y+.8f,6.f-r));                                   // the steps down
        float t=atan(p.z,x)*1.2732395f; t=(t-floor(t)-.5f)*.7853982f; float a=r*sin(t); float b=r*cos(t)-6.4f; d=min(d,max(sqrt(a*a+b*b)-.055f,5.2f-p.y));      // eight rods that hang over the edge of the round
        return min(d,min(seat(p),behind(p))); }
    float room(vec3 p) { float d=cabin(p); if (p.x>1.3f && p.x<11.f) d=max(d,foyer(p)); if (p.x>6.5f) d=max(d,nave(p)); return min(d,leaves(p)); }
)
} // namespace genesis::world::deck

namespace genesis::world {
inline constexpr const char* kSevenLook=R"(
const vec3 SKY=vec3(.36,.72,.80), EMBER=vec3(1.,.52,.20);
// What stands behind the blades, a picture of our own: stars, and low on the left the lit edge of a large world.
vec3 cityOut(vec3 d){
  vec3 c=vec3(.0015,.003,.005); vec2 q=vec2(atan(d.z,d.x),asin(clamp(d.y,-1.,1.)))*150., i=floor(q), f=q-i-.5; float h=dLuck(int(i.x),int(i.y),401); if(h>.972){ float e=max(105.*dSize.x,.05); f-=(vec2(fract(h*517.),fract(h*1931.))-.5)*.6; c+=mix(vec3(1.,.82,.62),vec3(.72,.86,1.),fract(h*911.))*sq((h-.972)*35.7)*1.5*exp(-dot(f,f)/(e*e)); }
  vec3 to=normalize(vec3(1.,.17,-.30)), sun=normalize(vec3(.35,.72,.62)); float b=dot(d,to), R=.30, s=sqrt(max(1.-b*b,0.)); if(b>0.&&s<R){ vec3 n=normalize((d-to*b)/R-to*sqrt(max(1.-s*s/(R*R),0.))); float l=max(dot(n,sun),0.), y=n.y*.93+n.x*.2, g=haze2(vec2(y*13.,n.z*1.6),402)*.6+haze2(vec2(y*34.,n.z*3.),403)*.4; c=mix(vec3(.13,.30,.33),vec3(.62,.60,.50),g)*l*1.5+SKY*.22*pow(1.-max(-dot(n,d),0.),3.)*smoothstep(-.2,.5,dot(n,sun)); }
  else if(b>0.) c+=SKY*.30*exp(-(s-R)*95.)*smoothstep(-.1,.8,dot(normalize(d-to*b),sun)); return c; }
Look lookAt(vec3 p,vec3 n,float px){
  Look m; m.shine=vec3(0.); m.gloss=0.; m.bend=vec2(0.); m.sheen=.2; m.sharp=40.; m.color=vec3(.05,.058,.064); if(p.x<3.2&&lift(p,n,px,m)) return m; vec3 a=abs(n); float z=abs(p.z), x=p.x-36., r=length(vec2(x,p.z)), w=lean(p);
  if(p.x<8.){ if(n.y>.7){ m.color=vec3(.016,.019,.021); m.gloss=1.; m.shine=EMBER*mark(abs(z-1.52),.014,px)*1.4; return m; } vec2 k=plates(p.xy,vec2(1.5,1.45),px,411); m.color=vec3(.060,.070,.076)*(1.+.4*k.x)*(1.-.5*k.y); if(a.x>.6) m.color=vec3(.20,.125,.07); return m; }
  if(p.x>8.&&p.y>21.8){ m.color=vec3(.004); m.sheen=0.; m.shine=SKY*mark(abs(z-.0),.10,px)*.9; return m; }
  if(p.x>49.&&w>.05&&p.y>.03){ float g=pane(p); if(g<.03){ m.color=vec3(0.); m.sheen=0.; m.shine=cityOut(normalize(p-dEye.xyz)); return m; } if(g<.40&&w>.4&&p.y<21.9){ m.color=vec3(.20,.125,.07); m.sheen=.5; return m; } }      // the glass and its frames
  if(abs(x-1.)<1.8&&z<1.65&&p.y>-1.18&&p.y<4.2){                              // ---- the seat
    float v=haze2(vec2(p.z*1.1+p.y*.45,p.y*7.-p.z*3.+x*2.),412); m.color=vec3(.56,.545,.50)*(.80+.22*v+.16*haze2(vec2(p.z*3.+x*2.,p.y*31.-p.z*12.),413))*(1.+.25*worn(p.zy*2.+x,px*2.,424)); m.sheen=.25; m.sharp=70.; if(p.y>-.72&&p.y<-.60&&z<.57&&x<.62){ m.color=vec3(.045,.02,.016); m.sheen=.1; }
    if(z<.075&&a.z>.6) m.shine=EMBER*1.5; return m; }
  if(p.y>5.&&r>5.9&&r<6.9){ m.color=vec3(.30,.19,.10); m.sheen=.8; m.shine=EMBER*smoothstep(6.6,5.2,p.y)*2.6; return m; }      // the rods, their ends glow
  if(p.x<10.4&&p.y>.03&&p.x<8.95+step(5.,p.y)*2.+step(4.6,z)*2.&&w>.02){                                // ---- the wall over the way in
    if(p.y>8.3&&p.y<20.3){ float u=p.z+.45*p.y, i=floor(u/.9); m.color=vec3(.24,.150,.082)*(.75+.5*dLuck(int(i),3,431))*(1.+.4*worn(vec2(u*2.,p.y),px*2.,432))*(1.-.35*runs(vec2(u,p.y),433)); m.sheen=.6; m.sharp=22.; if(p.x<8.03) m.color=vec3(.02,.024,.026); return m; }
    if(p.y>5.65&&p.x>9.9){ m.color=vec3(.27,.17,.095); m.sheen=.7; return m; }
    if(p.y>5.1&&p.y<5.7&&p.x>8.05){ m.color=vec3(.05,.058,.062); if(n.y<-.7) m.shine=EMBER*mark(abs(p.x-9.75),.025,px)*1.2; else if(a.x>.6) m.color=vec3(.22,.14,.075); return m; }
    if(z<3.55&&p.y<4.55&&p.x>8.02){ m.color=vec3(.21,.135,.075)*(1.+.4*worn(p.zy*1.5,px*1.5,434)); m.sheen=.5; return m; }
    vec2 k=plates(p.zy,vec2(2.2,1.3),px,435); m.color=vec3(.050,.062,.068)*(1.+.5*k.x)*(1.-.6*k.y); if(p.y>5.7&&p.y<7.95&&abs(z-4.)<.62){ m.color=vec3(.012); m.shine=EMBER*mark(abs(p.y-7.9),.025,px)*.7; } return m; }      // two doors on the balcony
  if(n.y>.7){ bool pool=p.x<26.&&p.y<-.2; if(pool){ vec2 q=vec2(haze2(p.xz*1.7+dSize.z*.10,414),haze2(p.zx*1.7-dSize.z*.08,415))-.5; m.color=vec3(.002,.004,.005); m.bend=q*.012; m.gloss=1.5; m.sheen=.5; m.sharp=300.; return m; }
    vec2 k=plates(p.xz,vec2(2.75,1.6),px,416); m.color=vec3(.030,.035,.038)*(1.+.5*k.x)*(1.-.6*k.y)*(1.+.4*worn(p.xz,px,417)); m.gloss=.85; m.sharp=120.; if(p.y>-.05){ float e=p.x>11.5&&p.x<25.?abs(z-1.48):9.; e=min(e,abs(r-7.95)); m.shine=EMBER*mark(e,.022,px)*1.7; }
    else m.shine=EMBER*mark(min(abs(r-7.0),abs(r-6.1)),.012,px)*.8; if(p.y<-1.15){ float t=atan(p.z,x)*3.8197186; m.shine+=SKY*mark(abs(r-2.4),.016,px)*.5; m.color*=1.-.5*mark(abs(every(t,1.))*r*.2617994,.010,px)*step(2.4,r); } return m; }
  if(w<.06&&p.x>33.&&p.y>.03){ m.color=vec3(0.); m.sheen=0.; m.shine=mix(cityOut(normalize(p-dEye.xyz)),vec3(.012,.008,.005),mark(min(abs(p.y-6.2),abs(p.y-13.5)),.05,px)); return m; }      // round the seat the walls between the ribs are glass too
  if(w<1.05){ if(w>.34||a.x>.6){ m.color=vec3(.25,.155,.085)*(1.+.5*worn(vec2(p.y,p.x)*1.4,px*1.4,418))*(1.-.4*runs(vec2(p.x,p.y),419)); m.sheen=.5; m.sharp=26.; float f=abs(every(p.x-11.,5.5)); m.shine=EMBER*mark(f,.018,px)*smoothstep(9.,.5,p.y)*step(.9,w)*.9; return m; }
    vec2 k=plates(p.xy,vec2(2.75,3.1),px,420); m.color=vec3(.052,.066,.072)*(1.+.6*k.x)*(1.-.65*k.y)*(1.+.4*worn(p.xy,px,421)); dress(m,p.xy,vec2(2.75,3.1),px,422,.35); m.sheen=.3; return m; }
  if(a.x>.4||a.z>.4) m.color=vec3(.045,.05,.053); return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  gKeep=0.; gLit=vec3(0.); float a=s?open(p,n):.75; if(p.x<1.9) return liftLight(p,n); float x=p.x-36., z=abs(p.z), r=length(vec2(x,p.z));
  if(p.x<8.) { gTo=normalize(vec3(.6,.4,0.)); gLit=SKY*.3; float e=1.52-z; return SKY*a*a*(.10+.10*max(n.x,0.))+EMBER*a*.30*max(dot(n,normalize(vec3(0.,-p.y-.05,sign(p.z)*e)))*.7+.3,0.)/(.35+p.y*p.y+e*e); }
  vec3 L=SKY*a*a*(.055+.035*n.y+.05*max(n.x,0.)); 
  L+=lampAt(p,n,vec3(56.,8.,clamp(p.z,-4.,4.)),SKY*3.0,130.,s,4.);                                              // the light of the sky through the glass
  L+=lampAt(p,n,vec3(33.5,17.,1.5),vec3(1.30,1.16,.96)*2.6*smoothstep(9.5,4.,r),70.,s,14.);                          // one lamp on the seat
  float t=floor(atan(p.z,x)*1.2732395)+.5; vec3 at=vec3(36.+6.4*cos(t*.7853982),5.1,6.4*sin(t*.7853982)); vec3 v=at-p; float d2=dot(v,v); L+=EMBER*a*.9*max(dot(n,v/sqrt(d2+.01))*.8+.2,0.)/(1.+d2*.6);      // the ends of the rods
  if(p.x<10.9){ vec3 b=vec3(9.75-p.x,5.15-p.y,0.); float c=dot(b,b), was=a; a*=smoothstep(.05,.35,lean(p))*smoothstep(10.75,10.3,p.x); if(p.y<5.2) L+=EMBER*a*.38*max(dot(n,b/sqrt(c+.02))*.8+.2,0.)/(.7+c); else L+=mix(SKY,EMBER,.55)*a*.85*(.15+.85*max(dot(n,vec3(.45,.05,.89)),0.))*smoothstep(24.,6.,p.y)+EMBER*a*.22*max(-n.y*.7+n.x*.4,0.)/(.6+sq(p.y-7.6)*.25); a=was; }      // under the balcony, and the glow of the window on the bronze
  float g=abs(z-1.48); if(p.x>11.&&p.x<25.5) L+=EMBER*a*.10/(.3+g*g+p.y*p.y); if(lean(p)<1.2){ float f=every(p.x-11.,5.5); L+=EMBER*a*.16*smoothstep(10.,0.,p.y)/(.25+f*f); } return L; }
vec4 air(vec3 e){ return vec4(SKY*.028,190.); }
)";
} // namespace genesis::world
