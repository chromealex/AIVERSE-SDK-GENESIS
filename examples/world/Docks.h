#pragma once
// Levels 3 and 4 of the Death Star: the great hangar with the shuttle and three tiers of fighters, and the small one with a single fighter. Their walls, then what they are made of
// and what lights them. x: from the opening inwards, y: up from the deck, z: to the right.
#include "DeckCraft.h"

namespace genesis::world::deck {
#undef GENESIS_LEVEL
#define GENESIS_LEVEL(TYPE,TEXT,...) struct TYPE : Craft { __VA_ARGS__ }; inline constexpr const char* TEXT=#__VA_ARGS__;
GENESIS_LEVEL(Dock,kDockGlsl,
    float rise(float y) { return 9.f+13.f*clamp(floor((y-2.5f)/13.f),0.f,2.f); }
    float place(float x) { return 34.f+15.f*clamp(floor((x-26.5f)/15.f),0.f,12.f); }
    float portal(vec3 p) { return gate(p.z,p.y-20.85f,46.f,19.15f,5.f); }
    float dock(vec3 p) {
        float z=abs(p.z); float d=hollow(p,1.5f,250.f,0.f,46.f,70.f); float ez=70.f-z; float ex=every(p.x-37.75f,7.5f);
        d=min(d,ribs(p.x-34.f,p.y,ez,4.f,1.f)); d=min(d,ribs(p.z,p.y,250.f-p.x,4.f,0.f)); if (p.x<14.f) d=min(d,max(ribs(p.z,p.y,p.x-1.5f,4.f,0.f),50.f-z));
        if (p.y<32.f) d=min(d,39.9f-p.y); else { d=min(d,max(abs(ex)-.6f,43.4f-p.y)); d=min(d,max(max(abs(ex)-.35f,40.f-p.y),(ez-p.y+38.f)*.7071f)); d=min(d,max(abs(z-24.f)-.9f,42.4f-p.y)); d=min(d,len(p.y-41.6f,abs(z-24.f)-1.7f)-.34f); }
        // The fighters, each held from the wall by an arm of two beams.
        if (z<45.f) d=min(d,52.4f-z); else { float fx=p.x-place(p.x); float fy=p.y-rise(p.y); d=min(d,ship(vec3(fx,fy,z-56.f))); d=min(d,max(max(abs(fx)-.30f,abs(abs(fy)-.62f)-.16f),59.3f-z)); d=min(d,max(max(abs(fx)-.55f,abs(fy)-.95f),abs(z-59.9f)-.35f)); d=min(d,max(max(abs(fx)-.9f,abs(fy)-1.2f),68.3f-z)); }
        d=min(d,shuttle(vec3(150.f-p.x,p.y,-p.z))); d=min(d,mast(vec3(every(p.x-68.f,120.f),p.y,z-45.f),24.f));
        if (p.y>7.f) d=min(d,p.y-2.6f); else { float bay=max(max(24.f-z,z-46.f),max(20.f-p.x,p.x-236.f)); d=min(d,bay>1.5f?bay:max(boxes(vec3(p.x,p.y,z),11.f,84),bay)); }
        if (p.x>9.f && p.x<236.f) return min(d,min(p.x-3.8f,243.9f-p.x));
        d=min(d,block(p,244.f,251.f,18.f,25.f,-22.f,22.f)); d=min(d,max(248.6f-p.x,max(1.2f-min(4.5f-p.y,3.6f-z)-1.2f,max(p.y-5.8f,z-4.9f))));
        // The opening and its frame, two steps deep.
        float o=portal(p); d=max(d,min(min(p.x+12.f,6.f-p.x),-o)); d=min(d,max(max(-o,o-1.5f),p.x-3.8f)); return min(d,max(max(1.f-o,o-2.9f),p.x-2.7f)); }
    float room(vec3 p) { float d=cabin(vec3(266.f-p.x,p.y,-p.z)); if (p.x>247.f && p.x<265.f) d=max(d,passage(p,247.f,264.1f)); if (p.x<252.f) d=max(d,dock(p)); return min(d,leaves(vec3(266.f-p.x,p.y,-p.z))); }
)

GENESIS_LEVEL(Bay,kBayGlsl,
    // The small hangar, its walls those of the great one at two fifths: one fighter on its cradle, with its hoses.
    float portal(vec3 p) { return gate(p.z,p.y-4.85f,10.f,4.15f,1.7f); }
    float bay(vec3 p) {
        float z=abs(p.z); float d=hollow(p,1.5f,44.f,0.f,13.f,17.f); float ez=17.f-z; float ex=every(p.x-1.5f,3.f);
        d=min(d,ribs(p.x*2.5f,p.y*2.5f,ez*2.5f,2.f,1.f)*.4f); d=min(d,ribs(p.z*2.5f,p.y*2.5f,(44.f-p.x)*2.5f,2.f,0.f)*.4f); if (p.x<6.f) d=min(d,max(ribs(p.z*2.5f,p.y*2.5f,(p.x-1.5f)*2.5f,2.f,0.f)*.4f,11.6f-z));
        d=min(d,max(abs(ex)-.2f,12.3f-p.y)); d=min(d,max(abs(z-8.f)-.35f,11.9f-p.y)); d=min(d,len(p.y-11.5f,abs(z-8.f)-.62f)-.13f);
        d=min(d,ship(vec3(p.x-24.f,p.y-4.7f,p.z))); d=min(d,max(max(abs(abs(p.x-24.f)-1.f)-.16f,abs(z-.55f)-.16f),abs(p.y-1.65f)-1.5f)); d=min(d,max(max(abs(p.x-24.f)-1.6f,z-1.1f),abs(p.y-.2f)-.2f)); d=min(d,max(max(abs(p.x-24.f)-1.3f,z-.9f),abs(p.y-2.9f)-.12f));
        d=min(d,max(max(abs(p.x-24.f)-2.2f,abs(z-3.1f)-.45f),max(abs(p.y-.3f)-.3f,(abs(p.x-24.f)+p.y-2.35f)*.7071f))); d=min(d,max(max(abs(p.x-29.6f)-.7f,abs(p.z-2.f)-.5f),abs(p.y-.55f)-.45f)); d=min(d,seg(p.x,p.z,25.f,.7f,29.f,1.8f)>.3f?max(seg(p.x,p.z,25.f,.7f,29.f,1.8f)-.1f,p.y-.4f):len(seg(p.x,p.z,25.f,.7f,29.f,1.8f),p.y-.10f)-.09f);
        float in_=max(max(9.6f-z,z-13.2f),max(6.f-p.x,p.x-40.f)); d=min(d,in_>1.f?in_:max(boxes(vec3(p.x*1.4f,p.y*1.4f,z*1.4f),5.f,86)*.714f,in_));
        d=min(d,max(42.8f-p.x,max(1.2f-min(3.6f-p.y,2.4f-z)-1.2f,max(p.y-4.6f,z-3.4f))));
        float o=portal(p); d=max(d,min(min(p.x+8.f,5.f-p.x),-o)); d=min(d,max(max(-o,o-.6f),p.x-2.5f)); return min(d,max(max(.4f-o,o-1.2f),p.x-2.f)); }
    float room(vec3 p) { float d=cabin(vec3(56.f-p.x,p.y,-p.z)); if (p.x>41.f && p.x<55.f) d=max(d,passage(p,41.5f,54.1f)); if (p.x<46.f) d=max(d,bay(p)); return min(d,leaves(vec3(56.f-p.x,p.y,-p.z))); }
)
#undef GENESIS_LEVEL
#define GENESIS_LEVEL(TYPE,TEXT,...) struct TYPE : Common { __VA_ARGS__ }; inline constexpr const char* TEXT=#__VA_ARGS__;
} // namespace genesis::world::deck

