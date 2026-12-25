#pragma once
// Nebulae one flies to and through: bodies of glowing gas and dust at their measured places and in their true sizes, made of photographs. From
// the Sun each one is its photograph; how deep every wisp lies is laid out by the shape papers give the nebula. One for the whole frame, like the
// sky it stands in, and one nebula at a time:
//
//   nebulae.list(rows, n);                                     // where all of them stand, once: Row, parsecs from the Sun
//   nebulae.wanted(eye, goal)                                  // the one whose files the page should bring, or -1
//   nebulae.init(dev, quality);  nebulae.data(dev, which, bin, size, gas, dust, fine, fw, fh);
//   each frame, no pass open:  nebulae.look(dev, eye, scene, camera, w, h);      // scene: rows, its axes in space
//   inside the main pass, after the sky:  nebulae.draw(dev, camera, w, h, night);
//   nebulae.settled()                                          // the picture gathers nothing more
//
// Files: tools/world/nebulae.py. What is measured and what is drawn: docs/nebulae.md.
#include "Bc7.h"
#include "Sky.h"
#include "Volume.h"

namespace genesis::world {

struct NebulaeQuality {
    double points=700e3;        // pixels of the march
    int steps=72, stars=900, gather=24;
    static NebulaeQuality phone() { return {110e3,32,350,16}; }
};

class Nebulae {
public:
    static constexpr double kPc=Sky::kPc, kSeen=30, kFull=16;      // halves of a nebula: where it begins to be drawn, where all of it is there. Farther off NebulaeFar.h has it; the Veil stands 40 from the Sun, and nothing is to be brought for a look at the sky
    /// Middle, right and up of the photograph in space, parsecs; half its longer side; its light for a bare eye; metres-to-star rule: inside `calm` parsecs of `star` the layer of a neutron star has the sky.
    struct Row { float at[3], half, right[3], eye, up[3], calm, star[3], spare; };

    void list(const Row* r, int n) { all_.assign(r,r+n); }
    int count() const { return int(all_.size()); }
    const Row& row(int i) const { return all_[std::size_t(i)]; }
    /// Whether look() can draw this one now: its files are here and its programs built.
    bool drawn(int i) const { return i==here_ && !waits_; }
    bool bare() const { return bare_; }
    /// eye, goal: parsecs from the Sun.
    int wanted(Vec eye, Vec goal) const {
        int best=-1; double most=1e30;
        for(int i=0;i<count();++i) { const Vec at=vec(all_[std::size_t(i)].at); const double r=all_[std::size_t(i)].half, g=length(goal-at)/r, e=length(eye-at)/r; if(e>kSeen*1.2 && g>2.5) continue; const double k=g<=2.5 ? g*1e-3 : e; if(k<most) { most=k; best=i; } }
        return best;
    }

    bool init(gfx::Device& dev, const NebulaeQuality& q={}) {
        quality_=q; const std::string head="#define STEPS "+std::to_string(q.steps)+"\n"+std::string(kBlock);
        const auto behind=[](Program::Desc d) { d.behind=true; return d; };
        if(!march_.init(dev,"nebula",behind({head+kMarch,3,1,{gfx::PixelFormat::RGBA16F,gfx::PixelFormat::RGBA16F}})) || !gather_.init(dev,"nebula gather",behind({head+kGather,3,1}))) { error_=march_.error()+gather_.error(); return false; }
        { Program::Desc d{std::string(kLay),1,1}; d.behind=true; d.blend=gfx::BlendMode::Premultiplied; d.depthTest=true; if(!lay_.init(dev,"nebula over the sky",d)) { error_=lay_.error(); return false; } }
        const std::string v=std::string(kStarBlock)+kStarV; gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=kStarF; s.textureSlots=2; s.uniformSlots=1; s.label="nebula stars"; shader_=dev.createShader(s);
        gfx::PipelineDesc p; p.shader=shader_; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Premultiplied; p.depthWrite=false; p.depthTest=true; p.indexType=gfx::IndexType::UInt16; p.label="nebula stars"; stars_=dev.createPipeline(p);
        const std::uint16_t quad[6]{0,1,2,2,1,3}; gfx::BufferDesc b; b.type=gfx::BufferType::Index; b.size=sizeof quad; b.data=quad; b.label="nebula"; quad_=dev.createBuffer(b);
        if(!stars_.valid()) error_="nebula stars: "+std::string(dev.lastError()); return stars_.valid() && quad_.valid();
    }
    const std::string& error() const { return error_; }

