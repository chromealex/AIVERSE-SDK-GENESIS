#pragma once
// A planet without a ground: from its overview down through haze and clouds to where the gas glows by itself.
//
//   ball     the measured map, folded by ever finer eddies; the rings throw their shadow on it
//   sheets   the same map and eddies around the eye, three squares, each four times finer
//   volume   haze, clouds and gas of GiantAir.h, shaped by the sheets and marched by Volume.h; from 1450 km down it takes the
//            ball's place, so what was seen from space is what one flies into
//
// Pressure, temperature, light and heights of the clouds come from dive.json, which says what was measured and what is computed.
// The shapes of the clouds are drawn, and gas and haze are clearer than they are: at 10 bar one would see 40 km and no cloud.
#include "GiantAir.h"
#include "IceGiant.h"
#include "Rings.h"
#include "Storms.h"
#include <map>
#include <memory>

namespace genesis::world {

/// What the scene knows of a giant besides its air.
struct GiantLook {
    double radius=1, flat=0;                // equatorial, m; flattening
    double gain=1.2;                        // of the map
    double detail[3]{.006,.05,3};           // size of the largest eddies (radii), their contrast, how flat they are
    double haze[3]{.7,.7,.7};               // colour of the air at the rim
    double air=.001;                        // its height, radii
    double inner=0, outer=0, ringGain=1;    // rings, radii
    double diveLat=18;
    double unit=1;                          // metres in the lengths this layer counts by, see Giant::unit()
    double storm[2]{0,0};                   // 0..1: how much the clouds are wound up in ovals and curls, how much light and dark they show
    double tones[4][3]{{.28,.085,.02},{.030,.055,.13},{.86,.74,.55},{.76,.82,.90}};      // holes and tops of the clouds: in the belts, at the poles; then the same for the tops
    double glow[4]{0,0,0,0};                // own light of hot gas beside a white cloud in full sun, by day; its share by night, over 1: contrast of a planet without a star
    double hexagon=0;                       // sine of the latitude of a jet with six corners; 0: none
    double seed=0, lean=0;                  // of a planet nobody has seen: its curls and clouds have places of their own; how much further from the poles, sine of latitude, their torn clouds reach
    IceLook ice;                            // Uranus and Neptune: clouds of methane high over the others
    std::vector<Hurricane> hurricanes;

    /// From the "view" of a body in the scene: detail, haze, storm, tones, hexagon and hurricanes.
    void read(const aiverse::Json& v) {
        for (std::size_t i=0;i<3;++i) { if (v.has("detail")) detail[i]=v["detail"][i].toDouble(); if (v.has("haze")) haze[i]=v["haze"][i].toDouble(); }
        if (v.has("glow")) for (std::size_t i=0;i<4;++i) glow[i]=v["glow"][i].toDouble();
        if (v.has("storm")) for (std::size_t i=0;i<2;++i) storm[i]=v["storm"][i].toDouble();
        if (v.has("tones")) for (std::size_t i=0;i<4;++i) for (std::size_t j=0;j<3;++j) tones[i][j]=v["tones"][i][j].toDouble();
        if (v.has("hexagon")) hexagon=std::sin(std::atan(std::tan(v["hexagon"].toDouble()*planet::kPi/180)*(1-flat)*(1-flat)));
        if (v.has("seed")) { seed=v["seed"].toDouble(); lean=v["lean"].toDouble(); }
        if (v.has("ice")) { ice.read(v["ice"]); if (!ice.shadow) outer=0; }
        const char* storms=v.has("spots") ? "spots" : "hurricanes"; if (!v.has(storms)) return;      // spots: storms that are made up with the planet, not on the list of the page
        for (const auto& q:v[storms].items()) { Hurricane h; if (hurricanes.size()<Storms::kMost && Hurricane::read(q,h)) hurricanes.push_back(h); }
    }
    /// Where the noise of the clouds begins on this planet, m: none for those that were seen.
    Vec shift() const { const auto part=[&](double k) { return seed*k-std::floor(seed*k); }; return seed>0 ? Vec{(part(.6180339)-.5)*8e6,(part(.7548777)-.5)*8e6,-(part(.6180339)-.5)*4e6} : Vec{}; }
};

struct GiantQuality {
    double pixels=.3e6; int steps=76, noise=128, sheet=1024, curls=8, folds=15;      // sheet: side of the squares round the eye, pixels; how many sizes of curls and of folds
    int face=0, stroke=0, strips=1, deep=56;       // a phone does not work the eddies out in every pixel but paints them on squares of so many pixels, so many of them a frame; 0: never. strips: frames one march of the clouds takes; deep: steps under them, on a phone at a part of the size
    static GiantQuality phone() { return {.036e6,40,64,512,5,11,768,12000,16,28}; }
};

class Giant final : public Layer {
    friend struct GiantProbe;                // giant_steady_check.cpp: is a cloud the same from everywhere
public:
    /// Closer than kOpen metres to the clouds the wheel no longer brings the eye to them but takes both down; at kLow it is the end.
    static constexpr double kOpen=250e3, kLow=1.5e3, kBend=25e3;

    explicit Giant(GiantQuality q={}) : quality_(q) {}
    const char* name() const override { return "giants"; }
    const std::string& error() const { return error_; }

    bool init(gfx::Device& dev) override {
        const auto b=dev.info().backend;
        if ((b!=gfx::Backend::GLES3 && b!=gfx::Backend::GL33) || !dev.supports(gfx::PixelFormat::RGBA16F) || !dev.supportsRenderTargetPasses()) { error_="giants: this backend cannot draw them yet"; return false; }
        const std::string head="#define CURLS "+std::to_string(quality_.curls)+"\n#define FOLDS "+std::to_string(quality_.folds)+"\n#define SHEET "+std::to_string(quality_.sheet)+".\n"+Rings::kNoise+kOwn;
        ok_=ball_.init(dev,"giant",{head+kPlaceGlsl+weathered(kBody)+kLensGlsl+"uniform sampler2D tex0,tex1; uniform highp sampler3D tex2;\n#define uMap tex0\n#define uRing tex1\n"+std::string(IceLook::kGlsl)+Storms::kCliff+Storms::kPaint+kEddies+kTops+(quality_.face ? "#define PAINTED\n"+std::string(kPainted) : std::string())+kBall,quality_.face ? 7 : 3,quality_.face ? 3 : 1,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Opaque,true,true}) &&
            sheet_.init(dev,"giant sheet",{head+weathered(kSheetBlock)+"uniform sampler2D tex0;\n#define uMap tex0\n"+std::string(IceLook::kGlsl)+Storms::kCliff+Storms::kPaint+kEddies+kSheet,1,1,{gfx::PixelFormat::RGBA16F}}) &&
            (!quality_.face || face_.init(dev,"giant face",{head+weathered(kSheetBlock)+"#define FACE\nuniform sampler2D tex0;\n#define uMap tex0\n"+std::string(IceLook::kGlsl)+Storms::kCliff+Storms::kPaint+kEddies+kSheet,1,1,{gfx::PixelFormat::RGBA8,gfx::PixelFormat::RGBA8}})) &&
            place_.init(dev,"giant air",{std::string(kPlaceGlsl)+weathered(kBody)+kLensGlsl+VolumePass::kAtGlsl+(quality_.strips>1 ? "#define HELD\n" : "")+kPut,2,quality_.strips>1 ? 3 : 1,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true});
        Program::Desc deep{head+kPlaceGlsl+weathered(kBody)+kLensGlsl+"uniform sampler2D tex0; uniform highp sampler3D tex1;\n#define uMap tex0\n"+std::string(IceLook::kGlsl)+Storms::kCliff+Storms::kPaint+kEddies+"#define DEPTHS "+std::to_string(quality_.deep)+"\n"+(quality_.strips>1 ? "#define ASIDE\n" : "")+kDeep,2,1,{quality_.strips>1 ? gfx::PixelFormat::RGBA16F : gfx::PixelFormat::RGBA8},quality_.strips>1 ? gfx::BlendMode::Opaque : gfx::BlendMode::Premultiplied}; deep.behind=true;
        ok_=ok_ && deep_.init(dev,"giant inside",deep) && (quality_.strips<2 || lay_.init(dev,"giant inside in the picture",{"uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o; void main(){ vec4 c=texture(tex0,vUv); o=vec4(rtsEncodeScene(c.rgb)*c.a,c.a); }",1,1,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied}));
        const std::uint32_t none=0; gfx::TextureDesc d; d.width=d.height=1; d.data=&none; d.label="no rings"; none_=dev.createTexture(d);
        if (!ok_) error_=ball_.error()+sheet_.error()+face_.error()+place_.error()+deep_.error();
        return ok_ && none_.valid();
    }
    /// dive.json: every planet by its id.
    bool file(gfx::Device&, const std::uint8_t* p, std::size_t size) override {
        try { book_=aiverse::Json::parse(std::string(reinterpret_cast<const char*>(p),size)); } catch (const std::exception&) { return false; }
        for (auto& [i,p]:planets_) open(*p);
        return book_.has("saturn");
    }
    /// The body takes this name of the book; sunlight there, the Earth's is 1.
    void add(int body, const std::string& id, const GiantLook& look, double sunlight) { auto p=std::make_unique<Planet>(); p->id=id; p->look=look; p->sunlight=sunlight; p->weather=weather(look); open(*p); planets_[body]=std::move(p); }
    /// The same with the air at hand, one entry of the book: a planet of another star.
    void add(int body, const std::string& id, const GiantLook& look, double sunlight, const aiverse::Json& air) {
        add(body,id,look,sunlight); Planet& p=*planets_[body]; GiantAir a; if (p.open || !a.open(air,sunlight)) { if (!p.open) error_="giants: "+id+" has no profile"; return; }
        // Hot light air stands tens of times higher than Jupiter's. The whole planet is counted in lengths so much longer, so its clouds keep the size they have for the shaders.
        const double unit=std::max(air["breath"].boolean() ? .2 : 1.,a.scale()/kScale);      // air of nitrogen lies three times lower than Jupiter's, and so do its clouds (docs/eola.md)
        p.open=p.air.open(air,sunlight,unit); p.look.unit=unit; p.look.radius/=unit; for (auto& h:p.look.hurricanes) for (double* l:{&h.wide,&h.high,&h.eye,&h.inner,&h.wind}) *l/=unit; p.weather=weather(p.look);
    }
    /// How many metres one of Jupiter's is there: kOpen, kLow and the clouds are so much larger.
    double unit(int body) const { const auto* p=find(body); return p ? p->look.unit : 1; }
    /// Pictures of the body, owned by the caller.
    void skin(int body, gfx::TextureHandle map, gfx::TextureHandle rings) { if (auto* p=find(body)) { if (p->map.id!=map.id) p->ask.fill(true); p->map=map; p->rings=rings; p->fresh=true; } }

    /// True: this layer draws the ball, nobody else should.
    bool draws(const Frame& f) const { const auto* p=find(f.body); return ok_ && p && p->map.valid() && f.pixels>30; }
    /// The way down is open: the numbers are there.
    bool deep(int body) const { const auto* p=find(body); return p && p->open; }
    /// The air moves and has lightning: every frame is a new one.
    bool within() const { return within_; }
    /// Of the level of 1 bar above the radius, m; dir from the centre, unit.
    double level(int body, Vec dir) const { const auto* p=find(body); if (!p) return 0; const double k=1-p->look.flat, y=dir.y/k; return p->look.unit*p->look.radius*(1/std::sqrt(dir.x*dir.x+y*y+dir.z*dir.z)-1); }
    /// How far below that level the camera has its foot when it looks from this distance.
    double sunk(int body, double distance) const {
        const auto* p=find(body); if (!p || !p->open || distance>=kOpen*p->look.unit) return 0;
        const double t=std::min(1.,std::log(kOpen*p->look.unit/distance)/std::log(kOpen/kLow)); return p->look.unit*kBend*std::sinh(std::asinh(-(p->air.floor(p->look.radius)+kLow)/kBend)*t);
    }
    /// The distance that brings the eye to this height over 1 bar when it looks so far away from straight down.
    double reach(int body, double height, double tilt) const {
        double a=std::log(kLow*unit(body)), b=std::log(1e10); const double c=std::max(std::cos(tilt),.02);
        for (int i=0;i<60;++i) { const double m=(a+b)/2, d=std::exp(m); (d*c-sunk(body,d)<height ? a : b)=m; }
        return std::exp((a+b)/2);
    }
    /// Its heights are in lengths of unit(body) metres.
    const GiantAir* air(int body) const { const auto* p=find(body); return p && p->open ? &p->air : nullptr; }
    void instant(bool on) { instant_=on; }
    /// 1: all it can; less when the graphics card does not keep up.
    void effort(double e) { effort_=std::clamp(e,.3,1.); }
    /// A phone: how much more it gets done in a picture than the weakest (Tempo::ample()), and whether the eye flies through by itself, as in the film. There clouds that are new
    /// twice a second look like a row of stills: they are drawn softer then and at least every fourth picture.
    void pace(double ample, bool flies) { ample_=std::max(1.,ample); flies_=flies; }
    /// Pictures one march takes, and how many pixels it has.
    struct Cut { int strips; double pixels; };
    static Cut cut(const GiantQuality& q, double ample, bool flies) {
        if (q.strips<2) return {q.strips,q.pixels}; const double part=q.pixels/q.strips*ample;      // what one picture may do
        return flies ? Cut{std::clamp(int(std::ceil(q.pixels/(part*4/3))),2,4),std::min(q.pixels,part*4/3*4)} : Cut{std::clamp(int(std::ceil(q.strips/ample)),2,q.strips),q.pixels};
    }

