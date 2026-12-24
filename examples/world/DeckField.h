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

/// The way from the opening to the reactor.
#define GENESIS_LEVEL(TYPE,TEXT,...) struct TYPE : Common { __VA_ARGS__ }; inline constexpr const char* TEXT=#__VA_ARGS__;
GENESIS_LEVEL(Field,kDeckGlsl,
    // Boxes and barrels by the walls of the hangar, one group to a square of ten metres, most squares empty.
    float crates(vec3 p) {
        float i=floor(p.x/10.f); int s=p.z>0.f?1:0; float fx=p.x-i*10.f; float fz=abs(p.z)-29.f; float edge=max(min(min(fx,10.f-fx),min(fz,8.f-fz)),0.f)+1.4f; if (fz<0.f || fz>8.f) return max(-fz,fz-8.f)+1.4f;      // nothing comes nearer to the edge of its square
        float l=dLuck(int(i),s,1); if (l<.40f || i<1.5f || i>9.5f) return edge;
        if (l<.70f) { float cx=fx-5.f; cx=cx-.80f*clamp(floor(cx/.80f+.5f),-2.f,2.f); float cz=fz-4.f; cz=cz-.80f*clamp(floor(cz/.80f+.5f),-1.f,0.f); float r=sqrt(cx*cx+cz*cz); float d=max(r-.34f,p.y-1.15f); return min(min(d,max(r-.36f,abs(abs(p.y-.58f)-.30f)-.03f)),edge); }
        float a=1.1f+.8f*dLuck(int(i),s,2); float h=1.0f+.5f*dLuck(int(i),s,4);
        float d=max(max(abs(fx-5.f)-a,abs(fz-4.f)-.9f),p.y-h); d=min(d,max(max(abs(fx-4.8f+a*.4f)-.7f,abs(fz-3.9f)-.7f),p.y-h-.9f)); return min(d,edge);
    }
    // The opening of the hangar: a rectangle with round corners that goes down to the deck, metres to its edge, below zero in it.
    float portal(vec3 p) { float x=abs(p.z)-24.5f; float y=abs(p.y-10.5f)-6.f; float u=max(x,0.f); float v=max(y,0.f); return sqrt(u*u+v*v)+min(max(x,y),0.f)-5.f; }
    // A doorway with cut corners in a wall, u metres from its middle.
    float doorway(float u, float y) { float x=abs(u); return max(max(x-3.2f,y-5.8f),(x+y-7.6f)*.7071f); }
    // The nearest lamp of a wall: a rod with round ends, three to a bay below, two above the ledge.
    float rod(float u, float y) { float x=every(u-8.f,24.f); x=x-2.6f*clamp(floor(x/2.6f+.5f),-1.f,1.f); float v=y-clamp(y,3.2f,8.6f); float low=sqrt(x*x+v*v); x=abs(every(u-8.f,12.f))-2.2f; v=y-clamp(y,14.4f,20.4f); return min(low,sqrt(x*x+v*v)); }
    // Steel sheets on a wall in two sizes, each as thick as chance has it; none lies nearer than told, for the edge of a sheet stays off the edge of its square.
    float sheets(float u, float y, float e) {
        float i=floor(u/4.f); float j=floor(y/2.75f); float x=abs(u-i*4.f-2.f); float v=abs(y-j*2.75f-1.375f); float l=dLuck(int(i),int(j),51); float side=max(x-1.90f,v-1.275f); float d=min(max(side,e-.10f-.16f*l),max(.10f-side,e-.45f));
        if (e>=.9f) return min(d,e-.45f);
        if (l>.52f) { float a=l>.80f?1.f:2.f; float w=l>.80f?1.375f:.6875f; i=floor(u/a); j=floor(y/w); x=abs(u-(i+.5f)*a); v=abs(y-(j+.5f)*w); float k=dLuck(int(i),int(j),53); float top=.10f+.16f*l; side=max(x-a*.5f+.09f,v-w*.5f+.09f); d=min(d,max(max(side,k>.40f?e-top-.05f-.13f*k:e),max(abs(u-floor(u/4.f)*4.f-2.f)-1.78f,abs(y-floor(y/2.75f)*2.75f-1.375f)-1.16f))); d=min(d,max(.09f-side,e-top-.19f)); }
        return d; }
    // A wall of the hangar: piers every twelve metres, a ledge, doorways and recesses with lamps by turns, sheets between them. u: along it, e: metres off it, end: to where it ends.
    float side_(float d, float u, float y, float e, float end) {
        float pier=abs(every(u-2.f,12.f)); if (e>2.4f) return min(d,e-1.8f);
        float door=doorway(every(u-20.f,24.f),y); float r=rod(u,y);
        d=max(d,min(min(e+1.9f,-door),min(y,end))); d=max(d,min(min(e+.30f,.50f-r),end));
        d=min(d,max(max(sheets(u,y,e),.75f-door),.64f-r));
        d=min(d,max(max(pier-.95f,e-1.5f),(pier+e-2.05f)*.7071f)); d=min(d,max(max(abs(y-11.3f)-.55f,e-1.2f),(e+y-12.6f)*.7071f)); d=min(d,max(abs(y-21.6f)-.35f,e-.9f));
        d=min(d,max(max(door-.55f,-door),e-.55f));                       // the frame of a doorway
        d=min(d,max(max(abs(every(u-20.f,24.f))-3.3f,y-5.9f),max(e+1.45f,.05f-abs(every(u-20.f,24.f)))));      // its two leaves, shut
        r=r*r+(e+.10f)*(e+.10f); return min(d,sqrt(r)-.25f); }
    float hangar(vec3 p) {
        float z=abs(p.z); float d=hollow(p,1.5f,110.f,0.f,26.f,42.f);
        float pit=hollow(p,40.f,68.f,-9.f,3.f,12.f); d=max(d,pit);      // the lift is down: a pit without a rail
        d=side_(d,p.x,p.y,42.f-z,p.x-1.6f);
        float back=110.f-p.x; d=side_(d,z-4.f,p.y,back,42.f-z);
        d=min(d,max(abs(every(p.x-2.f,12.f))-.8f,24.3f-p.y)); d=min(d,max(abs(abs(p.z)-14.f)-.7f,24.8f-p.y));
        d=min(d,max((104.f+.35f*abs(p.y-16.f)-p.x)*.943f,max(abs(p.y-16.f)-3.4f,z-17.f)));                          // the window of the control room
        float hole=max(max(z-2.9f,p.y-3.9f),(z+p.y-5.9f)*.7071f); d=min(d,max(108.2f-p.x,max(-hole,max(max(z-4.4f,p.y-5.4f),(z+p.y-8.6f)*.7071f))));
        // Gantries at both ends, each on two posts.
        float g=abs(p.x-56.f)-51.f; float y=p.y-8.6f;
        d=min(d,max(max(abs(y)-.22f,abs(g-1.f)-1.3f),abs(z-37.f)-4.4f)); d=min(d,max(max(abs(abs(y-.72f)-.36f)-.045f,abs(g+.2f)-.045f),abs(z-37.f)-4.4f)); d=min(d,max(max(abs(g+.1f)-.16f,abs(abs(z-37.f)-4.1f)-.16f),p.y-8.6f));
        d=min(d,crates(p));
        // The frame of the opening: thick, with round corners, a step round its inner side.
        float o=portal(p); d=max(d,min(min(min(p.x+12.f,6.f-p.x),-o),p.y)); d=min(d,max(max(-o,o-1.5f),p.x-3.6f)); return min(d,max(max(1.0f-o,o-2.6f),p.x-2.6f));
    }
    float corridor(vec3 p) {
        float w=2.45f-.32f*abs(p.y-1.7f); float d=min(min(p.y,3.4f-p.y),(w-abs(p.z))*.95f);
        d=min(d,max(abs(every(p.x-112.f,4.f))-.16f,min(3.4f-p.y,(w-abs(p.z))*.95f)-.14f)); return min(d,min(p.x-106.f,202.f-p.x)); }
    float shaft(vec3 p) {
        float x=p.x-230.f; float r=sqrt(x*x+p.z*p.z); float ey=every(p.y+.4f,24.f); float a=atan(p.z,x)*2.5464791f; float side=abs(a-floor(a+.5f))*r*.3926991f;
        float d=34.f-r; d=min(d,max(31.6f-r,abs(ey)-.4f)); d=min(d,max(32.5f-r,side-.9f));
        d=min(d,r-5.f); d=min(d,max(r-6.3f,abs(every(p.y-6.f,24.f))-1.1f)); d=min(d,max(r-9.6f,abs(p.y+.4f)-.4f));
        d=min(d,max(max(abs(x)-36.f,abs(p.z)-2.f),abs(p.y+.4f)-.4f)); return min(d,max(max(abs(x)-36.f,abs(abs(p.z)-1.95f)-.06f),max(p.y-.16f,9.2f-r))); }
    // The tunnel; q: metres from a frame.
    float tunnel(vec3 p, float q) {
        float y=p.y-4.f; float r=sqrt(y*y+p.z*p.z); float d=min(9.f-r,p.y); d=min(d,max(abs(every(q,24.f))-.7f,8.1f-r));
        float z=abs(p.z); float u=z-7.4f; float v=p.y-1.3f; d=min(d,sqrt(u*u+v*v)-.45f); u=z-6.2f; v=p.y-9.4f; d=min(d,sqrt(u*u+v*v)-.55f); return min(d,max(z-.6f,p.y-.35f)); }
    float reactor(vec3 p) {
        float r=sqrt(p.x*p.x+p.z*p.z); float l=sqrt(r*r+p.y*p.y); float y=abs(p.y); float t=atan(p.z,p.x)*.15915494f; float d=900.f-l;
        float a=t*24.f; float side=abs(a-floor(a)-.5f)*max(r,1.f)*.26179939f; d=min(d,max(876.f-l,side-7.f)); d=min(d,max(884.f-l,abs(every(p.y-60.f,120.f))-5.f));
        d=min(d,l-150.f);
        float wide=46.f+max(y-170.f,0.f)*max(y-170.f,0.f)*.00022f; d=min(d,max(r-wide,150.f-y)*.92f); d=min(d,max(r-wide-16.f,abs(every(y-40.f,90.f))-6.f)); d=y<190.f?min(d,max(max(r-wide,150.f-y),max(l-1e4f,130.f-l))*.92f):d;
        a=t*12.f; side=abs(a-floor(a)-.5f)*max(r,1.f)*.52359878f; d=min(d,max(abs(l-226.f)-5.f,side-4.f));                  // the cage
        d=min(d,max(abs(r-330.f)-13.f,y-9.f));                                                                          // the ring, and its eight arms to the wall
        a=t*8.f; side=abs(a-floor(a)-.5f)*max(r,1.f)*.78539816f; d=min(d,max(max(side-7.f,y-6.f),max(330.f-r,-1.f)));
        d=min(d,max(max(side-3.f,y-3.f),max(226.f-r,r-330.f)));
        d=max(d,p.x<-840.f?tunnel(p,p.x+900.f):-1e3f);
        return min(d,block(p,-905.f,-862.f,-1.f,0.f,-8.f,8.f)); }
    // Metres to the nearest wall, less rather than more; below zero in it.
    float deck(vec3 p) {
        if (dPlan.x>1.5f) return reactor(p);
        if (dPlan.x>.5f) return tunnel(p,p.x);
        float d=-1e3f; if (p.x<112.f) d=hangar(p); if (p.x>103.f && p.x<204.f) { d=max(d,corridor(p)); vec3 q=vec3(3.95f-p.z,p.y,p.x-150.f); if (p.z>-1.f && abs(q.z)<6.f) d=min(max(d,cabin(q)),leaves(q)); } if (p.x>190.f && p.x<268.f) d=max(d,shaft(p)); if (p.x>254.f) d=max(d,min(tunnel(p,p.x-264.f),p.x-257.f)); return d; }
)
} // namespace genesis::world::deck
