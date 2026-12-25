#pragma once
// The searchlight under water as it is on footage of real dives: a part of Undersea.h.
//
//   shadow   what the lamp sees, drawn into a depth map of its own: everything that casts a shadow in the sun casts one here
//   bounce   light that goes from surface to surface: the engine's indirect light (GiDynamicProbeReference), its rays traced on the
//            processor through a coarse copy of the hulls and the bed, so it works in WebGL 2 and on phones. Nothing is baked
//   glow     the light the water itself throws back, step by step along the ray, dark where the lamp does not reach
//
// The host tells what is there: Undersea::stage. Without it there is the bed for the bounce and only the animals throw shadows.
#include "Layer.h"
#include "Volume.h"
#include "engine/render/GiChunkedGeometry.h"
#include "engine/render/GiDynamicProbeReference.h"
#include <chrono>
#include <cstring>
#include <functional>
#include <memory>
#include <vector>

namespace genesis::world {

/// Surfaces for the bounce, metres from a place, axes of the body.
struct Solids {
    using float3=aiverse::render::float3;
    std::vector<aiverse::render::StaticShadowGeometry::Triangle> triangles;
    std::vector<float3> albedos;
    std::uint32_t paint(float3 albedo) { albedos.push_back(albedo); return std::uint32_t(albedos.size()-1); }
    void add(float3 a, float3 b, float3 c, std::uint32_t surface) { aiverse::render::StaticShadowGeometry::Triangle t; t.a=a; t.b=b; t.c=c; t.surface=surface; triangles.push_back(t); }
};

struct Stage {
    /// Draw everything with Frame::sunClip as into the shadow map of the sun.
    std::function<void(gfx::Device&, const Frame&)> cast;
    /// Surfaces nearer than `reach` to a place (metres from the body's centre).
    std::function<void(Vec place, double reach, Solids&)> solids;
    /// Metres to what the eye looks at; the camera is set for it as a diver sets his own.
    std::function<double(const Frame&)> ahead;
    /// Height of the ground in a direction over the radius of the body, in full detail; without it the sea's own coarse sheet of the bed.
    std::function<double(Vec)> bed;
};

/// The light of the lamp from surface to surface. One lattice of probes near what is looked at; it moves by whole cells and a probe keeps
/// its light until its new one has been traced, so neither a turn of the lamp nor a stroke of the swimmer makes it flicker.
class LampBounce {
public:
    using float3=aiverse::render::float3;
    using Light=aiverse::render::GiMovingLight;
    static constexpr int kWide=12, kTall=8, kCount=kWide*kWide*kTall;
    /// at: the lamp, metres from the body's centre; to: where it looks. half: metres at which it has half the light of its start.
    struct Lamp { Vec at, to; float3 colour; double cosInner=.96, cosOuter=.62, half=3.5, reach=24; };

    void init(gfx::Device& dev) {
        gfx::TextureDesc d; d.width=384; d.height=kCount/128; d.format=gfx::PixelFormat::RGBA32F; d.filter=gfx::Filter::Nearest; d.label="lamp bounce"; sheet_=dev.createTexture(d);
        goal_.assign(kCount,{}); now_=goal_;
    }
    void shutdown(gfx::Device& dev) { drop(dev,sheet_); home_=false; }
    gfx::TextureHandle sheet() const { return sheet_; }
    bool on() const { return home_; }
    void off() { home_=false; std::fill(now_.begin(),now_.end(),Probe{}); goal_=now_; }

