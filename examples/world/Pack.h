#pragma once
// The ice of the sea from above, from orbit to the grains of its snow: a layer of the world viewer. The ground's tiles know nothing of it,
// under it lie the water and the bed. A tree of tiles of its own over the face of the still sea, grown by the workers (Rafts in Keel.h):
// from afar a tile carries the share of the water under ice, close by the floes, all from one map and one noise (planet/Ice.h).
//
// The sea comes first, and the ice is laid over it, so no wave comes through a floe; the ledge round a floe, a hand under the water, shines
// through as a veil. For an eye under the water the ice stands before the sea, with the keels of Floes.h. Add it after the sea.
#include <tuple>
#include "Ice.h"
#include "Keel.h"
#include "Volume.h"
#include <algorithm>
#include <functional>
#include <unordered_map>

namespace genesis::world {

class Pack final : public Layer {
public:
    /// GLSL that knows the air in the axes of the scene (airGlsl of Air.h) and how many textures it takes from slot 0; bind() sets them and its blocks. U0 is ours.
    /// sunk: true while the eye is under the water. dark: nothing of the surface is seen from there. below: another layer shows what of the floes is under the water.
    struct Hooks { std::string glsl; int textures=0; std::function<void(gfx::Device&, const Frame&)> bind; std::function<bool()> sunk, dark, below; };
    explicit Pack(Hooks h) : h_(std::move(h)) {}
    const char* name() const override { return "pack"; }
    /// The body with a sea that is loaded; -1: none.
    /// The ice has become another: all of it is asked for anew.
    void thaw(gfx::Device& dev) { const int b=body_; if (b<0) return; body_=-1; set(dev,b); }
    void set(gfx::Device& dev, int body) { if (body==body_) return; for (auto& [k,b]:beds_) free(dev,b); beds_.clear(); draw_.clear(); wish_.clear(); body_=body; }
    const std::string& error() const { return error_; }
    double coarse=1;        // how many times wider the steps of the mesh may be: two takes a quarter of the points
    bool lean=false;        // a phone, before init(): from orbit a short shader, and wider steps where leads are not seen any more. The whole of it took 27 of 77 ms at 20 000 km
    /// A phone rests at the planet: the program for the ice below may be built now, in the pictures of the next second, and not on the way down.
    void ready() { readies_=60; }
    int parts() const { return int(draw_.size()); }

