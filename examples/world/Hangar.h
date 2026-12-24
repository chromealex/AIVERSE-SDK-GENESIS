#pragma once
// Level 0 of the Death Star: hangar 327, the way out of it, the control room over it, the corridor to the lift. Its walls, then what they are made of and what lights them.
// x: from the opening inwards, y: up from the deck, z: to the right.
#include "DeckField.h"

namespace genesis::world::deck {
GENESIS_LEVEL(Front,kFrontGlsl,
    // Boxes and barrels on the deck, one group to a square of ten metres, most squares empty.
    float crates(vec3 p) {
        float i=floor(p.x/10.f); int s=p.z>0.f?1:0; float fx=p.x-i*10.f; float fz=abs(p.z)-24.f; float edge=max(min(min(fx,10.f-fx),min(fz,8.f-fz)),0.f)+1.4f; if (fz<0.f || fz>8.f) return max(-fz,fz-8.f)+1.4f;      // nothing comes nearer to the edge of its square
        float l=dLuck(int(i),s,1); if (l<.34f || i<1.5f || i>8.5f) return edge;
        if (l<.60f) { float cx=fx-5.f; cx=cx-.80f*clamp(floor(cx/.80f+.5f),-2.f,2.f); float cz=fz-4.f; cz=cz-.80f*clamp(floor(cz/.80f+.5f),-1.f,0.f); float r=sqrt(cx*cx+cz*cz); float d=max(r-.34f,p.y-1.15f); return min(min(d,max(r-.36f,abs(abs(p.y-.58f)-.30f)-.03f)),edge); }
        float a=1.1f+.8f*dLuck(int(i),s,2); float h=1.0f+.5f*dLuck(int(i),s,4);
        float d=max(max(abs(fx-5.f)-a,abs(fz-4.f)-.9f),p.y-h); d=min(d,max(max(abs(fx-4.8f+a*.4f)-.7f,abs(fz-3.9f)-.7f),p.y-h-.9f)); return min(d,edge);
    }
    // The opening of the hangar: a rectangle with round corners that goes down to the deck, metres to its edge, below zero in it.
    float portal(vec3 p) { float x=abs(p.z)-24.5f; float y=abs(p.y-10.5f)-6.f; float u=max(x,0.f); float v=max(y,0.f); return sqrt(u*u+v*v)+min(max(x,y),0.f)-5.f; }
    // A hole with eight sides, u from its middle, its height y0 to y1, corners cut by c; below zero in it.
    float eight(float u, float y, float w, float y0, float y1, float c) { float x=abs(u)-w; float v=abs(y-(y0+y1)*.5f)-(y1-y0)*.5f; return max(max(x,v),(x+v+c)*.7071f); }
    // The kind of the panel number i of a wall: 0 gives light, 1 has grilles, 2 long ribs, 3 boxes.
    int kind(float i, int s) { if (abs(every(i,4.f))<.25f) return 0; return 1+int(dLuck(int(i),s,71)*2.99f); }
    // Panels 1.2 m wide, bolted to a wall; e: metres off it. Nothing on them is thicker than .17.
    float panels(float u, float y, float e, int s) {
        if (e>.5f) return e-.17f;
        float i=floor(u/1.2f); float x=abs(u-(i+.5f)*1.2f); int k=kind(i,s); float d=min(e,max(x-.585f,e-.05f));
        d=min(d,max(max(x-.55f,abs(y-.27f)-.19f),e-.10f)); d=min(d,max(max(abs(x-.46f)-.035f,abs(y-.27f)-.10f),e-.14f));
        if (k==1) {
            d=min(d,max(max(x-.48f,abs(abs(y-1.62f)-.16f)-.12f),max(abs(every(y,.06f))-.012f,e-.10f))); d=min(d,max(max(max(abs(y-1.62f)-.31f,.29f-abs(y-1.62f)),x-.52f),e-.12f));
            d=min(d,max(max(x-.50f+.08f*(y-1.95f),abs(y-2.60f)-.62f),e-.11f)); d=min(d,max(max(x-.17f,abs(y-2.55f)-.50f),e-.15f)); d=min(d,max(max(x-.46f,abs(y-.92f)-.34f),e-.11f)); d=min(d,max(max(abs(x-.06f)-.03f,abs(y-1.0f)-.08f),e-.17f));
        } else if (k==2) {
            d=min(d,max(max(abs(x-.36f)-.12f,abs(y-1.95f)-1.32f),e-.13f)); d=min(d,max(max(x-.07f,abs(y-1.95f)-1.32f),e-.10f)); d=min(d,max(max(x-.42f,abs(abs(y-1.9f)-.62f)-.05f),e-.16f));
        } else if (k==3) {
            d=min(d,max(max(x-.50f,abs(y-1.02f)-.42f),e-.12f)); d=min(d,max(max(x-.50f,abs(y-1.66f)-.13f),max(abs(every(y,.065f))-.014f,e-.10f))); d=min(d,max(max(x-.46f-.05f*(y-2.5f),abs(y-2.55f)-.60f),e-.10f)); d=min(d,max(max(abs(x-.30f)-.09f,abs(y-2.5f)-.42f),e-.14f));
        }
        d=min(d,max(max(x-.54f,abs(y-3.66f)-.30f),e-.09f)); return min(d,max(.6f-x,e-.17f)); }
    // How far the side walls of the hangar stand off z=42 at a height: they lean inwards.
    float lean(float y) { return .7f+.075f*y; }
    // A rib of the side walls every nine metres: at its foot it comes out into a long slanted desk with a dark hollow under it.
    float ribs(float u, float y, float e) {
        float x=abs(every(u-6.5f,9.f)); if (e>8.5f) return e-7.2f;
        float w=(e-lean(y))*.997f; float d=w; float i=floor((u-2.f)/9.f); float j=floor(y/5.2f);
        d=min(d,max(x-4.42f,w-.16f)); d=min(d,max(x-1.15f,w-.34f)); d=min(d,max(x-.34f,w-.50f));
        float v=abs(y-j*5.2f-2.6f); float l=dLuck(int(i),int(j),51); if (l>.35f) d=min(d,max(max(abs(x-2.75f)-1.2f,v-1.9f*l),w-.24f)); if (l>.7f) d=min(d,max(max(abs(x-2.75f)-.45f,v-.8f),w-.34f));
        float slope=(e+y-10.2f)*.7071f; float under=(1.3f+.22f*e-y)*.976f; float side=x-3.0f;
        float f=max(max(slope,under),max(side,e-7.0f)); f=min(f,max(max(max(slope-.12f,under),max(x-2.5f,e-6.7f)),max(1.0f-x,abs(every(e+.4f,1.55f))-.66f))); f=min(f,max(max(slope-.16f,under),max(x-.34f,e-6.8f)));
        d=min(d,f); return min(d,max(max(x-2.2f,y-3.f),e-3.2f)); }      // what carries the desk
    // A girder of lattice: a, b across it, u along it; half: how far its chords are apart.
    float lattice(float a, float b, float u, float half_, float thin) {
        float x=abs(a)-half_; float y=abs(b)-half_; float far=max(x,y); if (far>.8f) return far-.2f;
        float s=half_*2.f; float d=max(abs(x),abs(y))-thin; float t=thin*.6f; float r=abs(every(u,s))-t;
        d=min(d,max(max(abs(x)-t,abs(b)-half_),min(r,abs(every(u+b,s))*.7071f-t))); return min(d,max(max(abs(y)-t,abs(a)-half_),min(r,abs(every(u+a,s))*.7071f-t))); }
    float hangar(vec3 p) {
        float z=abs(p.z); float d=hollow(p,1.5f,110.f,0.f,26.f,42.f); d=min(d,ribs(p.x,p.y,42.f-z));
        d=max(d,hollow(p,40.f,68.f,-.22f,3.f,12.f));                                 // the lift, a hand lower than the deck
        d=min(d,max(abs(every(p.x-2.f,9.f))-.7f,24.3f-p.y)); d=min(d,max(abs(abs(p.z)-14.f)-.7f,24.8f-p.y));
        d=min(d,max(p.x-1.8f,31.f-z));
        d=min(d,crates(p));
        if (p.x<26.f && p.x>8.f && p.z>20.f) d=min(d,max(lattice(p.x-17.f,p.z-31.f,p.y,.75f,.07f),p.y-17.f)); else if (p.z>14.f) { float mx=p.x-17.f; float mz=p.z-31.f; d=min(d,max(max(abs(mx),abs(mz))-2.f,.8f)); }
        // The back wall, two and a half times as large as the panels of a corridor.
        float back=110.f-p.x; if (back<17.f) {
            d=min(d,panels(p.z*.4f+.6f,p.y*.4f-floor(p.y*.4f/4.f)*4.f,back*.4f,7)*2.5f);
            d=min(d,max(max((104.f+.35f*abs(p.y-16.f)-p.x)*.943f,abs(p.y-16.f)-3.6f),z-17.f));
            float g=p.x-99.5f; d=min(d,max(lattice(g,p.y-9.6f,p.z,.8f,.09f),z-40.f)); g=p.x-97.f; d=min(d,sqrt(g*g+(p.y-8.3f)*(p.y-8.3f))-.38f); g=p.x-98.1f; d=min(d,sqrt(g*g+(p.y-7.9f)*(p.y-7.9f))-.22f);
            d=min(d,max(max(abs(p.x-98.3f)-2.f,abs(p.y-8.9f)-.06f),z-40.f)); d=min(d,max(max(abs(p.x-98.4f)-.45f,abs(abs(z-22.f)-10.f)-.4f),p.y-9.f)); d=min(d,max(max(abs(p.x-96.5f)-.04f,abs(abs(p.y-9.5f)-.45f)-.04f),z-40.f)); }
        else d=min(d,back-13.9f);
        // Two tanks behind the lift with their pipes, and a slanted blade beside each.
        { float tx=p.x-91.f; float tz=z-15.f; float r=sqrt(tx*tx+tz*tz+p.y*p.y); d=min(d,r-3.4f); d=min(d,max(max(r-3.62f,abs(every(r>9.f?0.f:p.y+.5f,1.1f))-.10f),-p.y)); r=sqrt(tz*tz+(p.y-.8f)*(p.y-.8f)); d=min(d,max(r-.42f,91.f-p.x)); tz=z-16.2f; r=sqrt(tz*tz+(p.y-.6f)*(p.y-.6f)); d=min(d,max(r-.28f,91.f-p.x)); }
        d=min(d,max(max(abs(z-21.f+.25f*p.y)*.97f-.12f,(abs(p.x-90.f)+p.y*.6f-7.f)*.857f),p.y-9.5f));
        // The way out: a frame of steps, an opening with eight sides, slots with lamps beside it.
        if (back<8.f) { float o=eight(p.z,p.y,4.4f,.28f,4.5f,1.45f); float box=max(z-6.6f,p.y-6.2f); d=min(d,max(108.7f-p.x,max(box,.0f-o))); d=min(d,max(108.35f-p.x,max(max(z-5.35f,p.y-5.3f),.38f-o)));
            d=min(max(d,min(min(-o,min(p.x-107.f,113.2f-p.x)),4.5f-p.y)),max(108.9f-p.x,max(p.y-.27f,z-4.4f)));
            d=max(d,min(min(p.x-108.f,109.05f-p.x),min(.13f-abs(z-5.95f),.36f-abs(every(p.y-.7f,1.0f))))); }
        // The frame of the opening: thick, with round corners, a step round its inner side.
        float o=portal(p); d=max(d,min(min(min(p.x+12.f,6.f-p.x),-o),p.y)); d=min(d,max(max(-o,o-1.5f),p.x-3.6f)); return min(d,max(max(1.0f-o,o-2.6f),p.x-2.6f));
    }
    // The hall behind the way out: 16 by 14 metres; to the left a blast door with eight sides, to the right the stairs, ahead the corridor to the lift.
    float across(float d, float x, float high) { return min(d,max(abs(every(x-112.4f,1.6f))-.55f,high-.16f)); }
    float hall(vec3 p) {
        float d=min(p.y,4.6f-p.y); d=across(d,p.x,4.6f-p.y); float right=7.f-p.z; float left=7.f+p.z; float ahead=127.6f-p.x; float behind=p.x-111.6f;
        float o=eight(p.x-119.2f,p.y,3.1f,.20f,4.2f,1.35f);
        d=min(d,panels(p.x,p.y,right,1)); d=min(d,max(panels(p.x,p.y,left,2),min(left,.45f-o))); d=min(d,max(max(.02f-o,o-.36f),left-.20f)); d=max(d,min(min(-o,left+.42f),4.f-left));
        d=min(d,panels(p.z+.6f,p.y,ahead,3)); d=min(d,panels(p.z+.6f,p.y,behind,4));
        d=max(d,min(-eight(p.z,p.y,4.4f,.28f,4.5f,1.45f),min(p.x-108.f,2.4f-behind)));
        float cx=abs(p.z)-6.3f; float cy=p.x-126.8f; float r=sqrt(cx*cx+cy*cy); d=min(d,r-.24f); return min(d,max(r-.34f,1.9f-abs(p.y-2.3f))); }
    float corridor(vec3 p) {
        float z=abs(p.z); float d=min(p.y,3.4f-p.y); d=across(d,p.x,3.4f-p.y); d=min(d,min(p.x-126.f,166.f-p.x)); if (p.x>164.f) d=min(d,panels(p.z+.6f,p.y,166.f-p.x,8));
        return min(d,panels(p.x,p.y,2.4f-z,p.z>0.f?5:6)); }
    // The stairs from the hall up to the control room, 13 metres, and the passage behind the wall of the hangar.
    float climb(float z) { return clamp((z-9.f)*.684f,0.f,13.f); }
    float stairs(vec3 p) {
        float f=climb(p.z); float up=min((p.y-climb(p.z+.31f)-.01f)*.825f,p.y+0.f); float k=floor((p.z-9.f)/.3f); float top=clamp((k+1.f)*.2052f,0.f,13.f); float on=min(p.y-top,k<-1.f||k>62.f?9.f:max((k+1.f)*.3f+9.f-p.z,.0f)); if (p.y-top<.4f) up=max(up,min(on,p.y-top)); 
        float d=min(min(p.x-113.f,115.6f-p.x),min(up,(f+2.8f-p.y)*.825f)); d=min(d,min(p.z-5.6f,31.f-p.z)); return d; }
    float booth(vec3 p) {
        float z=abs(p.z); float d=min(min(min(p.x-105.2f,112.8f-p.x),min(p.y-13.f,17.2f-p.y)),16.f-z);
        d=min(d,panels(p.z+.6f,p.y-13.f,112.8f-p.x,9)); d=min(d,max(max(p.x-106.3f+.5f*(p.y-13.65f),p.y-13.75f),z-15.f)*.89f); d=min(d,max(max(abs(p.x-109.9f)-.45f,abs(z-12.6f)-2.f),p.y-13.95f)); d=min(d,max(max(abs(p.x-109.9f)-.10f,abs(z-12.6f)-1.8f),max(p.y-14.75f,abs(every(z,1.3f))-.55f)));
        d=max(d,min(min(min(p.x-110.9f,113.f-p.x),min(p.y-13.f,15.8f-p.y)),min(p.z-14.f,31.f-p.z))); d=max(d,min(min(min(p.x-110.9f,115.6f-p.x),min(p.y-13.f,15.8f-p.y)),min(p.z-28.f,31.f-p.z)));
        d=max(d,min(min(p.x-101.f,106.6f-p.x),min(min(p.y-13.8f,16.9f-p.y),15.4f-z))); return min(d,max(max(abs(p.x-104.75f)-.10f,abs(every(p.z,5.13f))-.07f),max(z-15.5f,abs(p.y-15.35f)-1.65f))); }
    // Metres to the nearest wall, less rather than more; below zero in it.
    float room(vec3 p) {
        float d=-1e3f; if (p.x<113.f) d=hangar(p); if (p.x>99.f && p.y>11.f) d=max(d,booth(p)); if (p.x<107.f) return d;
        d=max(d,hall(p)); if (p.z>4.f) d=max(d,stairs(p)); if (p.x>124.f) { d=max(d,corridor(p)); vec3 q=vec3(3.95f-p.z,p.y,p.x-150.f); if (p.z>-1.f && abs(q.z)<6.f) d=min(max(d,cabin(q)),leaves(q)); } return d; }
)
} // namespace genesis::world::deck