    /// gas and dust: RGBA of 8 x 8 slices, fine: RGBA of what the photograph has finer than those.
    bool data(gfx::Device& dev, int which, const std::uint8_t* p, std::size_t size, const std::uint8_t* gas, const std::uint8_t* dust, const std::uint8_t* fine, int fw, int fh) {
        std::uint16_t n[6]{}; if(size<40 || std::memcmp(p,"GNB2",4) || which<0 || which>=count()) return false;
        std::memcpy(n,p+4,12); std::memcpy(shape_,p+16,24); if(size!=40+std::size_t(n[4])*10 || n[0]>kSide || n[1]>kSide || n[2]!=64) return false;
        std::vector<std::uint8_t> v(std::size_t(n[0])*n[1]*n[2]*4); auto* o=v.data();
        for(int z=0;z<n[2];++z) for(int y=0;y<n[1];++y) { const std::size_t at=(std::size_t(z/8*kSide+n[1]-1-y)*(kSide*8)+std::size_t(z%8*kSide))*4; const auto *g=gas+at, *d=dust+at; for(int x=0;x<n[0];++x,o+=4,g+=4,d+=4) { o[0]=g[0]; o[1]=g[1]; o[2]=g[2]; o[3]=d[0]; } }
        for(auto* t:{&body_,&fine_,&dots_}) drop(dev,*t);
        gfx::TextureDesc t; t.dimension=gfx::TextureDimension::Texture3D; t.width=n[0]; t.height=n[1]; t.depth=n[2]; t.format=gfx::PixelFormat::RGBA8; t.data=v.data(); t.repeat=false; t.label="nebula"; body_=dev.createTexture(t);
        fine_=Bc7::picture(dev,fw,fh,fine,"nebula, fine"); many_=std::min<int>(n[4],quality_.stars); round_=n[5]!=0;
        std::vector<float> s(std::size_t(kStarsWide)*std::size_t(std::max(1,(many_*2+kStarsWide-1)/kStarsWide))*4);
        for(int i=0;i<many_;++i) { const auto* b=p+40+i*10; std::int16_t q[3]; std::memcpy(q,b,6); for(int k=0;k<3;++k) { s[std::size_t(i*8+k)]=q[k]/16384.f; s[std::size_t(i*8+4+k)]=b[6+k]/255.f; } s[std::size_t(i*8+3)]=b[9]/255.f; }
        gfx::TextureDesc d; d.width=kStarsWide; d.height=int(s.size()/4/kStarsWide); d.format=gfx::PixelFormat::RGBA32F; d.filter=gfx::Filter::Nearest; d.data=s.data(); d.label="nebula stars"; dots_=dev.createTexture(d);
        if(!grain_.valid()) grain(dev); here_=which; calm_=0; return body_.valid() && fine_.valid() && dots_.valid() && grain_.valid();
    }
    int here() const { return here_; }
    bool made() const { return quad_.valid(); }
    bool ready() const { return here_>=0; }
    /// Colours: as photographs gather them through filters, or as an eye would have it there.
    void eyes(bool on) { if(bare_!=on) { bare_=on; calm_=0; } }
    bool shown() const { return shown_; }
    /// How much of it is drawn, 0 to 1, and the star in its middle whose own layer has the rest: parsecs from the Sun.
    double share() const { return shown_ ? gain_ : 0; }
    bool star(Vec& at) const { if(!ready() || all_[std::size_t(here_)].calm<=0) return false; at=vec(all_[std::size_t(here_)].star); return true; }
    /// Halves of the one that is here from its middle to the eye; far off: 1e9.
    double away() const { return shown_ ? std::sqrt(double(now_.eye.x)*now_.eye.x+double(now_.eye.y)*now_.eye.y+double(now_.eye.z)*now_.eye.z) : 1e9; }
    bool settled() const { return !waits_ && (!shown_ || calm_>=quality_.gather); }