    bool init(gfx::Device& dev) override {
        const std::string v=std::string(kPlaceGlsl)+kBlock+h_.glsl+kVertex, f=std::string(kBlock)+kPlaceGlsl+h_.glsl+kIceGlsl;
        const auto make=[&](const std::string& vertex, const std::string& p, int textures, int blocks, const char* label, int kind) {     // kind: 0 over the sea, 1 before it, 2 the sheet
            gfx::ShaderDesc s; s.glslVertex=vertex.c_str(); s.glslFragment=p.c_str(); s.textureSlots=textures; s.uniformSlots=blocks; s.label=label;
            gfx::PipelineDesc d; d.shader=dev.createShader(s); if (!d.shader.valid()) { error_=std::string(label)+": "+dev.lastError(); return gfx::PipelineHandle{}; } shaders_.push_back(d.shader);
            d.stride=sizeof(Raft); d.indexType=gfx::IndexType::UInt16; d.cull=gfx::CullMode::None; d.label=label; d.attrCount=4;
            d.attrs[0]={0,gfx::VertexFormat::Float4,0}; d.attrs[1]={1,gfx::VertexFormat::UByte4N,16}; d.attrs[2]={2,gfx::VertexFormat::UByte4N,20}; d.attrs[3]={3,gfx::VertexFormat::UByte4N,24};
            if (kind==0) d.blend=gfx::BlendMode::Premultiplied;
            if (kind==2) { d.colorFormat=gfx::PixelFormat::RGBA16F; d.colorAttachmentCount=2; d.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; }
            const auto h=dev.createPipeline(d); if (!h.valid()) error_=std::string(label)+": "+dev.lastError(); return h; };
        const auto slot=[&](int k) { return "tex"+std::to_string(h_.textures+k); }; const std::string ground="uniform highp sampler2D "+slot(0)+";\nuniform highp sampler2D "+slot(1)+";\n#define GROUND "+slot(0)+"\n#define SHEET "+slot(1)+"\n";
        over_=make(v,"#define OVER\n"+f+ground+kLit,h_.textures+2,3,"ice on the sea",0); lit_=make(v,f+kLit,h_.textures,3,"ledges of floes",1);
        if (lean) far_=make(v,"#define OVER\n#define FAR\n"+f+ground+kLit,h_.textures+2,3,"ice from orbit",0);
        bare_=make(std::string(kPlaceGlsl)+kBlock+kVertexBare,std::string(kBlock)+kSheet,0,1,"ledges of floes, sheet",2);
        std::vector<std::uint16_t> k; constexpr int N=Rafts::kSide, S=N+1;
        for (int j=0;j<N;++j) for (int i=0;i<N;++i) for (int q:{j*S+i,j*S+i+1,(j+1)*S+i+1,j*S+i,(j+1)*S+i+1,(j+1)*S+i}) k.push_back(std::uint16_t(q));
        gfx::BufferDesc b; b.type=gfx::BufferType::Index; b.size=k.size()*2; b.data=k.data(); b.label="pack"; index_=dev.createBuffer(b); count_=std::uint32_t(k.size());
        return over_.valid() && lit_.valid() && bare_.valid() && (!lean || far_.valid()) && index_.valid();
    }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return;
        now_=f.seconds; draw_.clear(); wish_.clear(); wanted_=have_=0; if (f.pixels<6) return;
        look(f);
        if (beds_.size()>900) for (auto i=beds_.begin();i!=beds_.end();) { if (now_-i->second.seen<5) { ++i; continue; } free(dev,i->second); i=beds_.erase(i); }
    }
    /// What a picture needs, into draw_ and wish_.
    void look(const Frame& f) {
        high_=std::max(planet::length(f.eye)-f.radius,.05); radius_=f.radius; const Lens lens=Lens::of(f); pixel_=std::max(2.0*lens.wide[1]/f.height*coarse*(orbit() ? std::clamp(high_/5e6,1.0,2.0) : 1),kFine);
        for (int face=0;face<6;++face) walk(f,lens,{face,0,0,0});
    }
    void wants(std::vector<Want>& out) override { for (const auto& w:wish_) out.push_back(w); wish_.clear(); }
    int ahead(gfx::Device&, const Frame& f, std::vector<Want>& out) override {
        if (f.body!=body_ || f.pixels<6 || sunk()) return 0;
        const auto was=std::tuple(high_,pixel_,wanted_,have_); auto draw=std::move(draw_); auto wish=std::move(wish_); draw_.clear(); wish_.clear(); wanted_=have_=0;
        look(f); const int all=wanted_; out.insert(out.end(),wish_.begin(),wish_.end()); draw_=std::move(draw); wish_=std::move(wish); std::tie(high_,pixel_,wanted_,have_)=was; return all;
    }
    void give(gfx::Device& dev, int body, const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) override {
        if (body!=body_) return;
        Bed& b=beds_[key(t)]; if (b.ready) return;
        b.ready=true; b.seen=now_; if (size!=24+sizeof(Raft)*Rafts::kCount) return;
        std::memcpy(&b.middle,bytes,24); b.high.resize(Rafts::kCount); b.share.resize(Rafts::kCount);
        for (std::size_t i=0;i<b.high.size();++i) { Raft r; std::memcpy(&r,bytes+24+i*sizeof r,sizeof r); b.high[i]=std::int16_t(std::clamp(r.up*100.f,-32000.f,32000.f)); b.share[i]=r.color[3]; b.iced|=r.color[3]>0; }
        gfx::BufferDesc d; d.size=size-24; d.data=bytes+24; d.label="pack"; b.points=dev.createBuffer(d);
    }
    /// Share of the sea under ice round a place, from tiles so coarse that floes are a share and not a shape; 0 where nothing is loaded.
    double share(Vec direction) const { int at=0; const Bed* b=find(direction,level(radius_,4000),at); return b && !b->share.empty() ? b->share[std::size_t(at)]/255. : 0; }
    /// Height of the floe over a place, metres over the still sea. False: open water, or not known yet.
    bool top(Vec direction, double& out) const {
        int at=0, l=0; const Bed* b=find(direction,30,at,&l); if (!b || b->share.empty() || Rafts::step(l,radius_)>4 || b->share[std::size_t(at)]<128) return false;
        out=b->high[std::size_t(at)]*.01; return true;
    }