    void prepare(gfx::Device& dev, const Frame& true_) override {
        Planet* p=find(true_.body); if (!p || !ok_) return;
        const Frame f=counted(*p,true_);
        if (p==planets_.begin()->second.get()) within_=false;
        p->share=p->under=0; if (!draws(f)) { p->seen=false; return; }
        body(*p,f); p->lens=Lens::of(f); if (quality_.face) paint(dev,*p,f);
        const double z=p->z; if (!p->open) { p->seen=false; return; }
        // The noise and the programs are made behind the picture while the planet is still far.
        if (!p->made && !p->failed) { p->made=make(dev,*p); p->failed=!p->made; }
        if (p->made && !squares(dev,*p)) { p->failed=true; error_="giant: sheets"; }
        const bool built=p->made && p->pass.ready(dev); if (p->pass.broken()) { p->failed=true; error_=p->pass.error(); }
        const int slices=quality_.face ? 4 : 1; if (z>5e7) { if (!p->failed) noise_.step(dev,2*slices); p->seen=false; return; }
        asked_=true; if (p->failed || !noise_.step(dev,instant_ ? 1<<30 : 5*slices) || !built) { if (quality_.face && z<kTop && !p->failed) paints_=true; return; }
        { const double low=p->air.decks().back().low-3e4; p->under=p->air.inside().rows.empty() || !deep_.ready(dev) ? 0 : smooth(-low,-low+2.6e5,-z); } 
        if (p->under>0 && quality_.strips>1) {      // soft and without edges: a few pixels are enough, a whole picture of it stopped a phone's card
            const double k=std::sqrt(.013e6/(double(f.width)*f.height)); Frame small=true_; small.width=std::max(2,int(f.width*k)); small.height=std::max(2,int(f.height*k));
            if (small.width!=insideWide_ || small.height!=insideHigh_ || !inside_.valid()) { drop(dev,inside_); inside_=target(dev,insideWide_=small.width,insideHigh_=small.height,gfx::PixelFormat::RGBA16F,false,"giant inside"); }
            if (inside_.valid() && openTargets(dev,{inside_},true,true)) { inside(dev,*p,small); dev.endPass(); }
        }
        const auto bind=[&] { dev.setTexture(1,p->table); dev.setTexture(2,p->rings.valid() ? p->rings : none_); for (int j=0;j<kSheets;++j) dev.setTexture(3+j,p->sheets[j]); dev.setUniforms(1,&p->block,sizeof(p->block)); dev.setUniforms(2,&p->storm,sizeof(p->storm)); };
        if (p->under>=1) { within_=true; p->seen=false; return; }      // nothing of the air is left to see
        if (quality_.face && z<kTop && !warmed_ && !lies(*p)) { warmed_=true; block(*p,f); VolumePass::Shot s; s.lens=p->lens; s.width=s.height=32; s.steps=8; p->pass.warm(dev,noise_,s,bind); }
        if (quality_.face && (z>=kTop || !lies(*p))) { p->seen=false; return; }      // paint() lays the sheets, stroke by stroke; until then the ball is what is seen
        if (z>=kTop) { if (z<4e6) { if (p->fresh) { for (bool& l:p->laid) l=false; p->fresh=false; } spread(dev,*p,false); } p->seen=false; return; }      // the sheets are laid on the way, one a frame
        within_=true; if (!quality_.face) spread(dev,*p,p->fresh || instant_ || (!p->seen && !lies(*p))); p->fresh=false;
        // On a phone one march takes several frames: what it is asked with stays as it was when it began.
        if (!p->seen || p->pass.begins()) {
        if (!p->seen) p->well=planet::normalize(f.eye); const Cut now=cut(quality_,ample_,flies_); if (!p->seen || flies_!=p->flies) { p->pixels=now.pixels; p->flies=flies_; }      // another size forgets what was gathered: only when one comes in
        block(*p,f);
        VolumePass::Shot& s=p->shot; s={}; s.strips=instant_ ? 1 : now.strips; s.lens=p->lens; s.move=p->seen ? f.eye-p->eye : Vec{}; s.reset=!p->seen || planet::length(s.move)>3e5;
        const double k=std::min(.5,std::sqrt(p->pixels*effort_/(double(f.width)*f.height))); s.width=std::max(2,int(std::ceil(f.width*k))); s.height=std::max(2,int(std::ceil(f.height*k))); s.steps=int(quality_.steps*(.6+.4*effort_)*(p->storm.within() && quality_.strips<2 ? 1.5 : 1));      // a torn wall far away takes more steps, or it is full of holes
        p->eye=f.eye; p->seen=true;
        }
        VolumePass::Shot& s=p->shot;
        bool drawn=false;
        for (int i=instant_ ? 14 : 1;i>0;--i) {
            drawn=p->pass.draw(dev,noise_,s,bind);
            s.move={}; s.reset=false;
        }
        if (!drawn) { paints_=true; return; }
        p->share=1-smooth(7e5,kTop,z);
    }
    /// The ball and its air, drawn first on the way to a giant: they take a sixth to a quarter of a second each.
    void heavy(std::vector<gfx::PipelineHandle>& to) const override { if (ok_) { to.push_back(ball_.pipeline()); to.push_back(place_.pipeline()); } }
    bool dress(gfx::Device& dev, const Frame&, std::size_t k) override { (k ? place_ : ball_).use(dev); dev.setTexture(0,none_); dev.setTexture(1,none_); if (quality_.face && !k) for (int i=3;i<7;++i) dev.setTexture(i,none_); return true; }
    void opaque(gfx::Device& dev, const Frame& f) override {
        const Planet* p=find(f.body); if (!p || !draws(f) || p->share>=1) return;
        ball_.use(dev); dev.setTexture(0,p->map); dev.setTexture(1,p->rings.valid() ? p->rings : none_); if (noisy_) dev.setTexture(2,noise_.body()); put(dev,*p,f,true);
        if (quality_.face) {
            struct { float4 at[kFaces], east[kFaces], north[kFaces]; } u{}; for (int i=0;i<kFaces;++i) { const auto& q=p->faces[i]; dev.setTexture(3+i,q.there ? q.map : none_); dev.setTexture(5+i,q.there ? q.rise : none_); u.at[i]=pack(q.at.at,q.there ? q.half : 0); u.east[i]=pack(q.at.east); u.north[i]=pack(q.at.north); }
            dev.setUniforms(2,&u,sizeof u);
        }
        dev.draw(3);
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        const Planet* p=find(f.body); if (!p || !draws(f)) return;
        if (p->under<1) { place_.use(dev); dev.setTexture(0,p->share>0 ? p->pass.color() : none_); dev.setTexture(1,p->share>0 ? p->pass.far() : none_); put(dev,*p,f); if (quality_.strips>1) dev.setUniforms(2,&p->pass.shown(),sizeof(VolumePass::View)); dev.draw(3); }
        if (p->under<=0) return;
        if (quality_.strips<2) inside(dev,*p,f); else if (inside_.valid()) { lay_.use(dev); dev.setTexture(0,inside_); dev.draw(3); }
    }
    double ready() const override { return std::exchange(asked_,false) && !noise_.ready() ? noise_.share() : std::exchange(paints_,false) ? .9 : 1; }
    /// The squares around the eye, 25 MB: nobody is over this giant any more.
    void rest(gfx::Device& dev, int body) override {
        if (auto* p=find(body)) { for (auto& s:p->sheets) drop(dev,s); for (auto& q:p->faces) { drop(dev,q.map); drop(dev,q.rise); q.there=false; } for (auto& t:p->spare) drop(dev,t); p->job=-1; for (bool& l:p->laid) l=false; p->seen=false; p->fresh=true; }
    }
    void shutdown(gfx::Device& dev) override {
        for (auto& [i,p]:planets_) { drop(dev,p->table); for (auto& s:p->sheets) drop(dev,s); for (auto& q:p->faces) { drop(dev,q.map); drop(dev,q.rise); } for (auto& t:p->spare) drop(dev,t); p->pass.shutdown(dev); }
        planets_.clear(); drop(dev,none_); noise_.shutdown(dev); ball_.shutdown(dev); sheet_.shutdown(dev); face_.shutdown(dev); lay_.shutdown(dev); drop(dev,inside_); place_.shutdown(dev); deep_.shutdown(dev); ok_=warmed_=false;
    }

private:
    static constexpr int kSheets=3, kFaces=2; int insideWide_=0, insideHigh_=0; static constexpr double kTop=1.45e6, kDark=6e5;
    static constexpr double kHalf[kSheets]={16384e3,4096e3,1024e3};                  // half sides of the sheets, m
    static constexpr double kScale=45e3;            // how high the air of the largest planets here may stand before it counts in longer lengths, m
    static constexpr double kPeriod[6]={260e3,74e3,21e3,6100,1750,500};                          // of the noise, m
    static constexpr double kWide[5]={2.3e6,1.5e6,9e5,9.1e4,5e4};      // the same of what is wide: groups of towers, ridges, sheets of haze, rain twice
    struct Weather { float4 storm, tones[4]; Storms::Sky sky; float4 ice; };      // as kWeather
    struct Body { float4 eye, sun, light, rings, detail, haze, more, tone, white, glow, veil, far, farLight; Weather weather; };      // as kBody
    struct Block {                                                                                // as kAir
        float4 up, east, north, star, hub, lid, band, share, well, bolt, po[kSheets], pe[kSheets], pn[kSheets], no[6], deck[5], tint[5], wide[5], sharp;
    };
    struct Frame3 { Vec at, up, east, north; };
    struct Square { gfx::TextureHandle map, rise; Frame3 at; double half=0; bool there=false; };      // half: of the side, radii
    struct Planet {
        std::string id; GiantLook look; Weather weather{}; double sunlight=1; GiantAir air; bool open=false, made=false, failed=false, seen=false, fresh=true;
        gfx::TextureHandle map, rings, table, sheets[kSheets]; Frame3 anchors[kSheets]; bool laid[kSheets]{};
        Square faces[kFaces]; gfx::TextureHandle spare[3]; int job=-1, row=0; Frame3 to; double span=0; std::array<bool,kFaces+kSheets> ask{};      // what is being painted: a face, then a sheet; its next row, place and half side; ask: painted from another map
        VolumePass pass; VolumePass::Shot shot; Block block{}; Storms::Near storm{}; Body body{}; Lens lens; Vec eye, well; double z=0, share=0, under=0, pixels=0; bool flies=false;
        double from=0, until=0; Vec bolt;                                                        // the present flash
    };
    GiantQuality quality_; double effort_=1, ample_=1; bool flies_=false, ok_=false, instant_=false, within_=false, warmed_=false; mutable bool asked_=false, paints_=false; std::string error_;
    aiverse::Json book_; std::map<int,std::unique_ptr<Planet>> planets_;
    Noise noise_; bool noisy_=false; Program ball_, sheet_, face_, lay_, place_, deep_; gfx::TextureHandle none_, inside_; std::uint32_t dice_=77;

