#pragma once
// Bodies one can fly into (clouds, a giant's depths, smoke) on AIVERSE's public RHI: the part they share. GLSL ES 3.00.
//
//   Program     a full-screen shader with its pipeline
//   Noise       two repeating 3D textures, drawn by the GPU a few slices at a time; layers that want the same size share them
//   VolumePass  a ray march at a part of the resolution, gathered over frames
//
// The caller says what the body is made of, in GLSL. All places are metres from the eye in the body's own axes, so nothing
// trembles on a planet 60 000 km wide; offsets of the noise belong in uniforms worked out in double precision:
//
//   float volumeEnd(vec2 uv, vec3 d)                      distance to what hides the body, 1e30 when nothing does
//   bool  volumeSpan(vec3 d, float end, out vec2 span)    the piece of the ray to walk
//   float volumeStep(vec3 p, float t, float foot, float last)   a step; foot: size of a pixel there, last: extinction met before
//   vec4  volumeMatter(vec3 p, float foot)                albedo and extinction per metre
//   vec3  volumeLight(vec3 p, vec3 d, vec4 m, float foot) radiance scattered towards the eye, before the albedo
//   vec3  volumeGlow(vec3 p, vec4 m)                      radiance of its own
//
// Ready for them: `tex0`, the noise; uFoot, a pixel at one metre; uJit, 0..1, another every frame; volumePhase(c),
// volumeMany(od, c). Their textures start at tex1, their constants are the blocks U1 and U2.
#include "Layer.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace genesis::world {
namespace gfx=aiverse::gfx;
using aiverse::render::float2;
using aiverse::render::float3;
using aiverse::render::float4;

inline float4 pack(Vec v, double w=0) { return {float(v.x),float(v.y),float(v.z),float(w)}; }

inline constexpr const char* kFullScreen=
    "out vec2 vUv; void main(){ vUv=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2)); gl_Position=vec4(vUv*2.-1.,0.,1.); }\n";

/// A full-screen shader. Colours: formats of its outputs.
class Program {
public:
    struct Desc {
        std::string fragment;
        int textures=0, uniforms=1;
        std::vector<gfx::PixelFormat> colors{gfx::PixelFormat::RGBA16F};
        gfx::BlendMode blend=gfx::BlendMode::Opaque;
        bool depthTest=false, depthWrite=false;
        bool behind=false;          // built behind the picture: use() only after ready()
        bool alone=false;           // use(dev,true) lays it over the picture instead of blending
        bool scene=false;           // drawn into the picture alone: ready() builds the engine's twin for linear light, which is what a drawing binds there, and not the one nobody draws
    };
    bool init(gfx::Device& dev, const char* label, Desc d) {
        text_=std::move(d.fragment);
        gfx::ShaderDesc s;
        s.glslVertex=kFullScreen; s.glslFragment=text_.c_str(); s.textureSlots=d.textures; s.uniformSlots=d.uniforms; s.label=label;
        if (d.behind) dev.setDeferredShaderBuild(true);
        shader_=dev.createShader(s); first_=d.colors[0]; built_=d.scene ? gfx::PixelFormat::RGBA16F : first_; waits_=d.behind;
        if (!shader_.valid()) { error_=std::string(label)+": "+dev.lastError(); if (d.behind) dev.setDeferredShaderBuild(false); return false; }
        gfx::PipelineDesc p;
        p.shader=shader_; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.blend=d.blend;
        p.depthTest=d.depthTest; p.depthWrite=d.depthWrite; p.label=label;
        p.colorFormat=d.colors[0]; p.colorAttachmentCount=int(d.colors.size());
        for (std::size_t i=1;i<d.colors.size();++i) p.additionalColorFormats[i-1]=d.colors[i];
        pipeline_=dev.createPipeline(p);
        if (d.alone) { p.blend=gfx::BlendMode::Opaque; alone_=dev.createPipeline(p); }
        if (d.behind) dev.setDeferredShaderBuild(false);
        if (!pipeline_.valid() || (d.alone && !alone_.valid())) error_=std::string(label)+": "+dev.lastError();
        return pipeline_.valid();
    }
    /// One that is built behind the picture: may it be used now. Ask once a frame; broken() when it never will.
    bool ready(gfx::Device& dev) {
        if (!waits_) return valid();
        dev.setDeferredShaderBuild(true); const auto s=dev.warmPipelineColorStatus(pipeline_,built_); dev.setDeferredShaderBuild(false);
        using S=gfx::Device::PipelineColorWarmStatus; if (s==S::Pending) return false;
        waits_=false; if (s==S::Failed) { error_=dev.lastError(); broken_=true; } return !broken_;
    }
    bool broken() const { return broken_; }
    bool waits() const { return waits_; }
    /// Still being built. To give such a program back makes a browser finish it first, and the picture stands still as long: ask before shutdown().
    bool building(gfx::Device& dev) { return waits_ && valid() && !ready(dev) && waits_; }
    void use(gfx::Device& dev, bool alone=false) const { dev.setPipeline(alone && alone_.valid() ? alone_ : pipeline_); }
    /// Builds what a drawing into the picture binds (there it is the engine's twin for linear light), for a phone that has no way to build behind the picture.
    void make(gfx::Device& dev) const { if (!valid()) return; dev.warmPipelineColorStatus(pipeline_,gfx::PixelFormat::RGBA16F); if (first_==gfx::PixelFormat::RGBA16F) { use(dev); dev.draw(0); } }
    void shutdown(gfx::Device& dev) {
        if (pipeline_.valid()) dev.destroyPipeline(pipeline_);
        if (alone_.valid()) dev.destroyPipeline(alone_);
        if (shader_.valid()) dev.destroyShader(shader_);
        pipeline_={}; alone_={}; shader_={};
    }
    bool valid() const { return pipeline_.valid(); }
    gfx::PipelineHandle pipeline() const { return pipeline_; }
    const std::string& error() const { return error_; }
private:
    std::string text_, error_;
    gfx::ShaderHandle shader_;
    gfx::PipelineHandle alone_;
    gfx::PipelineHandle pipeline_;
    gfx::PixelFormat first_=gfx::PixelFormat::RGBA16F, built_=gfx::PixelFormat::RGBA16F; bool waits_=false, broken_=false;
};

