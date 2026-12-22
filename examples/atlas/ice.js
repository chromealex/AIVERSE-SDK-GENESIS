/* GENESIS ice: sea ice, icebergs, glaciers and the crusts of icy moons, from orbit down to two centimetres.
 *
 * A layer of orbit.js (the contract stands at LAYERS there); the moons, Mars and frozen exoplanets use the same file.
 * It has no picture and no zoom level of its own: every floe, crack and grain belongs to a wavelength and to a cell of
 * the planet's lattice, so coming closer only adds. How much of what a planet has is worked out from its globe.json (of).
 *
 *   seaIce    floes with cliffs, leads, young grey ice, ridges, ponds of meltwater, icebergs
 *   landIce   crevasses, icefalls, bands of flow, blue ice; polygons where it never thaws
 *   crustIce  double ridges, rafts of broken plates and blocks of an icy moon
 *   iceSkin   what covers all of them: drifts, sastrugi, crust, grains
 *
 * The heights of the ice are programs of their own, built only for a world that has ice and used for the tiles where it
 * lies (form below); `height` itself knows nothing of them.
 *
 * A sea pixel under ice hands its numbers to the colour stage in the channels of the land: see height.end.
 *
 * Sizes are those of the Earth: floes from 10 km to a metre in falling numbers (Rothrock & Thorndike 1984), 0.1-0.6 m
 * of ice above the water, ridges of 1-3 m, tabular bergs of 15-45 m. Where they lie is drawn; how much ice there is
 * comes from the map.
 */
