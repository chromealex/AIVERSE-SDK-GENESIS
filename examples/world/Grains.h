#pragma once
// Grains as whole bodies for the shaders of ground and of streets: at their own heights, turned every way, cut by the ray of the eye. No textures.
// Macro.h lays loose ground with them, Pave.h the stones of asphalt and concrete. Needs MC_STEPS: how many places along a ray are looked at.
namespace genesis::world {
inline constexpr const char* kGrainGlsl=R"glsl(
uvec2 mcDice(ivec2 c,uint k){ uint h=(uint(c.x)*0x9E3779B1u)^(uint(c.y)*0x85EBCA77u+k); h^=h>>15; h*=0x2C1B3C6Du; h^=h>>12; h*=0x297A2D39u; h^=h>>15; uint g=(h^0x9E3779B9u)*0xC2B2AE3Du; g^=g>>14; g*=0x27D4EB2Fu; g^=g>>16; return uvec2(h,g); }
vec4 mcBytes(uint h){ return vec4(uvec4(h,h>>8,h>>16,h>>24)&255u)/255.; }
struct McHit { float t; vec3 n; uvec2 id; float r, z; };
float mcPitch=8.;        // metres of a block that a whole number of cells fills
#ifdef MC_SEAT
// Loose ground (Macro.h). A grain has the height the dice gave it only as long as it touches what lies under it; mcSeat 1: single stones, each lies on the ground
// at its own place, mcFloor(), sunk into it by a part of its own height; 2: the uppermost of a pile, never higher than half its height over the pile. mcGrow: grains
// that only just had room, by the share `keep`, are smaller: where the share falls they dwindle and none is cut. mcFoot: how near the ground under the ray is to a stone.
int mcSeat=0; float mcGrow=0.,mcFoot=0.; float mcFloor(ivec2 block,vec2 p);
#endif
// Grains of one size along the ray o + v t, t from a to b; keeps the last one the ray leaves, which is the first the eye meets.
// angular: how deep faces are cut into them; below nothing: only whether something stands in the way, asked of balls that much smaller, for a shadow of half
// a millimetre does not tell the faces that threw it, and they are the dearest part of a grain.
void mcPile(ivec2 block,float cell,float keep,vec2 wide,vec2 lies,float angular,float flat_,uint key,vec3 o,vec3 v,float a,float b,inout McHit hit){
  float n=floor(mcPitch/cell+.5); cell=mcPitch/n; ivec2 start=block*int(n); float top=lies.y+wide.y,low=lies.x-wide.y*.5; o/=cell; float t0=max(a/cell,(low-o.z)/v.z),t1=min(b/cell,(top-o.z)/v.z); if(t1<=t0||max(hit.t,a)>=(top-o.z)/v.z*cell) return;
  // What has been looked at a step before is not asked again, and what cannot come before the grain that is there is left as soon as that is known: the same picture for less.
  vec2 was=vec2(1e6); int steps=int(clamp(ceil((t1-t0)*length(v.xy)/.8),1.,float(MC_STEPS)));
  for(int s=0;s<steps;s++){ float ts=mix(t1,t0,(float(s)+.5)/float(steps)); if(hit.t>0.&&hit.t/cell>ts+(t1-t0)/float(steps)) break; vec2 c0=floor(o.xy+v.xy*ts-.5),past=was; was=c0; if(c0==past) continue;
    for(int k=0;k<4;k++){ vec2 c=c0+vec2(k&1,k>>1),off=c-past; if(min(off.x,off.y)>-.5&&max(off.x,off.y)<1.5) continue; uvec2 id=mcDice(ivec2(c)+start,key); vec4 e=mcBytes(id.x),g=mcBytes(id.y); if(g.w>keep) continue;
      float r=mix(wide.x,wide.y,e.x*e.x); if(angular<0.) r*=-angular; vec3 m=vec3(c+.5+(e.yz-.5)*.62,mix(lies.x,lies.y,e.w));
      // Turned by a quaternion; flat ones lie rather than stand.
      vec4 q=vec4(g.xyz*2.-1.,.9+flat_); q.xz*=1.-.6*flat_; q=normalize(q); vec3 shape=vec3(1.,1.-.45*g.y*flat_-.18*g.x,1.-.62*flat_-.22*g.z*(1.-flat_)).xzy;
      #define MCQ(x) ((x)+2.*cross(cross((x),q.xyz)+q.w*(x),q.xyz))
#ifdef MC_SEAT
      if(mcGrow>0.) r*=smoothstep(0.,mcGrow,keep-g.w);
      if(mcSeat>0){ vec2 to=o.xy-m.xy; if(abs(to.x*v.y-to.y*v.x)>r*1.6*max(length(v.xy),1e-3)) continue;
        float tall=length(shape.xzy*MCQ(vec3(0,0,1)))*r/(angular<0.?-angular:1.);      // half its height as it lies
        if(mcSeat==1){ m.z=mcFloor(block,m.xy*cell)/cell; if(angular>=0.) mcFoot=max(mcFoot,1.-smoothstep(r*.7,r*1.6,length(to+v.xy*((m.z-o.z)/v.z)))); m.z+=tall*mix(.50,.15,e.w); } else m.z=min(m.z,tall*.45-.05); }
#endif
      vec3 w=o-m,c1=w-v*dot(w,v); float over=r*r*1.02-dot(c1,c1); if(over<0.||(sqrt(over)-dot(w,v))*cell<=max(hit.t,a)) continue;      // past its ball, or all of the ball behind the grain that is there
      vec3 R=r*shape;
      vec3 Q=MCQ(w)/R,D=MCQ(v)/R; Q=Q.xzy; D=D.xzy; vec3 RR=R.xzy; float A=dot(D,D),B=dot(Q,D),C=dot(Q,Q)-1.,d=B*B-A*C; if(d<=0.) continue; d=sqrt(d); float in_=(-B-d)/A,out_=(-B+d)/A; vec3 face=vec3(0); if(out_*cell<=max(hit.t,a)) continue;
      if(angular<0.){ if(out_<=t1+2.){ hit.t=out_*cell; hit.id=id; } continue; }
      if(angular>0.){ vec4 z=mcBytes(id.x*0x9E3779B1u^id.y); for(int f=0;f<6;f++){ float h=6.2831853*(z[f&3]+float(f)*.31),y=1.-(float(f)+.5+(g[f&3]-.5)*.9)/3.; vec3 pn=vec3(sqrt(max(1.-y*y,0.))*vec2(cos(h),sin(h)),y); float l=dot(pn,D),k_=(mix(1.02,.55+.33*z[(f+1)&3],angular)-dot(pn,Q))/l; if(l>0.){ if(k_<out_){ out_=k_; face=pn; } } else in_=max(in_,k_); } }
      if(out_<=in_||out_*cell<=max(hit.t,a)||out_>t1+2.) continue;
      vec3 P=Q+D*out_,N=dot(face,face)>0.?normalize(mix(P,face,.55+.4*angular)):P; N=(N/RR).xzy; vec4 u=vec4(-q.xyz,q.w); N=normalize(N+2.*cross(cross(N,u.xyz)+u.w*N,u.xyz)); hit=McHit(out_*cell,N,id,r*cell,(o.z+v.z*out_)*cell); } } }
// The same on a lattice turned by the angle of a triangle 3, 4, 5, which meets the blocks of 8 m again every 1.6 m: two such piles have no rows in common.
void mcPileTurned(ivec2 block,float cell,float keep,vec2 wide,vec2 lies,float angular,float flat_,uint key,vec3 o,vec3 v,float a,float b,inout McHit hit){
  const mat2 T=mat2(.6,-.8,.8,.6); McHit h=hit; mcPitch=1.6; mcPile(ivec2(3*block.x+4*block.y,3*block.y-4*block.x),cell,keep,wide,lies,angular,flat_,key,vec3(T*o.xy,o.z),vec3(T*v.xy,v.z),a,b,h); mcPitch=8.; if(h.t!=hit.t){ h.n.xy=h.n.xy*T; hit=h; } }
)glsl";
} // namespace genesis::world
