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
    // The left side: near the opening a wall with three tall panes of light between pillars, then a bay with a gallery, a control post under a slanted roof, a low platform. e: metres off the wall of the bay, z=32.
    float side(vec3 p) {
        float e=32.f-p.z; float d=e; if (p.z<13.5f) return e-13.5f;
        // the pier beside the opening: its face looks at the berth, three tall panes of light in it
        if (p.x<24.f) { float w=p.x-11.5f; float f=max(w,23.6f-p.z); float in_=max(abs(every(p.z-27.4f,1.95f))-.66f,max(abs(p.z-27.4f)-2.9f,abs(p.y-8.3f)-4.6f)); f=max(f,min(.45f+w,-in_));
            f=min(f,max(max(abs(p.y-8.3f-3.05f*clamp(floor((p.y-8.3f)/3.05f+.5f),-1.f,1.f))-.10f,abs(p.z-27.4f)-3.f),w+.12f)); f=min(f,max(w-.85f,abs(p.z-23.7f)-.75f)); f=min(f,max(w-.55f,abs(p.z-31.f)-.55f)); f=min(f,max(max(w-.30f,abs(abs(every(p.z-27.4f,1.95f))-.975f)-.12f),abs(p.z-27.4f)-3.1f)); d=min(d,f); }
        // the gallery
        d=min(d,max(max(28.6f-p.z,31.5f-p.x),abs(p.y-5.0f)-.22f)); d=min(d,max(rail(p.x,p.y-5.22f,p.z-28.75f),31.7f-p.x)); d=min(d,max(max(28.9f-p.z,abs(every(p.x-31.f,7.f))-.35f),p.y-5.f)); d=min(d,max(max(30.9f-p.z,abs(every(p.x-30.f,3.4f))-.32f),0.f-1.f));
        d=min(d,max(max(31.55f-p.z,abs(p.y-14.f)-1.3f),abs(every(p.x-31.7f,3.4f))-1.1f));
        // the control post: windows all round under a roof that leans to the hall
        if (p.x<36.f && p.y<6.f) { float roof=(p.y-4.05f-.055f*(p.z-19.6f))*.99f; float box=max(max(19.6f-p.z,p.z-25.5f),max(13.f-p.x,p.x-31.f)); float c=max(max(box,roof),-1.f); float win=min(min(.45f-abs(p.y-3.05f),.7f+box),1.02f-abs(every(p.x-13.4f,2.4f))); c=max(c,win); c=max(c,min(min(.42f+box,.62f-abs(p.x-24.4f)),2.1f-p.y));
            c=min(c,max(max(box-.22f,roof-.10f),3.72f+.055f*(p.z-19.6f)-p.y)); c=min(c,max(box-.10f,abs(p.y-2.35f)-.08f)); c=min(c,max(box-.16f,p.y-.35f)); d=min(d,c); } else d=min(d,p.x<36.f?p.y-4.8f:p.x-31.5f);
        // the platform with its desks, two steps up
        if (p.x>30.f && p.y<4.f) { float q=max(max(19.8f-p.z,p.z-28.f),max(34.f-p.x,p.x-62.f)); d=min(d,max(q,p.y-1.0f)); d=min(d,max(q-.45f,p.y-.5f)); d=min(d,max(rail(p.x,p.y-1.f,p.z-19.95f),max(34.2f-p.x,p.x-61.8f))); float x=every(p.x-39.f,6.f); d=min(d,max(max(max(abs(x)-1.9f,abs(p.z-23.f)-.55f),p.y-1.95f),q)); d=min(d,max(max(max(abs(x)-1.7f,abs(p.z-23.3f)-.12f),p.y-2.75f),q)); } else d=min(d,p.x>30.f?p.y-2.85f:33.3f-p.x);
        return d; }
    // The pit before the ship, eight sides, u along it and v across from its middle; below zero in it.
    float pit(vec3 p, float grow, float cut) { float u=.993f*(p.x-34.9f)-.119f*(p.z-10.2f); float v=.119f*(p.x-34.9f)+.993f*(p.z-10.2f); float x=abs(u)-5.4f-grow; float y=abs(v)-4.5f-grow; return max(max(x,y),(x+y+cut)*.7071f); }
    // Who has landed (Freighter.h): the ship in its berth, its middle at (23.8, 0, -0.9), its nose back into the hall and to the right; a dozen people by the pit and the opening.
    vec3 berth(vec3 p) { float x=p.x-23.8f; float z=p.z+.9f; return vec3(.9417f*x-.3363f*z,p.y,.3363f*x+.9417f*z); }
    // One of them: where he stands, where he looks, his pose.
    vec4 who(int i) {
        if (i<6) { if (i<3) { if (i<1) return vec4(33.4f,17.2f,2.7f,.45f); return i<2 ? vec4(28.6f,16.7f,-2.9f,0.f) : vec4(27.4f,15.4f,.9f,1.f); } if (i<4) return vec4(26.f,14.3f,-2.2f,0.f); return i<5 ? vec4(18.f,17.8f,2.9f,.5f) : vec4(17.f,18.9f,2.9f,.35f); }
        if (i<9) { if (i<7) return vec4(17.6f,16.7f,3.f,.55f); return i<8 ? vec4(15.9f,15.7f,-1.2f,0.f) : vec4(14.6f,16.9f,-.9f,1.f); } if (i<10) return vec4(20.9f,18.4f,2.8f,.4f); return i<11 ? vec4(13.2f,15.3f,1.1f,0.f) : vec4(12.f,17.9f,-.4f,.3f); }
    vec3 beside(vec3 p, vec4 w) { float c=cos(w.z); float s=cos(w.z-1.5707963f); float x=p.x-w.x; float z=p.z-w.y; return vec3(x*c+z*s,p.y,z*c-x*s); }
    float men(vec3 p) {
        float d=max(max(abs(p.x-22.7f)-12.f,abs(p.z-16.6f)-3.7f),p.y-2.1f); if (d>1.f) return d-.1f; d=1e3f;
        for (int i=0;i<12;++i) { vec4 w=who(i); float x=p.x-w.x; float z=p.z-w.y; float r=max(sqrt(x*x+z*z)-.95f,p.y-2.1f); d=min(d,r>.35f ? r-.05f : man(beside(p,w),w.w)); } return d; }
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
        d=min(d,panels(p.x,p.y,right,1)); d=min(d,max(panels(p.x,p.y,left,2),min(left,.45f-o))); d=min(d,max(max(.02f-o,o-.36f),left-.20f)); d=max(d,min(min(-o,left+.42f),4.f-left));
        d=min(d,panels(p.z+.6f,p.y,ahead,3)); d=min(d,panels(p.z+.6f,p.y,behind,4));
        d=max(d,min(-eight(p.z,p.y,4.4f,.28f,4.5f,1.45f),min(p.x-108.f,2.4f-behind)));
        float cx=abs(p.z)-6.3f; float cy=p.x-126.8f; float r=sqrt(cx*cx+cy*cy); d=min(d,r-.24f); return min(d,max(r-.34f,1.9f-abs(p.y-2.3f))); }
    float corridor(vec3 p) {
        float z=abs(p.z); float d=min(p.y,3.4f-p.y); d=across(d,p.x,3.4f-p.y); d=min(d,min(p.x-126.f,166.f-p.x)); if (p.x>164.f) d=min(d,panels(p.z+.6f,p.y,166.f-p.x,8));
        return min(d,panels(p.x,p.y,2.4f-z,p.z>0.f?5:6)); }
    // The stairs from the hall up to the control room, 13 metres, and the passage behind the wall of the hangar.
    float climb(float z) { return clamp((z-9.f)*.684f,0.f,13.f); }
    float stairs(vec3 p) {
        float f=climb(p.z); float up=min((p.y-climb(p.z+.31f)-.01f)*.825f,p.y+0.f); float k=floor((p.z-9.f)/.3f); float top=clamp((k+1.f)*.2052f,0.f,13.f); float on=min(p.y-top,k<-1.f||k>62.f?9.f:max((k+1.f)*.3f+9.f-p.z,.0f)); if (p.y-top<.4f) up=max(up,min(on,p.y-top)); 
        float d=min(min(p.x-113.f,115.6f-p.x),min(up,(f+2.8f-p.y)*.825f)); d=min(d,min(p.z-5.6f,31.f-p.z)); return d; }
    float booth(vec3 p) {
        float z=abs(p.z); float d=min(min(min(p.x-105.2f,112.8f-p.x),min(p.y-13.f,17.2f-p.y)),16.f-z);
        d=min(d,panels(p.z+.6f,p.y-13.f,112.8f-p.x,9)); d=min(d,max(max(p.x-106.3f+.5f*(p.y-13.65f),p.y-13.75f),z-15.f)*.89f); d=min(d,max(max(abs(p.x-109.9f)-.45f,abs(z-12.6f)-2.f),p.y-13.95f)); d=min(d,max(max(abs(p.x-109.9f)-.10f,abs(z-12.6f)-1.8f),max(p.y-14.75f,abs(every(z,1.3f))-.55f)));
        d=max(d,min(min(min(p.x-110.9f,113.f-p.x),min(p.y-13.f,15.8f-p.y)),min(p.z-14.f,31.f-p.z))); d=max(d,min(min(min(p.x-110.9f,115.6f-p.x),min(p.y-13.f,15.8f-p.y)),min(p.z-28.f,31.f-p.z)));
        d=max(d,min(min(p.x-101.f,106.6f-p.x),min(min(p.y-13.8f,16.9f-p.y),15.4f-z))); return min(d,max(max(abs(p.x-104.75f)-.10f,abs(every(p.z,5.13f))-.07f),max(z-15.5f,abs(p.y-15.35f)-1.65f))); }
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
Look lookAt(vec3 p,vec3 n,float px){
  vec3 a=abs(n); bool floor_=n.y>.8; Look m=steel(vec3(.15,.16,.19)); vec3 P=p; p.x+=35.;      // behind the hangar x counts 35 metres on
  // ---- the control room and the way up to it
  if(p.y>12.7&&p.x>105.&&p.y<17.3&&(p.x>110.9||abs(p.z)<16.1)){
    if(floor_&&p.y<13.05){ m.color=vec3(.016); m.gloss=.6; return m; } if(n.y<-.8){ m.color=vec3(.06); m.shine=COOL*mark(max(abs(every(p.z,4.))-.9,abs(p.x-109.)-.10),.03,px)*1.2; return m; }
    if(p.x>112.5&&abs(p.z)<16.) return panelLook(p.z+.6,p.y-13.,112.8-p.x,9,px);
    if(p.y<14.9&&p.x<110.5){ m.color=vec3(.055,.058,.066); m.gloss=.3; vec2 g=vec2(p.z,p.x<107.?p.x*1.12:p.y)*21., c=floor(g); g=abs(g-c-.5)/21.; float h=dLuck(int(c.x),int(c.y),77); bool face=p.x<107.?n.x>.2&&n.y>.2:a.x>.7&&p.y>14.; if(face) m.shine=(h>.93?vec3(1.,.14,.06):h>.86?vec3(1.,.65,.15):h>.78?vec3(.2,.9,.4):vec3(.55,.75,1.))*step(.60,h)*mark(max(g.x,g.y),.014,px)*step(.35,dLuck(int(floor(c.x/9.)),int(floor(c.y/4.)),78))*1.2; return m; }
    return m; }
  if(p.x>113.&&p.z>7.4&&p.x<115.7&&p.x<127.){ if(n.y>.7){ m.color=vec3(.03); float f=fract((p.z-9.)/.3); m.shine=COOL*mark(abs(f-.06)*.3,.008,px)*step(9.,p.z)*step(p.z,28.)*.4; m.gloss=.4; return m; } if(a.x>.7){ float y=p.y-climb(p.z); m.shine=vec3(.9,.95,1.)*mark(abs(y-1.95)-.0,.045,px)*step(.12,abs(every(p.z,1.5)))*1.8; m.color*=.9+.2*step(0.,every(p.z,3.)); } return m; }
  // ---- the corridor
  if(p.x>127.6-.02&&abs(p.z)<4.4&&p.x>127.6&&(p.y<3.45)){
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
    else if(r<.08+gNear&&p.y>.02) for(int i=0;i<12;i++){ vec4 o=who(i); if(length(p.xz-o.xy)<.95&&manLook(beside(p,o),o.w,beside(p+n,o)-beside(p,o),px,m)) return m; } }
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
  if(p.z>19.){ // the left side
    if(p.x<13.&&p.z>24.4&&a.x>.6&&p.x<11.35&&p.y>3.6&&p.y<13.){ float x=every(p.z-27.4,1.95), c=max(mark(abs(abs(x)-.22),.030,px),mark(abs(every(p.y-8.3,3.05)),.10,px)); c=max(c,mark(abs(every(p.y-8.3,.61)),.018,px)*.6); float h=dLuck(int(floor((p.z-26.42)/1.95)),int(floor((p.y-3.7)/3.05)),61); m.color=vec3(.2); m.shine=vec3(.88,.84,1.)*(1.-.92*c)*(h>.8?.25:1.25); m.gloss=0.; return m; }
    if(p.x<36.&&p.y<5.6&&p.z<25.6&&p.x>12.){ m.color=vec3(.070,.088,.102)*(1.+.3*worn(flat_(p,n),px,62)); if(p.y>2.6&&p.y<3.5&&(p.z>19.75&&a.z>.5||a.x>.5&&p.x<30.9&&p.x>13.1)){ float h=dLuck(int(floor(p.x/2.4)),7,63); m.color=vec3(.02); m.shine=vec3(.50,.62,.60)*(.05+.55*step(.45,h)); m.gloss=.3; } else if(p.y<2.1&&abs(p.x-24.4)<.62&&p.z>19.9) m.shine=vec3(.9,.92,.85)*.7; else if(n.y<.3){ vec2 k=plates(flat_(p,n),vec2(1.9,1.1),px,64); m.color*=(1.+.3*k.x)*(1.-.6*k.y); } return m; }
    if(p.x>33.&&p.y<3.&&p.z<28.2){ m.color=vec3(.055,.062,.072); if(floor_&&p.y<1.05){ m.color=vec3(.012); m.gloss=.6; return m; } if(p.y>1.05&&p.z>22.&&a.z>.5){ vec2 g=vec2(p.x,p.y)*7., c=floor(g); g=abs(g-c-.5)/7.; float h=dLuck(int(c.x),int(c.y),65); m.shine=(h>.93?vec3(1.,.25,.12):vec3(.7,.85,1.))*step(.80,h)*mark(max(g.x,g.y),.035,px)*1.1; } return m; }
    vec2 k=plates(flat_(p,n)*vec2(1.,.6),vec2(2.4,1.7),px,66); m.color*=(1.+.5*k.x)*(1.-.6*k.y); if(p.x>27.&&p.z>30.&&n.z<-.6){ float x=abs(every(p.x-31.7,3.4)); m.shine=vec3(.70,.84,1.)*mark(abs(x-.0),.06,px)*step(abs(p.y-10.),2.)*1.4; } return m; }
  return m; }
