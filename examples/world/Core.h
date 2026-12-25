#pragma once
// Level 7 of the Death Star: the hall of the reactor in the middle of the station and the last piece of the shaft that leads there from the exhaust port.
// dPlan.x: 0 counts x from the mouth of the port, 1 from a frame of the shaft far from both ends, 2 from the gate of the hall, 8000 m before the middle.
#include "DeckField.h"

namespace genesis::world::deck {
GENESIS_LEVEL(Core,kCoreGlsl,
    // The tunnel; q: metres from a frame.
    float tunnel(vec3 p, float q) {
        float y=p.y-4.f; float r=sqrt(y*y+p.z*p.z); float d=min(9.f-r,p.y); d=min(d,max(abs(every(q,24.f))-.7f,8.1f-r));
        float z=abs(p.z); float u=z-7.4f; float v=p.y-1.3f; d=min(d,sqrt(u*u+v*v)-.45f); u=z-6.2f; v=p.y-9.4f; d=min(d,sqrt(u*u+v*v)-.55f); return min(d,max(z-.6f,p.y-.35f)); }
    // The hall: a ball sixteen kilometres wide. x from its gate, a house in the wall with a balcony; the core hangs 8000 m further on. Its great forms are drawn for a hall of 900 and
    // made larger; terraces and ribs of a few metres stand between them so that the size can be read.
    float reactor(vec3 p) {
        float X=p.x-8000.f; float h=sqrt(X*X+p.z*p.z); float L=sqrt(h*h+p.y*p.y); float t=atan(p.z,X)*.15915494f; float x=X*.1125f; float r=h*.1125f; float l=L*.1125f; float y=abs(p.y)*.1125f; float d=900.f-l;
        float a=t*24.f; float side=abs(a-floor(a)-.5f)*max(r,1.f)*.26179939f; d=min(d,max(876.f-l,(side-7.f)*.99f)); d=min(d,max(884.f-l,abs(every(p.y*.1125f-60.f,120.f))-5.f));
        d=min(d,l-150.f);
        float wide=46.f+max(y-170.f,0.f)*max(y-170.f,0.f)*.00022f; d=min(d,max(r-wide,150.f-y)*.92f); d=min(d,max((r-wide-16.f)*.94f,abs(every(y-40.f,90.f))-6.f)); d=y<190.f?min(d,max(max(r-wide,150.f-y),130.f-l)*.92f):d;
        a=t*12.f; side=abs(a-floor(a)-.5f)*max(r,1.f)*.52359878f; d=min(d,max(abs(l-226.f)-5.f,(side-4.f)*.966f));                  // the cage
        float low=abs(p.y*.1125f+90.f); d=min(d,max(abs(r-330.f)-13.f,low-9.f)); d=min(d,max(abs(r-330.f)-15.f,abs(low-5.f)-1.2f));                          // the ring, and its eight arms to the wall, eight hundred metres under the gate
        a=t*8.f; side=abs(a-floor(a)-.5f)*max(r,1.f)*.78539816f; d=min(d,max(max((side-7.f)*.93f,low-6.f),max(330.f-r,-1.f)));
        d=min(d,max(max((side-3.f)*.93f,low-3.f),max(206.f-r,r-330.f)));
        d=d*8.8888889f;
        if (L>7600.f) { d=min(d,max(7991.f-L,abs(every(p.y-32.f,64.f))-2.2f)); d=min(d,max(7996.f-L,abs(every(p.y-16.f,16.f))-.6f)); a=t*480.f; side=abs(a-floor(a)-.5f)*h*.01308997f; d=min(d,max(7986.f-L,side-3.f)); } else d=min(d,7985.f-L);      // the terraces are asked for near the wall only, the gate near the gate
        // The gate.
        if (p.x<420.f) {
            float z=abs(p.z); d=min(d,block(p,-20.f,30.f,-46.f,34.f,-30.f,30.f)); d=min(d,block(p,-20.f,24.f,-90.f,62.f,-17.f,17.f)); d=min(d,max(max(p.x-32.f,abs(every(z-3.f,9.f))-1.1f),max(z-31.f,abs(p.y+6.f)-38.f)));
            d=min(d,max(max(p.x-31.f,abs(every(p.y+2.4f,7.f))-.45f),max(z-31.f,abs(p.y+6.f)-41.f)));
            d=min(d,max(max(p.x-33.4f,abs(sqrt((p.y-4.f)*(p.y-4.f)+z*z)-10.6f)-1.f),-1.f-p.x)); }
        else d=min(d,p.x-60.f);
        d=max(d,p.x<34.f?tunnel(p,p.x):-1e3f);
        if (p.x<420.f) {
            float z=abs(p.z); float c=max(p.x-52.f,max((p.x+z)*.7071f-46.f,z-20.f)); d=min(d,max(max(c,29.f-p.x),abs(p.y+.7f)-.7f)); d=min(d,max(max(c+3.f,29.f-p.x),abs(p.y+2.4f)-1.1f)); d=min(d,max(max(z-2.2f,p.x-49.f),max(29.f-p.x,abs(p.y+4.f)-3.f+(p.x-29.f)*.1f)*.95f));
            float rim=abs(c+.35f); float w=34.f-p.x; d=min(d,max(max(rim-.055f,w),min(abs(p.y-1.08f)-.05f,abs(p.y-.6f)-.025f))); d=min(d,max(max(rim-.05f,w),max(abs(p.y-.5f)-.6f,min(abs(every(p.z,2.f))-.05f,abs(every(p.x,2.f))-.05f))));
            d=min(d,block(vec3(p.x,p.y,z),44.6f,46.f,-.1f,1.15f,8.6f,11.4f)); d=min(d,block(vec3(p.x,p.y,z),36.f,38.4f,-.1f,2.3f,14.f,17.f)); }
        if (p.x<30.f && p.x>10.f && p.z>4.f) { vec3 q=vec3(10.95f-p.z,p.y,p.x-20.f); d=min(max(max(d,min(min(1.2f-abs(q.z),min(p.y,2.5f-p.y)),min(q.x-2.f,4.6f-q.x))),cabin(q)),leaves(q)); }      // the lift
        return d; }
    float room(vec3 p) {
        if (dPlan.x>1.5f) return reactor(p);
        if (dPlan.x>.5f) return tunnel(p,p.x);
        return min(tunnel(p,p.x-264.f),p.x-257.f); }
)
} // namespace genesis::world::deck

