#pragma once
// Level 0 of the Death Star: hangar 327, the way out of it, the control room over it, the corridor to the lift. Its walls, then what they are made of and what lights them.
// x: from the opening inwards, y: up from the deck, z: to the right.
#include "DeckField.h"

namespace genesis::world::deck {
GENESIS_LEVEL(Front,kFrontGlsl,
    // Boxes and barrels by the walls of the hangar, one group to a square of ten metres, most squares empty.
    float crates(vec3 p) {
        float i=floor(p.x/10.f); int s=p.z>0.f?1:0; float fx=p.x-i*10.f; float fz=abs(p.z)-29.f; float edge=max(min(min(fx,10.f-fx),min(fz,8.f-fz)),0.f)+1.4f; if (fz<0.f || fz>8.f) return max(-fz,fz-8.f)+1.4f;      // nothing comes nearer to the edge of its square
        float l=dLuck(int(i),s,1); if (l<.40f || i<1.5f || i>9.5f) return edge;
        if (l<.70f) { float cx=fx-5.f; cx=cx-.80f*clamp(floor(cx/.80f+.5f),-2.f,2.f); float cz=fz-4.f; cz=cz-.80f*clamp(floor(cz/.80f+.5f),-1.f,0.f); float r=sqrt(cx*cx+cz*cz); float d=max(r-.34f,p.y-1.15f); return min(min(d,max(r-.36f,abs(abs(p.y-.58f)-.30f)-.03f)),edge); }
        float a=1.1f+.8f*dLuck(int(i),s,2); float h=1.0f+.5f*dLuck(int(i),s,4);
        float d=max(max(abs(fx-5.f)-a,abs(fz-4.f)-.9f),p.y-h); d=min(d,max(max(abs(fx-4.8f+a*.4f)-.7f,abs(fz-3.9f)-.7f),p.y-h-.9f)); return min(d,edge);
    }
    // The opening of the hangar: a rectangle with round corners that goes down to the deck, metres to its edge, below zero in it.
    float portal(vec3 p) { float x=abs(p.z)-24.5f; float y=abs(p.y-10.5f)-6.f; float u=max(x,0.f); float v=max(y,0.f); return sqrt(u*u+v*v)+min(max(x,y),0.f)-5.f; }
    // A doorway with cut corners in a wall, u metres from its middle.
    float doorway(float u, float y) { float x=abs(u); return max(max(x-3.2f,y-5.8f),(x+y-7.6f)*.7071f); }
    // The nearest lamp of a wall: a rod with round ends, three to a bay below, two above the ledge.
    float rod(float u, float y) { float x=every(u-8.f,24.f); x=x-2.6f*clamp(floor(x/2.6f+.5f),-1.f,1.f); float v=y-clamp(y,3.2f,8.6f); float low=sqrt(x*x+v*v); x=abs(every(u-8.f,12.f))-2.2f; v=y-clamp(y,14.4f,20.4f); return min(low,sqrt(x*x+v*v)); }
    // Steel sheets on a wall in two sizes, each as thick as chance has it; none lies nearer than told, for the edge of a sheet stays off the edge of its square.
    float sheets(float u, float y, float e) {
        float i=floor(u/4.f); float j=floor(y/2.75f); float x=abs(u-i*4.f-2.f); float v=abs(y-j*2.75f-1.375f); float l=dLuck(int(i),int(j),51); float side=max(x-1.90f,v-1.275f); float d=min(max(side,e-.10f-.16f*l),max(.10f-side,e-.45f));
        if (e>=.9f) return min(d,e-.45f);
        if (l>.52f) { float a=l>.80f?1.f:2.f; float w=l>.80f?1.375f:.6875f; i=floor(u/a); j=floor(y/w); x=abs(u-(i+.5f)*a); v=abs(y-(j+.5f)*w); float k=dLuck(int(i),int(j),53); float top=.10f+.16f*l; side=max(x-a*.5f+.09f,v-w*.5f+.09f); d=min(d,max(max(side,k>.40f?e-top-.05f-.13f*k:e),max(abs(u-floor(u/4.f)*4.f-2.f)-1.78f,abs(y-floor(y/2.75f)*2.75f-1.375f)-1.16f))); d=min(d,max(.09f-side,e-top-.19f)); }
        return d; }
    // A wall of the hangar: piers every twelve metres, a ledge, doorways and recesses with lamps by turns, sheets between them. u: along it, e: metres off it, end: to where it ends.
    float side_(float d, float u, float y, float e, float end) {
        float pier=abs(every(u-2.f,12.f)); if (e>2.4f) return min(d,e-1.8f);
        float door=doorway(every(u-20.f,24.f),y); float r=rod(u,y);
        d=max(d,min(min(e+1.9f,-door),min(y,end))); d=max(d,min(min(e+.30f,.50f-r),end));
        d=min(d,max(max(sheets(u,y,e),.75f-door),.64f-r));
        d=min(d,max(max(pier-.95f,e-1.5f),(pier+e-2.05f)*.7071f)); d=min(d,max(max(abs(y-11.3f)-.55f,e-1.2f),(e+y-12.6f)*.7071f)); d=min(d,max(abs(y-21.6f)-.35f,e-.9f));
        d=min(d,max(max(door-.55f,-door),e-.55f));                       // the frame of a doorway
        d=min(d,max(max(abs(every(u-20.f,24.f))-3.3f,y-5.9f),max(e+1.45f,.05f-abs(every(u-20.f,24.f)))));      // its two leaves, shut
        r=r*r+(e+.10f)*(e+.10f); return min(d,sqrt(r)-.25f); }
    float hangar(vec3 p) {
        float z=abs(p.z); float d=hollow(p,1.5f,110.f,0.f,26.f,42.f);
        float pit=hollow(p,40.f,68.f,-9.f,3.f,12.f); d=max(d,pit);      // the lift is down: a pit without a rail
        d=side_(d,p.x,p.y,42.f-z,p.x-1.6f);
        float back=110.f-p.x; d=side_(d,z-4.f,p.y,back,42.f-z);
        d=min(d,max(abs(every(p.x-2.f,12.f))-.8f,24.3f-p.y)); d=min(d,max(abs(abs(p.z)-14.f)-.7f,24.8f-p.y));
        d=min(d,max((104.f+.35f*abs(p.y-16.f)-p.x)*.943f,max(abs(p.y-16.f)-3.4f,z-17.f)));                          // the window of the control room
        float hole=max(max(z-2.9f,p.y-3.9f),(z+p.y-5.9f)*.7071f); d=min(d,max(108.2f-p.x,max(-hole,max(max(z-4.4f,p.y-5.4f),(z+p.y-8.6f)*.7071f))));
        // Gantries at both ends, each on two posts.
        float g=abs(p.x-56.f)-51.f; float y=p.y-8.6f;
        d=min(d,max(max(abs(y)-.22f,abs(g-1.f)-1.3f),abs(z-37.f)-4.4f)); d=min(d,max(max(abs(abs(y-.72f)-.36f)-.045f,abs(g+.2f)-.045f),abs(z-37.f)-4.4f)); d=min(d,max(max(abs(g+.1f)-.16f,abs(abs(z-37.f)-4.1f)-.16f),p.y-8.6f));
        d=min(d,crates(p));
        // The frame of the opening: thick, with round corners, a step round its inner side.
        float o=portal(p); d=max(d,min(min(min(p.x+12.f,6.f-p.x),-o),p.y)); d=min(d,max(max(-o,o-1.5f),p.x-3.6f)); return min(d,max(max(1.0f-o,o-2.6f),p.x-2.6f));
    }
    float corridor(vec3 p) {
        float w=2.45f-.32f*abs(p.y-1.7f); float d=min(min(p.y,3.4f-p.y),(w-abs(p.z))*.95f);
        d=min(d,max(abs(every(p.x-112.f,4.f))-.16f,min(3.4f-p.y,(w-abs(p.z))*.95f)-.14f)); return min(d,min(p.x-106.f,166.f-p.x)); }
    // Metres to the nearest wall, less rather than more; below zero in it.
    float room(vec3 p) { float d=-1e3f; if (p.x<112.f) d=hangar(p); if (p.x>103.f) { d=max(d,corridor(p)); vec3 q=vec3(3.95f-p.z,p.y,p.x-150.f); if (p.z>-1.f && abs(q.z)<6.f) d=min(max(d,cabin(q)),leaves(q)); } return d; }
)
} // namespace genesis::world::deck

