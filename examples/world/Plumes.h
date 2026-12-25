#pragma once
// A layer of the world viewer: eruptions into space. Geysers of Enceladus and the E ring they feed, umbrellas of Io over open
// lava, the dark columns of Triton drawn out by the wind, and the plumes of Europa that nobody has confirmed (possible(), off by default).
//
//   bodies     every jet, curtain, umbrella is a hull whose pixels add up the dust along their own ray, so nothing is swapped on the way
//              from orbit into the jet; detail finer than a pixel is not asked for
//   lava       open lakes on the ground of Io, laid on the depth of the ground: crust in plates, melt in the cracks
//   grains     ice that flies past the eye inside a jet, lumps that fly out of a mouth and fall back beside it
//   column     the smoke of Triton rises in its thin air: a record of the engine's own gas solver (Gas.h); until that has come, noise
//   ring       the E ring of Saturn, seen best against the Sun
//
// Places and heights come from planet/Plumes.h, which says what was measured. Dust is drawn denser than it is, else a jet would be seen
// only on long exposures against the Sun: how the light depends on the Sun's side is kept. The page has to say so (docs/plumes.md).
#include "../planet/Plumes.h"
#include "Gas.h"
#include "Lava.h"
#include "Volume.h"
#include <functional>
#include <map>

namespace genesis::world {

class Plumes final : public Layer {
public:
    /// Metres of the ground over the radius of a body; false while it is not known.
    using Height=std::function<bool(int, Vec, double&)>;
    /// `after` puts back uniform slot 1, which belongs to the engine and is used here for the list of hulls.
    explicit Plumes(Height height, bool phone=false, std::function<void()> after={}) : height_(std::move(height)), after_(std::move(after)), phone_(phone) {}
    const char* name() const override { return "plumes"; }
    const std::string& error() const { return error_; }
    /// The moons and Saturn by their id of bodies.json; others are not listened to.
    void add(int body, std::string_view id) {
        if (id=="enceladus" || id=="io" || id=="triton" || id=="europa" || id=="saturn") bodies_[body].id=std::string(id);
    }
    /// How far the dust reaches, in radii of the body (of its outer ring at Saturn): so that it is drawn while the ball is beside the picture.
    static double reach(std::string_view id) { return id=="enceladus" ? 1.8 : id=="europa" ? 1.6 : id=="saturn" ? 3.6 : id=="io" ? 1.35 : 1.06; }
    bool has(int body) const { return bodies_.contains(body); }
    /// The plumes of Europa: suspected, not confirmed. Whoever turns them on has to say it beside the picture.
    void possible(bool on) { possible_=on; }
    bool possible() const { return possible_; }
    void instant(bool on) { instant_=on; }
    /// 0..1: how much of the vapour round the eye is left. Who goes down into the crack (Inside.h) would see nothing but white in it.
    void part(double k) { left_=k; }
    /// 0..1: how thick the dust round the eye is, for the sound and the words of the page.
    double inside() const { return inside_; }
    int drawn() const { return count_; }

    bool init(gfx::Device& dev) override {
        if (!noise_.init(dev,phone_ ? 32 : 64)) { error_=noise_.error(); return false; }
        const std::string head=std::string(kPlaceGlsl)+kBlock+kTorchGlsl, rays=std::string(kPlaceGlsl)+kBlock+kTorchGlsl+kLensGlsl+kGround;
        const std::string hull=head+kItems+kHull, dust=rays+kItems+kDust, lava=rays+kItems+planet::kLakeGlsl+kLavaGlsl+kLava, gas="#define GAS\n"+rays+"uniform highp sampler3D tex2;\n"+GasTape::glsl("tex2")+kItems+kDust, grain=head+kGrain, spray=head+kItems+kSpray, ring=rays+kRing;
        const auto pipe=[&](gfx::PipelineHandle& out, const std::string& v, const std::string& f, gfx::CullMode cull, gfx::BlendMode blend, const char* label) {
            gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.textureSlots=3; s.uniformSlots=2; s.label=label;
            const auto h=dev.createShader(s); if (!h.valid()) { error_=std::string(label)+": "+std::string(dev.lastError()); return false; }
            shaders_.push_back(h);
            gfx::PipelineDesc p; p.shader=h; p.indexType=gfx::IndexType::None; p.cull=cull; p.blend=blend; p.depthWrite=false; p.label=label;
            out=dev.createPipeline(p); if (!out.valid()) error_=std::string(label)+": "+std::string(dev.lastError());
            return out.valid(); };
        const auto small=[&] {      // the engine encodes for the picture alone, a target of our own keeps the light as it is
            const std::string own="#define rtsEncodeScene(c) (c)\n"+dust; gfx::ShaderDesc s; s.glslVertex=hull.c_str(); s.glslFragment=own.c_str(); s.textureSlots=3; s.uniformSlots=2; s.label="plumes, half size";
            const auto h=dev.createShader(s); if (!h.valid()) { error_=std::string(s.label)+": "+std::string(dev.lastError()); return false; } shaders_.push_back(h);
            gfx::PipelineDesc p; p.shader=h; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::Front; p.blend=gfx::BlendMode::Premultiplied; p.depthTest=false; p.depthWrite=false; p.colorFormat=gfx::PixelFormat::RGBA16F; p.label="plumes, half size";
            dustSmall_=dev.createPipeline(p); if (!dustSmall_.valid()) error_=std::string(dev.lastError()); return dustSmall_.valid(); };
        return pipe(dust_,hull,dust,gfx::CullMode::Front,gfx::BlendMode::Premultiplied,"plumes") && small() && pipe(lay_,head+kLayAt,kLay,gfx::CullMode::None,gfx::BlendMode::Premultiplied,"plumes into the picture") && pipe(gas_,hull,gas,gfx::CullMode::Front,gfx::BlendMode::Premultiplied,"column of Triton") && pipe(lava_,hull,lava,gfx::CullMode::Front,gfx::BlendMode::Premultiplied,"open lava") &&
               pipe(grain_,grain,kGrainSkin,gfx::CullMode::None,gfx::BlendMode::Additive,"grains of a geyser") && pipe(spray_,spray,kGrainSkin,gfx::CullMode::None,gfx::BlendMode::Additive,"ice thrown out of a crack") && pipe(ring_,kFullScreen,ring,gfx::CullMode::None,gfx::BlendMode::Additive,"E ring");
    }

    /// The record of rising gas, once, for Triton. The worker's rule is growTape().
    void wants(std::vector<Want>& list) override { if (gasFor_>=0 && !tape_.ready()) list.push_back({gasFor_,kGasTape,1}); }
    void give(gfx::Device& dev, int, const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) override { if (t==kGasTape) tape_.take(dev,bytes,size); }

    void prepare(gfx::Device& dev, const Frame& f) override {
        clock_=f.seconds;
        const auto i=bodies_.find(f.body); if (i==bodies_.end() || !wanted(i->second,f)) return;
        if (i->second.id=="triton" && f.altitude<6e5) gasFor_=f.body;
        noise_.step(dev,instant_ ? 1<<20 : phone_ ? 24 : 3);      // the slices of a phone are a sixteenth as large: behind the film three at a time took half a minute
        // A hundred soft jets over one another cost more than all the rest of the picture: near by they are drawn at half its size, as the ground's depth is.
        Moon& m=i->second; half_=-1; if (!noise_.ready() || m.id=="saturn" || (m.id!="io" && f.altitude>150e3)) return;
        const int w=std::max(1,f.width/2), h=std::max(1,f.height/2);
        if (w!=wide_ || h!=high_ || !small_.valid()) { drop(dev,small_); small_=target(dev,w,h,gfx::PixelFormat::RGBA16F,false,"plumes, half size"); wide_=w; high_=h; if (!small_.valid()) return; }
        block(dev,f,2); gather(m,f); if (m.items.empty()) { half_=f.body; return; }
        near_=1e30; for (const auto& q:m.items) near_=std::min(near_,std::sqrt(double(q.base.x)*q.base.x+double(q.base.y)*q.base.y+double(q.base.z)*q.base.z)-(q.base.w==Umbrella ? q.axis.w+2*q.how.x : 45e3));
        if (!openTargets(dev,{small_},true,false)) return;
        hulls(dev,f,dustSmall_,m.items); dev.endPass(); if (after_) after_(); half_=f.body;
    }