    Planet* find(int i) const { const auto k=planets_.find(i); return k==planets_.end() ? nullptr : k->second.get(); }
    void open(Planet& p) { if (p.open || !book_.has(p.id)) return; p.open=p.air.open(book_[p.id],p.sunlight); if (!p.open) error_="giants: "+p.id+" has no profile"; }
    static Frame counted(const Planet& p, Frame f) { const double k=1/p.look.unit; f.eye=f.eye*k; f.unit*=k; f.radius*=k; f.altitude*=k; return f; }
    static double smooth(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    double roll() { dice_=dice_*1664525u+1013904223u; return (dice_>>8)/16777216.; }
    static double shade(const std::array<double,4>& c) { return .2126*c[0]+.7152*c[1]+.0722*c[2]; }

    static Weather weather(const GiantLook& l) {
        Weather w{}; w.storm={float(l.storm[0]),float(l.storm[1]),float(l.hexagon),float(l.hurricanes.size())}; for (int i=0;i<4;++i) w.tones[i]={float(l.tones[i][0]),float(l.tones[i][1]),float(l.tones[i][2]),0};
        { const Vec s=l.shift(); w.tones[0].w=float(l.seed); w.tones[1].w=float(s.x); w.tones[2].w=float(s.y); w.tones[3].w=float(l.lean); }      // as SEED, SHIFT, LEAN
        w.sky=Storms::sky(l.hurricanes,l.radius,l.flat);
        w.ice=l.ice.pack(l.radius); return w;
    }
    /// Up is square to the level, not away from the centre.
    static Frame3 stand(const Planet& p, Vec d) {
        const double k=1-p.look.flat; Frame3 f; const double y=d.y/k; f.at=d*(1/std::sqrt(d.x*d.x+y*y+d.z*d.z)); f.up=planet::normalize({d.x,d.y/k/k,d.z});
        f.east=std::fabs(f.up.y)>.99999 ? Vec{0,0,1} : planet::normalize(planet::cross({0,1,0},f.up)); f.north=planet::cross(f.up,f.east); return f;
    }
    /// The place straight under e, square to the level, and the height over it, radii. On a flattened planet it is not on the way to the middle: taken so, the clouds sank by 160 m with every 100 km the eye rose over Saturn.
    static Frame3 foot(const Planet& p, Vec e, double& z) { Frame3 g=stand(p,planet::normalize(e)); for (int i=0;i<4;++i) { z=planet::dot(e-g.at,g.up); g=stand(p,planet::normalize(e-g.up*z)); } z=planet::dot(e-g.at,g.up); return g; }
    static std::string hooks() { std::string h="uniform highp sampler3D tex0; uniform highp sampler2D tex1,tex2,tex3,tex4,tex5;\n"; h+=kAir; h+=IceLook::kVolume; h+=Storms::kCliff; h+=Storms::kNear; h+=kMatter; return h; }
    bool make(gfx::Device& dev, Planet& p) {
        if (!noisy_) { noisy_=true; if (!noise_.init(dev,quality_.noise)) { error_=noise_.error(); return false; } }
        const auto twin=std::find_if(planets_.begin(),planets_.end(),[](const auto& q) { return q.second->made; });      // the clouds of all giants are drawn by the same words
        if (twin!=planets_.end()) p.pass.like(twin->second->pass); else if (!p.pass.init(dev,hooks(),5,!instant_)) { error_=p.pass.error(); return false; }
        std::vector<std::uint16_t> h; h.reserve(p.air.table().size()); for (float v:p.air.table()) h.push_back(half(v));
        gfx::TextureDesc d; d.width=GiantAir::kRows; d.height=3; d.format=gfx::PixelFormat::RGBA16F; d.data=h.data(); d.label="giant light"; p.table=dev.createTexture(d);
        return p.table.valid() && squares(dev,p);
    }
    bool squares(gfx::Device& dev, Planet& p) {
        for (auto& s:p.sheets) if (!s.valid()) { s=target(dev,quality_.sheet,quality_.sheet,gfx::PixelFormat::RGBA16F,false,"giant sheet"); if (!s.valid()) return false; }
        return true;
    }
    static std::uint16_t half(float v) {
        if (!(v>6e-8f)) return 0; if (v<6.1035e-5f) return std::uint16_t(std::lround(v/5.9605e-8f)); if (v>65504) return 31743;
        int e=0; const float m=std::frexp(v,&e); return std::uint16_t(((e+14)<<10)+std::min(1023,int(std::lround((m*2-1)*1024))));
    }
    void body(Planet& p, const Frame& f) {
        Body& b=p.body; const auto& l=p.look; const Vec e=f.eye*(1/l.radius); const double k=1-l.flat;
        const Vec s=planet::normalize(f.turn[0]*double(f.sun.x)+f.turn[1]*double(f.sun.y)+f.turn[2]*double(f.sun.z));
        foot(p,e,p.z); p.z*=l.radius;
        b.eye=pack(e,k); b.sun=pack(s,e.x*e.x+e.y*e.y/k/k+e.z*e.z-1); b.light={f.sunColor.x,f.sunColor.y,f.sunColor.z,float(l.radius)};
        // Other suns (Suns.h) stand close together in this sky or give little: one way for all of them, by what each gives.
        Vec far{}; b.farLight={}; for (int i=0;i<f.moreCount;++i) { const auto& m=f.more[i]; const float q=float(m.power); const double w=(m.colour.x+m.colour.y+m.colour.z)*q; far=far+(f.turn[0]*double(m.way.x)+f.turn[1]*double(m.way.y)+f.turn[2]*double(m.way.z))*w; b.farLight.x+=m.colour.x*q; b.farLight.y+=m.colour.y*q; b.farLight.z+=m.colour.z*q; }
        b.far=pack(planet::length(far)>0 ? planet::normalize(far) : Vec{0,1,0},0);
        b.rings={float(l.inner),float(l.outer),float(l.ringGain),0}; b.detail={float(l.detail[0]),float(l.detail[1]),float(l.detail[2]),float(l.gain)}; b.haze={float(l.haze[0]),float(l.haze[1]),float(l.haze[2]),float(l.air)}; b.glow={float(l.glow[0]),float(l.glow[1]),float(l.glow[2]),float(l.glow[3])}; b.weather=p.weather; Storms::turn(b.weather.sky,l.hurricanes,f.seconds);
    }
    /// All sheets are there and the eye is over them.
    static bool lies(const Planet& p) {
        const Frame3 g=stand(p,planet::normalize({p.body.eye.x,p.body.eye.y,p.body.eye.z}));
        for (int i=0;i<kSheets;++i) if (!p.laid[i] || planet::length(p.anchors[i].at-g.at)>kHalf[i]/p.look.radius*.5) return false;
        return true;
    }
    /// Phones: the eddies cost a card like an Adreno 610 two microseconds a pixel, a second for a whole picture. They are painted once, a few rows a frame, on a square over
    /// the whole side one sees and on a closer one, below that on the sheets of the clouds; the square on show changes only when the new one is whole.
    void paint(gfx::Device& dev, Planet& p, const Frame& f) {
        if (f.pixels<100) return; const Frame3 g=stand(p,planet::normalize({p.body.eye.x,p.body.eye.y,p.body.eye.z})); const double z=p.z/p.look.radius;
        // The closer square is as wide as the picture on the ground, in steps of two.
        const double sees=z*std::hypot(p.lens.wide[0],p.lens.wide[1])*1.25, close=sees<.6 ? std::max(std::exp2(std::ceil(std::log2(sees))),1./64) : 0;
        const auto wide=[&](int k) { return k==0 ? 1. : k==1 ? close : kHalf[k-kFaces]/p.look.radius; };
        const bool bare=p.open && p.made && p.z<kTop && !lies(p); if (bare && p.job>=0 && p.job<kFaces) p.job=-1;      // no cloud is drawn before the squares under the eye are painted: they go before the face of the planet, and in larger pieces, for the clouds cost nothing yet
        for (int left=instant_ ? 64*(kFaces+kSheets) : 1;left>0;--left) {
            if (p.job<0) {
                const bool low=p.open && p.made && p.z<4e6; double worst=1;
                const auto want=[&](int k) { if (!wide(k) || (k>=kFaces && !low)) return 0.; const bool face=k<kFaces; if (face && (bare || (p.seen && p.z<7e5))) return 0.; const bool there=face ? p.faces[k].there : p.laid[k-kFaces]; const double l=wide(k);
                    if (!there) return (face ? 100. : p.z<kTop ? 200. : 90.)-k; if (face && std::fabs(p.faces[k].half/l-1)>.01) return 50.; if (p.ask[std::size_t(k)]) return 40.-k;
                    return planet::length((face ? p.faces[k].at : p.anchors[k-kFaces]).at-g.at)/(l*(face ? .14 : .16)); };
                for (int k=0;k<kFaces+kSheets;++k) if (const double w=want(k); w>worst) { worst=w; p.job=k; }
                if (p.job<0) return; p.row=0; p.to=g; p.span=wide(p.job); p.ask[std::size_t(p.job)]=false;
            }
            paints_=true; const bool face=p.job<kFaces; const int side=face ? quality_.face : quality_.sheet; auto& spare=p.spare[face ? 0 : 1]; auto& rise=p.spare[2];
            if (!spare.valid()) spare=target(dev,side,side,face ? gfx::PixelFormat::RGBA8 : gfx::PixelFormat::RGBA16F,false,"giant square"); if (face && !rise.valid()) rise=target(dev,side,side,gfx::PixelFormat::RGBA8,false,"giant slopes");
            if (!spare.valid() || (face && !rise.valid()) || !(face ? openTargets(dev,{spare,rise},p.row==0,true) : openTargets(dev,{spare},p.row==0,true))) { p.job=-1; return; }
            const int rows=instant_ ? side : std::max(4,int(quality_.stroke*ample_*(bare ? 3 : 1))/side); dev.setScissor({0,p.row,side,std::min(rows,side-p.row)}); square(dev,p,p.to,p.span,face ? std::max(p.span/side*2,2*p.lens.wide[1]/f.height*z*.8) : 0);      // no finer than a pixel is just now
            dev.setScissor({}); dev.endPass(); p.row+=rows;
            if (p.row<side) continue;
            if (face) { auto& q=p.faces[p.job]; std::swap(q.map,spare); std::swap(q.rise,rise); q.at=p.to; q.half=p.span; q.there=true; } else { const int i=p.job-kFaces; std::swap(p.sheets[i],spare); p.anchors[i]=p.to; p.laid[i]=true; }
            p.job=-1;
        }
    }
    void square(gfx::Device& dev, const Planet& p, const Frame3& g, double half, double pixel) {
        const auto& k=p.look; struct { float4 at, up, east, north, detail; Weather weather; } u{pack(g.at,1-k.flat),pack(g.up,half),pack(g.east,pixel),pack(g.north),{float(k.detail[0]),float(k.detail[1]),float(k.detail[2]),float(k.gain)},p.weather};
        (pixel>0 ? face_ : sheet_).use(dev); dev.setTexture(0,p.map); dev.setUniforms(0,&u,sizeof u); dev.draw(3);
    }
    // The sheets the eye has left are drawn anew, one or two a frame.
    void spread(gfx::Device& dev, Planet& p, bool all) {
        const Vec d=planet::normalize({p.body.eye.x,p.body.eye.y,p.body.eye.z}); const Frame3 g=stand(p,d); int left=all ? kSheets : p.seen ? 2 : 1;
        for (int i=0;i<kSheets && left;++i) {
            const double l=kHalf[i]/p.look.radius; if (!all && p.laid[i] && planet::length(p.anchors[i].at-g.at)<l*.16) continue;
            --left; p.anchors[i]=g; p.laid[i]=true; if (!openTargets(dev,{p.sheets[i]},true,true)) { p.laid[i]=false; continue; }
            square(dev,p,g,l,0); dev.endPass();
        }
    }
    /// What stands between the eye and the star, optical depth straight up: haze with clear hydrogen, clouds, how rarely they
    /// leave a hole; and how the way grows towards the horizon. The march draws the air thinner than it is, the star may not see that.
    static float4 veil(const Planet& p, double z) {
        const auto& decks=p.air.decks(); double thin=.09*p.air.at(std::min(z,p.air.top())).bar*24.8/9*p.air.scale()/27e3, thick=0, hole=1;
        for (const auto& k:decks) { const double part=std::clamp((k.high-z)/(k.high-k.low),0.,1.); if (k.kind==GiantAir::Haze) thin+=k.tau*part; else { thick+=k.tau*part; hole*=1-std::min(k.cover,.98)*std::min(1.,part*3); } }
        return {float(thin),float(thick),float(hole),float(2*p.air.scale()/p.look.radius)};
    }
    /// Where a noise of this period is at the eye, 0..1: worked out in double precision, so it stays with the planet.
    static float4 place(const double (&m)[3][3], Vec v, Vec stretch, double period) {
        const double t[3]={v.x*stretch.x,v.y*stretch.y,v.z*stretch.z}; double r[3]; for (int j=0;j<3;++j) { const double s=(m[0][j]*t[0]+m[1][j]*t[1]+m[2][j]*t[2])/period; r[j]=s-std::floor(s); } return {float(r[0]),float(r[1]),float(r[2]),0};
    }
    void block(Planet& p, const Frame& f) {
        Block& b=p.block; const auto& air=p.air; const auto& decks=air.decks(); const double R=p.look.radius, z=p.z, flat=1-p.look.flat;
        const Vec e=f.eye*(1/R); double over=0; const Frame3 g=foot(p,e,over); const double n=std::hypot(g.up.y*flat,std::hypot(g.up.x,g.up.z)); const std::size_t last=decks.size()-1;
        p.storm=Storms::near(p.look.hurricanes,e,{p.body.sun.x,p.body.sun.y,p.body.sun.z},R,p.look.flat,f.seconds,[&](const Vec& a) { return stand(p,a).at; },p.look.hexagon);
        const double free=z-Storms::lift(p.storm);              // in the eye of a hurricane the light of higher air comes down
        const auto lit=air.read(0,free), up=air.read(1,free), hot=[&] { auto a=air.read(2,z); const auto b=air.read(2,z-7e4), c=air.read(2,z-1.6e5); for (int i=0;i<3;++i) a[std::size_t(i)]+=.5*b[std::size_t(i)]+.12*c[std::size_t(i)]; return a; }(); const double bright=std::max(shade(lit)*.75+shade(up)*.35+shade(hot),1e-12), glow=shade(hot)/bright, x=bright/std::lerp(.85,.42,glow);
        // A young giant outshines what its star sends: there the eye closes a little already over the clouds.
        // The eye gets used to the dark, and to the colour of the light, though not entirely.
        const double sun=planet::dot(g.up,Vec{p.body.sun.x,p.body.sun.y,p.body.sun.z}), low=p.look.ice.base>0 ? 1 : std::lerp(1.,1.05*std::pow(std::clamp(sun,.05,1.),-.30),1-smooth(1.5e5,1.2e6,z)), expose=low*(free>decks[0].high ? 1 : std::min(std::pow(x,x<1 ? -.84 : -1.),2e4))*(p.look.ice.base>0 ? std::lerp(.72,1.,smooth(decks[1].low,decks[1].high+2e4,z)) : 1)*[&] { const double g=std::sqrt(shade(air.read(2,decks[1].low))*shade(air.read(2,decks[last].low))); return g>.3 && free>decks[1].low ? 1/(.7+g) : 1.; }(); Body& o=p.body; double q[3], c[3]; for (int i=0;i<3;++i) q[i]=lit[std::size_t(i)]*.75+up[std::size_t(i)]*.35+1e-14; if (p.look.seed>0) { const double m=.25*q[0]+.6*q[1]+.15*q[2]; for (double& v:q) v=std::lerp(v,m,.72); }      // as uMade in volumeLight
        const double y=.2126*q[0]+.7152*q[1]+.0722*q[2], hotly=glow*smooth(decks[last].high,decks[last].low-2e4,z), k=(1-hotly)*(p.look.ice.base>0 ? .35 : p.look.seed>0 ? .85 : .5)*(p.look.seed>0 ? smooth(decks[0].high+2e5,decks[0].low,z) : smooth(decks[0].high,decks[1].low,z))*(1-glow)*smooth(-6,-4,std::log10(lit[1]+1e-12)); for (int i=0;i<3;++i) c[i]=std::pow(std::clamp(y/q[i],.3,4.),k);
        o.white={float(c[0]),float(c[1]),float(c[2]),float(hotly)}; o.veil=veil(p,z); o.tone={float(expose),float(smooth(std::log(4),std::log(400),std::log(expose))*(1-glow)*(p.look.seed>0 ? .3 : .7)),float(smooth(.02,.4,glow)),z<0 ? 1.f : 0.f};
        b.up=pack(g.up,z); b.east=pack(g.east,n/R); b.north=pack(g.north,n*n*n/flat/flat/R); b.star=pack({p.body.sun.x,p.body.sun.y,p.body.sun.z},smooth(decks[1].low,decks[last].high,z));
        b.hub=pack(e,1-smooth(decks[0].high-1e4,decks[0].high+9e4,z)); b.lid={float(air.top()),float(air.end()),float(std::lerp(9e6,3e8,1-smooth(-5,-3,std::log10(lit[1]+1e-12)))),float(decks.size())};
        b.band={float(p.look.inner),float(p.look.outer),float(1/R),float(p.look.ringGain)}; const bool ice=p.look.ice.base>0; b.share={ice ? .62f : 1.28f,ice ? .62f : .40f,ice ? .24f : .20f,float(p.look.ice.base)};
        const Vec w=(stand(p,p.well).at-e)*R; b.well={float(planet::dot(w,g.east)),float(planet::dot(w,g.north)),ice ? 0.f : float(air.scale()),float(p.look.ice.white*p.look.gain)}; b.bolt=flash(p,g,f,z,lit[1],expose);
        for (int i=0;i<kSheets;++i) { const auto& a=p.anchors[i]; const Vec v=e-a.at; b.po[i]={float(planet::dot(v,a.east)*R/kHalf[i]),float(planet::dot(v,a.north)*R/kHalf[i]),0,0}; b.pe[i]=pack(a.east); b.pn[i]=pack(a.north); }
        static constexpr double turn[4][3][3]={{{.8,.6,0},{-.6,.8,0},{0,0,1}},{{1,0,0},{0,.8,.6},{0,-.6,.8}},{{.6,0,.8},{0,1,0},{-.8,0,.6}},{{1,0,0},{0,1,0},{0,0,1}}};      // columns, as TA, TB, TC; not turned
        const Vec eye=f.eye+p.look.shift();
        for (int i=0;i<6;++i) {
            // Small billows rise, slower the smaller they are, and all in the direction that was up where the eye came in: were it the up of the eye, all that they have risen so far would turn with every step it takes.
            b.no[i]=place(turn[i%3],eye+p.well*(-f.seconds*(i>1 ? 12*std::cbrt(kPeriod[i]/kPeriod[2]) : 0)),{1,1,1},kPeriod[i]);
        }
        // What is wide is asked in the planet's own axes too, never in those of the eye.
        b.wide[0]=place(turn[3],eye,{1,3.3,1},kWide[0]); b.wide[1]=place(turn[3],eye,{1,5.8,1},kWide[1]); b.wide[2]=place(turn[3],eye,{1,1.5,1},kWide[2]); b.wide[3]=place(turn[0],eye,{1,1,1},kWide[3]); b.wide[4]=place(turn[2],eye,{1,1,1},kWide[4]);
        { const double k=std::min(.5,std::sqrt(quality_.pixels/(double(f.width)*f.height))); b.sharp={float(2*p.lens.wide[1]/std::max(2.,std::ceil(f.height*k))),p.look.seed>0 ? 1.f : 0.f,p.look.unit<1 ? 1.f : 0.f,0}; }
        for (std::size_t i=0;i<decks.size();++i) { const auto& l=decks[i]; b.deck[i]={float(l.low),float(l.high),float(l.tau/(l.high-l.low)/.55),float(l.cover)}; b.tint[i]={float(l.tint[0]),float(l.tint[1]),float(l.tint[2]),float(l.kind)}; }
    }
    // The water clouds flash every few seconds; where the Sun does not reach only this shows them. Never more than three times a second.
    float4 flash(Planet& p, const Frame3& g, const Frame& f, double z, double light, double expose) {
        const GiantAir::Deck* l=nullptr; for (const auto& q:p.air.decks()) if (q.lightning) l=&q; if (!l || z>l->high+1.2e5 || z<l->low-1.5e5) return {};
        const double dark=1-smooth(-5,-3,std::log10(light+1e-12)), now=f.seconds;
        if (now>p.until || p.until<=0) {
            const double a=roll()*2*planet::kPi, r=std::lerp(3e4,2.2e4,dark)+roll()*std::lerp(1.1e5,5e4,dark); p.from=now+std::lerp(1.5,.35,dark)+roll()*std::lerp(5,1.3,dark); p.until=p.from+std::lerp(.55,.9,dark);
            p.bolt=f.eye+g.east*(std::cos(a)*r)+g.north*(std::sin(a)*r)+g.up*(std::lerp(l->low,l->high,.15+roll()*.4)-z); return {};
        }
        const double t=now-p.from; if (t<0) return {}; const double k=std::exp(-t*std::lerp(9.,5.,dark))+(t>.16 ? .7*std::exp(-(t-.16)*14) : 0);
        return pack(p.bolt-f.eye,k*std::lerp(54.,7.,dark)/std::max(expose,.5));
    }
    void inside(gfx::Device& dev, const Planet& p_, const Frame& f) const {
        const Planet* p=&p_;
        // Below the last clouds and the first glow: hydrogen as a liquid, as a metal, and the core that has no edge.
        const auto& in=p->air.inside(); const double R=p->look.radius; const auto heat=[&](double r) { return float(p->air.reading((r-1)*R,R).kelvin); }; Planet q; q.look=p->look; q.body=p->body; q.lens=p->lens; q.share=p->under; q.z=p->z;
        q.body.light={heat(.975),heat(in.metal),heat(in.core),heat(0)}; q.body.rings={float(in.metal),float(in.core),float(std::fmod(f.seconds,3600.)),in.ice ? 1.f : 0.f}; q.body.detail={.02f,.1f,1.4f,1.f}; q.body.glow={float(std::lerp(.22,1.,smooth(450,1000,p->air.at(p->z).kelvin))),0,0,0}; q.body.weather.storm={1,1,0,0}; q.body.weather.ice={};
        static constexpr float tones[4][3]={{.20f,.085f,.035f},{.045f,.075f,.12f},{.86f,.74f,.55f},{.80f,.80f,.78f}}; for (int i=0;i<4;++i) q.body.weather.tones[i]={tones[i][0],tones[i][1],tones[i][2],i ? 0 : p->weather.tones[0].w};
        deep_.use(dev); dev.setTexture(0,p->map); dev.setTexture(1,noise_.body()); put(dev,q,f); dev.draw(3);
    }
    void put(gfx::Device& dev, const Planet& p, const Frame& true_, bool ball=false) const {
        const Frame f=counted(p,true_);
        struct { float lens[4]; float4 x, y, z; float clip[4]; float4 more; Body body; } v{}; const Lens l=Lens::of(f);
        std::copy(l.wide,l.wide+4,v.lens); std::copy(l.clip,l.clip+4,v.clip); v.x=pack(l.x); v.y=pack(l.y); v.z=pack(l.z); v.more={float(2*l.wide[1]/f.height),0,0,0};
        v.body=p.body; v.body.more={float(p.share),float(p.z/p.look.radius),ball ? 0.f : p.look.unit<1 ? 1.f : .4f,0};      // z, not for the ball: clouds hide what stands behind this share of the way to them. A city hangs among the clouds of air one can breathe: there only a cloud before it does
        if (ball && p.open && noisy_ && noise_.ready()) { const auto& d=p.air.decks()[1]; v.body.more.z=float(p.air.scale()); v.body.more.w=float(d.cover); v.body.rings.w=float(.5*(d.low+d.high)); }      // the ball has clouds that stand out
        dev.setUniforms(0,&v,sizeof v);
    }

    static std::string weathered(std::string s) { const auto i=s.find("WEATHER"); return s.replace(i,7,std::string("vec4 uStorm,uTones[4];")+Storms::kDeclare+"vec4 uIce;"); }      // as Weather
    // One block: slot 1 of the main pass belongs to the frame of the engine.
    static constexpr const char* kBody=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uMore,bEye,bSun,bLight,bRings,bDetail,bHaze,bMore,bTone,bWhite,bGlow,bVeil,bFar,bFarLight; WEATHER };   // bFar: the way to the other suns taken together, bFarLight: their light. bEye: radii, polar radius; bSun.w: over the ellipsoid; bMore.x: share of the volume
#define uPix uMore.x
#define uFlat bEye.w
#define uDetail bDetail
in vec2 vUv;
)";
    // What a planet nobody has seen has of its own, GiantLook::seed: every noise below starts from it. 0 for those of the Solar System.
    static constexpr const char* kOwn=R"(
#define SEED uint(uTones[0].w+.5)
#define SHIFT vec3(uTones[1].w,uTones[2].w,-.5*uTones[1].w)
#define LEAN uTones[3].w
#define noised(p,s) noised(p,(s)+SEED)
)";
    // The map, folded by ever finer eddies. p in radii, w: how wide a pixel is there. Colour, and the height of the eddies.
    static constexpr const char* kEddies=R"(