// Light of the lamps on a wall. s: whether shadows are asked for.
vec3 lightAt(vec3 p,vec3 n,bool s){
  float a=s?open(p,n):.8; vec3 q=p+n*(.03+gNear), P=p; p.x+=35.;
  if(p.y>12.7&&p.x>105.1&&p.y<17.3){ gTo=normalize(vec3(-.5,1.,0.)); gLit=ICE*.35; return ICE*a*(.16+.12*n.y+.55*max(-n.x,0.)*smoothstep(116.,105.,p.x)+.22*max(dot(n,normalize(vec3(109.-p.x,17.-p.y,every(p.z,4.)))),0.)); }
  if(p.x>110.4){
    if(p.x>127.6){ if(p.z>2.42&&abs(p.x-150.)<3.) return liftLight(vec3(3.95-p.z,p.y,p.x-150.),vec3(-n.z,n.y,n.x)); }
    bool way=p.x>127.6, up=p.z>7.3; if(up){ float y=p.y-climb(p.z); gTo=vec3(0.,1.,0.); gLit=COOL*.2; return COOL*a*(.16+.20*exp(-sq(y-1.9)*.6)+.10*n.y); }
    float high=way?3.4:4.6, wide=way?2.4:7., x=every(p.x-113.2,1.6); vec3 v=vec3(-x,high-p.y,-p.z*(way?.6:.25)); float d=length(v); v/=max(d,.1); gTo=v; gLit=COOL*.9; float sh=s?shade(q,v,min(d-.35,2.4),5.):1.;
    vec3 L=COOL*a*(.13+.05*n.y)+COOL*.62*max(dot(n,v),0.)*sh*3./(d*.55+2.2);
    // the panels of light in the walls
    { float u=every(p.x-.6,4.8), e=wide-abs(p.z), y=p.y-clamp(p.y,.7,high-.6); vec3 g=vec3(-u,-y,e*sign(p.z)); float d2=dot(g,g); L+=COOL*.55*a*max(.30+.7*dot(n,g)/sqrt(max(d2,.01)),0.)/(.7+d2*.7); g.z=(wide+abs(p.z))*-sign(p.z); d2=dot(g,g); L+=COOL*.5*a*max(dot(n,g)/sqrt(d2),0.)/(1.+d2*.25); }
    return L; }
  // The hangar: a cold lamp high over the berth throws the shadows; the white frame of the opening, the rods of the ribs and the panes of the left side light what is near them.
  p=P; vec3 to=vec3(43.,21.,3.)-p; float d=length(to); vec3 l=to/d; float sh=s?shade(q,l,max(d-3.,.1),7.):1., fall=900./(d*d+500.); vec3 L=ICE*a*(.040+.035*n.y)+vec3(.66,.84,1.)*1.0*fall*max(dot(n,l),0.)*sh; gTo=l; gLit=ICE*.8*fall*sh;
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
