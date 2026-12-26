#pragma once
// The ground of the bodies: a tree of tiles over six faces of a cube. Workers of the page compute the sheets, see Worker.cpp.
#include "Maria.h"
#include "Air.h"
#include "Forest.h"
#include "Fresh.h"
#include "Ice.h"
#include "Mud.h"
#include "Layer.h"
#include "../planet/Murk.h"
#include "../planet/Turbid.h"
#include "Macro.h"
#include "Shade.h"
#include "Sheet.h"
#include "Snow.h"
#include "Prints.h"
#include "Space.h"
#include "engine/render/Renderer3D.h"
#include "engine/render/Shaders.h"
#include <array>
#include <cstring>
#include <memory>
#include <set>
#include <tuple>
#include <unordered_map>

namespace genesis::world {
namespace gfx=aiverse::gfx;
using aiverse::render::float3; using aiverse::render::mat4;

class Ground {
    struct Uniforms {
        float turn[3][4], offset[4], centre[4], across[4], along[4], misc[4], clip[16], place[4], season[4], cliff[4], beds[4];        // season: 0 none, 1 with the height, 2 frost at any height; metres of the snow line, of a unit, of its depth
        // place: the eye on a lattice of 64 m, for grains of ice, and seconds for the waves of lakes; cliff: on one of 4096 m, for the beds of steep rock, and its height over the radius; beds: z: how much of a bog the tile is, in a picture from above the water (Fresh.h); x: how far the rock lies in beds that are seen in a wall
    };
    static constexpr const char* block=
        "layout(std140) uniform U0 { vec4 g_turn[3]; vec4 g_offset; vec4 g_centre; vec4 g_across; vec4 g_along; vec4 g_misc; mat4 g_clip; vec4 g_place; vec4 g_season; vec4 g_cliff; vec4 g_beds; };\n"
        "layout(location=0) in vec3 a_pos;\nlayout(location=1) in vec3 a_way;\n"
        // The parent's mesh turns into this one while the eye comes closer, so no ridge ever jumps.
        "float lifted;\n"
        // The upright of a folded body does not follow from the place: 24 bits, packUp() of Sheet.h.
        "vec3 upright(float q) { float w=floor(q/4096.0); vec2 e=vec2(w,q-w*4096.0)/4095.0*2.0-1.0; vec3 d=vec3(e.x,1.0-abs(e.x)-abs(e.y),e.y); float t=max(-d.y,0.0); d.x+=d.x<0.0?t:-t; d.z+=d.z<0.0?t:-t; return normalize(d); }\n"
        // The bed of a sea that is knee-deep all over lies half a metre under it. place() draws far things together, corner by corner, and a wide triangle of a coarse tile comes out nearer between
        // its corners than it is: seen from above it hid the water, a pale strip without sea before the giant waves of Miller. Nothing of that body stands before its bed, so from up there the bed goes farther back.
        "vec3 place(vec3 s);\nvoid sink(vec3 s,mat4 clip) { if(g_turn[2].w<0.0) { vec4 b=clip*vec4(place(s*(1.0+0.6*smoothstep(15.0,90.0,g_cliff.w))),1.0); gl_Position.z=b.z/b.w*gl_Position.w; } }\n"
        "vec3 knot(out vec3 up) {\n"
        "    bool folded=g_turn[1].w>1.5;\n"
        "    up=folded?upright(a_way.y):normalize(g_centre.xyz+a_pos);\n"
        "    mat3 m=mat3(g_turn[0].xyz,g_turn[1].xyz,g_turn[2].xyz);\n"
        "    float far=length(g_offset.xyz+m*a_pos),k=smoothstep(g_along.w*0.72,g_along.w*0.97,far);\n"
        // A tile that has just taken its place starts as the ground that was drawn there, whatever that was, and turns into itself in a second. By two more: weld() has said all of it.
        "    float lift=folded?a_way.x*max(k,g_misc.x):a_way.x*k+a_way.z*(g_misc.x>1.5?1.0:g_misc.x);lifted=lift;\n"
        "    if(g_misc.y>1.5)lift=a_way.y;else if(g_misc.y>0.5)lift=max(lift,a_way.y);\n"
        // A wide tile that stands in for the ones still to come is a metre or two out, for its numbers count over thousands of kilometres. Over a sea to the knee (g_turn[2].w below zero) it
        // stood out of the water as a dry bed: it lies lower, and the sheet of the ground still tells the true depth.
        "    if(g_turn[2].w<0.0)lift-=10.0*smoothstep(40.0,700.0,g_turn[0].w);\n"
        "    vec3 s=g_offset.xyz+m*(a_pos+up*lift);\n"
        "    up=normalize(m*up);\n"
        "    return s;\n}\n";
    /// The axis the normals of a tile hang on, at an upright. On a folded body it is turned with the upright from the tile's middle one, the short way (Worker.cpp).
    static constexpr const char* kAcross=
        "vec3 acrossAt(vec3 up) {\n"
        "    if(g_turn[1].w>1.5){vec3 m=cross(g_across.xyz,g_along.xyz)+up;return normalize(g_across.xyz-m*(dot(g_across.xyz,up)/max(dot(m,up),0.05)));}\n"
        "    return normalize(g_across.xyz-up*dot(g_across.xyz,up));\n}\n";
    /// The words of a shader for one tile a draw, turned into those for a pack of tiles (Pack below): what is a tile's own comes from a list by the number of the
    /// copy, its knots from a picture with a tile in every row, and its three pictures lie one after another in a stack. `first`: the slot of the first of them; the
    /// stack takes it and the knots the next one. The number of the copy goes down as a common varying: a flat one costs Metal a new list of corners for every draw.
    static std::string packed(std::string s, int first) {
        const auto all=[&](const std::string& a, const std::string& b) { for (std::size_t i=0;(i=s.find(a,i))!=std::string::npos;i+=b.size()) s.replace(i,a.size(),b); };
        const std::string stack="tex"+std::to_string(first), knots="tex"+std::to_string(first+1); const bool corners=s.find("layout(location=0) in vec3 a_pos;")!=std::string::npos;
        all("vec4 g_offset; vec4 g_centre; vec4 g_across; vec4 g_along; vec4 g_misc; mat4 g_clip; vec4 g_place; vec4 g_season; vec4 g_cliff; vec4 g_beds; };\n",
            "mat4 g_clip; vec4 g_place; vec4 g_season; vec4 g_cliff; vec4 g_tiles["+std::to_string(kPack*kOwn)+"]; };\n"+(corners ? "out highp float v_tile; int tileAt=0;\n" : "in highp float v_tile;\n#define tileAt int(v_tile+0.5)\n")+
            "#define TILE(k) g_tiles[tileAt*"+std::to_string(kOwn)+"+k]\n#define g_offset TILE(0)\n#define g_centre TILE(1)\n#define g_across TILE(2)\n#define g_along TILE(3)\n#define g_misc TILE(4)\n#define g_beds TILE(6)\n");
        all("g_turn[0].w","TILE(5).x"); all("g_turn[1].w","TILE(5).y"); all("g_turn[2].w","TILE(5).z");
        all("layout(location=0) in vec3 a_pos;\nlayout(location=1) in vec3 a_way;\n","vec3 a_pos,a_way; uniform highp sampler2D "+knots+";\n"
            "void corner() { tileAt=gl_InstanceID; v_tile=float(tileAt); ivec2 at=ivec2(gl_VertexID*2,int(TILE(5).w)); vec4 a=texelFetch("+knots+",at,0); a_pos=a.xyz; a_way=vec3(a.w,texelFetch("+knots+",at+ivec2(1,0),0).xy); }\n");
        if (corners) all("void main() {","void main() { corner();");
        for (int i=0;i<3;++i) {
            const std::string t="tex"+std::to_string(first+i); if (!corners) for (const char* how:{"mediump","highp"}) all(std::string("uniform ")+how+" sampler2D "+t+";",i ? "" : "uniform highp sampler2DArray "+stack+";");
            for (const char* how:{"texture(","textureLod("}) all(how+t+",v_uv",how+stack+",vec3(v_uv,TILE(5).w*3.0+"+std::to_string(i)+".0)");
        }
        return s;
    }
    static std::string vertex() {
        return std::string(AIVERSE_GLSL_FRAME)+block+kPlaceGlsl+(Suns::many ? "#define SUNS_APART\n" : "")+airGlsl(4)+R"(
out vec3 v_pos; out vec3 v_up; out vec2 v_uv; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky; out float v_sea; out vec4 v_season;
uniform sampler2D tex12;
// Snow, withered grass, fallen and yellow leaves at a knot (planet/Season.h). A map of eighty kilometres a cell is smooth enough for the mesh.
vec4 seasonAt(vec3 at,float lift) {
    if(g_season.x<0.5)return vec4(0.0);
    vec3 d=normalize(at); vec4 q=textureLod(tex12,vec2(length(d.xz)<1e-6?0.5:atan(-d.z,d.x)*0.15915494+0.5,clamp(0.5-asin(clamp(d.y,-1.0,1.0))*0.31830989,0.002,0.998)),0.0);
    q.x=g_season.x>1.5?1.0-q.x:clamp((length(at)+lift-g_centre.w-g_season.y-q.x*255.0*g_season.z)/g_season.w+0.5,0.0,1.0); q.y=(q.y*255.0-128.0)/127.0; return q;
}
void main() {
    vec3 up,s=knot(up);
    v_pos=s;v_up=up;v_sea=g_turn[1].w>1.5?-1e6:a_way.y-(g_misc.y<1.5?lifted:0.0);v_season=seasonAt(g_centre.xyz+a_pos,lifted);
    int k=gl_VertexID,m=41;
    ivec2 g=ivec2(k%m,k/m);
    if(k>=m*m) { int e=(k-m*m)/m,i=(k-m*m)%m;g=e==0?ivec2(i,0):e==1?ivec2(40,i):e==2?ivec2(40-i,40):ivec2(0,40-i); }
    v_uv=(vec2(g)*3.0+0.5)/121.0;
    float d=length(s)*g_offset.w,r=length(s*g_offset.w+aEye.xyz),mu=dot(up,aTo.xyz);
    airThrough(normalize(s),d,v_haze,v_left);
#ifdef SUNS
    airUp=up;
#endif
    v_sun=airSunAt(max(r,aSize.x),mu)*0.31830989;
    v_sky=airSky(mu)*0.31830989;
    gl_Position=u_viewProj*vec4(place(s),1.0); sink(s,u_viewProj);
})";
    }
    static std::string head() {
        return std::string(AIVERSE_GLSL_FRAME)+(Suns::many ? "#define SUNS_APART\n" : "")+airGlsl(4)+
            "layout(std140) uniform U0 { vec4 g_turn[3]; vec4 g_offset; vec4 g_centre; vec4 g_across; vec4 g_along; vec4 g_misc; mat4 g_clip; vec4 g_place; vec4 g_season; vec4 g_cliff; vec4 g_beds; };\n"+
            pagedShadowGlsl()+sunsShade("g_offset.w")+kAcross+R"(
in vec3 v_pos; in vec3 v_up; in vec2 v_uv; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; in float v_sea; in vec4 v_season;
layout(location=0) out vec4 o_color;
// Sun on water: the slopes of the waves blur its image, more of them the wider the pixel.
vec3 glint(vec3 n,vec3 v,float rough) {
    vec3 h=normalize(v+aTo.xyz);
    float nh=max(dot(n,h),0.0),a2=rough*rough*rough*rough,d=nh*nh*(a2-1.0)+1.0,nl=max(dot(n,aTo.xyz),0.0),nv=max(dot(n,v),0.03);
    float f=0.02+0.98*pow(1.0-max(dot(h,v),0.0),5.0);
    return v_sun*(f*a2/(d*d*4.0*max(nv,nl)+1e-5)*nl);
}
)";
    }
    /// Noise in space, and rock on steep sides; before `land` and `landFar`.
    static constexpr const char* crag=R"(
// Whatever is wide enough to be seen from above may not repeat: from three kilometres one looks over fifty copies of 64 m at once, and spots of snow stood in rows like print. Its cells are counted
// from the middle of the planet. The lattice of 4096 m keeps the digits, landBlock() says which copy of it this is; no uniform tells it, for the tile's middle and the way to it do, to a metre of 4096.
ivec3 landBlock(mat3 turn) { return ivec3(round((g_centre.xyz-g_offset.xyz*turn*(g_offset.w*g_offset.w)-g_cliff.xyz)/4096.0)); }
#ifndef VOID
float yearHash(ivec3 c) { uvec3 u=uvec3(c); uint h=u.x*0x85EBCA77u; h^=h>>15; h=(h^u.y)*0xC2B2AE3Du; h^=h>>13; h=(h^u.z)*0x27D4EB2Fu; h^=h>>16; return float(h>>8)/8388607.5-1.0; }
// wrap: cells after which it repeats, a power of two.
float yearNoise(vec3 p,int wrap) { vec3 k=floor(p),f=p-k; f=f*f*(3.0-2.0*f); ivec3 i=ivec3(k); wrap-=1;
    return mix(mix(mix(yearHash((i)&wrap),yearHash((i+ivec3(1,0,0))&wrap),f.x),mix(yearHash((i+ivec3(0,1,0))&wrap),yearHash((i+ivec3(1,1,0))&wrap),f.x),f.y),mix(mix(yearHash((i+ivec3(0,0,1))&wrap),yearHash((i+ivec3(1,0,1))&wrap),f.x),mix(yearHash((i+ivec3(0,1,1))&wrap),yearHash((i+ivec3(1,1,1))&wrap),f.x),f.y),f.z); }
float yearNoise(vec3 p,ivec3 from) { vec3 k=floor(p),f=p-k; f=f*f*(3.0-2.0*f); ivec3 i=ivec3(k)+from;
    return mix(mix(mix(yearHash(i),yearHash(i+ivec3(1,0,0)),f.x),mix(yearHash(i+ivec3(0,1,0)),yearHash(i+ivec3(1,1,0)),f.x),f.y),mix(mix(yearHash(i+ivec3(0,0,1)),yearHash(i+ivec3(1,0,1)),f.x),mix(yearHash(i+ivec3(0,1,1)),yearHash(i+ivec3(1,1,1)),f.x),f.y),f.z); }
// How level a place is for the snow of the year, -2 where cragged() was not asked. By the bumps of the rock alone it lay in smooth white ribbons over a whole wall.
float cragLies=-2.0;
// Noise with its gradient: x the number, yzw how it grows. Every corner of the lattice has a direction and not a number, for numbers draw round blobs. from: the cell at which the place is counted, so that it never repeats.
float bedPart(float bed,int way) { return yearHash(ivec3(int(bed),way,1117))*0.5+0.5; }
vec3 cragWay(ivec3 c) { uvec3 u=uvec3(c); uint h=u.x*0x85EBCA77u; h^=h>>15; h=(h^u.y)*0xC2B2AE3Du; h^=h>>13; h=(h^u.z)*0x27D4EB2Fu; h^=h>>16; return vec3(uvec3(h,h>>10,h>>20)&1023u)/511.5-1.0; }
// mask: -1, or a power of two less one, the cells after which it comes again: what moves with a clock that starts anew wants that (Fresh.h).
vec4 cragFold(vec3 p,ivec3 from,int mask) { vec3 k=floor(p),f=p-k,u=f*f*(3.0-2.0*f),du=6.0*f*(1.0-f); ivec3 i=ivec3(k)+from;
    vec3 A=cragWay((i)&mask),B=cragWay((i+ivec3(1,0,0))&mask),C=cragWay((i+ivec3(0,1,0))&mask),D=cragWay((i+ivec3(1,1,0))&mask),E=cragWay((i+ivec3(0,0,1))&mask),G=cragWay((i+ivec3(1,0,1))&mask),H=cragWay((i+ivec3(0,1,1))&mask),O=cragWay((i+ivec3(1,1,1))&mask);
    float a=dot(A,f),b=dot(B,f-vec3(1,0,0)),c=dot(C,f-vec3(0,1,0)),d=dot(D,f-vec3(1,1,0)),e=dot(E,f-vec3(0,0,1)),g=dot(G,f-vec3(1,0,1)),h=dot(H,f-vec3(0,1,1)),o=dot(O,f-1.0);
    float xy=a-b-c+d,yz=a-c-e+h,zx=a-b-e+g,all=b+c-a-d+e-g-h+o; vec3 way=mix(mix(mix(A,B,u.x),mix(C,D,u.x),u.y),mix(mix(E,G,u.x),mix(H,O,u.x),u.y),u.z);
    return 1.7*vec4(a+(b-a)*u.x+(c-a)*u.y+(e-a)*u.z+xy*u.x*u.y+yz*u.y*u.z+zx*u.z*u.x+all*u.x*u.y*u.z,way+du*(vec3(b-a,c-a,e-a)+u.yzx*vec3(xy,yz,zx)+u.zxy*vec3(zx,xy,yz)+all*u.yzx*u.zxy)); }
vec4 cragFold(vec3 p,ivec3 from) { return cragFold(p,from,-1); }
vec4 cragFold(vec3 p,int wrap) { return cragFold(p,ivec3(0),wrap-1); }
// A steep side. The pictures of a tile lie flat, so on a wall one texel is drawn out over metres of it: stripes, folds like those of a curtain, snow that ends in teeth.
// There only their mean stays, and the rock is worked out in space: folds with sharp edges from 64 m down to a centimetre, each size a third of the one before, no more than five of them
// at a time, those that a pixel can show and the picture can hold; snow where a ledge holds it. at: metres on the lattice of 4096 m, turned with the body; z: height, metres;
// mean: colour and snow of the ground over several texels, lie: its upright; bare: how little of it is overgrown, for a meadow lies whole on a slope where it can hold.
// A trace of snow in the mean is no snow: noise alone must not lift it to white, or slopes of the tropics lie under white rags. The slope comes from the gradient and not from the pixel beside:
// under the lens a pixel is no wider than the last digit of a height, and every such digit was a dash.
void cragged(float bare,vec3 at,vec3 rise,float z,vec3 up,vec4 mean,vec3 lie,float px,mat3 turn,inout vec3 raw,inout float snow,inout vec3 n) {
    float steep=1.0-dot(lie,up),foot=smoothstep(0.05,0.22,max(steep,0.4*(1.0-dot(n,up)))),wall=smoothstep(0.20,0.42,steep);
    foot*=mix(bare,1.0,smoothstep(0.34,0.50,steep));
    if(g_beds.x>0.5)foot*=1.0-0.85*smoothstep(4.0,14.0,px);      // from afar no bed is drawn here any more, but the pictures of the tile show them, and their mean does not
    cragLies=dot(n,up); if(foot<=0.0)return;
#if defined(ICE_LEAN)||defined(LAND_FAR)
    const int kMost=3;
#else
    const int kMost=5;
#endif
    // Each scale is a third of the one before and turned against it, by whole numbers, so the cells of all of them are counted from the middle of the planet. The wide ones are pressed flat, as beds lie; where the beds themselves
    // are drawn they are drawn out upright instead: joints that cut a wall into pillars.
    bool laid=g_beds.x>0.5; float flat_=laid?-0.82:0.6;
    const mat3 kTurn=mat3(2.0,2.0,-1.0,-1.0,2.0,2.0,2.0,-1.0,2.0);
    vec3 p=(at+rise*z*flat_)/64.0,g=vec3(0.0); ivec3 cell=landBlock(turn)*64; mat3 back=mat3(1.0); float size=64.0,tone=0.0,rough=0.0,share=0.0,warm=0.0,last=0.0; vec3 bend=vec3(0.0); int done=0;
    for(int i=0;i<9;++i) {
        float a=smoothstep(1.2,4.0,size/px); if(a<=0.0||done>=kMost)break;
        if(size<px*160.0) {
            ++done; vec4 q=cragFold(p+bend,cell); float s=q.x<0.0?-1.0:1.0,k=abs(q.x),e=smoothstep(0.0,0.10,k);
            vec3 d=back*q.yzw*(s*e); if(i<3)d+=flat_*rise*dot(rise,d);
            float much=a*(i<2?0.4+0.6*wall:1.0)*(0.75+0.5*last);
            g+=d*(0.10*much*(0.55+0.45*smoothstep(4.0,14.0,size/px))); tone+=much*(k-0.28); rough+=a*q.x; share+=a; if(i<2)warm+=q.x*0.5; last=q.x; bend=0.12*q.zwy;
        }
        p=kTurn*p; cell=ivec3(2*cell.x-cell.y+2*cell.z,2*cell.x+2*cell.y-cell.z,2*cell.y+2*cell.z-cell.x); if(i==2)p=kTurn*kTurn*kTurn*(at/64.0); back=back*(transpose(kTurn)/3.0); size/=3.0;
    }
    share=max(share,1.0); tone*=0.55/sqrt(share); rough/=sqrt(share);
    if(laid) {      // beds of unlike thickness, each with its own tone, a groove where two meet and a lip over it
        float t=14.0; vec2 b=vec2(0.0);
        for(int i=0;i<4;++i,t*=0.27) {
            float a=smoothstep(2.5,8.0,t/px)*smoothstep(260.0,130.0,t/px); if(a<=0.0)continue;
            float y=z/t+0.22*rough,k=floor(y),lo=k+0.7*bedPart(k,i),hi; if(y<lo){hi=lo;k-=1.0;lo=k+0.7*bedPart(k,i);}else hi=k+1.0+0.7*bedPart(k+1.0,i);
            float u=(y-lo)/(hi-lo),w=0.10+0.16*bedPart(k,i+8),v=min(u,1.0-u)/w,c=min(v,1.0),s4=bedPart(k,i+4),firm=(0.12+0.95*s4*s4)*clamp(0.75+0.8*rough,0.2,1.2);
            b+=a*vec2((u<0.5?1.0:-1.0)*3.0*c*(1.0-c)*firm,(bedPart(k,i+12)-0.5)*0.34-0.34*firm*(1.0-c*c*(3.0-2.0*c)));
        }
        g+=rise*b.x*0.9; tone+=b.y;
    }
    vec3 m=normalize(mix(n,lie,0.7*foot)); g=turn*g*g_offset.w; g-=m*dot(g,m); g*=min(1.0,0.8/max(length(g),1e-6));
    vec3 r=normalize(m-g);
    const vec3 kWhite=vec3(0.80,0.83,0.87);
    vec3 rock=max((mean.rgb-kWhite*mean.a*0.9)/max(1.0-mean.a*0.9,0.12),vec3(0.02)); rock=mix(vec3(0.14,0.137,0.13),rock,smoothstep(0.85,0.55,mean.a)); rock=mix(rock,vec3(dot(rock,vec3(0.3,0.59,0.11)))*vec3(1.06,1.0,0.92),0.35);
    rock*=mix(vec3(0.93,0.98,1.05),vec3(1.07,1.0,0.92),clamp(warm+0.5,0.0,1.0));
    float lies=mean.a*(1.05-0.55*wall)+(0.7*(dot(r,up)-dot(lie,up))+0.95*rough-0.06)*smoothstep(0.06,0.35,mean.a),white=smoothstep(0.38,0.50,lies);
    raw=mix(raw,mix(mix(raw,rock,max(wall,snow))*clamp(1.0+tone,0.6,1.35),kWhite,white),foot); snow=mix(snow,white,foot);
    n=normalize(mix(m,normalize(mix(r,m,0.65*white)),foot));
    cragLies=mix(cragLies,dot(lie,up)+0.45*(dot(r,up)-dot(lie,up))+0.16*rough,foot);
    float most=max(dot(m,aTo.xyz)*2.5+0.12,0.0),over=dot(n,aTo.xyz)-most; if(over>0.0)n=normalize(n-aTo.xyz*over*foot);      // no crack of a wall that lies in its own shadow is lit
}
#endif
)";
    /// The woods of a night from high above, for a body whose plants give light: patches and threads down to what a pixel holds, bare ridges and glades dark between them. The light of its plants
    /// is a six hundredth of their day (5 cd/m2 against 3000), which no picture with a day in it could show: here it is a fifth or so, and the page of such a world says that it is raised.
    static constexpr const char* lifeHigh=R"(
float lifeHash(ivec3 c) { uvec3 u=uvec3(c); uint h=u.x*0x85EBCA77u; h^=h>>15; h=(h^u.y)*0xC2B2AE3Du; h^=h>>13; h=(h^u.z)*0x27D4EB2Fu; h^=h>>16; return float(h>>8)/8388607.5-1.0; }
float lifeNoise(vec3 p) { vec3 k=floor(p),f=p-k; f=f*f*(3.0-2.0*f); ivec3 i=ivec3(k);
    return mix(mix(mix(lifeHash(i),lifeHash(i+ivec3(1,0,0)),f.x),mix(lifeHash(i+ivec3(0,1,0)),lifeHash(i+ivec3(1,1,0)),f.x),f.y),mix(mix(lifeHash(i+ivec3(0,0,1)),lifeHash(i+ivec3(1,0,1)),f.x),mix(lifeHash(i+ivec3(0,1,1)),lifeHash(i+ivec3(1,1,1)),f.x),f.y),f.z); }
// 0 near the ground, 1 from 1500 km up.
float lifeFar() { return smoothstep(10.6,14.2,log(max(length(aEye.xyz)-aSize.x,1.0))); }
// at: metres from the middle of the body, in its axes; trees: share of the wood; px: metres a pixel.
vec3 lifeWoods(vec3 at,float trees,float px,float mu) {
    float dark=lifeDark(mu)*smoothstep(0.0,-0.32,mu),wood=smoothstep(0.12,0.85,trees); if(dark*wood<=0.0)return vec3(0.0);
    float n=lifeNoise(at/9e5)*0.50,vein=0.0,bent=n*2.0;      // each size is bent by the one before it, or the patches would be round
    for(int i=0;i<4;++i) { float l=i==0?2.6e5:i==1?8e4:i==2?2.4e4:7e3,seen=smoothstep(1.5,5.0,l/px); if(seen<=0.0)break; float k=lifeNoise(at/l+float(i)*7.3+vec3(bent,-bent,bent*0.6)*1.1); bent=k; n+=k*(i==0?0.42:0.34)*seen; vein=max(vein,smoothstep(0.16,0.0,abs(k))*seen*(i<2?0.7:0.5)); }
    float rich=smoothstep(-0.38,1.05,n);
    return lifeTone(0.14+0.44*rich)*wood*dark*(0.002+0.085*rich*rich+0.024*vein*(0.25+rich));
}
)";
    static constexpr const char* land=R"(