    void blend(gfx::Device& dev, const Frame& f) override {
        const auto i=bodies_.find(f.body); if (i==bodies_.end()) return;
        Moon& m=i->second;
        if (!wanted(m,f)) { m.items.clear(); return; }
        if (!noise_.ready()) return;
        const bool half=half_==f.body && small_.valid(); if (m.id=="saturn") block(dev,f);
        const auto bind=[&](gfx::PipelineHandle p) { dev.setPipeline(p); dev.setTexture(0,noise_.body()); dev.setTexture(1,f.groundDepth); };
        if (m.id=="saturn") { u_.how={float(phone_ ? 10 : 20),0,0,0}; bind(ring_); dev.setUniforms(0,&u_,sizeof(u_)); dev.draw(3); return; }
        if (!half) { block(dev,f); gather(m,f); } else if (const float foot=u_.light.w; u_.tint.z!=float(f.width)) { u_.light.w=foot*.5f; u_.tint.z=float(f.width); u_.tint.w=float(f.height); }
        count_=int(m.items.size()+m.smoke.size()); if (m.lakes.empty() && !count_) return;
        hulls(dev,f,lava_,m.lakes);
        if (!half) hulls(dev,f,dust_,m.items);
        else if (!m.items.empty()) { u_.drift.w=float(std::max(near_,.25)); dev.setPipeline(lay_); dev.setTexture(0,small_); dev.setUniforms(0,&u_,sizeof(u_)); dev.draw(3); u_.drift.w=26; }
        if (!m.smoke.empty()) dev.setTexture(2,tape_.texture()); hulls(dev,f,gas_,m.smoke);
        if (!m.spray.empty()) { const std::size_t n=std::min<std::size_t>(m.spray.size(),24); std::copy_n(m.spray.begin(),n,all_.items); dev.setPipeline(spray_); dev.setUniforms(0,&u_,sizeof(u_)); dev.setUniforms(1,&all_,sizeof(all_)); dev.draw(std::uint32_t(n)*(phone_ ? 200 : 700)*6); }
        if (after_) after_();
        if (inside_>.02) { dev.setPipeline(grain_); dev.setUniforms(0,&u_,sizeof(u_)); dev.draw(std::uint32_t((phone_ ? 500 : 1800)*inside_)*6); }
    }
    double ready() const override { return asked_ && clock_-looked_<1 ? noise_.share() : 1; }      // nobody waits for the jets of a moon that is left behind
    void shutdown(gfx::Device& dev) override {
        noise_.shutdown(dev); tape_.shutdown(dev); drop(dev,small_); half_=-1;
        for (auto* p:{&dust_,&gas_,&lava_,&grain_,&spray_,&ring_,&dustSmall_,&lay_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; }
        for (auto s:shaders_) dev.destroyShader(s);
        shaders_.clear(); for (auto& b:bodies_) { b.second.items.clear(); b.second.lakes.clear(); }
    }

private:
    static constexpr int kMost=220;
    enum Kind { Jet, Curtain, Umbrella, Lake };
    /// base: metres from the eye, kind; axis: unit, its scale or top; how: radius at the foot, growth, optical depth, seed; look: colour, or the way
    /// along a curtain, whose look.w and axis.w are the slants of its two ends and how.z and how.y its strengths there (it widens by .085); look.w: 0 falls back under its own weight, above it: a pipe so many metres long.
    struct Item { float4 base, axis, how, look; };
    struct All { Item items[kMost]; };
    struct Block { float clip[16]; float4 x, y, z; float lens[4], depth[4]; float4 eye, sun, light, how, drift, axis, tint; float4 torch[4]; };
    // eye.w radius of the body; sun.w seconds; light.w size of a pixel at one metre; how: steps, ground's depth is there, radius of the ball that hides, Io's warmth;
    // drift: the lattice of the grains, its side; axis: their way, length of a streak; tint: gravity, picture's size
    struct Moon { std::string id; std::vector<Item> items, lakes, smoke, spray; std::map<std::pair<int,int>,double> heights; };

    Height height_; std::function<void()> after_; bool phone_, possible_=false, instant_=false, asked_=false; double clock_=0, looked_=-1e9;
    std::map<int,Moon> bodies_;
    Noise noise_;
    std::vector<gfx::ShaderHandle> shaders_;
    GasTape tape_; int gasFor_=-1;
    gfx::PipelineHandle dust_, gas_, lava_, grain_, spray_, ring_, dustSmall_, lay_; gfx::TextureHandle small_; int wide_=0, high_=0, half_=-1; double near_=0;
    Block u_{}; All all_{};
    double left_=1; double leftAt(double away) const { const double t=std::clamp((away-300)/1500,0.,1.); return left_+(1-left_)*t*t*(3-2*t); }
    double inside_=0, best_=0; Vec blow_{0,1,0}; int count_=0;
    std::string error_;

    void hulls(gfx::Device& dev, const Frame& f, gfx::PipelineHandle p, const std::vector<Item>& list) {
        if (list.empty()) return;
        dev.setPipeline(p); dev.setTexture(0,noise_.body()); dev.setTexture(1,f.groundDepth); const std::size_t n=std::min<std::size_t>(list.size(),kMost); std::copy_n(list.begin(),n,all_.items);
        dev.setUniforms(0,&u_,sizeof(u_)); dev.setUniforms(1,&all_,sizeof(all_)); dev.draw(std::uint32_t(n)*36);
    }
    bool wanted(const Moon& m, const Frame& f) {
        if (m.id=="europa" && !possible_) return false;
        // The ring is wide: the planet itself may be small or behind the eye.
        const bool on=m.id=="saturn" ? f.pixels>12 && planet::length(f.eye)<4e9 : f.pixels>12;
        asked_|=on; if (on) looked_=f.seconds; return on;
    }

    void block(gfx::Device& dev, const Frame& f, int by=1) {
        aiverse::render::mat4 turn; const Vec body[3]={{1,0,0},{0,1,0},{0,0,1}};
        for (int c=0;c<3;++c) { const auto v=f.toSceneAxis(body[c]); turn.at(0,c)=v.x; turn.at(1,c)=v.y; turn.at(2,c)=v.z; }
        const auto m=f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view()*turn; std::copy(m.m,m.m+16,u_.clip);
        const Lens l=Lens::of(f); u_.x=pack(l.x); u_.y=pack(l.y); u_.z=pack(l.z,f.unit); std::copy(l.wide,l.wide+4,u_.lens); std::copy(l.clip,l.clip+4,u_.depth);
        const double foot=2*l.wide[1]/f.height;
        u_.eye=pack(f.eye,f.radius); u_.sun=pack(planet::normalize(f.toBodyAxis(f.sun)),std::fmod(f.seconds,7200.)); u_.light={f.sunColor.x,f.sunColor.y,f.sunColor.z,float(foot*by)};
        u_.how={float(phone_ ? 9 : 22),f.groundDepth.valid() ? 1.f : 0.f,float(f.radius-3000),0}; u_.tint={float(gravity(f.radius)),0,float(std::max(1,f.width/by)),float(std::max(1,f.height/by))}; f.torch.pack(u_.torch,[&](aiverse::render::float3 v) { return f.toBodyAxis(v); });
    }
    /// Ground under a mouth, m from the centre; asked anew near by, elsewhere now and then.
    double level(Moon& m, const Frame& f, int crack, int key, Vec d) {
        const auto k=std::make_pair(crack,key); const auto i=m.heights.find(k); const double r=planet::length(d*f.radius-f.eye);
        if (i!=m.heights.end() && r>30000 && (key*7+int(f.seconds*60))%32) return i->second;
        double h=i!=m.heights.end() ? i->second : 0; if (height_) height_(f.body,d,h);
        if (m.heights.size()>4000) m.heights.clear();
        return m.heights[k]=h;
    }
    static double gravity(double R) { return R>1.7e6 ? 1.796 : R>1.5e6 ? 1.314 : R>1e6 ? .779 : .113; }      // Io, Europa, Triton, Enceladus
    bool sees(Vec p, double size) const {      // p from the eye; roughly in front of the camera and not beneath the limb
        const double r=planet::length(p); if (r<size*1.5) return true;
        const Vec z{u_.z.x,u_.z.y,u_.z.z}; return -planet::dot(p,z)>-size;
    }

    static constexpr double kFan=.92;
    static constexpr float kIce[3]{.93f,.96f,1.f};
    /// One jet and the mist that hangs at its mouth; keeps in mind the one the eye stands in.
    void spout(Moon& m, const auto& put, Vec p, Vec axis, double wide, double grows, double strength, double i, double t) {
        const double much=strength*(.85+.15*std::sin(t*.13+i*2.4)*std::sin(t*.047+i)), away=planet::length(p);
        if (sees(p,2e5)) { put(m.items,Jet,p,axis,1,wide,grows,much,i*.618,kIce,0); if (away<9000) put(m.items,Jet,p,axis,70,wide*3.2,.35,much*.34*std::clamp((9000-away)/4000,0.,1.),i*.618+.3,kIce,0); }
        if (away<3000 && sees(p,900)) m.spray.push_back({pack(p,0),pack(axis,wide),{0,0,float(std::min(1.,much)*std::min(1.,(3000-away)/900)),float(i*.618)},{}});
        const Vec q=p*-1; const double s=planet::dot(q,axis); if (s<-20 || s>3000) return;
        const double w=wide+grows*std::max(s,0.), r=planet::length(q-axis*s), here=std::exp(-r*r/(2*w*w))*std::min(1.,9/w+.12);
        if (here>best_) { best_=here; blow_=axis; }
    }
    /// The grains that fly past the eye inside a jet.
    void around(const Frame& f) {
        inside_=std::clamp(best_*1.3,0.,1.); const auto part=[](double v) { return float(v-std::floor(v)); };
        const double side=26, speed=95; const Vec at=(blow_*std::fmod(speed*f.seconds,side*4096)-f.eye)*(1/side);
        u_.drift={part(at.x),part(at.y),part(at.z),float(side)}; u_.axis=pack(blow_,.85);
    }

    void gather(Moon& m, const Frame& f) {
        m.items.clear(); m.lakes.clear(); m.smoke.clear(); m.spray.clear(); inside_=0; best_=0;
        const double foot=u_.light.w, R=f.radius;
        const auto put=[&](std::vector<Item>& to, Kind k, Vec base, Vec axis, double tall, double wide, double grows, double thick, double seed, const float* tint, double pipe) {
            to.push_back({pack(base,k),pack(axis,tall),{float(wide+.45*foot*planet::length(base)),float(grows),float(thick),float(seed)},{tint[0],tint[1],tint[2],float(pipe)}}); };
        if (m.id=="enceladus") {
            const auto& jets=planet::jetsOfEnceladus();
            // The haze all jets make together, high over the pole.
            { const Vec p=planet::Vec{.0,-R,0}-f.eye; if (sees(p,3e5)) put(m.items,Jet,p,{0,-1,0},90e3,52e3,.30,.018,3.3,kIce,0); }
            for (std::size_t i=0;i<jets.size();++i) {
                const auto& j=jets[i]; const Vec p=j.at*(R+level(m,f,-1,int(i),j.at))-f.eye;
                spout(m,put,p,j.axis,6.5+3*planet::Stripes::wave(double(i)*3.1,5),.050+.022*planet::Stripes::wave(double(i)*2.3,9),j.strength*leftAt(planet::length(p)),double(i),f.seconds);
                // The strongest open into the fans that Cassini saw over the limb, tens of kilometres high.
                if (const double fan=std::clamp((j.strength-kFan)*4,0.,1.)*std::clamp((f.altitude-8e3)/3e4,0.,1.); fan>0 && sees(p,1e5)) put(m.items,Jet,p,j.axis,15e3,260,.13,.13*fan,double(i)*.618+.2,kIce,0);
            }
            // The curtain between them: pieces of the crack, finer towards the eye.
            const auto& s=planet::Stripes::get();
            std::vector<std::pair<double,Item>> more;
            const std::function<void(int,double,double,int)> hang=[&](int c, double a, double b, int depth) {
                const Vec p=s.mouth(c,a), q=s.mouth(c,b), mid=planet::normalize(p+q); const double away=planet::length(mid*R-f.eye)-(b-a)*.5;
                if (depth<8 && b-a>std::max(110.,away*(phone_ ? .7 : .35))) { hang(c,a,(a+b)/2,depth+1); hang(c,(a+b)/2,b,depth+1); return; }
                const Vec base=p*(R+level(m,f,c*32+depth,int(a),p))-f.eye, end=q*(R+level(m,f,c*32+depth,int(b),q))-f.eye;
                if (!sees(base+(end-base)*.5,25000)) return;
                const double whole=s.length_(c); // its strength at a place of the crack: neighbours meet at one value, the ends of the crack thin out to nothing
                const auto much=[&](double x) { return std::clamp(.55+.75*planet::Stripes::wave(x/9000,std::uint32_t(c)+61),.05,1.3)*std::clamp(std::min(x,whole-x)/6000,0.,1.)*leftAt(planet::length(s.mouth(c,x)*R-f.eye)); }; const Vec way=end-base; const float along[3]{float(way.x),float(way.y),float(way.z)};
                std::vector<Item> one; const Vec up=planet::normalize(p+q), on=planet::normalize(way-up*planet::dot(way,up)), over=planet::cross(up,on);
                const auto bend=[&](double x) { const Vec t=s.mouth(c,std::min(x+1500,s.length_(c)))-s.mouth(c,std::max(x-1500,0.)); return std::clamp(planet::dot(t,over)/std::max(planet::dot(t,on),1e-9),-1.5,1.5); };
                put(one,Curtain,base,up,bend(b),3.2,much(b),much(a),c+a*1e-4,along,bend(a)); more.push_back({away,one[0]}); };
            if (f.altitude<2.5e6) for (int c=0;c<s.size();++c) { const double whole=s.length_(c); const int n=std::max(1,int(whole/9000)); for (int k=0;k<n;++k) hang(c,whole*k/n,whole*(k+1)/n,0); }
            std::sort(more.begin(),more.end(),[](const auto& a, const auto& b) { return a.first<b.first; });
            for (const auto& i:more) if (m.items.size()<kMost) m.items.push_back(i.second);
            around(f);
            return;
        }
        int n=0;
        for (const auto& p:planet::kPlumes) {
            if (m.id!=p.body) continue;
            const Vec d=planet::direction(p.lat,p.lon); const auto a=planet::standing(d); const Vec base=d*(R+level(m,f,-2,n,d))-f.eye; const double seed=n++*.37+.11;
            if (!sees(base,std::max(p.tall,p.wide)*2)) continue;
            if (p.kind==planet::Plume::Umbrella) {
                put(m.items,Umbrella,base,d,p.tall,p.wide,p.lava>0 && std::hypot(p.lavaEast,p.lavaNorth)<p.lava*2 ? p.lava : 0,p.thick,seed,p.tint,0);
                if (p.lava>0) {
                    // Its level is the floor of the caldera, asked where there is no island.
                    const bool loki=p.lava>3e4; const auto o=planet::lakeOf(p,R); const Vec at=loki ? planet::normalize(o.up-o.north*(72e3/R)) : o.up; const double z=R+level(m,f,-3,n,at), over=planet::length(f.eye)-z;
                    if (over>0) { const double e=planet::dot(f.eye,o.east), w=planet::dot(f.eye,o.north), wide=loki ? 125e3 : p.lava*1.7; const auto part=[](double v) { return float(v-512*std::floor(v/512)); };
                        m.lakes.push_back({pack(o.up*z-f.eye,Lake),pack(o.up,p.lava),{float(wide),float(over),float(z),loki ? 0.f : float(n)},{float(e),float(w),part(e),part(w)}}); }
                }
            } else if (p.kind==planet::Plume::Vapour) {
                // Europa: jets along a crack as at Enceladus, the grains that fall back round them, thin gas far above.
                const auto& c=planet::Cleft::of(std::size_t(&p-planet::kPlumes));
                put(m.items,Jet,base,d,p.tall,p.wide*.35,.24,p.thick*.45,seed,p.tint,0);
                for (std::size_t k=0;k<c.jets.size();++k) { const auto& j=c.jets[k]; const Vec foot=j.at*(R+level(m,f,-8-n,int(k),j.at))-f.eye;
                    spout(m,put,foot,j.axis,7+3*planet::Stripes::wave(double(k)*3.1+seed,5),.048+.02*planet::Stripes::wave(double(k)*2.3+seed,9),j.strength,double(k)+seed*40,f.seconds);
                    if (k%3==1) put(m.items,Jet,foot,j.up,1500+700*double(k%2),420,.16,.034*j.strength,seed+double(k)*.27,kIce,0); }
            } else {
                // A straight column up to the still air of the upper layer, then the wind lays it over: pieces that follow the curve of the moon.
                if (tape_.ready()) put(m.smoke,Jet,base,planet::leaning(a,3,p.azimuth),p.tall*1.02,55,.17*.5,p.thick*1.5,seed,p.tint,p.tall*1.02);      // widens as gasWide() with the way up at a half
                else put(m.items,Jet,base,planet::leaning(a,3,p.azimuth),p.tall*1.02,150,.045,p.thick*1.5,seed,p.tint,p.tall*1.02);
                const Vec wind=planet::leaning(a,90,p.azimuth); const double az=6; double s=0, wide=520;
                for (int k=0;k<az;++k) {
                    const double run=p.wide*(k<2 ? .10 : .20), b=s+run; const auto on=[&](double x) { return planet::normalize(d+wind*(std::tan(x/R)))*(R+p.tall*(1-.10*x/p.wide)+400*std::sin(x/23000.+seed*9)*std::min(x/9000,1.)); };
                    const Vec from=on(s)-f.eye, to=on(b)-f.eye, way=to-from; const double grows=.040*(k<2 ? 1.2 : 1);
                    put(m.items,Jet,from,planet::normalize(way),planet::length(way),wide,grows,p.thick*std::pow(1-s/p.wide,.8)*.85,seed+s*1e-5,p.tint,planet::length(way)); wide+=grows*run; s=b;
                }
            }
        }
        if (m.id=="europa") around(f);
    }

    // Hulls are drawn by their far side: once a pixel, and also with the eye within.
    // ----- shaders: metres from the eye in the body's axes ---------------------------------------------------------------------
    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { mat4 pClip; vec4 uX,uY,uZ,uLens,uClip,pEye,pSun,pLight,pHow,pDrift,pAxis,pTint,aTorch,aTorchAt,aTorchTo,aTorchSpot; };
#define pShot pTint.zw
void frameOf(vec3 a,out vec3 u,out vec3 v){ u=normalize(abs(a.y)>.9?cross(a,vec3(1.,0.,0.)):cross(a,vec3(0.,1.,0.))); v=cross(a,u); }
)";
    static constexpr const char* kItems=R"(
struct Item { vec4 base,axis,how,look; };
// Numbers, not a list of Items: Direct3D's compiler spent a minute on every program that asked such a list by a changing number.
layout(std140) uniform U1 { vec4 pAll[880]; };
Item item(int i){ i*=4; return Item(pAll[i],pAll[i+1],pAll[i+2],pAll[i+3]); }
// How far up a jet is drawn. Above that it is wide and thinner than the eye tells: the haze of them all stands for it.
float jetTop(Item q){ return q.look.w>0.?q.look.w+1.2*(q.how.x+q.how.y*q.look.w):q.axis.w>2.?q.axis.w*4.:42000.; }
)";
    static constexpr const char* kHull=R"(
flat out int vId;
void main(){ int id=gl_VertexID/36, k=gl_VertexID%36, face=k/6, c=k%6; vId=id; Item q=item(id); int kind=int(q.base.w+.5);
  vec2 s=vec2(c==1||c==2||c==4?1.:-1.,c==2||c==4||c==5?1.:-1.); if(face==1||face==2||face==5) s.x=-s.x; vec3 b=face<2?vec3(s,face==0?1.:-1.):face<4?vec3(s.x,face==2?1.:-1.,s.y):vec3(face==4?1.:-1.,s);
  vec3 a=q.axis.xyz, u, v, p; float up=b.z*.5+.5; 
  if(kind==1){ u=normalize(q.look.xyz-a*dot(q.look.xyz,a)); v=cross(a,u); float h=9170.*up-170., side=3.*(q.how.x+.085*max(h,0.)); p=q.base.xyz+q.look.xyz*(b.x*.5+.5)+u*b.x*(60.+side*max(abs(q.look.w),abs(q.axis.w)))+v*b.y*side+a*h; }
  else if(kind==2){ frameOf(a,u,v); float r=q.how.x*1.06; p=q.base.xyz+(u*b.x+v*b.y)*r+a*(q.axis.w*1.03*up-(1.-up)*r*r*.5/pEye.w*1.1); }
  else if(kind==3){ frameOf(a,u,v); p=q.base.xyz+(u*b.x+v*b.y)*q.how.x*1.5+a*b.z*(500.+q.how.x*.09); }
  else { frameOf(a,u,v); float h=jetTop(q)*up-(1.-up)*q.how.x*1.3; p=q.base.xyz+(u*b.x+v*b.y)*3.2*(q.how.x+q.how.y*max(h,0.))+a*h; }
  gl_Position=pClip*vec4(place(p/uZ.w),1.); 
  // Only what stands in front of the whole eruption may hide it: the ground is met along the ray.
  float near_=clamp(length(q.base.xyz)-jetTop(q)*float(kind==0)-q.how.x*2.*float(kind>1)-q.axis.w*float(kind==2),0.,1e30)/uZ.w; vec4 g=pClip*vec4(place(vec3(uZ.xyz)*-max(near_,.25)),1.); gl_Position.z=g.z/g.w*gl_Position.w; }
)";
    // The half sized picture goes in at the depth where the nearest eruption begins: what stands before that hides it.
    static constexpr const char* kLayAt=R"(
