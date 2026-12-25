#pragma once
// What all rooms and corridors of the ship share: the door between two of them, walls of panels, walls of flats. Taken from the Death Star (Hangar.h: eight, kind,
// panels, the blast door of the hall; Command.h: clad; Lift.h: the lift; DeckCraft.h: fighter and shuttle), so that both are built of the same things.
//
// A door stands between two spaces, and each of them draws its own half of it up to the plane in its middle. q: x from the other side into the space, the plane at 1.6
// (where the lift had its leaf before), y up from the threshold, z across. dRoom.x: how far the door of a room is open; dDoor[i].z: the same for the doors of a corridor.
#include "DeckField.h"
#include "DeckCraft.h"

#undef GENESIS_LEVEL
#define GENESIS_LEVEL(TYPE,TEXT,...) struct TYPE : Parts { __VA_ARGS__ }; inline constexpr const char* TEXT=#__VA_ARGS__;
#define GENESIS_PARTS(TYPE,TEXT,...) struct TYPE : deck::Craft { vec4 dDoor[6]{}, dWay{}; __VA_ARGS__ }; inline constexpr const char* TEXT=#__VA_ARGS__;

namespace genesis::world::ship {
using namespace deck;
GENESIS_PARTS(Parts,kPartsGlsl,
    float eight(float u, float y, float w, float y0, float y1, float c) { float x=abs(u)-w; float v=abs(y-(y0+y1)*.5f)-(y1-y0)*.5f; return max(max(x,v),(x+v+c)*.7071f); }
    // The opening of a door: eight sides, the lowest under the floor. Below zero in it.
    float hole(float z, float y) { return eight(z,y,1.3f,-.35f,2.85f,.7f); }
    float gateway(vec3 q) { return min(min(q.y,-hole(q.z,q.y)),min(q.x-1.f,3.2f-q.x)); }
    // Its leaf, cut aslant in two; the halves slide aside into the wall.
    float seam(float z, float y) { return (z*.62f+y-1.35f)*.85f; }
    float slabs(vec3 q, float open) {
        float x=abs(q.x-1.72f)-.05f; if (x>.6f) return x; float a=open*2.8f; float up=max(hole(q.z-a,q.y)-.06f,-seam(q.z-a,q.y)); float low=max(hole(q.z+a,q.y)-.06f,seam(q.z+a,q.y));
        float cut=min(abs(seam(q.z-a,q.y)-.42f),abs(seam(q.z+a,q.y)+.42f)); return max(min(up,low),max(x,min(.018f-cut,x+.02f))); }
    float halves(vec3 q) { return slabs(q,dRoom.x); }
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
        d=min(d,max(max(x-.54f,abs(y-3.66f)-.30f),e-.09f)); return min(d,max(.614f-x,e-.17f)); }
    // A wall of steel flats, bays of 1.2 m: every fourth is a panel of lamps, the others are plates of chance height with a smaller plate or a louvre on them.
    float clad(float u, float y, float e) {
        if (e>.5f) return e-.16f;
        float i=floor(u/1.2f); float j=floor(y/1.3f); float x=abs(u-(i+.5f)*1.2f); float v=y-(j+.5f)*1.3f; float free=max(e-.16f,min(.6f-x,.65f-abs(v))+.02f);
        if (i-4.f*floor(i*.25f)<.5f) return min(min(e,free),max(x-.55f,e-.05f));
        float l=dLuck(int(i),int(j),61); float h=.04f+.075f*l; float d=max(max(x-.57f,abs(v)-.62f),e-h);
        if (l>.45f) { float k=dLuck(int(i),int(j),62); d=min(d,max(max(x-.24f-.2f*k,abs(v-.14f+.24f*k)-.30f),e-h-.035f)); d=min(d,max(max(x-.40f,abs(v+.52f)-.035f),e-h-.03f)); }
        else if (l<.28f) { float r=max(x-.42f,abs(v+.12f)-.20f); d=max(d,min(e-h+.10f,-r)); d=min(d,max(max(r,abs(every(v,.08f))-.022f),e-h+.02f)); }
        return min(min(e,free),d); }
    // A plain room behind a door: x from 1.9 to b, w wide to each side, h high, its walls clad, beams under the ceiling.
    float chamber(vec3 p, float b, float w, float h) {
        float z=w-abs(p.z); float d=min(p.y,h-p.y); d=min(d,min(clad(p.x-.7f,p.y,z),clad(p.z+.6f,p.y,b-p.x))); d=min(d,p.x-1.9f); d=min(d,max(max(.02f-hole(p.z,p.y),hole(p.z,p.y)-.30f),p.x-2.06f));
        return min(d,max(abs(every(p.x-3.1f,2.4f))-.11f,h-.18f-p.y)); }
    // A seat with a back, looking to -x of its own axes.
    float chair(float x, float y, float z) {
        float far=max(max(abs(x)-.45f,abs(z)-.42f),y-1.42f); if (far>.5f) return far; float s=max(max(abs(x)-.29f,abs(z)-.29f),abs(y-.46f)-.07f); s=min(s,max(max(abs(x-.33f-(y-.8f)*.13f)-.05f,abs(z)-.28f),abs(y-.95f)-.43f)); s=min(s,max(max(abs(x-.02f)-.24f,abs(abs(z)-.34f)-.04f),abs(y-.64f)-.03f));
        s=min(s,max(max(abs(x),abs(z))-.06f,y-.42f)); return min(s,max(max(abs(x),abs(z))-.27f,y-.05f))*.96f; }
)
} // namespace genesis::world::ship

