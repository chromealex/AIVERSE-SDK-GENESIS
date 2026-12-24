#pragma once
// Level 5 of the Death Star, over the dish: the hall of the council and the bridge.
// x and z from the middle of the lift, y up from the deck.
#include "DeckField.h"

namespace genesis::world::deck {
GENESIS_LEVEL(Command,kCommandGlsl,
    float council(vec3 p) {
        float x=p.x-21.f; float z=abs(p.z); float d=min(min(p.y,5.4f-p.y),min(11.f-abs(x),8.4f-z)); d=min(d,(16.2f-abs(x)-z)*.7071f);
        d=min(d,max(abs(abs(every(p.x-21.f,3.2f))-1.6f)-.16f,min(8.4f-z,(16.2f-abs(x)-z)*.7071f)-.28f));                                        // ribs
        float tx=max(abs(x)-3.7f,0.f); float t=sqrt(tx*tx+p.z*p.z)-2.f; d=min(d,max(t,abs(p.y-.80f)-.07f)); d=min(d,max(t+.9f,p.y-.8f)); d=min(d,max(max(abs(x)-3.4f,z-.34f),abs(p.y-.89f)-.03f));      // the table
        float cx=every(x,1.6f); if (abs(x)>4.f) cx=abs(x)-3.2f; float cz=z-2.75f; float chair=min(max(max(abs(cx)-.36f,abs(cz-.30f+(p.y-.8f)*-.14f)-.07f),abs(p.y-.98f)-.62f),max(max(abs(cx)-.36f,abs(cz)-.34f),abs(p.y-.46f)-.10f)); chair=min(chair,max(max(abs(cx)-.10f,abs(cz)-.10f),p.y-.4f)); chair=min(chair,max(max(abs(abs(cx)-.38f)-.05f,abs(cz)-.30f),abs(p.y-.68f)-.05f)); d=min(d,chair*.98f);
        float hx=abs(x)-6.6f; if (x>0.f) d=min(d,min(max(max(abs(p.z)-.42f,abs(hx-.34f+(p.y-.8f)*-.14f)-.08f),abs(p.y-1.12f)-.78f),max(max(abs(p.z)-.42f,abs(hx)-.36f),p.y-.56f))*.98f);
        float rx=max(abs(x)-4.4f,0.f); float ring=sqrt(rx*rx+p.z*p.z)-3.1f; return min(d,max(abs(ring)-.45f,4.9f-p.y)); }
    float room(vec3 p) { float d=cabin(p); if (p.x>1.3f && p.x<13.f) d=max(d,passage(p,1.9f,12.f)); if (p.x>9.9f) d=max(d,council(p)); return min(d,leaves(p)); }
)
} // namespace genesis::world::deck

namespace genesis::world {
inline constexpr const char* kCommandLook=R"(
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
} // namespace genesis::world