    void look(gfx::Device& dev, Vec eye, const Vec scene[3], const aiverse::render::Camera& camera, int width, int height) {
        shown_=waits_=false; if(!ready()) return;
        const auto& r=all_[std::size_t(here_)]; const Vec right=vec(r.right), up=vec(r.up), to=cross(right,up), e=eye-vec(r.at), at=Vec{dot(e,right),dot(e,up),dot(e,to)}*(1/double(r.half));
        gain_=course::smooth(kSeen,kFull,length(at)); if(r.calm>0) gain_*=course::smooth(r.calm,r.calm*2.5,length(eye-vec(r.star))); if(gain_<.003) { calm_=0; return; }
        { const bool a=march_.ready(dev), b=gather_.ready(dev), c=lay_.ready(dev); if(!a || !b || !c) { waits_=!march_.broken() && !gather_.broken() && !lay_.broken(); return; } }
        const auto v=camera.view(); const double th=std::tan(camera.fovY*.5), asp=double(width)/std::max(height,1);
        const auto axis=[&](int row) { const Vec w=scene[0]*double(v.at(row,0))+scene[1]*double(v.at(row,1))+scene[2]*double(v.at(row,2)); return Vec{dot(w,right),dot(w,up),dot(w,to)}; };
        const double k=std::min(1.,std::sqrt(quality_.points/std::max(double(width)*height,1.))); const int w=std::max(int(width*k),16), h=std::max(int(height*k),16);
        if(w!=w_ || h!=h_) { for(auto* t:{&march,&far_,&past_[0],&past_[1]}) drop(dev,*t); w_=w; h_=h; calm_=0;
            for(auto* t:{&march,&far_,&past_[0],&past_[1]}) *t=target(dev,w,h,gfx::PixelFormat::RGBA16F,false,"nebula"); }
        Uniforms u{}; const double tint=std::pow(10.,-.4*(r.eye-17.4)*.55);
        u.x=pack(axis(0)*(th*asp),camera.lensShift.x); u.y=pack(axis(1)*th,camera.lensShift.y); u.z=pack(axis(2),round_ ? -2*th/h : 2*th/h); u.eye=pack(at,0); u.half={shape_[0],shape_[1],shape_[2],std::sqrt(shape_[3])};
        u.more={std::sqrt(shape_[4]),bare_ ? 1.f : 0.f,float(std::clamp(tint,.035,1.)),0}; u.ox=now_.x; u.oy=now_.y; u.oz=now_.z; u.old=now_.eye; const bool same=!std::memcmp(&u.x,&now_.x,80);
        shown_=true; if(!same) calm_=std::min(calm_,quality_.gather/2); else if(calm_>=quality_.gather) return;
        const double j=double(++frame_)*.61803399; now_=u; u.eye.w=float(j-std::floor(j)); u.more.w=calm_ ? same ? 1-1/float(calm_+1) : .86f : 0;
        if(!openTargets(dev,{march,far_},true,false)) return;
        march_.use(dev); dev.setTexture(0,body_); dev.setTexture(1,fine_); dev.setTexture(2,grain_); dev.setUniforms(0,&u,sizeof u); dev.draw(3); dev.endPass();
        const int next=1-last_; if(!openTargets(dev,{past_[next]},false,false)) return;
        gather_.use(dev); dev.setTexture(0,march); dev.setTexture(1,far_); dev.setTexture(2,past_[last_]); dev.setUniforms(0,&u,sizeof u); dev.draw(3); dev.endPass(); last_=next; ++calm_;
    }

    void draw(gfx::Device& dev, const aiverse::render::Camera& camera, int width, int height, double night=1) {
        if(!shown_ || night<=.003) return; const float g=float(night*gain_); const float4 u{g,0,0,0};
        lay_.use(dev); dev.setTexture(0,past_[last_]); dev.setUniforms(0,&u,sizeof u); dev.draw(3);
        const double large=Dot::size(height); Points s; s.x=now_.x; s.y=now_.y; s.z=now_.z; s.eye=now_.eye; s.half=now_.half; s.more={now_.more.x,float(2*large/height),float(width)/float(std::max(height,1)),bare_ ? g : g*1.1f};
        s.lens={camera.jitter.x,camera.jitter.y,float(shape_[2]),0}; dev.setPipeline(stars_); dev.setIndexBuffer(quad_); dev.setTexture(0,dots_); dev.setTexture(1,body_); dev.setUniforms(0,&s,sizeof s); dev.drawIndexed(6,0,0,std::uint32_t(many_));
    }

