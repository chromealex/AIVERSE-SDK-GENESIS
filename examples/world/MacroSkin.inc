// Written by tools/macro/skin.py from examples/atlas/macro.js. Do not edit.
R"glsl(// Broken surface between the picture and the grains: slopes of the same steepness at every size, on the engine's lattice noise. xy: slope, z: height, -1 to 1.
#ifndef MC_POPULATIONS
#define MC_POPULATIONS 3
#endif
int macroMost=3; float macroShade=1.;   // a card that is behind: fewer populations, no shadows of grains
uvec4 macroStir(uvec4 x){ x^=x>>16u; x*=0x7feb352du; x^=x>>15u; x*=0x846ca68bu; return x^(x>>16u); }
vec3 macroGrit(uint seed,ivec2 block,vec2 p,float first,float px){ vec3 sum=vec3(0); float size=first, much=1.; ivec2 start=block*int(floor(8./first+.5));
  int most=first>0.?9:0;      // always 9, but no compiler knows: Direct3D's would write them all out
  for(int j=0;j<most;j++){ float fade=1.-smoothstep(.18,.5,px/size); if(fade<=0.) break; vec2 q=p/size, c=floor(q), f=q-c, w=f*f*f*(f*(f*6.-15.)+10.), d=30.*f*f*(f*(f-2.)+1.); ivec2 at=ivec2(c)+start; uint h=seed+uint(j)*977u;
    // The four corners at once, the numbers of macroHash(h,at,0u).
    uvec4 k=uvec4(at.x,at.x+1,uvec2(at.y,at.y+1)^0xa942d51bu); k=macroStir(k); k=macroStir(h^k.xyxy^k.zzww^macroMix32(0u)); vec4 v=vec4(k>>8u)*(2./16777215.)-1.;
    float a=v.x, b=v.y, e=v.z, g=v.w, m=a-b-e+g; sum+=vec3((vec2(b-a,e-a)+m*w.yx)*d,(a+(b-a)*w.x+(e-a)*w.y+m*w.x*w.y)*.45)*much*fade; size*=.5; start*=2; much*=.78; }
  return sum; }