uniform mediump sampler2D tex1;
uniform mediump sampler2D tex2;
uniform highp sampler2D tex3;
uniform mediump sampler2D tex11;
// The land as a satellite saw it, longitude by latitude, black where nothing is known. It has the say as long as a pixel holds
// more than some tens of metres; below its own grain the drawn ground gives the pattern and the picture the tone.
vec3 seen(vec3 base,vec3 up) {
    vec3 d=normalize(up*mat3(g_turn[0].xyz,g_turn[1].xyz,g_turn[2].xyz)),dx=dFdx(v_pos),dy=dFdy(v_pos);
    float x=length(dx),y=length(dy),pixel=max(x,y)*g_offset.w;
    if(g_misc.w<0.5||g_misc.w>1.5||pixel<20.0)return base;
    vec2 size=vec2(textureSize(tex11,0));
    float c=length(d.xz),lod=log2(max(sqrt(x*y)*g_offset.w/(g_centre.w*6.2831853)*size.x,1e-3));
    vec3 p=textureLod(tex11,vec2(c<1e-6?0.5:atan(-d.z,d.x)*0.15915494+0.5,0.5-atan(d.y,c)*0.31830989),lod).rgb;
    float known=smoothstep(0.08,0.16,max(p.r,max(p.g,p.b)));
    if(known<=0.0)return base;
    vec3 rough=textureLod(tex2,v_uv,4.0).rgb;
    const vec3 w=vec3(0.3,0.59,0.11);
    float pattern=clamp(dot(base,w)/max(dot(rough*rough,w),0.004),0.6,1.6);
    return mix(base,p*p*mix(1.0,pattern,smoothstep(6000.0,1500.0,pixel)),known*smoothstep(20.0,200.0,pixel));
}
#ifndef VOID
uniform sampler2D tex12;
// The year over the picture of a planet in summer: straw, bare and yellow woods. trees: share of the wood, grass: of the grass.
vec3 yearOn(vec3 c,vec4 y,float trees,float grass) {
    float light=dot(c,vec3(0.3,0.59,0.11)),green=smoothstep(0.06,0.32,(2.0*c.g-c.r-c.b)/max(c.r+c.g+c.b,1e-3));
    c=mix(c,vec3(1.62,1.24,0.72)*light,green*(1.0-trees)*max(y.y,0.0)*0.85);
    c=mix(c,vec3(2.0,1.15,0.24)*light,green*trees*y.w*(1.0-y.z)*0.8);
    c=mix(c,vec3(1.30,1.10,0.90)*light,green*trees*y.z*0.8);
    return mix(c,vec3(0.70,1.12,0.40)*light,(1.0-green)*max(-y.y,0.0)*grass*0.7);
}
// The light of what lives on the ground: threads of fungi in patches among grass and moss, and from afar the mean of the woods. grass, trees: shares; crowns: how much of a place is covered by crowns too small to be drawn; at: from the lattice of 64 m; wide_: from that of 4096 m, block: which copy of it; tone: a slow noise, -1..1.
vec3 lifeGround(vec3 at,vec3 wide_,ivec3 block,float grass,float trees,float crowns,float tone,float px,float mu) {
    float dark=lifeDark(mu); if(dark<=0.0)return vec3(0.0);
    vec3 c=lifeTone(0.38+0.40*tone)*crowns*trees*(0.040+0.030*tone);      // a wood of trees each with its dots, seen as one
    float floor_=max(grass*0.45,trees)*(1.0-crowns); if(floor_<=0.01)return c*dark;
    float wide=0.5+0.5*tone;
    float patched=smoothstep(12.0,3.0,px); if(patched>0.0)wide=mix(wide,smoothstep(-0.12,0.60,yearNoise(wide_*0.0625,block*256)*0.6+yearNoise(wide_*0.25+3.0,block*1024)*0.4)*1.15,patched);      // beds of moss some metres wide
#ifdef NEAR
    float near=smoothstep(0.6,0.05,px); if(near>0.0){ float n=yearNoise(wide_*0.5,block*2048)*0.6+yearNoise(wide_*2.0+7.0,block*8192)*0.4, m=abs(yearNoise(at*8.0,512)), thread=smoothstep(0.16,0.02,m)*smoothstep(0.045,0.012,px); wide=mix(wide,mix(wide*0.5,1.0,smoothstep(0.0,0.45,n))*(0.62+1.9*thread),near); }
#endif
    return (c+lifeTone(0.30+0.62*wide)*(0.10+0.90*wide*sqrt(wide))*floor_*0.105)*dark;
}
// A phone takes its patches from the picture of the ground itself, dark places above zero: an octave of noise is eight hashes of whole numbers a pixel.
float patches() { const vec3 w=vec3(0.3,0.59,0.11); vec3 fine=textureLod(tex2,v_uv,1.0).rgb,wide=textureLod(tex2,v_uv,4.0).rgb; return clamp(dot(wide*wide,w)/max(dot(fine*fine,w),0.002)-1.0,-1.0,1.0)*0.5; }
// How much of a place is white. Thin snow lies in patches, long in hollows and on gentle slopes; deep snow leaves only cliffs. far: from the middle of the planet, metres; near: from the lattice of 4096 m, block: which copy of it.
float snowOn(float share,vec3 far,vec3 near,ivec3 block,float level,float px) {
    if(share<0.004)return 0.0;
    float n=0.0,known=0.0,a;
    if(share<0.985) {
#ifdef ICE_LEAN
        n=patches(); known=0.6;
#else
        a=smoothstep(3000.0,900.0,px)*0.35; if(a>0.0)n+=a*yearNoise(far/9000.0,65536); known+=a;
        a=smoothstep(260.0,80.0,px)*0.45; if(a>0.0)n+=a*yearNoise(far/800.0,65536); known+=a;
        // Every size is bent by the one before it: patches with bays and islands, not a crumb of one size.
        float k=0.0;
        a=smoothstep(70.0,25.0,px)*0.36; if(a>0.0){k=yearNoise(far/210.0,65536);n+=a*k;} known+=a;
        a=smoothstep(20.0,7.0,px)*0.32; if(a>0.0){k=yearNoise(near/64.0+vec3(k,-k,k*0.6)*0.5,block*64);n+=a*k;} known+=a;
        a=smoothstep(5.0,1.5,px)*0.28; if(a>0.0){k=yearNoise(near/16.0+vec3(k,-k,k*0.6)*0.9,block*256);n+=a*k;} known+=a;
        a=smoothstep(0.6,0.15,px)*0.22; if(a>0.0)n+=a*yearNoise(near/2.0+vec3(k,-k,k*0.6),block*2048); known+=a;
#endif
    }
    float soft=0.5-0.38*min(known,1.0),line=0.5-n*0.62+smoothstep(0.02,0.30,1.0-level)*0.35;
    return smoothstep(line-soft,line+soft,share*(1.0+2.0*soft)-soft)*(1.0-smoothstep(0.30,0.52,1.0-level));
}
#endif
void main() {
    // Where a tile gives way to its parent, its smallest waves fade as the mesh does (knot): no line where two levels meet.
    float fade=g_misc.z>0.3?max(smoothstep(g_along.w*0.72,g_along.w*0.97,length(v_pos)),g_misc.x>1.5?g_misc.x-2.0:g_misc.x):0.0;
    vec2 tx=dFdx(v_uv)*121.0,ty=dFdy(v_uv)*121.0;
    float lod=max(0.5*log2(max(dot(tx,tx),dot(ty,ty))+1e-9),0.0)+fade;
#ifdef ICE_LEAN
    mediump vec4 form=textureLod(tex1,v_uv,lod),look=textureLod(tex2,v_uv,lod),kind=textureLod(tex3,v_uv,lod);
#else
    vec4 form=texture(tex1,v_uv),look=texture(tex2,v_uv),kind=texture(tex3,v_uv);
    if(fade>0.0){form=textureLod(tex1,v_uv,lod);look=textureLod(tex2,v_uv,lod);kind=textureLod(tex3,v_uv,lod);}
#endif
    // A coarse mesh runs straight from a high shore to the deep and stands over the sea there, and from orbit no depth tells
    // the bed from the water. The sea layer has these places. On tiles with steps of a hundred kilometres the depths of an
    // ocean are but a few units of the texture, so there every unit counts.
    // Not close by: there a bank steeper than the mesh would be left with holes that show the sky.
#ifdef WET
    // A lake says so by ice and grass both full (Worker.cpp); between it and its shore their lesser part is its share. A body without a sea has no lakes: there it is frost.
    float lake=g_turn[1].w>0.5?0.0:min(kind.g,kind.a),freezes=1.0-smoothstep(0.4,0.6,kind.b); kind.ga-=lake;
    // An eye in fresh water has its bed before it (Ground::corners): stones, and no water drawn on them.
    bool bedded=g_beds.y>0.5&&lake>0.004; if(bedded){form.xy=mix(form.xy,vec2(127.0/255.0),min(lake*2.0,1.0));form.zw=vec2(0.0,1.0);kind=mix(kind,vec4(0.0,0.0,0.75,0.0),min(lake*2.0,1.0));lake=0.0;}
    // A river tells more in the same texels: how clearly its bed is seen, where it breaks, the way it runs.
    float murk=lake>0.004?form.z:0.0; if(lake>0.004)form.z=0.0;      // silt (planet/Turbid.h), where the land has its trees
    float bedSeen=lake>0.004?kind.r:0.0,breaks=lake>0.4?clamp((kind.b-0.64)*2.8,0.0,1.0)*smoothstep(0.75,0.95,lake):0.0; vec2 runs=form.xy*(255.0/254.0)*2.0-1.0; if(lake>0.004)kind.rb/=max(kind.r+kind.b,1.0);
    if(g_misc.y<-0.5&&lake<0.02&&(form.w>0.56&&v_sea<=0.0&&length(v_pos)*g_offset.w>3e3||form.w>0.504&&length(v_pos)*g_offset.w>3e4))discard;
#endif
#ifdef NEAR
    // Streets will cover this place entirely (Cities::hidden); one that borders on open ground is still worked out.
    { vec2 half_=vec2(textureSize(tex11,0)); if(half_.x>1.0&&textureLod(tex11,gl_FragCoord.xy/(2.0*half_),0.0).r>0.99){o_color=vec4(0.0,0.0,0.0,1.0);return;} }
#endif
    vec3 up=normalize(v_up),a=acrossAt(up),b=cross(up,a);
    vec2 q=(form.xy*(255.0/254.0)*2.0-1.0)*g_across.w;
    vec3 n=a*q.x+b*q.y+up*sqrt(max(0.05,1.0-dot(q,q)));
#ifdef WET
    if(bedded){vec3 s=cross(dFdx(v_pos),dFdy(v_pos));n=normalize(s)*(dot(s,up)<0.0?-1.0:1.0);}
#endif
    vec3 v=-normalize(v_pos),raw=look.rgb*look.rgb,stands=n;
    // The wood from afar: crowns too small to be drawn one by one.
    mat3 turn=mat3(g_turn[0].xyz,g_turn[1].xyz,g_turn[2].xyz);
#ifndef VOID
    { float px=max(length(dFdx(v_pos)),length(dFdy(v_pos)))*g_offset.w,deep=max(lod+1.0,2.6);
#ifdef WET
      if(form.w<0.504||v_sea<0.0)
#endif
      { vec4 mean=textureLod(tex2,v_uv,deep); mean.rgb*=mean.rgb; vec2 l=(textureLod(tex1,v_uv,deep).xy*(255.0/254.0)*2.0-1.0)*g_across.w; vec3 way=v_pos*g_offset.w;
        cragged(1.0-0.9*clamp(max(kind.a,form.z),0.0,1.0),g_cliff.xyz+way*turn*g_offset.w,normalize(up*turn),g_cliff.w+dot(way,normalize(aEye.xyz))+0.5*dot(way,way)/g_centre.w,up,mean,normalize(a*l.x+b*l.y+up*sqrt(max(0.05,1.0-dot(l,l)))),px,turn,raw,look.a,n); } }
#ifdef WET
    if(lake>0.004&&lake<0.6)raw*=1.0-0.42*smoothstep(0.08,0.40,lake)*smoothstep(0.60,0.50,lake)*(1.0-freezes);      // the bank it wets
#endif
    vec3 crowns=normalize(n*turn);
    if(g_misc.w>1.5)woodTone=clamp(raw/vec3(0.0325,0.0482,0.0222),0.35,2.5);      // kCrown of Sheet.h
    float crownsFar=form.z,white=0.0;
    if(g_season.x>0.5) {
        vec3 leaf=max(g_leaf.rgb,vec3(0.004));
        woodTone=mix(mix(woodTone,vec3(0.24,0.135,0.028)/leaf,v_season.w*0.85),vec3(0.088,0.075,0.062)/leaf,v_season.z);
        float px=max(length(dFdx(v_pos)),length(dFdy(v_pos)))*g_offset.w;
        float share=v_season.x; if(g_season.x>1.5&&px>300.0){ vec3 d=normalize(up*turn); share=1.0-textureLod(tex12,vec2(atan(-d.z,d.x)*0.15915494+0.5,0.5-asin(clamp(d.y,-1.0,1.0))*0.31830989),0.0).x; }      // the knots of far tiles stand too wide for the edge of the frost
        white=snowOn(share,normalize(up*turn)*g_centre.w,g_cliff.xyz+v_pos*g_offset.w*g_offset.w*turn,landBlock(turn),cragLies>-1.5?cragLies:dot(n,up),px);
#ifdef WET
        white*=max(smoothstep(0.504,0.499,form.w)*smoothstep(0.1,-0.4,v_sea),step(0.5,lake)*freezes);      // nor on the wet sand
        white*=bedded?0.0:1.0-smoothstep(0.06,0.40,lake)*(1.0-freezes);      // running water eats it away from its edge
#endif
        white=max(white,aFall.z*smoothstep(0.55,0.8,cragLies>-1.5?cragLies:dot(n,up)));      // what has just fallen
        crownsFar*=max(max(smoothstep(g_far.x,g_far.y,length(v_pos)*g_offset.w),1.0-g_far.w)*step(0.001,g_leaf.a),smoothstep(60.0,400.0,px));      // from orbit no wood is drawn, the map alone knows of it
#ifdef NEAR
        raw=yearOn(raw,v_season,clamp(form.z*1.3,0.0,1.0),kind.a);
#elif !defined(ICE_LEAN)
        raw=yearOn(raw,v_season,0.0,kind.a);      // its woods below, over the photograph
#endif
    }
#if defined(ICE_LEAN)&&!defined(NEAR)
    // A phone takes the pattern of far woods from the picture of the ground: the three octaves of woodGround were a quarter of a frame at twenty kilometres.
    if(g_leaf.a>0.0&&form.z>0.004) {
        float away=length(v_pos)*g_offset.w,far=max(smoothstep(g_far.x,g_far.y,away),1.0-g_far.w);
        raw*=1.0-0.6*smoothstep(g_far.z*0.55,g_far.z*1.15,away)*(1.0-far)*smoothstep(0.0,0.8,form.z);
        float cover=(1.0-exp(-1.5*form.z/clamp(dot(up,v),0.22,1.0)))*far;
        raw=mix(raw,g_leaf.rgb*woodTone*(1.0-0.7*patches()),cover); n=normalize(mix(n,normalize(up+n*0.6),cover));
    }
#else
    woodGround(v_pos*turn*(g_offset.w*g_offset.w),normalize(up*turn),normalize(v*turn),form.z,raw,crowns);
    n=normalize(turn*crowns);
#endif
#endif
#ifdef NEAR
    vec3 base=raw;       // a satellite has nothing to say here
#else
    vec3 base=seen(raw,up);
#endif
#ifndef VOID
    // Crowns stand out of the snow; fir trees stay dark in the deepest winter.
    const vec3 kSnow=vec3(0.80,0.83,0.87);
    if(g_season.x>0.5) {
#ifndef NEAR
        base=yearOn(base,v_season,clamp(form.z*1.3,0.0,1.0),kind.a);
#endif
        base=mix(base,g_season.x>1.5?vec3(0.60,0.565,0.53):kSnow,white*(1.0-0.62*clamp(crownsFar*1.2,0.0,1.0)));
        n=normalize(mix(n,up,0.35*white));
    }
    if(aFall.y>0.0)base=mix(wetted(base),base,white);
#endif
#if !defined(AIRY)&&!defined(YOUNG)
    if(g_turn[2].w>0.0)base=moonOf(base,normalize(up*turn),g_turn[2].w);      // the Moon of another age
#endif
    float grain=1.0,open=1.0,sky=1.0,shade=1.0;
#ifdef AIRY
    { float away=length(v_pos)*g_offset.w,gone=SHADE_STARK?0.0:smoothstep(2.5e5,4e5,away); if(gone<1.0)shade=mix(sunShadeOff(v_pos,up,0.1),1.0,gone); }      // SunShade::kAirTop: under an air the shadows of mountains go before their maps do
#else
    shade=sunShadeOff(v_pos,up,0.1);
#endif
    if(g_turn[1].w>0.5)sky=min(form.w*2.008,1.0);       // no sea: cracks and the feet of slabs see less of the sky
#ifdef NEAR
    // What lies there, down to single grains.
    float rough=0.92,ever=look.a,deep=form.z;      // ever: the snow that stays all year, that of glaciers
#ifndef VOID
    look.a=max(look.a,white); kind.rba*=1.0-white; deep*=1.0-white;
#endif
#if defined(FROST)&&!defined(AIRY)
    if(g_misc.z>0.3&&max(kind.g,look.a)>0.004)crustParts(g_place.xyz+v_pos*g_offset.w*g_offset.w*turn,length(fwidth(v_pos))*g_offset.w,look.a,kind.g,base);
#endif
    mcLie=stands; mcSunny=shade; mcSea=v_sea; mcSpread=clamp((form.x+form.y-1.0)*3.0,-1.0,1.0);
#if !defined(ICE_LEAN)||defined(MC_GRAINS)
    vec2 broad=(textureLod(tex1,v_uv,4.5).xy*(255.0/254.0)*2.0-1.0)*g_across.w; mcSlope=a*broad.x+b*broad.y+up*sqrt(max(0.05,1.0-dot(broad,broad)));
#endif
    macroGround(v_pos,up,vec4(kind.r,kind.b,look.a,kind.g),vec2(kind.a,deep),base,n,rough,open,grain);
#ifdef FROST
    vec3 way=v_pos*g_offset.w,ice=g_place.xyz+way*g_offset.w*turn;
    float frost=max(kind.g,ever); iceFrom=landBlock(turn)*64+ivec3(round((g_cliff.xyz-g_place.xyz)/64.0)); iceEndless=1;
#ifdef AIRY
    const bool crust=false;
#else
    bool crust=g_misc.z>0.3&&frost>0.02;
    if(crust){crustSurface(ice,up,v,max(length(dFdx(way)),length(dFdy(way))),ever,kind.g,n,base,rough);grain=mix(grain,1.0,0.25*ever);}
#endif
)"
R"(#ifndef VOID
    if(!crust&&frost>0.02)iceSurface(ice,up,max(length(dFdx(way)),length(dFdy(way))),form.w>0.5?-v_sea:1e6,ever,kind.g,n,base,rough);
#endif
#endif
#ifndef VOID
    float snowOpen=1.0,snowMuch=0.0;
#ifdef FROST
    if(!crust)
#endif
    snowMuch=g_season.x>1.5?ever:look.a;      // the winter frost of Mars is a thin film: it has no drifts
    if(snowMuch>0.25)snowOpen=snowSkin(g_place.xyz+v_pos*g_offset.w*g_offset.w*turn,g_cliff.xyz+v_pos*g_offset.w*g_offset.w*turn,landBlock(turn),turn,up,snowMuch,length(fwidth(v_pos))*g_offset.w*0.7,base,n,rough);
#endif
#endif
    open*=sky*footShade(v_pos*g_offset.w,up);
#if defined(NEAR)&&!defined(VOID)
    open*=snowOpen;
#endif
#if defined(NEAR)&&!defined(VOID)
    // Bare ground that gives way: no rock, no ice, no water, less under a sod.
    float treads=(1.0-smoothstep(0.35,0.75,kind.b))*(1.0-smoothstep(0.02,0.1,max(kind.g,ever)))*(1.0-0.6*kind.a)*step(v_sea,0.0);
    if(snowMuch>0.25||treads>0.02){ vec3 way=v_pos*g_offset.w,upB=normalize(up*turn); snowPrints(g_place.xyz+way*g_offset.w*turn,upB,g_cliff.w+dot(way,normalize(aEye.xyz))+0.5*dot(way,way)/g_centre.w,turn,v,aTo.xyz,snowMuch,treads,length(fwidth(v_pos))*g_offset.w*0.7,base,n,rough,open,shade); }
#endif
    float nl=max(dot(n,aTo.xyz),0.0),nv=max(dot(n,v),0.0);
    // Dust without air throws light back the way it came, soil under a sky is nearer to Lambert.
    float disk=mix(nl,2.0*nl/(nl+nv+0.05),g_misc.z)*smoothstep(-0.02,0.05,dot(up,aTo.xyz));
    shade*=grain;
    vec3 c=base*(v_sun*disk*shade+v_sky*airOn(dot(n,up),v_sun,v_sky,dot(up,aTo.xyz))*open);
#ifdef SUNS
    c+=base*(moreLight(v_pos,n,up,v,g_misc.z,0.1,grain)+thrown(base,n,up,aTo.xyz,v_sun)*open);
#endif
#if defined(NEAR)&&defined(FROST)
#ifndef AIRY
    if(crust)c+=crustLight(ice,n,up,v,aTo.xyz,v_sun*sunShade(v_pos,up)*smoothstep(-0.02,0.05,dot(up,aTo.xyz)),base,ever,kind.g,length(way));
#endif
#ifndef VOID
    if(!crust&&frost>0.02)c+=iceLight(ice,n,v,aTo.xyz,v_sun*shade*smoothstep(-0.02,0.05,dot(up,aTo.xyz)),v_sky,kind.g,length(way))*smoothstep(0.02,0.3,frost);
#endif
#endif
#if defined(NEAR)&&!defined(VOID)&&!defined(SNOW_LEAN)
    if(snowMuch>0.3)c+=v_sun*shade*9.0*snowSpark(g_place.xyz+v_pos*g_offset.w*g_offset.w*turn,n,v,aTo.xyz,snowMuch,length(fwidth(v_pos))*g_offset.w*0.7);
#endif
#ifndef VOID
    if(aLife.x>0.0) { float far=lifeFar(),mu=dot(up,aTo.xyz); vec3 own=vec3(0.0); if(far<1.0)own=lifeGround(g_place.xyz+v_pos*g_offset.w*g_offset.w*turn,g_cliff.xyz+v_pos*g_offset.w*g_offset.w*turn,landBlock(turn),kind.a*step(kind.g,0.02),form.z,form.z*max(max(smoothstep(g_far.x,g_far.y,length(v_pos)*g_offset.w),1.0-g_far.w)*step(0.001,g_leaf.a),smoothstep(60.0,400.0,length(fwidth(v_pos))*g_offset.w)),patches()*2.0,length(fwidth(v_pos))*g_offset.w,dot(up,aTo.xyz))*(1.0-far);
        if(far>0.0)own+=far*lifeWoods(normalize(v_up*mat3(g_turn[0].xyz,g_turn[1].xyz,g_turn[2].xyz))*aSize.x,form.z,length(fwidth(v_pos))*g_offset.w,mu); c+=own*(1.0-white); }
#endif
    if(g_misc.z>0.3)c+=base*v_sun*0.16*dot(base,vec3(0.3,0.59,0.11))*max(dot(up,aTo.xyz),0.0);     // no sky here: a shadow is lit by the ground around it
#ifndef SUNS
    else c+=base*base*v_sun*(0.5-0.5*dot(n,up))*max(dot(up,aTo.xyz),0.0);       // under a sky a slope is: as much of the lit land as it sees of it. Without that a shadow on a steep wall was black
#endif
    // and in a trough by the other wall, which faces the star: so it comes from the side away from it
    if(g_misc.z>0.3&&sky<0.99){float high=dot(up,aTo.xyz);vec3 to=normalize(up*0.7-(aTo.xyz-up*high));c+=base*v_sun*2.6*dot(base,vec3(0.3,0.59,0.11))*sky*(1.0-sky)*smoothstep(-0.03,0.25,high)*(0.12+max(dot(n,to)+0.25,0.0)*0.8)*(1.0-0.85*min(shade*max(dot(n,aTo.xyz),0.0)*1.6,1.0));}
#if defined(NEAR)&&!defined(VOID)
    // Glass, wet mud, polished rock: the sun in it and the sky at a slant.
    float shine=1.0-smoothstep(0.35,0.70,rough);
#ifdef FROST
    if(crust)shine=0.0;
#endif
    if(shine>0.0&&v_sea<0.0)c+=shine*open*(glint(n,v,max(rough,0.25))*shade+v_sky*(0.03+0.6*pow(1.0-max(dot(n,v),0.0),5.0)));
#endif
#ifndef LAMPLESS
    if(aTorch.x>0.0)c+=base*torchOn(v_pos,n,up,g_offset.w)*open;
#endif
#ifdef WET
    if(g_misc.y>0.5) {
        float sea=smoothstep(0.5,0.53,form.w+0.012),below=max(v_sea,0.0);
        if(sea>0.0) {
        float nv0=max(dot(up,v),0.02),f=0.02+0.6*pow(1.0-nv0,5.0);
        vec3 deep=mix(vec3(0.0035,0.013,0.031),vec3(0.02,0.075,0.085),exp(-below*0.035));
        vec3 w=deep*(v_sun*max(dot(up,aTo.xyz),0.0)+v_sky)+v_sky*f*0.8+glint(up,v,0.36)*shade;
#ifdef SUNS
        w+=deep*moreLight(v_pos,up,up,v,0.0,0.1,1.0)+moreShine(v_pos,up,v,0.36);
#endif
#ifndef LAMPLESS
        w+=deep*torchOn(v_pos,up,up,g_offset.w)+torchShine(v_pos*g_offset.w,up,60.0);
#endif
        c=mix(c,w,sea*step(lake,0.5));
        }
    }
#endif
)";
    static constexpr const char* landLast=R"(    c=c*v_left+v_haze;
    // One number out of its range and the smoothing spreads a black field over the tile: matte ground instead. Asked by the bits, for drivers count on there being no such numbers.
    if(any(equal(floatBitsToUint(c)&uvec3(0x7f800000u),uvec3(0x7f800000u))))c=raw*(v_sun*max(dot(up,aTo.xyz),0.0)+v_sky)*v_left+v_haze;
    o_color=vec4(rtsEncodeScene(c),1.0);
})";
    /// The same land for a phone from above, where neither grains nor waves show: what `land` works out for the far tiles of a planet with air, in one
    /// pass and mostly in half numbers. A Galaxy A05s took 60 ms of 85 for the long one at twenty kilometres. New things in `land` that show from there belong here too.
    static constexpr const char* landFar=R"(
uniform mediump sampler2D tex1;
uniform mediump sampler2D tex2;
uniform highp sampler2D tex3;
uniform mediump sampler2D tex11;
uniform sampler2D tex12;
void main() {
    vec2 tx=dFdx(v_uv)*121.0,ty=dFdy(v_uv)*121.0; float lod=max(0.5*log2(max(dot(tx,tx),dot(ty,ty))+1e-9),0.0);
    mediump vec4 form=textureLod(tex1,v_uv,lod),look=textureLod(tex2,v_uv,lod),kind=textureLod(tex3,v_uv,lod);
    mediump float lake=g_turn[1].w>0.5?0.0:min(kind.g,kind.a),freezes=1.0-smoothstep(0.4,0.6,kind.b),grass=kind.a-lake,trees=lake>0.004?0.0:form.z,murk=form.z-trees;
    float x=length(dFdx(v_pos)),y=length(dFdy(v_pos)),px=max(x,y)*g_offset.w,away=length(v_pos)*g_offset.w;
#ifdef WET
    if(g_misc.y<-0.5&&lake<0.02&&(form.w>0.56&&v_sea<=0.0&&away>3e3||form.w>0.504&&away>3e4))discard;      // as in `land`
#endif
    mediump vec3 up=normalize(v_up),a=normalize(g_across.xyz-v_up*dot(g_across.xyz,v_up)/dot(v_up,v_up)),b=cross(up,a),v=-normalize(v_pos),sun=normalize(aTo.xyz);
    mediump vec2 q=(form.xy*(255.0/254.0)*2.0-1.0)*g_across.w;
    mediump vec3 n=a*q.x+b*q.y+up*sqrt(max(0.05,1.0-dot(q,q)));
    const mediump vec3 w=vec3(0.3,0.59,0.11);
    mediump vec3 raw=look.rgb*look.rgb,wide=textureLod(tex2,v_uv,4.0).rgb; wide*=wide;
#ifndef ORBIT
    if(px<30.0&&dot(n,up)<0.97&&(form.w<0.504||v_sea<0.0||g_turn[1].w>0.5)) {      // steep rock, as in `land`
        vec4 mean=textureLod(tex2,v_uv,max(lod+1.0,2.6)); mean.rgb*=mean.rgb; vec2 l=(textureLod(tex1,v_uv,max(lod+1.0,2.6)).xy*(255.0/254.0)*2.0-1.0)*g_across.w; vec3 way=v_pos*g_offset.w,rock=raw,lies=n; float snow=look.a; mat3 turn=mat3(g_turn[0].xyz,g_turn[1].xyz,g_turn[2].xyz);
        cragged(1.0-0.9*max(grass,trees),g_cliff.xyz+way*turn*g_offset.w,normalize(up*turn),g_cliff.w+dot(way,normalize(aEye.xyz))+0.5*dot(way,way)/g_centre.w,up,mean,normalize(a*l.x+b*l.y+up*sqrt(max(0.05,1.0-dot(l,l)))),px,turn,rock,snow,lies); raw=rock; n=lies;
    }
#endif
    float mean=max(dot(wide,w),0.004); mediump float patches=clamp(mean/max(dot(raw,w),0.002)-1.0,-1.0,1.0)*0.5;      // dark places above zero
    mediump vec4 year=g_season.x>0.5?v_season:vec4(0.0);
    // Woods whose crowns are too small to be drawn one by one.
    mediump float cover=0.0;
#ifdef ORBIT
    const float drawn=0.0;
#else
    float drawn=1.0-max(smoothstep(g_far.x,g_far.y,away),1.0-g_far.w);
#endif
    if(g_leaf.a>0.0&&trees>0.004) {
        mediump vec3 tone=g_misc.w>1.5?clamp(raw/vec3(0.0325,0.0482,0.0222),0.35,2.5):vec3(1.0),leaf=max(g_leaf.rgb,vec3(0.004));
        tone=mix(mix(tone,vec3(0.24,0.135,0.028)/leaf,year.w*0.85),vec3(0.088,0.075,0.062)/leaf,year.z);
        raw*=1.0-0.6*smoothstep(g_far.z*0.55,g_far.z*1.15,away)*drawn*smoothstep(0.0,0.8,trees);
        cover=(1.0-exp(-1.5*trees/clamp(dot(up,v),0.22,1.0)))*(1.0-drawn);
        raw=mix(raw,g_leaf.rgb*tone*(1.0-0.7*patches),cover); n=mix(n,normalize(up+n*0.6),cover);
    }
    mediump vec3 base=raw;
    #ifdef ORBIT
    bool photo=g_misc.w>0.5&&g_misc.w<1.5,frost=g_season.x>1.5;
#else
    bool photo=g_misc.w>0.5&&g_misc.w<1.5&&px>=60.0,frost=g_season.x>1.5&&px>300.0;      // reading that map is dear, and below that it would be a tenth of the colour
#endif
    if(photo||frost) {
        vec3 d=normalize(v_up*mat3(g_turn[0].xyz,g_turn[1].xyz,g_turn[2].xyz)); float c=length(d.xz); vec2 at=vec2(c<1e-6?0.5:atan(-d.z,d.x)*0.15915494+0.5,0.5-atan(d.y,c)*0.31830989);
        if(frost)year.x=1.0-textureLod(tex12,at,0.0).x;
        if(photo) {
            mediump vec3 p=textureLod(tex11,at,log2(max(sqrt(x*y)*g_offset.w/(g_centre.w*6.2831853)*float(textureSize(tex11,0).x),1e-3))).rgb;
            float pattern=clamp(dot(raw,w)/mean,0.6,1.6);
            base=mix(raw,p*p*mix(1.0,pattern,smoothstep(6000.0,1500.0,px)),smoothstep(0.08,0.16,max(p.r,max(p.g,p.b)))*smoothstep(60.0,240.0,px));
        }
    }
    if(g_season.x>0.5) {
        // yearOn() and snowOn() of `land`.
        mediump float light=dot(base,w),green=smoothstep(0.06,0.32,(2.0*base.g-base.r-base.b)/max(base.r+base.g+base.b,1e-3)),wood=clamp(trees*1.3,0.0,1.0);
        base=mix(base,vec3(1.62,1.24,0.72)*light,green*(1.0-wood)*max(year.y,0.0)*0.85);
        base=mix(base,mix(vec3(2.0,1.15,0.24),vec3(1.30,1.10,0.90),year.z)*light,green*wood*max(year.w,year.z)*0.8);
        base=mix(base,vec3(0.70,1.12,0.40)*light,(1.0-green)*max(-year.y,0.0)*grass*0.7);
        mediump float share=year.x,steep=1.0-(cragLies>-1.5?cragLies:dot(n,up)),line=0.5-patches*0.62*min((1.0-share)*6.0,1.0)+smoothstep(0.02,0.30,steep)*0.35;
        mediump float white=smoothstep(line-0.272,line+0.272,share*1.544-0.272)*(1.0-smoothstep(0.30,0.52,steep))*step(0.004,share);
#ifdef WET
        white*=max(smoothstep(0.504,0.499,form.w)*smoothstep(0.1,-0.4,v_sea),step(0.5,lake)*freezes);
#endif
        mediump float crowns=trees*max((1.0-drawn)*step(0.001,g_leaf.a),smoothstep(60.0,400.0,px));
        base=mix(base,g_season.x>1.5?vec3(0.60,0.565,0.53):vec3(0.80,0.83,0.87),white*(1.0-0.62*clamp(crowns*1.2,0.0,1.0)));
        n=mix(n,up,0.35*white);
    }
    n=normalize(n);
#ifdef ORBIT
    const float shade=1.0;
#elif defined(HIGH)
    float shade=px<200.0?cloudLit(v_pos,1.0):1.0;      // up here only clouds throw a shade as wide as a pixel
#else
    float shade=px<200.0||SHADE_STARK?sunShadeOff(v_pos,up,0.1):1.0;      // without an air a crater is dark from every height
#endif
    float high=dot(up,sun),nl=max(dot(n,sun),0.0),nv=max(dot(n,v),0.0),open=g_turn[1].w>0.5?min(form.w*2.008,1.0):1.0;
    vec3 c=base*(v_sun*mix(nl,2.0*nl/(nl+nv+0.05),g_misc.z)*smoothstep(-0.02,0.05,high)*shade+v_sky*airOn(dot(n,up),v_sun,v_sky,high)*open);
#ifndef SUNS
    if(g_misc.z<=0.3)c+=base*base*v_sun*(0.5-0.5*dot(n,up))*max(high,0.0);      // of the lit land around, as in `land`
#endif
    if(aLife.x>0.0) { float far=lifeFar(); c+=(1.0-far)*lifeDark(high)*(1.0-min(form.w>0.504?1.0:lake*2.0,1.0))*(lifeTone(0.38+0.8*patches)*cover*trees*(0.040+0.060*patches)+lifeTone(0.70+1.1*patches)*(0.5+patches)*max(grass*0.45,trees)*(1.0-cover)*0.050);      // lifeGround() of `land`
        if(far>0.0)c+=far*lifeWoods(normalize(v_up*mat3(g_turn[0].xyz,g_turn[1].xyz,g_turn[2].xyz))*aSize.x,trees,px,high)*(1.0-min(lake*2.0,1.0)); }
#ifdef SUNS
    c+=base*(moreLight(v_pos,n,up,v,g_misc.z,0.1,1.0)+thrown(base,n,up,sun,v_sun)*open);
#endif
#ifdef WET
    float sea=g_misc.y>0.5?smoothstep(0.5,0.53,form.w+0.012)*step(lake,0.5):0.0,pond=smoothstep(0.46,0.54,lake)*(1.0-(g_season.x<1.5?smoothstep(0.45,0.60,year.x)*freezes:0.0));
    if(max(sea,pond)>0.0) {
        float slant=1.0-max(dot(up,v),0.02),f=slant*slant*slant*slant*slant; bool still=pond>sea;
        vec3 deep=still?(kind.r>0.002?mix(vec3(0.013,0.034,0.031),raw,pow(vec3(kind.r),vec3(1.06,0.39,0.53))):look.rgb*look.rgb):mix(vec3(0.0035,0.013,0.031),vec3(0.02,0.075,0.085),exp(-max(v_sea,0.0)*0.035)); if(still)deep=mix(deep,vec3(0.115,0.092,0.052),(1.0-exp(-3.0*murk))*0.85);
        vec3 water=deep*(v_sun*max(high,0.0)+v_sky)+v_sky*(still?0.02+0.61*f:0.016+0.48*f)+glint(up,v,0.35)*shade;
#ifdef SUNS
        water+=deep*moreLight(v_pos,up,up,v,0.0,0.1,1.0)+moreShine(v_pos,up,v,0.35);
#endif
        c=mix(c,water,max(sea,pond));
    }
#endif
    c=c*v_left+v_haze;
    if(any(equal(floatBitsToUint(c)&uvec3(0x7f800000u),uvec3(0x7f800000u))))c=look.rgb*look.rgb*(v_sun*max(high,0.0)+v_sky)*v_left+v_haze;      // as in `land`
    o_color=vec4(rtsEncodeScene(c),1.0);
})";
    static constexpr const char* water=R"(
