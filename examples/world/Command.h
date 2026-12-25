#pragma once
// Level 5 of the Death Star, over the dish: the hall of the council and beside it the bridge, from which the station is led.
// x and z from the middle of the lift, y up from the deck. The table is round and black with twelve seats, one of them with a high back, and the screen of the bridge has five
// sides (Wookieepedia); sizes, the pit and how the rooms join are ours.
#include "DeckField.h"

namespace genesis::world::deck {
GENESIS_LEVEL(Command,kCommandGlsl,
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
    // A way with upright walls, its ceiling on beams.
    float lobby(vec3 p, float a, float b, float w) { float z=w-abs(p.z); float d=min(min(p.x-a,b-p.x),min(p.y,3.2f-p.y)); d=min(d,clad(p.x-a+1.2f,p.y,z)); return min(d,max(abs(every(p.x-a-.3f,1.6f))-.12f,2.98f-p.y)); }
    float council(vec3 p) {
        float x=p.x-20.f; float z=abs(p.z); float ex=8.f-abs(x); float ez=8.f-z; float ed=8.f-(abs(x)+z)*.7071068f; float e=min(ex,min(ez,ed)); float u=p.z; if (ez<ex) u=x; if (ed<=e) u=(abs(x)-z)*.7071068f; float e2=max(min(ex,ez),min(max(ex,ez),ed));
        float d=min(min(p.y,5.2f-p.y),min(clad(u+.6f,p.y,e),e2-.17f)); float r=sqrt(x*x+p.z*p.z);
        d=min(d,max(abs(r-7.2f)-.25f,4.9f-p.y)); d=min(d,max(max(abs(r-2.7f)-.42f,abs(p.y-4.25f)-.16f),-1.f)); d=min(d,max(abs(abs(x)-1.f)-.04f,max(abs(z-2.45f)-.04f,4.2f-p.y)));      // the ring of light and its rods
        d=min(d,max(r-2.9f,abs(p.y-.76f)-.045f)); d=min(d,max(r-2.65f,abs(p.y-.66f)-.07f)); d=min(d,max((r-1.05f+.35f*p.y)*.9438f,p.y-.7f));                    // the table
        // Twelve seats round it, turned to its middle.
        float t=atan(p.z,x)*1.9098593f; t=(t-floor(t)-.5f)*.5235988f; float cx=abs(r*cos(t-1.5707963f)); float cz=r*cos(t)-3.75f;
        float s=max(max(cx-.31f,abs(cz)-.31f),abs(p.y-.45f)-.075f); s=min(s,max(max(cx-.31f,abs(cz-.33f-(p.y-.8f)*.13f)-.055f),abs(p.y-.93f)-.46f)); s=min(s,max(max(abs(cx-.35f)-.045f,abs(cz-.02f)-.27f),abs(p.y-.62f)-.035f)); s=min(s,max(max(cx-.07f,abs(cz)-.07f),p.y-.42f)); s=min(s,max(max(cx-.28f,abs(cz)-.05f),p.y-.05f)); d=min(d,s*.96f);
        float qx=x+.970571f; float qz=p.z+3.622222f; float a=qx*-.258819f-qz*.9659258f; float b=abs(qx*.9659258f-qz*.258819f); return min(d,max(max(b-.36f,abs(a-.33f-(p.y-.8f)*.13f)-.075f),abs(p.y-1.05f)-.78f)*.96f); }      // the seat of the one who leads
    // The bridge: a deck with a way out into the room, a pit to both sides of it with rows of desks, the great screen before all.
    float desk(vec3 p) { float z=abs(p.z)-7.f; float x=p.x-48.f; x=x-4.6f*clamp(floor(x/4.6f+.5f),-1.f,1.f); float y=p.y+1.5f;
        float far=max(max(abs(x)-1.4f,abs(z)-3.2f),y-1.5f); if (far>.8f) return far-.1f; float w=abs(z)-3.f;
        float d=max(max(w,abs(x)-.42f),max(y-1.22f,(y-.98f-x*.55f)*.876f)); d=max(d,-max(max(w+.1f,x+.12f),y-.62f)); float s=abs(z-1.3f*clamp(floor(z/1.3f+.5f),-2.f,2.f)); d=min(d,max(max(s-.27f,abs(x+.95f)-.25f),abs(y-.44f)-.06f)); d=min(d,max(max(s-.27f,abs(x+1.22f)-.05f),abs(y-.80f)-.36f)); return min(d,min(max(max(s-.06f,abs(x+.95f)-.06f),y-.4f),3.2f-abs(x))); }      // the next desk may stand so near
    float screen(vec3 p) { float y=p.y-3.1f; float z=abs(p.z); return max(max(abs(y)-2.6f,z-5.2f),(z*.5f+y)*.8944272f-3.6f); }      // five sides: flat below, a roof above
    float bridge(vec3 p) {
        float z=abs(p.z); float d=min(p.y+1.5f,6.8f-p.y); d=min(d,clad(p.x,p.y+1.5f,11.f-z)); d=min(d,min(p.x-31.2f,57.f-p.x));
        d=min(d,max(p.x-38.f,p.y)); d=min(d,max(max(p.x-49.f,p.y),z-1.7f)); d=min(d,max(max(abs(p.x-47.5f)-1.7f,p.y),z-3.f));      // the deck, the way out, the place before the screen
        float g=max(max(min(p.x-38.f,99.f),1.7f-z),-1.f); g=min(max(p.x-38.f,z-10.9f),50.f);
        float r=max(abs(p.x-37.9f)-.03f,1.85f-z); r=min(r,max(abs(z-1.62f)-.03f,max(38.f-p.x,p.x-45.9f))); r=min(r,max(abs(z-2.92f)-.03f,max(45.9f-p.x,p.x-49.1f))); r=min(r,max(abs(p.x-49.1f)-.03f,z-2.95f)); d=min(d,max(r,abs(abs(p.y-.72f)-.28f)-.025f));      // its rails
        float f=max(r,max(p.y-1.f,-p.y)); f=max(f,max(abs(every(p.x-37.9f,1.6f))-.025f,-1.f)); f=min(f,99.f); d=min(d,max(max(r,p.y-1.f),max(abs(every(p.x-37.9f,1.4f))-.03f,abs(every(p.z+.22f,1.4f))-9.f)));
        d=min(d,desk(p)); float q=screen(p); d=min(d,max(max(q-.45f,-q),56.55f-p.x)); d=min(d,max(q,56.85f-p.x));
        d=min(d,max(abs(every(p.x-33.f,4.f))-.35f,6.2f-p.y)); return min(d,max(max(abs(p.x-34.f)-1.6f,9.6f-z),(p.y-1.15f+.5f*(10.4f-z))*.89f)); }
    float room(vec3 p) { float d=cabin(p); if (p.x>1.3f && p.x<14.f) d=max(d,lobby(p,1.9f,13.3f,1.9f)); if (p.x>11.5f && p.x<28.5f) d=max(d,council(p)); if (p.x>25.5f && p.x<33.5f) d=max(d,lobby(p,26.7f,32.6f,1.7f)); if (p.x>30.5f) d=max(d,bridge(p)); return min(d,leaves(p)); }
)
} // namespace genesis::world::deck

