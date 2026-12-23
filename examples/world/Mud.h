#pragma once
// The bed of the sea from half a metre down to a few millimetres, worked out for every pixel: the tiles of the ground carry only
// what is larger. Soft ground of the deep is never smooth: animals dig holes in it, heap up mounds, plough it on their way
// and leave stars round the hole they feed from. Everything is measured in three dimensions, so no slope stretches it.
//
// seaMud(): m metres on a lattice of 64 that repeats without a seam, up and n in the same axes, px metres to a pixel, deep metres of
// water, hard the share of bare rock. alb and n are changed in place.
namespace genesis::world {
inline constexpr const char* kMudGlsl=R"glsl(
#ifndef MUD_FINE
#define MUD_FINE 8        /* sizes of ripples, each half the one before; a phone takes 3 and leaves out the finest tracks */
#endif
uint mudHash(ivec3 c,uint s){ uvec3 q=uvec3(c)*uvec3(0x9E3779B1u,0x85EBCA77u,0xC2B2AE3Du); uint h=q.x^q.y^q.z^(s*0x27D4EB2Fu); h^=h>>15; h*=0x2C1B3C6Du; h^=h>>12; h*=0x297A2D39u; return h^(h>>15); }
// The same for four corners at once, as -1..1. No array and no loop: a phone keeps an array that is read by a counted index in slow memory.
vec4 mudFour(uvec4 h){ h^=h>>15; h*=0x2C1B3C6Du; h^=h>>12; h*=0x297A2D39u; h^=h>>15; return vec4(h&65535u)/32767.5-1.; }
// Smooth noise of -1..1 on cells of l metres and its slope to a metre.
vec4 mudNoise(vec3 m,float l,uint s){
  ivec3 w=ivec3(int(64./l+.5)-1); vec3 q=m/l,c=floor(q),f=q-c,u=f*f*f*(f*(f*6.-15.)+10.),d=30.*f*f*(f*(f-2.)+1.); ivec3 b=ivec3(c);
  const uvec3 K=uvec3(0x9E3779B1u,0x85EBCA77u,0xC2B2AE3Du); uvec3 A=uvec3(b&w)*K,B=uvec3((b+1)&w)*K; uvec4 yz=uvec4(A.y^A.z,B.y^A.z,A.y^B.z,B.y^B.z)^(s*0x27D4EB2Fu);
  vec4 V=mudFour(yz^A.x),W=mudFour(yz^B.x)-V;      // the corners with the lesser x, and the way from them to the greater: y and z by x, y, z, w
  float a=V.x,x=W.x,y=V.y-a,z=V.z-a,h=W.y-x,k=a-V.y-V.z+V.w,e=W.z-x,t=x-W.y-W.z+W.w;
  return vec4(a+x*u.x+y*u.y+z*u.z+h*u.x*u.y+k*u.y*u.z+e*u.z*u.x+t*u.x*u.y*u.z,d*vec3(x+h*u.y+e*u.z+t*u.y*u.z,y+k*u.z+h*u.x+t*u.z*u.x,z+e*u.x+k*u.y+t*u.x*u.y)/l); }
// A furrow along the line where a noise is nought: wide metres across, with a low bank on both sides.
void mudTrail(vec3 m,vec3 up,float l,uint s,float wide,float much,inout vec3 slope,inout float tone){
  if(much<=0.) return; float there=mudNoise(m+17.3,l*2.,s+9u).x; there=smoothstep(.10,.40,there)*much; if(there<=0.) return;
  vec4 q=mudNoise(m,l,s);
#if MUD_FINE>5
  vec4 w=mudNoise(m,l*.23,s+5u); q.x+=w.x*.10; q.yzw+=w.yzw*.10; wide*=1.+.35*w.x;      /* nobody walks a smooth curve */
#endif
  vec3 g=q.yzw-up*dot(q.yzw,up); float k=length(g); if(k<.02/l) return; float d=q.x/k/wide; if(abs(d)>3.) return;
  float e=exp(-d*d),o=abs(d)-1.55,r=exp(-o*o*5.);                              // furrow and banks
  slope+=g/k*(2.*d*e*.42-sign(d)*10.*o*r*.07)*there; tone+=(r*.06-e*.11)*there; }
// What is dug and heaped up: one thing in a cell of l metres.
void mudWorks(vec3 m,vec3 up,float l,uint s,float px,float much,inout vec3 slope,inout float tone,inout float dark){
  float see=much*smoothstep(1.5,4.,l*.04/px); if(see<=0.) return; ivec3 w=ivec3(int(64./l+.5)-1); vec3 q=m/l-.5,c=floor(q),f=q-c; ivec3 b=ivec3(c);
  for(int i=0;i<8;i++){ ivec3 o=ivec3(i&1,(i>>1)&1,i>>2); if(abs(dot(f-vec3(o),up))>.37+.25*(abs(up.x)+abs(up.y)+abs(up.z))) continue; uint h=mudHash((b+o)&w,s); float kind=float(h&1023u)/1023.; if(kind>.86) continue;
    vec3 r=vec3(h>>10&127u,h>>17&127u,h>>24&127u)/127.; vec3 t=f-vec3(o)-(r-.5)*.5; float off=dot(t,up); if(abs(off)>.36) continue; t-=up*off; float on=see*smoothstep(.36,.26,abs(off)),d=length(t); if(d>.5) continue; vec3 dir=t/max(d,1e-4);
    if(kind<.52){                                                                // a hole with what was thrown out round it
      float a=.013+.022*r.x*r.x,x=d/a*(1.+.18*sin(atan(dot(t,cross(up,vec3(.6,.64,.48))),t.y)*3.+r.y*9.)); if(x<4.){ float rim=exp(-(x-1.5)*(x-1.5)*2.2); slope+=dir*(-(x-1.5)*4.4*rim*.22)*on; dark=max(dark,smoothstep(1.2,.5,x)*on); tone+=rim*.10*on; } }
    else if(kind<.68){                                                           // a mound, often with a mouth on its top
      float a=.10+.13*r.y,x=d/a; if(x<1.){ float y=1.-x*x; slope+=dir*(-4.*x*y*.5)*on; tone+=y*y*.10*on; if(r.z>.4) dark=max(dark,smoothstep(.13,.07,x)*on); } }
    else if(kind<.74){                                                           // a star: the marks of a long tongue round its hole
      vec3 e=normalize(cross(up,vec3(.31,.83,.47))),z=cross(up,e); float a=atan(dot(t,z),dot(t,e)),n=5.+floor(r.x*7.),R=.20+.22*r.y,x=d/R; if(x<1.){ float side=abs(fract(a*.159155*n+r.z)-.5)*6.28318*d/n,k=smoothstep(.032,.012,side)*smoothstep(.12,.22,x)*smoothstep(1.,.75,x);
        tone-=k*.24*on; dark=max(dark,smoothstep(.09,.05,x)*on); } }
    else { float a=.03+.05*r.y,x=d/a; if(x<1.) { float y=1.-x*x; slope+=dir*(-2.*x*1.1)*on*smoothstep(1.,.8,x); tone-=.05*y*on; } } }        // a pellet, a crumb of mud
}
void seaMud(vec3 m,vec3 up,float px,float deep,float hard,inout vec3 alb,inout vec3 n){
  // By the lamp of a phone nothing of this is seen past a dozen metres.
#if MUD_FINE>5
  const float seen=1.; if(px>.12||deep<=0.) return;
#else
  float seen=smoothstep(.03,.018,px); if(seen<=0.||deep<=0.) return;
#endif
  float soft=1.-hard,quiet=smoothstep(40.,260.,deep)*soft; vec3 slope=vec3(0.); float tone=0.,dark=0.;
  vec4 wide=mudNoise(m,4.,3u); float l=.5,rich=.55+.45*wide.x;
  for(int i=0;i<MUD_FINE;i++){ float w=smoothstep(1.6,4.5,l/px); if(w<=0.) break; vec4 q=mudNoise(m+float(i)*5.31,l,20u+uint(i)); float A=l*w*mix(i<3?.035:.055,.17,hard);
    slope+=q.yzw*A; tone+=q.x*w*mix(.045,.11,hard); l*=.5; }
  if(quiet>0.){
    float n1=mudNoise(m,1.,5u).x;
#if MUD_FINE>5
    float n2=mudNoise(m,.125,6u).x;
#else
    float n2=tone*4.;
#endif
    tone+=wide.x*.10+n1*.08*quiet;
    alb=mix(alb,alb*vec3(.62,.66,.52),quiet*smoothstep(.25,.75,n1*.6+n2*.5+wide.x*.25)*.65);          // what sank from above lies in flakes, greenish and brown
    mudTrail(m,up,2.,31u,.038,quiet*smoothstep(1.5,4.,.038/px),slope,tone);
#if MUD_FINE>5
    mudTrail(m,up,1.,41u,.012,quiet*smoothstep(1.5,4.,.012/px),slope,tone); mudWorks(m,up,.25,61u,px,quiet*rich*.9,slope,tone,dark);
#endif
    mudWorks(m,up,1.,51u,px,quiet*rich,slope,tone,dark); }
  slope*=seen; tone*=seen; slope-=up*dot(slope,up); n=normalize(n-slope*max(dot(n,up),.2)); alb*=clamp(1.+tone,.35,1.6)*(1.-.82*dark); }
)glsl";
} // namespace genesis::world