void main() {
    if(v_sea<-0.5)discard;
    vec3 up=normalize(v_up),v=-normalize(v_pos);
    float nv=max(dot(up,v),0.02),way=max(v_sea,0.0)/max(nv,0.25);
    vec3 left=exp(-way*vec3(0.35,0.075,0.045));
    float f=0.02+0.98*pow(1.0-nv,5.0),keep=dot(left,vec3(0.3,0.4,0.3))*(1.0-f);
    vec3 deep=vec3(0.010,0.038,0.052)*(v_sun*max(dot(up,aTo.xyz),0.0)+v_sky)*(1.0-left);
    vec3 c=deep+v_sky*f+glint(up,v,0.3)*sunShade(v_pos,up)+vec3(0.010,0.038,0.052)*torchLight(v_pos*g_offset.w,up)*(1.0-left)+torchShine(v_pos*g_offset.w,up,90.0);
    float a=1.0-keep;
    o_color=vec4(rtsEncodeScene(c*v_left+v_haze*a),a);
})";
    static constexpr int kWhite=10;
    struct Node {
        planet::Tile tile;
        Vec centre; double reach=0, pit=0, sill=0, mire=0, low=0, high=0, bottom=0, top=0, slope=.02, own=0, beds=0, asked=-1, born=0, seen=0, opened=-1;     // opened: when its children were drawn in its place; bottom, top: how low and high stands what is loaded of the tiles in it.
        Vec across, along;
        gfx::BufferHandle vb, bed; std::vector<float> deep; std::vector<std::uint8_t> murk; mutable bool laid=false;     // murk: silt in that water, planet/Turbid.h; deep: of fresh water over its bed at the knots, empty where there is none; bed: the same knots down there, made when somebody looks from below; laid: as they are now
        gfx::TextureHandle form, look, kind; int pack=-1, row=0;      // in a pack instead: which, and its place there
        std::vector<Knot> knots;
        bool snow=false;        // snow or ice at all
        std::array<std::uint8_t,(kWhite+1)*(kWhite+1)> white{};      // the snow that stays all year, at every few knots
        std::array<std::uint8_t,(kWhite+1)*(kWhite+1)*4> lies{};      // sand, ice or water, rock, grass at the same places: whether a foot sinks in
        bool wood=true;         // trees at all, so leaves may lie there
        bool lake=false;        // drawn as water by the ground itself
        float water[7]{};       // Sheet::water
        bool coast=false;       // the sea may stand somewhere in it: low enough, and not a basin that no sea reaches
        bool sunk=false;        // land below the level of the sea with no water over it, somewhere in it
        bool folded=false;      // of a body that hangs over itself: a place of the ball is no direction from its middle, what lies in a direction is found by a ray
        mutable std::vector<float> balls;       // round every four by four quads: middle and reach, for rays; made when first asked for
        bool ready=false, stale=false;      // stale: shown until the same tile comes anew
        double due=-1, later=-1;            // the new one is not to be seen before; the one after that
        std::uint32_t since=0;  // the last print pressed into it (Ground::heavy)
        std::uint32_t made=0;   // how many times its mesh has been built
        std::uint32_t shown=0; int parts=0; float fade=0; double end=1e30, raised=0, put=0, rise=0;      // the picture it was last drawn in, which quarters of it, how much of Knot::was it had then, and how much higher it was put, and when: for drawn(); rise: the most of its Knot::was, m
        int had=0; float faded=0; double lifted=0; bool moved=false, dirty=false;      // of the picture before that: the quarters of it, fade and raised; Knot::was is not zero; the card does not know it yet
        std::uint32_t split=0;      // the last picture in which its children stood in its place
        std::vector<float> plain;   // Knot::was as weld() found it: while this is not empty the knots hold what was drawn, the seams closed
        bool draft=false;       // made from the few wide tiles of heights: good to step down over, asked for anew once it is to stay in the picture
        std::unique_ptr<Node> next;     // the same tile in full, come while drafts stand around: shown together with its neighbours
    };
public:
    struct Key { int body, face, level, x, y; bool operator==(const Key&) const=default; };
    struct Hash { std::size_t operator()(const Key& k) const {
        std::size_t h=std::size_t(k.body*6+k.face)*31+std::size_t(k.level); h=h*1000003u+std::size_t(k.x); return h*1000003u+std::size_t(k.y); } };
    struct Wish { Key key; double weight; bool later=false, draft=false; };      // later: out of the picture, only a guess
    struct Ball { Vec centre; double reach=0; };
    struct Shown { const Node* node; Uniforms u; int quarter=-1; Ball ball; bool deep=false; int kind=0; bool few=false, far=false, low=false; };      // low: a rough stand-in that only throws a shadow; few: every second knot will do; far: the same for a phone, in every pass alike; deep: under water that hides it, only its depth is wanted      // quarter: only that one of the four, where its own tile is not there yet
    std::unordered_map<Key,Node,Hash> nodes; bool sea_=false, layered_=false; double born_=-1;      // when the last one came
    struct Known { Key key{}; const Node* node=nullptr; std::uint32_t epoch=0; };
    mutable std::array<Known,8> known{}; mutable std::size_t knownAt=0; std::uint32_t epoch=1;      // for height(): epoch changes with every tile that comes or goes
    /// The ground is drawn by many shaders with the same words, each without what cannot be on its tile: one that knows of cracks in ice,
    /// single grains, leaves and shores costs that everywhere, most of all on a phone, and takes the driver many seconds. They are built
    /// one by one behind the picture when a tile first asks; a wider one or the plain ground stands in until then.
    enum Kind { kGrains=1, kFrost=2, kVoid=4, kWet=8, kNear=16, kKinds=32 };
    struct Kin { gfx::ShaderHandle shader; gfx::PipelineHandle pipe; int state=0; double since=0; };       // 0 not asked, 1 the driver works on it, 2 ready, 3 failed; since: when it became so
    bool lean_=false, aged_=false, ages_=false, lit_=false, lamp_=false; std::array<Kin,kKinds> kin;      // aged_: the shaders know the seas of a young Moon, ages_: somebody has asked for one
    mutable std::uint32_t asks=0, tried=0; int building=-1; bool broken=false, calm=true; mutable int rehearsal=-1; void (*patient)(bool)=nullptr; bool broad=false;      // broad: near ground is drawn by the sorts that know of shores, so half as many draw for the first time
         // tried: has drawn before; calm: the eye rests
    static std::string words(int kind) {
        std::string s=kind&kVoid ? "#define VOID 1\n" : "#define AIRY 1\n"; if (kind&kFrost) s+="#define FROST 1\n"; if (kind&kWet) s+="#define WET 1\n"; if (kind&kNear) s+="#define NEAR 1\n"; return s; }
    /// A phone's ground from above in two shorter programs: 0 from 25 km, without the maps of shadows, 1 from 1200 km, without the shade of
    /// clouds and single trees too. Not over a body without an air, whose shadows are drawn from every height. Its card pays for the length of a program, not only for what of it runs. Built while the eye rests; until then the plain one stands in.
    static constexpr double kHigh[2]={25e3,1.2e6};
    gfx::ShaderHandle highShader[2]; gfx::PipelineHandle highPipe[2];
    gfx::PipelineHandle high(gfx::PipelineHandle p) const {
        if (stark || !lean_ || lit_ || Suns::many || p.id!=landPipe.id) return p;      // several suns have only the plain one
        const int i=over>kHigh[1] ? 1 : 0; return over>kHigh[i] && highPipe[i].valid() ? highPipe[i] : p; }
    /// Two sorts of ground cover all bodies, with air and without; each has one for the orbit and one for the way down.
    static std::array<int,2> sort(bool airy) { return airy ? std::array<int,2>{kWet,few(kNear)} : std::array<int,2>{kVoid,few(kNear|kVoid)}; }
    static int few(int kind) { return kind&kVoid ? kind : kind|kWet|(kind&kNear ? kFrost : 0); }
    /// The ready one that knows all this tile needs, else one that draws no single grains, else the plain ground.
    gfx::PipelineHandle fit(int kind) const {
        if (blunt) kind=few(kind);
        if (kin[std::size_t(kind)].state==0) asks|=1u<<kind;
        // The first drawing with a shader holds the picture for a second and more on a Mac that has never seen it, though the driver has called it ready.
        // So while the eye moves one that has drawn before and knows as much stands in, and the new one is taken when the eye rests.
        const auto held=[&](int k) { return !blunt && !calm && !(tried>>k&1) && now-kin[std::size_t(k)].since<20; };
        for (const bool known:{true,false}) for (int want=kind;want&kNear;) {
            for (int k=want;k<kKinds;++k) if ((k&want)==want && ((k^want)&(kVoid|kNear))==0 && kin[std::size_t(k)].state==2 && !(known && held(k))) { tried|=1u<<k; return kin[std::size_t(k)].pipe; }
            if (want&kGrains) want&=~kGrains; else break;
        }
        for (int want=kind;;) {
            for (int k=want;k<kKinds;++k) if ((k&want)==want && ((k^want)&(kVoid|kNear))==0 && kin[std::size_t(k)].state==2) { tried|=1u<<k; return kin[std::size_t(k)].pipe; }
            if (want&kGrains) want&=~kGrains; else { tried|=1u<<kWet; return landPipe; }
        }
    }
    gfx::ShaderHandle landShader, waterShader, depthShader, sheetShader, plainShader, darkShader;
    mutable gfx::ShaderHandle kneeShader; mutable gfx::PipelineHandle kneePipe; mutable bool kneeAsked=false; gfx::PipelineDesc kneeDesc; std::string kneeVertex, kneeFragment; int kneeTextures=3;      // the sheet of a body with a sea to the knee, made when one is seen
    gfx::PipelineDesc landDesc;
    gfx::PipelineHandle landPipe, waterPipe, castPipe, sheetPipe, plainPipe, darkPipe;
    gfx::BufferHandle ib, rough; gfx::TextureHandle blank, mud; std::uint32_t indices=0, roughs=0;      // rough: every second knot of the drawn mesh
    double shy_=1.8;            // shaders(): how much coarser than the picture the ground beside it is
    double low_=0;              // how far from the middle of the body the eye is while it is under the level of the sea, else 0
    double now=0, pixel_=2*.3203/1440;      // the angle of a pixel choose() heard last
    bool calm_=false;               // nothing was missing in the last picture
    double swept=0; std::vector<std::pair<double,Key>> idle_;      // trim(): when it last went through the tiles; those out of the picture
    /// How near a tile of a level gives way to the next. Low over the ground a texel far off is seen edge on and may be larger: its
    /// height in the picture shrinks with eye / distance, and with it by the root of that both its sides may grow; mountains stand
    /// up, so the share has a floor, higher the farther off. A function of the level alone, or neighbours would tear.
    bool steep_=false;      // a folded body: its far ground stands up in front of the eye and is not seen edge on
    double split(int level, double radius, double pixel) const {
        const double full=radius*planet::kPi/2*std::ldexp(1.0,-level)/kGrid/pixel*fine*town;
        return full*std::clamp(std::sqrt(over/full),steep_ ? .55 : .14+rise*std::clamp(std::log2(full/1500)/4,0.0,1.0),1.0);
    }
    /// What the ground in front hides: for every direction around the eye the slope to the highest ground known there so far. Every
    /// tile is a draw or two, and a man on a plain had 1600 of 2100 behind the bulge of the planet and the nearest rise.
    /// Tiles must come from near to far; what is said to be hidden is hidden for certain.
    struct Skyline {
        static constexpr int kWays=512, kBands=26;
        /// How high the ground nearer than a band's own distance reaches, by direction. Ground hides only what lies wholly behind it:
        /// tiles come in the order of their centres, so the far end of a wide one is there before the near one beside it.
        std::array<std::array<float,kWays>,kBands> line{};
        static int band(double far) { return int(std::clamp(std::floor(2*std::log2(std::max(far,1.0)/8)),0.0,kBands-1.0)); }          // begins at 8*2^(band/2) m
        Vec up, x, y; double eye=0, radius=1, from=1e30; bool on=false;
        void open(Vec at, double r, double nearest) {
            on=true; for (auto& l:line) l.fill(-1e9f); eye=planet::length(at); radius=r; from=nearest; up=at*(1/eye);
            x=planet::normalize(planet::cross(std::fabs(up.y)<.9 ? Vec{0,1,0} : Vec{1,0,0},up)); y=planet::cross(up,x);
        }
        /// Slope from the eye to a point `high` over the radius, `far` metres away along the ground.
        double slope(double high, double far) const { const double t=std::min(far/radius,1.5), r=radius+high; return (r*std::cos(t)-eye)/std::max(r*std::sin(t),1e-3); }
        static std::size_t way(int i) { return std::size_t(((i%kWays)+kWays)%kWays); }
        static constexpr double kTurn=kWays/(2*planet::kPi);
        bool hides(Vec to, double reach, double high) const {
            const double d=planet::length(to), nearest=d-reach; if (!on || nearest<from) return false;
            double top=std::max(slope(high,nearest),slope(high,d+reach));
            if (radius+high<eye) { const double edge=std::acos((radius+high)/eye)*radius; if (edge>nearest && edge<d+reach) top=std::max(top,slope(high,edge)); }
            const double at=std::atan2(planet::dot(to,y),planet::dot(to,x)), half=std::asin(std::min(reach/d,1.0));
            const auto& before=line[std::size_t(band(nearest))]; for (int i=int(std::floor((at-half)*kTurn)), last=int(std::floor((at+half)*kTurn));i<=last;++i) if (before[way(i)]<top) return false;
            return true;
        }
        /// A tile that is drawn: its corners as seen from the eye and its lowest place.
        void add(Vec to, double reach, double low, const std::array<Vec,4>& corners) {
            const double d=planet::length(to), nearest=d-reach; if (!on || nearest<=0) return;
            const double at=std::atan2(planet::dot(to,y),planet::dot(to,x)); double a=0, b=0;
            for (const Vec& c:corners) { double w=std::atan2(planet::dot(c,y),planet::dot(c,x))-at; w-=2*planet::kPi*std::round(w/(2*planet::kPi)); a=std::min(a,w); b=std::max(b,w); }
            if (b-a>3) return;
            const float v=float(std::min(slope(low,nearest),slope(low,d+reach)));
            for (int i=int(std::ceil((at+a)*kTurn)), last=int(std::floor((at+b)*kTurn));i<last;++i) for (int b=band(d+reach)+1;b<kBands;++b) { auto& z=line[std::size_t(b)][way(i)]; z=std::max(z,v); }
        }
    } skyline;
    /// skirts: the walls under the rim that close the cracks between tiles.
    void mesh(gfx::Device& dev, const Shown& t, bool few=false, bool skirts=true) const {
        few|=t.far; const int by=few ? stride*2 : stride; const std::uint32_t q=std::uint32_t(kMesh*kMesh/4*6/(by*by)); dev.setIndexBuffer(few ? rough : ib);
        if (t.quarter<0) dev.drawIndexed(!skirts ? q*4 : few ? roughs : indices); else dev.drawIndexed(q,q*std::uint32_t(t.quarter));
    }
    /// Tiles in packs. One draw a tile is nothing for a card, but a browser hands every call over to another process, and mountains take a thousand tiles, each drawn
    /// three times: into the shadows, on the sheet, in the light. So tiles share their textures: a row of a picture for the knots, three layers of a stack for the
    /// pictures, and all of one pack with the same shader and the same mesh go in one draw as copies. A phone keeps to one draw a tile: it has few of them.
    /// Off unless GROUND_PACKS is in the environment: in Chrome on a Mac they won no frames, and a meadow took 34 s to load instead of 15 (docs/world-viewer.md).
    static constexpr int kPack=64, kOwn=7, kRows=128, kSmaller=7;      // copies a draw (a block has 16 KB for sure), numbers of four of a tile's own, tiles in a pack, sizes of a picture
    struct Pack { gfx::TextureHandle skins, knots; std::vector<int> free; };
    struct Copies { float turn[3][4], clip[16], place[4], season[4], cliff[4], own[kPack][kOwn][4]; };
    struct Pile { int pack, shape, sort; std::vector<const Shown*> tiles; };       // shape: which part of which mesh
    std::vector<Pack> packs_; bool packs=false; mutable std::vector<Pile> piles_; mutable std::size_t piled_=0, window_=0; mutable Copies copies_{}; std::vector<float> row_;
    bool open(gfx::Device& dev, Pack& p) {
        gfx::TextureDesc t; t.dimension=gfx::TextureDimension::Texture2DArray; t.width=t.height=kTexels; t.arrayLayers=kRows*3; t.mipLevels=smaller ? kSmaller : 1; t.label="ground, pictures"; p.skins=dev.createTexture(t);
        t={}; t.width=kKnots*2; t.height=kRows; t.format=gfx::PixelFormat::RGBA32F; t.filter=gfx::Filter::Nearest; t.label="ground, knots"; if (p.skins.valid()) p.knots=dev.createTexture(t);
        if (p.knots.valid()) { p.free.clear(); for (int i=kRows;i--;) p.free.push_back(i); return true; }
        if (p.skins.valid()) dev.destroyTexture(p.skins); p={}; return false;
    }
    void close(gfx::Device& dev, Pack& p) { dev.destroyTexture(p.skins); dev.destroyTexture(p.knots); p={}; }
    void knots(gfx::Device& dev, const Node& n) {
        n.laid=false; if (n.pack<0) { dev.updateBuffer(n.vb,n.knots.data(),n.knots.size()*sizeof(Knot)); return; }
        row_.assign(std::size_t(kKnots)*8,0.f); for (std::size_t i=0;i<std::size_t(kKnots);++i) std::memcpy(&row_[i*8],&n.knots[i],sizeof(Knot));
        dev.updateTexture(packs_[std::size_t(n.pack)].knots,0,n.row,kKnots*2,1,row_.data(),kKnots*32);
    }
    /// A place in the first pack that has one, so that the last ones empty out and go.
    bool pack(gfx::Device& dev, Node& n, const Sheet& s) {
        std::size_t at=0; while (at<packs_.size() && packs_[at].free.empty()) ++at;
        if (at==packs_.size()) { for (at=0;at<packs_.size() && packs_[at].skins.valid();) ++at; if (at==packs_.size()) packs_.push_back({}); if (!open(dev,packs_[at])) return false; }
        auto& p=packs_[at]; n.pack=int(at); n.row=p.free.back(); p.free.pop_back(); knots(dev,n); int layer=n.row*3;
        for (const auto* from:{s.form,s.look,s.kind}) {
            const void* level[12]; std::size_t size[12]; const int count=smaller ? std::min(shrunk(from,level,size),kSmaller) : (level[0]=from,1);
            for (int l=0;l<count;++l) { gfx::TextureUploadDesc u; u.mipLevel=l; u.arrayLayer=layer; u.width=u.height=kTexels>>l; u.rowPitchBytes=u.width*4; u.data=level[l]; if (!dev.updateTextureRegion(p.skins,u)) { unpack(dev,n); return false; } }
            ++layer;
        }
        return true;
    }
    void unpack(gfx::Device& dev, Node& n) {
        auto& p=packs_[std::size_t(n.pack)]; p.free.push_back(n.row); n.pack=-1;
        if (p.free.size()==std::size_t(kRows) && std::count_if(packs_.begin(),packs_.end(),[](const Pack& q) { return !q.free.empty(); })>1) close(dev,p);
    }
    /// Puts a tile to those it can be drawn with; sort: the caller's own, its shader. Whatever comes after apart() is drawn after all that came before.
    void heap(const Shown& t, bool few, bool skirts, int sort=0) const {
        few|=t.far; const int shape=(few ? 8 : 0)+(t.quarter<0 ? skirts ? 5 : 4 : t.quarter);
        for (std::size_t i=piled_;i-->window_;) { auto& p=piles_[i]; if (p.pack==t.node->pack && p.shape==shape && p.sort==sort) { p.tiles.push_back(&t); return; } }
        if (piled_==piles_.size()) piles_.emplace_back(); auto& p=piles_[piled_++]; p.pack=t.node->pack; p.shape=shape; p.sort=sort; p.tiles.clear(); p.tiles.push_back(&t);
    }
    void apart() const { std::stable_sort(piles_.begin()+std::ptrdiff_t(window_),piles_.begin()+std::ptrdiff_t(piled_),[](const Pile& a, const Pile& b) { return a.sort<b.sort; }); window_=piled_; }
    /// Draws all piles and forgets them. first: the slot of the stack; own(tile, misc): what the pass changes there; turn(sort): sets another shader.
    template<class Own, class Turn> void lay(gfx::Device& dev, int first, const mat4* clip, const Own& own, const Turn& turn) const {
        apart(); int sort=-1; auto& c=copies_;
        for (std::size_t i=0;i<piled_;++i) {
            const auto& p=piles_[i]; if (p.sort!=sort) { sort=p.sort; turn(sort); }
            const auto& k=packs_[std::size_t(p.pack)]; dev.setTexture(first,k.skins); dev.setTexture(first+1,k.knots);
            const bool few=p.shape&8; const int part=p.shape&7; const std::uint32_t q=std::uint32_t(kMesh*kMesh/4*6)/(few ? 4 : 1); dev.setIndexBuffer(few ? rough : ib);
            for (std::size_t from=0;from<p.tiles.size();from+=kPack) {
                const std::size_t n=std::min(p.tiles.size()-from,std::size_t(kPack)); const auto& a=p.tiles[from]->u;
                std::memcpy(c.turn,a.turn,sizeof c.turn); std::memcpy(c.clip,clip ? clip->m : a.clip,sizeof c.clip); std::memcpy(c.place,a.place,sizeof c.place); std::memcpy(c.season,a.season,sizeof c.season); std::memcpy(c.cliff,a.cliff,sizeof c.cliff);
                for (std::size_t j=0;j<n;++j) {
                    const auto& t=*p.tiles[from+j]; auto& o=c.own[j]; std::memcpy(o[0],t.u.offset,16); std::memcpy(o[1],t.u.centre,16); std::memcpy(o[2],t.u.across,16); std::memcpy(o[3],t.u.along,16); std::memcpy(o[4],t.u.misc,16);
                    for (int l=0;l<3;++l) o[5][l]=t.u.turn[l][3]; o[5][3]=float(t.node->row); std::memcpy(o[6],t.u.beds,16); own(t,o[4]);
                }
                dev.setUniforms(0,&c,sizeof c);
                dev.drawIndexed(part==5 ? few ? roughs : indices : part==4 ? q*4 : q,part<4 ? q*std::uint32_t(part) : 0,0,std::uint32_t(n));
            }
        }
        piled_=window_=0;
    }
    static constexpr std::size_t kFine=12;      // tiles of a phone's picture that keep their whole mesh
    static constexpr int kFinest=26;     // on a planet as large as Venus steps of one millimetre
    std::uint64_t sewn_=0; bool welded_=false; Vec seamEye_;      // weld(): what lay near by then, and whether anything had to be closed
    std::uint32_t picture_=0, before_=~0u; Vec eye_; double then_=0; std::unordered_map<int,double> times_; std::unordered_map<int,std::pair<std::uint32_t,Vec>> pictures_;      // by body: the last picture of its ground and the eye it was chosen for, times_: and when
    std::vector<Key> came_;     // tiles that came since the last picture was chosen
    double doubt_=2;            // metres between the heights of a tile and of the one it lies in, the most of late
    /// m between two texels. The packed heights that drafts are made of know nothing narrower than some three hundred metres and are up to forty metres off in
    /// mountains: up to this mesh the ground in the picture is all of drafts or all in full, or walls of tens of pixels stand between its tiles.
    static constexpr double kDraft=170;
    /// How far up that rule goes, by body. On a plain drafts fit, and there only the finest ground has to be here before tiles in full take their places.
    std::unordered_map<int,double> apart_;
    double mixing() const { return stride>1 ? 6 : kDraft; }     // a phone has no room for a second set of all those tiles beside their drafts
    int blind_=4;               // levels guessed ahead
    std::vector<Node> graves_;  // what drafts leave behind, until a device is at hand
    double lacks_=0, rough_left_=0; static constexpr double kDraftShare=.3;      // of the picture scout() looks at: tiles that are not here, drafts whose own heights are not
    double flew_=-1e9;          // when a flight last asked for the ground at its end, scout()
    std::unordered_map<int,bool> rough_;        // by body: its fine ground in the picture is of drafts
    bool ahead_=false, beside_=false, twin_=false;     // choosing for the end of a flight; the last tile that came waits beside its draft; or was not taken
    static constexpr double kSure=.7;   // of the way at which a tile gives way to finer ones: nearer than that it is surely only stepped over
    double over=1e9;            // metres from the eye to the ground
    bool stark=false;           // no air that could be seen lies over the body near by: its shadows are drawn from every height (SunShade::shown)
    static void put(float* f, float3 v, float w) { f[0]=v.x; f[1]=v.y; f[2]=v.z; f[3]=w; }
