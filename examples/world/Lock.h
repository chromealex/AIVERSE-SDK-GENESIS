#pragma once
// The locks of the Death Star: a short chamber with a blast door at either end, between a room and the passages of Ways.h. Who flies in has the door shut behind him; while both are shut
// the level changes, then the other one opens. No button and no leap: the chamber is the same on both sides.
//   LockField::locks(d, p)        a room with its locks: the levels themselves know nothing of them
//   kLockLook                     what the chamber is made of and its light, for DeckLayer.h
//   dLockA, dLockB                the two locks nearest to the eye: the middle of the floor; w: quarter turns from +x to where the passages lie, +4 on the side of the passages, +8 times the
//                                 number of the level that is written there; below zero: none
//   dRoom.w                       which of them opens, 0 or 1, and how far, 0..0.99
// Axes of a lock: x from the room to the passages, y up from the floor, z to the right.
#include "Lift.h"

namespace genesis::world::deck {
struct LockGiven : LiftField { vec4 dLockA{0,0,0,-1}, dLockB{0,0,0,-1}; };
#define GENESIS_LOCK(TYPE,TEXT,...) struct TYPE : LockGiven { __VA_ARGS__ }; inline constexpr const char* TEXT=#__VA_ARGS__;
GENESIS_LOCK(LockField,kLockGlsl,
    float lockCode(float w) { return w-8.f*floor(w*.125f); }
    vec3 inLock(vec3 p, vec4 k) {
        float q=lockCode(k.w); q=q>3.5f?q-4.f:q; float c=q<.5f?1.f:(abs(q-2.f)<.5f?-1.f:0.f); float s=abs(q-1.f)<.5f?1.f:(q>2.5f?-1.f:0.f);
        float x=p.x-k.x; float z=p.z-k.z; return vec3(x*c+z*s,p.y-k.y,z*c-x*s); }
    // Metres outside an upright opening with eight sides that stands on the floor: half its width, its height, how much of its corners is cut.
    float cut8(float z, float y, float w, float h, float c) { float a=abs(z)-w; float b=abs(y-h*.5f)-h*.5f; return max(max(a,b),(a+b+c)*.7071f); }
    float lockDoor(vec3 q) { return cut8(q.z,q.y,1.2f,2.5f,.5f); }
    // The seam between the two leaves runs aslant.
    float lockSeam(vec3 q) { return q.z+.45f*(q.y-1.25f); }
    // d: metres to the walls of the room. open: how far the door on this side is, 0..1.
    float lock(float d, vec3 p, vec4 k, float open) {
        if (k.w<0.f) return d; vec3 q=inLock(p,k); float x=abs(q.x);
        float far=max(max(x-4.85f,abs(q.z)-1.75f),max(-.2f-q.y,q.y-2.95f)); if (far>.7f) return min(max(d,-far),max(far,.5f));
        float o=lockDoor(q); float hull=cut8(q.z,q.y,1.6f,2.8f,.6f);
        float in_=min(2.62f-x,-hull); float rib=abs(x-1.31f*floor(x/1.31f+.5f)); in_=min(in_,max(max(rib-.09f,-hull-.09f),.0f-q.y+.02f)); in_=min(in_,max(max(abs(-hull-.03f)-.05f,abs(abs(rib-.655f)-.38f)-.03f),abs(q.y-1.3f)-.9f));
        d=max(d,max(in_,min(4.75f-x,-o)));
        d=min(d,max(max(2.7f-x,x-3.08f),max(-o,o-.22f))); d=min(d,max(max(2.7f-x,x-3.02f),max(-o,o-.34f)));                    // its frame on the wall of the room
        float side=lockCode(k.w)>3.5f?1.f:-1.f; float seam=abs(lockSeam(q))*.91f; float edge=max(.05f-seam,0.f)*.35f;
        float leaf=max((abs(q.x-side*2.80f)-.08f+edge)*.944f,max(open*1.75f-seam,o-.04f)); return min(min(d,leaf),max((abs(q.x+side*2.80f)-.08f+edge)*.944f,o-.04f)); }
    float lockFar(vec3 p, vec4 k) { if (k.w<0.f) return 1e3f; vec3 q=inLock(p,k); return max(max(abs(q.x)-4.85f,abs(q.z)-1.75f),max(-.2f-q.y,q.y-2.95f)); }
    // Only the nearer one is looked at closely: they never stand side by side.
    float locks(float d, vec3 p) {
        float b=floor(dRoom.w+.001f); float a=(dRoom.w-b)*1.0101f; float u=lockFar(p,dLockA); float v=lockFar(p,dLockB); bool two=v<u; float far=two?u:v; if (far<1e2f) d=min(max(d,-far),max(far,.5f));
        return lock(d,p,two?dLockB:dLockA,(b>.5f)==two?a:0.f); }
)
} // namespace genesis::world::deck

