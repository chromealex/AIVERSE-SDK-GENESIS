#pragma once
// Live shadows of the sun for everything the world viewer draws with shaders of its own: nested maps in one sheet, each some four times
// wider than the last. The finest has a texel of about a pixel at the place looked at, the widest reaches as far as shadows are to be seen.
// In the dark the same sheet holds what the searchlight sees: one map from the lamp, torchShade().
// Low over the ground of a computer the engine's virtual shadow maps can take over: a texel as fine as the pixel everywhere in sight, drawn once
// and kept until something in it changes. The nested maps then hold only what stands beyond them and the engine's models.
// A map that waits for its turn would show an animal where it was some pictures ago: its old shadow lies on its own flank, in dark patches that come and go.
// So what stands still is kept beside such a map (bare_), and what moves is drawn every frame over a copy of it (part()).
// The engine's one map stays for its own models: they come over from it, and it gets the ground and the layers when a model stands near.
#include "Layer.h"
#include "Suns.h"
#include "Volume.h"
#include "engine/render/SunVirtualShadows.h"
#include <array>
#include <functional>
#include <cstring>
#include <memory>

namespace genesis::world {

/// sunShade(place in the scene, normal): 1 in the sun. Needs AIVERSE_GLSL_FRAME and airGlsl() before it, takes tex0; bindSun() sets both.
/// sunShadeOff: with a share of the usual step off the surface. The ground takes almost none: a step of centimetres is inside a wheel that
/// stands on it, and the ground under the wheel would lie in the sun. Its own depth keeps back instead (castPipe).
/// What the maps leave goes through the clouds overhead at the very end (cloudLit() of CloudAir.h); sunMaps() is the look into the maps alone.
/// Without the nested maps it reads the engine's one. SHADE_HARD before it leaves the half shadow out: for blades and leaves drawn many times over.
inline constexpr const char* kShadowGlsl=R"(
#ifndef SHADE_TAPS
#define SHADE_TAPS 4
#define SHADE_AT(j) ((vec2(float(j&1),float(j>>1))-0.5)*1.5)
#endif
#define SHADE_STARK (u_sunFarViewProj[3].w>0.5)      // no air that could be seen: SunShade::hills
uniform highp sampler2D tex0;
float sunCompare(vec2 p,float d,ivec2 lo,ivec2 hi) {
    vec2 f=fract(p); ivec2 a=ivec2(floor(p));
    vec4 s=vec4(texelFetch(tex0,clamp(a+ivec2(0),lo,hi),0).r,texelFetch(tex0,clamp(a+ivec2(1,0),lo,hi),0).r,texelFetch(tex0,clamp(a+ivec2(0,1),lo,hi),0).r,texelFetch(tex0,clamp(a+ivec2(1),lo,hi),0).r);      // no array by index: a phone keeps those in slow memory
    s=step(vec4(d),s);
    return mix(mix(s.x,s.y,f.x),mix(s.z,s.w,f.x),f.y);
}
// The plain look: a tent two texels wide each way.
#if SHADE_TAPS>1
float sunPlain(vec2 m,float d,ivec2 lo,ivec2 hi) {       // nine texels; four smooth looks half a texel from the middle read the same nine as sixteen
    vec2 a=floor(m+0.5),f=m+0.5-a; vec3 x=vec3(1.0-f.x,1.0,f.x),y=vec3(1.0-f.y,1.0,f.y),row; ivec2 c=ivec2(a)-1; float lit=0.0;
    for(int j=0;j<3;++j) {
        row=vec3(texelFetch(tex0,clamp(c+ivec2(0,j),lo,hi),0).r,texelFetch(tex0,clamp(c+ivec2(1,j),lo,hi),0).r,texelFetch(tex0,clamp(c+ivec2(2,j),lo,hi),0).r);
        lit+=dot(step(vec3(d),row),x)*(j==0?y.x:j==1?1.0:y.z);
    }
    return lit*0.25;
}
#else
#define sunPlain sunCompare
#endif
#define TORCH_SHADE
// The same for the searchlight: 1 where it is seen from. u_sunFar: below zero, near and far ends of its map, width of a texel at one unit.
float torchShade(vec3 p,vec3 n) {
    if(u_sunFar.x>-0.5)return 1.0;
    float w=dot(vec4(u_lightViewProj[0].w,u_lightViewProj[1].w,u_lightViewProj[2].w,u_lightViewProj[3].w),vec4(p,1.0));
    vec4 q=u_lightViewProj*vec4(p+n*w*u_sunFar.w*1.6,1.0);
    if(q.w<=u_sunFar.y)return 1.0;
    vec2 at=q.xy/q.w; if(max(abs(at.x),abs(at.y))>=0.995)return 1.0;
    if(u_shadow.x>0.5)at.y=-at.y;
    ivec2 side=textureSize(tex0,0);
    float d=q.z/q.w*u_shadow.y+u_shadow.z-u_sunFar.y*u_sunFar.z/(u_sunFar.z-u_sunFar.y)*u_sunFar.w*1.5/q.w;
    return sunPlain((at*0.5+0.5)*vec2(side)-0.5,d,ivec2(0),side-1);
}
// Light of the searchlight on a white wall with its shadows. p: place in the scene, metre: metres in its unit, flat_: the surface without its relief.
vec3 torchOn(vec3 p,vec3 n,vec3 flat_,float metre) {
    if(aTorch.x<=0.0)return vec3(0.0);
    vec3 l=torchLight(p*metre,n); return (l.x>0.0?l*torchShade(p,flat_):l)+torchBack(p*metre,n);
}
#if SHADE_TAPS>1 && !defined(SHADE_HARD)
#define SHADE_WIDE 14.0
#define SHADE_DISC 16
// The sun is a disc, so an edge widens with the way from what throws it: aTo.w of that way to each side, some three millimetres a metre on Mars.
// m: place in the sheet in texels, d: depth, texel: its width, deep: from depth 0 to 1, in the same unit. hard: what the plain look has given.
// Every look is one texel of the sheet and not four: a look that is spread over the disc anyway needs no smooth edge of its own, and on built-in graphics the looks are what a shadow costs.
float sunSoft(vec2 m,float d,float texel,float deep,ivec2 lo,ivec2 hi,float hard) {
    float turn=6.2831853*fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(0.06711056,0.00583715)))),way=0.0,met=0.0,lean=texel/(aTo.w*deep);
    const mat2 kNext=mat2(-0.73736888,0.67549029,-0.67549029,-0.73736888);      // the golden angle, 2.3999632: from one look to the next
    vec2 first=vec2(cos(turn),sin(turn)),at=first; m+=0.5;
    // Only what stands high enough over this place to reach that far with its half shadow: the slope of the ground itself never does.
    for(int j=0;j<8;++j) {
        float r=(float(j)+0.6)*(SHADE_WIDE/8.0),h=d-texelFetch(tex0,clamp(ivec2(floor(m+r*at)),lo,hi),0).r; at=kNext*at;
        if(h>r*lean*0.7){way+=h;met+=1.0;}
    }
    if(met<0.5||(met>7.5&&hard<0.01))return hard;
    float wide=min(way/met/lean,SHADE_WIDE); if(wide<1.5)return hard;
    float lit=0.0,low=0.0; at=first;
    for(int j=0;j<SHADE_DISC;++j) {
        float r=sqrt((float(j)+0.5)/float(SHADE_DISC))*wide,h=d-texelFetch(tex0,clamp(ivec2(floor(m+r*at)),lo,hi),0).r; at=kNext*at;
        if(h<=r*lean*0.35){lit+=1.0; if(h>r*lean*aTo.w*2.0)low+=1.0;}
    }
    // Something high above a low thing: the wide look of the high one passes under the low one, whose own shadow has a hard edge there. low: looks that met it, steeper than any ground.
    if(low>0.0) {
        float over=d-texelFetch(tex0,clamp(ivec2(floor(m)),lo,hi),0).r;
        if(over>way/met*0.5)lit=min(lit,float(SHADE_DISC)*(1.0-low/lit)); else if(over>3.0*lean*aTo.w)return hard;
    }
    // The ends of the edge run out softly: a pixel with two looks of sixteen in the light beside one that found none was a grid of bright dots along the shadow.
    return mix(hard,smoothstep(0.1,0.9,lit/float(SHADE_DISC)),smoothstep(1.5,3.0,wide));
}
#endif
#ifdef SHADE_PAGES
// The engine's sunVirtualShadow() for shaders whose pixels lie many times over one another: the same pages and levels (SunVsmSampleU), three by three
// texels instead of four by four, two by two with SHADE_HARD, and one look into the table where all of them lie in one page. -1: no page is there.
int pageSlot(ivec2 page,int level) {
    vec2 at=vec2(page)-sunShadowPages.windows[level].xy; if(any(lessThan(at,vec2(0.0)))||any(greaterThanEqual(at,vec2(128.0))))return -1;
    ivec4 e=ivec4(texelFetch(SHADE_TABLE,ivec3(page&127,level+int(sunShadowPages.towardsSun.w)),0)*255.0+0.5);
    return e.w<128||e.z!=0?-1:e.x+256*e.y;
}
float pageShade(vec3 p,vec3 n) {
    if(sunShadowPages.depthRange.w<0.5)return -1.0;
    p*=sunShadowPages.right.w; vec3 w=p+sunShadowEye.xyz,r=sunShadowPages.right.xyz,up=sunShadowPages.up.xyz,s=sunShadowPages.towardsSun.xyz; n=normalize(n);
    float range=sunShadowPages.depthRange.y-sunShadowPages.depthRange.x,nz=dot(n,s),lean=0.35+1.0-clamp(nz,0.0,1.0);
    vec2 g=abs(nz)<1e-4?vec2(0.0):vec2(dot(n,r),dot(n,up))/nz; float steep=length(g); if(steep>2.0)g*=2.0/steep;
    int columns=int(sunShadowPages.layoutInfo.x),rows=int(sunShadowPages.layoutInfo.y); bool down=sunShadowPages.layoutInfo.w>0.5;
    int level=int(clamp(floor(log2(max(length(p)*sunShadowEye.w/sunShadowPages.windows[0].w,1.0))+1e-3),0.0,7.0));
    for(;level<8;++level) {
        float texel=sunShadowPages.windows[level].w; vec3 o=w+n*(texel*sunShadowPages.depthRange.z*lean);
        vec2 at=vec2(dot(o,r),dot(o,up))/texel;
        float d=(sunShadowPages.depthRange.y-dot(o,s)-0.25*texel)/range;
        if(!(d>=0.0&&d<=1.0))return -1.0;      // behind the end of the maps an empty page would read as a shadow
#ifdef SHADE_HARD
        const int SIDE=2; at-=0.5; ivec2 a=ivec2(floor(at)); vec2 f=fract(at); vec3 wx=vec3(1.0-f.x,f.x,0.0),wy=vec3(1.0-f.y,f.y,0.0);
#else
        const int SIDE=3; ivec2 a=ivec2(floor(at)); vec2 f=fract(at); a-=1; at-=0.5; vec3 wx=vec3(1.0-f.x,1.0,f.x)*0.5,wy=vec3(1.0-f.y,1.0,f.y)*0.5;
#endif
        ivec2 A=a>>7,B=(a+SIDE-1)>>7; ivec4 slot=ivec4(pageSlot(A,level));
        if(A!=B) { if(A.x!=B.x)slot.y=pageSlot(ivec2(B.x,A.y),level); if(A.y!=B.y)slot.z=pageSlot(ivec2(A.x,B.y),level); slot.w=A.x==B.x?slot.z:A.y==B.y?slot.y:pageSlot(B,level); }
        if(any(lessThan(slot,ivec4(0))))continue;
        float lit=0.0; vec2 slope=g*texel/range;
        for(int y=0;y<SIDE;++y)for(int x=0;x<SIDE;++x) {
            ivec2 t=a+ivec2(x,y),q=t>>7,l=t&127; int k=q.y==A.y?(q.x==A.x?slot.x:slot.y):(q.x==A.x?slot.z:slot.w),row=k/columns;
            float z=texelFetch(SHADE_ATLAS,ivec2((k-row*columns)*128+l.x,down?row*128+127-l.y:(rows-1-row)*128+l.y),0).r;
            lit+=step(d+dot(slope,vec2(t)-at),z)*(x==0?wx.x:x==1?wx.y:wx.z)*(y==0?wy.x:y==1?wy.y:wy.z);
        }
        return lit;
    }
    return -1.0;
}
#endif
float sunMaps(vec3 p,vec3 n,float off) {
    if(u_quality.y<0.5||u_sunFar.x<-0.5)return 1.0;
    int from=u_sunFar.x>0.5?int(u_sunFarViewProj[0].w+0.5):0;     // the first nested map that holds everything
#ifdef SHADE_PAGES
    // [2].w: low over the ground the finest nested map is finer than any page and serves what it holds.
    float feet=1.0,own=0.0;
    if(from>0&&u_sunFarViewProj[2].w>0.5) {
        vec4 l=u_sunFarViewProj[0]; float k=0.5+2.0*(1.0-clamp(dot(n,aTo.xyz),0.0,1.0)); vec4 q=u_lightViewProj*vec4(p+n*off*k*u_sunFar.y/l.z,1.0);
        vec2 at=(q.xy-l.xy)*l.z; float e=max(abs(at.x),abs(at.y)),d=q.z*u_shadow.y+u_shadow.z; own=1.0-smoothstep(0.84,0.96,e);
        if(own>0.0&&d<1.0) {
            if(u_shadow.x>0.5)at.y=-at.y;
            ivec2 side=textureSize(tex0,0)/2; vec2 m=(at*0.5+0.5)*vec2(side)-0.5;
            feet=sunPlain(m,d,ivec2(0),side-1);
#if SHADE_TAPS>1 && !defined(SHADE_HARD)
            float texel=2.0/(l.z*float(side.x)); if(texel<u_sunFar.z*aTo.w*u_sunFar.w)feet=sunSoft(m,d,texel,u_sunFar.z,ivec2(0),side-1,feet);
#endif
        }
        if(own>0.999)return feet;
    }
    // [1].w: the nested maps hold the engine's models beside the virtual ones.
    // Towards the end of their reach they pass into the nested maps that are wider.
    float beyond=smoothstep(0.8,1.0,length(p)*sunShadowPages.right.w/SHADE_REACH);
    float kept=from>0&&beyond<1.0?pageShade(p,n):-1.0; if(kept>=0.0)kept=mix(kept,feet,own); bool models=kept>=0.0&&u_sunFarViewProj[1].w>0.5; if(kept>=0.0&&!models&&beyond<=0.0)return kept; if(models)from=0;
#endif
#if SHADE_TAPS==1
    // A phone looks into one map, the finest that holds the place, and does not blend it with the next.
    float k=0.5+2.0*(1.0-clamp(dot(n,aTo.xyz),0.0,1.0)); int c=int(u_sunFar.x+0.5);
    for(int i=0;i<max(c,1);++i) {
        vec4 l=c>0?u_sunFarViewProj[i]:vec4(0.0,0.0,1.0,0.0),q=u_lightViewProj*vec4(p+n*off*k*(c>0?u_sunFar.y/l.z:u_quality.w),1.0);
        vec2 at=(q.xy-l.xy)*l.z; float e=max(abs(at.x),abs(at.y)),d=q.z*u_shadow.y+u_shadow.z;
        if(e>=0.95)continue;
        if(d>=1.0)return 1.0;
        if(u_shadow.x>0.5)at.y=-at.y;
        ivec2 side=textureSize(tex0,0); if(c>0)side/=2; ivec2 lo=c>0?ivec2(i&1,i>>1)*side:ivec2(0);
        return mix(sunCompare(vec2(lo)+(at*0.5+0.5)*vec2(side)-0.5,d,lo,lo+side-1),1.0,i+1<c?0.0:smoothstep(0.84,0.95,e));
    }
    return 1.0;
#else
    float k=0.5+2.0*(1.0-clamp(dot(n,aTo.xyz),0.0,1.0)),sum=0.0,left=1.0;
    int c=int(u_sunFar.x+0.5); ivec2 side=textureSize(tex0,0); if(c>0)side/=2;
#ifndef SHADE_HARD
    // [3].w: hills far off throw shadows here. The half shadow of a rim thirty kilometres away is hundreds of metres wide, more than a fine map can look round for: the widest
    // map is asked first who stands that far, and the first map that is wide enough for it answers.
    if(c>1&&SHADE_STARK) {
        vec4 l=u_sunFarViewProj[c-1],q=u_lightViewProj*vec4(p+n*off*k*u_sunFar.y/l.z,1.0); vec2 at=(q.xy-l.xy)*l.z; float d=q.z*u_shadow.y+u_shadow.z,sun=u_sunFar.z*aTo.w,per=float(side.x)*0.5;      // sun: half the width of the half shadow from depth 0 to 1
        if(max(abs(at.x),abs(at.y))<0.95&&d<1.0) {
            if(u_shadow.x>0.5)at.y=-at.y;
            ivec2 lo=ivec2((c-1)&1,(c-1)>>1)*side; vec2 m=vec2(lo)+(at*0.5+0.5)*vec2(side)-0.5;
            const mat2 kNext=mat2(-0.73736888,0.67549029,-0.67549029,-0.73736888); float turn=6.2831853*fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(0.06711056,0.00583715)))),least=SHADE_WIDE/(u_sunFarViewProj[from].z*per*sun),way=0.0,met=0.0; vec2 look=vec2(cos(turn),sin(turn)); m+=0.5;
            for(int j=0;j<8;++j) {
                float r=(float(j)+0.6)*(SHADE_WIDE/8.0),h=d-texelFetch(tex0,clamp(ivec2(floor(m+r*look)),lo,lo+side-1),0).r; look=kNext*look;
                if(h>max(least,r*0.7/(l.z*per*sun))){way+=h;met+=1.0;}
            }
            if(met>0.5)for(int i=from;i<c-1&&way/met*sun*u_sunFarViewProj[i].z*per>SHADE_WIDE;++i)from=i+1;
        }
    }