namespace genesis::world {
// The great hangar: chains of lamps up every rib, the white frame, the ships between them in black glass.
inline constexpr const char* kDockLook=R"(
Look wallAt(vec3 p,vec3 n,float px){
  Look m; m.shine=vec3(0.); m.gloss=0.; m.bend=vec2(0.); m.sheen=.14; m.sharp=22.; if(p.x>263.9&&lift(vec3(266.-p.x,p.y,-p.z),vec3(-n.x,n.y,-n.z),px,m)) return m; vec3 a=abs(n); float z=abs(p.z), ez=70.-z, near=.05+gNear*2.;
  if(p.x>250.) return passageLook(p,n,px,every(p.x-250.,3.));
  vec3 f=vec3(p.x-place(p.x),p.y-rise(p.y),abs(z-56.)); if(z>50.&&max(max(abs(f.x)-3.6,abs(f.y)-4.2),f.z-3.4)<0.&&ship(f)<near){ fighterLook(m,f,a,px); gOn=vec2(-1e9); return m; }
  f=vec3(150.-p.x,p.y,-p.z); if(abs(f.x)<11.&&z<8.9&&p.y>.02+gNear&&shuttle(f)<near){ shuttleLook(m,f,vec3(-n.x,n.y,-n.z),px); gOn=vec2(-1e9); return m; }
  if(n.y>.8&&p.y<.05+gNear){ glassDeck(m,p,1.,px); float lane=mark(abs(ez-9.),.07,px)*step(4.,p.x)*step(p.x,244.); m.color+=vec3(.30)*lane; return m; }
  float o=portal(p); if(p.x<3.9&&o>-.1&&o<3.){ frameLook(m,o,1.5,p.x); if(p.x<1.4) m.shine=vec3(.80,.90,1.)*2.; return m; }
  m.color=vec3(.085,.095,.115); m.sheen=.2; m.sharp=40.;
  if(n.y<-.8&&p.y>45.){ m.shine=COOL*mark(max(abs(every(p.x-34.,7.5))-.45,abs(every(p.z,16.))-5.),.06,px)*3.; m.color*=.6; return m; } if(p.y>39.9&&ez>1.){ m.color=vec3(.026,.030,.038); return m; }
  if(p.x>243.&&p.x<248.&&p.y>17.5&&p.y<25.1&&z<22.1){ float w=max(abs(p.y-21.5)-2.3,z-20.), c=abs(every(p.z,3.)); if(n.x<-.5&&w<0.){ float bar=mark(c,.12,px); m.sheen=.35; m.sharp=160.; m.color=mix(vec3(.004,.005,.006),vec3(.05),bar); m.gloss=mix(1.25,.1,bar); m.shine=(1.-bar)*vec3(.016,.022,.030)*(1.-smoothstep(19.5,23.,p.y)); } else m.shine=COOL*mark(abs(w-.6),.07,px)*step(n.x,-.5)*1.2; return m; }
  if(p.x>248.5&&z<5.&&p.y<5.9){ m.color=vec3(.14,.15,.165); m.shine=COOL*mark(abs(max(p.y-4.5,z-3.6)-.6),.05,px)*step(.5,a.x)*1.4; return m; }
  if(p.y<24.5&&ez>20.){ m.color=vec3(.17,.18,.20); if(p.y<2.6){ float h=dLuck(int(floor(p.x/11.)),int(floor(z/11.)),85); m.color=mix(vec3(.030,.034,.042),vec3(.12,.125,.13),step(.7,h)); m.shine=vec3(1.,.55,.15)*mark(max(abs(every(p.x+p.z,.9))-.07,abs(p.y-.45)-.04),.02,px)*step(.5,1.-n.y)*.8; } return m; }
  if(ez>1.3&&p.x<249.&&p.x>3.&&z>58.8&&abs(p.y-rise(p.y))<1.3&&abs(p.x-place(p.x))<.95){ m.color=vec3(.15,.16,.18); return m; }
  if(ez<8.6) ribLook(m,p.x-34.,p.y,ez,a.z,4.,1.,px); else if(p.x>240.) ribLook(m,p.z,p.y,250.-p.x,a.x,4.,0.,px); else if(p.x<6.) ribLook(m,p.z,p.y,p.x-1.5,a.x,4.,0.,px); return m; }
// With the wear of years on it.
Look lookAt(vec3 p,vec3 n,float px){ gOn=vec2(1e9); gMuch=0.; Look m=wallAt(p,n,px); finish(m,p,n,px,p.y,311,1.,.6); return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  float a=s?open(p,n):.8, z=abs(p.z), ez=70.-z; if(p.x>264.) return liftLight(vec3(266.-p.x,p.y,-p.z),vec3(-n.x,n.y,-n.z)); if(p.x>250.) return passageLight(p,n,a,every(p.x-250.,3.));
  vec3 q=p+n*(.03+gNear), to=vec3(34.+15.*floor((p.x-34.)/15.+.5)+(p.x>125.?-5.:5.),45.2,clamp(p.z*.72,-44.,44.))-p; float d=length(to); vec3 l=to/d; float sh=s?shade(q,l,max(d-9.,.1),5.):1.;
  float fall=1500./(d*d+760.); vec3 L=vec3(.70,.82,1.)*a*a*(.10+.05*n.y+.05*abs(n.z))+vec3(.90,.95,1.)*.95*fall*max(dot(n,l),0.)*sh; gTo=l; gLit=vec3(1.1)*fall*sh;
  { vec3 v=vec3(3.-p.x,20.-p.y,clamp(p.z,-44.,44.)-p.z); float d2=dot(v,v); L+=vec3(.75,.88,1.)*a*max(.15+.85*dot(n,v)/sqrt(d2+.01),0.)*700./(d2+900.); }
  L+=vec3(.55,.72,1.)*.55*a*max(.35+.65*n.z*sign(p.z),0.)*smoothstep(30.,62.,z);      // the lamps of the walls on the backs of what stands before them
  if(ez<8.6) L+=ribLight(p.x-34.,p.y,ez,abs(n.z),4.,1.,1.)*a; else if(p.x>241.) L+=ribLight(p.z,p.y,250.-p.x,abs(n.x),4.,0.,1.)*a; else if(p.x<9.&&z>46.) L+=ribLight(p.z,p.y,p.x-1.5,abs(n.x),4.,0.,1.)*a;
  return L+sunIn(p,q,n,s); }
vec4 air(vec3 e){ return vec4(vec3(.40,.62,1.)*.05,1100.); }
)";

