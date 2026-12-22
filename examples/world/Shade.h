#pragma once
// Live shadows of the sun for everything the world viewer draws with shaders of its own: nested maps in one sheet, each some four times
// wider than the last. The finest has a texel of about a pixel at the place looked at, the widest reaches as far as shadows are to be seen.
// Low over the ground of a computer the engine's virtual shadow maps take over: a texel as fine as the pixel everywhere in sight, drawn once and
// kept until something in it changes. The nested maps then hold only what stands beyond them and the engine's models.
// The engine's one map stays for its own models: they come over from it, and it gets the ground and the layers when a model stands near.
#include "Layer.h"
#include "Volume.h"
#include "engine/render/SunVirtualShadows.h"
#include <cstring>
#include <memory>

namespace genesis::world {

/// sunShade(place in the scene, normal): 1 in the sun. Needs AIVERSE_GLSL_FRAME and airGlsl() before it, takes tex0; bindSun() sets both.
/// Without the nested maps it reads the engine's one.
inline constexpr int kSunAtlas=13, kSunTable=14, kSunPages=6, kSunTextures=15, kSunUniforms=7;     // slots of the virtual maps and the slots a shader with kShadowGlsl needs in all
inline const std::string kShadowGlsl=aiverse::render::SunVirtualShadows::glsl(kSunAtlas,kSunTable,kSunPages)+R"(
uniform highp sampler2D tex0;
float sunCompare(vec2 p,float d,ivec2 lo,ivec2 hi) {
    vec2 f=fract(p); ivec2 a=ivec2(floor(p));
    vec4 s;
    for(int i=0;i<4;++i)s[i]=step(d,texelFetch(tex0,clamp(a+ivec2(i&1,i>>1),lo,hi),0).r);
    return mix(mix(s.x,s.y,f.x),mix(s.z,s.w,f.x),f.y);
}
float sunShade(vec3 p,vec3 n) {
    if(u_quality.y<0.5)return 1.0;
    // u_sunFar.z: 1 when the nested maps hold the engine's models beside the virtual ones; .w: the first nested map that holds everything.
    float kept=sunVirtualShadow(p,n,-1.0); if(kept>=0.0&&u_sunFar.z<0.5)return kept;
    float k=0.5+2.0*(1.0-clamp(dot(n,aTo.xyz),0.0,1.0)),sum=0.0,left=1.0;
    int c=int(u_sunFar.x+0.5); ivec2 side=textureSize(tex0,0); if(c>0)side/=2;
    for(int i=c>0&&u_sunFar.z<0.5?int(u_sunFar.w+0.5):0;i<max(c,1);++i) {
        vec4 l=c>0?u_sunFarViewProj[i]:vec4(0.0,0.0,1.0,0.0);
        vec4 q=u_lightViewProj*vec4(p+n*k*(c>0?u_sunFar.y/l.z:u_quality.w),1.0);
        vec2 at=(q.xy-l.xy)*l.z; float e=max(abs(at.x),abs(at.y)),d=q.z*u_shadow.y+u_shadow.z;
        if(e>=0.97)continue;
        float w=left*(1.0-smoothstep(0.84,0.96,e)),lit=1.0;
        if(d<1.0) {
            if(u_shadow.x>0.5)at.y=-at.y;
            ivec2 lo=c>0?ivec2(i&1,i>>1)*side:ivec2(0); vec2 m=vec2(lo)+(at*0.5+0.5)*vec2(side)-0.5;
            lit=0.0; for(int j=0;j<4;++j)lit+=0.25*sunCompare(m+(vec2(float(j&1),float(j>>1))-0.5)*1.5,d,lo,lo+side-1);
        }
        sum+=w*lit; left-=w; if(left<0.01)break;
    }
    sum+=left; return kept>=0.0?min(kept,sum):sum;
}
)";

class SunShade {
public:
    using mat4=aiverse::render::mat4; using float3=aiverse::render::float3; using float4=aiverse::render::float4; using Renderer=aiverse::render::Renderer3D;
    static constexpr int kLevels=4;
    explicit SunShade(Renderer& r) : renderer_(r) { all().push_back(this); }
    ~SunShade() { std::erase(all(),this); }
    SunShade(const SunShade&)=delete; SunShade& operator=(const SunShade&)=delete;
    static SunShade* of(const Renderer& r) { for (auto* s:all()) if (&s->renderer_==&r) return s; return nullptr; }