// i: which of the materials; dx, dy: metres of the chart a pixel covers; toward: to the eye; sun: to the star.
// close: 0 leaves the grains to a picture of them, 1 draws them. alb, n, rough: what the larger relief gives, changed in place; lit: share of starlight left by neighbouring grains.
void macroSkin(int i,ivec2 block,vec2 p,vec2 dx,vec2 dy,float close,vec3 toward,vec3 sun,inout vec3 alb,inout vec3 n,inout float rough,out float lit){
  lit=1.; float px=max(max(length(dx),length(dy)),1e-7); if(px>.006) return; vec4 A=uMcA[i], T=uMcT[i], metric=vec4(1,1,A.xy); uvec4 keys=uMcK[i]; vec2 s=vec2(0); float tone=0.;
  int three=int(min(A.x*1e9,3.));   // always 3, but only the uniform knows: a loop the compiler cannot unroll holds one copy of a long function, and Metal builds it in seconds, not minutes
  for(int l=0;l<int(T.z);l++){ vec4 a=uMcL[(i*3+l)*3], b=uMcL[(i*3+l)*3+1]; float c=uMcL[(i*3+l)*3+2].x; int kind=int(a.x)&7, u=int(a.y), v=int(a.z); bool along=a.x>7.5;
    float size=min(1./a.y,1./a.z), fade=smoothstep(1.,3.,2.*a.w*size/px); if(fade<=0.) continue; float e=max(px*.7,size*.04); uint seed=uint(b.z);
    vec3 f=vec3(0); for(int j=0;j<three;j++) f=vec3(f.yz,mgMorphField(p+vec2(j==1?e:0.,j==2?e:0.),kind,u,v,a.w,b.x,b.y,seed,along,fade));
    s+=b.w*vec2(f.y-f.x,f.z-f.x)/e; tone+=c*(f.x-.4*fade); }
  vec2 grit=uMcL[i*9+2].yz; if(grit.x>0.){ vec3 r=macroGrit(keys.x,block,p,grit.y,px); s+=r.xy*grit.x*n.z; tone+=r.z*grit.x*.9; }
  vec3 h=vec3(-s,1); alb=clamp(alb*(1.+tone),0.,1.);
  MacroRayHit hit; hit.grainHit=false; hit.hit=false; hit.uv=p; hit.visibility=0.; hit.localMetric=vec2(0); hit.localFootprint=0.; hit.grainCell=ivec2(0); hit.sunVisibility=1.; vec2 gx=dx, gy=dy;
  // Loose matter is a mixture: up to three populations of grains of the engine lie in one another, the higher one is seen. Snow (T.w) is of
  // rounded grains frozen together: light goes through them, so their sides differ little.
  float soft=T.w, blend=0.; bool mixed=(keys.w&255u)==10u;
  if(A.w>0.&&close>0.&&px<uMcG[i].x*1.5){ vec2 q=vec2(px,0); float top=-1.;
    for(int k=0;k<(mixed?min(min(three,macroMost),MC_POPULATIONS):1);k++){ float cells=mixed?floor(A.w/(k==0?1.:soft>0.?(k==1?1.35:.72):(k==1?1.35:.62))+.5):A.w, big=A.w/cells; if(px>uMcG[i].x*big*1.5) continue; uvec4 K=keys; if(k>0) K.x+=uint(k)*7919u; macroPlanes=mixed&&k>0?0u:5u;
      macroStart=block*int(cells);
      MacroRayHit one=macroTraceGrains(vec3(p,0),vec3(0,0,1),p,vec3(q,0),vec3(q.yx,0),q,q.yx,vec3(0),true,1e9,mat4(1),metric,K,uMcG[i]*big,vec4(uMcS[i].x,k==1&&soft==0.?.4:uMcS[i].y,1,0),vec4(toward,1),sun,T.x*macroShade);
      if(one.grainHit&&one.rayMetres>top){ top=one.rayMetres; hit=one; blend=smoothstep(2.,7.,uMcG[i].x*big/px); } }
    if(hit.grainHit){ h=vec3(hit.normal.xy+h.xy*(1.-hit.visibility)*hit.normal.z,hit.normal.z); float seen=close*(mixed?smoothstep(.8,3.,uMcG[i].x/px):1.); hit.visibility*=seen; h=mix(vec3(-s,1),h,seen*(1.-soft)); float w=max(1.,hit.localFootprint/px); gx*=w; gy*=w;
      if(mixed){ vec3 r=macroGrit(keys.x+5u,block,p,.0005,px); if(soft<=0.){ h.xy+=r.xy*.3*seen*h.z; alb*=1.+r.z*.3*seen; }   // worn grains are pitted, not polished
        else { h.xy=(h.xy+r.xy*.22*seen)*mix(1.,.75,seen); alb*=mix(vec3(1),mix(vec3(.80,.88,.96),vec3(1.03),smoothstep(0.,uMcG[i].w*1.2,top)+r.z*.25),seen*blend); } } }
    else if(soft>0.) alb*=mix(vec3(1),vec3(.74,.84,.95),close*smoothstep(2.,7.,uMcG[i].x/px));
    lit=mix(1.,hit.sunVisibility,(1.-soft)*.72*close*blend); }   // the shadow of a grain of one pixel would be a black dot
  alb=macroGrainAlbedo(alb,hit,gx,gy,metric,uMcB[i],keys,vec4(uMcS[i].zw,T.x,0));
  float metal=0.; macroApplyCoating(alb,rough,metal,keys.z>>24u,macroCoatingWeight(p,dx,dy,metric,keys)); rough=macroRefineRoughness(rough,macroMicrofacetField(p,dx,dy,metric,keys).x);
  h=normalize(h); vec3 t=normalize(vec3(n.z,0,-n.x)), b=cross(n,t); n=normalize(t*h.x+b*h.y+n*h.z);   // onto the larger relief
  // A few crystals of snow lie so that they throw the star at the eye.
  if(soft>0.){ float e=ceil(log2(max(px*1.4/.0004,1.))), size=.0004*exp2(e); if(size<.0066){ vec2 q=p/size,c=floor(q); ivec2 at=ivec2(c)+block*int(8./size+.5); uint k=keys.x+uint(e)*131u; float a=6.2831853*macroHash(k,at,31u), l=.75*sqrt(macroHash(k,at,32u));
    vec3 f=normalize(t*(l*cos(a))+b*(l*sin(a))+cross(t,b)), half_=normalize(toward+sun); float g=smoothstep(.985,.995,dot(f,half_))*(1.-smoothstep(.12,.3,length(q-c-.5)))*step(macroHash(k,at,33u),.6); n=normalize(mix(n,half_,g)); rough=mix(rough,.12,g); alb=mix(alb,vec3(1),g*.6); } }
}
)glsl"
