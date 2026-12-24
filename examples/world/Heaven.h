#pragma once
// What is seen from afar: the star of the system, whole planets and moons, their rings, and the air against space.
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
        const std::string shared=std::string(AIVERSE_GLSL_FRAME)+(Suns::many ? "#define SUNS_APART\n" : "")+airGlsl(2);
        const std::string ballV=shared+ballBlock+kPlaceGlsl+R"(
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
    airThrough(normalize(v_pos),length(v_pos)*b_centre.w,v_haze,v_left);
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
    vec3 n=normalize(v_n),v=-normalize(v_pos),s=aTo.xyz;
    float nl=max(dot(n,s),0.0),nv=max(dot(n,v),0.0),lit=1.0;
    if(b_rings.y>0.0) {                                    // the shadow of the rings
        vec3 p=(v_pos-b_centre.xyz)/length(b_turn[0].xyz);
        float k=-dot(p,b_axis.xyz)/dot(s,b_axis.xyz),r=length(p+s*k);
        if(k>0.0 && r>b_rings.x && r<b_rings.y)lit=1.0-(1.0-textureLod(tex1,vec2((r-b_rings.x)/(b_rings.y-b_rings.x),0.5),2.0).a)*0.92;   // alpha: the light let through
    }
    float disk=mix(nl,2.0*nl/(nl+nv+0.05),b_map.z);
    vec3 more=vec3(0.0);
#ifdef SUNS
    for(int i=0;i<SUNS;i++){float l=max(dot(n,aMore[i].xyz),0.0);
        if(b_rings.y>0.0){vec3 p=(v_pos-b_centre.xyz)/length(b_turn[0].xyz);float k=-dot(p,b_axis.xyz)/dot(aMore[i].xyz,b_axis.xyz),r=length(p+aMore[i].xyz*k);
            if(k>0.0&&r>b_rings.x&&r<b_rings.y)l*=1.0-(1.0-textureLod(tex1,vec2((r-b_rings.x)/(b_rings.y-b_rings.x),0.5),2.0).a)*0.92;}
        more+=aMoreSun[i].rgb*0.31830989*mix(l,2.0*l/(l+nv+0.05),b_map.z);}
#endif
    o_color=vec4(rtsEncodeScene(c*(AIR_WHITE*disk*lit+more+torchLight(v_pos*b_centre.w,n))*v_left+v_haze),1.0);
})";
        const std::string ringF=shared+ballBlock+R"(
uniform mediump sampler2D tex0;
in vec3 v_dir; in vec3 v_pos; in vec3 v_n; in vec3 v_haze; in vec3 v_left;
layout(location=0) out vec4 o_color;
void main() {
    float R=length(b_turn[0].xyz);
    vec3 p=(v_pos-b_centre.xyz)/R,s=aTo.xyz,v=-normalize(v_pos);
    float r=length(p),x=(r-b_rings.x)/(b_rings.y-b_rings.x);
    if(x<0.0||x>1.0)discard;
    vec4 c=texture(tex0,vec2(x,0.5));c.a=1.0-c.a;             // alpha of the picture: the light let through
    float ns=dot(b_axis.xyz,s),nv=dot(b_axis.xyz,v),same=ns*nv;
    // Seen slantwise the same ice hides more; on the dark side only what shines through is left.
    float a=1.0-pow(max(1.0-c.a,1e-3),min(1.0/max(abs(nv),0.05),12.0)*0.6);
    vec3 base=pow(c.rgb,vec3(2.2))*b_rings.z;
    float g=max(dot(v,s),0.0),lit=same>0.0?0.38+0.25*g*g*g*g:0.3*(1.0-c.a)*c.a*2.0;
    lit*=smoothstep(0.0,0.03,abs(ns));
    float b=dot(p,s);vec3 q=p-s*b;                          // the shadow of the planet
    q+=b_axis.xyz*dot(q,b_axis.xyz)*(1.0/max(1.0-b_colour.w,0.5)-1.0);
    if(b<0.0)lit*=smoothstep(0.995,1.005,length(q));
    vec3 more=vec3(0.0);
#ifdef SUNS
    for(int i=0;i<SUNS;i++){                                // each of the other suns lights one side and casts its own shadow of the planet
        vec3 t=aMore[i].xyz;float nt=dot(b_axis.xyz,t),h=max(dot(v,t),0.0),l=nt*nv>0.0?0.38+0.25*h*h*h*h:0.3*(1.0-c.a)*c.a*2.0,e=dot(p,t);vec3 w=p-t*e;
        l*=smoothstep(0.0,0.03,abs(nt));w+=b_axis.xyz*dot(w,b_axis.xyz)*(1.0/max(1.0-b_colour.w,0.5)-1.0);if(e<0.0)l*=smoothstep(0.995,1.005,length(w));
        more+=aMoreSun[i].rgb*0.31830989*l;
    }
#endif
    o_color=vec4(rtsEncodeScene(base*(AIR_WHITE*lit+more+0.4*torchLight(v_pos*b_centre.w,nv<0.0?-b_axis.xyz:b_axis.xyz))*v_left)*a+rtsEncodeScene(v_haze)*0.0,a);
})";
        const std::string spaceV=std::string(domeBlock)+R"(