/// Opens a pass over textures of its own; `keep`: draws once into something that stays, so it waits for its program.
inline bool openTargets(gfx::Device& dev, std::initializer_list<gfx::TextureHandle> colors, bool clear, bool keep, int mip=0, int slice=0) {
    gfx::RenderTargetPassDesc d;
    for (const auto t:colors) { auto& a=d.colors[std::size_t(d.colorCount++)]; a.texture=t; a.mipLevel=mip; a.arrayLayer=slice; a.clear=clear; }
    d.requireLinkedPrograms=keep;
    return dev.beginRenderTargets(d);
}
inline gfx::TextureHandle target(gfx::Device& dev, int w, int h, gfx::PixelFormat f, bool repeat, const char* label) {
    gfx::TextureDesc d; d.width=w; d.height=h; d.format=f; d.renderTarget=true; d.repeat=repeat; d.label=label;
    return dev.createTexture(d);
}
inline void drop(gfx::Device& dev, gfx::TextureHandle& t) { if (t.valid()) dev.destroyTexture(t); t={}; }

/// Two boxes of noise that repeat. body: R billows (soft noise cut by cells), G cells of middle size, B fine cells, A soft.
/// soft: R cells, G soft noise in three octaves, for patterns seen from space. Every level holds the true mean of the finest.
class Noise {
public:
    bool init(gfx::Device& dev, int side) {
        shutdown(dev); side_=side; Shared*& s=shared()[{&dev,side}]; if (!s) s=new Shared; it_=s; if (it_->users++) return it_->good;
        const auto box=[&](int n, const char* label) {
            gfx::TextureDesc d; d.dimension=gfx::TextureDimension::Texture3D; d.width=d.height=d.depth=n; d.format=gfx::PixelFormat::RGBA8;
            d.mipLevels=levels(n); d.renderTarget=true; d.repeat=true; d.label=label; return dev.createTexture(d); };
        it_->body=box(side_,"volume noise"); it_->soft=box(kSoft,"volume soft noise");
        return it_->good=it_->body.valid() && it_->soft.valid() && it_->draw.init(dev,"volume noise",{kNoise,0,1,{gfx::PixelFormat::RGBA8}});
    }
    /// Draws until `work` units are spent (one unit: a slice of the finest level). True when all of it is there.
    bool step(gfx::Device& dev, int work) {
        if (!it_) return false;
        while (work>0 && it_->at<total()) {
            int slice=it_->at, mip=0; const bool soft=it_->at>=count(side_);
            if (soft) slice-=count(side_);
            const int n=soft ? kSoft : side_;
            while (slice>=(n>>mip)) { slice-=n>>mip; ++mip; }
            if (!openTargets(dev,{soft ? it_->soft : it_->body},false,true,mip,slice)) return false;
            it_->draw.use(dev);
            const float u[4]={float(slice),float(n>>mip),float(1<<mip),soft ? 1.f : 0.f};
            dev.setUniforms(0,u,sizeof(u)); dev.draw(3); dev.endPass();
            ++it_->at; work-=1<<mip;                       // a coarser slice stands for more of the fine ones
        }
        return ready();
    }
    bool ready() const { return it_ && it_->at>=total(); }
    double share() const { return it_ ? double(it_->at)/total() : 0; }
    gfx::TextureHandle body() const { return it_ ? it_->body : gfx::TextureHandle{}; }
    gfx::TextureHandle soft() const { return it_ ? it_->soft : gfx::TextureHandle{}; }
    std::string error() const { return it_ ? std::string(it_->draw.error()) : std::string(); }
    /// The last of those who share them takes the textures away.
    void shutdown(gfx::Device& dev) {
        if (!it_) return; Shared* s=std::exchange(it_,nullptr); if (--s->users) return;
        drop(dev,s->body); drop(dev,s->soft); s->draw.shutdown(dev); shared().erase({&dev,side_}); delete s;
    }
private:
    struct Shared { gfx::TextureHandle body, soft; Program draw; int at=0, users=0; bool good=false; };
    static std::map<std::pair<gfx::Device*,int>,Shared*>& shared() { static std::map<std::pair<gfx::Device*,int>,Shared*> all; return all; }
    static constexpr int kSoft=64;
    static int levels(int n) { int l=0; while (n>=8) { ++l; n>>=1; } return l; }      // down to 8 points
    static int count(int n) { int s=0; for (int l=0;l<levels(n);++l) s+=n>>l; return s; }
    int total() const { return count(side_)+count(kSoft); }
    int side_=128;
    Shared* it_=nullptr;
    static constexpr const char* kNoise=R"(
layout(std140) uniform U0 { vec4 uAt; };   // slice, side of the level, finest points in one of its points, which box
in vec2 vUv; layout(location=0) out vec4 o;
uint hs(ivec3 p,uint s){ uvec3 q=uvec3(p); uint h=s*0x9E3779B1u; h=(h^q.x)*0x85EBCA77u; h^=h>>15; h=(h^q.y)*0xC2B2AE3Du; h^=h>>13; h=(h^q.z)*0x27D4EB2Fu; h^=h>>16; return h*0x165667B1u^(h>>11); }
vec3 h3(uint h){ return vec3(h&1023u,(h>>10)&1023u,(h>>20)&1023u)/1023.; }
float cells(vec3 p,int n,uint s){ p*=float(n); ivec3 b=ivec3(floor(p)); vec3 f=fract(p); float m=9.; for(int z=-1;z<2;z++) for(int y=-1;y<2;y++) for(int x=-1;x<2;x++){ ivec3 c=ivec3(x,y,z); vec3 q=vec3(c)+h3(hs((b+c+n)%n,s))-f; m=min(m,dot(q,q)); } return 1.-min(sqrt(m),1.); }
float soft(vec3 p,int n,uint s){ p*=float(n); ivec3 b=ivec3(floor(p)); vec3 f=fract(p), u=f*f*f*(f*(f*6.-15.)+10.); float v=0.; for(int i=0;i<8;i++){ ivec3 c=ivec3(i&1,i>>1&1,i>>2); vec3 w=mix(1.-u,u,vec3(c)); v+=w.x*w.y*w.z*dot(h3(hs((b+c)%n,s))*2.-1.,f-vec3(c)); } return v; }
float value(vec3 p,int n,uint s){ p*=float(n); ivec3 b=ivec3(floor(p)); vec3 f=fract(p), u=f*f*(3.-2.*f); float v=0.; for(int i=0;i<8;i++){ ivec3 c=ivec3(i&1,i>>1&1,i>>2); vec3 w=mix(1.-u,u,vec3(c)); v+=w.x*w.y*w.z*h3(hs((b+c)%n,s)).x; } return v; }
vec4 body(vec3 p){ float w4=cells(p,4,1u), w8=cells(p,8,2u), w16=cells(p,16,3u), w32=cells(p,32,4u);
  float a=soft(p,4,5u)*.55+soft(p,8,6u)*.28+soft(p,16,7u)*.14+soft(p,32,8u)*.07; float big=w4*.6+w8*.27+w16*.13, mid=w8*.6+w16*.27+w32*.13, fine=w16*.62+w32*.38;
  return clamp(vec4((a*1.1+.5)*.45+big*.80-.12,mid*1.25-.12,fine*1.25-.12,a*1.5+.5),0.,1.); }
vec4 wide(vec3 p){ float c=(cells(p,4,11u)*.55+cells(p,9,12u)*.3+cells(p,19,13u)*.15-.12)*1.45, s=.5+(value(p,8,14u)*.56+value(p,16,15u)*.29+value(p,32,16u)*.15-.5)*1.7; return clamp(vec4(c,s,0.,1.),0.,1.); }
void main(){ int k=int(uAt.z+.5); vec3 a=vec3(floor(gl_FragCoord.xy),uAt.x); vec4 s=vec4(0.);
  for(int z=0;z<k;z++) for(int y=0;y<k;y++) for(int x=0;x<k;x++){ vec3 p=(a+(vec3(x,y,z)+.5)/float(k))/uAt.y; s+=uAt.w>0.?wide(p):body(p); }
  o=s/float(k*k*k); }
)";
};

