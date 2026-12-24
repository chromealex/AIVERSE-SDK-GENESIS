#pragma once
// The rooms inside the Death Star (docs/film-planets.md): a hangar behind an opening in the floor of the great trench, a corridor, a shaft with a bridge, a tunnel
// of seventy-seven kilometres, the hall of the reactor in the middle. One text for the processor and the card, as in InsideField.h: nobody walks through a wall
// that is drawn. No models and no textures: all of it is this field and the paint of DeckLayer.h.
//
// Metres. x: from the opening to the middle of the station, y: up along its axis, which is what "down" is in there, z: to the right.
// dPlan.x is the room: 0 counts x from the opening, 1 from a frame of the tunnel far from both ends, 2 from the middle of the station.
#include "Lock.h"

namespace genesis::world::deck {
/// What every level has: numbers for its details, boxes and a fighter; the lift is in Lift.h, the locks in Lock.h.
#define GENESIS_COMMON(TYPE,TEXT,...) struct TYPE : LockField { __VA_ARGS__ }; inline constexpr const char* TEXT=#__VA_ARGS__;
GENESIS_COMMON(Common,kCommonGlsl,
    float dLuck(int x, int y, int z) { uint h=(uint(x)*0x8da6b343u)^(uint(y)*0xd8163841u)^(uint(z)*0xcb1ab31fu); h^=h>>13; h*=0x5bd1e995u; h^=h>>15; h*=0x2c1b3c6du; h^=h>>12; return float(h>>8)*5.9604645e-8f; }
    // From the middle of the nearest of things that stand s apart.
    float every(float x, float s) { return x-s*floor(x/s+.5f); }
    float hollow(vec3 p, float x0, float x1, float y0, float y1, float w) { return min(min(min(p.x-x0,x1-p.x),min(p.y-y0,y1-p.y)),w-abs(p.z)); }
    float block(vec3 p, float x0, float x1, float y0, float y1, float z0, float z1) { return max(max(max(x0-p.x,p.x-x1),max(y0-p.y,p.y-y1)),max(z0-p.z,p.z-z1)); }
    float passage(vec3 p, float a, float b) { float w=1.85f-.24f*abs(p.y-1.6f); float d=min(min(min(p.x-a,b-p.x),min(p.y,3.f-p.y)),(w-abs(p.z))*.97f); return min(d,max(abs(every(p.x-a-1.5f,3.f))-.14f,min(3.f-p.y,(w-abs(p.z))*.97f)-.12f)); }
)

/// One level: its walls as a class for the processor and as text for the card.
#define GENESIS_LEVEL(TYPE,TEXT,...) struct TYPE : Common { __VA_ARGS__ }; inline constexpr const char* TEXT=#__VA_ARGS__;
} // namespace genesis::world::deck
