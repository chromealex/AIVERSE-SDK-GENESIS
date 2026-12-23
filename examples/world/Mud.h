#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
// The bed of the sea from half a metre down to a few millimetres, worked out for every pixel: the tiles of the ground carry only
// what is larger. Soft ground of the deep is never smooth: animals dig holes in it, heap up mounds, plough it on their way
// and leave stars round the hole they feed from. Everything is measured in three dimensions, so no slope stretches it.
//
// seaMud(): m metres on a lattice of 64 that repeats without a seam, up and n in the same axes, px metres to a pixel, deep metres of
// water, hard the share of bare rock. alb and n are changed in place.
namespace genesis::world {
inline constexpr const char* kMudGlsl=R"glsl(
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
  vec4 w=mudNoise(m,l*.23,s+5u); q.x+=w.x*.10; q.yzw+=w.yzw*.10; wide*=1.+.35*w.x;      /* nobody walks a smooth curve */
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
  if(px>.12||deep<=0.) return;
  float soft=1.-hard,quiet=smoothstep(40.,260.,deep)*soft; vec3 slope=vec3(0.); float tone=0.,dark=0.;
  vec4 wide=mudNoise(m,4.,3u); float l=.5,rich=.55+.45*wide.x;
  for(int i=0;i<8;i++){ float w=smoothstep(1.6,4.5,l/px); if(w<=0.) break; vec4 q=mudNoise(m+float(i)*5.31,l,20u+uint(i)); float A=l*w*mix(i<3?.035:.055,.17,hard);
    slope+=q.yzw*A; tone+=q.x*w*mix(.045,.11,hard); l*=.5; }
  if(quiet>0.){
    float n1=mudNoise(m,1.,5u).x;
    float n2=mudNoise(m,.125,6u).x;
    tone+=wide.x*.10+n1*.08*quiet;
    alb=mix(alb,alb*vec3(.62,.66,.52),quiet*smoothstep(.25,.75,n1*.6+n2*.5+wide.x*.25)*.65);          // what sank from above lies in flakes, greenish and brown
    mudTrail(m,up,2.,31u,.038,quiet*smoothstep(1.5,4.,.038/px),slope,tone);
    mudTrail(m,up,1.,41u,.012,quiet*smoothstep(1.5,4.,.012/px),slope,tone); mudWorks(m,up,.25,61u,px,quiet*rich*.9,slope,tone,dark);
    mudWorks(m,up,1.,51u,px,quiet*rich,slope,tone,dark); }
  slope-=up*dot(slope,up); n=normalize(n-slope*max(dot(n,up),.2)); alb*=clamp(1.+tone,.35,1.6)*(1.-.82*dark); }
)glsl";