    void sheet(gfx::Device& dev, const Frame& f, const aiverse::render::mat4& clip) override { if (f.body==body_ && sunk() && !(h_.dark && h_.dark()) && !(h_.below && h_.below())) all(dev,f,bare_,clip,1); }
    void opaque(gfx::Device& dev, const Frame& f) override { if (f.body==body_ && sunk() && !(h_.dark && h_.dark()) && !(h_.below && h_.below())) all(dev,f,lit_,view(dev,f),1); }
    void blend(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || sunk()) return;
        all(dev,f,orbit() ? far_ : over_,view(dev,f),0);
        if (orbit() && readies_>0 && !draw_.empty()) { --readies_; dev.setPipeline(over_); dev.drawIndexed(0,0,0,1); }      // nothing is drawn, the card gets its program
    }
    int host() const override { return body_; }
    double ready() const override { return wanted_ ? double(have_)/wanted_ : 1; }
    void shutdown(gfx::Device& dev) override {
        set(dev,-1); for (auto* p:{&over_,&lit_,&bare_,&far_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; }
        for (auto s:shaders_) dev.destroyShader(s);
        shaders_.clear(); if (index_.valid()) dev.destroyBuffer(index_); index_={};
    }

private:
    // Pixels of a step of the mesh; the finest step, metres; the smallest pixel at one metre that is served.
    static constexpr double kPixels=5, kFinest=.05, kFine=.0009;
    struct Bed { std::vector<std::int16_t> high; std::vector<std::uint8_t> share; Vec middle; gfx::BufferHandle points; bool ready=false, iced=false; double seen=0; };      // iced: some floe in it
    struct Uniforms { float clip[16]; float4 x, y, z, at, near_, more; };     // columns: the body's axes in the scene; w: step, a pixel at one metre, metres in a scene unit. near_: iceAt(); w: how far the ice is drawn towards the eye. more: size of the picture, its depth as Lens::clip has it.
    struct Shown { const Bed* bed; double step; };
    bool orbit() const { return lean && high_>2e5; }
    bool sunk() const { return h_.sunk && h_.sunk(); }
    static int level(double radius, double step) { return std::max(0,int(std::ceil(std::log2(Rafts::step(0,radius)/step)))); }
    static std::uint64_t key(const planet::Tile& t) { return std::uint64_t(t.face)<<59|std::uint64_t(t.level)<<54|std::uint64_t(t.x)<<27|std::uint64_t(t.y); }
    static void free(gfx::Device& dev, Bed& b) { if (b.points.valid()) dev.destroyBuffer(b.points); b.points={}; }
    static aiverse::render::mat4 view(gfx::Device& dev, const Frame& f) { return f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view(); }
    const Bed* find(Vec direction, int finest, int& at, int* level_=nullptr) const {
        double a, b; const int face=planet::faceOf(direction,a,b); a=(a+1)/2; b=(b+1)/2; const Bed* best=nullptr;
        for (int l=0;l<=finest && l<27;++l) {
            const double k=std::ldexp(1.0,l), x=std::clamp(std::floor(a*k),0.0,k-1), y=std::clamp(std::floor(b*k),0.0,k-1); const auto i=beds_.find(key({face,l,int(x),int(y)})); if (i==beds_.end() || !i->second.ready) break;
            best=&i->second; at=int(std::lround(std::clamp(b*k-y,0.0,1.0)*Rafts::kSide))*(Rafts::kSide+1)+int(std::lround(std::clamp(a*k-x,0.0,1.0)*Rafts::kSide)); if (level_) *level_=l; if (best->share.empty()) break;
        }
        return best;
    }

    /// The tile or its four quarters; the coarse one stays until all four are there.
    void walk(const Frame& f, const Lens& lens, const planet::Tile& t) {
        const Vec c=t.at(.5,.5)*f.radius; const double side=t.side(f.radius), round=t.level<2 ? f.radius : side*.8, d=std::max({planet::length(c-f.eye)-round,high_,.3});
        if (t.level>1) {        // behind the bulge of the planet or beside the picture
            const double r=planet::length(f.eye), far=std::acos(std::clamp(planet::dot(c,f.eye)/(r*f.radius),-1.0,1.0)); if (far-round/f.radius>std::acos(std::min(f.radius/r,1.0))+.0008 || !seen(f,lens,c,round+3)) return;
        }
        ++wanted_; if (!want(f,t,1/(d+1))) return;
        ++have_; const Bed& b=beds_[key(t)]; const double step=side/Rafts::kSide; const bool open=!b.points.valid(); if (open && t.level>2) return;
        // Far off the sea is seen edge on: there a step may be wider by the root of that. Near by the walls of the floes stand up.
        const double lean=std::clamp(std::sqrt(high_/d),std::clamp(1.15-.16*std::log2(d/10),.16,1.0),1.0);
        if (step>kFinest*2 && step*lean>d*pixel_*(step>3 ? kPixels*.5 : kPixels)) {
            bool all=true; planet::Tile q[4]; for (int k=0;k<4;++k) { q[k]={t.face,t.level+1,2*t.x+(k&1),2*t.y+(k>>1)}; all&=want(f,q[k],1/(d+1)); }
            if (all) { for (const auto& k:q) walk(f,lens,k); return; }
            ++wanted_;
        }
        if (!open) draw_.push_back({&b,step});
    }
    static bool seen(const Frame& f, const Lens& lens, Vec c, double reach) {
        const Vec d=c-f.eye; const double back=-planet::dot(lens.z,d); if (back<-reach) return false;
        for (int i=0;i<2;++i) { const double w=lens.wide[i]; if (std::fabs(planet::dot(i ? lens.y : lens.x,d)-double(lens.wide[2+i])*w*back)-w*back>reach*std::sqrt(1+w*w)) return false; }
        return true;
    }
    bool want(const Frame& f, const planet::Tile& t, double weight) { Bed& b=beds_[key(t)]; b.seen=now_; if (!b.ready) wish_.push_back({f.body,t,weight}); return b.ready; }

    /// what: 0 laid over the sea, 1 before it, for an eye in the water.
    void all(gfx::Device& dev, const Frame& f, gfx::PipelineHandle pipe, const aiverse::render::mat4& clip, int what) const {
        if (draw_.empty() || !pipe.valid()) return;
        dev.setPipeline(pipe); if (pipe.id!=bare_.id && h_.bind) h_.bind(dev,f);
        if (what==0) { dev.setTexture(h_.textures,f.groundDepth); dev.setTexture(h_.textures+1,f.groundSheet); }
        dev.setIndexBuffer(index_); Uniforms u{}; std::copy(clip.m,clip.m+16,u.clip);
        const auto axis=[&](Vec v, double w) { const auto q=f.toSceneAxis(v); return float4{q.x,q.y,q.z,float(w)}; };
        u.y=axis({0,1,0},2*std::tan(double(f.camera.fovY)*.5)/f.height); u.z=axis({0,0,1},f.unit); const auto grain=iceAt(f);
        // A crest before a floe is nearer to the eye than the floe: the ice is moved along its rays by what a wave in the pack can be ahead.
        const float pull=what ? 1.f : float(1-std::clamp(.4/high_,.0004,.12)); u.near_={grain.x,grain.y,grain.z,pull};
        const Lens lens=Lens::of(f); const bool cap=what==0 && h_.below && h_.below(); u.more={float(f.width),float(f.height),lens.clip[0],lens.clip[1]};
        for (const auto& s:draw_) {
            if (what==0 && !s.bed->iced && s.step>=.5) continue;      // open sea: every pixel of it would be thrown away
            const auto at=f.toScene(s.bed->middle); u.x=axis({1,0,0},s.step); u.at={at.x,at.y,at.z,cap ? 1.f : 0.f};
            dev.setUniforms(0,&u,sizeof(u)); dev.setVertexBuffer(s.bed->points); dev.drawIndexed(count_);
        }
    }

    Hooks h_; int body_=-1; double now_=0, high_=1, radius_=6371000, pixel_=.001; int wanted_=0, have_=0;
    std::unordered_map<std::uint64_t,Bed> beds_; std::vector<Shown> draw_; std::vector<Want> wish_;
    int readies_=0; gfx::PipelineHandle over_, lit_, bare_, far_; gfx::BufferHandle index_; std::uint32_t count_=0; std::vector<gfx::ShaderHandle> shaders_; std::string error_;

    static constexpr const char* kBlock="layout(std140) uniform U0 { mat4 fClip; vec4 fX,fY,fZ,fAt,fNear,fMore; };\n#define F_STEP fX.w\n#define F_PIXEL fY.w\n#define F_UNIT fZ.w\n";
    static constexpr const char* kVertexBare=R"(
layout(location=0) in vec4 aRaft; layout(location=1) in vec4 aNormal; layout(location=2) in vec4 aColor; out vec3 vColor; out float vUp,vThere;
void main(){ vUp=aRaft.w; vThere=aNormal.w; vColor=aColor.rgb; gl_Position=fClip*vec4(place(fAt.xyz+(fX.xyz*aRaft.x+fY.xyz*aRaft.y+fZ.xyz*aRaft.z)/F_UNIT),1.); }
)";
    // Zero of the marks: a floating body, the sea walks the bent ray through the picture.
    static constexpr const char* kSheet=R"(