#endif
    for(int i=from;i<max(c,1);++i) {
        vec4 l=c>0?u_sunFarViewProj[i]:vec4(0.0,0.0,1.0,0.0);
        vec4 q=u_lightViewProj*vec4(p+n*off*k*(c>0?u_sunFar.y/l.z:u_quality.w),1.0);
        vec2 at=(q.xy-l.xy)*l.z; float e=max(abs(at.x),abs(at.y)),d=q.z*u_shadow.y+u_shadow.z;
        if(e>=0.97)continue;
        float w=left*(1.0-smoothstep(0.84,0.96,e)),lit=1.0;
        if(d<1.0) {
            if(u_shadow.x>0.5)at.y=-at.y;
            ivec2 lo=c>0?ivec2(i&1,i>>1)*side:ivec2(0); vec2 m=vec2(lo)+(at*0.5+0.5)*vec2(side)-0.5;
            lit=sunPlain(m,d,lo,lo+side-1);
#ifndef SHADE_HARD
            float texel=2.0/(l.z*float(side.x)); if(c>0&&texel<u_sunFar.z*aTo.w*u_sunFar.w)lit=sunSoft(m,d,texel,u_sunFar.z,lo,lo+side-1,lit);
#endif
        }
        sum+=w*lit; left-=w; if(left<0.01)break;
    }
    sum+=left;