namespace genesis::world {
inline constexpr const char* kFrontLook=R"(
const vec3 ICE=vec3(.50,.66,1.);
bool rear(vec3 p){ return p.x>107.3; }
// The slots of a panel of light, x from its middle: five columns of short rods, one longer than the next; metres to the nearest, below zero in it.
float slots(float x,float y){ float i=clamp(floor(x/.2+.5),-2.,2.), u=x-i*.2, odd=abs(every(i,2.)); y-=.12; float b=floor(y/1.12), v=y-b*1.12, m=odd>.5?.36:.74, h=v<m?m*.5:(1.12-m)*.5, c=v<m?m*.5:m+h; v=max(abs(v-c)-h+.095,0.); return sqrt(u*u+v*v)-.050; }
Look steel(vec3 tone){ Look m; m.color=tone; m.shine=vec3(0.); m.gloss=.16; m.bend=vec2(0.); m.sheen=.24; m.sharp=40.; return m; }
Look panelLook(float u,float y,float e,int s,float px){
  Look m=steel(vec3(.17,.175,.19)); float i=floor(u/1.2), x=u-(i+.5)*1.2; int k=kind(i,s);
  if(k==0&&y>.5){ m.color=vec3(.12,.125,.135); if(e>.03){ float c=slots(x,y); float on=smoothstep(px*.7,-px*.7,c); on=mix(on,.32,smoothstep(.05,.16,px)); on*=step(abs(x),.52); m.shine=vec3(.93,.97,1.)*on*2.3; m.color*=1.-.6*mark(abs(c-.012),.012,px); m.gloss*=1.-on; } return m; }
  m.color*=.90+.22*dLuck(int(i),s,73); if(e<.035) m.color*=.35; else if(k==1&&abs(abs(y-1.62)-.16)<.12&&e<.09) m.color*=.25; else if(k==3&&abs(y-1.66)<.13&&e<.09) m.color*=.25;
  if(k==3&&abs(y-2.95)<.14&&abs(x)<.18&&e>.08){ vec2 g=vec2(x,y-2.95)/.06, c=floor(g+.5); float h=dLuck(int(c.x)+int(i)*7,int(c.y),75); g=abs(g-c)*.06; m.shine=(h>.85?vec3(1.,.12,.06):h>.7?vec3(.2,1.,.35):vec3(.85,.92,1.))*step(.45,h)*mark(max(g.x,g.y),.016,px)*1.2; }
  return m; }
Look lookAt(vec3 p,vec3 n,float px){
  vec3 a=abs(n); bool floor_=n.y>.8; Look m=steel(vec3(.15,.16,.19));
  // ---- the control room and the way up to it
  if(p.y>12.7&&p.x>105.&&p.y<17.3&&(p.x>110.9||abs(p.z)<16.1)){
    if(floor_&&p.y<13.05){ m.color=vec3(.016); m.gloss=.6; return m; } if(n.y<-.8){ m.color=vec3(.06); m.shine=COOL*mark(max(abs(every(p.z,4.))-.9,abs(p.x-109.)-.10),.03,px)*1.2; return m; }
    if(p.x>112.5&&abs(p.z)<16.) return panelLook(p.z+.6,p.y-13.,112.8-p.x,9,px);
    if(p.y<14.9&&p.x<110.5){ m.color=vec3(.055,.058,.066); m.gloss=.3; vec2 g=vec2(p.z,p.x<107.?p.x*1.12:p.y)*21., c=floor(g); g=abs(g-c-.5)/21.; float h=dLuck(int(c.x),int(c.y),77); bool face=p.x<107.?n.x>.2&&n.y>.2:a.x>.7&&p.y>14.; if(face) m.shine=(h>.93?vec3(1.,.14,.06):h>.86?vec3(1.,.65,.15):h>.78?vec3(.2,.9,.4):vec3(.55,.75,1.))*step(.60,h)*mark(max(g.x,g.y),.014,px)*step(.35,dLuck(int(floor(c.x/9.)),int(floor(c.y/4.)),78))*1.2; return m; }
    return m; }
  if(p.x>113.&&p.z>7.4&&p.x<115.7&&p.x<127.){ if(n.y>.7){ m.color=vec3(.03); float f=fract((p.z-9.)/.3); m.shine=COOL*mark(abs(f-.06)*.3,.008,px)*step(9.,p.z)*step(p.z,28.)*.4; m.gloss=.4; return m; } if(a.x>.7){ float y=p.y-climb(p.z); m.shine=vec3(.9,.95,1.)*mark(abs(y-1.95)-.0,.045,px)*step(.12,abs(every(p.z,1.5)))*1.8; m.color*=.9+.2*step(0.,every(p.z,3.)); } return m; }
  // ---- the corridor
  if(p.x>127.6-.02&&p.z>-4.4&&p.z<5.8&&p.x>127.6&&(p.y<3.45)){
    if(p.z>1.72&&lift(vec3(3.95-p.z,p.y,p.x-150.),vec3(-n.z,n.y,n.x),px,m)) return m; m=steel(vec3(.17));
    if(floor_&&p.y<.05){ m.color=vec3(.010,.011,.013); m.gloss=.75; m.sheen=.3; m.sharp=300.; return m; }
    if(p.y>3.2){ m.color=vec3(.07); m.gloss=.05; m.shine=vec3(.93,.97,1.)*step(n.y,-.7)*mark(abs(every(p.x-113.2,1.6))-.0,.20,px)*step(3.3,p.y)*2.; return m; }
    if(p.x>165.7) return panelLook(p.z+.6,p.y,166.-p.x,8,px); return panelLook(p.x,p.y,2.4-abs(p.z),p.z>0.?5:6,px); }
  // ---- the hall
  if(p.x>110.4){
    if(floor_&&p.y<.3){ vec2 s=abs(vec2(every(p.x,2.4),every(p.z,2.4))); m.color=vec3(.010,.011,.013); m.gloss=.75*(1.-.5*mark(min(s.x,s.y),.008,px)); m.sheen=.3; m.sharp=300.; return m; }
    if(p.y>4.4){ m.color=vec3(.07); m.gloss=.05; m.shine=vec3(.93,.97,1.)*step(n.y,-.7)*mark(abs(every(p.x-113.2,1.6)),.20,px)*step(4.5,p.y)*1.6; return m; }
    float left=7.+p.z; if(left<.5&&left>-.6){ float o=eight(p.x-119.2,p.y,3.1,.20,4.2,1.35); if(o<.40){ m.color=vec3(.155,.16,.175); if(o<.02&&left<-.3){ vec2 q=vec2(p.x-119.2,p.y-2.2); float s=abs(abs(q.y+q.x*.62)-1.35)*.85; m.color*=1.-.85*mark(s,.022,px); } return m; } return panelLook(p.x,p.y,left,2,px); }
    if(7.-p.z<.5) return panelLook(p.x,p.y,7.-p.z,1,px); if(127.6-p.x<.25) return panelLook(p.z+.6,p.y,127.6-p.x,3,px); if(p.x<111.9) return panelLook(p.z+.6,p.y,p.x-111.6,4,px); return m; }
  // ---- the hangar: blue steel, black glass under foot, rods of light down every rib. Its relief is in the field; nothing is painted on but tone, marks and lamps.
  float ez=42.-abs(p.z), back=110.-p.x; m.color=vec3(.19,.205,.25);
  if(floor_&&p.y<.03+gNear&&p.y<.2){ m.color=vec3(.006,.007,.010); m.gloss=.95; m.sheen=.5; m.sharp=260.; vec2 s=abs(vec2(every(p.x-2.,9.),every(p.z,10.))); m.gloss*=1.-.4*mark(min(s.x,s.y),.02,px); float pit=max(abs(p.x-54.)-14.,abs(p.z)-12.); m.shine=ICE*mark(abs(pit+.15),.05,px)*.35;
    // Marks of the deck: rows of yellow lamps, red strokes, small frames.
    float z=p.z, y=0., r=0., w=0.; y=max(y,mark(length(vec2(every(p.x,4.5),min(abs(abs(z)-18.),min(abs(z-2.5),abs(abs(z)-29.))))),.13,px)); y=max(y,mark(max(abs(z+11.)-.09,abs(every(p.x,1.6))-.5),.02,px)*step(58.,p.x)*step(p.x,84.));
    r=max(r,mark(max(min(abs(z-8.),abs(z+7.))-.10,abs(every(p.x,2.1))-.85),.02,px)*step(8.,p.x)*step(p.x,46.)); r=max(r,mark(max(abs(every(p.x-10.,15.))-.10,abs(abs(z-.5)-5.6)-1.7),.02,px)*step(6.,p.x)*step(p.x,48.)); r=max(r,mark(max(abs(abs(z)-14.5)-.10,abs(every(p.x,3.))-.6),.02,px)*step(70.,p.x)); r=max(r,mark(max(abs(p.x-74.)-.10,abs(every(z,2.))-.7),.02,px)*step(abs(z),14.));
    { vec2 g=vec2(p.x/13.,p.z/11.), c=floor(g); float h=dLuck(int(c.x),int(c.y),79); vec2 f=abs((g-c-.5)*vec2(13.,11.)-vec2(2.*h,1.5-3.*h)); w=mark(abs(max(f.x-.9,f.y-.6)),.045,px)*step(.55,h)*step(max(f.x-.9,f.y-.6),.1); y=max(y,w*step(.8,h)*.6); }
    m.color=mix(m.color,vec3(.5,.36,.06),y*.8); m.color=mix(m.color,vec3(.5,.03,.03),r*.8); m.shine+=vec3(1.,.72,.12)*y*.85+vec3(1.,.07,.06)*r*.55+vec3(.5,.55,.65)*w*.20; m.gloss*=1.-.7*max(max(y,r),w); return m; }
  float o=portal(p); if(p.x<3.75&&o>-.1&&o<2.7){ float in_=1.-smoothstep(1.35,1.6,o); m.color=mix(vec3(.10),vec3(.7),in_); m.shine=mix(vec3(.45,.68,1.),vec3(1.),smoothstep(0.,.45,o))*in_*3.; if(p.x<.1) m.shine=vec3(.80,.90,1.)*2.; return m; }      // it glows white, bluish at its edge
  if(p.x<2.6){ vec2 g=vec2(p.z*.7,p.y*.35), c=floor(g), f=abs(g-c-.5); float h=dLuck(int(c.x),int(c.y),81); m.color*=.55+.5*h; m.color*=1.-.6*mark((.5-max(f.x,f.y))*1.4,.03,px); vec2 b=vec2(p.z*3.,p.y*3.), i=floor(b); float k=dLuck(int(i.x),int(i.y),82); b=abs(b-i-.5)/3.; m.shine=(k>.985?vec3(1.,.2,.1):vec3(.5,.75,1.))*step(.96,k)*mark(max(b.x,b.y),.06,px)*.9; return m; }
  if(n.y<-.8&&p.y>25.){ m.gloss=0.; m.color=vec3(.05); m.shine=ICE*mark(max(abs(every(p.x-6.5,9.))-.30,abs(every(p.z,14.))-4.6),.05,px)*.9; return m; }
  if(p.y>24.2){ m.gloss=0.; m.color=vec3(.06); return m; }
  if(p.x>101.&&p.y>12.2&&p.y<19.8&&abs(p.z)<17.2){ m.color=vec3(.13,.14,.165); m.shine=COOL*mark(abs(p.y-13.35),.05,px)*step(abs(p.z),15.5)*step(p.x,105.5)*.9; return m; }
  if(back<1.6&&ez>4.){ if(max(abs(p.z)-6.7,p.y-6.3)<0.){ m.color=vec3(.15,.158,.18); float u=abs(p.z)-5.95, i=floor(p.y-.2), v=p.y-i-.7; if(abs(u)<.14&&p.y<6.&&abs(v)<.37&&a.x>.7&&back<1.02&&back>.7){ m.color=vec3(.03); float h=dLuck(int(i),p.z>0.?1:0,83); float c=abs(every(v,.17)); int k=int(floor(v/.17+.5)); m.shine=(i==1.||i==2.?(k==1?vec3(1.,.10,.05):k==0?vec3(.45,1.,.10):vec3(.75,.85,1.)*.5):vec3(0.))*mark(max(abs(u)-.02,c),.035,px)*2.2; } return m; }
    m=panelLook(p.z*.4+.6,p.y*.4-floor(p.y*.1)*4.,back*.4,7,px*.4); m.color*=vec3(.95,1.02,1.25); return m; }
  if(ez>7.2||back<14.){ if(p.y<3.&&abs(p.z)>24.&&abs(p.z)<32.){ m.color=vec3(.06,.065,.08); return m; } m.color=p.x>86.?vec3(.075,.085,.12):vec3(.20,.22,.27); if(p.x>95.&&p.y>7.) m.color=vec3(.045,.05,.07); return m; }
  // A side wall: the light runs down the middle of each rib and out over its desk.
  float x=every(p.x-6.5,9.), w=ez-lean(p.y); bool desk=w>.75; float i=floor((p.x-2.)/9.), s=desk?p.y*1.414:p.y, len=desk?3.:3.9, v=abs(every(s-(desk?.4:2.2),len)), c=length(vec2(x,max(v-len*.5+.42,0.)));
  if(abs(x)<.36&&(desk?n.y>.4:a.z>.7)&&(!desk||p.y>3.05)){ float on=smoothstep(.235+px,.235-px,c); m.color=mix(vec3(.10,.11,.14),vec3(.8),on); m.shine=mix(ICE*.5*exp(-max(c-.235,0.)*16.),vec3(.93,.97,1.)*3.,on); m.gloss=0.; return m; }
  m.color*=.88+.24*dLuck(int(i),int(floor(p.y/5.2)),57); if(desk&&n.y<-.2){ m.color=vec3(.05,.08,.13); return m; }
  if(desk&&n.y>.4&&abs(x)>1.){ vec2 g=vec2(x,p.y*1.414)*2.2, k=floor(g); float h=dLuck(int(k.x)+int(i)*31,int(k.y),85); g=abs(g-k-.5)/2.2; m.shine=(h>.985?vec3(1.,.10,.06):vec3(.6,.8,1.))*step(.965,h)*mark(max(g.x,g.y),.05,px)*.9; }
  if(p.y<1.4&&w>.6) { m.color=vec3(.03,.06,.11); m.shine=vec3(.10,.35,1.)*step(.55,dLuck(int(floor(p.x*1.6)),int(floor(p.y*3.)),86))*step(abs(x),2.1)*.10; }
  return m; }
// Light of the lamps on a wall. s: whether shadows are asked for.
vec3 lightAt(vec3 p,vec3 n,bool s){
  float a=s?open(p,n):.8; vec3 q=p+n*(.03+gNear);
  if(p.y>12.7&&p.x>105.1&&p.y<17.3){ gTo=normalize(vec3(-.5,1.,0.)); gLit=ICE*.35; return ICE*a*(.16+.12*n.y+.55*max(-n.x,0.)*smoothstep(116.,105.,p.x)+.22*max(dot(n,normalize(vec3(109.-p.x,17.-p.y,every(p.z,4.)))),0.)); }
  if(p.x>110.4){
    if(p.x>127.6){ if(p.z>2.42&&abs(p.x-150.)<3.) return liftLight(vec3(3.95-p.z,p.y,p.x-150.),vec3(-n.z,n.y,n.x)); }
    bool way=p.x>127.6, up=p.z>7.3; if(up){ float y=p.y-climb(p.z); gTo=vec3(0.,1.,0.); gLit=COOL*.2; return COOL*a*(.16+.20*exp(-sq(y-1.9)*.6)+.10*n.y); }
    float high=way?3.4:4.6, wide=way?2.4:7., x=every(p.x-113.2,1.6); vec3 v=vec3(-x,high-p.y,-p.z*(way?.6:.25)); float d=length(v); v/=max(d,.1); gTo=v; gLit=COOL*.9; float sh=s?shade(q,v,min(d-.35,2.4),5.):1.;
    vec3 L=COOL*a*(.13+.05*n.y)+COOL*.62*max(dot(n,v),0.)*sh*3./(d*.55+2.2);
    // the panels of light in the walls
    { float u=every(p.x-.6,4.8), e=wide-abs(p.z), y=p.y-clamp(p.y,.7,high-.6); vec3 g=vec3(-u,-y,e*sign(p.z)); float d2=dot(g,g); L+=COOL*.55*a*max(.30+.7*dot(n,g)/sqrt(max(d2,.01)),0.)/(.7+d2*.7); g.z=(wide+abs(p.z))*-sign(p.z); d2=dot(g,g); L+=COOL*.5*a*max(dot(n,g)/sqrt(d2),0.)/(1.+d2*.25); }
    return L; }
  // The hangar: the white frame of the opening, the rods down the ribs, a dim ceiling; the lamp over a place throws its shadows.
  vec3 to=vec3(6.5+9.*clamp(floor((p.x-2.)/9.),0.,11.),25.,clamp(p.z*.8,-34.,34.))-p; float d=length(to); vec3 l=to/d; float sh=s?shade(q,l,max(d-5.2,.1),6.):1.;
  float fall=600./(d*d+260.); vec3 L=ICE*a*(.10+.05*n.y)+ICE*.55*fall*max(dot(n,l),0.)*sh; gTo=l; gLit=ICE*.7*fall*sh;
  { vec3 v=vec3(1.5-p.x,10.5-p.y,clamp(p.z,-26.,26.)-p.z); float d2=dot(v,v), c=dot(n,v)/sqrt(max(d2,.01)); L+=vec3(.66,.80,1.)*1.7*a*max(.10+.90*c,0.)*380./(d2+380.); }
  if(p.x>88.){ vec3 v=vec3(102.-p.x,7.6-p.y,clamp(p.z,-14.,14.)-p.z); float d2=dot(v,v); L+=vec3(.60,.74,1.)*.95*a*max(.15+.85*dot(n,v)/sqrt(max(d2,.01)),0.)*24./(d2+24.); }
  { float ez=42.-abs(p.z); if(ez<24.){ float x=every(p.x-6.5,9.), y=clamp(p.y,3.4,24.), g=ez-(y<7.6?10.2-y:lean(y)); vec3 v=vec3(-x,y-p.y,(max(g,.3)+.2)*sign(p.z)); float d2=dot(v,v); L+=vec3(.62,.78,1.)*1.25*a*max(.42+.58*dot(n,v)/sqrt(max(d2,.01)),0.)/(.55+d2*.42); } }
  L+=sunIn(p,q,n,s);
  return L; }
vec3 along(vec3 p,vec3 n){ vec3 a=abs(n); return a.x>a.y&&a.x>a.z?vec3(0.,0.,1.):vec3(1.,0.,0.); }
// The haze: its colour, and how far one sees in it.
vec4 air(vec3 e){ return vec4(ICE*.10,1100.); }
vec3 rays(vec3 e,vec3 d,float t){ return vec3(0.); }
)";
} // namespace genesis::world
