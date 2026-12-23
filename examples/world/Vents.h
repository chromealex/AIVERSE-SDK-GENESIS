#pragma once
// A layer of the world viewer: fire and hot springs of the sea floor. The mountains themselves are the ground (planet/Volcanoes.h);
// here is what comes out of them, seen from under the water:
//
//   lava       lobes that swell out of the mouth, crust over and crack; open melt in a crack; its light on the bed and in the water
//   chimneys   of sulphides, silica or lime, grown out of noise, no two alike
//   smoke      a plume over every mouth: it widens as it takes in the sea around it, rolls and leans with the current
//   bubbles    gas that rises, small and uneven, and embers that a burst throws up
//
// Add it after the sea and Undersea, whose light it takes. Its places come from the workers: kGrow has {"vents", planet::growVents}.
// Real mouths are seen as they were filmed (docs/volcanoes.md); the course of one burst or one lobe is drawn.
#include "Gas.h"
#include "VentGrow.h"
#include "Undersea.h"
#include "VentLife.h"
#include "../planet/VentPlaces.h"
#include "Volume.h"

namespace genesis::world {

class Vents final : public Layer {
public:
    Vents(Sea& sea, Undersea& water, bool phone=false) : sea_(sea), water_(water), phone_(phone) {}
    const char* name() const override { return "vents"; }
    /// The body with the sea, as told to the sea.
    void set(int body) { body_=body; tiles_.clear(); shown_=nullptr; }
    void instant(bool on) { instant_=on; }              // everything at once, for stills
    const std::string& error() const { return error_; }

    bool init(gfx::Device& dev) override {
        if (!noise_.init(dev,64)) { error_=noise_.error(); return false; }
        gfx::TextureDesc d; d.width=2; d.height=kRows; d.format=gfx::PixelFormat::RGBA32F; d.filter=gfx::Filter::Nearest; d.label="vents"; rows_=dev.createTexture(d);
        const std::string rows=std::to_string(water_.textures()), take="uniform highp sampler2D tex"+rows+";\n#define ROWS tex"+rows+"\n";
        const std::string head=std::string(kPlaceGlsl)+kNoiseGlsl+kBlock+take, optics=water_.optics(), plain="layout(location=0) out vec4 o; layout(location=1) out vec4 oN;\n";
        const std::string stone=std::string(kBlock)+kStone, lobe=std::string(kBlock)+kLobe;
        const auto pipe=[&](gfx::PipelineHandle& out, const std::string& v, const std::string& f, int what, const char* label) {
            gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.textureSlots=water_.textures()+1; s.uniformSlots=5; s.label=label;
            const auto h=dev.createShader(s); if (!h.valid()) { error_=std::string(label)+": "+std::string(dev.lastError()); return false; }
            shaders_.push_back(h);
            gfx::PipelineDesc p; p.shader=h; p.stride=sizeof(Point); p.attrCount=3; p.cull=gfx::CullMode::None; p.label=label;
            p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::Float3,12}; p.attrs[2]={2,gfx::VertexFormat::Float4,24};
            if (what==Sheet) { p.colorFormat=gfx::PixelFormat::RGBA16F; p.colorAttachmentCount=2; p.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; }
            if (what==Glow) { p.blend=gfx::BlendMode::Additive; p.depthWrite=false; }
            out=dev.createPipeline(p); if (!out.valid()) error_=std::string(label)+": "+std::string(dev.lastError());
            return out.valid();
        };
        const std::string sheet="void main(){ vec3 a,N; float h; look(a,N,h); o=vec4(a,vMisc.y+dot(vP,vUp.xyz)); oN=vMisc.z>.5?vec4(N*.5+.5,1.):vec4(0.); }\n",
            day="void main(){ vec3 a,N; float h; look(a,N,h); vec3 u=uUp.xyz; o=vec4(rtsEncodeScene(a*(airSun(uA.w,uSun.w)*max(dot(N,uSun.xyz),0.)+airSky(uSun.w)*(.6+.4*dot(N,u)))*.3183),1.); }\n",
            glow="void main(){ vec3 a,N; float h; look(a,N,h); float t=length(vP); o=vec4(rtsEncodeScene(hot(h)*exp(-uLost.rgb*RED*t)*smoothstep(.1,.3,t)),1.); }\n";
        const std::string noise=kNoiseGlsl, chimneyV=head+kChimney, lobeV=head+kSwell;
        if (!pipe(chimneySheet_,chimneyV,noise+plain+stone+sheet,Sheet,"chimney sheet") || !pipe(chimneyDay_,chimneyV,optics+stone+day,Scene,"chimney") ||
            !pipe(lobeSheet_,lobeV,noise+plain+lobe+sheet,Sheet,"lava sheet") || !pipe(lobeDay_,lobeV,optics+lobe+day,Scene,"lava") || !pipe(lobeGlow_,lobeV,optics+lobe+glow,Glow,"lava glow")) return false;
        const std::string bubbleV=head+kBubble, bubbleF=optics+kBlock+kBubbleSkin;
        { gfx::ShaderDesc s; s.glslVertex=bubbleV.c_str(); s.glslFragment=bubbleF.c_str(); s.textureSlots=water_.textures()+1; s.uniformSlots=5; s.label="bubbles";
          const auto h=dev.createShader(s); if (!h.valid()) { error_="bubbles: "+std::string(dev.lastError()); return false; } shaders_.push_back(h);
          gfx::PipelineDesc p; p.shader=h; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Additive; p.depthWrite=false; p.label="bubbles"; bubbles_=dev.createPipeline(p); }
        const std::vector<gfx::PixelFormat> scene{gfx::PixelFormat::RGBA8};
        const int far=water_.textures();
        const std::string two="uniform sampler2D tex"+std::to_string(far)+",tex"+std::to_string(far+1)+";\n#define FUME tex"+std::to_string(far)+"\n#define FUME_FAR tex"+std::to_string(far+1)+"\n";
        if (!light_.init(dev,"lava light",{optics+kBlock+kFire,water_.textures(),5,scene,gfx::BlendMode::Additive}) ||
            !fume_.init(dev,"vent smoke",{optics+kBlock+two+VolumePass::kAtGlsl+kFume,far+2,5,scene,gfx::BlendMode::Premultiplied}) ||
            !haze_.init(dev,"hot water",{optics+kBlock+"uniform sampler2D tex"+std::to_string(far)+";\nuniform highp sampler3D tex"+std::to_string(far+1)+";\n#define SHOT tex"+std::to_string(far)+"\n#define BOX tex"+std::to_string(far+1)+"\n"+kHaze,far+2,5,scene}) ||
            !smoke_.init(dev,"uniform highp sampler3D tex2;\n"+GasTape::glsl("tex2")+kSmoke,2)) { error_=light_.error()+fume_.error()+haze_.error()+smoke_.error(); return false; }
        return bubbles_.valid();
    }

    void wants(std::vector<Want>& list) override {
        for (const auto& t:around_) if (!tiles_.contains(key(t))) list.push_back({body_,t,2});
        if (shown_ && !tape_.ready()) list.push_back({body_,kTape,1});
    }
    /// What the workers send for a tile: what stands on it, or the record of the smoke.
    static void grow(const planet::Surface& s, const planet::Tile& t, std::vector<std::uint8_t>& out) { growVentTile(s,t,out); }
    void give(gfx::Device& dev, int body, const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) override {
        if (t==kTape) { tape_.take(dev,bytes,size); reset_=true; return; }
        if (body!=body_) return;
        auto& out=tiles_[key(t)]; out.clear();
        for (std::size_t at=0;at+sizeof(planet::VentCluster)<=size;) {
            Cluster c; std::memcpy(&c.v,bytes+at,sizeof c.v); at+=sizeof c.v;
            if (c.v.count<0 || std::size_t(c.v.count)>(size-at)/sizeof(planet::VentThing)) break;
            c.things.resize(std::size_t(c.v.count)); if (c.v.count) std::memcpy(c.things.data(),bytes+at,c.things.size()*sizeof(planet::VentThing)); at+=c.things.size()*sizeof(planet::VentThing);
            std::stable_sort(c.things.begin(),c.things.end(),[](const auto& a, const auto& b) { return a.kind<b.kind; });
            if (c.things.size()>kRows) c.things.resize(kRows);
            out.push_back(std::move(c));
        }
    }