vec3 lin(vec3 c){ return pow(c,vec3(2.2)); }
// Curls of one size, wound up: where the gas now at q came from. wide: how much a pixel is drawn out there.
vec3 wind(vec3 q,vec3 n,float L,uint s,float share,inout float wide){
  vec3 E=vec3(n.z,0.,-n.x); E/=max(length(E),1e-4); vec3 N=cross(n,E),x=q/L,b=floor(x-.5),go=vec3(0.); float al=abs(n.y)+LEAN,shear=0.;
  for(int i=0;i<8;i++){ vec3 c=b+vec3(i&1,i>>1&1,i>>2&1); uint k0=hash(ivec3(c),s+SEED); float ac=abs(normalize(c+.5).y)+LEAN; if(r01(k0)>mix(.10,.60,smoothstep(.30,.62,ac))+.25*smoothstep(.85,.95,ac)) continue; uint g=k0*0x9E3779B1u; g^=g>>15; vec3 v=x-(c+.5+(vec3(g&255u,g>>8&255u,g>>16&255u)/255.-.5)*.5);      // by where the curl is, not the point: else a parallel cuts it
    float off=dot(v,n),u=r01(g*7919u),R=mix(.26,.60,u*u),flatten_=mix(1.7,1.12,smoothstep(.3,.9,al)); vec2 a=vec2(dot(v,E)/flatten_,dot(v,N)); float k=1.-dot(a,a)/(R*R); if(k<=0.||abs(off)>.42) continue; float K=k*(1.-smoothstep(.2,.42,abs(off))),T=mix(2.,5.,r01(g*31u));
    float t=(c.y>=0.?-1.:1.)*((k0&1024u)!=0u?1.:-1.)*K*K*T,C=cos(t),S=sin(t); vec2 m=vec2(a.x*C-a.y*S,a.x*S+a.y*C)-a; go+=(E*m.x*flatten_+N*m.y)*L; shear+=4.*K*(1.-k)*T; }
  wide*=1.+shear*share*.55; return q+go*share; }
// Ovals of one size, each its own: a bright or a dark lid, wound up, in a dark moat with a pale rim. They stay round, so they are placed by where they are, u.
vec3 ovals(vec3 u,vec3 q,vec3 n,float L,uint s,float share,inout vec4 dye,inout float h,inout float calm){
  vec3 E=vec3(n.z,0.,-n.x); E/=max(length(E),1e-4); vec3 N=cross(n,E),x=u/L,b=floor(x-.5); float al=abs(n.y)+LEAN;
  for(int i=0;i<8;i++){ vec3 c=b+vec3(i&1,i>>1&1,i>>2&1); uint k0=hash(ivec3(c),s+SEED); float ac=abs(normalize(c+.5).y)+LEAN; if(r01(k0)>mix(.05,.30,smoothstep(.36,.60,ac))*(1.-.5*smoothstep(.85,.97,ac))) continue; uint g=k0*0x9E3779B1u; g^=g>>15; vec3 v=x-(c+.5+(vec3(g&255u,g>>8&255u,g>>16&255u)/255.-.5)*.4);
    float off=dot(v,n),z=r01(g*7919u),R=mix(.10,.36,z*z*z),flat_=mix(1.55,1.15,smoothstep(.4,.95,al)); if(abs(off)>.34) continue; vec2 a=vec2(dot(v,E)/flat_,dot(v,N)); float e=length(a)/R; if(e>1.9) continue; vec4 bite=noised(x/R*.8,s+7u); a+=vec2(bite.y,bite.z)*R*.10; float ang=atan(a.y,a.x); e=length(a)/R*(1.+.12*sin(ang*2.+r01(g*17u)*6.3)+.12*bite.x); if(e>1.6) continue; float on=share*(1.-smoothstep(.20,.34,abs(off)));
    float K=1.-smoothstep(0.,1.6,e),t=(c.y>=0.?1.:-1.)*7.*K*K*on,C=cos(t),S=sin(t); vec2 m=vec2(a.x*C-a.y*S,a.x*S+a.y*C)-a; q+=(E*m.x*flat_+N*m.y)*L;
    float kind=r01(g*131u),soft=r01(g*53u),lid=(1.-smoothstep(.55,.95,e))*on,moat=smoothstep(.60,.92,e)*(1.-smoothstep(.95,1.45,e))*on*mix(.35,1.,soft),rim=smoothstep(1.05,1.25,e)*(1.-smoothstep(1.25,1.6,e))*on*(1.-soft*.5); bool cold=ac>.62;
    float arm=.5+.5*sin(ang*2.+(c.y>=0.?-1.:1.)*(8.*log(max(e,.03))+3.*e)); vec3 tone; float lift; if(kind<.50){ tone=uTones[cold?3:2].rgb*(.78+.30*arm); lift=.6; } else if(kind<.72){ tone=mix(uTones[cold?1:0].rgb,uTones[3].rgb,cold?.22:.10)*(.8+.6*arm); lift=-.1; } else { tone=mix(uTones[0].rgb*.55,uTones[2].rgb,smoothstep(.42,.05,e)*.7+.12*arm); lift=-.4; }
    calm=max(calm,lid); h+=lid*lift-moat*.8+rim*.45; dye=mix(dye,vec4(tone,1.),lid*.80); dye=mix(dye,vec4(uTones[cold?1:0].rgb*.8,1.),moat*.26); }
  return q; }
// The hurricanes with a name, at their own places. calm: how little else may stir there.
vec3 hurricanes(vec3 u,vec3 q,inout vec4 dye,inout float h,out float calm){
  calm=0.; for(int i=0;i<int(uStorm.w+.5);i++){ vec4 A=uStormAt[i],B=uStormShape[i]; vec3 v=u-A.xyz; if(dot(v,v)>A.w*A.w*9.*B.x*B.x) continue; vec3 E=abs(A.y)>.9999?vec3(0.,0.,1.):normalize(cross(vec3(0.,1.,0.),A.xyz)),N=cross(A.xyz,E);
    vec2 a=vec2(dot(v,E)/B.x,dot(v,N))/A.w; float r=length(a); if(r>1.5) continue; float in_=1.-smoothstep(.85,1.5,r),t=-B.y*pow(max(1.-r/1.5,0.),1.6)*smoothstep(0.,.05,r),C=cos(t),S=sin(t); vec2 m=(vec2(a.x*C-a.y*S,a.x*S+a.y*C)-a)*A.w; q+=E*m.x*B.x+N*m.y; calm=max(calm,in_);
    float hole=B.z>0.?1.-smoothstep(B.z*.92,B.z*1.04,r):0.,ring=B.z>0.?smoothstep(B.z*.98,B.z*1.05,r)*(1.-smoothstep(B.z*1.05,B.z*1.7,r)):0.; float arm=sin(atan(a.y,a.x)*2.+(B.y<0.?-1.:1.)*7.*log(max(r,.02)))*in_*smoothstep(B.z*1.1,B.z*1.6+.1,r)*step(.01,B.z);
    h+=ring*.75-hole*.9+arm*.35; dye=mix(dye,vec4(uStormTint[i].rgb,1.),uStormTint[i].a*max(hole,(B.z>0.?.35:1.)*(1.-smoothstep(.55,1.05,r)))); }
  return q; }