in vec3 vColor; in float vUp,vThere; layout(location=0) out vec4 o; layout(location=1) out vec4 oMarks;
void main(){ if(vThere<.5) discard; o=vec4(vColor*vColor,min(vUp,-.004)); oMarks=vec4(0.); }
)";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec4 aRaft; layout(location=1) in vec4 aNormal; layout(location=2) in vec4 aColor; layout(location=3) in vec4 aSkin;
out vec3 vWay,vNormal,vPos,vSun,vSky,vHaze,vLeft,vColor; out float vUp,vThere,vShare,vBare;
void main(){ vWay=fAt.xyz*F_UNIT*mat3(fX.xyz,fY.xyz,fZ.xyz)+aRaft.xyz; vNormal=aNormal.xyz*(255./127.)-1.; vUp=aRaft.w; vThere=aNormal.w; vColor=aColor.rgb; vShare=aColor.a; vBare=aSkin.x;
  vPos=fAt.xyz+(fX.xyz*aRaft.x+fY.xyz*aRaft.y+fZ.xyz*aRaft.z)/F_UNIT; gl_Position=fClip*vec4(place(vPos*fNear.w),1.);
  float mu=dot(normalize(vPos*F_UNIT+aEye.xyz),aTo.xyz); airThrough(normalize(vPos),length(vPos)*F_UNIT,vHaze,vLeft); vSun=airSunAt(aSize.x+1.,mu)*.31830989; vSky=airSky(mu)*.31830989; }
)";
    static constexpr const char* kLit=R"(
