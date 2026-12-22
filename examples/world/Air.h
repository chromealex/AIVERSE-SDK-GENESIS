#pragma once
// Air of one body for the shaders of the viewer: the sheets and functions of CloudAir.h with the eye and the sun in scene axes, so
// the ground, the sea, the sky, the balls and the clouds stand in the same light. A body without air keeps the functions and gets nothing from them.
//   airSun(r,mu), airSky(mu)  light on a surface: divide by pi for a white one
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
void airThrough(vec3 d,float t,out vec3 L,out vec3 T){ if(airy()) { airHaze(d,t,L,T); L*=aOzone.w; } else { L=vec3(0.); T=vec3(1.); } }
vec3 airSunAt(float r,float mu){ return airy()?airSun(r,mu):aSun.rgb; }
)";
}

} // namespace genesis::world
