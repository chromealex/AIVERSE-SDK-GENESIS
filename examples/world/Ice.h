#pragma once
// How ice looks close by, for the shader that draws the ground of the shared viewer. The shapes come with the ground's tiles
// from examples/planet/Ice.h; here is what no mesh carries: clear ice one can see into, wet walls, glints and grains.
//
// kIceGlsl needs nothing around it. Lengths are metres. `q` is a place that stays with the ground: iceAt() of the frame plus
// the way from the eye in the body's axes. `ice` is Cover::ice, 0..1.
//
//   bool  iceCut(float height, float ice, vec3 way, vec3 up)     true: throw the pixel away (wall of the mesh under a floe); way: from the eye, any axes, those of up
//   void  iceSurface(q, up, pixel, height, snow, ice, N, albedo, rough)   height: above the sea, 1e6 on land
//   vec3  iceLight(q, N, V, S, E, sky, ice, dist)                 radiance beside the matte part; E sunlight with shadow, sky from reflect(-V,N)
//   void  crustParts(q, pixel, snow, ice, albedo)                  the borders between frost, ice and dust, drawn finer than the tiles know them
//   void  crustSurface(q, up, V, pixel, snow, ice, N, albedo, rough)     a moon without air: frost and clear ice one sees into
//   vec3  crustLight(q, N, up, V, S, E, base, snow, ice, dist)     radiance beside the matte part: light that went through the ice
//   void  bergSurface(p, up, step, pixel, snow, blue, light, N, albedo, ice, rough)   an iceberg: p metres in its own axes, step of its mesh
//   kIceSea   colour (linear) of small floating ice for the sea: mix(water, kIceSea, ice)
#include "Layer.h"
#include <cmath>

