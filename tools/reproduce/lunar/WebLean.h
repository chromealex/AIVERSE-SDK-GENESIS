// GPU-TWIN: exempt — presentation-only regolith shading of the web player.
#pragma once
#include "WebBudget.h"
#include "WebCraters.h"
#include "WebRegolith.h"
#include "engine/render/Renderer3D.h"
#include "engine/render/Shaders.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace lunar::flight {
// Dust is a rough, grey, dielectric surface lit by one sun. This path draws the
// ground once: craters per pixel from WebCraters, then the scales of WebRegolith.
// Both are fixed in metres on the Moon, so an approach only adds narrower ones.
// Phones also draw equipment here and pack the ground into 28 byte vertices.
// Shadow map, frame uniforms, camera and pass structure stay with Renderer3D.
class WebLean {
public:
    struct Mesh { aiverse::gfx::BufferHandle vb,ib; bool compact=false; };
    struct Skin {
        aiverse::gfx::TextureHandle base,normal;
        float chart[4]{1,1,0,0};    // scale, offset
        float gain[4]{1,1,1,1};     // linear reflectance, normal scale
    };
    struct Range { uint32_t first,count; };
private:
    using Device=aiverse::gfx::Device;
    using Point=aiverse::render::float3;
    struct Dust { Point pos; float u,v; uint8_t slope[4]; uint32_t color; };
    static_assert(sizeof(Dust)==28);
    struct Uniforms {
        float world[16],a[4],b[4],gainA[4],gainB[4],misc[4],lampPos[4],lampDir[4],lampColor[4];
        struct Place { int32_t cell[4]; float frac[4],east[4],up[4],south[4],site[4],phase[16][4]; } place;
    };
    Uniforms::Place place{};
    float tiles[WebCraters::layers][4]{};
    // Pipelines: grains and globe, compact dust, equipment, two-sided equipment.
    enum Kind { Full,Compact,Metal,Sheet,Globe,kinds };
    struct Item { Mesh mesh; Uniforms u; Skin a,b; Kind kind; bool blend; uint32_t firstView,views,firstCast,casts; };
    std::vector<Item> items;
    std::vector<Range> ranges;
    aiverse::gfx::ShaderHandle shaders[4],depth;
    aiverse::gfx::PipelineHandle pipes[kinds][2],caster[kinds];
    aiverse::gfx::TextureHandle white,flat,bowls;
    aiverse::render::Renderer3D* renderer=nullptr;
    float lampPos[4]{},lampDir[4]{},lampColor[4]{};
    bool lamp=false,open=false;

    static constexpr const char* block=
        "layout(std140) uniform U0 { mat4 u_world; vec4 u_a; vec4 u_b; vec4 u_gainA; vec4 u_gainB; vec4 u_misc;\n"
        "  vec4 u_lampPos; vec4 u_lampDir; vec4 u_lampColor;\n"
        "  ivec4 u_cell; vec4 u_frac; vec4 u_east; vec4 u_up; vec4 u_south; vec4 u_site; vec4 u_phase[16]; };\n";
    static std::string vertex(bool compact,bool tiled=false) {
        std::string s=compact?"#define COMPACT\n":"";
        s+=AIVERSE_GLSL_FRAME;
        s+=block;
        if(tiled)s+=std::string("#define TILED\n")+WebCraters::tiledVertex;
        return s+R"(
layout(location=0) in vec3 a_pos;
layout(location=1) in vec2 a_uv;
#ifdef COMPACT
layout(location=2) in vec4 a_slope;
#else
layout(location=2) in vec3 a_nrm;
layout(location=4) in vec4 a_tan;
#endif
layout(location=3) in vec4 a_col;
out vec4 v_uv;
out mediump vec3 v_nrm;
out mediump vec3 v_tan;
out mediump vec3 v_bit;
out mediump vec3 v_col;
out vec3 v_sun;
out vec3 v_wpos;
out vec3 v_loc;
void main() {
#ifdef COMPACT
    vec2 q=(a_slope.xz*65280.0+a_slope.yw*255.0)*(2.0/65535.0)-1.0;
    vec3 n=vec3(q.x,sqrt(max(0.0,1.0-dot(q,q))),q.y);
    // The metre chart turns by less than its own warp across the patch.
    vec3 t=normalize(cross(n,vec3(-.362,0.0,.932)));
    vec3 b=cross(t,n);
#else
    mat3 frame=mat3(normalize(u_world[0].xyz),normalize(u_world[1].xyz),normalize(u_world[2].xyz));
    vec3 n=normalize(frame*a_nrm),t=frame*a_tan.xyz;
    vec3 b=cross(n,t)*a_tan.w;
#endif
    vec4 w=u_world*vec4(a_pos,1.0);
    gl_Position=u_viewProj*w;
    // The post chain takes the last 1e-5 of the depth range for sky.
    gl_Position.z-=u_site.w*gl_Position.w;
    v_loc=a_pos;
    v_uv=vec4(a_uv*u_a.xy+u_a.zw,a_uv*u_b.xy+u_b.zw);
    v_nrm=n; v_tan=t; v_bit=b; v_col=a_col.rgb; v_wpos=w.xyz;
    float k=1.0-clamp(dot(n,u_sunDir.xyz),0.0,1.0);
    vec4 lp=u_lightViewProj*vec4(w.xyz+n*u_quality.w*(0.35+k),1.0);
    v_sun=vec3(lp.xy*0.5+0.5,lp.z*u_shadow.y+u_shadow.z);
    if(u_shadow.x>0.5)v_sun.y=1.0-v_sun.y;
#ifdef TILED
    craters(a_pos.xz);
#endif
})";
    }
    // Foil, paint and bare metal. One sun lobe, and the dim sky and ground
    // as a two-colour environment. No image probes exist in this scene.
    static constexpr const char* equipment=R"(
