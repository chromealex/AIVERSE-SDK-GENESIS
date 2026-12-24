#pragma once
// Level 7 of the Death Star: the hall of the reactor in the middle of the station and the last piece of the shaft that leads there from the exhaust port.
// dPlan.x: 0 counts x from the mouth of the port, 1 from a frame of the shaft far from both ends, 2 from the middle of the station.
#include "DeckField.h"

namespace genesis::world::deck {
GENESIS_LEVEL(Core,kCoreGlsl,
    // The tunnel; q: metres from a frame.
    float tunnel(vec3 p, float q) {
        float y=p.y-4.f; float r=sqrt(y*y+p.z*p.z); float d=min(9.f-r,p.y); d=min(d,max(abs(every(q,24.f))-.7f,8.1f-r));
        float z=abs(p.z); float u=z-7.4f; float v=p.y-1.3f; d=min(d,sqrt(u*u+v*v)-.45f); u=z-6.2f; v=p.y-9.4f; d=min(d,sqrt(u*u+v*v)-.55f); return min(d,max(z-.6f,p.y-.35f)); }
    float reactor(vec3 p) {
        float r=sqrt(p.x*p.x+p.z*p.z); float l=sqrt(r*r+p.y*p.y); float y=abs(p.y); float t=atan(p.z,p.x)*.15915494f; float d=900.f-l;
        float a=t*24.f; float side=abs(a-floor(a)-.5f)*max(r,1.f)*.26179939f; d=min(d,max(876.f-l,side-7.f)); d=min(d,max(884.f-l,abs(every(p.y-60.f,120.f))-5.f));
        d=min(d,l-150.f);
        float wide=46.f+max(y-170.f,0.f)*max(y-170.f,0.f)*.00022f; d=min(d,max(r-wide,150.f-y)*.92f); d=min(d,max(r-wide-16.f,abs(every(y-40.f,90.f))-6.f)); d=y<190.f?min(d,max(max(r-wide,150.f-y),max(l-1e4f,130.f-l))*.92f):d;
        a=t*12.f; side=abs(a-floor(a)-.5f)*max(r,1.f)*.52359878f; d=min(d,max(abs(l-226.f)-5.f,side-4.f));                  // the cage
        d=min(d,max(abs(r-330.f)-13.f,y-9.f));                                                                          // the ring, and its eight arms to the wall
        a=t*8.f; side=abs(a-floor(a)-.5f)*max(r,1.f)*.78539816f; d=min(d,max(max(side-7.f,y-6.f),max(330.f-r,-1.f)));
        d=min(d,max(max(side-3.f,y-3.f),max(226.f-r,r-330.f)));
        d=max(d,p.x<-840.f?tunnel(p,p.x+900.f):-1e3f);
        d=min(d,block(p,-905.f,-862.f,-1.f,0.f,-8.f,8.f));
        if (p.x<-870.f && p.x>-890.f && p.z>4.f) { vec3 q=vec3(10.95f-p.z,p.y,p.x+880.f); d=min(max(max(d,min(min(1.2f-abs(q.z),min(p.y,2.5f-p.y)),min(q.x-2.f,4.6f-q.x))),cabin(q)),leaves(q)); }      // the lift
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
bool inTunnel(vec3 p){ return dPlan.x>.5||p.x>250.; }
Look lookAt(vec3 p,vec3 n,float px){
  Look m; m.shine=vec3(0.); m.gloss=0.; m.bend=vec2(0.); m.sheen=.05; m.sharp=22.; vec3 a=abs(n); vec2 q=flat_(p,n); bool floor_=n.y>.8, wall=a.y<.6;
  if(dPlan.x>1.5&&p.x<-870.&&p.z>7.6&&lift(vec3(10.95-p.z,p.y,p.x+880.),vec3(-n.z,n.y,n.x),px,m)) return m;
  if(dPlan.x>1.5&&!(p.x<-866.&&length(p.yz-vec2(4.,0.))<9.6)){                // ---- the hall of the reactor
    float l=length(p), t=atan(p.z,p.x)*.15915494; vec2 w=vec2(t*6.2831853*max(length(p.xz),30.),p.y); vec2 k=plates(w,vec2(24.,16.),px,41), k2=plates(w+5.,vec2(6.,4.),px,43); m.color=vec3(.30,.315,.33)*(1.+k.x*.7+k2.x*.35)*(1.-.6*max(k.y,k2.y*.6)); if(l>152.){ dress(m,w,vec2(24.,16.),px,61,1.); dress(m,w+3.,vec2(6.,4.),px,63,.8); m.color*=1.+.45*worn(w*.12,px*.12,65); m.sheen=.12; }
    if(l<152.){ float b=asin(clamp(p.y/l,-1.,1.)); vec2 c=vec2(t*48.,b*14.), f=abs(fract(c)-.5); float g=smoothstep(.47,.36,f.x)*smoothstep(.47,.38,f.y), pulse=.86+.14*sin(dSize.z*1.7+b*9.)+.10*sin(dSize.z*3.1+t*31.); float boil=haze2(vec2(t*96.+dSize.z*.35,b*22.-dSize.z*.6),67)*.6+haze2(vec2(t*288.-dSize.z*.8,b*60.+dSize.z*.5),68)*.4; m.color=vec3(.02); m.shine=mix(CORE,vec3(1.),smoothstep(.45,.8,boil)*.7)*(.05+g*(.45+1.5*boil*boil))*pulse*3.*(.45+.55*smoothstep(1.4,.2,abs(b))); return m; }
    if(l>860.){ vec2 c=vec2(t*24.*18.,p.y/12.), i=floor(c), f=(c-i-.5)*vec2(13.,12.); float h=dLuck(int(i.x),int(i.y),45); if(h>.55) m.shine=mix(WARM,COOL,step(.8,h))*mark(max(abs(f.x)-2.2*h,abs(f.y)-.5),.4,px)*1.5; m.color*=.8; }
    else if(length(p.xz)<330.-14.&&abs(p.y)>150.){ float e=abs(every(abs(p.y)-40.,90.)); m.shine=CORE*mark(abs(e-7.2),.8,px)*1.8; float s=abs(every(t*24.,1.)); m.shine+=CORE*mark(s*length(p.xz)*.26,.7,px)*step(12.,e)*.9; }
    else if(abs(p.y)<9.5&&wall){ vec2 f=vec2(every(w.x,9.),abs(p.y)-1.); m.shine=WARM*mark(max(abs(f.x)-2.2,abs(f.y)),.35,px)*1.4; }
    if(floor_&&p.x<-855.){ m.color=vec3(.10); m.gloss=.25; }
    return m; }
  if(inTunnel(p)){                                                                     // ---- the tunnel
    float e=dPlan.x>1.5?p.x+900.:dPlan.x>.5?p.x:p.x-264., f=abs(every(e,24.)), r=length(vec2(p.y-4.,p.z)), g=atan(p.y-4.,abs(p.z)), rush=dEye.w; vec2 k=plates(vec2(e,g*9.),vec2(6.,3.),px,21); k*=1.-rush;
    m.color=vec3(.24,.25,.265)*(1.+k.x*.8)*(1.-.6*k.y); if(rush<.5){ dress(m,vec2(e,g*9.),vec2(3.,1.5),px,71,1.-rush); m.color*=1.+.5*worn(vec2(e,g*9.),px,72)*(1.-rush); } m.sheen=.12; if(p.y<.06&&floor_){ m.bend=vec2(0.); m.color=vec3(.055)*(1.+k.x*.4)*(1.+.8*worn(p.xz,px,73)); m.gloss=.35; }
    float ring=mark(max(f-.35,abs(r-8.1)-.25),.12,px)*step(.7,-dot(n,vec3(0.,p.y-4.,p.z)/max(r,.01))); m.shine=COOL*mix(ring*2.6,.12,rush);
    float line=mark(abs(g-.30)*9.,.09,px)*step(8.6,r); m.shine+=COOL*line*2.2*mix(step(abs(every(e,4.)),1.55),.78,rush); return m; }
  return m; }
// Light of the lamps on a wall. s: whether shadows are asked for.
vec3 lightAt(vec3 p,vec3 n,bool s){
  float a=s?open(p,n):.8; vec3 q=p+n*(.03+gNear);
  if(dPlan.x>1.5&&p.z>7.9&&abs(p.x+880.)<3.&&p.y<3.) return liftLight(vec3(10.95-p.z,p.y,p.x+880.),vec3(-n.z,n.y,n.x));
  if(dPlan.x>1.5&&p.x>-868.){ float d=length(p); vec3 v=-p/d; float sh=s&&d>152.?shade(q+n*.6,v,d-153.,6.):1.; float near=226./max(d,150.); gTo=v; gLit=CORE*2.*sh*near; return CORE*(1.9*max(dot(n,v),0.)*sh*(.09+1.05*near*near)+.05*a)+COOL*.03*a*(.6+.4*n.y); }
  if(inTunnel(p)){ float e=dPlan.x>1.5?p.x+900.:dPlan.x>.5?p.x:p.x-264.; float x=every(e,24.); vec3 v=vec3(-x,4.-p.y,-p.z); float d=length(v); gTo=v/max(d,.1); gLit=COOL*2./(1.+x*x*.1)*(1.-dEye.w); return COOL*a*mix(.09+3.5/(1.+x*x*.22)*max(.25+.75*dot(n,v/max(d,.1)),0.)*.34,.55,dEye.w); }
  return vec3(0.); }
vec3 along(vec3 p,vec3 n){ vec3 a=abs(n); return dPlan.x>1.5?normalize(vec3(-p.z,0.,p.x)+1e-4):a.x>a.y&&a.x>a.z?vec3(0.,0.,1.):vec3(1.,0.,0.); }
// The haze: its colour, and how far one sees in it.
vec4 air(vec3 e){ return dPlan.x>1.5?vec4(CORE*.07,4200.):vec4(COOL*.10,420.); }
vec3 rays(vec3 e,vec3 d,float t){ if(dPlan.x<1.5) return vec3(0.); float b=dot(-e,d), m=length(e+d*max(b,0.)); return CORE*.55*exp(-max(m-150.,0.)/60.)*step(0.,b)*smoothstep(-20.,40.,t-b+150.)*.45; }
)";
} // namespace genesis::world
