// GPU-TWIN: exempt — presentation-only strokes over the static terrain mesh.
#pragma once
#include "WebGround.h"
#include "engine/render/Renderer3D.h"
#include "engine/render/Shaders.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace lunar::flight {
// WebTracks presses real relief into the 60 m core around the landing frame.
// This layer carries the same routes over the rest of the terrain, all the
// way to their ends. Each lane is filtered to the pixel. Once both ruts fit
// inside a pixel the route stays visible as one faint line, as wide as the
// disturbed strip or a pixel and a half.
class WebRoutes {
    using Device=aiverse::gfx::Device;
    struct Node { float x,y,z,sideX,sideZ,tilt,along,half,gauge,lane; };
    struct Range { uint32_t first,count; float x,z,reach; };
    struct Uniforms { float world[16],eye[4],scale[4]; };
    aiverse::gfx::ShaderHandle shader;
    aiverse::gfx::PipelineHandle pipe;
    aiverse::gfx::BufferHandle vb,ib;
    std::vector<Range> ranges;
    std::vector<uint32_t> visible;
    float core=0;

    static constexpr const char* block=
        "layout(std140) uniform U0 { mat4 u_world; vec4 u_eye; vec4 u_scale; };\n";
    static constexpr const char* vertex=R"(
layout(location=0) in vec3 a_pos;
layout(location=1) in vec4 a_side;
layout(location=2) in vec3 a_kind;
out vec4 v_at;
out vec3 v_kind;
void main() {
    // u_scale: metres per pixel at one metre, core half width, eye bias.
    float reach=distance(a_pos,u_eye.xyz)*u_scale.x;
    float wide=a_kind.y+a_kind.z+max(0.06,1.8*reach);
    float at=a_kind.x*wide;
    vec3 p=a_pos+vec3(a_side.x,a_side.z,a_side.y)*at;
    v_at=vec4(at,a_side.w,a_pos.xz);
    v_kind=vec3(a_kind.y,a_kind.z,0.0);
    p=mix(p,u_eye.xyz,u_scale.z);
    gl_Position=u_viewProj*(u_world*vec4(p,1.0));
    gl_Position.z-=u_eye.w*gl_Position.w;   // as WebLean moves the ground
})";
    static constexpr const char* fragment=R"(