    /// middle: of what is looked at. budget: milliseconds of tracing.
    void follow(gfx::Device& dev, Vec middle, const Lamp& lamp, const std::function<void(Vec,double,Solids&)>& solids, double dt, double budget, bool instant) {
        if (!sheet_.valid()) return;
        if (!home_ || planet::length(middle-origin_)>500) {
            origin_=middle; y_=planet::normalize(middle); x_=planet::normalize(std::fabs(y_.y)>.9999 ? Vec{0,0,1} : planet::cross({0,1,0},y_)); z_=planet::cross(x_,y_);
            std::fill(now_.begin(),now_.end(),Probe{}); goal_=now_; home_=true; at_[0]=INT32_MIN; age_=1e9;
        }
        const auto began=std::chrono::steady_clock::now();
        const Vec m=local(middle); const int want[3]={int(std::lround(m.x/kCell))-kWide/2,int(std::lround(m.y/kCell))-kTall/2,int(std::lround(m.z/kCell))-kWide/2};
        const bool far=at_[0]==INT32_MIN || std::max({std::abs(want[0]-at_[0]),std::abs(want[1]-at_[1]),std::abs(want[2]-at_[2])})>1;
        const bool idle=at_[0]==INT32_MIN || !cpu_.scheduler().pending(); age_+=dt;
        // Things arrive while one is there already: the surfaces are asked again now and then.
        if (far && (idle || instant)) { move(want); build(lamp.half,solids); shine(lamp); }
        else if (idle && age_>4 && build(lamp.half,solids)) shine(lamp);
        else if (idle && differs(lamp)) shine(lamp);
        const auto until=std::chrono::steady_clock::now()+std::chrono::duration<double,std::milli>(budget);
        while (cpu_.scheduler().pending()) {
            fresh_.clear(); cpu_.update(24,{0,0,0},&fresh_); if (fresh_.empty()) break;
            for (auto i:fresh_) goal_[i]=cpu_.coefficient(i);
            if (!instant && std::chrono::steady_clock::now()>=until) break;
        }
        const float k=instant ? 1.f : float(1-std::exp(-dt/.18));
        for (std::size_t i=0;i<now_.size();++i) for (int c=0;c<3;++c) { auto& a=now_[i].irradiance[std::size_t(c)]; const auto& b=goal_[i].irradiance[std::size_t(c)]; a.x+=(b.x-a.x)*k; a.y+=(b.y-a.y)*k; a.z+=(b.z-a.z)*k; a.w+=(b.w-a.w)*k; }
        gfx::TextureUploadDesc u; u.width=384; u.height=kCount/128; u.rowPitchBytes=384*16; u.slicePitchBytes=u.rowPitchBytes*u.height; u.data=now_.data(); dev.updateTextureRegion(sheet_,u);
        spent_=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-began).count();
    }
    /// For the shader: the corner of the lattice from the eye and its three axes.
    void place(Vec eye, float4 out[4]) const {
        const Vec o=origin_+(x_*at_[0]+y_*at_[1]+z_*at_[2])*kCell-eye;
        out[0]=pack(o,home_ ? 1/kCell : 0); out[1]=pack(x_); out[2]=pack(y_); out[3]=pack(z_);
    }
    int triangles() const { return triangles_; }
    /// Milliseconds of the last frame, probes still to be traced.
    double spent() const { return spent_; }
    std::size_t waiting() const { return cpu_.scheduler().pending(); }

private:
    using Probe=aiverse::render::GiDynamicCoefficient;
    static_assert(sizeof(Probe)==48);
    static constexpr double kCell=1.05;             // metres between probes
    aiverse::render::GiDynamicProbeReference cpu_;
    std::shared_ptr<const aiverse::render::GiChunkedGeometrySnapshot> scene_;
    std::vector<Probe> goal_, now_; std::vector<std::uint32_t> fresh_;
    gfx::TextureHandle sheet_; Vec origin_, x_, y_, z_; bool home_=false; int at_[3]{INT32_MIN,0,0}, triangles_=0; double age_=0, unit_=1, spent_=0; std::uint64_t revision_=0; Lamp shone_;