/// How the camera of a frame looks, in the body's axes and metres.
struct Lens {
    Vec x, y, z;                // z points back
    float wide[4]{};            // half width and height of the view at one metre, shift of its middle
    float clip[4]{};            // depth to distance along the view (k=x/(1-depth+y), either clip space), kPlain, metres in a scene unit
    static Lens of(const Frame& f) {
        const auto v=f.camera.view();
        const auto p=f.camera.proj(float(f.width)/float(f.height),false);
        const auto axis=[&](int row) { return f.turn[0]*double(v.at(row,0))+f.turn[1]*double(v.at(row,1))+f.turn[2]*double(v.at(row,2)); };
        Lens l; l.x=axis(0); l.y=axis(1); l.z=axis(2);
        l.wide[0]=1/p.at(0,0); l.wide[1]=1/p.at(1,1); l.wide[2]=-p.at(0,2); l.wide[3]=-p.at(1,2);
        const double n=f.camera.zNear, r=f.camera.zFar;             // 1-depth keeps its digits near the far end
        l.clip[0]=float(n*r/(r-n)); l.clip[1]=float(n/(r-n)); l.clip[2]=kPlain; l.clip[3]=float(f.unit);
        return l;
    }
};
inline constexpr const char* kLensGlsl=R"(
vec3 lensRay(vec2 uv){ vec2 s=(uv*2.-1.-uLens.zw)*uLens.xy; return normalize(uX.xyz*s.x+uY.xyz*s.y-uZ.xyz); }
float lensAlong(vec3 d){ return max(-dot(d,uZ.xyz),1e-4); }
// Metres to what the depth of the scene shows along a ray, and back.
float lensFar(float back,float along){ return back<=0.?1e30:unplace(uClip.x/(back+uClip.y)/along)*uClip.w; }
float lensDepth(float t,float along){ float s=length(place(vec3(0.,0.,t/uClip.w))); return clamp(1.-(uClip.x/max(s*along,1e-6)-uClip.y),0.,.9999999); }
)";

