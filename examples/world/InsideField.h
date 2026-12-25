#pragma once
// The rooms under the crust of an icy moon: the crack a geyser comes out of or a bored shaft, the lower side of the ice, the bed of the ocean.
// One text for the processor and the card: GENESIS_BOTH() compiles it as C++ for the camera and keeps it as GLSL ES 3.00 for the
// shader, so nobody swims through a wall that is drawn. Rules of the text: floats end in f, no swizzles, no #, no out parameters.
//
// Metres. x along the crack, y up, z across it. The ground is flat here: over a kilometre a moon as small as Enceladus sags by 2 m.
// iCave: height of the water in the way down, of the lower side of the ice, half the width of the way (below zero: no crack but a round
// bored shaft, and a bed without springs), height of the surface.
// Room 0 counts y from the surface of the ice, room 1 from the bed, room 2 from the lower side of a thick crust: floats hold a millimetre in each.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace genesis::world::inside {
using uint=std::uint32_t;
struct vec3 { float x=0, y=0, z=0; vec3()=default; explicit vec3(float a) : x(a), y(a), z(a) {} vec3(float a, float b, float c) : x(a), y(b), z(c) {} };
struct vec4 { float x=0, y=0, z=0, w=0; };
inline vec3 operator+(vec3 a, vec3 b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline vec3 operator-(vec3 a, vec3 b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline vec3 operator*(vec3 a, float k) { return {a.x*k,a.y*k,a.z*k}; }
inline float floor(float x) { return std::floor(x); }
inline float abs(float x) { return std::fabs(x); }
inline float exp(float x) { return std::exp(x); }
inline float sin(float x) { return std::sin(x); }
inline float sqrt(float x) { return std::sqrt(x); }
inline float min(float a, float b) { return std::min(a,b); }
inline float max(float a, float b) { return std::max(a,b); }
inline float mix(float a, float b, float t) { return a+(b-a)*t; }
inline float clamp(float x, float a, float b) { return std::max(a,std::min(b,x)); }
inline float smoothstep(float a, float b, float x) { const float t=clamp((x-a)/(b-a),0,1); return t*t*(3-2*t); }

struct Given { vec4 iCave; };
#define GENESIS_BOTH(TYPE,TEXT,...) struct TYPE : Given { __VA_ARGS__ }; inline constexpr const char* TEXT=#__VA_ARGS__;

// The noise alone is written twice, number for number the same: here by one, for the card by four at a time. Direct3D writes every call out
// in full, and noise is asked for in some two hundred places.
struct Noise : Given {
    float luck(int x, int y, int z) { uint h=(uint(x)*0x8da6b343u)^(uint(y)*0xd8163841u)^(uint(z)*0xcb1ab31fu); h^=h>>13; h*=0x5bd1e995u; h^=h>>15; h*=0x2c1b3c6du; h^=h>>12; return float(h>>8)*5.9604645e-8f; }
    float ease(float t) { return t*t*t*(t*(t*6.f-15.f)+10.f); }
    // Soft noise, 0..1.
    float flat2(float x, float z, int s) {
        float i=floor(x); float k=floor(z); float u=ease(x-i); float v=ease(z-k); int a=int(i); int b=int(k);
        return mix(mix(luck(a,s,b),luck(a+1,s,b),u),mix(luck(a,s,b+1),luck(a+1,s,b+1),u),v);
    }
    float soft(vec3 p) {
        float i=floor(p.x); float j=floor(p.y); float k=floor(p.z); float u=ease(p.x-i); float v=ease(p.y-j); float w=ease(p.z-k); int a=int(i); int b=int(j); int c=int(k);
        return mix(mix(mix(luck(a,b,c),luck(a+1,b,c),u),mix(luck(a,b+1,c),luck(a+1,b+1,c),u),v),mix(mix(luck(a,b,c+1),luck(a+1,b,c+1),u),mix(luck(a,b+1,c+1),luck(a+1,b+1,c+1),u),v),w);
    }
};
inline constexpr const char* kNoiseGlsl=R"(
vec4 luck4(uvec4 h) { h^=h>>13u; h*=0x5bd1e995u; h^=h>>15u; h*=0x2c1b3c6du; h^=h>>12u; return vec4(h>>8u)*5.9604645e-8; }
float luck(int x, int y, int z) { return luck4(uvec4((uint(x)*0x8da6b343u)^(uint(y)*0xd8163841u)^(uint(z)*0xcb1ab31fu))).x; }
float flat2(float x, float z, int s) { vec2 q=vec2(x,z), i=floor(q), u=q-i; u=u*u*u*(u*(u*6.-15.)+10.); uint a=uint(int(i.x))*0x8da6b343u, b=uint(s)*0xd8163841u, c=uint(int(i.y))*0xcb1ab31fu;
  vec4 h=luck4((a+uvec4(0u,0x8da6b343u,0u,0x8da6b343u))^uvec4(b)^(c+uvec4(0u,0u,0xcb1ab31fu,0xcb1ab31fu))); vec2 m=mix(h.xy,h.zw,u.y); return mix(m.x,m.y,u.x); }
float soft(vec3 p) { vec3 i=floor(p), u=p-i; u=u*u*u*(u*(u*6.-15.)+10.); uint b=uint(int(i.y))*0xd8163841u, c=uint(int(i.z))*0xcb1ab31fu;
  uvec4 h=(uint(int(i.x))*0x8da6b343u+uvec4(0u,0x8da6b343u,0u,0x8da6b343u))^uvec4(b,b,b+0xd8163841u,b+0xd8163841u); vec4 m=mix(luck4(h^uvec4(c)),luck4(h^uvec4(c+0xcb1ab31fu)),u.z); vec2 n=mix(m.xy,m.zw,u.y); return mix(n.x,n.y,u.x); }
)";

#define GENESIS_ROOM(TYPE,TEXT,...) struct TYPE : Noise { __VA_ARGS__ }; inline constexpr const char* TEXT=#__VA_ARGS__;
GENESIS_ROOM(Field,kFieldGlsl,
    // ----- the crack, or the shaft
    bool bored() { return iCave.z<0.f; }
    float midst(float x, float y) { return bored()?0.f: (flat2(x/43.f,y/1400.f,3)-.5f)*13.f+(flat2(x/12.f,y/2100.f,4)-.5f)*2.6f; }
    float halfWide(float y) { y=y-iCave.w; float up=smoothstep(-150.f,4.f,y); float low=smoothstep(iCave.y-iCave.w+90.f,iCave.y-iCave.w,y); return iCave.z+3.f*up*up+2.2f*low*low; }
    // Melted by a probe: round, with the rings of its uneven way. A real one is half a metre wide and freezes again behind the probe.
    float shaft(vec3 p) {
        float up=smoothstep(-14.f,3.f,p.y-iCave.w); float low=smoothstep(iCave.y+40.f,iCave.y,p.y); float ring=(soft(vec3(5.f,p.y*1.3f,9.f))-.5f)*.22f+(soft(vec3(p.x*.8f,p.y*.31f,p.z*.8f))-.5f)*.55f+(soft(vec3(p.x*2.3f,p.y*.6f,p.z*2.3f))-.5f)*.16f;
        return -iCave.z+1.5f*up*up+3.f*low*low+ring-sqrt(p.x*p.x+p.z*p.z);
    }
    float walls(vec3 p) {
        if (bored()) return shaft(p);
        float side=p.z-midst(p.x,p.y); float s=side>0.f?31.f:0.f;
        float rough=(soft(vec3(p.x/6.5f+s,p.y/9.f,s))-.5f)*1.5f+(soft(vec3(p.x/1.7f,p.y/2.3f+s,p.z/1.7f))-.5f)*.5f;
        return halfWide(p.y)+rough-abs(side);
    }
    // Blocks of ice wedged between the walls. The way down at x=0 is left free.
    float wedged(vec3 p) {
        if (bored()) return 9.f;
        float cx=p.x/15.f; float cy=p.y/13.f; float i=floor(cx); float j=floor(cy); float fx=(cx-i)*15.f; float fy=(cy-j)*13.f;
        float edge=max(min(min(fx,15.f-fx),min(fy,13.f-fy)),.35f);
        float l=luck(int(i),int(j),71); float x0=i*15.f+7.5f+(luck(int(i),int(j),72)-.5f)*6.f;
        if (l<.52f || abs(x0)<7.f) return edge+1.f;
        float r=.9f+1.6f*luck(int(i),int(j),73); float y0=j*13.f+6.5f+(luck(int(i),int(j),74)-.5f)*5.f;
        float tilt=(l-.76f)*3.f; float qx=p.x-x0; float qy=p.y-y0; float ax=qx+tilt*qy; float ay=qy-tilt*qx; float az=p.z-midst(p.x,p.y)-(l-.76f)*3.f;
        float box=max(max(abs(ax)*.8f,abs(ay)),abs(az)*.85f); float ball=sqrt(ax*ax*.64f+ay*ay+az*az*.72f);
        return min((mix(box,ball,.45f)-r+(soft(p*1.1f)-.5f)*.7f)*.75f,edge+1.f);
    }
    // ----- the lower side of the ice
    float roof(float x, float z) {
        float m=z-midst(x,iCave.y); if (bored()) m=sqrt(x*x+z*z); float a=abs(flat2(x/17.f,z/17.f,12)*2.f-1.f);
        return iCave.y+24.f*exp(-m*m/520.f)+(flat2(x/61.f,z/61.f,11)-.5f)*17.f+(1.f-a)*3.2f-2.f+(flat2(x/4.3f,z/4.3f,13)-.5f)*1.7f+(flat2(x/1.6f,z/1.6f,14)-.5f)*.6f;
    }
    // Hanging pipes of ice, as grow under sea ice of the Earth where brine drains out of it.
    float hanging(vec3 p, float top) {
        float cx=p.x/4.6f; float cz=p.z/4.6f; float i=floor(cx); float k=floor(cz); float fx=(cx-i)*4.6f; float fz=(cz-k)*4.6f;
        float edge=max(min(min(fx,4.6f-fx),min(fz,4.6f-fz)),.3f); float herd=flat2(p.x/27.f,p.z/27.f,15); float l=luck(int(i),15,int(k));
        if (l>herd*1.25f-.25f) return edge+.8f;
        if (bored() && (i+.5f)*(i+.5f)+(k+.5f)*(k+.5f)<3.4f) return edge+.8f;
        float q=luck(int(i),16,int(k)); float tall=.8f+(3.f*q+9.f*q*q*q)*herd*1.5f; float t=clamp((top-p.y)/tall,-.2f,1.f); float wide=(.13f+.062f*tall)*(1.f-.86f*max(t,0.f));
        float bend=.16f*sin(p.y*1.7f+l*40.f); float dx=fx-2.3f-(luck(int(i),17,int(k))-.5f)*1.8f-bend; float dz=fz-2.3f-(luck(int(i),18,int(k))-.5f)*1.8f+bend*.7f; float below=max(top-tall-p.y,0.f);
        float d=sqrt(dx*dx+dz*dz+below*below)-wide*(1.f+.35f*(soft(p*4.f)-.5f));
        return min(d*.8f,edge+.8f);
    }
    // ----- the bed: a porous rocky core, clay in the hollows, mounds of what hot water has left
    // Of a bed without springs: an old step in the rock, 13 m high, blocks along it, silt in the hollows.
    float stepOff(float x, float z) { return x*.82f+z*.57f-6.f+(flat2(x/31.f,z/31.f,41)-.5f)*20.f; }
    // Rock in broken blocks, metres over the ground they stand in; silt has filled what lies low between them.
    float rockAt(float x, float z) {
        float s=0.f; if (bored()) { s=stepOff(x,z)-3.f; s=.42f*exp(-s*s/130.f)-.05f; } else s=.10f*exp(-(x*x+z*z)/900.f);
        float stony=smoothstep(.36f,.62f,flat2(x/38.f,z/38.f,24)+s); if (stony<=0.f) return 0.f;      // silt alone
        float u=flat2(x/23.f,z/23.f,22)*2.f-1.f; float v=flat2(x/7.3f,z/7.3f,23)*2.f-1.f; float a=1.f-sqrt(u*u+.03f); float b=1.f-sqrt(v*v+.03f);
        float bx=x/3.4f+flat2(x/6.f,z/6.f,27)*1.5f; float bz=z/3.1f+flat2(x/6.f,z/6.f,28)*1.5f; float block=luck(int(floor(bx)),29,int(floor(bz))); float ex=abs(bx-floor(bx)-.5f); float ez=abs(bz-floor(bz)-.5f);
        float cx=x/1.07f+flat2(x/2.f,z/2.f,42); float cz=z/.93f+flat2(x/2.f,z/2.f,43); float chip=luck(int(floor(cx)),44,int(floor(cz))); float fx=abs(cx-floor(cx)-.5f); float fz=abs(cz-floor(cz)-.5f);
        return stony*(a*a*4.2f+b*b*1.5f+block*smoothstep(.5f,.27f,max(ex,ez))*1.4f+chip*smoothstep(.5f,.24f,max(fx,fz))*.20f+(flat2(x/1.9f,z/1.9f,25)-.5f)*.35f);
    }
    float siltAt(float x, float z) { return 1.05f+(flat2(x/14.f,z/14.f,45)-.5f)*1.5f+(flat2(x/5.f,z/5.f,26)-.5f)*.35f+(flat2(x/1.3f,z/1.3f,46)-.5f)*.06f; }
    // What the rock and the silt lie on.
    float under(float x, float z) {
        float r2=x*x+z*z; float middle=9.f*exp(-r2/760.f); if (bored()) middle=13.f*smoothstep(-10.f,12.f,stepOff(x,z))-5.f;
        return (flat2(x/85.f,z/85.f,21)-.5f)*22.f*smoothstep(100.f,3600.f,r2)+middle;
    }
    float bedAt(float x, float z) {
        float rock=rockAt(x,z); float silt=siltAt(x,z); float h=max(.4f-abs(rock-silt),0.f);
        return under(x,z)+max(rock,silt)+h*h*.625f;
    }
    // Loose stones, most at the foot of the blocks. up: metres over the bed.
    float stones(vec3 p, float up, float cell, int s) {
        float cx=p.x/cell; float cz=p.z/cell; float i=floor(cx); float k=floor(cz); float l=luck(int(i),s,int(k)); float r=cell*(.07f+.27f*l*l*l); float herd=flat2(p.x/3.7f,p.z/3.7f,s+1);
        float dx=(cx-i-.5f)*cell-(luck(int(i),s+2,int(k))-.5f)*cell*.36f; float dz=(cz-k-.5f)*cell-(luck(int(i),s+3,int(k))-.5f)*cell*.36f;
        if (luck(int(i),s+4,int(k))>herd*1.7f-.25f) return max(up,cell*.2f);
        float t=luck(int(i),s+5,int(k))*6.28f; float c=sin(t); float q=sin(t+1.5708f); float w=luck(int(i),s+6,int(k)); float lean=(w-.5f)*1.1f; float ax=(dx*q+dz*c)*(.62f+.4f*w); float az=(dz*q-dx*c)*(1.25f-.3f*w)+(up-r*.2f)*lean; float ay=(up-r*(.05f+.3f*l))*(1.15f+.6f*w)+ax*lean*.6f;
        float ball=sqrt(ax*ax+az*az+ay*ay); float box=max(max(abs(ax)*.9f+abs(az)*.45f,abs(az)*.95f+ay*.35f),abs(ay)+ax*.3f)*1.15f;      // broken, no two alike
        return mix(ball,box,.55f)-r*(1.f+.5f*(soft(vec3(p.x*2.3f/cell,up*2.3f/cell+l*9.f,p.z*2.3f/cell))-.5f));
    }
    // One chimney stands in a cell of 8 m, or none: x, z, foot, height; 0 for none.
    float pipeTall(int i, int k) { if (bored()) return 0.f; float x=float(i)*8.f+4.f; float z=float(k)*8.f+4.f; float r2=x*x+z*z; float near=exp(-r2/520.f); return luck(i,31,k)<.18f+.75f*near?1.6f+4.5f*luck(i,32,k)+15.f*near*luck(i,33,k):0.f; }
    float pipeX(int i, int k) { return float(i)*8.f+4.f+(luck(i,34,k)-.5f)*2.4f; }
    float pipeZ(int i, int k) { return float(k)*8.f+4.f+(luck(i,35,k)-.5f)*2.4f; }
    float pipes(vec3 p) {
        if (bored()) return 9.f;
        float i=floor(p.x/8.f); float k=floor(p.z/8.f); int a=int(i); int b=int(k); float fx=p.x-i*8.f; float fz=p.z-k*8.f; float edge=max(min(min(fx,8.f-fx),min(fz,8.f-fz)),.4f);
        if (p.x*p.x+p.z*p.z>4900.f) return edge+2.f;
        float tall=pipeTall(a,b); if (tall<=0.f) return edge+1.f;
        float x0=pipeX(a,b); float z0=pipeZ(a,b); float up=p.y-bedAt(x0,z0); float t=clamp(up/tall,0.f,1.f); float s=luck(a,36,b)*50.f;
        float dx=p.x-x0-.5f*sin(up*.33f+s)*t; float dz=p.z-z0-.5f*sin(up*.27f+s*1.7f)*t; float over=max(up-tall,0.f);
        float wide=(.34f+.085f*tall)*(1.f-.80f*t)+.30f*smoothstep(.25f,0.f,t)*(.4f+.10f*tall);
        float ledge=soft(vec3(s,up*.9f,dx*.35f))*soft(vec3(p.x*.8f,up*1.9f+s,p.z*.8f)); float knots=(soft(vec3(p.x*1.5f,up*.55f,p.z*1.5f))-.5f)*.75f+(soft(vec3(p.x*4.f,up*2.2f,p.z*4.f))-.5f)*.24f;
        return min((sqrt(dx*dx+dz*dz+over*over)-wide*(1.f+knots)-ledge*.5f*(1.f-t*.7f))*.55f,edge+1.f);
    }
    // ----- metres to the nearest wall, less rather than more; below zero inside it
    float roomTop(vec3 p) {
        float d=-1e3f; if (p.y>iCave.y-30.f) { d=walls(p); if (d>.0f) d=min(d,wedged(p)); d=d*.8f; }
        if (p.y<iCave.y+45.f) { float top=roof(p.x,p.z); float u=(top-p.y)*.62f; if (u<9.f && u>-.5f) u=min(u,hanging(p,top)); d=max(d,u); }
        return d;
    }
    // Blocks are steep: a third of the height is a safe step near them, far over them more.
    float roomBed(vec3 p) {
        float high=p.y-under(p.x,p.z)-7.8f; float d=high*.62f;      // no block is higher: over them there is nothing to look at closely
        if (high<=1.5f) {
            float up=p.y-bedAt(p.x,p.z); d=max(up*.36f,(up-7.8f)*.62f);
            if (up<.7f && up>-.2f) d=min(d,min(stones(p,up,.83f,50),stones(p,up,.29f,60))*.5f);
        }
        return p.y<45.f && p.y>-12.f?min(d,pipes(p)):d;
    }
)
} // namespace genesis::world::inside
