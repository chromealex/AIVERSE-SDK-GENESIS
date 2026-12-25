#pragma once
// The floes for an eye in the water: a layer of the world viewer. Closed bodies grown by the workers (Keel.h) from the same ice as their
// tops (Pack.h), with one line where the two sides meet: Pack leaves the water to this layer once whole(). Over the water their part
// below it is seen through the waves. Asked for when the eye comes down to an icy sea. It stands before the sea, which adds the water before the ice.
#include "Ice.h"
#include "Keel.h"
#include "Volume.h"
#include <algorithm>
#include <functional>
#include <unordered_map>

namespace genesis::world {

class Floes final : public Layer {
public:
    /// GLSL that knows the air in the axes of the scene (airGlsl of Air.h) and how many textures it takes from slot 0; bind() sets them and its blocks. U0 is ours. sunk: the eye is under the water.
    struct Hooks { std::string glsl; int textures=0; std::function<void(gfx::Device&, const Frame&)> bind; std::function<bool()> sunk; };
    explicit Floes(Hooks h) : h_(std::move(h)) {}
    const char* name() const override { return "floes"; }
    /// The body with a sea that is loaded; -1: none.
    /// The ice has become another: all of it is asked for anew.
    void thaw(gfx::Device& dev) { const int b=body_; if (b<0) return; body_=-1; set(dev,b); }
    void set(gfx::Device& dev, int body) { if (body==body_) return; for (auto& [k,b]:beds_) free(dev,b); beds_.clear(); draw_.clear(); wish_.clear(); body_=body; }
    int parts() const { return int(draw_.size()); }
    /// All around the eye has come, coarse or fine: no other layer has to show the floes to a diver.
    bool whole() const { return under_ && ringed_; }
    const std::string& error() const { return error_; }

    bool init(gfx::Device& dev) override {
        const std::string head=std::string(kPlaceGlsl)+kBlock, f=std::string(kBlock)+h_.glsl+kIceGlsl+kLit;
        const auto make=[&](const std::string& v, const std::string& p, int textures, int blocks, const char* label, bool sheet, bool depth=false) {
            gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=p.c_str(); s.textureSlots=textures; s.uniformSlots=blocks; s.label=label;
            gfx::PipelineDesc d; d.shader=dev.createShader(s); if (!d.shader.valid()) { error_=std::string(label)+": "+dev.lastError(); return gfx::PipelineHandle{}; } shaders_.push_back(d.shader);
            d.stride=sizeof(Keel); d.indexType=gfx::IndexType::UInt16; d.cull=gfx::CullMode::None; d.label=label; d.attrCount=2;
            d.attrs[0]={0,gfx::VertexFormat::Float4,0}; d.attrs[1]={1,gfx::VertexFormat::UByte4N,16};
            if (sheet) { d.colorFormat=gfx::PixelFormat::RGBA16F; d.colorAttachmentCount=2; d.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; }
            if (depth) { d.depthOnly=true; d.depthBiasConstant=2; d.depthBiasSlope=2.5f; }
            const auto h=dev.createPipeline(d); if (!h.valid()) error_=std::string(label)+": "+dev.lastError(); return h; };
        lit_=make(head+h_.glsl+kVertex,f,h_.textures,3,"floes from below",false); bare_=make(head+kVertexBare,std::string(kBlock)+kSheet,0,1,"floes from below, sheet",true);
        cast_=make(std::string(kBlock)+kCast,"void main(){}\n",0,1,"floes, shade",false,true);
        return lit_.valid() && bare_.valid() && cast_.valid();
    }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return;
        now_=f.seconds; ringed_=true; draw_.clear(); wish_.clear(); wanted_=have_=0; const double high=planet::length(f.eye)-f.radius;
        // The small things count from a place near by, or floats would lose them; moved seldom, by whole periods of iceInside().
        if (planet::length(f.eye-from_)>3000) { const auto whole=[](double v) { return std::round(v/64)*64; }; from_={whole(f.eye.x),whole(f.eye.y),whole(f.eye.z)}; }
        if (high<kAsk && high>-kReach) {
            const Lens lens=Lens::of(f); const double pixel=2*lens.wide[1]/f.height; const int first=level(f.radius,kWidest); double a, b; const int face=planet::faceOf(planet::normalize(f.eye),a,b);
            const double across=2*std::ldexp(1.0,-first), side=planet::Tile{0,first,0,0}.side(f.radius); const int n=1<<first, r=int(std::ceil(kReach/side)), x0=int((a+1)/across), y0=int((b+1)/across);
            for (int y=y0-r;y<=y0+r;++y) for (int x=x0-r;x<=x0+r;++x) {
                planet::Tile t{face,first,x,y};
                if (x<0 || y<0 || x>=n || y>=n) { double p, q; const int other=planet::faceOf(planet::onFace(face,-1+(x+.5)*across,-1+(y+.5)*across),p,q); if (other==face) continue; t={other,first,std::clamp(int((p+1)/across),0,n-1),std::clamp(int((q+1)/across),0,n-1)}; }
                walk(f,lens,pixel,t);
            }
            under_=high<kShow; if (!under_) draw_.clear();
        } else under_=false;
        if (beds_.size()>600) for (auto i=beds_.begin();i!=beds_.end();) { if (now_-i->second.seen<5) { ++i; continue; } free(dev,i->second); i=beds_.erase(i); }
    }
    void wants(std::vector<Want>& out) override { for (const auto& w:wish_) out.push_back(w); wish_.clear(); }
    void give(gfx::Device& dev, int body, const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) override {
        if (body!=body_) return;
        Bed& b=beds_[key(t)]; if (b.ready) return;
        b.ready=true; b.seen=now_; Keels::Head h; constexpr std::size_t grid=Keels::kGrid*2; if (size<sizeof h+grid) return;
        std::memcpy(&h,bytes,sizeof h); if (size!=sizeof h+grid+h.points*sizeof(Keel)+h.all*std::size_t(2)) return;
        b.middle={h.middle[0],h.middle[1],h.middle[2]}; b.below=h.below; b.all=h.all; b.low.resize(Keels::kGrid); std::memcpy(b.low.data(),bytes+sizeof h,grid); bytes+=sizeof h+grid;
        gfx::BufferDesc d; d.size=h.points*sizeof(Keel); d.data=bytes; d.label="floes"; b.points=dev.createBuffer(d);
        d.type=gfx::BufferType::Index; d.data=bytes+d.size; d.size=h.all*std::size_t(2); b.index=dev.createBuffer(d);
    }

