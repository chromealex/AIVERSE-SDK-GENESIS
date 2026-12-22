#pragma once
// What is seen from afar: stars, the star of the system, whole planets and moons, their rings, and the air against space.
#include "Ground.h"

namespace genesis::world {
class Heaven {
    struct Ball { float turn[3][4], centre[4], colour[4], rings[4], axis[4], map[4]; };  // colour.w flattening; rings: inner, outer in radii, gain
    struct Dome { float right[4], up[4], back[4], sun[4], pole[4]; };
    static constexpr const char* ballBlock="layout(std140) uniform U0 { vec4 b_turn[3]; vec4 b_centre; vec4 b_colour; vec4 b_rings; vec4 b_axis; vec4 b_map; };\n";
    static constexpr const char* domeBlock="layout(std140) uniform U0 { vec4 d_right; vec4 d_up; vec4 d_back; vec4 d_sun; vec4 d_pole; };\n";
    gfx::ShaderHandle ballShader, ringShader, spaceShader, airShader;
    gfx::PipelineHandle ballPipe, ringPipe, spacePipe, airPipe;
    gfx::BufferHandle ballVb, ballIb, ringVb, ringIb, screen;
    std::uint32_t ballCount=0, ringCount=0;
    gfx::TextureHandle white;
    static void put(float* f, float3 v, float w) { f[0]=v.x; f[1]=v.y; f[2]=v.z; f[3]=w; }
    Ball uniforms(const Frame& f, const Body& b) const {
        Ball u{};
        const auto col=[&](Vec v) { return f.toSceneAxis(v)*float(b.radius/f.unit); };
        put(u.turn[0],col({1,0,0}),0); put(u.turn[1],col({0,1,0}),0); put(u.turn[2],col({0,0,1}),0);
        put(u.centre,f.toScene({}),float(f.unit)); put(u.colour,{b.color[0],b.color[1],b.color[2]},float(b.flat));
        put(u.rings,{float(b.rings[0]/b.radius),float(b.rings[1]/b.radius),1},0); put(u.axis,f.toSceneAxis({0,1,0}),0);
        return u;
    }
public:
    struct Skin { gfx::TextureHandle map, rings; float gain=1; };