    // Before the frame's prepare(): what stands on the bed goes into the sheet, so the water and the lamp light it like the bed.
    void sheet(gfx::Device& dev, const Frame& f, const aiverse::render::mat4& clip) override {
        if (!ready_ || !shown_ || f.body!=body_) return;
        block(f,clip); solid(dev,f,false,true);
    }
    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return;
        const Vec d=planet::normalize(f.eye);
        const double level=f.radius+sea_.model().level, high=planet::length(f.eye)-level;
        around_.clear(); wet_=water_.under();
        if (body_!=sea_.body() || high>2500) { shown_=nullptr; return; }
        noise_.step(dev,instant_ ? 1<<20 : 6);
        const int l=planet::ventLevel(f.radius);
        const Vec east=planet::normalize(std::fabs(d.y)>.9999 ? Vec{0,0,1} : planet::cross({0,1,0},d)), north=planet::cross(d,east);
        for (int k=0;k<5;++k) {                         // the tile under the eye and those whose border is near
            const Vec q=planet::normalize(d+east*((k==1)-(k==2))*(kReach/f.radius)+north*((k==3)-(k==4))*(kReach/f.radius));
            double a, b; const int face=planet::faceOf(q,a,b); const double w=std::ldexp(1.,l-1);
            const planet::Tile t{face,l,std::int32_t(std::floor((a+1)*w)),std::int32_t(std::floor((b+1)*w))};
            if (std::none_of(around_.begin(),around_.end(),[&](const auto& o) { return o==t; })) around_.push_back(t);
        }
        if (tiles_.size()>40) std::erase_if(tiles_,[&](const auto& p) { return std::none_of(around_.begin(),around_.end(),[&](const auto& t) { return key(t)==p.first; }); });
        const Cluster* best=nullptr; double close=kReach;
        for (const auto& t:around_) if (const auto i=tiles_.find(key(t));i!=tiles_.end()) for (const auto& c:i->second) if (const double r=planet::length(Vec{c.v.at[0],c.v.at[1],c.v.at[2]}-f.eye);r<close) { close=r; best=&c; }
        if (best!=shown_) { shown_=best; ready_=false; reset_=true; }
        if (!shown_ || !wet_) return;
        if (meshes_.empty()) shapes(dev);        // sixteen megabytes that a flight over a city has no need of
        if (!ready_) upload(dev);
        const auto clip=f.camera.proj(float(f.width)/float(f.height),false)*f.camera.view();
        block(f,clip);
        fumes(f);
        if (count_>0 && noise_.ready() && tape_.ready()) {
            VolumePass::Shot s; s.lens=Lens::of(f); s.move=planet::length(was_)>0 ? f.eye-was_ : Vec{};
            const int part=phone_ ? 3 : 2; s.width=std::max(1,f.width/part); s.height=std::max(1,f.height/part); s.steps=phone_ ? 30 : 52; s.soft=1; s.reset=reset_;
            const auto now=[&] { return smoke_.draw(dev,noise_,s,[&] { dev.setTexture(1,f.groundDepth); dev.setTexture(2,tape_.texture()); dev.setUniforms(1,&fumes_,sizeof(fumes_)); }); };
            smoked_=now();
            if (instant_) for (int k=0;k<14 && smoked_;++k) { s.reset=false; s.move={}; smoked_=now(); }
            reset_=false;
        } else smoked_=false;
        was_=f.eye;
    }
    void opaque(gfx::Device& dev, const Frame& f) override { if (seen(f)) solid(dev,f,true,false); }
    void blend(gfx::Device& dev, const Frame& f) override {
        if (!seen(f)) return;
        const auto use=[&](const Program& p) { p.use(dev); water_.bind(dev,f); dev.setUniforms(4,&u_,sizeof(u_)); };
        if (fires_>0) {
            use(light_); dev.draw(3);
            dev.setPipeline(lobeGlow_); water_.bind(dev,f); lobes(dev);
        }
        if (smoked_) { use(fume_); dev.setTexture(water_.textures(),smoke_.color()); dev.setTexture(water_.textures()+1,smoke_.far()); dev.draw(3); }
        if (count_>0) { dev.setPipeline(bubbles_); water_.bind(dev,f); dev.setTexture(water_.textures(),rows_); dev.setUniforms(4,&u_,sizeof(u_)); dev.draw(phone_ ? 500*6 : 1500*6); }
    }
    /// Hot water bends light. After the frame is finished: is there any of it before the eye; the texture the picture goes to then; and, in an open
    /// pass over the picture, `behind` as seen through it.
    bool hazy() const { return ready_ && shown_ && wet_ && hot_ && noise_.ready() && water_.under(); }
    gfx::TextureHandle hazeTarget(gfx::Device& dev, int w, int h) {
        if (w!=w_ || h!=h_ || !scene_.valid()) { drop(dev,scene_); scene_=target(dev,w,h,gfx::PixelFormat::RGBA8,false,"scene behind hot water"); w_=w; h_=h; }
        return scene_;
    }
    void haze(gfx::Device& dev, const Frame& f, gfx::TextureHandle behind) {
        haze_.use(dev); water_.bind(dev,f); const int n=water_.textures(); dev.setTexture(n,behind); dev.setTexture(n+1,noise_.body()); dev.setUniforms(4,&u_,sizeof(u_)); dev.draw(3);
    }
    void hazeOff(gfx::Device& dev) { drop(dev,scene_); w_=0; }
    int host() const override { return body_; }
    double ready() const override {
        if (around_.empty()) return 1;
        int have=0; for (const auto& t:around_) have+=tiles_.contains(key(t));
        return .8*have/double(around_.size())+(shown_ && wet_ ? .2*noise_.share() : .2);
    }
    /// Who lives here, for SeaLife::guests: on the chimneys and on the bed between them.
    void life(const Frame& f, const SeaLife::Put& put) const {
        using planet::VentThing;
        if (!shown_ || !ready_ || !wet_ || f.body!=body_ || shown_->v.place<0) return;
        const Vec up=planet::normalize(f.eye), at=Vec{shown_->v.at[0],shown_->v.at[1],shown_->v.at[2]}-f.eye, east=planet::normalize(planet::cross({0,1,0},up)), north=planet::cross(up,east);
        const double t=std::fmod(f.seconds,3600.), sight=std::min(water_.sight(),phone_ ? 9. : 18.);
        const auto luck=[](std::uint32_t h) { h*=0x9E3779B1u; h^=h>>15; h*=0x85EBCA77u; h^=h>>13; h*=0xC2B2AE3Du; h^=h>>16; return h/4294967296.; };
        const auto seat=[&](const VentTenant& k, Vec p, Vec n, std::uint32_t id) {
            if (k.rise>0) n=planet::normalize(n+up*k.rise);
            const double a=luck(id*7+1), b=luck(id*7+2), size=life::mix(k.size.from,k.size.to,luck(id*7+3)), w=k.restless*(.6+a);
            Vec side=planet::normalize(planet::cross(n,std::fabs(planet::dot(n,up))>.9 ? east : up)), along=planet::cross(side,n);
            const double walk=k.stray*std::sin(t*w*.21+b*40), to=b*2*planet::kPi+.7*std::sin(t*w*.13+a*30);
            const Vec ahead=side*std::cos(to)+along*std::sin(to); put(k.model,p+ahead*walk,ahead,n,size,b*60+t*k.model.rate*(k.stray>0 ? std::fabs(std::cos(t*w*.21+b*40)) : 1),1); };
        const int style=styleOf(shown_->v.smoke); std::uint32_t id=1, perch=0;
        std::vector<const VentThing*> beds; for (const auto& q:shown_->things) if (q.kind==VentThing::Perch) beds.push_back(&q);
        for (const auto& k:kVentLife) {
            if (planet::kEarthVolcanoes[std::size_t(shown_->v.place)].id!=std::string_view(k.place)) continue;
            const int some=phone_ ? 3 : 1;
            for (const auto& q:shown_->things) if (q.kind==VentThing::Chimney && k.onChimney>0) {
                const Vec foot=at+Vec{q.at[0],q.at[1],q.at[2]}; const auto& hold=holds_[std::size_t(style+(q.seed>.5f))]; const std::uint32_t base=std::uint32_t(q.seed*1e6)+id*7919;
                if (planet::length(foot+up*(q.size*.5))-q.size*.5>sight || hold.empty()) continue;
                const double c=std::cos(q.turn), s=std::sin(q.turn), stout=stoutOf(q.size); const Vec x=east*c+north*s, z=north*c-east*s;
                const int n=int(k.onChimney*std::min(1.,q.size*q.size/36.+.1))/some;
                for (int i=0;i<n;++i) {
                    const Hold& h=hold[std::size_t(luck(base+std::uint32_t(i)*3)*double(hold.size()))%hold.size()]; if (h.at[1]<k.high.from || h.at[1]>k.high.to) continue;
                    const Vec p=foot+x*(h.at[0]*stout*q.size)+up*(h.at[1]*q.size)+z*(h.at[2]*stout*q.size); if (planet::length(p)>sight) continue;
                    seat(k,p,planet::normalize(x*(h.normal[0]/stout)+up*h.normal[1]+z*(h.normal[2]/stout)),base+std::uint32_t(i));
                }
            }
            for (int i=0;i<k.around/some && !beds.empty();++i,++perch) { const auto& q=*beds[perch%beds.size()]; seat(k,at+Vec{q.at[0],q.at[1],q.at[2]},up,perch*31+77); }
            ++id;
        }
    }
    /// The nearest mouth or field, for the page: metres to it, negative when there is none.
    double nearestVent(Vec eye) const { return shown_ ? planet::length(Vec{shown_->v.at[0],shown_->v.at[1],shown_->v.at[2]}-eye) : -1; }
    void shutdown(gfx::Device& dev) override {
        noise_.shutdown(dev); tape_.shutdown(dev); smoke_.shutdown(dev); light_.shutdown(dev); fume_.shutdown(dev); haze_.shutdown(dev); drop(dev,scene_); drop(dev,rows_);
        for (auto& m:meshes_) { if (m.points.valid()) dev.destroyBuffer(m.points); if (m.order.valid()) dev.destroyBuffer(m.order); }
        for (auto* p:{&chimneySheet_,&chimneyDay_,&lobeSheet_,&lobeDay_,&lobeGlow_,&bubbles_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; }
        for (auto s:shaders_) dev.destroyShader(s);
        shaders_.clear(); meshes_.clear(); tiles_.clear(); shown_=nullptr; ready_=false;
    }

private:
    static constexpr planet::Tile kTape=kGasTape;      // no tile is so small: a name for the record
    static constexpr int kRows=512, kPlumes=8, kFires=6;
    static constexpr double kReach=420;                 // m: farther no water lets anything through
    enum What { Sheet, Scene, Glow };
    struct Point { float at[3], normal[3], more[4]; };
    struct Mesh { gfx::BufferHandle points, order; std::uint32_t count=0; };
    struct Hold { float at[3], normal[3]; };
    static double stoutOf(double size) { return size<4 ? 1.5 : size<14 ? 1.15 : .9; }
    static int styleOf(int smoke) { return smoke==planet::Volcano::Black ? 0 : smoke==planet::Volcano::Carbonate ? 4 : 2; }
    struct Cluster { planet::VentCluster v{}; std::vector<planet::VentThing> things; };
    struct Key { std::int64_t a, b; bool operator<(const Key& o) const { return a!=o.a ? a<o.a : b<o.b; } bool operator==(const Key&) const=default; };
    static Key key(const planet::Tile& t) { return {std::int64_t(t.face)<<32|t.level,std::int64_t(t.x)<<32|std::uint32_t(t.y)}; }
    struct Block { float clip[16]; float4 at, up, east, north, misc, axis; float4 fire[kFires], plume[kPlumes], hot[kPlumes]; };
    struct Fumes { float4 lost, lamp, aim, tint, up, drift, base[kPlumes], how[kPlumes], fire[kFires]; };

    Sea& sea_; Undersea& water_; bool phone_, instant_=false, wet_=false, ready_=false, smoked_=false, reset_=true;
    int body_=-1, count_=0, fires_=0;
    std::map<Key,std::vector<Cluster>> tiles_;
    std::vector<planet::Tile> around_;
    const Cluster* shown_=nullptr;
    Vec was_{};
    Block u_{}; Fumes fumes_{};
    Noise noise_; GasTape tape_; VolumePass smoke_; Program light_, fume_, haze_; gfx::TextureHandle scene_; int w_=0, h_=0; bool hot_=false;
    gfx::TextureHandle rows_;
    std::vector<gfx::ShaderHandle> shaders_;
    gfx::PipelineHandle chimneySheet_, chimneyDay_, lobeSheet_, lobeDay_, lobeGlow_, bubbles_;
    Vec tips_[6]{{0,.96,0},{0,.96,0},{0,.96,0},{0,.96,0},{0,.96,0},{0,.96,0}};      // the mouth of the main pipe
    std::vector<Hold> holds_[6];                        // places on the walls of the fine chimneys
    std::vector<Mesh> meshes_;                          // 0..11 chimneys: sulphide, pale, lime, two of each, fine and coarse; 12, 13 the lobe
    std::string error_;

    bool seen(const Frame& f) const { return ready_ && shown_ && wet_ && f.body==body_ && water_.under(); }

    void upload(gfx::Device& dev) {
        std::vector<float> a(std::size_t(kRows)*8,0.f);
        for (std::size_t i=0;i<shown_->things.size();++i) { const auto& t=shown_->things[i]; const float q[8]{t.at[0],t.at[1],t.at[2],t.size,t.turn,t.seed,float(t.kind),0}; std::copy(q,q+8,&a[i*8]); }
        gfx::TextureUploadDesc u; u.width=2; u.height=kRows; u.rowPitchBytes=32; u.slicePitchBytes=32*kRows; u.data=a.data(); dev.updateTextureRegion(rows_,u);
        ready_=true;
    }
    // How strong a mouth is now, 0..1: bursts of a few seconds, never the same.
    static double burst(double t, double seed) { const double a=std::sin(t*.83+seed*9+2.2*std::sin(t*.31+seed*5)), b=std::sin(t*2.7+seed*3+1.3*std::sin(t*1.1)); return .25+.75*std::pow(std::clamp(.55+.45*a+.18*b,0.,1.),2.2); }

    void block(const Frame& f, const aiverse::render::mat4& clip) {
        const Vec up=planet::normalize(f.eye), at=Vec{shown_->v.at[0],shown_->v.at[1],shown_->v.at[2]}-f.eye;
        const Vec east=planet::normalize(std::fabs(up.y)>.9999 ? Vec{0,0,1} : planet::cross({0,1,0},up)), north=planet::cross(up,east);
        aiverse::render::mat4 turn; const Vec body[3]={{1,0,0},{0,1,0},{0,0,1}};
        for (int c=0;c<3;++c) { const auto v=f.toSceneAxis(body[c]); turn.at(0,c)=v.x; turn.at(1,c)=v.y; turn.at(2,c)=v.z; }
        const auto m=clip*turn; std::copy(m.m,m.m+16,u_.clip);
        u_.at=pack(at,f.unit); u_.up=pack(up,std::fmod(f.seconds,3600.)); u_.east=pack(east); u_.north=pack(north);
        u_.misc={float(shown_->v.smoke)+.1f*float(shown_->v.bed),float(planet::length(f.eye)-f.radius-sea_.model().level),water_.normals() ? 1.f : 0.f,water_.lampAim().w};
        u_.axis=float4{shown_->v.axis[0],shown_->v.axis[1],shown_->v.axis[2],float(shown_->v.fire)};
    }
    // The plumes and the fires of this frame: the nearest ones.
    void fumes(const Frame& f) {
        using planet::VentThing;
        const Vec at=Vec{shown_->v.at[0],shown_->v.at[1],shown_->v.at[2]}-f.eye, up=planet::normalize(f.eye);
        struct Spot { double d; Vec p; const VentThing* t; };
        std::vector<Spot> spots; std::vector<Spot> melt;
        for (const auto& t:shown_->things) {
            const Vec p=at+Vec{t.at[0],t.at[1],t.at[2]};
            if (t.kind==VentThing::Melt) melt.push_back({planet::length(p),p,&t});
            else if (t.kind!=VentThing::Lobe && t.kind!=VentThing::Perch) spots.push_back({planet::length(p),p,&t});
        }
        if (!melt.empty()) for (std::size_t k=0;k<3;++k) spots.push_back(melt[(2*k+1)*melt.size()/6]);         // steam and gas along a crack
        std::sort(spots.begin(),spots.end(),[](const Spot& a, const Spot& b) { return a.d<b.d; });
        count_=std::min<int>(int(spots.size()),phone_ ? 4 : kPlumes);
        const double t=std::fmod(f.seconds,3600.);
        for (int i=0;i<kPlumes;++i) { fumes_.base[i]=fumes_.how[i]=u_.plume[i]=u_.hot[i]={}; } hot_=false;
        fires_=0; for (auto& q:fumes_.fire) q={};
        for (int i=0;i<count_;++i) {
            const auto& s=spots[std::size_t(i)]; const double size=s.t->size; double r0=0, thick=0, kind=0, speed=.6; Vec p=s.p;
            if (s.t->kind==VentThing::Chimney) {
                if (shown_->v.smoke==planet::Volcano::Black) { r0=.075+.013*std::min(size,12.); thick=34; kind=1; speed=1.2; }
                else if (shown_->v.smoke==planet::Volcano::White) { r0=.05+.012*size; thick=5; kind=2; speed=.5; }
                else if (shown_->v.smoke==planet::Volcano::Gas) { r0=.03; thick=shown_->v.bed==planet::Volcano::Iron ? .9 : 3.2; kind=2; speed=.35; }
                else { r0=.10; thick=.55; kind=2; speed=.16; }                          // the springs of the lime towers are clear and warm: a faint shimmer
                const Vec east=planet::normalize(planet::cross({0,1,0},up)), north=planet::cross(up,east), tip=tips_[std::size_t(styleOf(shown_->v.smoke)+(s.t->seed>.5f))];
                const double c=std::cos(s.t->turn), d=std::sin(s.t->turn), stout=stoutOf(size); p=p+(east*c+north*d)*(tip.x*stout*size)+up*(tip.y*size-.5*r0)+(north*c-east*d)*(tip.z*stout*size);
            } else if (s.t->kind==VentThing::Mouth) { r0=2.0; thick=2.4; kind=3; speed=2.6; p=p-up*1.2; }
            else if (s.t->kind==VentThing::Melt) { r0=.7; thick=.30; kind=4; speed=.7; }
            else if (shown_->v.smoke==planet::Volcano::Carbonate) { r0=std::max(.05,size); thick=.45; kind=2; speed=.22; }        // from the tip of a tower of lime: warm, clear, a breath of white
            const double hot=s.t->kind==VentThing::Mouth || s.t->kind==VentThing::Melt ? 1.6 : s.t->kind==VentThing::Seep ? .30+.35*size : shown_->v.smoke==planet::Volcano::Gas ? .5 : 1.;
            if (s.d<14+size) { u_.hot[i]=pack(p,hot); hot_=true; }
            fumes_.base[i]=pack(p,r0); fumes_.how[i]={float(thick),float(speed),float(s.t->seed),float(kind)};
            u_.plume[i]=pack(s.p,float((s.t->kind==VentThing::Seep && shown_->v.smoke!=planet::Volcano::Carbonate) || s.t->kind==VentThing::Melt ? 1+size : s.t->kind==VentThing::Mouth ? 5 : 0));
            if (s.t->kind==VentThing::Mouth && fires_<kFires) fumes_.fire[fires_++]=pack(s.p+up*.8,30*burst(t,s.t->seed));
        }
        // The light of open lava, gathered into a few lamps along it.
        if (!melt.empty()) {
            const int n=std::min<int>(kFires-fires_,int(std::max<std::size_t>(1,std::min<std::size_t>(melt.size()/3,kFires))));
            std::vector<Spot> near=melt; std::sort(near.begin(),near.end(),[](const Spot& a, const Spot& b) { return a.d<b.d; });
            const std::size_t some=std::min<std::size_t>(near.size(),std::size_t(n)*4);
            for (int k=0;k<n;++k) { Vec p{}; double q=0; for (std::size_t i=std::size_t(k);i<some;i+=std::size_t(n)) { p=p+near[i].p; ++q; } fumes_.fire[fires_++]=pack(p*(1/q)+up*.45,9*(.8+.2*std::sin(t*1.7+k*2.1)*std::sin(t*.63+k))); }
        }
        std::copy(std::begin(fumes_.fire),std::end(fumes_.fire),std::begin(u_.fire));
        const Vec lost=sea_.lossAlong(); fumes_.lost=pack(lost,water_.sight());
        fumes_.lamp=water_.lampAt(); fumes_.aim=water_.lampAim(); fumes_.tint=water_.lampTint(); fumes_.up=pack(up,t); fumes_.drift=pack(planet::normalize(Vec{u_.east.x,u_.east.y,u_.east.z}+Vec{u_.north.x,u_.north.y,u_.north.z}*.4),count_);
    }

    void solid(gfx::Device& dev, const Frame& f, bool scene, bool sheet) {
        using planet::VentThing;
        const auto& things=shown_->things;
        bool any=false, lava=false;
        for (const auto& t:things) { any|=t.kind==VentThing::Chimney; lava|=t.kind==VentThing::Lobe || t.kind==VentThing::Melt; }
        if (scene) water_.bind(dev,f);
        const Vec at=Vec{shown_->v.at[0],shown_->v.at[1],shown_->v.at[2]}-f.eye;
        if (any) {
            dev.setPipeline(sheet ? chimneySheet_ : chimneyDay_); if (scene) water_.bind(dev,f); dev.setTexture(water_.textures(),rows_);
            const int style=styleOf(shown_->v.smoke);
            for (std::size_t i=0;i<things.size();++i) {
                if (things[i].kind!=VentThing::Chimney) continue;
                const double away=planet::length(at+Vec{things[i].at[0],things[i].at[1],things[i].at[2]});
                if (away-things[i].size>water_.sight()*1.3+20) continue;
                const Mesh& m=meshes_[std::size_t(style+(things[i].seed>.5f))*2+(away>things[i].size*(phone_ ? 1.5 : 3) ? 1 : 0)];
                Block b=u_; b.east.w=float(i); dev.setUniforms(4,&b,sizeof(b)); dev.setVertexBuffer(m.points); dev.setIndexBuffer(m.order); dev.drawIndexed(m.count);
            }
        }
        if (lava) { dev.setPipeline(sheet ? lobeSheet_ : lobeDay_); if (scene) water_.bind(dev,f); lobes(dev); }
    }
    void lobes(gfx::Device& dev) {
        using planet::VentThing;
        int first=-1, n=0; const auto& things=shown_->things;
        for (std::size_t i=0;i<things.size();++i) if (things[i].kind==VentThing::Lobe || things[i].kind==VentThing::Melt) { if (first<0) first=int(i); ++n; }
        if (n<1) return;
        Block b=u_; b.east.w=float(first); dev.setTexture(water_.textures(),rows_); dev.setUniforms(4,&b,sizeof(b));
        const Mesh& m=meshes_[phone_ ? 13 : 12]; dev.setVertexBuffer(m.points); dev.setIndexBuffer(m.order); dev.drawIndexed(m.count,0,0,std::uint32_t(n));
    }

    // ----- shapes ------------------------------------------------------------------------------------------------------------
    static double grain(Vec p, std::uint32_t s) {       // soft noise, about -1..1
        const Vec f{std::floor(p.x),std::floor(p.y),std::floor(p.z)}, w=p-f; const auto fade=[](double t) { return t*t*(3-2*t); };
        double v=0;
        for (int k=0;k<8;++k) {
            const int i=k&1, j=k>>1&1, l=k>>2;
            std::uint32_t h=s*0x9E3779B1u^std::uint32_t(int(f.x)+i)*0x85EBCA77u; h^=h>>15; h=(h^std::uint32_t(int(f.y)+j))*0xC2B2AE3Du; h^=h>>13; h=(h^std::uint32_t(int(f.z)+l))*0x27D4EB2Fu; h^=h>>16;
            v+=(h/2147483648.-1)*(i ? fade(w.x) : 1-fade(w.x))*(j ? fade(w.y) : 1-fade(w.y))*(l ? fade(w.z) : 1-fade(w.z));
        }
        return v;
    }
    struct Raw { std::vector<Point> points; std::vector<std::uint16_t> order; };
    /// A wall round an axis: `form` gives the place at 0..1 up and an angle.
    template<class Form> static void wrap(Raw& out, int rings, int sides, Form&& form) {
        const int base=int(out.points.size()), row=sides+1;
        std::vector<Vec> at(std::size_t((rings+1)*sides));
        for (int j=0;j<=rings;++j) for (int i=0;i<sides;++i) { double ao=1, tip=0; const double u=double(j)/rings; at[std::size_t(j*sides+i)]=form(u,2*planet::kPi*i/sides,ao,tip); out.points.push_back({{},{},{float(ao),float(tip),float(u),0}}); if (i==sides-1) out.points.push_back(out.points[out.points.size()-std::size_t(sides)]); }
        for (int j=0;j<=rings;++j) for (int i=0;i<=sides;++i) {
            const auto p=[&](int r, int c) { return at[std::size_t(std::clamp(r,0,rings)*sides+(c+sides)%sides)]; };
            const Vec q=p(j,i); Vec n=planet::cross(p(j+1,i)-p(j-1,i),p(j,i+1)-p(j,i-1)); const double l=planet::length(n); n=l>1e-14 ? n*(1/l) : Vec{0,1,0};
            auto& o=out.points[std::size_t(base+j*row+i)]; o.at[0]=float(q.x); o.at[1]=float(q.y); o.at[2]=float(q.z); o.normal[0]=float(n.x); o.normal[1]=float(n.y); o.normal[2]=float(n.z);
        }
        for (int j=0;j<rings;++j) for (int i=0;i<sides;++i) { const int q=base+j*row+i, r=q+row; for (int k:{q,r,r+1,q,r+1,q+1}) out.order.push_back(std::uint16_t(k)); }
    }
    /// One metre high, the mouth at the top of the first spire. style 0: sulphides, 1: pale and low, 2: towers of lime.
    static Raw chimney(int style, std::uint32_t seed, bool fine) {
        Raw out; std::uint32_t h=seed*0x9E3779B1u+77;
        const auto next=[&] { h=(h^h>>15)*0x2C1B3C6Du+0x6D2B79F5u; const std::uint32_t t=(h^h>>14)*(h|61u); return (t^t>>12)/4294967296.; };
        const int spires=style==2 ? 11 : style ? 4 : 7;
        for (int s=0;s<spires;++s) {
            const double tall=s ? (style==2 ? .30+.55*next() : .16+.58*next()) : 1, to=s*2.4+next(), off=s ? (style==2 ? .10+.16*next() : .05+.085*next()) : 0;
            const double thick=(style==2 ? .085 : style ? .095 : .062)*(s ? .45+.4*next() : 1), lean=(next()-.5)*.10*tall*(s ? 1 : .4), turn=next()*6.28, flute=3+std::floor(next()*3);
            const Vec foot{off*std::cos(to),0,off*std::sin(to)};
            // Shelves where the flow was held up and spread sideways.
            double shelf[7], wide[7]; const int shelves=style==2 ? 7 : 4; for (int k=0;k<shelves;++k) { shelf[k]=.2+.65*next(); wide[k]=(style==1 ? .15 : style==2 ? .15+.4*next() : .4+.7*next())*(s && k ? .5 : 1); }
            // The pipe is open: the last rings go over the lip and down inside.
            const bool open=style!=2; const double lip=.94, bore=.36;
            wrap(out,s ? (fine ? 72 : 20) : (fine ? 230 : 44),s ? (fine ? 48 : 14) : (fine ? 104 : 22),[&,s](double u, double a, double& ao, double& tip) {
                const double v=open ? std::min(u/lip,1.) : u, in=open ? std::max(0.,(u-lip)/(1-lip)) : 0, y=1-std::pow(1-v,1.25), top=1-v;
                double r=thick*(.42+.58*std::pow(1-y,.8))+.10*std::exp(-y*tall*13)*(style==2 ? 1.6 : 1);
                const Vec q{std::cos(a)*1.3,y*tall*9,std::sin(a)*1.3};
                const double lumps=grain(q*1.1+Vec{s*7.3,0,seed*3.1},seed+11), knobs=grain(q*2.7+Vec{0,s*3.7,0},seed+12), crumbs=grain(q*6.3,seed+13), grit=fine ? grain(q*14.7,seed+16) : 0, fingers=style==2 ? 1-2*std::fabs(grain(Vec{q.x*3.6+s*9,q.y*.55,q.z*3.6},seed+15)) : std::fabs(grain(Vec{q.x*4.4+s*9,q.y*1.9,q.z*4.4},seed+15));
                r*=1+.42*lumps+.25*knobs+.15*crumbs+.07*grit+.16*fingers+(style==2 ? .22 : .10)*std::cos(a*flute+lumps*2);
                for (int k=0;k<shelves;++k) { const double c=(y-shelf[k])*tall/(style==2 ? .012 : .022); r+=thick*wide[k]*std::max(0.,std::cos(a-turn-k*2.1)*.8+.35)*std::exp(-(c>0 ? c*c*3 : c*c*.25)); }
                if (open) r*=.80+.20*std::clamp(top/.10,0.,1.); else r*=std::sqrt(std::clamp(top/.035,0.,1.))*.55+.45*std::clamp(top/.006,0.,1.);
                const double edge=open ? thick*(.22*grain(Vec{std::cos(a)*2.1,s*3.+seed,std::sin(a)*2.1},seed+17)+.12*grain(Vec{std::cos(a)*5.3,s*3.+seed,std::sin(a)*5.3},seed+18))*std::exp(-top*tall*9) : 0;       // an uneven, broken lip
                ao=std::clamp(.55+.55*lumps+.35*knobs+.25*fingers+.25*grit+.35*std::min(y*tall*4,1.)-(s ? .1 : 0),.12,1.)*(1-.8*std::min(in*2.5,1.)); tip=std::min(1.,std::exp(-top*tall*14)+in);
                r*=1-(1-bore)*std::sqrt(std::min(in*2.2,1.)); const double down=thick*1.1*in*in;
                const double bend=lean*y*y+.02*grain({y*3.1,s*5.,seed*1.}, seed+14)*y;
                return Vec{foot.x*(1-.25*y)+bend*std::cos(turn)+r*std::cos(a),y*tall-.035+edge-down,foot.z*(1-.25*y)+bend*std::sin(turn)+r*std::sin(a)};
            });
        }
        return out;
    }
    void shapes(gfx::Device& dev) {
        const auto keep=[&](const Raw& r) {
            Mesh m; gfx::BufferDesc b; b.size=r.points.size()*sizeof(Point); b.data=r.points.data(); b.label="vents"; m.points=dev.createBuffer(b);
            b.type=gfx::BufferType::Index; b.size=r.order.size()*2; b.data=r.order.data(); m.order=dev.createBuffer(b); m.count=std::uint32_t(r.order.size()); meshes_.push_back(m); };
        for (int style:{0,1,2}) for (std::uint32_t k:{3u,8u}) for (bool fine:{true,false}) {
            const Raw r=chimney(style,k+std::uint32_t(style)*17,fine); keep(r); if (!fine) continue;
            Vec tip{}; double some=0; for (const auto& p:r.points) if (p.more[2]>.9f && p.at[1]>.88f) { tip=tip+Vec{p.at[0],p.at[1],p.at[2]}; ++some; } if (some>0) tips_[style*2+(k==8)]=tip*(1/some);
            auto& h=holds_[style*2+(k==8)]; for (std::size_t i=0;i<4000;++i) { const auto& p=r.points[(i*7919+13)%r.points.size()]; if (p.more[2]<.93f && p.at[1]>.01f) h.push_back({{p.at[0],p.at[1],p.at[2]},{p.normal[0],p.normal[1],p.normal[2]}}); }
        }
        for (int n:{42,20}) { Raw r; wrap(r,n*2/3,n,[](double u, double a, double& ao, double& tip) { const double t=u*planet::kPi; ao=1; tip=0; return Vec{std::sin(t)*std::cos(a),-std::cos(t),std::sin(t)*std::sin(a)}; }); keep(r); }
    }

    // ----- shaders: places are metres from the eye in the body's axes, as in Undersea.h ------------------------------------------
    static constexpr const char* kBlock=R"(
layout(std140) uniform U4 { mat4 vClip; vec4 vAt,vUp,vEast,vNorth,vMisc,vAxis,vFire[6],vPlume[8],vHot[8]; };
// hot: a mouth from the eye, w how far its hot water bends light, m, below 0 for none;
// at.w metres in a unit; up.w seconds; east.w first row; misc: what the springs give, height of the eye over the sea, normals wanted, dark; axis.w: what burns
vec3 hot(float h){ return vec3(1.,.07+.24*h*h,.004+.045*h*h*h*h)*h*h*3.4; }
// Water eats red first, and ten metres off lava would look green; the cameras at such places are balanced for red, and so is this.
#define RED vec3(.42,1.15,1.3)
)";
    static constexpr const char* kChimney=R"(
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec4 aM; out vec3 vP; out vec3 vN; out vec4 vM; out vec3 vQ;
void main(){ int id=int(vEast.w+.5); vec4 A=texelFetch(ROWS,ivec2(0,id),0), B=texelFetch(ROWS,ivec2(1,id),0); float c=cos(B.x), s=sin(B.x), stout=A.w<4.?1.5:A.w<14.?1.15:.9; mat3 T=mat3(vEast.xyz*c+vNorth.xyz*s,vUp.xyz,vNorth.xyz*c-vEast.xyz*s);
  vec3 k=vec3(stout,1.,stout)*A.w; vP=vAt.xyz+A.xyz+T*(aP*k); vN=T*normalize(aN/k); vM=vec4(aM.xyz,A.w); vQ=aP*k+vec3(B.y*37.); gl_Position=vClip*vec4(place(vP/vAt.w),1.); }
)";
    static constexpr const char* kStone=R"(