vec3 eddyFrom=vec3(0.);      // where the large eddies took the gas of the place from, before the fine folds
vec4 eddies(vec3 p,vec3 n,float w,out vec3 slope){
  vec3 q=p,u=normalize(p); float h=0.,a=1.,al=abs(n.y)+LEAN,storm=uStorm.x,calm=0.,curl=0.,w0=w,rough=mix(.12,1.,smoothstep(.34,.66,al)); slope=vec3(0.); vec4 dye=vec4(0.);
  stormHex(u,q,dye,curl,uStorm.z); if(uStorm.w>0.) q=stormTurn(u,q,dye,curl,calm);
  // The largest first: what is small is drawn out along the curls of what is large. The map knows what is large, but not at the poles.
  if(storm>0.){ float wide=1.,L=.30,still=0.; for(int k=0;k<4;k++){ float f=smoothstep(3.*w,8.*w,L*.2)*storm*(1.-calm); if(f>0.) q=ovals(u,q,n,L,uint(411+k),f*(k<1?smoothstep(.45,.7,al):smoothstep(.12,.34,al)),dye,curl,still); L*=.42; } calm=max(calm,still*.85);
    L=.24; for(int k=0;k<CURLS;k++){ float f=smoothstep(3.*w,9.*w,L); if(f<=0.) break; f*=storm*(1.-calm*(k<3?1.:.6))*(k<3?smoothstep(.55,.85,al):mix(.45,1.,rough)); q=wind(q,n,L,uint(301+k),f,wide);
      vec4 e=noised(q/(L*.55)*vec3(1.,mix(2.2,1.,rough),1.),uint(330+k)); q+=cross(n,e.yzw)*L*.55*mix(.16,.30,smoothstep(.3,.02,L))*mix(.4,1.,rough)*f; curl+=e.x*f*mix(.35,1.,rough)*(k<1?.5:1.)*pow(.8,float(k)); L*=.44; }
    // Young small eddies, not yet drawn out by the large ones: they tear the smooth bands of the curls.
    float torn=smoothstep(-.25,.35,noised(u*26.,95u).x)*mix(.25,1.,rough)*storm*(1.-calm*.8); vec3 v=u; float m=.030; for(int k=0;k<CURLS-1;k++){ float f=smoothstep(2.*w0,5.*w0,m)*torn; if(f<=0.) break; vec4 e=noised(v/m,uint(350+k)); vec3 go=cross(n,e.yzw)*m*.34*f; v+=go; q+=go*.55; curl+=(.25-abs(e.x))*f*.62*pow(.86,float(k)); m*=.5; }
    w*=min(wide,9.); }
  eddyFrom=normalize(q); float l=uDetail.x; float made=SEED>0u?1.:0.,even=made*(1.-rough*storm); vec3 st=vec3(1.,mix(uDetail.z*(1.+made),1.+made*.6,rough*storm),1.); float busy=.45+1.1*smoothstep(-.25,.45,noised(p*vec3(1.,2.6,1.)/(l*9.),77u).x), push=mix(.17,.17+.20*rough+.14*rough*busy,storm)*(uIce.x>0.?.4:1.); if(storm>0.) l*=mix(1.,3.4,storm);
  for(int k=0;k<FOLDS;k++){ float f=smoothstep(1.4*w,3.5*w,l)*busy; if(f<=0.) break; vec4 e=noised(q*st/l,uint(k+11)); vec3 g=e.yzw*st; q+=cross(n,g)*l*push*f; float ridge=(.32-abs(e.x))*1.6; h+=mix(e.x,ridge,storm*.55)*a*f*(1.-.5*even); slope+=(g-n*dot(g,n))*a*f*(1.-.94*even)*(1.-storm*.55*(e.x>0.?1.:0.)*2.); l*=.53; a*=mix(.74,.80,storm); }
  q=normalize(q); float lat=asin(clamp(q.y,-1.,1.)); lat=atan(tan(lat)/(uFlat*uFlat)); vec2 uv=vec2(atan(-q.z,q.x)/6.2831853+.5,.5-lat/3.14159265);
  vec3 c=lin(textureLod(uMap,uv,max(log2(max(w,w0)*.16*float(textureSize(uMap,0).x)),0.)).rgb);
  if(uIce.x>0.) c=iceClouds(c,q,u,w0);
  float s=uStorm.y; if(s>0.){ float warm=noised(p*vec3(4.,9.,4.),93u).x,cold=smoothstep(.60,.80,al+warm*.16+curl*.05)*(1.-.55*smoothstep(.12,.45,noised(p*vec3(7.,11.,7.),94u).x));      // the colours are those of the map and of the tones: true ones, nothing is made stronger
    float d=(h*1.3+curl*1.2)*(1.-.62*even),bold=mix(.35,1.,rough),grain=1.+.30*h; vec3 deep=mix(uTones[0].rgb,uTones[1].rgb,cold),top=mix(uTones[2].rgb,uTones[3].rgb,cold),pale=mix(deep,top,.36);
    c=mix(c,mix(c*mix(.62,.45,cold),mix(deep,top,.15+.12*curl),.35+.5*cold),min(s*bold*1.3,1.)*smoothstep(.3,.8,rough));                              // towards the poles the clouds are thin and the depth shows between them
    c=mix(c,deep,min(s*bold*1.3,1.)*smoothstep(.0,-.70,d)); c=mix(c,pale*grain,min(s*bold*1.2,1.)*smoothstep(.05,.45,d)*.8*smoothstep(.2,.7,rough)); c=mix(c,top*grain,min(s*bold*1.3,1.)*smoothstep(.50,1.35,d)*mix(.5,1.,rough)); }
  c=mix(c,dye.rgb*(.85+.45*h),dye.a*max(s,calm)*.85); h=clamp(h+curl*.5*max(storm,calm),-1.6,1.6);
  return vec4(c,h); }
)";
    // The clouds of the volume as they look from high above: the same noises at the same places, so what stands out here is what one flies into further down. bMore.z: height by which the pressure falls e times, 0: no noise yet; .w: cover of the highest deck; bRings.w: its height.
    static constexpr const char* kTops=R"(
const mat3 GA=mat3(.8,.6,0.,-.6,.8,0.,0.,0.,1.), GB=mat3(1.,0.,0.,0.,.8,.6,0.,-.6,.8), GC=mat3(.6,0.,.8,0.,1.,0.,-.8,0.,.6);
// x: how far the tops are lifted, m; y: 0..1, how closed the deck is. p: metres from the middle of the planet; w: metres of a pixel.
vec2 topAt(vec3 p,float a,float w,float calm){
  float wide=textureLod(tex2,p*vec3(1.,3.3,1.)/2.3e6,0.).a,bend=(wide-.5)*1.1,ridge=textureLod(tex2,p*vec3(1.,5.8,1.)/1.5e6+vec3(bend*.2,bend,.61),0.).a;
  float big=textureLod(tex2,GA*p/260e3,max(log2(w/2e3),0.)).r,mid=textureLod(tex2,GB*p/74e3,max(log2(w/290.),1.)).r,crest=smoothstep(.30,.76,ridge+a*.10+(big-.5)*.22),up=smoothstep(.50,.86,big*.8+.1+(mid-.5)*.82+(wide-.5)*1.1);
  float stir=mix(.10,1.,crest*smoothstep(.34,.56,wide+a*.1+(big-.5)*.3)),open=1.-smoothstep(.20,.55,ridge+a*.10+(big-.5)*.35),c=bMore.w+(.5-.42*a-.5)*.75+(big-.5)*1.15-open*.62+calm*.3;
  float fine=textureLod(tex2,GC*p/21e3,max(log2(w/164.),0.)).g-.476; mid-=fine*.45; float shut=smoothstep(.05,1.15,c+(mid-.5)*1.1);
  return vec2(bMore.z*(.14*a+(1.-calm)*(.30*(crest-.5)+stir*.54*(mid-.5)+.46*up*smoothstep(.2,.7,crest)))+shut*mix(.22,1.,smoothstep(.30,.95,c+(mid-.5)*.8))*bMore.z*1.1,shut); }
)";
    // What a phone draws instead of eddies(): the squares painted before, and where none reaches the plain map with a few folds.
    static constexpr const char* kPainted=R"(
uniform sampler2D tex3,tex4,tex5,tex6;
layout(std140) uniform U2 { vec4 fAt[2],fEast[2],fNorth[2]; };
float reach(int i,vec3 p,out vec2 uv){ vec3 v=p-fAt[i].xyz; vec2 a=vec2(dot(v,fEast[i].xyz),dot(v,fNorth[i].xyz))/max(fAt[i].w,1e-6); uv=a*.5+.5; return fAt[i].w>0.?smoothstep(.04,.16,dot(p,cross(fEast[i].xyz,fNorth[i].xyz)))*smoothstep(1.,.92,max(abs(a.x),abs(a.y))):0.; }
vec4 face(int i,vec3 n,vec4 c,vec2 r,inout vec3 slope,float s){ vec3 up=cross(fEast[i].xyz,fNorth[i].xyz); r=(r-.5)*12.; float x=dot(n,up); vec3 v=fEast[i].xyz*r.x+fNorth[i].xyz*r.y-up*(dot(n,fEast[i].xyz)*r.x+dot(n,fNorth[i].xyz)*r.y)/max(x,.15); slope=mix(slope,v,s); return vec4(c.rgb*c.rgb,(c.a-.5)*3.2); }
vec4 painted(vec3 p,vec3 n,float w,out vec3 slope){
  vec2 u0,u1; float s0=reach(0,p,u0),s1=reach(1,p,u1); slope=vec3(0.); vec4 k=vec4(0.);
  if(s0<1.){ vec3 q=p; float l=uDetail.x*mix(1.,3.4,uStorm.x),a=1.,h=0.; for(int i=0;i<3;i++){ float f=smoothstep(1.4*w,3.5*w,l); if(f<=0.) break; vec4 e=noised(q/l,uint(i+11)); q+=cross(n,e.yzw)*l*.2*f; h+=e.x*a*f; l*=.53; a*=.76; }
    q=normalize(q); float lat=asin(clamp(q.y,-1.,1.)); lat=atan(tan(lat)/(uFlat*uFlat)); k=vec4(lin(textureLod(uMap,vec2(atan(-q.z,q.x)/6.2831853+.5,.5-lat/3.14159265),max(log2(w*.16*float(textureSize(uMap,0).x)),0.)).rgb),h); k.rgb*=1.+uDetail.y*h; }
  else s0=1.;
  if(s0>0.)k=mix(k,face(0,n,textureLod(tex3,u0,0.),textureLod(tex5,u0,0.).xy,slope,s0),s0);
  if(s1>0.)k=mix(k,face(1,n,textureLod(tex4,u1,0.),textureLod(tex6,u1,0.).xy,slope,s1),s1);
  eddyFrom=normalize(p); return k; }
)";
    static constexpr const char* kBall=R"(
