#pragma once
// Level 0 of the Death Star: hangar 327, the way out of it, the control room over it, the corridor to the lift. Its walls, then what they are made of and what lights them.
// x: from the opening inwards, y: up from the deck, z: to the right. The hall is 75 metres deep with room for a ship of 35 by 26; its opening is 42 by 12.5. Behind it x counts 35 metres on (room()).
#include "Freighter.h"

namespace genesis::world::deck {
#undef GENESIS_LEVEL
#define GENESIS_LEVEL(TYPE,TEXT,...) struct TYPE : Visitor { __VA_ARGS__ }; inline constexpr const char* TEXT=#__VA_ARGS__;
GENESIS_LEVEL(Front,kFrontGlsl,
    // The opening of the hangar: 42 by 12.5 metres, a rectangle with round corners over a low sill, metres to its edge, below zero in it.
    float portal(vec3 p) { float x=abs(p.z)-19.2f; float y=abs(p.y-6.75f)-4.45f; float u=max(x,0.f); float v=max(y,0.f); return sqrt(u*u+v*v)+min(max(x,y),0.f)-1.8f; }
    // A hole with eight sides, u from its middle, its height y0 to y1, corners cut by c; below zero in it.
    float eight(float u, float y, float w, float y0, float y1, float c) { float x=abs(u)-w; float v=abs(y-(y0+y1)*.5f)-(y1-y0)*.5f; return max(max(x,v),(x+v+c)*.7071f); }
    // The kind of the panel number i of a wall: 0 gives light, 1 has grilles, 2 long ribs, 3 boxes.
    int kind(float i, int s) { if (abs(every(i,4.f))<.25f) return 0; return 1+int(dLuck(int(i),s,71)*2.99f); }
    // Panels 1.2 m wide, bolted to a wall; e: metres off it. Nothing on them is thicker than .17.
    float panels(float u, float y, float e, int s) {
        if (e>.5f) return e-.17f;
        float i=floor(u/1.2f); float x=abs(u-(i+.5f)*1.2f); int k=kind(i,s); float d=min(e,max(x-.585f,e-.05f));
        d=min(d,max(max(x-.55f,abs(y-.27f)-.19f),e-.10f)); d=min(d,max(max(abs(x-.46f)-.035f,abs(y-.27f)-.10f),e-.14f));
        if (k==1) {
            d=min(d,max(max(x-.48f,abs(abs(y-1.62f)-.16f)-.12f),max(abs(every(y,.06f))-.012f,e-.10f))); d=min(d,max(max(max(abs(y-1.62f)-.31f,.29f-abs(y-1.62f)),x-.52f),e-.12f));
            d=min(d,max(max(x-.50f+.08f*(y-1.95f),abs(y-2.60f)-.62f),e-.11f)); d=min(d,max(max(x-.17f,abs(y-2.55f)-.50f),e-.15f)); d=min(d,max(max(x-.46f,abs(y-.92f)-.34f),e-.11f)); d=min(d,max(max(abs(x-.06f)-.03f,abs(y-1.0f)-.08f),e-.17f));
        } else if (k==2) {
            d=min(d,max(max(abs(x-.36f)-.12f,abs(y-1.95f)-1.32f),e-.13f)); d=min(d,max(max(x-.07f,abs(y-1.95f)-1.32f),e-.10f)); d=min(d,max(max(x-.42f,abs(abs(y-1.9f)-.62f)-.05f),e-.16f));
        } else if (k==3) {
            d=min(d,max(max(x-.50f,abs(y-1.02f)-.42f),e-.12f)); d=min(d,max(max(x-.50f,abs(y-1.66f)-.13f),max(abs(every(y,.065f))-.014f,e-.10f))); d=min(d,max(max(x-.46f-.05f*(y-2.5f),abs(y-2.55f)-.60f),e-.10f)); d=min(d,max(max(abs(x-.30f)-.09f,abs(y-2.5f)-.42f),e-.14f));
        }
        d=min(d,max(max(x-.54f,abs(y-3.66f)-.30f),e-.09f)); return min(d,max(.6f-x,e-.17f)); }
    // The side walls run down into the deck in an arc of 3.4 metres: free space over that arc, e metres off the wall.
    float arc(float e, float y) { float a=3.4f-e; float b=3.4f-y; return a>0.f && b>0.f ? 3.4f-sqrt(a*a+b*b) : min(e,y); }
    // The right wall: a rib every 4.6 metres with a rod of light down its middle and out over its foot, dark plates between them.
    float ribs(float u, float y, float e) {
        float w=arc(e,y); if (w>1.6f || e>7.f) return max(w-.62f,e-6.f); float x=abs(every(u-9.3f,4.6f)); float i=floor((u-7.f)/4.6f); float d=max(w-.02f,e-3.9f);
        d=min(d,max(max(x-.62f,w-.36f),e-5.1f)); d=min(d,max(max(x-.30f,w-.50f),e-4.9f)); d=min(d,max(max(x-.78f,e-5.8f),y-.10f));
        float a=x-1.46f; float up=max(y-3.4f,0.f); float j=floor(up/4.2f); float l=dLuck(int(i),int(j),51); float v=abs(up-j*4.2f-2.1f);
        d=min(d,max(max(abs(a)-.62f,e-3.8f),w-.10f)); d=min(d,max(max(abs(every(x,.36f))-.07f,abs(a)-.60f),max(e-3.7f,w-.20f)));
        if (up>0.f) { d=min(d,max(max(abs(a)-.52f,v-1.75f*l),w-(l>.5f?.30f:.16f))); if (l>.6f) d=min(d,max(max(abs(a+.1f)-.22f,v-.6f),w-.42f)); }
        return d; }
    // A railing along x: posts and two bars, e across it.
    float rail(float u, float y, float e) { float a=abs(e); float d=max(a-.035f,abs(abs(y-.80f)-.25f)-.035f); return min(d,max(max(a-.04f,abs(every(u,1.7f))-.04f),abs(y-.54f)-.54f)); }
    // The left side. A pier beside the opening: dark ribs, a round column, over them three tall narrow windows and a wide one. A long block leans from it along the wall: slots under its roof, a large
    // opening with cut corners, a man in it. A bridge on trestles crosses before it, and behind the bridge stand machines in the dark.
    // The windows of the pier, below zero in them.
    float panes(float z, float y) {
        float d=max(min(abs(z-28.4f)-.60f,abs(z-26.98f)-.58f),abs(y-11.1f)-2.85f); d=min(d,max(abs(z-25.72f)-.48f,min(abs(y-12.05f)-1.9f,abs(y-8.75f)-.32f)));
        return min(d,max(abs(z-27.85f)-1.55f,abs(y-6.25f)-1.05f)); }
    // The openings in the face of the block, u along it: three slots; the large one; a door.
    float slits(float u, float y) { return max(min(min(abs(u-8.8f)-2.05f,abs(u-5.15f)-1.2f),abs(u-1.5f)-.9f),abs(y-3.83f)-.40f); }
    float maw(float u, float y) { return eight(u-3.55f,y,1.35f,.25f,3.0f,.62f); }
    float block_(vec3 p) {
        float u=(p.x-12.3f)*.8126f+(p.z-22.8f)*.5832f; float f=(p.x-12.3f)*.5832f-(p.z-22.8f)*.8126f; float g=28.7f-p.z; float far=max(max(max(min(f,g),-u),p.y-5.05f),p.x-33.f); if (far>1.2f) return far-.4f;
        float d=max(max(max(min(f,g),-u),p.x-33.f),p.y-4.75f); float o=maw(u,p.y);
        d=max(d,min(2.6f+f,-o)); d=max(d,min(.40f+f,-slits(u,p.y))); d=max(d,min(.5f+f,.27f-max(abs(u-6.35f),p.y-2.7f)));
        d=min(d,max(max(max(min(f,g),-u)-.30f,p.x-33.f),abs(p.y-4.80f)-.24f)); d=min(d,max(max(f-.10f,abs(o-.13f)-.12f),-.4f-f)); d=min(d,max(max(f-.12f,abs(u-7.35f)-.25f),p.y-3.2f)); d=min(d,max(max(f-.07f,abs(p.y-3.24f)-.05f),abs(u-6.f)-6.f));
        if (o<.0f && f<.5f) { float r=sqrt((u-2.7f)*(u-2.7f)+(p.y-1.1f)*(p.y-1.1f)); r=abs(abs(r-1.25f)-.20f); d=min(d,sqrt(r*r+(f+1.6f)*(f+1.6f))-.07f); }
        return d; }
    float bridge_(vec3 p) {
        float t=(p.z-17.9f)*.774f-(p.x-35.f)*.633f; float v=(p.x-35.f)*.774f+(p.z-17.9f)*.633f; float c=abs(v-1.1f); float far=max(max(c-1.2f,abs(t-6.6f)-6.7f),p.y-3.8f); if (far>1.f) return far-.2f;
        float along=abs(t-6.6f)-6.6f; float d=max(max(c-1.1f,along),abs(p.y-2.42f)-.18f); d=min(d,max(rail(t,p.y-2.6f,c-1.04f),along));
        d=min(d,max(max(abs(c-1.0f)-.06f,along),min(abs(p.y-1.45f)-.06f,max(abs(p.y-1.95f)-.5f,min(abs(every(t+p.y,1.f)),abs(every(t-p.y,1.f)))*.7071f-.04f))));
        float k=abs(every(t-.35f,6.2f)); return min(d,max(max(k-.09f,p.y-2.4f),min(abs(c-.95f)-.09f,max(c-.95f,abs(every(p.y,.52f))-.035f)))); }
    // The machines on the deck behind the bridge, one to a square; every one stays a hand and a half off the edge of its own.
    float machines(vec3 p) {
        float top=p.y-2.75f; if (top>.6f) return top; float i=floor(p.x/2.7f); float k=floor(p.z/2.7f); float x=abs(p.x-(i+.5f)*2.7f); float z=abs(p.z-(k+.5f)*2.7f); float l=dLuck(int(i),int(k),91); float m=dLuck(int(i),int(k),92);
        float edge=min(1.35f-x,1.35f-z)+.35f; float h=.45f+1.35f*l*l; float a=.45f+.5f*m; float b=.95f-.4f*m; float d=max(max(x-a,z-b),p.y-h); d=min(d,max(max(x-a*.6f,z-b*.7f),p.y-h-.35f)); d=min(d,max(sqrt(x*x+z*z)-.22f,p.y-h-.9f*m)); return min(d,edge); }
    float side(vec3 p) {
        float e=32.f-p.z; float d=e; if (p.z<13.5f) return e-15.4f;
        d=min(d,max(31.55f-p.z,abs(every(p.x,.85f))-.20f)); d=min(d,max(max(30.7f-p.z,abs(every(p.x-30.f,6.8f))-.55f),30.f-p.x));
        if (p.x<15.f) { float w=p.x-11.5f; float f=max(w,21.95f-p.z); f=max(f,min(.45f+w,-panes(p.z,p.y)));
            float cx=p.z-23.45f; f=min(f,sqrt(w*w+cx*cx)-.85f); f=min(f,max(w-.28f,max(abs(every(p.z-.1f,.52f))-.14f,abs(p.z-23.4f)-1.45f))); f=min(f,max(w-.70f,abs(p.z-30.7f)-1.2f)); f=min(f,max(w-.22f,abs(abs(p.z-27.1f)-2.25f)-.13f)); d=min(d,f); } else d=min(d,p.x-12.5f);
        d=min(d,block_(p)); d=min(d,bridge_(p));
        float q=max(max(37.8f-p.x,p.x-62.1f),21.6f-p.z); float w=max(q-2.1f,19.5f-p.z); if (w>.8f) return min(d,w-.1f); if (q<1.f) d=min(d,max(machines(p),q)); else d=min(d,q-.1f); return min(d,max(rail(p.x,p.y,p.z-19.65f),max(38.f-p.x,p.x-62.f))); }
    // The pit before the ship, eight sides, u along it and v across from its middle; below zero in it.
    float pit(vec3 p, float grow, float cut) { float u=.993f*(p.x-34.9f)-.119f*(p.z-10.2f); float v=.119f*(p.x-34.9f)+.993f*(p.z-10.2f); float x=abs(u)-5.4f-grow; float y=abs(v)-4.5f-grow; return max(max(x,y),(x+y+cut)*.7071f); }
    // Who has landed (Freighter.h): the ship in its berth, its middle at (23.8, 0, -0.9), its nose back into the hall and to the right; a dozen people by the pit and the opening.
    vec3 berth(vec3 p) { float x=p.x-23.8f; float z=p.z+.9f; return vec3(.9417f*x-.3363f*z,p.y,.3363f*x+.9417f*z); }
    // One of them: where he stands, where he looks, his pose.
    vec4 who(int i) {
        if (i<6) { if (i<3) { if (i<1) return vec4(33.4f,17.2f,2.7f,.45f); return i<2 ? vec4(28.6f,16.7f,-2.9f,0.f) : vec4(27.4f,15.4f,.9f,1.f); } if (i<4) return vec4(26.f,14.3f,-2.2f,0.f); return i<5 ? vec4(18.f,17.8f,2.9f,.5f) : vec4(17.f,18.9f,2.9f,.35f); }
        if (i<9) { if (i<7) return vec4(17.6f,16.7f,3.f,.55f); return i<8 ? vec4(15.9f,15.7f,-1.2f,0.f) : vec4(14.6f,16.9f,-.9f,1.f); } if (i<10) return vec4(20.9f,18.4f,2.8f,.4f); if (i<12) return i<11 ? vec4(13.2f,15.3f,1.1f,0.f) : vec4(12.f,17.9f,-.4f,.3f); return vec4(15.25f,26.f,-.8f,0.f); }
    vec3 beside(vec3 p, vec4 w) { float c=cos(w.z); float s=cos(w.z-1.5707963f); float x=p.x-w.x; float z=p.z-w.y; return vec3(x*c+z*s,p.y,z*c-x*s); }
    float men(vec3 p) {
        float d=max(max(abs(p.x-22.7f)-12.f,abs(p.z-16.6f)-3.7f),p.y-2.1f); { float x=p.x-15.25f; float z=p.z-26.f; d=min(d,max(sqrt(x*x+z*z)-.95f,p.y-2.1f)); } if (d>1.f) return d-.1f; d=1e3f;
        for (int i=0;i<13;++i) { vec4 w=who(i); float x=p.x-w.x; float z=p.z-w.y; float r=max(sqrt(x*x+z*z)-.95f,p.y-2.1f); d=min(d,r>.35f ? r-.05f : man(beside(p,w),w.w)); } return d; }
    float hangar(vec3 p) {
        float d=min(min(p.y,22.f-p.y),min(p.x-1.5f,75.f-p.x)); d=max(d,min(-pit(p,0.f,2.3f),min(2.f-p.y,p.y+17.f))); if (p.y<.5f && p.x>28.f && p.x<42.f) { float o=pit(p,0.f,2.3f); d=min(d,max(max(abs(p.y+3.f+4.2f*floor((-p.y)/4.2f))-.16f,-.28f-o),-1.f)); }
        d=min(d,ribs(p.x,p.y,p.z+29.3f)); d=min(d,side(p)); d=min(d,min(freighter(berth(p))*.99f,men(p)));
        d=min(d,max(abs(every(p.x-2.f,9.2f))-.6f,20.8f-p.y)); d=min(d,max(abs(abs(p.z-1.f)-12.f)-.6f,21.1f-p.y));
        d=min(d,max(p.x-2.1f,min(abs(p.z)-24.2f,p.z>0.f?9.f:abs(p.z)-24.2f)));
        // The back wall, two and a half times as large as the panels of a corridor. From here on x counts as in the rooms behind it.
        float back=75.f-p.x; if (back<8.f) { vec3 q=vec3(p.x+35.f,p.y,p.z); float z=abs(p.z);
            d=min(d,panels(p.z*.4f+.6f,p.y*.4f-floor(p.y*.4f/4.f)*4.f,back*.4f,7)*2.5f);
            d=min(d,max(max((104.f+.35f*abs(p.y-16.f)-q.x)*.943f,abs(p.y-16.f)-3.6f),z-17.f));
            // The way out: a frame of steps, an opening with eight sides, slots with lamps beside it.
            float o=eight(p.z,p.y,4.4f,.28f,4.5f,1.45f); float box=max(z-6.6f,p.y-6.2f); d=min(d,max(108.7f-q.x,max(box,.0f-o))); d=min(d,max(108.35f-q.x,max(max(z-5.35f,p.y-5.3f),.38f-o)));
            d=min(max(d,min(min(-o,min(q.x-107.f,113.2f-q.x)),4.5f-p.y)),max(108.9f-q.x,max(p.y-.27f,z-4.4f)));
            d=max(d,min(min(q.x-108.f,109.05f-q.x),min(.13f-abs(z-5.95f),.36f-abs(every(p.y-.7f,1.0f))))); }
        else d=min(d,back-6.f);
        // The frame of the opening stands out of the wall, closed all round.
        float o=portal(p); d=max(d,min(min(p.x+12.f,6.f-p.x),-o)); return min(d,max(max(-o,o-1.05f),p.x-2.7f));
    }
    // The hall behind the way out: 16 by 14 metres; to the left a blast door with eight sides, to the right the stairs, ahead the corridor to the lift.
    float across(float d, float x, float high) { return min(d,max(abs(every(x-112.4f,1.6f))-.55f,high-.16f)); }
    float hall(vec3 p) {
        float d=min(p.y,4.6f-p.y); d=across(d,p.x,4.6f-p.y); float right=7.f-p.z; float left=7.f+p.z; float ahead=127.6f-p.x; float behind=p.x-111.6f;
        float o=eight(p.x-119.2f,p.y,3.1f,.20f,4.2f,1.35f);
        for (int i=0;i<4;++i) { float q=panels(i<2?p.x:p.z+.6f,p.y,i<1?right:i<2?left:i<3?ahead:behind,i+1); d=min(d,i==1?max(q,min(left,.45f-o)):q); } d=min(d,max(max(.02f-o,o-.36f),left-.20f)); d=max(d,min(min(-o,left+.42f),4.f-left));
        d=max(d,min(-eight(p.z,p.y,4.4f,.28f,4.5f,1.45f),min(p.x-108.f,2.4f-behind)));
        float cx=abs(p.z)-6.3f; float cy=p.x-126.8f; float r=sqrt(cx*cx+cy*cy); d=min(d,r-.24f); return min(d,max(r-.34f,1.9f-abs(p.y-2.3f))); }
    float corridor(vec3 p) {
        float z=abs(p.z); float d=min(p.y,3.4f-p.y); d=across(d,p.x,3.4f-p.y); d=min(d,min(p.x-126.f,166.f-p.x)); for (int i=0;i<2;++i) d=min(d,panels(i<1?p.x:p.z+.6f,p.y,i<1?2.4f-z:166.f-p.x,i<1?(p.z>0.f?5:6):8)); return d; }
    // The stairs from the hall up to the control room, 13 metres, and the passage behind the wall of the hangar.
    float climb(float z) { return clamp((z-9.f)*.684f,0.f,13.f); }
    float stairs(vec3 p) {
        float f=climb(p.z); float up=min((p.y-climb(p.z+.31f)-.01f)*.825f,p.y+0.f); float k=floor((p.z-9.f)/.3f); float top=clamp((k+1.f)*.2052f,0.f,13.f); float on=min(p.y-top,k<-1.f||k>62.f?9.f:max((k+1.f)*.3f+9.f-p.z,.0f)); if (p.y-top<.4f) up=max(up,min(on,p.y-top)); 
        float d=min(min(p.x-113.f,115.6f-p.x),min(up,(f+2.8f-p.y)*.825f)); d=min(d,min(p.z-5.6f,31.f-p.z)); return d; }
    float booth(vec3 p) {
        float z=abs(p.z); float d=min(min(min(p.x-105.2f,112.8f-p.x),min(p.y-13.f,17.2f-p.y)),16.f-z);
        d=min(d,panels(p.z+.6f,p.y-13.f,112.8f-p.x,9)); // desks under the window with a place to stand in the middle, screens on them, a chair to each
        d=min(d,max(max(p.x-106.2f+.5f*(p.y-13.65f),p.y-13.75f),max(z-15.f,2.3f-z))*.89f); { float k=z-3.6f-2.4f*clamp(floor((z-2.4f)/2.4f),0.f,4.f); float c=abs(k)-.24f; float s=max(max(abs(p.x-107.0f)-.25f,c),abs(p.y-13.47f)-.05f); s=min(s,max(max(abs(p.x-107.28f-.12f*(p.y-13.8f))-.04f,c),abs(p.y-13.86f)-.34f)); s=min(s,max(sqrt((p.x-107.f)*(p.x-107.f)+k*k)-.05f,p.y-13.45f)); d=min(d,min(s*.95f,max(sqrt((p.x-107.f)*(p.x-107.f)+k*k)-.26f,p.y-13.05f))); }
         d=min(d,max(max(abs(p.x-109.9f)-.45f,abs(z-12.6f)-2.f),p.y-13.95f)); d=min(d,max(max(abs(p.x-109.9f)-.10f,abs(z-12.6f)-1.8f),max(p.y-14.75f,abs(every(z,1.3f))-.55f)));
        d=max(d,min(min(min(p.x-110.9f,113.f-p.x),min(p.y-13.f,15.8f-p.y)),min(p.z-14.f,31.f-p.z))); d=max(d,min(min(min(p.x-110.9f,115.6f-p.x),min(p.y-13.f,15.8f-p.y)),min(p.z-28.f,31.f-p.z)));
        d=max(d,min(min(p.x-101.f,106.6f-p.x),min(min(p.y-13.8f,16.9f-p.y),15.4f-z))); { float k=z-3.6f-2.4f*clamp(floor((z-2.4f)/2.4f),0.f,4.f); d=min(d,max(max(abs(p.x-105.62f+.2f*(p.y-14.f))-.10f,abs(k)-.44f),abs(p.y-14.02f)-.27f)*.95f); } return min(d,max(max(abs(p.x-104.75f)-.10f,abs(every(p.z-2.565f,5.13f))-.07f),max(z-15.5f,abs(p.y-15.35f)-1.65f))); }
    // Metres to the nearest wall, less rather than more; below zero in it. The rooms behind the hangar count x 35 metres on.
    float room(vec3 p) {
        float d=-1e3f; if (p.x<78.f) d=hangar(p); if (p.x<64.f) return d; p.x+=35.f; if (p.x>99.f && p.y>11.f) d=max(d,booth(p)); if (p.x<107.f) return d;
        d=max(d,hall(p)); if (p.z>4.f) d=max(d,stairs(p)); if (p.x>124.f) { d=max(d,corridor(p)); vec3 q=vec3(3.95f-p.z,p.y,p.x-150.f); if (p.z>-1.f && abs(q.z)<6.f) d=min(max(d,cabin(q)),leaves(q)); } return d; }
)
#undef GENESIS_LEVEL
#define GENESIS_LEVEL(TYPE,TEXT,...) struct TYPE : Common { __VA_ARGS__ }; inline constexpr const char* TEXT=#__VA_ARGS__;
} // namespace genesis::world::deck

