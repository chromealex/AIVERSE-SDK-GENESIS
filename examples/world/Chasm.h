#pragma once
// Level 2 of the Death Star: a row of lifts in round towers along the wall of a ring-shaped canyon, the chasm with its bridge that slides out, the column of the tractor beam.
// The lift one comes by stands in the middle tower, x out of its door; y up from the gangway. The gangway goes a quarter round the canyon, whose middle is at x=41.4, to a door in its end
// wall; from there on all lies along x at z=37 and is written in x-52, z-37: the chasm from 10 to 36, the column at 74.
//
// dRoom.y: how far the bridge is out, 0..1. Forms after sketches made for the film (towers, gangway, the depth of the chasm); in the film itself the chasm is two ledges with doors
// and no more. Sizes are ours.
#include "DeckField.h"

namespace genesis::world::deck {
GENESIS_LEVEL(Well,kWellGlsl,
    // The canyon of the lifts: storeys of 26 m, a tower every 13 m, a gangway before their doors, a dark round wall opposite.
    float gallery(vec3 p) {
        float x=41.4f-p.x; float r=sqrt(x*x+p.z*p.z); float t=atan(p.z,x); float y=p.y-26.f*clamp(floor(p.y/26.f+.5f),-9.f,6.f);
        float a=t*3.3422538f; float b=(a-floor(a+.5f))*.2991993f; float u=44.f-r*cos(b); float v=r*b; float c=sqrt(u*u+v*v)*.99f;
        float d=min(min(min(47.f-r,r-18.f),46.f-p.x),min(p.y+250.f,176.f-p.y));
        d=min(d,min(c-3.9f,max(c-5.2f,abs(y+2.4f)-9.f))); d=min(d,max(c-5.42f,min(abs(y-6.3f)-.40f,abs(y-3.35f)-.22f))); d=min(d,max(max(c-4.16f,abs(v)-.42f),abs(y-10.2f)-2.4f)); d=min(d,max(max(c-5.34f,abs(abs(v)-1.75f)-.16f),abs(y-1.6f)-1.5f));
        d=max(d,min(min(u-4.05f,7.f-u),min(.95f-abs(v),min(y,2.45f-y))));                                   // the doors
        d=min(d,max(max(34.9f-r,r-39.7f),abs(y+.24f)-.24f)); d=min(d,max(abs(r-35.15f)-.22f,abs(y+.55f)-.55f));
        a=t*14.f; float s=abs(a-floor(a+.5f))*r*.0714286f; float w=r-35.1f; d=min(d,min(sqrt(w*w+(y-1.06f)*(y-1.06f))-.045f,sqrt(w*w+(y-.56f)*(y-.56f))-.028f)); d=min(d,max(max(s,abs(w))-.032f,abs(y-.5f)-.56f));
        d=min(d,min(max(c-5.4f,14.6f-abs(y)),min(max(c-4.1f,13.f-abs(y)),max(43.f-p.x,21.7f-abs(y)))));             // what the storeys over and under may hold there
        // The wall opposite: columns, boxes between them, pipes.
        a=t*2.2281692f; b=(a-floor(a+.5f))*.4487990f; u=r*cos(b)-18.f; v=r*b; c=sqrt(u*u+v*v)*.98f; d=min(d,c-1.5f); d=min(d,max(c-1.85f,abs(every(p.y-4.f,13.f))-.45f));
        float e=abs(v); d=min(d,max(max(abs(u)-.9f,abs(e-3.f)-.55f)*.975f,abs(every(p.y-9.f,26.f))-5.f)); u=u-.9f; e=e-2.15f; d=min(d,(sqrt(u*u+e*e)*.98f-.32f)*.995f);
        d=min(d,max(45.3f-p.x,max(abs(every(p.z,6.4f))-1.1f,abs(p.z)-34.f))); d=min(d,max(45.0f-p.x,max(abs(every(p.y-6.5f,13.f))-.5f,abs(p.z)-34.f)));
        // The doors at both ends of the gangway.
        e=abs(abs(p.z)-37.f); return min(d,max(45.2f-p.x,max(max(e-2.6f,abs(y-1.9f)-2.4f),-max(e-1.55f,max(y-3.f,-.1f-y))))); }
    float hall_(vec3 p, float a, float b) { float w=1.75f-.22f*abs(p.y-1.6f); float d=min(min(min(p.x-a,b-p.x),min(p.y,3.2f-p.y)),(w-abs(p.z))*.97f); return min(d,max(abs(every(p.x-2.f,3.f))-.14f,min(3.2f-p.y,(w-abs(p.z))*.97f)-.13f)); }
    // The chasm: twenty-six metres across, hundreds deep. Round columns stand in its walls, pipes before them; of the bridge only two ledges are there until somebody comes.
    float chasm(vec3 p) {
        float x=p.x; float z=abs(p.z); float ex=min(x-10.f,36.f-x); float d=min(min(ex,x<23.f?33.f-x:x-13.9f),min(45.f-z,min(p.y+430.f,210.f-p.y)));
        d=min(d,max(ex-.38f,max(abs(every(p.z,6.4f))-3.0f,abs(every(p.y-1.f,9.f))-4.3f))); d=min(d,max(ex-.62f,max(abs(every(p.z-1.6f,6.4f))-.55f,abs(every(p.y-3.f,9.f))-1.7f)));
        float at=x<23.f?13.f:9.8f; float far=x<23.f?17.f:12.4f; float w=x<23.f?4.2f:3.2f; float u=x<23.f?x-9.4f:x-36.6f; float v=z-at-far*clamp(floor((z-at)/far+.5f),0.f,2.f); float c=sqrt(u*u+v*v);
        d=min(d,c-w); d=min(d,max(c-w-.30f,min(abs(every(p.y-6.f,17.f))-.75f,abs(every(p.y-9.f,17.f))-.25f)));
        u=x-18.6f; v=p.z+18.f; c=sqrt(u*u+v*v); d=min(d,max(max(c-2.7f,2.2f-c),p.y-17.f)); d=min(d,max(c-2.4f,p.y-9.f)); d=min(d,max(c-2.95f,abs(p.y-14.f*min(floor(p.y/14.f+.5f),1.f))-.5f));
        u=x-28.4f; v=p.z-20.f; c=sqrt(u*u+v*v); d=min(d,c-1.7f); d=min(d,max(c-1.95f,abs(every(p.y,11.f))-.4f)); u=ex-1.1f; v=z-5.6f; c=sqrt(u*u+v*v); d=min(d,c-.42f); d=min(d,max(c-.58f,abs(every(p.y-2.f,7.f))-.2f));
        // Doors, ledges, the bridge.
        d=min(d,max(ex-.75f,max(max(z-2.75f,abs(p.y-1.6f)-2.9f),-max(z-1.75f,max(p.y-3.25f,-.2f-p.y)))));
        d=min(d,max(max(10.2f-abs(x-23.f),z-1.95f),abs(p.y+.42f)-.42f)); d=min(d,max(max(10.6f-abs(x-23.f),z-1.6f),abs(p.y+1.1f)-.35f));
        return min(d,max(max(10.35f-10.6f*dRoom.y-abs(x-23.f),z-.95f),abs(p.y+.22f)-.13f)); }
    // The column of the tractor beam in a round shaft: a ledge around it, four boxes of switches, six more columns further off.
    float beam(vec3 p) {
        float x=p.x-74.f; float r=sqrt(x*x+p.z*p.z); float a=atan(p.z,x); float d=min(22.f-r,min(p.y+460.f,240.f-p.y)); float ey=abs(every(p.y-11.f,22.f));
        float t=a*3.8197186f; float side=abs(t-floor(t+.5f))*r*.2617994f; d=min(d,max(20.9f-r,side-.7f)); d=min(d,max(20.2f-r,ey-.6f));
        float k=a*.9549297f; k=(k-floor(k)-.5f)*1.0471976f; float cx=r*cos(k)-14.f; float cz=r*k; float c=sqrt(cx*cx+cz*cz*.9f); d=min(d,c-1.5f); d=min(d,max(c-2.1f,abs(every(p.y-3.f,11.f))-.8f));
        d=min(d,min(r-2.5f,max(r-3.1f,p.y-3.6f))); d=min(d,max(r-3.1f,abs(p.y-6.4f)-1.f)); d=min(d,max(r-3.3f,abs(every(p.y+5.f,7.5f))-.5f));
        d=min(d,max(r-4.55f,abs(p.y+.17f)-.17f)); float q=a*.6366198f; q=(q-floor(q+.5f))*1.5707963f*r; d=min(d,max(max(r-3.42f,abs(q)-.72f),abs(p.y-1.32f)-.52f));
        return min(d,max(max(abs(p.z)-.72f,abs(p.y+.17f)-.17f),max(p.x-74.f,51.f-p.x))); }
    float room(vec3 p) {
        float d=cabin(p); if (p.x<47.5f) d=max(d,gallery(p)); vec3 q=vec3(p.x-52.f,p.y,p.z-37.f);
        if (q.x>-8.5f && q.x<13.f) d=max(d,hall_(q,-7.5f,11.6f)); if (q.x>8.5f && q.x<37.5f) d=max(d,chasm(q)); if (q.x>33.f && q.x<56.f) d=max(d,hall_(q,34.4f,55.f)); if (q.x>51.9f) d=max(d,beam(q)); return min(d,leaves(p)); }
)
} // namespace genesis::world::deck

