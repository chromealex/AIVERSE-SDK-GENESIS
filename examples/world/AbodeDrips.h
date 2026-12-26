#pragma once
// Drops that fall from the eaves of a house while the weather of its planet is wet (src/Drip.h says how many, how large and how far apart): out of the edge that the form of the house really has (abode::Rim),
// down to the ground under it, where they break. Only round the eye. Nothing is drawn, and no shader made, before it rains.
#include "AbodeYard.h"
#include "Air.h"
#include "Layer.h"
#include "../../src/Drip.h"
#include <cstring>
#include <string>
#include <utility>

namespace genesis::world {

class AbodeDrips {
public:
    using float4=aiverse::render::float4;
    static constexpr double kReach=42;      // metres to which a drop can be told from its neighbour
    static constexpr int kPlaces=220, kEach=6;      // of one house: places along its edge, drops that fall from one at a time
    struct House { const abode::Rim* rim=nullptr; Vec at, x, y, up; double scale=1, wide=1, seed=0; float lean[3]{}; };      // at: its middle from the eye, m, the axes those of the scene; lean: of the ground under it, as Abodes has it

    /// air(slot): binds the block of the air. mmh, wet: of the weather; seconds: a clock.
    template<class Bind> bool draw(gfx::Device& dev, const Frame& f, const aiverse::render::mat4& clip, const House& h, double gravity, double mmh, double wet, double seconds, bool lean, const Bind& air) {
        if (!h.rim || h.rim->run<=0 || !make(dev)) return false; namespace dr=aiverse::genesis::drip; const auto d=dr::edge({gravity,mmh,wet,.5*h.rim->run*h.scale}); if (!(d.often>.02)) return false;
        const int most=lean ? kPlaces/3 : kPlaces; const double round=6.2832*h.rim->run*h.scale; const int places=std::clamp(int(round/d.apartM),8,most); const double often=std::min(d.often*std::clamp(round/d.apartM/places,1.,4.),24.);      // fewer places than the water has, each of them busier
        struct { float clip[16]; float4 at, x, y, up, how, more, lean, rim[abode::kEaves]; } u; std::memcpy(u.clip,clip.m,sizeof u.clip); u.at=pack(h.at,h.scale); u.x=pack(h.x,h.wide); u.y=pack(h.y,h.seed); u.up=pack(h.up,1/f.unit);
        u.how={float(places),float(often),float(d.dropM*.5),float(gravity*9.80665)}; u.more={float(std::fmod(seconds,512.)),float(1.05*std::tan(f.camera.fovY*.5)/f.height),float(kEach),.02f}; u.lean={h.lean[0],h.lean[1],h.lean[2],float(kReach)}; for (std::size_t i=0;i<std::size_t(abode::kEaves);++i) u.rim[i]={h.rim->out[i],h.rim->up[i],0,0};
        dev.setPipeline(pipe_); air(dev,0); dev.setUniforms(0,&u,sizeof u); dev.draw(std::uint32_t(places*kEach*6)); return true;
    }
    void shutdown(gfx::Device& dev) { if (pipe_.valid()) dev.destroyPipeline(pipe_); if (shader_.valid()) dev.destroyShader(shader_); pipe_={}; shader_={}; tried_=false; }
    const std::string& error() const { return error_; }
private:
    static float4 pack(Vec v, double w) { return {float(v.x),float(v.y),float(v.z),float(w)}; }
    bool make(gfx::Device& dev) {
        if (pipe_.valid()) return true; if (std::exchange(tried_,true)) return false; const std::string v=std::string(kPlaceGlsl)+airGlsl(0)+kVs; gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=kFs; s.textureSlots=3; s.uniformSlots=3; s.label="drops off the eaves"; shader_=dev.createShader(s);
        if (!shader_.valid()) { error_=dev.lastError(); return false; } gfx::PipelineDesc p; p.shader=shader_; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Premultiplied; p.depthTest=true; p.depthWrite=false; p.label=s.label; pipe_=dev.createPipeline(p); if (!pipe_.valid()) error_=dev.lastError(); return pipe_.valid();
    }
    gfx::ShaderHandle shader_; gfx::PipelineHandle pipe_; bool tried_=false; std::string error_;