uniform mediump sampler2D tex1;
uniform mediump sampler2D tex2;
uniform mediump sampler2D tex3;
in vec4 v_uv;
in mediump vec3 v_nrm;
in mediump vec3 v_tan;
in mediump vec3 v_bit;
in mediump vec3 v_col;
in vec3 v_sun;
in vec3 v_wpos;
layout(location=0) out mediump vec4 o_color;
vec3 linear(vec3 c) { return c*(c*(c*0.305306011+0.682171111)+0.012522878); }
void main() {
    vec3 base=linear(texture(tex1,v_uv.xy).rgb)*u_gainA.rgb*v_col;
    vec2 q=texture(tex2,v_uv.xy).xy*2.0-1.0;
    vec3 n=normalize(v_tan*(q.x*u_gainA.w)+v_bit*(q.y*u_gainA.w)+v_nrm*sqrt(max(0.0,1.0-dot(q,q))));
    if(!gl_FrontFacing)n=-n;
    vec2 mr=texture(tex3,v_uv.xy).bg*u_gainB.xy;
    float metal=clamp(mr.x,0.0,1.0),rough=clamp(mr.y,0.06,1.0);
    vec3 v=normalize(u_camPos.xyz-v_wpos),l=u_sunDir.xyz,h=normalize(l+v);
    float ndl=max(dot(n,l),0.0),ndv=max(dot(n,v),0.02),ndh=max(dot(n,h),0.0),lit=1.0;
    vec2 edge=abs(v_sun.xy-0.5);
    if(ndl>0.0 && u_quality.y>0.5 && max(edge.x,edge.y)<0.5 && v_sun.z<1.0)lit=sunCompare(v_sun.xy,v_sun.z);
    // Normal maps narrower than a pixel would sparkle on foil.
    vec3 dx=dFdx(n),dy=dFdy(n);
    float a2=min(1.0,rough*rough*rough*rough+min(0.5*(dot(dx,dx)+dot(dy,dy)),0.18));
    vec3 f0=mix(vec3(0.04),base,metal),diff=base*(1.0-metal);
    float d=ndh*ndh*(a2-1.0)+1.0,k=(rough+1.0)*(rough+1.0)*0.125;
    vec3 spec=f0*(a2/(d*d)*0.25/((ndl*(1.0-k)+k)*(ndv*(1.0-k)+k)));
    vec3 sun=u_sunColor.rgb*(u_sunDir.w*ndl*lit);
    vec3 fill=mix(u_groundColor.rgb,u_skyColor.rgb,n.y*0.5+0.5);
    vec3 env=mix(u_groundColor.rgb,u_skyColor.rgb,clamp(reflect(-v,n).y*0.5+0.5,0.0,1.0));
    vec3 color=(diff+spec)*sun+diff*fill+env*f0;
    if(u_misc.y>0.0) {
        vec3 b=u_lampPos.xyz-v_wpos;
        float b2=dot(b,b),fade=clamp(1.0-b2/(u_lampPos.w*u_lampPos.w),0.0,1.0);
        vec3 m=b*inversesqrt(max(b2,1e-6));
        float cone=smoothstep(u_lampDir.w,u_lampColor.w,-dot(m,u_lampDir.xyz));
        color+=(diff+f0*0.6)*u_lampColor.rgb*(fade*fade*cone*cone*max(dot(n,m),0.0));
    }
    o_color=vec4(rtsEncodeScene(film(color)),1.0);
})";
    static constexpr const char* tone=R"(