/// The march and what it gathered. Afterwards color() holds light and transmittance; far() the distance to the body
/// (first two numbers, see farGet) and to what is behind it.
class VolumePass {
public:
    /// behind: the programs are built behind the picture; draw() only after ready().
    /// turns: a frame marches one point of so many (1, 2 or 4) and the others keep what they gathered; how far each looks is worked out for all of them.
    /// moving: what hides the body moves by itself, as a giant wave under clouds: the past is let go where a point looks farther or less far than it did.
    bool init(gfx::Device& dev, const std::string& hooks, int textures, bool behind=false, int turns=1, bool moving=false) {
        textures_=textures; moving_=moving; const std::string moves=moving ? "#define MOVES tex"+std::to_string(turns>1 ? 4 : 3)+"\nuniform sampler2D MOVES;\n" : std::string(); const int more=moving ? 1 : 0; turns_=turns>2 ? 4 : std::max(turns,1);
        const std::string lattice=turns_>1 ? "#define TURNS "+std::to_string(turns_)+"\n"+kLattice : std::string();
        const auto of=[&](Program::Desc d) { d.behind=behind; return d; };
        made_=std::make_shared<Programs>(); return made_->march.init(dev,"volume march",of({std::string(kPlaceGlsl)+kView+lattice+kLensGlsl+kShared+hooks+kMarch,1+textures,3,{gfx::PixelFormat::RGBA16F,gfx::PixelFormat::RGBA16F}})) &&
               (turns_<2 || made_->ends.init(dev,"volume ends",of({std::string(kPlaceGlsl)+kView+kLensGlsl+kShared+hooks+kEnds,1+textures,3,{gfx::PixelFormat::RGBA16F}}))) &&
               made_->gather.init(dev,"volume gather",turns_<2 ? of({std::string(kPlaceGlsl)+kView+kLensGlsl+kShared+moves+kLets+kGather,3+more,2,{gfx::PixelFormat::RGBA16F}}) :
                   of({std::string(kPlaceGlsl)+kView+lattice+kLensGlsl+kShared+moves+kLets+kGatherTurns,4+more,2,{gfx::PixelFormat::RGBA16F,gfx::PixelFormat::RGBA16F}}));
    }
    /// The same matter as in another pass, with another picture: its programs serve both, so they are built and draw for the first time only once.
    void like(const VolumePass& other) { made_=other.made_; textures_=other.textures_; moving_=other.moving_; turns_=other.turns_; }
    bool ready(gfx::Device& dev) { const bool a=made_->march.ready(dev), b=made_->gather.ready(dev), c=turns_<2 || made_->ends.ready(dev); return a && b && c; }
    bool broken() const { return made_->march.broken() || made_->gather.broken() || made_->ends.broken(); }
    void make(gfx::Device& dev) const { made_->march.make(dev); }      // the long one of the two
    struct Shot {
        Lens lens; Vec move;            // metres the eye went since the last frame, body axes
        int width=1, height=1;          // of the march
        int steps=64;
        float soft=1;                   // how much the neighbours of a pixel smooth it
        bool reset=false;               // forget what was gathered
        int strips=1;                   // the march is spread over so many frames, so that no command holds a weak card for long
        float most=.92f;                // share of the past that is kept at most: less while the light flickers
    };
    static inline double part=1;        // of the height a caller asks for: small where a picture is drawn only to make its things ready; World sets it for each picture
    /// False: a march is half way, the caller keeps its shot and its block as they are until it is whole.
    bool begins() const { return row_==0; }
    /// Its first line alone, seen by nobody: the first drawing of so long a program holds the page for seconds, however short it is.
    template<class Bind> void warm(gfx::Device& dev, const Noise& noise, Shot s, Bind&& bind) { s.strips=std::max(2,s.height); s.reset=true; draw(dev,noise,s,bind); row_=0; whole_=false; calm_=0; }
    /// The view the picture of color() was marched in: behind the present one when the march takes several frames.
    struct View { float lens[4]; float4 x, y, z; float clip[4]; float4 more; };        // more: uFoot, uJit, steps, soft
    const View& shown() const { return past_; }
    /// bind() sets the caller's textures from slot 1 and the block U1.
    template<class Bind> bool draw(gfx::Device& dev, const Noise& noise, const Shot& asked, Bind&& bind) {
        Shot s=asked; if (part<1 && s.strips<2) { s.width=std::max(2,int(s.width*part)); s.height=std::max(2,int(s.height*part)); }
        if (!noise.ready() || !room(dev,s.width,s.height)) return false;
        const bool parts=s.strips>1; if (s.reset && row_==0) { calm_=0; if (parts) whole_=false; }
        View v; fill(v,s); if (moving_ && row_==0) std::swap(turns_>1 ? away_ : far_,past_far_);
        const int old=1+int(frame_&1), out=2-int(frame_&1);
        if (!openTargets(dev,{color_[0],far_},!parts,parts)) return false;
        const int rows=parts ? (s.height+s.strips-1)/s.strips : 0; if (parts) dev.setScissor({0,row_,s.width,std::min(rows,s.height-row_)});
        made_->march.use(dev); dev.setTexture(0,noise.body()); bind(); dev.setUniforms(0,&v,sizeof(v)); dev.draw(3); if (parts) dev.setScissor({}); dev.endPass();
        if (parts) { row_+=rows; if (row_<s.height) return whole_; row_=0; whole_=true; }
        if (turns_>1) {
            if (!openTargets(dev,{end_},false,false)) return false;
            made_->ends.use(dev); dev.setTexture(0,noise.body()); bind(); dev.setUniforms(0,&v,sizeof(v)); dev.draw(3); dev.endPass();
        }
        if (!(turns_>1 ? openTargets(dev,{color_[std::size_t(out)],away_},false,false) : openTargets(dev,{color_[std::size_t(out)]},false,false))) return false;
        made_->gather.use(dev); dev.setTexture(0,color_[0]); dev.setTexture(1,far_); dev.setTexture(2,color_[std::size_t(old)]); if (turns_>1) dev.setTexture(3,end_); if (moving_) dev.setTexture(turns_>1 ? 4 : 3,past_far_);
        Past p{past_,{float(s.move.x),float(s.move.y),float(s.move.z),calm_ ? std::min(1-1/float(calm_+1),s.most) : 0}};
        dev.setUniforms(0,&v,sizeof(v)); dev.setUniforms(1,&p,sizeof(p)); dev.draw(3); dev.endPass();
        past_=v; ++calm_; ++frame_; now_=out;
        return true;
    }
    gfx::TextureHandle color() const { return color_[std::size_t(now_)]; }
    gfx::TextureHandle far() const { return turns_>1 ? away_ : far_; }
    int turns() const { return turns_; }
    const std::string& error() const { return !made_->march.valid() ? made_->march.error() : turns_>1 && !made_->ends.valid() ? made_->ends.error() : made_->gather.error(); }
    void shutdown(gfx::Device& dev) { free(dev); if (made_.use_count()==1) { made_->march.shutdown(dev); made_->gather.shutdown(dev); made_->ends.shutdown(dev); } made_=std::make_shared<Programs>(); }      // the last of those who share them gives them back