    bool init(gfx::Device& dev) {
        const std::string shared=std::string(AIVERSE_GLSL_FRAME)+kAirBlock;
        const std::string ballV=shared+ballBlock+kPlaceGlsl+kAirGlsl+R"(
layout(location=0) in vec3 a_pos;
out vec3 v_dir; out vec3 v_pos; out vec3 v_n; out vec3 v_haze; out vec3 v_left;
void main() {
    mat3 m=mat3(b_turn[0].xyz,b_turn[1].xyz,b_turn[2].xyz);
    vec3 p=a_pos;
#ifndef RING
    float f=1.0-b_colour.w;p.y*=f;v_n=normalize(m*vec3(a_pos.x,a_pos.y/f,a_pos.z));
#else
    p*=mix(b_rings.x,b_rings.y,a_pos.y);p.y=0.0;v_n=b_axis.xyz;
#endif
    v_dir=a_pos;v_pos=b_centre.xyz+m*p;
    airHaze(normalize(v_pos),length(v_pos)*b_centre.w,v_haze,v_left);
    gl_Position=u_viewProj*vec4(place(v_pos),1.0);
})";
        const std::string ballF=shared+ballBlock+R"(
uniform mediump sampler2D tex0;
uniform mediump sampler2D tex1;
in vec3 v_dir; in vec3 v_pos; in vec3 v_n; in vec3 v_haze; in vec3 v_left;
layout(location=0) out vec4 o_color;
void main() {
    vec3 d=normalize(v_dir),c=b_colour.rgb;
    if(b_map.x>0.5) {
        vec2 uv=vec2(0.5-atan(d.z,d.x)*0.159154943,0.5-asin(clamp(d.y,-1.0,1.0))*0.318309886);
        // The seam behind the globe has no slope of its own.
        vec2 q=vec2(fract(uv.x+0.5),uv.y),x=dFdx(uv),y=dFdy(uv),x1=dFdx(q),y1=dFdy(q);
        if(abs(x1.x)+abs(y1.x)<abs(x.x)+abs(y.x)) { x=x1;y=y1; }
        c=textureGrad(tex0,uv,x,y).rgb;c=pow(c,vec3(2.2))*b_map.y;
    }
    vec3 n=normalize(v_n),v=-normalize(v_pos),s=a_sun.xyz;
    float nl=max(dot(n,s),0.0),nv=max(dot(n,v),0.0),lit=1.0;
    if(b_rings.y>0.0) {                                    // the shadow of the rings
        vec3 p=(v_pos-b_centre.xyz)/length(b_turn[0].xyz);
        float k=-dot(p,b_axis.xyz)/dot(s,b_axis.xyz),r=length(p+s*k);
        if(k>0.0 && r>b_rings.x && r<b_rings.y)lit=1.0-textureLod(tex1,vec2((r-b_rings.x)/(b_rings.y-b_rings.x),0.5),2.0).a*0.92;
    }
    float disk=mix(nl,2.0*nl/(nl+nv+0.05),b_map.z);
    o_color=vec4(rtsEncodeScene(c*a_light.rgb*a_light.w*disk*lit*v_left+v_haze),1.0);
})";
        const std::string ringF=shared+ballBlock+R"(
uniform mediump sampler2D tex0;
in vec3 v_dir; in vec3 v_pos; in vec3 v_n; in vec3 v_haze; in vec3 v_left;
layout(location=0) out vec4 o_color;
void main() {
    float R=length(b_turn[0].xyz);
    vec3 p=(v_pos-b_centre.xyz)/R,s=a_sun.xyz,v=-normalize(v_pos);
    float r=length(p),x=(r-b_rings.x)/(b_rings.y-b_rings.x);
    if(x<0.0||x>1.0)discard;
    vec4 c=texture(tex0,vec2(x,0.5));
    float ns=dot(b_axis.xyz,s),nv=dot(b_axis.xyz,v),same=ns*nv;
    // Seen slantwise the same ice hides more; on the dark side only what shines through is left.
    float a=1.0-pow(max(1.0-c.a,1e-3),min(1.0/max(abs(nv),0.05),12.0)*0.6);
    vec3 base=pow(c.rgb/max(c.a,0.02),vec3(2.2))*b_rings.z;
    float g=max(dot(v,s),0.0),lit=same>0.0?0.55+0.35*g*g*g*g:0.42*(1.0-c.a)*c.a*2.0;
    lit*=smoothstep(0.0,0.03,abs(ns));
    float b=dot(p,s);vec3 q=p-s*b;                          // the shadow of the planet
    q+=b_axis.xyz*dot(q,b_axis.xyz)*(1.0/max(1.0-b_colour.w,0.5)-1.0);
    if(b<0.0)lit*=smoothstep(0.995,1.005,length(q));
    o_color=vec4(rtsEncodeScene(base*a_light.rgb*a_light.w*lit*v_left)*a+rtsEncodeScene(v_haze)*0.0,a);
})";
        const std::string spaceV=std::string(domeBlock)+R"(
layout(location=0) in vec3 a_pos;
out vec3 v_dir;
void main() { v_dir=d_right.xyz*(a_pos.x+d_right.w)*d_back.w+d_up.xyz*(a_pos.y+d_up.w)*d_pole.w-d_back.xyz;gl_Position=vec4(a_pos.xy,DEPTH,1.0); }
)";
        const std::string stars=R"(
uint mixed(ivec3 p,uint s){uint h=s*0x9E3779B1u;h=(h^uint(p.x))*0x85EBCA77u;h^=h>>15;h=(h^uint(p.y))*0xC2B2AE3Du;h^=h>>13;h=(h^uint(p.z))*0x27D4EB2Fu;h^=h>>16;return h*0x165667B1u^h>>11;}
)";
        const std::string spaceF=shared+domeBlock+stars+R"(