    /// Gives back all but the list.
    void shutdown(gfx::Device& dev) {
        for(auto* t:{&body_,&fine_,&dots_,&grain_,&march,&far_,&past_[0],&past_[1]}) drop(dev,*t);
        for(auto* p:{&march_,&gather_,&lay_}) p->shutdown(dev);
        if(stars_.valid()) dev.destroyPipeline(stars_); if(shader_.valid()) dev.destroyShader(shader_); if(quad_.valid()) dev.destroyBuffer(quad_);
        auto keep=std::move(all_); const bool bare=bare_; *this=Nebulae{}; all_=std::move(keep); bare_=bare;
    }

private:
    static constexpr int kSide=128, kStarsWide=256;
    struct Uniforms { float4 x, y, z, half, eye, more, ox, oy, oz, old; };      // the first five are compared; eye.w: jitter
    struct Points { float4 x, y, z, eye, half, more, lens; };
    NebulaeQuality quality_; std::vector<Row> all_; int here_=-1, many_=0, w_=0, h_=0, last_=0, calm_=0; std::uint32_t frame_=0; bool bare_=false, shown_=false, waits_=false, round_=false; double gain_=0; float shape_[6]{};
    Uniforms now_{}; Program march_, gather_, lay_; gfx::ShaderHandle shader_; gfx::PipelineHandle stars_; gfx::BufferHandle quad_; gfx::TextureHandle body_, fine_, dots_, grain_, march, far_, past_[2]; std::string error_;
    static Vec vec(const float* f) { return {f[0],f[1],f[2]}; }

    /// Soft noise that repeats: close to the eye it breaks up what the slices are too coarse for.
    void grain(gfx::Device& dev) {
        constexpr int n=32; std::vector<float> a(n*n*n), b(n*n*n); std::uint32_t s=20261223; for(auto& v:a) { s^=s<<13; s^=s>>17; s^=s<<5; v=s/4294967296.f; }
        for(int axis=0;axis<3;++axis) { const int step=axis==0 ? 1 : axis==1 ? n : n*n; for(int i=0;i<n*n*n;++i) { const int c=(i/step)%n, base=i-c*step; b[std::size_t(i)]=.25f*(a[std::size_t(base+((c+1)%n)*step)]+a[std::size_t(base+((c+n-1)%n)*step)])+.5f*a[std::size_t(i)]; } std::swap(a,b); }
        std::vector<std::uint8_t> v(a.size()); for(std::size_t i=0;i<a.size();++i) v[i]=std::uint8_t(std::clamp((a[i]-.5f)*2.4f+.5f,0.f,1.f)*255);
        gfx::TextureDesc t; t.dimension=gfx::TextureDimension::Texture3D; t.width=t.height=t.depth=n; t.format=gfx::PixelFormat::R8; t.data=v.data(); t.repeat=true; t.label="nebula grain"; grain_=dev.createTexture(t);
    }