    /// pages: tiles of the virtual maps, 0: none.
    bool init(gfx::Device& dev, bool lean, int pages) {
        if (pages) {
            aiverse::render::SunVirtualShadowsConfig c; c.pages=pages; c.reach=kReach; c.point.glsl=std::string(kPlaceGlsl)+"vec3 sunVsmReceiverPoint(vec3 p) { float d=length(p); return d>50.0 ? p*(unplace(d)/d) : p; }\n";
            auto v=std::make_unique<Virtual>(); if (v->initialize(dev,c)) pages_=std::move(v); else v->releaseAfterIdle();
        }
        dev_=&dev; count_=lean ? 3 : kLevels; side_=lean ? 1024 : 2048;
        gfx::TextureDesc t; t.width=t.height=side_*2; t.format=gfx::PixelFormat::Depth; t.renderTarget=true; t.compare=false; t.filter=gfx::Filter::Nearest; t.label="sun shadows, nested";
        sheet_=dev.createTexture(t);
        text_="uniform highp sampler2D tex0; layout(std140) uniform U0 { vec4 c_o,c_x,c_y,c_z,c_how; }; in vec2 vUv;\n"
              "void main(){ vec2 a=vUv*2.-1.; vec3 q=c_o.xyz+c_x.xyz*a.x+c_y.xyz*a.y; vec2 u=q.xy*.5+.5; if(c_how.x>.5) u.y=1.-u.y; if(any(greaterThan(abs(u-.5),vec2(.499)))) discard;\n"
              "  float d=texture(tex0,u).r; if(d>=1.) discard; gl_FragDepth=clamp((d*c_how.y+c_how.z-q.z)/c_z.z,0.,1.); }\n";
        gfx::ShaderDesc s; s.glslVertex=kFullScreen; s.glslFragment=text_.c_str(); s.textureSlots=1; s.uniformSlots=1; s.label="models into the nested shadows"; shader_=dev.createShader(s);
        gfx::PipelineDesc p; p.shader=shader_; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.depthOnly=true; p.label=s.label; pipe_=dev.createPipeline(p);
        return sheet_.valid() && shader_.valid() && pipe_.valid();
    }
    void shutdown(gfx::Device& dev) {
        if (pages_) { dev.waitIdle(); pages_->releaseAfterIdle(); pages_.reset(); }
        if (sheet_.valid()) dev.destroyTexture(sheet_); if (pipe_.valid()) dev.destroyPipeline(pipe_); if (shader_.valid()) dev.destroyShader(shader_); sheet_={}; pipe_={}; shader_={}; live_=false;
    }