    Vec local(Vec p) const { const Vec d=p-origin_; return {planet::dot(d,x_),planet::dot(d,y_),planet::dot(d,z_)}; }
    void move(const int want[3]) {
        std::vector<Probe> a(kCount), b(kCount); const bool was=at_[0]!=INT32_MIN;
        for (int z=0;z<kWide;++z) for (int y=0;y<kTall;++y) for (int x=0;x<kWide;++x) {
            const int i=was ? std::clamp(x+want[0]-at_[0],0,kWide-1) : x, j=was ? std::clamp(y+want[1]-at_[1],0,kTall-1) : y, k=was ? std::clamp(z+want[2]-at_[2],0,kWide-1) : z;
            const auto to=std::size_t(x+kWide*(y+kTall*z)), from=std::size_t(i+kWide*(j+kTall*k)); a[to]=now_[from]; b[to]=goal_[from]; }
        now_.swap(a); goal_.swap(b); std::copy(want,want+3,at_);
    }
    // The engine's lamp fades as 1/(1+d*d): in units of `half` that is the lamp of the shader.
    bool build(double half, const std::function<void(Vec,double,Solids&)>& solids) {
        age_=0; Solids s; const Vec c{(at_[0]+kWide*.5)*kCell,(at_[1]+kTall*.5)*kCell,(at_[2]+kWide*.5)*kCell}, mid=origin_+x_*c.x+y_*c.y+z_*c.z;
        if (solids) solids(mid,kWide*kCell*.75,s);
        const int n=int(s.triangles.size()); if (n==triangles_ && scene_ && cpu_.scheduler().size()==std::size_t(kCount) && unit_==half && built_[0]==at_[0] && built_[1]==at_[1] && built_[2]==at_[2]) return false;
        triangles_=n; unit_=half; std::copy(at_,at_+3,built_);
        const auto put=[&](float3& p) { const Vec q{p.x,p.y,p.z}; p={float((planet::dot(q,x_)+c.x)/half),float((planet::dot(q,y_)+c.y)/half),float((planet::dot(q,z_)+c.z)/half)}; };
        for (auto& t:s.triangles) for (auto* p:{&t.a,&t.b,&t.c}) put(*p);
        cpu_.configure({float(at_[0]*kCell/half),float(at_[1]*kCell/half),float(at_[2]*kCell/half)},float(kCell/half),kWide,kTall,kWide,48,float(9/half));
        if (n) { aiverse::render::GiChunkedGeometryBuilder all; all.replace(1,std::move(s.triangles),std::move(s.albedos)); scene_=std::make_shared<const aiverse::render::GiChunkedGeometrySnapshot>(all.publish()); cpu_.setTraceGeometry(scene_->traceView(),++revision_); }
        else { scene_.reset(); std::fill(goal_.begin(),goal_.end(),Probe{}); }
        return true;
    }
    int built_[3]{INT32_MIN,0,0};
    bool differs(const Lamp& l) const {
        const double d=std::max(planet::length(l.at-shone_.at),0.), turn=planet::dot(l.to,shone_.to), a=l.colour.y, b=shone_.colour.y;
        return d>.12 || turn<.9995 || std::fabs(a-b)>.04*std::max(a,b);
    }
    void shine(const Lamp& l) {
        shone_=l; Light q; q.key=1; const Vec p=local(l.at); q.position={float(p.x/unit_),float(p.y/unit_),float(p.z/unit_)};
        const Vec t=planet::normalize({planet::dot(l.to,x_),planet::dot(l.to,y_),planet::dot(l.to,z_)}); q.direction={float(t.x),float(t.y),float(t.z)};
        q.color=l.colour; q.intensity=1; q.radius=float(l.reach/unit_); q.cosInner=float(l.cosInner); q.cosOuter=float(l.cosOuter);
        cpu_.setLights({q});
    }
};

/// The map of what the lamp sees, the sheet of the glow, the block U4 of the shaders.
class Lamp {
public:
    static constexpr double kNear=.25, kFar=40, kHalf=.96;     // metres; half the opening of the map, radians: a little more than the cone of light
    bool init(gfx::Device& dev, const std::string& light, int slots, int depthSlot, bool phone) {
        phone_=phone; size_=phone ? 768 : 2048; slots_=slots; depthSlot_=depthSlot;
        map(dev,4); bounce.init(dev);
        return depth_.valid() && glow_.init(dev,"lamp glow",{light+(phone ? "#define GLOW 7\n" : "#define GLOW 20\n")+kGlow,slots,5});
    }
    const std::string& error() const { return glow_.error(); }
    LampBounce bounce;