    // Everything in halves of the photograph's longer side: x to its right, y up, z to the Sun.
    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { vec4 uX,uY,uZ,uHalf,uEye,uMore,oX,oY,oZ,oEye; };      // uX.w, uY.w: shift of the lens; uZ.w: a pixel at one, below 0: a body one sees through; uHalf.w, uMore.x: roots of the densest gas and dust; uMore: eye's own view, its light, share of the past
in vec2 vUv;
vec3 rayTo(vec2 uv){ vec2 s=uv*2.-1.-vec2(uX.w,uY.w); return normalize(uX.xyz*s.x+uY.xyz*s.y-uZ.xyz); }
)";
    static constexpr const char* kMarch=R"(
uniform highp sampler3D tex0; uniform sampler2D tex1; uniform highp sampler3D tex2;
layout(location=0) out vec4 o; layout(location=1) out vec4 oF;
float grain(){ ivec2 p=ivec2(gl_FragCoord.xy)%3; return (float(3*((p.x+p.y)%3)+(p.x+2*p.y)%3)+.5)/9.; }
void main(){ vec3 d=rayTo(vUv), e=uEye.xyz, i=1./(abs(d)+1e-6)*sign(d+1e-9), a=(-uHalf.xyz-e)*i, b=(uHalf.xyz-e)*i, lo=min(a,b), hi=max(a,b); float s0=max(max(lo.x,lo.y),max(lo.z,0.)), s1=min(min(hi.x,hi.y),hi.z); o=vec4(0.,0.,0.,1.); oF=vec4(length(e)); if(s1<=s0) return;
  // From inside the steps grow with the distance; from outside they are all alike.
  float L=s1-s0, bend=mix(1.,1.7,1.-smoothstep(0.,.5,s0)), j=fract(grain()+uEye.w), T=1., w=0., wt=0., was=s0, flat_=pow(abs(d.z),3.)*mix(.3,1.,smoothstep(.0,1.2,s0)); vec3 S=vec3(0.);
  // In a body one sees through, what is finer than its slices lies on one sheet: told of every depth, it would draw rays out of the middle.
  vec2 sheet=(e-d*(e.z/(abs(d.z)>.05?d.z:.05))).xy/uHalf.xy*.5+.5;
  // The way through a dark column is a haze, not a black screen: dust is thin around the eye, and while the eye is in it, what lies on the way counts ever less.
  float tau=0., deep=0.; if(s0<=0.){ for(int k=0;k<4;k++){ vec3 at=vec3(float(k&1),float(k>>1),float((k&1)^(k>>1)))*2.-1.; deep+=.25*texture(tex0,(e+at*.05)/uHalf.xyz*.5+.5).a; } deep=3.*smoothstep(.03,.3,deep); }
  for(int k=0;k<STEPS;k++){ float t=s0+L*pow((float(k)+j)/float(STEPS),bend), t1=s0+L*pow(float(k+1)/float(STEPS),bend), dt=t1-was; was=t1;
    vec3 p=e+d*t, q=p/uHalf.xyz*.5+.5; vec4 v=texture(tex0,q); if(v.r+v.g+v.b+v.a<.004) continue; v*=vec4(vec3(uHalf.w),uMore.x); v*=v; v.a*=mix(.05,1.,smoothstep(.02,.3,t))/(1.+deep*tau);
    vec2 g=uZ.w<0.?sheet:q.xy; vec3 f=textureLod(tex1,vec2(g.x,1.-g.y),0.).rgb*2.; v.rgb*=mix(vec3(1.),f*f,flat_);
    if(t<.9){ float n=(texture(tex2,p*2.3).r-.5)*.8+(texture(tex2,p*6.1+.3).r-.5)*.7; if(t<.4) n+=((texture(tex2,p*17.+.7).r-.5)*.7+(texture(tex2,p*47.+.1).r-.5)*.5)*(1.-smoothstep(.15,.4,t)); v*=exp(n*2.6*(1.-smoothstep(.35,.9,t))); }
    float x=v.a*dt; tau+=x*(1.+deep*tau); float through=exp(-x), seen=T*(x>1e-3?(1.-through)/x:1.); float l=(v.r+v.g+v.b)*seen*dt; S+=v.rgb*seen*dt; w+=l+T*(1.-through)*.02; wt+=(l+T*(1.-through)*.02)*t; T*=through; if(T<.01){ T=0.; break; } }
  if(w>0.) oF=vec4(wt/w);
  // The eye meets light too faint for colour; what it can tell apart is greenish grey.
  if(uMore.y>.5){ float l=dot(S,vec3(.25,.60,.15)); S=mix(S,vec3(.72,1.,.86)*l,.88)*uMore.z*1.2; }
  if(uZ.w<0.) S*=mix(.45,1.,smoothstep(.5,2.,length(e)));       // inside such a body light comes from everywhere: the picture is exposed for it
  o=vec4(S,T); }
)";
    // Frames are gathered where the gas was seen before; what the neighbours do not confirm is let go.
    static constexpr const char* kGather=R"(