out vec2 vUv; void main(){ vec2 s=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.); vUv=s*.5+.5; vec4 g=pClip*vec4(place(uZ.xyz*-max(pDrift.w/uZ.w,.25)),1.); gl_Position=vec4(s,g.z/g.w,1.); }
)";
    static constexpr const char* kLay=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o; void main(){ vec2 e=.75/vec2(textureSize(tex0,0)); // four taps take the grain of the steps out
  o=.25*(textureLod(tex0,vUv+e,0.)+textureLod(tex0,vUv-e,0.)+textureLod(tex0,vUv+vec2(e.x,-e.y),0.)+textureLod(tex0,vUv+vec2(-e.x,e.y),0.)); if(o.a<=0.&&o.r+o.g+o.b<=0.) discard; o.rgb=rtsEncodeScene(o.rgb); }
)";
    // How far a ray gets before the ground: the depth of the tiles, and the ball where there are none.
    static constexpr const char* kGround=R"(
uniform highp sampler3D tex0; uniform highp sampler2D tex1;
float ballFar(vec3 d,float R){ vec3 e=pEye.xyz; float l=length(e), b=dot(e,d), c=(l-R)*(l+R), h=b*b-c; if(c<=0.||h<=0.) return 1e30; float t=-b-sqrt(h); return t>0.?t:1e30; }
float groundFar(vec2 uv,vec3 d){ float e=ballFar(d,pHow.z); if(pHow.y>0.){
    // Four texels round the ray: one plane is drawn smooth, at an edge one of the sides is picked by its share, else the limb would go in steps.
    ivec2 n=textureSize(tex1,0); vec2 q=uv*vec2(n)-.5, f=fract(q); ivec2 b=ivec2(floor(q)), m=n-1; vec4 h=1.-vec4(texelFetch(tex1,clamp(b,ivec2(0),m),0).r,texelFetch(tex1,clamp(b+ivec2(1,0),ivec2(0),m),0).r,texelFetch(tex1,clamp(b+ivec2(0,1),ivec2(0),m),0).r,texelFetch(tex1,clamp(b+ivec2(1,1),ivec2(0),m),0).r), w=vec4((1.-f.x)*(1.-f.y),f.x*(1.-f.y),(1.-f.x)*f.y,f.x*f.y);
    float lo=min(min(h.x,h.y),min(h.z,h.w)), hi=max(max(h.x,h.y),max(h.z,h.w)), a=lensAlong(d), k=dot(h,w), l0=lensFar(lo,a), l1=lensFar(hi,a);
    if(max(l0,l1)>min(l0,l1)*1.25){ float mid=(lo+hi)*.5, r=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))); k=dot(step(vec4(mid),h),w)>r?hi:lo; }
    e=min(e,lensFar(k,a)); } return e; }
