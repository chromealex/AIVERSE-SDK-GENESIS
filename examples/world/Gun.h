#pragma once
// Level 8 of the Death Star, behind the dish: the post from which the great gun is fired and the shaft of its beam.
// x and z from the middle of the lift, y up from the deck.
#include "DeckField.h"

namespace genesis::world::deck {
GENESIS_LEVEL(Gun,kGunGlsl,
    float room(vec3 p) { float d=cabin(p); if (p.x>1.3f) d=max(d,hollow(p,1.9f,14.f,0.f,4.f,5.f)); if (p.x>12.f) d=max(d,hollow(p,12.f,60.f,-8.f,14.f,11.f)); return min(d,leaves(p)); }
)
} // namespace genesis::world::deck

namespace genesis::world {
inline constexpr const char* kGunLook=R"(
Look lookAt(vec3 p,vec3 n,float px){ return passageLook(p,n,px,every(p.x,3.)); }
vec3 lightAt(vec3 p,vec3 n,bool s){ if(p.x<2.&&abs(p.z)<1.4) return liftLight(p,n); return passageLight(p,n,s?open(p,n):.8,every(p.x,3.)); }
vec4 air(vec3 e){ return vec4(COOL*.05,260.); }
)";
} // namespace genesis::world