    /// For the shader that puts the body into the picture: volumeAt(color, far, uv, end, t).
    static constexpr const char* kAtGlsl=R"(
float farGet(vec2 q){ return q.x<-900.?-1.:exp2(q.x+q.y); }
// A thick cloud in front of an edge hides it: there the edge must not show in how the cloud is smoothed.
float volumeHides(float T,float t,float end){ return t>0.?(1.-T)*(1.-T)*(1.-smoothstep(.85,.97,t/max(end,1e-3))):0.; }
// Light and transmittance at a full pixel; end: how far that pixel looks. Neighbours that look past an edge do not count.
vec4 volumeAt(sampler2D color,sampler2D far,vec2 uv,float end,out float t){ vec2 z=vec2(textureSize(color,0)), q=uv*z-.5, b=floor(q); q-=b; vec4 s=vec4(0.); float w=0., wt=0.; t=-1.; end=min(end,1e30);
  for(int k=0;k<4;k++){ ivec2 e=ivec2(k&1,k>>1), i=clamp(ivec2(b)+e,ivec2(0),ivec2(z)-1); vec2 m=mix(1.-q,q,vec2(e)); vec4 g=texelFetch(far,i,0); vec2 f=vec2(farGet(g.xy),farGet(g.zw)); float same=exp(-min(abs(log2(max(f.y,1e-3)/max(end,1e-3)))*6.,16.)), a=m.x*m.y*mix(same,1.,volumeHides(g.a,f.x,min(f.y,end)))+1e-7*m.x*m.y+1e-12; s+=texelFetch(color,i,0)*a; w+=a; if(f.x>0.){ t=wt>0.?mix(t,f.x,a/(wt+a)):f.x; wt+=a; } }
  if(w<.02){ s=vec4(0.); w=0.; wt=0.; t=-1.;       // beside an edge none of the four looks as far as this pixel: one farther off does
    for(int y=-2;y<4;y++) for(int x=-2;x<4;x++){ ivec2 e=ivec2(x,y), i=clamp(ivec2(b)+e,ivec2(0),ivec2(z)-1); vec2 r=vec2(e)-q; vec4 g=texelFetch(far,i,0); vec2 f=vec2(farGet(g.xy),farGet(g.zw)); float a=exp(-min(abs(log2(max(f.y,1e-3)/max(end,1e-3)))*6.,16.)-.7*dot(r,r))+1e-12; s+=texelFetch(color,i,0)*a; w+=a; if(f.x>0.){ t=wt>0.?mix(t,f.x,a/(wt+a)):f.x; wt+=a; } } }
  if(t<=0.&&s.a<w) for(int y=-2;y<3;y++) for(int x=-2;x<3;x++) t=max(t,farGet(texelFetch(far,clamp(ivec2(b)+ivec2(x,y),ivec2(0),ivec2(z)-1),0).xy));   // the gathering has spread it a little
  return s/w; }
)";
private:
    struct Past { View view; float4 move; };                                           // move.w: share of the past that is kept
    void fill(View& v, const Shot& s) const {
        std::copy(s.lens.wide,s.lens.wide+4,v.lens); std::copy(s.lens.clip,s.lens.clip+4,v.clip);
        v.x=pack(s.lens.x); v.y=pack(s.lens.y); v.z=pack(s.lens.z);
        const double j=double(frame_)*.61803399;
        v.more={2*s.lens.wide[1]/float(s.height),float(j-std::floor(j)),float(s.steps),s.soft};
        v.x.w=float(frame_%std::uint64_t(turns_)); v.y.w=float(s.width); v.z.w=float(s.height);
    }
    bool room(gfx::Device& dev, int w, int h) {
        if (w==w_ && h==h_) return true;
        free(dev); w_=w; h_=h;
        const int mw=turns_>1 ? (w+1)/2 : w, mh=turns_>2 ? (h+1)/2 : h;
        for (auto& t:color_) t=target(dev,&t==&color_[0] ? mw : w,&t==&color_[0] ? mh : h,gfx::PixelFormat::RGBA16F,false,"volume light");
        gfx::TextureDesc d; d.width=mw; d.height=mh; d.format=gfx::PixelFormat::RGBA16F; d.filter=gfx::Filter::Nearest; d.renderTarget=true; d.label="volume distance";
        far_=dev.createTexture(d);
        if (moving_) { auto e=d; if (turns_>1) { e.width=w; e.height=h; } past_far_=dev.createTexture(e); if (!past_far_.valid()) return false; }
        if (turns_>1) { d.width=w; d.height=h; end_=dev.createTexture(d); away_=dev.createTexture(d); if (!end_.valid() || !away_.valid()) return false; }
        return color_[0].valid() && color_[1].valid() && color_[2].valid() && far_.valid();
    }
    void free(gfx::Device& dev) { for (auto& t:color_) drop(dev,t); drop(dev,far_); drop(dev,end_); drop(dev,away_); drop(dev,past_far_); w_=h_=0; calm_=row_=0; whole_=false; }

    int row_=0; bool whole_=false;                 // of a march in parts
    bool moving_=false;                            // see init(); past_far_: far() of the frame before
    int textures_=0, w_=0, h_=0, now_=1, calm_=0, turns_=1;
    std::uint64_t frame_=0;
    std::array<gfx::TextureHandle,3> color_;       // this frame's march; two that take turns to gather
    gfx::TextureHandle far_, end_, away_, past_far_;          // of the march; how far every point looks; both together for all points, when they are marched by turns
    View past_{};
    struct Programs { Program march, gather, ends; }; std::shared_ptr<Programs> made_=std::make_shared<Programs>();      // several passes may share them: like()

    static constexpr const char* kView=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uMore; };