namespace genesis::world {
inline constexpr const char* kCommandLook=R"(
const vec3 LINE=vec3(.30,1.,.72);
// What clad() of the walls is painted with: smooth steel, a tone for each plate, slots of light with round ends in every fourth bay. top: height of the room.
void cladLook(inout Look m,float u,float y,float top,float px){
  float i=floor(u/1.2), j=floor(y/1.3), x=u-(i+.5)*1.2, l=dLuck(int(i),int(j),63); m.color=vec3(.165,.168,.174)*(.72+.56*l); m.sheen=.30; m.sharp=46.; vec2 z=vec2(.6-abs(x),.65-abs(y-(j+.5)*1.3)); m.color*=1.-.55*mark(min(z.x,z.y),.018,px); m.color+=.10*mark(abs(min(z.x,z.y)-.045),.010,px)*step(.45,haze2(vec2(u,y)*5.,97));
  if(l>.35&&y<top-.1) later(vec2(u,y),vec2(1.2,1.3),68,.7);
  if(i-4.*floor(i*.25)<.5&&abs(x)<.54){ gMuch=0.; m.color=vec3(.10,.105,.115); float c=clamp(floor(x/.32+.5),-1.,1.), v=every(y-.27*abs(c),.54), r=length(vec2(x-c*.32,max(abs(v)-.165,0.))); if(y>.35&&y<top-.35) m.shine=vec3(.86,.93,1.)*mark(r,.050,px)*3.1; } }
// Light of those panels, near them. u: along the wall, e: metres off it, w: from the wall into the room.
vec3 cladLight(vec3 n,vec3 w,float u,float e,float a){ float x=every(u-.6,4.8), k=1./(1.+x*x*.7+e*e*.30); return COOL*a*k*(.30+.70*max(-dot(n,w)*.6+.4,0.))*.42; }
float turnOf(vec3 p,out float e){ float x=p.x-20., ex=8.-abs(x), ez=8.-abs(p.z), ed=8.-(abs(x)+abs(p.z))*.7071068; e=min(ex,min(ez,ed)); return (ed<=e?(abs(x)-abs(p.z))*.7071068:ez<ex?x:p.z)+.6; }
// Blocks of small lamps on a desk, eight by four and a gap: each block of one colour, a few of its lamps lit. q: metres on the desk.
vec3 lamps(vec2 q,float px,int seed){ vec2 b=q/vec2(.085,.085), i=floor(b), f=abs(b-i-.5)*.085; vec2 k=floor(i/vec2(10.,5.)), o_=i-k*vec2(10.,5.); if(o_.x>7.5||o_.y>3.5) return vec3(0.); float h=dLuck(int(i.x),int(i.y),seed), g=dLuck(int(k.x),int(k.y),seed+1), on=step(.38+.35*fract(g*7.),h)*step(.12,fract(h*9.+dSize.z*.11)); vec3 c=h>.965?vec3(1.,.10,.04):g>.78?vec3(1.,.55,.16):g>.62?vec3(.28,.95,.55):g>.52?vec3(1.,.20,.08):vec3(.70,.84,1.); return c*(.035+.85*on)*mark(max(f.x,f.y*1.35),.026,px); }
// What stands on the great screen, of our own making: a world as a net of lines, the path of the station round it, columns of figures. q: metres from its middle.
vec3 drawn(vec2 q,float px){ vec3 c=vec3(.004,.016,.018); vec2 g=abs(vec2(every(q.x,.65),every(q.y,.65))); c+=LINE*.05*mark(min(g.x,g.y),.008,px);
  vec2 k=q-vec2(-.7,-.35); float r=length(k), R=1.65; if(r<R){ float z=sqrt(R*R-r*r), t=dSize.z*.06; vec3 s=vec3(k.x,k.y*.94-z*.34,z*.94+k.y*.34)/R; float la=asin(clamp(s.y,-1.,1.)), lo=atan(s.x,s.z)+t, w=max(px/max(z,.25),.004); c+=LINE*.55*(mark(abs(every(la,.2617994)),.012,w)+mark(abs(every(lo,.2617994))*cos(la),.012,w))*(.35+.65*z/R); }
  c+=LINE*1.1*mark(abs(r-R),.022,px); vec2 h=vec2(k.x*.94+k.y*.34,(k.y*.94-k.x*.34)*3.2); float o_=length(h); c+=LINE*.5*mark(abs(o_-2.7)*.55,.014,px)*step(.5,fract(atan(h.y,h.x)*9.55)); float t=dSize.z*.05; vec2 b=vec2(cos(t),sin(t)/3.2)*2.7; b=vec2(b.x*.94-b.y*.34,b.x*.34+b.y*.94); c+=vec3(1.,.55,.2)*1.4*mark(max(abs(k.x-b.x),abs(k.y-b.y)),.07,px)*step(.4,fract(dSize.z*.7));
  if(q.x>2.7&&q.x<4.6&&q.y>-2.2&&q.y<1.1){ vec2 f=vec2((q.x-2.7)*9.,(q.y+2.2)*6.), i=floor(f); f=fract(f)-.5; c+=LINE*.7*step(.45,dLuck(int(i.x),int(i.y)+int(floor(dSize.z*.8+i.y*.37)),251))*mark(max(abs(f.x)/9.,abs(f.y)/6.),.034,px); } return c; }
Look wallAt(vec3 p,vec3 n,float px){
  Look m; m.shine=vec3(0.); m.gloss=0.; m.bend=vec2(0.); m.sheen=.2; m.sharp=50.; m.color=vec3(.13,.135,.15); if(p.x<3.2&&lift(p,n,px,m)) return m; vec3 a=abs(n); float z=abs(p.z), x=p.x-20.; bool top_=n.y>.7;
  if(p.x<12.2||(p.x>27.8&&p.x<31.3)){ float s=p.x<13.?1.9:26.7; if(top_){ m.color=vec3(.016,.017,.020); m.gloss=1.1; m.sharp=160.; return m; } if(n.y<-.7){ m.color=vec3(.07); if(p.y<3.05) m.shine=COOL*mark(abs(z-.75)-.45,.03,px)*2.0; return m; } if(a.z>.5) cladLook(m,p.x-s+1.2,p.y,3.1,px); return m; }
  if(p.x<29.){                                                            // ---- the council
    float r=length(vec2(x,p.z)), e; if(p.y>.55&&p.y<.9&&r<3.){ m.color=vec3(.007); m.gloss=1.35; m.sheen=.45; m.sharp=220.; if(n.y>.7) m.shine=COOL*mark(abs(r-2.72),.010,px)*.35+vec3(.6,.8,1.)*mark(abs(r-.72),.05,px)*.5; return m; }
    if(r<1.3&&p.y<.7){ m.color=vec3(.05); return m; } if(p.y>.03&&p.y<1.9&&r<4.9){ m.color=vec3(.036,.037,.041); m.sheen=.55; m.sharp=30.; if(p.y<.36) m.color=vec3(.16); return m; }
    if(top_&&p.y<.1){ m.color=vec3(.014,.015,.018); m.gloss=1.1; m.sharp=160.; m.shine=COOL*mark(abs(r-4.9),.02,px)*.6; return m; }
    if(p.y>4.&&r<3.3){ m.color=vec3(.09); if(n.y<-.7&&p.y<4.2) m.shine=vec3(.92,.97,1.)*mark(abs(r-2.7)-.30,.02,px)*3.4; return m; } if(n.y<-.7){ m.color=vec3(.075); return m; }
    float u=turnOf(p,e); if(e<.18) cladLook(m,u,p.y,5.,px); return m; }
  // ---- the bridge
  if(p.x>56.5){ float q=screen(p); if(q<0.&&a.x>.6){ m.color=vec3(.002); m.sheen=0.; m.gloss=.25; m.shine=drawn(vec2(-p.z,p.y-3.1),px); return m; } if(q<.5){ m.color=vec3(.12); m.shine=LINE*.25*mark(abs(q-.42),.015,px); return m; } vec2 k=vec2(every(p.z,1.8),every(p.y,1.4)); m.color=vec3(.085)*(1.-.6*mark(min(.9-abs(k.x),.7-abs(k.y)),.02,px)); return m; }
  if(z>10.7){ cladLook(m,p.x,p.y+1.5,8.2,px); m.shine*=.55; m.color*=.75; return m; }
  if(top_&&p.y>-.05&&p.y<.05){ m.color=vec3(.012,.013,.016); m.gloss=1.15; m.sharp=170.; float g=min(p.x>38.?abs(z-1.45):9.,p.x<38.&&z>1.7?abs(p.x-37.7):9.); m.shine=COOL*mark(g,.02,px)*.8; return m; }
  if(top_&&p.y<-1.45){ m.color=vec3(.03); m.gloss=.5; return m; }
  if(p.y<0.&&p.x>41.&&z>3.6&&z<10.4){ float w=p.x-48.; w-=4.6*clamp(floor(w/4.6+.5),-1.,1.); float y=p.y+1.5; if(w<-.6){ m.color=vec3(.03); m.sheen=.4; return m; } m.color=vec3(.10,.105,.115); if(w>-.43&&y>.55&&n.x<-.1){ m.color=vec3(.02); m.gloss=.3; m.shine=lamps(vec2(p.z,w+floor(p.x/4.6)*4.25),px,252); } return m; }
  if(p.x<36.&&z>9.3&&p.y>.1&&n.y>.3){ m.color=vec3(.02); m.shine=lamps(vec2(p.x,z),px,253); return m; }
  if(n.y<-.7){ m.color=vec3(.05); m.sheen=0.; if(p.y<6.3) m.shine=COOL*mark(max(abs(every(p.z,5.))-1.2,abs(every(p.x-33.,4.))-.10),.02,px)*1.3; return m; }
  if(p.y>.03&&p.y<1.05&&p.x>37.5&&z<9.&&p.x<49.3){ m.color=vec3(.22); m.sheen=.6; return m; }
  return m; }
// With the wear of years on it.
Look lookAt(vec3 p,vec3 n,float px){ gOn=vec2(1e9); gMuch=0.; Look m=wallAt(p,n,px); finish(m,p,n,px,p.x>38.&&p.y<0.?p.y+1.5:p.y,311,.9,1.); return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  gKeep=0.; gLit=vec3(0.); float a=s?open(p,n):.75, x=p.x-20., z=abs(p.z); if(p.x<1.9) return liftLight(p,n);
  if(p.x<12.2||(p.x>27.8&&p.x<31.3)){ gTo=normalize(vec3(0.,3.1-p.y,(p.z>0.?.75:-.75)-p.z)); gLit=COOL*.7; vec3 w=vec3(0.,0.,-sign(p.z)); return COOL*a*a*(.34+.34*max(dot(n,gTo),0.)+.10*n.y)+cladLight(n,w,p.x-(p.x<13.?1.9:26.7)+1.2,1.9-z,a); }
  if(p.x<29.){ vec2 o_=vec2(x,p.z); float r=length(o_), e; vec2 w=r>.05?o_/r:vec2(0.,1.); vec3 L=COOL*a*a*(.045+.03*n.y), at=vec3(20.+w.x*2.7,4.0,w.y*2.7); L+=lampAt(p,n,at,vec3(1.9,1.98,2.08),7.,s,5.); at=vec3(20.-w.x*2.7,4.0,-w.y*2.7); L+=lampAt(p,n,at,vec3(1.9,1.98,2.08),7.,s,5.)*.8;
    float u=turnOf(p,e); vec3 v=e==8.-abs(x)?vec3(-sign(x),0.,0.):e==8.-z?vec3(0.,0.,-sign(p.z)):normalize(vec3(-sign(x),0.,-sign(p.z))); return L+cladLight(n,v,u,e,a); }
  vec3 L=COOL*a*a*(.030+.02*n.y); L+=lampAt(p,n,vec3(56.2,3.1,clamp(p.z,-3.5,3.5)),vec3(.22,.62,.50),34.,s,4.); float c=4.*floor((p.x-33.)/4.+.5)+33.; L+=lampAt(p,n,vec3(clamp(c,33.,53.),6.1,5.*clamp(floor(p.z/5.+.5),-2.,2.)),vec3(.50,.54,.60),9.,s,5.);
  if(p.y<0.&&p.x>38.) L+=COOL*a*.10; return L+cladLight(n,vec3(0.,0.,-sign(p.z)),p.x,11.-z,a)*.7; }
vec4 air(vec3 e){ return vec4(COOL*.03,300.); }
)";
} // namespace genesis::world