layout(location=0) in vec3 a_pos;
out vec3 v_dir;
void main() { v_dir=d_right.xyz*(a_pos.x+d_right.w)*d_back.w+d_up.xyz*(a_pos.y+d_up.w)*d_pole.w-d_back.xyz;gl_Position=vec4(a_pos.xy,DEPTH,1.0); }
)";
        // The face of the star and what a lens adds round it.
        const std::string face=R"(
vec3 starFace(vec3 d,float px){ float a=2.0*asin(min(length(d-aTo.xyz)*0.5,1.0)),R=max(aTo.w,px*0.8),x=a/R; if(d_sun.x<=0.0)return vec3(0);
    // Its true size; the glow is what a lens adds, so round a giant it is not wider than the lens makes it.
    return AIR_WHITE*(d_sun.y*smoothstep(1.0+px/R,1.0-px/R,x)*sqrt(max(1.0-min(x*x,1.0),0.09))+d_sun.x*mix(1.0,0.35,d_sun.z)*(0.9*exp(-max(x-1.0,0.0)*0.9*(1.0+R*33.0))+0.02*exp(-max(a,0.0)*9.0)))*mix(vec3(1),vec3(0.42,0.25,0.17),d_sun.z); }     // red as its face is close by (Star.h)
)";
        const std::string spaceF=shared+domeBlock+face+R"(
in vec3 v_dir;
layout(location=0) out vec4 o_color;
void main() {
    vec3 d=normalize(v_dir); float px=length(fwidth(d)); vec3 c=starFace(d,px);
#ifdef SUNS
    float a=2.0*asin(min(length(d-aTo.xyz)*0.5,1.0));
    // Each sun through the air in its own place: the lower one is redder. A face is as much brighter than that of the first as it gives more light from a like piece of the sky.
    float r=length(aEye.xyz),m0=dot(aEye.xyz,aTo.xyz)/r; const vec3 w=vec3(0.3,0.4,0.3); vec3 t=airy()?airTrans(max(r,aSize.x),max(m0,-0.02)):vec3(1.0); c*=t/max(dot(t,w),1e-3); t=pow(aSun.rgb,vec3(5)); if(d_sun.x>0.0)c+=c*0.6*d_sun.z+vec3(0.35*d_sun.x*d_sun.z*exp(-a*38.0)); c*=t/max(dot(t,w),1e-6);      // beside others its colour is told by more than white
    for(int i=0;i<SUNS;i++) if(d_sun.x!=0.0&&aMoreSun[i].w>0.75){      // below zero: the first light is a planet, it has no such face
        float b=2.0*asin(min(length(d-aMore[i].xyz)*0.5,1.0)),q=max(aMore[i].w,px*0.8),y=b/q; vec3 l=aMoreSun[i].rgb*0.31830989;
        float dense=clamp(aTo.w*aTo.w/max(aMore[i].w*aMore[i].w,1e-12),0.05,20.0); t=airy()?airTrans(max(r,aSize.x),max(dot(aEye.xyz,aMore[i].xyz)/r,-0.02)):vec3(1.0); l*=t/max(dot(t,w),1e-3);
        vec3 tint=l*l*l; tint*=dot(l,w)/max(dot(tint,w),1e-6);      // the face burns out white, so the glow round it tells the colour
        c+=l*(min(d_sun.y*dense,60.0/max(dot(l,w),1e-3))*smoothstep(1.0+px/q,1.0-px/q,y)*sqrt(max(1.0-min(y*y,1.0),0.09)))+tint*abs(d_sun.x)*(0.9*sqrt(dense)*(exp(-max(y-1.0,0.0)*0.9*(1.0+q*33.0))+0.12*exp(-b*60.0))+0.02*exp(-b*9.0));
    }
#endif
    o_color=vec4(rtsEncodeScene(c),1.0);
})";
        const std::string airF=shared+domeBlock+face+R"(
