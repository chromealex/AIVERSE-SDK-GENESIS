#pragma once
// What the two hangars of levels 3 and 4 have in common: the fighter, the wall of ribs with its chains of lamps and slanted feet, the frame round the opening.
// Written once as fields for the processor and the card (kCraftGlsl stands before the walls of these levels), and what they look like (kCraftLook, before their looks).
#include "Shuttle.h" // the shuttle, len() and seg(): both texts below begin with its own
#include <string>

namespace genesis::world::deck {
#define GENESIS_CRAFT(TYPE,TEXT,...) struct TYPE : ShuttleField { __VA_ARGS__ }; inline constexpr const char* TEXT=#__VA_ARGS__;
GENESIS_CRAFT(Craft,kCraftOwnGlsl,
    // A fighter round its own middle, nose to -x: a ball of 3.4 m between two tall plates of six sides. plate: metres to the edge of such a side, below zero in it.
    float plate(float x, float y) { return max(abs(y)-4.05f,abs(x)*.91f+abs(y)*.415f-3.1f); }
    // The nearest of the six spokes of a plate, metres to its middle.
    float spoke(float x, float y) { return min(abs(y),abs(abs(x)-abs(y)*.385f)*.933f); }
    float ship(vec3 p) {
        float x=p.x; float y=p.y; float z=abs(p.z); float far=max(max(abs(x)-3.6f,abs(y)-4.2f),z-3.5f); if (far>1.8f) return far;
        float r=sqrt(x*x+y*y+z*z); float d=r-2.3f;
        if (r<3.1f) {
            float u=len(y,z); d=max(r-1.7f,-1.36f-x); d=max(d,min(.03f-abs(abs(y)-.62f),d+.05f));                                                       // the ball, cut flat at its nose, a seam above and below its waist
            float c=len(u-1.01f,x+1.37f)-.105f; c=min(c,max(abs(u-.37f)-.045f,abs(x+1.36f)-.075f)); float hy=max(abs(y),z); float lo=min(abs(y),z); c=min(c,max(max(min(lo,(hy-lo)*.7071f)-.04f,max(.37f-u,u-1.f)),abs(x+1.36f)-.06f)); d=min(d,c);      // the window: a ring, a small one in it, eight bars
            float h=len(x-.05f,z); d=min(d,max(max(h-.80f,abs(y-1.35f)-.30f),.03f-abs(h-.52f))); d=min(d,max(h-.30f,abs(y-1.5f)-.22f));                             // the hatch
            d=min(d,max(max(abs(x-1.45f)-.30f,abs(y)-.52f),z-.62f)); d=min(d,max(abs(x-1.55f)-.28f,len(y+.05f,z-.34f)-.20f));                                 // its back, two engines
            d=min(d,max(len(y+1.02f,z-.40f)-.075f,abs(x+1.45f)-.45f)); d=min(d,max(len(y+1.02f,z-.40f)-.13f,abs(x+1.15f)-.38f));                                // two guns
        }
        float a=max(abs(y),abs(y)*.5f+abs(x)*.866f); d=min(d,max(a-(1.32f-.30f*z),max(1.f-z,z-3.05f))*.95f);                                                       // the arm, of six sides and narrower outwards
        d=min(d,max(a-.92f,abs(z-1.68f)-.10f)); d=min(d,max(a-.72f,abs(z-2.34f)-.07f)); d=min(d,max(max(abs(x)-.16f,abs(y)-.95f+.27f*(z-1.6f)),abs(z-2.1f)-.75f));
        float e=plate(x,y); float s=spoke(x,y); float g=abs(z-3.1f); d=min(d,max(e,g-.05f)); d=min(d,max(max(e,-e-.17f),g-.14f));                                    // the plate and its frame
        d=min(d,max(max(e,s-.075f-.16f*max(e+.62f,0.f)-.05f*max(-e-1.9f,0.f)),g-.11f)*.95f);
        d=min(d,max(max(e+2.05f,g-.26f),(e+2.05f+g-.36f)*.7071f)); d=min(d,max(max(a-.62f,g-.36f),.03f-abs(a-.40f))); return min(d,max(max(e+2.28f,g-.31f),s-.16f)); }                  // the hub
    // A wall of ribs 7.5 m apart, u along it, y up, e off it. chain: metres to the middle line of the nearest lamp: tops+1 of them up each rib and, with a foot, two more down its slope.
    float chain(float u, float y, float e, float tops, float foot) {
        float x=every(u-3.75f,7.5f); float v=y-14.8f-6.3f*clamp(floor((y-14.8f)/6.3f+.5f),0.f,tops); v=v-clamp(v,-2.55f,2.55f); float r=sqrt(x*x+v*v+(e-.80f)*(e-.80f));
        if (foot>.5f) { float q=min(seg(e,y,.95f,10.25f,2.55f,6.65f),seg(e,y,3.55f,5.25f,6.6f,3.70f)); r=min(r,len(q,x)); } return r; }
    float ribs(float u, float y, float e, float tops, float foot) {
        if (e>12.f) return e-7.5f; if (e>4.f && foot>.5f) { float q=min(e-3.1f,max(.447f*(e-2.6f)+.894f*(y-5.2f)-.78f,e-7.4f)); if (q>.8f) return q; } if (foot<.5f && e>2.4f) return e-1.2f;
        float x=abs(every(u-3.75f,7.5f)); float t=3.75f-x; float j=floor((y-11.65f)/6.3f); float v=abs(y-11.65f-(j+.5f)*6.3f); float l=dLuck(int(floor(u/7.5f+.5f)),int(j),71);
        float d=min(e,max(max(x-.62f,e-.62f),(x+e-.95f)*.7071f)); d=min(d,max(x-1.15f,e-.26f)); d=min(d,max(max(t-2.35f,v-3.05f),e-.16f));
        float side=max(min(3.15f-v,x)+.75f,e-.62f); if (l>.30f) side=min(side,max(max(t-1.75f,v-1.3f-1.3f*l),e-.34f)); if (l>.62f) side=min(side,max(max(abs(t-.8f)-.45f,v-.9f),e-.58f)); d=min(d,side);
        if (foot>.5f) {
            float a=.9125f*e+.409f*(y-11.f); float b=.447f*(e-2.6f)+.894f*(y-5.2f); float w=x-2.95f;
            d=min(d,max(max(max(a,-a-1.1f),w),max(4.6f-y,-e))); d=min(d,max(max(max(b,-b-1.f),w),max(e-7.3f,1.8f-e)));                                 // the slab of a foot and the one over it
            d=min(d,max(max(max(a-.13f,-a-.2f),abs(x-2.72f)-.23f),max(5.4f-y,-e))); d=min(d,max(max(max(b-.13f,-b-.2f),abs(x-2.72f)-.23f),max(e-7.3f,2.9f-e)));
            d=min(d,max(max(max(a-.10f,-a-.2f),abs(x-1.45f)-.72f),abs(y-8.1f)-1.35f)); d=min(d,max(max(max(b-.09f,-b-.2f),abs(x-1.45f)-.72f),abs(e-5.0f)-1.3f));
            d=min(d,min(len(e-1.2f,y-1.7f)-.42f,len(e-2.3f,y-.55f)-.30f)); }                                                                                    // pipes behind it
        return min(d,chain(u,y,e,tops,foot)-.25f); }
    // A rectangle with round corners, half as wide and high as told: metres to its edge, below zero in it.
    float gate(float x, float y, float w, float h, float r) { x=abs(x)-w+r; y=abs(y)-h+r; return len(max(x,0.f),max(y,0.f))+min(max(x,y),0.f)-r; }
    // Boxes on the deck, a group to a square of s metres, most squares empty.
    float boxes(vec3 p, float s, int seed) {
        float i=floor(p.x/s); float j=floor(p.z/s); float x=p.x-(i+.5f)*s; float z=p.z-(j+.5f)*s; float edge=s*.5f-max(abs(x),abs(z))+.2f; float l=dLuck(int(i),int(j),seed); if (l<.72f) return max(edge,p.y-2.6f);
        float a=.55f+.5f*dLuck(int(i),int(j),seed+1); float d=max(max(abs(x)-a,abs(z)-.7f),p.y-1.1f); d=min(d,max(max(abs(x-a-.7f)-.45f,abs(z-.5f)-.45f),p.y-.8f)); d=min(d,max(max(abs(x+a+.8f)-.5f,abs(z+.6f)-.8f),p.y-.65f)); d=min(d,max(max(abs(x-.1f)-.35f,abs(z)-.5f),p.y-1.75f));
        d=min(d,max(max(abs(x+.3f)-.4f,abs(z-1.5f)-.4f),p.y-.7f)); return min(max(edge,p.y-2.6f),d); }
    // A lattice mast round (0,0), h high.
    float mast(vec3 p, float h) {
        float x=abs(p.x); float z=abs(p.z); float far=max(max(x,z)-1.5f,p.y-h-.4f); if (far>3.f) return far; float w=.85f+.5f*max(1.f-p.y*.5f,0.f); float y=every(p.y,1.7f); float d=max(x,z)-w; float in_=w-.09f-max(x,z);
        d=max(max(d,in_),p.y-h); float bar=min(x,z); float g=min(abs(y)-.05f,(abs(abs(y)-bar)*.7071f)-.05f); return max(d,min(g,w-.11f-bar))*.85f; }
)
#undef GENESIS_CRAFT
inline const std::string kCraftGlsl=std::string(kShuttleGlsl)+kCraftOwnGlsl;
} // namespace genesis::world::deck