namespace genesis::world::ship {
inline constexpr const char* kPartsLook=R"(
Look steel(vec3 tone){ Look m; m.color=tone; m.shine=vec3(0.); m.gloss=.16; m.bend=vec2(0.); m.sheen=.24; m.sharp=40.; return m; }
// The slots of a panel of light, x from its middle: five columns of short rods, one longer than the next; metres to the nearest, below zero in it.
float slots(float x,float y){ float i=clamp(floor(x/.2+.5),-2.,2.), u=x-i*.2, odd=abs(every(i,2.)); y-=.12; float b=floor(y/1.12), v=y-b*1.12, m=odd>.5?.36:.74, h=v<m?m*.5:(1.12-m)*.5, c=v<m?m*.5:m+h; v=max(abs(v-c)-h+.095,0.); return sqrt(u*u+v*v)-.050; }
Look panelLook(float u,float y,float e,int s,float px){
  Look m=steel(vec3(.17,.175,.19)); float i=floor(u/1.2), x=u-(i+.5)*1.2; int k=kind(i,s);
  if(k==0&&y>.5){ m.color=vec3(.12,.125,.135); if(e>.03){ float c=slots(x,y); float on=smoothstep(px*.7,-px*.7,c); on=mix(on,.32,smoothstep(.05,.16,px)); on*=step(abs(x),.52); m.shine=vec3(.93,.97,1.)*on*2.3; m.color*=1.-.6*mark(abs(c-.012),.012,px); m.gloss*=1.-on; } return m; }
  m.color*=.90+.22*dLuck(int(i),s,73); if(e<.035) m.color*=.35; else if(k==1&&abs(abs(y-1.62)-.16)<.12&&e<.09) m.color*=.25; else if(k==3&&abs(y-1.66)<.13&&e<.09) m.color*=.25;
  if(k==3&&abs(y-2.95)<.14&&abs(x)<.18&&e>.08){ vec2 g=vec2(x,y-2.95)/.06, c=floor(g+.5); float h=dLuck(int(c.x)+int(i)*7,int(c.y),75); g=abs(g-c)*.06; m.shine=(h>.85?vec3(1.,.12,.06):h>.7?vec3(.2,1.,.35):vec3(.85,.92,1.))*step(.45,h)*mark(max(g.x,g.y),.016,px)*1.2; }
  return m; }
// What clad() is painted with: smooth steel, a tone for each plate, slots of light with round ends in every fourth bay. top: height of the room.
void cladLook(inout Look m,float u,float y,float top,float px){
  float i=floor(u/1.2), j=floor(y/1.3), x=u-(i+.5)*1.2, l=dLuck(int(i),int(j),63); m.color=vec3(.150,.156,.170)*(.80+.40*l); m.sheen=.30; m.sharp=46.;
  if(i-4.*floor(i*.25)<.5&&abs(x)<.54){ m.color=vec3(.10,.105,.115); float c=clamp(floor(x/.32+.5),-1.,1.), v=every(y-.27*abs(c),.54), r=length(vec2(x-c*.32,max(abs(v)-.165,0.))); if(y>.35&&y<top-.35) m.shine=vec3(.86,.93,1.)*mark(r,.050,px)*3.1; } }
vec3 cladLight(vec3 n,vec3 w,float u,float e,float a){ float x=every(u-.6,4.8), k=1./(1.+x*x*.7+e*e*.30); return COOL*a*k*(.30+.70*max(-dot(n,w)*.6+.4,0.))*.42; }
// Blocks of small lamps on a desk, eight by four and a gap: each block of one colour, a few of its lamps lit. q: metres on the desk.
vec3 lamps(vec2 q,float px,int seed){ vec2 b=q/vec2(.085,.085), i=floor(b), f=abs(b-i-.5)*.085; vec2 k=floor(i/vec2(10.,5.)), o_=i-k*vec2(10.,5.); if(o_.x>7.5||o_.y>3.5) return vec3(0.); float h=dLuck(int(i.x),int(i.y),seed), g=dLuck(int(k.x),int(k.y),seed+1), on=step(.38+.35*fract(g*7.),h)*step(.12,fract(h*9.+dSize.z*.11)); vec3 c=h>.965?vec3(1.,.10,.04):g>.78?vec3(1.,.55,.16):g>.62?vec3(.28,.95,.55):g>.52?vec3(1.,.20,.08):vec3(.70,.84,1.); return c*(.035+.85*on)*mark(max(f.x,f.y*1.35),.026,px); }
// The door between two spaces: plain blue steel cut aslant, a small lamp where it parts.
bool doorLook(vec3 q,vec3 n,float px,float open,inout Look m){
  if(q.x>1.86||abs(q.z)>1.45||q.y>2.95) return false; m=steel(vec3(.115,.12,.13)); if(n.y>.7&&q.y<.02+gNear){ m.color=vec3(.05); m.shine=COOL*mark(abs(q.x-1.62),.012,px)*.6; return true; } if(abs(q.x-1.72)>.056+gNear) return true;
  float a=open*2.8, u=seam(q.z-a,q.y), w=seam(q.z+a,q.y), s=hole(q.z-a,q.y)<.07&&u>=0.?u:-w; m.color=vec3(.175,.182,.20); m.sheen=.3; m.color*=1.-.85*mark(abs(s-.42),.020,px); m.color*=1.-.8*mark(s,.010,px); m.color*=1.-.4*mark(abs(s-.95),.006,px); m.color*=1.-.25*runs(q.zy,41);
  vec2 k=vec2(q.z+(s==u?-a:a),q.y); float c=max(abs(k.x-(s==u?.16:-.16))-.10,abs(k.y-(s==u?1.46:1.24))-.022); m.shine=mix(vec3(1.,.42,.12),vec3(.35,.9,1.),step(.02,open))*mark(max(c,0.),.004,px)*1.2; return true; }
vec3 doorLight(vec3 q,vec3 n){ gTo=normalize(vec3(3.1-q.x,2.7-q.y,-q.z*.7)); gLit=COOL*.7; return COOL*(.17+.55*max(dot(n,gTo),0.)+.06*n.y); }
)";
} // namespace genesis::world::ship
