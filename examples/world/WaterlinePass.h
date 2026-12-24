#pragma once
#include "Sea.h"
#include "Waterline.h"

namespace genesis::world {

/// The water below the line, over the finished picture of the air: the bed through it, the skin of the water from beneath, the light in it, and
/// the rim where it climbs the glass. In the words of the engine's sea, so that it is the same water a hand deeper.
/// Just under the surface it goes on over the engine's picture: there the hollows of the waves hang before the eye, and drawn as a mirror of the
/// deep they stood over a shallow bed as a hard blue edge. Here the skin mirrors the bed that is there. Then draw it right after the sea, before what swims.
class WaterlinePass {
public:
    bool init(gfx::Device& dev, const Sea& sea) { slots_=sea.textures(); return draw_.init(dev,"waterline",{sea.optics()+kShader,slots_,4,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied}); }
    bool ready() const { return draw_.valid(); }
    void draw(gfx::Device& dev, const Sea& sea, const Frame& f, const Waterline& line, Vec white={1,1,1}) const {
        const double all=line.split() ? 1 : line.skin(); if (!draw_.valid() || all<=0 || !sea.shown()) return;
        struct { float4 plane, more, white; } u{{line.plane().x,line.plane().y,line.plane().z,line.plane().w},{float(std::fmod(f.seconds,1000.)),float(f.width)/float(f.height),float(all),line.split() ? 0.f : 1.f},pack(white,std::max(-line.bed(),0.))};
        draw_.use(dev); sea.bind(dev,f); dev.setUniforms(3,&u,sizeof u); dev.draw(3);
    }
    void shutdown(gfx::Device& dev) { draw_.shutdown(dev); }
    const std::string& error() const { return draw_.error(); }
private:
    Program draw_; int slots_=0;
    static constexpr const char* kShader=R"(
layout(std140) uniform U3 { vec4 lPlane,lMore,lWhite; };
in vec2 vUv;
// Ripples too small for the eye to ride on run along the glass.
float ripple(float x){ float t=lMore.x; return .0030*sin(x*3.1+t*1.3)+.0016*sin(x*7.3-t*2.2+1.)+.0006*sin(x*17.+t*3.9+2.)+.0002*sin(x*41.-t*7.1); }
vec2 onScreen(vec3 d){ float a=max(-dot(d,uZ.xyz),1e-3); return (vec2(dot(d,uX.xyz),dot(d,uY.xyz))/(a*uLens.xy)+uLens.zw+1.)*.5; }
float z0=0.;      // water over the eye
// What a ray in the water ends at: the bed, or nothing but water.
vec3 toBed(vec3 d,vec2 uv,vec3 up,vec3 E,float before){
  vec2 in_=clamp(uv,vec2(.002),vec2(.998)), q=seaRows(in_); float off=length(uv-in_), down=-dot(d,up), plain=0.; vec3 flat_=vec3(0.);
  // The mirror also looks at a bed the picture does not hold, as when one looks up: a sandy one, as deep as under the eye.
  if(off>0.&&down>.02&&lWhite.w>.1){ float t=max(lWhite.w-z0,.05)/down; plain=smoothstep(0.,.3,off); flat_=seaBed(vec3(.26,.22,.16),E)*exp(-uLost.rgb*(t+before)-uKd.rgb*lWhite.w)+waterGlow(d,t+before,z0,up,E); }
  vec4 s=sheetAt(q); float t=min(groundFar(q,d),1e4), z=max(-s.a,0.); if(s.a>5e4||s.a>-.02) return mix(waterGlow(d,before+1e3,z0,up,E),flat_,step(1e-9,plain));
  if(plain>=1.) return flat_;
  float foot=t*uB.w, cau=1.; vec3 l=sunUnder(up); if(off<.12&&z>.05&&z<60.&&t<200.) cau=mix(1.,seaCaustic(seaQ(lensRay(in_)*t+l*(z/max(dot(l,up),.35))),z,foot),smoothstep(0.,.4,z)*exp(-z*.05)*smoothstep(.6,.15,foot)*smoothstep(.02,.2,uSun.w)*smoothstep(.12,0.,off));      // out of the picture its last column would be drawn as stripes
  return mix(seaBed(s.rgb,E)*cau*exp(-uLost.rgb*(t+before)-uKd.rgb*z)+waterGlow(d,t+before,z0,up,E),flat_,plain); }
void main(){
  float g=lPlane.x+lPlane.y*vUv.x+lPlane.z*vUv.y-ripple((vUv.x-.5)*lMore.y), w=max(fwidth(g),1e-6), rim=.0018;
  if(lMore.w>.5) g=-1.;
  if(g>rim+w) discard;
  vec3 d=lensRay(vUv), up=uUp.xyz, E=daylight(uA.w,uSun.w), L; float c=dot(d,up), deep=max(-lPlane.w,0.)+.05; z0=uKd.w;
  // At the rim the water stands up the glass in a curve and shows what is far below.
  float k=smoothstep(-rim*1.5,rim,g); vec3 b=normalize(d-up*k*.55); float cb=dot(b,up);
  if(cb<.004) L=toBed(b,onScreen(b),up,E,0.);
  else {
    float t=min(deep/cb,400.); vec2 q=seaQ(b*t); float lod=log2(max(t*uB.w*wTurn[3].z,1.)); vec2 n=textureLod(SEA_SLOPE,vec3(seaUv(q,3),3.),lod).xy+textureLod(SEA_SLOPE,vec3(seaUv(q,2),2.),lod).xy;
    vec3 M=normalize(up-wEast.xyz*n.x-wNorth.xyz*n.y), m=reflect(b,M); if(dot(M,b)<.02) M=normalize(M+b*(.02-dot(M,b))); m=reflect(b,M); m-=up*max(dot(m,up)+.02,0.); m=normalize(m);
    vec3 r=refract(b,-M,1.333), mirror=toBed(m,onScreen(m),up,E,t); L=mirror;
    if(dot(r,r)>.5){ float ci=max(dot(b,M),0.), ct=dot(r,M), e=(1.333*ci-ct)/(1.333*ci+ct), f=(1.333*ct-ci)/(1.333*ct+ci), F=clamp(.5*(e*e+f*f),0.,1.); L=mix(skyAt(r,up,1.)*1.07,mirror,F); }
    L=L*exp(-uLost.rgb*t)+waterGlow(b,t,z0,up,E);
  }
  L*=lWhite.rgb*(1.-.62*smoothstep(-rim*.9,rim*.55,g));
  if(g>-rim) L+=skyAt(normalize(up+d*.6),up,2.)*.55*exp(-pow((g-rim*.72)/(rim*.16),2.));       // the upper edge catches the sky
  float a=smoothstep(rim+w,rim-w,g)*lMore.z; o=vec4(seaOut(L)*a,a); }
)";
};
}