in vec3 vP; in vec3 vN; in vec4 vM; in vec3 vQ;
float n3(vec3 p,uint s){ vec3 b=floor(p); return noisy(ivec3(b),p-b,s); }
void look(out vec3 a,out vec3 N,out float h){ float foot=length(vP)*.0012, e=max(.004,foot), k=1.-smoothstep(.01,.06,foot);
  float c0=n3(vQ*2.3,1u), c1=n3(vQ*7.1,2u), c2=n3(vQ*23.,3u)*k, up=dot(vN,vUp.xyz), t=c0*.6+c1*.5+c2*.35; vec3 g=vec3(0.);
  for(int i=0;i<3;i++){ vec3 d=vec3(0.); d[i]=e; g[i]=((n3((vQ+d)*23.,3u)-n3(vQ*23.,3u))/e*.012+(n3((vQ+d)*61.,4u)-n3(vQ*61.,4u))/e*.004)*k; if(foot<.006){ vec3 q=vec3(0.); q[i]=.0015; g[i]+=((n3((vQ+q)*163.,14u)-n3(vQ*163.,14u))*.0016+(n3((vQ+q)*397.,15u)-n3(vQ*397.,15u))*.0006)/.0015*(1.-smoothstep(.002,.006,foot)); }
    vec3 f=vec3(0.); float E=max(.03,foot*2.); f[i]=E; vec3 y=vec3(1.,.55,1.); g[i]+=((n3((vQ+f)*y*1.7,8u)-n3(vQ*y*1.7,8u))*.16+(n3((vQ+f)*y*5.9,9u)-n3(vQ*y*5.9,9u))*.055)/E; }
  N=normalize(vN); if(dot(N,vP)>0.) N=-N; N=normalize(N-(g-N*dot(g,N))*1.1);
  float pit=smoothstep(-.1,-.55,c1+c2*.5);
  if(vMisc.x>2.5&&vMisc.x<3.5){ a=mix(vec3(.62,.59,.52),vec3(.27,.24,.19),smoothstep(-.35,.6,n3(vQ*.7,6u)+c0*.5+c2*.3-vM.y)); a=mix(a,vec3(.80,.79,.74),smoothstep(.2,.9,vM.y+c1*.3)); a*=1.-.45*pit; }
  else if(vMisc.x>1.5){ a=mix(vec3(.46,.43,.35),vec3(.24,.21,.17),smoothstep(-.3,.6,t)); a=mix(a,vec3(.58,.47,.16),smoothstep(.15,.6,c0-c1*.5+up*.3)*.7); a*=1.-.5*pit; }
  else { a=mix(vec3(.026,.025,.028),vec3(.082,.078,.076),smoothstep(-.5,.7,t));                                                                      // sulphides, grey
    float skin=c0+c2*.30+up*.20, lime=n3(vQ*vec3(1.9,1.1,1.9)+c1*.35,5u)+c1*.35-c0*.45;
    a=mix(a,mix(vec3(.066,.046,.014),vec3(.165,.112,.034),smoothstep(-.3,.6,c1+c2*.4)),smoothstep(.02,.42,skin)*(1.-vM.y)*.85);                      // ochre and olive: iron and those who live on it
    a=mix(a,mix(vec3(.115,.040,.013),vec3(.17,.085,.028),smoothstep(-.2,.6,c1)),smoothstep(.45,.85,skin)*(1.-vM.y)*.7);
    a=mix(a,mix(vec3(.24,.235,.225),vec3(.50,.50,.48),smoothstep(-.3,.6,c2+c1*.4)),smoothstep(.12,.42,lime+c2*.12)*(1.-vM.y*.8)*.9);                 // anhydrite and mats of bacteria: white, in lumps
    a=mix(a,vec3(.014),vM.y*.75); a*=1.-.6*pit; }      // sulphide, rust, mats of bacteria
  int bed=int(fract(vMisc.x)*10.+.5);
  if(bed==1){ vec3 r=mix(vec3(.040,.015,.006),vec3(.135,.058,.015),smoothstep(-.4,.5,c1+c2*.5)); a=mix(a*vec3(.20,.20,.22),r*(1.-.5*pit),(1.-vM.y*.6)*smoothstep(-.45,.25,c0+c1*.6+up*.35+.15)*.95); }       // the skin of iron over a grey core
  if(bed==4&&vMisc.x<1.5) a=mix(a,vec3(.50,.49,.45)*(1.-.4*pit),smoothstep(.12,.5,c0+c1*.7-vQ.y*.05)*(1.-vM.y)*.8);                        // white threads low on the walls
  a*=vM.x*(.55+.45*smoothstep(-.6,.4,up)); h=0.; }
)";
    // A lobe swells in seconds, crusts over from outside, cracks as it goes on swelling, and sinks under the next ones when it has drained.
    static constexpr const char* kSwell=R"(
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec4 aM; out vec3 vP; out vec3 vN; out vec4 vM; out vec3 vQ;
void main(){ int id=int(vEast.w+.5)+gl_InstanceID; vec4 A=texelFetch(ROWS,ivec2(0,id),0), B=texelFetch(ROWS,ivec2(1,id),0); float time=vUp.w, age, grown, heat; vec3 b=vec3(1.); bool melt=B.z>1.5;
  if(melt){ age=0.; grown=1.; heat=.80+.20*sin(time*.7+B.y*40.)*sin(time*.23+B.y*17.); b=vec3(1.25,.34,.95); }
  else { float P=mix(70.,190.,B.y); age=fract(time/P+B.y*7.31)*P; grown=1.-exp(-age*.22); heat=exp(-age*.032); grown*=smoothstep(P,P-9.,age); b=vec3(1.25,.72,1.)*mix(vec3(1.),vec3(1.5,1.,.8),fract(B.y*13.7)); }
  float c=cos(B.x), s=sin(B.x); vec3 X=vEast.xyz*c+vNorth.xyz*s, Z=vNorth.xyz*c-vEast.xyz*s; if(melt){ X=vAxis.xyz; Z=cross(X,vUp.xyz); }
  vec3 q=aP; vec3 w=q*1.7+vec3(B.y*50.), wb=floor(w); float lump=noisy(ivec3(wb),w-wb,9u); vec3 v=q*4.3+vec3(B.y*31.), vb=floor(v); lump+=.16*noisy(ivec3(vb),v-vb,10u); if(!melt) q*=1.+.34*lump; else q.y*=1.+.5*lump;
  vec3 k=b*A.w*max(grown,.02), l=q*k; l.y+=k.y*(melt?-.2:.10)-(1.-grown)*A.w*.3; vP=vAt.xyz+A.xyz+X*l.x+vUp.xyz*l.y+Z*l.z; vec3 n=normalize(aN/k); vN=X*n.x+vUp.xyz*n.y+Z*n.z; vM=vec4(heat,melt?1.:0.,A.w,B.y); vQ=q*b*A.w+vec3(B.y*37.,0.,0.); gl_Position=vClip*vec4(place(vP/vAt.w),1.); }
)";
    static constexpr const char* kLobe=R"(
