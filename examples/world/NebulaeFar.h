#pragma once
// All nebulae in a distant sky, as a long exposure would show them: at their places, of their true size, no brighter than the Milky Way. One small
// drawing for all of them, a picture of three sides for each; near one its body of gas (Nebulae.h) takes over without a step.
//
//   far.picture(dev, w, h, rgba);                                   // nebulae/far.webp, tools/world/nebulae.py --far
//   each frame:  far.look(nebulae, eye, scene, camera, w, h);       // eye: parsecs from the Sun
//   inside the main pass, after the stars:  far.draw(dev, night);
#include "Nebulae.h"
#include <algorithm>
#include <array>
#include <functional>

namespace genesis::world {

class NebulaeFar {
public:
    static constexpr int kMost=16, kAcross=8, kDown=6, kTile=128;
    static constexpr double kLight=.12;        // of its brightest places far away; the middle of the Milky Way has .1 with its stars

    bool picture(gfx::Device& dev, int w, int h, const std::uint8_t* rgba) {
        if(w!=kAcross*kTile || h!=kDown*kTile) { error_="far.webp: another size"; return false; }
        // The brightest places of each, as seen from the Sun, by blocks: from afar thin threads are no more than their mean. In a distant sky all are shown alike, whatever their exposure was.
        for(int i=0;i<kMost;++i) { constexpr int n=kTile/8; std::array<float,n*n> block{}; const int at=i*3; for(int y=0;y<kTile;++y) for(int x=0;x<kTile;++x) { const auto* p=rgba+(std::size_t(at/kAcross*kTile+y)*std::size_t(w)+std::size_t(at%kAcross*kTile+x))*4; const float v=std::max({p[0],p[1],p[2]})/255.f; block[std::size_t(y/8*n+x/8)]+=v*v/64; }
            std::nth_element(block.begin(),block.begin()+8,block.end(),std::greater<float>{}); peak_[i]=block[8]; }
        if(sheet_.valid()) dev.destroyTexture(sheet_); sheet_=Bc7::picture(dev,w,h,rgba,"nebulae, far"); if(pipe_.valid()) return sheet_.valid();
        gfx::ShaderDesc s; s.glslVertex=kV; s.glslFragment=kF; s.textureSlots=1; s.uniformSlots=1; s.label="nebulae, far"; shader_=dev.createShader(s);
        gfx::PipelineDesc p; p.shader=shader_; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Premultiplied; p.depthWrite=false; p.depthTest=true; p.indexType=gfx::IndexType::UInt16; p.label="nebulae, far"; pipe_=dev.createPipeline(p);
        const std::uint16_t quad[6]{0,1,2,2,1,3}; gfx::BufferDesc b; b.type=gfx::BufferType::Index; b.size=sizeof quad; b.data=quad; b.label="nebulae, far"; quad_=dev.createBuffer(b);
        if(!pipe_.valid()) error_="nebulae, far: "+std::string(dev.lastError()); return pipe_.valid() && quad_.valid() && sheet_.valid();
    }
    const std::string& error() const { return error_; }
    bool ready() const { return sheet_.valid() && pipe_.valid(); }