layout(location=0) out vec4 o;
void main(){
  vec3 d=lensRay(vUv), e=vec3(bEye.x,bEye.y/uFlat,bEye.z), g=vec3(d.x,d.y/uFlat,d.z); float a=dot(g,g), b=dot(e,g), q=b*b-a*bSun.w; if(q<8.*uPix*b||b>0.||bSun.w<=0.) discard; bool past=q<0.; float t=bSun.w/(-b+sqrt(max(q,0.)));      // a little past the edge, too: what differs from pixel to pixel needs the neighbours, without them the edge was full of black pixels
  vec3 p=bEye.xyz+d*t, n=normalize(vec3(p.x,p.y/(uFlat*uFlat),p.z)), sl; float mu=max(-dot(n,d),0.), m0=dot(n,bSun.xyz), w=uPix*t/max(sqrt(mu),.12);
#ifdef PAINTED
  vec4 k=painted(p,n,w,sl); vec3 c=k.rgb;
#else
  vec4 k=eddies(p,n,w,sl); vec3 c=k.rgb*(1.+uDetail.y*k.w);
#endif
  if(uIce.x>0.) c*=mix(iceShade(n,bSun.xyz,m0,w),1.,stormOwn); 
  // High up the eddies themselves stand out, softly: billows drawn out along them, lit from the side. Lower down the single clouds come.
  vec3 px=dFdx(p),py=dFdy(p),qx=dFdx(eddyFrom),qy=dFdy(eddyFrom);
  if(bMore.z>0.&&uIce.x<=0.){ float along=t*bLight.w/max(sqrt(mu),.12),soft=(1.-smoothstep(5e6,2.2e7,along))*mix(.45,1.,uStorm.y);
    float lod=log2(max(max(length(qx),length(qy))*bLight.w/2.6e6*float(textureSize(tex2,0).x),1.))+1.6; vec3 from=(eddyFrom*bLight.w+SHIFT)/2.6e6; float rise=(textureLod(tex2,from,max(lod,1.)).a-.5)*2.6+(textureLod(tex2,from*2.7+.31,max(lod+1.4,1.)).a-.5)*1.1;
    float hx=dFdx(rise),hy=dFdy(rise); vec3 cx=cross(py,n),cy=cross(n,px); float area=dot(px,cx); vec3 up_=(cx*hx+cy*hy)/(abs(area)>1e-20?area:1e-20);      // how it rises along the ground, per radius
    float side=dot(up_,bSun.xyz-n*m0)/max(length(bSun.xyz-n*m0),.05)*7e4/bLight.w; c*=1.-.20*tanh(side*1.5)*soft; }
  if(bMore.z>0.&&uIce.x<=0.){ float W=w*bLight.w,far=t*bLight.w/max(sqrt(mu),.12),on=(1.-smoothstep(1.1e6,2.6e6,far))*mix(.45,1.,uStorm.y); if(on>0.){ float calm; vec3 q=stormCarry(p,calm)*bLight.w+n*bRings.w+SHIFT,to=bSun.xyz-n*m0; float a=clamp(k.w,-1.,1.),l=max(length(to),.02),step_=max(1.4e4,W*2.5); vec2 h0=topAt(q,a,W,calm),h1=topAt(q+to/l*step_,a,W,calm),h2=topAt(q+to/l*step_*3.,a,W,calm);
      float rise=(h0.x-h1.x)/step_,dusk=max(h2.x-h0.x,0.)/(step_*3.)-max(m0,.05)/l; c*=mix(1.,mix(.66,1.06,h0.y)*(1.+.30*tanh(rise*1.4))*(1.-.22*smoothstep(-.3,.4,dusk)),on); } }
  float relief=dot(sl,bSun.xyz-n*m0)*uDetail.y*.55, lit=max(m0+relief*smoothstep(0.,.3,m0),0.), day=pow(lit,.92)*pow(max(mu,.04),-.06)*smoothstep(-.02,.10,m0); if(uStorm.w>0.) day*=stormLight(normalize(p),n,bSun.xyz);
  if(bRings.y>0.&&abs(bSun.y)>.002){ float ts=-p.y/bSun.y; if(ts>0.){ float r=length(p.xz+bSun.xz*ts), u=(r-bRings.x)/(bRings.y-bRings.x); if(u>0.&&u<1.){ float T=1.-(1.-textureLod(uRing,vec2(u,.5),max(log2(max(max(w,fwidth(r)),ts*.0011)/(bRings.y-bRings.x)*float(textureSize(uRing,0).x)),0.)).a)*bRings.z; day*=mix(1.,pow(max(T,1e-4),1./max(abs(bSun.y),.08)),.96); } } }
  vec3 col=c*day*uDetail.w; float fog=1.-exp(-.10*(1./max(mu,.03)-1.)); col=mix(col,bHaze.rgb*max(m0,0.)*.8,fog*.55); if(bRings.y>0.) col+=c*.012*smoothstep(-.6,0.,m0+.4);
  // bGlow.w over 1: a planet without a star, seen by this light alone. A little colder is much darker for the eye there, so what differs is raised to that power; dark belts are the deeper and hotter ones.
  float seam=clamp(1.-(bGlow.w>1.?.25:.45)*k.w,.3,1.6)*mix(.55,1.,mu); if(bGlow.w>1.) seam=pow(seam*clamp(exp(6.*(.17-dot(c,vec3(.3333)))),.4,1.5),bGlow.w);
  if(bGlow.r>0.) col+=bGlow.rgb*seam*mix(min(bGlow.w,1.),1.,smoothstep(-.35,.75,m0))/max(bLight.rgb,vec3(5e-4));      // hot gas shines between the clouds, less so near the rim
  if(past) discard; gl_FragDepth=lensDepth(t*bLight.w,lensAlong(d)); float far=max(dot(n,bFar.xyz),0.);
  o=vec4(rtsEncodeScene(col*bLight.rgb+c*uDetail.w*bFarLight.rgb*pow(far,.92)*pow(max(mu,.04),-.06)),1.); }
)";
    // Under the clouds, to the middle. Hydrogen this dense is as dark as ink, so what is drawn is what one would see if it let light through: the heat of every depth, the
    // metal sea from above and the core as marbled matter. bRings: radii where hydrogen turns to metal and of the core, seconds; bLight: kelvins at .975, there, there and in the middle.
    static constexpr const char* kDeep=R"(
layout(location=0) out vec4 o;
vec3 heat(float K){ float T=2100.*pow(K/2100.,.40); vec3 a=1./(exp(vec3(23586.,26160.,30942.)/T)-1.)*vec3(1.,1.678,3.885); a/=max(a.r,max(a.g,a.b)); return mix(a,vec3(1.),.04); }      // the eye gets used to the heat, else all below the first glow were one blue white
float kelvin(float r){ return r>bRings.x?mix(bLight.y,bLight.x,clamp((r-bRings.x)/(.975-bRings.x),0.,1.)):r>bRings.y?mix(bLight.z,bLight.y,(r-bRings.y)/(bRings.x-bRings.y)):mix(bLight.w,bLight.z,r/bRings.y); }
vec2 cut(vec3 e,vec3 d,float r){ float b=dot(e,d),c=dot(e,e)-r*r,q=b*b-c; if(q<=0.) return vec2(1e9,-1e9); q=sqrt(q); return vec2(-b-q,-b+q); }
vec3 skin(vec3 p,vec3 d,float r,float t,bool metal,out float open,out float soft){ vec3 u=p/r,sl; float mu=max(abs(dot(u,d)),.05); soft=smoothstep(.02,metal?.20:.34,abs(dot(u,d))); vec4 k=eddies(u,u,max(uPix*t/r/sqrt(mu),4e-4),sl); float y=dot(k.rgb,vec3(.3,.55,.15)); vec3 glow=heat(kelvin(r)*(metal?1.:1.05)); vec3 n=normalize(u-sl*.35);
  if(metal){ float shine=pow(1.-max(abs(dot(n,d)),0.),3.); open=smoothstep(.1,-.9,k.w); if(bRings.w>.5) return mix(vec3(.010,.055,.085),vec3(.50,.84,.90),smoothstep(.20,.75,y+.25*k.w))*(.35+.6*max(dot(n,u),0.))*(.85+.45*k.w)+vec3(.30,.75,.85)*.35*shine+glow*.65*open; return mix(vec3(.05,.055,.065),vec3(.80,.82,.86),smoothstep(.22,.72,y+.22*k.w))*mix(vec3(1.),glow,.6)*(.30+.55*max(dot(n,u),0.))*(.85+.45*k.w)+glow*(.45*shine+.75*open); }
  open=smoothstep(-.02,-.85,k.w); if(bRings.w>.5){ open=smoothstep(.22,-.35,k.w); return mix(vec3(.022,.016,.014),vec3(.26,.19,.15),smoothstep(.2,.75,y+.2*k.w))*(.35+.75*max(dot(n,u),0.))+glow*vec3(1.,.42,.12)*open*1.6; } vec3 m=mix(k.rgb,vec3(y),.22),c=mix(pow(m,vec3(2.5))*1.55,mix(vec3(.14,.055,.022),mix(vec3(.62,.36,.17),vec3(.98,.93,.84),smoothstep(.35,.75,y)),smoothstep(.05,.42,y)),.15); return c*mix(vec3(1.),glow,.5)*(.80+.40*k.w)+glow*vec3(1.,.55,.22)*open*1.3; }
float plume(vec3 p,float s,float o){ p=p/(s*5.)+o; return (textureLod(tex1,p,0.).a-.5)*1.5+(textureLod(tex1,p.yzx*2.7+.31,0.).a-.5)*.7; }
void main(){
  vec3 d0=lensRay(vUv),e=vec3(bEye.x,bEye.y/uFlat,bEye.z),d=vec3(d0.x,d0.y/uFlat,d0.z); d/=length(d); float r0=length(e); vec3 up=e/max(r0,1e-4),L=vec3(0.); float T=1.,time=bRings.z;
  vec2 sea=cut(e,d,bRings.x),core=cut(e,d,bRings.y); bool over=r0>bRings.x,above=r0>bRings.y; float ts=over?sea.x:sea.y,tc=above?core.x:core.y; if(ts<=0.) ts=1e9; if(tc<=0.||tc>1e8) tc=1e9; if(!over&&ts<1e8) ts=ts;
  float near=min(abs(r0-bRings.x),abs(r0-bRings.y)),jit=fract(52.9829189*fract(dot(gl_FragCoord.xy+time*vec2(47.,17.),vec2(.06711056,.00583715)))),t=.0006*(1.+.125*jit); bool doneSea=ts>1e8,doneCore=tc>1e8;
  for(int i=0;i<DEPTHS;i++){ float dt=max(t*7./float(DEPTHS),.0008); vec3 p=e+d*t; float r=length(p); if(t>.02&&r>.965){ float a=1.-exp(-smoothstep(.965,.992,r)*dt*90.); L+=T*a*vec3(.30,.085,.02); T*=1.-a; }
    if(T<.015) break;
    // One call for the two skins, the second a step later if both lie in one: written out twice in the loop, it took Direct3D's compiler over a minute.
    bool atSea=!doneSea&&t+dt>ts; if(atSea||!doneCore&&t+dt>tc){ if(atSea) doneSea=true; else doneCore=true; float at=atSea?ts:tc,open,soft; vec3 c=skin(e+d*at,d,atSea?bRings.x:bRings.y,at,atSea,open,soft); float a=atSea?soft*(over?.80:.55)*smoothstep(0.,.02,ts)*(1.-.35*open):soft*(above?.97:.6)*smoothstep(0.,.03,tc); L+=T*a*c; T*=1.-a; }
    float inner=smoothstep(bRings.y+.012,bRings.y-.03,r); vec3 v=p+cross(up,p)*.35*inner; float n=plume(v+up*time*.00012,.10,.11)*.6+plume(v-up*time*.00004,.021,.37)*smoothstep(.25,.02,t)*.7-.05;
    if(inner>0.){ vec3 q=v+vec3(plume(v,.16,.13),plume(v,.16,.47),plume(v,.16,.71))*.16; n=mix(n,plume(q,.075,.29)*1.1+n*.3-.16,inner); }
    float depth=clamp((.975-r)/.975,0.,1.),s=smoothstep(-.34,.05,n),b=smoothstep(.0,.42,n); vec3 low=mix(vec3(.10,.022,.006),vec3(.13,.05,.03),depth),mid=mix(vec3(.50,.15,.030),vec3(.98,.46,.13),smoothstep(.05,.75,depth)),high_=mix(vec3(1.1,.48,.12),vec3(2.3,1.85,1.25),smoothstep(.05,.65,depth));
    if(bRings.w>.5){ float w=smoothstep(bRings.x+.05,bRings.x-.05,r+n*.05),c=smoothstep(.45,.1,r); low=mix(low,mix(vec3(.004,.022,.040),vec3(.07,.022,.010),c),w); mid=mix(mid,mix(vec3(.035,.20,.28),vec3(.62,.27,.10),c),w); high_=mix(high_,mix(vec3(.38,.88,1.05),vec3(2.4,1.65,.95),c),w); }
    vec3 body=mix(mix(low,mid,s),high_,b); float da=1.-exp(-(r>bRings.x?3.2:mix(2.4,5.,inner))*max(1.+1.6*n,.25)*dt); L+=T*da*body; T*=1.-da; t+=dt; }
  L+=T*heat(kelvin(min(length(e+d*t),.975)))*(bRings.w>.5&&r0<bRings.x?.12:.5);
  // Helium that hydrogen no longer holds: drops, near and far. In the ice giants perhaps carbon, as diamonds.
  float rain=(bRings.w>.5?smoothstep(.66,.56,r0):smoothstep(bRings.x+.02,bRings.x-.01,r0))*smoothstep(bRings.y,bRings.y+.05,r0); if(rain>0.){ vec3 a=normalize(cross(up,abs(up.y)<.9?vec3(0.,1.,0.):vec3(1.,0.,0.))),b=cross(up,a); float ele=dot(d,up),flat_=max(length(d-up*ele),.05),az=atan(dot(d,b),dot(d,a));
    for(int k=0;k<4;k++){ float far=1.+1.7*float(k),n=26.*far; vec2 c=vec2(az*n/6.2831853*6.,ele/flat_*n*.35+time*(1.1-.12*float(k))*2.); c.y+=r01(hash(ivec3(int(floor(c.x)),k,3),79u))*7.; ivec2 g=ivec2(floor(c)); uint h=hash(ivec3(g,k),77u); vec2 f=fract(c)-vec2(.2+.6*r01(h),.5); float drop=smoothstep(.10,.0,abs(f.x))*smoothstep(.42,.0,abs(f.y))*step(r01(h*17u),.20); L+=vec3(1.,.93,.78)*drop*rain*.30/far*smoothstep(.05,.4,flat_); } }
#ifdef ASIDE
  o=vec4(L*.62*bGlow.x,bMore.x);
#else
  o=vec4(rtsEncodeScene(L*.62*bGlow.x)*bMore.x,bMore.x);
#endif
}      // the first glow is faint
)";
    static constexpr const char* kSheetBlock="layout(std140) uniform U0 { vec4 sAt,sUp,sEast,sNorth,uDetail; WEATHER };\n#define uFlat sAt.w\nin vec2 vUv;\n";
    static constexpr const char* kSheet=R"(
layout(location=0) out vec4 o;
#ifdef FACE
layout(location=1) out vec4 o1;
#endif
void main(){ vec2 v=vUv*2.-1.; vec3 s=sAt.xyz+(sEast.xyz*v.x+sNorth.xyz*v.y)*sUp.w, e=vec3(s.x,s.y/uFlat,s.z), g=vec3(sUp.x,sUp.y/uFlat,sUp.z); float a=dot(g,g), b=dot(e,g), c=dot(e,e)-1., q=max(b*b-a*c,0.); vec3 p=s+sUp.xyz*((-b+sqrt(q))/a), n=normalize(vec3(p.x,p.y/(uFlat*uFlat),p.z)), sl;
  vec4 k=eddies(p,n,sEast.w>0.?sEast.w:sUp.w/(SHEET*.5),sl); vec3 dye=k.rgb*(1.+uDetail.y*k.w);
#ifdef FACE
  o=vec4(sqrt(clamp(dye,0.,1.)),k.w/3.2+.5); o1=vec4(dot(sl,sEast.xyz),dot(sl,sNorth.xyz),0.,0.)/12.+.5; }