    /// Where the maps lie this frame. way: where the eye looks, axes of the scene. on: false when the sun gives no shadows here.
    void look(const Frame& f, float3 way, bool on) {
        live_=drawn_=kept_=whole_=false; on_=on && sheet_.valid(); if (!on_) return;
        kept_=pages_ && use && f.altitude<(was_ ? kTop : kTop*.9); if (kept_!=was_) whole_=settled_=false; was_=kept_;
        const Vec sun=planet::normalize(f.toBodyAxis(f.sun)), pole=std::fabs(sun.z)>.99 ? Vec{1,0,0} : Vec{0,0,1};
        x_=planet::normalize(planet::cross(pole,sun)); y_=planet::cross(sun,x_); z_=sun;
        const double alt=std::max(f.altitude,.02), flat=std::hypot(double(way.x),double(way.z)), far=way.y<-1e-3f ? alt*flat/-double(way.y) : 1e12;
        const double first=std::min(far,alt*2.2), slant=std::hypot(alt,first);
        // Sizes go in steps, and every map moves over the ground by whole texels: a shadow does not crawl when the eye moves.
        half_[0]=std::exp2(std::round(2*std::log2(std::min(slant*.75,4e4)))*.5);
        const double wide=std::clamp(half_[0]*std::pow(4.,count_-1),160.,3e5), step=std::pow(std::max(wide/half_[0],1.2),1./(count_-1));
        for (int i=1;i<count_;++i) half_[i]=half_[i-1]*step;
        const float3 ahead=flat>1e-6 ? float3{float(way.x/flat),0,float(way.z/flat)} : float3{0,0,0}; const Vec to=f.toBodyAxis(ahead), down=f.toBodyAxis({0,-1,0})*alt;
        for (int i=0;i<count_;++i) {
            const Vec c=down+to*(i ? std::min(far,half_[i]*.75) : first); const double texel=2*half_[i]/side_;
            const auto at=[&](Vec axis) { const double e=planet::dot(axis,f.eye); return std::round((e+planet::dot(axis,c))/texel)*texel-e; };
            cx_[i]=at(x_); cy_[i]=at(y_);
        }
        // Towards the sun as far as hills and trees that may throw a shadow here.
        deep_=half_[count_-1]*1.5+600; mid_=planet::dot(z_,down+to*std::min(far,half_[count_-1]*.75)); unit_=f.unit; zero_=dev_->info().clipDepthZeroToOne;
        sx_=f.toSceneAxis(x_); sy_=f.toSceneAxis(y_); sz_=f.toSceneAxis(z_);
        base_=mat4{}; row(0,sx_,0); row(1,sy_,0);
        const float w=float(unit_/deep_)*(zero_ ? .5f : 1.f); row(2,sz_*-w,float(mid_/unit_)*w+(zero_ ? .5f : 0.f)); row(3,{0,0,0},1);
        live_=true;
    }
    bool live() const { return live_; }
    bool use=true;              // the virtual maps; false: to compare with the nested ones
    /// Are the virtual maps in use this frame? Decided by look().
    bool kept() const { return kept_; }
    const aiverse::render::SunVirtualShadowsStats* stats() const { return kept_ ? &pages_->stats() : nullptr; }
    static constexpr double kReach=2500, kTop=1200;     // metres from the eye that the virtual maps reach, and the height over the ground up to which they serve
    double half(int level) const { return half_[std::clamp(level,0,count_-1)]; }
    double widest() const { return half_[count_-1]; }

    /// The virtual maps, before draw() and in the same callback. cast(frame) as there, for the pieces that are missing; false: the ground is not there yet.
    template<class Cast> void keep(gfx::Device& dev, Frame& f, const Casts& told, const Cast& cast) {
        whole_=false; if (!kept_ || !live_) return;
        dev.endPass();
        using namespace aiverse::render; const auto world=[](Vec v) { return float3{float(v.x),float(v.y),float(v.z)}; }; const auto point=[](Vec v) { return SunVirtualShadowPoint{v.x,v.y,v.z}; };
        SunVirtualShadowsFrame s; s.eye=point(f.eye); s.x=world(f.turn[0]); s.y=world(f.turn[1]); s.z=world(f.turn[2]); s.sun=world(planet::normalize(f.toBodyAxis(f.sun)));
        s.world=std::uint64_t(f.body)+1; s.unit=float(f.unit); s.pixel=float(2*std::tan(f.camera.fovY*.5)/f.height);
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
    }
    /// Which pieces the picture needs: after the scene, with its depth.
    void ask(gfx::Device& dev, gfx::TextureHandle depth, const mat4& viewProj) { if (kept_ && live_) pages_->request(dev,depth,viewProj); }

