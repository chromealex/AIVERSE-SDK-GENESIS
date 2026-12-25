#pragma once
// Level 8 of the Death Star, behind the dish: the post from which the great gun is fired and the shaft of its beam.
// x and z from the middle of the lift, y up from the deck; the shaft runs along z, its middle at x 41, y 1. The film shows desks with blocks of four rows of buttons and levers, and gunners
// on narrow platforms beside a bright beam; sizes and how the two places join are ours.
#include "DeckField.h"

namespace genesis::world::deck {
GENESIS_LEVEL(Gun,kGunGlsl,
    // A wall of steel flats, bays of 1.2 m: every fourth is a panel of lamps, the others are plates of chance height with a smaller plate or a louvre on them. u: along the wall, e: metres off it.
    // Nothing of it stands out farther than 0.16 m, and no plate comes nearer than 2 cm to the edge of its square: so far may a ray go that is in the square beside it.
    float clad(float u, float y, float e) {
        if (e>.5f) return e-.16f;
        float i=floor(u/1.2f); float j=floor(y/1.3f); float x=abs(u-(i+.5f)*1.2f); float v=y-(j+.5f)*1.3f; float free=max(e-.16f,min(.6f-x,.65f-abs(v))+.02f);
        if (i-4.f*floor(i*.25f)<.5f) return min(min(e,free),max(x-.55f,e-.05f));
        float l=dLuck(int(i),int(j),61); float h=.04f+.075f*l; float d=max(max(x-.57f,abs(v)-.62f),e-h);
        if (l>.45f) { float k=dLuck(int(i),int(j),62); d=min(d,max(max(x-.24f-.2f*k,abs(v-.14f+.24f*k)-.30f),e-h-.035f)); d=min(d,max(max(x-.40f,abs(v+.52f)-.035f),e-h-.03f)); }
        else if (l<.28f) { float r=max(x-.42f,abs(v+.12f)-.20f); d=max(d,min(e-h+.10f,-r)); d=min(d,max(max(r,abs(every(v,.08f))-.022f),e-h+.02f)); }
        return min(min(e,free),d); }
    // The post: two banks of desks across it with a way between them, a seat for every man, levers, a wall of lamps behind.
    float bank(vec3 p) { float x=p.x-9.f; float z=abs(p.z)-3.55f; float far=max(max(abs(x)-2.f,abs(z)-2.6f),p.y-2.1f); if (far>.8f) return far-.1f; float w=abs(z)-2.35f; float y=p.y;
        float d=max(max(w,abs(x)-.62f),max(y-1.9f,(y-1.02f-(x+.1f)*.34f)*.947f)); d=min(d,max(max(w,abs(x-.46f)-.18f),max(y-1.72f,(1.1f-y)))); d=max(d,-max(max(w+.12f,x+.10f),max(y-.70f,-1.f)));
        float s=z-1.55f*clamp(floor(z/1.55f+.5f),-1.f,1.f); float v=y-1.02f-(x+.1f)*.34f; d=min(d,max(max(abs(abs(s)-.10f)-.028f,abs(x+.30f)-.028f),(abs(v-.07f)-.10f)*.947f)); d=min(d,max(max(abs(s)-.16f,abs(x+.30f)-.035f),(abs(v-.19f)-.03f)*.947f));      // a lever with a bar for the hand
        float c=abs(s); d=min(d,max(max(c-.25f,abs(x+1.25f)-.24f),abs(y-.50f)-.06f)); d=min(d,max(max(c-.25f,abs(x+1.52f)-.045f),abs(y-.92f)-.36f)); return min(d,max(max(c-.05f,abs(x+1.25f)-.05f),y-.45f)); }
    float post(vec3 p) { float z=abs(p.z); float d=min(p.y,3.6f-p.y); d=min(d,clad(p.x+.4f,p.y,6.4f-z)); d=min(d,min(p.x-1.9f,13.4f-p.x)); d=min(d,max(abs(every(p.x-3.f,2.4f))-.18f,3.3f-p.y)); return min(d,bank(p)); }
    float neck(vec3 p) { float z=1.25f-abs(p.z); return min(min(min(p.x-12.f,18.f-p.x),min(p.y,2.7f-p.y)),min(z,(z+2.7f-p.y-.45f)*.7071068f)); }
    // The shaft of the beam, without an end: rings every twenty metres, conductors along it, platforms with rails.
    float shaft(vec3 p) {
        float x=p.x-41.f; float y=p.y-1.f; float r=sqrt(x*x+y*y); float e=25.f-r; float t=atan(y,-x)*3.8197186f; float side=abs(t-floor(t)-.5f)*max(r,1.f)*.2617994f; float g=abs(every(p.z-10.f,20.f));
        float d=min(e,r-1.1f); d=min(d,max(g-1.3f,e-1.5f)); d=min(d,max(g-.5f,e-2.6f)); d=min(d,max(side-.55f,e-.8f));                    // the rings and the conductors
        float b=max(abs(every(p.z-10.f,20.f))-.75f,abs(r-20.2f)-.35f); d=min(d,b); float q=abs(t*.5f-floor(t*.5f)-.5f)*max(r,1.f)*.5235988f; d=min(d,max(max(q-.22f,g-.22f),20.f-r));      // a hoop held off the wall
        // Platforms along the near wall and the far one; ours reaches farther out.
        float w=max(abs(p.y+.16f)-.16f,(16.5f+1.5f)-abs(x)); d=min(d,max(w,21.6f-abs(x))); float k=max(abs(p.y+.16f)-.16f,max(abs(p.z)-4.5f,p.x-22.4f)); d=min(d,k);
        float h=abs(abs(p.y-.70f)-.30f)-.028f; d=min(d,max(max(h,abs(abs(x)-21.68f)-.028f),4.4f-abs(p.z))); d=min(d,max(h,max(abs(p.x-22.32f)-.028f,abs(p.z)-4.5f))); d=min(d,max(max(h,abs(abs(p.z)-4.44f)-.028f),max(p.x-22.35f,19.3f-p.x)));
        float o_=abs(every(p.z,2.2f))-.03f; d=min(d,max(max(o_,abs(p.y-.5f)-.5f),max(abs(abs(x)-21.68f)-.03f,4.4f-abs(p.z)))); d=min(d,max(max(abs(every(p.z-1.1f,2.2f))-.03f,abs(p.y-.5f)-.5f),max(abs(p.x-22.32f)-.03f,abs(p.z)-4.5f)));
        return min(d,max(max(abs(p.x-19.f)-.9f,abs(abs(p.z)-3.2f)-.5f),max(abs(p.y-.55f)-.55f,(p.y-.95f-(19.f-p.x)*.35f)*.94f))); }      // two desks of the gunners
    float room(vec3 p) { float d=cabin(p); if (p.x>1.3f && p.x<15.f) d=max(d,post(p)); if (p.x>11.f && p.x<19.f) d=max(d,neck(p)); if (p.x>15.f) d=max(d,shaft(p)); return min(d,leaves(p)); }
)
} // namespace genesis::world::deck

