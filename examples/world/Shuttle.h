#pragma once
// The Imperial shuttle of the Lambda class by formulas: no model, no texture. One text for the processor and the card, as in DeckField.h of the Death Star.
// Shape: the side view of the filming model (nose 10.6 m before the middle, fin 21.5 m up), widths from front views and photographs of it.
//
// Metres. The middle of the ship stands over (0,0,0) of the deck; nose to -x, y up, z to the right. shuttle(p) stands on its legs with its ramp down and its wings
// folded up. lambda(p,c,s,down) is the same ship with its wings turned out round their barrels: c and s are the cosine and sine of the turn, 1 and 0 folded,
// kOutC and kOutS spread for flight; down is 1 with legs and ramp, 0 without.
//
// Box on the deck: |x| < 10.8, 0 < y < 21.7, |z| < 8.8. In flight: |x| < 10.8, -11 < y < 21.7, |z| < 17.
// DeckCraft.h builds on it: kCraftGlsl begins with kShuttleGlsl, kCraftLook with kShuttleLook.
#include "DeckField.h"

namespace genesis::world::deck {
inline constexpr float kOutC=-.788f, kOutS=.616f;      // 142 degrees
GENESIS_LEVEL(ShuttleField,kShuttleGlsl,
    float len(float a, float b) { return sqrt(a*a+b*b); }
    float ball(float a, float b, float c) { return sqrt(a*a+b*b+c*c); }
    // From a point of a plane to a line between two others.
    float seg(float x, float y, float ax, float ay, float bx, float by) { float vx=bx-ax; float vy=by-ay; float t=clamp(((x-ax)*vx+(y-ay)*vy)/(vx*vx+vy*vy),0.f,1.f); return len(x-ax-t*vx,y-ay-t*vy); }
    float brick(float x, float y, float z, float a, float b, float c) { return max(max(abs(x)-a,abs(y)-b),abs(z)-c); }
    // The larger of two, the edge between them rounded.
    float soft(float a, float b, float k) { float h=max(k-abs(a-b),0.f); return max(a,b)+h*h/(4.f*k); }
    // Outlines from the side, metres to the edge, below zero inside: the fin, a wing (x, and how far out from its knee), the slope of the head's roof, the side window.
    float fin(float x, float y) { return max(max(max(-.819f*(x+5.8f)+.574f*(y-10.1f),-.739f*(x+5.8f)-.674f*(y-10.1f)),max(7.7f-y,y-21.46f)),.978f*(x-7.7f)+.2095f*(y-21.46f)); }
    float wing(float x, float o) { return max(max(-.1f-o,o-14.9f),max(x-7.84f,(.289f*o-x-.94f)*.961f)); }
    float roof(float x, float y) { return (y-3.22f)*.9165f-(x+10.6f)*.400f; }
    float side(float x, float y, float z) { return (z-2.0f-.115f*(x+10.3f)+.53f*(y-2.85f-.3f*(x+10.3f)))*.87f; }
    float pane(float x, float y, float z) { float s=(x+10.6f)*.9165f+(y-3.22f)*.400f; return max(max(3.45f-.10f*z*z-s,s-6.75f),side(x,y,z)+.13f); }
    float port(float x, float y) { return max(max(y-4.58f-.431f*(x+7.25f),4.16f+.264f*(x+7.05f)-y),max(.925f*(x+4.95f)+.38f*(y-5.55f),-7.2f-x)); }
    // The mouths of the two flat engines at the stern.
    float bank(float y, float z) { return len(y-3.4f,z-clamp(z,1.17f,5.1f))-.70f; }
    float pod(float x) { float t=clamp((x-.2f)/4.4f,0.f,1.f); return .64f*(1.f-t*t); }

    float head(float x, float y, float z) {
        float a=roof(x,y); float s=side(x,y,z); float h=soft(a,(y-6.04f)*.9678f-(x+4.14f)*.2516f,.3f); h=soft(h,s,.22f);
        h=soft(h,(z-2.0f-.115f*(x+10.3f)+.54f*(2.85f+.3f*(x+10.3f)-y))*.87f,.10f);
        h=max(h,max((x+10.f)*.1749f-(y-2.4f)*.9846f,-.816f*(x+10.59f)-.577f*(y-3.22f))); h=max(h,max(max(.68f*(x+4.82f)-.733f*(y-3.32f),.793f*(x+3.56f)-.609f*(y-4.49f)),x+2.36f));
        h=max(h,-max(pane(x,y,z),-.10f-a)); h=max(h,-max(port(x,y),-.09f-s));
        h=max(h,-max(max(abs(y-2.90f)-.17f,z-1.66f),x+9.75f)); h=min(h,max(max(abs(every(z,.17f))-.022f,abs(y-2.90f)-.2f),max(z-1.68f,abs(x+10.02f)-.22f)));      // the mouth and its bars
        return min(h,max(max(abs(every(z-.29f,.58f))-.07f,z-1.6f),max(abs(x+9.55f)-.55f,abs(y-2.42f-.17f*(x+10.f))-.12f))); }
    // Hull, barrels, engines, all that stands still between the fin and the legs.
    float hull(float x, float y, float z) {
        float d=brick(x+3.4f,y-4.45f,z,1.35f,1.15f,1.75f); d=min(d,max(brick(x+4.0f,y-3.62f,z,1.95f,.46f,1.45f),.13f*(-x-4.f)-y+3.13f)); d=min(d,max(max(abs(x+2.62f)-.24f,abs(every(z-.45f,.62f))-.24f),max(abs(y-5.05f)-.95f,z-1.95f)));
        float b=max(max(abs(x-3.12f)-5.27f,4.f-y),soft((z+.5f*(y-4.4f)-3.2f)*.894f,y-6.28f,.35f));
        b=min(b,max(max(soft((z+.36f*(y-6.2f)-1.42f)*.94f,min(y,8.f)-7.4f,.15f),(y-6.28f-.41f*(x-.66f))*.925f),max(x-8.9f,6.f-y)));
        b=max(b,-max(max(z-1.75f+.25f*(y-4.5f),abs(y-5.35f)-.95f),7.0f-x)); d=min(d,b);
        d=min(d,max(len(y-5.25f,z)-.62f,abs(x-7.2f)-.75f)); d=min(d,max(len(y-5.25f,z)-.36f,abs(x-7.8f)-.7f)); d=min(d,brick(x-7.3f,y-5.0f,z-1.2f,.7f,.42f,.24f)); d=min(d,max(len(y-6.05f,abs(z-.7f)-.22f)-.13f,abs(x-7.4f)-.8f));
        d=min(d,max(len(y-5.72f,abs(z)-.13f)-.05f,abs(x-9.0f)-.75f)); d=min(d,max(len(y-5.72f,abs(z)-.13f)-.10f,abs(x-9.5f)-.2f));                                  // the two guns at the back
        float r=len(y-5.02f,z-2.98f); float g=(r-pod(x))*.93f; g=max(max(g,-2.15f-x),x-4.6f); g=max(g,-max(r-.50f,x+1.3f)); d=min(d,g);                             // the intakes beside the hull
        d=min(d,max(max(abs(x-3.12f)-5.27f,abs(y-3.33f)-.93f),z-5.1f)); d=min(d,max(brick(x-3.f,y-2.42f,z,3.9f,.14f,2.6f),(abs(x-3.f)+z-5.6f)*.7071f));
        float q=len(y-3.4f,z-5.1f); float l=soft(q-1.f,abs(x-3.1f)-5.42f,.18f); l=min(l,max(q-1.06f,min(abs(x-1.44f)-.25f,min(abs(x-5.7f)-.25f,abs(x-7.06f)-.25f)))); l=max(l,-max(q-.76f,x+.55f));
        if (x<0.f) { l=min(l,max(q-.52f,abs(x+.9f)-.45f)); l=min(l,max(len(y-3.4f,abs(z-5.1f)-.21f)-.15f,abs(x+1.55f)-.4f)); l=min(l,max(len(y-3.4f,abs(z-5.1f)-.21f)-.065f,abs(x+2.3f)-1.15f)); l=min(l,max(len(y-3.4f,abs(z-5.1f)-.21f)-.10f,abs(x+3.3f)-.18f)); }
        float e=ball(max(x-8.4f,0.f),y-3.4f,z-clamp(z,1.17f,5.1f))-1.f; e=max(max(e,6.6f-x),-max(bank(y,z),8.72f-x)); return min(min(d,l),e); }
    float legs(float x, float y, float z) {
        float u=x-3.2f; float d=max(brick(u,y-1.95f,z-4.85f,.85f,.55f,1.05f),(z-y-4.05f)*.7071f); d=min(d,max(seg(z,y,5.f,2.f,6.05f,.45f)-.17f,abs(abs(u)-.28f)-.13f)); d=min(d,max(seg(z,y,4.5f,1.6f,5.75f,.5f)-.08f,abs(u)-.10f));
        d=min(d,max(brick(u,y-.13f,z-6.1f,.95f,.13f,.62f),(abs(u)+z-7.35f)*.7071f)); d=min(d,brick(u,y-.36f,z-6.05f,.45f,.16f,.32f));
        float t=seg(x,y,-3.1f,3.0f,-7.7f,.05f); d=min(d,max(t-.06f,z-.95f)); return min(d,max(t-.15f,abs(z-.98f)-.055f)); }

    float lambda(vec3 p, float c, float s, float down) {
        float x=p.x; float y=p.y; float z=abs(p.z); bool up=down>.5f; float far=max(max(abs(x)-10.8f,max(y-21.7f,(up?0.f:-11.f)-y)),z-(up?8.8f:17.f)); if (far>3.f) return far;
        float d=y-8.2f; if (y<9.6f) { d=max(x+2.3f,-10.7f-x)>2.f?max(x+2.3f,-10.7f-x)-.3f:head(x,y,z); d=min(d,hull(x,y,z)); if (up) d=min(d,legs(x,y,z)); }
        // The fin: a frame round thinner sheets, two spars, a groove along its leading edge; under it its foot with three vents.
        float k=fin(x,y); float t=.34f-.008f*(y-7.7f); float a=abs(4.30f+(y-21.17f)*.3444f-x)*.945f-.13f; a=min(a,abs(x-6.63f)-.10f); float f=max(k,z-t+.04f); f=min(f,max(max(k,min(-k-.34f,a)),z-t)); f=max(f,-max(z-.10f,-.819f*(x+5.8f)+.574f*(y-10.1f)<-.739f*(x+5.8f)-.674f*(y-10.1f)?.3f:-k-.22f)); d=min(d,f);
        if (y<11.f) { float o=max(max(max(3.5f-x,(3.5f-x+(y-8.3f)*.9f)*.743f),x-9.2f),max(y-9.55f,7.2f-y)); d=min(d,max(o,(z-.86f+.20f*(y-7.4f))*.98f)); d=min(d,max(max(abs(every(x-.28f,.86f))-.09f,abs(x-5.5f)-1.35f),max((z-1.35f+.42f*(y-7.2f))*.92f,max(y-9.1f,7.2f-y)))); }
        // The wings, in axes that turn with them: u out and v up from the barrel. First the root, r along it and n off it, then the sheet beyond the knee.
        float u=c*(z-5.1f)-s*(y-3.4f); float v=c*(y-3.4f)+s*(z-5.1f); float r=.574f*u+.819f*v; float n=.819f*u-.574f*v;
        if (r<6.5f) {
            float w=max(max(abs(n)-.27f,abs(x-3.42f)-4.42f),max(.75f-r,r-3.f)); w=min(w,max(max(abs(n)-.36f,max(.75f-r,r-2.5f)),min(abs(x-1.44f)-.22f,min(abs(x-5.7f)-.22f,abs(x-7.06f)-.22f)))); w=min(w,max(len(u-1.665f,v-2.375f)-.33f,abs(x-3.42f)-4.35f));
            w=min(w,max(ball(x+.26f,r-1.78f,n-.12f)-.92f,abs(n-.12f)-.60f));                                                                                        // the drum of the guns
            float g=up?r:.9f-x; float h=up?x+1.05f:r-1.25f; float i=abs(n-.42f)-.20f; w=min(w,max(len(i,h)-.065f,abs(g-3.4f)-1.9f)); w=min(w,max(len(i,h)-.135f,abs(g-2.1f)-1.0f)); w=min(w,max(len(i,h)-.10f,abs(g-5.05f)-.25f)); w=min(w,brick(g-1.95f,h,n-.40f,.42f,.17f,.31f)); d=min(d,w); }
        else d=min(d,r-5.35f);      // the end of its gun
        float o=.990f*(v-2.375f)-.139f*(u-1.665f); float m=abs(.990f*(u-1.665f)+.139f*(v-2.375f)); k=wing(x,o); t=.30f-.005f*o; f=max(k,m-t+.035f); f=min(f,max(max(k,min(-k-.30f,min(abs(x-4.f)-.09f,min(abs(o-9.8f)-.16f,abs(o-11.6f)-.14f)))),m-t)); f=max(f,-max(m-.09f,(x+.94f-.289f*o)*.961f-.20f));
        return min(d,f); }
    float shuttle(vec3 p) { return lambda(p,1.f,0.f,1.f); }
)
} // namespace genesis::world::deck