in vec3 v_dir;
layout(location=0) out vec4 o_color;
void main() {
    vec3 d=normalize(v_dir),L,T;float px=length(fwidth(d));vec2 s=hit(aEye.xyz,d,aSize.y);
    if(s.y<=max(s.x,0.0))discard;
    // A ray that ends on the ground is the ground's own business.
    vec2 g=hit(aEye.xyz,d,aSize.x-20000.0);
    if(g.x>0.0 && g.x<1e29)s.y=min(s.y,g.x);
    airWalk(aEye.xyz,d,aTo.xyz,max(s.x,0.0),s.y,AIR_RIM,L,T);L*=aOzone.w;
    if(s.x<=0.0)airMist(d,s.y,L,T);     // the dust or the fog one stands in hides the sky too
    // The blending knows one grey loss for all colours; what the star itself has lost of each is made good here: a low one is red.
    float g1=dot(T,vec3(0.3,0.4,0.3));
#if AIVERSE_HDR && !defined(SUNS)       // several suns take their colours in space() already
    if(s.x<=0.0)L+=starFace(d,px)*(T-g1);
#endif
    o_color=vec4(rtsEncodeScene(L),1.0-g1);
})";
        gfx::ShaderDesc d; d.uniformSlots=3;
        const auto make=[&](const std::string& v, const std::string& f, int textures, const char* name) { d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.textureSlots=textures+(textures<2 ? 5-textures : 3); d.label=name; return dev.createShader(d); };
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
    mutable float face_[3]={0,0,0};         // of the star, as space() has drawn it in this frame
    /// Several suns from now on (Suns.h).
    bool suns(gfx::Device& dev) {
        dev.waitIdle(); for (auto* p:{&ballPipe,&ringPipe,&spacePipe,&airPipe}) if (p->valid()) dev.destroyPipeline(*p); for (auto* s:{&ballShader,&ringShader,&spaceShader,&airShader}) if (s->valid()) dev.destroyShader(*s);
        for (auto* b:{&ballVb,&ballIb,&ringVb,&ringIb,&screen}) if (b->valid()) dev.destroyBuffer(*b); if (white.valid()) dev.destroyTexture(white); return init(dev);
    }
    static Dome dome(const Frame& f, float3 right, float3 up, float3 back) {
        Dome d{};
        const float th=std::tan(f.camera.fovY*.5f), sx=-f.camera.lensShift.x-f.camera.jitter.x, sy=-f.camera.lensShift.y-f.camera.jitter.y;       // the ray of a pixel: back from the shifted picture
        put(d.right,right,sx); put(d.up,up,sy); put(d.back,back,th*float(f.width)/float(f.height)); d.pole[3]=th;
        return d;
    }
    void space(gfx::Device& dev, const Frame& f, const Air& air, float3 right, float3 up, float3 back, float glow, float disc=60, float cool=0) const {
        face_[0]=glow; face_[1]=disc; face_[2]=cool; auto d=dome(f,right,up,back); d.sun[0]=glow; d.sun[1]=disc; d.sun[2]=cool;      // light of the star's face beside white; 1: a red giant
        dev.setPipeline(spacePipe); dev.setUniforms(0,&d,sizeof d); air.bind(dev,2); dev.setVertexBuffer(screen); dev.draw(3);
    }
    void air(gfx::Device& dev, const Frame& f, const Air& a, float3 right, float3 up, float3 back, bool zeroToOne) const {
        if (!a.airy) return;
        auto d=dome(f,right,up,back);
        // Behind the farthest ground of this planet and before everything that lies beyond its air.
        const double R=f.radius, r=std::max(R+a.block.eye.w,R), t=R+a.top();
        double far=(std::sqrt(std::max(r*r-R*R,0.0))+std::sqrt(t*t-R*R))/f.unit;
        if (far>kPlain) far=kPlain*(1+std::log(far/kPlain));
        const double n=f.camera.zNear, z=f.camera.zFar, ndc=zeroToOne ? z/(z-n)-z*n/((z-n)*far) : (z+n)/(z-n)-2*z*n/((z-n)*far);
        d.sun[3]=float(std::min(ndc,.99998)); std::copy(face_,face_+3,d.sun);
        dev.setPipeline(airPipe); dev.setUniforms(0,&d,sizeof d); a.bind(dev,2); dev.setVertexBuffer(screen); dev.draw(3);
    }
    void ball(gfx::Device& dev, aiverse::render::Renderer3D& r, const Frame& f, const Body& b, const Air& a, const Skin& s) const {
        auto u=uniforms(f,b); u.map[0]=s.map.valid(); u.map[1]=s.gain; u.map[2]=a.airy || b.look==Body::Giant ? .1f : .6f;
        dev.setPipeline(ballPipe); bindSun(r); dev.setUniforms(0,&u,sizeof u); a.bind(dev,2);
        dev.setTexture(0,s.map.valid() ? s.map : white); dev.setTexture(1,s.rings.valid() ? s.rings : white);
        dev.setVertexBuffer(ballVb); dev.setIndexBuffer(ballIb); dev.drawIndexed(ballCount);
    }
    void rings(gfx::Device& dev, aiverse::render::Renderer3D& r, const Frame& f, const Body& b, const Air& a, const Skin& s) const {
        if (!s.rings.valid() || b.rings[1]<=0) return;
        auto u=uniforms(f,b);
        dev.setPipeline(ringPipe); bindSun(r); dev.setUniforms(0,&u,sizeof u); a.bind(dev,2);
        dev.setTexture(0,s.rings); dev.setVertexBuffer(ringVb); dev.setIndexBuffer(ringIb); dev.drawIndexed(ringCount);
    }
};
} // namespace genesis::world