    void cast(gfx::Device& dev, const Frame& f) const { if (f.body==body_) all(dev,f,cast_,f.sunClip,false); }
    /// How deep the floe over a place hangs, metres over the still sea, below zero. False: open water, or not known yet.
    bool low(Vec direction, double radius, double& out) const {
        double a, b; const int face=planet::faceOf(direction,a,b); a=(a+1)/2; b=(b+1)/2; const Bed* best=nullptr; int level_=0;
        for (int l=level(radius,kWidest);l<26;++l) { const double k=std::ldexp(1.0,l); const auto i=beds_.find(key({face,l,int(a*k),int(b*k)})); if (i==beds_.end() || !i->second.ready) break; best=&i->second; level_=l; }
        if (!best || best->low.empty()) return false;
        const double k=std::ldexp(1.0,level_)*Keels::kSide; const int i=int(std::lround(a*k-std::floor(a*k/Keels::kSide)*Keels::kSide)), j=int(std::lround(b*k-std::floor(b*k/Keels::kSide)*Keels::kSide)); const auto v=best->low[std::size_t(j*(Keels::kSide+1)+i)];
        out=v*-.01; return v>0;
    }

    void sheet(gfx::Device& dev, const Frame& f, const aiverse::render::mat4& clip) override { if (f.body==body_) all(dev,f,bare_,clip,false); }
    void opaque(gfx::Device& dev, const Frame& f) override {
        if (f.body==body_) all(dev,f,lit_,f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view(),true);
    }
    int host() const override { return body_; }
    double ready() const override { return wanted_ ? double(have_)/wanted_ : 1; }
    void shutdown(gfx::Device& dev) override {
        set(dev,-1); for (auto* p:{&lit_,&bare_,&cast_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; }
        for (auto s:shaders_) dev.destroyShader(s);
        shaders_.clear();
    }

private:
    // Metres: how far they are drawn, for the water hides the rest; under what height of the eye they are asked for and drawn; steps of the coarsest and the finest mesh. Pixels of a step.
    static constexpr double kReach=220, kAsk=25, kShow=6, kWidest=2, kFinest=.07, kPixels=8;
    struct Bed { std::vector<std::int16_t> low; Vec middle; gfx::BufferHandle points, index; std::uint32_t below=0, all=0; bool ready=false; double seen=0; };
    struct Uniforms { float clip[16]; float4 x, y, z, at, near_; };     // columns: the body's axes in the scene; w: step, a pixel at one metre, metres in a scene unit. near_: the middle, from from_
    static int level(double radius, double step) { return std::max(0,int(std::ceil(std::log2(Keels::step(0,radius)/step)))); }
    static std::uint64_t key(const planet::Tile& t) { return std::uint64_t(t.face)<<59|std::uint64_t(t.level)<<54|std::uint64_t(t.x)<<27|std::uint64_t(t.y); }
    static void free(gfx::Device& dev, Bed& b) { for (auto* h:{&b.points,&b.index}) { if (h->valid()) dev.destroyBuffer(*h); *h={}; } }

    /// The tile or its four quarters; the coarse one stays until all four are there.
    void walk(const Frame& f, const Lens& lens, double pixel, const planet::Tile& t) {
        const Vec c=t.at(.5,.5)*f.radius; const double side=t.side(f.radius), d=std::max(planet::length(c-f.eye)-side*.75,0.0); if (d>kReach || !seen(f,lens,c,side*.75+6)) return;
        const double step=side/Keels::kSide; ++wanted_; if (!want(f,t,1/(d+1))) { ringed_=false; return; }
        ++have_;
        if (step>kFinest*2 && step>std::max(d,.5)*pixel*kPixels) {
            bool all=true; planet::Tile q[4]; for (int k=0;k<4;++k) { q[k]={t.face,t.level+1,2*t.x+(k&1),2*t.y+(k>>1)}; all&=want(f,q[k],1/(d+1)); }
            if (all) { for (const auto& k:q) walk(f,lens,pixel,k); return; }
            ++wanted_;
        }
        const Bed& b=beds_[key(t)]; if (b.points.valid() && b.index.valid()) draw_.push_back({&b,step});
    }
    static bool seen(const Frame& f, const Lens& lens, Vec c, double reach) {
        const Vec d=c-f.eye; const double back=-planet::dot(lens.z,d); if (back<-reach) return false;
        for (int i=0;i<2;++i) { const double w=lens.wide[i]; if (std::fabs(planet::dot(i ? lens.y : lens.x,d)-double(lens.wide[2+i])*w*back)-w*back>reach*std::sqrt(1+w*w)) return false; }
        return true;
    }
    bool want(const Frame& f, const planet::Tile& t, double weight) { Bed& b=beds_[key(t)]; b.seen=now_; if (!b.ready) wish_.push_back({f.body,t,weight}); return b.ready; }

    void all(gfx::Device& dev, const Frame& f, gfx::PipelineHandle pipe, const aiverse::render::mat4& clip, bool lit) const {
        if (draw_.empty() || !under_ || !pipe.valid()) return;
        dev.setPipeline(pipe); if (lit && h_.bind) h_.bind(dev,f);
        const bool sunk=(h_.sunk && h_.sunk()) || whole(); Uniforms u{}; std::copy(clip.m,clip.m+16,u.clip);
        const auto axis=[&](Vec v, double w) { const auto q=f.toSceneAxis(v); return float4{q.x,q.y,q.z,float(w)}; };
        u.y=axis({0,1,0},2*std::tan(double(f.camera.fovY)*.5)/f.height); u.z=axis({0,0,1},f.unit);
        for (const auto& s:draw_) {
            const auto at=f.toScene(s.bed->middle); u.x=axis({1,0,0},s.step); u.at={at.x,at.y,at.z,0}; u.near_=pack(s.bed->middle-from_);
            dev.setUniforms(0,&u,sizeof(u)); dev.setVertexBuffer(s.bed->points); dev.setIndexBuffer(s.bed->index); dev.drawIndexed(sunk ? s.bed->all : s.bed->below);
        }
    }

    struct Shown { const Bed* bed; double step; };
    Hooks h_; int body_=-1; bool under_=false, ringed_=false; double now_=0; Vec from_; int wanted_=0, have_=0;
    std::unordered_map<std::uint64_t,Bed> beds_; std::vector<Shown> draw_; std::vector<Want> wish_;
    gfx::PipelineHandle lit_, bare_, cast_; std::vector<gfx::ShaderHandle> shaders_; std::string error_;

    static constexpr const char* kBlock="layout(std140) uniform U0 { mat4 fClip; vec4 fX,fY,fZ,fAt,fNear; };\n#define F_STEP fX.w\n#define F_PIXEL fY.w\n#define F_UNIT fZ.w\n";
    static constexpr const char* kVertexBare=R"(
layout(location=0) in vec4 aKeel; layout(location=1) in vec4 aNormal; out float vLow;
void main(){ vLow=aKeel.w; gl_Position=fClip*vec4(place(fAt.xyz+(fX.xyz*aKeel.x+fY.xyz*aKeel.y+fZ.xyz*aKeel.z)/F_UNIT),1.); }
)";
    static constexpr const char* kCast=R"(
layout(location=0) in vec4 aKeel; layout(location=1) in vec4 aNormal;
void main(){ gl_Position=fClip*vec4(fAt.xyz+(fX.xyz*aKeel.x+fY.xyz*aKeel.y+fZ.xyz*aKeel.z)/F_UNIT,1.); }
)";
    static constexpr const char* kSheet=R"(