    /// Draws the map. at: the lamp from the eye, to: where it looks, both in the axes of the body.
    template<class Own> void shadow(gfx::Device& dev, const Frame& f, Vec at, Vec to, Vec up, const Stage& stage, const Own& own, double size) {
        using aiverse::render::mat4; const double unit=f.unit;
        const auto p=f.toSceneAxis(at*(1/unit)), t=f.toSceneAxis(to), u=f.toSceneAxis(up);
        Frame g=f; g.sunClip=mat4::perspective(float(2*kHalf),1,float(kNear/unit),float(kFar/unit),dev.info().clipDepthZeroToOne)*mat4::lookAt(p,p+t,u);
        if (side_<size_) map(dev,size_);
        gfx::RenderTargetPassDesc r; r.depth.texture=depth_;
        if ((good_=depth_.valid() && dev.beginRenderTargets(r))) { if (stage.cast) stage.cast(dev,g); own(g); dev.endPass(); }
        mat4 turn; const Vec body[3]={{1,0,0},{0,1,0},{0,0,1}};
        for (int c=0;c<3;++c) { const auto v=f.toSceneAxis(body[c]); turn.at(0,c)=v.x; turn.at(1,c)=v.y; turn.at(2,c)=v.z; }
        const auto m=g.sunClip*turn; std::copy(m.m,m.m+16,u_.clip);
        ++frame_; u_.map={float(kNear),float(kFar),good_ ? float(std::tan(kHalf)) : 0.f,float(size)}; u_.more={float(frame_%64)*.618034f,0,0,0};
    }
    /// The sheet of the glow, a third of the picture. bind() gives the textures and blocks of the shader's head.
    void glow(gfx::Device& dev, int w, int h, const std::function<void()>& bind) {
        const int k=phone_ ? 4 : 3; w=std::max(w/k,8); h=std::max(h/k,8);
        if (w!=w_ || h!=h_ || !sheet_.valid()) { drop(dev,sheet_); sheet_=target(dev,w_=w,h_=h,gfx::PixelFormat::RGBA16F,false,"lamp glow"); }
        if (!openTargets(dev,{sheet_},true,false)) return;
        glow_.use(dev); bind(); dev.draw(3); dev.endPass();
    }
    void set(Vec eye) { bounce.place(eye,u_.gi); }
    /// The map on its slot and the block U4.
    void bind(gfx::Device& dev) const { dev.setTexture(depthSlot_,depth_); dev.setUniforms(4,&u_,sizeof(u_)); }
    gfx::TextureHandle sheet() const { return sheet_; }
    /// The map takes 16 MB, so it is there only after the first dive and until its body is left.
    void rest(gfx::Device& dev) { if (side_>4) map(dev,4); drop(dev,sheet_); good_=false; u_.map.z=0; }
    void shutdown(gfx::Device& dev) { bounce.shutdown(dev); drop(dev,depth_); drop(dev,sheet_); glow_.shutdown(dev); }

    /// Head for every shader in the light of the lamp, before lampOn(): the map and what stands before it.
    static std::string glsl(int depthSlot, bool phone) {
        return "uniform highp sampler2D tex"+std::to_string(depthSlot)+";\n#define LAMP_MAP tex"+std::to_string(depthSlot)+(phone ? "\n#define LAMP_PLAIN\n" : "\n#define SEEK 9\n#define SOFT 16\n")+kSeen;
    }

private:
    struct Block { float clip[16]; float4 map, more, gi[4]; } u_{};
    void map(gfx::Device& dev, int side) {
        drop(dev,depth_); gfx::TextureDesc d; d.width=d.height=side_=side; d.format=gfx::PixelFormat::Depth; d.filter=gfx::Filter::Nearest; d.renderTarget=true; d.label="lamp shadow"; depth_=dev.createTexture(d);
    }
    int side_=0;
    gfx::TextureHandle depth_, sheet_; Program glow_; int size_=1024, slots_=0, depthSlot_=0, w_=0, h_=0; std::uint32_t frame_=0; bool phone_=false, good_=false;