public:
    std::vector<Wish> wishes;
    std::function<bool(int body, Vec dir, double round)> roofed;      // whether a city laid over all the land hides the ground there and `round` metres about it: such a tile is not drawn
    /// How many points of the ground a pixel gets, at least, before a tile is split. At 1.25 the mean was over three a pixel:
    /// a thousand tiles on the screen, most of a minute for the workers, and no difference to the eye.
    bool smaller=true;              // pictures of tiles with their smaller ones; the card of a test has none
    int stride=1;                   // of the mesh: 2 draws every second knot, a quarter of the triangles. Set before init()
    /// Pixels a square of the mesh must be wide on the screen, or every second knot is left out. The card works on blocks of two by two
    /// pixels: triangles of four pixels cost the long shader of the ground two or three times over. Light and grain come from the textures. 0: never.
    double coarse=5;
    /// Share of the sides of the picture that a card which is behind draws (Tempo::share()): the relief is as fine as those pixels show it. At half of them there were more triangles than pixels.
    double share=1;
    /// Metres: whoever is lower than this gets the ground of this height. An eye at one centimetre sees all but its own feet edge on, at
    /// the Moon 111 tiles do instead of the 142 of an eye taken for 1.5 m high. `rise`: how much sooner far ground is split, for mountains stand up.
    double stand=.5, rise=.41;
    double town=1;                  // between houses a coarser ground does: streets lie on it, its heights are measured every thirty metres
    double fine=.9;
    int wanted=0, have=0;
    /// Ground that went up or down since the last picture: metres from the eye to it, and how many at most (SunShade::late).
    struct Stir { double away, by; };
    struct View { std::vector<Shown> tiles; Air air; Frame frame; bool sea=false, layered=false; gfx::TextureHandle photo, season; float year[4]{}; float ago=0; std::vector<Stir> stirred; };   // layered: the sea layer draws its water
    /// The ground as it is drawn in this very frame: the same triangles, turned into their parents' as far as the vertex shader turns them.
    /// Whoever stands on it by height() of the worker's relief sinks into a coarse tile or hangs over it.
    struct Floor {
        const View* view=nullptr; Vec eye; double unit=1; int by=1; mutable const Shown* last=nullptr;        // by: Ground::stride
        /// Height over the radius along a direction of the body; `normal` of the triangle there.
        bool height(Vec dir, double radius, double& out, Vec* normal=nullptr) const {
            double a, b; const int face=planet::faceOf(dir,a,b); a=(a+1)/2; b=(b+1)/2;
            const auto in=[&](const Shown& s) { const auto& t=s.node->tile; if (t.face!=face) return false; const double k=std::ldexp(1.0,t.level), x=a*k-t.x, y=b*k-t.y; return x>=0 && y>=0 && x<=1 && y<=1 && (s.quarter<0 || (x>=.5)+2*(y>=.5)==s.quarter); };
            if (view && !view->tiles.empty() && view->tiles.front().node->folded) return false;      // the ground of a folded body is asked by rays
            if (!last || !in(*last)) { last=nullptr; if (view) for (const auto& s:view->tiles) if (in(s)) { last=&s; break; } if (!last) return false; }
            const auto& n=*last->node; const double k=std::ldexp(1.0,n.tile.level), u=std::clamp(a*k-n.tile.x,0.0,1.0)*kMesh, v=std::clamp(b*k-n.tile.y,0.0,1.0)*kMesh; const int i=std::min(int(u)/by*by,kMesh-by), j=std::min(int(v)/by*by,kMesh-by); const double end=double(last->u.along[3])*unit;
            const auto knot=[&](int p, int q) { const auto& t=n.knots[std::size_t(q*(kMesh+1)+p)]; const Vec at=n.centre+Vec{t.at[0],t.at[1],t.at[2]}; const double far=planet::length(at-eye), e=std::clamp((far-end*.72)/(end*.25),0.0,1.0); return at+planet::normalize(at)*(t.morph*(e*e*(3-2*e))+t.was*double(last->u.misc[0]>1.5f ? 1.f : last->u.misc[0])); };
            const Vec p=knot(i,j), r=knot(i+by,j+by), q=u-i>=v-j ? knot(i+by,j) : knot(i,j+by); Vec m=planet::cross(q-p,r-p); const double along=planet::dot(m,dir); if (std::fabs(along)<1e-12) return false;
            out=planet::dot(m,p)/along-radius+n.raised; if (normal) { m=planet::normalize(m); *normal=planet::dot(m,dir)<0 ? m*-1. : m; } return true;
        }
    };

    /// A phone's plain ground is the short one: no other is drawn from above two hundred kilometres, nor over land with air.
    std::string text(std::string s, int first=1) const { return packs ? packed(std::move(s),first) : s; }
    static std::string fresh() { return std::string("#if defined(WET)&&!defined(VOID)&&defined(NEAR)\n")+kFreshBedGlsl+"#endif\n"+kFreshGlsl; }
    static std::string plain(bool lean) { return lean ? head()+words(kWet)+Forest::groundGlsl(4)+"#define LAND_FAR 1\n"+crag+lifeHigh+landFar : head()+"#define WET 1\n"+Forest::groundGlsl(4)+mariaGlsl()+crag+lifeHigh+fresh()+land+kFreshMain+landLast; }
    bool init(gfx::Device& dev, bool lean=false) {
        lean_=lean; packs=stride==1 && std::getenv("GROUND_PACKS") && dev.supportsTextureDimension(gfx::TextureDimension::Texture2DArray); if (packs) { packs_.assign(1,{}); if (!open(dev,packs_[0])) packs_.clear(), packs=false; }
        const auto v=text(vertex()), l=text(plain(lean)), w=text(head()+water);
        const std::string cast=std::string(block)+kPlaceGlsl+"void main() { vec3 up,s=knot(up); gl_Position=g_clip*vec4(g_misc.w>0.5?place(s):s,1.0); if(g_misc.w>0.5)sink(s,g_clip); }\n", deepEnd=dev.info().clipDepthZeroToOne ? "0.0" : "-1.0";
        // A hill nearer to the sun than its map begins still throws its shadow: it is pressed flat on that end. Not for a lamp, whose rays spread.
        const std::string dim=text(cast.substr(0,cast.rfind('}'))+"if(gl_Position.w==1.0&&g_misc.w<=0.5)gl_Position.z=max(gl_Position.z,"+deepEnd+"); }\n",0), night=text(cast,0);
        gfx::ShaderDesc d; d.glslVertex=v.c_str(); d.uniformSlots=kSunUniforms; d.textureSlots=kSunTextures;
        d.glslFragment=l.c_str(); d.label="World ground"; landShader=dev.createShader(d);
        d.glslFragment=w.c_str(); d.label="World water"; waterShader=dev.createShader(d);
        d.glslVertex=dim.c_str(); d.glslFragment="void main() {}\n"; d.uniformSlots=1; d.textureSlots=packs ? 2 : 0; d.label="World ground depth"; depthShader=dev.createShader(d);
        d.glslVertex=night.c_str(); d.glslFragment="layout(location=0) out vec4 o; void main() { o=vec4(0.0,0.0,0.0,1.0); }\n"; d.label="World ground in the dark"; darkShader=dev.createShader(d);
        if (!landShader.valid() || !waterShader.valid() || !depthShader.valid() || !darkShader.valid()) return false;
        const std::string bare=text(std::string(block)+kPlaceGlsl+R"(
out vec2 v_uv; out highp float v_high; out vec3 v_up; out highp vec3 v_pos; out highp vec3 v_place;
void main() {
    vec3 up,s=knot(up);v_up=up;v_pos=s;
    int k=gl_VertexID,m=41;
    ivec2 g=ivec2(k%m,k/m);
    if(k>=m*m) { int e=(k-m*m)/m,i=(k-m*m)%m;g=e==0?ivec2(i,0):e==1?ivec2(40,i):e==2?ivec2(40-i,40):ivec2(0,40-i); }
    v_uv=(vec2(g)*3.0+0.5)/121.0;v_high=g_turn[1].w>1.5?1e6:lifted-a_way.y;
    // A tile that turns into its parent sinks between the parent's knots to the chord of the sphere, kilometres from orbit. Over a sea to the knee that is no depth: it stood there as a lattice of spots.
    if(g_turn[2].w<0.0)v_high=lifted*(1.0-smoothstep(200.0,800.0,g_turn[0].w))-a_way.y;
    v_place=place(s); gl_Position=g_clip*vec4(v_place,1.0);
})",0);
        const char* bareF=R"(
uniform mediump sampler2D tex0; uniform mediump sampler2D tex1; uniform mediump sampler2D tex2;
in vec2 v_uv; in highp float v_high; in vec3 v_up; in highp vec3 v_pos;
layout(location=0) out highp vec4 o_sheet; layout(location=1) out vec4 o_marks;
#ifdef EXACT
// A sea to the knee: between the corners of a wide triangle place() is not where the ground is, and half a metre of water is lost in that. Here every point tells where the ray through it
// meets the plane of its triangle. The clouds read this too: a bed merely pushed back was a cliff to them along the foot of a giant wave, and they drew steps and pale patches there.
in highp vec3 v_place;
void exact() { highp vec3 across_=cross(dFdx(v_pos),dFdy(v_pos)),d=normalize(v_place); highp float l=length(v_pos),c=dot(across_,d),far_=abs(c)>1e-4*length(across_)?dot(across_,v_pos)/c:l;
    highp vec4 b=g_clip*vec4(place(d*clamp(far_,0.3*l,1.5*l)),1.0); gl_FragDepth=clamp(b.z/b.w*DEEP.x+DEEP.y,0.0,0.9999999); }
#endif
void main() {
#ifdef EXACT
    exact();
#endif
    vec4 form=texture(tex0,v_uv),look=texture(tex1,v_uv),kind=texture(tex2,v_uv); float lake=g_turn[1].w>0.5?0.0:min(kind.g,kind.a); kind.g-=lake;      // a lake is not ice
    // The texture knows the shore to a texel, the mesh knows the depths.
    float fine=(128.0/255.0-form.w)*2.0*SHORE;
    float high=abs(fine)<0.9*SHORE?fine:fine<0.0?min(v_high,fine):max(v_high,fine);
    // On a coarse tile a unit of the texture is hundreds of metres: water at all, and the mesh tells how much. Without this the
    // shelves were bare sand, tile by tile, and blinked as finer ones came.
    if(fine<0.0&&SHORE>800.0)high=clamp(v_high,min(fine,-13.0),-12.0);
    // A sea to the knee from pole to pole: rounded up to a unit it grew deeper and darker with each coarser level, tile by tile. The mesh knows it to a centimetre.
    if(g_turn[2].w<0.0&&fine<0.0){ float unit=2.0*SHORE/255.0; high=min(fine<-0.9*SHORE?v_high:clamp(v_high,fine-unit,fine+unit),-0.02); }
    // From afar a picture of the tile has it, finer than the mesh (Shoals::kWide: SHORE is twice the way between two heights).
    if(g_turn[2].w<0.0&&SHORE>10000.0){ high=min(-40.0*kind.b*kind.b,-0.02); kind.b=0.0; }
    if(g_beds.w>0.5)high=v_high-g_beds.z;      // an eye in fresh water: heights from its level, and the mesh is its bed (Ground::corners)
    else if(lake>0.5&&form.w>0.5)high=min(high,-20.0);      // deep enough for every layer to know: no streets, no stones on it
    o_sheet=vec4(look.rgb*look.rgb,clamp(high,-60000.0,59000.0));
    o_marks=vec4(kind.g,high<0.0&&lake<0.5?clamp(1.0-kind.r-kind.g-kind.b-kind.a,0.0,1.0)*(g_turn[2].w<0.0?smoothstep(-12.0,-2.0,high):smoothstep(-80.0,-30.0,high)):lake>0.004?0.0:form.z,look.a,1.0);      // under the sea: silt (SeaHost::murk); the ooze of the deep does not trouble the water, and over a sea to the knee it settles as soon as the waves no longer reach the bed
    // The sea takes only so much of this colour as the water is thick, while what was measured is all that comes back, and its light is weaker than that of the ground and of the
    // water of towns. 1.5 is measured on the lagoon of Venice, where both lie side by side: with it no edge shows between them.
    if(high<0.0&&g_misc.w<0.5){ float thick=o_marks.g; o_sheet.rgb*=1.0+(min(1.5/max(thick,0.01),2.2)-1.0)*smoothstep(0.0,0.3,thick); }
    if(g_beds.y>0.5&&lake>0.3) { highp vec3 way=v_pos*g_offset.w; if(kind.r<0.002)o_sheet.rgb=vec3(0.13,0.115,0.085);      // a lake of the Earth: the colour there is that of its water
        mat3 turn=mat3(g_turn[0].xyz,g_turn[1].xyz,g_turn[2].xyz); o_sheet.rgb=freshBed(g_place.xyz+way*g_offset.w*turn,normalize(v_up*turn),o_sheet.rgb,max(length(dFdx(way)),length(dFdy(way)))); }
    if(g_misc.w>0.5) {      // the lamp of a diver wants the normal, in the body's axes
        vec3 up=normalize(v_up),a=acrossAt(up),b=cross(up,a);
        vec2 q=(form.xy*(255.0/254.0)*2.0-1.0)*g_across.w;
        bool fresh=g_beds.y>0.5&&lake>0.3; if(fresh)q=vec2(0.0);      // what is the slope elsewhere is the way it runs
        vec3 n=a*q.x+b*q.y+up*sqrt(max(0.05,1.0-dot(q,q))); if(fresh){ highp vec3 s=cross(dFdx(v_pos),dFdy(v_pos)); n=normalize(s)*(dot(s,up)<0.0?-1.0:1.0); }
        mat3 turn=mat3(g_turn[0].xyz,g_turn[1].xyz,g_turn[2].xyz); n=normalize(n*turn);
        if(high<0.0&&!fresh){ highp vec3 way=v_pos*g_offset.w,m=g_place.xyz+way*g_offset.w*turn; seaMud(m,normalize(up*turn),max(length(dFdx(way)),length(dFdy(way))),-high,kind.b,o_sheet.rgb,n); }
        o_marks=vec4(n*0.5+0.5,1.0);
    }
})";
        const std::string bareFs=text(std::string("layout(std140) uniform U0 { vec4 g_turn[3]; vec4 g_offset; vec4 g_centre; vec4 g_across; vec4 g_along; vec4 g_misc; mat4 g_clip; vec4 g_place; vec4 g_season; vec4 g_cliff; vec4 g_beds; };\n#define SHORE g_turn[0].w\n")+kAcross+(stride>1 ? "uniform sampler2D tex3;\n#define MUD_SHEET tex3\n"+std::string(kMudPaintGlsl) : std::string(kMudGlsl))+kFreshNoiseGlsl+kFreshBedGlsl+bareF,0);
        d.glslVertex=bare.c_str(); d.glslFragment=bareFs.c_str(); d.uniformSlots=1; d.textureSlots=stride>1 ? 4 : 3; d.label="World ground sheet"; sheetShader=dev.createShader(d);
        kneeVertex=bare; kneeFragment=std::string("#define EXACT\n#define DEEP vec2(")+(dev.info().clipDepthZeroToOne ? "1.0,0.0" : "0.5,0.5")+")\n"+kPlaceGlsl+bareFs; kneeTextures=d.textureSlots;
        d.glslFragment="in highp float v_high; layout(location=0) out highp vec4 o_sheet; layout(location=1) out vec4 o_marks; void main() { o_sheet=vec4(vec3(0.1),clamp(v_high,-60000.0,59000.0)); o_marks=vec4(0.0,0.0,0.0,1.0); }\n";
        d.textureSlots=packs ? 2 : 0; d.label="World ground sheet, plain"; plainShader=dev.createShader(d);
        if (!sheetShader.valid() || !plainShader.valid()) return false;
        gfx::PipelineDesc p; p.shader=landShader; p.stride=sizeof(Knot); p.indexType=gfx::IndexType::UInt16;
        p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::Float3,12}; p.attrCount=2;
        if (packs) p.attrCount=0, p.stride=0;
        p.cull=gfx::CullMode::Back;
        landDesc=p; landPipe=dev.createPipeline(p);
        auto q=p; q.shader=waterShader; q.blend=gfx::BlendMode::Premultiplied; q.depthWrite=false; q.cull=gfx::CullMode::None; waterPipe=dev.createPipeline(q);
        kin[kWet]={landShader,landPipe,2};
        q=p; q.shader=sheetShader; q.colorFormat=gfx::PixelFormat::RGBA16F; q.colorAttachmentCount=2; q.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; sheetPipe=dev.createPipeline(q); kneeDesc=q; q.shader=plainShader; plainPipe=dev.createPipeline(q);
        q=p; q.shader=darkShader; darkPipe=dev.createPipeline(q);
        q=p; q.shader=depthShader; q.depthOnly=true; q.cull=gfx::CullMode::None; q.depthBiasConstant=8; q.depthBiasSlope=4; castPipe=dev.createPipeline(q);      // constant: steps of a depth over a kilometre and more, with two the ground at the feet lay in stripes of its own shadow under a high sun
        const std::uint8_t black[4]={0,0,0,255}; gfx::TextureDesc t; t.width=t.height=1; t.data=black; blank=dev.createTexture(t);
        if (stride>1) { const auto paint=paintMud(); t={}; t.width=t.height=kMudSide; t.repeat=t.mipmaps=true; t.data=paint.data(); t.label="mud"; mud=dev.createTexture(t); }
        const auto lattice=[&](int by, gfx::BufferHandle& to, std::uint32_t& count) {
            std::vector<std::uint16_t> k; constexpr int M=kMesh, S=M+1;
            const auto quad=[&](int a, int b, int c, int e) { for (int i:{a,b,e,a,e,c}) k.push_back(std::uint16_t(i)); };     // the diagonal a-e
            for (int c=0;c<4;++c) for (int j=(c>>1)*M/2;j<((c>>1)+1)*M/2;j+=by) for (int i=(c&1)*M/2;i<((c&1)+1)*M/2;i+=by) quad(j*S+i,j*S+i+by,(j+by)*S+i,(j+by)*S+i+by);     // quarter by quarter
            for (int e=0;e<4;++e) for (int i=0;i<M;i+=by) {
                const auto rim=[&](int n) { return e==0 ? n : e==1 ? n*S+M : e==2 ? M*S+M-n : (M-n)*S; };
                const int f=S*S+e*S;
                quad(f+i,f+i+by,rim(i),rim(i+by));
            }
            gfx::BufferDesc b; b.type=gfx::BufferType::Index; b.size=k.size()*2; b.data=k.data(); to=dev.createBuffer(b); count=std::uint32_t(k.size());
        };
        lattice(stride,ib,indices); lattice(stride*2,rough,roughs);
        return ib.valid() && landPipe.valid() && waterPipe.valid() && castPipe.valid() && sheetPipe.valid() && plainPipe.valid() && darkPipe.valid();
    }
    void warmHigh(gfx::Device& dev, int i) {
        if (!lean_ || Suns::many || highPipe[i].valid()) return;
        const auto v=text(vertex()), f=text(head()+words(kWet)+(i ? "#define ORBIT 1\n" : "#define HIGH 1\n")+Forest::groundGlsl(4)+"#define LAND_FAR 1\n"+crag+lifeHigh+landFar);
        gfx::ShaderDesc d; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.uniformSlots=5; d.textureSlots=13; d.label=i ? "World ground, orbit" : "World ground, high"; highShader[i]=dev.createShader(d);
        auto p=landDesc; p.shader=highShader[i]; const auto made=dev.createPipeline(p);
        if (highShader[i].valid() && made.valid() && dev.warmPipelineColorStatus(made,gfx::PixelFormat::RGBA16F)!=gfx::Device::PipelineColorWarmStatus::Failed) highPipe[i]=made;
    }
    /// Builds the shaders that tiles have asked for, one at a time, behind the picture. True when one has just become ready.
    bool warm(gfx::Device& dev, bool lean) {
        lean_=lean; bool done=false; dev.setDeferredShaderBuild(true);
        // What has never been asked for is not in the shaders: the seas of a young Moon, and on a phone the searchlight.
        if (((ages_ && !aged_) || (lamp_ && !lit_)) && building<0) {
            const bool all=lamp_ && !lit_ && lean, young=ages_ && !aged_; aged_|=ages_; lit_|=lamp_; for (int i=0;i<kKinds;++i) if ((all || (young && (i&kVoid))) && kin[std::size_t(i)].state>1) { auto& n=kin[std::size_t(i)]; if (n.pipe==landPipe) { if (all) n={}; continue; } if (n.pipe.valid()) dev.destroyPipeline(n.pipe); if (n.shader.valid()) dev.destroyShader(n.shader); n={}; }
        }
        if (building<0) {
            for (const int k:{int(kNear),kNear|kVoid}) for (int i=0;i<kKinds && building<0;++i) if ((asks>>i&1) && kin[std::size_t(i)].state==0 && !(i&kGrains) && (i&(kNear|kVoid))==k) building=i;      // what covers most of the picture first
            for (int i=0;i<kKinds && building<0;++i) if ((asks>>i&1) && kin[std::size_t(i)].state==0) building=i;
            asks=0;
            if (building>=0) {
                const int k=building; auto& n=kin[std::size_t(k)];
                const auto v=text(vertex()), f=text(lean && !lit_ && !(k&(kNear|kVoid)) ? head()+words(k)+Forest::groundGlsl(4)+"#define LAND_FAR 1\n"+crag+lifeHigh+landFar : head()+words(k)+(lean ? lit_ ? "#define ICE_LEAN 1\n" : "#define ICE_LEAN 1\n#define LAMPLESS 1\n" : "")+(k&kFrost ? kIceGlsl : "")+((k&kNear) && !(k&kVoid) ? std::string(lean ? "#define SNOW_LEAN 1\n" : "")+kSnowGlsl+Prints::kGlsl : std::string())+(k&kNear ? Macro::glsl(9,3,lean,k&kGrains) : std::string())+Forest::groundGlsl(4)+(k&kVoid ? aged_ ? mariaGlsl() : "#define YOUNG 1\n" : std::string())+crag+lifeHigh+fresh()+land+kFreshMain+landLast);
                gfx::ShaderDesc d; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.uniformSlots=kSunUniforms; d.textureSlots=kSunTextures; d.label=k&kNear ? "World ground, close" : "World ground"; n.shader=dev.createShader(d);
                auto p=landDesc; p.shader=n.shader; n.pipe=dev.createPipeline(p); n.state=n.shader.valid() && n.pipe.valid() ? 1 : 3;
            }
        }
        if (building>=0) {
            auto& n=kin[std::size_t(building)]; using S=gfx::Device::PipelineColorWarmStatus;
            if (n.state==1) if (const auto s=dev.warmPipelineColorStatus(n.pipe,gfx::PixelFormat::RGBA16F); s!=S::Pending) n.state=s==S::Ready ? 2 : 3;
            if (n.state!=1) { done=true; broken|=n.state==3; n.since=now; tried&=~(1u<<building); building=-1; }
        }
        dev.setDeferredShaderBuild(false);
        return done;
    }
    /// Several suns from now on (Suns.h): every shader anew, the plain one at once, the others as tiles ask.
    bool suns(gfx::Device& dev) {
        const auto drop=[&](gfx::ShaderHandle& s, gfx::PipelineHandle& p) { if (p.valid()) dev.destroyPipeline(p); if (s.valid()) dev.destroyShader(s); p={}; s={}; };
        dev.waitIdle(); for (auto& n:kin) { if (n.pipe.valid() && !(n.pipe==landPipe)) drop(n.shader,n.pipe); n={}; } drop(landShader,landPipe); building=-1; asks=tried=0;
        const auto v=text(vertex()), l=text(plain(lean_)); gfx::ShaderDesc d; d.glslVertex=v.c_str(); d.glslFragment=l.c_str(); d.uniformSlots=kSunUniforms; d.textureSlots=kSunTextures; d.label="World ground"; landShader=dev.createShader(d);
        landDesc.shader=landShader; landPipe=dev.createPipeline(landDesc); kin[kWet]={landShader,landPipe,2}; return landShader.valid() && landPipe.valid();
    }
    std::uint32_t version() const { return epoch; }       // another one whenever a tile has come or gone
    bool bare() const { return lean_ && ((asks&0xf0f0f0f0u) || building>=0); }      // a phone lacks a shader for a body without air: the plain one is for the Earth
    void lamp(bool on) { lamp_|=on; }                 // the searchlight is on
    bool failed() const { return broken; }
    std::vector<std::uint8_t> small_;
    double above=1e9;       // of the eye over the ground, m. Beside a mountain a wide tile seems to hold the eye: at two kilometres over a valley the Alps asked for single grains
    bool blunt=false;       // the driver holds the page for every shader: fewer of them, each for more tiles (a landing on the Earth took nine)
    /// The shader of a ground seen from near will be needed here soon: true while it is still to be built.
    bool close(bool airy) const { if (!airy) return false; const int k=few(kNear); if (kin[std::size_t(k)].state==0) asks|=1u<<k; return kin[std::size_t(k)].state<2; }
    bool warming() const { return building>=0; }      // the driver works on a shader of the ground
    std::size_t spare=800;                             // with fewer tiles than this the ones beside the picture come too, for the next turn of the head
    static constexpr double kAwash=.12;                // m under the still sea: no ground of such a body is drawn higher, whatever it turns from
    int shoal=-1;                                      // the body whose sea is knee-deep all over (planet/Shoals.h): there a unit of the texture is more water than there is, and the mesh tells the depth
    int keeps=4;                                       // trim(): out of the picture the ground stays down to this level, for the way back
    const Prints* prints=nullptr;                      // what feet have left in the snow
    double least=.002;                                 // m between two points of the finest tiles
    bool thrifty=false;                                // a phone: a tile beside the picture ages like any other out of it, also when its sisters are drawn
    std::size_t loaded=0;                              // tiles that are here, as of the last sweep of trim()
    static_assert(kMesh==40 && kGrid==120,"the shaders of the ground know these numbers");
    void begin(double seconds) { now=seconds; wishes.clear(); calm_=have>=wanted; wanted=have=0; gather(); }

    // A picture of a tile with its smaller ones. The card of a phone draws those one after another, twenty-odd passes for every tile that comes, and a
    // landing took 200 ms a picture between 100 and 10 km; averaged here they are only copied.
    gfx::TextureHandle skin(gfx::Device& dev, const std::uint8_t* from) {
        gfx::TextureDesc t; t.width=t.height=kTexels; t.data=from; if (!blunt) { t.mipmaps=smaller; return dev.createTexture(t); }
        const void* level[12]; std::size_t size[12]; const int n=shrunk(from,level,size);
        t.data=nullptr; t.levelCount=t.mipLevels=n; t.levelData=level; t.levelSize=size; return dev.createTexture(t);
    }
    /// All sizes of a picture, down to one texel; they stay in `small_` until the next.
    int shrunk(const std::uint8_t* from, const void** level, std::size_t* size) {
        level[0]=from; size[0]=std::size_t(kTexels)*kTexels*4; int n=1, at=0; small_.resize(std::size_t(kTexels)*kTexels*2);
        for (int side=kTexels;side>1;++n) {
            const auto* src=static_cast<const std::uint8_t*>(level[n-1]); const int half=side/2; auto* dst=small_.data()+at;
            // An odd side is shared out evenly: three texels to each, the outer ones in parts.
            const auto weights=[&](int i, std::uint32_t* w) { if (side&1) w[0]=std::uint32_t(half-i), w[1]=std::uint32_t(half), w[2]=std::uint32_t(i+1); else w[0]=w[1]=1, w[2]=0; };
            const std::uint32_t whole=side&1 ? std::uint32_t(side) : 2u, area=whole*whole;
            for (int y=0;y<half;++y) { std::uint32_t v[3]; weights(y,v); const std::uint8_t* row[3]={src+std::size_t(2*y)*side*4,src+std::size_t(2*y+1)*side*4,src+std::size_t(std::min(2*y+2,side-1))*side*4};
                for (int x=0;x<half;++x) { std::uint32_t u[3]; weights(x,u); const int far=std::min(2*x+2,side-1)*4;
                    for (int c=0;c<4;++c) { std::uint32_t sum=0; for (int j=0;j<3;++j) sum+=v[j]*(u[0]*row[j][8*x+c]+u[1]*row[j][8*x+4+c]+u[2]*row[j][far+c]); dst[(std::size_t(y)*half+x)*4+c]=std::uint8_t((sum+area/2)/area); } } }
            level[n]=dst; size[n]=std::size_t(half)*half*4; at+=half*half*4; side=half;
        }
        return n;
    }
    /// radius: the scene's of that body, 0: the map's own. The map's own may differ by a hundred metres, as that of Mars does, and all heights here are over the scene's.
    void take(gfx::Device& dev, const Key& key, const Sheet& s, double radius=0) {
        auto& n=nodes[key]; ++epoch;
        bury(dev); beside_=false; twin_=n.ready && !n.stale && (!n.draft || n.next); if (twin_) return;
        const bool timed=n.ready && n.stale && n.due>=0 && !n.folded; if (timed || (n.ready && !n.stale && n.tile.side(planet::length(n.centre))/kGrid<=kDraft)) { if (n.next) graves_.push_back(std::move(*n.next)); n.next=std::make_unique<Node>(); beside_=true; n.asked=-1; if (timed) n.stale=false; build(dev,*n.next,key,s,radius); if (!n.next->ready) { free(dev,*n.next); n.next.reset(); } came_.push_back(key); return; }
        const bool again=n.ready; n.draft=false; ++n.made; if (again) { free(dev,n); n.stale=false; }
        build(dev,n,key,s,radius); if (!again) n.born=born_=now; n.seen=now; came_.push_back(key);
    }
    /// A tile that has come in full tells the ones it lies in how high and how low it stands, and hears it from the ones that lie in it. Drafts do not:
    /// one that stands too near the eye would have finer ones asked for that nobody sees. Any tile shows how far drafts are off.
    void embrace(Key k) {
        const auto found=nodes.find(k); if (found==nodes.end() || !found->second.ready || found->second.folded) return;
        Node& n=found->second.next ? *found->second.next : found->second;
        for (int c=0;c<4;++c) if (const auto i=nodes.find({k.body,k.face,k.level+1,2*k.x+(c&1),2*k.y+(c>>1)}); i!=nodes.end() && i->second.ready && !i->second.draft) { n.bottom=std::min(n.bottom,i->second.bottom); n.top=std::max(n.top,i->second.top); }
        if (const auto i=nodes.find({k.body,k.face,k.level-1,k.x>>1,k.y>>1}); k.level>0 && n.tile.side(planet::length(n.centre))/kGrid<=kDraft && i!=nodes.end() && i->second.ready) {
            const auto tall=[](const Node& t, int x, int y) { const auto& a=t.knots[std::size_t(y*(kMesh+1)+x)].at; return planet::length(t.centre+Vec{a[0],a[1],a[2]}); };
            doubt_=std::clamp(std::fabs(tall(n,kMesh/2,kMesh/2)-tall(i->second,kMesh/4*(1+2*(k.x&1)),kMesh/4*(1+2*(k.y&1)))),doubt_*.995,60.);
        }
        if (n.draft) return;
        for (const double low=n.bottom, high=n.top;k.level>0;) {
            k={k.body,k.face,k.level-1,k.x>>1,k.y>>1}; const auto i=nodes.find(k); if (i==nodes.end() || !i->second.ready) return;
            auto& u=i->second; if (u.next) { u.next->bottom=std::min(u.next->bottom,low); u.next->top=std::max(u.next->top,high); } else if (u.bottom<=low && u.top>=high) return;
            u.bottom=std::min(u.bottom,low); u.top=std::max(u.top,high);
        }
    }
    void build(gfx::Device& dev, Node& n, const Key& key, const Sheet& s, double radius) {
        n.tile={key.face,key.level,key.x,key.y};
        n.centre={s.centre[0],s.centre[1],s.centre[2]}; n.across={s.across[0],s.across[1],s.across[2]}; n.along={s.along[0],s.along[1],s.along[2]};
        float shift=radius<=0 ? 0 : float(planet::length(n.centre)-(double(s.low)+s.high)/2-radius);
        n.folded=s.folded>0; n.balls.clear(); if (n.folded) shift=0;
        n.reach=s.reach; n.low=n.bottom=s.low+shift; n.high=n.top=s.high+shift; n.slope=s.slope; n.own=s.seen; n.beds=s.beds; n.mire=s.mire;
        n.knots.assign(s.knots,s.knots+kKnots); n.moved=n.dirty=n.laid=false; n.rise=0; n.plain.clear(); if (!n.folded && std::any_of(std::begin(s.deep),std::end(s.deep),[](float d) { return d>.02f; })) n.deep.assign(std::begin(s.deep),std::end(s.deep)); else n.deep.clear();
        if (n.deep.empty()) n.murk.clear(); else n.murk.assign(std::begin(s.murk),std::end(s.murk));
        n.pit=n.sill=0; if (!n.deep.empty()) { const auto [least,most]=std::minmax_element(n.deep.begin(),n.deep.end()); n.pit=std::max(*most,0.f); n.sill=std::max(*least,0.f); }
        if (packs) n.ready=pack(dev,n,s);
        else {
            gfx::BufferDesc b; b.size=sizeof s.knots; b.data=s.knots; n.vb=dev.createBuffer(b);
            n.form=skin(dev,s.form); n.look=skin(dev,s.look); n.kind=skin(dev,s.kind); n.ready=n.vb.valid() && n.form.valid() && n.look.valid();
        }
        n.sunk=!n.folded && n.low<0 && std::any_of(n.knots.begin(),n.knots.begin()+(kMesh+1)*(kMesh+1),[&](const Knot& k) { return k.sea<0 && planet::length(n.centre+Vec{k.at[0],k.at[1],k.at[2]})<radius; });
        n.coast=s.coast>0; std::copy(s.water,s.water+7,n.water);
        n.wood=false; for (int i=0;i<kTexels*kTexels && !n.wood;++i) n.wood=s.form[i*4+2]>3;       // under .02 macroGround() lays no wood
        n.snow=n.lake=false; for (int i=0;i<kTexels*kTexels && !(n.snow && n.lake);++i) { const bool lake=s.knots[0].sea>-9e5f && s.kind[i*4+1]>127 && s.kind[i*4+1]==s.kind[i*4+3] && s.form[i*4+3]>127; n.lake|=lake; n.snow|=(s.kind[i*4+1]>0 && !lake) || s.look[i*4+3]>1; }
        for (int j=0;j<=kWhite;++j) for (int i=0;i<=kWhite;++i) n.white[std::size_t(j*(kWhite+1)+i)]=s.look[std::size_t((j*kGrid/kWhite*kTexels+i*kGrid/kWhite)*4+3)];
        for (int j=0;j<=kWhite;++j) for (int i=0;i<=kWhite;++i) { const auto to=std::size_t(j*(kWhite+1)+i)*4, from=std::size_t(j*kGrid/kWhite*kTexels+i*kGrid/kWhite)*4; std::copy(s.kind+from,s.kind+from+4,n.lies.begin()+std::ptrdiff_t(to)); }
    }
    /// The tile in full takes the place of its draft. What it leaves is let go at the next chance: there is no device at hand here.
    void swap(Node& n) {
        auto full=std::move(n.next); full->asked=n.asked; full->stale=n.stale; full->born=n.born; full->seen=n.seen; full->opened=n.opened; full->made=n.made+1; full->shown=n.shown; full->parts=n.parts; full->end=n.end; full->split=n.split; full->due=n.later; full->since=n.since;
        // Both have the same knots: the new one starts where the draft stood.
        if (n.shown && !n.folded && n.shown==before_) {
            for (int i=0;i<(kMesh+1)*(kMesh+1);++i) {
                const auto &a=n.knots[std::size_t(i)]; auto& b=full->knots[std::size_t(i)]; const Vec p=n.centre+Vec{a.at[0],a.at[1],a.at[2]}, q=full->centre+Vec{b.at[0],b.at[1],b.at[2]};
                b.was=float(planet::length(p)+a.morph*turned(p,eye_,n.end)+a.was*double(n.fade)+n.raised-planet::length(q)-b.morph*turned(q,eye_,n.end));
            }
            bool fell=false; for (int i=0;i<(kMesh+1)*(kMesh+1) && !fell;++i) { const auto& b=full->knots[std::size_t(i)]; const double at=planet::length(full->centre+Vec{b.at[0],b.at[1],b.at[2]}); fell=falls(at+b.was,at); }
            if (fell) for (int i=0;i<(kMesh+1)*(kMesh+1);++i) full->knots[std::size_t(i)].was=0;
            hem(*full); full->fade=1; full->born=then_; born_=now;
        }
        graves_.push_back(std::move(n)); n=std::move(*full); ++epoch;
    }
    /// Seconds in which two thirds of the way are gone, and all of it. The way that is left shrinks by the same share at any moment: neighbours that came one
    /// after another keep together, for the later one starts where the earlier one is. By any other law a step stands between them on the way.
    static constexpr double kTurn=.22, kTurned=1.5;
    /// A diver who is there before the bed is has the first, coarse one over the head, a hundred metres off in a deep hole. The true one is
    /// simply there then: on its way down it would sweep through the eye. Distances from the middle of the body; under the level of the sea only.
    bool falls(double from, double to) const { return from>low_ && to<low_ && from-to>10; }
    double young(const Node& n) const { const double t=now-n.born; return t>=kTurned ? 0 : t<=0 ? 1 : std::exp(-t/kTurn); }
    /// How far a knot has turned into the parent's mesh: as in the vertex shader.
    static double turned(Vec at, Vec eye, double end) { const double e=std::clamp((planet::length(at-eye)-end*.72)/(end*.25),0.0,1.0); return e*e*(3-2*e); }
    /// The skirt goes with the edge it hangs on; in the order of Worker.cpp.
    static void hem(Node& n) {
        constexpr int S=kMesh+1; int at=S*S; const auto was=[&](int i, int j) { n.knots[std::size_t(at++)].was=n.knots[std::size_t(j*S+i)].was; };
        for (int i=0;i<S;++i) was(i,0); for (int i=0;i<S;++i) was(kMesh,i); for (int i=0;i<S;++i) was(kMesh-i,kMesh); for (int i=0;i<S;++i) was(0,kMesh-i);
        n.moved=n.dirty=true;
    }
    /// Height over the radius of a tile as it was last drawn, where the ray `dir` goes through it; u, v: 0 to 1 across it.
    bool through(const Node& n, double u, double v, Vec dir, Vec eye, double radius, double& out, bool past=false) const {
        u*=kMesh; v*=kMesh; const int by=stride, p=std::clamp(int(u)/by*by,0,kMesh-by), q=std::clamp(int(v)/by*by,0,kMesh-by);
        const auto knot=[&](int g, int h) { const auto& t=n.knots[std::size_t(h*(kMesh+1)+g)]; const Vec at=n.centre+Vec{t.at[0],t.at[1],t.at[2]}; return at+planet::normalize(at)*(t.morph*turned(at,eye,n.end)+t.was*double(past ? n.faded : n.fade)); };
        const Vec o=knot(p,q), r=knot(p+by,q+by), s=u-p>=v-q ? knot(p+by,q) : knot(p,q+by), m=planet::cross(s-o,r-o); const double along=planet::dot(m,dir); if (std::fabs(along)<1e-12) return false;
        out=planet::dot(m,o)/along-radius+(past ? n.lifted : n.raised); return true;
    }
    /// A tile takes a place in the picture. It starts as the ground that was drawn there in the last one, finer or coarser, draft or whole, and turns into
    /// itself little by little: tiles come from other pieces of the survey than those they replace, and each one knocked the ground and the eye over it.
    void arrive(Node& n, const Key& k, Vec eye, double R, double pixel, std::uint32_t before) {
        const auto stood=[&](const Node& w) { return !w.ready ? 0 : w.shown==before ? w.parts : w.shown==picture_ ? w.had : 0; };
        std::array<const Node*,kFinest+1> over{}; for (int l=0;l<=k.level;++l) { const int d=k.level-l; const auto i=nodes.find({k.body,k.face,l,k.x>>d,k.y>>d}); if (i!=nodes.end() && stood(i->second)) over[std::size_t(l)]=&i->second; }
        constexpr int S=kMesh+1; float was[S*S]; bool known[S*S]; int many=0; double most=0; const Node* last=nullptr; bool strange=false, fell=false;
        for (int j=0;j<S;++j) for (int i=0;i<S;++i) {
            const auto c=std::size_t(j*S+i); const auto& t=n.knots[c]; const Vec at=n.centre+Vec{t.at[0],t.at[1],t.at[2]}; const double tall=planet::length(at); const Vec dir=at*(1/tall);
            const double q=std::ldexp(1.0,k.level); double a=0, b=0, h=0; known[c]=false; was[c]=0;
            const auto ask=[&](const Node& w) { const double m=std::ldexp(1.0,w.tile.level), u=a*m-w.tile.x, v=b*m-w.tile.y; if (u<0 || v<0 || u>1 || v>1 || !(stood(w)>>((u>=.5)+2*(v>=.5))&1)) return false; last=&w; return known[c]=through(w,u,v,dir,eye_,R,h,w.shown==picture_); };
            const auto look=[&](double u, double v) {
                a=(k.x+u)/q; b=(k.y+v)/q; if (a<=0 || b<=0 || a>=1 || b>=1) return; bool found=last && ask(*last);
                for (int l=k.level;l>=0 && !found;--l) if (over[std::size_t(l)]) found=ask(*over[std::size_t(l)]);
                for (int l=0;l<=kFinest && !found;++l) { if (l<=k.level && !strange) { l=k.level; continue; } const double m=std::ldexp(1.0,l); const auto w=nodes.find({k.body,k.face,l,int(a*m),int(b*m)}); if (w==nodes.end()) break; if (stood(w->second)) found=ask(w->second); }
            };
            constexpr double in=1e-6; const double x=double(i)/kMesh, y=double(j)/kMesh; strange=false; look(std::clamp(x,in,1-in),std::clamp(y,in,1-in));
            // Nothing was drawn here, it has just come into sight: at the edge it goes with the tile beside it.
            if (!known[c] && (i%kMesh==0 || j%kMesh==0)) { strange=true; look(i==0 ? -in : i==kMesh ? 1+in : x,j==0 ? -in : j==kMesh ? 1+in : y); }
            if (!known[c]) continue;
            fell|=falls(R+h,tall);
            was[c]=float(h+R-tall-t.morph*turned(at,eye,n.end)-n.raised); ++many; most=std::max(most,std::fabs(double(was[c]))/std::max(planet::length(at-eye),1.));
        }
        if (!many) return;
        if (fell) { if (n.moved) { for (int c=0;c<S*S;++c) n.knots[std::size_t(c)].was=0; hem(n); n.plain.clear(); } n.rise=0; return; }
        if (most<pixel*.25 && !n.moved) return;
        // The rest goes with the nearest knots that know, less and less: at its other edges there may be tiles that have just come into sight as well.
        for (int turn=0;turn<2*S && many<S*S;++turn) {
            bool sure[S*S]; std::copy(known,known+S*S,sure);
            for (int j=0;j<S;++j) for (int i=0;i<S;++i) if (const int c=j*S+i; !sure[c]) {
                float sum=0; int n=0; const auto near=[&](bool in, int o) { if (in && sure[o]) { sum+=was[o]; ++n; } }; near(i>0,c-1); near(i<kMesh,c+1); near(j>0,c-S); near(j<kMesh,c+S);
                if (n) { was[c]=sum/n*.85f; known[c]=true; ++many; }
            }
        }
        // What was filled in from neighbours may be the height of a shoal over a hollow and go on past its edge: under a sea without land it would come out of the water.
        if (k.body==shoal) for (int c=0;c<S*S;++c) { const auto& t=n.knots[std::size_t(c)]; was[c]=std::min(was[c],float(R-kAwash-planet::length(n.centre+Vec{t.at[0],t.at[1],t.at[2]})-std::max(double(t.morph),0.)-n.raised)); }
        n.rise=0; for (int c=0;c<S*S;++c) { n.knots[std::size_t(c)].was=was[c]; n.rise=std::max(n.rise,std::fabs(double(was[c]))); }
        n.plain.clear();
        n.faded=1; n.lifted=n.raised; hem(n); n.born=then_; born_=now;      // of the last picture was the ground it starts from: the tiles beside it have gone on since then
    }
    /// After choose(), before anything is drawn: the card hears where the new tiles start from.
    void settle(gfx::Device& dev, const View& v) { for (const auto& s:v.tiles) if (s.node->dirty) { auto& n=const_cast<Node&>(*s.node); knots(dev,n); n.dirty=false; } }
    void bury(gfx::Device& dev) { for (auto& n:graves_) free(dev,n); graves_.clear(); }
    /// Made without its measured heights: stands until it comes anew.
    void poor(const Key& k) { if (const auto n=nodes.find(k); n!=nodes.end() && n->second.ready) { n->second.stale=true; n->second.asked=now; } }
    /// Came as a draft: it may be asked for in full as soon as somebody wants that.
    void draft(const Key& k) {
        const auto n=nodes.find(k); if (n==nodes.end() || !n->second.ready || twin_) return;        // twin_: it came second and was not taken
        if (beside_) { graves_.push_back(std::move(*n->second.next)); n->second.next.reset(); } n->second.draft=true; n->second.asked=-1;
    }
    /// The ground changed within `metres` of a place: tiles of a step up to `coarsest` are asked again.
    void renew(int body, Vec dir, double R, double metres, double coarsest) {
        if (folds(body)) return;        // nobody leaves prints there (Worker.cpp)
        const Vec east=std::fabs(dir.y)>.99 ? Vec{0,0,1} : planet::normalize(planet::cross(Vec{0,1,0},dir)), north=planet::cross(dir,east);
        for (int j=-1;j<=1;++j) for (int i=-1;i<=1;++i) {
            const Vec d=planet::normalize(dir+(east*double(i)+north*double(j))*(metres/R)); double a, b; const int face=planet::faceOf(d,a,b);
            for (int level=kFinest;level>0 && planet::Tile{0,level,0,0}.side(R)/kGrid<=coarsest;--level) {
                const double k=std::ldexp(1.0,level); const auto n=nodes.find({body,face,level,int((a+1)/2*k),int((b+1)/2*k)});
                if (n!=nodes.end() && n->second.ready) { n->second.stale=true; n->second.asked=-1; }
            }
        }
    }
    /// The same for all that is drawn within `metres` of a place.
    /// after: seconds until it is to be seen, all of it at once; below zero: each tile as it comes.
    void renewRound(int body, Vec dir, double R, double metres, double coarsest, double after=-1) {
        if (after>=0) dues_.push_back({now+after,true});
        for (auto& [k,n]:nodes) if (k.body==body && n.ready && k.level>0) if (const planet::Tile t{k.face,k.level,k.x,k.y}; t.side(R)/kGrid<=coarsest && planet::length(t.at(.5,.5)-dir)*R<metres+t.side(R)*.8) { n.stale=true; n.asked=-1; n.since=heavy; (n.next && n.due>now ? n.later : n.due)=after<0 ? -1 : now+after; }
    }
    std::uint32_t heavy=0;     // heavy prints pressed and taken away so far, every worker counts them too
    /// A sheet made before the last print here was pressed: whoever took it for the new one would never see that print.
    bool old(const Key& k, std::uint32_t knows) const { const auto n=nodes.find(k); return n!=nodes.end() && n->second.ready && n->second.stale && n->second.since>knows; }
    /// Tiles that show one change of the ground come together, or it would gape between them; who is late by a third of a second is not waited for.
    bool comes(const Node& n) const { if (n.due<0) return true; if (now<n.due) return false; for (const auto& d:dues_) if (d.at==n.due) return !d.waits || now>d.at+.33; return true; }
    void gather() {
        if (dues_.empty()) return; std::erase_if(dues_,[&](const Due& d) { return now>d.at+2; }); for (auto& d:dues_) d.waits=false;
        for (const auto& [_,n]:nodes) if (n.ready && n.stale && n.due>=0 && !n.next && now-n.seen<.5) for (auto& d:dues_) if (d.at==n.due) d.waits=true;
    }
    struct Due { double at=0; bool waits=false; }; std::vector<Due> dues_;
    bool has(int body) const { for (int f=0;f<6;++f) { const auto i=nodes.find({body,f,0,0,0}); if (i==nodes.end() || !i->second.ready) return false; } return true; }
    /// The six faces of a body that is not in the picture yet: where a flight goes.
    void expect(int body) {
        for (int f=0;f<6;++f) { const Key k{body,f,0,0,0}; auto& n=nodes[k]; n.seen=now; if (!n.ready && (n.asked<0 || now-n.asked>12)) wishes.push_back({k,1e9}); }
    }
    void free(gfx::Device& dev, Node& n) { if (n.next) { free(dev,*n.next); n.next.reset(); } if (n.pack>=0) { unpack(dev,n); return; } dev.destroyBuffer(n.vb); if (n.bed.valid()) dev.destroyBuffer(n.bed); dev.destroyTexture(n.form); dev.destroyTexture(n.look); dev.destroyTexture(n.kind); }
    /// Drops what nobody has looked at for the longest time. What is in the picture stays, and so does what has left it less than Frame::kIdle ago:
    /// a look aside and back must not load a city's ground twice. Behind that, tiles go one by one, the oldest first, while there are over `calm` of
    /// them; not the ones around the eye, for the camera and all that stands ask them for heights. With more than `most` out of the
    /// picture patience is short. A tile takes a third of a megabyte. What was asked for and never came holds nothing and is not counted; it is forgotten once nobody waits for it.
    void trim(gfx::Device& dev, std::size_t most, std::size_t calm, int body, Vec eye) {
        bury(dev);
        // The list is long, so it is gone through once in a while, not in every frame, and what may go is let go a few at a time.
        if (now<swept || now-swept>.25) {
            swept=now; loaded=0; idle_.clear();
            for (auto i=nodes.begin();i!=nodes.end();) {
                const Node& n=i->second; if (!n.ready) { if (now-n.seen>Frame::kIdle && i->first.level>0) { i=nodes.erase(i); ++epoch; } else ++i; continue; }
                ++loaded; if (i->first.level>0 && now-n.seen>2) idle_.push_back({n.seen,i->first}); ++i;
            }
            std::sort(idle_.begin(),idle_.end(),[](const auto& a, const auto& b) { return a.first>b.first; });       // the oldest last
        }
        for (int few=4;!idle_.empty() && (idle_.size()>most || (loaded>calm && few>0));--few) {
            const bool hard=idle_.size()>most; const auto [seen,k]=idle_.back(); if (!hard && now-seen<Frame::kIdle) return; idle_.pop_back();
            const auto i=nodes.find(k); if (i==nodes.end() || !i->second.ready || i->second.seen>seen) continue;
            if (thrifty && k.level<keeps) continue;
            if (!hard && (k.level<keeps || (k.body==body && planet::length(i->second.centre-eye)<i->second.reach*3))) continue;
            free(dev,i->second); nodes.erase(i); ++epoch; --loaded;
        }
    }
    /// The body is behind: its coarse ground stays for the way back, the rest comes again when it is asked for.
    void rest(gfx::Device& dev, int body) {
        ++epoch; for (auto i=nodes.begin();i!=nodes.end();) if (i->first.body==body && i->first.level>2 && i->second.ready) { free(dev,i->second); i=nodes.erase(i); } else ++i;
    }
    /// The body hangs over itself (planet::Surface::folded). Known once its first face is here.
    bool folds(int body) const { const auto i=nodes.find({body,0,0,0,0}); return i!=nodes.end() && i->second.ready && i->second.folded; }
    /// Where a ray meets the loaded ground: the way there, the normal outwards, and the place on the ball of the tiles, u and v in 0..1 of a face.
    struct Hit { double way=0; Vec normal; int face=0, level=-1; double u=0, v=0; };
    /// The first ground of a folded body along a ray, `dir` of length one; nearer than hit.way. The finest tile that is here is asked everywhere.
    bool cast(int body, Vec from, Vec dir, double far, Hit& hit) const {
        hit.way=far; bool met=false;
        inspect(body,[&](Vec c, double reach) { const Vec d=c-from; const double t=planet::dot(d,dir); return t>-reach && t-reach<hit.way && planet::dot(d,d)-t*t<=reach*reach; },
            [&](const Node& n, int i, int j, bool second, Vec a, Vec b, Vec c) {
                const Vec e=b-a, g=c-a, m=planet::cross(e,g); const double k=planet::dot(m,dir); if (std::fabs(k)<1e-12*planet::length(m)) return;
                const Vec o=n.centre+a-from; const double t=planet::dot(o,m)/k; if (t<=0 || t>=hit.way) return;
                const Vec q=dir*t-o; const double mm=planet::dot(m,m), y=planet::dot(planet::cross(q,g),m)/mm, z=planet::dot(planet::cross(e,q),m)/mm; if (y<-1e-9 || z<-1e-9 || y+z>1+1e-9) return;
                met=true; hit={t,planet::normalize(m),n.tile.face,n.tile.level,0,0}; place(n,i,j,second,y,z,hit);
            });
        return met;
    }
    /// The nearest ground of a folded body; `from` counts hit.way without a sign.
    bool nearest(int body, Vec from, Hit& hit, Vec* at=nullptr) const {
        hit.way=1e30; bool met=false;
        inspect(body,[&](Vec c, double reach) { return planet::length(c-from)-reach<hit.way; },
            [&](const Node& n, int i, int j, bool second, Vec a, Vec b, Vec c) {
                const Vec o=from-n.centre; double y, z; const Vec p=foot(o,a,b,c,y,z), m=planet::cross(b-a,c-a); if (planet::dot(m,m)<=0) return;
                const double w=planet::length(o-p); if (w>=hit.way) return;
                met=true; hit={w,planet::normalize(m),n.tile.face,n.tile.level,0,0}; place(n,i,j,second,y,z,hit); if (at) *at=n.centre+p;
            });
        return met;
    }
    /// How far the nearest ground of the last picture is from an eye over it, never more than `far`. Beside a wall that is the wall and not what lies under the feet:
    /// an eye fifty metres up and two from a table mountain would else have its near plane ten metres off and look through the rock into the hollow of the mesh.
    double beside(int body, Vec from, double far, Vec* at=nullptr) const {
        const auto last=pictures_.find(body); if (last==pictures_.end() || !(far>0)) return far; const auto picture=last->second.first;
        const auto down=[&](auto&& self, const Key& k, const Node& n) -> void {
            const bool now_=n.shown==picture; const Vec up=now_ ? planet::normalize(n.centre)*n.raised : Vec{}; const Vec o=from-n.centre-up; if (planet::length(o)-n.reach*1.25>=far) return;
            for (int c=0;c<4;++c) {
                if (now_ && (n.parts>>c&1)) piece(n,c,[&](Vec q, double reach) { return planet::length(q-n.centre-o)-reach<far; },[&](const Node&, int, int, bool, Vec a, Vec b, Vec g) { double y, z; const Vec p=foot(o,a,b,g,y,z); if (const double w=planet::length(o-p);w<far) { far=w; if (at) *at=n.centre+up+p; } });
                else if (const Key q{k.body,k.face,k.level+1,2*k.x+(c&1),2*k.y+(c>>1)};k.level<kFinest) if (const auto i=nodes.find(q); i!=nodes.end() && i->second.ready) self(self,q,i->second);
            }
        };
        for (int f=0;f<6;++f) { const Key k{body,f,0,0,0}; if (const auto i=nodes.find(k); i!=nodes.end() && i->second.ready) down(down,k,i->second); }
        return far;
    }
