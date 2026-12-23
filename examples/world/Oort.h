#pragma once
// The Oort cloud: comets nobody has seen in their places, only worked out from those that come. So the picture is a drawing, and the page says it is
// presumed; true are the distances. The inner cloud leans to the ecliptic, from some two or three thousand au to twenty thousand, the outer one is a ball
// to a hundred thousand; between them, as many comets in a layer as r^-3.5 gives (Dones et al. 2004; Vokrouhlicky et al. 2019, arXiv 1909.10366).
//
//   oort.look(eye from the Sun, scene, unit);  after the sky, in the main pass:  oort.draw(dev, camera, w, h, strength);
//
// A point for a hundred million comets, faint: no swarm. The points come out of their numbers in the shader, nothing is kept in memory; seen only
// from thousands of au away, from inside there would be nothing to see.
#include "Layer.h"
#include "Volume.h"
#include <string>

namespace genesis::world {

class Oort {
public:
    static constexpr double kAu=1.495978707e11, kInner=2500*kAu, kMiddle=2e4*kAu, kOuter=1e5*kAu;
    int points=7000;                            // a phone draws fewer, each a little brighter

    const std::string& error() const { return error_; }
    /// eye: from the Sun, m, axes of space; unit: metres in one of the scene.
    void look(Vec eye, const Vec scene[3], double unit) { for (int i=0;i<3;++i) scene_[i]=scene[i]; eye_=eye; unit_=unit; const double r=planet::length(eye); shown_=soft(4e3*kAu,4e4*kAu,r)*(1-soft(3e6*kAu,3e7*kAu,r)); }
    double shown() const { return shown_; }
    /// Where its name stands: over the thick part, above the Sun as the camera sees it, metres from the eye.
    Vec sign(Vec up) const { return up*(kOuter*.36)-eye_; }
    void draw(gfx::Device& dev, const aiverse::render::Camera& c, int w, int h, float strength) {
        strength*=float(shown_); if (strength<=.004f || broken_) return;
        if (!pipe_.valid() && !init(dev)) { broken_=true; return; }
        struct { float clip[16]; float4 turn[3], eye, more, size; } u{};
        const auto m=c.proj(float(w)/float(h),dev.info().clipDepthZeroToOne)*c.view(); std::copy(m.m,m.m+16,u.clip);
        for (int i=0;i<3;++i) { const Vec e=ecliptic_[i]; u.turn[i]={float(planet::dot(scene_[0],e)),float(planet::dot(scene_[1],e)),float(planet::dot(scene_[2],e)),0}; }
        const double k=1e3*kAu; u.eye=pack(Vec{planet::dot(eye_,ecliptic_[0]),planet::dot(eye_,ecliptic_[1]),planet::dot(eye_,ecliptic_[2])}*(1/k),k/unit_);
        u.more={float(w)/float(h),2.f/float(h)*std::max(1.f,float(h)/1080.f),strength*std::pow(7000.f/float(points),.6f),0}; u.size={float(kInner/k),float(kMiddle/k),float(kOuter/k),0};
        dev.setPipeline(pipe_); dev.setUniforms(0,&u,sizeof u); dev.draw(std::uint32_t(points)*3);
    }
    void shutdown(gfx::Device& dev) { if (pipe_.valid()) dev.destroyPipeline(pipe_); if (shader_.valid()) dev.destroyShader(shader_); *this=Oort{}; }

private:
    static constexpr Vec ecliptic_[3]={{1,0,0},{0,.9174821,.3977772},{0,-.3977772,.9174821}};     // of J2000, in space
    gfx::ShaderHandle shader_; gfx::PipelineHandle pipe_; std::string error_; bool broken_=false;
    Vec eye_, scene_[3]; double unit_=1, shown_=0;

    static double soft(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    bool init(gfx::Device& dev) {
        const std::string v=std::string(kPlaceGlsl)+kVertex; gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=kFragment; s.uniformSlots=1; s.label="Oort cloud"; shader_=dev.createShader(s);
        if (shader_.valid()) { gfx::PipelineDesc p; p.shader=shader_; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Premultiplied; p.depthWrite=false; p.label="Oort cloud"; pipe_=dev.createPipeline(p); }
        if (!pipe_.valid()) error_="Oort cloud: "+dev.lastError(); return pipe_.valid();
    }
    static constexpr const char* kVertex=R"(
layout(std140) uniform U0 { mat4 uClip; vec4 uTurn[3],uEye,uMore,uSize; }; out vec2 vQ; out vec3 vC;
uint mixed(uint h){ h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return h^h>>16; }
float part(uint n,uint k){ return float(mixed(n*4u+k+0x9E3779B9u)>>8)/16777216.; }
float between(float a,float b,float t){ float p=1./sqrt(a), q=1./sqrt(b), v=mix(p,q,t); return 1./(v*v); }
void main(){ uint n=uint(gl_VertexID/3); int k=gl_VertexID%3; bool inner=n%5u<2u; float r=inner?between(uSize.x,uSize.y,part(n,0u)):between(uSize.y*.8,uSize.z,part(n,0u)), a=part(n,1u)*6.2831853, z=part(n,2u)*2.-1.;
  // The nearer to the planets, the flatter: from a third of the sphere to all of it.
  if(inner) z*=mix(.35,1.,smoothstep(uSize.x,uSize.y,r)); vec3 p=vec3(vec2(cos(a),sin(a))*sqrt(max(1.-z*z,0.)),z)*r-uEye.xyz; float d=length(p), light=(.35+.65*part(n,3u))*(inner?.55:1.5)*smoothstep(2.,14.,d)*uMore.z;
  vec4 c=uClip*vec4(place((uTurn[0].xyz*p.x+uTurn[1].xyz*p.y+uTurn[2].xyz*p.z)*uEye.w),1.); if(light<.004) c=vec4(0.,0.,-2.,1.);
  vec2 q=vec2(k==1?3.46:k==2?-3.46:0.,k==0?4.:-2.)*.5; gl_Position=vec4(c.xy+q*1.15*uMore.y*vec2(1./uMore.x,1.)*c.w,c.zw); vQ=q; vC=vec3(.50,.58,.66)*light*.06; }
)";
    static constexpr const char* kFragment="in vec2 vQ; in vec3 vC; layout(location=0) out vec4 o; void main(){ float k=1.-smoothstep(.35,1.,length(vQ)); if(k<=0.) discard; o=vec4(rtsEncodeScene(vC*k),0.); }\n";
};

} // namespace genesis::world
