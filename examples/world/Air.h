#pragma once
// Air of one body for the shaders of the viewer: the sheets and functions of CloudAir.h with the eye and the sun in scene axes, so
// the ground, the sea, the sky, the balls and the clouds stand in the same light. A body without air keeps the functions and gets nothing from them.
//   airSun(r,mu), airSky(mu)  light on a surface: divide by pi for a white one
//   airOn(c,sun,sky,mu)       how much of the sky's light a tilted surface gets
//   airHaze(d,t,L,T)          d: scene axes, t: metres from the eye
#include "CloudAir.h"

namespace genesis::world {

struct Air {
    const CloudAir* sheets=nullptr;             // null: not ready, draw nothing
    CloudAir::Block block{};                    // block U2; eye.w: height of the eye, to.w: angular radius of the star, ozone.w: haze over the ground
    bool airy=false;
    void bind(gfx::Device& dev, int first) const { sheets->bind(dev,first,block); }
    float top() const { return airy ? block.size.y-block.size.x : 0; }
};
/// Needs three free texture slots from `first`. White under the star at the top of the air: AIR_WHITE.
inline std::string airGlsl(int first) {
    return CloudAir::glsl(first)+R"(
#define AIR_WHITE (aSun.rgb*0.31830989)
bool airy(){ return aRay.x+aLost.x>0.; }
void airThrough(vec3 d,float t,out vec3 L,out vec3 T){ if(airy()) airHaze(d,t,L,T); else { L=vec3(0.); T=vec3(1.); } }
vec3 airSunAt(float r,float mu){ return airy()?airSun(r,mu):aSun.rgb; }
// Share of the sky's light on a surface whose normal makes the cosine c with the vertical; sun, sky: light of both there; mu: height of the star.
// Under thick clouds the sky is three times brighter overhead than at the horizon, so what stands upright is darker and the ground has a shape without shadows.
float airOn(float c,vec3 sun,vec3 sky,float mu){ float dull=(1.-smoothstep(.03,.25,max(sun.r,sun.g)/max(max(sky.r,sky.g),1e-6)))*smoothstep(.15,.4,mu); return mix(.55+.45*c,.36+.64*c*abs(c),dull); }
)";
}

} // namespace genesis::world