    static constexpr const char* kSeen=R"(
layout(std140) uniform U4 { mat4 kClip; vec4 kMap,kMore,kGi[4]; };
// map: near, far, tangent of half the opening (0: no map), radius of the lamp's face, all in metres; more.x: turns the noise from frame to frame; gi: corner and one over a cell, axes
float lampBack(vec2 u){ float z=textureLod(LAMP_MAP,u,0.).r; return kMap.x*kMap.y/(kMap.y-z*(kMap.y-kMap.x)); }
vec3 lampMap(vec3 p){ vec4 q=kClip*vec4(p/lUnit.x,1.); return q.w<=0.?vec3(-1.,-1.,0.):vec3(q.xy/q.w*.5+.5,q.w*lUnit.x); }
bool offMap(vec3 q){ return any(lessThan(q.xy,vec2(.002)))||any(greaterThan(q.xy,vec2(.998))); }
// One look: for the water and for what is small.
float lampSees(vec3 p){ if(kMap.z<=0.) return 1.; vec3 q=lampMap(p); return offMap(q)||lampBack(q.xy)>q.z-.02?1.:0.; }
// The lamp has a face, so a shadow is sharp where it begins and soft far from what throws it.
float lampShade(vec3 p,vec3 N,vec3 l,float j){ if(kMap.z<=0.) return 1.; float texel=2.*kMap.z/float(textureSize(LAMP_MAP,0).x), r=length(lLamp.xyz-p); p+=N*(r*texel*mix(3.,1.2,max(dot(N,l),0.))+.003); vec3 q=lampMap(p); if(offMap(q)) return 1.;
#ifdef LAMP_PLAIN
  // Four looks across the face of the lamp, as if what throws the shadow stood an eighth of the way off.
  float a=j*6.2832, R=max(kMap.w*.14/(2.*kMap.z*q.z),texel*.65/kMap.z), z=q.z-(.006+q.z*texel*2.4); vec2 u=vec2(cos(a),sin(a))*R, v=vec2(-u.y,u.x)*.6;
  return dot(step(vec4(z),vec4(lampBack(q.xy+u),lampBack(q.xy-u),lampBack(q.xy+v),lampBack(q.xy-v))),vec4(.25));
#else
  float wide=1./(2.*kMap.z*q.z), turn=j*6.2832, front=0., n=0., bias=.004+q.z*texel*1.2;
  for(int i=0;i<SEEK;i++){ float k=(float(i)+.5)/float(SEEK), a=turn+float(i)*2.39996, z=lampBack(q.xy+vec2(cos(a),sin(a))*sqrt(k)*kMap.w*wide*2.2); if(z<q.z-bias*2.){ front+=z; n+=1.; } }
  if(n<.5) return 1.; front/=n; float R=max(kMap.w*(q.z-front)/front*wide,texel*.65/kMap.z), open=0.;
  // Along the surface itself the way from the lamp changes too: this is no shadow.
  vec3 X=vec3(kClip[0][0],kClip[1][0],kClip[2][0]), Y=vec3(kClip[0][1],kClip[1][1],kClip[2][1]); vec2 g=vec2(dot(X,N),dot(Y,N))*(2.*kMap.z*kMap.z*lUnit.x); float face=min(dot(N,p-lLamp.xyz)/q.z,-.08);
  for(int i=0;i<SOFT;i++){ float k=(float(i)+.5)/float(SOFT), a=turn+1.7+float(i)*2.39996, w=sqrt(k)*R, side=w/wide; vec2 v=vec2(cos(a),sin(a))*w; float z=q.z*face/min(face+dot(g,v),-.02); if(lampBack(q.xy+v)>clamp(z,q.z-side*2.,q.z+side)-bias-side*.25) open+=1.; }
  return open/float(SOFT);
#endif
}
)";
    // What is right before the glass is out of the light of a torch held beside it.
    // Water throws a little back towards the lamp, evenly, and bits in it do more. The way of the light: lamp, water, eye.
    static constexpr const char* kGlow=R"(
