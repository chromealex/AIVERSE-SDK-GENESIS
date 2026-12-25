#pragma once
// The passages of the Death Star: on each of its seven levels corridors that join the rooms there, with forks, posts, stores, dead ends and ways for the pipes, and a service shaft
// through all of them. Locks (Lock.h) lead from here to the rooms.
//
// Levels are counted from the top: 1 bridge and council, 2 the two docks, 3 hangar 327, 4 lifts, chasm and beam, 5 cells and press, 6 the great gun, 7 the reactor.
// (Level five for the cells is what the film says.) Here they stand 30 m over each other, level 3 at y=0, the shaft at x=z=0; in truth hundreds and thousands of metres lie between
// them (Way::depth). x, z in metres from the shaft. Plan, sizes and what stands there are ours; the walls follow the corridors of the film.
//
// A passage is one call of bore(); its kind: 0 grey panels with slots of light, 1 a wide walk with a strip of black glass, 2 a low way for pipes, 3 a tunnel for loads, 4 as 0 but given up,
// 5 a room. bore() leaves in wKind.. what it is that the point stands in, so walls and paint need one list.
#include "Lock.h"
#include "DeckField.h"

namespace genesis::world::deck {
/// The plan as lists: every copy of a call makes the program of the card longer, for there all of them are written out one inside the other. Passages, a line a level:
/// x0..x1, z0..z1, how high, kind, number of its look. Cases: x, z, half their size, metres over the floor. wFirst: the first of each level in both lists.
#define GENESIS_WAYS(X) \
    X(3.6,28.,-2.6,2.6,3.8,1.,11.) X(26.,38.,-6.5,6.5,4.2,5.,12.) X(36.,56.,-2.6,2.6,3.8,1.,13.) X(30.,34.,4.5,20.,3.4,0.,14.) X(30.,52.,16.,20.,3.4,0.,15.) X(46.,50.,0.,20.,3.4,0.,16.) X(29.4,34.6,-30.,-4.5,3.8,1.,17.) \
    X(3.6,24.,-1.9,1.9,3.4,0.,21.) X(20.,32.,-60.,16.,6.5,3.,22.) X(20.,86.,4.,16.,6.5,3.,23.) X(42.,56.,13.,26.,4.6,5.,24.) X(28.,60.4,-30.,-27.6,2.5,2.,25.) X(58.,60.4,-30.,6.,2.5,2.,26.) \
    X(3.6,62.,-2.6,2.6,3.8,1.,31.) X(17.,21.,-30.,30.,3.4,0.,32.) X(17.,46.,-30.,-26.,3.4,0.,33.) X(42.,46.,-30.,1.,3.4,0.,34.) X(27.,38.,1.,11.,3.4,5.,35.) X(19.,50.4,25.,27.4,2.5,2.,36.) X(48.,50.4,1.,27.4,2.5,2.,37.) \
    X(3.6,22.,-1.2,1.2,2.5,2.,41.) X(44.,70.,-1.9,1.9,3.4,0.,42.) X(58.,60.4,-1.,40.,2.5,2.,43.) X(48.,55.,.5,8.,3.2,5.,44.) X(10.,12.4,-22.,1.,2.5,2.,45.) X(58.,74.,18.,20.4,2.5,2.,46.) \
    X(3.6,34.,-1.9,1.9,3.4,0.,51.) X(14.,17.8,-1.,34.,3.4,4.,52.) X(14.,66.,30.,33.8,3.4,4.,53.) X(47.,50.8,30.,60.,3.4,4.,54.) X(24.,33.,32.,41.,3.2,5.,55.) X(24.,26.4,-20.,0.,2.5,2.,56.) \
    X(3.6,18.,-1.9,1.9,3.4,0.,61.) X(14.,25.,-44.,24.,6.,3.,62.) X(22.,40.4,-30.,-27.6,2.5,2.,63.) X(38.,40.4,-30.,5.,2.5,2.,64.) X(23.,40.4,2.6,5.,2.5,2.,65.) \
    X(3.6,40.,-3.2,3.2,4.6,3.,71.) X(18.,20.4,0.,30.,2.5,2.,72.) X(18.,34.4,27.6,30.,2.5,2.,73.) X(32.,34.4,0.,30.,2.5,2.,74.) X(10.,17.,-12.,-2.,3.4,5.,75.)
#define GENESIS_CHESTS(X) \
    X(44.4,24.,1.2,.7,.8,0.) X(47.6,24.2,1.,1.1,.8,0.) X(53.8,20.,.8,.9,1.5,0.) X(53.8,20.4,.7,.4,.8,1.8) X(44.,18.9,.8,.5,.8,0.) X(38.5,6.1,1.4,.8,.75,0.) X(70.,13.8,1.7,1.,.8,0.) X(73.4,13.9,1.,.6,.7,0.) X(22.2,-15.,.8,1.,1.6,0.) X(29.8,-41.,.8,.8,1.3,0.) X(29.7,-44.2,.75,.5,.9,0.) X(26.,-22.6,.85,.5,1.3,.78) \
    X(31.5,39.6,1.,.8,.8,0.) X(28.9,39.8,.9,.5,.7,0.) X(25.3,37.,.7,1.,1.2,0.) X(64.8,31.,.7,.6,.7,0.) X(64.7,32.7,.8,1.,.7,0.) X(63.,31.1,.6,.35,.6,0.)
#define GENESIS_WAYS_FIRST 0,7,13,20,26,32,37,42
#define GENESIS_CHESTS_FIRST 0,0,12,12,12,18,18,18
#define GENESIS_TEXT2(...) #__VA_ARGS__
#define GENESIS_TEXT(...) GENESIS_TEXT2(__VA_ARGS__)
#define GENESIS_A(a,b,c,d,h,k,s) vec4{a,b,c,d},
#define GENESIS_B(a,b,c,d,h,k,s) vec4{h,k,s,0.},
#define GENESIS_C(x,z,a,b,c,y) vec4{x,z,a,b},
#define GENESIS_D(x,z,a,b,c,y) vec4{c,y,0.,0.},
#define GENESIS_TA(a,b,c,d,h,k,s) "vec4(" #a "," #b "," #c "," #d "),"
#define GENESIS_TB(a,b,c,d,h,k,s) "vec4(" #h "," #k "," #s ",0.),"
#define GENESIS_TC(x,z,a,b,c,y) "vec4(" #x "," #z "," #a "," #b "),"
#define GENESIS_TD(x,z,a,b,c,y) "vec4(" #c "," #y ",0.,0.),"
struct WaysPlan : Common {
    static constexpr int wFirst[8]={GENESIS_WAYS_FIRST}, wChests[8]={GENESIS_CHESTS_FIRST};
    inline static const vec4 wBox[]={GENESIS_WAYS(GENESIS_A)}, wMore[]={GENESIS_WAYS(GENESIS_B)}, wCase[]={GENESIS_CHESTS(GENESIS_C)}, wCase2[]={GENESIS_CHESTS(GENESIS_D)};
};
static_assert(sizeof WaysPlan::wBox/sizeof(vec4)==42 && sizeof WaysPlan::wCase/sizeof(vec4)==18,"wFirst counts the lists");
#define GENESIS_PLAN "const int wFirst[8]=int[8](" GENESIS_TEXT(GENESIS_WAYS_FIRST) "), wChests[8]=int[8](" GENESIS_TEXT(GENESIS_CHESTS_FIRST) ");\n" \
    "const vec4 wBox[]=vec4[](" GENESIS_WAYS(GENESIS_TA) "vec4(0.)), wMore[]=vec4[](" GENESIS_WAYS(GENESIS_TB) "vec4(0.)), wCase[]=vec4[](" GENESIS_CHESTS(GENESIS_TC) "vec4(0.)), wCase2[]=vec4[](" GENESIS_CHESTS(GENESIS_TD) "vec4(0.));\n"
#define GENESIS_LEVEL_OF(BASE,TYPE,TEXT,HEAD,...) struct TYPE : BASE { __VA_ARGS__ }; inline constexpr const char* TEXT=HEAD #__VA_ARGS__;
GENESIS_LEVEL_OF(WaysPlan,Ways,kWaysGlsl,GENESIS_PLAN,
    float wKind; float wU; float wV; float wHalf; float wLong; float wHigh; float wAlong; float wSeed;
    // The kind of the panel number i of a wall: 0 gives light, 1 has grilles, 2 long ribs, 3 boxes, 4 is a door that is shut.
    int sort(float i, int s) { if (abs(every(i,4.f))<.25f) return 0; if (abs(every(i-2.f,8.f))<.25f && dLuck(int(i),s,72)>.45f) return 4; return 1+int(dLuck(int(i),s,71)*2.99f); }
    // Panels 1.2 m wide, bolted to a wall; e: metres off it. Nothing on them is thicker than .17.
    float slabs(float u, float y, float e, int s) {
        if (e>.5f) return e-.17f;
        float i=floor(u/1.2f); float x=abs(u-(i+.5f)*1.2f); int k=sort(i,s); float d=min(e,max(x-.585f,e-.05f)); float r=dLuck(int(i),s,74);
        if (k==4) { d=min(e,max(max(abs(x-.545f)-.055f,y-2.35f),e-.15f)); d=min(d,max(max(x-.60f,abs(y-2.33f)-.10f),e-.16f)); d=min(d,max(max(x-.49f,y-2.25f),e-.04f)); return min(d,min(max(max(x-.55f,abs(y-2.95f)-.28f),e-.09f),max(.61f-x,e-.17f))); }
        d=min(d,max(max(x-.55f,abs(y-.27f)-.19f),e-.10f)); d=min(d,max(max(abs(x-.46f)-.035f,abs(y-.27f)-.10f),e-.14f));
        if (k==1) {
            float m=1.45f+.4f*r; d=min(d,max(max(x-.48f,abs(abs(y-m)-.16f)-.12f),max(abs(every(y,.06f))-.012f,e-.10f))); d=min(d,max(max(max(abs(y-m)-.31f,.29f-abs(y-m)),x-.52f),e-.12f));
            d=min(d,max(max(x-.50f+.08f*(y-1.95f),abs(y-2.68f)-.52f),e-.11f)); d=min(d,max(max(x-.17f,abs(y-2.62f)-.40f),e-.15f)); d=min(d,max(max(x-.46f,abs(y-.80f)-.24f),e-.11f));
        } else if (k==2) {
            d=min(d,max(max(abs(x-.36f)-.12f,abs(y-1.95f)-1.32f),e-.13f)); d=min(d,max(max(x-.07f,abs(y-1.95f)-1.32f),e-.10f)); d=min(d,max(max(x-.42f,abs(abs(y-1.9f)-.3f-.5f*r)-.05f),e-.16f));
        } else if (k==3) {
            d=min(d,max(max(x-.50f,abs(y-1.02f)-.42f),e-.12f)); d=min(d,max(max(x-.50f,abs(y-1.66f)-.13f),max(abs(every(y,.065f))-.014f,e-.10f))); d=min(d,max(max(x-.46f-.05f*(y-2.5f),abs(y-2.55f)-.60f),e-.10f)); d=min(d,max(max(abs(x-.30f)-.09f,abs(y-2.5f)-.42f),e-.14f));
        }
        d=min(d,max(max(x-.54f,abs(y-3.62f)-.26f),e-.09f)); return min(d,max(.6f-x,e-.17f)); }
    float pipe(float a, float b, float r) { return sqrt(a*a+b*b)-r; }
    // One passage: x0..x1, z0..z1, h high, along its longer side. d: the free space of those before it.
    float bore(float d, vec3 p, vec4 where, vec4 more) {
        float x0=where.x; float x1=where.y; float z0=where.z; float z1=where.w; float h=more.x; int k=int(more.y); int s=int(more.z);
        float ex=min(p.x-x0,x1-p.x); float ez=min(p.z-z0,z1-p.z); float up=h-p.y; float b=min(min(ex,ez),min(p.y,up)); if (b<=d) return d;
        bool ax=x1-x0>z1-z0; float u=ax?p.x-x0:p.z-z0; float w=(ax?z1-z0:x1-x0)*.5f; float v=ax?p.z-z0-w:p.x-x0-w; float e=ax?ez:ex; float en=ax?ex:ez; int side=s*2+(v>0.f?1:0); float av=abs(v);
        if (k!=2 && k!=3) for (int i=0; i<2; ++i) b=min(b,slabs(i==0?(k==5?u+.6f:u):(k==5?v+9.6f:v+9.f),p.y,i==0?e:en,i==0?side:s*2+7));
        if (k==0 || k==4) {
            b=min(b,max(abs(every(u-1.f,1.6f))-.55f,up-.16f));
            if (k==4) { float i=floor(u/7.2f); float f=u-(i+.5f)*7.2f; float q=dLuck(int(i),s,91); if (q>.4f) { float t=(e*.94f+p.y*.34f-.62f); b=min(b,max(max(abs(t)-.035f,abs(f-q)-.52f),p.y-1.75f)*.98f); b=min(b,max(max(abs(f+1.f)-.3f,abs(e-.45f)-.24f),p.y-.34f)); } }      // plates that came off lean on the wall
        } else if (k==1) {
            b=min(b,max(abs(every(u-1.5f,3.f))-.30f,up-.42f)); b=min(b,max(abs(every(u,3.f))-.75f,max(av-.8f,up-.14f)));
            b=min(b,max(abs(av-1.22f)-.05f,p.y-.07f)); float f=abs(every(u-9.6f,14.4f)); b=min(b,max(max(f-.16f,(e+.36f*p.y-1.05f)*.94f),p.y-2.7f)); b=min(b,max(max(abs(f-.42f)-.05f,(e+.36f*p.y-.90f)*.94f),p.y-2.3f));      // slanted struts at the walls
        } else if (k==2) {
            float f=abs(every(u-1.25f,2.5f)); b=min(b,max(f-.07f,min(e,up)-.10f)); float g=e-.02f; if (v>0.f) { b=min(b,min(pipe(e-.20f,p.y-1.95f,.11f),min(pipe(e-.16f,p.y-1.68f,.06f),pipe(e-.16f,p.y-.42f,.09f)))); b=min(b,max(f-.05f,max(e-.33f,abs(p.y-1.90f)-.03f))); }
            else { b=min(b,max(e-.26f,abs(p.y-1.72f)-.04f)); b=min(b,max(abs(e-.26f)-.012f,abs(p.y-1.78f)-.09f)); b=min(b,max(max(abs(every(u,7.5f))-.42f,g-.16f),abs(p.y-1.05f)-.42f)); }
            b=min(b,pipe(v-.35f,up-.17f,.15f)); b=min(b,max(pipe(v-.35f,up-.17f,.18f),abs(every(u,2.5f))-.10f)); b=min(b,en-.02f);
        } else if (k==3) {
            float f=abs(every(u-3.f,6.f)); float c=(e+up-1.9f)*.7071f; b=min(b,c); b=min(b,max(f-.34f,min(min(e,up),c)-.42f)); b=min(b,max(f-.12f,min(min(e,up),c)-.56f)); b=min(b,max(e-1.05f,p.y-.34f)); b=min(b,max(e-.85f,p.y-.40f));
            b=min(b,max(abs(av-1.3f)-.07f,p.y-.10f)); b=min(b,max(max(abs(every(u,6.f))-1.9f,e-.16f),abs(p.y-1.9f)-1.1f)); b=min(b,min(pipe(e-.42f,p.y-3.75f,.20f),pipe(e-.34f,p.y-4.2f,.12f))); b=min(b,max(max(abs(v)-.5f,up-.35f),abs(every(u,6.f))-1.6f)); b=min(b,en-.02f);
        } else { b=min(b,max(max(abs(every(u,2.4f))-.10f,up-.20f),-1.f+0.f*e)); }
        if (b<=d) return d; wKind=float(k); wU=u; wV=v; wHalf=w; wLong=u+en; wLong=ax?x1-x0:z1-z0; wHigh=h; wAlong=ax?1.f:0.f; wSeed=float(s); return b; }
    float well(vec3 p) {
        float r=sqrt(p.x*p.x+p.z*p.z); float d=min(5.2f-r,min(p.y+126.f,68.f-p.y)); float y=every(p.y,30.f); if (d<-1.f) return d;
        d=min(d,max(4.86f-r,abs(every(p.y-3.5f,6.f))-.26f)); float a=atan(p.z,p.x)*1.9098593f; float t=abs(a-floor(a+.5f))*r*.5235988f; d=min(d,max(4.96f-r,abs(t-.5f)-.10f));
        d=min(d,r-1.0f); d=min(d,max(r-1.32f,abs(every(p.y-5.f,7.5f))-.55f)); float q=abs(abs(p.z)-.95f); d=min(d,sqrt(q*q+(p.x+.75f)*(p.x+.75f))-.16f);
        // On every level half a ring to stand on, its rails, and the ladder that goes all the way.
        d=min(d,max(max(.9f-p.x,2.5f-r),abs(y+.16f)-.16f)); float edge=min(max(abs(r-2.56f)-.022f,.9f-p.x),max(abs(p.x-.94f)-.022f,2.5f-r)); d=min(d,max(edge,abs(abs(y-.78f)-.27f)-.022f)); t=abs(a*2.f-floor(a*2.f+.5f))*r*.2617994f; d=min(d,max(max(max(abs(r-2.56f)-.022f,.9f-p.x),t-.022f),abs(y-.5f)-.55f));
        q=abs(p.x-.2f); float w=p.z+4.72f; d=min(d,sqrt((q-.24f)*(q-.24f)+w*w)-.028f); return min(d,max(q-.24f,sqrt(w*w+every(p.y,.3f)*every(p.y,.3f))-.018f)); }
    float box(vec3 p, float x, float y, float z, float a, float b, float c) { return max(max(abs(p.x-x)-a,abs(p.y-y)-b),abs(p.z-z)-c); }
    // A case for loads with ribs and a lid, half its size a, b, c.
    float chest(vec3 p, float x, float z, float a, float b, float c) { float d=box(p,x,b,z,a,b,c); if (d>.5f) return d-.03f; d=min(d,box(p,x,b*1.6f,z,a+.03f,.05f,c+.03f)); return min(d,max(box(p,x,b,z,a+.03f,b,c+.03f),min(abs(abs(p.x-x)-a*.55f)-.05f,abs(abs(p.z-z)-c*.55f)-.05f))); }
    // A desk with a slanting top and a seat before it; its long side along x, one sits at the side of +z.
    float desk(vec3 p, float x, float z, float a) { float far=box(p,x,.8f,z+.3f,a+.1f,.85f,1.3f); if (far>.5f) return far; float u=p.z-z; float d=max(max(abs(p.x-x)-a,abs(u)-.42f),max(p.y-1.25f,(p.y-1.0f+u*.42f)*.92f)); d=max(d,-max(max(abs(p.x-x)-a+.1f,.05f-u),p.y-.68f));
        float s=max(abs(every(p.x-x,1.5f)),abs(p.x-x)-a+.26f); d=min(d,max(max(s-.26f,abs(u-.95f)-.25f),abs(p.y-.46f)-.06f)); d=min(d,max(max(s-.26f,abs(u-1.20f)-.05f),abs(p.y-.82f)-.36f)); d=min(d,max(max(s-.06f,abs(u-.95f)-.06f),p.y-.42f)); return d; }
    // The hall of the pipes on level 4: a hole with a narrow bridge across it.
    float hole(vec3 p) {
        float ez=9.f-abs(p.z); float d=min(min(min(p.x-20.f,46.f-p.x),ez),min(p.y+14.f,8.f-p.y)); float ex=min(p.x-20.f,46.f-p.x); d=min(d,max(abs(every(p.x-22.6f,5.2f))-.35f,ez-.5f)); d=min(d,max(abs(every(p.y+2.f,5.5f))-.25f,min(ez,ex)-.35f));
        float x=every(p.x-25.2f,5.2f); if (p.x>21.8f && p.x<44.2f) { d=min(d,pipe(x,ez-1.5f,1.0f)); d=min(d,max(pipe(x,ez-1.5f,1.22f),abs(every(p.y,4.f))-.22f)); d=min(d,pipe(every(p.x-27.8f,5.2f),ez-.9f,.28f)); } else d=min(d,max(ez-3.2f,.5f));
        d=min(d,min(pipe(p.z+4.4f,p.y-4.6f,.55f),pipe(p.z-4.9f,p.y+3.4f,.75f))); d=min(d,max(min(pipe(p.z+4.4f,p.y-4.6f,.72f),pipe(p.z-4.9f,p.y+3.4f,.95f)),abs(every(p.x-20.f,6.5f))-.18f));
        float z=abs(p.z); d=min(d,max(z-1.0f,abs(p.y+.12f)-.12f)); d=min(d,max(max(abs(z-.82f)-.10f,abs(p.y+.42f)-.22f),-1.f)); d=min(d,max(abs(z-.96f)-.022f,abs(abs(p.y-.78f)-.27f)-.022f)); return min(d,max(max(abs(z-.96f)-.022f,abs(every(p.x-20.f,1.3f))-.022f),abs(p.y-.5f)-.55f)); }
    // What stands on each level, from its own floor.
    float things(vec3 p, float l, float d) {
        int n=int(l+.5f); for (int i=wChests[n-1]; i<wChests[n]; ++i) { vec4 a=wCase[i]; vec4 b=wCase2[i]; d=min(d,chest(vec3(p.x,p.y-b.y,p.z),a.x,a.y,a.z,a.w,b.x)); }
        if (n==3 || n==4 || n==7) { vec3 q=n==3?p:vec3(p.x,p.y,(n==4?10.f:-16.f)-p.z); d=min(d,desk(q,n==3?32.5f:(n==4?51.5f:13.5f),n==3?5.f:(n==4?3.5f:-8.4f),n==3?2.6f:(n==4?2.2f:2.4f))); }
        if (n==1) { if (p.x>25.f && p.x<39.f) { float r=pipe(p.x-32.f,p.z,0.f); d=min(d,max(max(r-1.5f,1.1f-r),abs(p.y-.95f)-.10f)); d=min(d,max(abs(r-1.3f)-.10f,p.y-.95f)); d=min(d,max(r-.9f,p.y-.12f)); } }
        else if (n==2) { if (p.z<-4.f && p.x<32.f) { d=min(d,box(p,26.f,1.15f,-19.4f,1.05f,.42f,.5f)); d=min(d,box(vec3(abs(p.x-26.f),p.y,abs(p.z+22.f)),1.f,.30f,2.2f,.14f,.22f,.5f)); } }      // a sledge on its rails
        else if (n==3) { if (p.z>1.f && p.x>26.f) { d=min(d,box(p,37.4f,1.f,7.f,.45f,1.f,2.4f)); d=min(d,max(box(p,37.f,1.05f,7.f,.35f,.8f,2.2f),abs(every(p.z,.36f))-.05f)); } }
        else if (n==6) { if (p.x>13.f && p.x<26.f) { d=min(d,pipe(p.x-19.5f,p.y-4.35f,.62f)); d=min(d,max(pipe(p.x-19.5f,p.y-4.35f,.86f),abs(every(p.z-3.f,6.f))-.45f)); } }      // the conductor that feeds the gun
        return d; }
    float level(vec3 p) { return 3.f-clamp(floor((p.y+17.f)/30.f),-4.f,2.f); }
    // The passage whose box holds p deepest, of those that hold it deeper than least and come after the one before (its depth in wTop, its number in wLast); -1: none.
    float wTop; int wLast;
    int deepest(vec3 p, int n, float least) {
        int at=-1; float best=least; for (int i=wFirst[n-1]; i<wFirst[n]; ++i) { vec4 w=wBox[i]; float b=min(min(min(p.x-w.x,w.y-p.x),min(p.z-w.z,w.w-p.z)),min(p.y,wMore[i].x-p.y)); if (b>best && (b<wTop || (b==wTop && i>wLast))) { best=b; at=i; } }
        wTop=best; wLast=at; return at; }
    // The kind of the place p is in, without its walls.
    float sortOf(vec3 p) {
        if (p.x*p.x+p.z*p.z<27.04f) return 8.f; float l=level(p); int n=int(l+.5f); vec3 q=vec3(p.x,p.y-90.f+30.f*l,p.z); if (n==4 && p.x>20.f && p.x<46.f && abs(p.z)<9.f) return 6.f;
        wTop=1e9f; wLast=-1; int i=deepest(q,n,-1.f); if (i<0) return 9.f; return wMore[i].y; }
    // Only the passages a place lies in are worked out, the deepest first: most places are in one. In a wall the field says no more than a metre.
    float room(vec3 p) {
        wKind=9.f; float l=level(p); vec3 q=vec3(p.x,p.y-90.f+30.f*l,p.z); float d=-1.f;
        if (p.x>1.f) { int n=int(l+.5f); wTop=1e9f; wLast=-1; for (int k=0; k<4; ++k) { int i=deepest(q,n,d); if (i<0) break; d=bore(d,q,wBox[i],wMore[i]); } if (n==4 && p.x>18.f && p.x<48.f) { float h=hole(q); if (h>d) { wKind=6.f; d=h; } } d=things(q,l,d); }
        float r=well(p); if (r>d) { wKind=8.f; d=r; } return d; }
)
} // namespace genesis::world::deck