in vec4 v_at;
in vec3 v_kind;
layout(location=0) out mediump vec4 o_color;
float cover(float edge,float f) { return clamp(edge/f+0.5,0.0,1.0); }
void main() {
    float gauge=v_kind.x,lane=v_kind.y,v=v_at.x;
    float f=max(length(vec2(dFdx(v),dFdy(v))),1e-4),g=length(vec2(dFdx(v_at.y),dFdy(v_at.y)));
    float rut,strip=gauge+lane,tone;
    if(gauge>0.0) {
        rut=0.40*cover(lane-abs(abs(v)-gauge),f)*min(1.0,2.0*lane/f);
        tone=0.30;
    } else {
        // Steps alternate 8 cm to the side of the walking line.
        float n=floor(v_at.y/0.62),u=(fract(v_at.y/0.62)-0.5)*0.62,s=mod(n,2.0)*0.168-0.084;
        float print=cover((1.0-length(vec2(u/0.165,(v-s)/0.06)))*0.06,f);
        rut=0.42*mix(print,0.17*cover(0.15-abs(v),f)*min(1.0,0.30/f),smoothstep(0.05,0.2,max(f,g)));
        tone=0.17;
    }
    float half_=max(strip,0.95*f);
    float line=tone*cover(half_-abs(v),f)*smoothstep(0.12,0.9,f)*(1.0-smoothstep(45.0,130.0,f));
    // The core shows the ruts as relief. Take over where they get too small.
    vec2 e=abs(v_at.zw);
    float inside=max(e.x,e.y)<u_scale.y?smoothstep(0.012,0.05,f):1.0;
    float dark=max(rut*inside,line);
    if(dark<0.004)discard;
    o_color=vec4(0.0,0.0,0.0,dark);
})";
public:
    size_t nodes=0;
    float farthest=0;
    bool init(Device& dev) {
        namespace gfx=aiverse::gfx;
        const std::string v=std::string(AIVERSE_GLSL_FRAME)+block+vertex,f=std::string(block)+fragment;
        gfx::ShaderDesc d;
        d.glslVertex=v.c_str();
        d.glslFragment=f.c_str();
        d.uniformSlots=2;
        d.label="Lunar routes";
        shader=dev.createShader(d);
        if(!shader.valid())return false;
        gfx::PipelineDesc p;
        using F=gfx::VertexFormat;
        p.shader=shader;
        p.indexType=gfx::IndexType::UInt32;
        p.stride=sizeof(Node);
        p.attrs[0]={0,F::Float3,0};
        p.attrs[1]={1,F::Float4,offsetof(Node,sideX)};
        p.attrs[2]={2,F::Float3,offsetof(Node,half)};
        p.attrCount=3;
        p.cull=gfx::CullMode::None;
        p.blend=gfx::BlendMode::Alpha;
        p.depthWrite=false;
        p.label="Lunar routes";
        pipe=dev.createPipeline(p);
        return pipe.valid();
    }
    void clear(Device& dev) {
        if(vb.valid())dev.destroyBuffer(vb);
        if(ib.valid())dev.destroyBuffer(ib);
        vb=ib={};
        ranges.clear();
        nodes=0;farthest=0;
    }
    // Drape every route within 180 km over the finished terrain mesh.
    void build(Device& dev,const WebGround& ground,double lat,double lon) {
        clear(dev);
        if(!pipe.valid())return;
        core=ground.coreReach();
        std::vector<Node> vertices;
        std::vector<uint32_t> indices;
        struct Point { double x,z,along; };
        std::vector<Point> path;
        for(const auto& section:WebTracks::routes()) {
            path.clear();
            double along=0;
            bool inside=true;
            section.each(lat,lon,[&](double x,double z,bool front) {
                if(!front || std::hypot(x,z)>180000.) { inside=false; return; }
                if(!path.empty()) {
                    const auto from=path.back();
                    const double d=std::hypot(x-from.x,z-from.z);
                    if(d<1e-6)return;
                    // Follow the facets: they grow to 1 % of the radius.
                    const double r=std::min(std::hypot(x,z),std::hypot(from.x,from.z));
                    const int n=std::max(1,int(std::ceil(d/std::max(.75,.004*std::max(r,d>r?.3*d:r)))));
                    for(int i=1;i<n;++i) {
                        const double t=double(i)/n;
                        path.push_back({std::lerp(from.x,x,t),std::lerp(from.z,z,t),along+t*d});
                    }
                    along+=d;
                }
                path.push_back({x,z,along});
            });
            if(!inside || path.size()<2)continue;
            const float gauge=WebTracks::gauge(section.kind),lane=section.kind==1?.12f:WebTracks::tread(section.kind);
            // Leave the ground under the landing platform clear.
            const double start=section.leaves?WebTracks::ramp(section.kind):0.;
            Point kept{1e30,0,0};
            for(size_t i=0;i<path.size();) {
                const size_t end=std::min(path.size()-1,i+255);
                Range range{uint32_t(indices.size()),0,0,0,0};
                const auto first=uint32_t(vertices.size());
                double lo[2]{1e30,1e30},hi[2]{-1e30,-1e30};
                for(size_t k=i;k<=end;++k) {
                    const auto& p=path[k];
                    // Far away the spline is finer than the terrain. Skip points
                    // closer than a thousandth of their distance.
                    if(k!=i && k!=end && std::hypot(p.x-kept.x,p.z-kept.z)<.001*std::hypot(p.x,p.z))continue;
                    if(p.along<start && k!=end)continue;
                    kept=p;
                    const auto& a=path[k?k-1:0];
                    const auto& b=path[std::min(k+1,path.size()-1)];
                    double dx=b.x-a.x,dz=b.z-a.z;
                    const double d=std::max(std::hypot(dx,dz),1e-9);
                    dx/=d;dz/=d;
                    const double step=std::max(.9,.002*std::hypot(p.x,p.z));
                    const float y=float(ground.height(p.x,p.z));
                    const float tilt=float((ground.height(p.x-dz*step,p.z+dx*step)-ground.height(p.x+dz*step,p.z-dx*step))/(2*step));
                    lo[0]=std::min(lo[0],p.x);hi[0]=std::max(hi[0],p.x);
                    lo[1]=std::min(lo[1],p.z);hi[1]=std::max(hi[1],p.z);
                    farthest=std::max(farthest,float(std::hypot(p.x,p.z)));
                    for(float side:{-1.f,1.f})
                        vertices.push_back({float(p.x),y,float(p.z),float(-dz),float(dx),tilt,float(p.along),side,gauge,lane});
                }
                for(auto k=first;k+2<vertices.size();k+=2)
                    indices.insert(indices.end(),{k,k+2,k+1,k+1,k+2,k+3});
                range.count=uint32_t(indices.size())-range.first;
                range.x=float(.5*(lo[0]+hi[0]));range.z=float(.5*(lo[1]+hi[1]));
                range.reach=float(.5*std::hypot(hi[0]-lo[0],hi[1]-lo[1]));
                if(range.count)ranges.push_back(range);
                if(end==path.size()-1)break;
                i=end;
            }
        }
        if(indices.empty())return;
        nodes=vertices.size()/2;
        namespace gfx=aiverse::gfx;
        gfx::BufferDesc d{};
        d.usage=gfx::Usage::Immutable;
        d.size=vertices.size()*sizeof(Node);
        d.data=vertices.data();
        d.label="Lunar routes";
        vb=dev.createBuffer(d);
        d.type=gfx::BufferType::Index;
        d.size=indices.size()*sizeof(uint32_t);
        d.data=indices.data();
        ib=dev.createBuffer(d);
    }
    // `eye` in metres of the landing frame, `pixel` in radians.
    void draw(aiverse::render::Renderer3D& renderer,aiverse::render::float3 eye,float units,float pixel,float bias) {
        if(!vb.valid() || !ib.valid())return;
        visible.clear();
        // A chunk smaller than a pixel and a half has nothing to show.
        for(uint32_t i=0;i<ranges.size();++i) {
            const auto& r=ranges[i];
            const float d=std::hypot(eye.x-r.x,eye.y,eye.z-r.z)-r.reach;
            if(d*pixel<130.f)visible.push_back(i);
        }
        if(visible.empty())return;
        Uniforms u{};
        const auto world=aiverse::render::mat4::scale({units,units,units});
        std::copy_n(world.m,16,u.world);
        u.eye[0]=eye.x;u.eye[1]=eye.y;u.eye[2]=eye.z;u.eye[3]=bias;
        u.scale[0]=pixel;u.scale[1]=core;u.scale[2]=.004f;
        renderer.drawCustom([this,u,&renderer](Device& dev) {
            dev.setPipeline(pipe);
            renderer.bindCustomSunFrame();
            dev.setUniforms(0,&u,sizeof u);
            dev.setVertexBuffer(vb);
            dev.setIndexBuffer(ib);
            for(size_t i=0;i<visible.size();) {
                auto r=ranges[visible[i]];
                size_t j=i+1;
                while(j<visible.size() && ranges[visible[j]].first==r.first+r.count)r.count+=ranges[visible[j++]].count;
                dev.drawIndexed(r.count,r.first);
                i=j;
            }
        });
    }
    void shutdown(Device& dev) {
        clear(dev);
        if(pipe.valid())dev.destroyPipeline(pipe);
        if(shader.valid())dev.destroyShader(shader);
        pipe={};shader={};
    }
};
}