namespace genesis::world {
// Painted metal without a stain; cold light, warm only in the wall opposite the lifts.
inline constexpr const char* kWellLook=R"(
const vec3 ICE=vec3(.62,.82,1.), AMBER2=vec3(1.,.70,.22), MINT=vec3(.80,.95,1.);
const vec3 IN=vec3(52.,0.,37.);
// A panel wall: large plates of slightly different greys, thin seams, a few smaller ones let in.
vec3 panels(vec2 q,vec2 size,float px,int seed,vec3 c){ vec2 k=plates(q,size,px,seed); return c*(1.+.30*k.x)*(1.-.45*k.y); }
Look hallLook(vec3 p,vec3 n,float px){ Look m; m.shine=vec3(0.); m.gloss=.05; m.bend=vec2(0.); m.sheen=.20; m.sharp=60.; float x=every(p.x-3.5,3.); m.color=panels(p.xy+vec2(0.,.35),vec2(1.5,1.15),px,211,vec3(.20,.205,.215)); if(abs(n.z)>.5) later(p.xy+vec2(0.,.35),vec2(1.5,1.15),214,.8);
  if(n.y>.7){ m.color=vec3(.018); m.gloss=.85; return m; } if(n.y<-.7){ m.shine=COOL*mark(max(abs(p.z)-.95,abs(x)-.13),.03,px)*2.6; return m; }
  if(abs(n.z)>.5&&abs(p.x-3.-6.*floor((p.x-3.)/6.+.5))<.75){ float u=abs(every(p.x-3.,.30)), v=abs(every(p.y-.15+.27*mod(floor((p.x-3.)/.30+.5),2.),.62)); m.color=vec3(.10); m.shine=MINT*mark(length(vec2(u,max(v-.20,0.))),.045,px)*step(.35,p.y)*step(p.y,2.9)*2.6; } return m; }
Look wallAt(vec3 p,vec3 n,float px){
  Look m; m.shine=vec3(0.); m.gloss=0.; m.bend=vec2(0.); m.sheen=.18; m.sharp=34.; if(p.x<3.2&&abs(p.z)<1.7&&p.y>-1.&&p.y<3.&&lift(p,n,px,m)) return m; vec3 a=abs(n);
  if(p.x<46.05){                                                          // ---- the canyon of the lifts
    float x=41.4-p.x, r=length(vec2(x,p.z)), t=atan(p.z,x), j=floor(p.y/26.+.5), y=p.y-26.*j, a1=t*3.3422538, i=floor(a1+.5), b=(a1-i)*.2991993, u=44.-r*cos(b), v=r*b;
    if(r<34.&&p.x<45.){ vec2 w=vec2(t*18.,p.y); gOn=w; float a2=t*2.2281692, i2=floor(a2+.5), v2=(a2-i2)*.4487990*r; m.color=panels(w,vec2(2.,4.33),px,221,vec3(.085,.10,.11)); m.sheen=.35;      // the dark wall
      float h=dLuck(int(i2),int(floor(p.y/13.)),222), f=every(p.y-4.-6.5,13.); if(r<18.4&&h>.25) m.shine=AMBER2*mark(max(abs(abs(v2)-3.9),abs(f)-3.8),.085,px)*2.2;
      if(r>18.4&&abs(abs(v2)-3.)<.7&&a.y<.5){ if(h>.42){ m.shine=vec3(1.,.74,.20)*mark(max((abs(abs(v2)-3.)>.52?abs(r-18.62):abs(abs(v2)-3.))-.07,abs(every(p.y-9.,26.))-4.6),.04,px)*3.2; return m; } vec2 g=vec2(v2,p.y)*vec2(5.,4.), c=floor(g), z=abs(g-c-.5); float l=dLuck(int(c.x),int(c.y)+int(i2)*31,223); m.shine=(l>.985?vec3(1.,.14,.06):l>.95?ICE:l>.93?AMBER2:vec3(0.))*mark(max(z.x*.2,z.y*.25),.035,px)*1.8; } return m; }
    if(r<39.75&&y<.02&&y>-1.15){ m.color=vec3(.20,.225,.235)*(1.-.45*mark(abs(every(t*37.,1.25)),.018,px)); if(n.y>.7){ m.gloss=.14; m.color*=1.-.5*mark(abs(r-35.6),.02,px); m.shine=MINT*mark(abs(r-35.42),.018,px)*.9; } else if(n.y<-.5) m.shine=MINT*mark(max(abs(r-37.3)-.14,abs(every(t*37.,5.))-1.5),.04,px)*1.6; return m; }
    if(abs(r-35.1)<.08&&y<1.2){ m.color=vec3(.42,.45,.46); m.sheen=.6; return m; }
    if(p.x>45.&&a.x>.5||p.x>45.1){ m.color=panels(vec2(p.z,p.y),vec2(3.2,6.5),px,224,vec3(.20,.23,.245)); if(abs(p.z)<33.&&a.x>.5&&p.x>45.5){ float k=dLuck(int(floor(p.z/6.4)),int(floor(p.y/13.-.5)),229); m.shine=vec3(1.,.74,.20)*mark(max(abs(every(p.z-3.2,6.4))-.09,abs(every(p.y,13.))-4.4),.05,px)*step(.5,k)*3.; } float e=abs(abs(p.z)-37.); if(e<1.6&&y<3.1&&y>-.1&&(p.z<0.||j!=0.)) m.shine=vec3(1.,.96,.86)*1.4; m.shine+=MINT*step(33.,abs(p.z))*mark(abs(max(e-1.72,y-3.17)),.03,px)*step(y,3.4)*step(-.1,y)*1.2; return m; }
    if(r>46.9){ gOn=vec2(t*47.,p.y); m.color=panels(vec2(t*47.,p.y),vec2(3.3,6.5),px,225,vec3(.15,.17,.18)); return m; }
    float c=length(vec2(u,v)), s=atan(v,u); m.color=panels(vec2(s*5.2+.6,p.y),vec2(2.72,3.2),px,226+int(j)+9,vec3(.225,.252,.258)); m.sheen=.28; gOn=vec2(s*5.2+i*31.,p.y); if(c>4.9) later(vec2(s*5.2+.6,p.y),vec2(2.72,3.2),240+int(i),.6);
    m.color*=1.-.5*mark(abs(abs(s)*c-2.5),.02,px); if(y>3.1&&y<3.62&&n.y<.5) m.color*=.8;
    if(abs(v)<1.&&u<5.15&&y<2.5&&y>-.05){ gMuch=0.; m.color=vec3(.40); if(a.x>.5||u<4.2){ float g=abs(v); m.color=vec3(.24,.25,.26)*(1.-.8*mark(g,.014,px)); if(dLuck(int(i)+20,int(j)+9,227)>.45) m.shine=vec3(1.,.95,.84)*(.9+.5*y/2.4); } return m; }      // a lit cabin, or leaves that are shut
    if(y>7.7&&y<12.7&&abs(v)<.36&&u>0.){ m.color=vec3(.07); m.shine=ICE*mark(max(abs(v),abs(y-10.2)-1.9),.05,px)*1.6; }
    if(u>0.&&abs(abs(v)-1.34)<.12&&abs(y-1.35)<.22&&c>5.1){ vec2 g=vec2(every(v,.075),every(y,.075)); m.color=vec3(.03); m.shine=(dLuck(int(floor(v/.075+.5)),int(floor(y/.075+.5))+int(i)*9,228)>.6?vec3(1.,.2,.1):ICE)*mark(length(g),.022,px)*1.4; }
    m.shine+=MINT*mark(max(abs(abs(v)-2.35),abs(y-5.)-.62),.05,px)*step(0.,u)*1.2; return m; }
  p-=IN; float z=abs(p.z);
  if((p.x<10.02||(p.x>35.98&&p.x<51.95))&&z<1.9&&p.y>-.05&&p.y<3.3&&(a.x<=.7||p.x<-6.)) return hallLook(p,n,px);
  if(p.x<37.){                                                            // ---- the chasm
    float ex=min(p.x-10.,36.-p.x);
    if(ex>.8&&z<2.&&p.y>-1.5&&p.y<.05){ bool gang=z<.96&&p.y<-.05; m.color=(gang?vec3(.17):vec3(.24,.25,.265))*(1.-.5*mark(abs(every(p.x,gang?.9:1.3)),.012,px)); m.sheen=.4;
      if(n.y>.7){ m.gloss=.30; m.shine=(gang?ICE*mark(abs(z-.84),.022,px):AMBER2*mark(abs(z-1.78),.03,px)*step(.5,fract(p.x*2.)))*1.3; } else if(!gang){ vec2 g=vec2(a.x>.5?p.z:p.x,p.y+.42); m.color*=1.-.7*step(max(abs(every(g.x,.34))-.10,abs(g.y)-.26),0.); m.shine=ICE*mark(max(abs(p.y+.80),z-1.7),.02,px)*1.4; } return m; }
    bool left=p.x<23.; float at=left?13.:9.8, far=left?17.:12.4, i=clamp(floor((z-at)/far+.5),0.,2.), v=z-at-far*i, u=left?p.x-9.4:p.x-36.6, c=length(vec2(u,v)), w=left?4.2:3.2; vec2 q; vec3 tone=vec3(.165,.178,.190); int seed=231;
    if(c<w+.34){ float s=atan(v,left?u:-u); q=vec2(s*w,p.y); gOn=q; seed=233; float rib=abs(every(s*w,.42)); if(i==(left?0.:1.)) m.color=tone*(1.-.55*smoothstep(.10,.19,rib)*(1.-smoothstep(.1,.4,px))); else m.color=panels(q,vec2(w*.785,4.25),px,seed,tone); m.shine=ICE*mark(max(abs(abs(s)*w-1.4),abs(every(p.y-15.,34.))-3.),.05,px)*1.6; }
    else if(length(p.xz-vec2(18.6,-18.))<3.){ q=vec2(atan(p.z+18.,p.x-18.6)*2.7,p.y); gOn=q; m.color=panels(q,vec2(2.12,3.5),px,235,vec3(.19,.20,.21)); if(length(p.xz-vec2(18.6,-18.))<2.3) m.color=vec3(.05); }
    else if(length(p.xz-vec2(28.4,20.))<2.){ q=vec2(atan(p.z-20.,p.x-28.4)*1.7,p.y); gOn=q; m.color=panels(q,vec2(1.78,5.5),px,236,vec3(.13,.137,.145)); }
    else if(ex>.66){ m.color=vec3(.20,.21,.22); m.sheen=.45; }
    else { q=a.x>.5?vec2(p.z,p.y):p.xy; m.color=panels(q+vec2(1.6,.5),vec2(3.2,4.5),px,237,tone); later(q+vec2(1.6,.5),vec2(3.2,4.5),239,.85); vec2 g=vec2(q.x*1.25,p.y/3.), ic=floor(g), f=(g-ic-.5)*vec2(.8,3.); float h=dLuck(int(ic.x)+(left?0:90),int(ic.y),238); if(h>.955&&a.x>.5) m.shine=mix(MINT,vec3(1.,.86,.62),step(.975,h))*mark(max(abs(f.x)-.12,abs(f.y)-.34),.02,px)*1.3;
      m.shine+=ICE*mark(max(abs(every(p.z-3.2,12.8)),abs(every(p.y-24.,48.))-9.),.06,px)*step(ex,.3)*2.4; if(ex>.45&&z<2.8&&p.y<4.6&&p.y>-1.4){ m.color=vec3(.34,.35,.38); m.shine=vec3(1.,.95,.85)*mark(abs(max(z-1.95,p.y-3.45)),.03,px)*1.6; } }
    return m; }
  float x=p.x-74., r=length(vec2(x,p.z)), t=atan(p.z,x);                  // ---- the column of the tractor beam
  if(r<4.9||(z<.8&&p.y<.05&&p.y>-.4)){ vec2 w=vec2(t*r,p.y); m.color=vec3(.25,.26,.28); if(n.y>.7){ m.color=vec3(.055); m.gloss=.6; if(p.y<.1){ float e=r<4.9?4.55-r:.72-z; if(r>4.2&&r<4.9&&z<.72&&x<0.) e=1.; m.shine=ICE*mark(abs(e-.10),.025,px)*1.4; vec2 g=abs(vec2(every(r,.5),every(t*3.8197186,1.)*r*.26)); m.color*=1.-.5*mark(min(g.x,g.y),.010,px); } return m; }
    if(p.y>.78&&p.y<1.9&&r>3.2){ float q1=t*.6366198; q1=(q1-floor(q1+.5))*1.5707963*r; vec2 b=vec2(q1*7.,(p.y-1.32)*7.), i=floor(b), f=abs(fract(b)-.5); float h=dLuck(int(i.x),int(i.y),183+int(floor(t*.6366198+.5))); m.color=vec3(.10); m.sheen=.4;      // boxes of switches; the lever in the middle turns the beam off
      if(abs(q1)<.62&&abs(p.y-1.32)<.44){ if(abs(q1)<.10) m.shine=vec3(1.,.22,.08)*(.25+.75*mark(abs(p.y-1.32-.16*sin(dSize.z*.35)),.05,px))*1.5; else if(h>.38) m.shine=(h>.9?vec3(1.,.3,.12):h>.66?ICE:vec3(.9))*mark(max(f.x,f.y)/7.,.045,px)*1.1; } return m; }
    float c=every(p.y+5.,7.5); m.color=panels(w,vec2(1.3,2.5),px,184,vec3(.20,.207,.217)); gOn=w; if(r<4.4) later(w,vec2(1.3,2.5),188,.8); m.shine=ICE*(mark(abs(abs(c)-.72),.06,px)*2.6*step(r,3.2)+mark(max(abs(every(t*1.9098593,1.))*r*.5236-.07,abs(c-3.75*sign(c))-2.2),.03,px)*1.9*step(3.8,abs(p.y-1.6)+step(p.y,-.5)*9.)); return m; }
  if(r<17.5){ vec2 w=vec2(t*14.,p.y); m.color=vec3(.22,.23,.25)*(1.-.5*mark(abs(every(p.y,2.75)),.03,px)); float c=every(p.y-3.,11.); m.shine=ICE*mark(abs(abs(c)-1.15),.10,px)*2.8; m.sheen=.3; return m; }
  vec2 w=vec2(t*r,p.y); m.color=panels(w,vec2(5.7596,5.5),px,187,vec3(.165,.172,.185)); gOn=w; later(w,vec2(5.7596,5.5),195,.8); if(a.y<.6){ float ey=every(p.y-11.,22.); vec2 b=vec2(w.x*.7,p.y/3.), i=floor(b), f=(b-i-.5)*vec2(1.43,3.); float h=dLuck(int(i.x),int(i.y),192); m.shine=ICE*mark(max(abs(ey)-.12,20.3-r),.04,px)*2.; if(h>.72&&r>21.) m.shine+=mix(COOL,vec3(1.,.8,.5),step(.9,h))*mark(max(abs(f.x)-.34,abs(f.y)-.12),.03,px)*1.5; }
  if(x<-20.&&z<3.&&p.y>-.2&&p.y<3.6&&a.x>.4){ m.color=vec3(.24); m.shine=vec3(1.,.60,.18)*mark(max(abs(z-2.1)-.03,abs(p.y-1.5)-1.),.02,px)*1.6; } return m; }
// With the wear of years on it.
Look lookAt(vec3 p,vec3 n,float px){ gOn=vec2(1e9); gMuch=0.; Look m=wallAt(p,n,px); bool hall=abs(p.z-IN.z)<2.&&p.y<3.4&&p.y>-1.6&&p.x>46.; float big=p.x<46.05||hall?.8:p.x<89.5?.42:.7; finish(m,p,n,px,hall||p.x<46.05?p.y-26.*floor(p.y/26.+.05):9.,311,1.,p.x<46.05&&p.y>3.?.5:big); return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  gKeep=0.; gLit=vec3(0.); gTo=vec3(0.,1.,0.); float a=s?open(p,n):.75; if(p.x<2.1&&abs(p.z)<1.7&&p.y>-.1&&p.y<2.6) return liftLight(p,n);
  if(p.x<46.05){                                                          // under each gangway lamps, over the void one great soft light a storey, the doors
    float x=41.4-p.x, t=atan(p.z,x), y=p.y-26.*floor(p.y/26.+.5), up=p.y-y, i=floor((p.y+9.)/26.), f=smoothstep(0.,1.,(p.y+9.)/26.-i); vec3 at=vec3(min(41.4-28.*cos(t),38.),26.*i+17.,28.*sin(t)); vec3 L=vec3(.70,.92,1.)*a*a*(.065+.04*n.y); L+=lampAt(p,n,at,MINT*2.8*f,260.,s,5.); at.y-=26.; L+=lampAt(p,n,at,MINT*2.8*(1.-f),260.,s,5.); L*=length(vec2(x,p.z))<34.||p.x>45.2?.55:1.;
    float r=length(vec2(x,p.z)), b=(floor(t*3.3422538+.5))*.2991993; if(r>33.){ at=vec3(41.4-37.6*cos(b),up+1.9,37.6*sin(b)); L+=lampAt(p,n,at,vec3(1.,.93,.80)*.8,3.,false,5.); } if(p.x>38.&&p.z>30.) L+=lampAt(p,n,vec3(43.6,2.,37.),vec3(1.,.95,.86)*1.1,7.,false,5.); return L; }
  p-=IN; float z=abs(p.z);
  if((p.x<10.02||(p.x>35.98&&p.x<52.))&&z<2.&&p.y>-.05&&p.y<3.3) return passageLight(p,n,a,every(p.x-3.5,3.));
  if(p.x<37.){ float deep=smoothstep(-20.,-190.,p.y); vec3 L=vec3(.70,.86,.96)*a*a*(.030+.020*n.y+.12*deep*max(.6-.4*n.y,0.));      // cold light from far above and from the haze below, the doors
    float i=floor((max(p.y,-330.)+6.)/70.), f=smoothstep(0.,1.,(max(p.y,-330.)+6.)/70.-i), o=18.*mod(i,2.)-9.; L+=lampAt(p+IN,n,IN+vec3(21.+o*.2,64.+70.*i,o),vec3(.80,.93,1.)*2.1*f,420.,s,7.); L+=lampAt(p+IN,n,IN+vec3(21.-o*.2,-6.+70.*i,-o),vec3(.80,.93,1.)*2.1*(1.-f),420.,s,7.);
    L+=lampAt(p,n,vec3(11.7,2.9,0.),vec3(.95,.97,1.)*.75,6.,false,5.)+lampAt(p,n,vec3(34.3,2.9,0.),vec3(.95,.97,1.)*.75,6.,false,5.); return L; }
  float x=p.x-74., r=length(vec2(x,p.z)); vec3 L=COOL*a*a*(.06+.025*n.y); vec2 out_=vec2(x,p.z)/max(r,.1);
  if(r<13.){ float t=atan(p.z,x)*.9549297; t=(floor(t)+.5)*1.0471976; vec3 at=IN+vec3(74.+12.4*cos(t),4.2+11.*floor((p.y-3.)/11.+.5),12.4*sin(t)); L+=lampAt(p+IN,n,at,ICE*1.9,42.,s,6.); at.y-=11.; L+=lampAt(p+IN,n,at,ICE*1.5,42.,false,6.); L+=ICE*a*.14; }
  float c=every(p.y+5.,7.5); vec3 v=vec3(-out_.x,0.,-out_.y)*max(r-3.,.3); v.y=-c; float d=length(v); v/=d; float m2=max(dot(n,v),0.)*(s?shade(p+IN+n*.05,v,max(d-1.,.1),4.):1.); L+=ICE*1.5*m2*38./(d*d+60.); if(r>8.||gKeep<=0.){ gTo=v; gLit=ICE*1.2*38./(d*d+60.); }
  if(r>13.&&r<20.) { float cy=every(p.y-3.,11.); L+=ICE*a*.5*exp(-abs(abs(cy)-1.15)*1.2); } return L; }
vec4 air(vec3 e){ return e.x>104.?vec4(ICE*.045,150.):e.x>62.&&e.x<88.?vec4(vec3(.040,.062,.074),190.):e.x<46.?vec4(vec3(.055,.085,.09),190.):vec4(COOL*.08,300.); }
// Down in the chasm the haze gets thicker and is lit from below.
#define rays wellRays
vec3 rays(vec3 e,vec3 d,float t){ if(e.x<62.||e.x>88.||t>1e8||d.y>=0.) return vec3(0.); float y=e.y+d.y*t; return vec3(.30,.46,.54)*.62*(1.-exp(-max(-14.-y,0.)/130.)); }
)";
} // namespace genesis::world