namespace genesis::world {
inline constexpr const char* kFrontLook=R"(
const vec3 ICE=vec3(.50,.66,1.);
// The slots of a panel of light, x from its middle: five columns of short rods, one longer than the next; metres to the nearest, below zero in it.
float slots(float x,float y){ float i=clamp(floor(x/.2+.5),-2.,2.), u=x-i*.2, odd=abs(every(i,2.)); y-=.12; float b=floor(y/1.12), v=y-b*1.12, m=odd>.5?.36:.74, h=v<m?m*.5:(1.12-m)*.5, c=v<m?m*.5:m+h; v=max(abs(v-c)-h+.095,0.); return sqrt(u*u+v*v)-.050; }
Look steel(vec3 tone){ Look m; m.color=tone; m.shine=vec3(0.); m.gloss=.16; m.bend=vec2(0.); m.sheen=.24; m.sharp=40.; return m; }
Look panelLook(float u,float y,float e,int s,float px){
  Look m=steel(vec3(.17,.175,.19)); float i=floor(u/1.2), x=u-(i+.5)*1.2; int k=kind(i,s);
  if(k==0&&y>.5){ m.color=vec3(.12,.125,.135); if(e>.03){ float c=slots(x,y); float on=smoothstep(px*.7,-px*.7,c); on=mix(on,.32,smoothstep(.05,.16,px)); on*=step(abs(x),.52); m.shine=vec3(.93,.97,1.)*on*2.3; m.color*=1.-.6*mark(abs(c-.012),.012,px); m.gloss*=1.-on; } return m; }
  m.color*=.90+.22*dLuck(int(i),s,73); if(e<.035) m.color*=.35; else if(k==1&&abs(abs(y-1.62)-.16)<.12&&e<.09) m.color*=.25; else if(k==3&&abs(y-1.66)<.13&&e<.09) m.color*=.25;
  if(k==3&&abs(y-2.95)<.14&&abs(x)<.18&&e>.08){ vec2 g=vec2(x,y-2.95)/.06, c=floor(g+.5); float h=dLuck(int(c.x)+int(i)*7,int(c.y),75); g=abs(g-c)*.06; m.shine=(h>.85?vec3(1.,.12,.06):h>.7?vec3(.2,1.,.35):vec3(.85,.92,1.))*step(.45,h)*mark(max(g.x,g.y),.016,px)*1.2; }
  return m; }
// Metres to the edge of a corner-to-corner shape of six points, below zero in it.
float shape(vec2 q,vec2 a,vec2 b,vec2 c,vec2 d,vec2 e,vec2 f){ vec2 v[6]=vec2[6](a,b,c,d,e,f); float r=dot(q-a,q-a), s=1.; for(int i=0,j=5;i<6;j=i,i++){ vec2 g=v[j]-v[i], w=q-v[i], h=w-g*clamp(dot(w,g)/max(dot(g,g),1e-6),0.,1.); r=min(r,dot(h,h)); bvec3 k=bvec3(q.y>=v[i].y,q.y<v[j].y,g.x*w.y>g.y*w.x); if(all(k)||all(not(k))) s=-s; } return s*sqrt(r); }
// The paint of the deck: a broken path along the men's side, wedges with one long point round the berth. q: (x,z).
float wedges(vec2 q,float e){ if(q.x<3.||q.x>64.) return 0.; float d=1e3;
  { float v=q.y-21.2+.165*(q.x-5.5), k=every(q.x+v*1.3,6.2); d=max(abs(v)-.95,max(abs(k)-2.72,abs(q.x-33.)-28.)); }
  d=min(d,shape(q,vec2(41.6,10.6),vec2(41.4,8.0),vec2(44.0,5.2),vec2(50.5,4.0),vec2(48.5,7.4),vec2(43.6,9.9)));
  d=min(d,shape(q,vec2(39.2,1.4),vec2(42.6,-2.4),vec2(37.6,-4.6),vec2(42.0,-5.9),vec2(46.6,-3.4),vec2(43.6,.4)));
  d=min(d,shape(q,vec2(38.4,-7.0),vec2(41.2,-10.6),vec2(37.2,-12.2),vec2(41.6,-13.2),vec2(46.0,-11.2),vec2(43.0,-7.8)));
  d=min(d,shape(q,vec2(27.0,-17.9),vec2(30.0,-19.9),vec2(33.4,-20.6),vec2(35.6,-18.8),vec2(32.4,-17.9),vec2(30.0,-17.4)));
  d=min(d,shape(q,vec2(36.0,-18.4),vec2(38.2,-21.0),vec2(42.6,-22.6),vec2(45.0,-20.0),vec2(41.4,-18.6),vec2(39.0,-18.0)));
  d=min(d,shape(q,vec2(15.,-16.4),vec2(18.,-18.6),vec2(22.4,-19.4),vec2(24.6,-17.6),vec2(21.4,-16.6),vec2(18.,-16.)));
  d=min(d,shape(q,vec2(18.6,15.0),vec2(21.4,11.6),vec2(26.2,8.6),vec2(27.0,9.4),vec2(25.4,12.8),vec2(22.4,13.6)));
  d=min(d,shape(q,vec2(48.,-13.),vec2(52.,-17.),vec2(58.,-18.),vec2(61.,-15.),vec2(56.,-13.4),vec2(52.,-12.4)));
  d=min(d,shape(q,vec2(52.,1.),vec2(55.,-2.),vec2(62.,-3.),vec2(63.5,-.5),vec2(60.,1.6),vec2(55.,2.2))); return smoothstep(e,-e,d); }
// Small white lamps let into the deck, along the ways out from the berth.
float lamps(vec2 q,float px){ float s=0.; vec2 a=vec2(every(q.x-3.2,4.4),q.y-21.2+.165*(q.x-5.5)-.25); s=max(s,mark(length(a),.085,px)); a=vec2(every(q.x-33.,4.1),q.y-4.6+.21*(q.x-33.)); s=max(s,mark(length(a),.085,px)*step(q.x,60.)*step(5.,q.x)); a=vec2(every(q.x-34.2,5.6),q.y+15.2); s=max(s,mark(length(a),.085,px)); a=vec2(every(q.x-45.2,5.2),q.y+6.6); return max(s,mark(length(a),.085,px)*step(42.,q.x)); }
Look wallAt(vec3 p,vec3 n,float px){
  vec3 a=abs(n); bool floor_=n.y>.8; Look m=steel(vec3(.15,.16,.19)); vec3 P=p; p.x+=35.;      // behind the hangar x counts 35 metres on
  // ---- the control room and the way up to it
  if(p.y>12.7&&p.x>105.&&p.y<17.3&&(p.x>110.9||abs(p.z)<16.1)){
    if(floor_&&p.y<13.05){ m.color=vec3(.016); m.gloss=.6; return m; } if(n.y<-.8){ m.color=vec3(.06); m.shine=COOL*mark(max(abs(every(p.z,4.))-.9,abs(p.x-109.)-.10),.03,px)*1.2; return m; }
    if(p.x>112.5&&abs(p.z)<16.) return panelLook(p.z+.6,p.y-13.,112.8-p.x,9,px);
    if(p.y<14.9&&p.x<107.6&&p.x>105.&&abs(p.z)>2.2){ float z=abs(p.z), k=z-3.6-2.4*clamp(floor((z-2.4)/2.4),0.,4.); int own=int(floor((z-2.4)/2.4))+(p.z>0.?20:0); if(p.x>106.72||p.y<13.5){ m.color=vec3(.035,.037,.042); m.gloss=.12; return m; } m.color=vec3(.075,.080,.090); m.gloss=.2;
      if(p.y>13.78&&n.x>.6&&abs(k)<.36&&abs(p.y-14.)<.20){ float h=dLuck(own,4,77), v=p.y-14.; m.color=vec3(.01); vec3 t=h>.6?vec3(.25,1.,.55):h>.3?vec3(.35,.70,1.):vec3(1.,.62,.22); vec2 g=abs(vec2(every(k,.12),every(v,.08))); float w=v-.09*sin(k*(9.+20.*h)+h*9.)*(1.-abs(k)); m.shine=t*(.05+.14*mark(min(g.x,g.y),.002,px)+1.1*mark(abs(w),.006,px)+.7*mark(max(abs(k-.25)-.06,abs(every(v,.045))-.010),.004,px)); m.gloss=.4; return m; }
      vec2 g=vec2(k,p.x*1.12)*24., c=floor(g); g=abs(g-c-.5)/24.; float h=dLuck(int(c.x)+own*64,int(c.y),77); if(n.x>.2&&n.y>.2&&abs(k)<1.02) m.shine=(h>.96?vec3(1.,.14,.06):h>.92?vec3(1.,.65,.15):h>.89?vec3(.2,.9,.4):vec3(.55,.75,1.))*step(.80,h)*mark(max(g.x,g.y),.012,px)*step(.45,dLuck(int(floor(c.x/7.))+own*16,int(floor(c.y/4.)),78))*.9; m.color*=1.-.6*mark(abs(abs(k)-1.08),.015,px); return m; }
    if(p.y<14.9&&p.x>108.&&p.x<110.5){ m.color=vec3(.055,.058,.066); m.gloss=.3; return m; }
    return m; }
  if(p.x>113.&&p.z>7.4&&p.x<115.7&&p.x<127.){ if(n.y>.7){ m.color=vec3(.03); float f=fract((p.z-9.)/.3); m.shine=COOL*mark(abs(f-.06)*.3,.008,px)*step(9.,p.z)*step(p.z,28.)*.4; m.gloss=.4; return m; } if(a.x>.7){ float y=p.y-climb(p.z); m.shine=vec3(.9,.95,1.)*mark(abs(y-1.95)-.0,.045,px)*step(.12,abs(every(p.z,1.5)))*1.8; m.color*=.9+.2*step(0.,every(p.z,3.)); } return m; }
  // ---- the corridor
  if(p.x>127.6-.02&&p.z>-4.4&&p.z<5.8&&p.x>127.6&&(p.y<3.45)){
    if(p.z>1.72&&lift(vec3(3.95-p.z,p.y,p.x-150.),vec3(-n.z,n.y,n.x),px,m)) return m; m=steel(vec3(.17));
    if(floor_&&p.y<.05){ m.color=vec3(.010,.011,.013); m.gloss=.75; m.sheen=.3; m.sharp=300.; return m; }
    if(p.y>3.2){ m.color=vec3(.07); m.gloss=.05; m.shine=vec3(.93,.97,1.)*step(n.y,-.7)*mark(abs(every(p.x-113.2,1.6))-.0,.20,px)*step(3.3,p.y)*2.; return m; }
    if(p.x>165.7) return panelLook(p.z+.6,p.y,166.-p.x,8,px); return panelLook(p.x,p.y,2.4-abs(p.z),p.z>0.?5:6,px); }
  // ---- the hall
  if(p.x>110.4){
    if(floor_&&p.y<.3){ vec2 s=abs(vec2(every(p.x,2.4),every(p.z,2.4))); m.color=vec3(.010,.011,.013); m.gloss=.75*(1.-.5*mark(min(s.x,s.y),.008,px)); m.sheen=.3; m.sharp=300.; return m; }
    if(p.y>4.4){ m.color=vec3(.07); m.gloss=.05; m.shine=vec3(.93,.97,1.)*step(n.y,-.7)*mark(abs(every(p.x-113.2,1.6)),.20,px)*step(4.5,p.y)*1.6; return m; }
    float left=7.+p.z; if(left<.5&&left>-.6){ float o=eight(p.x-119.2,p.y,3.1,.20,4.2,1.35); if(o<.40){ m.color=vec3(.155,.16,.175); if(o<.02&&left<-.3){ vec2 q=vec2(p.x-119.2,p.y-2.2); float s=abs(abs(q.y+q.x*.62)-1.35)*.85; m.color*=1.-.85*mark(s,.022,px); } return m; } return panelLook(p.x,p.y,left,2,px); }
    if(7.-p.z<.5) return panelLook(p.x,p.y,7.-p.z,1,px); if(127.6-p.x<.25) return panelLook(p.z+.6,p.y,127.6-p.x,3,px); if(p.x<111.9) return panelLook(p.z+.6,p.y,p.x-111.6,4,px); return m; }
  // ---- the hangar: blue black steel, black glass under foot with large grey wedges round the berth, a rod of light down every rib.
  float back=110.-p.x; p=P; m.color=vec3(.038,.062,.098); m.sheen=.30; m.sharp=30.; m.gloss=0.; m.color*=1.+.45*worn(flat_(p,n)*.35,px*.35,41);
  { vec3 q=berth(p), w=berth(p+n)-q; float r=men(p); if(freighter(q)<r+.001){ if(freighterLook(q,w,px,m)) return m; }
    else if(r<.08+gNear&&p.y>.02) for(int i=0;i<13;i++){ vec4 o=who(i); if(length(p.xz-o.xy)<.95&&manLook(beside(p,o),o.w,beside(p+n,o)-beside(p,o),px,m)){ m.color*=1.6; return m; } } }
  float o=portal(p); if(p.x<2.9&&o>-.1&&o<1.15&&p.y>-.1){ m.color=vec3(.7); m.gloss=0.; m.shine=mix(vec3(.80,.90,1.),vec3(1.),smoothstep(0.,.3,o))*(p.x<.4?1.6:3.4); return m; }
  float hole=pit(p,0.,2.3);
  if(floor_&&p.y<.05+gNear&&p.y>-.2){ m.color=vec3(.0045,.0060,.0095); m.gloss=.95; m.sheen=.5; m.sharp=240.; float g=0., e=max(px*.6,.01);
    float rim=pit(p,1.05,1.35); g=max(g,step(0.,hole)*smoothstep(e,-e,rim)); g=max(g,wedges(p.xz,e)); float dirt=worn(p.xz*.6,px*.6,45), run=worn(p.xz*vec2(.15,2.4),px*2.,46); m.gloss*=1.-.25*clamp(dirt+run,0.,1.);
    if(g>0.){ m.color=mix(m.color,vec3(.30,.345,.355)*(1.+.40*dirt+.25*run),g); m.gloss*=1.-.55*g; m.sharp=mix(m.sharp,30.,g); m.sheen*=1.-.5*g; }
    m.shine=vec3(.9,.95,1.)*2.6*lamps(p.xz,px); m.shine+=vec3(.80,.90,1.)*mark(abs(hole-.10),.05,px)*1.5*step(p.x,38.2); return m; }
  if(p.y<0.&&hole<.7&&hole>-.6){ vec2 w=a.x>a.z?vec2(p.z,p.y):vec2(p.x,p.y); float x=every(w.x-.9,3.2), v=every(p.y+2.2,4.2); m.color=vec3(.040,.062,.085)*(.8+.4*step(0.,every(w.x,.8))); m.shine=vec3(.62,.80,1.)*(mark(abs(x),.10,px)+mark(abs(x-.55),.05,px)*.7)*step(abs(v),1.75)*2.2*smoothstep(-17.,-3.,p.y); if(floor_) m.color=vec3(.02); return m; }
  if(n.y<-.8&&p.y>20.){ m.gloss=0.; m.color=vec3(.03); m.shine=ICE*mark(max(abs(every(p.x-6.6,9.2))-.25,abs(every(p.z,12.))-3.6),.05,px)*.5; return m; } if(p.y>20.7){ m.gloss=0.; m.color=vec3(.035); return m; }
  if(p.x>66.&&p.y>12.2&&p.y<19.8&&abs(p.z)<17.2){ m.color=vec3(.07,.08,.10); m.shine=COOL*mark(abs(p.y-13.35),.05,px)*step(abs(p.z),15.5)*step(p.x,70.5)*.6; return m; }
  if(back<1.6){ if(max(abs(p.z)-6.7,p.y-6.3)<0.){ m.color=vec3(.10,.108,.13); float u=abs(p.z)-5.95, i=floor(p.y-.2), v=p.y-i-.7; if(abs(u)<.14&&p.y<6.&&abs(v)<.37&&a.x>.7&&back<1.02&&back>.7){ m.color=vec3(.03); float h=dLuck(int(i),p.z>0.?1:0,83); float c=abs(every(v,.17)); int k=int(floor(v/.17+.5)); m.shine=(i==1.||i==2.?(k==1?vec3(1.,.10,.05):k==0?vec3(.45,1.,.10):vec3(.75,.85,1.)*.5):vec3(0.))*mark(max(abs(u)-.02,c),.035,px)*2.2; } return m; }
    m=panelLook(p.z*.4+.6,p.y*.4-floor(p.y*.1)*4.,back*.4,7,px*.4); m.color*=vec3(.50,.56,.72); m.shine*=.6; return m; }
  if(p.x<2.6){ vec2 g=vec2(p.z*.7,p.y*.35), c=floor(g), f=abs(g-c-.5); m.color*=.6+.5*dLuck(int(c.x),int(c.y),81); m.color*=1.-.6*mark((.5-max(f.x,f.y))*1.4,.03,px); return m; }
  if(p.z<-20.){ // the ribs: the rod is broken every two metres, its foot ends in a white plate
    float e=p.z+29.3, x=every(p.x-9.3,4.6), y=p.y, i=floor((p.x-7.)/4.6), s=y>3.4?y-3.4:-(e>3.4?5.341+(e-3.4):3.4*atan(3.4-y,3.4-e)); float cut=abs(every(s+.55,2.15)); bool foot=e>5.1&&y<.3;
    float on=mark(abs(x),.065,px)*smoothstep(.05,.04+px,cut)*step(e,5.0); if(foot) on=mark(max(abs(x)-.42,abs(e-5.45)-.10),.03,px)*.8; float glow=exp(-abs(x)*9.)*.10; m.shine=vec3(1.,.96,.87)*on*2.1+ICE*glow*step(abs(x),.6); m.color*=.75+.5*dLuck(int(i),int(floor(max(s,0.)/4.2)),57); if(abs(x)<.32) m.color=vec3(.02); m.gloss=y<3.?.25:0.; return m; }
  if(p.z>15.8){ // the left side
    if(p.x<11.36&&a.x>.6){ float v=panes(p.z,p.y); if(v<.0){ bool wide=p.y<7.4; vec2 g=wide?vec2(every(p.z-27.62,.52),every(p.y-6.25,.70)):vec2(every(p.z-(p.z>27.7?28.4:p.z>26.3?26.98:25.72),.40)-.2,min(abs(p.y-13.45),min(abs(p.y-8.75),abs(p.y-10.6)))); float c=max(mark(abs(g.x),wide?.035:.028,px),mark(abs(g.y),.035,px));
      // Their light is not given back by the deck: under the bridge it is dark in the film.
      if(wide){ float h=dLuck(int(floor(p.z*2.6)),3,95); c=max(c,smoothstep(px,-px,p.y-5.2-.75*step(.55,h)*h*(1.-sq(every(p.z*2.6-.5,1.)*2.)))); } m.color=vec3(.1); m.shine=vec3(1.,.90,.96)*(1.-.94*c)*(gMirror?.05:1.45); m.gloss=0.; return m; } }
    float u=(p.x-12.3)*.8126+(p.z-22.8)*.5832, f=(p.x-12.3)*.5832-(p.z-22.8)*.8126; bool box=p.y<5.1&&min(f,28.7-p.z)<.36&&p.x<33.05&&p.x>11.5;
    if(box){ m.color=vec3(.085,.110,.118); m.bend=vec2(0.); if(f<-.36&&slits(u,p.y)<.02){ m.color=vec3(.006); float h=dLuck(int(floor(u*1.3)),2,96); m.shine=vec3(.42,.55,.55)*step(.5,h)*.10; return m; } if(f<-.25&&maw(u,p.y)<.05){ m.color=vec3(.13,.15,.155); m.shine=vec3(.55,.68,.70)*.055*(1.+p.y); return m; } if(n.y<.5&&u<13.){ vec2 k=plates(vec2(u,p.y),vec2(1.7,.9),px,64); m.color*=(1.+.35*k.x)*(1.-.6*k.y); } else { vec2 k=plates(p.xz,vec2(2.9,2.1),px,67); m.color*=(1.+.35*k.x)*(1.-.5*k.y)*1.05; } return m; }
    if(p.x>37.&&p.z>19.3&&p.y<2.8&&p.y>.03&&p.z<31.5){ m.color=vec3(.030,.040,.050)*(1.+.8*(dLuck(int(floor(p.x/2.7)),int(floor(p.z/2.7)),98)-.3)); if(a.y<.5){ vec2 g=vec2(dot(p.xz,vec2(1.)),p.y)*2.3, c=floor(g); g=abs(g-c-.5)/2.3; float h=dLuck(int(c.x),int(c.y),97); m.shine=(h>.985?vec3(1.,.30,.15):vec3(.75,.88,1.))*step(.955,h)*mark(max(g.x,g.y),.045,px)*1.8; } return m; }
    if(p.y<3.8&&p.x>26.&&p.x<37.5&&p.z<30.5){ m.color=n.y>.7?vec3(.06,.072,.082):vec3(.115,.145,.165); return m; }
    vec2 k=plates(flat_(p,n)*vec2(1.,.6),vec2(2.4,1.7),px,66); m.color*=(1.+.5*k.x)*(1.-.6*k.y); return m; }
  return m; }
// With the wear of years on it; the deck, the ship and the men have their own.
Look lookAt(vec3 p,vec3 n,float px){ gOn=vec2(1e9); gMuch=0.; Look m=wallAt(p,n,px); if(p.x>76.||p.z>21.5&&p.y>.05) finish(m,p,n,px,p.y,311,1.,.7); return m; }
// Light of the lamps on a wall. s: whether shadows are asked for.
vec3 lightAt(vec3 p,vec3 n,bool s){
  float a=s?open(p,n):.8; vec3 q=p+n*(.03+gNear), P=p; p.x+=35.;
  if(p.y>12.7&&p.x>105.1&&p.y<17.3){ gTo=normalize(vec3(-.5,1.,0.)); gLit=ICE*.35; return vec3(.72,.84,1.)*1.7*a*(.16+.12*n.y+.55*max(-n.x,0.)*smoothstep(116.,105.,p.x)+.22*max(dot(n,normalize(vec3(109.-p.x,17.-p.y,every(p.z,4.)))),0.)); }
  if(p.x>110.4){
    if(p.x>127.6){ if(p.z>2.42&&abs(p.x-150.)<3.) return liftLight(vec3(3.95-p.z,p.y,p.x-150.),vec3(-n.z,n.y,n.x)); }
    bool way=p.x>127.6, up=p.z>7.3; if(up){ float y=p.y-climb(p.z); gTo=vec3(0.,1.,0.); gLit=COOL*.2; return COOL*a*(.16+.20*exp(-sq(y-1.9)*.6)+.10*n.y); }
    float high=way?3.4:4.6, wide=way?2.4:7., x=every(p.x-113.2,1.6); vec3 v=vec3(-x,high-p.y,-p.z*(way?.6:.25)); float d=length(v); v/=max(d,.1); gTo=v; gLit=COOL*.9; float sh=s?shade(q,v,min(d-.35,2.4),5.):1.;
    vec3 L=COOL*a*(.13+.05*n.y)+COOL*.62*max(dot(n,v),0.)*sh*3./(d*.55+2.2);
    // the panels of light in the walls
    { float u=every(p.x-.6,4.8), e=wide-abs(p.z), y=p.y-clamp(p.y,.7,high-.6); vec3 g=vec3(-u,-y,e*sign(p.z)); float d2=dot(g,g); L+=COOL*.55*a*max(.30+.7*dot(n,g)/sqrt(max(d2,.01)),0.)/(.7+d2*.7); g.z=(wide+abs(p.z))*-sign(p.z); d2=dot(g,g); L+=COOL*.5*a*max(dot(n,g)/sqrt(d2),0.)/(1.+d2*.25); }
    return L; }
  // The hangar: a cold lamp high over the berth throws the shadows; the white frame of the opening, the rods of the ribs and the panes of the left side light what is near them.
  p=P; vec3 to=vec3(43.,21.,3.)-p; float d=length(to); vec3 l=to/d; float sh=s?shade(q,l,max(d-3.,.1),14.):1., fall=900./(d*d+500.); vec3 L=ICE*a*(.040+.035*n.y)+vec3(.66,.84,1.)*1.0*fall*max(dot(n,l),0.)*sh; gTo=l; gLit=ICE*.8*fall*sh;
  { vec3 v=vec3(1.4-p.x,clamp(p.y,0.,13.6)-p.y,clamp(p.z,-21.,21.)-p.z); float d2=dot(v,v), c=dot(n,v)/sqrt(max(d2,.01)); L+=vec3(.72,.86,1.)*1.1*a*max(.06+.94*c,0.)*60./(d2+60.); }
  { float e=p.z+29.3; if(e<20.){ float x=every(p.x-9.3,4.6), w=arc(e,p.y); vec3 v=e>4.&&p.y<3.?vec3(-x,.5,3.6-e):vec3(-x,.25,-.45); float d2=dot(v,v); L+=vec3(.75,.86,1.)*.34*a*max(.35+.65*dot(n,v)/sqrt(d2),0.)/(.5+d2*.9)*(e>4.?1.:smoothstep(3.,.2,w)); } }
  if(p.z>8.&&p.x<40.){ vec3 v=vec3(12.2-p.x,7.5-p.y,27.4-p.z); float d2=dot(v,v); L+=vec3(.78,.82,1.)*.8*a*max(.1+.9*dot(n,v)/sqrt(d2),0.)*22./(d2+22.); }
  if(p.y<0.) L=mix(L,vec3(.35,.5,.75)*a*.6*smoothstep(-17.,0.,p.y),.8);
  L+=sunIn(p,q,n,s);
  return L; }
vec3 along(vec3 p,vec3 n){ vec3 a=abs(n); return a.x>a.y&&a.x>a.z?vec3(0.,0.,1.):vec3(1.,0.,0.); }
// The haze: its colour, and how far one sees in it.
vec4 air(vec3 e){ return e.x<76.?vec4(ICE*.02,1800.):vec4(ICE*.08,1100.); }
vec3 rays(vec3 e,vec3 d,float t){ return vec3(0.); }
)";
} // namespace genesis::world
