#pragma once
// Air of one body for the shaders of the viewer: the sheets and functions of CloudAir.h with the eye and the sun in scene axes, so
// the ground, the sea, the sky, the balls and the clouds stand in the same light. A body without air keeps the functions and gets nothing from them.
//   airSun(r,mu), airSky(mu)  light on a surface: divide by pi for a white one
//   airOn(c,sun,sky,mu)       how much of the sky's light a tilted surface gets
//   footShade(p,up)          share of the sky's light that the craft at hand leaves the ground
//   airHaze(d,t,L,T)          d: scene axes, t: metres from the eye
#include "CloudAir.h"

namespace genesis::world {

struct Air {
    const CloudAir* sheets=nullptr;             // null: not ready, draw nothing
    CloudAir::Block block{};                    // block U2; eye.w: height of the eye, to.w: angular radius of the star, ozone.w: haze over the ground
    bool airy=false;
    void bind(gfx::Device& dev, int first) const { sheets->bind(dev,first,block); }
    /// The sheet airRound() reads, for a layer that has only this one (Herd.h).
    gfx::TextureHandle sky() const { return sheets->sky(); }
    float top() const { return airy ? block.size.y-block.size.x : 0; }
};
/// Needs three free texture slots from `first`. White under the star at the top of the air: AIR_WHITE.
inline std::string airGlsl(int first) {
    return CloudAir::glsl(first)+R"(
#define AIR_WHITE (aSun.rgb*0.31830989)
bool airy(){ return aRay.x+aLost.x>0.; }
// The eye in the hall of a hive (AbodeHall.h): aCave.x 0..1 how much, y what the haze takes in a metre. No star comes in; the light is that of the skins in the vault.
vec3 caveAir(vec3 d){ float up=dot(d,normalize(aEye.xyz)); return vec3(.030,.400,.440)*(.085+.30*smoothstep(-.25,.45,up)*(1.-.35*smoothstep(.5,1.,up))); }
void airThrough(vec3 d,float t,out vec3 L,out vec3 T){ if(aCave.x>.99){ T=vec3(exp(-t*aCave.y)); L=caveAir(d)*(1.-T); return; } if(airy()) airHaze(d,t,L,T); else { L=vec3(0.); T=vec3(1.); } if(aCave.x>0.){ vec3 t2=vec3(exp(-t*aCave.y)); L=mix(L,caveAir(d)*(1.-t2),aCave.x); T=mix(T,t2,aCave.x); } }
vec3 airCaveSun(float r,float mu){ return airSun(r,mu)*(1.-aCave.x); }
vec3 airCaveSky(float mu){ return mix(airSky(mu),vec3(.12,.33,.37)*.95,aCave.x); }
void airCaveHaze(vec3 d,float t,out vec3 L,out vec3 T){ if(aCave.x>0.) airThrough(d,min(t,1e5),L,T); else airHaze(d,t,L,T); }
#define airHaze(d,t,L,T) airCaveHaze(d,t,L,T)
#define airSun(r,mu) airCaveSun(r,mu)
#define airSky(mu) airCaveSky(mu)
vec3 airSunAt(float r,float mu){ return airy()?airSun(r,mu):aSun.rgb; }
// Share of the sky's light on a surface whose normal makes the cosine c with the vertical; sun, sky: light of both there; mu: height of the star.
// Under thick clouds the sky is three times brighter overhead than at the horizon, so what stands upright is darker and the ground has a shape without shadows.
float airOn(float c,vec3 sun,vec3 sky,float mu){ float dull=(1.-smoothstep(.03,.25,max(sun.r,sun.g)/max(max(sky.r,sky.g),1e-6)))*smoothstep(.15,.4,mu); return mix(.55+.45*c,.36+.64*c*abs(c),dull); }
// What the craft at hand leaves of the sky's light on the ground, p: metres from the eye. Under clouds that is all the shadow it has. Two level discs as wide
// as the craft hide the sky: its body at the mean height of its skin and the legs just above the soil.
float footDisc(float d2,float h){ float r2=aFoot[0].w*aFoot[0].w, k=d2+h*h; return .5*(1.-(k-r2)/sqrt((k+r2)*(k+r2)-4.*r2*d2)); }
float footShade(vec3 p,vec3 up){ if(aFoot[0].w<=0.) return 1.; vec3 q=p-aFoot[0].xyz; float y=dot(q,up), d2=max(dot(q,q)-y*y,0.), r=aFoot[0].w;
  if(d2>64.*r*r||abs(y)>4.*r) return 1.; return 1.-.65*footDisc(d2,max(aFoot[1].x-y,.1*r))-.35*footDisc(d2,.14*r); }
)";
}

} // namespace genesis::world