private:
    /// The nearest point of a triangle: a+(b-a)*y+(c-a)*z.
    static Vec foot(Vec o, Vec a, Vec b, Vec c, double& y, double& z) {
        const Vec e=b-a, g=c-a, m=planet::cross(e,g), q=o-a; const double mm=planet::dot(m,m); y=z=0; if (mm<=0) return a;
        y=planet::dot(planet::cross(q,g),m)/mm; z=planet::dot(planet::cross(e,q),m)/mm;
        if (y<0 || z<0 || y+z>1) {       // beside it: the nearest of the three sides
            double best=1e300; const auto side=[&](Vec p, Vec d, double y0, double z0, double dy, double dz) { const double t=std::clamp(planet::dot(o-p,d)/planet::dot(d,d),0.0,1.0), w=planet::length(o-p-d*t); if (w<best) { best=w; y=y0+dy*t; z=z0+dz*t; } };
            side(a,e,0,0,1,0); side(a,g,0,0,0,1); side(b,c-b,1,0,-1,1);
        }
        return a+e*y+g*z;
    }
    /// Quads of a mesh are cut along one diagonal, a-e of lattice(): the first triangle turns by i, the second by j.
    static void place(const Node& n, int i, int j, bool second, double y, double z, Hit& hit) {
        const double k=std::ldexp(1.0,n.tile.level)*kMesh; const double u=second ? z : y+z, v=second ? y+z : z;      // of a, a+i, a+i+j or a, a+i+j, a+j
        hit.u=(double(n.tile.x)*kMesh+i+(second ? y : u))/k; hit.v=(double(n.tile.y)*kMesh+j+(second ? v : z))/k;
    }
    /// The triangles of a quarter of a tile, below zero of the whole, whose balls `may` be of use; corners count from the tile's centre, outwards by their order.
    template<class May, class Each> static void piece(const Node& n, int c, const May& may, const Each& each) {
        constexpr int B=4, S=kMesh+1, side=kMesh/B;
        const auto at=[&](int i, int j) { const auto& p=n.knots[std::size_t(j*S+i)].at; return Vec{p[0],p[1],p[2]}; };
        if (n.balls.empty()) {
            n.balls.resize(std::size_t(side*side*4));
            for (int q=0;q<side;++q) for (int p=0;p<side;++p) {
                Vec m; for (int j=0;j<=B;++j) for (int i=0;i<=B;++i) m=m+at(p*B+i,q*B+j)*(1./((B+1)*(B+1)));
                double w=0; for (int j=0;j<=B;++j) for (int i=0;i<=B;++i) w=std::max(w,planet::length(at(p*B+i,q*B+j)-m));
                float* f=&n.balls[std::size_t(q*side+p)*4]; f[0]=float(m.x); f[1]=float(m.y); f[2]=float(m.z); f[3]=float(w*1.0001);
            }
        }
        const int half=side/2, p0=c<0 ? 0 : (c&1)*half, q0=c<0 ? 0 : (c>>1)*half, wide=c<0 ? side : half;
        for (int q=q0;q<q0+wide;++q) for (int p=p0;p<p0+wide;++p) {
            const float* f=&n.balls[std::size_t(q*side+p)*4]; if (!may(n.centre+Vec{f[0],f[1],f[2]},double(f[3]))) continue;
            for (int j=q*B;j<q*B+B;++j) for (int i=p*B;i<p*B+B;++i) { const Vec a=at(i,j), e=at(i+1,j+1); each(n,i,j,false,a,at(i+1,j),e); each(n,i,j,true,a,e,at(i,j+1)); }
        }
    }
    /// The same of the finest loaded tiles of a folded body.
    template<class May, class Each> void inspect(int body, const May& may, const Each& each) const {
        const auto down=[&](auto&& self, const Key& k, const Node& n) -> void {
            if (!may(n.centre,n.reach*1.06)) return;
            const Node* child[4]; int here=0; for (int c=0;c<4;++c) { const auto i=nodes.find({k.body,k.face,k.level+1,2*k.x+(c&1),2*k.y+(c>>1)}); child[c]=i!=nodes.end() && i->second.ready ? &i->second : nullptr; here+=child[c]!=nullptr; }
            if (!here) { piece(n,-1,may,each); return; }
            for (int c=0;c<4;++c) if (child[c]) self(self,{k.body,k.face,k.level+1,2*k.x+(c&1),2*k.y+(c>>1)},*child[c]); else piece(n,c,may,each);
        };
        for (int f=0;f<6;++f) { const Key k{body,f,0,0,0}; if (const auto i=nodes.find(k); i!=nodes.end() && i->second.ready) down(down,k,i->second); }
    }
    /// The point of the loaded mesh of a folded body at a place of the ball: where a tile that is not here yet will lie.
    Vec guess(const Key& k) const {
        const Node* n=nullptr; int level=0; for (int l=k.level;l>=0 && !n;--l) if (const auto i=nodes.find({k.body,k.face,l,k.x>>(k.level-l),k.y>>(k.level-l)}); i!=nodes.end() && i->second.ready) n=&i->second, level=l;
        if (!n) return {}; const double q=std::ldexp(1.0,k.level-level), u=((k.x+.5)/q-n->tile.x)*kMesh, v=((k.y+.5)/q-n->tile.y)*kMesh; const int i=std::clamp(int(u),0,kMesh-1), j=std::clamp(int(v),0,kMesh-1); const double x=u-i, y=v-j;
        const auto at=[&](int a, int b) { const auto& p=n->knots[std::size_t(b*(kMesh+1)+a)].at; return Vec{p[0],p[1],p[2]}; };
        return n->centre+at(i,j)*((1-x)*(1-y))+at(i+1,j)*(x*(1-y))+at(i,j+1)*((1-x)*y)+at(i+1,j+1)*(x*y);
    }