// Small grains throw most of the light on, away from the Sun; what comes back is weak.
// Fine ice is seen against the Sun; from the side a jet is a thin veil, .36 brighter than in truth (docs/plumes.md).
float glow(float c){ const float g=.80; float a=1.+g*g-2.*g*c; return min((1.-g*g)/(a*sqrt(a))*.16,3.2)+.10+.05*c*c; }
// 1 in the Sun, 0 in the shadow of the moon itself.
float lit(vec3 p){ vec3 c=pEye.xyz+p; float s=dot(c,pSun.xyz); if(s>0.) return 1.; float r=length(c-pSun.xyz*s); return smoothstep(-.0012,.0012,r/pEye.w-1.+s/pEye.w*.0004); }
// A bell that ends at r2 = 6.76, where the hull does.
float bell(float r2){ return max(exp(-.5*r2)-.0341,0.)*1.0353; }
vec3 lamp(vec3 p){ return aTorch.x>0.?aTorch.rgb*(torchBeam(p)*.35):vec3(0.); }
)";
    static constexpr const char* kDust=R"(
flat in int vId; layout(location=0) out vec4 o;
float hashed(vec2 p){ return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715)))); }
// Billows of dust that fly up at `speed`: every size is there only where it is a part of the width and wider than a pixel.
float billows(vec3 q,float s,float w,float foot,float speed,float seed){ float l=log2(max(w*5.,2.))*.5, b=floor(l), f=l-b, n=0., all=0.; float go=mod(speed*pSun.w,262144.)*.30;
  for(int k=0;k<4;k++){ float e=b-float(k)+1., size=exp2(2.*e), on=(k==0?f:k==3?1.-f:1.)*(k==0?1.:k==1?.8:k==2?.55:.35)*smoothstep(1.5,5.,size/foot*.12); if(on<=0.) continue; vec4 t=textureLod(tex0,vec3(q.xy,s*.30-go)/size+vec3(seed,seed*1.7+e*.23,seed*.6),max(0.,log2(foot*64./size)-1.)); n+=on*(t.a*.75+t.g*.45-.60); all+=on; }
  return all>0.?n/max(all,.6):0.; }