namespace genesis::world {
inline constexpr const char* kCoreLook=R"(
// In the shaft and not in the hall.
bool inHall(vec3 p){ return dPlan.x>1.5&&!(p.x<33.9&&length(p.yz-vec2(4.,0.))<9.6); }
// Lights of rooms behind a wall: w in metres, size of a cell, how many are lit; far away they melt into one glow.
vec3 rooms(vec2 w,vec2 size,vec2 lit,float px,int seed,float many){ vec2 c=w/size, i=floor(c), f=(c-i-.5)*size; float h=dLuck(int(i.x),int(i.y),seed), k=dLuck(int(i.x)/5,int(i.y)/3,seed+7); return h*.6+k*.4>1.-many?mix(WARM,COOL,step(.5,fract(h*37.)))*mark(max(abs(f.x)-lit.x,abs(f.y)-lit.y)+min(lit.x,lit.y),min(lit.x,lit.y),px)*(.6+.8*fract(h*91.)):vec3(0.); }
Look wallAt(vec3 p,vec3 n,float px){
  Look m; m.shine=vec3(0.); m.gloss=0.; m.bend=vec2(0.); m.sheen=.05; m.sharp=22.; vec3 a=abs(n); bool floor_=n.y>.8, wall=a.y<.6;
  if(dPlan.x>1.5&&p.x<30.&&p.z>7.6&&lift(vec3(10.95-p.z,p.y,p.x-20.),vec3(-n.z,n.y,n.x),px,m)) return m;
  if(inHall(p)){                                                                    // ---- the hall of the reactor
    vec3 c=vec3(p.x-8000.,p.yz); float L=length(c), h=length(c.xz), t=atan(c.z,c.x)*.15915494; m.sheen=.14; m.sharp=30.;
    if(L<1352.){ float b=asin(clamp(c.y/L,-1.,1.)); vec2 u=vec2(t*96.,b*30.), f=abs(fract(u)-.5); float g=smoothstep(.48,.40,f.x)*smoothstep(.48,.41,f.y), pulse=.86+.14*sin(dSize.z*1.1+b*9.)+.08*sin(dSize.z*2.3+t*31.); float boil=haze2(vec2(t*96.+dSize.z*.2,b*22.-dSize.z*.35),67)*.55+haze2(vec2(t*384.-dSize.z*.5,b*88.+dSize.z*.3),68)*.45; m.color=vec3(.02); m.shine=mix(CORE,vec3(1.),smoothstep(.45,.8,boil)*.7)*(.05+g*(.45+1.5*boil*boil))*pulse*3.*(.45+.55*smoothstep(1.4,.2,abs(b))); return m; }
    vec2 w=vec2(L>7600.?t*50265.48:t*6.2831853*max(h,300.),p.y); vec2 k=plates(w,vec2(212.,142.),px,41), k2=plates(w+5.,vec2(26.18,16.),px,43), k3=plates(w,vec2(6.545,4.),px,44); m.color=vec3(.135,.145,.158)*(1.+k.x*.7+k2.x*.3+k3.x*.2)*(1.-.5*max(k.y,max(k2.y,k3.y)*.8));
    if(p.x<60.&&abs(p.z)<31.5&&abs(p.y+14.)<77.){                                    // the gate and its balcony
      vec2 q=floor_?p.xz:a.x>.5?p.zy:p.xy; vec2 g=plates(q,vec2(3.,1.75),px,46); m.color=vec3(.19,.198,.205)*(1.+.45*g.x)*(1.-.6*g.y); if(!floor_) later(q,vec2(3.,1.75),58,.8); m.sheen=.25;
      if(floor_&&p.y>-.02&&p.y<.1&&p.x>28.){ m.color=vec3(.045); m.gloss=.42; vec2 e=vec2(abs(every(p.x,2.)),abs(every(p.z,2.))); m.color*=1.-.5*mark(min(e.x,e.y),.012,px); float z=abs(p.z), o=max(p.x-52.,max((p.x+z)*.7071-46.,z-20.)); m.shine=COOL*mark(abs(o+.75),.035,px)*1.5; return m; }
      if(p.y>.02&&p.y<1.2&&p.x>44.&&abs(p.z)>8.&&abs(p.z)<11.8&&p.x<46.2){ vec2 e=q*9., i=floor(e), f=abs(e-i-.5); float r=dLuck(int(i.x),int(i.y),47); m.color=vec3(.12); if(r>.55&&(floor_||n.x<-.5)) m.shine=(r>.93?vec3(1.,.2,.1):r>.78?WARM:COOL)*mark((max(f.x,f.y)-.33)/9.,.01,px)*1.3; return m; }
      if(p.y>-.1&&p.y<1.2&&p.x>33.&&wall){ m.color=vec3(.42); return m; }
      if(wall&&p.x>-1.&&p.y<0.&&p.x>33.){ m.shine=COOL*mark(abs(p.y+.7)-.08,.02,px)*1.6; return m; }
      if(a.x>.5) m.shine=rooms(q-vec2(3.,.9),vec2(1.5,3.5),vec2(.42,.62),px,48,.52)*1.3; if(length(p.yz-vec2(4.,0.))<11.7&&p.x>32.) m.shine=COOL*mark(abs(length(p.yz-vec2(4.,0.))-10.6),.07,px)*2.2; return m; }
    if(L>7700.){ if(wall||L>7980.){ m.shine=rooms(w,vec2(6.545,4.),vec2(1.7,.55),px,45,.34)*1.7; float d=L-7790.; m.shine+=rooms(w,vec2(106.,71.),vec2(22.,3.),px,49,.42)*.9; float far=smoothstep(3.,14.,px); if(far>0.) m.shine+=(rooms(w,vec2(420.,284.),vec2(150.,9.),px,51,.40)*1.5+rooms(w+90.,vec2(150.,190.),vec2(14.,14.),px,52,.30)*1.8)*far; } else m.shine=vec3(0.); if(abs(every(p.y*.1125-60.,120.))<5.2&&wall&&L<7990.) m.shine+=COOL*mark(abs(abs(every(p.y*.1125-60.,120.))-2.6)*8.9,4.,px)*.9; return m; }
    float y=abs(p.y)*.1125; if(h<2810.&&y>150.){ float e=abs(every(y-40.,90.)); m.shine=CORE*mark(abs(e-7.2)*8.9,6.,px)*1.8; float s=abs(every(t*24.,1.)); m.shine+=CORE*mark(s*h*.26,5.,px)*step(12.,e)*.9; }
    if(wall) m.shine+=rooms(w,vec2(7.,5.),vec2(2.,.7),px,50,.30)*1.4;
    y=abs(p.y*.1125+90.); if(y<9.5&&wall){ vec2 f=vec2(every(w.x,80.),abs(y-1.)*8.9); m.shine+=WARM*mark(max(abs(f.x)-20.,f.y-1.5),2.,px)*1.4; }
    return m; }
  {                                                                     // ---- the tunnel
    float e=dPlan.x>1.5?p.x:dPlan.x>.5?p.x:p.x-264., f=abs(every(e,24.)), r=length(vec2(p.y-4.,p.z)), g=atan(p.y-4.,abs(p.z)), rush=dEye.w; vec2 k=plates(vec2(e,g*9.),vec2(6.,3.),px,21); k*=1.-rush;
    m.color=vec3(.24,.25,.265)*(1.+k.x*.8)*(1.-.6*k.y); m.sheen=.12; if(p.y<.06&&floor_){ m.bend=vec2(0.); m.color=vec3(.055)*(1.+k.x*.4); m.gloss=.35; }
    float ring=mark(max(f-.35,abs(r-8.1)-.25),.12,px)*step(.7,-dot(n,vec3(0.,p.y-4.,p.z)/max(r,.01))); m.shine=COOL*mix(ring*2.6,.12,rush);
    float line=mark(abs(g-.30)*9.,.09,px)*step(8.6,r); m.shine+=COOL*line*2.2*mix(step(abs(every(e,4.)),1.55),.78,rush); return m; }
  return m; }
// With the wear of years on it.
Look lookAt(vec3 p,vec3 n,float px){ gOn=vec2(1e9); gMuch=0.; Look m=wallAt(p,n,px); bool in_=dPlan.x>1.5&&p.x>60.; finish(m,p,n,px,p.y,311,1.,in_?.009:.6); return m; }
// Light of the lamps on a wall. s: whether shadows are asked for.
vec3 lightAt(vec3 p,vec3 n,bool s){
  float a=s?open(p,n):.8; vec3 q=p+n*(.03+gNear);
  if(dPlan.x>1.5&&p.z>7.9&&abs(p.x-20.)<3.&&p.y<3.&&p.z<14.) return liftLight(vec3(10.95-p.z,p.y,p.x-20.),vec3(-n.z,n.y,n.x));
  if(inHall(p)){ vec3 c=vec3(p.x-8000.,p.yz); float d=length(c); vec3 v=-c/d; float sh=s&&d>1360.?shade(q+n*(p.x<60.?.2:2.),v,min(d-1362.,420.),5.):1., near=2009./max(d,1333.); gTo=v; gLit=CORE*2.*sh*max(near,.42);
    vec3 L=CORE*(1.9*max(dot(n,v),0.)*sh*(.045+1.05*near*near)+.012*a)+COOL*.03*a*(.6+.4*n.y); if(p.x<70.&&p.x>28.&&abs(p.z)<32.){ vec3 u=vec3(35.5,8.5,(p.z<0.?-1.:1.)*7.)-p; float r=dot(u,u); L+=COOL*1.1*max(dot(n,u/sqrt(r)),0.)*60./(r+60.)*a; } return L; }
  { float e=dPlan.x>1.5?p.x:dPlan.x>.5?p.x:p.x-264.; float x=every(e,24.); vec3 v=vec3(-x,4.-p.y,-p.z); float d=length(v); gTo=v/max(d,.1); gLit=COOL*2./(1.+x*x*.1)*(1.-dEye.w); return COOL*a*mix(.09+3.5/(1.+x*x*.22)*max(.25+.75*dot(n,v/max(d,.1)),0.)*.34,.55,dEye.w); }
  }
vec3 along(vec3 p,vec3 n){ vec3 a=abs(n); return dPlan.x>1.5&&p.x>60.?normalize(vec3(-p.z,0.,p.x-8000.)+1e-4):a.x>a.y&&a.x>a.z?vec3(0.,0.,1.):vec3(1.,0.,0.); }
// The haze: its colour, and how far one sees in it.
vec4 air(vec3 e){ return dPlan.x>1.5?vec4(CORE*.020,mix(420.,17000.,smoothstep(-160.,20.,e.x))):vec4(COOL*.10,420.); }
vec3 rays(vec3 e,vec3 d,float t){ if(dPlan.x<1.5) return vec3(0.); vec3 o=vec3(8000.,0.,0.)-e; float b=dot(o,d), m=length(d*max(b,0.)-o); return CORE*(.25*exp(-max(m-1333.,0.)/420.)+.09*exp(-max(m-1333.,0.)/1700.))*step(0.,b)*smoothstep(-200.,400.,t-b+1333.); }
)";
} // namespace genesis::world