#ifdef SHADE_PAGES
    if(kept>=0.0)return mix(models?min(kept,sum):kept,sum,beyond);
#endif
    return sum;
#endif
}
float sunShadeOff(vec3 p,vec3 n,float off) {
#ifdef AIR_ROOF
    return cloudLit(p,sunMaps(p,n,off));
#else
    return sunMaps(p,n,off);       // no air before it: such a shader takes the clouds elsewhere, as Herd.h does
#endif
}
float sunShade(vec3 p,vec3 n) { return sunShadeOff(p,n,1.0); }
)";

/// The same with the virtual maps, for what lies near the eye: `before` is put in front. Such a shader has kSunTextures and kSunUniforms slots; others see
/// the wider nested maps there. A phone has none.
inline constexpr int kSunAtlas=14, kSunTable=15, kSunPages=6, kSunTextures=16, kSunUniforms=7;
inline bool sunPaged=false;      // set by SunShade::init(), before the shaders are written: without the maps nobody pays for them
inline constexpr int kPagedReach=3000;      // metres from the eye up to which the picture reads the virtual maps
inline std::string pagedShadowGlsl(const std::string& before={}) { return !sunPaged || Suns::many ? before+kShadowGlsl : before+"#define SHADE_PAGES\n#define SHADE_REACH "+std::to_string(kPagedReach)+".0\n#define SHADE_ATLAS tex"+std::to_string(kSunAtlas)+"\n#define SHADE_TABLE tex"+std::to_string(kSunTable)+"\n"+aiverse::render::SunVirtualShadows::glsl(kSunAtlas,kSunTable,kSunPages)+kShadowGlsl; }