namespace genesis::world {
inline const std::string kCraftLook=std::string(kShuttleLook)+R"(
// A fighter: white paint, copper round its window, dark brown cells between white spokes. f: from its middle, z to either side; a: size of the normal.
void fighterLook(inout Look m,vec3 f,vec3 a,float px){
  float e=plate(f.x,f.y), u=length(f.yz), r=length(f); m.color=vec3(.72,.735,.755); m.sheen=.28; m.sharp=36.;
  if(f.z>2.9){ float s=spoke(f.x,f.y); if(a.z>.7&&e<-.165&&e>-2.05&&s>.085+.16*max(e+.62,0.)+.05*max(-e-1.9,0.)){ float w=abs(f.y)*.385>abs(f.x)?abs(f.y):abs(f.x)*.91+abs(f.y)*.415, g=abs(every(w,.15)); m.color=vec3(.030,.017,.013)*(1.+.9*mark(g,.022,px)); m.sheen=.5; m.sharp=70.; m.gloss=.07; }
    else m.color*=1.-.5*mark(abs(e+1.1),.012,px)*step(s,.2); return; }
  if(f.x<-1.2&&u<1.13){ if(u>.9||a.x<.6||f.x<-1.385){ m.color=vec3(.24,.125,.07); m.sheen=.6; } if(f.x>-1.39&&u<.90&&a.x>.8){ m.color=vec3(.006,.005,.005); m.gloss=.22; m.sheen=.6; m.sharp=160.; } return; }
  if(f.x<-1.0&&f.y<-.88){ m.color=f.x<-1.72?vec3(.45,.16,.05):vec3(.12); return; }
  if(f.x>1.7&&u<.8){ m.color=vec3(.06); m.shine=vec3(1.,.16,.07)*mark(length(f.yz-vec2(-.05,.34)),.13,px)*2.; return; }
  if(r<1.9){ vec2 k=plates(vec2(atan(f.z,f.x)*1.7,f.y),vec2(.75,.62),px,19); m.color*=(1.+.10*k.x)*(1.-.45*k.y); } else { vec2 k=plates(vec2(atan(f.y,f.x)*.8,f.z),vec2(.5,.34),px,23); m.color*=(1.+.12*k.x)*(1.-.45*k.y); } }
// The wall of ribs: blue steel, white lamps, what lies under the feet in the dark but for a blue glimmer.
void ribLook(inout Look m,float u,float y,float e,float off,float tops,float foot,float px){
  float r=chain(u,y,e,tops,foot), x=every(u-3.75,7.5), i=floor(u/7.5+.5), j=floor((y-11.65)/6.3); m.sheen=.20; m.sharp=40.; m.gloss=.12;
  if(r<.29){ m.color=vec3(.8); m.gloss=0.; m.shine=vec3(.90,.96,1.)*2.8; return; }
  float t=3.75-abs(x), a=.9125*e+.409*(y-11.), b=.447*(e-2.6)+.894*(y-5.2); m.color=vec3(.105,.128,.175)*(.86+.28*dLuck(int(i),int(j),72));
  if(foot>.5&&y<11.5&&e>.1){ bool under=y<5.4&&(b<-.22||abs(x)>2.96)&&(a<-.22); m.color=under?vec3(.035,.045,.06):vec3(.185,.215,.275); if(under&&off<.9){ vec2 g=vec2(every(u,.8),every(y+u*.35,.7)); m.shine=vec3(.05,.22,.60)*mark(abs(g.x)*.5+abs(g.y),.17,px)*step(.4,dLuck(int(floor(u/.8+.5)),int(floor((y+u*.35)/.7+.5)),73))*.8*step(y,3.4); } return; }
  if(e<.24&&abs(x)<1.1) m.color=vec3(.06,.07,.09);
  if(e>.5&&t<1.4){ m.color=vec3(.10,.11,.13); vec2 g=vec2(every(u,.30),every(y,.30)); float h=dLuck(int(floor(u/.30+.5)),int(floor(y/.30+.5)),74); m.shine=(h>.93?vec3(1.,.18,.08):h>.86?vec3(1.,.75,.25):vec3(.75,.88,1.))*step(.80,h)*mark(max(abs(g.x),abs(g.y)),.05,px)*off*1.1; } }
// What a chain of lamps gives to a point near it.
vec3 ribLight(float u,float y,float e,float off,float tops,float foot,float k){ float r=chain(u,y,e,tops,foot)/k; return vec3(.50,.68,1.)*(.55+.45*off)*1.15/(.75+r*r*.42); }
// Black glass under foot: thin red and yellow lines, dots, squares drawn round. s: 1 for the great hangar, less for a smaller one.
void glassDeck(inout Look m,vec3 p,float s,float px){
  vec2 q=p.xz/s; px/=s; m.color=vec3(.0065,.0075,.010); m.gloss=.62; m.sheen=.5; m.sharp=260.; vec2 g=abs(vec2(every(q.x-2.,15.),every(q.y-7.5,15.))); m.gloss*=1.-.30*mark(min(g.x,g.y),.02,px);
  float z=abs(q.y), red=mark(abs(z-9.),.055,px)*step(.32,abs(every(q.x,2.4))/1.2)*step(.36,dLuck(int(floor(q.x/15.)),q.y>0.?1:0,81)); red=max(red,mark(max(abs(every(q.x-6.,30.))-.055,abs(z-11.4)-2.4),.02,px));
  float yel=mark(max(abs(every(q.x,1.5))-.42,abs(z-22.)-.045),.02,px)*step(.5,dLuck(int(floor(q.x/12.)),q.y>0.?1:0,82)); yel=max(yel,mark(length(vec2(every(q.x-3.,7.5),every(q.y,14.))),.12,px)); vec2 c=floor(q/18.), f=q-(c+.5)*18.; float h=dLuck(int(c.x),int(c.y),83), b=max(abs(f.x-3.),abs(f.y+2.))-1.3;
  float box=h>.55?mark(abs(b),.045,px)*step(.5,abs(f.x-3.)):0.; m.color+=vec3(.55,.035,.03)*red+vec3(.65,.42,.06)*yel+vec3(.34,.33,.28)*box; m.shine=vec3(.30,.012,.008)*red+vec3(.36,.22,.02)*yel; }
// The frame of an opening, o metres from its edge, w wide: white, bluish outwards.
void frameLook(inout Look m,float o,float w,float x){ float in_=1.-smoothstep(w*.88,w*1.04,o); m.gloss=0.; m.color=mix(vec3(.06,.065,.08),vec3(.7),in_); m.shine=mix(vec3(.45,.70,1.),vec3(1.),smoothstep(0.,w*.35,o)*smoothstep(w,w*.6,o))*in_*2.7; }
)";
} // namespace genesis::world