in vec3 v_dir;
layout(location=0) out vec4 o_color;
void main() {
    vec3 d=normalize(v_dir),c=vec3(0);
    float px=length(fwidth(d));
    for(int k=0;k<2;++k) {
        float s=k==0?90.0:230.0;vec3 q=d*s;ivec3 i=ivec3(floor(q));uint h=mixed(i,uint(k+7));
        if((h&255u)>(k==0?5u:3u))continue;
        vec3 p=(vec3(i)+0.2+0.6*vec3(float(h>>8&255u),float(h>>16&255u),float(h>>24))/255.0)/s;
        float r=length(normalize(p)-d)/max(px*0.9,0.0002),m=pow(float(h*7919u>>16)/65535.0,7.0)*(k==0?1.6:0.6)+0.03;
        c+=m*exp(-r*r)*mix(vec3(1.0,0.78,0.6),vec3(0.72,0.84,1.0),float(h*31u>>16)/65535.0);
    }
    float a=2.0*asin(min(length(d-a_sun.xyz)*0.5,1.0)),R=max(a_sun.w,px*0.8);
    float x=a/R;
    // Its true size; the glow is what a lens adds.
    if(d_sun.x>0.0)c+=a_light.rgb*(60.0*smoothstep(1.0+px/R,1.0-px/R,x)*sqrt(max(1.0-min(x*x,1.0),0.09))+d_sun.x*(0.9*exp(-max(x-1.0,0.0)*0.9)+0.02*exp(-max(a,0.0)*9.0)));
    o_color=vec4(rtsEncodeScene(c),1.0);
})";
        const std::string airF=shared+domeBlock+kAirGlsl+R"(