class SunShade {
public:
    using mat4=aiverse::render::mat4; using float3=aiverse::render::float3; using float4=aiverse::render::float4; using Renderer=aiverse::render::Renderer3D;
    static constexpr int kLevels=4;
    struct Stir { double away, by; };       // ground that moved: metres from the eye, and how far, m
    /// other: the maps of another sun (Suns.h) and not those every shader looks into; its sheet goes to a slot of its own.
    explicit SunShade(Renderer& r, bool other=false) : renderer_(r), other_(other) { if (!other) all().push_back(this); }
    ~SunShade() { std::erase(all(),this); }
    SunShade(const SunShade&)=delete; SunShade& operator=(const SunShade&)=delete;
    static SunShade* of(const Renderer& r) { for (auto* s:all()) if (&s->renderer_==&r) return s; return nullptr; }

    /// pages: tiles of the virtual maps, 0: none.
    bool init(gfx::Device& dev, bool lean, int pages) {
        if (pages) {
            aiverse::render::SunVirtualShadowsConfig c; c.pages=pages; c.pagesPerFrame=96; c.sunStepDegrees=.2f; c.reach=kReach; // What lies farther asks for no pieces: every hill up to the horizon would take the coarsest ones, more of them than there is room for. eye.x: metres in a unit.
            c.point.glsl=std::string(kPlaceGlsl)+"vec3 sunVsmReceiverPoint(vec3 p) { float d=length(p),far=unplace(d); return far*eye.x>"+std::to_string(kPagedReach)+".0 ? vec3(1e20) : d>50.0 ? p*(far/d) : p; }\n";
            auto v=std::make_unique<Virtual>(); if (v->initialize(dev,c)) { pages_=std::move(v); pagesMost_=pages; } else v->releaseAfterIdle();
        }
        if (!other_) sunPaged=pages_!=nullptr;
        dev_=&dev; lean_=lean; count_=lean ? 3 : kLevels; side_=full_=(lean ? 1024 : 2048)/(other_ ? 2 : 1);
        text_="uniform highp sampler2D tex0; layout(std140) uniform U0 { vec4 c_o,c_x,c_y,c_z,c_how; }; in vec2 vUv;\n"
              "void main(){ vec2 a=vUv*2.-1.; vec3 q=c_o.xyz+c_x.xyz*a.x+c_y.xyz*a.y; vec2 u=q.xy*.5+.5; if(c_how.x>.5) u.y=1.-u.y; if(any(greaterThan(abs(u-.5),vec2(.499)))) discard;\n"
              "  float d=texture(tex0,u).r; if(d>=1.) discard; gl_FragDepth=clamp((d*c_how.y+c_how.z-q.z)/c_z.z,0.,1.); }\n";
        gfx::ShaderDesc s; s.glslVertex=kFullScreen; s.glslFragment=text_.c_str(); s.textureSlots=1; s.uniformSlots=1; s.label="models into the nested shadows"; shader_=dev.createShader(s);
        gfx::PipelineDesc p; p.shader=shader_; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.depthOnly=true; p.label=s.label; pipe_=dev.createPipeline(p);
        over_="uniform highp sampler2D tex0; layout(std140) uniform U0 { vec4 c_corner; }; in vec2 vUv;\n"
              "void main(){ float d=texelFetch(tex0,ivec2(gl_FragCoord.xy)-ivec2(c_corner.xy),0).r; if(d>=1.) discard; gl_FragDepth=d; }\n";
        s.glslFragment=over_.c_str(); s.label="what stands still into the nested shadows"; copyShader_=dev.createShader(s); p.shader=copyShader_; p.label=s.label; copy_=dev.createPipeline(p);
        return shader_.valid() && pipe_.valid() && copyShader_.valid() && copy_.valid();
    }
    /// Empties a square of the depth target that is bound, corner and size in texels, the first line below. Without it all maps are drawn anew every frame.
    std::function<bool(int,int,int)> wipe;
    void shutdown(gfx::Device& dev) {
        if (pages_) { dev.waitIdle(); pages_->releaseAfterIdle(); pages_.reset(); }
        bare(); if (copy_.valid()) dev.destroyPipeline(copy_); if (copyShader_.valid()) dev.destroyShader(copyShader_); copy_={}; copyShader_={};
        if (sheet_.valid()) dev.destroyTexture(sheet_); if (pipe_.valid()) dev.destroyPipeline(pipe_); if (shader_.valid()) dev.destroyShader(shader_); sheet_={}; pipe_={}; shader_={}; live_=false;
    }