in vec3 vP; in vec3 vN; in vec4 vM; in vec3 vQ;
float n3(vec3 p,uint s){ vec3 b=floor(p); return noisy(ivec3(b),p-b,s); }
void look(out vec3 a,out vec3 N,out float h){ float time=vUp.w, foot=length(vP)*.0012, k=1.-smoothstep(.01,.05,foot); vec3 q=vQ+(vM.y>.5?vAxis.xyz*0.+vec3(time*.05,0.,0.):vec3(0.));
  float c0=n3(q*3.1,5u), c1=n3(q*8.7+c0,6u), c2=n3(q*31.,7u)*k, e=max(.004,foot), rope=sin((q.x+q.z*.4+c0*.16)*46.); vec3 g=vec3(0.);
  for(int i=0;i<3;i++){ vec3 d=vec3(0.); d[i]=e; vec3 f=vec3(0.); float E=max(.02,foot*2.); f[i]=E; g[i]=(n3((q+d)*31.,7u)-n3(q*31.,7u))/e*.0035*k+((n3((q+f)*vec3(2.2,6.,2.2),11u)-n3(q*vec3(2.2,6.,2.2),11u))*.05+(sin((q.x+f.x+(q.z+f.z)*.4+c0*.16)*46.)-rope)*.0022)/E; }
  N=normalize(vN); if(dot(N,vP)>0.) N=-N; N=normalize(N-(g-N*dot(g,N))*1.2);
  float line=min(abs(c0+c1*.35),abs(c1*.8-c0*.3+.12)), open=smoothstep(.05,.75,n3(q*1.3+7.,8u)+.55*vM.x), wide=mix(.012,.075,vM.x)+.30*open*open*vM.x, crack=1.-smoothstep(wide*.3,wide+.012+foot*.4,line);
  if(vM.y>.5){ float skin=smoothstep(-.12,.28,c0+c1*.5+.12*sin(time*.4+vM.w*30.)); h=vM.x*mix(1.,.40,skin)*mix(1.,.55,smoothstep(.0,.3,c2+.2)*skin); h=max(h,crack*.95*vM.x); }
  else { float whole=smoothstep(.55,.95,vM.x); h=max(crack*smoothstep(.01,.30,vM.x)*(.35+.65*vM.x)*(.35+.65*smoothstep(-.35,.25,n3(q*2.1+3.,9u))),whole*(.80+.2*c1)); h*=(.45+.55*open)*(.8+.2*smoothstep(.5,-.6,dot(N,vUp.xyz)))*(.88+.3*c2); }
  float c3=n3(q*vec3(97.,41.,97.),8u)*k; a=vec3(.017,.016,.018)*(1.+.5*c1+.28*c2+.3*c3+.22*rope*k); a=mix(a,vec3(.045,.041,.040),smoothstep(.1,.6,c0+c1*.5)*.6); }
)";
    // The light of the fires on everything around and their glow in the water.
    static constexpr const char* kFire=R"(
