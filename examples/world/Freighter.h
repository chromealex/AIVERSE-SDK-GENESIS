#pragma once
// Who has landed in hangar 327 of the Death Star: a freighter of 34.75 m. Fields for the processor and the card (kVisitorGlsl stands before the walls
// of the level), then what they look like (kVisitorLook, before the look of the level). Ours, made of formulas after how the film shows them; no model, no texture.
//
//   freighter(q): origin on the deck under its middle, nose to +x, its cockpit at +z.
#include "DeckField.h"

namespace genesis::world::deck {
GENESIS_LEVEL(Visitor,kVisitorGlsl,
    float vNear=1e3f;      // how far the ship was from the last place asked for: its paint need not ask again
    float vLen(float a, float b) { return sqrt(a*a+b*b); }
    float vLen3(float a, float b, float c) { return sqrt(a*a+b*b+c*c); }
    // To a line between two points of a plane; of space.
    float vSeg(float x, float y, float ax, float ay, float bx, float by) { float vx=bx-ax; float vy=by-ay; float t=clamp(((x-ax)*vx+(y-ay)*vy)/(vx*vx+vy*vy),0.f,1.f); return vLen(x-ax-t*vx,y-ay-t*vy); }
    float vRod(vec3 p, vec3 a, vec3 b) { float x=b.x-a.x; float y=b.y-a.y; float z=b.z-a.z; float t=clamp(((p.x-a.x)*x+(p.y-a.y)*y+(p.z-a.z)*z)/(x*x+y*y+z*z),0.f,1.f); return vLen3(p.x-a.x-x*t,p.y-a.y-y*t,p.z-a.z-z*t); }
    // What fills a groove: blocks s apart along it, u along, v across, e out of its bottom; none comes out further than most.
    float stuff(float u, float v, float e, float s, float high, float most, int seed) {
        float i=floor(u/s); float x=abs(u-(i+.5f)*s); float l=dLuck(int(i),0,seed); float k=dLuck(int(i),3,seed); float w=s*(.22f+.20f*l);
        float d=max(max(x-w,e-most*(.25f+.65f*l)),abs(abs(v)-high*.5f)-high*(.18f+.24f*k)); d=min(d,max(max(x-w*.35f,e-most*.92f),abs(v)-high*.95f)); d=min(d,max(vLen(abs(v+high*.22f)-high*.30f,e-most*.70f)-high*.10f,max(s*.10f-abs(k-.5f)*s*.6f,x-s*.5f+.02f)));  return min(d,max(s*.5f-x+.02f,e-most)); }
    // Half as thick as the hull of the saucer is r metres from its middle.
    float vThick(float r) { return min(2.12f,2.60f-.135f*r); }
    // The jaws: metres to their outer and inner side in the plan, and half their height. x from the middle of the saucer.
    float jaw(float x, float z) { return max(max((z-9.55f)*.940f+(x-8.5f)*.342f,2.15f-z),max(x-21.95f,((x-21.95f)+(z-3.7f)*.8f)*.78f)); }
    float jawHigh(float x) { return 1.42f-.058f*(x-8.f); }
    // The six round pits on a side, metres to the edge of the nearest.
    float pits(float x, float z) { return min(min(vLen(x-6.9f,z-6.6f)-.78f,vLen(x-10.8f,z-6.15f)-.62f),min(vLen(x-14.6f,z-4.9f)-.58f,min(vLen(x+7.6f,z-1.05f)-.78f,vLen(x+7.0f,z-3.1f)-.78f))); }
    // The middle of the cockpit's tube, its cone; a: along the nose, from where the cone begins.
    float glassy(float a, float r) { return (r-1.52f+.40f*max(a,0.f))*.928f; }
    float freighter(vec3 q) {
        float z=abs(q.z); float far=max(max(abs(q.x)-17.6f,q.y-9.6f),z-15.2f); if (far>2.5f) return far;
        float x=q.x+4.575f; float up=q.y-5.f; float v=abs(up); float r=vLen(x,z); float h=vThick(r);
        // The saucer: two shells, a groove full of things between them all round its rim.
        float skin=(v-h)*.991f; float d=max(r-12.8f,skin); float band=max(.62f-v,12.3f-r);
        if (d<.5f && r>11.f) { float g=max(-(max(v-.62f,12.28f-r)),d); float a=atan(q.z,x); d=min(g,max(stuff(a*12.4777f,up,r-12.28f,.56f,.62f,.46f,311),v-.63f)); }
        // Plates riveted on its shells, a finger thick.
        if (skin<.6f && r<12.3f) { float i=floor(x/1.55f); float j=floor(z/1.25f); float cx=abs(x-(i+.5f)*1.55f); float cz=abs(z-(j+.5f)*1.25f); float l=dLuck(int(i),int(j)+(q.z>0.f?40:0),312); float e=min(.775f-cx,.625f-cz)+.06f; float plate=max(max(cx-.30f-.40f*l,cz-.25f-.32f*dLuck(int(i),int(j),313)),skin-.045f); if (l<.45f) plate=9.f; d=min(d,max(min(plate,max(e,skin-.045f)),max(-skin-.1f,r-12.4f))); } else d=min(d,max(skin-.05f,max(-skin-.1f,r-12.4f)));
        d=min(d,max(max(skin-.05f,12.3f-r),max(-skin-.1f,r-12.4f)));      // the plain ring outside them, which the plates have to know of
        // The jaws, open at their sides like the rim.
        if (x>5.f) {
            float w=jaw(x,z); float t=jawHigh(x); float j=max(max(w,(v-t)*.998f),6.f-x); if (j<.5f) { float side=(z-9.55f)*.940f+(x-8.5f)*.342f; float m=t-.26f;
            j=max(j,-max(max(v-m,-.42f-side),10.f-x)); j=min(j,max(max(stuff(x,up,side+.42f,.47f,.52f,.40f,314),v-m-.01f),max(max(8.4f-x,x-21.4f),w)));      // outside
            j=max(j,-max(max(v-m,z-2.47f),max(13.4f-x,x-21.2f))); j=min(j,max(max(stuff(x,up,2.47f-z,.43f,.5f,.28f,315),v-m-.01f),max(max(13.2f-x,x-21.3f),w))); }      // and in
            j=min(j,max(max(abs(z-3.0f)-.13f,abs(v-t)-.09f),abs(x-15.8f)-4.6f)); d=min(d,j); d=min(d,max(max(abs(v-.2f)-.16f,abs(z-3.1f)-.6f),abs(x-21.95f)-.16f));
        }
        // The hold between them, a wedge that comes down from the turret.
        { float s=max(max(z-2.02f,1.6f-x),max(x-14.9f,(v-2.42f+.082f*x)*.996f)); s=max(s,((x-14.9f)+(v-.72f)*.9f)*.743f); d=min(d,s); s=max(max(abs(z-1.62f)-.16f,abs(x-7.f)-4.9f),(v-2.52f+.082f*x)*.996f); d=min(d,s); if (x>1.f) d=min(d,max(max(z-.9f,abs(every(x,.42f))-.13f),max(abs(x-11.2f)-1.7f,(v-2.50f+.082f*x)*.996f))); }
        // The pits, the turrets with four barrels each, above and below.
        if (d<.5f && v>.4f) { float o=pits(x,z); d=max(d,-max(o,(x>9.f?jawHigh(x)-.30f:h-.34f)-v)); d=min(d,max(max(o+.05f,abs(every(x+z*.4f,.38f))*.92f-.05f),max(v-h+.10f,x-9.f))); }
        if (r<5.f && v>1.4f) { d=min(d,max(max(r-2.75f,(v+.42f*r-3.36f)*.922f),v-2.42f)); d=max(d,-max(r-1.34f,2.02f-v)); float a=x*.86f+(v-2.0f)*.51f; float b=x*.51f-(v-2.0f)*.86f; d=min(d,vLen3(x,v-2.f,z)-.56f); d=min(d,max(max(abs(b)-.42f,z-.44f),abs(a-.30f)-.42f)); d=min(d,max(vLen(abs(b)-.24f,z-.27f)-.06f,abs(a-1.25f)-1.05f)); d=min(d,max(vLen(abs(b)-.24f,z-.27f)-.10f,abs(a-2.15f)-.14f)); }
        // The arms to either side with the rings one docks to.
        if (z>6.f) { float a=vLen(x+.2f,up); float s=max(a-1.78f,z-14.f); s=min(s,max(a-1.96f,min(abs(z-13.72f)-.24f,abs(z-11.4f)-.16f))); s=max(s,-max(a-1.30f,13.72f-z)); d=min(d,max(s,6.f-z)); }
        // The cockpit on its tube.
        if (q.z>5.f) {
            float o=vRod(vec3(x,up,q.z),vec3(-.2f,.12f,8.f),vec3(5.0f,.12f,13.2f))-1.36f; float t=(x+.2f)*.7071f+(q.z-8.f)*.7071f; o=min(o,max(o-.08f,abs(every(t,1.3f))-.13f));
            float a=x-7.0f; float c=vLen(up-.12f,q.z-13.2f); float k=max(max(c-1.52f,glassy(a,c)),max(-2.5f-a,a-2.25f));
            float s=atan(q.z-13.2f,up-.12f)*1.5915494f; s=abs(every(s,1.f))*.6283185f*c; k=min(k,max(max(glassy(a,c)-.05f,s-.055f),abs(a-1.08f)-1.0f)*.95f); k=min(k,max(c-1.58f,abs(a+.02f)-.10f)); k=min(k,max(glassy(a,c)-.055f,abs(a-2.13f)-.11f)); k=min(k,max(c-1.57f,abs(a+1.5f)-.12f)); k=max(k,-max(c-.42f,2.12f-a));
            d=min(d,min(o,k)); }
        // The dish, on the other side.
        if (q.z<-3.f) {
            float dx=x-5.5f; float dy=up-3.05f; float dz=q.z+7.4f; float a=dx*.86f+dy*.26f+dz*.439f; float b=sqrt(max(dx*dx+dy*dy+dz*dz-a*a,0.f)); float s=max(b-1.52f,abs(a-.125f*b*b)*.93f-.045f);
            s=min(s,max(b-.30f,abs(a+.12f)-.22f)); s=min(s,max(b-.05f,abs(a-.4f)-.42f)); s=min(s,vLen3(dx-.70f,dy-.21f,dz-.36f)-.13f); s=min(s,max(max(abs(dx+.40f)-.24f,abs(dz+.20f)-.24f),abs(dy+.72f)-.85f)); s=min(s,max(max(abs(dx+.40f)-.62f,abs(dz+.20f)-.55f),abs(up-1.72f)-.32f)); d=min(d,s); }
        // Five feet, and the ramp let down on the right.
        if (q.y<3.8f) {
            float a=min(vLen(max(abs(x-9.6f)-.2f,0.f),max(abs(z-4.6f)-.2f,0.f)),min(vLen(max(abs(x+5.4f)-.2f,0.f),max(abs(z-6.2f)-.2f,0.f)),vLen(max(abs(x+1.8f)-.2f,0.f),max(abs(z-9.f)-.2f,0.f)))); 
            d=min(d,max(a-.06f,q.y-3.8f)); d=min(d,max(a-.20f,abs(q.y-2.9f)-.75f)); d=min(d,max(max(a-.62f,q.y-.30f),(a+q.y-.62f)*.7071f)); d=min(d,max(a-.30f,q.y-.52f));
            if (q.z>0.f) { float t=vSeg(x,q.y,4.6f,2.9f,9.0f,.06f); d=min(d,max(t-.07f,abs(q.z-6.5f)-.82f)); d=min(d,max(t-.16f,abs(abs(q.z-6.5f)-.82f)-.06f)); } }
        return d; }
    // Somebody. Limbs are rods, the rest rounded boxes.
    float vBox(vec3 p, float x, float y, float z, float r) { float a=max(abs(p.x)-x+r,0.f); float b=max(abs(p.y)-y+r,0.f); float c=max(abs(p.z)-z+r,0.f); return vLen3(a,b,c)-r+min(max(max(abs(p.x)-x+r,abs(p.y)-y+r),abs(p.z)-z+r),0.f); }
)
} // namespace genesis::world::deck