    /// Before look(): the share of its sides the picture is drawn with (Tempo::scale()). A map has a texel of about a pixel where one looks, so a card that is behind and
    /// draws fewer pixels gets maps as much smaller, and from three quarters on one of them a picture instead of two. In the woods the maps are half of a picture, and
    /// they alone used to keep their size. A phone's small ones shrink by a quarter at most.
    void share(double k) {
        k=std::clamp(k,lean_ ? .75 : .5,1.); one_=!lean_ && k<=.76; const int side=std::max(64,int(std::lround(full_*k/64))*64); if (side==side_) return;
        side_=side; bare(); if (sheet_.valid()) dev_->destroyTexture(sheet_); sheet_={}; live_=drawn_=kept_=false; age_=kKeep;
    }
    /// Where the maps lie this frame. way: where the eye looks, axes of the scene. on: false when the sun gives no shadows here. near: false where the
    /// virtual maps would not do, as in the streets of a city, whose shaders have no room for them.
    /// tall: how high the ground that throws shadows here stands towards the sun, over the eye, m (Ground::shaders).
    void look(const Frame& f, float3 way, bool on, bool near=true, double tall=0) {
        paged_=on && near && pages_ && use && f.altitude>-1 && f.altitude<(was_ ? kTop : kTop*.9); if (!paged_ || !was_) whole_=settled_=false; was_=paged_;
        const unsigned late_=late(stirred,half_,old_,side_,count_);
        const bool stood=lean_ && !late_ && live_ && drawn_ && !lamp_ && ++age_<kKeep && body_==f.body && planet::length(f.eye-eye_)<half_[0]*.15;
        const bool whole=!lean_ && wipe && live_ && drawn_ && !lamp_ && body_==f.body;      // the maps of the frame before are all there
        const Vec went=f.eye-eye_; eye_=f.eye; body_=f.body;
        live_=drawn_=lamp_=kept_=false; due_=~0u; apart_=0; on_=on && open(); if (!on_) return;
        if (stood) {        // a phone draws the maps of one frame for the next ones too: only the eye has moved in them
            for (int i=0;i<count_;++i) { cx_[i]-=planet::dot(x_,went); cy_[i]-=planet::dot(y_,went); }
            mid_-=planet::dot(z_,went); place(f); kept_=true; due_=0; part(f); return;
        }
        age_=0;
        const Vec sun=planet::normalize(f.toBodyAxis(f.sun)), pole=std::fabs(sun.z)>.99 ? Vec{1,0,0} : Vec{0,0,1};
        // The sun moves on every frame. Its maps lie by the sun they were drawn in until the tip of the longest shadow has gone a tenth of a texel.
        const bool still=whole && planet::length(sun-z_)<std::clamp(.2*half_[first_]/side_/std::max(flat_,1.),2e-6,5e-5); Vec X=x_, Y=y_;
        if (!still) { X=planet::normalize(planet::cross(pole,sun)); Y=planet::cross(sun,X); z_=sun; } x_=X; y_=Y;
        double was[kLevels], ox[kLevels], oy[kLevels]; for (int i=0;i<count_;++i) { was[i]=half_[i]; ox[i]=cx_[i]-planet::dot(x_,went); oy[i]=cy_[i]-planet::dot(y_,went); }
        const double mid0=mid_-planet::dot(z_,went), deep0=deep_;
        const double alt=std::max(f.altitude,.02), flat=std::hypot(double(way.x),double(way.z)), far=way.y<-1e-3f ? alt*flat/-double(way.y) : 1e12;
        const double first=std::min(far,alt*2.2), slant=std::hypot(alt,first);
        // Sizes go in steps, and every map moves over the ground by whole texels: a shadow does not crawl when the eye moves.
        // From far above they grow with the height, till the widest holds the whole body.
        const double body=std::max(f.radius*1.05,1.), top=std::clamp(alt*1.5,3e5,std::max(3e5,body));
        half_[0]=std::exp2(std::round(2*std::log2(std::min(slant*.75,std::clamp(alt*.2,4e4,std::max(4e4,body*.5)))))*.5);
        const double wide=std::clamp(half_[0]*std::pow(4.,count_-1),160.,top), step=std::pow(std::max(wide/half_[0],1.2),1./(count_-1));
        for (int i=1;i<count_;++i) half_[i]=half_[i-1]*step;
        const float3 ahead=flat>1e-6 ? float3{float(way.x/flat),0,float(way.z/flat)} : float3{0,0,0}; const Vec to=f.toBodyAxis(ahead), down=f.toBodyAxis({0,-1,0})*alt;
        for (int i=0;i<count_;++i) {
            const Vec c=down+to*(i ? std::min(far,half_[i]*.75) : first); const double texel=2*half_[i]/side_;
            const auto at=[&](Vec axis) { const double e=planet::dot(axis,f.eye); return std::round((e+planet::dot(axis,c))/texel)*texel-e; };
            cx_[i]=at(x_); cy_[i]=at(y_);
        }
        // Towards the sun as far as hills and trees that may throw a shadow here.
        // The rim of a crater stands tens of kilometres off when the sun is low: as far as the depth still tells a twentieth of the finest texel. What stands farther is pressed on the near end (Ground).
        flat_=half_[count_-1]*1.5+600; deep_=std::max(flat_,std::min(std::exp2(std::ceil(2*std::log2(std::max(tall,1.)))*.5),half_[0]/side_*8e5)); mid_=planet::dot(z_,down+to*std::min(far,half_[count_-1]*.75));
        // A computer draws the finest map every frame and of the others one in turn: they stay where they were till then, or till the eye has left their middle.
        // From high above no texel is fine enough to show wind in leaves or a walking animal: then one map every other frame does, the finest every other time.
        bool same=still && std::fabs(mid0-mid_)<flat_*.05 && deep_<=deep0 && deep_>deep0*.4; for (int i=0;i<count_;++i) same=same && was[i]==half_[i];
        if (same) {
            mid_=mid0; deep_=deep0; const int t=turn_++, k=1+t%(count_-1); const auto coarse=[&](int i) { return 2*half_[i]/side_>kCoarse; };
            if (fresh_) due_=~0u; else if (coarse(0) && !models_) due_=t&1 ? 0u : 1u<<(t&2 ? 1+(t>>2)%(count_-1) : 0); else if (one_) due_=t&1 ? 1u<<(1+(t>>1)%(count_-1)) : 1u; else due_=1u|(coarse(k) && !models_ && t/(count_-1)&1 ? 0u : 1u<<k);
            due_|=late_;
            for (int i=0;i<count_;++i) if (!(due_>>i&1)) { if (std::hypot(cx_[i]-ox[i],cy_[i]-oy[i])>half_[i]*(one_ ? .25 : .1)) due_|=1u<<i; else { cx_[i]=ox[i]; cy_[i]=oy[i]; } }
        }
        for (int i=0;i<count_;++i) if (due_>>i&1) old_[i]=0;
        fresh_=false; place(f); part(f);
    }
    /// How far the ground went since the last picture and where, before look() (Ground::View::stirred).
    std::vector<Stir> stirred;
    /// Which maps hold a ground that is no longer there. New tiles start as the ground that was drawn and sink or rise to their own heights within a second: a map that waited for its turn meanwhile
    /// held it centimetres higher than it was drawn, and squares of a beach that still came in were black for some pictures. old: metres each map is behind.
    static unsigned late(const std::vector<Stir>& all, const double* half, double* old, int side, int count) {
        unsigned out=0;
        for (int i=0;i<count;++i) { double most=0; for (const auto& s:all) if (s.away<half[i]*1.8) most=std::max(most,s.by); old[i]+=most; if (old[i]>2*half[i]/side+5e-4) out|=1u<<i; }
        return out;
    }
    /// What moves and throws a shadow near the eye, as the layers told it in the last frame (Layer::movers): part() goes by it.
    std::vector<Casts::Ball> moving;
    /// The next picture draws all maps: the last ones before the viewer rests.
    void fresh() { fresh_=true; }
    /// Maps of several suns take turns: each starts at another count.
    void turn(int at) { turn_=at; }
    /// A ball that moves, in the plane of the maps, metres from the eye.
    struct Mover { double x, y, r; };
    /// Which maps show something that moves and are not drawn every frame anyway (`always`), a bit for each; half, cx, cy: the maps, `side`: their texels.
    /// Where a finer map holds a ball whole, short of the edge at which it passes into the next one, nobody looks for it or for its shadow in the wider ones.
    static unsigned lags(const std::vector<Mover>& moving, const double* half, const double* cx, const double* cy, int count, int side, unsigned always) {
        unsigned out=0;
        for (int i=0;i<count;++i) {
            const double texel=2*half[i]/side; if (texel>kCoarse) break; if (always>>i&1) continue;
            for (const auto& m:moving) {
                if (m.r<texel*.75 || std::fabs(m.x-cx[i])>half[i]+m.r || std::fabs(m.y-cy[i])>half[i]+m.r) continue;
                bool finer=false; for (int k=0;k<i && !finer;++k) finer=std::max(std::fabs(m.x-cx[k]),std::fabs(m.y-cy[k]))+m.r<half[k]*.84; if (!finer) { out|=1u<<i; break; }
            }
        }
        return out;
    }
    static constexpr double kCoarse=.25;     // metres in a texel from which on nothing that moves is seen in a map
private:
    void part(const Frame& f) {
        moversFlat_.clear(); if (!paged_ && wipe) for (const auto& m:moving) { const Vec p=m.at-f.eye; moversFlat_.push_back({planet::dot(x_,p),planet::dot(y_,p),m.radius}); }
        const unsigned want=lags(moversFlat_,half_,cx_,cy_,count_,side_,lean_ || one_ ? 0u : 1u);
        apart_=want|(want_&stands_); want_=want;      // once more after the last one has gone, or its shadow would stay behind
        if (kept_) apart_&=stands_; else due_|=apart_&~stands_;      // on the frames between a phone's maps the layers have sorted nothing for one
    }
    /// Gives back what stood still.
    void bare() { for (auto& t:bare_) if (t.valid()) { dev_->destroyTexture(t); t={}; } stands_=want_=apart_=0; }
    void place(const Frame& f) {
        unit_=f.unit; zero_=dev_->info().clipDepthZeroToOne;
        sx_=f.toSceneAxis(x_); sy_=f.toSceneAxis(y_); sz_=f.toSceneAxis(z_);
        base_=mat4{}; row(0,sx_,0); row(1,sy_,0);
        const float w=float(unit_/deep_)*(zero_ ? .5f : 1.f); row(2,sz_*-w,float(mid_/unit_)*w+(zero_ ? .5f : 0.f)); row(3,{0,0,0},1);
        live_=true;
    }
public:
    bool use=true;              // the virtual maps; false: to compare with the nested ones
    /// Are the virtual maps in use this frame? Decided by look().
    bool paged() const { return paged_ && live_; }
    const aiverse::render::SunVirtualShadowsStats* stats() const { return paged_ ? &pages_->stats() : nullptr; }
    double blunt() const { return blunt_; }
    static constexpr double kPage=15./2048;           // metres in a texel of the finest page
    /// Metres over the ground up to which its shadows are drawn: without an air there is no height from which a crater would look other than from the next,
    /// under one they fade out from 250 km on (Ground); a phone's pixel there is wider than the shade of a mountain.
    bool hills=false;           // a world without an air that could be seen (AirModel::veils): nothing but the disc of the star softens the shadows of its far hills
    static constexpr double kAirTop=4e5, kAirTopPhone=25e3;
    static bool shown(double altitude, bool airy, bool phone) { return !airy || altitude<(phone ? kAirTopPhone : kAirTop); }
    static constexpr double kReach=2500, kTop=1200;     // metres from the eye that the virtual maps reach, and the height over the ground up to which they serve
    /// The virtual maps, before draw() and in the same callback. cast(frame) as there, for the pieces that are missing; false: the ground is not there yet.
    template<class Cast> void keep(gfx::Device& dev, Frame& f, const Casts& told, const Cast& cast) {
        whole_=false; if (!paged()) return;
        dev.endPass();
        using namespace aiverse::render; const auto world=[](Vec v) { return float3{float(v.x),float(v.y),float(v.z)}; }; const auto point=[](Vec v) { return SunVirtualShadowPoint{v.x,v.y,v.z}; };
        SunVirtualShadowsFrame s; s.eye=point(f.eye); s.x=world(f.turn[0]); s.y=world(f.turn[1]); s.z=world(f.turn[2]); s.sun=world(planet::normalize(f.toBodyAxis(f.sun)));
        s.world=std::uint64_t(f.body)+1; s.unit=float(f.unit); s.pixel=float(2*std::tan(f.camera.fovY*.5)/f.height*std::exp2(blunt_));
        if (!pages_->begin(dev,s)) { settled_=false; return; }
        for (const auto& b:told.changed) pages_->changed(point(b.at),b.radius);
        movers_.clear(); for (const auto& b:told.moving) movers_.push_back({point(b.at),b.radius});
        const auto draw=[&](gfx::Device&, const SunVirtualShadowRegion& r) {
            f.sunClip=r.clip; auto& c=f.column; c={}; c.level=r.level; c.half=std::max(r.halfX,r.halfY); c.texel=r.texel; c.cx=r.centreX; c.cy=r.centreY; c.x=f.toBodyAxis(r.right); c.y=f.toBodyAxis(r.up); c.pages=true; c.moving=r.moving;
            return bool(cast(f));
        };
        const bool good=pages_->render(dev,draw,movers_,draw); f.column={};
        // Until the first pieces are there the nested maps hold everything.
        const auto& q=pages_->stats(); if (!good) settled_=false; else if (q.answered && q.missing*8<q.requests) settled_=true;
        whole_=good && settled_;
        // A picture that asks for more pieces than there is room for asks for others every frame, and they push each other out for ever: then
        // all are a little coarser. The two bounds lie farther apart than one step, or it would go to and fro.
        if (settled_ && !q.stepping && f.seconds>eased_+1) { const double full=double(q.requests)/pagesMost_, was=blunt_; if (full>.95) blunt_=std::min(blunt_+.25,2.); else if (full<.55) blunt_=std::max(blunt_-.25,0.); if (blunt_!=was) eased_=f.seconds; } else if (f.seconds<eased_) eased_=f.seconds;
    }
    /// Which pieces the picture needs: after the scene, with its depth.
    void ask(gfx::Device& dev, gfx::TextureHandle depth, const mat4& viewProj) { if (paged()) pages_->request(dev,depth,viewProj); }