uniform mediump sampler2D tex1;
uniform mediump sampler2D tex2;
in vec4 v_uv;
in mediump vec3 v_nrm;
in mediump vec3 v_tan;
in mediump vec3 v_bit;
in mediump vec3 v_col;
in vec3 v_sun;
in vec3 v_wpos;
layout(location=0) out mediump vec4 o_color;
mediump vec3 linear(mediump vec3 c) { return c*(c*(c*0.305306011+0.682171111)+0.012522878); }
void main() {
    mediump vec3 base=linear(texture(tex1,v_uv.xy).rgb)*u_gainA.rgb;
    mediump vec2 q=texture(tex2,v_uv.xy).xy*2.0-1.0;
    mediump vec3 tn=vec3(q*u_gainA.w,sqrt(max(0.0,1.0-dot(q,q))));
    base*=v_col;
    mediump vec3 n=normalize(v_tan*tn.x+v_bit*tn.y+v_nrm*tn.z);
    mediump float ndl=max(dot(n,u_sunDir.xyz),0.0),lit=1.0;
    vec2 edge=abs(v_sun.xy-0.5);
    if(u_quality.y>0.5 && max(edge.x,edge.y)<0.5 && v_sun.z<1.0)lit=sunCompare(v_sun.xy,v_sun.z);
    mediump vec3 sun=u_sunColor.rgb*(u_sunDir.w*ndl*lit);
    mediump vec3 fill=mix(u_groundColor.rgb,u_skyColor.rgb,n.y*0.5+0.5);
    // A constant stands for the broad dielectric lobe at roughness 0.9.
    mediump vec3 color=(base+0.012)*sun+(base+0.03)*fill;
    if(u_misc.y>0.0) {
        vec3 d=u_lampPos.xyz-v_wpos;
        float d2=dot(d,d),fade=clamp(1.0-d2/(u_lampPos.w*u_lampPos.w),0.0,1.0);
        vec3 l=d*inversesqrt(max(d2,1e-6));
        float cone=smoothstep(u_lampDir.w,u_lampColor.w,-dot(l,u_lampDir.xyz));
        color+=base*u_lampColor.rgb*(fade*fade*cone*cone*max(dot(n,l),0.0));
    }
    o_color=vec4(rtsEncodeScene(film(color)),u_misc.z);
})";
    static constexpr const char* soil=R"(
uniform mediump sampler2D tex2;
in vec4 v_uv;
in mediump vec3 v_nrm;
in mediump vec3 v_tan;
in mediump vec3 v_bit;
in mediump vec3 v_col;
in vec3 v_sun;
in vec3 v_wpos;
in vec3 v_loc;
layout(location=0) out mediump vec4 o_color;
)";
    static constexpr const char* ground=R"(