// The same for a phone, painted once and laid over the bed: a square of 4 m that repeats. Red and green the slope, blue the tone,
// alpha the flakes. The graphics card makes the smaller levels, so far off the marks melt away by themselves.
inline constexpr int kMudSide=512;
inline constexpr float kMudWide=4;
inline std::vector<std::uint8_t> paintMud() {
    constexpr int N=kMudSide; constexpr float step=kMudWide/N; const auto n=std::size_t(N)*N;
    const auto hash=[](std::uint32_t x, std::uint32_t y, std::uint32_t s) { std::uint32_t h=x*0x9E3779B1u^y*0x85EBCA77u^s*0x27D4EB2Fu; h^=h>>15; h*=0x2C1B3C6Du; h^=h>>12; h*=0x297A2D39u; return h^(h>>15); };
    // Smooth noise of -1..1 with so many cells to a side.
    const auto noise=[&](int cells, std::uint32_t s) {
        std::vector<float> at(std::size_t(cells)*cells), out(n); for (int y=0;y<cells;++y) for (int x=0;x<cells;++x) at[std::size_t(y*cells+x)]=float(hash(std::uint32_t(x),std::uint32_t(y),s)&65535u)/32767.5f-1;
        std::vector<float> w(N); std::vector<int> c(N); for (int i=0;i<N;++i) { const float q=(float(i)+.5f)*float(cells)/N, f=q-std::floor(q); c[std::size_t(i)]=int(q); w[std::size_t(i)]=f*f*f*(f*(f*6-15)+10); }
        for (int y=0;y<N;++y) { const float* a=&at[std::size_t(c[std::size_t(y)]*cells)]; const float* b=&at[std::size_t((c[std::size_t(y)]+1)%cells*cells)]; const float v=w[std::size_t(y)];
            for (int x=0;x<N;++x) { const int i=c[std::size_t(x)], j=(i+1)%cells; const float u=w[std::size_t(x)], p=a[i]+(a[j]-a[i])*u, q=b[i]+(b[j]-b[i])*u; out[std::size_t(y*N+x)]=p+(q-p)*v; } }
        return out; };
    std::vector<float> high(n), tone(n);
    int cells=8; for (std::uint32_t o=0;o<5;++o,cells*=2) { const auto q=noise(cells,20+o); const float l=kMudWide/float(cells), a=l*(o<3 ? .030f : .040f); for (std::size_t i=0;i<n;++i) { high[i]+=q[i]*a; tone[i]+=q[i]*.045f; } }
    const auto flakes=noise(4,5), fine=noise(32,6), way=noise(3,31), where=noise(2,40), wave=noise(13,36);
    // Furrows where a noise is nought, with a low bank on both sides.
    for (int y=0;y<N;++y) for (int x=0;x<N;++x) {
        const auto i=std::size_t(y*N+x); const auto at=[&](int u, int v) { const auto k=std::size_t(((v+N)%N)*N+(u+N)%N); return way[k]+wave[k]*.10f; };
        const float there=std::clamp((where[i]+.1f)/.3f,0.f,1.f); if (there<=0) continue;
        const float q=at(x,y), gx=(at(x+1,y)-at(x-1,y))/(2*step), gy=(at(x,y+1)-at(x,y-1))/(2*step), d=q/std::max(std::sqrt(gx*gx+gy*gy),.02f)/.038f; if (std::fabs(d)>3) continue;
        const float e=std::exp(-d*d), o=std::fabs(d)-1.55f, r=std::exp(-o*o*5); high[i]+=(r*.07f-e*.21f)*.038f*there; tone[i]+=(r*.06f-e*.11f)*there; }
    // One thing in each cell of half a metre: a hole with what was thrown out round it, a mound with a mouth, a star, a crumb.
    constexpr int kCells=8, kCell=N/kCells;
    for (int cy=0;cy<kCells;++cy) for (int cx=0;cx<kCells;++cx) {
        const std::uint32_t h=hash(std::uint32_t(cx),std::uint32_t(cy),51); const float kind=float(h&1023u)/1023, rx=float(h>>10&127u)/127, ry=float(h>>17&127u)/127, rz=float(h>>24&127u)/127; if (kind>.86f) continue;
        const float mx=(float(cx)+.5f+(rx-.5f)*.5f)*kCell, my=(float(cy)+.5f+(rz-.5f)*.5f)*kCell;
        for (int v=int(my)-kCell/2;v<int(my)+kCell/2;++v) for (int u=int(mx)-kCell/2;u<int(mx)+kCell/2;++u) {
            const float dx=(float(u)+.5f-mx)*step, dy=(float(v)+.5f-my)*step, d=std::sqrt(dx*dx+dy*dy); const auto i=std::size_t(((v+N)%N)*N+(u+N)%N); const auto smooth=[](float a, float b, float x) { x=std::clamp((x-a)/(b-a),0.f,1.f); return x*x*(3-2*x); };
            if (kind<.52f) { const float a=.011f+.011f*rx*rx, x=d/a*(1+.08f*std::sin(std::atan2(dy,dx)*3+ry*9)); if (x<4) { const float rim=std::exp(-(x-1.5f)*(x-1.5f)*2.2f); high[i]+=rim*.22f*a; tone[i]+=rim*.10f-.55f*smooth(1.3f,.3f,x); } }
            else if (kind<.68f) { const float a=.08f+.10f*ry, x=d/a; if (x<1) { const float y=1-x*x; high[i]+=y*y*.18f*a; tone[i]+=y*y*.10f-(rz>.4f ? .55f*smooth(.13f,.05f,x) : 0); } }
            else if (kind<.74f) { const float m=5+std::floor(rx*7), R=.12f+.12f*ry, x=d/R; if (x<1) { const float t=std::atan2(dy,dx)*.159155f*m+rz, side=std::fabs(t-std::floor(t)-.5f)*6.28318f*d/m; tone[i]-=smooth(.026f,.010f,side)*smooth(.12f,.22f,x)*smooth(1.f,.75f,x)*.24f+.8f*smooth(.10f,.05f,x); } }
            else { const float a=.02f+.03f*ry, x=d/a; if (x<1) { const float y=1-x*x; high[i]+=y*.9f*a; tone[i]-=.05f*y; } } } }
    std::vector<std::uint8_t> out(n*4); const auto byte=[](float v) { return std::uint8_t(std::clamp(v,0.f,1.f)*255+.5f); };
    for (int y=0;y<N;++y) for (int x=0;x<N;++x) {
        const auto i=std::size_t(y*N+x); const auto at=[&](int u, int v) { return high[std::size_t(((v+N)%N)*N+(u+N)%N)]; };
        out[i*4]=byte((at(x+1,y)-at(x-1,y))/(2*step)*.5f+.5f); out[i*4+1]=byte((at(x,y+1)-at(x,y-1))/(2*step)*.5f+.5f); out[i*4+2]=byte(tone[i]*.5f+.5f); out[i*4+3]=byte((flakes[i]*.6f+fine[i]*.5f)*.5f+.5f); }
    return out;
}
/// seaMud() out of the painted square MUD_SHEET. It lies along the two axes of the body that the ground is nearest to; the second look, larger
/// and turned, gives mostly colour and hides that it repeats: a hole four times as large would show. Both fit into the lattice of 64 m.
inline constexpr const char* kMudPaintGlsl=R"glsl(
void seaMud(highp vec3 m,vec3 up,float px,float deep,float hard,inout vec3 alb,inout vec3 n){
  if(deep<=0.) return; vec3 a=abs(up); int k=a.x>a.y&&a.x>a.z?0:a.y>a.z?1:2; highp vec2 q=k==0?m.yz:k==1?m.zx:m.xy;
  vec4 s=texture(MUD_SHEET,q*.25)*2.-1., w=texture(MUD_SHEET,vec2(q.x*2.+q.y,q.y*2.-q.x)*.03125)*2.-1.; float quiet=smoothstep(40.,260.,deep)*(1.-hard);
  vec2 g=(s.xy+vec2(w.x*2.-w.y,w.x+w.y*2.)*.05)*mix(1.,3.,hard); vec3 slope=k==0?vec3(0.,g):k==1?vec3(g.y,0.,g.x):vec3(g,0.); float tone=s.z+w.a*.10;
  alb=mix(alb,alb*vec3(.62,.66,.52),quiet*smoothstep(.25,.75,s.a*.8+w.a*.3)*.65);
  slope-=up*dot(slope,up); n=normalize(n-slope*max(dot(n,up),.2)); alb*=clamp(1.+tone,.15,1.6); }
)glsl";
} // namespace genesis::world
