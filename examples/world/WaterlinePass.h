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
        const double all=line.split() || (line.under() && disc_) ? 1 : line.skin(); if (!draw_.valid() || all<=0 || !sea.shown()) return;
        struct { float4 plane, more, white, bed; } u{{line.plane().x,line.plane().y,line.plane().z,line.plane().w},{float(std::fmod(f.seconds,1000.)),float(f.width)/float(f.height),float(all),line.split() ? 0.f : 1.f},pack(white,std::max(-line.bed(),0.)),{normals && sea.under() ? 1.f : 0.f,0,0,0}};
        draw_.use(dev); sea.bind(dev,f); dev.setUniforms(3,&u,sizeof u); dev.draw(3);
    }
    /// The light comes from the wide disc of a black hole (CloudAir::disc). The engine's skin from beneath knows a star as a point, so there this pass draws it at any depth.
    void disc(bool on) { disc_=on; }
    bool normals=false;                 // under water groundMarks holds the normal of the ground, as for Undersea.h
    void shutdown(gfx::Device& dev) { draw_.shutdown(dev); }
    const std::string& error() const { return draw_.error(); }
private:
    Program draw_; int slots_=0; bool disc_=false;
    static constexpr const char* kShader=R"(
layout(std140) uniform U3 { vec4 lPlane,lMore,lWhite,lBed; };
in vec2 vUv;
// Ripples too small for the eye to ride on run along the glass.
float ripple(float x){ float t=lMore.x; return .0030*sin(x*3.1+t*1.3)+.0016*sin(x*7.3-t*2.2+1.)+.0006*sin(x*17.+t*3.9+2.)+.0002*sin(x*41.-t*7.1); }
vec2 onScreen(vec3 d){ float a=max(-dot(d,uZ.xyz),1e-3); return (vec2(dot(d,uX.xyz),dot(d,uY.xyz))/(a*uLens.xy)+uLens.zw+1.)*.5; }
float z0=0.;      // water over the eye
// The bed in the light of the day, with its ripples where the picture has the normal of the ground. A wide lamp reaches round them.
vec3 bedLit(vec3 rgb,vec2 q,vec3 up,vec3 E){ vec3 L=seaBed(rgb,E); if(lBed.x<.5) return L; vec3 n=textureLod(tex7,q,0.).xyz*2.-1.; float l=length(n); if(l<.5) return L; n/=l;
  vec3 S=sunUnder(up); float wide=starHalf()>0.?.25:.04, k=(max(dot(n,S)+wide,0.))/(dot(up,S)+wide), day=smoothstep(.0,.2,uSun.w); return L*mix(.5+.5*dot(n,up),k,.65*day); }
// The net of light on it. Under a lamp half a radian wide each bright line is as broad as the water is deep, and hardly a line any more.
float bedNet(vec2 q,float z,float foot,float grain){ float b=z*starHalf()*.75; return mix(1.,seaCaustic(q,z,max(foot,b*.35)),1./((1.+b*3.5)*sqrt(grain))); }
// What a ray in the water ends at: the bed, or nothing but water. grain: of a mirror that waves bend, times that of a straight look.
vec3 toBed(vec3 d,vec2 uv,vec3 up,vec3 E,float before,float grain){
  vec2 in_=clamp(uv,vec2(.002),vec2(.998)), q=seaRows(in_); float off=length(uv-in_), down=-dot(d,up), plain=0.; vec3 flat_=vec3(0.);
  // The mirror also looks at a bed the picture does not hold, as when one looks up: a sandy one, as deep as under the eye.
  if(off>0.&&down>.02&&lWhite.w>.1){ float t=max(lWhite.w-z0,.05)/down; plain=smoothstep(0.,.3,off); vec4 near_=sheetAt(seaRows(vec2(.5,.03))); flat_=seaBed(near_.a<-.02&&near_.a>-60.?near_.rgb:vec3(.26,.22,.16),E)*exp(-uLost.rgb*(t+before)-uKd.rgb*lWhite.w)+waterGlow(d,t+before,z0,up,E); }
  vec4 s=sheetAt(q); float t=min(groundFar(q,d),1e4), z=max(-s.a,0.); if(s.a>5e4||s.a>-.02) return mix(waterGlow(d,before+1e3,z0,up,E),flat_,step(1e-9,plain));
  if(plain>=1.) return flat_;
  float foot=(t+before)*uB.w*grain, cau=1.; vec3 l=sunUnder(up); if(off<.12&&z>.05&&z<60.&&t<200.) cau=mix(1.,bedNet(seaQ(lensRay(in_)*t+l*(z/max(dot(l,up),.35))),z,foot,grain),smoothstep(0.,.4,z)*exp(-z*.05)*smoothstep(.6,.15,foot)*smoothstep(.02,.2,uSun.w)*smoothstep(.12,0.,off));      // out of the picture its last column would be drawn as stripes
  return mix(bedLit(s.rgb,q,up,E)*cau*exp(-uLost.rgb*(t+before)-uKd.rgb*z)+waterGlow(d,t+before,z0,up,E),flat_,plain); }