// Threads of a jet, about 1 on the mean: grains that left the crack at one spot keep one place `c` of the widening jet, and thick and thin
// spells of the crack fly up as long streaks. `foot`: a pixel in the measure of c.
float threads(vec2 c,float s,float foot,float seed){ float t=s*.0042-mod(pSun.w,7200.), l=log2(max(foot*64.,1e-6)); vec3 o=vec3(seed*1.31,seed*2.17,seed*.73);
  vec4 a=textureLod(tex0,vec3(c,t*.0061)+o,max(l,0.)), b=textureLod(tex0,vec3(c*3.1+(a.gb-.5)*.22,t*.017)+o.zxy,max(l+1.63,0.));
  float n=(a.a*.75+a.g*.45-.60)*2.6+(b.a*.75+b.g*.45-.60)*1.7; return exp(clamp(n*1.55,-3.,1.5))*.92; }
void main(){ Item q=item(vId); int kind=int(q.base.w+.5); vec2 uv=gl_FragCoord.xy/pShot; vec3 d=lensRay(uv); float end=groundFar(uv,d), t0=0., t1=end; vec3 a=q.axis.xyz, o0=-q.base.xyz, u, v; 
  float s0=dot(o0,a), ds=dot(d,a), w0=q.how.x, m=kind==1?.085:q.how.y, H=q.axis.w, seed=q.how.w; int N=int(pHow.x); float c=dot(d,pSun.xyz), jit=hashed(gl_FragCoord.xy+fract(pSun.w*7.13)*vec2(47.,17.));
  if(kind==2){
    // Dust thrown up at one speed at every angle: the paraboloid z = H - r^2/4H holds all of it and is brightest at its skin.
    float A2=1./(4.*H)+.5/pEye.w, qa, qb, qc; vec3 qo=o0-a*s0, qd=d-a*ds; qa=A2*dot(qd,qd); qb=2.*A2*dot(qo,qd)+ds; qc=A2*dot(qo,qo)+s0-H; float h=qb*qb-4.*qa*qc; if(h<=0.) discard; h=sqrt(h); float k=-.5*(qb+(qb<0.?-h:h)), x0=k/max(qa,1e-20), x1=qc/k; if(qa<1e-12){ x0=-1e30; } t0=max(min(x0,x1),0.); t1=min(max(x0,x1),end); if(t1<=t0) discard;
    frameOf(a,u,v); N=N*2; float speed=sqrt(2.*pTint.x*H); float T=1.; vec3 L=vec3(0.); float mid=clamp(-dot(qo,qd)/max(dot(qd,qd),1e-12),t0,t1);
    for(int i=0;i<N;i++){ // half of the steps go to the axis, where the column is thin
      float x=(float(i)+jit)/float(N), e, g; { float y=x*2.-1.; float sg=y<0.?-1.:1.; y=abs(y); float span=y<0.?0.:1.; float half_=sg<0.?mid-t0:t1-mid; e=mid+sg*half_*y*y; g=half_*2.*y*2./float(N)+half_*.35/float(N*N); }
      vec3 p=d*e, w=p-q.base.xyz; float zz=dot(w,a), r=length(w-a*zz); zz+=r*r*.5/pEye.w; if(zz<0.) continue; float env=1.-(zz+r*r/(4.*H))/H; env=max(env,0.); float R0=length(vec2(r,zz));
      float foot=pLight.w*e, sq=sqrt(env); vec2 dir=vec2(dot(w,u),dot(w,v))/max(r,1.);
      // The two ways a grain can come here: still rising, or falling back.
      float up=r/(2.*H*(1.+sq)+1.), dn=r/max(2.*H*(1.-sq),r*.02); float tu=length(vec2(r,r/max(up,1e-4)))/speed, td=length(vec2(r,r/max(dn,1e-4)))/speed;
      float lod=max(0.,log2(foot/H*64.)); vec4 n1=textureLod(tex0,vec3(dir*atan(up)*1.15,(pSun.w-tu)*.0016/sqrt(H/75000.))+seed,lod), n2=textureLod(tex0,vec3(dir*atan(dn)*1.15,(pSun.w-td)*.0016/sqrt(H/75000.))+seed,lod);
      float fil=exp(clamp((n1.a*.75+n1.g*.45-.60)*5.2,-2.6,1.5)), fall=exp(clamp((n2.a*.75+n2.b*.45-.60)*4.6,-2.4,1.4));
      float wide=smoothstep(q.how.x,q.how.x*.62,r), skin=1./sqrt(env+.012), Wc=H*.012+zz*.15, core=exp(-r*r/(2.*Wc*Wc))*exp(-zz/(H*.55)); if(core>.01) core*=threads(vec2(dot(w,u),dot(w,v))/Wc*.14,zz*.35,foot/Wc*.14,seed);
      float D=(.115*skin*(.45*fil+.75*fall)*wide*(1.-smoothstep(.0,.35,1.-zz/(H*.02+1.)))+ .055*skin*fall*wide*smoothstep(0.,.12,zz/H) + 2.3*core*(.4+.6*fil))/(1.+3.*pow(R0/H,2.));
      float k2=q.how.z*D/H*11., al=1.-exp(-k2*g); vec3 E=pLight.rgb*glow(c)*1.25*lit(p)+vec3(1.,.34,.08)*(m>0.?.55*exp(-R0/(m*2.2+H*.05)):0.)+lamp(p)+vec3(.0035,.004,.005);
      vec3 col=mix(q.look.rgb,vec3(.95,.93,.88),clamp(core*2.,0.,.7)); L+=T*al*E*col; T*=1.-al; }
    L/=1.+.55*max(L.r,max(L.g,L.b)); o=vec4(rtsEncodeScene(L),1.-T); return; }
  if(kind==1){
    // A sheet over a piece of the crack; neighbours share its ends.
    float Lc=length(q.look.xyz); u=q.look.xyz/Lc; u=normalize(u-a*dot(u,a)); v=cross(a,u); float q0=dot(o0,v), qd=dot(d,v), k=2.6; vec2 I=vec2(0.,end); bool out_=false;
    for(int i=0;i<2;i++){ float sg=i==0?1.:-1., A=sg*qd-k*m*ds, B=sg*q0-k*(w0+m*s0); if(abs(A)<1e-9){ if(B>0.) out_=true; } else if(A>0.) I.y=min(I.y,-B/A); else I.x=max(I.x,-B/A); }
    float x0=(-160.-s0)/ds, x1=(9000.-s0)/ds; // it reaches under the ground, which cuts it: a coarse tile leaves no gap at its foot
     if(abs(ds)>1e-7){ I.x=max(I.x,min(x0,x1)); I.y=min(I.y,max(x0,x1)); } else if(s0<-160.||s0>9000.) discard;
    // Its ends are planes that both neighbours have in common, so that a bent crack shows no seam.
    for(int i=0;i<2;i++){ float k2=i==0?q.look.w:q.axis.w, sg=i==0?1.:-1., A=sg*(dot(d,u)+k2*qd), B=sg*(dot(o0,u)+k2*q0-(i==0?0.:Lc))+60.; if(abs(A)<1e-9){ if(B<0.) out_=true; } else if(A>0.) I.x=max(I.x,-B/A); else I.y=min(I.y,-B/A); }
    if(out_||I.y<=I.x) discard; t0=I.x; t1=I.y; }
  else {
    // The cone of the jet, 2.6 widths out.
    float K=2.6, top=jetTop(q); vec3 qo=o0-a*s0, qd=d-a*ds; float W=w0+m*s0, M=m*ds, A=dot(qd,qd)-K*K*M*M, B=dot(qo,qd)-K*K*W*M, C=dot(qo,qo)-K*K*W*W, h=B*B-A*C; vec2 I=vec2(0.,end);
    if(h<=0.){ if(A>0.||C>0.) discard; } else { h=sqrt(h); float k=-(B+(B<0.?-h:h)), x0=k/(abs(A)<1e-12?1e-12:A), x1=abs(k)>0.?C/k:0.; vec2 r=vec2(min(x0,x1),max(x0,x1)); if(A>0.) I=vec2(max(I.x,r.x),min(I.y,r.y)); else if(ds>0.) I.x=max(I.x,r.y); else I.y=min(I.y,r.x); }
    float lo=q.look.w>0.?-1.2*w0:-w0*2.; if(abs(ds)>1e-7){ float x0=(lo-s0)/ds, x1=(top-s0)/ds; I.x=max(I.x,min(x0,x1)); I.y=min(I.y,max(x0,x1)); } else if(s0<lo||s0>top) discard;
    if(I.y<=I.x) discard; t0=I.x; t1=I.y; frameOf(a,u,v); }
  // A jet too thin to be seen along this ray is not marched.
  float seen=1.; if(kind==0&&q.look.w<=0.&&H<=2.){ float s=max(min(s0+ds*t0,s0+ds*t1),0.), W=w0+m*s; seen=smoothstep(.0012,.0045,q.how.z*4.4*(.62*exp(-s/2600.)+.30*exp(-s/16000.)+.08)/(W*max(W,18.))*min(t1-t0,5.*(w0+m*max(s0+ds*t0,s0+ds*t1)))*2.); if(seen<=0.) discard; }
  float T=1.; vec3 L=vec3(0.); float span=t1-t0; bool pipe=kind==0&&q.look.w>0., haze=kind==0&&H>2.&&!pipe;
  // Steps grow with the distance where the eye stands inside.
  float near_=max(t0,w0*.4), ratio=t1/near_; bool grow=ratio>6.; float before=t0;
  // The mouth never blows evenly: spells of it fly up and lean the jet a little to and fro.
  vec4 gust=vec4(.5); if(kind==0&&!pipe&&!haze){ float s=clamp(s0+ds*(grow?t0:t0+span*.5),0.,1e5), g=s*.0030*(1.+7./(1.+s*.004))-mod(pSun.w,7200.); gust=textureLod(tex0,vec3(seed*1.9,seed*.7+.37,g*.021),max(0.,log2(pLight.w*t0/max(s+400.,1.)*64.))); gust.a=clamp(1.+3.2*(gust.a*.75+gust.g*.45-.60),.3,2.); }
  // From outside a jet is a smooth bell across: few steps are enough.
  if(!grow&&!pipe) { N=min(N,kind==1?12:9); jit=mix(.5,jit,.6); }
  for(int i=0;i<N;i++){ float x=(float(i)+1.)/float(N), next=grow?near_*pow(ratio,x):t0+span*x; if(grow&&i==0) next=max(next,t0+1e-3); float dt=next-before, e=before+dt*jit; before=next; if(dt<=0.) continue;
    vec3 p=d*e, w=p-q.base.xyz; float s=dot(w,a), W=w0+m*max(s,0.), foot=pLight.w*e, D, gain=1.; vec3 loc;
    if(kind==1){ float y=dot(w,v), r=y/W; loc=vec3(y,dot(w,u),0.); float ends=smoothstep(-60.,60.,loc.y+q.look.w*y)*(1.-smoothstep(-60.,60.,loc.y+q.axis.w*y-length(q.look.xyz))); D=.05*mix(q.how.z,q.how.y,clamp(loc.y/length(q.look.xyz),0.,1.))*bell(r*r)/W*(.30*exp(-max(s,0.)/3200.)+.70*exp(-max(s,0.)/420.))*ends*smoothstep(-160.,-50.,s)*(1.-smoothstep(5000.,9000.,s)); D*=threads(vec2(loc.x/W*.13,loc.y/1500.),s,foot*max(1./1500.,.13/W),seed)*clamp(1.+1.6*billows(vec3(loc.x,loc.y*1.,0.),s,W*1.6,foot,140.,seed),0.,4.); }
    else { vec3 y=w-a*s; float r2=dot(y,y)/(W*W), edge=1.-smoothstep(2.2,6.6,r2); loc=vec3(dot(y,u),dot(y,v),0.);
      if(pipe){ float e2=smoothstep(-W,W,s)*(1.-smoothstep(-W,W,s-q.look.w+(w0<400.?r2*W*.3:0.)));      // the pieces of a cloud fade over into each other
#ifdef GAS
        vec2 at=loc.xy; float t=mod(pSun.w,7200.), luck=fract(seed*3.7), n=billows(loc,s*.8,W*.8,foot,14.,seed), g; at*=exp(-1.1*n); g=gasJet(at,s*.5,w0,40.,t,luck);
        D=q.how.z*1.7/w0*g*e2*(.25+1.5*smoothstep(-.30,.32,n));
        if(D>1e-7){ vec3 to=vec3(dot(pSun.xyz,u),dot(pSun.xyz,v),dot(pSun.xyz,a))*W*.55; float g2=gasJet(at+to.xy,(s+to.z)*.5,w0,40.,t,luck); float n2=billows(loc+vec3(to.xy,0.)*.5,(s+to.z*.5)*.8,W*.8,foot,14.,seed); gain=clamp(1.35*exp(-.8*q.how.z*g2*W/w0)*(1.+1.7*(n-n2)),.12,1.7); }
#else
        float go=q.how.y>.0449&&w0<400.?22.:12., n=billows(loc,s*.8,W*.8,foot,go,seed); r2*=exp(-2.4*n); D=q.how.z*.75/W*bell(r2)*e2*smoothstep(-.32,.30,n);
        // Soot is thick enough to shade itself: less light where more of it lies towards the Sun.
        if(D>0.){ vec3 to=vec3(dot(pSun.xyz,u),dot(pSun.xyz,v),dot(pSun.xyz,a)); float n2=billows(loc+vec3(to.xy,0.)*W*.3,(s+to.z*W*.3)*.8,W*.8,foot,go,seed); gain=clamp(.72+1.9*(n-n2)+.22*dot(vec3(loc.xy,0.),to)/W,.12,1.7); }
#endif
      }
      else if(haze){ float near2=H<100.?1.:0.; D=threads(loc.xy/W*.11,(H<9000.&&H>100.?-s:s)*min(3.,1500./H),foot/W*.11,seed); r2*=exp(.9-.9*min(D,2.)); D*=q.how.z*.40/W*bell(r2)*edge*exp(-max(s,0.)/H)*(H>100.?1.-smoothstep(1.8,3.9,s/H):1.)*mix(w0/W*.6+.4,1.,near2)*smoothstep(-w0*1.5,w0*.5,s); }
      else { // number per metre falls with height, the width grows: a dense root and a long faint veil
        // Torn into threads that fly up with it; it comes out of the dark of the crack, not out of a point.
        float h=max(s,0.), f=.62*exp(-h/2600.)+.30*exp(-h/16000.)+.08*exp(-h/70000.), n=billows(loc,s*2.,W*1.3,foot,240.,seed); float far=smoothstep(25.,140.,foot); vec2 q2=loc.xy/W+(gust.rb-.5)*1.1*(1.-.8*far)*smoothstep(0.,120.,s)/(1.+s*.0002); r2=dot(q2,q2); float k=threads(q2*.15,s,foot/W*.15,seed); r2*=exp(.7-.7*min(k,2.)-1.3*n*(1.-.85*far));
        D=.40*q.how.z*f*11./(W*max(W,18.))*bell(r2*1.5)*edge*k*k*smoothstep(-w0*3.,w0*7.,s)*(1.-smoothstep(22000.,42000.,s))*seen;
        D*=clamp(1.+2.6*n*(1.-.7*far),.04,4.)*mix(gust.a,1.,far*.7); } }
    float al=1.-exp(-D*dt), sh=lit(p); vec3 tint=kind==1?vec3(.93,.96,1.):q.look.rgb, E;
    if(pipe) E=pLight.rgb*(.30+.45*glow(c))*sh*gain*1.5+lamp(p)+vec3(.004); else E=pLight.rgb*(glow(c)*1.7+.36)*sh+lamp(p)+vec3(.0035,.0042,.0055);
    L+=T*al*E*tint; T*=1.-al; if(T<.01) break; }
  L/=1.+.55*max(L.r,max(L.g,L.b));         // film gives way where a thick jet stands against the Sun, so its billows stay
  o=vec4(rtsEncodeScene(L),1.-T); }
)";
    // Lakes of lava: crust in plates that drift and break, melt in the cracks and along the shore.
    static constexpr const char* kLava=R"(