in float vLow; layout(location=0) out vec4 o; layout(location=1) out vec4 oMarks;
void main(){ o=vec4(.30,.50,.56,min(vLow,-.004)); oMarks=vec4(0.); }
)";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec4 aKeel; layout(location=1) in vec4 aNormal; out vec3 vAt,vNormal,vPos,vSun,vSky; out float vLow,vTop;
void main(){ vAt=fNear.xyz+aKeel.xyz; vNormal=aNormal.xyz*(255./127.)-1.; vLow=aKeel.w; vTop=aNormal.w; vPos=fAt.xyz+(fX.xyz*aKeel.x+fY.xyz*aKeel.y+fZ.xyz*aKeel.z)/F_UNIT; gl_Position=fClip*vec4(place(vPos),1.);
  float mu=normalize(vPos*F_UNIT+aEye.xyz).y*aTo.y+dot(normalize(vPos*F_UNIT+aEye.xyz).xz,aTo.xz); vSun=airSunAt(aSize.x+1.,mu)*max(mu,0.)*cloudLit(vPos,1.); vSky=airSky(mu); }
)";
    // Daylight comes through the ice: thin ledges glow, keels are dark, and the water itself lights them from below and the side.
    static constexpr const char* kLit=R"(
in vec3 vAt,vNormal,vPos,vSun,vSky; in float vLow,vTop; layout(location=0) out vec4 o;
void main(){ mat3 m=mat3(fX.xyz,fY.xyz,fZ.xyz); vec3 G=normalize(vNormal), V=-normalize(vPos)*m, up=normalize(vPos*F_UNIT+aEye.xyz)*m, bump=vec3(0.); float dist=length(vPos)*F_UNIT, pixel=dist*F_PIXEL/max(abs(dot(G,V)),.25), thick=mix(-vLow,.25+max(vLow+.5,0.)*.6,vTop), bulge=0.;
  // Melt has washed the ice into cups; smaller and smaller, where the mesh is too coarse for them.
  for(int k=0;k<5;k++){ float l=k==0?2.1:k==1?.83:k==2?.31:k==3?.12:.045, on=smoothstep(2.,5.,l/pixel); if(on<=0.) break; vec4 n=iceNoise(vAt/l+float(k)*7.3,uint(941+k)); float a=k<3?.30:.16; bump+=sign(n.x)*n.yzw*a*on*1.5; bulge+=(abs(n.x)-.3)*l*.45*on; }
  vec3 N=normalize(G-(bump-G*dot(bump,G))*.8); thick=max(thick+bulge,.05);
  float blot=iceNoise(vAt*.23,951u).x+.5*iceNoise(vAt*.9,952u).x*smoothstep(2.,5.,1.1/pixel); thick*=1.+.35*blot;
  vec3 through=vec3(.40,.60,.64)*exp(-thick*vec3(1.35,.78,.70))+vec3(.008,.024,.029)*exp(-thick*.12);
  float white=iceInside(vAt,up,pixel); through*=1.-.30*white*exp(-thick*.4);
  vec3 E=(vSun+vSky)*.3183, side=vec3(.022,.085,.105)*(.55+.45*dot(N,-up))+vec3(.05,.13,.15)*(1.-abs(dot(N,up)));      // glow of the water around on the matte ice
  // The sun stands over one side: cups and keels turned to it are lit through less ice.
  vec3 S=aTo.xyz*m; S=normalize(S-up*dot(S,up)*.8); float relief=clamp(1.+1.5*dot(N-G,S)+.45*dot(G-up*dot(G,up),S),.25,2.2);
  vec3 L=E*(through+side*.5)*relief;
  // The foot and the cliff over it look up at the day: matte ice lit from before, over the water with nothing between.
  if(vTop>0.){ float wet=smoothstep(.15,-.25,vLow); vec3 d=aTo.xyz*m, c=mix(vec3(.62,.74,.78),vec3(.42,.60,.66),wet); L=mix(L,(c*(vSun*.3183*max(dot(N,d),0.)+vSky*.3183*(.55+.45*dot(N,up)))+E*through*.35)*(1.-.12*white),vTop); }
  o=vec4(rtsEncodeScene(L),1.); }
)";
};

} // namespace genesis::world
