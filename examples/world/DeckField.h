#pragma once
// The rooms inside the Death Star (docs/film-planets.md): a hangar behind an opening in the floor of the great trench, a corridor, a shaft with a bridge, a tunnel
// of seventy-seven kilometres, the hall of the reactor in the middle. One text for the processor and the card, as in InsideField.h: nobody walks through a wall
// that is drawn. No models and no textures: all of it is this field and the paint of DeckLayer.h.
//
// Metres. x: from the opening to the middle of the station, y: up along its axis, which is what "down" is in there, z: to the right.
// dPlan.x is the room: 0 counts x from the opening, 1 from a frame of the tunnel far from both ends, 2 from the middle of the station.
#include "InsideField.h"

namespace genesis::world::deck {
using inside::vec3; using inside::vec4; using inside::floor; using inside::abs; using inside::sqrt; using inside::min; using inside::max; using inside::clamp; using uint=std::uint32_t;
inline float atan(float y, float x) { return std::atan2(y,x); }
inline float cos(float x) { return std::cos(x); }

struct Given { vec4 dPlan, dRoom; };

/// What every level has: numbers for its details, boxes, the lift and a fighter.
GENESIS_BOTH(Common,kCommonGlsl,
    float dLuck(int x, int y, int z) { uint h=(uint(x)*0x8da6b343u)^(uint(y)*0xd8163841u)^(uint(z)*0xcb1ab31fu); h^=h>>13; h*=0x5bd1e995u; h^=h>>15; h*=0x2c1b3c6du; h^=h>>12; return float(h>>8)*5.9604645e-8f; }
    // From the middle of the nearest of things that stand s apart.
    float every(float x, float s) { return x-s*floor(x/s+.5f); }
    float hollow(vec3 p, float x0, float x1, float y0, float y1, float w) { return min(min(min(p.x-x0,x1-p.x),min(p.y-y0,y1-p.y)),w-abs(p.z)); }
    float block(vec3 p, float x0, float x1, float y0, float y1, float z0, float z1) { return max(max(max(x0-p.x,p.x-x1),max(y0-p.y,p.y-y1)),max(z0-p.z,p.z-z1)); }
    // The lift: a cabin with cut corners round (0,0,0), its door towards +x, and the way out of it, into the room beyond. dRoom.x: how far the door is open, 0..1.
    float cabin(vec3 q) {
        float z=abs(q.z); float x=abs(q.x-.05f); float d=min(min(1.20f-x,1.15f-z),min(min(q.y,2.55f-q.y),(1.85f-x-z)*.7071f)); d=min(d,max(max(abs(q.y-1.02f)-.03f,1.06f-z),x-.62f));
        return max(d,min(min(q.x-.4f,3.2f-q.x),min(min(q.y,2.25f-q.y),.86f-z))); }
    // Its two doors: metres to them.
    float leaves(vec3 q) { return max(max(abs(q.x-1.36f)-.05f,.90f*dRoom.x-abs(q.z)),max(q.y-2.3f,abs(q.z)-1.8f)); }
    float passage(vec3 p, float a, float b) { float w=1.85f-.24f*abs(p.y-1.6f); float d=min(min(min(p.x-a,b-p.x),min(p.y,3.f-p.y)),(w-abs(p.z))*.97f); return min(d,max(abs(every(p.x-a-1.5f,3.f))-.14f,min(3.f-p.y,(w-abs(p.z))*.97f)-.12f)); }
    // A fighter round its own middle, nose to -x: a ball of 3.4 m between two tall plates of six sides.
    float plate(float x, float y) { return max(abs(y)-4.05f,abs(x)*.91f+abs(y)*.415f-3.1f); }
    float ship(vec3 p) {
        float x=p.x; float y=p.y; float z=abs(p.z); float far=max(max(abs(x)-4.f,abs(y)-4.5f),z-3.6f); if (far>1.2f) return far-.6f;
        float r=sqrt(x*x+y*y+z*z); float d=r-1.7f; float u=sqrt(y*y+z*z); d=min(d,max(max(abs(x)-.95f,u-1.12f),-1.38f-x));
        float a=sqrt(x*x+y*y); d=min(d,max(a-(.86f-.12f*z),z-3.05f)*.96f); d=min(d,max(a-1.02f,abs(z-2.82f)-.16f));
        float e=plate(x,y); d=min(d,max(e,abs(z-3.1f)-.06f)); d=min(d,max(max(e,-e-.24f),abs(z-3.1f)-.12f));
        return min(d,max(max(e,min(abs(y),abs(abs(x)-abs(y)*.40f))-.085f),abs(z-3.1f)-.10f)); }
)

/// One level: its walls as a class for the processor and as text for the card.
#define GENESIS_LEVEL(TYPE,TEXT,...) struct TYPE : Common { __VA_ARGS__ }; inline constexpr const char* TEXT=#__VA_ARGS__;
} // namespace genesis::world::deck