namespace genesis::world {
inline constexpr const char* kGunLook=R"(
const vec3 BEAM=vec3(.22,1.,.38);
// What clad() of the walls is painted with: smooth steel, a tone for each plate, slots of light with round ends in every fourth bay. top: height of the room.
void cladLook(inout Look m,float u,float y,float top,float px){
  float i=floor(u/1.2), j=floor(y/1.3), x=u-(i+.5)*1.2, l=dLuck(int(i),int(j),63); m.color=vec3(.165,.168,.174)*(.72+.56*l); m.sheen=.30; m.sharp=46.; vec2 z=vec2(.6-abs(x),.65-abs(y-(j+.5)*1.3)); m.color*=1.-.55*mark(min(z.x,z.y),.018,px); m.color+=.10*mark(abs(min(z.x,z.y)-.045),.010,px)*step(.45,haze2(vec2(u,y)*5.,97));
  if(l>.35&&y<top-.1) later(vec2(u,y),vec2(1.2,1.3),68,.7);
  if(i-4.*floor(i*.25)<.5&&abs(x)<.54){ gMuch=0.; m.color=vec3(.10,.105,.115); float c=clamp(floor(x/.32+.5),-1.,1.), v=every(y-.27*abs(c),.54), r=length(vec2(x-c*.32,max(abs(v)-.165,0.))); if(y>.35&&y<top-.35) m.shine=vec3(.86,.93,1.)*mark(r,.050,px)*3.1; } }
// Light of those panels, near them. u: along the wall, e: metres off it, w: from the wall into the room.
vec3 cladLight(vec3 n,vec3 w,float u,float e,float a){ float x=every(u-.6,4.8), k=1./(1.+x*x*.7+e*e*.30); return COOL*a*k*(.30+.70*max(-dot(n,w)*.6+.4,0.))*.42; }
float charge(){ return .80+.20*sin(dSize.z*.9)*sin(dSize.z*.37+1.); }
// Blocks of small lamps on a desk, eight by four and a gap: each block of one colour, a few of its lamps lit. q: metres on the desk.
vec3 lamps(vec2 q,float px,int seed){ vec2 b=q/vec2(.085,.085), i=floor(b), f=abs(b-i-.5)*.085; vec2 k=floor(i/vec2(10.,5.)), o_=i-k*vec2(10.,5.); if(o_.x>7.5||o_.y>3.5) return vec3(0.); float h=dLuck(int(i.x),int(i.y),seed), g=dLuck(int(k.x),int(k.y),seed+1), on=step(.38+.35*fract(g*7.),h)*step(.12,fract(h*9.+dSize.z*.11)); vec3 c=h>.965?vec3(1.,.10,.04):g>.78?vec3(1.,.55,.16):g>.62?vec3(.28,.95,.55):g>.52?vec3(1.,.20,.08):vec3(.70,.84,1.); return c*(.035+.85*on)*mark(max(f.x,f.y*1.35),.026,px); }
Look wallAt(vec3 p,vec3 n,float px){
  Look m; m.shine=vec3(0.); m.gloss=0.; m.bend=vec2(0.); m.sheen=.25; m.sharp=50.; m.color=vec3(.11,.115,.128); if(p.x<3.2&&lift(p,n,px,m)) return m; vec3 a=abs(n); float z=abs(p.z);
  if(p.x<13.6&&z<6.6){                                                      // ---- the post
    if(n.y>.8&&p.y<.05){ m.color=vec3(.012,.013,.016); m.gloss=1.1; m.sharp=160.; return m; } if(n.y<-.7&&p.y>3.){ m.color=vec3(.045); if(p.y<3.4) m.shine=COOL*mark(max(abs(every(p.x-3.,2.4))-.05,z-1.4),.02,px)*1.3; return m; }
    if(z>6.2){ cladLook(m,p.x+.4,p.y,3.5,px); m.shine*=.7; m.color*=.75; return m; }
    if(p.x>13.2){ vec2 c=vec2(every(p.z,2.4),every(p.y-.2,1.1)); m.color=vec3(.07)*(1.-.7*mark(min(1.2-abs(c.x),.55-abs(c.y)),.02,px)); if(z>1.5&&p.y>1.9&&p.y<3.1&&abs(c.x)<1.0) m.shine=lamps(vec2(p.z,p.y)*.55,px*.55,261)*.9; return m; }
    float x=p.x-9.; if(x<-.75){ m.color=vec3(.028); m.sheen=.5; m.sharp=30.; return m; }
    float v=p.y-1.02-(x+.1)*.34, s=every(abs(p.z)-3.55,1.55); if(v>.02&&x<.2){ m.color=vec3(.32); m.sheen=.8; m.sharp=90.; return m; } m.color=vec3(.085,.09,.10);
    if(n.y>.5&&x<.27){ m.color=vec3(.03); if(abs(s)>.24||x>-.12) m.shine=lamps(vec2(p.z,x),px,263); return m; } if(n.x<-.6&&p.y>1.12&&p.y<2.){ m.color=vec3(.02); m.gloss=.5; float w=abs(s); if(w<.42&&p.y>1.24&&p.y<1.62){ vec2 k=vec2(s,p.y-1.43); float r=length(k*vec2(1.,1.3)); m.shine=BEAM*(.06+.5*mark(abs(r-.17),.006,px)+.5*mark(min(abs(k.x),abs(k.y)),.003,px)+.35*mark(abs(k.y-.10*sin(k.x*18.+dSize.z*2.)),.005,px)); } else if(w<.70) m.shine=lamps(vec2(p.z,p.y)*1.3,px*1.3,265)*.8; } return m; }
  if(p.x<18.&&z<1.4&&p.y<2.8&&p.y>-.05&&length(vec2(p.x-41.,p.y-1.))>24.9){ if(n.y>.8){ m.color=vec3(.014); m.gloss=1.; } else if(a.z>.6) m.shine=COOL*mark(max(abs(every(p.x-13.9,1.2))-.05,abs(p.y-1.3)-.7),.02,px)*1.8; return m; }
  // ---- the shaft of the beam
  vec2 c=vec2(p.x-41.,p.y-1.); float r=length(c), e=25.-r, t=atan(c.y,-c.x)*3.8197186, g=abs(every(p.z-10.,20.)); if(r<1.2){ float w=haze2(vec2(p.z*.10-dSize.z*.8,t*1.5),271); m.color=vec3(0.); m.shine=mix(BEAM*.55,vec3(.62,1.,.70)*.95,smoothstep(.25,.85,w))*charge(); m.sheen=0.; return m; }
  if(abs(p.y+.16)<.18&&abs(c.x)>17.){ if(n.y>.7){ m.color=vec3(.03); m.gloss=.6; vec2 q=abs(vec2(every(p.x,.5),every(p.z,.5))); m.color*=1.-.6*mark(min(q.x,q.y),.012,px); } else m.shine=COOL*mark(abs(p.y+.16),.03,px)*.7*step(.6,a.x); return m; }
  if(p.x<20.2&&z<4.&&p.y>0.&&p.y<1.5){ m.color=vec3(.08); if(n.y>.5) m.shine=lamps(vec2(p.z,p.x),px,267); return m; } if(p.y>-.02&&p.y<1.06&&abs(c.x)<22.&&abs(c.x)>18.){ m.color=vec3(.24); m.sheen=.6; return m; }
  float i=floor(t*3.), j=floor(p.z/2.5), l=dLuck(int(i),int(j),272); vec2 q=vec2((t*3.-i-.5)*r*.0872665,p.z-(j+.5)*2.5); m.color=vec3(.115,.12,.135)*(.75+.5*l)*(1.-.65*mark(min(r*.0436-abs(q.x),1.25-abs(q.y)),.03,px));
  if(e<.9&&e>.7&&g>1.6){ m.color=vec3(.17,.175,.19); m.sheen=.5; float s=abs(every(p.z,5.)); m.shine=COOL*mark(max(abs(t-floor(t)-.5)*6.4-.06,s-.8),.03,px)*1.1*step(.55,dLuck(int(floor(t)),int(floor(p.z/5.+.5)),273)); }
  else if(r<20.7&&r>19.7){ m.color=vec3(.21,.20,.185); m.sheen=.7; m.sharp=40.; m.shine=BEAM*.9*mark(abs(abs(every(p.z-10.,20.))-.55),.03,px)*charge()*step(r,19.95); } else if(e>1.4&&g<1.4){ float s=abs(every(t*2.,1.))*r*.131; m.shine=vec3(1.,.72,.35)*mark(max(s-.12,g-.10),.04,px)*1.6; }
  else if(l>.90) m.shine=mix(COOL,vec3(1.,.75,.4),step(.96,l))*mark(max(abs(q.x)-.25,abs(q.y)-.06),.03,px)*1.3; return m; }
// With the wear of years on it.
Look lookAt(vec3 p,vec3 n,float px){ gOn=vec2(1e9); gMuch=0.; Look m=wallAt(p,n,px); finish(m,p,n,px,p.x<18.?p.y:9.,311,.95,p.x<18.?1.:.45); return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  gKeep=0.; gLit=vec3(0.); float a=s?open(p,n):.75, z=abs(p.z); if(p.x<1.9&&z<1.7) return liftLight(p,n);
  if(p.x<13.6&&z<6.6){ vec3 L=COOL*a*a*(.05+.03*n.y); float c=clamp(2.4*floor((p.x-3.)/2.4+.5)+3.,3.,12.6); L+=lampAt(p,n,vec3(c,3.2,clamp(p.z,-1.4,1.4)),vec3(.85,.90,.98),5.,s,5.); L+=lampAt(p,n,vec3(8.2,2.1,4.*sign(p.z)),vec3(.20,.30,.22),2.,false,4.); return L+cladLight(n,vec3(0.,0.,-sign(p.z)),p.x+.4,6.4-z,a); }
  vec2 c=vec2(41.-p.x,1.-p.y); float r=length(c); vec3 v=vec3(c/max(r,.1),0.); if(p.x<18.&&z<1.4&&p.y<2.8&&r>24.8){ gTo=vec3(0.,1.,0.); return COOL*a*(.30+.1*n.y)+BEAM*.3*max(dot(n,v),0.)*smoothstep(13.,18.,p.x); }
  float sh=s?.45+.55*shade(p+n*(.03+gNear),v,max(r-2.2,.1),14.):1., k=9./(r+3.)*charge(); gTo=v; gLit=BEAM*k*sh*.9; vec3 L=(BEAM*.55+.12)*k*sh*(.10*a+.50*max(dot(n,v),0.))+COOL*a*a*.075;
  float x=every(p.z-10.,20.), q=25.-r; L+=vec3(1.,.8,.5)*a*.16/(1.+x*x*.06)*exp(-q*.12); if(p.x<23.&&z<9.) L+=lampAt(p,n,vec3(18.4,3.4,0.),vec3(.7,.75,.82),5.,s,5.); return L; }
vec4 air(vec3 e){ return e.x<15.?vec4(COOL*.04,260.):vec4(BEAM*.05+COOL*.02,420.); }
#define rays glowRays
// The glow round the beam in the thin air of its shaft.
vec3 glowRays(vec3 e,vec3 d,float t){ vec2 o_=e.xy-vec2(41.,1.); float dd=max(dot(d.xy,d.xy),1e-4), at=max(-dot(o_,d.xy)/dd,0.), m=length(o_+d.xy*min(at,t<1e8?t:1e9)); float len=min(1./sqrt(dd),6.); return e.x<15.&&t<1e8&&e.x+d.x*t<16.?vec3(0.):BEAM*charge()*len*(.13*exp(-max(m-1.1,0.)*1.1)+.007*exp(-m*.16)); }
)";
} // namespace genesis::world