void main() {
    mediump vec3 t=normalize(v_tan),b=normalize(v_bit),up=normalize(v_nrm);
    float unit=1.0/length(u_world[0].xyz);
    vec3 dx=dFdx(v_wpos)*unit,dy=dFdy(v_wpos)*unit;
    vec2 p=v_uv.xy;
    bool land=u_misc.x>0.5;
    if(land) {
        p=v_loc.xz;
        t=normalize(vec3(1,0,0)-up*up.x);
        b=normalize(vec3(0,0,1)-up*up.z);
    }
)";
    static constexpr const char* walls=R"(    // The chart looks down. Project the walls of prints and chips from the
    // side. Shared normals can hide a wall, so loose meshes ask the facet.
    vec3 facet=abs(cross(dx,dy));
    if(up.y<0.62 || (!land && facet.y<0.55*length(facet))) {
        mediump vec3 side=land?abs(up):facet;
)";
    // One millisecond cheaper on a phone. Stones there have few hidden walls.
    static constexpr const char* lowWalls=R"(    if(up.y<0.62) {
        mediump vec3 side=abs(up);
)";
    static constexpr const char* shade=R"(        bool across=side.x>side.z;
        p=vec2(across?v_loc.z:v_loc.x,v_loc.y);
        t=normalize((across?vec3(0,0,1):vec3(1,0,0))-up*(across?up.z:up.x));
        b=normalize(vec3(0,1,0)-up*up.y);
    }
    float foot=0.25*log2(dot(dx,dx)*dot(dy,dy)+1e-34);
    mediump vec3 bowl=vec3(0,0,1);
)";
    static constexpr const char* tilted=R"(    if(land && up.y>=0.62) {
        bowl=craters(p,exp2(foot));
        mediump vec3 T=t,B=b;
        up=normalize(up-T*bowl.x-B*bowl.y);
        t=normalize(T-up*dot(T,up));
        b=normalize(B-up*dot(B,up));
    }
    mediump vec4 s=regolith(p,foot,vec3(dot(u_sunDir.xyz,t),dot(u_sunDir.xyz,b),dot(u_sunDir.xyz,up)));
)";
    // A phone adds the slopes instead of turning the frame of the soil.
    static constexpr const char* lowTilted=R"(    mediump vec3 dent=craters(foot);
    mediump vec4 s=regolith(p,foot,vec3(dot(u_sunDir.xyz,t),dot(u_sunDir.xyz,b),dot(u_sunDir.xyz,up)));
    if(up.y>=0.62)s.xy+=dent.xy;
    bowl.z+=dent.z;
)";
    static constexpr const char* lit=R"(    mediump vec3 n=normalize(up-t*s.x-b*s.y),v=normalize(u_camPos.xyz-v_wpos);
    mediump vec3 base=u_gainA.rgb*v_col*s.z*bowl.z;
    mediump float ndl=max(dot(n,u_sunDir.xyz),0.0),ndv=max(dot(n,v),0.0),lit=s.w;
    vec2 edge=abs(v_sun.xy-0.5);
    if(u_quality.y>0.5 && max(edge.x,edge.y)<0.5 && v_sun.z<1.0)lit*=sunCompare(v_sun.xy,v_sun.z);
    // Lunar soil: mostly Lommel-Seeliger, which keeps slopes facing away
    // from the eye as bright as the rest, plus a backscatter peak.
    mediump float g=max(dot(v,u_sunDir.xyz),0.0);
    mediump float disk=mix(ndl,2.0*ndl/(ndl+ndv+0.05),0.4)*(0.86+0.34*g*g*g*g);
    mediump vec3 fill=mix(u_groundColor.rgb,u_skyColor.rgb,n.y*0.5+0.5);
    mediump vec3 color=base*(u_sunColor.rgb*(u_sunDir.w*disk*lit)+fill*1.1);
    if(u_misc.y>0.0) {
        vec3 d=u_lampPos.xyz-v_wpos;
        float d2=dot(d,d),fade=clamp(1.0-d2/(u_lampPos.w*u_lampPos.w),0.0,1.0);
        mediump vec3 l=d*inversesqrt(max(d2,1e-6));
        mediump float cone=smoothstep(u_lampDir.w,u_lampColor.w,-dot(l,u_lampDir.xyz));
        mediump float inc=max(dot(n,l),0.0);
        color+=base*u_lampColor.rgb*(1.25*fade*cone*mix(inc,2.0*inc/(inc+ndv+0.05),0.6));
    }
    o_color=vec4(rtsEncodeScene(film(color)),u_misc.z);
})";
    static void put(float* to,float x,float y,float z,float w) { to[0]=x;to[1]=y;to[2]=z;to[3]=w; }
    static bool inside(const aiverse::render::mat4& m,Point lo,Point hi) {
        int out[6]{};
        for(int i=0;i<8;++i) {
            const float x=i&1?hi.x:lo.x,y=i&2?hi.y:lo.y,z=i&4?hi.z:lo.z;
            float c[4];
            for(int r=0;r<4;++r)c[r]=m.m[r]*x+m.m[4+r]*y+m.m[8+r]*z+m.m[12+r];
            for(int a=0;a<3;++a) { out[2*a]+=c[a]<-c[3]; out[2*a+1]+=c[a]>c[3]; }
        }
        return std::none_of(out,out+6,[](int n){return n==8;});
    }
    // Append the visible primitives of a model, joining adjacent ranges.
    void add(uint32_t first,uint32_t count,size_t start) {
        if(!count)return;
        if(ranges.size()>start && ranges.back().first+ranges.back().count==first)ranges.back().count+=count;
        else ranges.push_back({first,count});
    }
    uint32_t collect(const aiverse::render::Model& m,const aiverse::render::mat4& clip,
                     const std::vector<uint32_t>* counts=nullptr) {
        const size_t start=ranges.size();
        for(size_t i=0;i<m.meshes.size();++i) {
            const auto& mesh=m.meshes[i];
            if(!inside(clip,mesh.boundsMin,mesh.boundsMax))continue;
            for(const auto& p:mesh.primitives)add(p.firstIndex,counts?(*counts)[i]:p.indexCount,start);
        }
        return uint32_t(ranges.size()-start);
    }
    void bind(Device& dev,const Item& item) const {
        dev.setUniforms(0,&item.u,sizeof item.u);
        dev.setVertexBuffer(item.mesh.vb);
        dev.setIndexBuffer(item.mesh.ib);
    }
    void color(Device& dev,bool blend) const {
        bool first=true;
        // Nearest first: equipment, then grains and prints, then open ground.
        const auto rank=[](Kind k) { return k==Metal || k==Sheet ? 0 : k==Compact ? 2 : 1; };
        for(int pass=0;pass<3;++pass)for(const auto& item:items) {
            if(item.blend!=blend || !item.views || rank(item.kind)!=pass)continue;
            dev.setPipeline(pipes[item.kind][blend]);
            if(first)renderer->bindCustomSunFrame();
            first=false;
            bind(dev,item);
            dev.setTexture(1,bowls.valid() && (item.kind==Full || item.kind==Compact) ? bowls : item.a.base);
            dev.setTexture(2,item.a.normal);
            dev.setTexture(3,item.b.base);
            dev.setTexture(4,item.b.normal);
            for(uint32_t i=0;i<item.views;++i) {
                const auto r=ranges[item.firstView+i];
                dev.drawIndexed(r.count,r.first);
            }
        }
    }
    void shadow(Device& dev) const {
        for(const auto& item:items) {
            if(!item.casts)continue;
            dev.setPipeline(caster[item.kind]);
            auto u=item.u;
            const auto clip=renderer->lightViewProj()*matrix(u.world);
            std::memcpy(u.world,clip.m,sizeof u.world);
            dev.setUniforms(0,&u,sizeof u);
            dev.setVertexBuffer(item.mesh.vb);
            dev.setIndexBuffer(item.mesh.ib);
            for(uint32_t i=0;i<item.casts;++i) {
                const auto r=ranges[item.firstCast+i];
                dev.drawIndexed(r.count,r.first);
            }
        }
    }
    static aiverse::render::mat4 matrix(const float* v) {
        aiverse::render::mat4 m;
        std::memcpy(m.m,v,sizeof m.m);
        return m;
    }