uniform sampler2D tex0,tex1,tex2; layout(location=0) out vec4 o;
void main(){ ivec2 i=ivec2(gl_FragCoord.xy), z=textureSize(tex0,0)-1; vec4 c=texelFetch(tex0,i,0), a=vec4(0.), b=vec4(0.);
  for(int y=-1;y<2;y++) for(int x=-1;x<2;x++){ vec4 q=texelFetch(tex0,clamp(i+ivec2(x,y),ivec2(0),z),0); a+=q; b+=q*q; }
  a/=9.; o=mix(c,a,uMore.w<=0.?.8:.35); if(uMore.w<=0.) return; vec4 v=sqrt(max(b/9.-a*a,0.))*1.4+.003;
  vec3 p=uEye.xyz+rayTo(vUv)*texelFetch(tex1,i,0).r-oEye.xyz; float k=-dot(p,oZ.xyz); if(k<=0.) return;
  vec2 u=vec2(dot(p,oX.xyz)/dot(oX.xyz,oX.xyz),dot(p,oY.xyz)/dot(oY.xyz,oY.xyz))/k; u=(u+vec2(oX.w,oY.w))*.5+.5; if(any(lessThan(u,vec2(0.)))||any(greaterThan(u,vec2(1.)))) return;
  vec4 past=texture(tex2,u); float calm=1.-smoothstep(.02,.4,length((u-vUv)*vec2(z+1))); if(calm>.99) o=c; o=mix(o,mix(clamp(past,a-v,a+v),past,calm),uMore.w); }
)";
    static constexpr const char* kLay=R"(
layout(std140) uniform U0 { vec4 uGain; }; uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o;
void main(){ vec4 c=texture(tex0,vUv); float l=max(max(c.r,c.g),c.b); vec3 s=c.rgb*.85*l/(l+.006); s=max(mix(vec3(dot(s,vec3(.3,.6,.1))),s,1.03),0.); o=vec4(s*uGain.x,(1.-c.a)*uGain.x); gl_FragDepth=.99996; }
)";
    static constexpr const char* kStarBlock="layout(std140) uniform U0 { vec4 uX,uY,uZ,uEye,uHalf,uMore,uLens; };\n";
    // The stars of the photograph. Dust between them and the eye dims them and makes them red.
    static constexpr const char* kStarV=R"(
uniform highp sampler2D tex0; uniform highp sampler3D tex1; out vec2 vQ; out vec3 vC;
void main(){ int i=gl_InstanceID*2; vec4 a=texelFetch(tex0,ivec2(i&255,i>>8),0), c=texelFetch(tex0,ivec2((i+1)&255,(i+1)>>8),0); vec3 p=a.xyz-uEye.xyz; float d=max(length(p),1e-5), od=0.;
  float n=dot(p,-uZ.xyz); vec2 s=vec2(dot(p,uX.xyz)/dot(uX.xyz,uX.xyz),dot(p,uY.xyz)/dot(uY.xyz,uY.xyz)); vQ=vec2(0.); vC=vec3(0.); gl_Position=vec4(0.,0.,-2.,1.); if(n<=0.) return;
  float light=a.w*a.w*2.4*min(pow(2.4/d,1.4),40.)*smoothstep(.0005,.01,d); if(light<.002) return;
  for(int k=0;k<10;k++){ vec3 q=(uEye.xyz+p*(float(k)+.5)*.1)/uHalf.xyz; if(all(lessThan(abs(q),vec3(1.)))){ float v=textureLod(tex1,q*.5+.5,0.).a*uMore.x; od+=v*v; } } od*=d*.1; vec3 col=c.rgb*exp(-od*vec3(.8,1.,1.25));
  float size=min(1.+.35*log2(1.+light),2.6); vec2 e=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.; vec2 at=s/n+vec2(uX.w,uY.w)+uLens.xy; gl_Position=vec4(at+e*2.6*size*uMore.y*vec2(1./uMore.z,1.),.99995,1.); vQ=e*2.6; vC=col*min(light,1.6)*uMore.w; }
)";
    static constexpr const char* kStarF="in vec2 vQ; in vec3 vC; layout(location=0) out vec4 o; void main(){ float r=dot(vQ,vQ); o=vec4(rtsEncodeScene(vC*exp(-r*1.15)*smoothstep(6.8,4.,r)),0.); }\n";
};

}
