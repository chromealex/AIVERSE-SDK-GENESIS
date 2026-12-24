#pragma once
// Where trees, stones and all else really stood in the last picture, for layers laid over the scene: Frame::groundDepth knows
// only the bare ground, half the size, and its edge is not quite that of the ground as drawn. The picture's own depth can be
// read only after its pass, so it is kept for the next one as distances and looked up where each point has moved to.
#include "Volume.h"

namespace genesis::world {

class Stood {
public:
    /// Asked for by a layer that draws with it, once a frame at least: else nothing is kept.
    void ask(const Frame& f) { now_=Lens::of(f); eye_=f.eye; asks_=true; }
    /// Built behind the picture; before that valid() stays false.
    bool ready(gfx::Device& dev) {
        if (!tried_) { tried_=true; Program::Desc d{std::string(kPlaceGlsl)+kKeep,1,1,{gfx::PixelFormat::RGBA8}}; d.behind=true; good_=keep_.init(dev,"what stands in the picture",d); }
        return good_ && keep_.ready(dev);
    }
    bool valid() const { return was_.wide[0]>0 && met_.valid(); }
    gfx::TextureHandle picture() const { return met_; }
    /// Whether the depth of this picture is needed at all: to fetch it has a price.
    bool wanted() const { return asks_ || met_.valid(); }
    /// After the pass of the picture has ended.
    void remember(gfx::Device& dev, gfx::TextureHandle depth) {
        if (!std::exchange(asks_,false)) { if (met_.valid() && ++idle_>120) forget(dev); return; } idle_=0;
        gfx::TextureInfo t{}; if (!ready(dev) || !dev.textureInfo(depth,t) || t.width<2) return;
        if (t.width!=width_ || t.height!=height_ || !met_.valid()) { drop(dev,met_); met_=target(dev,width_=t.width,height_=t.height,gfx::PixelFormat::RGBA8,false,"what stands in the picture"); }
        if (!met_.valid() || !openTargets(dev,{met_},false,false)) { was_.wide[0]=0; return; }
        keep_.use(dev); dev.setTexture(0,depth); dev.setUniforms(0,now_.clip,sizeof(now_.clip)); dev.draw(3); dev.endPass(); was_=now_; from_=eye_;
    }
    void forget(gfx::Device& dev) { drop(dev,met_); was_.wide[0]=0; idle_=0; }
    void shutdown(gfx::Device& dev) { forget(dev); keep_.shutdown(dev); tried_=good_=false; }

    /// Six numbers of four for the end of a uniform block: `vec4 oLens,oX,oY,oZ,oClip,uMove;`. turn: from the body's axes to those the shader works in.
    struct Block { float lens[4]; float4 x, y, z; float clip[4]; float4 move; };
    template<class Turn> Block block(const Frame& f, Turn&& turn) const {
        Block b{}; if (!valid()) return b; std::copy(was_.wide,was_.wide+4,b.lens); std::copy(was_.clip,was_.clip+4,b.clip); b.x=pack(turn(was_.x)); b.y=pack(turn(was_.y)); b.z=pack(turn(was_.z));
        const Vec went=f.eye-from_; b.move=pack(turn(went),planet::length(went)<std::max(f.altitude,20.)*.5 ? 1 : 0); return b;
    }
    /// stands(d, along): metres along a ray to what stood there, 1e30: the sky, below 0: not known. MET: the texture, defined before; needs kLensGlsl.
    static constexpr const char* kGlsl=R"(
float met(vec2 uv){ ivec2 z=textureSize(MET,0); vec2 b=floor(texelFetch(MET,clamp(ivec2(uv*vec2(z)),ivec2(0),z-1),0).rg*255.+.5); return exp2((b.x*256.+b.y)/65535.*32.-7.); }
float stands(vec3 d,float along){ if(uMove.w<=0.) return -1.; float t=met(vUv)/along; vec2 u=vUv; for(int i=0;i<2;i++){ vec3 p=d*min(t,1e6)+uMove.xyz; float k=-dot(p,oZ.xyz); if(k<=0.) return -1.;
    u=(vec2(dot(p,oX.xyz),dot(p,oY.xyz))/k/oLens.xy+oLens.zw)*.5+.5; if(any(lessThan(u,vec2(0.)))||any(greaterThan(u,vec2(1.)))) return -1.;
    float a=met(u); vec2 s=(u*2.-1.-oLens.zw)*oLens.xy; t=max(dot((oX.xyz*s.x+oY.xyz*s.y-oZ.xyz)*min(a,1e6)-uMove.xyz,d),.01); } return t>5e5?1e30:t; }
)";

private:
    Program keep_; gfx::TextureHandle met_; Lens now_, was_; Vec eye_, from_; int width_=0, height_=0, idle_=0; bool asks_=false, tried_=false, good_=false;
    static constexpr const char* kKeep=R"(
layout(std140) uniform U0 { vec4 uClip; }; in vec2 vUv; uniform highp sampler2D tex0; layout(location=0) out vec4 o;
// Metres along the view: the logarithm in sixteen bits.
void main(){ float back=1.-texelFetch(tex0,ivec2(gl_FragCoord.xy),0).r, t=back<=0.?1e9:unplace(uClip.x/(back+uClip.y))*uClip.w, l=clamp((log2(max(t,.01))+7.)/32.,0.,1.)*65535.; float h=floor(l/256.); o=vec4(h/255.,floor(l-h*256.)/255.,0.,1.); }
)";
};

} // namespace genesis::world