public:
    uint64_t triangles=0,shadowTriangles=0;
    int draws=0;
    bool ready() const { return depth.valid(); }
    bool init(Device& dev) {
        const auto texel=[&](uint32_t value) {
            aiverse::gfx::TextureDesc t{};
            t.width=t.height=1;
            t.data=&value;
            return dev.createTexture(t);
        };
        white=texel(0xffffffffu);
        flat=texel(0xffff8080u);
        if(WebBudget::phone())bowls=WebCraters::create(dev);
        namespace gfx=aiverse::gfx;
        const std::string shared=std::string(AIVERSE_GLSL_FRAME)+block+R"(
#ifdef AIVERSE_HW_SHADOW
uniform highp sampler2DShadow tex0;
float sunCompare(vec2 uv,float d) { return texture(tex0,vec3(uv,d)); }
#else
uniform highp sampler2D tex0;
float sunCompare(vec2 uv,float d) {
    vec2 size=vec2(textureSize(tex0,0)),p=uv*size-0.5,f=fract(p);
    ivec2 a=ivec2(floor(p)),top=ivec2(size)-1;
    vec4 s;
    for(int i=0;i<4;++i)s[i]=step(d,texelFetch(tex0,clamp(a+ivec2(i&1,i>>1),ivec2(0),top),0).r);
    return mix(mix(s.x,s.y,f.x),mix(s.z,s.w,f.x),f.y);
}
#endif
// Exposure and shoulder that the desktop view gets from its HDR pass.
#if AIVERSE_HDR
vec3 film(vec3 c) { return c; }
#else
vec3 film(vec3 c) { c*=1.5; return clamp(c*(2.51*c+0.03)/(c*(2.43*c+0.59)+0.14),0.0,1.0); }
#endif
)";
        gfx::ShaderDesc d;
        const std::string cast=std::string(block)+
            "layout(location=0) in vec3 a_pos;\nvoid main() { gl_Position=u_world*vec4(a_pos,1.0); }\n";
        d.glslVertex=cast.c_str();
        d.glslFragment="void main() {}\n";
        d.uniformSlots=1;
        d.label="Lunar lean caster";
        depth=dev.createShader(d);
        if(!depth.valid())return false;
        const bool low=bowls.valid();
        const auto plain=vertex(false),full=vertex(false,low),dust=vertex(true,low);
        const std::string dirt=shared+soil+WebRegolith::glsl+(low?WebCraters::tiled:WebCraters::glsl)+ground+(low?lowWalls:walls)+shade+(low?lowTilted:tilted)+lit,metal=shared+equipment,disk=shared+tone;
        for(int i=0;i<4;++i) {
            d.glslVertex=i==Compact?dust.c_str():i==Full?full.c_str():plain.c_str();
            d.glslFragment=i==Metal?metal.c_str():i==3?disk.c_str():dirt.c_str();
            d.textureSlots=i==Metal?4:i==3?5:3;
            d.uniformSlots=2;
            d.label="Lunar lean surface";
            shaders[i]=dev.createShader(d);
            if(!shaders[i].valid())return false;
        }
        for(int i=0;i<kinds;++i) {
            gfx::PipelineDesc p;
            p.indexType=gfx::IndexType::UInt32;
            using F=gfx::VertexFormat;
            using V=aiverse::render::ModelVertex;
            p.attrs[0]={0,F::Float3,0};
            p.attrCount=1;
            p.stride=i==Compact?sizeof(Dust):sizeof(V);
            if(i==Sheet)p.cull=gfx::CullMode::None;
            auto c=p;
            c.shader=depth;
            c.depthOnly=true;
            c.depthBiasConstant=2;c.depthBiasSlope=2.5f;
            caster[i]=dev.createPipeline(c);
            if(i==Compact) {
                p.attrs[1]={1,F::Float2,offsetof(Dust,u)};
                p.attrs[2]={2,F::UByte4N,offsetof(Dust,slope)};
                p.attrs[3]={3,F::UByte4N,offsetof(Dust,color)};
                p.attrCount=4;
            } else {
                p.attrs[1]={1,F::Float2,offsetof(V,uv)};
                p.attrs[2]={2,F::Float3,offsetof(V,nrm)};
                p.attrs[3]={3,F::UByte4N,offsetof(V,color)};
                p.attrs[4]={4,F::Float4,offsetof(V,tangent)};
                p.attrCount=5;
            }
            p.shader=shaders[i==Globe?3:std::min(i,int(Metal))];
            pipes[i][0]=dev.createPipeline(p);
            p.blend=gfx::BlendMode::Alpha;
            p.depthWrite=false;
            pipes[i][1]=dev.createPipeline(p);
            if(!caster[i].valid() || !pipes[i][0].valid() || !pipes[i][1].valid())return false;
        }
        return true;
    }
    // Moves the geometry of a finished model into compact GPU buffers and
    // frees the CPU arrays. Mesh bounds and index ranges stay on the model.
    bool upload(Device& dev,aiverse::render::Model& m,Mesh& mesh) {
        namespace gfx=aiverse::gfx;
        release(dev,mesh);
        // Pack in place. A second array would raise the heap for good.
        const size_t count=m.vertices.size();
        auto* bytes=reinterpret_cast<unsigned char*>(m.vertices.data());
        for(size_t i=0;i<count;++i) {
            const auto v=m.vertices[i];
            const auto pack=[](float s) { return uint32_t((std::clamp(s,-1.f,1.f)*.5f+.5f)*65535+.5f); };
            const auto x=pack(v.nrm.x),z=pack(v.nrm.z);
            const Dust dust{v.pos,v.uv.x,v.uv.y,{uint8_t(x>>8),uint8_t(x),uint8_t(z>>8),uint8_t(z)},v.color};
            std::memcpy(bytes+i*sizeof dust,&dust,sizeof dust);
        }
        gfx::BufferDesc d{};
        d.usage=gfx::Usage::Immutable;
        d.size=count*sizeof(Dust);
        d.data=bytes;
        d.label="Lunar dust vertices";
        mesh.vb=dev.createBuffer(d);
        std::vector<aiverse::render::ModelVertex>{}.swap(m.vertices);
        d.type=gfx::BufferType::Index;
        d.size=m.indices.size()*sizeof(uint32_t);
        d.data=m.indices.data();
        d.label="Lunar dust indices";
        mesh.ib=dev.createBuffer(d);
        mesh.compact=true;
        std::vector<uint32_t>{}.swap(m.indices);
        return mesh.vb.valid() && mesh.ib.valid();
    }
    static void release(Device& dev,Mesh& mesh) {
        if(mesh.vb.valid())dev.destroyBuffer(mesh.vb);
        if(mesh.ib.valid())dev.destroyBuffer(mesh.ib);
        mesh={};
    }
    static bool skin(const aiverse::render::Model& m,const aiverse::render::Material& mat,Skin& s) {
        const auto image=[&](int i) { return i>=0 && size_t(i)<m.images.size() ? m.images[i].tex : aiverse::gfx::TextureHandle{}; };
        s.base=image(mat.baseTex);
        s.normal=image(mat.normalTex);
        put(s.chart,mat.uvScale.x,mat.uvScale.y,mat.uvOffset.x,mat.uvOffset.y);
        put(s.gain,mat.baseColor.x,mat.baseColor.y,mat.baseColor.z,mat.normalScale);
        return s.base.valid() && s.normal.valid();
    }
    // Fix both textures of the ground to the Moon. `x,z` anchors the landing
    // frame in metres, `apollo` is the raster that replaces the craters.
    void settle(double lat,double lon,double x,double z,const double* apollo) {
        const double sl=std::sin(lon),cl=std::cos(lon),sp=std::sin(lat),cp=std::cos(lat);
        const double up[3]{cl*cp,sp,sl*cp};
        for(int i=0;i<3;++i) {
            const double v=up[i]*(WebCraters::moon/WebCraters::finest),low=std::floor(v);
            place.cell[i]=int32_t(low);
            place.frac[i]=float(v-low);
            place.up[i]=float(up[i]);
        }
        put(place.east,float(-sl),0,float(cl),float(WebCraters::pitch));
        put(place.south,float(cl*sp),float(-cp),float(sl*sp),0);
        put(place.site,apollo?float(apollo[0]):0,apollo?float(apollo[1]):0,apollo?1:0,place.site[3]);
        for(int i=0;i<16;++i) {
            const double n=i-11,angle=n*2.3999632,k=std::pow(6.4,-n)/204.8,c=std::cos(angle),s=std::sin(angle);
            const double u=(c*x-s*z)*k+n*.381966,v=(s*x+c*z)*k+n*.754878;
            put(place.phase[i],float(u-std::floor(u)),float(v-std::floor(v)),0,0);
        }
        for(int i=0;i<WebCraters::layers;++i) {
            const double angle=WebCraters::turn(i),k=1/WebCraters::reach(i),c=std::cos(angle),s=std::sin(angle);
            const double u=(c*x-s*z)*k+i*.381966,v=(s*x+c*z)*k+i*.754878;
            put(tiles[i],float(u-std::floor(u)),float(v-std::floor(v)),float(c),float(s));
        }
    }
    // Widths of the crater tile for this eye. `pixel` is the footprint in
    // metres right below it. Narrower widths would average out there.
    void resolve(double pixel) {
        constexpr int shown=4;
        const int first=std::clamp(int(std::ceil((std::log2(std::max(pixel,1e-9))+.915)/3)),0,WebCraters::layers-shown);
        for(int i=0;i<shown;++i)for(int k=0;k<2;++k) {
            place.phase[i][2+k]=tiles[first+i][k];
            place.phase[shown+i][2+k]=tiles[first+i][2+k];
        }
        place.up[3]=float(1/WebCraters::reach(first));
    }
    void clearSky(float bias) { place.site[3]=bias; }
    float skyBias() const { return place.site[3]; }
    // After beginScene and the lamp submission of the same frame.
    void begin(aiverse::render::Renderer3D& r,const aiverse::render::PointLight* beam) {
        renderer=&r;
        items.clear();ranges.clear();
        triangles=shadowTriangles=0;draws=0;
        open=false;
        lamp=beam;
        if(beam) {
            put(lampPos,beam->pos.x,beam->pos.y,beam->pos.z,beam->radius);
            put(lampDir,beam->dir.x,beam->dir.y,beam->dir.z,beam->cosOuter);
            put(lampColor,beam->color.x*beam->intensity,beam->color.y*beam->intensity,beam->color.z*beam->intensity,beam->cosInner);
        }
    }
    void draw(const aiverse::render::Model& m,Mesh mesh,const aiverse::render::mat4& world,
              const Skin& a,float alpha,bool casts,bool land,bool moon=false,
              const std::vector<uint32_t>* counts=nullptr) {
        if(!mesh.vb.valid())mesh={m.vb,m.ib,false};
        Item item{};
        item.mesh=mesh;
        item.kind=moon?Globe:mesh.compact?Compact:Full;
        item.a=a;
        item.b=a;
        item.blend=alpha<1;
        fill(item,world);
        put(item.u.misc,land?1:0,lamp?1:0,alpha,0);
        item.firstView=uint32_t(ranges.size());
        item.views=collect(m,renderer->viewProj()*world);
        for(size_t i=item.firstView;i<ranges.size();++i)triangles+=ranges[i].count/3;
        item.firstCast=uint32_t(ranges.size());
        item.casts=casts ? collect(m,renderer->lightViewProj()*world,counts) : 0;
        for(size_t i=item.firstCast;i<ranges.size();++i)shadowTriangles+=ranges[i].count/3;
        draws+=item.views+item.casts;
        items.push_back(item);
        submit();
    }
    // Rigid equipment with authored materials, one item per primitive.
    // Returns false when a material needs the general renderer.
    bool equip(const aiverse::render::Model& m,const aiverse::render::mat4& world,
               const std::vector<aiverse::render::mat4>* joints,bool casts) {
        if(m.nodes.empty() || !m.vb.valid() || (joints && joints->size()<m.nodes.size()))return false;
        for(const auto& mat:m.materials)
            if(mat.transparent || mat.alpha!=aiverse::render::AlphaMode::Opaque)return false;
        if(!joints) {
            pose.resize(m.nodes.size());
            for(size_t i=0;i<pose.size();++i) {
                const auto& n=m.nodes[i];
                if(n.skin>=0 || n.parent>=int(i))return false;
                const auto local=aiverse::render::mat4::trs(n.t,n.r,n.s);
                pose[i]=n.parent<0?local:pose[n.parent]*local;
            }
            joints=&pose;
        }
        for(size_t i=0;i<m.nodes.size();++i) {
            if(m.nodes[i].mesh<0)continue;
            const auto& mesh=m.meshes[m.nodes[i].mesh];
            const auto place=world*(*joints)[i];
            for(const auto& p:mesh.primitives) {
                if(!p.indexCount)continue;
                const auto& mat=m.materials[p.material];
                Item item{};
                item.mesh={m.vb,m.ib,false};
                item.kind=mat.doubleSided?Sheet:Metal;
                skin(m,mat,item.a);
                if(!item.a.base.valid())item.a.base=white;
                if(!item.a.normal.valid())item.a.normal=flat;
                const auto rough=mat.mrTex>=0 ? m.images[mat.mrTex].tex : white;
                item.b=item.a;
                item.b.base=rough.valid()?rough:white;
                put(item.b.gain,mat.metallic,mat.roughness,0,0);
                fill(item,place);
                put(item.u.misc,0,lamp?1:0,1,0);
                item.firstView=uint32_t(ranges.size());
                if(inside(renderer->viewProj()*place,mesh.boundsMin,mesh.boundsMax))add(p.firstIndex,p.indexCount,item.firstView);
                item.views=uint32_t(ranges.size())-item.firstView;
                item.firstCast=uint32_t(ranges.size());
                if(casts && mat.castShadow && inside(renderer->lightViewProj()*place,mesh.boundsMin,mesh.boundsMax))
                    add(p.firstIndex,p.indexCount,item.firstCast);
                item.casts=uint32_t(ranges.size())-item.firstCast;
                triangles+=item.views*p.indexCount/3;
                shadowTriangles+=item.casts*p.indexCount/3;
                draws+=item.views+item.casts;
                items.push_back(item);
            }
        }
        submit();
        return true;
    }