#else
  // Among the clouds the eye has no other band beside it to compare with: how this place differs from the planet's mean is told louder there. A zone is where gas rises, a belt where it sinks:
  // the clouds stand higher and closer in the one, lower and with gaps in the other.
  // Both come from the plain map, equally coarse for every square: asked of the folded colour, a cloud would change when another square takes its place.
  if(uIce.x<=0.){ vec3 at=normalize(p),w3=vec3(.25,.6,.15),mean=max(lin(textureLod(uMap,vec2(.5),12.).rgb),vec3(.004)); float lat=atan(at.y/max(length(at.xz),1e-5)/(uFlat*uFlat));
    vec3 here=max(lin(textureLod(uMap,vec2(atan(-at.z,at.x)/6.2831853+.5,.5-lat/3.14159265),log2(float(textureSize(uMap,0).x)/256.)).rgb),vec3(.002));
    float lum=dot(here,w3),b=dot(mean,w3),band=log2(lum/b); bool made=uTones[0].w>0.;
    dye*=pow(clamp(here/lum/(mean/b),vec3(.2),vec3(5.)),vec3(made?1.8:.25))*exp2(clamp(made?.6*tanh(band*3.):.2*tanh(band*3.),-1.,1.))*(made?clamp(pow(.34/b,.7),1.,3.):1.); k.w=clamp(k.w*(made?.8:1.)+(made?.7:.2)*tanh(band*(made?3.:1.5)),-1.,1.); }
  o=vec4(dye*uDetail.w,k.w); }
#endif
)";
    // Into the picture: the volume, as the eye sees it that has got used to the dark, and from afar the air over the rim.
    static constexpr const char* kPut=R"(
uniform sampler2D tex0; uniform highp sampler2D tex1; layout(location=0) out vec4 o;
#ifdef HELD
layout(std140) uniform U2 { vec4 hLens,hX,hY,hZ,hClip,hMore; };      // the clouds are of a moment ago: they stay where they were seen, however the eyes have turned since
vec2 seenAt(vec3 d){ float k=max(-dot(d,hZ.xyz),1e-3); return clamp((vec2(dot(d,hX.xyz),dot(d,hY.xyz))/k/hLens.xy+hLens.zw)*.5+.5,0.,1.); }
#else
#define seenAt(d) vUv
#endif
void main(){
  vec3 d=lensRay(vUv), e=vec3(bEye.x,bEye.y/uFlat,bEye.z), g=vec3(d.x,d.y/uFlat,d.z); float a=dot(g,g), b=dot(e,g), q=b*b-a*bSun.w; bool ball=bSun.w>0.?q>0.&&b<0.:b<0.; vec3 L=vec3(0.); float A=0., away=-1.;
  if(!ball&&b<0.&&bSun.w>0.){ vec3 m=e-g*(b/a); float h=length(m)-1., k=exp(-h/bHaze.w), s=dot(normalize(m),bSun.xyz); L=bHaze.rgb*k*smoothstep(-.12,.35,s)*.55; A=k*.9;
    if(bRings.y>0.&&abs(d.y)>1e-5){ float t=-bEye.y/d.y, r=length(bEye.xz+d.xz*t); if(t>0.&&t<-b/a&&r>bRings.x&&r<bRings.y){ L*=.1; A*=.1; } } }      // the rings pass before the rim
  if(bMore.x>0.){ float t; vec2 at=seenAt(d); vec4 v=volumeAt(tex0,tex1,at,1e30,t); away=t;
    if(bTone.z>0.){ vec2 px=1./vec2(textureSize(tex0,0)); vec4 m=vec4(0.); for(int k=0;k<16;k++){ float r=float(k)*2.39996; m+=texture(tex0,at+vec2(cos(r),sin(r))*sqrt(float(k)+.5)*px); } v=mix(v,m/16.,bTone.z); }   // glowing gas has no edges
    v.a=max(v.a-.012,0.)*1.0122; float sky=dot(v.rgb,vec3(.33)); vec3 S=vec3(0.); if(!ball){ vec3 up=normalize(vec3(bEye.x,bEye.y/uFlat/uFlat,bEye.z)); float mu=dot(d,up),X=1./sqrt(mu*mu+bVeil.w)*(mu<0.?3.:1.);
      // The star is a million times brighter than a sky: through haze its disc stays sharp until the air stops all but one part in ten thousand, then a glow is left, under closed clouds nothing.
      float c=dot(d,bSun.xyz),open=pow(max(bVeil.z,1e-4),X)*smoothstep(.55,.95,v.a),thin=bVeil.x*X,far=mix(exp(-min(bVeil.y*X,60.)),1.,bVeil.y>0.?open:1.),T=exp(-min(thin,60.))*far,mark=smoothstep(.9990,.9999,c),wide=.0006+.010*min(thin*thin*.02,3.);
      S=pow(vec3(.62,.80,1.),vec3(-min(thin,9.)*.10))*exp(-thin*.22)*(1.-exp(-thin))*far*(exp((c-1.)/wide)*.9+exp((c-1.)/(wide*9.))*.25)*smoothstep(-.02,.03,dot(up,bSun.xyz));
      v.a*=mix(exp(-14.*sky)*T,min(2e4*T*T,1.)*min(8.*T*2e3,1.),mark); } else { v.a*=1.-smoothstep(0.,.003,q/(b*b)); if(bMore.y<.0) v.a=0.; }      // behind the horizon there is only the planet
    vec3 c=v.rgb*bWhite.rgb*bTone.x; c=mix(c,vec3(dot(c,vec3(.25,.6,.15)))*vec3(.92,1.,1.08),bTone.y); c+=S; float y=max(c.r,max(c.g,c.b)); c*=mix(1.,1./(1.+max(y-.45,0.)),bWhite.w); L=mix(L,c,bMore.x); A=mix(A,1.-v.a,bMore.x); }
  if(A<=0.) discard; gl_FragDepth=bMore.x>0.?(away>0.?lensDepth(max(away*bMore.z,60.),lensAlong(d)):.9999999):lensDepth(-b/a*bLight.w,lensAlong(d)); o=vec4(rtsEncodeScene(L*bLight.rgb),A); }      // what stands before the rim or before the clouds hides them: a block of the rings, a probe
)";
    static constexpr const char* kAir=R"(
layout(std140) uniform U1 { vec4 aUp,aEast,aNorth,aStar,aHub,aLid,aBand,aShare,aWell,aBolt,aPo[3],aPe[3],aPn[3],aNo[6],aDeck[5],aTint[5],aWide[5],aSharp; };
#define uUp aUp.xyz
#define uAlt aUp.w
#define uEast aEast.xyz
#define uNorth aNorth.xyz
#define uBow vec2(aEast.w,aNorth.w)
#define uStar aStar.xyz
#define uDeep aStar.w
#define uVeil aHub.w
#define uLid aLid.xy
#define uNL int(aLid.w)
#define uBreath aSharp.z      // 1: air one can breathe, as clear as the Earth's: the star is warm in it and the shade blue
#define uMade aSharp.y      // 1: a planet of another star, whose drawing is ours
#define uSharp aSharp.x      // a pixel at one metre with all the pixels there are: the shapes of the clouds must not hang on how many are drawn just now
float high(vec3 p){ float x=dot(p,uEast),y=dot(p,uNorth); return uAlt+dot(p,uUp)+.5*(uBow.x*x*x+uBow.y*y*y); }
// The way up at p, and the place on the level of 1 bar under it: what is asked there is the same from top to bottom and from wherever one looks.
vec3 upAt(vec3 p){ return uUp+uEast*(dot(p,uEast)*uBow.x)+uNorth*(dot(p,uNorth)*uBow.y); }
vec3 hereE=vec3(0.),hereN=vec3(0.);      // east and north at the place that is asked for, not at the eye; nothing at a pole, where east is everywhere
void lie(vec3 p){ vec3 n=upAt(p); hereE=vec3(n.z,0.,-n.x)/max(length(n.xz),.02); hereN=cross(n,hereE); }
vec3 ground(vec3 p,float h){ return p-upAt(p)*h; }
)";
    // Haze, ices and gas, shaped by the map near the eye. p is metres from the eye, along the planet's axes.
    static constexpr const char* kMatter=R"(
const float MG=.476, MB=.479;      // means of the middle and the fine cells of the noise
const mat3 TA=mat3(.8,.6,0.,-.6,.8,0.,0.,0.,1.), TB=mat3(1.,0.,0.,0.,.8,.6,0.,-.6,.8), TC=mat3(.6,0.,.8,0.,1.,0.,-.8,0.,.6);
vec4 airAt(float h,float row){ return textureLod(tex1,vec2(clamp((uLid.x-h)/(uLid.x-uLid.y),0.,1.)*(1023./1024.)+.5/1024.,(row+.5)/3.),0.); }
// How much of a sheet counts goes by the way from the eye, not from the middle of the sheet: that one jumps when the sheet is laid anew.
bool onto(int i,float s,vec3 p,inout float w,out float k,out vec2 at){ vec2 v=vec2(dot(p,aPe[i].xyz),dot(p,aPn[i].xyz))/s,u=aPo[i].xy+v; float m=max(abs(u.x),abs(u.y)); k=w*(i==0?1.:(1.-smoothstep(.52,.78,length(v)))*(1.-smoothstep(.95,.99,m))); w-=k; at=clamp(u,-.995,.995)*.5+.5; return k>0.; }
vec4 patchAt(vec3 p){ vec4 c=vec4(0.); float w=1.,k; vec2 u; if(onto(2,1024e3,p,w,k,u)) c+=k*textureLod(tex5,u,0.); if(w<.01) return c; if(onto(1,4096e3,p,w,k,u)) c+=k*textureLod(tex4,u,0.); if(w<.01) return c; if(onto(0,16384e3,p,w,k,u)) c+=k*textureLod(tex3,u,0.); return c; }
float thin(float gas){ return gas/(1.+gas*1.1e5); }       // hydrogen is drawn clearer than it is
float rain(vec3 p,float h){                               // curtains under the water clouds
  vec4 L=aDeck[uNL-1]; float u=(L.x-h)/6.5e4; if(u<=-.06||u>=1.) return 0.; vec3 q=p-upAt(p)*h*.55+hereE*h*.5; float a=textureLod(tex0,TA*q/9.1e4+aWide[3].xyz,0.).r, b=textureLod(tex0,TC*q/5e4+aWide[4].xyz,0.).a;
  return smoothstep(.56,.80,a+(b-.5)*.5)*smoothstep(-.06,.05,u)*pow(1.-max(u,0.),1.4)*7e-5; }
float sheets(vec3 p,float h,float mid){ return .55+.9*smoothstep(.40,.74,textureLod(tex0,ground(p,h)*vec3(1.,1.5,1.)/9e5+vec3(.57,.58,.58)*h/9e4+aWide[2].xyz,0.).a+(mid-.5)*.22); }   // haze lies in sheets
float well(vec3 p,int i,float rough){ vec2 q=(vec2(dot(p,uEast),dot(p,uNorth))-aWell.xy)/(6e3+.42*(aDeck[i].y-aDeck[i].x)); float r=dot(q,q)*exp((rough-.5)*5.); return 1.25*exp(-r*r); }   // a dry clearing on the way down, like the one the Galileo probe fell into
// Clouds are no tables: where gas rises their tops stand higher, and here and there a tower goes up through them. In heights by which the pressure falls e times.
// x: how far the tops of the clouds are lifted, y: 0..1, how open they are to what lies below. Long ridges lie along the wind, cells sit on them, towers stand in groups.
vec4 hereP=vec4(0.); vec2 hereW=vec2(.5);      // what is wide around the place that is lit: its light need not ask again
vec2 heaveWide(vec3 p,float h){ if(aWell.z<=0.) return vec2(.5); vec3 q=ground(p,h); float wide=textureLod(tex0,q*vec3(1.,3.3,1.)/2.3e6+aWide[0].xyz,0.).a, bend=(wide-.5)*1.1; return vec2(wide,textureLod(tex0,q*vec3(1.,5.8,1.)/1.5e6+vec3(bend*.2,bend,.61)+aWide[1].xyz,0.).a); }
vec2 heave(vec3 p,vec4 P,vec2 W,float big,float own){ if(aWell.z<=0.) return vec2(0.); float a=clamp(P.a,-1.,1.),far=1.-.85*smoothstep(2500.,7000.,length(p)*uSharp),wide=W.x,ridge=W.y,mid=own;
  float crest=smoothstep(.30,.76,ridge+a*.10+(big-.5)*.22), stir=far*mix(.10,1.,crest*smoothstep(.34,.56,wide+a*.1+(big-.5)*.3)), up=smoothstep(.50,.86,big*.8+.1+(own-.5)*.40+(mid-.5)*.42+(wide-.5)*1.1);
  return vec2(aWell.z*(.14*a+.30*(crest-.5)+stir*(.20*(own-.5)+.34*(mid-.5))+.46*up*smoothstep(.2,.7,crest)*(.4+.6*far)),1.-smoothstep(.28,.47,ridge+a*.10+(big-.5)*.35)); }
float lay(int i,float h,vec4 P,float big,float mid,float fine,float gap){      // how much of the deck's matter is here
  vec4 L=aDeck[i]; float u=(h-L.x)/(L.y-L.x); if(u<=0.||u>=1.) return 0.; float H=clamp(.5+.42*P.a*((i&1)==1?1.:-1.),0.,1.), kind=aTint[i].w;
  float c=L.w+(H-.5)*(aShare.w>0.?1.:.75)+(big-.5)*1.15-gap, top=mix(.22,1.,smoothstep(.30,.95,c+(mid-.5)*.8)); if(kind>1.5) top=mix(top*.7,1.,smoothstep(.62,.80,big+(mid-.5)*.35));
  float prof=smoothstep(0.,.10,u)*smoothstep(top,top*.62,u);
  float d=clamp((c+(mid-.5)*1.1-.36)*2.1,0.,1.)*prof; if(kind>2.5&&aShare.w>0.) d=iceLens(u,big,mid,fine); else if(kind>2.5){ float v=(u-.28-.44*big-(mid-.5)*.25)/.30; d=smoothstep(.12,1.15,P.a*1.1+(mid-.5)*1.1+(L.w-.34)-v*v*.55-fine*.9)*smoothstep(0.,.1,u)*smoothstep(1.,.9,u)*1.3; }   // ice: lenses with thin edges, no walls
  return clamp(d-fine*(1.-.55*d),0.,1.)*1.7; }