    /// After look(): the maps draw() is going to fill, into f.maps. None: one map for all.
    void tell(Frame& f) const {
        f.mapCount=0; if (!live_ || lamp_ || kept_) return;
        for (int i=0;i<count_;++i) if (due_>>i&1) f.maps[f.mapCount++]={i,half_[i],2*half_[i]/side_,cx_[i],cy_[i],x_,y_};
    }
    /// Instead of it, in the dark: the map of the searchlight, as fine as the whole sheet. `within`: metres at which things still throw shadows.
    bool lamp(const Frame& f, double within) {
        using aiverse::render::length; live_=drawn_=lamp_=paged_=whole_=false; if (!f.torch.on() || !open()) return false;
        const auto& t=f.torch; unit_=f.unit; zero_=dev_->info().clipDepthZeroToOne;
        const double tan=Torch::kWide; within_=std::max(within,double(t.reach)*1.5); near_=float(std::max(double(length(t.at))*.6,double(t.reach)*.01)/unit_); far_=float(within_/unit_); wide_=float(2*tan/(side_*2));
        const float3 at=t.at*float(1/unit_), up=std::fabs(t.to.y)>.9f ? float3{0,0,-1} : float3{0,1,0};
        base_=mat4::perspective(float(2*std::atan(tan)),1,near_,far_,zero_)*mat4::lookAt(at,at+t.to,up);
        z_=f.toBodyAxis(t.to); x_=planet::normalize(planet::cross(std::fabs(z_.z)>.9 ? Vec{1,0,0} : Vec{0,0,1},z_)); y_=planet::cross(z_,x_);
        const Vec o=f.toBodyAxis(t.at); cx_[0]=planet::dot(x_,o); cy_[0]=planet::dot(y_,o); half_[0]=tan*1.42*within_;
        return live_=lamp_=true;
    }
    /// After look() and lamp(): the sheet, up to 67 megabytes, goes when nothing has thrown a shadow for ten seconds.
    void rest(double seconds) { if (apart_) parted_=seconds; else if (seconds-parted_>10 || seconds<parted_) { bare(); parted_=seconds; } if (live_) used_=seconds; else if (sheet_.valid() && !held_ && seconds-used_>10) { dev_->destroyTexture(sheet_); sheet_={}; } }
    /// A phone's card takes a quarter of a second to give a new sheet its memory, at the first clearing: done while the eye rests high above, the sheet then stays.
    void warm() {
        if (!lean_ || sheet_.valid() || !open()) return; held_=true;
        gfx::PassDesc p; p.depthTarget=sheet_; p.clearColorEnabled=false; p.clearDepthEnabled=true; dev_->beginPass(p); dev_->endPass();
    }
    double within() const { return within_; }
    bool live() const { return live_; }
    double half(int level) const { return half_[std::clamp(level,0,count_-1)]; }
    double widest() const { return half_[count_-1]; }