namespace genesis::world {
inline constexpr const char* kFrontLook=R"(
Look lookAt(vec3 p,vec3 n,float px){
  Look m; m.shine=vec3(0.); m.gloss=0.; m.bend=vec2(0.); m.sheen=.05; m.sharp=22.; vec3 a=abs(n); vec2 q=flat_(p,n); bool floor_=n.y>.8, wall=a.y<.6;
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
  if(p.x>110.){ if(p.z>1.9&&abs(p.x-150.)<3.) return liftLight(vec3(3.95-p.z,p.y,p.x-150.),vec3(-n.z,n.y,n.x)); float x=every(p.x-114.,4.); gTo=normalize(vec3(-x,3.3-p.y,-p.z*.8)); gLit=COOL*.8; return COOL*a*a*(.42+.55/(1.+x*x*1.4)*(.6+.4*abs(n.z)))*(.72+.28*n.y+.2*abs(n.z)); }
  // The hangar: long lamps in the ceiling, the nearest one throws the shadows; the white frame of the opening; the rods in the walls.
  vec3 to=vec3(8.+12.*clamp(floor((p.x-2.)/12.),0.,8.)+(p.x>54.?-3.:3.),25.2,clamp(p.z*.82,-34.,34.))-p; float d=length(to); vec3 l=to/d; float sh=s?shade(q,l,max(d-5.2,.1),6.):1.;
  float fall=600./(d*d+260.); vec3 L=COOL*a*a*(.075+.04*n.y+.04*abs(n.z))+vec3(.93,.97,1.)*1.25*fall*max(dot(n,l),0.)*sh; gTo=l; gLit=vec3(1.1)*fall*sh;
  { vec3 v=vec3(1.5-p.x,10.5-p.y,clamp(p.z,-26.,26.)-p.z); float d2=dot(v,v), c=dot(n,v)/sqrt(max(d2,.01)); L+=vec3(.80,.90,1.)*1.1*a*max(.15+.85*c,0.)*320./(d2+320.); }
  { float ez=42.-abs(p.z), back=110.-p.x, e=min(ez,back), u=back<ez?abs(p.z)-4.:p.x; if(e<14.&&p.y>-.5){ float r=rod(u,p.y), g=e+.1, d2=r*r+g*g; L+=COOL*1.0*a*max(.35+.65*(back<ez?-n.x:-n.z*sign(p.z))*-g/sqrt(max(d2,.01)),.0)/(.25+d2*.55); }
    if(p.y<0.){ vec3 v=vec3(54.-p.x,-3.-p.y,-p.z); L+=COOL*.5*a*(.4+.6*max(dot(n,normalize(v)),0.)); } }
  L+=sunIn(p,q,n,s);
  return L; }
vec3 along(vec3 p,vec3 n){ vec3 a=abs(n); return a.x>a.y&&a.x>a.z?vec3(0.,0.,1.):vec3(1.,0.,0.); }
// The haze: its colour, and how far one sees in it.
vec4 air(vec3 e){ return vec4(COOL*mix(.10,.03,smoothstep(188.,200.,e.x)),900.); }
vec3 rays(vec3 e,vec3 d,float t){ return vec3(0.); }
)";
} // namespace genesis::world