flat in int vId; layout(location=0) out vec4 o;
// how: the hull, the eye over the melt, radius of its level, the lake (0: Loki); look: the eye from the middle, east and north, m, and the same modulo 512.
void main(){ Item q=item(vId); vec2 uv=gl_FragCoord.xy/pShot; vec3 d=lensRay(uv), a=q.axis.xyz, east=normalize(cross(vec3(0.,1.,0.),a)), north=cross(a,east), n0=normalize(pEye.xyz);
  // The level of the melt is a ball: met along the ray itself, exact close by where the depth of the ground is coarse.
  float h=q.how.y, Rf=q.how.z, B=dot(n0,d)*(Rf+h), c=h*(2.*Rf+h), D=B*B-c; if(h<=0.||B>=0.||D<=0.) discard; float t=c/(-B+sqrt(D)), g=groundFar(uv,d); if(g<t*.985-.03) discard;
  bool loki=q.how.w==0.; float R=q.axis.w; vec2 ray=vec2(dot(d,east),dot(d,north)); vec3 n=normalize(pEye.xyz+d*t); float down=max(-dot(d,n),.05), foot=pLight.w*t/max(down,.12);
  vec2 p=(q.look.xy+ray*t)*(pEye.w/Rf); if(dot(p,p)>q.how.x*q.how.x) discard; float e=lakeShore(p,R,loki,foot);
  // Where the crust founders against the wall: a few metres, in stretches; the longest in the south and by the northern capes.
  float place=fine(p/(loki?8200.:1500.),21u)*.65+fine(p/(loki?1900.:420.),22u)*.35, act=smoothstep(loki?.60:.42,loki?.74:.62,place+(loki?.10*exp(-pow((p.y+88e3)/26e3,2.))+.10*exp(-pow((p.y-78e3)/22e3,2.)):0.));
  float lip=(1.5+5.*fine(p/60.,23u))*act;
  if(e<=0.){ // the wall and the rubble in its light
    float s=26.+foot; if(lip<=.05||e<-6.*s) discard; o=vec4(rtsEncodeScene(vec3(1.,.27,.05)*.16*act*lip/(lip+foot)*exp(e/s)*min(1.,-e/6.+.2)),0.); return; }
  // The front of renewal: the crust sinks along it and the melt lies open behind; on Loki it goes round the island from the south-west against the clock, 1..3 km a day.
  float w; { vec2 k=vec2(0.); float warp=(fine(p/9000.,24u)-.5)*7000.+(fine(p/2100.,25u)-.5)*1900.+(fine(p/480.,26u)-.5)*430.+(fine(p/110.,27u)-.5)*90.+(fine(p/26.,28u)-.5)*20.; if(foot<2.) warp+=(fine(p/6.,29u)-.5)*4.;
    if(loki) w=(-1.02-atan(p.y,p.x))*length(p)+warp; else { float x=fine(p/R*1.7,35u)*3.+warp/R*.35+pSun.w*2e-5; w=fract(x)*R*.33; } }
  float age=w>0.?w/.03:4e7, near=min(age,e<lip?(e+.3)*20.:4e7), stir=loki?max(act*exp(-e/160.)*.75,w>0.?.85*exp(-w/1300.):0.):max(.42*exp(-e/(R*.5)),.34); 
  vec2 fp=q.look.zw+ray*t;
  // Close by the crust has a height of its own: march down the ray from the top of its folds.
  float lift=0.; if(foot<.05&&h>.02){ float top=min(.17,h*.8), k0=t*(h-top)/h, k1=t*(h+.42)/h, was=0., x=k0; for(int i=1;i<=30;i++){ float u=float(i)/30., s=mix(k0,k1,u*u*.6+u*.4); vec2 at=q.look.zw+ray*s; float y=h-s*down; if(y<lavaLift(at,foot,near)){ float lo=was>0.?was:k0, hi=s; for(int j=0;j<5;j++){ float m=(lo+hi)*.5; if(h-m*down<lavaLift(q.look.zw+ray*m,foot,near)) hi=m; else lo=m; } s=hi; x=s; break; } was=s; x=s; } t=x; fp=q.look.zw+ray*t; p=(q.look.xy+ray*t)*(pEye.w/Rf); }
  Lava m=lavaAt(p,fp,foot,near,stir);
  if(foot>1.5){ float s=foot*.6+7.; m.glow+=vec3(1.,.30,.05)*.55*(7./s*(w>0.||s>w?exp(-abs(w)/s):0.)*float(loki)*smoothstep(1.5,6.,foot)+lip/(lip+foot)*exp(-e/(lip+foot*.6+.1))*.9); }
  // Rafts of different age, and pale frost of sulphur dioxide where the crust is old and cold.
  { vec2 k=mat2(.8,.6,-.6,.8)*p+vec2(fine(p/5200.,55u),fine(p/5200.,56u))*4200.+vec2(fine(p/1300.,57u),fine(p/1300.,58u))*900.*smoothstep(320.,90.,foot); float r1=fine(k/11000.+3.,51u), r2=mix(fine(k.yx/2600.,52u),.5,smoothstep(130.,420.,foot)), r3=mix(fine(k/640.,53u),.5,smoothstep(35.,100.,foot)); vec3 raft=lavaPlates(p+vec2(r1,r2)*2600.,5200.,54u,0); m.skin*=.72+.75*raft.z*r2+.35*(r3-.5); float veil=smoothstep(.56,.80,r1*.6+r2*.3+r3*.2)*smoothstep(0.,60000.,loki?abs(w):0.); m.skin=mix(m.skin,vec3(.20,.16,.095),veil*.13); }
  vec3 v=n; float dark=1.; if(foot<.6){ float k=max(foot*1.2,.0015), h0=lavaLift(fp,foot,near); vec2 dh=vec2(lavaLift(fp+vec2(k,0.),foot,near)-h0,lavaLift(fp+vec2(0.,k),foot,near)-h0)/k; dh*=smoothstep(.6,.2,foot); v=normalize(n-east*dh.x-north*dh.y); dark=mix(1.,clamp(1.+h0*2.6,.25,1.),smoothstep(.6,.22,foot));
    float up=dot(n,pSun.xyz); if(foot<.05&&up>.02){ vec2 to=vec2(dot(pSun.xyz,east),dot(pSun.xyz,north))/up; for(int i=1;i<=8;i++){ float s=float(i*i)*.0055; dark*=1.-.55*smoothstep(0.,.012,lavaLift(fp+to*s,foot,near)-h0-s); } } }
  // Glass of a quick chill: black, but it throws the Sun back.
  vec3 light=pLight.rgb*lit(d*t+n*40.), half_=normalize(pSun.xyz-d); float up=max(dot(v,pSun.xyz),0.), nh=max(dot(v,half_),0.), r2=.055, x=nh*nh*(r2-1.)+1., fres=.045+.955*pow(1.-max(dot(-d,half_),0.),5.), spec=up>0.?r2/(3.1416*x*x)*fres*.22:0.;
  vec3 L=(m.skin*up+vec3(spec)*step(.0,up))*light*dark; vec3 torch=lamp(d*t); L+=torch*(m.skin*1.8+.05*pow(max(dot(v,-d),0.),18.)); L+=m.skin*(.004+vec3(1.,.30,.06)*(w<0.?3.2*exp(w/9.):0.)*float(foot<8.)*(.35+.65*clamp(dot(v,n)*1.6-.9,0.,1.)))+m.glow*2.6*mix(1.,.6+.4*dark,.5);
  float in_=smoothstep(0.,max(foot*.7,.04),e); o=vec4(rtsEncodeScene(L)*in_,in_); }
)";
    static constexpr const char* kGrain=R"(