// The map of the bands is flat. Asked straight down it would hang from every cloud as a curtain: the air's own turmoil bends the question.
vec3 torn(vec3 p,float h,float big,float mid){ return p+hereE*(h*.8+(big-.5)*9e4+(mid-.5)*3e4)+hereN*(h*.35-(big-.5)*3e4+(mid-.5)*4e4); }
vec4 volumeMatter(vec3 p,float foot){
  foot=max(length(p)*uSharp,1e-3); float h0=high(p); if(h0>uLid.x+wWall.x) return vec4(0.); lie(p); vec3 p0=p; vec4 S=storm(p,h0); float h=h0-S.x, big=textureLod(tex0,TA*p/260e3+aNo[0].xyz,0.).r, mid=textureLod(tex0,TB*p/74e3+aNo[1].xyz,0.).r; vec4 P=icePatch(patchAt(ground(iceLean(torn(p,h,big,mid),h),h0))); P.a*=1.-.9*max(S.y,S.z); stormGrain(big,mid,foot); if(aShare.w>0.) mid=mix(mid,.5,.65*smoothstep(400.,2000.,foot)*(1.-.7*stormBand));      // from afar a calm deck
  bool about=S.z>0.; for(int i=0;i<uNL;i++) if(aTint[i].w>.5&&h>aDeck[i].x-aWell.z*.75&&h<aDeck[i].y+aWell.z*1.45) about=true;      // between the decks there is only haze: nothing to ask
  hereP=P; hereW=about?heaveWide(p,h0):vec2(.5); vec2 lift=about?heave(p,P,hereW,big,mid)*(1.-max(max(S.y,S.z),stormCalm)):vec2(0.); float hh=h-lift.x;
  float rise=clamp(P.a,-1.,1.)*1.5e4+(big-.5)*1.3e4+(mid-.5)*4e3, haze=airAt(h-rise*smoothstep(aDeck[0].x-2e4,aDeck[0].y,h),2.).a, gas=thin(airAt(h0,1.).a), wet=rain(p,h);
  bool any=false; if(about) for(int i=0;i<uNL;i++) if(aTint[i].w>.5&&hh>aDeck[i].x&&hh<aDeck[i].y) any=true;
  float fine=0.; if(any||haze>1e-6||wet>0.){ float a=textureLod(tex0,TC*p/21e3+aNo[2].xyz,S.z>0.?max(log2(foot/160.),0.):0.).g; fine=(1.-a)*.34; if(any||S.z>0.){ fine+=.20*(1.-MG)+.12*(1.-MB)+.07*(1.-MB);      // what is too small to be seen still eats as much of the cloud as it does near by, else clouds would shrink as one comes nearer
      if(foot<900.) fine+=(MG-textureLod(tex0,TA*p/6100.+aNo[3].xyz,0.).g)*.20*smoothstep(900.,300.,foot); if(foot<260.) fine+=(MB-textureLod(tex0,TB*p/1750.+aNo[4].xyz,0.).b)*.12*smoothstep(260.,80.,foot); if(foot<75.) fine+=(MB-textureLod(tex0,TC*p/500.+aNo[5].xyz,0.).b)*.07*smoothstep(75.,25.,foot); } }
  haze*=(1.1-fine*.7+(mid-.5)*.3)*(uVeil>0.?mix(1.,sheets(p,h,mid),uVeil):1.); haze=max(mix(haze,haze/(1.+haze*5e4),uVeil),0.); haze*=(1.-.985*S.y)*mix(1.,.25+2.6*smoothstep(.40,.62,S.w),S.z); gas*=1.-.92*max(S.y,S.z); float s=haze+gas; vec3 hue=P.rgb/max(max(P.r,P.g),max(P.b,.05)); vec3 c=P.rgb*(aShare.w>0.?vec3(1.):pow(hue,vec3(mix(.45,2.2,smoothstep(.08,.40,min(hue.g,hue.b))))))*haze+mix(P.rgb,vec3(.56,.72,1.),aShare.w>0.?.75:.5-.4*uMade)*gas*.9;
  if(any) for(int i=0;i<uNL;i++) if(aTint[i].w>.5){ float d=lay(i,hh,P,big,mid,fine,well(p0,i,mix(mid,big,.4))-.55*S.z+stormDry*(i<1?1.1:i<2?.62:i<3?.20:.05)+(i==1?lift.y*.62:0.)-stormFull*.30)*aDeck[i].z; if(d>0.){ vec3 own=aTint[i].rgb*(aShare.w>0.?mix(vec3(.9),P.rgb/max(dot(P.rgb,vec3(.333)),.05)*.62,.25):mix(vec3(.9),P.rgb*1.25,i<=1?.85:.75)); own=stormDark(own,p0,i); c+=own*d*(i<2?iceDeck(P.g):1.); s+=d; } }
  float ice=stormIce(h0,iceHere,big,mid,fine); if(ice>0.){ c+=vec3(.90,.95,.97)*ice; s+=ice; }
  if(wet>0.){ wet*=1.2-fine; c+=mix(vec3(.62,.70,.80),P.rgb*1.3,aShare.w>0.?0.:.6+.3*uMade)*wet; s+=wet; }
  if(S.z>0.){ float w=stormWall(S,h,fine); c+=vec3(.62)*w; s+=w; vec3 a=c/max(s,1e-12); c=mix(c,dot(a,vec3(.3,.55,.15))*stormTone(S,h0)*s,S.z*.92); }   // a wall shows the browner layers under the white ones
  return vec4(c/max(s,1e-12),s); }
float coarse(vec3 p){ vec3 p0=p; float h=high(p); if(h>uLid.x+wWall.x) return 0.; vec4 S=storm(p,h); h-=S.x; float s=airAt(h,2.).a*(1.-.985*S.y)*mix(1.,.25+2.6*smoothstep(.40,.62,S.w),S.z)+stormWall(S,h,.17); if(h>aDeck[1].y+aWell.z*1.4||h<aDeck[uNL-1].x-aWell.z*.5) return s; float big=textureLod(tex0,TA*p/260e3+aNo[0].xyz,0.).r,mid=textureLod(tex0,TB*p/74e3+aNo[1].xyz,0.).r,hh=h; stormGrain(big,mid,300.); s+=stormIce(h+S.x,iceHere,big,mid,.17); vec4 P=hereP; vec2 lift=heave(p,P,hereW,big,mid)*(1.-max(max(S.y,S.z),stormCalm)); hh-=lift.x;
  for(int i=0;i<uNL;i++) if(aTint[i].w>.5&&hh>aDeck[i].x&&hh<aDeck[i].y) s+=aDeck[i].z*lay(i,hh,P,big,mid,.17,well(p0,i,mix(mid,big,.4))-.55*S.z+stormDry*(i<1?1.1:i<2?.62:i<3?.20:.05)+(i==1?lift.y*.62:0.)-stormFull*.30); return s; }
float volumeEnd(vec2 uv,vec3 d){ return 1e30; }
vec2 meet(vec3 d,float z){ float x=dot(d,uEast),y=dot(d,uNorth),a=.5*(uBow.x*x*x+uBow.y*y*y)+1e-16,b=dot(d,uUp),c=uAlt-z,q=b*b-4.*a*c; if(q<0.) return vec2(1e30,-1e30); q=sqrt(q); float m=-.5*(b+(b<0.?-q:q)),r0=m/a,r1=c/(abs(m)<1e-20?1e-20:m); return vec2(min(r0,r1),max(r0,r1)); }
bool volumeSpan(vec3 d,float end,out vec2 span){ float lid=aDeck[0].y+2.6e4+wWall.x; vec2 a=meet(d,lid); if(a.y<=0.||a.x>1e29) return false; span=vec2(max(a.x,0.),min(a.y,end)); float under=uAlt>aDeck[1].x?aDeck[uNL-1].x-5e4-wWall.y:min(uAlt,aDeck[uNL-1].x)-9e5; vec2 b=meet(d,max(under,uLid.y-2e5)); if(b.x>0.&&b.x<1e29) span.y=min(span.y,b.x); span.y=min(span.y,span.x+(uAlt<lid?1.5e6:5e6)); return span.y>span.x; }
float volumeStep(vec3 p,float t,float foot,float last){ vec3 ps=p; float h=high(p); vec4 S=storm(ps,h); h-=S.x; float v=1e30,g=1e30; bool in_=false,plain=true; for(int i=0;i<uNL;i++){ vec4 L=aDeck[i]; if(h<=L.y+(i==0?1.5e4:aWell.z*1.3)&&h>=L.x-(i==0?0.:aWell.z*.4)){ in_=true; if(aTint[i].w>.5) plain=false; v=min(v,(L.y-L.x)*(i==0?.10:.075)); } else g=min(g,h>L.y?h-L.y:L.x-h); } if(!in_&&h<aDeck[uNL-1].x&&h>aDeck[uNL-1].x-6.5e4) g=min(g,2500.); if(stormCore>.03&&h+S.x<aDeck[0].y&&h>aDeck[1].x){ in_=true; plain=false; v=min(v,2.5e3); }
  float slope=max(length(p)>1.?abs(dot(normalize(p),uUp)):1.,.07),far=(t*.022+220.)*(1.-.55*S.z),r=fract(52.9829189*fract(dot(gl_FragCoord.xy+vec2(t*.013,t*.0071),vec2(.06711056,.00583715)))+uJit);   // uneven steps: even ones draw contour lines on the clouds
  if(in_) return max(min(v/slope,far*(plain?mix(1.,2.6,smoothstep(aDeck[0].y,aDeck[0].y-3e4,h)):last>0.?1.:1.35))*(.65+.7*r),foot*2.); float s=clamp(g/slope+300.+far*r,600.,max(far*2.,1.2e4)*(.7+.6*r)); return last>1e-7?min(s,max(.7/last*(.65+.7*r),foot)):s; }
float ringShade(vec3 p){ if(aBand.y<=0.||abs(uStar.y)<.002) return 1.; vec3 w=aHub.xyz+p*aBand.z; float s=-w.y/uStar.y; if(s<=0.) return 1.; float r=length(w.xz+uStar.xz*s),u=(r-aBand.x)/(aBand.y-aBand.x); if(u<0.||u>1.) return 1.; float a=1.-(1.-textureLod(tex2,vec2(u,.5),5.).a)*aBand.w; return mix(1.,pow(max(a,1e-4),1./max(abs(uStar.y),.08)),.96); }
vec3 volumeLight(vec3 p,vec3 d,vec4 m,float foot){ foot=max(length(p)*uSharp,1e-3);
  vec3 n=normalize(uUp+uEast*dot(p,uEast)*uBow.x+uNorth*dot(p,uNorth)*uBow.y); vec3 ps=p; float mu=dot(n,uStar),h0=high(p),h=h0-storm(ps,h0).x*(wWall.w>3.5?0.:1.),up=max(mu,.16),reach=0.,od=0.,ds=max(max(700.,aWell.z*.035),foot*3.); int n4=m.a>2.2e-5?4:2; if(n4==2) ds*=2.6; float turn=smoothstep(2.,7.,airAt(h,0.).a); vec3 to=normalize(mix(uStar,n,turn)); up=mix(up,1.,turn);
  for(int k=0;k<n4;k++){ float s=ds*(.5+1.2*float(k)*float(k)*.55+float(k)*.6),w=ds*(k==0?1.:k==1?1.7:k==2?2.9:4.4); reach=s; od+=coarse(p+to*s)*w; }
  vec4 a=airAt(h,0.),b=airAt(h,1.); if(uMade>0.){ a.rgb=mix(a.rgb,vec3(dot(a.rgb,vec3(.25,.6,.15))),.72); b.rgb=mix(b.rgb,vec3(dot(b.rgb,vec3(.25,.6,.15))),.72); }      // what is seen from orbit already went through this air: its colour is in the drawing, twice would drown every band in one blue
  if(a.b<a.r) a.g=min(a.g,mix(a.b,a.r,.73)); float over=airAt(h+reach*up,0.).a,beam=min(exp(-over*.17/(aShare.w>0.?up:max(up,.36))),a.g*2.5),c=dot(d,uStar),day=smoothstep(-.10,.16,mu);
  vec3 star=aShare.w>0.?vec3(1.)*day*ringShade(p)*pow(max(mu,.02),.35):pow(clamp(a.rgb/max(max(a.r,a.g),1e-9),.02,1.),vec3(clamp(.45/up,.45,2.6)))*day*ringShade(p)*pow(max(mu,.02),.35); float open=exp(-od*mix(aShare.w>0.?.16:.30,.24,uDeep));
  float wall=stormShade(p,h0); vec3 warm=mix(vec3(1.),exp(-vec3(.02,.13,.34)/max(mu+.10,.10)),uBreath),cool=mix(vec3(1.),vec3(.78,.94,1.30),uBreath),L=star*(warm*beam*wall*min(volumeMany(od,c),4.)*aShare.x+cool*a.rgb*mix(mix(aShare.w>0.?.34:.20,.07,uDeep),mix(1.15,1.75,uDeep),open)*aShare.y*mix(.6,1.,wall)+b.rgb*aShare.z*mix(.5,1.,wall));
  if(aBolt.w>0.){ float r=length(p-aBolt.xyz); L+=vec3(.62,.72,1.)*aBolt.w*exp(-r/1.6e4)*(aLid.z/(r*r+aLid.z)+.02); }
  return L; }
vec3 volumeGlow(vec3 p,vec4 m){ float h=high(p); vec3 g=airAt(h,2.).rgb*(1.-stormDry); if(g.r<1e-7) return g; float a=textureLod(tex0,TB*p/74e3+aNo[1].xyz,0.).a,b=textureLod(tex0,TC*p/21e3+aNo[2].xyz,0.).a; return airAt(h-((a-.5)*9e4+(b-.5)*3.5e4),2.).rgb*(1.-stormDry); }   // hot gas rises, cold gas sinks
)";
};

} // namespace genesis::world