in vec3 vWay,vNormal,vPos,vSun,vSky,vHaze,vLeft,vColor; in float vUp,vThere,vShare,vBare; layout(location=0) out vec4 o;
void main(){ mat3 m=mat3(fX.xyz,fY.xyz,fZ.xyz); vec3 G=normalize(vNormal), up=normalize(vPos*F_UNIT+aEye.xyz)*m, V=-normalize(vPos)*m, S=aTo.xyz*m; float dist=length(vPos)*F_UNIT, pixel=dist*F_PIXEL/max(abs(dot(up,V)),.12), a=1., wet=0.;
#ifdef OVER
  // Close by a floe ends where its wall goes under the water, farther where the mesh says so; from afar the share of ice is a veil.
  vec3 through=vec3(1.); float hard=clamp((vShare-.5)/max(fwidth(vShare),1e-4)+.5,0.,1.); if(F_STEP<.5) { hard=clamp((vUp+.02)/max(fwidth(vUp),1e-4)+.5,0.,1.); float deep=max(-vUp-.02,0.); wet=1.-hard; through=exp(-deep*vec3(1.6,.55,.45)); if(fAt.w<.5) hard=max(hard,(1.-smoothstep(.05,.62,deep))*.8*(1.-.02-.98*pow(1.-max(dot(up,V),0.),5.))*smoothstep(.45,.6,vThere)); } // A tile that still waits for its parts has steps of a hundred pixels: soft spots at first, and nothing where it knows no floe at all.
  float coarse=F_STEP/(dist*F_PIXEL); a=mix(hard,vShare,max(smoothstep(.6,6.,F_STEP),smoothstep(40.,90.,coarse)))*(1.-smoothstep(120.,400.,coarse));
  if(a<.004) discard;
  // Land and bergs that stand before it. The depth of the ground has half the size, so there is some slack; on land the ice lies just under the coast, closer than that depth can tell: a ray that met the still sea first never ends on land, so the height decides.
  float along=1./(gl_FragCoord.w*length(place(vPos*fNear.w))), back=1.-textureLod(GROUND,gl_FragCoord.xy/fMore.xy,0.).r; float tall=1e9; for(int k=0;k<4;k++) tall=min(tall,textureLod(SHEET,(gl_FragCoord.xy+vec2(k&1,k>>1)*4.-2.)/fMore.xy,0.).a); if((tall>.5&&F_STEP>2.)||(back>1e-7&&dist>unplace(fMore.z/(back+fMore.w)/along)*F_UNIT*1.012+.1)) discard;
#else
  if(vThere<.5) discard;
#endif
#ifdef FAR
  float day=smoothstep(-.02,.05,dot(up,S)), nl=max(dot(dot(G,up)>.05?G:up,S),0.); vec3 c=vColor*vColor*(vSun*day*nl+vSky*airOn(1.,vSun,vSky,dot(up,S)));
#else
  vec3 q=fNear.xyz+vWay, N=G, albedo=vColor*vColor; float rough=.8, bare=vBare; if(!(dot(N,up)>.05)) N=normalize(N+up*(.05-dot(N,up)));
  iceSurface(q,up,pixel,vUp,1.-bare,bare,N,albedo,rough);
#ifdef OVER
  if(wet>0.){ bare*=1.-wet; N=normalize(mix(N,up,wet)); albedo*=mix(vec3(1.),through,wet); }
#endif
  float day=smoothstep(-.02,.05,dot(up,S)); vec3 E=vSun*day*cloudLit(vPos*fNear.w,1.), c=albedo*(E*max(dot(N,S),0.)+vSky*airOn(dot(N,up),vSun,vSky,dot(up,S)))+iceLight(q,N,V,S,E,vSky,bare,dist);
  if(aTorch.x>0.) c+=albedo*(torchLight(vPos*F_UNIT,m*N)+torchBack(vPos*F_UNIT,m*N));
#endif
  o=vec4(rtsEncodeScene(c*vLeft+vHaze)*a,a); }
)";
};

} // namespace genesis::world