namespace genesis::world {
inline constexpr const char* kVisitorLook=R"(
// The freighter: grey paint worn down over years, soot and oil along the seams, a few red plates, dark things in its open sides.
bool freighterLook(vec3 q,vec3 n,float px,inout Look m){
  if((q.y<.02&&n.y>.9)||vNear>.06+px*2.) return false;
  float x=q.x+4.575, up=q.y-5., v=abs(up), z=abs(q.z), r=length(vec2(x,z)), h=vThick(r); vec3 a=abs(n); m.bend=vec2(0.); m.shine=vec3(0.); m.gloss=.03; m.sheen=.16; m.sharp=22.;
  vec2 w=a.y>.6?q.xz:a.x>a.z?q.zy:q.xy; bool top=a.y>.75, jaws=x>9.&&r>12.2;
  float dirt=worn(w*.55,px*.55,321), fine=worn(w*3.1,px*3.1,322), tone=.47*(1.+.75*dirt+.65*fine);
  if(q.y<2.35||(q.y<2.75&&a.y<.5)){ m.color=vec3(.17,.17,.175)*(1.+.6*fine); return true; }                                              // feet and ramp
  // ---- the cockpit and its tube
  if(q.z>10.6&&x>1.5){ float c=length(vec2(up-.12,q.z-13.2)), b=x-7., g=glassy(b,c); if(b>-.02&&b<2.3&&c<1.7){ float s=abs(every(atan(q.z-13.2,up-.12)*1.5915494,1.))*.6283185*c; if((g<.03&&s>.06&&b>.09&&b<2.02)||(c<.41&&a.x>.5)){ m.color=vec3(.008,.009,.012); m.gloss=.55; m.sheen=.5; m.sharp=160.; float in_=dLuck(int(floor(q.y*9.)),int(floor(q.z*9.)),323); m.shine=vec3(.9,.45,.16)*step(.97,in_)*.02; return true; } m.color=vec3(.36)*(1.+.5*fine); return true; }
    vec2 k=plates(vec2(x+q.z,atan(q.z-13.2,up)*1.4),vec2(1.3,.95),px,324); m.color=vec3(tone)*vec3(1.,.985,.95)*(1.+.22*k.x)*(1.-.65*k.y); return true; }
  // ---- the dish
  if(q.z<-4.&&up>2.02&&r>6.){ vec3 D=vec3(x-5.5,up-3.05,q.z+7.4); float b=dot(D,vec3(.86,.26,.439)), c=sqrt(max(dot(D,D)-b*b,0.)); vec3 U=normalize(cross(vec3(.86,.26,.439),vec3(0.,1.,0.))), V=cross(U,vec3(.86,.26,.439)); float t=atan(dot(D,U),dot(D,V)); m.color=vec3(.40)*(1.+.6*fine); if(c<1.6){ m.color*=1.-.75*mark(abs(every(t*2.8648,1.))*.349*c,.022,px)*step(.3,c); m.color*=1.-.4*mark(abs(c-.85),.012,px); m.color*=.75+.35*smoothstep(1.5,.5,c); } return true; }
  // ---- the open sides: pipes and boxes in the dark, brown with oil; the engines at the stern are off
  float side=(z-9.55)*.940+(x-8.5)*.342;
  if((r>12.05&&v<.64&&r<12.83&&!jaws)||(jaws&&v<jawHigh(x)-.25&&((side>-.6&&side<.04)||(z<2.49&&z>2.09)))){
    float t=atan(q.z,x); if(!jaws&&abs(t)>2.12&&z<11.4){ float g=mark(abs(every(t*12.4777,.5)),.05,px); m.color=mix(vec3(.10,.115,.14),vec3(.03),g); m.gloss=.2; return true; }
    float l=dLuck(int(floor((jaws?x:t*12.4777)*2.6)),int(floor(up*3.4)),325); m.color=mix(vec3(.050,.045,.038),vec3(.20,.185,.165),l*l*l)*(1.+1.1*fine); if(l>.93) m.color=vec3(.20,.10,.05); m.sheen=.3; return true; }
  // ---- its skin: plates in rays round the turret, square ones on the jaws
  vec2 g=vec2(atan(z,x)*5.09,r), k=vec2(0.), k2=vec2(0.); bool ray=r<12.4&&x<9.;
  for(int i=0;i<(top?2:1);i++){ k2=k; bool big=i==(top?1:0); vec2 at=vec2(q.x+.35*floor(q.z/.47+.21),q.z+.1), size=vec2(.83,.47); int s=328; if(!top){ at=w; size=vec2(1.2,.7); s=329; } else if(big&&ray){ at=g*vec2(max(r*.196,.6),1.)+vec2(floor(r/3.2)*3.,0.); size=vec2(1.7,1.6); s=326; } else if(big){ at=vec2(x*.94-z*.342,x*.342+z*.94); size=vec2(2.6,1.35); s=327; } k=plates(at,size,px,s); }
  m.color=vec3(tone)*vec3(1.,.985,.95)*(1.+.38*k.x)*(1.-.62*k.y)*(1.+.42*k2.x)*(1.-.22*k2.y);
  if(top&&r>2.8){ vec2 i=floor(q.xz/1.15); float l=dLuck(int(i.x),int(i.y),330);
    float run=haze2(vec2(atan(q.z,x)*9.,r*.35),331); m.color*=mix(vec3(1.),vec3(.55,.52,.47),smoothstep(.50,.78,run)*smoothstep(3.,7.,r)); m.color*=mix(vec3(1.),vec3(.64,.59,.52),smoothstep(.06,.30,-dirt)*.8);                                                                             // soot drawn outwards
    vec2 f=abs(fract(q.xz/1.15)-.5)*1.15; if(l>.90) m.color*=mark(max(f.x-.42,f.y-.30),.01,px)>.5?.52:1.; if(l<.055) m.color*=mix(vec3(1.),vec3(.95,.34,.27),mark(max(f.x-.50,f.y-.28),.01,px)*smoothstep(-.25,.15,fine+dirt+.15));
    vec2 b=q.xz*7., c=floor(b); float o=dLuck(int(c.x),int(c.y),332); b=abs(b-c-.5)/7.; m.color*=1.-.6*step(.93,o)*mark(max(b.x-.03,b.y-.03),.02,px);                                      // small fittings
    m.color*=1.-.55*mark(abs(z-2.02),.06,px)*step(1.6,x)*step(x,14.9); }
  float hole=pits(x,z); if(top&&hole<0.&&v<max(h,x>9.?jawHigh(x):0.)-.06){ float c=1.-smoothstep(-.10,0.,hole); m.color=vec3(.035)*(1.+2.*mark(abs(every(x+z*.4,.38)),.05,px)*step(x,9.)); return true; } if(top) m.color*=1.-.55*mark(abs(hole-.10),.05,px);
  if(r<1.6&&v>1.4){ m.color=r<1.36&&v<2.1&&a.y>.6?vec3(.05):vec3(.17)*(1.+.5*fine); }
  m.color*=up<0.?.7:1.; float seam=max(k.y,.6*k2.y); m.bend=top?vec2(0.):vec2(0.); m.sheen*=1.-.7*seam; return true; }
)";
} // namespace genesis::world
