#pragma once
// Living lava, from kilometres to millimetres: GLSL only, no body and no scene. Crust in plates, folds of rope lava on it, bubbles;
// cracks and seams that glow by their temperature; melt that skins over. For any layer that draws lava.
//
//   source = ... + planet::kLakeGlsl (fine(), h2()) + kLavaGlsl
//   Lava m = lavaAt(p, q, foot, age, stir);     // p: metres on the flow, for what is over 50 m; q: the same modulo 512 m, exact near the eye
//   m.lift    height of the crust, m, about -.4..+.2;  lavaLift(q, foot, age) alone is cheaper, for a march along the ray
//   m.kelvin  of the hottest that is seen;  m.glow  linear light it gives, already averaged over a pixel;  m.skin  albedo of the crust
//   foot: metres a pixel covers. age: seconds since the melt lay open. stir: 0 a crust at rest .. 1 broken without pause.
//
// Cooling: 1150 K after a minute, 850 K after ten, 675 K after an hour, 450 K after a day: the course of basalt in the cold of space.
// Light: Planck's law for red, its span squeezed as an eye used to the dark would do it (kSqueeze); the true span is some 20 times wider.
namespace genesis::world {
inline constexpr const char* kLavaGlsl=R"(
struct Lava { float lift, kelvin; vec3 glow, skin; };
float lavaKelvin(float age){ return min(1450.,1150.*pow(max(age,0.)/60.+.06,-.13)); }
vec3 lavaLight(float k){ float x=clamp((k-680.)/770.,0.,1.); return vec3(1.,.055+.36*x*x,.003+.10*x*x*x*x)*exp(-9000.*(1./max(k,300.)-1./1450.))*smoothstep(560.,760.,k); }
// Two nearest seeds of plates `size` wide, and a number of the plate; cells wrap where the exact way does.
vec3 lavaPlates(vec2 p,float size,uint s,int wrap){ vec2 g=p/size, b=floor(g), f=g-b; vec3 m=vec3(9.,9.,0.); for(int y=-1;y<2;y++) for(int x=-1;x<2;x++){ ivec2 c=ivec2(b)+ivec2(x,y); if(wrap>0) c&=wrap-1; uint h=h2(c,s); vec2 r=vec2(h&0xffffu,h>>16)/65535.; float d=length(vec2(x,y)+.5+.45*(r*2.-1.)-f); if(d<m.x) m=vec3(d,m.x,r.x); else if(d<m.y) m.y=d; } return m; }
// Noise that wraps: 512 metres hold a whole and even number of cells.
float lavaFine(vec2 q,float size,uint s){ int n=int(512./size+.5); vec2 g=q/size, b=floor(g), f=g-b; f=f*f*f*(f*(f*6.-15.)+10.); ivec2 c=ivec2(b), w=ivec2(n); ivec2 i=(c%w+w)%w, j=((c+1)%w+w)%w; vec4 v=vec4(h2(i,s)&0xffffu,h2(ivec2(j.x,i.y),s)&0xffffu,h2(ivec2(i.x,j.y),s)&0xffffu,h2(j,s)&0xffffu)/65535.; return mix(mix(v.x,v.y,f.x),mix(v.z,v.w,f.x),f.y); }
vec2 lavaBend(vec2 q){ return q+vec2(lavaFine(q,8.,71u)-.5,lavaFine(q,8.,72u)-.5)*5.+vec2(lavaFine(q,2.,73u)-.5,lavaFine(q,2.,74u)-.5)*1.1+vec2(lavaFine(q,.5,75u)-.5,lavaFine(q,.5,76u)-.5)*.22; }
// Ropes: folds of a skin that was pushed while soft, in tongues, each its own way.
float lavaRopes(vec2 q,float foot){ float on=smoothstep(.09,.025,foot); if(on<=0.) return 0.; float where_=smoothstep(.40,.62,lavaFine(q,4.,81u)), k=lavaFine(q,8.,82u)*4.6+lavaFine(q,1.,83u)*.42+lavaFine(q,.25,85u)*.05, x=abs(fract(k/.19)-.5)*2., h=where_*.036*(sqrt(max(1.-x*x,0.))-.6)*(.5+lavaFine(q,2.,86u)); 
  // A finer crumple of the glass skin, the other way.
  float f=smoothstep(.010,.003,foot); if(f>0.){ float y=abs(fract((lavaFine(q,2.,91u)*1.9+lavaFine(q,.25,92u)*.16+lavaFine(q,.0625,93u)*.02)/.034)-.5)*2.; h+=f*.0034*(1.-y*y)*smoothstep(.35,.7,lavaFine(q,.5,94u)); } return on*h; }
float lavaLift(vec2 q,float foot,float age){ vec2 b=lavaBend(q); vec3 c=lavaPlates(b,16.,33u,32), e=lavaPlates(b,2.,34u,256); float g0=(c.y-c.x)*8., g1=(e.y-e.x)*1.;
  float h=(c.z-.5)*.16-.22*exp(-g0*3.2)-.24*exp(-g0*13.)+((e.z-.5)*.035-.075*exp(-g1*13.))*smoothstep(.5,.15,foot); h+=lavaRopes(q,foot);
  if(foot<.25) h+=(lavaFine(q,1.,87u)-.5)*.085; if(foot<.06) h+=(lavaFine(q,.25,88u)-.5)*.022; if(foot<.016) h+=(lavaFine(q,.0625,89u)-.5)*.0060+(foot<.003?(lavaFine(q,.0078125,100u)-.5)*.0011:0.);
  if(foot<.007){ vec3 v=lavaPlates(q,.03125,90u,16384); float r=.05+.34*v.z*v.z*v.z; h-=.0085*sqrt(max(r*r-v.x*v.x,0.))*step(.25+.75*lavaFine(q,.5,99u),v.z+.12)*smoothstep(.007,.002,foot); }
  return h*smoothstep(20.,900.,age); }
Lava lavaAt(vec2 p,vec2 q,float foot,float age,float stir){ Lava m;
  // Light of a crack so many metres wide: thinner than a pixel it still gives its share.
  float hot=0.; vec3 glow=vec3(0.); float seen=0., tone=1.; vec2 w=p+vec2(fine(p*.0031,1u)-.5,fine(p*.0031,2u)-.5)*260.+vec2(fine(p*.017,3u)-.5,fine(p*.017,4u)-.5)*55.+vec2(fine(p*.09,5u)-.5,fine(p*.09,6u)-.5)*9., b=foot<8.?lavaBend(q):q;
  float young=1./(1.+age/50000.), open_=max(stir,young);
  for(int k=0;k<5;k++){ float size=k==0?1400.:k==1?310.:k==2?70.:k==3?16.:2., on=smoothstep(.10,.03,foot/size); if(on<=0.) break; if(k>2&&foot>=8.) break;
    vec3 c=k<3?lavaPlates(w,size,30u+uint(k),0):lavaPlates(b,size,30u+uint(k),k==3?32:256); float gap=(c.y-c.x)*.5*size, wide=k==0?2.6:k==1?1.1:k==2?.42:k==3?.13:.030;
    float n=k<3?fine(p/size*.7,41u+uint(k)):lavaFine(q,size*2.,41u+uint(k)), live=smoothstep(1.02-open_*.95,1.25-open_*.80,n+.25*open_);
    float K=mix(640.,1330.,live)*(1.-.12*float(k>3)); vec3 l=lavaLight(K+260.*live*exp(-gap*gap*9./(wide*wide))*smoothstep(.5,.05,foot/wide)); float s=wide+foot*.5, part=wide/s*exp(-gap*gap/(s*s)); glow+=l*part*on*(k<3?1.:.9); hot=max(hot,mix(300.,K,part*on));
    glow+=lavaLight(K)*vec3(1.,.55,.4)*.05*on*wide/(wide+foot)*exp(-gap/(wide*5.));      // the walls of a crack and its lips in its light
    tone*=(1.+on*(c.z-.5)*.34)*(1.-.62*on*wide*2.2/(wide*2.2+foot)*exp(-gap/(wide*3.+foot*.5))); }
  // Fresh melt under a skin that tears: brighter seams, darker scum.
  float K=lavaKelvin(age); if(K>620.){ float r=foot<4.?lavaFine(b,2.,95u)*.6+lavaFine(b,.5,96u)*.4:.5; vec3 v=foot<.4?lavaPlates(b,1.,97u,512):vec3(.3,.6,.5); float seam=foot<.4?exp(-(v.y-v.x)*9.):.2; float t=K-(1.-seam)*(210.*r+70.); glow+=lavaLight(t); hot=max(hot,t); }
  m.kelvin=max(hot,K); m.glow=glow; m.lift=0.; m.skin=vec3(.046,.042,.040)*tone*(1.+.25*(foot<4.?lavaFine(q,4.,98u)-.5:0.)); return m; }
)";
} // namespace genesis::world