out vec2 vQ; flat out float vK;
void main(){ int id=gl_VertexID/6, c=gl_VertexID%6; vec2 q=vec2(c==1||c==2||c==4?1.:-1.,c==2||c==4||c==5?1.:-1.); uint h=uint(id)*0x9E3779B1u; h^=h>>15; h*=0x85EBCA77u; h^=h>>13; uint g=h*0xC2B2AE3Du; g^=g>>16; vec3 r=vec3(h&0xffffu,h>>16,g&0xffffu)/65535.; float k=float(g>>16)/65535., side=pDrift.w;
  vec3 p=(fract(r+pDrift.xyz)-.5)*side; float d=length(p); vQ=q; vK=0.; gl_Position=vec4(2.,2.,2.,1.); vec3 a=pAxis.xyz, s=cross(a,p); float sl=length(s); if(d<.35||sl<.02) return; s/=sl; float big=(.0009+.0045*k*k*k), w=max(big,d*pLight.w*.55);
  vK=min(1.,big/w)*smoothstep(side*.5,side*.3,d)*smoothstep(.35,1.2,d); p+=a*q.y*pAxis.w*(.35+.65*k)*.5+s*q.x*w; gl_Position=pClip*vec4(place(p/uZ.w),1.);
  vec3 e=pEye.xyz; float cc=dot(normalize(p),pSun.xyz); const float G=.72; float A=1.+G*G-2.*G*cc; vK*=(.25+min((1.-G*G)/(A*sqrt(A))*.35,4.))*step(0.,max(dot(e,pSun.xyz),length(e-pSun.xyz*dot(e,pSun.xyz))-pEye.w)); if(aTorch.x>0.) vK+=aTorch.x*.8*torchCone(p); }
)";
    // Lumps too heavy for the gas: every one flies its own parabola out of the mouth and falls back beside it. 700 a mouth, 200 on a phone (pHow.x).
    static constexpr const char* kSpray=R"(