in vec2 vUv;
void main(){ vec3 d=lensRay(vUv), L=vec3(0.); float t=min(groundFar(vUv,d),1e4); vec3 p=d*t, C=vec3(1.,.26,.035);
  if(t<90.){ vec4 s=sheetAt(vUv); vec3 N; if(lMisc.z>.5) N=normalize(textureLod(tex7,vUv,0.).rgb*2.-1.); else { N=normalize(cross(dFdx(p),dFdy(p))); if(dot(N,d)>0.) N=-N; }
    if(s.a<5e4) for(int i=0;i<6;i++){ vec3 l=vFire[i].xyz-p; float r2=dot(l,l), r=sqrt(r2); L+=C*vFire[i].w*s.rgb*(max(dot(N,l)/max(r,.05),0.)*.8+.2)*exp(-uLost.rgb*RED*r*.7)/(r2+.35)*.3183; } L*=exp(-uLost.rgb*RED*t*.8); }
  for(int i=0;i<6;i++){ if(vFire[i].w<=0.) continue; float b=max(dot(vFire[i].xyz,d),0.), c=min(b,t); vec3 q=d*c-vFire[i].xyz; float m=dot(q,q); L+=C*vFire[i].w*.008*exp(-uLost.rgb*RED*(c+sqrt(m))*.8)/(sqrt(m)+.25)*(b>t?exp(-(b-t)*2.):1.); }
  o=vec4(rtsEncodeScene(L),1.); }
)";
    static constexpr const char* kSmoke=R"(