public:
    /// Where the middle of a tile of a folded body lies, or will.
    Vec middle(int body, const planet::Tile& t) const { return guess({body,t.face,t.level,t.x,t.y}); }
    /// The upright of the large shape where a ray met the ground.
    Vec upright(int body, const Hit& hit) const {
        const double k=std::ldexp(1.0,hit.level); const Key key{body,hit.face,hit.level,int(std::clamp(std::floor(hit.u*k),0.0,k-1)),int(std::clamp(std::floor(hit.v*k),0.0,k-1))};
        const auto i=nodes.find(key); if (i==nodes.end() || i->second.knots.empty()) return hit.normal;
        const int x=std::clamp(int(std::lround((hit.u*k-key.x)*kMesh)),0,kMesh), y=std::clamp(int(std::lround((hit.v*k-key.y)*kMesh)),0,kMesh); return unpackUp(i->second.knots[std::size_t(y*(kMesh+1)+x)].sea);
    }
    /// The ground of a folded body in a direction from its middle: the outermost, or, with `from` metres from the middle, the one that lies under a
    /// point there, and if that point is inside the rock, the one over it.
    bool under(int body, Vec dir, double from, Hit& hit, double& out) const {
        const double top=wide(body);
        const auto in=[&](double r) { if (!cast(body,dir*r,dir*-1.,r,hit)) return false; out=r-hit.way; return true; };
        if (from<=0 || from>=top) return in(top);
        if (in(from) && planet::dot(hit.normal,dir)>=0) return true;
        Hit up; if (cast(body,dir*from,dir,top,up)) { hit=up; out=from+up.way; return true; }
        return in(top);
    }
    /// The ground drawn there is the measured one and as fine as an eye at `height` over the radius needs to know where it is; not a first, coarse guess.
    bool settled(int body, Vec dir, double radius, double height) const {
        const auto last=pictures_.find(body); if (last==pictures_.end()) return false; if (folds(body)) return true;
        double a, b; const int face=planet::faceOf(dir,a,b); a=(a+1)/2; b=(b+1)/2;
        for (int l=0;l<=kFinest;++l) {
            const double k=std::ldexp(1.0,l), x=std::clamp(std::floor(a*k),0.0,k-1), y=std::clamp(std::floor(b*k),0.0,k-1); const auto i=nodes.find({body,face,l,int(x),int(y)}); if (i==nodes.end()) return false;
            const Node& n=i->second; const double u=std::clamp(a*k-x,0.0,1.0), v=std::clamp(b*k-y,0.0,1.0); if (!n.ready || n.shown!=last->second.first || !(n.parts>>((u>=.5)+2*(v>=.5))&1)) continue;
            // A tile that has just come still stands where the guess before it stood, and is on its way down.
            const int p=std::min(int(u*kMesh),kMesh-1), q=std::min(int(v*kMesh),kMesh-1); double left=std::fabs(n.raised);
            for (int c=0;c<4;++c) left=std::max(left,std::fabs(n.raised+n.knots[std::size_t((q+(c>>1))*(kMesh+1)+p+(c&1))].was*double(n.fade)));
            double h=0; return !n.draft && left<.2 && through(n,u,v,dir,last->second.second,radius,h) && n.tile.side(radius)/kMesh<=std::max(8.,std::fabs(height-h)*.05);
        }
        return false;
    }
private:
    /// No point of the body lies farther from its middle.
    double wide(int body) const { double o=0; for (int f=0;f<6;++f) if (const auto i=nodes.find({body,f,0,0,0}); i!=nodes.end() && i->second.ready) o=std::max(o,planet::length(i->second.centre)+i->second.reach*1.1); return o; }
