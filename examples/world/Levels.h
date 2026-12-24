#pragma once
// Places of the Death Star away from the way to the reactor: the detention block with its rubbish press, the chasm with a bridge and the column of the tractor beam,
// the port's shaft; the two hangars of levels 3 and 4 are in Docks.h. Each is a level of its own; a lift takes the camera from one to another, so that no level knows of the others.
// One text for the processor and the card, as DeckField.h: room() is metres to the nearest wall, less rather than more; below zero in it.
//
// Levels with a lift alone count from the middle of its cabin, x out of its door; hangars from their opening, x inwards. y up from the deck.
// How the film shows them: cells along a corridor over a lit grating, a chasm with a narrow bridge, a column with a ledge over a shaft without a bottom, a black table
// under a ring of light. Their sizes and how they lie to each other are ours.
#include "Hangar.h"
#include "Core.h"
#include "Command.h"
#include "Gun.h"
#include "Docks.h"

namespace genesis::world::deck {
GENESIS_LEVEL(Ward,kWardGlsl,
    float line(vec3 p, vec3 a, vec3 b) { float x=b.x-a.x; float y=b.y-a.y; float z=b.z-a.z; float t=clamp(((p.x-a.x)*x+(p.y-a.y)*y+(p.z-a.z)*z)/(x*x+y*y+z*z),0.f,1.f); x=p.x-a.x-x*t; y=p.y-a.y-y*t; z=p.z-a.z-z*t; return sqrt(x*x+y*y+z*z); }
    // The room of the guards: eight walls, a desk in the shape of a U, five steps up to the cells.
    float guards(vec3 p) {
        float z=abs(p.z); float d=hollow(p,1.9f,12.6f,0.f,3.7f,5.4f); d=min(d,min(12.6f+5.4f-2.4f-p.x-z,p.x+3.5f-z)*.7071f);
        float desk=max(block(p,5.f,8.6f,-.1f,1.04f,-1.95f,1.95f),-block(p,5.75f,9.f,-1.f,2.f,-1.2f,1.2f)); desk=min(desk,max(block(p,5.12f,5.4f,1.f,1.42f,-1.7f,1.7f),.06f-abs(every(p.z,.85f)))); d=min(d,desk);
        d=min(d,max(max(abs(p.x-9.8f)-.16f,abs(z-3.6f)-.16f),3.25f-p.y)); return min(d,max(max(abs(p.x-9.62f)-.34f,abs(z-3.6f)-.13f),abs(p.y-3.18f)-.13f)); }
    float stairs(vec3 p) { float d=1e3f; for (int i=0;i<5;i++) { float k=float(i); d=min(d,max(10.9f+.36f*k-p.x,p.y-.18f*(k+1.f))); } return d; }
    // Middle of the nearest cell along the corridor; the one that stands open is at 41.4 m, to the left.
    float cell(float x) { return 16.2f+3.6f*clamp(floor((x-14.4f)/3.6f),0.f,16.f); }
    float cells(vec3 p) {
        float z=abs(p.z); float w=1.92f-.36f*abs(p.y-2.45f); float d=min(min(min(p.x-10.9f,77.6f-p.x),min(p.y-.9f,4.f-p.y)),(w-z)*.94f);
        float ex=abs(p.x-cell(p.x)); d=min(d,max(1.42f-ex,(w-.24f-z)*.94f));
        float deep=p.z<0.f && abs(p.x-41.4f)<2.f?2.9f:2.3f; return max(d,min(min(.60f-ex,deep-z),min(p.y-1.24f,3.02f-p.y))); }
    float open_(vec3 p) { float d=hollow(p,39.9f,42.9f,1.24f,3.7f,5.9f); d=min(d,-2.62f-p.z); return min(d,block(p,39.f,44.f,1.f,1.78f,-6.f,-4.95f)); }
    // The press: a pit of twelve metres with water on its floor and rubbish in it. Its two long walls come together and go back, teeth of steel along them; the short ones
    // stand still, and the door is in the farther of those. dRoom.y: 1 when the long walls are nearest.
    float hatch(vec3 p, float y, float z, float c) { float a=max(abs(p.y+14.45f)-y+c,0.f); float b=max(abs(p.z-15.f)-z+c,0.f); return sqrt(a*a+b*b)+min(max(abs(p.y+14.45f)-y,abs(p.z-15.f)-z)+c,0.f)-c; }
    float press(vec3 p) {
        float side=4.2f-dRoom.y*2.4f-abs(p.z-15.f); float tight=1.f-.62f*dRoom.y; float ends=min(p.x-61.f,73.4f-p.x); float d=min(min(ends,side),min(p.y+17.f,-10.4f-p.y));
        d=min(d,max(side-.34f,abs(every(p.y+13.7f,1.1f))-.20f)); d=min(d,max(side-.16f,abs(every(p.x-67.2f,3.1f))-.24f));
        d=min(d,max(ends-.22f,abs(every(p.z-13.35f,3.3f))-.20f));
        float door=hatch(p,1.35f,1.15f,.42f); d=min(d,max(73.22f-p.x,abs(door-.20f)-.20f)); d=max(d,min(-door,min(p.x-72.f,73.85f-p.x)));
        d=min(d,max(73.68f-p.x,hatch(p,1.12f,.92f,.32f))); d=min(d,max(73.58f-p.x,min(max(abs(p.y+14.45f)-.09f,abs(p.z-15.f)-.86f),max(abs(p.z-15.f)-.09f,abs(p.y+14.45f)-1.06f))));
        d=min(d,line(p,vec3(62.4f,-17.4f,15.f-1.8f*tight),vec3(69.f,-15.6f,15.f+2.6f*tight))-.20f); d=min(d,line(p,vec3(65.f,-15.3f,15.f-3.f*tight),vec3(70.6f,-17.6f,15.f-.8f*tight))-.14f); d=min(d,line(p,vec3(68.8f,-17.8f,15.f+1.6f*tight),vec3(66.2f,-14.7f,15.f+3.2f*tight))-.17f);
        float bx=p.x*.94f+p.y*.34f; float by=p.y*.94f-p.x*.34f; return min(d,max(max(abs(bx-57.6f)-.7f,abs(by+38.8f)-.45f),abs(p.z-15.f-1.9f*tight)-.6f)); }
    float room(vec3 p) {
        float d=cabin(p); if (p.x>1.3f && p.x<14.f && p.y>-1.f) d=max(d,min(guards(p),stairs(p))); if (p.x>10.f && p.y>-1.f) d=max(d,min(cells(p),stairs(p))); if (p.x>38.f && p.x<45.f && p.z<-1.f) d=max(d,open_(p));
        if (p.x>58.f && p.z>-1.f) { d=max(d,.66f-line(p,vec3(67.2f,1.76f,1.3f),vec3(67.2f,-11.2f,15.f))); if (p.y<-6.f) d=max(d,press(p)); } return min(d,leaves(p)); }
)

GENESIS_LEVEL(Well,kWellGlsl,
    float hall_(vec3 p, float a, float b) { float w=1.75f-.22f*abs(p.y-1.6f); float d=min(min(min(p.x-a,b-p.x),min(p.y,3.2f-p.y)),(w-abs(p.z))*.97f); return min(d,max(abs(every(p.x-2.f,3.f))-.14f,min(3.2f-p.y,(w-abs(p.z))*.97f)-.13f)); }
    // The chasm: thirteen metres across, no floor to be seen, a bridge as wide as a man's arms.
    float chasm(vec3 p) {
        float z=abs(p.z); float ex=min(p.x-20.f,33.f-p.x); float d=min(min(ex,min(p.y+300.f,170.f-p.y)),15.f-z); float ez=abs(every(p.z,5.f)); float y=abs(every(p.y-9.5f,19.f));
        float door=min(3.4f-z,5.f-p.y); d=min(d,max(max(ex-.55f,1.75f-ez),door)); d=min(d,max(max(ex-1.1f,y-.45f),door));
        return min(d,block(p,19.f,34.f,-.28f,0.f,-.82f,.82f)); }
    // The column of the tractor beam in a round shaft: a ledge around it, four boxes of switches, six more columns further off.
    float beam(vec3 p) {
        float x=p.x-74.f; float r=sqrt(x*x+p.z*p.z); float a=atan(p.z,x); float d=min(22.f-r,min(p.y+460.f,240.f-p.y)); float ey=abs(every(p.y-11.f,22.f));
        float t=a*3.8197186f; float side=abs(t-floor(t+.5f))*r*.2617994f; d=min(d,max(20.9f-r,side-.7f)); d=min(d,max(20.2f-r,ey-.6f));
        float k=a*.9549297f; k=(k-floor(k)-.5f)*1.0471976f; float cx=r*cos(k)-14.f; float cz=r*k; float c=sqrt(cx*cx+cz*cz*.9f); d=min(d,c-1.5f); d=min(d,max(c-2.1f,abs(every(p.y-3.f,11.f))-.8f));
        d=min(d,min(r-2.5f,max(r-3.1f,p.y-3.6f))); d=min(d,max(r-3.1f,abs(p.y-6.4f)-1.f)); d=min(d,max(r-3.3f,abs(every(p.y+5.f,7.5f))-.5f));
        d=min(d,max(r-4.55f,abs(p.y+.17f)-.17f)); float q=a*.6366198f; q=(q-floor(q+.5f))*1.5707963f*r; d=min(d,max(max(r-3.42f,abs(q)-.72f),abs(p.y-1.32f)-.52f));
        return min(d,max(max(abs(p.z)-.72f,abs(p.y+.17f)-.17f),max(p.x-74.f,51.f-p.x))); }
    float room(vec3 p) {
        float d=cabin(p); if (p.x>1.3f && p.x<22.f) d=max(d,hall_(p,1.9f,21.6f)); if (p.x>19.f && p.x<34.f) d=max(d,chasm(p)); if (p.x>31.f && p.x<54.f) d=max(d,hall_(p,31.6f,55.f)); if (p.x>51.9f) d=max(d,beam(p)); return min(d,leaves(p)); }
)

/// The shaft under the exhaust port at the end of the narrow trench: two metres wide at its mouth, wider step by step, and then the tunnel of DeckField.h, whose frames
/// stand here kJoin metres nearer: that far in it goes over into level 0 and nothing of it is seen.
inline constexpr double kJoin=168;
#undef GENESIS_LEVEL
#define GENESIS_LEVEL(TYPE,TEXT,...) struct TYPE : Core { __VA_ARGS__ }; inline constexpr const char* TEXT=#__VA_ARGS__;
GENESIS_LEVEL(Duct,kDuctGlsl,
    // A tube round the height y0, its rings s apart and w deep.
    float tube(vec3 p, float y0, float wide, float s, float w) { float y=p.y-y0; float r=sqrt(y*y+p.z*p.z); return min(wide-r,max(abs(every(p.x-s*.5f,s))-.06f*s,wide-w-r)); }
    float room(vec3 p) {
        float d=min(tube(p,1.f,1.f,2.f,.07f),24.f-p.x); d=max(d,-p.x);
        d=max(d,min(tube(p,1.4f,2.6f,4.f,.22f),min(p.x-20.f,58.f-p.x))); d=max(d,min(tube(p,3.4f,5.2f,8.f,.5f),min(p.x-52.f,92.f-p.x)));
        return max(d,min(tunnel(p,p.x-96.f),p.x-85.f)); }
)
} // namespace genesis::world::deck