#define uFoot uMore.x
#define uJit uMore.y
in vec2 vUv;
)";
    // Which point of the whole picture a point of the march stands for in this frame (uX.w), and back. Two turns: like the fields of a chessboard.
    static constexpr const char* kLattice=R"(
#if TURNS==2
ivec2 turnFrom(ivec2 p){ return ivec2(2*p.x+((p.y+int(uX.w))&1),p.y); }
bool turnOf(ivec2 j,out ivec2 p){ p=ivec2(j.x>>1,j.y); return ((j.x+j.y+int(uX.w))&1)==0; }
#else
ivec2 turnFrom(ivec2 p){ int k=int(uX.w); return 2*p+ivec2(k==1||k==2,k==1||k==3); }
bool turnOf(ivec2 j,out ivec2 p){ p=j>>1; return j==turnFrom(p); }
#endif
)";
public:
    /// Distances in two half floats and the way light goes through a cloud: volumeMany(depth, cosine).
    static constexpr const char* kShared=R"(
// A distance in two half floats: whole and broken part of its logarithm. Below 0: nothing there.
vec2 farPut(float t){ if(t<=0.) return vec2(-1000.,0.); float l=log2(clamp(t,1e-3,1e30)); return vec2(floor(l),fract(l)); }
float farGet(vec2 q){ return q.x<-900.?-1.:exp2(q.x+q.y); }
// Nine shares of a step in every three by three pixels, whichever they are: the mean of the gathering leaves nothing of the pattern.
// Gradient noise drew slanting threads on thin clouds seen from below, where a step is as long as the cloud.
float volumeGrain(){
#ifdef TURNS
  ivec2 p=turnFrom(ivec2(gl_FragCoord.xy))%3;
#else
  ivec2 p=ivec2(gl_FragCoord.xy)%3;
#endif
  return (float(3*((p.x+p.y)%3)+(p.x+2*p.y)%3)+.5)/9.; }