uniform highp sampler3D tex0; uniform highp sampler2D tex1;
layout(std140) uniform U1 { vec4 sLost,sLamp,sAim,sTint,sUp,sDrift,sBase[8],sHow[8],sFire[6]; };
// lost.w how far one sees; up.w seconds; drift.w how many; base.w radius of the mouth; how: thickness, speed at the mouth, luck, kind (1 black, 2 white, 3 ash, 4 steam)
float volumeEnd(vec2 uv,vec3 d){ vec2 n=vec2(textureSize(tex1,0)); float h=1.-texelFetch(tex1,clamp(ivec2(uv*n),ivec2(0),ivec2(n)-1),0).r; return lensFar(h,lensAlong(d)); }
vec3 mid(int i,float z){ return sBase[i].xyz+sUp.xyz*z+sDrift.xyz*(.035*pow(max(z,0.),1.45)); }
float wide(int i,float z){ return gasWide(z,sBase[i].w); }
bool volumeSpan(vec3 d,float end,out vec2 s){ s=vec2(1e9,0.); float most=min(end,sLost.w*1.15), u=dot(d,sUp.xyz);
  for(int i=0;i<int(sDrift.w);i++){ if(sHow[i].x<=0.) continue; vec3 b=sBase[i].xyz; float db=dot(d,b), ub=dot(sUp.xyz,b), k=max(1.-u*u,.02), tc=clamp((db-u*ub)/k,0.,most);
    for(int j=0;j<2;j++){ float z=max(dot(d*tc,sUp.xyz)-ub,0.); vec3 c=mid(i,z); tc=clamp(dot(c-sUp.xyz*dot(c,sUp.xyz),d-sUp.xyz*u)/k,0.,most); }
    float z=max(dot(d*tc,sUp.xyz)-ub,0.), r=wide(i,z)*1.9+.15; if(length(d*tc-mid(i,z))>r*1.35) continue; float h=r*1.7/max(sqrt(k),.22)*(1.+.3*abs(u)); s=vec2(min(s.x,max(tc-h,.05)),max(s.y,min(tc+h,most))); }
  return s.y>s.x; }