namespace genesis::world {
inline constexpr const char* kLockLook=R"(
Look lookAt(vec3 p,vec3 n,float px); vec3 lightAt(vec3 p,vec3 n,bool s);      // of the room, further down
// The figures 0 to 9 of seven strokes; q: from the middle, a figure is 1 high and .5 wide. Metres of that size to the nearest stroke.
float figure(vec2 q,int n){ int m=n==0?63:n==1?6:n==2?91:n==3?79:n==4?102:n==5?109:n==6?125:n==7?7:n==8?127:111; float d=9.; vec2 a=abs(q); float up=max(abs(a.x)-.17,0.);
  if((m&1)!=0) d=min(d,length(vec2(up,q.y-.44))); if((m&8)!=0) d=min(d,length(vec2(up,q.y+.44))); if((m&64)!=0) d=min(d,length(vec2(up,q.y))); float s=max(abs(a.y-.22)-.15,0.);
  bool r=q.x>0., t=q.y>0.; if((m&(r?(t?2:4):(t?32:16)))!=0) d=min(d,length(vec2(a.x-.23,s))); return d; }
bool lockOne(vec3 p,vec3 n,float px,vec4 k,float open,inout Look m){
  if(k.w<0.) return false; vec3 q=inLock(p,k), a=abs(n); float x=abs(q.x), o=lockDoor(q), code=lockCode(k.w), side=code>3.5?1.:-1.; if(x>3.12||abs(q.z)>1.72||q.y<-.05||q.y>2.9||(x>2.6&&o>.36)) return false; if(code>3.5) code-=4.;
  bool turned=abs(code-1.)<.5||code>2.5; vec3 r=turned?vec3(a.z,a.y,a.x):a; int level=int(floor(k.w*.125+.01)); m.bend=vec2(0.); m.gloss=.12; m.sheen=.28; m.sharp=60.; m.shine=vec3(0.); m.color=vec3(.145,.15,.165);
  if(x>2.6){                                                              // ---- the doors and their frames
    if(o<.0&&r.x>.4||o<-.02&&n.y<.7){ float s=lockSeam(q), e=-o; m.color=vec3(.175,.18,.195)*(1.-.85*mark(abs(s),.016,px))*(1.-.5*mark(abs(e-.22),.010,px)); m.color*=1.-.35*mark(abs(abs(s)-.62),.008,px);
      if(sign(q.x)==side||x<2.73){ float f=figure(vec2(q.z*(q.x>0.?-1.:1.)*(x>2.8?1.:-1.)+.62,q.y-1.72)/.34,level); m.color=mix(m.color,vec3(.62,.64,.66),mark(f*.34,.018,px)); } return true; }
    if(n.y>.7&&q.y<.1){ m.color=vec3(.05); m.shine=COOL*mark(abs(x-2.66),.012,px)*.8; return true; }
    m.color=vec3(.11,.115,.13); if(x>3.&&r.x>.5){ m.color*=1.-.5*mark(abs(o-.11),.010,px); float l=mark(max(abs(abs(q.z)-1.31)-.022,abs(every(q.y-.1,.16))-.03),.006,px)*step(abs(q.y-1.5),.33); vec3 c=open>.5?vec3(.25,1.,.42):vec3(1.,.13,.06); m.shine=(q.y>1.5?c:vec3(.7,.85,1.)*.5)*l*2.; } return true; }
  if(n.y>.7&&q.y<.06){ m.color=vec3(.012,.013,.015); m.gloss=.75; m.sharp=300.; m.color+=vec3(.05)*mark(abs(abs(q.z)-.95),.012,px); return true; }
  float u=every(x,1.31), rib=abs(u); if(q.y>2.7){ m.color=vec3(.07); m.shine=vec3(.93,.97,1.)*mark(max(abs(q.z)-.62,abs(rib-.40)-.07),.012,px)*2.2; return true; }
  if(rib<.10){ m.color=vec3(.20,.205,.22); return true; }
  if(r.z>.6){ float v=abs(every(q.y-1.3,.62)), w=abs(rib-.36), s=length(vec2(every(w,.16),max(v-.20,0.))); m.color=vec3(.10); m.shine=vec3(.93,.97,1.)*mark(s,.034,px)*step(w,.24)*step(abs(q.y-1.3),.9)*(.35+.65*step(.2,abs(open-.0)))*2.1; }
  return true; }
bool lockLook(vec3 p,vec3 n,float px,inout Look m){ float b=floor(dRoom.w+.001); bool two=lockFar(p,dLockB)<lockFar(p,dLockA); return lockOne(p,n,px,two?dLockB:dLockA,(b>.5)==two?dRoom.w-b:0.,m); }
// w: how much of this light is the chamber's own.
vec4 lockLight(vec3 p,vec3 n){ for(int i=0;i<2;i++){ vec4 k=i==0?dLockA:dLockB; if(k.w<0.) continue; vec3 q=inLock(p,k); float x=abs(q.x); if(x>2.76||abs(q.z)>1.7||q.y<-.05||q.y>2.9) continue;
    vec3 v=vec3(0.,2.7,0.)-vec3(0.,q.y,q.z*.7); float l=length(v); v/=l; float c=max(n.y*v.y+abs(v.z)*.6,0.); gTo=vec3(0.,1.,0.); gLit=COOL*.7; return vec4(COOL*open(p,n)*(.24+.72*c/(.7+l*l*.28)+.22*(1.-abs(n.y))),1.); } return vec4(0.); }
Look lookAll(vec3 p,vec3 n,float px){ Look m; if(lockLook(p,n,px,m)) return m; return lookAt(p,n,px); }
vec3 lightAll(vec3 p,vec3 n,bool s){ vec4 l=lockLight(p,n); return l.w>.5?l.rgb:lightAt(p,n,s); }
)";
} // namespace genesis::world
