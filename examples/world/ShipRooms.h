#pragma once
// The rooms inside the Star Destroyer, written the way the rooms of the Death Star are (DeckField.h, Levels.h in AIVERSE-SDK-GENESIS, examples/world):
// one text for the processor and the card, no models and no textures. Every kind of room has a program of its own, so it can be shown and hidden alone;
// seen() says which rooms can be in the picture.
//
// The lift knows levels only. A level is one corridor with the lift at its end and doors to its rooms (kLevels); what is behind a door is drawn only while it is open.
// Order of the great rooms after the centre line section of the 1977 "Mandel" blueprint (bow to stern: cargo holds, fighter hangar, main hangar, reactor and engine,
// lift shaft, quarters in the terraces, bridge on top). Their sizes are fitted to our hull of 2600 m; what stands in them, the corridors and the small rooms are made up.
//
// Metres. Ship: x to the bow, y up, z to starboard, 0 in the middle of the length at the height of the side trench. A room counts from kRooms[i].at, turned by
// quarters: turn 0 its x is that of the ship, 1 its x goes to starboard, 2 to the stern, 3 to port; y stays up.
// Rules of the text: floats end in f, no swizzles, no arithmetic of whole vectors, no preprocessor.
#include "ShipParts.h"
#include <vector>

namespace genesis::world::ship {
enum Kind { Bridge, Shaft, Quarters, Hangar, Fighters, Reactor, Engine, Cargo, Corridor, Council, Computers, Cells, Medical, Cabin, Armoury, Post };
inline constexpr int kKinds=16, kRoomCount=34, kLevelCount=8, kFirstCorridor=8;
/// at: where the room's zero stands in the ship. low, high: a box round it, in its own axes. gate: 0 none, 1 a window at x=0 (half its width, its height), 2 an opening
/// in the floor at y=0 (half its width across, its length along x). The first eight are the great rooms, each number that of its kind; then the corridors from the top down.
struct Place { Kind kind; double at[3]; int turn; double low[3], high[3]; int gate; double wide, tall, start; };
inline constexpr Place kRooms[kRoomCount]={
    {Bridge,{-931.5,404,0},2,{0.3,-1.8,-12.7},{33.1,4.8,12.7},1,10.6,4.6,0},
    {Shaft,{-1094,241,0},0,{-10,-200,-10},{15.1,200,10},0,0,0,0},
    {Quarters,{-912,146.2,0},0,{0.9,-0.1,-12.1},{78.1,4.7,12.1},0,0,0,0},
    {Hangar,{8.4,-63.4,0},0,{-0.1,0,-61.1},{319.1,60.1,61.1},2,58.5,247,3},
    {Fighters,{352.6,-54.5,0},0,{-11.1,0,-52.1},{154.1,70.1,52.1},2,34,136,14},
    {Reactor,{-465,-49.2,0},0,{-84.1,-84.1,-84.1},{96.1,84.1,84.1},0,0,0,0},
    {Engine,{-1119.7,-81,0},0,{-0.1,-0.1,-62.1},{290.1,116.1,62.1},0,0,0,0},
    {Cargo,{647.7,-22.5,0},0,{-11.1,-0.1,-26.1},{160.1,44.1,26.1},0,0,0,0},
    {Corridor,{-966.7,404,-16},1,{-1.7,-0.1,-3.5},{42.1,3.9,3.5},0,0,0,0},
    {Corridor,{-913.2,146.2,-19.5},1,{-1.7,-0.1,-3.5},{28.1,3.9,3.5},0,0,0,0},
    {Corridor,{-1076.8,241,-12},1,{-1.7,-0.1,-3.5},{16.1,3.9,3.5},0,0,0,0},
    {Corridor,{329.6,-37.4,-6},1,{-1.7,-0.1,-3.5},{38.1,3.9,3.5},0,0,0,0},
    {Corridor,{339.4,-34.5,6},3,{-1.7,-0.1,-3.5},{35.1,3.9,3.5},0,0,0,0},
    {Corridor,{-366.8,-49.2,-6},1,{-1.7,-0.1,-3.5},{32.1,3.9,3.5},0,0,0,0},
    {Corridor,{-827.5,-81,-10},1,{-1.7,-0.1,-3.5},{22.1,3.9,3.5},0,0,0,0},
    {Corridor,{634.5,-22.5,-6},1,{-1.7,-0.1,-3.5},{41.1,3.9,3.5},0,0,0,0},
    {Council,{-967.9,404,-6},2,{0.9,-0.1,-8.1},{18.7,5.3,8.1},0,0,0,0},
    {Computers,{-967.9,404,10},2,{0.9,-0.1,-6.1},{18.1,4.3,6.1},0,0,0,0},
    {Cabin,{-965.5,404,18},0,{0.9,-0.1,-3.6},{8.3,3,3.6},0,0,0,0},
    {Post,{-967.9,404,23},2,{0.9,-0.1,-5.6},{9.1,3.7,5.6},0,0,0,0},
    {Cabin,{-914.4,146.2,-14},2,{0.9,-0.1,-3.6},{8.3,3,3.6},0,0,0,0},
    {Medical,{-914.4,146.2,-4.5},2,{0.9,-0.1,-5.1},{14.1,3.5,5.1},0,0,0,0},
    {Cabin,{-914.4,146.2,5},2,{0.9,-0.1,-3.6},{8.3,3,3.6},0,0,0,0},
    {Armoury,{-1075.6,241,-5.5},0,{0.9,-0.1,-4.6},{12.1,3.5,4.6},0,0,0,0},
    {Post,{330.8,-37.4,16},0,{0.9,-0.1,-5.6},{9.1,3.7,5.6},0,0,0,0},
    {Armoury,{330.8,-37.4,28},0,{0.9,-0.1,-4.6},{12.1,3.5,4.6},0,0,0,0},
    {Cabin,{338.2,-34.5,-14},2,{0.9,-0.1,-3.6},{8.3,3,3.6},0,0,0,0},
    {Medical,{338.2,-34.5,-24.5},2,{0.9,-0.1,-5.1},{14.1,3.5,5.1},0,0,0,0},
    {Post,{-365.6,-49.2,8},0,{0.9,-0.1,-5.6},{9.1,3.7,5.6},0,0,0,0},
    {Computers,{-365.6,-49.2,21},0,{0.9,-0.1,-6.1},{18.1,4.3,6.1},0,0,0,0},
    {Post,{-826.3,-81,7},0,{0.9,-0.1,-5.6},{9.1,3.7,5.6},0,0,0,0},
    {Cells,{633.3,-22.5,8},2,{0.9,-0.1,-6},{22.4,3.2,2.4},0,0,0,0},
    {Cells,{633.3,-22.5,21},2,{0.9,-0.1,-6},{22.4,3.2,2.4},0,0,0,0},
    {Armoury,{633.3,-22.5,31.5},2,{0.9,-0.1,-4.6},{12.1,3.5,4.6},0,0,0,0}};
/// The door of a kind of room, in the axes of the room: ShipParts.h measures it by q = ((x-this)*side, y-high, z*side).
struct Door { double x, high; int side; };
inline constexpr Door kDoors[kKinds]={{34,0,-1},{16,0,-1},{0,0,1},{320,26,-1},{-12,20,1},{97,0,-1},{291,0,-1},{-12,0,1},{0,0,1},{0,0,1},{0,0,1},{0,0,1},{0,0,1},{0,0,1},{0,0,1},{0,0,1}};
/// A level: its corridor, how long it is, its doors: the room behind, metres along the corridor, the side (that of z).
struct Way { int room; double at; int side; };
struct Level { int corridor; double length; int doors; Way door[6]; };
inline constexpr Level kLevels[kLevelCount]={
    {8,42,5,{{0,16,-1},{16,10,1},{17,26,1},{18,34,-1},{19,39,1}}},
    {9,28,4,{{2,19.5,-1},{20,5.5,1},{21,15,1},{22,24.5,1}}},
    {10,16,2,{{1,12,1},{23,6.5,-1}}},
    {11,38,3,{{3,6,1},{24,22,-1},{25,34,-1}}},
    {12,35,3,{{4,6,1},{26,20,-1},{27,30.5,-1}}},
    {13,32,3,{{5,6,1},{28,14,-1},{29,27,-1}}},
    {14,22,2,{{6,10,1},{30,17,-1}}},
    {15,41,4,{{7,6,-1},{31,14,1},{32,27,1},{33,37.5,1}}}};
/// Half the way across a corridor to the middle of a door, where one space ends and the other begins.
inline constexpr double kPlane=2.8;

GENESIS_LEVEL(BridgeField,kBridgeGlsl,
    // A round front of triangular windows, two pits with desks, a walk between them, alcoves behind.
    float bridge(vec3 p) {
        float z=abs(p.z); float bx=10.4f-p.x; float r=sqrt(bx*bx+p.z*p.z); float d=min(min(p.y,4.6f-p.y),min(24.f-p.x,9.5f-z)); if (bx>0.f) d=min(d,10.f-r);
        d=max(d,min(min(min(p.x-5.2f,18.6f-p.x),min(p.y+1.7f,1.5f-p.y)),2.4f-abs(z-4.1f)));
        d=max(d,min(min(p.x-19.6f,23.6f-p.x),min(min(p.y,3.1f-p.y),min(z-7.f,12.6f-z))));
        if (bx>0.f) {
            float t=atan(p.z,bx); float v=(p.y-1.f)*.4f; float zig=abs(v-abs(every(t*4.0925f,2.f)))*1.72f;
            float w=min(min(min(p.y-1.f,3.5f-p.y),zig-.10f),(1.12f-abs(t))*r); w=min(w,min(r-9.f,11.6f-r)); d=max(d,w);
            d=max(d,min(min(min(r-10.7f,8.f-p.x),p.x+30.f),min(min(p.y+.4f,4.8f-p.y),10.6f-z))); }
        float pz=abs(z-4.1f); float cx=every(p.x-6.4f,1.9f); float ends=max(5.6f-p.x,p.x-18.2f);
        d=min(d,max(max(1.50f-pz,p.y+.95f),ends)); d=min(d,max(max((2.02f-pz+(p.y+.95f)*.28f)*.96f,p.y+.12f),ends)); d=min(d,max(max(abs(abs(cx)-.95f)-.035f,1.42f-pz),max(p.y+.50f,ends)));
        float seat=max(max(abs(cx)-.25f,abs(pz-.80f)-.24f),abs(p.y+1.24f)-.06f); seat=min(seat,max(max(abs(cx)-.24f,abs(pz-.55f)-.04f),abs(p.y+.95f)-.36f)); seat=min(seat,max(max(abs(cx)-.06f,abs(pz-.80f)-.06f),p.y+1.24f)); d=min(d,max(seat,ends));
        float ty=p.y-4.5f; float tz=z-4.1f; d=min(d,max(sqrt(ty*ty+tz*tz)-.55f,2.6f-p.x));
        d=min(d,max(max(abs(every(p.x-3.5f,3.f))-.11f,4.36f-p.y),2.f-p.x)); d=min(d,max(max(abs(every(p.x-12.5f,3.f))-.14f,9.24f-z),max(9.f-p.x,p.x-19.4f)));
        d=min(d,max(max(11.7f-z,p.y-.95f),max(19.f-p.x,p.x-24.f))); return min(d,max(max(12.1f-z+(p.y-.95f)*.2f,p.y-2.3f),max(19.f-p.x,p.x-24.f))); }
    float room(vec3 p) { vec3 q=vec3(34.f-p.x,p.y,-p.z); float d=gateway(q); if (p.x>22.5f && p.x<33.f) d=max(d,passage(p,23.f,32.1f)); if (p.x<25.f) d=max(d,bridge(p)); return min(d,halves(q)); }
)

GENESIS_LEVEL(ShaftField,kShaftGlsl,
    // The lift shaft through the whole height of the ship: rings, rails, cars that hang still, a landing in the middle.
    float well(vec3 p) {
        float r=sqrt(p.x*p.x+p.z*p.z); float ey=every(p.y-6.f,12.f); float a=atan(p.z,p.x)*1.2732395f; float side=abs(a-floor(a+.5f))*r*.7853982f; float d=min(min(9.f-r,200.f-abs(p.y))*.99f,200.f-abs(p.y));
        d=min(d,max(8.3f-r,abs(ey)-.45f)); d=min(d,max(8.0f-r,abs(side-.7f)-.16f)); d=min(d,max(8.6f-r,abs(side-2.6f)-.5f));
        float z=abs(p.z); float cy=every(p.y-34.f-(p.z>0.f?21.f:0.f),60.f); float u=z-6.1f; float car=sqrt(p.x*p.x+u*u)-1.55f; d=min(d,max(car,abs(cy)-1.9f)); d=min(d,max(car+.5f,abs(cy)-2.5f));
        d=min(d,max(max(abs(p.x)-.35f,abs(u-1.7f)-.6f),abs(cy)-1.2f));
        d=min(d,max(max(3.2f-r,abs(p.y+.2f)-.2f),max(3.2f-p.x,z-5.5f))); d=min(d,max(max(abs(p.x-3.3f)-.05f,abs(p.y-1.02f)-.04f),z-5.4f)); d=min(d,max(max(abs(p.x-3.3f)-.04f,abs(every(p.z,1.8f))-.04f),max(p.y-1.02f,z-5.5f)));
        return d; }
    float room(vec3 p) { vec3 q=vec3(16.f-p.x,p.y,-p.z); float d=gateway(q); if (p.x>6.f && p.x<15.f) d=max(d,passage(p,7.4f,14.1f)); if (p.x<9.5f) d=max(d,well(p)); return min(d,halves(q)); }
)

GENESIS_LEVEL(QuartersField,kQuartersGlsl,
    // A corridor with five sleeping rooms on each side and the mess at its end.
    float cell(vec3 p) {
        float x=every(p.x-13.f,9.f); float z=abs(p.z); float d=min(min(min(p.y,2.9f-p.y),4.2f-abs(x)),min(z-2.7f,11.8f-z)); d=max(d,min(min(min(p.y,2.2f-p.y),.75f-abs(x)),min(z-1.2f,3.2f-z)));
        float bx=abs(x); float bz=every(z-5.3f,2.3f); float in_=max(4.f-z,z-11.f); float e=p.y-.55f-1.15f*clamp(floor((p.y-.55f)/1.15f+.5f),0.f,1.f);
        d=min(d,max(max(3.1f-bx,abs(e)-.14f),in_)); d=min(d,max(max(3.05f-bx,abs(abs(bz)-1.15f)-.05f),max(p.y-2.4f,in_-.1f)));
        d=min(d,max(max(bx-.45f,abs(z-7.6f)-1.5f),abs(p.y-.74f)-.04f)); d=min(d,max(max(bx-.10f,abs(z-7.6f)-1.1f),p.y-.74f)); d=min(d,max(max(abs(bx-.95f)-.18f,abs(z-7.6f)-1.4f),abs(p.y-.42f)-.05f)); d=min(d,max(max(abs(bx-.95f)-.05f,abs(abs(z-7.6f)-1.1f)-.05f),p.y-.42f));
        return d; }
    float mess(vec3 p) {
        float x=p.x-66.f; float z=abs(p.z); float d=min(min(p.y,4.6f-p.y),min(12.f-abs(x),12.f-z)); d=min(d,(21.f-abs(x)-z)*.7071f); d=min(d,max(max(abs(every(x-1.5f,3.f))-.14f,4.3f-p.y),-1.f));
        float tx=every(x-2.f,4.f); float tz=z-6.f; float in_=max(abs(x)-8.f,-1.f); d=min(d,max(max(max(abs(tx)-.45f,abs(tz)-2.8f),abs(p.y-.76f)-.04f),in_)); d=min(d,max(max(max(abs(tx)-.08f,abs(abs(tz)-1.9f)-.3f),p.y-.76f),in_));
        d=min(d,max(max(max(abs(abs(tx)-.85f)-.17f,abs(tz)-2.7f),abs(p.y-.45f)-.05f),in_)); return min(d,max(max(max(abs(abs(tx)-.85f)-.05f,abs(abs(tz)-1.9f)-.06f),p.y-.45f),in_)); }
    float room(vec3 p) { float d=gateway(p); if (p.x>1.3f && p.x<56.f) d=max(d,passage(p,1.9f,55.f)); if (p.x>8.4f && p.x<53.6f) d=max(d,cell(p)); if (p.x>53.f) d=max(d,mess(p)); return min(d,halves(p)); }
)

GENESIS_LEVEL(HangarField,kHangarGlsl,
    float rackAt(float x) { return 264.f+17.f*clamp(floor((x-255.5f)/17.f),0.f,2.f); }
    // The great opening in the belly: eight ribs, galleries, two pincers on rails under the ceiling.
    float bay(vec3 p) {
        float z=abs(p.z); float ez=61.f-z; float d=min(min(p.x,253.f-p.x),min(60.f-p.y,ez)); d=min(d,p.y+30.f); d=min(d,max(p.y-3.f,min(min(p.x-3.f,250.f-p.x),58.5f-z)));
        float ex=every(p.x-15.8f,31.6f); d=min(d,max(abs(ex)-1.6f,ez-3.6f-.05f*p.y)); d=min(d,max(abs(ex)-1.2f,57.f-p.y));
        float e=p.y-16.f-14.f*clamp(floor((p.y-16.f)/14.f+.5f),0.f,2.f); d=min(d,min(max(ez-5.4f,abs(e)-.35f),max(abs(ez-5.2f)-.06f,abs(e-1.4f)-.06f)));
        d=min(d,max(abs(z-15.f)-.8f,56.f-p.y)); float cx=abs(p.x-125.f)-46.f; float far=max(max(abs(cx)-6.f,z-18.f),34.f-p.y);
        if (far>1.5f) d=min(d,far-.7f); else {
            d=min(d,max(max(abs(cx)-5.f,z-17.f),abs(p.y-54.2f)-1.7f)); d=min(d,max(max(abs(cx)-1.3f,z-1.3f),abs(p.y-48.f)-6.f)); d=min(d,max(max(abs(cx)-1.6f,z-6.2f),abs(p.y-43.f)-1.1f)); d=min(d,max(max(abs(cx)-1.f,abs(z-5.f-(p.y-39.f)*.22f)-.7f),abs(p.y-39.f)-4.f)*.95f); }
        float gx=p.x-234.f; float gy=p.y-55.f; float gz=z-43.f; float g=sqrt(gx*gx+gy*gy+gz*gz); d=min(d,g-7.5f); d=min(d,max(sqrt(gx*gx+gz*gz)-10.f,54.5f-p.y));
        d=min(d,max(max(p.x-4.f-.3f*abs(p.y-38.f),abs(p.y-38.f)-4.6f),z-20.f)); return d; }
    // The deck before it: the shuttle, six fighters under the ceiling, boxes.
    float hall(vec3 p) {
        float x=p.x-249.f; float y=p.y-26.f; float z=abs(p.z); float ez=28.f-z; float d=min(min(x,61.f-x),min(min(y,26.f-y),ez)); d=min(d,max(abs(p.x-253.f)-1.5f,min(23.f-z,21.f-y)));
        float ex=every(x-6.5f,8.5f); d=min(d,max(max(abs(ex)-.55f,ez-.9f-.06f*y),7.f-x)); d=min(d,max(max(abs(ex)-.4f,25.f-y),7.f-x));
        d=min(d,ship(vec3(p.x-rackAt(p.x),y-17.f,z-18.f))); d=min(d,max(max(abs(p.x-rackAt(p.x))-.34f,abs(z-18.f)-.34f),18.6f-y)); d=min(d,max(max(abs(z-18.f)-.5f,abs(y-23.6f)-.4f),7.f-x));
        d=min(d,shuttle(vec3(p.x-281.f,y,p.z)));
        float i=floor(p.x/5.f); float fx=p.x-i*5.f; float fz=ez-1.5f; float l=dLuck(int(i),p.z>0.f?1:0,31); float edge=max(min(min(fx,5.f-fx),min(fz,4.4f-fz)),0.f)+.8f;
        if (fz<0.f || fz>4.4f) edge=max(-fz,fz-4.4f)+.8f; else if (l>.35f && x>10.f && x<54.f) edge=min(edge,max(max(abs(fx-2.5f)-.8f-.7f*l,abs(fz-2.2f)-1.2f),y-.9f-1.5f*l)); d=min(d,edge);
        return d; }
    float room(vec3 p) { vec3 q=vec3(320.f-p.x,p.y-26.f,-p.z); float d=gateway(q); vec3 w=vec3(p.x,p.y-26.f,p.z); if (p.x>307.f && p.x<319.f) d=max(d,passage(w,308.f,318.1f)); if (p.x<254.f) d=max(d,bay(p)); if (p.x>248.f && p.x<311.f) d=max(d,hall(p)); return min(d,halves(q)); }
)

GENESIS_LEVEL(FightersField,kFightersGlsl,
    // Forty-eight fighters in three rows on both sides of an opening in the floor.
    float alongX(float x) { return 26.f+16.f*clamp(floor((x-18.f)/16.f),0.f,7.f); }
    float tier(float y) { return 29.f+13.f*clamp(floor((y-22.5f)/13.f),0.f,2.f); }
    float rack(vec3 p) {
        float z=abs(p.z); float d=min(min(p.x,154.f-p.x),min(min(p.y+30.f,70.f-p.y),35.f-z)); d=max(d,min(min(p.x,154.f-p.x),min(min(p.y-20.f,66.f-p.y),52.f-z)));
        d=min(d,max(p.y-20.f,min(min(p.x-14.f,150.f-p.x),34.f-z)));
        float bx=alongX(p.x); float ry=tier(p.y); d=min(d,ship(vec3(p.x-bx,p.y-ry,z-43.f))); d=min(d,max(max(abs(p.x-bx)-.34f,abs(z-43.f)-.34f),abs(p.y-ry-3.9f)-2.3f));
        d=min(d,max(max(abs(z-43.f)-.55f,abs(p.y-ry-6.f)-.3f),max(18.f-p.x,p.x-146.f)));
        float e=p.y-35.6f-13.f*clamp(floor((p.y-35.6f)/13.f+.5f),0.f,1.f); d=min(d,max(47.4f-z,abs(e)-.2f)); d=min(d,max(max(abs(z-47.5f)-.05f,abs(e-1.1f)-.05f),-1.f));
        float ex=every(p.x-18.f,16.f); d=min(d,max(max(abs(ex)-.7f,50.4f-z),-1.f)); d=min(d,max(abs(ex)-.6f,68.2f-p.y)); d=min(d,max(max(abs(ex)-.5f,abs(z-36.f)-.5f),20.f-p.y)); d=min(d,max(max(abs(z-12.f)-.7f,abs(p.y-67.4f)-1.f),-1.f));
        d=min(d,max(max(abs(p.x-13.7f)-.05f,abs(p.y-21.05f)-.05f),z-34.f)); d=min(d,max(max(abs(p.x-13.7f)-.05f,abs(every(p.z,3.f))-.05f),max(p.y-21.f,z-34.f))); return d; }
    float room(vec3 p) { vec3 q=vec3(p.x+12.f,p.y-20.f,p.z); float d=gateway(q); if (p.x<1.6f) d=max(d,passage(q,1.9f,13.2f)); if (p.x>-1.f) d=max(d,rack(p)); return min(d,halves(q)); }
)

GENESIS_LEVEL(ReactorField,kReactorGlsl,
    // A ball of a hall whose lower part fills the dome under the belly; the core on its two columns, a ring round it, four bridges.
    float ball(vec3 p) {
        float r=sqrt(p.x*p.x+p.z*p.z); float l=sqrt(r*r+p.y*p.y); float y=abs(p.y); float t=atan(p.z,p.x)*.15915494f; float d=84.f-l;
        float a=t*24.f; float side=abs(a-floor(a)-.5f)*max(r,1.f)*.26179939f; d=min(d,max(81.5f-l,side-.8f)); d=min(d,max(82.4f-l,abs(every(p.y-7.f,14.f))-.6f)); d=min(d,l-21.f);
        float w=6.5f+max(y-26.f,0.f)*max(y-26.f,0.f)*.0024f; d=min(d,max(r-w,19.f-y)*.9f); d=min(d,max(r-w-2.4f,abs(every(y-32.f,11.f))-.8f)*.9f);
        a=t*12.f; side=abs(a-floor(a)-.5f)*max(r,1.f)*.52359878f; d=min(d,max(abs(l-30.f)-.8f,side-.6f));
        d=min(d,max(abs(r-42.f)-3.5f,abs(p.y+.4f)-.4f)); d=min(d,max(abs(abs(r-42.f)-3.3f)-.05f,abs(p.y-1.05f)-.05f));
        float x=abs(p.x); float z=abs(p.z); float arm=min(x,z); float o=max(x,z); d=min(d,max(max(arm-1.7f,abs(p.y+.4f)-.4f),45.f-o)); d=min(d,max(max(abs(arm-1.6f)-.05f,abs(p.y-1.05f)-.05f),45.2f-o)); d=min(d,max(max(arm-.5f,abs(p.y+2.4f)-.9f),40.f-o));
        a=t*32.f; side=abs(a-floor(a)-.5f)*r*.19634954f; d=min(d,max(max(abs(abs(r-42.f)-3.3f)-.04f,side-.04f),abs(p.y-.5f)-.55f));
        return min(d,max(abs(r-42.f)-1.2f,abs(p.y+3.f)-1.f)); }
    float room(vec3 p) { vec3 q=vec3(97.f-p.x,p.y,-p.z); float d=gateway(q); if (p.x>80.f && p.x<96.f) d=max(d,passage(p,81.f,95.1f)); if (p.x<84.5f) d=max(d,ball(p)); return min(d,halves(q)); }
)

GENESIS_LEVEL(EngineField,kEngineGlsl,
    // The hall of the middle engine: the drive on its cradles, the pipe from the reactor, side feeds, walks at half height.
    float hall(vec3 p) {
        float z=abs(p.z); float ez=62.f-z; float y=p.y-58.f; float r=sqrt(y*y+p.z*p.z); float d=min(min(p.x,280.f-p.x),min(min(p.y,116.f-p.y),ez)); d=min(d,(112.f-abs(y)-z)*.7071f);
        float ex=every(p.x-10.f,20.f); d=min(d,max(abs(ex)-1.1f,ez-2.4f)); d=min(d,max(abs(ex)-.9f,112.8f-p.y));
        float body=22.f-1.2f*clamp((abs(every(p.x-20.f,40.f))-15.f)*.5f,0.f,1.f)*4.f; float tail=max(p.x-196.f,0.f); d=min(d,max(r-max(body-tail*.45f,7.f),p.x-232.f)*.86f); d=min(d,max(r-24.5f,max(abs(every(p.x-20.f,40.f))-3.f,p.x-190.f)));
        d=min(d,r-6.f); d=min(d,max(r-8.2f,max(abs(every(p.x-5.f,10.f))-.9f,226.f-p.x)));
        float px=p.x-214.f; float pipe=sqrt(px*px+y*y)-4.6f; d=min(d,pipe); d=min(d,max(pipe-1.3f,abs(every(z-3.f,9.f))-.7f));
        float cr=every(p.x-20.f,40.f); d=min(d,max(max(abs(cr)-2.2f,z-16.f-.10f*(58.f-p.y)),max(p.y-46.f,p.x-190.f))*.97f);
        float wy=p.y-40.f; d=min(d,max(max(abs(z-36.f)-1.8f,abs(wy+.25f)-.25f),4.f-p.x)); d=min(d,max(abs(abs(z-36.f)-1.7f)-.05f,abs(wy-1.05f)-.05f)); d=min(d,max(max(abs(abs(z-36.f)-1.7f)-.04f,abs(every(p.x,2.5f))-.04f),abs(wy-.5f)-.55f)); d=min(d,max(max(abs(ex)-.35f,37.f-z),abs(wy+.8f)-.4f));
        float i=floor(p.x/14.f); float k=floor(z/14.f); float fx=p.x-i*14.f; float fz=z-k*14.f; float l=dLuck(int(i),int(k)+(p.z>0.f?9:0),51); float edge=max(min(min(fx,14.f-fx),min(fz,14.f-fz)),0.f)+1.6f;
        if (l>.45f && k>1.5f && k<3.5f && i>.5f && i<18.5f) { float h=3.f+12.f*(l-.45f); edge=min(edge,max(max(abs(fx-7.f)-3.f-2.f*l,abs(fz-7.f)-2.4f-2.f*l),p.y-h)); edge=min(edge,max(max(abs(fx-7.f)-1.6f,abs(fz-7.f)-1.4f),p.y-h-2.2f)); } return min(d,max(edge,p.y-14.f)); }
    float room(vec3 p) { vec3 q=vec3(291.f-p.x,p.y,-p.z); float d=gateway(q); if (p.x>277.f && p.x<290.f) d=max(d,passage(p,278.f,289.1f)); if (p.x<281.f) d=max(d,hall(p)); return min(d,halves(q)); }
)

GENESIS_LEVEL(CargoField,kCargoGlsl,
    // The hold: containers in stacks along an aisle, a crane over them.
    float hold(vec3 p) {
        float z=abs(p.z); float ez=26.f-z; float d=min(min(p.x,160.f-p.x),min(min(p.y,44.f-p.y),ez)); float ex=every(p.x-10.f,20.f); d=min(d,max(abs(ex)-.8f,ez-1.4f-.05f*p.y)); d=min(d,max(abs(ex)-.6f,42.f-p.y));
        float i=floor(p.x/10.f); float k=clamp(floor((z-5.f)/6.6f),0.f,2.f); float fx=p.x-i*10.f; float fz=z-5.f-k*6.6f; float l=dLuck(int(i),int(k)+(p.z>0.f?7:0),61); float n=floor(l*5.6f); float edge=max(min(min(fx,10.f-fx),min(fz,6.6f-fz)),0.f)+.35f; if (fz<0.f) edge=-fz+.35f; if (fz>6.6f) edge=fz-6.6f+.35f;
        if (n>.5f && i>.5f && i<14.5f && fz>-.4f && fz<7.f) { float h=n*3.1f; float e=every(p.y-1.55f,3.1f); edge=min(edge,max(max(abs(fx-5.f)-4.3f,abs(fz-3.3f)-2.6f)+max(abs(e)-1.40f,0.f)*.7f,p.y-h)*.8f); } d=min(d,max(edge,p.y-16.5f));
        float gx=p.x-92.f; d=min(d,max(max(abs(abs(gx)-3.f)-.7f,abs(p.y-34.f)-1.2f),-1.f)); d=min(d,max(max(abs(gx)-3.6f,abs(p.z-3.f)-2.4f),abs(p.y-36.f)-1.2f)); d=min(d,max(max(abs(abs(gx)-1.4f)-.09f,abs(abs(p.z-3.f)-1.4f)-.09f),abs(p.y-28.f)-7.5f)); d=min(d,max(max(abs(gx)-4.3f,abs(p.z-3.f)-2.6f),abs(p.y-19.f)-1.5f));
        return min(d,max(abs(ez-1.6f)-.5f,abs(p.y-32.f)-.5f)); }
    float room(vec3 p) { vec3 q=vec3(p.x+12.f,p.y,p.z); float d=gateway(q); if (p.x<1.6f) d=max(d,passage(q,1.9f,13.f)); if (p.x>-1.f) d=max(d,hold(p)); return min(d,halves(q)); }
)
GENESIS_LEVEL(CorridorField,kCorridorGlsl,
    // The corridor of a level. x from the middle of the lift's cabin. dWay.x: its length; dDoor[i]: metres along, side, how far open, row of its sign.
    float slot(vec3 p) { float k=-1.f; float far=3.2f; for (int i=0;i<6;i++) { float d=abs(p.x-dDoor[i].x)+(dDoor[i].y*p.z>0.f?0.f:99.f); if (d<far) { far=d; k=float(i); } } return k; }
    vec3 inDoor(vec3 p, float k) { return vec3(4.4f-abs(p.z),p.y,(p.x-dDoor[int(k)].x)*(p.z>0.f?-1.f:1.f)); }
    float room(vec3 p) {
        float e=2.4f-abs(p.z); float d=min(min(p.y,3.8f-p.y),min(p.x-1.9f,dWay.x-p.x)); d=min(d,max(abs(every(p.x-2.7f,1.6f))-.55f,3.64f-p.y));
        if (dWay.x-p.x<1.f) d=min(d,panels(p.z+.6f,p.y,dWay.x-p.x,8));
        float w=panels(p.x,p.y,e,p.z>0.f?5:6); float k=slot(p);
        if (k>-.5f) {
            vec3 q=inDoor(p,k); float o=hole(q.z,q.y); float bare=max(.45f-o,min(1.02f-abs(q.z),q.y-2.7f));
            w=max(w,min(e,bare)); w=min(w,max(max(.02f-o,o-.30f),e-.20f)); w=min(w,max(max(abs(q.z)-.86f,abs(q.y-3.40f)-.13f),e-.09f));
            d=max(min(d,w),gateway(q)); d=min(d,slabs(q,dDoor[int(k)].z)); }
        else d=min(d,w);
        if (p.x<3.3f) d=min(max(d,cabin(p)),leaves(p)); return d; }
)

GENESIS_LEVEL(CouncilField,kCouncilGlsl,
    // The council of the Death Star (Command.h), its walls eight, its table round.
    float council(vec3 p) {
        float x=p.x-10.5f; float z=abs(p.z); float ex=8.f-abs(x); float ez=8.f-z; float ed=8.f-(abs(x)+z)*.7071068f; float e=min(ex,min(ez,ed)); float u=p.z; if (ez<ex) u=x; if (ed<=e) u=(abs(x)-z)*.7071068f; float e2=max(min(ex,ez),min(max(ex,ez),ed));
        float o=p.x<4.f?hole(p.z,p.y):9.f; float w=max(min(clad(u+.6f,p.y,e),e2-.17f),min(e,.45f-o)); w=min(w,max(max(.02f-o,o-.30f),p.x-2.66f)); float d=min(min(p.y,5.2f-p.y),w); float r=sqrt(x*x+p.z*p.z);
        d=min(d,max(abs(r-7.2f)-.25f,4.9f-p.y)); d=min(d,max(max(abs(r-2.7f)-.42f,abs(p.y-4.25f)-.16f),-1.f)); d=min(d,max(abs(abs(x)-1.f)-.04f,max(abs(z-2.45f)-.04f,4.2f-p.y)));
        d=min(d,max(r-2.9f,abs(p.y-.76f)-.045f)); d=min(d,max(r-2.65f,abs(p.y-.66f)-.07f)); d=min(d,max(r-1.05f+.35f*p.y,p.y-.7f));
        float t=atan(p.z,x)*1.9098593f; t=(t-floor(t)-.5f)*.5235988f; float cx=abs(r*cos(t-1.5707963f)); float cz=r*cos(t)-3.75f;
        float s=max(max(cx-.31f,abs(cz)-.31f),abs(p.y-.45f)-.075f); s=min(s,max(max(cx-.31f,abs(cz-.33f-(p.y-.8f)*.13f)-.055f),abs(p.y-.93f)-.46f)); s=min(s,max(max(abs(cx-.35f)-.045f,abs(cz-.02f)-.27f),abs(p.y-.62f)-.035f)); s=min(s,max(max(cx-.07f,abs(cz)-.07f),p.y-.42f)); s=min(s,max(max(cx-.28f,abs(cz)-.05f),p.y-.05f)); return min(d,s*.96f); }
    float room(vec3 p) { float d=max(gateway(p),min(min(p.y,-hole(p.z,p.y)),min(p.x-1.f,3.2f-p.x))); if (p.x>2.2f) d=max(d,council(p)); return min(d,halves(p)); }
)

GENESIS_LEVEL(ComputersField,kComputersGlsl,
    // Racks in two rows, a column of light between them, a desk before the screen at the end.
    float racks(vec3 p) {
        float k=clamp(floor((p.x-4.9f)/2.4f+.5f),0.f,4.f); float x=abs(p.x-4.9f-2.4f*k); float z=abs(abs(p.z)-3.3f); float far=max(max(x-1.06f,z-.6f),p.y-2.75f); if (far>.4f) return far-.02f;
        float d=max(max(x-1.05f,z-.44f),p.y-2.6f); d=min(d,max(max(abs(x-1.f)-.05f,z-.56f),p.y-2.72f)); d=min(d,max(max(x-1.05f,z-.54f),abs(p.y-1.32f)-.05f)); d=min(d,max(max(x-1.05f,z-.56f),max(p.y-2.72f,2.56f-p.y))); d=min(d,max(max(x-1.05f,z-.56f),p.y-.14f));
        return min(d,max(max(abs(every(x-.25f,.5f))-.215f,x-.95f),max(z-.50f,abs(every(p.y-.40f,.40f))-.155f))); }
    float room(vec3 p) {
        float d=gateway(p); if (p.x<1.7f) return min(d,halves(p)); float c=chamber(p,18.f,6.f,4.2f); c=min(c,racks(p));
        float x=p.x-9.7f; float r=sqrt(x*x+p.z*p.z); c=min(c,r-.52f); c=min(c,max(r-.72f,p.y-.9f)); c=min(c,max(r-.72f,3.1f-p.y)); c=min(c,max(r-.62f,abs(every(p.y-2.f,.55f))-.05f));
        c=min(c,max(max(abs(p.x-16.3f)-.42f,abs(p.z)-2.4f),max(p.y-1.12f,(p.y-.92f+(p.x-16.3f)*-.42f)*.92f))); c=min(c,chair(15.3f-p.x,p.y,every(p.z,2.2f)+(abs(p.z)>2.f?9.f:0.f))); c=min(c,max(max(17.8f-p.x,abs(p.z)-3.3f),abs(p.y-2.45f)-.95f));
        return min(max(d,c),halves(p)); }
)

GENESIS_LEVEL(CellsField,kCellsGlsl,
    // The cells of the Death Star (Levels.h, Ward): ribs, a grating with light under it. The one that stands open is at 13.2 m, to the left.
    float cell(float x) { return 6.f+3.6f*clamp(floor((x-4.2f)/3.6f),0.f,4.f); }
    float cells(vec3 p) {
        float z=abs(p.z); float w=1.92f-.36f*abs(p.y-1.55f); float d=min(min(min(p.x-2.9f,22.3f-p.x),min(p.y,3.1f-p.y)),(w-z)*.94f);
        float ex=abs(p.x-cell(p.x)); d=min(d,max(1.42f-ex,(w-.24f-z)*.94f)); d=min(d,max(max(p.x-3.2f,-1.f),(1.66f-z)*.94f));
        float deep=p.z<0.f && abs(p.x-13.2f)<2.f?2.9f:2.3f; return max(d,min(min(.62f-ex,deep-z),min(p.y-.34f,2.42f-p.y))); }
    float open_(vec3 p) { float d=hollow(p,11.7f,14.7f,.34f,2.8f,5.9f); d=min(d,-2.62f-p.z); return min(d,block(p,11.f,16.f,0.f,.88f,-6.f,-4.95f)); }
    float room(vec3 p) { float d=max(gateway(p),min(min(p.y,-hole(p.z,p.y)),min(p.x-1.f,3.3f-p.x))); if (p.x>2.5f) d=max(d,cells(p)); if (p.x>11.f && p.x<16.f && p.z<-1.f) d=max(d,open_(p)); return min(d,halves(p)); }
)

GENESIS_LEVEL(MedicalField,kMedicalGlsl,
    // Six beds, each under an arch that looks through who lies there; a tank at the end.
    float bed(vec3 p) {
        float x=p.x-5.f-3.f*clamp(floor((p.x-5.f)/3.f+.5f),0.f,2.f); float z=abs(p.z)-3.62f; float far=max(max(abs(x)-1.1f,abs(z)-1.3f),p.y-1.9f); if (far>.4f) return far-.02f;
        float d=max(max(abs(x)-.44f,abs(z)-1.08f),abs(p.y-.74f)-.05f); d=min(d,max(max(abs(x)-.40f,abs(z)-1.04f),abs(p.y-.84f)-.06f)); d=min(d,max(max(abs(x)-.34f,abs(z-.8f)-.2f),abs(p.y-.93f)-.06f)); d=min(d,max(max(abs(x)-.24f,abs(z)-.62f),p.y-.7f)); d=min(d,max(max(abs(x)-.50f,abs(z)-.98f),p.y-.10f));
        float y=max(p.y-.95f,0.f); float a=sqrt(x*x+y*y); return min(d,max(abs(a-.80f)-.06f,abs(z+.25f)-.16f)); }
    float room(vec3 p) {
        float d=gateway(p); if (p.x<1.7f) return min(d,halves(p)); float c=min(chamber(p,14.f,5.f,3.4f),bed(p));
        float x=p.x-12.5f; float r=sqrt(x*x+p.z*p.z); c=min(c,r-.78f); c=min(c,max(r-1.05f,p.y-.42f)); c=min(c,max(r-1.05f,2.75f-p.y)); c=min(c,max(r-.84f,abs(p.y-1.6f)-.035f)); c=min(c,max(max(abs(abs(p.z)-2.3f)-.55f,13.3f-p.x),p.y-1.95f));
        c=min(c,max(max(abs(p.x-8.f)-.75f,abs(p.z)-.36f),abs(p.y-.88f)-.035f)); c=min(c,max(max(abs(p.x-8.f)-.60f,abs(p.z)-.24f),p.y-.86f)); return min(max(d,c),halves(p)); }
)

GENESIS_LEVEL(CabinField,kCabinGlsl,
    // A cabin of an officer: a bunk in a niche, a desk, lockers, a low table.
    float room(vec3 p) {
        float d=gateway(p); if (p.x<1.7f) return min(d,halves(p)); float c=chamber(p,8.2f,3.5f,2.9f);
        c=min(c,max(max(abs(p.x-6.1f)-1.12f,2.36f-p.z),p.y-.40f)); c=min(c,max(max(abs(p.x-6.1f)-1.06f,2.42f-p.z),abs(p.y-.48f)-.10f)); c=min(c,max(max(abs(p.x-6.98f)-.16f,abs(p.z-2.92f)-.38f),abs(p.y-.62f)-.07f)); c=min(c,max(max(abs(abs(p.x-6.1f)-1.24f)-.09f,2.28f-p.z),p.y-2.35f)); c=min(c,max(max(abs(p.x-6.1f)-1.3f,2.28f-p.z),abs(p.y-2.42f)-.09f));
        float u=p.x-3.9f; c=min(c,max(max(abs(u)-1.22f,p.z+2.82f),p.y-2.3f)); c=min(c,max(max(abs(every(u-.4f,.8f))-.37f,abs(u)-1.18f),max(p.z+2.78f,abs(p.y-1.2f)-1.02f)));
        c=min(c,max(max(7.42f-p.x,abs(p.z+.7f)-1.25f),abs(p.y-.74f)-.035f)); c=min(c,max(max(7.55f-p.x,abs(abs(p.z+.7f)-1.05f)-.16f),p.y-.74f)); c=min(c,max(max(7.86f-p.x,abs(p.z+.7f)-.62f),abs(p.y-1.32f)-.34f)); c=min(c,chair(6.95f-p.x,p.y,p.z+.7f));
        float x=p.x-4.3f; float z=p.z-2.1f; float r=sqrt(x*x+z*z); c=min(c,max(r-.40f,abs(p.y-.44f)-.03f)); c=min(c,max(r-.06f,p.y-.44f)); c=min(c,max(r-.22f,p.y-.03f)); return min(max(d,c),halves(p)); }
)

GENESIS_LEVEL(ArmouryField,kArmouryGlsl,
    // Rifles upright in racks along both walls, a bench, shelves with cases.
    float arms(vec3 p) {
        float e=4.5f-abs(p.z); float in_=max(3.f-p.x,p.x-11.3f); if (e>1.1f) return max(e-.72f,in_-.1f);
        float u=every(p.x-.17f,.34f); float d=max(max(e-.24f,p.y-2.35f),in_); d=min(d,max(max(e-.68f,p.y-.34f),in_)); d=min(d,max(max(abs(p.y-1.62f)-.035f,e-.40f),in_)); d=min(d,max(max(abs(p.y-2.42f)-.07f,e-.66f),in_)); d=min(d,max(max(abs(every(p.x-3.f,2.075f))-.05f,e-.62f),max(p.y-2.4f,in_-.05f)));
        float g=max(max(abs(u)-.032f,abs(e-.48f)-.055f),abs(p.y-1.05f)-.23f); g=min(g,max(sqrt(u*u+(e-.48f)*(e-.48f))-.020f,abs(p.y-1.50f)-.36f)); g=min(g,max(sqrt(u*u+(e-.48f)*(e-.48f))-.032f,abs(p.y-1.84f)-.05f)); g=min(g,max(max(abs(u)-.024f,abs(e-.43f)-.075f),abs(p.y-.60f)-.20f)); g=min(g,max(max(abs(u)-.022f,abs(e-.585f)-.028f),abs(p.y-1.12f)-.15f)); g=min(g,max(max(abs(u)-.026f,abs(e-.60f)-.06f),abs(p.y-.90f)-.035f));
        return min(d,max(g,in_+.12f)); }
    float room(vec3 p) {
        float d=gateway(p); if (p.x<1.7f) return min(d,halves(p)); float c=min(chamber(p,12.f,4.5f,3.4f),arms(p)); float x=p.x-7.f; float z=abs(p.z);
        c=min(c,max(max(abs(x)-1.7f,z-.62f),abs(p.y-.90f)-.05f)); c=min(c,max(max(abs(x)-1.55f,z-.50f),p.y-.88f)); c=min(c,max(max(abs(x+.5f)-.42f,abs(p.z-.1f)-.26f),abs(p.y-1.04f)-.10f)); c=min(c,max(max(abs(x-.75f)-.30f,abs(p.z+.15f)-.20f),abs(p.y-1.02f)-.07f));
        float k=every(p.y-.42f,.62f); c=min(c,max(max(11.42f-p.x,z-2.6f),max(abs(every(p.y-.10f,.62f))-.03f,p.y-2.0f))); c=min(c,max(max(11.48f-p.x,max(abs(every(p.z,.9f))-.37f,z-2.5f)),max(abs(k)-.20f,p.y-1.9f))); c=min(c,max(max(11.42f-p.x,abs(z-2.62f)-.04f),p.y-2.f));
        return min(max(d,c),halves(p)); }
)

GENESIS_LEVEL(PostField,kPostGlsl,
    // A post: the desk of the guards of the Death Star (Levels.h, Ward), desks along the walls, screens over the end.
    float room(vec3 p) {
        float d=gateway(p); if (p.x<1.7f) return min(d,halves(p)); float z=abs(p.z); float c=chamber(p,9.f,5.5f,3.6f);
        float desk=max(block(p,4.4f,7.4f,-.1f,1.04f,-1.95f,1.95f),-block(p,5.15f,9.f,-1.f,2.f,-1.2f,1.2f)); desk=min(desk,max(block(p,4.52f,4.8f,1.f,1.42f,-1.7f,1.7f),.06f-abs(every(p.z,.85f)))); c=min(c,desk); c=min(c,chair(p.x-5.95f,p.y,p.z));
        c=min(c,max(max(abs(p.x-5.8f)-2.6f,4.72f-z),max(p.y-1.18f,(p.y-.90f-(z-4.72f)*.42f)*.92f))); c=min(c,max(max(abs(every(p.x-5.8f,1.3f))-.56f,abs(p.x-5.8f)-2.5f),max(5.38f-z,abs(p.y-1.92f)-.48f)));
        float s=p.x-5.8f-2.6f*clamp(floor((p.x-5.8f)/2.6f+.5f),-1.f,1.f); c=min(c,chair(4.05f-z,p.y,s));
        c=min(c,max(max(8.8f-p.x,abs(every(p.z,2.1f))-.96f),max(z-3.1f,abs(p.y-2.05f)-.78f))); return min(max(d,c),halves(p)); }
)
#undef GENESIS_LEVEL

/// What moves in a room: how far its door is open; in a corridor the door of the lift, and each of the others.
struct State { vec4 room{}, door[6]{}; };
inline State stateOf(int level, float lift, const float* open) { State s; s.room.x=lift; const Level& l=kLevels[level]; for (int i=0;i<l.doors;++i) s.door[i]={float(l.door[i].at),float(l.door[i].side),open ? open[i] : 0.f,0}; return s; }
inline int levelOf(int corridor) { return corridor-kFirstCorridor; }

/// Metres to the nearest wall of a room, in its own axes; below zero in the wall.
inline float field(int room, vec3 p, const State& state=State()) {
    const auto ask=[&](auto f) { f.dRoom=state.room; for (int i=0;i<6;++i) f.dDoor[i]=state.door[i]; if (kRooms[room].kind==Corridor) f.dWay.x=float(kLevels[levelOf(room)].length); return f.room(p); };
    switch (kRooms[room].kind) { case Bridge: return ask(BridgeField{}); case Shaft: return ask(ShaftField{}); case Quarters: return ask(QuartersField{}); case Hangar: return ask(HangarField{});
        case Fighters: return ask(FightersField{}); case Reactor: return ask(ReactorField{}); case Engine: return ask(EngineField{}); case Cargo: return ask(CargoField{}); case Corridor: return ask(CorridorField{});
        case Council: return ask(CouncilField{}); case Computers: return ask(ComputersField{}); case Cells: return ask(CellsField{}); case Medical: return ask(MedicalField{}); case Cabin: return ask(CabinField{}); case Armoury: return ask(ArmouryField{}); default: return ask(PostField{}); } }
struct Point { double x, y, z; };
inline Point inRoom(int i, Point s) { const Place& r=kRooms[i]; const double x=s.x-r.at[0], y=s.y-r.at[1], z=s.z-r.at[2]; switch (r.turn) { case 0: return {x,y,z}; case 1: return {z,y,-x}; case 2: return {-x,y,-z}; default: return {-z,y,x}; } }
inline Point inShip(int i, Point p) { const Place& r=kRooms[i]; Point s=p; switch (r.turn) { case 1: s={-p.z,p.y,p.x}; break; case 2: s={-p.x,p.y,-p.z}; break; case 3: s={p.z,p.y,-p.x}; break; default: break; } return {s.x+r.at[0],s.y+r.at[1],s.z+r.at[2]}; }
/// The room the eye is in, -1 outside of all. It changes in the middle of a door.
inline int roomAt(Point s) {
    for (int i=0;i<kRoomCount;++i) { const Place& r=kRooms[i]; const Point p=inRoom(i,s); if (!(p.x>r.low[0] && p.x<r.high[0] && p.y>r.low[1] && p.y<r.high[1] && p.z>r.low[2] && p.z<r.high[2])) continue;
        State st; if (r.kind==Corridor) { if (std::abs(p.z)>kPlane) continue; const float all[6]={1,1,1,1,1,1}; st=stateOf(levelOf(i),1,all); } else { st.room.x=1; const Door& d=kDoors[r.kind]; if ((p.x-d.x)*d.side<1.6) continue; }
        if (field(i,vec3(float(p.x),float(p.y),float(p.z)),st)>-.05f) return i; } return -1; }
/// Occlusion: the rooms that can be in the picture, the farthest first, the eye's own last: in this order they are drawn over each other. Inside these are the eye's own room and
/// what is behind open doors; open[level][door] says how far each is open. From outside a room is seen only through its opening: the eye must be on the open side of it,
/// and it must cover more than `least` pixels (pixel: the size of one at a distance of a metre).
inline std::vector<int> seen(Point s, const float (*open)[6], double pixel, double least=2) {
    std::vector<int> out;
    if (const int in=roomAt(s);in>=0) { out.push_back(in);
        for (std::size_t k=0;k<out.size();++k) for (int l=0;l<kLevelCount;++l) for (int i=0;i<kLevels[l].doors;++i) { if (!open || open[l][i]<=0) continue; const int a=kLevels[l].corridor, b=kLevels[l].door[i].room, other=out[k]==a ? b : out[k]==b ? a : -1; if (other>=0 && std::find(out.begin(),out.end(),other)==out.end()) out.push_back(other); }
        std::reverse(out.begin(),out.end()); return out; }
    for (int i=0;i<kFirstCorridor;++i) { const Place& r=kRooms[i]; if (!r.gate) continue; const Point p=inRoom(i,s);
        const double front=r.gate==1 ? -p.x : -p.y; if (front<=0) continue;
        // From below the hull's own wedge stands before the bridge: where the line of sight passes the level y=0 there must be no ship.
        if (r.gate==1 && s.y<0) { const double t=r.at[1]/(r.at[1]-s.y), x=r.at[0]+(s.x-r.at[0])*t, z=s.z*t; if (x<1294 && std::abs(z)<(1294-x)*.2983) continue; }
        const double cx=r.gate==1 ? 0 : r.start+r.tall/2, cy=r.gate==1 ? r.tall/2 : 0, d2=(p.x-cx)*(p.x-cx)+(p.y-cy)*(p.y-cy)+p.z*p.z, far=std::sqrt(d2);
        const double area=2*r.wide*r.tall*(front/far)/d2; if (area>least*least*pixel*pixel) out.push_back(i); }
    return out; }
} // namespace genesis::world::ship