inline constexpr const char* kBayLook=R"(
Look wallAt(vec3 p,vec3 n,float px){
  Look m; m.shine=vec3(0.); m.gloss=0.; m.bend=vec2(0.); m.sheen=.14; m.sharp=22.; if(p.x>53.9&&lift(vec3(56.-p.x,p.y,-p.z),vec3(-n.x,n.y,-n.z),px,m)) return m; vec3 a=abs(n); float z=abs(p.z), ez=17.-z, x=44.-p.x;
  if(p.x>44.) return passageLook(p,n,px,every(p.x-44.,3.));
  vec3 f=vec3(p.x-24.,p.y-4.7,z); if(max(max(abs(f.x)-3.6,abs(f.y)-4.2),z-3.4)<0.&&p.y>.62&&ship(f)<.04+gNear*2.){ fighterLook(m,f,a,px); gOn=vec2(-1e9); return m; }
  if(n.y>.8&&p.y<.03+gNear){ glassDeck(m,p,.42,px); float w=max(abs(p.x-24.)-5.2,z-5.2); m.color+=vec3(.60,.40,.06)*mark(abs(w),.05,px)*step(.3,fract((p.x+p.z)*.8)); m.color+=vec3(.30)*mark(abs(z-12.9),.035,px)*step(3.,p.x)*step(p.x,42.); return m; }
  float o=portal(p); if(p.x<2.6&&o>-.1&&o<1.3){ frameLook(m,o,.6,p.x); if(p.x<1.4) m.shine=vec3(.80,.90,1.)*2.; return m; }
  m.color=vec3(.085,.095,.115); m.sheen=.2; m.sharp=40.;
  if(n.y<-.8&&p.y>12.8){ m.shine=COOL*mark(max(abs(every(p.x,3.))-.16,abs(every(p.z,8.))-2.6),.04,px)*2.6; m.color*=.6; return m; } if(p.y>11.2&&ez>.6){ m.color=vec3(.045,.05,.06); return m; }
  if(x<1.3&&z<3.5&&p.y<4.7){ m.color=vec3(.14,.15,.165); m.shine=COOL*mark(abs(max(p.y-3.6,z-2.4)-.5),.03,px)*step(.5,a.x)*1.4; return m; }
  if(p.y<3.3&&ez>3.6&&x>1.){ m.color=vec3(.14,.15,.17); if(z>9.) m.color=vec3(.035,.039,.048); m.sheen=.3; m.shine=vec3(1.,.55,.15)*mark(max(abs(every(p.x+p.z,.7))-.05,abs(p.y-.32)-.03),.015,px)*step(n.y,.5)*step(1.5,abs(p.x-24.)+z)*.8; return m; }
  if(ez<3.5) ribLook(m,p.x*2.5,p.y*2.5,ez*2.5,a.z,2.,1.,px*2.5); else if(x<3.) ribLook(m,p.z*2.5,p.y*2.5,x*2.5,a.x,2.,0.,px*2.5); else if(p.x<3.) ribLook(m,p.z*2.5,p.y*2.5,(p.x-1.5)*2.5,a.x,2.,0.,px*2.5); return m; }