    /// Inside the callback of drawCustomShadow(), the engine's models are in its map by then. models: they stand near.
    /// cast(frame): draws everything that throws a shadow with frame.sunClip, what frame.column does not meet may be left out.
    template<class Cast> void draw(gfx::Device& dev, Frame& f, bool models, const Cast& cast) {
        if (!live_) { f.column={}; f.sunClip=renderer_.lightViewProj(); cast(f); return; }
        Renderer::CustomSunFrame engine; if (models) renderer_.bindCustomSunFrame(&engine);
        dev.endPass();
        gfx::PassDesc p; p.depthTarget=sheet_; p.clearColorEnabled=false; p.clearDepthEnabled=true; dev.beginPass(p);
        const bool flip=dev.info().renderTargetFlipY; const mat4 m=renderer_.lightViewProj();
        // What the virtual maps do not reach: the maps that are wider than they.
        int first=0; if (whole_) while (first<count_ && half_[first]*1.7<kReach) ++first; first_=first; models_=models;
        for (int i=0;i<count_;++i) {
            const int line=flip ? i>>1 : 1-(i>>1); dev.setViewport({(i&1)*side_,line*side_,side_,side_});
            if (models) {
                const float h=float(half_[i]/unit_), a=float(cx_[i]/unit_), b=float(cy_[i]/unit_), c=float((mid_+deep_)/unit_), d=float(-2*deep_/unit_);
                const auto turn=[&](float3 v, float w) { return m*float4{v.x,v.y,v.z,w}; };
                const float4 u[5]={turn(sx_*a+sy_*b+sz_*c,1),turn(sx_*h,0),turn(sy_*h,0),turn(sz_*d,0),{flip ? 1.f : 0.f,zero_ ? 1.f : 2.f,zero_ ? 0.f : -1.f,0}};
                dev.setPipeline(pipe_); dev.setTexture(0,engine.shadow); dev.setUniforms(0,u,sizeof u); dev.draw(3);
            }
            f.sunClip=clip(i); f.column={i,half_[i],2*half_[i]/side_,cx_[i],cy_[i],x_,y_}; if (i>=first) cast(f);
        }
        if (models && engine.shadow.valid()) {
            dev.endPass(); p.depthTarget=engine.shadow; p.clearDepthEnabled=false; dev.beginPass(p);
            f.sunClip=m; f.column={}; cast(f);
        }
        f.column={}; drawn_=true;
    }
    /// Block U1 and texture 0 for kShadowGlsl.
    void bind() {
        if (pages_) pages_->bind(*dev_,kSunAtlas,kSunTable,kSunPages); else { static const aiverse::render::SunVirtualShadowsUniforms none{}; dev_->setUniforms(kSunPages,&none,sizeof none); }
        if (!drawn_) { renderer_.bindCustomSunFrame(); return; }
        if (frame_.fence!=dev_->gpuSubmissionFence() || !frame_.size) {
            renderer_.bindCustomSunFrame(&frame_); if (frame_.size<kFar+16) { drawn_=false; return; }
            float l[kLevels][4]{}; for (int i=0;i<count_;++i) { l[i][0]=float(cx_[i]/unit_); l[i][1]=float(cy_[i]/unit_); l[i][2]=float(unit_/half_[i]); }
            const float more[4]={float(count_),2.f/float(side_)*1.5f,whole_ && models_ ? 1.f : 0.f,float(first_)}; auto* to=frame_.bytes.data();
            std::memcpy(to+kLight,base_.m,64); std::memcpy(to+kFarMatrix,l,64); std::memcpy(to+kFar,more,16);
        }
        dev_->setUniforms(1,frame_.bytes.data(),frame_.size); dev_->setTexture(0,sheet_);
    }
private:
    static constexpr std::size_t kLight=64, kFarMatrix=384, kFar=448;     // u_lightViewProj, u_sunFarViewProj, u_sunFar in AIVERSE_GLSL_FRAME; the engine's far map is not used here
    static std::vector<SunShade*>& all() { static std::vector<SunShade*> v; return v; }
    void row(int r, float3 v, float w) { base_.at(r,0)=v.x; base_.at(r,1)=v.y; base_.at(r,2)=v.z; base_.at(r,3)=w; }
    mat4 clip(int i) const {
        mat4 m=base_; const float k=float(unit_/half_[i]), c[2]={float(cx_[i]/unit_),float(cy_[i]/unit_)};
        for (int r=0;r<2;++r) { for (int j=0;j<3;++j) m.at(r,j)*=k; m.at(r,3)=-c[r]*k; }
        return m;
    }
    Renderer& renderer_; gfx::Device* dev_=nullptr; gfx::TextureHandle sheet_; gfx::ShaderHandle shader_; gfx::PipelineHandle pipe_; std::string text_;
    using Virtual=aiverse::render::SunVirtualShadows; std::unique_ptr<Virtual> pages_; std::vector<aiverse::render::SunVirtualShadowMover> movers_;
    bool kept_=false, was_=false, whole_=false, settled_=false, models_=false; int first_=0;
    int count_=kLevels, side_=2048; bool on_=false, live_=false, drawn_=false, zero_=false;
    double half_[kLevels]{}, cx_[kLevels]{}, cy_[kLevels]{}, deep_=1, mid_=0, unit_=1; Vec x_, y_, z_; float3 sx_, sy_, sz_; mat4 base_; Renderer::CustomSunFrame frame_;
};

/// The sun's block and its shadow for a shader with kShadowGlsl; also restores slot 1 after a pass that took it.
inline void bindSun(aiverse::render::Renderer3D& r) { if (auto* s=SunShade::of(r)) s->bind(); else r.bindCustomSunFrame(); }
} // namespace genesis::world