    void look(const Nebulae& all, Vec eye, const Vec scene[3], const aiverse::render::Camera& camera, int width, int height) {
        count_=0; if(!ready()) return;
        const auto v=camera.view(); const double th=std::tan(camera.fovY*.5), asp=double(width)/std::max(height,1), least=Dot::size(height)*1.3/height*2;      // half the smallest picture, as the picture's half height counts
        const auto axis=[&](int row) { return scene[0]*double(v.at(row,0))+scene[1]*double(v.at(row,1))+scene[2]*double(v.at(row,2)); }; const Vec x=axis(0), y=axis(1), z=axis(2);
        for(int i=0;i<std::min(all.count(),kMost);++i) {
            const auto& r=all.row(i); const Vec right=vec(r.right), up=vec(r.up), to=cross(right,up), way=vec(r.at)-eye; const double far=length(way), e=far/r.half;
            // Its body has the near sky. Where that one is not there yet, the picture stands in for it, but not around the eye.
            double part=course::smooth(2,5,e); if(all.drawn(i)) part=std::min(part,1-course::smooth(Nebulae::kSeen,Nebulae::kFull,e)); if(part<.003) continue;
            const Vec d=way*(1/far); const double ahead=-dot(d,z), true_=1/(e*th*std::max(ahead,.05)), size=std::max(true_,least); if(ahead<.05) continue;
            const double px=dot(d,x)/(ahead*th*asp)+camera.lensShift.x, py=dot(d,y)/(ahead*th)+camera.lensShift.y; if(std::fabs(px)>1+size/asp || std::fabs(py)>1+size) continue;
            // Smaller than a dot it fades, but slowly: small nebulae are bright ones, and film shows them as faint stars.
            const double small=true_/size, near=course::smooth(Nebulae::kSeen*1.4,Nebulae::kFull,e), tint=std::pow(10.,-.4*(r.eye-17.4)*.12), peak=std::max(peak_[i],.02f);
            const double light=part*std::pow(small,.45)*course::smooth(.004,.05,small)*std::exp(course::mix(std::log(kLight*tint/peak),0.,near))*(all.bare() ? .35 : 1.);
            auto& u=u_[count_++]; u.place={float(px+camera.jitter.x),float(py+camera.jitter.y),float(size),float(asp)};
            const Vec side[3]{to,right,up}, sideways[3]{right,to*-1,right}, upwards[3]{up,up,to*-1}; double w[3], sum=0; for(int k=0;k<3;++k) { w[k]=std::pow(std::fabs(dot(d,side[k])),4); sum+=w[k]; }
            for(int k=0;k<3;++k) { const auto flat=[&](Vec q) { q=q-d*dot(q,d); const double l=length(q); return l>1e-4 ? q*(1/l) : q; }; const Vec a=flat(sideways[k]); Vec b=flat(upwards[k]); b=b-a*dot(a,b); if(const double l=length(b);l>1e-4) b=b*(1/l);
                u.turn[k]={float(dot(x,a)),float(dot(y,a)),float(dot(x,b)),float(dot(y,b))}; }
            u.share={float(w[0]/sum),float(w[1]/sum),float(w[2]/sum),float(light)};
            u.more={float(i*3),float(std::clamp(std::log2(kTile/std::max(size*height,1.)),0.,5.)),float(part*near),all.bare() ? 1.f : 0.f};
        }
    }
    void rest() { count_=0; }
    int shown() const { return count_; }
    void draw(gfx::Device& dev, double night=1) {
        if(!count_ || night<=.003) return; auto u=u_; for(int i=0;i<count_;++i) { u[std::size_t(i)].share.w*=float(night); u[std::size_t(i)].more.z*=float(night); }
        dev.setPipeline(pipe_); dev.setIndexBuffer(quad_); dev.setTexture(0,sheet_); dev.setUniforms(0,u.data(),sizeof u); dev.drawIndexed(6,0,0,std::uint32_t(count_));
    }
    void shutdown(gfx::Device& dev) {
        if(pipe_.valid()) dev.destroyPipeline(pipe_); if(shader_.valid()) dev.destroyShader(shader_); if(quad_.valid()) dev.destroyBuffer(quad_); if(sheet_.valid()) dev.destroyTexture(sheet_); *this=NebulaeFar{};
    }

private:
    struct One { float4 place, turn[3], share, more; };
    std::array<One,kMost> u_{}; int count_=0; float peak_[kMost]{}; gfx::ShaderHandle shader_; gfx::PipelineHandle pipe_; gfx::BufferHandle quad_; gfx::TextureHandle sheet_; std::string error_;
    static Vec vec(const float* f) { return {f[0],f[1],f[2]}; }

    static constexpr const char* kV=R"(
struct One { vec4 place, turn[3], share, more; };
layout(std140) uniform U0 { One uAll[16]; };
out vec2 vA, vB, vC, vQ; flat out vec4 vShare, vMore;
void main(){ One u=uAll[gl_InstanceID]; vec2 q=(vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.)*1.35; vQ=q; gl_Position=vec4(u.place.xy+q*u.place.z*vec2(1./u.place.w,1.),.99996,1.);
  vA=vec2(dot(q,u.turn[0].xy),dot(q,u.turn[0].zw)); vB=vec2(dot(q,u.turn[1].xy),dot(q,u.turn[1].zw)); vC=vec2(dot(q,u.turn[2].xy),dot(q,u.turn[2].zw)); vShare=u.share; vMore=u.more; }
)";
    static constexpr const char* kF=R"(
uniform sampler2D tex0; in vec2 vA, vB, vC, vQ; flat in vec4 vShare, vMore; layout(location=0) out vec4 o;
vec4 side(vec2 q,float k){ float i=vMore.x+k, edge=.5*exp2(ceil(vMore.y))/128.; vec2 at=clamp(q*vec2(.5,-.5)+.5,edge,1.-edge); vec4 c=textureLod(tex0,(vec2(mod(i,8.),floor(i/8.))+at)/vec2(8.,6.),vMore.y); vec2 out_=step(abs(q),vec2(1.)); return vec4(c.rgb*c.rgb,clamp(c.a*4./3.-1./3.,0.,1.)-1.)*out_.x*out_.y; }
void main(){ vec4 c=side(vA,0.)*vShare.x+side(vB,1.)*vShare.y+side(vC,2.)*vShare.z; c*=smoothstep(1.,.8,length(vQ)*.75);
  if(vMore.w>.5) c.rgb=mix(c.rgb,vec3(.72,1.,.86)*dot(c.rgb,vec3(.25,.60,.15)),.88);
  o=vec4(rtsEncodeScene(c.rgb*vShare.w),-c.a*vMore.z); }
)";
};

}