public:
    /// That tile is here, in full.
    bool whole(const Key& k) const { const auto i=nodes.find(k); return i!=nodes.end() && i->second.ready && !i->second.draft; }
    /// Level of the finest mesh loaded there, -1: none. What stands on the ground waits for it. drafts: those count as well.
    int depth(int body, Vec dir, bool drafts=false) const {
        if (folds(body)) { Hit hit; double r; return under(body,dir,0,hit,r) ? hit.level : -1; }
        double a, b; const int face=planet::faceOf(dir,a,b); a=(a+1)/2; b=(b+1)/2; int best=-1;
        for (int l=0;l<=kFinest;++l) { const double k=std::ldexp(1.0,l); const auto i=nodes.find({body,face,l,int(std::clamp(std::floor(a*k),0.0,k-1)),int(std::clamp(std::floor(b*k),0.0,k-1))}); if (i==nodes.end()) break; if (i->second.ready && (drafts || !i->second.draft)) best=l; }
        return best;
    }
    /// The water of the sea or a lake there, by the finest tile that knows of it.
    WaterAt waters(int body, Vec dir) const {
        double a, b; const int face=planet::faceOf(dir,a,b); a=(a+1)/2; b=(b+1)/2; const float* w=nullptr; WaterAt o;
        for (int l=0;l<=kFinest;++l) { const double k=std::ldexp(1.0,l); const auto i=nodes.find({body,face,l,int(std::clamp(std::floor(a*k),0.0,k-1)),int(std::clamp(std::floor(b*k),0.0,k-1))}); if (i==nodes.end()) break; if (i->second.ready) w=i->second.water; }
        if (!w || w[0]<=0) return o;
        planet::WaterLook q; q.thick=w[4]; o.sight=q.sight(); std::copy(w+1,w+4,o.color); o.silt=w[5]; o.algae=w[6]; o.peat=std::max(double(w[4])-w[5]-w[6],0.); return o;
    }
    /// How much of a place is a bog or a swamp, 0..1, by the finest tile that is loaded there.
    double mire(int body, Vec dir) const {
        if (folds(body)) return 0; double a, b, o=0; const int face=planet::faceOf(dir,a,b); a=(a+1)/2; b=(b+1)/2;
        for (int l=0;l<=kFinest;++l) { const double k=std::ldexp(1.0,l); const auto i=nodes.find({body,face,l,int(std::clamp(std::floor(a*k),0.0,k-1)),int(std::clamp(std::floor(b*k),0.0,k-1))}); if (i==nodes.end()) break; if (i->second.ready) o=i->second.mire; } return o;
    }
    /// Height over the radius of one tile, without what the picture does to it; a, b: the place on its face, 0..1.
    static double mesh(const Node& n, double a, double b, double radius) {
        const double k=std::ldexp(1.0,n.tile.level), u=std::clamp(a*k-n.tile.x,0.0,1.0)*kMesh, v=std::clamp(b*k-n.tile.y,0.0,1.0)*kMesh; const int i=std::min(int(u),kMesh-1), j=std::min(int(v),kMesh-1); const double x=u-i, y=v-j;
        const auto h=[&](int p, int q) { const auto& t=n.knots[std::size_t(q*(kMesh+1)+p)].at; return planet::length(n.centre+Vec{t[0],t[1],t[2]})-radius; };
        return h(i,j)*(1-x)*(1-y)+h(i+1,j)*x*(1-y)+h(i,j+1)*(1-x)*y+h(i+1,j+1)*x*y;
    }
    /// Height over the radius of the mesh that is loaded there; false when there is none.
    /// `sea`: how high the level of the sea lies over the ground there; below zero no sea, on sunken land too.
    /// `from`: of a folded body, how far from its middle somebody asks who wants the ground under him and not the outermost, m.
    /// fine: how fine the tile is it was read from; a draft counts as a wider one.
    bool height(int body, Vec dir, double radius, double& out, double* sea=nullptr, double from=0, int* fine=nullptr) const {
        if (fine) *fine=0;
        if (folds(body)) { Hit hit; double r; if (!under(body,dir,from,hit,r)) return false; out=r-radius; if (sea) *sea=-1e6; return true; }
        double a, b; const int face=planet::faceOf(dir,a,b); a=(a+1)/2; b=(b+1)/2;
        const Node* best=nullptr; int level=0;
        // The layers ask some thousand times a frame, mostly about the same few tiles: the last ones are kept until the tiles change.
        for (const auto& w:known) if (w.node && w.epoch==epoch && w.key.body==body && w.key.face==face) {
            const double k=std::ldexp(1.0,w.key.level); if (int(std::clamp(std::floor(a*k),0.0,k-1))==w.key.x && int(std::clamp(std::floor(b*k),0.0,k-1))==w.key.y) { best=w.node; level=w.key.level; break; }
        }
        const bool fresh=!best;
        for (int l=0;l<=kFinest && fresh;++l) {
            const double k=std::ldexp(1.0,l);
            const auto i=nodes.find({body,face,l,int(std::clamp(std::floor(a*k),0.0,k-1)),int(std::clamp(std::floor(b*k),0.0,k-1))});
            if (i==nodes.end()) break;
            if (i->second.ready) { best=&i->second; level=l; }
        }
        if (!best) return false;
        if (fine) *fine=std::max(0,level-(best->draft ? 3 : 0));
        if (fresh) {
            const auto& t=best->tile; bool finer=false; for (int c=0;c<4 && !finer;++c) { const auto i=nodes.find({body,face,level+1,2*t.x+(c&1),2*t.y+(c>>1)}); finer=i!=nodes.end() && i->second.ready; }
            if (!finer) { known[knownAt]={{body,face,level,t.x,t.y},best,epoch}; knownAt=(knownAt+1)%known.size(); }
        }
        out=mesh(*best,a,b,radius);
        if (sea) { const double k=std::ldexp(1.0,level), u=std::clamp(a*k-best->tile.x,0.0,1.0)*kMesh, v=std::clamp(b*k-best->tile.y,0.0,1.0)*kMesh; const int i=std::min(int(u),kMesh-1), j=std::min(int(v),kMesh-1); const double x=u-i, y=v-j;
            const auto w=[&](int p, int q) { return double(best->knots[std::size_t(q*(kMesh+1)+p)].sea); }; *sea=w(i,j)*(1-x)*(1-y)+w(i+1,j)*x*(1-y)+w(i,j+1)*(1-x)*y+w(i+1,j+1)*x*y; }
        return true;
    }
    /// How much of the ground that is loaded there is under snow that stays all year, 0..1. The snow of the season is Year.h's.
    double white(int body, Vec dir) const {
        if (folds(body)) return 0; double a, b; const int face=planet::faceOf(dir,a,b); a=(a+1)/2; b=(b+1)/2; const Node* best=nullptr; double u=0, v=0;
        for (int l=0;l<=kFinest;++l) { const double k=std::ldexp(1.0,l), x=std::clamp(std::floor(a*k),0.0,k-1), y=std::clamp(std::floor(b*k),0.0,k-1); const auto i=nodes.find({body,face,l,int(x),int(y)}); if (i==nodes.end()) break; if (i->second.ready) { best=&i->second; u=std::clamp(a*k-x,0.,1.); v=std::clamp(b*k-y,0.,1.); } }
        if (!best || !best->snow) return 0; u*=kWhite; v*=kWhite; const int i=std::min(int(u),kWhite-1), j=std::min(int(v),kWhite-1); u-=i; v-=j; const auto w=[&](int p, int q) { return best->white[std::size_t(q*(kWhite+1)+p)]/255.; };
        return (w(i,j)*(1-u)+w(i+1,j)*u)*(1-v)+(w(i,j+1)*(1-u)+w(i+1,j+1)*u)*v;
    }
    /// What a sole finds there, by the finest tile that is loaded (planet/Soil.h), damp left out: known is false where there is none.
    planet::Bed bed(int body, Vec dir) const {
        planet::Bed o; if (folds(body)) return o; double a, b; const int face=planet::faceOf(dir,a,b); a=(a+1)/2; b=(b+1)/2; const Node* best=nullptr; double u=0, v=0;
        for (int l=0;l<=kFinest;++l) { const double k=std::ldexp(1.0,l), x=std::clamp(std::floor(a*k),0.0,k-1), y=std::clamp(std::floor(b*k),0.0,k-1); const auto i=nodes.find({body,face,l,int(x),int(y)}); if (i==nodes.end()) break; if (i->second.ready) { best=&i->second; u=std::clamp(a*k-x,0.,1.); v=std::clamp(b*k-y,0.,1.); } }
        if (!best) return o; u*=kWhite; v*=kWhite; const int i=std::min(int(u),kWhite-1), j=std::min(int(v),kWhite-1); u-=i; v-=j; const auto in=[&](const auto& all, int each, int c) { const auto w=[&](int p, int q) { return all[std::size_t((q*(kWhite+1)+p)*each+c)]/255.; }; return (w(i,j)*(1-u)+w(i+1,j)*u)*(1-v)+(w(i,j+1)*(1-u)+w(i+1,j+1)*u)*v; };
        const double sand=in(best->lies,4,0), ice=in(best->lies,4,1), rock=in(best->lies,4,2); o.known=true; o.snow=in(best->white,1,0); o.grass=in(best->lies,4,3); o.bog=best->mire; o.sand=sand; o.soil=std::max(0.,1-sand-rock-ice); if (ice>.02 || sand+rock>1.02) o.sand=o.soil=o.bog=0; return o;      // ice, a lake, lava: nothing gives way there
    }
    /// Fresh water at a place, a river or a lake: the height of its level and of its bed over the radius. On a bank the bed is the ground, over the level. False far from
    /// any, and where nobody knows its bed.
    struct Pool { double level=0, bed=0; double deep() const { return level-bed; } };
    bool pool(int body, Vec dir, double radius, Pool& out) const {
        double a, b; const int face=planet::faceOf(dir,a,b); a=(a+1)/2; b=(b+1)/2; const Node* best=nullptr; double k=1;
        for (int l=0;l<=kFinest;++l) { const double m=std::ldexp(1.0,l); const auto i=nodes.find({body,face,l,int(std::clamp(std::floor(a*m),0.0,m-1)),int(std::clamp(std::floor(b*m),0.0,m-1))}); if (i==nodes.end()) break; if (i->second.ready) { best=&i->second; k=m; } }
        if (!best || best->deep.empty()) return false;
        const double u=std::clamp(a*k-best->tile.x,0.0,1.0)*kMesh, v=std::clamp(b*k-best->tile.y,0.0,1.0)*kMesh; const int i=std::min(int(u),kMesh-1), j=std::min(int(v),kMesh-1); const double x=u-i, y=v-j;
        const float* d=best->deep.data()+j*(kMesh+1)+i; const float n[4]{d[0],d[1],d[kMesh+1],d[kMesh+2]}; double sum=0, wet=0; const double w[4]{(1-x)*(1-y),x*(1-y),(1-x)*y,x*y};
        for (int c=0;c<4;++c) { if (n[c]<-1e8f) return false; sum+=n[c]*w[c]; wet+=std::max(n[c],0.f)*w[c]; }
        double h=0; if (!lie(body,dir,radius,h)) return false;
        out.bed=h-wet; out.level=out.bed+sum; return true;
    }
    /// How thick with silt the fresh water is there, 0 clear .. 1 as in a flood; below 0 where there is none. For a diver, and for whatever grows or floats in it.
    double murk(int body, Vec dir) const {
        double a, b; const int face=planet::faceOf(dir,a,b); a=(a+1)/2; b=(b+1)/2; const Node* best=nullptr; double k=1;
        for (int l=0;l<=kFinest;++l) { const double m=std::ldexp(1.0,l); const auto i=nodes.find({body,face,l,int(std::clamp(std::floor(a*m),0.0,m-1)),int(std::clamp(std::floor(b*m),0.0,m-1))}); if (i==nodes.end()) break; if (i->second.ready) { best=&i->second; k=m; } }
        if (!best || best->murk.empty()) return -1;
        const double u=std::clamp(a*k-best->tile.x,0.0,1.0)*kMesh, v=std::clamp(b*k-best->tile.y,0.0,1.0)*kMesh; const int i=std::min(int(u),kMesh-1), j=std::min(int(v),kMesh-1); const double x=u-i, y=v-j, w[4]{(1-x)*(1-y),x*(1-y),(1-x)*y,x*y};
        double sum=0, wet=0; for (int c=0;c<4;++c) { const int at=(j+(c>>1))*(kMesh+1)+i+(c&1); if (best->deep[std::size_t(at)]<=0) continue; wet+=w[c]; sum+=w[c]*best->murk[std::size_t(at)]; }
        return wet>1e-4 ? sum/wet/255 : -1;
    }
    /// The body whose fresh water the eye is in or at the skin of, -1: none; its level over the radius. The ground without light has the bed then, and heights from that level; `beneath`: so has the picture.
    int wading=-1; double tide=0; bool beneath=false; 
    /// The knots of a tile for a pass: at the water, or down on its bed.
    gfx::BufferHandle corners(gfx::Device& dev, const Node& n, bool low, Uniforms& u) const {
        if (!low) return n.vb; u.beds[2]=float(tide); u.beds[3]=1; if (n.deep.empty() || packs) return n.vb;
        if (!n.laid) {
            static std::vector<Knot> down; down=n.knots; constexpr int S=kMesh+1; const auto deep=[&](int i, int j) { return std::max(n.deep[std::size_t(j*S+i)],0.f); };
            const auto sink=[&](Knot& k, int i, int j) {
                const float d=deep(i,j); const int a=i&1, b=j&1; const Vec up=planet::normalize(n.centre+Vec{k.at[0],k.at[1],k.at[2]}); k.at[0]-=float(up.x*d); k.at[1]-=float(up.y*d); k.at[2]-=float(up.z*d); k.sea+=d;
                if (a || b) k.morph-=(deep(i-a,j-b)+deep(i+a,j+b))*.5f-d; };
            for (int j=0;j<S;++j) for (int i=0;i<S;++i) sink(down[std::size_t(j*S+i)],i,j);
            int at=S*S; for (int i=0;i<S;++i) sink(down[std::size_t(at++)],i,0); for (int i=0;i<S;++i) sink(down[std::size_t(at++)],kMesh,i); for (int i=0;i<S;++i) sink(down[std::size_t(at++)],kMesh-i,kMesh); for (int i=0;i<S;++i) sink(down[std::size_t(at++)],0,kMesh-i);
            auto& m=const_cast<Node&>(n); if (!m.bed.valid()) { gfx::BufferDesc b; b.size=down.size()*sizeof(Knot); b.data=down.data(); m.bed=dev.createBuffer(b); } else dev.updateBuffer(m.bed,down.data(),down.size()*sizeof(Knot)); n.laid=n.bed.valid();
        }
        if (!n.bed.valid()) return n.vb;
        u.beds[1]=1; return n.bed;
    }
    /// Height over the radius of the ground as it stands in the picture, false where no tile of it is drawn. What is loaded may be another: finer tiles
    /// wait for their neighbours or are drafts, on a steep slope tens of metres off, and an eye that keeps over those ends up under what is seen.
    bool drawn(int body, Vec dir, double radius, double& out) const {
        const auto last=pictures_.find(body); if (last==pictures_.end() || folds(body)) return false;
        double a, b; const int face=planet::faceOf(dir,a,b); a=(a+1)/2; b=(b+1)/2;
        for (int l=0;l<=kFinest;++l) {
            const double k=std::ldexp(1.0,l), x=std::clamp(std::floor(a*k),0.0,k-1), y=std::clamp(std::floor(b*k),0.0,k-1); const auto i=nodes.find({body,face,l,int(x),int(y)}); if (i==nodes.end()) return false;
            const Node& n=i->second; double u=std::clamp(a*k-x,0.0,1.0), v=std::clamp(b*k-y,0.0,1.0); if (!n.ready || n.shown!=last->second.first || !(n.parts>>((u>=.5)+2*(v>=.5))&1)) continue;
            return through(n,u,v,dir,last->second.second,radius,out);
        }
        return false;
    }
    /// A check: the walls that stand between tiles of the picture where one lies higher than the next. How many pixels the highest covers, at most as many
    /// as the eye would see of it from the side, and between which tiles: steps of the mesh, m, below zero for a draft.
    double walls(const View& v, double pixel, double (&between)[2]) const {
        double most=0; const double R=v.frame.radius; between[0]=between[1]=0;
        for (const auto& t:v.tiles) {
            const Node& n=*t.node; if (t.quarter>=0 || n.folded || t.deep) continue; const auto& q=n.tile;
            for (int e=0;e<4;++e) for (int i=2;i<kMesh;i+=6) {
                const double u=double(i)/kMesh, in=1e-6, out=-1e-6; const auto at=[&](double w) { return planet::normalize(e==0 ? q.at(u,w) : e==1 ? q.at(1-w,u) : e==2 ? q.at(u,1-w) : q.at(w,u)); };
                double a=0, b=0; const Vec x=at(in), y=at(out); if (!drawn(v.frame.body,x,R,a) || !drawn(v.frame.body,y,R,b)) continue;
                const double far=planet::length(x*(R+a)-v.frame.eye), high=std::fabs(a-b)/std::max(far,.5)/pixel; if (high<=most) continue;
                double c, d; const int face=planet::faceOf(y,c,d); const Node* other=nullptr; for (const auto& o:v.tiles) { const auto& z=o.node->tile; const double m=std::ldexp(1.0,z.level), g=(c+1)/2*m-z.x, h=(d+1)/2*m-z.y; if (z.face==face && g>=0 && g<=1 && h>=0 && h<=1) { other=o.node; break; } }
                most=high; between[0]=q.side(R)/kGrid*(n.draft ? -1 : 1); between[1]=other ? other->tile.side(R)/kGrid*(other->draft ? -1 : 1) : 0;
            }
        }
        return most;
    }
    /// What an eye stands over: the drawn ground, or where none is drawn the loaded one. Beside the picture a draft lies tens of metres off, and an eye that asked
    /// for the ground there met a wall in the air and was thrown up on it: a tile in full counts before finer drafts, if it knows the hills that those leave out.
    bool lie(int body, Vec dir, double radius, double& out, double from=0) const {
        if (drawn(body,dir,radius,out)) return true;
        if (folds(body)) return height(body,dir,radius,out,nullptr,from);
        double a, b; const int face=planet::faceOf(dir,a,b); a=(a+1)/2; b=(b+1)/2; const Node* best=nullptr; bool draft=false;
        for (int l=0;l<=kFinest;++l) {
            const double k=std::ldexp(1.0,l); const auto i=nodes.find({body,face,l,int(std::clamp(std::floor(a*k),0.0,k-1)),int(std::clamp(std::floor(b*k),0.0,k-1))}); if (i==nodes.end()) break;
            if (!i->second.ready) continue; if (i->second.draft) draft=true; else if (i->second.tile.side(radius)/kMesh<=100) best=&i->second;
        }
        if (!best || !draft) return height(body,dir,radius,out,nullptr,from);
        out=mesh(*best,a,b,radius); return true;
    }
    /// Chooses the tiles of one body. `pixel`: angle of a pixel; `planes`: the view's sides in scene axes, normals inwards;
    /// `within`: nothing is seen farther than this, as under water.
    void choose(const Frame& f, double pixel, const float3 (&planes)[4], bool sea, View& out, double within=1e30) {
        pixel=std::max(pixel,2*std::tan(.31)/1440)/share;          // finer screens get the same ground
        over=std::max(std::fabs(f.altitude),stand); pixel_=pixel;
        out.tiles.clear(); out.stirred.clear(); if (within>=1e30) { sea_=sea; layered_=out.layered; }
        const std::uint32_t picture=ahead_ ? 0 : ++picture_, before=picture && pictures_.count(f.body) ? pictures_[f.body].first : ~0u; before_=before; if (picture) { auto& p=pictures_[f.body]; eye_=p.second; p={picture,f.eye}; auto& t=times_[f.body]; then_=t; t=now; }
        for (const Key& k:came_) embrace(k); came_.clear();
        const bool fold=steep_=folds(f.body);
        const double R=f.radius, eye=planet::length(f.eye); low_=eye<R && !fold ? eye : 0;
        // The ground straight under the eye counts as seen even when the eye looks ahead: a walker stands at its height. Out of the picture it stayed
        // a draft, metres lower than the whole ground around it, and he stood with his eyes under that ground and looked through it. One tile a level.
        double footA, footB; const int footFace=planet::faceOf(f.eye*(1/eye),footA,footB); footA=(footA+1)/2; footB=(footB+1)/2;
        const auto feet=[&](int face, int level, int x, int y) { const double k=std::ldexp(1.0,level); return !fold && face==footFace && std::floor(footA*k)==x && std::floor(footB*k)==y; };
        // tall: how much higher or lower than it is known the thing may stand.
        double upright[4]; for (int i=0;i<4;++i) upright[i]=std::fabs(planet::dot(f.turn[0],f.eye)*planes[i].x+planet::dot(f.turn[1],f.eye)*planes[i].y+planet::dot(f.turn[2],f.eye)*planes[i].z)/eye;
        const auto side=[&](Vec c, double reach, double tall=0) {
            const Vec d=c-f.eye;
            for (int i=0;i<4;++i) { const auto& p=planes[i]; if (planet::dot(f.turn[0],d)*p.x+planet::dot(f.turn[1],d)*p.y+planet::dot(f.turn[2],d)*p.z<-reach-tall*upright[i]) return false; }
            return true;
        };
        // A draft on the way to finer tiles keeps its few wide heights for good, metres off the ground that is drawn: held to be out of the picture
        // by those, it took the tiles in it along, a hole at the lower edge. What is loaded in it counts. Where it could be in the picture if it is off
        // as far as others were of late (doubt), it is asked for in full: that costs one tile, to look for finer ones there twice as many as are seen.
        double doubt=0;
        const auto off=[&](const Node& n) { return n.draft ? doubt : 0; };
        const auto loose=[&](const Node& n) { return fold ? 0. : std::max({0.,n.top-n.high,n.low-n.bottom})+off(n); };
        const auto hidden=[&](const Node& n, double floor) {          // behind the planet's own body
            const double r=R+floor, h=std::sqrt(std::max(eye*eye-r*r,0.0)), top=planet::length(n.centre)+n.reach*(fold ? 1.06 : .2)+loose(n);
            return planet::length(n.centre-f.eye)-n.reach-loose(n)>h+std::sqrt(std::max(top*top-r*r,0.0));
        };
        double floor=0;
        for (int k=0;k<6;++k) { const auto i=nodes.find({f.body,k,0,0,0}); if (i!=nodes.end() && i->second.ready) floor=std::min(floor,i->second.low); }
        const double under=eye-R-std::max(f.altitude,0.0); floor=std::min(floor,under-1);
        // Near the ground its own country hides what is farther, not the lowest place of the whole body: the lowest of the tiles
        // around, at a level whose tiles are wider than the way to that horizon.
        if (floor<0 && f.altitude<R*.02 && !fold) {
            const Vec up=f.eye*(1/eye), a=planet::normalize(planet::cross(std::fabs(up.y)<.9 ? Vec{0,1,0} : Vec{1,0,0},up)), b=planet::cross(up,a); const double lowest=floor;
            for (int l=3;l<11;++l) {
                const double turn=planet::Tile{0,l,0,0}.side(R)*.7/R; double low=1e30, high=-1e30; bool all=true;
                for (int j=-1;j<=1 && all;++j) for (int i=-1;i<=1 && all;++i) {
                    double u, v; const int face=planet::faceOf(planet::normalize(up+a*(i*turn)+b*(j*turn)),u,v); const double q=std::ldexp(1.0,l-1), last=2*q-1;
                    const auto t=nodes.find({f.body,face,l,int(std::clamp(std::floor((u+1)*q),0.0,last)),int(std::clamp(std::floor((v+1)*q),0.0,last))}); all=t!=nodes.end() && t->second.ready; if (all) { low=std::min(low,t->second.low); high=std::max(high,t->second.high); }
                }
                if (!all) break;
                // The points of a coarse mesh step over the bottoms of valleys: a man in one stood below this floor and saw no ground at all.
                low=std::min(low,under)-(high-low)*.1;
                low=std::clamp(low,lowest,0.0); if (std::sqrt(std::max(eye*eye-(R+low)*(R+low),0.0))<turn*R*.7) floor=std::max(floor,low);
            }
        }
        // Hidden ground still throws shadows, so what is near stays. Meshes turn into their parents', hence the margin of a tenth.
        skyline.on=false; if (!fold && f.altitude>0 && f.altitude<R*.002 && within>=1e30) skyline.open(f.eye,R,std::max(150.0,f.altitude*8));
        // Under deep water the bed is not to be seen from the air, only its height counts.
        const bool wet=(sea || out.layered) && within>=1e30;
        // The water hides what lies behind the horizon as well as ground does; the deep under it made that horizon hundreds of kilometres wide.
        if (wet) floor=std::max(floor,std::min(-30.0,under-1));
        // A tile with floes over the deep reaches from their tops to the bed, kilometres of it, and its ball holds the eye all over the
        // sea around: everything was split down to millimetres, and nothing of it was ever out of sight. What the water hides is left out.
        const auto afloat=[&](const Node& n) { return wet && !n.sunk && n.low<-60 && n.high>=-60; };
        // An eye in a river or a lake sees the bed of a tile, and what stands over it there is only the water (corners()). The bed of a crater lies hundreds of metres under it.
        const bool bathing=wading==f.body && eye<R+tide+.5;
        const auto lies=[&](const Node& n) { return bathing && n.pit>0 ? Ball{n.centre-planet::normalize(n.centre)*((n.pit+n.sill)*.5),n.reach+(n.pit-n.sill)*.5} : Ball{n.centre,n.reach}; };
        const auto ball=[&](const Node& n) {
            if (!afloat(n)) return lies(n);
            const double half=n.tile.side(R)*.75, thick=(n.high+60)*.5; return Ball{planet::normalize(n.centre)*(R+n.high-thick),std::min(n.reach,std::hypot(half,thick+half*half/(2*R)))};
        };
        const auto aside=[&](const Node& n) { if (feet(n.tile.face,n.tile.level,n.tile.x,n.tile.y)) return false; const auto b=ball(n); return !side(b.centre,b.reach*1.05,loose(n)); };
        const auto behind=[&](const Node& n) { const auto b=ball(n); return skyline.hides(b.centre-f.eye,b.reach,n.high+(n.high-n.low)*.1+1+loose(n)); };
        // Children from near to far.
        const auto order=[&](const Key& k) {
            std::array<std::pair<double,int>,4> o;
            for (int c=0;c<4;++c) o[std::size_t(c)]={fold ? c : planet::length(planet::Tile{k.face,k.level+1,2*k.x+(c&1),2*k.y+(c>>1)}.at(.5,.5)*eye-f.eye),c};
            std::sort(o.begin(),o.end()); return o;
        };
        // A tile that is not there yet, by the heights of the one it lies in: surely out of sight? Its finer ground may stand higher and
        // lie lower than those; a mistake here is a hole in the ground, for the tile above is then not drawn either.
        const auto quarter=[&](const Node& n, int c) {
            constexpr int H=kMesh/2, S=kMesh+1; const int i0=(c&1)*H, j0=(c>>1)*H; const auto at=[&](int i, int j) { const auto& a=n.knots[std::size_t((j0+j)*S+i0+i)].at; return n.centre+Vec{a[0],a[1],a[2]}; };
            Ball b{at(H/2,H/2)}; for (int j=0;j<=H;j+=4) for (int i=0;i<=H;i+=4) b.reach=std::max(b.reach,planet::length(at(i,j)-b.centre)); return b;
        };
        const auto outside=[&](const Key& k, const Node& in) {
            if (feet(k.face,k.level,k.x,k.y)) return false;
            const planet::Tile t{k.face,k.level,k.x,k.y};
            if (fold) { const auto b=quarter(in,(k.x&1)+2*(k.y&1)); const double half=b.reach*1.25+t.side(R)*.04+1, r=R+floor, top=planet::length(b.centre)+half; return !side(b.centre,half) || planet::length(b.centre-f.eye)-half>std::sqrt(std::max(eye*eye-r*r,0.0))+std::sqrt(std::max(top*top-r*r,0.0)); }
            const double wide=t.side(R), more=(in.high-in.low)*.3+wide*.04+1, half=wide*.75+(in.high-in.low)*.5+more+(bathing ? in.pit : 0), high=in.high+more+off(in), low=R+floor, top=R+high; const Vec at=t.at(.5,.5)*(R+(in.low+in.high)*.5);
            return !side(at,half*1.05,off(in)) || skyline.hides(at-f.eye,half,high) || planet::length(at-f.eye)-half>std::sqrt(std::max(eye*eye-low*low,0.0))+std::sqrt(std::max(top*top-low*low,0.0));
        };
        const bool drafts=ahead_ || rough_.try_emplace(f.body,true).first->second;
        const auto want=[&](const Key& k, double weight, bool later=false, bool draft=false) {
            auto& n=nodes[k]; n.seen=now; if (ahead_ && !later && !n.ready) ++lacks_;
            if (!n.ready && (n.asked<0 || now-n.asked>12)) wishes.push_back({k,weight,later,draft});
        };
        const auto reach=[&](const Key& k, double high) { return split(k.level,R,pixel)*(wet && high<-60 ? .25 : 1); };
        const auto away=[&](const Node& n) {
            const Ball b=lies(n); const double d=std::max(planet::length(b.centre-f.eye)-b.reach,0.0);
            if (!afloat(n)) return d;
            const Vec up=planet::normalize(n.centre); const double z=planet::dot(f.eye,up), beside=planet::length(f.eye-up*z)-n.tile.side(R)*.75;
            return std::max(d,std::hypot(std::max(z-R-n.high,0.0),std::max(beside,0.0)));
        };
        const auto fits=[&](const Key& k) { return k.level<kFinest && planet::Tile{0,k.level,0,0}.side(R)/kGrid>least; };
        // How much a tile is missed: the nearer it is within its reach the more, and the wider the more. By nearness alone the finest ones under a swimmer,
        // whom they serve for a second, went before all that would serve him for ten, and the ground around him got coarser and coarser.
        const auto near=[](double reach, double d) { return std::sqrt(reach)*reach/std::max(d,reach*.5); };
        // A draft that is to stay is asked for in full.
        const auto full=[&](const Key& k, const Node& n, double d, bool deeper) {
            if (n.draft && !n.next && !(deeper && d<reach(k,n.high)*kSure)) { ++wanted; if (ahead_) ++rough_left_; if (n.asked<0 || now-n.asked>12) wishes.push_back({k,near(split(k.level-1,R,pixel),d)}); }
        };
        // What will be needed under tiles that are still on their way, asked for at once: level by level the way down to a
        // man's height would wait twenty times. Places of such tiles are guessed from the ground that is there.
        const auto seek=[&](auto&& self, const Key& k, double weight, double high, int blind) -> void {
            auto& n=nodes[k]; n.seen=now; double d;
            if (n.ready) {
                if (hidden(n,floor) || aside(n) || behind(n)) return;
                d=away(n); high=n.high; if (d<=within) full(k,n,d,fits(k) && d<reach(k,high));
            } else {
                const planet::Tile t{k.face,k.level,k.x,k.y}; const double half=t.side(R)*(fold ? 1.1 : .75); Vec at; double h=0;
                if (fold) { at=guess(k); h=planet::length(at)-R; } else { const Vec dir=t.at(.5,.5); height(k.body,dir,R,h); at=dir*(R+h); } const double far=planet::length(at-f.eye), low=R+floor;
                const bool sight=side(at,half) && far-half<=std::sqrt(std::max(eye*eye-low*low,0.0))+std::sqrt(std::max((R+h+half*.2)*(R+h+half*.2)-low*low,0.0));
                // One that is only stepped over on the way down, or stands beside the picture, is made from few heights: what every level of the ground
                // wants of its own is most of what comes over the net.
                // Once the picture is of tiles in full, a draft would keep all that lies in it back until the last of the finest is here: whoever swims on saw the ground get coarser and coarser.
                want(k,weight,false,!sight || (drafts && fits(k) && std::max(far-half,0.0)<reach(k,high)*kSure)); if (--blind<0 || !sight) return;
                d=std::max(far-half,0.0);
            }
            if (d>within || !fits(k) || d>=reach(k,high)) return;
            ++wanted; for (int c=0;c<4;++c) self(self,{k.body,k.face,k.level+1,2*k.x+(c&1),2*k.y+(c>>1)},weight*.3,high,blind);
        };
        // How much higher the tiles in full around a piece of a draft stand than the draft does, on the mean.
        const auto level=[&](const Node& n, const Key& k, int quarter) {
            const double q=std::ldexp(1.0,k.level), half=quarter<0 ? .5 : .25, x=k.x+(quarter<0 ? .5 : .25+.5*(quarter&1)), y=k.y+(quarter<0 ? .5 : .25+.5*(quarter>>1)); double sum=0, least=1e30, top=-1e30; int many=0;
            for (int i=0;i<8;++i) {
                const double a=(x+half*1.02*(i<3 ? -1 : i>4 ? 1 : 0))/q, b=(y+half*1.02*((i*2)%3-1.))/q; if (a<0 || b<0 || a>=1 || b>=1) continue;
                const Node* best=nullptr; for (int l=0;l<=kFinest;++l) { const double m=std::ldexp(1.0,l); const auto w=nodes.find({k.body,k.face,l,int(std::floor(a*m)),int(std::floor(b*m))}); if (w==nodes.end()) break; if (w->second.ready && !w->second.draft) best=&w->second; }
                if (!best) continue;
                const auto tall=[&](const Node& w) { const double m=std::ldexp(1.0,w.tile.level); const int c=int(std::lround(std::clamp(a*m-w.tile.x,0.0,1.0)*kMesh)), d=int(std::lround(std::clamp(b*m-w.tile.y,0.0,1.0)*kMesh)); const auto& t=w.knots[std::size_t(d*(kMesh+1)+c)].at; return planet::length(w.centre+Vec{t[0],t[1],t[2]}); };
                const double up=tall(*best)-tall(n); sum+=up; least=std::min(least,up); top=std::max(top,up); ++many;
            }
            return many>1 && top-least<std::fabs(sum/many) ? sum/many : 0.;      // on a slope they are off this way here and that way there: one lift for all of it only makes the steps higher
        };
        const auto show=[&](const Node& n, const Key& k, int quarter) {
            if (roofed && k.level>7 && roofed(k.body,planet::normalize(n.centre),n.tile.side(R)*.75)) return;
            // Water of the sea layer counts as well: without these words the bed is drawn too and stands through the wide facets of a sea seen from orbit.
            Shown s{&n,{},quarter,ball(n),out.layered && wet && !n.sunk && n.high<-60,(out.air.airy ? 0 : kVoid)|((sea || out.layered) && (n.low<3 || n.lake) ? kWet : 0)};
            s.u=uniforms(f,n,k,pixel,out.ago); std::copy(out.year,out.year+4,s.u.season); ages_|=out.ago>0; const double step=n.tile.side(R)/kGrid;
            s.u.turn[1][3]=sea || out.layered ? 0.f : fold ? 2.f : 1.f;      // with a sea the fourth number of a texel is the water, zero on land: read as open sky it made every shadow there black
            s.few=stride==1 && coarse>0 && step*(kGrid/kMesh)<coarse*pixel*away(n);
            const bool open=sea && step<30 && n.low<0;
            put(s.u.misc,{float(k.level ? young(n) : 0),sea && step>=30 ? 1.f : out.layered ? -1.f : 0.f,!out.air.airy ? .55f : .12f},n.own>0 ? 2.f : out.photo.valid() ? 1.f : 0.f);
            if (open) out.sea=true;
            s.u.beds[0]=float(n.beds); s.u.beds[2]=float(n.mire);
            if (picture) { auto& m=const_cast<Node&>(n); const int part=quarter<0 ? 15 : 1<<quarter; double stir=0;
                if (m.shown!=picture) { m.had=m.shown==before ? m.parts : 0; m.faded=m.fade; m.lifted=m.raised; m.parts=0; const double to=n.draft && !fold && !drafts && k.body!=shoal ? level(n,k,quarter) : 0; m.raised=m.had && n.draft ? m.raised+(to-m.raised)*(1-std::exp((m.put-now)/.3)) : to; m.put=now; m.shown=picture; }
                m.end=double(s.u.along[3])*f.unit; if (k.level && !fold && before!=~0u && (part & ~m.had)) { arrive(m,k,f.eye,R,pixel,before); s.u.misc[0]=float(young(m)); if (!m.moved && m.born>=then_) stir+=1; }      // new, and nothing known of what was there
                stir+=m.rise*std::fabs(double(m.faded)-s.u.misc[0])+std::fabs(m.raised-m.lifted); if (stir>1e-4) out.stirred.push_back({std::max(planet::length(s.ball.centre-f.eye)-s.ball.reach,0.),stir}); m.had|=part; m.parts|=part; const Vec up=planet::normalize(n.centre)*m.raised; const auto lift=f.toSceneAxis(up); for (int i=0;i<3;++i) s.u.offset[i]+=float((i==0 ? lift.x : i==1 ? lift.y : lift.z)/f.unit); m.fade=s.u.misc[0]; }
            out.tiles.push_back(s);
        };
        // Where a tile is missing that was taken for hidden, its quarter of the mesh above stands in unless that is out of sight itself:
        // a guess may cost a tile, never a hole in the ground.
        const auto seenQuarter=[&](const Node& n, int c) {
            constexpr int H=kMesh/2, S=kMesh+1; const int i0=(c&1)*H, j0=(c>>1)*H; const auto at=[&](int i, int j) { const auto& a=n.knots[std::size_t((j0+j)*S+i0+i)].at; return n.centre+Vec{a[0],a[1],a[2]}; };
            if (bathing && n.pit>0) return true;
            const Vec mid=at(H/2,H/2); double wide=0, low=1e30, high=-1e30;
            for (int j=0;j<=H;j+=4) for (int i=0;i<=H;i+=4) { const Vec v=at(i,j); const double h=planet::length(v)-R; wide=std::max(wide,planet::length(v-mid)); low=std::min(low,h); high=std::max(high,h); }
            wide*=1.15; high=std::min(high+(high-low)*.25+1,n.high+1)+off(n); const double r=R+floor, top=R+high;
            return side(mid,wide,off(n)) && !skyline.hides(mid-f.eye,wide,high) && planet::length(mid-f.eye)-wide<=std::sqrt(std::max(eye*eye-r*r,0.0))+std::sqrt(std::max(top*top-r*r,0.0));
        };
        // May a tile stand beside its neighbours? The heights of a draft come from wider pieces of the survey than those of a tile in full: on a fine
        // mesh that is metres, more than a skirt hides, and the ground falls apart into squares. So the fine ground in the picture is either all of
        // drafts, which come soon, or all in full. While it is of drafts (rough), whole tiles wait beside them; once none in the picture lacks its own,
        // all change places at once. From then on a draft only leads to finer tiles: until those are here, or it has come in full, the tile above stays.
        const bool ahead=ahead_, rough=drafts;
        double& apart=apart_.try_emplace(f.body,mixing()).first->second; if (rough) apart=mixing();
        const auto fine=[&](const Node& n) { return n.tile.side(R)/kGrid<=apart; };
        const auto stands=[&](auto&& self, const Key& k, const Node& n, bool rough) -> bool {
            if (ahead || !fine(n) || (n.draft && !n.next)==rough || (rough && n.draft) || hidden(n,floor) || aside(n) || behind(n)) return true;
            if (rough) return false;
            const double d=away(n); if (d>within) return true;
            if (!fits(k) || d>=reach(k,n.high)) return false;
            for (int c=0;c<4;++c) {
                const Key q{k.body,k.face,k.level+1,2*k.x+(c&1),2*k.y+(c>>1)}; const auto i=nodes.find(q);
                if (i!=nodes.end() && i->second.ready ? !self(self,q,i->second,false) : !outside(q,n) || seenQuarter(n,c)) return false;
            }
            return true;
        };
        const auto unsure=[&](const Key& k, Node& n, const auto& gone) {
            if (fold || !n.draft || n.next) return false;
            doubt=doubt_*1.2; const bool may=!gone(); doubt=0; if (may) { n.seen=now; full(k,n,away(n),false); } return may;
        };
        const auto gone=[&](const Node& n) { return hidden(n,floor) || aside(n) || behind(n); };
        const auto walk=[&](auto&& self, const Key& k) -> void {
            auto& n=nodes[k]; if (!thrifty || !n.ready) n.seen=now;
            if (!n.ready) return;
            if (n.next && !rough && comes(n)) swap(n);
            if (n.stale && (n.asked<0 || now-n.asked>12)) wishes.push_back({k,1e7});
            if (k.level>0 && gone(n)) return;
            n.seen=now; const double d=away(n);
            if (d>within) return;
            const bool deeper=fits(k) && d<reach(k,n.high);
            full(k,n,d,deeper);
            // One that is only stepped over, too, last of all: as the eye moves on a quarter of it stands in for a tile that is not here yet, amid tiles in full.
            if (!rough && deeper && n.draft && !n.next && fine(n) && (n.asked<0 || now-n.asked>12)) wishes.push_back({k,near(reach(k,n.high),d)*.05});
            bool all=deeper;
            if (deeper) {
                for (int c=0;c<4;++c) {
                    const Key q{k.body,k.face,k.level+1,2*k.x+(c&1),2*k.y+(c>>1)};
                    const auto i=nodes.find(q);
                    if (i!=nodes.end() && i->second.ready) { if (!thrifty || !outside(q,n)) i->second.seen=now; if (all && !stands(stands,q,i->second,rough)) all=false; } else if (!outside(q,n)) all=false;
                }
                const double weight=near(reach(k,n.high),d);
                for (int c=0;c<4;++c) {
                    const Key q{k.body,k.face,k.level+1,2*k.x+(c&1),2*k.y+(c>>1)};
                    if (nodes[q].ready) { if (!all) seek(seek,q,weight,n.high,blind_); }
                    else if (outside(q,n)) { unsure(k,n,[&] { return outside(q,n); }); if (const bool stands=all && seenQuarter(n,c); stands || (loaded<spare && calm_)) want(q,weight*(stands ? 1 : 1e-3),!stands,!stands); }        // for the next turn of the head, while there are few and once all that is in the picture has come
                    else seek(seek,q,weight,n.high,blind_);
                }
                ++wanted; have+=all;
            }
            // What stood in its finer tiles in the last picture goes on doing so: where one is missing that has just come into sight, or is a draft yet, a
            // quarter of this one stands in. Until now they all gave way to it together, and to the ones above it if it was a draft itself: with every tile
            // on its way the ground fell back by up to nine levels and came again.
            const bool held=deeper && n.split==before && before;
            if (all || held) {
                if (picture) n.split=picture;
                n.opened=now; for (const auto& [_,c]:order(k)) {
                    const Key q{k.body,k.face,k.level+1,2*k.x+(c&1),2*k.y+(c>>1)};
                    auto& in=nodes[q];
                    // One that may be in the picture after all: until its own heights are here the quarter of this one stands in for it.
                    if (in.next && !rough && comes(in)) swap(in);
                    if (in.ready && gone(in)) { if (unsure(q,in,[&] { return gone(in); }) && (rough || !n.draft) && seenQuarter(n,c)) show(n,k,c); continue; }
                    if (in.ready && (all || in.split==before || stands(stands,q,in,rough))) self(self,q); else if (seenQuarter(n,c)) { show(n,k,c); if (!rough) full(k,n,d,false); }
                }
                return;
            }
            if (skyline.on) {
                std::array<Vec,4> rim; for (int c=0;c<4;++c) rim[std::size_t(c)]=n.tile.at(c&1,c>>1)*R-f.eye;
                skyline.add(n.centre-f.eye,n.reach,n.low-(n.high-n.low)*.1-1,rim);
            }
            show(n,k,-1);
        };
        out.sea=false;
        std::array<std::pair<double,int>,6> faces;
        for (int k=0;k<6;++k) { want({f.body,k,0,0,0},1e9); faces[std::size_t(k)]={fold ? k : planet::length(planet::Tile{k,0,0,0}.at(.5,.5)*eye-f.eye),k}; }
        std::sort(faces.begin(),faces.end());
        for (const auto& [_,k]:faces) walk(walk,{f.body,k,0,0,0});
        if (!ahead) {
            auto& state=rough_[f.body]; bool ready=true, full=false;
            if (rough) {
                bool hills=now-flew_<3, here=false; for (const auto& s:out.tiles) { const Node& n=*s.node; const double wide=n.tile.side(R); here|=wide/kGrid<=6; hills|=wide>200 && wide<kDraft*kGrid && n.high-n.low>wide*.05; }
                if (here && !hills) apart=6;
            }
            for (const auto& s:out.tiles) if (fine(*s.node)) { if (s.node->draft) ready=ready && stands(stands,{f.body,s.node->tile.face,s.node->tile.level,s.node->tile.x,s.node->tile.y},*s.node,false); else full=true; }
            // Back to drafts only at another place: the tiles in full under the eye would give way to coarse ones after a look aside.
            if (rough) state=!ready; else if (!full) state=!underfoot(f.body,f.eye,R,apart);
            // At a place far off the last tiles of the way are in full, as wide as they were wanted from up there: with those kept until the finest come in
            // full too, whoever has landed would look at a blur. Where they fill a good part of the picture and drafts eight times finer are here, those go first.
            if (!rough && !state && now-flew_<3) {
                double poor=0, all=0; const auto deep=[&](auto&& self, const Key& k, int left) -> bool { if (!left) return true; for (int c=0;c<4;++c) { const Key q{k.body,k.face,k.level+1,2*k.x+(c&1),2*k.y+(c>>1)}; const auto i=nodes.find(q); if (i!=nodes.end() && i->second.ready && self(self,q,left-1)) return true; } return false; };
                for (const auto& s:out.tiles) {
                    const Node& n=*s.node; const Key k{f.body,n.tile.face,n.tile.level,n.tile.x,n.tile.y}; const double d=away(n), wide=n.tile.side(R)*(s.quarter<0 ? 1 : .5), big=std::min(wide/std::max(d,wide*.5),2.); all+=big*big;
                    if (!n.draft && fits(k) && d<reach(k,n.high)*.125 && deep(deep,k,3)) poor+=big*big;
                }
                state=poor>all*.35;
            }
            if (state && !rough) apart=mixing();
        }
        // Whoever stands here stands on the finest tile that is loaded, drawn or not: one that was only guessed ahead may be a draft for good.
        if (!ahead && !rough && !fold) {
            Key k{}; Node* deepest=nullptr;
            for (int l=0;l<=kFinest;++l) {
                const double q=std::ldexp(1.0,l); const Key at{f.body,footFace,l,int(std::clamp(std::floor(footA*q),0.0,q-1)),int(std::clamp(std::floor(footB*q),0.0,q-1))};
                const auto i=nodes.find(at); if (i==nodes.end()) break; if (i->second.ready) { deepest=&i->second; k=at; }
            }
            if (deepest && deepest->draft && fine(*deepest)) {
                deepest->seen=now; if (deepest->next) swap(*deepest);
                else if (std::none_of(wishes.begin(),wishes.end(),[&](const Wish& w) { return w.key==k; })) full(k,*deepest,away(*deepest),false);
            }
        }
        std::sort(out.tiles.begin(),out.tiles.end(),[&](const Shown& a, const Shown& b) { return planet::length(a.ball.centre-f.eye)-a.ball.reach<planet::length(b.ball.centre-f.eye)-b.ball.reach; });
        // A phone spends as long on the knots of the ground as on its pixels: behind the nearest tiles every second one is enough.
        if (stride>1) for (std::size_t i=kFine;i<out.tiles.size();++i) out.tiles[i].far=out.tiles[i].node->tile.level>=4;
        if (picture && !fold) weld(out,pixel);
    }
    /// No step and no crack between the tiles near by, whatever they were made from: a draft, another piece of the survey, a quarter of a tile some levels
    /// wider that stands in for one that is late. Whoever is finer comes to the edge of the wider one, of two alike the second to the first, and the way
    /// is lost across the tile. Tiles that fit are left alone; once nothing comes or goes nothing is looked at.
    void weld(View& out, double pixel) {
        constexpr int S=kMesh+1; const double R=out.frame.radius; const Vec eye=out.frame.eye; const std::size_t many=std::min(out.tiles.size(),std::size_t(stride>1 ? 160 : 400)); seams=0;
        const auto signed_=[&] { std::uint64_t sign=std::uint64_t(out.frame.body)+1; for (std::size_t i=0;i<many;++i) sign+=number(out.tiles[i])*0x9E3779B97F4A7C15ull; return sign; }; bool moving=welded_ && planet::length(eye-seamEye_)>over*.002;
        for (std::size_t i=0;i<out.tiles.size();++i) { const auto& s=out.tiles[i]; const Node& n=*s.node; if (i<many) { moving|=n.raised!=0 || (n.moved && s.u.misc[0]>0); } }
        if (signed_()==sewn_ && !moving) { for (auto& s:out.tiles) if (Node& n=const_cast<Node&>(*s.node); !n.plain.empty()) { n.fade=1; s.u.misc[0]=float(2+young(n)); ++seams; } return; }
        seamEye_=eye;
        struct Piece { Shown* s; double x0, y0, x1, y1; int face; bool rim; }; std::vector<Piece> all; all.reserve(many);
        for (std::size_t i=0;i<many;++i) { auto& s=out.tiles[i]; const auto& t=s.node->tile; const double k=1/std::ldexp(1.0,t.level), w=s.quarter<0 ? k : k*.5, x=t.x*k+(s.quarter>0 ? s.quarter&1 : 0)*w, y=t.y*k+(s.quarter>0 ? s.quarter>>1 : 0)*w; all.push_back({&s,x,y,x+w,y+w,t.face,x<=0 || y<=0 || x+w>=1 || y+w>=1}); }
        std::sort(all.begin(),all.end(),[](const Piece& a, const Piece& b) { const auto &p=a.s->node->tile, &q=b.s->node->tile; return std::tie(p.level,p.face,p.x,p.y,a.s->quarter)<std::tie(q.level,q.face,q.x,q.y,b.s->quarter); });
        // As they would be drawn by themselves; what was drawn the last time is kept to be compared with.
        struct Sewn { Node* n; std::vector<float> was; bool now; double small; }; std::vector<Sewn> sewn; std::vector<const Piece*> near; const auto known=[&](const Node* n) { return std::find_if(sewn.begin(),sewn.end(),[&](const Sewn& s) { return s.n==n; }); };
        for (auto& s:out.tiles) if (Node& n=const_cast<Node&>(*s.node); !n.plain.empty()) { sewn.push_back({&n,std::vector<float>(S*S),false,0}); for (std::size_t c=0;c<S*S;++c) { sewn.back().was[c]=n.knots[c].was; n.knots[c].was=n.plain[c]; } n.plain.clear(); }
        for (std::size_t me=0;me<all.size();++me) {
            const Piece& p=all[me]; Node& n=const_cast<Node&>(*p.s->node); const double q=std::ldexp(1.0,n.tile.level), e=1e-9/q; near.clear();
            for (std::size_t o=0;o<me;++o) { const Piece& w=all[o]; if (w.s->node!=p.s->node && (w.face==p.face ? w.x0<=p.x1+e && w.x1>=p.x0-e && w.y0<=p.y1+e && w.y1>=p.y0-e : w.rim && p.rim)) near.push_back(&w); }
            if (near.empty()) continue;
            const int H=p.s->quarter<0 ? kMesh : kMesh/2, i0=p.s->quarter>0 ? (p.s->quarter&1)*H : 0, j0=p.s->quarter>0 ? (p.s->quarter>>1)*H : 0; const auto mine=known(&n); const bool sewnBefore=mine!=sewn.end() && mine->now; const double way=young(n);
            // How far the ground of a knot of the rim is from that of the neighbour it lies on; false where none does.
            const auto off=[&](int i, int j, double& by_, double& may) {
                const std::size_t c=std::size_t((j0+j)*S+i0+i); const auto& t=n.knots[c]; const Vec at=n.centre+Vec{t.at[0],t.at[1],t.at[2]}; const double tall=planet::length(at); const Vec dir=at*(1/tall); const double a=(n.tile.x+double(i0+i)/kMesh)/q, b=(n.tile.y+double(j0+j)/kMesh)/q;
                for (const Piece* w:near) {
                    double x=a, y=b; const double m=std::ldexp(1.0,w->s->node->tile.level), r=w->face==p.face ? e : 1e-7/m; if (w->face!=p.face) { const auto& f=planet::kFaces[w->face]; const double k=planet::dot(dir,f.out); if (k<=.1) continue; x=std::atan(planet::dot(dir,f.across)/k)*2/planet::kPi+.5; y=std::atan(planet::dot(dir,f.along)/k)*2/planet::kPi+.5; }
                    if (x<w->x0-r || x>w->x1+r || y<w->y0-r || y>w->y1+r) continue;
                    double h; const auto& g=*w->s->node;
                    if (g.tile.level==n.tile.level && w->face==p.face) {        // knot on knot
                        const auto& o=g.knots[std::size_t((j0+j+(n.tile.y-g.tile.y)*kMesh)*S+i0+i+(n.tile.x-g.tile.x)*kMesh)]; const Vec there=g.centre+Vec{o.at[0],o.at[1],o.at[2]}; h=planet::length(there)-R+(o.morph!=0 ? o.morph*turned(there,eye,g.end) : 0)+o.was*double(g.fade)+g.raised;
                    } else if (!through(g,std::clamp(x*m-g.tile.x,0.,1.),std::clamp(y*m-g.tile.y,0.,1.),dir,eye,R,h)) continue;
                    by_=h+R-tall-t.morph*turned(at,eye,n.end)-t.was*(sewnBefore ? 1. : way)-n.raised; may=std::max(planet::length(at-eye),.3)*pixel; return true;
                }
                return false;
            };
            double d, may; bool torn=false;
            for (int k=0;k<H && !torn;k+=H/2) for (const auto [i,j]:{std::pair{k,0},std::pair{H,k},std::pair{H-k,H},std::pair{0,H-k}}) if (off(i,j,d,may) && std::fabs(d)>may) { torn=true; break; }
            if (!torn) continue;
            double rim[4][S]{}; bool sure[4][S]{};      // south, north along i; west, east along j
            for (int k=0;k<=H;++k) { sure[0][k]=off(k,0,rim[0][k],may); sure[1][k]=off(k,H,rim[1][k],may); sure[2][k]=off(0,k,rim[2][k],may); sure[3][k]=off(H,k,rim[3][k],may); }
            for (int s=0;s<4;++s) {     // where nobody lies beside it the edge goes from corner to corner
                if (!sure[s][0]) rim[s][0]=0; if (!sure[s][H]) rim[s][H]=0; sure[s][0]=sure[s][H]=true;
                for (int a=0;a<H;) { int b=a+1; while (!sure[s][b]) ++b; for (int k=a+1;k<b;++k) rim[s][k]=rim[s][a]+(rim[s][b]-rim[s][a])*(k-a)/(b-a); a=b; }
            }
            if (!sewnBefore) {
                if (mine==sewn.end()) sewn.push_back({&n,{},true,may*.2}); else { mine->now=true; mine->small=may*.2; }
                n.plain.resize(S*S); for (std::size_t c=0;c<S*S;++c) { n.plain[c]=n.knots[c].was; n.knots[c].was=float(n.plain[c]*way); }
            }
            const double a=rim[0][0], b=rim[0][H], c=rim[1][0], g=rim[1][H];
            for (int j=0;j<=H;++j) for (int i=0;i<=H;++i) {
                const double x=double(i)/H, y=double(j)/H; const float w=float(rim[0][i]*(1-y)+rim[1][i]*y+rim[2][j]*(1-x)+rim[3][j]*x-(a*(1-x)*(1-y)+b*x*(1-y)+c*(1-x)*y+g*x*y));
                auto& k=n.knots[std::size_t((j0+j)*S+i0+i)]; k.was=float(n.plain[std::size_t((j0+j)*S+i0+i)]*way)+w;      // of two quarters side by side both say the same of the line between them
            }
            n.fade=1; ++seams;
        }
        for (auto& s:out.tiles) if (!s.node->plain.empty()) s.u.misc[0]=float(2+young(*s.node));
        welded_=false;
        for (auto& [n,was,now,small]:sewn) {       // one that lies as in the last picture needs no word to the card, and its shadow stays
            welded_|=now; bool same=now && !was.empty(); for (std::size_t c=0;c<was.size() && same;++c) same=std::fabs(was[c]-n->knots[c].was)<small;
            if (same) for (std::size_t c=0;c<was.size();++c) n->knots[c].was=was[c]; else { hem(*n); ++n->made; }
        }
        sewn_=signed_();
    }
    int seams=0;        // tiles whose edges had to be closed in the last picture
    /// What a tile needs to be drawn from this eye; misc is the caller's.
    Uniforms uniforms(const Frame& f, const Node& n, const Key& k, double pixel, float ago=0) const {
        Uniforms u{}; const double R=f.radius;
        const auto col=[&](Vec v) { const auto q=f.toSceneAxis(v); return float3{float(q.x/f.unit),float(q.y/f.unit),float(q.z/f.unit)}; };
        put(u.place,iceAt(f),float(std::fmod(now,512))); put(u.cliff,{float(std::fmod(f.eye.x,4096)),float(std::fmod(f.eye.y,4096)),float(std::fmod(f.eye.z,4096))},float(planet::length(f.eye)-R));
        put(u.turn[0],col({1,0,0}),float(2*n.tile.side(R)/kGrid)); put(u.turn[1],col({0,1,0}),0); put(u.turn[2],col({0,0,1}),f.body==shoal ? -1.f : ago);
        put(u.offset,f.toScene(n.centre),float(f.unit));
        put(u.centre,{float(n.centre.x),float(n.centre.y),float(n.centre.z)},float(R));
        put(u.across,f.toSceneAxis(n.across),float(n.slope));
        put(u.along,f.toSceneAxis(n.along),float(k.level ? split(k.level-1,R,pixel)/f.unit : 1e30));
        return u;
    }
    /// After choose(): the tiles that throw shadows within `reach`, in sight or not, from what is loaded. In sight they are those that are drawn.
    void casters(const Frame& f, double pixel, double reach, std::vector<Shown>& out) {
        out.clear(); pixel=std::max(pixel,2*std::tan(.31)/1440)/share; const double R=f.radius;
        const auto show=[&](const Node& n, const Key& k, int quarter, bool rough) {
            Shown s{&n,{},quarter,{n.centre,n.reach}}; s.u.misc[0]=float(k.level ? young(n)+(n.plain.empty() ? 0 : 2) : 0); s.few=stride==1 && coarse>0 && n.tile.side(R)/kMesh<coarse*pixel*std::max(planet::length(n.centre-f.eye)-n.reach,0.0);
            s.low=rough; out.push_back(s);
        };
        const auto walk=[&](auto&& self, const Key& k) -> void {
            const auto i=nodes.find(k); if (i==nodes.end() || !i->second.ready) return;
            Node& n=i->second; const double d=std::max(planet::length(n.centre-f.eye)-n.reach,0.0); if (d>reach) return;
            const auto child=[&](int c) { return Key{k.body,k.face,k.level+1,2*k.x+(c&1),2*k.y+(c>>1)}; }; const auto there=[&](int c) { const auto q=nodes.find(child(c)); return q!=nodes.end() && q->second.ready; };
            n.seen=now; const bool drawn=n.opened==now;
            const bool finer=k.level<24 && n.tile.side(R)/kGrid>.008 && d<split(k.level,R,pixel); if (drawn || (finer && there(0) && there(1) && there(2) && there(3))) {
                for (int c=0;c<4;++c) if (there(c)) self(self,child(c)); else show(n,k,c,true);
                return;
            }
            show(n,k,-1,finer);
        };
        for (int face=0;face<6;++face) walk(walk,{f.body,face,0,0,0});
    }
    /// After choose() of this body, for the nested maps of the sun: the tiles of the picture and those beside it whose shadow falls into it. A low sun throws the
    /// shadow of a rim over tens of kilometres, and without the rim's tiles it ended in a straight cut along the edge of the picture and was another from every height.
    /// What lies there is asked for a level coarser than it would be drawn, behind all that is seen. Returns how high the highest of them stands towards the sun over the eye, m.
    double shaders(const Frame& f, double pixel, const float3 (&planes)[4], const View& v, std::vector<Shown>& out) {
        out.clear(); if (v.tiles.empty()) return 0;
        out=v.tiles; pixel=std::max(pixel,2*std::tan(.31)/1440); const double R=f.radius; const Vec sun=planet::normalize(f.toBodyAxis(f.sun)); const auto last=pictures_.find(f.body);
        double low=1e30, far=0, up=0; for (const auto& t:v.tiles) { low=std::min(low,std::max(t.node->bottom,t.node->low-(t.node->high-t.node->low))); far=std::max(far,planet::length(t.ball.centre-f.eye)+t.ball.reach); up=std::max(up,planet::dot(sun,t.ball.centre-f.eye)+t.ball.reach); }
        if (last==pictures_.end() || folds(f.body)) return up;
        const std::uint32_t picture=last->second.first; Vec side[4]; for (int i=0;i<4;++i) side[i]=f.toBodyAxis(planes[i]);
        const double floor=R+low; const std::size_t most=std::size_t(stride>1 ? 48 : 160);
        // Does the shadow of a ball fall into the picture: is there a place along the ray behind it that all four sides of the view hold, and no farther than what is seen?
        const auto falls=[&](Vec c, double reach) {
            const double b=planet::dot(c,sun), q=b*b-(planet::dot(c,c)-floor*floor); if (b+reach<=0) return false;      // it lies in the night itself
            double from=0, to=q>0 ? std::max(b-std::sqrt(q),0.)+reach : std::max(b,0.)+reach;      // down to the lowest ground that is seen, or past the limb
            const Vec d=c-f.eye; for (const Vec& n:side) { const double at=planet::dot(n,d)+reach, by=-planet::dot(n,sun); if (std::fabs(by)<1e-9) { if (at<0) return false; } else if (by>0) from=std::max(from,-at/by); else to=std::min(to,-at/by); }
            if (from>to) return false;
            const double near=std::clamp(planet::dot(d,sun),from,to); return planet::length(d-sun*near)-reach<far;
        };
        const auto put_=[&](const Node& n, const Key& k, int quarter, bool rough) {
            Shown s{&n,{},quarter,{n.centre,n.reach}}; s.u=uniforms(f,n,k,pixel,v.ago); s.u.misc[0]=float(k.level ? young(n) : 0); if (rough) sink_(f,s); s.u.misc[1]=v.tiles.front().u.misc[1]<0 ? -1.f : sea_ && n.tile.side(R)/kGrid>=30 ? 1.f : 0.f; s.u.misc[2]=.12f; s.low=rough;
            s.few=stride==1 && coarse>0 && n.tile.side(R)/kMesh<coarse*pixel*std::max(planet::length(n.centre-f.eye)-n.reach,0.0); out.push_back(s); up=std::max(up,planet::dot(sun,n.centre-f.eye)+n.reach);
        };
        const std::size_t seen=out.size();
        // While the picture is of tiles in full, a fine draft beside it stands metres over the ground or under it, for only those that are shown are put right (choose(), raised):
        // one of the finest, a pace wide, hung over a beach for good and laid a black square on the sand. The wider tile above throws the shadow till it has come in full.
        const auto r_=rough_.find(f.body); const auto m_=apart_.find(f.body); const double most_=r_!=rough_.end() && !r_->second ? m_!=apart_.end() ? m_->second : mixing() : 0;
        const auto aloft=[&](const Node& n) { return n.draft && n.shown!=picture && n.tile.side(R)/kGrid<=most_; };
        const auto walk=[&](auto&& self, const Key& k) -> void {
            const auto i=nodes.find(k); if (i==nodes.end() || !i->second.ready) return;
            Node& n=i->second; const bool here=n.shown==picture; if ((here && n.parts==15) || !falls(n.centre,n.reach)) return;
            n.seen=now; const double d=std::max(planet::length(n.centre-f.eye)-n.reach,0.0);
            const bool open=n.opened==now || here, deeper=open || (k.level<kFinest && n.tile.side(R)/kGrid>.5 && d*shy_<split(k.level,R,pixel) && out.size()-seen<most);
            if (!deeper) { if (!aloft(n)) put_(n,k,-1,false); return; }
            Key child[4]; bool there[4]; int lacks=0;
            for (int c=0;c<4;++c) { child[c]={k.body,k.face,k.level+1,2*k.x+(c&1),2*k.y+(c>>1)}; const auto w=nodes.find(child[c]); there[c]=(here && (n.parts>>c&1)) || (w!=nodes.end() && w->second.ready && (w->second.opened==now || !aloft(w->second))); lacks+=!there[c]; }
            for (int c=0;c<4;++c) if (!there[c]) {
                constexpr int H=kMesh/2, S=kMesh+1; const auto at=[&](int i, int j) { const auto& a=n.knots[std::size_t(((c>>1)*H+j)*S+(c&1)*H+i)].at; return n.centre+Vec{a[0],a[1],a[2]}; };
                const Vec mid=at(H/2,H/2); double wide=0; for (int j=0;j<=H;j+=H/2) for (int i=0;i<=H;i+=H/2) wide=std::max(wide,planet::length(at(i,j)-mid));
                if (!falls(mid,wide*1.2)) { there[c]=true; --lacks; continue; }
                auto& w=nodes[child[c]]; w.seen=now; if (w.asked<0 || now-w.asked>12) wishes.push_back({child[c],1e-2/(1+child[c].level),true,false});
            }
            // Until all four are here the tile throws its shadow whole: a rim half of which is fine has a step in its shadow.
            if (lacks && !open) { if (!aloft(n)) put_(n,k,-1,true); return; }
            for (int c=0;c<4;++c) { if (here && (n.parts>>c&1)) continue; const auto w=nodes.find(child[c]); if (w!=nodes.end() && w->second.ready && (w->second.opened==now || !aloft(w->second))) self(self,child[c]); else if (!there[c] && !aloft(n)) put_(n,k,c,true); }
        };
        for (int face=0;face<6;++face) walk(walk,{f.body,face,0,0,0});
        // More than there is room for: all of them a little coarser. The two bounds lie apart, or it would go to and fro.
        const double full=double(out.size()-seen)/double(most); if (full>.9) shy_=std::min(shy_*1.1,16.); else if (full<.35) shy_=std::max(shy_/1.02,stride>1 ? 3. : 1.8);
        return up;
    }
    /// Ground out of sight stays coarse for good, and a coarse mesh stands over the edge of the fine one beside it: lowered by what it may be wrong. While a beach came in,
    /// quarters a kilometre wide beside the picture lay metres over its sand, and all of it was black for a moment.
    static void sink_(const Frame& f, Shown& s) {
        const Node& n=*s.node; put(s.u.offset,f.toScene(n.centre-planet::normalize(n.centre)*(n.tile.side(f.radius)/kMesh*std::clamp(n.slope,.05,1.)*.5)),float(f.unit));
    }
    /// What the shader wants to know of each of them: only for a frame that draws some.
    void dress(const Frame& f, double pixel, std::vector<Shown>& out) const {
        pixel=std::max(pixel,2*std::tan(.31)/1440)/share; const double R=f.radius;
        for (auto& s:out) {
            const Node& n=*s.node; const auto& t=n.tile; const float fresh=s.u.misc[0]; s.u=uniforms(f,n,{f.body,t.face,t.level,t.x,t.y},pixel);
            s.u.misc[0]=fresh; s.u.misc[1]=sea_ && t.side(R)/kGrid>=30 ? 1.f : layered_ ? -1.f : 0.f; s.u.misc[2]=.12f; if (folds(f.body)) s.u.turn[1][3]=2;
            if (s.low) sink_(f,s);
        }
    }
    static std::uint64_t number(const Shown& s) { const auto& t=s.node->tile; return (std::uint64_t(s.node->made)*4+s.few*2+s.low)*0x9E3779B97F4A7C15ull^(std::uint64_t(s.quarter+1)<<61|std::uint64_t(t.face)<<58|std::uint64_t(t.level)<<52|std::uint64_t(std::uint32_t(t.x))<<26|std::uint32_t(t.y)); }
    /// For checks: how many of these sights (unit, axes of the body) meet ground that is loaded and not drawn, a hole in the picture.
    /// `where`: the last such place. The first `far` metres count.
    int bare(const View& v, const std::vector<Vec>& sights, double far, Vec* where=nullptr) const {
        const double R=v.frame.radius; int out=0;
        const auto drawnAt=[&](int face, double a, double b) {
            for (const auto& t:v.tiles) {
                const auto& q=t.node->tile; if (q.face!=face) continue; const double k=std::ldexp(1.0,q.level), x=a*k-q.x, y=b*k-q.y, e=.02;
                if (x<-e || y<-e || x>1+e || y>1+e) continue;
                if (t.quarter<0) return true;
                const double i=x*2-(t.quarter&1), j=y*2-(t.quarter>>1); if (i>=-e && j>=-e && i<=1+e && j<=1+e) return true;
            }
            return false;
        };
        const auto drawn=[&](Vec d) { double a, b; const int face=planet::faceOf(d,a,b); return drawnAt(face,(a+1)/2,(b+1)/2); };
        const bool fold=folds(v.frame.body);
        for (const Vec& s:sights) {
            if (fold) { Hit hit; if (cast(v.frame.body,v.frame.eye,s,far,hit) && !drawnAt(hit.face,hit.u,hit.v)) { ++out; if (where) *where=planet::normalize(v.frame.eye+s*hit.way); } continue; }
            double t=0, was=0; bool met=false;
            for (int n=0;n<400 && t<far;++n) {
                const Vec p=v.frame.eye+s*t; const double r=planet::length(p); double h=0; if (!height(v.frame.body,p*(1/r),R,h)) break;
                const double over=r-R-h; if (v.layered && r<R-60 && planet::length(v.frame.eye)>R) break;      // under water that hides what lies there
                if (over<=0) { met=n>0; break; }
                if (r-R>3e4 && planet::dot(s,p)>0) break;
                was=t; t+=std::max(over*.5,t*.002+.01);
            }
            if (!met) continue;
            for (int n=0;n<12;++n) { const double m=(was+t)/2; const Vec p=v.frame.eye+s*m; const double r=planet::length(p); double h=0; height(v.frame.body,p*(1/r),R,h); (r-R-h>0 ? was : t)=m; }
            const Vec d=planet::normalize(v.frame.eye+s*t); if (!drawn(d)) { ++out; if (where) *where=d; }
        }
        return out;
    }
    void asked(const Key& k) { nodes[k].asked=now; }
    /// The eye is on its way to a place and will see it from `distance`: the ground there is asked for already, level by level, behind all that is in the
    /// picture now. Only the tiles the place lies in and their sisters; what lies around is chosen once it is seen.
    void foresee(int body, Vec dir, double R, double distance) {
        double u, v; int face=planet::faceOf(dir,u,v); u=(u+1)/2; v=(v+1)/2; const double was=std::exchange(over,std::max(distance*.5,1.5)); const bool steep=std::exchange(steep_,folds(body));
        if (steep_) { Hit hit; double r; if (!under(body,dir,0,hit,r)) { over=was; steep_=steep; return; } face=hit.face; u=hit.u; v=hit.v; }
        for (int level=1;level<=kFinest && planet::Tile{0,level-1,0,0}.side(R)/kGrid>least && distance<split(level-1,R,pixel_);++level) {
            const double q=std::ldexp(1.0,level-1); const int x=int(std::clamp(std::floor(u*q),0.0,q-1)), y=int(std::clamp(std::floor(v*q),0.0,q-1));
            for (int c=0;c<4;++c) {
                const Key k{body,face,level,2*x+(c&1),2*y+(c>>1)}; auto& n=nodes[k]; n.seen=now;
                if (!n.ready && (n.asked<0 || now-n.asked>12)) wishes.push_back({k,1e-3/level,true,distance<split(level,R,pixel_)*kSure});
            }
        }
        over=was; steep_=steep;
    }
    /// The level a place is drawn at from `distance`, for depth() to be held against.
    int depthFor(double R, double distance) {
        const double was=std::exchange(over,std::max(distance*.5,1.5)); int level=0; while (level<kFinest && planet::Tile{0,level,0,0}.side(R)/kGrid>least && distance<split(level,R,pixel_)) ++level; over=was; return level;
    }
    /// The same with the eye sent ahead: `f` is the picture at the end of the flight, and its tiles are asked for before those of the picture now, which are
    /// only flown over. All levels at once and as drafts first, so that the place stands when the camera comes; what stays is asked for in full behind them.
    /// Returns how much of that picture is here, 0..1: a tile that is missing counts whole, a draft that waits for its own heights for less.
    /// The way down to the place itself and to what lies under the eye goes first, to the bottom: four tiles a level against twenty of the whole picture, so its
    /// middle is sharp when the camera comes, and the rest gets finer around it.
    double scout(const Frame& f, double pixel, const float3 (&planes)[4], const View& like, Vec place={}) {
        for (auto& w:wishes) if (w.weight<1e6) w.draft=true;
        std::vector<Wish> now; now.swap(wishes); const auto was=std::tuple(over,pixel_,steep_,wanted,have); View out; out.layered=like.layered; blind_=12; ahead_=true; lacks_=rough_left_=0; flew_=this->now; apart_[f.body]=mixing();
        choose(f,pixel,planes,like.sea,out); blind_=4; ahead_=false; std::tie(over,pixel_,steep_,wanted,have)=was;
        struct Way { int face=-1; double u=0, v=0; } ways[2]; int many=0;
        for (const Vec& at:{place,f.eye}) { if (!(planet::length(at)>0)) continue; const Vec dir=planet::normalize(at); Way w; w.face=planet::faceOf(dir,w.u,w.v); w.u=(w.u+1)/2; w.v=(w.v+1)/2; if (folds(f.body)) { Hit hit; double r; if (!under(f.body,dir,0,hit,r)) continue; w={hit.face,hit.u,hit.v}; } ways[many++]=w; }
        const auto below=[&](const Key& k) { const double q=std::ldexp(1.0,k.level-1); return k.level>0 && std::any_of(ways,ways+many,[&](const Way& w) { return w.face==k.face && int(std::clamp(std::floor(w.u*q),0.0,q-1))==k.x>>1 && int(std::clamp(std::floor(w.v*q),0.0,q-1))==k.y>>1; }); };
        for (auto& w:wishes) if (!w.later) { const bool first=!nodes[w.key].ready; w.weight=(first ? below(w.key) ? 1e7-w.key.level*1e5 : 1e6 : 1e5)+std::min(w.weight,1e4); w.draft=first; }
        std::set<std::tuple<int,int,int,int>> mine; for (const auto& w:wishes) mine.insert({w.key.face,w.key.level,w.key.x,w.key.y});
        for (const auto& w:now) if (w.key.body!=f.body || !mine.count({w.key.face,w.key.level,w.key.x,w.key.y})) wishes.push_back(w);
        const double here=double(out.tiles.size()); return here<1 ? 0 : (1-lacks_/(lacks_+here))*(1-kDraftShare*std::min(rough_left_/here,1.));
    }
    /// Does fine ground in full lie under the eye?
    bool underfoot(int body, Vec eye, double R, double mesh) const {
        double a, b; const int face=planet::faceOf(planet::normalize(eye),a,b); a=(a+1)/2; b=(b+1)/2;
        for (int l=0;l<=kFinest;++l) {
            const double k=std::ldexp(1.0,l); const auto i=nodes.find({body,face,l,int(std::clamp(std::floor(a*k),0.0,k-1)),int(std::clamp(std::floor(b*k),0.0,k-1))}); if (i==nodes.end()) return false;
            if (i->second.ready && !i->second.draft && planet::Tile{0,l,0,0}.side(R)/kGrid<=mesh) return true;
        }
        return false;
    }
    enum class Way { Here, Wanted, Gone };
    /// What has become of a tile that was asked for; Gone: nobody has looked for it for `patience` seconds, and it may be asked for again.
    Way still(const Key& k, double patience) {
        const auto i=nodes.find(k); if (i==nodes.end() || (i->second.ready && !(i->second.draft && i->second.asked>=0))) return Way::Here;
        if (now-i->second.seen<=patience) return Way::Wanted; i->second.asked=-1; return Way::Gone;
    }
    bool fading() const { return now-born_<kTurned; }

    /// within: how far the materials of the ground show, grains: how far single ones may, m; hidden: where something will cover it whole, half the picture's size, r.
    void draw(gfx::Device& dev, aiverse::render::Renderer3D& r, const View& v, Macro& macro, double within, double grains, const Forest* forest, gfx::TextureHandle hidden={}) const {
        if (v.tiles.empty()) return;
        const Vec at=v.frame.eye; bool close=true; std::uint32_t now_=0; int chart=-1; const bool fold=v.tiles.front().node->folded; Vec stands=planet::normalize(at);
        if (fold) { Hit hit; if (nearest(v.frame.body,at,hit)) stands=upright(v.frame.body,hit); }
        const auto bound=[&](bool near) {
            bindSun(r); v.air.bind(dev,4); dev.setTexture(11,near ? hidden.valid() ? hidden : blank : v.photo.valid() ? v.photo : blank); dev.setTexture(12,v.season.valid() ? v.season : blank); Forest::bindGround(dev,forest,v.frame.body,4);
            if (near) macro.bind(dev,v.frame,9,3,stands,chart);
            const auto trod=prints && near ? prints->texture(v.frame.body) : gfx::TextureHandle{}; dev.setTexture(Prints::kSlot,trod.valid() ? trod : blank);
        };
        const double treeless=grains*macro.bare(v.frame.body,lean_);
        struct Sort { gfx::PipelineHandle pipe; bool close; int chart; }; std::vector<Sort> sorts; std::size_t seen=0;
        for (const auto& t:v.tiles) {
            if (t.deep) continue;
            // The ball of a wide tile holds the eye that is a hundred metres over it: no nearer than its highest place is below.
            const double away=std::max(planet::length(t.ball.centre-at)-t.ball.reach,planet::length(at)-v.frame.radius-t.node->high); close=away<within;
            // Before they are needed, for the driver takes its time.
            if (over<2e5 && &t==&v.tiles.front()) { int k=t.kind|kNear|(t.node->snow ? kFrost : 0); if (blunt) k=few(k); else if (broad && !(k&kVoid)) k|=kWet; if (kin[std::size_t(k)].state==0) asks|=1u<<k; if (!blunt && grains>0 && away<grains*(lean_ ? 1.1 : 8)+(lean_ ? 0 : 20) && kin[std::size_t(k|kGrains)].state==0) asks|=1u<<(k|kGrains); }
            const auto pipe=high(fit(t.kind|(broad && close && !(t.kind&kVoid) ? kWet : 0)|(close ? kNear|(t.node->snow ? kFrost : 0)|((blunt ? above<1.2 : away<(t.node->wood ? grains : treeless)) ? kGrains : 0) : 0)));
            const int was=chart; if (fold && close) { double x, y; chart=planet::faceOf(planet::cross(t.node->across,t.node->along),x,y); }
            if (packs) {      // near before far, roughly: what stands in front hides the rest before it is painted
                std::size_t k=0; while (k<sorts.size() && !(sorts[k].pipe.id==pipe.id && sorts[k].close==close && sorts[k].chart==chart)) ++k; if (k==sorts.size()) sorts.push_back({pipe,close,chart});
                if (seen==std::size_t(kPack) || seen==std::size_t(kPack*4)) apart(); ++seen; heap(t,t.few,true,int(k)); continue;
            }
            if (pipe.id!=now_) { now_=pipe.id; dev.setPipeline(pipe); bound(close); } else if (chart!=was) macro.bind(dev,v.frame,9,3,stands,chart);
            if (beneath && wading==v.frame.body) { auto u=t.u; const auto at=corners(dev,*t.node,true,u); dev.setUniforms(0,&u,sizeof u); dev.setVertexBuffer(at); } else dev.setUniforms(0,&t.u,sizeof t.u), dev.setVertexBuffer(t.node->vb);
            dev.setTexture(1,t.node->form); dev.setTexture(2,t.node->look); dev.setTexture(3,t.node->kind);
            mesh(dev,t,t.few);
        }
        if (packs) lay(dev,1,nullptr,[](const Shown&, float*) {},[&](int k) { chart=sorts[std::size_t(k)].chart; dev.setPipeline(sorts[std::size_t(k)].pipe); bound(sorts[std::size_t(k)].close); });
        // One corner of nothing, so that a shader has drawn once before anybody comes down, or goes to a body of the other sort. One in a picture.
        if (rehearsal>=0 && !v.tiles.empty()) {
            const auto& t=v.tiles.front(); const int k=rehearsal; rehearsal=-1; const decltype(t.u) nothing{};
            tried|=1u<<k; dev.setPipeline(kin[std::size_t(k)].pipe); bound(true);
            if (packs) { copies_={}; dev.setUniforms(0,&copies_,sizeof copies_); const auto& p=packs_[std::size_t(t.node->pack)]; dev.setTexture(1,p.skins); dev.setTexture(2,p.knots); }
            else dev.setUniforms(0,&nothing,sizeof nothing), dev.setVertexBuffer(t.node->vb); dev.setTexture(1,t.node->form); dev.setTexture(2,t.node->look); dev.setTexture(3,t.node->kind);
            // Behind the film only one program draws first in a picture, the others are left out: this one is meant.
            if (patient) patient(false); dev.setIndexBuffer(ib); dev.drawIndexed(3); if (patient) patient(true);
        }
    }
    /// For a rehearsal of a body that is not in the picture: one of its tiles, folded up into a point.
    bool stage(View& v) const { const auto i=nodes.find({v.frame.body,0,0,0,0}); if (i==nodes.end() || !i->second.ready) return false; Shown t{}; t.node=&i->second; v.tiles.push_back(t); return true; }
    /// The shader that draws for the first time in the next picture is named.
    bool rehearses() const { return rehearsal>=0; }
    /// The eye rests; rehearse: and nobody is near the ground, so the shader untried() has named may draw for the first time.
    void rest(bool on, bool rehearse) { calm=on; if (!rehearse) rehearsal=-1; }
    /// What a body draws with from its orbit and on the way down, with air or without. Asks for what is not built; true while some of it is not.
    bool unbuilt(bool airy) const { bool some=false; for (const int k:sort(airy)) if (const int s=kin[std::size_t(k)].state; s<2) { if (!s) asks|=1u<<k; some=true; } return some; }
    /// The near ground of such a world has yet to be built or to draw for the first time.
    bool untried(bool airy, bool here=true) { if (unbuilt(airy)) return true; for (const int k:sort(airy)) if ((here || !(k&kNear)) && kin[std::size_t(k)].state==2 && !(tried>>k&1)) { rehearsal=k; return true; } return false; }
    /// The longest four, all of a ground looked at from a man's height: single grains and frost come only there. As untried(), but each draws as soon as it is built. True while one of them has yet to.
    bool unseen() {
        bool some=false; for (const int k:{kNear|kWet|kGrains,kNear|kWet|kGrains|kFrost,kNear|kWet|kFrost,kNear|kWet}) {
            const int s=kin[std::size_t(k)].state; if (s==2 && !(tried>>k&1)) { rehearsal=k; return true; }
            if (s<2) { if (!s && !some) asks|=1u<<k; some=true; } }
        return some;
    }
    /// Where no light of the day comes: black, and its depth.
    void dark(gfx::Device& dev, const View& v) const {
        dev.setPipeline(darkPipe); dev.setIndexBuffer(ib);
        if (packs) { for (const auto& t:v.tiles) if (!t.deep) heap(t,false,true); lay(dev,0,nullptr,[](const Shown&, float* misc) { misc[3]=1; },[](int) {}); return; }
        for (const auto& t:v.tiles) { if (t.deep) continue; auto u=t.u; u.misc[3]=1; const auto at=corners(dev,*t.node,beneath && wading==v.frame.body,u); dev.setUniforms(0,&u,sizeof u); dev.setVertexBuffer(at); mesh(dev,t); }
    }
    void drawSea(gfx::Device& dev, aiverse::render::Renderer3D& r, const View& v) const {
        if (!v.sea) return;
        dev.setPipeline(waterPipe); bindSun(r); v.air.bind(dev,4); dev.setTexture(12,blank); dev.setIndexBuffer(ib);
        for (const auto& t:v.tiles) {
            if (t.u.misc[1]>0 || t.node->low>=0) continue;
            if (packs) { heap(t,false,false); continue; }
            auto u=t.u; u.misc[1]=2;
            dev.setUniforms(0,&u,sizeof u); dev.setVertexBuffer(t.node->vb); dev.drawIndexed(std::uint32_t(kMesh*kMesh*6/(stride*stride)));
        }
        if (packs) lay(dev,1,nullptr,[](const Shown&, float* misc) { misc[1]=2; },[](int) {});
    }
    /// Depth alone, for the engine's sun shadow; bed: of the land under the sea, for a lamp under water.
    /// Without the skirts: a low sun meets those walls face on, the slope pushes them back less than the ground around, and their upper rim
    /// threw a thin shadow along every border of a tile.
    void cast(gfx::Device& dev, const View& v, const mat4& clip, double within, bool bed=false) const { cast(dev,v.frame,v.tiles,clip,within,bed); }
    void cast(gfx::Device& dev, const Frame& f, const std::vector<Shown>& tiles, const mat4& clip, double within, bool bed=false) const {
        dev.setPipeline(castPipe); dev.setIndexBuffer(ib);
        for (const auto& t:tiles) {
            if (t.deep) continue;
            if (const Vec c=t.ball.centre-f.eye; planet::length(c)-t.ball.reach>within || !f.column.meets(c,t.ball.reach)) continue;
            // As fine as the ground it is compared with, or as the map can tell.
            const bool few=stride==1 && (t.few || (coarse>0 && t.node->tile.side(f.radius)/kMesh<f.column.texel*2));
            if (packs) { heap(t,few,false); continue; }
            auto u=t.u; std::memcpy(u.clip,clip.m,sizeof u.clip); u.misc[3]=0; if (bed) u.misc[1]=0; const auto at=corners(dev,*t.node,wading==f.body,u);
            dev.setUniforms(0,&u,sizeof u); dev.setVertexBuffer(at); mesh(dev,t,few,false);
        }
        if (packs) lay(dev,0,&clip,[&](const Shown&, float* misc) { misc[3]=0; if (bed) misc[1]=0; },[](int) {});
    }
    /// The ground without light for the layers: Frame::groundSheet, groundMarks, groundDepth. normals: instead of the marks, for the eye under water.
    /// few: a mesh of a quarter of the triangles, enough for clouds to end at the ground.
    /// plain: where only the depth is read, over a body without seas and streets: no textures to bind for each tile.
    void sheet(gfx::Device& dev, const View& v, const mat4& clip, bool normals=false, bool few=false, bool plain=false) const {
        const bool knee=!plain && std::any_of(v.tiles.begin(),v.tiles.end(),[](const auto& t) { return t.u.turn[2][3]<0; });
        if (knee && !kneeAsked) {
            kneeAsked=true; gfx::ShaderDesc d; d.glslVertex=kneeVertex.c_str(); d.glslFragment=kneeFragment.c_str(); d.uniformSlots=1; d.textureSlots=kneeTextures; d.label="World ground sheet, knee-deep"; kneeShader=dev.createShader(d);
            if (kneeShader.valid()) { auto q=kneeDesc; q.shader=kneeShader; kneePipe=dev.createPipeline(q); }
        }
        dev.setPipeline(plain ? plainPipe : knee && kneePipe.valid() ? kneePipe : sheetPipe); if (mud.valid() && !plain) dev.setTexture(3,mud);
        if (packs) { for (const auto& t:v.tiles) heap(t,few || t.few,true); lay(dev,0,&clip,[&](const Shown&, float* misc) { misc[1]=0; misc[3]=normals ? 1.f : 0.f; },[](int) {}); return; }
        for (const auto& t:v.tiles) {
            auto u=t.u; std::memcpy(u.clip,clip.m,sizeof u.clip); u.misc[1]=0; u.misc[3]=normals ? 1.f : 0.f; const auto at=corners(dev,*t.node,wading==v.frame.body,u);
            dev.setUniforms(0,&u,sizeof u); dev.setVertexBuffer(at);
            if (!plain) { dev.setTexture(0,t.node->form); dev.setTexture(1,t.node->look); dev.setTexture(2,t.node->kind); }
            mesh(dev,t,few || t.few);
        }
    }
};
} // namespace genesis::world
