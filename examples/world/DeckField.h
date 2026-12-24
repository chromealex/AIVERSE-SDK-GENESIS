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
    // Boxes along the walls of the hangar, one square of seven metres each.
    float crates(vec3 p) {
        float i=floor(p.x/7.f); float s=p.z>0.f?1.f:0.f; float fx=p.x-i*7.f; float fz=abs(p.z)-29.f; float edge=max(min(min(fx,7.f-fx),min(fz,7.f-fz)),0.f)+1.3f; if (fz<0.f || fz>7.f) return max(-fz,fz-7.f)+1.3f;      // no box comes nearer to the edge of its square
        float l=dLuck(int(i),int(s),1); if (l<.42f || i<2.5f || i>13.5f) return edge;
        float a=.9f+1.2f*dLuck(int(i),int(s),2); float b=.8f+1.1f*dLuck(int(i),int(s),3); float h=1.1f+1.3f*dLuck(int(i),int(s),4); float up=l>.7f?.62f:.0f;
        float d=max(max(abs(fx-3.5f)-a,abs(fz-3.5f)-b),p.y-h); if (up>0.f) d=min(d,max(max(abs(fx-3.3f)-a*up,abs(fz-3.7f)-b*up),p.y-h*1.7f)); return min(d,edge);
    }
    // Fighters under the beams, three on a side, nose to the opening: a ball of 3.4 m between two tall plates of six sides, held from above. Middle of the nearest one.
    float berth(float x) { return 32.f+24.f*clamp(floor((x-20.f)/24.f),0.f,2.f); }
    float fighter(vec3 p) {
        float x=p.x-berth(p.x); float y=p.y-5.1f; float z=abs(abs(p.z)-22.f); float far=max(max(abs(x)-4.f,abs(y)-4.5f),z-3.6f); if (p.y>10.2f) far=max(max(abs(x)-.6f,z-.6f),10.2f-p.y); if (far>1.2f) return far-.6f;
        float r=sqrt(x*x+y*y+z*z); float d=r-1.7f; float u=sqrt(y*y+z*z); d=min(d,max(max(abs(x)-.95f,u-1.12f),-1.38f-x));
        float a=sqrt(x*x+y*y); d=min(d,max(a-(.86f-.12f*z),z-3.05f)*.96f); d=min(d,max(a-1.02f,abs(z-2.82f)-.16f));
        float e=plate(x,y); d=min(d,max(e,abs(z-3.1f)-.06f)); d=min(d,max(max(e,-e-.24f),abs(z-3.1f)-.12f));
        d=min(d,max(max(e,min(abs(y),abs(abs(x)-abs(y)*.40f))-.085f),abs(z-3.1f)-.10f));
        d=min(d,max(max(abs(x)-.34f,abs(z)-.34f),max(1.55f-y,p.y-23.9f))); return min(d,max(max(abs(x)-.75f,abs(z)-.75f),abs(y-1.72f)-.16f)); }
    float hangar(vec3 p) {
        float d=hollow(p,1.5f,110.f,0.f,26.f,42.f); float ex=every(p.x-4.f,8.f); float ez=42.f-abs(p.z);
        d=max(d,hollow(p,45.f,71.f,-.35f,4.f,13.f));                                                     // the lift, a hand lower than the deck
        d=min(d,max(abs(ex)-.7f,ez-1.f-.10f*p.y)); d=min(d,max(abs(ex)-.45f,24.6f-p.y)); d=min(d,max(abs(abs(p.z)-14.f)-.6f,23.7f-p.y));
        float rail=max(abs(ez-4.7f)-.05f,abs(p.y-11.2f)-.05f); rail=min(rail,max(max(abs(ez-4.7f)-.04f,abs(every(p.x,4.f))-.04f),abs(p.y-10.6f)-.6f));
        d=min(d,min(max(ez-5.f,abs(p.y-9.8f)-.25f),rail));
        d=min(d,block(p,104.f+.35f*abs(p.y-16.f),111.f,12.6f,19.4f,-17.f,17.f));                          // the bay of the control room
        d=min(d,max(108.6f-p.x,max(1.2f-min(3.9f-p.y,2.9f-abs(p.z))-1.2f,max(p.y-5.f,abs(p.z)-4.f))));    // the frame of the door
        d=min(d,crates(p)); d=min(d,fighter(p));
        d=min(d,max(max(abs(abs(p.z)-22.f)-.5f,abs(p.y-23.6f)-.45f),max(18.f-p.x,p.x-94.f)));                 // the beam that carries the fighters
        float pipe=ez-1.15f; float up=p.y-20.6f; d=min(d,sqrt(pipe*pipe+up*up)-.34f); up=p.y-21.6f; d=min(d,sqrt(pipe*pipe+up*up)-.20f);
        return max(d,hollow(p,-12.f,6.f,0.f,22.f,30.f));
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