// Two lobes: the bright rim towards the star and the soft glow away from it.
float volumePhase(float c){ const float g=.80, h=-.22; float a=1.+g*g-2.*g*c, b=1.+h*h-2.*h*c; return .0795775*((1.-g*g)/(a*sqrt(a))*.62+(1.-h*h)/(b*sqrt(b))*.38); }
// Light that has scattered many times forgets its direction and goes deeper (after Wrenninge 2013); what is left
// under a thick layer falls as in diffusion, not as an exponent.
float volumeMany(float od,float c){ return exp(-od)*volumePhase(c)*1.5+exp(-od*.32)*(.085+.35*volumePhase(c*.5))+.062/(1.+.075*od); }
)";
private:
    static constexpr const char* kMarch=R"(
layout(location=0) out vec4 o; layout(location=1) out vec4 oF;
void main(){
#ifdef TURNS
  vec2 uv=(vec2(turnFrom(ivec2(gl_FragCoord.xy)))+.5)/vec2(uY.w,uZ.w);
#else
  vec2 uv=vUv;
#endif
  vec3 d=lensRay(uv); float end=volumeEnd(uv,d), steps=uMore.z; vec2 s; o=vec4(0.,0.,0.,1.); oF=vec4(farPut(-1.),farPut(end)); if(!volumeSpan(d,end,s)||s.y<=s.x) return;
  float jit=fract(volumeGrain()+uJit), t=s.x, T=1., wt=0., w=0., last=0., was=0., walk=0., owed=1.; vec3 S=vec3(0.), L=vec3(0.); bool first=true;
  for(float i=0.;i<steps;i++){ float foot=max(t*uFoot,1e-3), h=volumeStep(d*t,t,foot,t<walk?max(last,2e-8):last), far=max(t,(s.y-s.x)*.004); h=max(h,min(far*(pow(max(s.y/far,1.),1./(steps-i))-1.),(s.y-t)*.5)*(.5+fract(jit+i*.61803399))); h=min(h,(s.y-s.x)*.14); if(first){ t+=h*jit; first=false; } if(t>=s.y) break;
    vec3 p=d*t; vec4 m=volumeMatter(p,foot);
    if(m.a>0.){ if(last<=0.&&was>0.){ float f=volumeStep(p,t,foot,m.a); if(was>f*1.6){ walk=t; t-=min(was,f*9.)-f*jit; was=0.; last=1e-9; continue; } }   // met it in a long stride: go back, not further than nine steps, and walk up to this place
      float dt=min(h,s.y-t+h*.5), a=1.-exp(-m.a*dt); owed+=T*a; if(owed>.035){ L=volumeLight(p,d,m,foot); owed=0.; } S+=T*a*(L*m.rgb+volumeGlow(p,m));   // light is worked out anew only when it has been spent
      wt+=T*a*t; w+=T*a; T*=1.-a; if(T<.02){ S/=1.-T; T=0.; break; } }
    last=m.a>0.?m.a:t<walk?1e-9:0.; was=h; t+=h; }
  if(any(isnan(S))||any(isinf(S))) return; o=vec4(S,T); if(w>0.) oF.xy=farPut(wt/w); }
)";
    static constexpr const char* kEnds=R"(
layout(location=0) out vec4 o; void main(){ o=vec4(farPut(volumeEnd(vUv,lensRay(vUv))),0.,0.); }
)";
    // Share of the past that still holds: a cloud in the way hides what has changed behind it. low, high: how far the points around look now; t, T: the cloud here; u: where the past is.
    static constexpr const char* kLets=R"(
#ifdef MOVES
float lets(vec2 u,float low,float high,float t,float T){ ivec2 z=textureSize(MOVES,0); float e=farGet(texelFetch(MOVES,clamp(ivec2(u*vec2(z)),ivec2(0),z-1),0).zw), off=max(log2(max(low,1e-3)/max(e,1e-3)),log2(max(e,1e-3)/max(high,1e-3))); if(t>0.&&t<min(e,low)*.97&&T<.04) return 1.; return 1.-smoothstep(.01,.05,off); }
#endif
)";
    // The same as kGather below where only some of the points were marched in this frame: the others take the mean of those beside them, and their past.
    static constexpr const char* kGatherTurns=R"(