float volumeStep(vec3 p,float t,float foot,float last){ float h=4.; for(int i=0;i<int(sDrift.w);i++){ if(sHow[i].x<=0.) continue; float z=dot(p-sBase[i].xyz,sUp.xyz), r=wide(i,max(z,0.)), e=length(p-mid(i,max(z,0.))); h=min(h,max(e-r*1.6,0.)*.75+r*.15); } h=max(h,.02); return last>1e-8?max(min(h,.7/last),h*.25):h; }
float puff(float t,float s){ float a=sin(t*.83+s*9.+2.2*sin(t*.31+s*5.)), b=sin(t*2.7+s*3.+1.3*sin(t*1.1)); return .25+.75*pow(clamp(.55+.45*a+.18*b,0.,1.),2.2); }
// The solver's jet, its edge broken up by finer eddies that rise with it, as SpectraFX does with smokeDetail.
float crease_=1.;
float fume(int i,vec3 p,out float z){ vec3 q=p-sBase[i].xyz; z=dot(q,sUp.xyz); if(z<-.15) return 0.; float zz=max(z,0.), r=wide(i,zz), r0=sBase[i].w, time=sUp.w, luck=sHow[i].z; vec3 c=p-mid(i,zz); c-=sUp.xyz*dot(c,sUp.xyz); if(dot(c,c)>r*r*3.6) return 0.;
  if(r<1.2){ vec3 n=textureLod(tex0,(q-sUp.xyz*mod(time*sHow[i].y*.55,1.6))*.625+luck*5.3,0.).rgb-.5; c+=(n-sUp.xyz*dot(n,sUp.xyz))*r*2.1*smoothstep(-.05,.30,z)*smoothstep(1.2,.6,r); }      // eddies near the mouth push the whole stream about
  vec3 e=normalize(sDrift.xyz-sUp.xyz*dot(sDrift.xyz,sUp.xyz)); float g=gasJet(vec2(dot(c,e),dot(c,cross(sUp.xyz,e))),z,r0,sHow[i].y,time,luck); if(g<.004) return 0.;
  float l=log2(r), f=floor(l), w=l-f, low=0., high=0.;
  for(int k=0;k<2;k++){ float size=exp2(f+float(k)), v=sHow[i].y*pow(r0/max(size,r0),.5)*.7, m=k==0?1.-w:w; vec3 a=(q-sUp.xyz*mod(time*v,size/.30))/size*.30+vec3(luck*3.7,float(int(f)+k)*.31,luck*1.9); low+=m*textureLod(tex0,a,0.).r; vec4 b=textureLod(tex0,a*2.9+.37,0.); high+=m*(b.r*.6+b.b*.4); }
  crease_=clamp((low-.5)*1.5+(high-.5)*2.2+.5,0.,1.); float thin=pow(r0/r,1.2), body=g/max(thin,1e-3)*max(.025,1.+(low-.5)*4.4+(high-.5)*2.6), D=sHow[i].x*g*smoothstep(.22,.60,body)*smoothstep(-.12,.02,z); if(sHow[i].w>2.5&&sHow[i].w<3.5) D*=puff(time-zz/1.7,luck)*1.25; return D; }
vec3 tint(float k){ return k<1.5?vec3(.029,.028,.034):k<2.5?vec3(.86,.88,.86):k<3.5?vec3(.22,.205,.165):vec3(.62,.62,.60); }
float near_=.2, dent_=1.;
vec4 volumeMatter(vec3 p,float foot){ vec3 a=vec3(0.); float s=0., z, dent=0.; near_=0.; for(int i=0;i<int(sDrift.w);i++){ if(sHow[i].x<=0.) continue; float e=fume(i,p,z); s+=e; near_+=e*wide(i,z); dent+=e*crease_; a+=tint(sHow[i].w)*e; } near_/=max(s,1e-6); dent_=dent/max(s,1e-6); return s>0.?vec4(a/s,s):vec4(0.); }
// What the smoke between a place and the lamp leaves of its light: looks nearer than an eddy, then farther.
float shade(vec3 p,vec3 l,float w){ float s=0., z, h=0.; for(int k=0;k<3;k++){ float g=w*(k==0?.10:k==1?.22:.60); h+=g*.5; vec3 q=p+l*h; h+=g*.5; for(int i=0;i<int(sDrift.w);i++) if(sHow[i].x>0.) s+=fume(i,q,z)*g; } return .78*exp(-s*.55)+.22*exp(-s*.12); }
vec3 volumeLight(vec3 p,vec3 d,vec4 m,float foot){ float t=length(p); vec3 E=vec3(0.);
  if(sLamp.w>0.){ vec3 l=sLamp.xyz-p; float r=length(l); l/=max(r,1e-3); vec3 way=exp(-sLost.rgb*r), c=sTint.rgb*way; float full=sLamp.w/(1.+r*r*sTint.w), x=full*c.g*way.g/9.; vec3 k=c*way/max(c.g*way.g,1e-9); k=min(k,k*1.05/(k+.05));      // lampOn() of Undersea.h
    E+=c.g*full*(2.4/(x+1.4))*(k*way.g/way)*(smoothstep(.58,.95,dot(-l,sAim.xyz))*.98+.02)*shade(p,normalize(l+sUp.xyz*.55),near_)*mix(.22,1.35,dent_*dent_)*2.4;      // a fold between two eddies sees little of the lamp
    }
  for(int i=0;i<6;i++){ if(sFire[i].w<=0.) continue; vec3 l=sFire[i].xyz-p; float r2=dot(l,l), r=sqrt(r2); E+=vec3(1.,.26,.035)*sFire[i].w*exp(-sLost.rgb*r*.7-min(m.a*r*.12,3.))/(r2+.5); }
  return E*.0796*1.6*exp(-sLost.rgb*t); }