namespace genesis::world {
inline constexpr const char* kShuttleLook=R"(
// The paint of the shuttle: white, worn and streaked; black glass, dark grey where its works lie open, blue light in its engines. power: how hard they burn, 0 to 1.
// Every part only says how its plates lie; they are drawn once, at the end: a compiler copies each call.
void lambdaLook(inout Look m,vec3 f,vec3 n,float px,float c,float s,float down,float power){
  float x=f.x, y=f.y, z=abs(f.z); vec3 a=abs(n); const vec3 WHITE=vec3(.80,.815,.84), DARK=vec3(.085,.09,.10); m.sheen=.22; m.sharp=30.; m.gloss=.05; m.color=WHITE;
  vec2 q=a.y>.75?f.xz:a.x>.75?f.zy:f.xy, size=vec2(2.6,1.5); float tone=.12, seam=.30, much=0., wear=.24, drip=.13;
  float u=c*(z-5.1)-s*(y-3.4), v=c*(y-3.4)+s*(z-5.1), r=.574*u+.819*v, k=.819*u-.574*v, o=.990*(v-2.375)-.139*(u-1.665), w=abs(.990*(u-1.665)+.139*(v-2.375)), q_=length(vec2(y-3.4,z-5.1)), strap=min(abs(x-1.44),min(abs(x-5.7),abs(x-7.06)));
  bool leaf=o>.35&&w<.40&&wing(x,o)<.05, tall=z<.42&&y>7.6&&fin(x,y)<.05&&!(x>3.5&&y<9.6);
  if(leaf||tall){                                                        // ---- the sheets: lines between the spars, grates, streaks along the air
    float e=leaf?wing(x,o):fin(x,y), across=leaf?abs(n.x):max(abs(n.x),abs(n.y)), split=4.30+(y-21.17)*.3444; q=leaf?vec2(x,o):vec2(x,y); size=vec2(2.3,3.3); tone=.07; seam=.16; wear=.20; drip=.18;
    vec2 tip=leaf?vec2(x-3.46,o-14.75):vec2(x-2.3,y-21.3); m.shine=vec3(1.,.90,.62)*mark(length(tip),.13,px)*4.;
    if(across>.6){ if((leaf?w:z)<.12) m.color=DARK; }
    else { float line=min(abs(e+.32),leaf?min(abs(abs(x-4.)-.09),min(abs(abs(o-9.8)-.16),abs(abs(o-11.6)-.14))):min(abs(abs(split-x)*.945-.13),abs(abs(x-6.63)-.10)));
      if(!leaf) line=min(line,x<split?min(abs(y-15.64),abs(y-11.8)):x<6.63?min(abs(y-14.2),abs(y-18.5)):9.); m.color*=1.-.55*mark(line,.022,px);
      vec2 g=leaf?vec2(x-6.0,o-10.7):vec2(x-7.75,every(y-14.86,1.55)), h=leaf?vec2(1.55,.60):vec2(.62-.03*(y-14.9),.58); float in_=max(abs(g.x)-h.x,abs(g.y)-h.y);
      if(leaf||abs(y-14.86)<2.3){ m.color=mix(m.color,vec3(.36,.355,.36)*(1.-.55*mark(abs(every(g.y,.15)),.035,px)),1.-smoothstep(-px,px+.004,in_)); m.color*=1.-.5*mark(abs(in_),.02,px); }
      if(!leaf&&abs(y-11.2)<.9) m.color*=1.-.75*mark(max(abs(x-7.6)-.16,abs(every(y-11.2,.9))-.10),.02,px); } }
  else if(x<-2.2&&z<3.6&&y>2.2&&y<6.8&&(q_>1.2||x<-5.)){                  // ---- the head
    float roof_=roof(x,y), side_=side(x,y,z), under=(x+10.)*.1749-(y-2.4)*.9846; bool front=x<-4.0&&roof_<-.05&&roof_>-.2&&pane(x,y,z)<.03&&n.y>.6, flank=side_<-.05&&side_>-.2&&port(x,y)<.03&&a.z>.5&&n.y>0.;
    if(front||flank){ m.color=vec3(.006,.007,.009); m.gloss=1.3; m.sheen=.6; m.sharp=220.; return; }
    if(x<-9.72&&abs(y-2.90)<.185&&z<1.67&&(x>-10.25||a.x<.55)){ m.color=x>-9.9&&a.x>.6?vec3(.012):vec3(.16,.165,.175); return; }
    if(max(.68*(x+4.82)-.733*(y-3.32),.793*(x+3.56)-.609*(y-4.49))>.02||(under>-.01&&x>-5.95&&z<1.46&&n.y<.5&&y<4.1)){ size=vec2(.62,.46); m.color=y<4.1?vec3(.26,.27,.29):DARK*1.5; tone=.7; seam=.6; much=.8; drip=0.; if(y>3.55&&y<3.75&&a.z>.6) m.shine=COOL*mark(abs(every(x,.42)),.07,px); }
    else { tone=.05; seam=0.; drip=.10; if(under>-.03){ m.color*=.72; seam=.4; } else { m.color*=1.-.5*mark(side_>-.03?min(abs(port(x,y)-.16),abs(y-3.55-.30*(x+8.))+step(-5.3,x)*9.):min(abs(pane(x,y,z)-.20),abs(z-1.05)+step(-7.5,x)*9.),.014,px); if(roof_>-.05&&x>-4.6) m.color*=1.-.5*mark(abs(x+3.6),.016,px); } } }
  else if(down>.5&&y<2.7&&(x<-2.2&&z<1.1||y<2.28&&z>3.7&&q_>1.03)){       // ---- the ramp and the legs
    seam=0.; drip=0.; tone=0.; if(x<-2.2){ m.color=vec3(.11)*(1.-.6*mark(abs(every(x,.30)),.03,px)*step(z,.9)); if(z>.90&&n.y>-.2) m.shine=COOL*mark(abs(z-.98),.045,px)*1.3; if(n.y<-.2) m.color=vec3(.22); }
    else { wear=.35; m.color=a.y>.7&&y<.5?vec3(.16):y<1.36||z>5.95?vec3(.25,.255,.27):vec3(.52,.53,.55)*(1.-.5*mark(abs(max(abs(x-3.2)-.7,abs(y-1.9)-.38)),.014,px)); } }
  else if(x>8.6&&bank(y,z)<.015){ float in_=smoothstep(.0,.55,-bank(y,z)); m.color=vec3(.05); m.shine=a.x>.6?mix(vec3(.10,.32,1.),vec3(1.,.98,.86),smoothstep(.25,.9,in_*power+power*.45))*(.05+.05*in_+power*(1.2+4.*in_))*(1.-.35*mark(abs(every(z,.42)),.02,px)*(1.-power)):vec3(.05,.14,.45)*(.1+power); return; }
  else if(x>6.9&&z<1.8&&y>4.35&&y<6.35&&(x<8.35||y>5.5||a.x<.6)&&max(z-1.75+.25*(y-4.5),abs(y-5.35)-.95)<.02){ m.color=x>8.95?vec3(.2):DARK; size=vec2(.40,.33); tone=.8; seam=.6; much=.9; drip=0.; }
  else if(x<-.5&&q_<.78){ m.color=q_>.70?vec3(.13):x<-1.9?vec3(.17):vec3(.30,.31,.33)*(1.-.5*mark(abs(every(atan(y-3.4,z-5.1),.785)),.05,px*2.)); m.sheen=.4; return; }
  else if(x<-1.2&&length(vec2(y-5.02,z-2.98))<.52){ m.color=vec3(.03); return; }
  else if(r>.72&&r<6.&&abs(k)<1.1&&(q_>1.08||x<-1.)){                     // ---- the roots of the wings, their drums and guns
    float g=down>.5?r:.9-x, h=down>.5?x+1.05:r-1.25, drum=length(vec2(x+.26,r-1.78)); q=vec2(x,r); size=vec2(2.2,1.3);
    if(abs(h)<.32&&g>1.&&k>.05&&length(vec3(x+.26,r-1.78,k-.12))>.95||g>3.3){ m.color=g>4.78?vec3(.12):vec3(.42,.43,.45); m.sheen=.4; seam=0.; drip=0.; }
    else if(drum<.95&&k>.2){ seam=0.; m.color*=1.-.45*mark(abs(drum-.62),.02,px); } else if(strap<.23&&r<2.55){ seam=0.; m.color*=.74*(1.-.6*mark(abs(every(r,.21)),.03,px)); } }
  else if(q_<1.09&&(z>5.05||y>4.26)&&x<8.45){                            // ---- the barrels with their straps
    float t=atan(y-3.4,z-5.1); q=vec2(x,t); size=vec2(2.7,1.05); if(strap<.26&&q_>1.02){ seam=0.; m.color*=.72*(1.-.6*mark(abs(every(t,.20)),.03,px)); } if(x>2.2&&x<5.1&&abs(t-.12)<.42){ seam=0.; m.color*=.30*(1.-.5*mark(abs(every(x,.36)),.03,px)); } }
  else if(n.y<-.6){ size=vec2(1.2,.9); m.color=vec3(.36,.37,.39); tone=.5; seam=.6; much=.8; drip=0.; m.shine=vec3(1.,.93,.75)*mark(length(vec2(x+1.35,z-.95)),.17,px)*5.; }      // the belly with its two lamps
  else if(x<-2.05&&a.x>.6){ size=vec2(1.7,.93); m.color=vec3(.47,.48,.50); tone=.4; seam=.45; much=.7; drip=0.; }
  else { if(z<1.4&&y>7.3&&y<9.6&&a.z<.4&&a.x>.5&&x>4.) m.color*=.35; if(y>6.2&&a.y>.6&&x<.6) m.color*=1.-.6*mark(max(abs(every(x+1.5,1.1))-.35,z-1.2),.03,px); }
  vec2 b=plates(q+vec2(.35,.2),size,px,201); m.color*=(1.+tone*b.x)*(1.-seam*b.y); if(much>0.) dress(m,q+vec2(.35,.2),size,px,205,much);
  m.color*=(1.+wear*worn(q*1.2,px*1.2,210))*(1.-drip*runs(vec2(q.x*.8,q.y),226)); }
void shuttleLook(inout Look m,vec3 f,vec3 n,float px){ lambdaLook(m,f,n,px,1.,0.,1.,0.); }
)";
} // namespace genesis::world