namespace genesis::world {

/// The eye on the lattice of the small things: it repeats every 64 m, so floats stay exact to a hundredth of a millimetre.
inline aiverse::render::float3 iceAt(const Frame& f) {
    const auto wrap=[](double v) { return float(v-std::floor(v/64)*64); };
    return {wrap(f.eye.x),wrap(f.eye.y),wrap(f.eye.z)};
}

inline constexpr const char* kIceGlsl=R"(
// A phone (ICE_LEAN 1) looks at the eight nearest cells instead of twenty-seven and takes fewer scales.
#ifndef ICE_LEAN
#define ICE_LEAN 0
#endif
const vec3 kIceSea=vec3(.60,.66,.71);
uint iceHash(ivec3 p,uint s){ uvec3 q=uvec3(p); uint h=s*0x9E3779B1u; h=(h^q.x)*0x85EBCA77u; h^=h>>15; h=(h^q.y)*0xC2B2AE3Du; h^=h>>13; h=(h^q.z)*0x27D4EB2Fu; h^=h>>16; return h*0x165667B1u^(h>>11); }
vec3 ice3(uint h){ return vec3(h&1023u,(h>>10)&1023u,(h>>20)&1023u)/1023.; }
bool iceCut(float height,float ice,vec3 way,vec3 up){ vec3 n=cross(dFdx(way),dFdy(way)); return ice>.001&&height<-.6&&abs(dot(n,up))<.6*length(n); }
// The two nearest seeds of a lattice with `per` cells a metre. xy: way to them, z: hash of the nearest, w: hash of the pair.
vec4 iceCells(vec3 q,float per,uint s,out vec3 to){ vec3 x=q*per, i=floor(x), f=x-i; int wrap=int(64.*per)-1; float d1=9., d2=9.; uint a=0u, b=0u; to=vec3(0);
#if ICE_LEAN
  ivec3 low=ivec3(floor(f-.5));
  for(int z=0;z<2;z++) for(int y=0;y<2;y++) for(int k=0;k<2;k++){ ivec3 o=low+ivec3(k,y,z);
#else
  for(int z=-1;z<2;z++) for(int y=-1;y<2;y++) for(int k=-1;k<2;k++){ ivec3 o=ivec3(k,y,z);
#endif
    uint h=iceHash((ivec3(i)+o)&wrap,s); vec3 e=vec3(o)+.5+(ice3(h)-.5)*.8-f; float d=dot(e,e); if(d<d1){ d2=d1; b=a; d1=d; a=h; to=e; } else if(d<d2){ d2=d; b=h; } }
  return vec4(sqrt(d1),sqrt(d2),float(a>>12&4095u)/4095.,float((a+b)>>12&4095u)/4095.); }
// White fractures and bubbles inside clear ice, seen at a depth below the surface. 0 clear, 1 white.
float iceInside(vec3 q,vec3 up,float pixel){ float w=0.; vec3 to;
  for(int k=ICE_LEAN;k<3;k++){ float per=k==0?.5:k==1?2.:8., on=smoothstep(8.,24.,1./(per*pixel)); if(on<=0.) break; vec4 c=iceCells(q+sin(q.yzx*per*3.1)*.10/per+sin(q.zxy*per*7.3)*.04/per,per,uint(811+k),to); float gap=(c.y-c.x)/per, fine=max(.0012/per,pixel*.8); w=max(w,on*step(.45,c.w)*(exp(-gap*gap/(fine*fine))*(k==0?.35:.85)+exp(-gap*per*22.)*(k==0?.08:.26)*c.w)); }
  float on=ICE_LEAN==1?0.:smoothstep(3.,8.,1./(64.*pixel)); if(on>0.){ vec4 c=iceCells(q,64.,817u,to); float s=.10+.16*c.z; w=max(w,on*.8*step(fract(c.z*37.),.20)*smoothstep(s,s*.5,c.x)); }
  return w; }
void iceSurface(vec3 q,vec3 up,float pixel,float height,float snow,float ice,inout vec3 N,inout vec3 albedo,inout float rough){
  float on=clamp(max(snow,ice),0.,1.); if(on<=0.) return; float lean=1.-dot(N,up), wall=smoothstep(.12,.5,lean)*(1.-smoothstep(1e5,2e5,height));
  if(ice>.1) albedo=mix(albedo,vec3(.78,.86,.90),iceInside(q-up*.02,up,pixel)*.7*ice);
  albedo=mix(albedo,mix(vec3(.30,.56,.68),vec3(.62,.77,.83),smoothstep(0.,4.,height)),wall*.6*on);      // a wall is old ice without snow
  albedo*=1.+wall*smoothstep(1.,4.,height)*(1.-smoothstep(1e4,2e4,height))*(.09*sin(height*1.7+sin(dot(q,vec3(.11,.13,.07))))+.06*sin(height*4.9));   // years of snow in the cliff of a berg
  albedo*=mix(vec3(1),mix(vec3(.42,.66,.74),vec3(1),smoothstep(-.02,.16,height)),wall);                  // wet at the water line
  rough=mix(rough,mix(.85,.12,ice),on);
  // Grains: each scale waits until it is wide enough to be seen.
  for(int k=0;k<3-2*ICE_LEAN;k++){ float per=k==0?64.:k==1?256.:1024., w=smoothstep(2.,6.,1./(per*pixel))*mix(1.,.12,ice)*on; if(w<=0.) break; vec3 to; vec4 c=iceCells(q,per,uint(781+k),to); vec3 b=-to+up*dot(to,up); N=normalize(N+b*w*(k==0?.35:.6)); albedo*=1.+w*((smoothstep(0.,.25,c.y-c.x)-.8)*.20+(c.z-.5)*.14); } }
// Smooth noise with its slope, solid: walls, tops and undersides are all cut from the same block, so nothing is stretched over them.
vec4 iceNoise(vec3 x,uint s){ const mat3 turn=mat3(.36,.48,-.8,-.8,.6,0.,.48,.64,.6); x=turn*x+float(s%7u)*3.7; vec3 i=floor(x), w=x-i, u=w*w*w*(w*(w*6.-15.)+10.), du=30.*w*w*(w*(w-2.)+1.); ivec3 c=ivec3(i); float v[8]; vec3 g[8]; for(int k=0;k<8;k++){ ivec3 o=ivec3(k&1,(k>>1)&1,k>>2); g[k]=ice3(iceHash(c+o,s))*2.-1.; v[k]=dot(g[k],w-vec3(o)); }
  float k1=v[1]-v[0], k2=v[2]-v[0], k3=v[4]-v[0], k4=v[0]-v[1]-v[2]+v[3], k5=v[0]-v[2]-v[4]+v[6], k6=v[0]-v[1]-v[4]+v[5], k7=-v[0]+v[1]+v[2]-v[3]+v[4]-v[5]-v[6]+v[7];
  vec3 m=mix(mix(mix(g[0],g[1],u.x),mix(g[2],g[3],u.x),u.y),mix(mix(g[4],g[5],u.x),mix(g[6],g[7],u.x),u.y),u.z);
  return 1.5*vec4(v[0]+u.x*k1+u.y*k2+u.z*k3+u.x*u.y*k4+u.y*u.z*k5+u.z*u.x*k6+u.x*u.y*u.z*k7,(m+du*vec3(k1+u.y*k4+u.z*k6+u.y*u.z*k7,k2+u.z*k5+u.x*k4+u.z*u.x*k7,k3+u.x*k6+u.y*k5+u.x*u.y*k7))*turn); }
// Ice of a moon without air. Clear ice is seen through a surface that ions and dust have made dull: what stands in it lies at two
// depths and moves against the surface as the eye does. The grains of frost are those of the snow in Macro.h.
// Frost, clear ice and dust part along single grains, finer than the tiles know: each share is drawn to a border, and the colour goes
// with it (frost and ice are about so much brighter than the dust between them).
void crustParts(vec3 q,float pixel,inout float snow,inout float ice,inout vec3 albedo){
  float s=clamp(snow+ice,0.,1.), free=4.*s*(1.-s), mixed=4.*ice*(1.-ice); if(max(free,mixed)<.02) return;
  float n=0., a=.30, t, c; for(int k=0;k<6-3*ICE_LEAN;k++){ float per=k==0?1.3:k==1?4.1:k==2?13.:k==3?41.:k==4?130.:430., on=smoothstep(2.5,6.,1./(per*pixel)); if(on<=0.) break; n+=iceNoise(q*per,uint(877+k)).x*a*on; a*=1.12; }
  t=smoothstep(.15,.85,s+n*free*.75); c=smoothstep(.15,.85,ice+n*mixed*.75); const vec3 r=vec3(1.1,1.35,1.6);
  albedo*=(1.+t*r)/(1.+s*r); ice=min(c,t); snow=t-ice; }
void crustSurface(vec3 q,vec3 up,vec3 V,float pixel,float snow,float ice,inout vec3 N,inout vec3 albedo,inout float rough){
  if(ice>.05){ vec3 T=refract(-V,normalize(mix(up,N,.5)),1./1.31); float l=dot(albedo,vec3(.3,.59,.11)), w=0.;
    for(int k=0;k<2-ICE_LEAN;k++){ float d=k==0?.003:.035; w=max(w,iceInside(q+T*d,up,pixel)*(k==0?1.:.6)); }
    vec4 n=iceNoise(q*2.3+T*.1,873u), m=iceNoise(q*31.+T*.2,874u); float cloud=smoothstep(-.35,.55,n.x+.5*m.x*smoothstep(2.,6.,.03/pixel));
    vec3 c=mix(l*vec3(.58,.76,.88),l*vec3(.92,1.04,1.10),cloud); c=mix(c,vec3(max(l*1.7,.45))*vec3(.94,1.,1.04),w*mix(.12,.6,smoothstep(-.25,.45,m.y+n.y))); albedo=mix(albedo,c,ice); }
  rough=mix(.92,.42,ice); }
vec3 crustLight(vec3 q,vec3 N,vec3 up,vec3 V,vec3 S,vec3 E,vec3 base,float snow,float ice,float dist){
  float mu=dot(N,S), on=clamp(snow+ice,0.,1.), wrap=max((mu+.5)/1.5,0.)-max(mu,0.), day=max(dot(up,S),0.);
  vec3 L=base*E*(wrap*mix(vec3(.36,.42,.48),vec3(.50,.80,1.),ice)+day*mix(vec3(.05,.06,.07),vec3(.09,.15,.19),ice))*on;      // a side turned from the star glows with what came through
  vec3 H=normalize(V+S); float F=.02+.98*pow(1.-max(dot(V,H),0.),5.); L+=E*ice*F*step(0.,mu)*(pow(max(dot(N,H),0.),22.)*2.2+pow(max(dot(N,H),0.),160.)*3.);
  if(snow>.3&&dist<8.){ float per=dist<.35?1024.:dist<1.6?256.:64.; vec3 x=q*per, i=floor(x), f=x-i; uint h=iceHash(ivec3(i)&(int(64.*per)-1),771u); vec3 r=ice3(h); if(r.x>.965){ vec3 m=normalize(N+(ice3(h*31u+7u)-.5)*1.5);   // crystals that happen to face the star
    L+=E*pow(max(dot(m,H),0.),260.)*smoothstep(.42,.05,length(f-.5))*1.3*(.3+.7*r.y)*smoothstep(8.,3.,dist)*snow; } }
  return L; }
// p: metres in the axes of the berg, y above the still sea. step: of its mesh. snow, blue, light: IcebergShape::Look. ice comes back as the share of clear ice for iceLight().
void bergSurface(vec3 p,vec3 up,float step_,float pixel,float snow,float blue,float light,inout vec3 N,out vec3 albedo,out float ice,out float rough){
  vec3 G=N, bump=vec3(0); float shells=0., wall=1.-smoothstep(.45,.85,dot(N,up)), wet=smoothstep(.5,-.4,p.y);
  // What the mesh is too coarse for: the same broken shells, smaller and smaller.
  float rough_=smoothstep(-.35,.45,iceNoise(p*.09,859u).x+.6*iceNoise(p*.41,860u).x), l=min(step_*4.,4.); for(int k=0;k<9;k++){ float on=smoothstep(2.,5.,l/pixel)*(1.-smoothstep(2.,4.,l/step_)*.999); if(l<pixel*2.||l<.004) break; vec4 n=iceNoise(p/l+float(k)*17.3,uint(831+k)); float a=l>.25?.16:l>.03?.12:.07; a*=mix(.18,1.,k<2?rough_:1.-rough_*.5); bump-=mix(n.yzw*.6,sign(n.x)*n.yzw*smoothstep(0.,.10,abs(n.x)),rough_)*a*on*mix(1.,.22,snow); shells+=(.3-abs(n.x))*on*.4*rough_; l*=.47; }
  N=normalize(G+(bump-G*dot(bump,G)));
  // Years of snow: bands along the walls, whiter and bluer, bent a little; meltwater leaves streaks that follow the fall.
  float bend=iceNoise(p*.021,861u).x*3.+iceNoise(p*.13,862u).x*.5, y=p.y+bend, band=0.; for(int k=0;k<3;k++){ float t=k==0?2.6:k==1?.7:.19; band+=iceNoise(vec3(p.x*.02,y,p.z*.02)/t*vec3(1,1,1),uint(864+k)).x*smoothstep(2.,5.,t/pixel)*(k==0?.6:.5); }
  float streak=iceNoise(vec3(p.x,p.y*.07,p.z)*1.7,868u).x*smoothstep(2.,5.,.6/pixel)+iceNoise(vec3(p.x,p.y*.07,p.z)*7.,869u).x*smoothstep(2.,5.,.14/pixel)*.6, blot=iceNoise(p*.35,870u).x;
  float b=clamp(blue+wall*(.16+band*.75+streak*.22)*(1.-wet*.6)+blot*.12,0.,1.); snow*=1.-smoothstep(.25,.0,p.y);
  vec3 firn=vec3(.74,.785,.825), white=vec3(.60,.70,.765), deep=mix(vec3(.17,.43,.58),vec3(.34,.60,.70),clamp(.5+blot*.6,0.,1.)); vec3 c=mix(white,deep,b*.85);
  if(b>.2) c=mix(c,vec3(.75,.84,.89),iceInside(p-up*.02,up,pixel)*.6*b);
  c*=1.+.22*clamp(light+shells*.8,-1.,1.); c=mix(c,vec3(.10,.34,.48),smoothstep(-.35,-1.1,light+shells*.5)*.5);      // light that has gone deep comes back blue
  albedo=mix(c,firn*(1.+.05*blot),snow); albedo*=mix(vec3(.62,.80,.86),vec3(1),smoothstep(-.1,.7,p.y)); ice=(1.-snow)*mix(.35,1.,b); rough=mix(.85,.16,ice); }
vec3 iceLight(vec3 q,vec3 N,vec3 V,vec3 S,vec3 E,vec3 sky,float ice,float dist){
  vec3 H=normalize(V+S); float nh=max(dot(N,H),0.), nv=max(dot(N,V),.02), F=.02+.98*pow(1.-nv,5.);
  vec3 L=sky*F*.75*ice+E*pow(nh,mix(28.,420.,ice))*mix(.035,1.1,ice)*(.04+.96*pow(1.-max(dot(V,H),0.),5.))*4.;
  if(ice<.6&&dist<14.){ float per=dist<1.2?512.:dist<4.?128.:64.; vec3 x=q*per, i=floor(x), f=x-i; uint h=iceHash(ivec3(i)&(int(64.*per)-1),771u); if(ice3(h).x>.90){ vec3 m=normalize(N+(ice3(h*31u+7u)-.5)*1.5);   // single crystals that happen to face the sun
    L+=E*pow(max(dot(m,H),0.),500.)*smoothstep(.5,.1,length(f-.5))*9.*smoothstep(14.,7.,dist)*(1.-ice); } }
  return L; }
)";

} // namespace genesis::world