vec3 volumeGlow(vec3 p,vec4 m){ vec3 L=vec3(0.); for(int i=0;i<int(sDrift.w);i++) if(sHow[i].w>2.5&&sHow[i].w<3.5){ vec3 q=p-sBase[i].xyz; float z=dot(q,sUp.xyz), b=puff(sUp.w-max(z,0.)/2.6,sHow[i].z), n=textureLod(tex0,(q-sUp.xyz*sUp.w*2.)*.16,0.).g; float h=clamp(b*1.5*exp(-max(z,0.)/2.4)-length(q-sUp.xyz*z)*.16+(n-.5)*1.1,0.,1.); L+=vec3(1.,.07+.24*h*h,.02*h)*h*h*6.*exp(-sLost.rgb*vec3(.42,1.15,1.3)*length(p)); } return L; }
)";
    static constexpr const char* kFume=R"(
in vec2 vUv;
void main(){ vec3 d=lensRay(vUv); float end=groundFar(vUv,d), t; vec4 g=volumeAt(FUME,FUME_FAR,vUv,end,t); if(t<=0.||g.a>.999) discard;
  vec3 p=d*t, a=vMisc.x>1.5&&vMisc.x<2.5?vec3(.85):vAxis.w>.5&&vAxis.w<1.5?vec3(.50,.465,.36):vec3(.34,.33,.31); vec3 day=(dayAt(p)*a*.3183*.7*exp(-uLost.rgb*t)+waterGlow(d,t,uKd.w,uUp.xyz,daylight(uA.w,uSun.w)))*lGain.rgb;
  o=vec4(rtsEncodeScene(g.rgb+day*(1.-g.a)),1.-g.a); }
)";
    // Water of hundreds of degrees meets water of two: light bends in the streaks where they mix, over the mouth and along its edge.
    static constexpr const char* kHaze=R"(
in vec2 vUv;
void main(){ vec3 d=lensRay(vUv), U=uUp.xyz; float end=groundFar(vUv,d); vec2 off=vec2(0.);
  for(int i=0;i<8;i++){ float H=vHot[i].w; if(H<=0.) continue; vec3 b=vHot[i].xyz; float u=dot(d,U), k=max(1.-u*u,.02), t=max((dot(d,b)-u*dot(U,b))/k,.1); vec3 q=d*t-b; float z=dot(q,U); vec3 c=q-U*z; float w=.10*H+.20*max(z,0.), m=length(c)/w;
    if(end<t-w||m>2.2||z<-.12*H||z>H*3.2) continue; float force=exp(-m*m*.9)*smoothstep(-.12*H,.05*H,z)*exp(-z/(H*1.1))*smoothstep(.15,.6,t); if(force<.004) continue;
    vec3 a=q/(H*.62); a-=U*vUp.w*.95/H; vec4 n=textureLod(BOX,a*.5+vec3(float(i)*.37),0.), n2=textureLod(BOX,a*1.35+vec3(.3,float(i)*.21,.7),0.); vec2 g=vec2(n.a+n2.a*.6-.8,n.g*.6+n2.a-.8); off+=g*force*.034*min(H,1.2)/max(t,.8); }
  vec2 p=clamp(vUv+off,vec2(.001),vec2(.999)); vec3 q=texture(SHOT,p).rgb; q.r=mix(q.r,texture(SHOT,clamp(vUv+off*1.05,vec2(.001),vec2(.999))).r,.8); o=vec4(q,1.); }
)";
    // Gas: thousands of small bubbles, none of them round. At an open mouth some are embers instead, thrown up and soon dark.
    static constexpr const char* kBubble=R"(
out vec2 vQ; flat out vec4 vAtB; flat out vec4 vHow;
void main(){ int id=gl_VertexID/6, c=gl_VertexID%6; vec2 q=vec2(c==1||c==2||c==4?1.:-1.,c==2||c==4||c==5?1.:-1.); vec4 S=vPlume[id&7]; vQ=q; vAtB=vec4(0.); vHow=vec4(0.); gl_Position=vec4(2.,2.,2.,1.); if(S.w<=0.) return;
  uint h=hsh(ivec3(id,7,3),23u); vec3 r=h3(h); float a=float(h>>8&0xffffu)/65535., time=vUp.w; bool fire=vAxis.w>.5&&a>.62; vec3 p; float big, fade;
  if(fire){ float P=1.6+1.6*r.x, n=floor(time/P+r.y), g=fract(time/P+r.y)*P; vec3 k=h3(hsh(ivec3(id,int(n),1),5u)); float th=k.x*6.283, w=(vAxis.w<1.5?3.4:.9)*(.35+.65*k.y), e=1.-exp(-g*1.9); vec3 out1=(vEast.xyz*cos(th)+vNorth.xyz*sin(th))*(.25+.45*k.z)+vUp.xyz; p=S.xyz+out1*w*e-vUp.xyz*g*g*.22; big=.006+.022*k.z*k.z; fade=exp(-g*1.5); vHow=vec4(fade,1.,a,0.); }
  else { if(vAxis.w>1.5&&a>.35) return; float v=.20+.13*r.z, H=(vMisc.x>3.5?26.:14.)*(.5+.5*r.x), g=fract(time*v/H+r.y), z=g*H, m=.04+.055*z; float th=a*6.283*7.; p=S.xyz+vUp.xyz*z+(vEast.xyz*(cos(th)*r.x+.35*sin(time*2.3+a*50.)*.3)+vNorth.xyz*(sin(th)*r.x+.35*cos(time*1.9+a*70.)*.3))*m*S.w; p+=(vEast.xyz+vNorth.xyz*.4)*.035*pow(z,1.45);
    big=(.0016+.0085*r.y*r.z*r.z)*(1.+z*.03); fade=smoothstep(0.,.02,g)*smoothstep(1.,.8,g); vHow=vec4(fade,0.,a,r.z); }
  float d=length(p), s=max(big,d*.0009); vAtB=vec4(p,min(1.,big*big/(s*s))); vec4 g=vClip*vec4(p/vAt.w,1.); if(d/vAt.w>45.) return; vec2 px=vec2(length(vec3(vClip[0][0],vClip[1][0],vClip[2][0])),length(vec3(vClip[0][1],vClip[1][1],vClip[2][1]))); g.xy+=q*px*s/vAt.w; gl_Position=g; }
)";
    static constexpr const char* kBubbleSkin=R"(
in vec2 vQ; flat in vec4 vAtB; flat in vec4 vHow;
void main(){ float th=atan(vQ.y,vQ.x), T=vUp.w*(5.+4.*vHow.z)+vHow.z*60., d=length(vAtB.xyz), r=length(vQ*vec2(1.,1.+.55*vHow.w))/(.80+.13*sin(th*2.+T)+.07*sin(th*3.-T*1.3)); if(r>1.||dot(vAtB.xyz,uUp.xyz)>uKd.w) discard; vec3 c;
  if(vHow.y>.5) c=hot(vHow.x)*exp(-uLost.rgb*RED*d)*1.6*smoothstep(1.,.4,r);
  else { vec3 l; float rim=smoothstep(.50,.93,r)*smoothstep(1.,.95,r), g=smoothstep(.32,.0,length(vQ-vec2(-.28,.38))); c=(dayAt(vAtB.xyz)*lGain.rgb*.22+lampOn(vAtB.xyz,l)*.16)*(rim*.55+g*1.1+.05)*exp(-uLost.rgb*d); }
  o=vec4(rtsEncodeScene(c*vAtB.w*vHow.x*smoothstep(.10,.35,d)),1.); }
)";
};
} // namespace genesis::world