layout(std140) uniform U1 { vec4 oLens,oX,oY,oZ,oClip,oMore,uMove; };
uniform sampler2D tex0,tex1,tex2,tex3; layout(location=0) out vec4 o; layout(location=1) out vec4 oF;
float hides(float T,float t,float end){ return t>0.?(1.-T)*(1.-T)*(1.-smoothstep(.85,.97,t/max(end,1e-3))):0.; }   // see volumeHides
void main(){ ivec2 i=ivec2(gl_FragCoord.xy), z=textureSize(tex2,0)-1; vec2 far=texelFetch(tex3,i,0).xy; float e=farGet(far), n=0., N=0., tn=0., t=0.; vec4 a=vec4(0.), b=vec4(0.), m=vec4(0.);      // five by five: with four or five points beside it the past was cut unevenly, and soft edges got dots in a quick turn
  for(int y=-2;y<3;y++) for(int x=-2;x<3;x++){ ivec2 p; if(!turnOf(clamp(i+ivec2(x,y),ivec2(0),z),p)) continue; vec4 q=texelFetch(tex0,p,0), r=texelFetch(tex1,p,0); float w=farGet(r.zw), f=farGet(r.xy), d=float(x*x+y*y), k=(d<1.?1.:uMore.w*exp(-.6*d))*(abs(log2(max(w,1e-3)/max(e,1e-3)))<.1?1.:hides(q.a,f,min(w,e)));
    a+=q; b+=q*q; N+=1.; m+=q*k; n+=k; if(f>0.){ k+=1e-4; t+=log2(f)*k; tn+=k; } }
  a/=max(N,1.); bool alone=n<1e-3; vec4 c=alone?a:m/n; t=tn>0.?exp2(t/tn):-1.; o=c; oF=vec4(farPut(t),far); if(uMove.w<=0.) return; vec4 v=sqrt(max(b/max(N,1.)-a*a,0.))*1.5+.004; if(t<=0.) t=min(e,1e12);
  vec3 p=lensRay(vUv)*min(t,1e12)+uMove.xyz; float k=-dot(p,oZ.xyz); if(k<=0.) return; vec2 u=(vec2(dot(p,oX.xyz),dot(p,oY.xyz))/k/oLens.xy+oLens.zw)*.5+.5; if(any(lessThan(u,vec2(0.)))||any(greaterThan(u,vec2(1.)))) return;
  vec4 past=texture(tex2,u); float calm=1.-smoothstep(.3,2.,length((u-vUv)*vec2(z+1))); float keep=uMove.w;
#ifdef MOVES
  float lo=e, hi=e; for(int y=-1;y<2;y++) for(int x=-1;x<2;x++){ float q=farGet(texelFetch(tex3,clamp(i+ivec2(x,y),ivec2(0),z),0).xy); lo=min(lo,q); hi=max(hi,q); } lo=lets(u,lo,hi,t,c.a); keep=alone?max(lo,.5):keep*lo;
#else
  if(alone) keep=1.;
#endif
  o=mix(c,mix(clamp(past,a-v,a+v),past,calm),keep); }
)";
    // Frames are gathered where the body was seen before; what the neighbours do not confirm is let go.
    static constexpr const char* kGather=R"(
layout(std140) uniform U1 { vec4 oLens,oX,oY,oZ,oClip,oMore,uMove; };
uniform sampler2D tex0,tex1,tex2; layout(location=0) out vec4 o;
float hides(float T,float t,float end){ return t>0.?(1.-T)*(1.-T)*(1.-smoothstep(.85,.97,t/max(end,1e-3))):0.; }   // see volumeHides
void main(){ ivec2 i=ivec2(gl_FragCoord.xy), z=textureSize(tex0,0)-1; vec4 c=texelFetch(tex0,i,0), g=texelFetch(tex1,i,0), a=vec4(0.), b=vec4(0.), m=vec4(0.); float n=0., t=farGet(g.xy), e=farGet(g.zw), soft=uMore.w;
  for(int y=-1;y<2;y++) for(int x=-1;x<2;x++){ ivec2 j=clamp(i+ivec2(x,y),ivec2(0),z); vec4 q=texelFetch(tex0,j,0), r=texelFetch(tex1,j,0); a+=q; b+=q*q; if(t<=0.) t=farGet(r.xy); if(soft>0.){ float w=farGet(r.zw), k=(x==0&&y==0?1.:soft)*(abs(log2(max(w,1e-3)/max(e,1e-3)))<.1?1.:hides(q.a,farGet(r.xy),min(w,e))); m+=q*k; n+=k; } }
  if(n>0.) c=m/n;   // the grain of the uneven steps evens out over three by three pixels that look equally far
  o=c; if(uMove.w<=0.) return; a/=9.; vec4 v=sqrt(max(b/9.-a*a,0.))*1.5+.004; if(t<=0.) t=min(e,1e12);
  vec3 p=lensRay(vUv)*min(t,1e12)+uMove.xyz; float k=-dot(p,oZ.xyz); if(k<=0.) return; vec2 u=(vec2(dot(p,oX.xyz),dot(p,oY.xyz))/k/oLens.xy+oLens.zw)*.5+.5; if(any(lessThan(u,vec2(0.)))||any(greaterThan(u,vec2(1.)))) return;
  // A thin edge is met by few of the rays of one frame. While the picture stands the past is believed whole, else such an edge is cut off in squares.
  vec4 past=texture(tex2,u); float calm=1.-smoothstep(.3,2.,length((u-vUv)*vec2(z+1))); float keep=uMove.w;
#ifdef MOVES
  float lo=e, hi=e; for(int y=-1;y<2;y++) for(int x=-1;x<2;x++){ float q=farGet(texelFetch(tex1,clamp(i+ivec2(x,y),ivec2(0),z),0).zw); lo=min(lo,q); hi=max(hi,q); } keep*=lets(u,lo,hi,t,c.a);
#endif
  o=mix(c,mix(clamp(past,a-v,a+v),past,calm),keep); }
)";
};

} // namespace genesis::world