out vec2 vQ; flat out float vK;
void main(){ int many=pHow.x<12.?200:700, all=gl_VertexID/6, id=all%many, c=gl_VertexID%6; Item j=item(all/many); vec2 q=vec2(c==1||c==2||c==4?1.:-1.,c==2||c==4||c==5?1.:-1.);
  uint h=(uint(id)+uint(j.how.w*4096.)*977u)*0x9E3779B1u; h^=h>>15; h*=0x85EBCA77u; h^=h>>13; uint g=h*0xC2B2AE3Du; g^=g>>16; vec4 r=vec4(h&0xffffu,h>>16,g&0xffffu,g>>16)/65535.;
  float G=pTint.x, tall=4.+620.*r.x*r.x*r.x, v=sqrt(2.*G*tall), T=2.*v/G, t=fract(pSun.w/T+r.y)*T, turn=r.z*6.2832, wide=.05+.30*r.w*(1.-.6*r.x); vec3 a=j.axis.xyz, u, w; frameOf(a,u,w);
  vec3 go=a+(u*cos(turn)+w*sin(turn))*wide, up=normalize(pEye.xyz+j.base.xyz), at=j.base.xyz+(u*cos(turn*7.)+w*sin(turn*7.))*j.axis.w*.5+go*v*t-up*(.5*G*t*t), way=go*v-up*G*t;
  float d=length(at), big=min(.04+.34*r.w*r.w*r.w,d*.004); vec3 s=cross(way,at); float sl=length(s); vQ=q; vK=0.; gl_Position=vec4(2.,2.,2.,1.); if(d<.5||sl<1e-3) return; s/=sl;
  float wd=max(big,d*pLight.w*.6), len=max(wd,length(way)*.012); at+=normalize(way)*q.y*len+s*q.x*wd; gl_Position=pClip*vec4(place(at/uZ.w),1.);
  vec3 e=pEye.xyz; float cc=dot(normalize(at),pSun.xyz), A=1.52-1.44*cc; vK=min(1.,big/wd*4.)*min(1.,wd*5./len)*j.how.z*(.7+min(.48/(A*sqrt(A))*.35,3.))*step(0.,max(dot(e,pSun.xyz),length(e-pSun.xyz*dot(e,pSun.xyz))-pEye.w));
  if(aTorch.x>0.) vK+=min(1.,big/wd)*aTorch.x*.8*torchCone(at); }
)";
    static constexpr const char* kGrainSkin=R"(
in vec2 vQ; flat in float vK; layout(location=0) out vec4 o; void main(){ float k=(1.-vQ.x*vQ.x)*(1.-vQ.y*vQ.y); k*=k*vK; o=vec4(rtsEncodeScene(vec3(.95,.97,1.)*k*.55),1.); }
)";
    // Fed by Enceladus, 3 to 8 radii of Saturn, thickest at the moon's own way; units: radii.
    static constexpr const char* kRing=R"(
in vec2 vUv; layout(location=0) out vec4 o;
void main(){ vec3 d=lensRay(vUv), e=pEye.xyz/pEye.w; float end=min(groundFar(vUv,d),ballFar(d,pEye.w*.95))/pEye.w, k=.55, t0=0., t1=end; if(abs(d.y)>1e-6){ float a=(-k-e.y)/d.y, b=(k-e.y)/d.y; t0=max(t0,min(a,b)); t1=min(t1,max(a,b)); } else if(abs(e.y)>k) discard;
  float A=dot(d.xz,d.xz), B=dot(e.xz,d.xz), C=dot(e.xz,e.xz)-64., h=B*B-A*C; if(h<=0.) discard; h=sqrt(h); t0=max(t0,(-B-h)/max(A,1e-9)); t1=min(t1,(-B+h)/max(A,1e-9)); if(t1<=t0) discard; float s=0., n=pHow.x, dt=(t1-t0)/n, j=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
  for(float i=0.;i<n;i++){ vec3 p=e+d*(t0+dt*(i+j)); float r=length(p.xz), H=.085+.030*max(r-3.95,0.)+.02*max(3.95-r,0.), f=r<3.95?pow(max(r/3.95,.01),15.):pow(3.95/r,7.); s+=f*exp(-abs(p.y)/H)*smoothstep(8.,6.8,r)*smoothstep(2.9,3.3,r)*dt; }
  float c=dot(d,pSun.xyz); const float g=.86; float a=1.+g*g-2.*g*c; float P=min((1.-g*g)/(a*sqrt(a)),30.); o=vec4(rtsEncodeScene(vec3(.62,.80,1.)*pLight.rgb*s*(.002+.0060*P)),1.); }
)";
};
} // namespace genesis::world
