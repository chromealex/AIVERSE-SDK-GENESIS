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
struct Given { vec4 dPlan; };

GENESIS_BOTH(Field,kDeckGlsl,
    float dLuck(int x, int y, int z) { uint h=(uint(x)*0x8da6b343u)^(uint(y)*0xd8163841u)^(uint(z)*0xcb1ab31fu); h^=h>>13; h*=0x5bd1e995u; h^=h>>15; h*=0x2c1b3c6du; h^=h>>12; return float(h>>8)*5.9604645e-8f; }
    // From the middle of the nearest of things that stand s apart.
    float every(float x, float s) { return x-s*floor(x/s+.5f); }
    float hollow(vec3 p, float x0, float x1, float y0, float y1, float w) { return min(min(min(p.x-x0,x1-p.x),min(p.y-y0,y1-p.y)),w-abs(p.z)); }
    float block(vec3 p, float x0, float x1, float y0, float y1, float z0, float z1) { return max(max(max(x0-p.x,p.x-x1),max(y0-p.y,p.y-y1)),max(z0-p.z,p.z-z1)); }
    // Boxes along the walls of the hangar, one square of seven metres each.
    float crates(vec3 p) {
        float i=floor(p.x/7.f); float s=p.z>0.f?1.f:0.f; float fx=p.x-i*7.f; float fz=abs(p.z)-29.f; float edge=max(min(min(fx,7.f-fx),min(fz,7.f-fz)),0.f)+1.3f; if (fz<0.f || fz>7.f) return max(-fz,fz-7.f)+1.3f;      // no box comes nearer to the edge of its square
        float l=dLuck(int(i),int(s),1); if (l<.42f || i<2.5f || i>13.5f) return edge;
        float a=.9f+1.2f*dLuck(int(i),int(s),2); float b=.8f+1.1f*dLuck(int(i),int(s),3); float h=1.1f+1.3f*dLuck(int(i),int(s),4); float up=l>.7f?.62f:.0f;
        float d=max(max(abs(fx-3.5f)-a,abs(fz-3.5f)-b),p.y-h); if (up>0.f) d=min(d,max(max(abs(fx-3.3f)-a*up,abs(fz-3.7f)-b*up),p.y-h*1.7f)); return min(d,edge);
    }
    float hangar(vec3 p) {
        float d=hollow(p,1.5f,110.f,0.f,26.f,42.f); float ex=every(p.x-4.f,8.f); float ez=42.f-abs(p.z);
        d=max(d,hollow(p,45.f,71.f,-.35f,4.f,13.f));                                                     // the lift, a hand lower than the deck
        d=min(d,max(abs(ex)-.7f,ez-1.f-.10f*p.y)); d=min(d,max(abs(ex)-.45f,24.6f-p.y)); d=min(d,max(abs(abs(p.z)-14.f)-.6f,23.7f-p.y));
        float rail=max(abs(ez-4.7f)-.05f,abs(p.y-11.2f)-.05f); rail=min(rail,max(max(abs(ez-4.7f)-.04f,abs(every(p.x,4.f))-.04f),abs(p.y-10.6f)-.6f));
        d=min(d,min(max(ez-5.f,abs(p.y-9.8f)-.25f),rail));
        d=min(d,block(p,104.f+.35f*abs(p.y-16.f),111.f,12.6f,19.4f,-17.f,17.f));                          // the bay of the control room
        d=min(d,max(108.6f-p.x,max(1.2f-min(3.9f-p.y,2.9f-abs(p.z))-1.2f,max(p.y-5.f,abs(p.z)-4.f))));    // the frame of the door
        d=min(d,crates(p));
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
        float d=-1e3f; if (p.x<112.f) d=hangar(p); if (p.x>103.f && p.x<204.f) d=max(d,corridor(p)); if (p.x>190.f && p.x<268.f) d=max(d,shaft(p)); if (p.x>254.f) d=max(d,min(tunnel(p,p.x-264.f),p.x-257.f)); return d; }
)
} // namespace genesis::world::deck