namespace genesis::world {
inline constexpr const char* kWaysLook=R"(
const vec3 ICE=vec3(.62,.78,1.), AMBER=vec3(1.,.58,.16), RED=vec3(1.,.13,.06);
Look steel(vec3 tone){ Look m; m.color=tone; m.shine=vec3(0.); m.gloss=.10; m.bend=vec2(0.); m.sheen=.24; m.sharp=40.; return m; }
float slots(float x,float y){ float i=clamp(floor(x/.2+.5),-2.,2.), u=x-i*.2, odd=abs(every(i,2.)); y-=.12; float b=floor(y/1.12), v=y-b*1.12, m=odd>.5?.36:.74, h=v<m?m*.5:(1.12-m)*.5, c=v<m?m*.5:m+h; v=max(abs(v-c)-h+.095,0.); return sqrt(u*u+v*v)-.050; }
// How much a panel of light gives: all but a few on the old corridor are dead, one of those that live trembles.
float alive(float i,int s,float k){ if(k!=4.) return 1.; float h=dLuck(int(i),s,93); return h<.62?0.:h>.88?.55+.45*step(.35,fract(sin(floor(dSize.z*11.)*12.9)*437.)):.8; }
Look slabLook(float u,float y,float e,int s,float k,float px){
  Look m=steel(k==1.?vec3(.155,.165,.205):k==5.?vec3(.165,.17,.185):k==4.?vec3(.125,.125,.128):vec3(.17,.175,.19)); float i=floor(u/1.2), x=u-(i+.5)*1.2; int t=sort(i,s);
  if(t==0&&y>.5){ m.color*=.7; if(e>.03){ float c=slots(x,y), on=mix(smoothstep(px*.7,-px*.7,c),.32,smoothstep(.05,.16,px))*step(abs(x),.52); m.shine=vec3(.93,.97,1.)*on*2.3*alive(i,s,k); m.color*=1.-.6*mark(abs(c-.012),.012,px); m.gloss*=1.-on; } return m; }
  m.color*=.90+.22*dLuck(int(i),s,73);
  if(t==4){ if(y<2.24&&abs(x)<.49){ m.color*=.72*(1.-.7*mark(abs(x+.3*(y-1.1)),.010,px)); return m; } if(abs(x)>.49&&abs(y-1.25)<.10&&e>.1) m.shine=(k==4.?vec3(0.):mix(RED,ICE,step(.6,dLuck(int(i),s,76))))*mark(max(abs(abs(x)-.545)-.014,abs(every(y-1.25,.07))-.018),.006,px)*1.6; return m; }
  if(e<.035) m.color*=.35; else if(t==1&&abs(abs(y-1.45-.4*dLuck(int(i),s,74))-.16)<.12&&e<.09) m.color*=.25; else if(t==3&&abs(y-1.66)<.13&&e<.09) m.color*=.25;
  if(t==3&&abs(y-2.95)<.14&&abs(x)<.18&&e>.08&&k!=4.){ vec2 g=vec2(x,y-2.95)/.06, c=floor(g+.5); float h=dLuck(int(c.x)+int(i)*7,int(c.y),75); g=abs(g-c)*.06; m.shine=(h>.85?RED:h>.7?vec3(.2,1.,.35):vec3(.85,.92,1.))*step(.45,h)*mark(max(g.x,g.y),.016,px)*1.2; }
  return m; }
// Which passage p is in stands in wKind to wSeed: the last thing asked of the field was p itself (probe() in DeckLayer.h).
vec4 gWay=vec4(0.), gWay2=vec4(0.);
Look lookAt(vec3 p,vec3 n,float px){
  float k=wKind, u=wU, v=wV, w=wHalf, len=wLong, h=wHigh, l=level(p), y=p.y-90.+30.*l; bool ax=wAlong>.5; int s=int(wSeed); vec3 a=abs(n); bool top_=n.y>.7, under=n.y<-.7; float e=w-abs(v), en=min(u,len-u); Look m=steel(vec3(.15,.155,.17));
  if(k>7.5){                                                             // ---- the shaft
    float r=length(p.xz), t=atan(p.z,p.x), q=every(p.y,30.); if(r<1.4){ m.color=vec3(.22,.23,.25); float c=every(p.y-5.,7.5); m.shine=ICE*mark(abs(abs(c)-.66),.05,px)*2.6*step(r,1.2)+ICE*mark(max(abs(every(t*1.9098593,1.))*.52-.05,abs(abs(c)-2.2)-1.1),.02,px)*1.6*step(r,1.1); return m; }
    if(top_&&q>-.02&&q<.05){ m.color=vec3(.03); m.gloss=.5; vec2 g=abs(vec2(every(p.x,.12),every(p.z,.12))); m.color+=vec3(.05)*mark(min(g.x,g.y),.010,px); m.shine=ICE*mark(min(abs(r-2.72),r>2.5?abs(p.x-1.06):9.),.02,px)*1.1; return m; }
    if(q>-.4&&q<1.2&&r<4.5&&p.x>.8){ m.color=vec3(.40,.41,.43); m.sheen=.5; if(q<0.) m.color=vec3(.14); return m; }
    if(p.z<-4.6&&abs(p.x-.2)<.32){ m.color=vec3(.42,.36,.16); return m; }
    vec2 z=plates(vec2(t*5.2,p.y),vec2(2.722,3.),px,311); m.color=vec3(.17,.175,.195)*(1.+.35*z.x)*(1.-.6*z.y); m.shine=ICE*mark(abs(abs(every(p.y-3.5,6.))-.40),.035,px)*2.2*step(r,5.4);
    if(p.x>4.2&&abs(p.z)<2.9&&q>2.4&&q<5.){ float f=figure(vec2(p.z,q-4.35)/.9,int(l)); m.color=mix(m.color,vec3(.75,.77,.78),mark(f*.9,.055,px)); m.shine*=.3; } return m; }
  if(k==6.){                                                             // ---- the hall of the pipes
    if(abs(p.z)<1.05&&y<1.2&&y>-.7){ m.color=top_?vec3(.06):vec3(.36,.37,.39); if(top_&&y<.1){ vec2 g=abs(vec2(every(p.x,.14),every(p.z,.14))); m.color=vec3(.025)+vec3(.08)*mark(min(g.x,g.y),.012,px); m.shine=AMBER*mark(abs(abs(p.z)-.84),.018,px)*step(.5,fract(p.x*1.5))*.9; } return m; }
    float ez=9.-abs(p.z); vec2 q=a.x>.6?p.zy:p.xy; vec2 z=plates(q,vec2(2.6,2.75),px,321); m.color=vec3(.15,.155,.17)*(1.+.35*z.x)*(1.-.55*z.y); if(abs(p.z+4.4)<.75&&abs(y-4.6)<.75) m.color=vec3(.24,.25,.265); else if(abs(p.z-4.9)<1.&&abs(y+3.4)<1.) m.color=vec3(.20,.12,.075); else if(ez<2.8&&ez>.55) m.color=vec3(.21,.22,.24)*(1.-.4*mark(abs(every(y-2.,4.)),.02,px));
    float i=floor(p.x/5.2-.35); if(ez<.6) m.shine=mix(ICE,AMBER,step(.7,dLuck(int(i),int(floor(y/5.5)),322)))*mark(max(abs(every(p.x-22.6,5.2)-1.)-.07,abs(every(y+4.75,5.5))-1.2),.02,px)*2.; return m; }
  if(k==2.){                                                             // ---- a low way for pipes
    if(top_&&y<.05){ vec2 g=abs(vec2(every(u,.05),every(v,.25))); float bar=mix(max(mark(g.x,.008,px),mark(g.y,.012,px)),.35,smoothstep(.01,.05,px)); m.color=vec3(.02)+vec3(.12)*bar; m.gloss=.15; m.shine=AMBER*.05*(1.-bar)*step(abs(v),.7); return m; }
    if(under&&y>h-.3){ m.color=vec3(.11); return m; } bool pipes=v>0.&&e<.40&&e>.04; float i=floor(u/2.5); m.color=vec3(.15,.153,.16)*(.85+.3*dLuck(int(i),s,331)); vec2 z=plates(vec2(ax?p.x:p.z,y),vec2(1.25,1.25),px,332); m.color*=(1.+.3*z.x)*(1.-.5*z.y);
    if(pipes&&y>1.58&&y<1.78) m.color=vec3(.30,.13,.045); else if(pipes&&y>1.8&&y<2.1) m.color=vec3(.27,.28,.29); else if(pipes&&y<.6) m.color=vec3(.24,.21,.09); else if(v<0.&&y>1.8&&e>.02&&e<.25) m.color=vec3(.03);
    if(v<0.&&e<.2&&e>.1&&abs(y-1.05)<.42){ vec2 g=vec2(every(u,7.5),y-1.05)*14., c=floor(g); g=abs(g-c-.5)/14.; float q=dLuck(int(c.x)+int(floor(u/7.5+.5))*40,int(c.y),333); m.color=vec3(.09); if(abs(y-1.18)<.2) m.shine=(q>.9?RED:q>.75?vec3(.3,1.,.4):q>.6?AMBER:ICE)*step(.5,q)*mark(max(g.x,g.y),.020,px)*1.3; }
    float f=every(u-2.5,5.); if(v<0.&&e<.03&&y>1.95) m.shine+=mix(vec3(.9,.95,1.),AMBER,step(.55,dLuck(int(floor((u-2.5)/5.+.5)),s,334)))*mark(max(abs(f)-.34,abs(y-2.16)-.03),.012,px)*2.6; return m; }
  if(k==3.){                                                             // ---- a tunnel for loads
    bool hot=l>6.5; float f=every(u-3.,6.), g=every(u,6.);
    if(top_&&y<.05){ vec2 z=abs(vec2(every(u,3.),every(v,3.))); m.color=vec3(.020,.021,.025); m.gloss=.55*(1.-.5*mark(min(z.x,z.y),.012,px)); m.sharp=200.; float q=mark(abs(abs(v)-w+1.35)-.05,.012,px)*step(.5,fract((u+v)*1.2)); m.color=mix(m.color,vec3(.42,.30,.05),q); return m; }
    if(abs(abs(v)-1.3)<.09&&y<.12){ m.color=vec3(.45,.46,.48); m.sheen=.8; return m; } if(l>5.5&&!hot&&abs(p.x-19.5)<.9&&abs(y-4.35)<.9){ m.color=vec3(.12); if(length(vec2(p.x-19.5,y-4.35))<.7){ float q=every(p.z-3.,6.), r=.5+.5*sin(p.z*.7-dSize.z*6.); m.shine=vec3(.25,1.,.45)*(mark(abs(abs(q)-1.6),.10,px)+.8*mark(abs(every(q,.5)),.05,px)*step(1.7,abs(q)))*(.5+1.6*r*r); } return m; }
    if(abs(v)<w-1.15&&y>.15&&y<h-.4){ m.color=vec3(.21,.215,.205)*(.7+.6*dLuck(int(floor(p.x*.3)),int(floor(p.z*.3)),341)); m.sheen=.2; return m; }
    vec2 z=plates(vec2(u,y),vec2(3.,1.6),px,342); m.color=vec3(.165,.17,.185)*(1.+.35*z.x)*(1.-.55*z.y); if(abs(f)<.36){ m.color=vec3(.20,.205,.22); if(abs(f)<.13&&y>.5){ m.shine=(hot?vec3(1.,.55,.25):vec3(.90,.95,1.))*mark(abs(f)-.045,.012,px)*step(.10,abs(every(y,1.3)))*2.4; } return m; }
    if(under&&y>h-.4) m.shine=(hot?vec3(1.,.72,.45):vec3(.93,.97,1.))*mark(max(abs(v)-.34,abs(g)-1.45),.02,px)*2.; if(e<.6&&y>3.4&&y<4.5) m.color=y<4.?vec3(.23,.15,.09):vec3(.25,.26,.27);
    if(e<.2&&abs(y-1.9)<1.1&&abs(g)<1.9){ m.color*=.85; m.color*=1.-.6*mark(max(abs(every(y,.18))-.03,abs(g)-1.6),.01,px); float c=max(abs(g+1.2)-.35,abs(y-2.3)-.45); if(c<0.&&dLuck(int(floor(u/6.+.5)),s,343)>.4){ float q=figure(vec2((v>0.?-1.:1.)*(ax?1.:-1.)*(g+1.2),y-2.3)/.7,int(l)); m.color=mix(m.color,vec3(.60,.61,.62),mark(q*.7,.045,px)); } }
    return m; }
  // ---- corridors and rooms of panels
  bool wide=k==1., room_=k==5.; if(top_&&y<.05){ m.color=vec3(.010,.011,.013); m.gloss=k==4.?.28:.75; m.sheen=.3; m.sharp=300.; if(k==4.) m.color=vec3(.030)*(1.+.8*worn(p.xz,px,351)); if(wide&&abs(v)>1.2){ m.color=vec3(.055,.06,.075); m.gloss=.05; m.shine=RED*.22*mark(abs(abs(v)-1.31),.012,px); } if(room_){ vec2 z=abs(vec2(every(p.x,2.4),every(p.z,2.4))); m.gloss*=1.-.5*mark(min(z.x,z.y),.008,px); } return m; }
  if(wide&&abs(abs(v)-1.22)<.07&&y<.09){ m.color=vec3(.34,.35,.38); return m; }
  if(y>h-.45&&(under||y>h-.17)){ m.color=wide?vec3(.055,.06,.075):vec3(.07); m.gloss=.05; float on=wide?mark(max(abs(v)-.7,abs(every(u,3.))-.07),.02,px)*step(y,h-.1):room_?mark(max(abs(every(p.x-1.2,3.6))-.75,abs(every(p.z-1.2,3.6))-.10),.02,px):mark(abs(every(u-.2,1.6)),.20,px)*step(h-.1,y); if(k==4.) on*=alive(floor((u-.2)/1.6+.5),s+500,4.); m.shine=vec3(.93,.97,1.)*step(n.y,-.7)*on*2.; return m; }
  if(e<.62&&(e<=en||wide)) { if(e<.45&&!(wide&&e>.19)){ float o=room_?.6:0.; m=slabLook(u+o,y,e,s*2+(v>0.?1:0),k,px); if(k==4.&&e>.2) m.color=vec3(.10); return m; } m.color=wide?vec3(.12,.125,.155):vec3(.13); return m; }
  if(en<.45){ m=slabLook(v+(room_?9.6:9.),y,en,s*2+7,k,px); if(l>2.5&&l<3.5&&!room_&&u>2.&&en<.2&&abs(v)<.55&&abs(y-2.6)<.4){ } return m; }
  // What stands in the rooms: desks with lamps, cases, a table.
  m.color=vec3(.13,.135,.148); vec2 q=n.y>.3?p.xz:a.x>.6?p.zy:p.xy; if(room_&&(l==3.||l==4.||l==7.)&&y>.62&&y<1.3){ m.color=vec3(.05); vec2 g=q*13., c=floor(g); g=abs(g-c-.5)/13.; float b=dLuck(int(floor(c.x/7.)),int(floor(c.y/4.)),352), t=dLuck(int(c.x),int(c.y),353); if(n.y>.3||n.z*n.z>.6) m.shine=(t>.92?RED:t>.82?AMBER:b>.6?vec3(.3,.9,.5):ICE)*step(.55,t)*step(.35,b)*mark(max(g.x,g.y),.022,px)*1.1; return m; }
  if(l==1.&&room_){ m.color=vec3(.012); m.gloss=1.; m.shine=ICE*mark(abs(length(p.xz-vec2(32.,0.))-1.44),.012,px)*step(.8,y)*1.2; return m; }
  m.color=vec3(.20,.205,.19)*(.7+.6*dLuck(int(floor(p.x*.31)),int(floor(p.z*.31)),354))*(1.-.4*mark(abs(every(y,.4)),.008,px)); m.sheen=.18; if(k==4.) m.color*=.6; return m; }
// Light of the lamps on a wall. s: whether shadows are asked for.
vec3 lightAt(vec3 p,vec3 n,bool sh){
  if(gTurn<1){ gWay=vec4(wKind,wU,wV,wHalf); gWay2=vec4(wLong,wHigh,wAlong,wSeed); }      // the shadows ask the field for other places before the second time
  float k=gWay.x, u=gWay.y, v=gWay.z, w=gWay.w, len=gWay2.x, h=gWay2.y, l=level(p), y=p.y-90.+30.*l; bool ax=gWay2.z>.5; int s=int(gWay2.w); float a=sh?open(p,n):.8; vec3 q=p+n*(.03+gNear); vec3 U=ax?vec3(1.,0.,0.):vec3(0.,0.,1.), V=ax?vec3(0.,0.,1.):vec3(1.,0.,0.);
  gLit=vec3(0.); gTo=vec3(0.,1.,0.);
  if(k>8.5) return COOL*.3*a;
  // The lamp that counts, z from here and g metres off, and what stands before it: one ray for all kinds, so that the walls stand here once.
  bool tube=k>7.5, hall_=k==6., wide=k==1.; float t=every(p.y,30.), step_=wide?3.:1.6; vec3 c0=vec3(1.2+3.6*floor((p.x-1.2)/3.6+.5),p.y+h-.1-y,1.2+3.6*floor((p.z-1.2)/3.6+.5)), at=tube?vec3(3.2,p.y-t+3.3,0.):hall_?vec3(33.+13.*clamp(floor((p.x-26.5)/13.),-1.,0.)+6.5,p.y-y+6.6,0.):mix(p,c0,.6)+vec3(0.,(h-.1-y)*.4,0.);
  vec3 z=k==2.?-U*(every(u-2.5,5.))+vec3(0.,2.1-y,0.)-V*(w-.1+v):k==3.?-U*every(u,6.)+vec3(0.,h-.4-y,0.)-V*(v*.75):tube||hall_||k==5.?at-p:-U*every(u-(wide?0.:.2),step_)+vec3(0.,h-y,0.)-V*(v*.6);
  float g=length(z); z/=max(g,.05); float o=1.; if(sh&&(!tube||(p.x>1.&&t>-.1&&t<3.6))) o=shade(q,z,max(k==2.?g-.25:k==3.?g-.4:k==5.||tube||hall_?g-.3:min(g-.35,2.4),.05),k==3.||k==0.||k==1.||k==4.||k==5.?5.:6.);
  if(k>7.5){ float r=length(p.xz), c=every(p.y-3.5,6.); vec3 in_=vec3(-p.x,0.,-p.z)/max(r,.2), L=ICE*a*(.09+.04*n.y); float x=every(p.y-5.,7.5); vec3 z1=vec3(in_.x*(r-1.),-x,in_.z*(r-1.)); float g1=length(z1)+.05; z1/=g1; gTo=z1; gLit=ICE*.8/(1.+g1*g1*.12); L+=ICE*a*.95*max(dot(n,z1)*.8+.2,0.)/(1.+g1*g1*.13);
    L+=ICE*a*.55*exp(-abs(abs(c)-.4)*1.6)*smoothstep(3.6,5.,r)*(.5+.5*abs(n.y)); if(p.x>1.&&t>-.1&&t<3.6) L+=o*lampAt(p,n,at,vec3(.95,.97,1.)*.8,5.,false,6.); return L; }
  if(k==6.){ vec3 L=ICE*a*a*(.07+.03*n.y); L+=o*lampAt(p,n,at,vec3(.85,.93,1.)*1.7,55.,false,6.); L+=lampAt(p,n,vec3(33.,p.y-y-10.,p.z*.4),AMBER*1.1,30.,false,6.); L+=ICE*a*.35*smoothstep(6.5,9.,abs(p.z))/(1.+sq(every(y+4.75,5.5))); return L; }
  if(k==2.){ float i=floor((u-2.5)/5.+.5), f=u-2.5-5.*i; vec3 tone=mix(vec3(.85,.93,1.),AMBER,step(.55,dLuck(int(i),s,334))); gTo=z; gLit=tone*.7/(1.+g*g*.4); return COOL*a*.055+tone*a*(.10/(1.+f*f*.35)+.95*max(dot(n,z)*.85+.15,0.)*o/(.6+g*g*.55)); }
  if(k==3.){ vec3 tone=l>6.5?vec3(1.,.66,.40):vec3(.84,.92,1.); float f=every(u-3.,6.); gTo=z; gLit=tone*.8; vec3 L=tone*a*(.085+.03*n.y)+tone*1.05*max(dot(n,z),0.)*o*8./(g*g+8.); float e=w-abs(v); vec3 b=-U*f+V*(sign(v)*(e-.4)); float c=length(b)+.05; L+=tone*a*.45*max(.35+.65*dot(n,b/c),0.)/(.6+c*c*.6);
    if(l>5.5&&l<6.5&&p.x>13.){ vec3 j=vec3(19.5,p.y-y+4.35,p.z)-p; float r=length(j)+.05; L+=vec3(.25,1.,.45)*.45*a*max(dot(n,j/r)*.7+.3,0.)/(.5+r*r*.22)*(.7+.3*sin(p.z*.7-dSize.z*6.)); } return L; }
  if(k==5.){ float dim=l==5.?.35:1.; vec3 L=COOL*a*(.14+.05*n.y)*dim; return L+o*lampAt(p,n,at,COOL*.85*dim,6.,false,5.); }
  vec3 tone=wide?vec3(.78,.86,1.):COOL; float on=k==4.?.18+.8*alive(floor((u-.2)/1.6+.5),s+500,4.):1.; gTo=z; gLit=tone*.9*on;
  vec3 L=tone*a*(k==4.?.060:.12)*(1.+.4*n.y)+tone*.62*on*max(dot(n,z),0.)*o*3./(g*.55+2.2)*(wide?.8:1.);
  for(int i=0;i<2;i++){ float c=i==0?1.:-1., f=every(u-.6,4.8), t=floor((u-.6)/4.8+.5)*4., e=w-c*v, m=y-clamp(y,.7,h-.6); vec3 b=-U*f-vec3(0.,m,0.)+V*(c*e); float r=dot(b,b); L+=tone*.52*a*max(.25+.75*dot(n,b)/sqrt(max(r,.01)),0.)/(.7+r*.55)*alive(t,s*2+(c>0.?1:0),k); }      // the panels of light in the walls
  return L; }
vec4 air(vec3 e){ float k=sortOf(e); return k>7.5&&k<8.5?vec4(ICE*.045,130.):k==6.?vec4(vec3(.05,.065,.08),120.):k==4.?vec4(vec3(.035,.036,.036),60.):k==2.?vec4(vec3(.045,.042,.036),70.):vec4(COOL*.06,260.); }
)";
} // namespace genesis::world