in vec2 vUv;
void main(){ vec3 d=lensRay(vUv), L=vec3(0.), l; float t=min(groundFar(vUv,d),1e4), e=min(t,24.), j=fract(ign()+kMore.x);
  for(int i=0;i<GLOW;i++){ float k=(float(i)+j)/float(GLOW), r=e*k*k; vec3 q=d*r, I=lampOn(q,l); I.r=min(I.r,I.g); float c=dot(d,l); float n=dot(q-lLamp.xyz,q-lLamp.xyz); vec3 T=exp(-uLost.rgb*r)*2.*e*k/float(GLOW)*4./((1.+n)*(1.+.22*n))*smoothstep(.15,1.3,r); L+=min(lTint.rgb,lTint.ggb)*exp(-uLost.rgb*sqrt(n))*lLamp.w*.55*T; if(max(I.g,I.b)<1e-5) continue; L+=.5*I*T*(1.+n*lTint.w)*(lampSees(q)*(.75+.25*c*c)); }
  o=vec4(L,min(t,1e3)); }
)";
public:
    // For the picture: the glow without a step at the edges of things, and the light from the neighbours of a place.
    static constexpr const char* kGather=R"(
#ifdef LAMP_PLAIN
vec3 glowAt(vec2 uv,float t){ return textureLod(LAMP_GLOW,uv,0.).rgb; }
vec3 thrownOn(vec3 p,vec3 N){ return vec3(0.); }
#else
vec3 glowAt(vec2 uv,float t){ vec2 z=vec2(textureSize(LAMP_GLOW,0)), q=uv*z-.5, f=floor(q); q-=f; vec3 s=vec3(0.); float n=1e-5; for(int y=-1;y<=2;y++) for(int x=-1;x<=2;x++){ vec2 a=vec2(float(x),float(y)); vec4 g=texelFetch(LAMP_GLOW,clamp(ivec2(f+a),ivec2(0),ivec2(z)-1),0); vec2 b=max(1.-abs(a-q)*.5,0.); float w=b.x*b.y/(.03+abs(g.a-min(t,1e3))/max(t,.1)); s+=g.rgb*w; n+=w; } return s/n; }
vec3 giRow(int i,vec4 n){ ivec2 a=ivec2((i%128)*3,i/128); return max(vec3(dot(texelFetch(LAMP_GI,a,0),n),dot(texelFetch(LAMP_GI,a+ivec2(1,0),0),n),dot(texelFetch(LAMP_GI,a+ivec2(2,0),0),n)),vec3(0.)); }
// Eight probes round the place; one behind the surface says nothing about its front.
vec3 thrownOn(vec3 p,vec3 N){ if(kGi[0].w<=0.) return vec3(0.); vec3 n=vec3(dot(N,kGi[1].xyz),dot(N,kGi[2].xyz),dot(N,kGi[3].xyz)), o3=p-kGi[0].xyz, c=vec3(dot(o3,kGi[1].xyz),dot(o3,kGi[2].xyz),dot(o3,kGi[3].xyz))*kGi[0].w-.5+n*.35; const vec3 S=vec3(12.,8.,12.);
  vec3 e=min(c+.5,S-.5-c); float in1=clamp(min(e.x,min(e.y,e.z)),0.,1.); if(in1<=0.) return vec3(0.); c=clamp(c,vec3(0.),S-1.001); vec3 b=floor(c), f=c-b, s=vec3(0.); float sum=1e-4;
  for(int i=0;i<8;i++){ vec3 k=vec3(float(i&1),float((i>>1)&1),float(i>>2)), w3=mix(1.-f,f,k); float w=w3.x*w3.y*w3.z; vec3 to=b+k-c+n*.35; w*=.03+pow(max(dot(normalize(to+n*1e-3),n)*.5+.5,0.),2.); ivec3 g=ivec3(b+k); s+=giRow(g.x+12*(g.y+8*g.z),vec4(1.,n))*w; sum+=w; }
  return s*(1.35*in1/sum); }      // the engine traces one bounce; the later ones add about a third
#endif
)";
};

} // namespace genesis::world