    /// Inside the callback of drawCustomShadow(), the engine's models are in its map by then. models: they stand near.
    /// cast(frame): draws everything that throws a shadow with frame.sunClip, what frame.column does not meet may be left out.
    template<class Cast> void draw(gfx::Device& dev, Frame& f, bool models, const Cast& cast) {
        if (!live_) { f.column={}; f.sunClip=renderer_.lightViewProj(); cast(f); return; }
        if (kept_ && !apart_) { drawn_=true; return; }
        // What the virtual maps do not reach: the maps that are wider than they. A narrow one that is wanted again holds nothing yet.
        int first=0; if (whole_ && !lamp_) while (first<count_-1 && half_[first]*1.7<kReach) ++first;
        if (!kept_) { if (first<first_ || models!=models_) due_=~0u; first_=first; models_=models; } else models=models_;
        feet_=first>0 && 2*half_[0]/side_<kPage;
        if (!due_ && !apart_) { f.column={}; drawn_=true; return; }
        Renderer::CustomSunFrame engine; if (models) renderer_.bindCustomSunFrame(&engine);
        dev.endPass();
        const bool flip=dev.info().renderTargetFlipY; const mat4 m=renderer_.lightViewProj();
        const auto craft=[&](int i) {
            const float h=float(half_[i]/unit_), a=float(cx_[i]/unit_), b=float(cy_[i]/unit_), c=float((mid_+deep_)/unit_), d=float(-2*deep_/unit_);
            const auto turn=[&](float3 v, float w) { return m*float4{v.x,v.y,v.z,w}; };
            const float4 u[5]={turn(sx_*a+sy_*b+sz_*c,1),turn(sx_*h,0),turn(sy_*h,0),turn(sz_*d,0),{flip ? 1.f : 0.f,zero_ ? 1.f : 2.f,zero_ ? 0.f : -1.f,0}};
            dev.setPipeline(pipe_); dev.setTexture(0,engine.shadow); dev.setUniforms(0,u,sizeof u); dev.draw(3);
        };
        const auto column=[&](int i) { f.sunClip=clip(i); f.column={i,half_[i],2*half_[i]/side_,cx_[i],cy_[i],x_,y_}; };
        if (!lamp_) for (int i=0;i<count_;++i) if (due_>>i&1) {
            stands_&=~(1u<<i); if (!(apart_>>i&1)) continue;
            auto& t=bare_[i]; if (!t.valid()) { gfx::TextureDesc q; q.width=q.height=side_; q.format=gfx::PixelFormat::Depth; q.renderTarget=true; q.compare=false; q.filter=gfx::Filter::Nearest; q.label="sun shadows of what stands still"; t=dev.createTexture(q); }
            if (!t.valid()) { apart_&=~(1u<<i); continue; }
            gfx::PassDesc q; q.depthTarget=t; q.clearColorEnabled=false; dev.beginPass(q); dev.setViewport({0,0,side_,side_});
            if (models) craft(i); column(i); f.column.apart=true; cast(f); dev.endPass(); stands_|=1u<<i;
        }
        gfx::PassDesc p; p.depthTarget=sheet_; p.clearColorEnabled=false; p.clearDepthEnabled=lamp_ || due_==~0u; dev.beginPass(p);
        if (!p.clearDepthEnabled) for (int i=0;i<count_;++i) if ((due_|apart_)>>i&1) wipe((i&1)*side_,(i>>1)*side_,side_);
        if (lamp_) {
            dev.setViewport({0,0,side_*2,side_*2});
            f.sunClip=base_; f.column={0,half_[0],within_*wide_*.3,cx_[0],cy_[0],x_,y_,true,z_}; cast(f); f.column={}; drawn_=true; return;
        }
        for (int i=0;i<count_;++i) if (((due_|apart_)>>i&1) && (i>=first || models || (!i && feet_))) {
            const int line=flip ? i>>1 : 1-(i>>1); dev.setViewport({(i&1)*side_,line*side_,side_,side_});
            const bool own=apart_>>i&1;
            if (own) { const float corner[4]={float((i&1)*side_),float((i>>1)*side_),0,0}; dev.setPipeline(copy_); dev.setTexture(0,bare_[i]); dev.setUniforms(0,corner,sizeof corner); dev.draw(3); } else if (models) craft(i);
            column(i); f.column.apart=f.column.moving=own; if (i>=first || (!i && feet_)) cast(f);
        }
        if (due_ && models && !lean_ && engine.shadow.valid()) {     // a phone's models get no shade of hills
            dev.endPass(); p.depthTarget=engine.shadow; p.clearDepthEnabled=false; dev.beginPass(p);
            f.sunClip=m; f.column={}; cast(f);
        }
        f.column={}; drawn_=true;
    }
    /// The maps of another sun for its place in the block of the air (Suns.h): rows of the scene across and along the rays, the nested squares, sizes.
    void sheet(Suns& s, int i) const {
        using float4=Suns::float4; if (!drawn_ && !live_) { s.how[i]={}; return; }
        const float w=float(unit_/deep_)*.5f; const auto row=[](float3 v, float k, float w) { return float4{v.x*k,v.y*k,v.z*k,w}; };
        s.fold[i*3]=row(sx_,1,0); s.fold[i*3+1]=row(sy_,1,0); s.fold[i*3+2]=row(sz_,-w,float(mid_/unit_)*w+.5f);
        for (int k=0;k<count_;++k) s.map[i*4+k]={float(cx_[k]/unit_),float(cy_[k]/unit_),float(unit_/half_[k]),!k && dev_->info().renderTargetFlipY ? 1.f : 0.f};
        s.how[i]={float(count_),2.f/float(side_)*1.5f,float(2*deep_/unit_),float(20/(2*deep_))};
    }
    /// Those of the other suns, for bind(): null where there is none.
    std::array<const SunShade*,Suns::kMost> others{};
    /// Block U1 and texture 0 for kShadowGlsl.
    void bind() {
        if (Suns::many) for (int i=0;i<Suns::kMost;++i) if (const auto* o=others[std::size_t(i)]) dev_->setTexture(Suns::kSheets+i,o->sheet_);
        if (pages_ && !Suns::many) {
            if (whole_) pages_->bind(*dev_,kSunAtlas,kSunTable,kSunPages);
            else { static const aiverse::render::SunVirtualShadowsUniforms none{}; dev_->setTexture(kSunAtlas,pages_->atlas()); dev_->setTexture(kSunTable,pages_->table()); dev_->setUniforms(kSunPages,&none,sizeof none); }
        }
        if (!drawn_) { renderer_.bindCustomSunFrame(); return; }
        if (frame_.fence!=dev_->gpuSubmissionFence() || !frame_.size) {
            renderer_.bindCustomSunFrame(&frame_); if (frame_.size<kFar+16) { drawn_=false; return; }
            float l[kLevels][4]{}; for (int i=0;i<count_;++i) { l[i][0]=float(cx_[i]/unit_); l[i][1]=float(cy_[i]/unit_); l[i][2]=float(unit_/half_[i]); }
            l[0][3]=float(first_); l[1][3]=whole_ && models_ ? 1.f : 0.f; l[2][3]=feet_ ? 1.f : 0.f; l[3][3]=hills ? 1.f : 0.f;
            // more, z: from depth 0 to 1; w: twenty metres of it.
            const float more[4]={float(count_),2.f/float(side_)*1.5f,float(2*deep_/unit_),float(20/(2*deep_))};
            auto* to=frame_.bytes.data();
            const float seen[4]={-1,near_,far_,wide_};
            std::memcpy(to+kLight,base_.m,64); std::memcpy(to+kFarMatrix,l,64); std::memcpy(to+kFar,lamp_ ? seen : more,16);
        }
        dev_->setUniforms(1,frame_.bytes.data(),frame_.size); dev_->setTexture(0,sheet_);
    }
private:
    bool open() {
        if (sheet_.valid()) return true;
        gfx::TextureDesc t; t.width=t.height=side_*2; t.format=gfx::PixelFormat::Depth; t.renderTarget=true; t.compare=false; t.filter=gfx::Filter::Nearest; t.label="sun shadows, nested";
        sheet_=dev_->createTexture(t); return sheet_.valid();
    }
    double used_=0; bool held_=false;
    static constexpr std::size_t kLight=64, kFarMatrix=384, kFar=448;     // u_lightViewProj, u_sunFarViewProj, u_sunFar in AIVERSE_GLSL_FRAME; the engine's far map is not used here
    static std::vector<SunShade*>& all() { static std::vector<SunShade*> v; return v; }
    void row(int r, float3 v, float w) { base_.at(r,0)=v.x; base_.at(r,1)=v.y; base_.at(r,2)=v.z; base_.at(r,3)=w; }
    mat4 clip(int i) const {
        mat4 m=base_; const float k=float(unit_/half_[i]), c[2]={float(cx_[i]/unit_),float(cy_[i]/unit_)};
        for (int r=0;r<2;++r) { for (int j=0;j<3;++j) m.at(r,j)*=k; m.at(r,3)=-c[r]*k; }
        return m;
    }
    Renderer& renderer_; bool other_=false; gfx::Device* dev_=nullptr; gfx::TextureHandle sheet_; gfx::ShaderHandle shader_; gfx::PipelineHandle pipe_; std::string text_;
    gfx::TextureHandle bare_[kLevels]; gfx::ShaderHandle copyShader_; gfx::PipelineHandle copy_; std::string over_; std::vector<Mover> moversFlat_; double parted_=0; unsigned apart_=0, want_=0, stands_=0;      // maps without what moves; apart_: those that are put together this frame, stands_: those whose copy is good
    using Virtual=aiverse::render::SunVirtualShadows; std::unique_ptr<Virtual> pages_; double pagesMost_=1, blunt_=0, eased_=0; std::vector<aiverse::render::SunVirtualShadowMover> movers_;      // blunt_: levels by which all pieces are coarser than the picture could show
    bool paged_=false, was_=false, whole_=false, settled_=false, models_=false, feet_=false; int first_=0;     // whole_: they hold all that is near in this frame
    static constexpr int kKeep=3;        // frames a phone lives on the same maps
    unsigned due_=~0u; int turn_=0; bool fresh_=false;       // which maps are drawn this frame
    bool lean_=false, kept_=false; int age_=0, body_=-1; Vec eye_{};
    int count_=kLevels, side_=2048, full_=2048; bool one_=false;      // one_: one map a picture
    bool on_=false, live_=false, drawn_=false, zero_=false, lamp_=false; float near_=0, far_=1, wide_=0; double within_=0;
    double old_[kLevels]{}, half_[kLevels]{}, cx_[kLevels]{}, cy_[kLevels]{}, deep_=1, flat_=1, mid_=0, unit_=1; Vec x_, y_, z_; float3 sx_, sy_, sz_; mat4 base_; Renderer::CustomSunFrame frame_;
};

/// The sun's block and its shadow for a shader with kShadowGlsl; also restores slot 1 after a pass that took it.
inline void bindSun(aiverse::render::Renderer3D& r) { if (auto* s=SunShade::of(r)) s->bind(); else r.bindCustomSunFrame(); }
} // namespace genesis::world