private:
    std::vector<aiverse::render::mat4> pose;
    void fill(Item& item,const aiverse::render::mat4& world) const {
        std::memcpy(item.u.world,world.m,sizeof item.u.world);
        std::memcpy(item.u.a,item.a.chart,16);
        std::memcpy(item.u.b,item.b.chart,16);
        std::memcpy(item.u.gainA,item.a.gain,16);
        std::memcpy(item.u.gainB,item.b.gain,16);
        std::memcpy(item.u.lampPos,lampPos,16);
        std::memcpy(item.u.lampDir,lampDir,16);
        std::memcpy(item.u.lampColor,lampColor,16);
        item.u.place=place;
    }
    void submit() {
        if(open || items.empty())return;
        open=true;
        renderer->drawCustomOpaque([this](Device& dev){color(dev,false);});
        renderer->drawCustom([this](Device& dev){color(dev,true);});
        renderer->drawCustomShadow([this](Device& dev){shadow(dev);});
    }
public:
    void shutdown(Device& dev) {
        for(auto t:{white,flat,bowls})if(t.valid())dev.destroyTexture(t);
        for(auto& row:pipes)for(auto p:row)if(p.valid())dev.destroyPipeline(p);
        for(auto p:caster)if(p.valid())dev.destroyPipeline(p);
        for(auto s:shaders)if(s.valid())dev.destroyShader(s);
        if(depth.valid())dev.destroyShader(depth);
        *this={};
    }
};
}