void main(){
  float g=lPlane.x+lPlane.y*vUv.x+lPlane.z*vUv.y-ripple((vUv.x-.5)*lMore.y), w=max(fwidth(g),1e-6), rim=.0018;
  if(lMore.w>.5) g=-1.;
  if(g>rim+w) discard;
  vec3 d=lensRay(vUv), up=uUp.xyz, E=daylight(uA.w,uSun.w), L; float c=dot(d,up), deep=max(-lPlane.w,0.)+.05; z0=uKd.w;
  // At the rim the water stands up the glass in a curve and shows what is far below.
  float k=smoothstep(-rim*1.5,rim,g); vec3 b=normalize(d-up*k*.55); float cb=dot(b,up);
  if(cb<.004) L=toBed(b,onScreen(b),up,E,0.,1.);
  else {
    float t=min(deep/cb,400.);
    // What hangs in the water before its skin (floating leaves, a wall of rock) is in the engine's picture already, as dim as the water makes it.
    if(lMore.w>.5&&groundFar(seaRows(clamp(vUv,vec2(.002),vec2(.998))),d)<t*1.02+.03) discard;
    vec2 q=seaQ(b*t); float lod=log2(max(t*uB.w*wTurn[3].z,1.)); vec2 n=textureLod(SEA_SLOPE,vec3(seaUv(q,3),3.),lod).xy+textureLod(SEA_SLOPE,vec3(seaUv(q,2),2.),lod).xy;
    vec3 M=normalize(up-wEast.xyz*n.x-wNorth.xyz*n.y), m=reflect(b,M); if(dot(M,b)<.02) M=normalize(M+b*(.02-dot(M,b))); m=reflect(b,M); m-=up*max(dot(m,up)+.02,0.); m=normalize(m);
    vec3 mirror=toBed(m,onScreen(m),up,E,t,6.);
    // The window of the sky. Slopes too small to see soften its edge: past it the ray along the water is taken, for a part of them.
    float ci=max(dot(b,M),0.), in_=1.-1.7769*(1.-ci*ci), ct=sqrt(max(in_,.0015)); vec3 r=normalize(b*1.333-M*(1.333*ci-ct)); float e=(1.333*ci-ct)/(1.333*ci+ct), f=(1.333*ct-ci)/(1.333*ct+ci), F=clamp(.5*(e*e+f*f),0.,1.);
    L=mix(mirror,(skyAt(r,up,1.)+2.*seaDisc_(r,up,1.))*1.07,(1.-F)*smoothstep(-.05,.09,in_));
    L=L*exp(-uLost.rgb*t)+waterGlow(b,t,z0,up,E);
  }
  L*=lWhite.rgb*(1.-.62*smoothstep(-rim*.9,rim*.55,g));
  if(g>-rim) L+=skyAt(normalize(up+d*.6),up,2.)*.55*exp(-pow((g-rim*.72)/(rim*.16),2.));       // the upper edge catches the sky
  float a=smoothstep(rim+w,rim-w,g)*lMore.z; o=vec4(seaOut(L)*a,a); }
)";
};
}