(function () {
"use strict";
const CELLS = `
uniform vec4 uIce;   // sea ice, flow of glaciers, icy crust, cracks of the cold
float iceN(int k,vec3 P,uint s){ float lam=L0/exp2(float(k)), w=smoothstep(2.,4.,lam/uTexel); return w<=0.?0.:noised(uCell[k],uFrac[k]+rot(k)*P/lam,uSeed+s).x*w; }
vec3 iceX(int k,vec3 P){ return uFrac[k]+rot(k)*P*(exp2(float(k))/L0); }
// The cell of a place. x: way to its border along the ground, y: way to the nearest cell of the living (hash below keep), z: its hash, w: hash of the border.
// The cells are flat: seen along the axis of the lattice nearest to the zenith, nine to look at instead of 27. Where that axis changes runs a wavy border like any other, once or twice around the planet.
// The border of the two nearest cells is the same seen from both sides. iceFork: 0 where a third is as near as the second; what differs from border to border has to end there, or it stands as a wall.
float iceFork=1.;
float iceAxis(vec3 m,out int ax){ ax=m.x>=m.y&&m.x>=m.z?0:m.y>=m.z?1:2; return (ax==0?m.x-max(m.y,m.z):ax==1?m.y-max(m.z,m.x):m.z-max(m.x,m.y))*uR*.707; }
vec4 iceCell(int k,vec3 P,vec3 up,uint s,float keep,float round_){
  vec3 F=iceX(k,P), t=rot(k)*up; float lam=L0/exp2(float(k)); int ax; float seam=iceAxis(abs(t),ax); if(seam<lam*.8) seam=iceAxis(abs(t)+noised(uCell[k],F,s+77u).yzw*.1*lam/uR,ax);
  ivec3 u=uCell[k]; vec2 f=ax==0?F.yz:ax==1?F.zx:F.xy, n=ax==0?t.yz:ax==1?t.zx:t.xy, fl=floor(f), w=f-fl, rb=vec2(9); ivec2 i=(ax==0?u.yz:ax==1?u.zx:u.xy)+ivec2(fl), ob=ivec2(0); uint ib=0u, iq=0u; float best=9., d1=9., d2=9., near=9., next=9.;
  for(int y=-1;y<2;y++) for(int x=-1;x<2;x++){ ivec2 o=ivec2(x,y); uint q=hsh(ivec3(i+o,ax),s); vec2 c=vec2(o)+.5-w+(h3(q).xy-.5)*.72; float d=dot(c,c); if(d<best){ best=d; rb=c; ob=o; ib=q; } }
  int R=uIce.z>0.?2:1;   // the wide ridges of a crust need every neighbour, also two cells away
  for(int y=-R;y<=R;y++) for(int x=-R;x<=R;x++){ if(x==0&&y==0) continue; ivec2 o=ob+ivec2(x,y); uint q=hsh(ivec3(i+o,ax),s); vec2 c=vec2(o)+.5-w+(h3(q).xy-.5)*.72, e=c-rb; e/=length(e);
    float a=dot(e,n), d=dot(c+rb,e)*.5/sqrt(max(1.-a*a,.08)), d0=dot(c,c); if(d0<near){ next=near; near=d0; iq=q; } else next=min(next,d0);
    float m=clamp(.5+.5*(d-d1)/round_,0.,1.); d1=mix(d,d1,m)-round_*m*(1.-m); if(h1(q)<keep) d2=min(d2,d); }
  seam=max(seam-1.,0.)/lam; iceFork=smoothstep(0.,.09,next-near)*smoothstep(0.,.25,seam); return vec4(max(min(d1,seam),0.),min(d2,seam),seam>0.?h1(ib):.5,h1(ib+iq)); }   // one metre of the seam is blank: a direction in 32 bits is no finer
// Broken slabs lying across each other. x: height in cells, y: which one.
vec2 iceSlabs(int k,vec3 P,vec3 up,uint s,float keep){
  vec3 f=iceX(k,P)-.5, n=normalize(rot(k)*up), fl=floor(f), w=f-fl; ivec3 i=uCell[k]+ivec3(fl); vec2 best=vec2(0);
  for(int j=0;j<8;j++){ ivec3 o=ivec3(j&1,(j>>1)&1,j>>2); uint q=hsh(i+o,s); float a=h1(q); if(a>keep) continue; vec3 r=h3(q), c=vec3(o)+(r-.5)*.6-w; float off=dot(c,n); if(abs(off)>.45) continue; c-=n*off;
    vec3 e=vec3(r.y-.5,r.z-.5,r.x-.5); e=normalize(e-n*dot(e,n)+vec3(1e-4,2e-4,0)); vec2 p=vec2(dot(c,e),dot(c,cross(n,e))); float t=fract(a*71.3), u=fract(a*31.7);
    p.x+=p.y*(t-.5)*.5; vec2 b=abs(p)-vec2(.24+.20*t,.15+.17*u); float d=max(max(b.x,b.y),(abs(p.x)+abs(p.y)-.46-.1*u)*.75); if(d>=0.) continue;
    float h=(.10+.20*r.x+p.x*(.25+.7*r.y)+p.y*(r.z-.5)*.5)*smoothstep(.45,.33,abs(off)); h=max(h,.02)*smoothstep(0.,-.022,d)*smoothstep(0.,.10*keep+.004,keep-a); if(h>best.x) best=vec2(h,fract(a*17.9)); }
  return best; }
`;
const HEIGHT = `
uniform vec4 uIce; uniform int uIceN;   // uIceN is always 1
#ifdef ICE
` + CELLS.replace(/uniform vec4 uIce;.*\n/, "") + `
struct Ice { float cover,up,bare,glow,thin,cav,tint; };   // share of ice, metres above the ground or the sea, bare blue ice, ice under water, new grey ice, light, which piece
float iceFoot=1e6, iceCalm=0.;   // metres to the nearest ice; how far ice stills the waves
float iceSeen(float size){ return smoothstep(.35,1.6,size/uTexel); }        // a thing narrower than a texel fades out of the ground
float iceLine(float d,float w){ float q=max(w,uTexel*.8); return exp(-d*d/(q*q))*min(1.,w/q); }
vec3 iceWarp(vec3 P){ vec3 w=vec3(0); for(int k=3;k<19;k+=3){ float lam=L0/exp2(float(k)), a=smoothstep(6.,14.,lam/uTexel); if(a<=0.) break; w+=transpose(rot(k))*noised(uCell[k],iceX(k,P),uSeed+901u+uint(k)).yzw*lam*(k<13?.040:.026)*a; } return w; }
// The skin of old ice and snow: drifts along the wind, sastrugi, crust, grains.
void iceSkin(vec3 P,vec3 n,vec3 wind,float deep,inout Ice o){
  vec3 side=normalize(cross(n,wind)+n*1e-5); float a=iceN(8,P,921u)+.6*iceN(10,P,922u)+.45*iceN(12,P,923u), bare=smoothstep(.10,.42,a-deep+.15*iceN(14,P,924u)); o.bare=max(o.bare,bare); float snow=1.-bare*.85, on=smoothstep(-.25,.35,iceN(10,P,941u)+.6*iceN(13,P,942u)+.1);
  for(int k=11;k<18;k+=(k<13?2:1)){ float lam=L0/exp2(float(k)), w=smoothstep(2.4,5.,lam/uTexel); if(w<=0.) break; vec3 r=rot(k)*side; vec2 st=stripes(uCell[k],iceX(k,P),r,k<13?.9:1.25,uSeed+930u+uint(k)); float c=st.x*.5+.5;
    c=mix(c*c,smoothstep(.15,.95,c)*(.75+.5*st.y*.5),.5); float am=lam*(k<13?.011:.020)*w*snow*mix(.25,1.,on); o.up+=am*(c-.3); o.cav+=(c-.45)*.30*w*snow*on; }
  for(int k=15;k<25;k++){ float lam=L0/exp2(float(k)), w=smoothstep(2.,4.,lam/uTexel); if(w<=0.) break; float v=noised(uCell[k],iceX(k,P),uSeed+951u+uint(k)).x; o.up+=v*lam*(k<21?.022:.10)*w*mix(1.,.16,bare); o.cav+=v*.18*w*snow; }
}
#ifdef ICE_SEA
// A pressure ridge at d metres from its line: a low swell of snow with a wall of slabs on it.
void iceRidge(vec3 P,vec3 n,float d,float high,float wide,float on,inout Ice o){
  if(on<=0.||d>wide*4.) return; float seen=iceSeen(wide*1.4); if(seen<=0.) return; float body=exp(-d*d/(wide*wide)), swell=max(exp(-d/(wide*1.7))-.096,0.); o.up+=high*on*seen*(body*.42+swell*.18); o.bare*=1.-swell*on; o.cav+=body*on*.22*seen;
  float heap=on*exp(-d*d/(wide*wide*1.7)); for(int k=13;k<17;k++){ float lam=L0/exp2(float(k)), w=smoothstep(2.5,6.,lam/uTexel); if(w<=0.) break; vec2 q=iceSlabs(k,P,n,uSeed+961u+uint(k),heap*(k<14?.62:.9)); if(q.x>0.){ o.up+=q.x*lam*w*min(1.,high*.55); o.tint=mix(o.tint,q.y,w); o.cav+=(q.y-.35)*.5*w; o.bare=max(o.bare,step(.66,q.y)*.75*w); } else o.cav-=heap*.16*w; }
}
// An iceberg in some of the cells: a slab of shelf ice with cliffs, or a weathered peak.
void iceBerg(int k,vec3 P,vec3 W,vec3 up,vec3 wind,float keep,float afloat,inout Ice o,inout float wet){
  float lam=L0/exp2(float(k)); if(iceSeen(lam*.10)<=0.) return; vec3 f=iceX(k,P)-.5, n=normalize(rot(k)*up), fl=floor(f), w=f-fl; ivec3 i=uCell[k]+ivec3(fl);
  for(int j=0;j<8;j++){ ivec3 c0=ivec3(j&1,(j>>1)&1,j>>2); uint q=hsh(i+c0,uSeed+971u); float a=h1(q); if(a>keep) continue; vec3 r=h3(q), c=vec3(c0)+(r-.5)*.5-w; float off=dot(c,n); if(abs(off)>.4) continue; c-=n*off; float id=fract(a/keep*.999), rad=mix(.07,.24,id*id)*smoothstep(.4,.3,abs(off))*afloat; if(rad<.001) continue;
    vec3 e=vec3(r.y-.5,r.z-.5,r.x-.5); e=normalize(e-n*dot(e,n)+vec3(1e-4,2e-4,0)); vec2 p=-vec2(dot(c,e)*mix(1.,.55,r.y),dot(c,cross(n,e))); if(dot(p,p)*.45>(rad+.05)*(rad+.05)) continue; float g=0.; for(int m=0;m<7;m++){ float v=fract(id*(91.7+37.3*float(m))+r.x), t=(float(m)+.7*(v-.5))*.8976; g=max(g,dot(p,vec2(cos(t),sin(t)))/(.74+.34*fract(v*7.3))); }
    float d=(rad-g)*lam, seen=iceSeen(rad*lam*.8); if(d<-lam*.05) continue; if(d<0.) iceFoot=min(iceFoot,-d/max(1.+d/(lam*.05),1e-5)); wet=max(wet,exp(min(d,0.)/(rad*lam*.10+3.))*seen); float m=smoothstep(-.6,.6,d/uTexel)*seen; if(m<=.01) continue;
    float R=rad*lam, high=clamp(R*.16,3.,42.)*(.7+.6*r.z)*smoothstep(0.,.06,rad), top; bool flat_=id>.45; float rough=iceN(8,P,981u)*3.+iceN(10,P,982u)*2.+iceN(11,P,983u)*1.4;
    if(flat_) top=high*(smoothstep(0.,high*.16+uTexel,d+rough*.3*smoothstep(0.,2.,d)))+(rough+p.x/rad*4.)*.35*min(1.,high/20.); else { float s=clamp(d/R,0.,1.), spine=1.-abs(p.y/rad+.25*sin(p.x/rad*4.+id*30.)); top=high*1.5*(.10+pow(s,.55)*spine*(.75+.5*r.y))+abs(rough)*high*.10; top*=smoothstep(0.,high*.12+.3+uTexel,d); }
    top=max(top,.6*smoothstep(0.,.6,d)); float crack=0.; { vec4 v=iceCell(k<6?10:11,P+W*1.5,up,uSeed+985u,1.,.02); float l=L0/exp2(k<6?10.:11.); crack=iceLine(v.x*l,.35)*step(.70,v.w)*iceFork; }
    Ice b=Ice(1.,top,flat_?0.:.55,0.,0.,-crack*.8,id); iceSkin(P,up,wind,flat_?.12:-.05,b); b.up-=crack*min(2.5,top*.4); o.up=mix(o.up,max(max(b.up,0.),o.up*smoothstep(2.5,0.,d)),m); o.bare=mix(o.bare,b.bare,m); o.cav=mix(o.cav,b.cav,m); o.tint=mix(o.tint,b.tint,m); o.thin*=1.-m; o.cover=mix(o.cover,1.,m); }
}
Ice seaIce(vec3 P,vec3 n,float map,float depth,vec3 wind){
  Ice o=Ice(0.,0.,0.,0.,0.,0.,.5); if(map<.004) return o;
  // How closely the ice is packed: the map, torn by currents.
  vec3 sw=P; for(int k=0;k<5;k++){ float lam=L0/exp2(float(k)), w=smoothstep(2.,4.,lam/uTexel); if(w<=0.) break; sw+=transpose(rot(k))*noised(uCell[k],iceX(k,sw),uSeed+881u+uint(k)).yzw*lam*.09*w; }
  float edge=4.*map*(1.-map), t=iceN(0,sw,891u)+.75*iceN(1,sw,892u)+.6*iceN(2,sw,893u)+.45*iceN(3,sw,894u)+.32*iceN(4,sw,895u)+.2*iceN(5,sw,896u), c=map*1.16+t*(.17+.52*edge)-.07; iceCalm=smoothstep(0.,.12,c); if(c<=.01&&map<.02) return o;
  vec3 Q=P+iceWarp(P); float rem=1., open=1e6, d=0., size=0., id=.5; const float FREE[7]=float[7](.52,.50,.42,.34,.26,.17,.09);
  float foot=min(1.5*uTexel,.06);
  float slack=mix(.085,.011,smoothstep(.45,1.06,c))*(1.+1.1*iceN(3,P,897u)+.8*iceN(5,P,898u));
  float loose=.42*(1.-smoothstep(.75,1.05,c)), was=iceN(3,sw,854u);   // small floes lie in fields
  for(int l=0;l<7;l++){
    int k=2+l*2; float some=0.; if(l>1&&loose>0.){ float q=iceN(k-3,sw,853u); some=loose*max(.25-q-.6*was,0.); was=q; }
    float lam=L0/exp2(float(k)), s=float(l)/6., p=smoothstep(mix(.48,.12,s),mix(.98,.56,s),c-some), g=max(slack*mix(1.,2.2,s),.0015), w=smoothstep(3.,8.,lam/uTexel), f=p*max(1.-g*4.5,0.); if(p<=0.) continue;
    if(w<=0.){ o.cover+=rem*f; rem*=1.-f; continue; }
    vec4 v=iceCell(k,Q,n,uSeed+801u+uint(l),p,mix(.035,.11,s)); g*=mix(1.,.18+2.6*v.w*v.w,smoothstep(.6,1.,c)); float live=p-v.z, in_=(live>0.?v.x-g-.42*(1.-clamp(live*6.,0.,1.)):-v.y-g)*lam; in_=min(in_,open-max(lam*.012,.10));
    in_-=lam*.13*fract(v.z*93.1)*(1.-smoothstep(.55,.85,c)); float m=smoothstep(-.6,.6,(in_+foot)/uTexel); if(m>.5&&size<=0.){ size=lam; d=in_; id=fract(v.z*37.7); o.up=FREE[l]*(.65+.7*id)*w; } if(in_<0.) open=min(open,-in_);
    m=mix(f,m,w); o.cover+=rem*m; rem*=1.-m; if(rem<.004) break; }
  iceFoot=min(iceFoot,open); o.tint=id;
  if(size>0.){
    float rim=min(size*.022,.30)*(1.+.8*iceN(16,P,855u)+.5*iceN(18,P,856u)); { float q=clamp((d+foot)/max(rim,min(6.*uTexel,size*.12)),0.,1.); o.up*=.04+.96*q*(2.-q); }   // the cliff leans over a few texels, the mesh can follow it
    // Leads that have frozen over, three kinds of ridges, cracks of the cold. One loop with a bound the compiler cannot know: written out five times, the borders and the slabs took it four times as long.
    float push=smoothstep(.35,.95,c); for(int i=0;i<5*uIceN;i++){ if(i==0?size<=1000.:i<3?size<=100.||uTexel>=(i==1?30.:8.):i==3?size<=600.||uTexel>=30.:size<=30.||uTexel>=2.) continue;
      int k=i==0?5:i==1?7:i==2?9:10; vec4 v=vec4(0); if(i!=3) v=iceCell(k,Q,n,uSeed+(i==0?821u:i==1?823u:i==2?827u:833u),1.,i==1?.015:i==4?.004:.02); float x=i==3?d:v.x*L0/exp2(float(k)), h1_=fract(v.w*9.1);
      if(i==0){ float wd=6.+30.*fract(v.w*7.7), on=iceFork*step(.42,v.w)*smoothstep(.55,.95,1.-smoothstep(wd*.8,wd,x))*iceSeen(wd); o.bare=on*.5; o.cav-=on*.12; o.up*=1.-.45*on; }
      else if(i==4){ float wd=.02+.16*fract(v.w*5.3)*fract(v.w*5.3), q=iceLine(x,wd)*step(.45,v.w)*iceFork; o.up-=q*o.up*.55; o.cav-=q*1.1; o.bare=max(o.bare,q); }
      else { float t=iceN(i==1?9:i==2?11:8,P,i==1?825u:i==2?829u:831u), on=i==1?smoothstep(.40,.62,v.w+.35*t)*iceFork:i==2?smoothstep(.55,.72,v.w+.4*t)*iceFork:smoothstep(.10,.5,t+.1); iceRidge(P,n,x,i==1?1.2+1.9*h1_:i==2?.45+.7*h1_:1.4,i==1?4.2:i==2?1.6:3.5,on*push,o); } }
    iceSkin(P,n,wind,mix(.0,.14,clamp(size/300.,0.,1.)),o); o.up=max(o.up,.02); { float q=clamp((d+foot)/.10,0.,1.); o.up=min(o.up,(.04+.96*q)*.06+max(d+foot,0.)*3.5); }   // a ridge at the edge slopes down to it
    // Meltwater lies in the hollows of ice near the open sea.
    float pond=smoothstep(.27,.33,iceN(9,Q,841u)+.7*iceN(11,Q,842u)+.35*iceN(13,Q,843u)-smoothstep(.45,.95,c)*.5-.25*iceN(5,P,844u)-.2*iceN(7,P,850u))*smoothstep(1.,4.,d)*step(30.,size); if(pond>0.){ o.glow=pond; o.up=mix(o.up,max(o.up*.45,.02),pond); o.cav*=1.-pond; }
  } else {
    float wd=.30+.12*iceN(14,P,845u); o.glow=.55*exp(-max(open-.05,0.)/wd)*iceSeen(wd*.8);
    // Young grey ice in the leads: sheets with sharp edges, cracked again.
    float cold=smoothstep(.70,1.0,c+.40*iceN(3,P,846u)+.30*iceN(5,P,847u)); if(cold>0.){ float w=smoothstep(3.,7.,40./uTexel); o.thin=cold; if(w>0.){ float q=0., tone=0.; for(int i=0;i<2*uIceN;i++){ if(i==1&&uTexel>=1.5) break; vec4 v=iceCell(i==0?10:13,Q,n,uSeed+(i==0?849u:851u),i==0?cold:1.,i==0?.02:.01); if(i==0){ q=smoothstep(-.6,.6,((v.z<cold?v.x:-v.y)-.004)*40./uTexel); tone=v.w; } else q*=1.-.8*iceLine(v.x*5.,.02+.08*v.w*v.w); } o.thin=mix(cold,q*(.7+.3*tone),w); } } }
  if(depth<-60.&&map>.03){ float wet=0., afloat=smoothstep(-60.,-240.,depth); for(int i=0;i<2*uIceN;i++) iceBerg(i==0?5:7,P,Q-P,n,wind,i==0?.08:.05,afloat,o,wet); if(o.cover<.5) o.glow=max(o.glow,wet*.6); }
  o.cover=clamp(o.cover,0.,1.); return o; }
#endif
#ifdef ICE_LAND
// Ice on land: crevasses across the flow, icefalls of leaning blocks, bands of the years, blue ice swept by the wind.
Ice landIce(vec3 P,vec3 n,vec3 slope,float map,vec3 wind){
  Ice o=Ice(1.,0.,0.,0.,0.,0.,.5); float st=length(slope), on=smoothstep(.40,.62,map); if(on<=0.) return o; vec3 flow=slope/(st+1e-6), P1=P+iceWarp(P); float run=uIce.y*smoothstep(.003,.05,st);
  float blue=smoothstep(.12,.5,iceN(3,P,861u)+.8*iceN(5,P,862u)+.55*iceN(7,P,863u)+.4*iceN(9,P,864u)-.06+run*.12); 
  for(int k=5;k<8;k+=2){ float lam=L0/exp2(float(k)), w=smoothstep(3.,7.,lam/uTexel); if(w<=0.) break; vec2 q=stripes(uCell[k],iceX(k,P1),rot(k)*flow,1.3,uSeed+865u+uint(k)); o.up+=q.x*lam*.006*w*run; o.cav+=q.x*.10*w*run; blue+=q.x*.18*w*run; }
  float edge=max(smoothstep(.05,.14,st),1.-smoothstep(.72,.92,map)); o.bare=clamp(blue,0.,1.)*.8*edge;   // the calm middle of an ice sheet lies under snow, clear ice is for its slopes and rims
  for(int k=8;k<12;k+=(k==8?1:2)){ float lam=L0/exp2(float(k)), wide=lam*.030, seen=iceSeen(wide*1.6); if(seen<=0.) break; float m=smoothstep(.02,.40,iceN(k-3,P,871u)+.6*iceN(k-1,P,872u)+run*.55-.22)*run; if(m<=0.) continue;
    vec3 dir=normalize(flow+.35*cross(n,flow)*iceN(4,P,873u)); vec2 q=stripes(uCell[k],iceX(k,P1),rot(k)*dir,1.55,uSeed+875u+uint(k)); float th=mix(1.02,.90,m), cr=smoothstep(th,th+.05,q.x)*seen; o.up-=cr*min(wide*3.2,9.)*m; o.cav-=cr*1.5; o.bare=max(o.bare,cr); o.cav+=.12*smoothstep(th-.25,th,q.x)*(1.-cr)*m*seen; }
  float fall=smoothstep(.16,.42,st)*uIce.y; if(fall>0.) for(int k=10;k<13;k++){ float lam=L0/exp2(float(k)), w=smoothstep(4.,9.,lam/uTexel); if(w<=0.) break; vec4 v=iceCell(k,P1,n,uSeed+877u+uint(k),1.,.02); float gap=1.-smoothstep(.02,.07,v.x); o.up+=((v.z-.5)*.22-gap*.20)*lam*fall*w; o.cav+=((v.z-.5)*.5-gap*1.1)*fall*w; o.bare=max(o.bare,gap*fall*w); }
  if(uIce.w>0.) for(int k=11;k<14;k+=2){ float lam=L0/exp2(float(k)), w=smoothstep(4.,9.,lam/uTexel); if(w<=0.) break; vec4 v=iceCell(k,P1,n,uSeed+879u+uint(k),1.,.05); float q=exp(-v.x*v.x*260.); o.up+=(.35-q)*lam*.022*uIce.w*w; o.cav-=q*.45*uIce.w*w; }
  iceSkin(P,n,wind,.10-.10*run+.9*(1.-edge),o); o.up*=on; o.bare*=on; o.cav*=on; return o; }
#endif
#ifdef ICE_CRUST
// The crust of an icy moon: double ridges along old cracks, rafts of broken plates, a rough skin of frost.
Ice crustIce(vec3 P,vec3 n,vec3 wind){
  Ice o=Ice(1.,0.,0.,0.,0.,0.,.5); vec3 P1=P+iceWarp(P)*1.4; for(int k=0;k<4;k++){ float lam=L0/exp2(float(k)), w=smoothstep(2.,5.,lam/uTexel); P1+=transpose(rot(k))*noised(uCell[k],iceX(k,P),uSeed+905u+uint(k)).yzw*lam*.075*w; } float calm=1.;
  float ch=smoothstep(.16,.34,iceN(0,P,881u)+.7*iceN(1,P,882u)+.4*iceN(3,P,883u)); if(ch>0.) for(int k=4;k<9;k+=2){ float lam=L0/exp2(float(k)), w=smoothstep(4.,9.,lam/uTexel); if(w<=0.) break; vec4 v=iceCell(k,P1,n,uSeed+885u+uint(k),.55,.03); float in_=v.z<.55?smoothstep(.03,.11,v.x):0.; o.up+=ch*w*lam*(in_*(.020+.030*fract(v.z*9.))-.012+(1.-in_)*.012*iceN(k+2,P,887u)); o.cav+=ch*w*(in_-.55)*.35; calm*=1.-ch*w*.8; o.bare=max(o.bare,(1.-in_)*ch*w*.4); }
  for(int k=1;k<12;k+=2){ float lam=L0/exp2(float(k)), wide=lam*.022, w=iceSeen(wide*1.5); if(w<=0.) break; vec4 v=iceCell(k,P1,n,uSeed+889u+uint(k),1.,.004); float on=iceFork*step(.52,v.w)*(k<6?mix(1.,calm,.7):1.)*w, x=v.x*lam/wide, wd=.5+fract(v.w*13.); x/=wd; float r=exp(-(x-1.)*(x-1.)*4.), tr=exp(-x*x*5.); o.up+=on*wide*wd*(.30*r-.16*tr); o.cav+=on*(r*.35-tr*.8); o.bare=max(o.bare,on*tr*.6); }
  if(uTexel<4.){ float heap=smoothstep(.05,.5,iceN(8,P,893u)+.6*iceN(10,P,894u)); for(int k=13;k<20;k++){ float lam=L0/exp2(float(k)), w=smoothstep(2.5,6.,lam/uTexel); if(w<=0.) break; vec2 q=iceSlabs(k,P,n,uSeed+895u+uint(k),mix(.05,.42,heap)); if(q.x>0.){ o.up+=q.x*lam*w*.8; o.cav+=(q.y-.4)*.35*w; o.tint=q.y; } } }
  float was=o.bare; iceSkin(P,n,wind,.22,o); o.bare=max(was,o.bare*.6); return o; }
#endif
#endif
`;
const COLOR = `const float L0=40960.;
` + CELLS + `
// White fractures and strings of bubbles inside clear ice. 0: clear, 1: white.
float iceInside(vec3 P,vec3 n){
  float w=0.; if(uTexel<.6){ for(int k=13;k<20;k+=2){ float lam=L0/exp2(float(k)), a=smoothstep(8.,20.,lam/uTexel); if(a<=0.) break; vec4 v=iceCell(k,P,n,uSeed+811u+uint(k),1.,.002); float q=max(lam*.0016,uTexel*.7), on=step(.45,v.w); w=max(w,a*on*(exp(-v.x*lam/q)*.85+exp(-v.x*lam/(lam*.035))*.28*fract(v.w*7.))); }
    for(int k=19;k<23;k++){ float lam=L0/exp2(float(k)), a=smoothstep(4.,9.,lam/uTexel); if(a<=0.) break; vec3 f=iceX(k,P), fl=floor(f); uint q=hsh(uCell[k]+ivec3(fl),uSeed+817u); vec3 r=h3(q)*.5+.25; float d=length(f-fl-r), s=.10+.12*h1(q+3u); w=max(w,a*.8*step(h1(q),.22+.5*iceN(15,P,819u))*smoothstep(s,s*.55,d)); } }
  return w; }
// Ice and snow. steep: how far the face leans, cav: light in hollows, n2, n4: tones of the ground.
vec3 iceColor(float bare,float steep,float cav,float tint,float inside,float n2,float n4){
  vec3 snow=vec3(.69,.74,.79)*(1.+.045*n2+.04*n4), ice=mix(vec3(.30,.51,.62),vec3(.50,.68,.75),clamp(tint*.8+n2*.3,0.,1.)); ice=mix(ice,vec3(.78,.86,.90),inside*.75);
  float wall=smoothstep(.10,.45,steep); vec3 c=mix(snow,ice,clamp(bare,0.,1.)*.86); c=mix(c,mix(vec3(.36,.62,.74),vec3(.66,.80,.86),clamp(tint+n4*.4,0.,1.)),wall*.62);
  float deep=clamp(-cav,0.,1.); return mix(c,vec3(.07,.27,.42),deep*.85)*(1.+.13*clamp(cav,0.,1.)); }
// Sea between the floes: the foot of a floe shines green through the water, thin new ice is grey.
vec3 iceWater(vec3 sea,float glow,float thin,float n2,float n4){ vec3 c=mix(sea,vec3(.20,.42,.46)*(1.+.2*n2),glow); return mix(c,vec3(.17,.215,.25)*(1.+.25*n2+.2*n4),smoothstep(.35,.45,thin)*(.55+.45*thin)); }
`;
const SHADE = `uniform vec3 uIceAt;   // the eye on a lattice of four metres
// What light does on ice beyond the matte part: q place in metres that stays with the ground, bare 0 for snow and 1 for clear ice.
vec3 iceLight(vec3 q,vec3 N,vec3 V,vec3 S,vec3 E,vec3 sky,float bare,float dist){
  vec3 H=normalize(V+S); float nh=max(dot(N,H),0.), nv=max(dot(N,V),.02), F=.02+.98*pow(1.-nv,5.); vec3 L=sky*F*.75*bare+E*(pow(nh,mix(28.,420.,bare))*mix(.035,1.1,bare))*(.04+.96*pow(1.-max(dot(V,H),0.),5.))*4.;
  if(bare<.6&&dist<14.){ float s=dist<1.2?2048.:dist<4.?512.:256.; vec3 x=q*s*.25, i=floor(x), f=x-i; uint h=hsh(ivec3(i)&(int(s)-1),771u); vec3 r=h3(h); if(r.x>.90){ vec3 m=normalize(N+(h3(h*31u+7u)-.5)*1.5); L+=E*pow(max(dot(m,H),0.),500.)*smoothstep(.5,.1,length(f-.5))*9.*smoothstep(14.,7.,dist)*(1.-bare); } }
  return L; }
`;
const LAND = `
#ifdef ICE
  if((life.b>.4||uIce.z>0.)&&!(uSeaOn>0.&&coarse+fine<=level)){ vec3 wind=normalize(cross(n,vec3(.31,.2,.93))); Ice i;
#ifdef ICE_CRUST
    i=crustIce(P,n,wind);
#else
    i=landIce(P,n,iceSlope,life.b,wind);
#endif
    fine+=i.up; cav+=i.cav; tint=i.bare; }
#else
  if(uIce.z>0.) life.b=1.;   // no stones on a crust: its own blocks lie there
#endif`;
const END = `
#ifdef ICE_SEA
  if(uIce.x>0.&&uSeaOn>0.&&level==0.&&coarse+fine<=0.&&life.b>.004){ Ice i=seaIce(P,n,life.b,h,normalize(cross(n,vec3(.31,.2,.93)))); if(i.cover+i.glow+i.thin+iceCalm>0.){ bool floe=i.cover>=.5, young=!floe&&i.thin>.4; float top=floe?max(i.up*smoothstep(0.,-1.5,coarse+fine),.005):young?.012:max(coarse+fine,-mix(.12+1.2*min(iceFoot,2.),2.5,smoothstep(.4,2.,iceFoot))/max(iceCalm,1e-4));   // a floe has a foot under water, and the dark below it is a floor: a wall down to the true bed would show
      if(coarse>-30.) fine=top-coarse; else { coarse=0.; fine=top; } if(floe||young) wall=1.;   // near a shore the long waves stay whole for the land beside; no stones on a floe
      life=vec4(floe?i.glow:exp(-iceFoot*iceFoot*12.),i.thin,life.b,0.); sand=i.bare; keep=i.cover; rockM=iceCalm; cav=i.cav; tint=i.tint; mt=-1.; } }   // mt below 0 says: ice at sea
#endif`;
const COLOR_END = `
  float inIce=(C.z<-.5?A.a>.1:!water&&(uIce.z>0.||A.b>.4)&&B.w>.1)?iceInside(P,n):0.;   // asked once: every call is another copy for the compiler
  float cy=c.x+c.y; if(C.z<-.5){ // the sea between and under the floes, and the floes
    float cover=B.x, on=smoothstep(.2,.8,cover), pond=A.r*on, bare=A.a*(1.-pond); vec3 sea=mix(col,vec3(.004,.012,.018),B.y);   // under the ice the water is dark
    float ex=1.+1.3*smoothstep(400.,9000.,uTexel)+.7*smoothstep(.02,.3,uTexel); ivec2 X=ivec2(1,0), Y=ivec2(0,1);   // the sea around counts as flat, however deep it is
    vec2 xb=hAt(p+X), xa=hAt(p-X), yb=hAt(p+Y), ya=hAt(p-Y); N=n; if(cover>=.5){ vec3 q=cross((ou-o)*uR+n*ex*.5*(max(xb.x+xb.y,0.)-max(xa.x+xa.y,0.)),(ov-o)*uR+n*ex*.5*(max(yb.x+yb.y,0.)-max(ya.x+ya.y,0.))); N=normalize(q); if(dot(N,n)<0.) N=-N; }
    vec3 top=iceColor(bare,1.-dot(N,n),(B.z-.5)*2.,B.w,bare>.1?inIce:0.,n2,n4); top=mix(top,vec3(.12,.42,.50)*(1.+.2*n2),pond*.75); top*=mix(vec3(.42,.66,.74),vec3(1),smoothstep(-.01,.16,cy+smoothstep(.02,.08,uTexel)*.2));   // wet at the water line
    float wall=smoothstep(.12,.4,1.-dot(N,n))*smoothstep(1.,4.,cy); top*=1.+wall*(.10*sin(cy*1.7+n1*3.)+.07*sin(cy*4.9+n2*4.)-.05);   // layers of old snow in the cliff of a berg
    vec3 wet=iceWater(sea,A.r*(1.-on),A.g,n2,n4); bool young=cover<.5&&A.g>.4; top=mix(mix(wet,vec3(.05,.30,.34),.8),top,smoothstep(0.,.05,cy+smoothstep(.02,.08,uTexel)*.05));
    col=mix(wet,top*mix(vec3(1),mix(vec3(.74,.83,.89),vec3(1.04),B.w),on*.9),cover); mat=young?.94:on<.5?.1*B.y:mix(1.,.94,max(smoothstep(.2,.8,bare),pond)); grown=0.; keep=0.; level=c.x-uBase; if(young) N=n;
  } else if(!water){
    float up_=dot(N,n); if(uIce.z>0.){ float bare=B.w; col*=mix(vec3(1),iceColor(bare,0.,(B.z-.5)*2.,.5,bare>.1?inIce:0.,n2,n4)/vec3(.69,.74,.79),.72); if(bare>.5) mat=.94; }
    else if(A.b>.4){ float on=smoothstep(.40,.62,A.b+n1*.10)*(1.-smoothstep(.38,.50,hill+n3*.03)); if(on>0.){ float bare=B.w*on; col=mix(col,iceColor(bare,max(1.-up_-hill,0.),(B.z-.5)*2.,.5+n1,bare>.1?inIce:0.,n2,n4),on); mat=mix(mat,mix(1.,.94,smoothstep(.2,.8,bare)),step(.5,on)); if(on>.4){ grown=0.; keep=0.; } } } }   // a crevasse is steep, but no rock shows in it`;
// Grains of snow finer than any tile: the lattice repeats every four metres.
const SURFACE = `
#ifdef GROUND_SNOW
#define SNOW_OWN (1.-GROUND_SNOW)   // ground.js lays the snow of macro.js here, one and the same on ice and on land
#else
#define SNOW_OWN 1.
#endif
  float iceNear=mat>.935?smoothstep(1.1,.25,length(vP)):0.; if(iceNear>0.){ float cr=smoothstep(.945,.995,mat); for(int k=0;k<3;k++){ float s=k==0?256.:k==1?1024.:4096.; float w=iceNear*smoothstep(1.2,4.,1./(s*length(vP)*uPixel*.25))*mix(.12,SNOW_OWN,cr); if(w<=0.) continue;
      vec3 q=(vP+uIceAt)*s*.25, i=floor(q), f=q-i; int m=int(s)-1; float d1=9., d2=9.; vec3 to=vec3(0); float id=0.; for(int z=-1;z<2;z++) for(int y=-1;y<2;y++) for(int x=-1;x<2;x++){ vec3 o=vec3(x,y,z); uint h=hsh((ivec3(i)+ivec3(x,y,z))&m,uint(781+k)); vec3 e=o+.5+(h3(h)-.5)*.8-f; float d=dot(e,e); if(d<d1){ d2=d1; d1=d; to=e; id=h1(h); } else d2=min(d2,d); }
      float gap=smoothstep(.0,.25,sqrt(d2)-sqrt(d1)); vec3 b=-to+up*dot(to,up); N=normalize(N+b*w*(k==0?.35:.70)); alb*=1.+w*((gap-.8)*.20+(id-.5)*.16); } }`;
const LIT = `
  if(mat>.935){ L+=E*max(mu,0.)*(1.-sh)*alb/3.14159*vec3(-.012,-.005,.06); L+=iceLight(vP+uIceAt,N,V,uSun,E*sh,skyL(reflect(-V,N),up),1.-smoothstep(.945,.995,mat),length(vP)); }`;
const of = g => { const icy = !!(g.ground && g.ground.kind === "ice") && g.pressurePa < 2000 && g.rocky;
  const t = Math.min(1, Math.max(0, (.55 - (g.craters === undefined ? g.cratered ? 1 : 0 : g.craters)) / .3)), crust = icy ? t * t * (3 - 2 * t) : 0;   // a crust that still breaks has few craters: Europa, Enceladus, Triton; Mimas and Callisto died long ago
  const thin = g.pressurePa < 2000; return [g.shares.ice > 0 && g.sea !== "none" && g.shares.ocean > 0 ? 1 : 0, thin ? .22 : 1, crust, thin ? 1 : 0]; };
// Where the map has any ice, 256 x 128, a little wider than it is: borders are bent by kilometres.
const W = 256, H = 128;
function cold(life) {
  const c = document.createElement("canvas"), g = c.getContext("2d", { willReadFrequently: true }), w = c.width = life.width, h = c.height = life.height; g.drawImage(life, 0, 0);
  const px = g.getImageData(0, 0, w, h).data, a = new Uint8Array(W * H), out = new Uint8Array(W * H); for (let y = 0, i = 2; y < h; y++) for (let x = 0; x < w; x++, i += 4) if (px[i] > 1) a[(y * H / h | 0) * W + (x * W / w | 0)] = 1;
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) if (a[y * W + x]) for (let j = -1; j < 2; j++) for (let i = -1; i < 2; i++) if (y + j >= 0 && y + j < H) out[(y + j) * W + (x + i + W) % W] = 1;
  return out;
}
function build(view) {
  const I = view.ice, S = view.parts; if (view.programs[I.name]) return I;
  view.program(I.name, S.QUAD_VS, S.weave(S.HEIGHT_FS, view.layers).replace("\n", "\n#define ICE 1\n" + (I.name === "heightCrust" ? "#define ICE_CRUST 1\n" : "#define ICE_LAND 1\n#define ICE_SEA 1\n"))); view.programs[I.name].aside = true; return I;
}
function ready(view, I) { I.on = true; view.probes.clear(); }
function icy(view, t) {
  const m = view.ice.map; if (!m || t.icyOf === m) return !m || t.icy; t.icyOf = m; if (t.level < 3) return t.icy = m.includes(1);
  const d = t.c || view.parts.unit(t.q0), r = (t.rad || 0) / view.R, lat = Math.asin(Math.max(-1, Math.min(1, d[1]))), lon = Math.atan2(-d[2], d[0]), y0 = Math.floor((.5 - (lat + r) / Math.PI) * H), y1 = Math.floor((.5 - (lat - r) / Math.PI) * H);
  const near = Math.PI / 2 - Math.abs(lat) - r, dx = near < .05 ? Math.PI : Math.min(Math.PI, r / Math.sin(near)), x0 = Math.floor((lon - dx) / Math.PI / 2 * W + W / 2), x1 = Math.min(x0 + W, Math.floor((lon + dx) / Math.PI / 2 * W + W / 2));
  for (let y = Math.max(0, y0); y <= Math.min(H - 1, y1); y++) for (let x = x0; x <= x1; x++) if (m[y * W + (x % W + W) % W]) return t.icy = true;
  return t.icy = false;
}
const layer = {
  order: 10, of,
  glsl: { "height.head": HEIGHT + "vec3 iceSlope=vec3(0);   // of the land without its small waves", "height.octave": "      if(k<6) iceSlope=g;", "height.land": LAND, "height.end": END, "color.head": COLOR, "color.end": COLOR_END, "mesh.head": SHADE, "mesh.surface": SURFACE, "mesh.light": LIT },
  show(view, g) { const k = view.iceKind = of(g); view.ice = { name: g.shares.ice > 0 || k[2] ? k[2] ? "heightCrust" : "heightIce" : "", map: k[2] ? null : cold(view.pics.life), on: false, wanted: false, from: view.frames }; },
  // The programs of the ice are long, so `height` goes without them and nobody waits: a tile with ice stands bare, its program is built aside
  // once the planet is in the picture, and then the tile is made again.
  form(view, t) {
    const I = view.ice; if (!I || !I.name || !icy(view, t)) return ""; I.wanted = true;
    if (!I.on && (view.instant || view.o.manual)) ready(view, build(view)); t.bare = !I.on; return I.on ? I.name : "";
  },
  begin(view) {
    const I = view.ice; if (!I || I.on || !I.wanted) return; view.fading = true;   // the picture goes on until it is there
    if (view.programs[I.name]) { if (view.linked(I.name)) ready(view, I); } else if (view.frames > I.from + 3) build(view);
  },
  stale(view, t) { return !!(t.bare && view.ice && view.ice.on); },
  bind(view, stage) { if (stage !== "mesh") { view.f("uIce", ...view.iceKind); if (view.cur.u.uIceN) view.gl.uniform1i(view.cur.u.uIceN, 1); view.f("uSeaIce", 0); return; }   // no plain sheet under the floes
    view.v3("uIceAt", view.eye.map(v => v - Math.floor(v / 4) * 4)); },
};
if (typeof window !== "undefined") (window.GenesisLayers = window.GenesisLayers || {}).ice = layer; if (typeof module !== "undefined") module.exports = layer;
})();