in vec3 v_dir;
layout(location=0) out vec4 o_color;
void main() {
    vec3 d=normalize(v_dir),L,T;vec2 s=airSpan(d);
    if(s.y<=s.x)discard;
    // A ray that ends on the ground is the ground's own business.
    float R=a_centre.w-20000.0,r0=a_centre.w+a_eye.w,b=dot(a_centre.xyz,d),q=b*b-(r0-R)*(r0+R);
    if(q>0.0 && b>0.0)s.y=min(s.y,b-sqrt(q));
    airPath(d,s.x,s.y,18,L,T);
    o_color=vec4(rtsEncodeScene(L),1.0-dot(T,vec3(0.3,0.4,0.3)));
})";
        gfx::ShaderDesc d; d.uniformSlots=3;
        const auto make=[&](const std::string& v, const std::string& f, int textures, const char* name) { d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.textureSlots=textures; d.label=name; return dev.createShader(d); };
        ballShader=make(ballV,ballF,2,"World body");
        ringShader=make("#define RING\n"+ballV,ringF,1,"World rings");
        spaceShader=make("#define DEPTH 0.99999\n"+spaceV,spaceF,0,"World space");
        airShader=make("#define DEPTH d_sun.w\n"+spaceV,airF,0,"World air");
        if (!ballShader.valid() || !ringShader.valid() || !spaceShader.valid() || !airShader.valid()) return false;
        gfx::PipelineDesc p; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrCount=1; p.stride=12; p.indexType=gfx::IndexType::UInt16;
        p.shader=ballShader; ballPipe=dev.createPipeline(p);
        p.shader=ringShader; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Premultiplied; p.depthWrite=false; ringPipe=dev.createPipeline(p);
        p.indexType=gfx::IndexType::None; p.shader=airShader; airPipe=dev.createPipeline(p);
        p.shader=spaceShader; p.blend=gfx::BlendMode::Opaque; p.depthTest=true; p.depthWrite=true; spacePipe=dev.createPipeline(p);
        std::vector<float> v; std::vector<std::uint16_t> k;
        const auto buffer=[&](gfx::BufferType type, std::size_t size, const void* data) { gfx::BufferDesc b; b.type=type; b.size=size; b.data=data; return dev.createBuffer(b); };
        constexpr int A=160, B=80;
        for (int j=0;j<=B;++j) for (int i=0;i<=A;++i) { const auto q=planet::direction(90-180.0*j/B,360.0*i/A-180); v.insert(v.end(),{float(q.x),float(q.y),float(q.z)}); }
        for (int j=0;j<B;++j) for (int i=0;i<A;++i) { const int a=j*(A+1)+i, b=a+A+1; for (int q:{a,b,a+1,a+1,b,b+1}) k.push_back(std::uint16_t(q)); }
        ballVb=buffer(gfx::BufferType::Vertex,v.size()*4,v.data()); ballIb=buffer(gfx::BufferType::Index,k.size()*2,k.data()); ballCount=std::uint32_t(k.size());
        v.clear(); k.clear(); constexpr int C=360, D=16;
        for (int j=0;j<=D;++j) for (int i=0;i<=C;++i) { const double a=2*kPi*i/C; v.insert(v.end(),{float(std::cos(a)),float(j)/D,float(std::sin(a))}); }
        for (int j=0;j<D;++j) for (int i=0;i<C;++i) { const int a=j*(C+1)+i, b=a+C+1; for (int q:{a,b,a+1,a+1,b,b+1}) k.push_back(std::uint16_t(q)); }
        ringVb=buffer(gfx::BufferType::Vertex,v.size()*4,v.data()); ringIb=buffer(gfx::BufferType::Index,k.size()*2,k.data()); ringCount=std::uint32_t(k.size());
        const float tri[9]{-1,-1,0,3,-1,0,-1,3,0}; screen=buffer(gfx::BufferType::Vertex,sizeof tri,tri);
        const std::uint32_t one=0xffffffffu; gfx::TextureDesc t; t.width=t.height=1; t.data=&one; white=dev.createTexture(t);
        return ballPipe.valid() && ringPipe.valid() && airPipe.valid() && spacePipe.valid() && ballIb.valid() && ringIb.valid() && screen.valid();
    }
    static Dome dome(const Frame& f, float3 right, float3 up, float3 back) {
        Dome d{};
        const float th=std::tan(f.camera.fovY*.5f), sx=f.camera.lensShift.x+f.camera.jitter.x, sy=f.camera.lensShift.y+f.camera.jitter.y;
        put(d.right,right,sx); put(d.up,up,sy); put(d.back,back,th*float(f.width)/float(f.height)); d.pole[3]=th;
        return d;
    }
    void space(gfx::Device& dev, const Frame& f, const Air& air, float3 right, float3 up, float3 back, float glow) const {
        auto d=dome(f,right,up,back); d.sun[0]=glow;
        dev.setPipeline(spacePipe); dev.setUniforms(0,&d,sizeof d); dev.setUniforms(2,&air,sizeof air); dev.setVertexBuffer(screen); dev.draw(3);
    }
    void air(gfx::Device& dev, const Frame& f, const Air& a, float3 right, float3 up, float3 back, bool zeroToOne) const {
        if (a.more[2]<=0) return;
        auto d=dome(f,right,up,back);
        // Behind the farthest ground of this planet and before everything that lies beyond its air.
        const double R=f.radius, r=std::max(R+a.eye[3],R), t=R+a.more[2];
        double far=(std::sqrt(std::max(r*r-R*R,0.0))+std::sqrt(t*t-R*R))/f.unit;
        if (far>kPlain) far=kPlain*(1+std::log(far/kPlain));
        const double n=f.camera.zNear, z=f.camera.zFar, ndc=zeroToOne ? z/(z-n)-z*n/((z-n)*far) : (z+n)/(z-n)-2*z*n/((z-n)*far);
        d.sun[3]=float(std::min(ndc,.99998));
        dev.setPipeline(airPipe); dev.setUniforms(0,&d,sizeof d); dev.setUniforms(2,&a,sizeof a); dev.setVertexBuffer(screen); dev.draw(3);
    }
    void ball(gfx::Device& dev, aiverse::render::Renderer3D& r, const Frame& f, const Body& b, const Air& a, const Skin& s) const {
        auto u=uniforms(f,b); u.map[0]=s.map.valid(); u.map[1]=s.gain; u.map[2]=a.more[2]>0 || b.look==Body::Giant ? .1f : .6f;
        dev.setPipeline(ballPipe); r.bindCustomSunFrame(); dev.setUniforms(0,&u,sizeof u); dev.setUniforms(2,&a,sizeof a);
        dev.setTexture(0,s.map.valid() ? s.map : white); dev.setTexture(1,s.rings.valid() ? s.rings : white);
        dev.setVertexBuffer(ballVb); dev.setIndexBuffer(ballIb); dev.drawIndexed(ballCount);
    }
    void rings(gfx::Device& dev, aiverse::render::Renderer3D& r, const Frame& f, const Body& b, const Air& a, const Skin& s) const {
        if (!s.rings.valid() || b.rings[1]<=0) return;
        auto u=uniforms(f,b);
        dev.setPipeline(ringPipe); r.bindCustomSunFrame(); dev.setUniforms(0,&u,sizeof u); dev.setUniforms(2,&a,sizeof a);
        dev.setTexture(0,s.rings); dev.setVertexBuffer(ringVb); dev.setIndexBuffer(ringIb); dev.drawIndexed(ringCount);
    }
};
} // namespace genesis::world