// With the wear of years on it.
Look lookAt(vec3 p,vec3 n,float px){ gOn=vec2(1e9); gMuch=0.; Look m=wallAt(p,n,px); finish(m,p,n,px,p.y,311,1.,.9); return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  float a=s?open(p,n):.8, z=abs(p.z), ez=17.-z, x=44.-p.x; if(p.x>54.) return liftLight(vec3(56.-p.x,p.y,-p.z),vec3(-n.x,n.y,-n.z)); if(p.x>44.) return passageLight(p,n,a,every(p.x-44.,3.));
  vec3 q=p+n*(.02+gNear), to=vec3(6.*floor(p.x/6.+.5)+(p.x>24.?-1.5:1.5),12.6,clamp(p.z*.75,-11.,11.))-p; float d=length(to); vec3 l=to/d; float sh=s?shade(q,l,max(d-2.6,.1),5.):1., fall=110./(d*d+80.); vec3 L=vec3(.70,.82,1.)*a*a*(.10+.05*n.y)+vec3(.90,.95,1.)*.85*fall*max(dot(n,l),0.)*sh; gTo=l; gLit=vec3(1.)*fall*sh;
  { vec3 v=vec3(2.2-p.x,4.8-p.y,clamp(p.z,-9.,9.)-p.z); float d2=dot(v,v); L+=vec3(.75,.88,1.)*a*max(.15+.85*dot(n,v)/sqrt(d2+.01),0.)*70./(d2+90.); }
  L+=vec3(.55,.72,1.)*.40*a*max(.35+.65*n.z*sign(p.z),0.)*smoothstep(1.,12.,z);
  if(ez<3.5) L+=ribLight(p.x*2.5,p.y*2.5,ez*2.5,abs(n.z),2.,1.,1.)*a; else if(x<3.4) L+=ribLight(p.z*2.5,p.y*2.5,x*2.5,abs(n.x),2.,0.,1.)*a; else if(p.x<4.&&z>10.) L+=ribLight(p.z*2.5,p.y*2.5,(p.x-1.5)*2.5,abs(n.x),2.,0.,1.)*a;
  return L+sunIn(p,q,n,s); }
vec4 air(vec3 e){ return vec4(vec3(.50,.68,1.)*.07,500.); }
)";
} // namespace genesis::world