    // e_how: places, drops a second from each, half a drop, m, the pull, m/s2. e_more: time, half a pixel at a metre, drops of a place, how long the shutter is open.
    static constexpr const char* kVs=R"(
layout(std140) uniform U0 { mat4 e_clip; vec4 e_at,e_x,e_y,e_up,e_how,e_more,e_lean,e_rim[48]; }; out vec3 v_way; out vec4 v_light;
uint hs(uint x){ x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; x^=x>>16; return x; }
float luck(uint i){ return float(hs(i)&0xffffffu)/16777216.; }
void main(){ int id=gl_VertexID/6, k=gl_VertexID%6, each=int(e_more.z), place_=id/each, nth=id%each; vec2 c=vec2(k==1||k==2||k==4?1.:-1.,k==2||k==4||k==5?1.:-1.); uint own=uint(place_)*31u+uint(abs(e_y.w))*977u; float r=luck(own), r2=luck(own+7u);
  float w=(float(place_)+.15+.7*r)/e_how.x*48., i=floor(w), fr=w-i; vec2 A=e_rim[int(i)%48].xy, B=e_rim[(int(i)+1)%48].xy; gl_Position=vec4(2.,2.,2.,1.); v_way=vec3(0.); v_light=vec4(0.); if(A.x<=0.||B.x<=0.||abs(A.y-B.y)>1.2) return;
  vec2 q=mix(A,B,fr); float turn=(w/48.)*6.2831853; vec3 l=vec3(q.x*cos(turn),q.x*sin(turn)*e_x.w,q.y)*e_at.w; float ground=e_lean.z+dot(e_lean.xy,l.xy), h=l.z-ground; if(h<.15) return;
  // Each place has a beat of its own; a drop starts at rest, and the next follows it.
  float down=sqrt(2.*h/e_how.w), last=.09, wants=e_how.y*(.45+1.1*r2), beat=min(wants,(e_more.z-1.)/(down+last)), per=1./beat, s=e_more.x*beat+r*17., n=floor(s)-float(nth), t=(s-n)*per; if(t>down+last) return;
  // More of them than are drawn one by one run into a thread.
  float packed_=clamp(wants/beat,1.,8.); vec3 up=normalize(aEye.xyz), at=e_at.xyz+e_x.xyz*l.x+e_y.xyz*l.y; vec3 sky=airSky(dot(up,aTo.xyz))*.3183, sun=airSunAt(length(aEye.xyz),dot(up,aTo.xyz))*.3183*max(aMist.w,.02); sky=mix(vec3(dot(sky,vec3(.3,.5,.2))),sky,.35);
  if(t<down){ float z=l.z-.5*e_how.w*t*t, v=e_how.w*t, len=max(v*e_more.w,2.*e_how.z)*packed_; vec3 p=at+e_up.xyz*z; float d=length(p), least=d*e_more.y, hw=max(e_how.z,least); vec3 x=normalize(cross(e_up.xyz,p)+1e-6);
    p+=x*c.x*hw+e_up.xyz*(c.y*.5+.5)*max(len,2.*hw); float glow=pow(max(dot(normalize(p),aTo.xyz),0.),6.); v_way=vec3(c,0.); v_light=vec4(sky*(1.35+.6*r2)+sun*(.12+.9*glow),.75*pow(min(e_how.z/hw,1.),.6)*smoothstep(.3,.9,d)*(1.-smoothstep(.6*e_lean.w,e_lean.w,d))); gl_Position=e_clip*vec4(place(p*e_up.w),1.); return; }
  float g=(t-down)/last; vec3 p=at+e_up.xyz*(ground+.004); float d=length(p), s2=(.014+.040*sqrt(g))*(.7+.6*r2)*sqrt(min(h,4.)*.5+.3); vec3 x=normalize(cross(e_up.xyz,p)); p+=x*c.x*s2+e_up.xyz*(c.y*.5+.5)*s2*1.1; v_way=vec3(c,1.); v_light=vec4(sky*1.5+sun*.2,(1.-g)*.55*smoothstep(.3,.8,d)*(1.-smoothstep(9.,18.,d))); gl_Position=e_clip*vec4(place(p*e_up.w),1.); }
)";
    static constexpr const char* kFs=R"(
in vec3 v_way; in vec4 v_light; layout(location=0) out vec4 o;
void main(){ vec2 c=v_way.xy; float a=v_light.a; vec3 L=v_light.rgb; if(v_way.z>.5){ float y=c.y*.5+.5, x=abs(c.x); a*=smoothstep(.30,.0,abs(x-(.45+.45*y)))*(1.-y*y)+smoothstep(.16,0.,y)*(1.-x)*.4; } else { a*=(1.-c.x*c.x)*(1.-c.y*c.y*c.y*c.y); L*=.75+.5*c.x*c.x; } if(a<=.002) discard; o=vec4(rtsEncodeScene(L)*a,a); }
)";
};
} // namespace genesis::world
