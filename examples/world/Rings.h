#pragma once
// Rings of a planet: from afar a sheet of measured colour and opacity, up close the single blocks of ice it is made of.
// One set of blocks at every distance: a block has its place, size and shape from the number of its cell, so nothing is
// swapped on approach. What a pixel cannot tell apart is given as the mean of the same blocks, never as something else.
//
//   sheet    the ring where the ray crosses it: colour and opacity from rings.png, finer ringlets drawn
//   march    blocks of a few pixels, found by walking the cells of the slab along the ray
//   meshes   blocks nearer than that: real shapes, shadows on one another, relief down to millimetres
//
// The blocks move: bands of them go round at their own speeds (RingFlow.h), each one drifts to and fro in its cell, spins, and is pushed aside by
// larger ones. All of it follows from the time and the number of the cell; run() lets time go by. Shaders work in the axes of the flying ring at
// the eye: x outwards, y up, z along.
//
// Opacity: the measured one is dealt out to six sizes of blocks, from ten metres across to five centimetres (kKinds).
#include "RingFlow.h"
#include "Volume.h"
#include <bit>
#include <chrono>
#include <map>
#include <memory>
#include <string_view>
#include <unordered_map>

namespace genesis::world {

/// The rings of one body; lengths in metres, axes of the body: the rings lie in y=0.
struct RingSet {
    double radius=60268e3;              // equatorial, of the planet
    double flattening=.098;
    double inner=1.23631, outer=2.32943;    // of the picture, in radii
    double gain=1;                      // of the opacity
    double gm=3.7931e16, j2=.01629;     // pull of the planet, m3/s2, and its flattening: how fast every ringlet goes round
    double arcs=0;                      // m: a profile with rows turns as the ring there does; 0: it stands (the ellipses of Uranus turn a degree or two a day)
    float3 shine{.75f,.68f,.5f};        // colour of the planet's own light on the blocks
    const std::uint8_t* profile=nullptr;    // RGBA from the inner to the outer edge: colour and transparency; a row for every direction, from the -x axis eastwards, or one for all
    int profileWidth=0, profileHeight=1;
    double lift=1;                      // of the light from afar: coal-black threads would be lost beside their planet; near by they are as dark as they are
    bool blocks=true;                   // false: thin dust, never more than a sheet
    bool known=true;                    // false: a planet nobody has measured
    /// Clumps 60 m apart that the ring's own gravity pulls together: from, to (radii), strength. Hedman et al. 2007.
    struct Wake { double from, to, strength; };
    std::vector<Wake> wakes{{2.0271,2.2694,1.0},{1.5254,1.9498,.55}};
    bool waves=false;                   // Saturn: density waves of its moons where their resonances are (kWaves)
    // Dusty rings. The picture shows `drawn` times the true optical depth, or nobody would see them; the blocks are as many as there are.
    double drawn=1, rocks=1;            // rocks: share of the true optical depth in bodies one can meet, the rest is dust
    double rocksFrom=0;                 // no such bodies are known where the true depth is less
    double dustHalf=0;                  // half the thickness of the dust, m; 0: no dust
    double afar=1;                      // share of the drawn depth of the dust seen from the planet's overview; a tenth is left among the blocks
    double takes[6]{.2,.28,.38,.55,1,1};    // of the depth left by the larger sizes, see kKinds
    /// A thick cloud of dust inside the ring: radii, drawn optical depth, scale height in radii.
    struct Halo { double from=0, to=0, depth=0, high=0; } halo;
};

/// What is known of the four sets of rings; radii and the picture come from the page. Sources: docs/rings.md.
inline RingSet ringsOf(std::string_view id) {
    RingSet s;
    if (id=="saturn") { s.gain=1.2; s.waves=true; return s; }
    s.wakes.clear(); s.lift=6;
    // Coal-black blocks from decimetres to metres, hardly any dust: Voyager's radio sounding, Karkoschka 2001, Molter et al. 2019.
    if (id=="uranus") { s.gm=5.7940e15; s.j2=.003341; s.shine={.33f,.54f,.59f}; const double t[]={.26,.36,.5,.68,1,1}; std::copy(t,t+6,s.takes); return s; }
    // Half dust; no bodies found in the wide faint rings. de Pater et al. 2018.
    if (id=="neptune") { s.gm=6.8365e15; s.j2=.003408; s.arcs=62932e3; s.shine={.2f,.38f,.62f}; s.drawn=10; s.rocks=.5; s.rocksFrom=1.5e-3; s.dustHalf=5e3; return s; }
    // Nearly all dust, bodies over 5 cm hold a millionth of the area. de Pater et al. 2017, Throop et al. 2004.
    if (id=="jupiter") { s.gm=1.26687e17; s.j2=.014736; s.shine={.62f,.55f,.46f}; s.drawn=1.6e4; s.rocks=.2; s.dustHalf=3e4; s.afar=.25; s.halo={1.40,1.715,.05,.055}; const double t[]={.02,.06,.15,.3,.5,1}; std::copy(t,t+6,s.takes); return s; }
    s.flattening=0;
    // Small worlds, rings found when stars went out behind them (tools/solar/small_rings.py). The flattening is that of the shortest axis, so that the ball
    // that hides the ring never sticks out of the stone; j2 follows from the three axes. Sizes of the blocks are not known: those of Uranus.
    const double few[]={.26,.36,.5,.68,1,1};
    if (id=="haumea") { s.gm=2.6377e11; s.j2=.217; s.flattening=.331; s.shine={.60f,.60f,.62f}; s.lift=2.5; std::copy(few,few+6,s.takes); return s; }
    if (id=="quaoar") { s.gm=8.0893e10; s.j2=.043; s.flattening=.07; s.arcs=4057.2e3; s.rocksFrom=.08; s.shine={.30f,.23f,.17f}; s.lift=3; std::copy(few,few+6,s.takes); return s; }
    if (id=="chariklo") { s.gm=4.2e8; s.j2=.125; s.flattening=.203; s.arcs=385.9e3; s.shine={.10f,.09f,.08f}; s.lift=3; std::copy(few,few+6,s.takes); return s; }
    // Any other planet, built or invented: nobody has measured it. The blocks are those of Saturn, clumps included, for they follow from the pull of
    // the ring on itself (Salo 1995), but fainter, or they hide the stones from a few kilometres up; how many there are follows from the light its picture lets through. The caller knows the pull of the planet.
    s.lift=1; s.gain=.5; s.known=false; s.wakes={{0,1e3,.35}}; const double t[]={.5,.55,.5,.55,1,1}; std::copy(t,t+6,s.takes); return s;
}

struct RingQuality {
    double finest=8.0e-4;               // radians; a finer pixel does not bring more meshes
    int shadow=2048;
    static RingQuality phone() { return {1.7e-3,1024}; }
};

// How many cells of a kind lie across a band of RingFlow, radius of the largest block, layers of cells, most opacity the kind can hold, cells
// across a chunk, and how many times a day a block goes to and fro in its cell: from .3 mm/s for the largest to 2 mm/s for crumbs, as bodies that
// jostle in a ring do. Crumbs of the last kind are there only in the densest rings: Cassini's radio soundings found few bodies under a third of a
// metre in B and inner A.
struct RingKind { int many; double radius; int high; double most; int wide, often; const double cell=RingFlow::kBand/many, half=cell*high*.5; const int strips=(many+wide-1)/wide, layers=(high+7)/8; };

class Rings final : public Layer {
public:
    explicit Rings(RingQuality q={}) : quality_(q) {}
    const char* name() const override { return "rings"; }

    bool init(gfx::Device& dev) override {
        const auto b=dev.info().backend;
        if ((b!=gfx::Backend::GLES3 && b!=gfx::Backend::GL33) || !dev.supports(gfx::PixelFormat::RGBA32F)) { error_="rings: this backend cannot draw them yet"; return false; }
        const std::string head=std::string(kPlaceGlsl)+kBlock+kTorchGlsl+kNoise+kRing, shade=head+kShape+kLight;
        ok_=meshes(dev) && far_.init(dev,"rings",{std::string("in vec2 vUv; layout(location=0) out vec4 o;\n")+shade+kLensGlsl+kFar,3,1,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true});
        if (ok_) ok_=pipeline(dev,body_,bodyShader_,"ring blocks",head+kShape+kVertex,shade+kFragment,false) && pipeline(dev,cast_,castShader_,"ring block shadows",head+kShape+kCast,"void main(){}\n",true);
        if (error_.empty()) error_=far_.error();
        if (!ok_ && error_.empty()) error_="rings: "+dev.lastError();
        return ok_;
    }

    /// The picture is copied before this returns.
    bool add(gfx::Device& dev, int body, const RingSet& s) {
        if (!ok_ || !s.profile || s.profileWidth<2 || s.profileHeight<1) return false;
        remove(dev,body);
        auto r=std::make_unique<Ring>(); r->set=s; r->flow.gm=s.gm; r->flow.j2=s.j2; r->flow.radius=s.radius; r->profile.assign(s.profile,s.profile+std::size_t(s.profileWidth)*s.profileHeight*4); r->set.profile=nullptr;
        gfx::TextureDesc d; d.width=s.profileWidth; d.height=s.profileHeight; d.repeat=s.profileHeight>1; d.mipmaps=true; d.data=s.profile; d.label="ring profile";
        r->map=dev.createTexture(d);
        if (!r->map.valid()) return false;
        rings_[body]=std::move(r);
        return true;
    }
    void remove(gfx::Device& dev, int body) { const auto i=rings_.find(body); if (i!=rings_.end()) { drop(dev,i->second->map); rings_.erase(i); } }

    void prepare(gfx::Device& dev, const Frame& f) override {
        Ring* r=find(f); if (!r) return;
        block(*r,f);
        for (auto& l:lists_) l.clear();
        for (auto& l:casts_) l.clear();
        const auto t0=std::chrono::steady_clock::now(); r->near=r->set.blocks && gather(*r,f); gatherMs_=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
        if (!r->near || !maps(dev)) { r->near=false; return; }
        castCount_=drawnCount_=0; for (const auto& l:lists_) drawnCount_+=int(l.size());
        for (const auto& l:casts_) castCount_+=int(l.size());
        upload(dev,lists_,drawn_,bodies_); upload(dev,casts_,cast2_,casters_);
        for (int m=0;m<2;++m) if (fresh_[m]) {
            gfx::PassDesc p; p.depthTarget=map_[m]; p.clearColorEnabled=false; dev.beginPass(p);
            dev.setPipeline(cast_); dev.setVertexBuffer(dirs_); dev.setIndexBuffer(index_); dev.setTexture(0,casters_.now());
            Block b=r->block; b.more.y=float(m); draw(dev,b,cast2_,m*kLods,(m+1)*kLods);
            dev.endPass();
        }
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        Ring* r=find(f); if (!r || !r->near) return;
        look(*r,f); dev.setPipeline(body_); dev.setVertexBuffer(dirs_); dev.setIndexBuffer(index_); dev.setTexture(0,bodies_.now()); dev.setTexture(1,r->map); dev.setTexture(2,map_[0]); dev.setTexture(3,map_[1]);
        draw(dev,r->block,drawn_,0,kLods);
    }
    /// Deep in the air of the planet nothing of the sky is left to see.
    static bool sunk(const RingSet& r, const Frame& f) { const double y=f.eye.y/(1-r.flattening); return std::sqrt(f.eye.x*f.eye.x+f.eye.z*f.eye.z+y*y)<r.radius-5e4; }
    /// The rings from afar, drawn first on the way to Saturn.
    void heavy(std::vector<gfx::PipelineHandle>& to) const override { if (ok_) to.push_back(far_.pipeline()); }
    bool dress(gfx::Device& dev, const Frame&, std::size_t) override { far_.use(dev); for (int i=0;i<2;++i) dev.setTexture(i+1,map_[0]); return true; }
    void blend(gfx::Device& dev, const Frame& f) override {
        Ring* r=find(f); if (!r || sunk(r->set,f)) return;
        look(*r,f); far_.use(dev); dev.setTexture(1,r->map); dev.setUniforms(0,&r->block,sizeof(Block)); dev.draw(3);
    }

    /// Time goes by for the rings of a body: seconds, how fast its axes turn about y (radians a second), and the place that flies with them (ride()).
    /// Returns how far that place turns about y in the axes of the body, as atan2(z,x) grows: a camera that rides turns by as much.
    double run(int body, double seconds, double spin, double at) {
        const auto i=rings_.find(body); if (i==rings_.end()) return 0; Ring& r=*i->second; r.flow.spin=spin; r.flow.run(seconds,at);
        if (r.set.arcs>0) r.arcs=std::remainder(r.arcs+r.flow.drift(r.set.arcs)*seconds,2*planet::kPi);
        return r.flow.drift(at)*seconds;
    }
    /// Metres from the axis at which somebody at a place flies: with the block he is at, else where he is.
    double ride(int body, Vec p) const {
        const double r=std::hypot(p.x,p.z); const auto n=closest(body,p); if (n.radius<=0) return r;
        return std::lerp(n.ride,r,soft(6,40,n.gap));
    }

    /// The shadow of the rings for whoever lights the planet or a moon: float ringShade(vec3 p, vec3 sun), metres from the
    /// centre, both in the body's axes. One texture in slot `tex`, the block in `slot`; bindShade() sets them.
    static std::string shadeGlsl(int slot, int tex) {
        const auto t="tex"+std::to_string(tex);
        return "uniform sampler2D "+t+";\nlayout(std140) uniform U"+std::to_string(slot)+" { vec4 uRingEdge; };\nfloat ringShade(vec3 p,vec3 s){ if(abs(s.y)<.002) return 1.; float t=-p.y/s.y; if(t<=0.) return 1.; float u=(length(p.xz+s.xz*t)/uRingEdge.w-uRingEdge.x)/(uRingEdge.y-uRingEdge.x); if(u<0.||u>1.) return 1.; float a=1.-(1.-texture("+t+",vec2(u,.5)).a)*uRingEdge.z; return pow(max(a,0.),1./max(abs(s.y),.08)); }\n";
    }
    bool bindShade(gfx::Device& dev, const Frame& f, int slot, int tex) {
        Ring* r=find(f); if (!r) return false;
        const float4 edge{float(r->set.inner),float(r->set.outer),float(r->set.gain),float(r->set.radius)};
        dev.setTexture(tex,r->map); dev.setUniforms(slot,&edge,sizeof(edge)); return true;
    }

    /// The block nearest to a place, no smaller than `least` (radius, m): the camera keeps its distance from it. Known once a
    /// frame has been prepared there; radius 0 when there is none around. gap: from the place to the surface, below zero inside.
    struct Nearest { Vec at; double radius=0, gap=1e9, ride=0; };       // ride: where its band flies, m from the axis
    Nearest closest(int body, Vec p, double least=0) const {
        Nearest n; const auto i=rings_.find(body); if (i==rings_.end() || i->second->chunks.empty()) return n;
        const Ring& g=*i->second; const Here h=here(g,p);
        for (const auto& [key,c]:g.chunks) near(g,h,c,least,n);
        if (n.radius>0) n.at=p+h.at.out(n.at);
        return n;
    }
    /// The block that a ray meets first, among those around the eye of the last frame: gap: how far along the ray its surface is. radius 0: none.
    Nearest hit(int body, Vec eye, Vec d, double most) const {
        Nearest n; n.gap=most; const auto i=rings_.find(body); if (i==rings_.end()) return n;
        const Ring& g=*i->second; const Here h=here(g,eye); const Vec l=h.at.in(d);
        for (const auto& [key,c]:g.chunks) {
            const Box box=boxOf(h,c); const Vec o=box.corner; if (box.gap()>n.gap) continue;
            { const Vec m=o+box.size*.5; const double wide=planet::length(box.size)*.5+kKinds[c.kind].radius*2+3, along=planet::dot(m,l); if (along<-wide || planet::dot(m,m)-along*along>wide*wide) continue; }
            for (const Stone& b:c.blocks) {
                double size; const Vec to=pushed(g,h,c,b,o+b.at+sway(c.kind,b,h.day),1,size); const double along=planet::dot(to,l), a=size*.95, q=a*a-planet::dot(to,to)+along*along; if (along<=0 || q<=0) continue;
                const double t=along-std::sqrt(q); if (t>0 && t<n.gap) n={eye+h.at.out(to),size,t,rideOf(c)};
            }
        }
        return n;
    }
    /// The edges in metres and the share of light that passes straight down at a place; false: this body has no rings here.
    struct Band { double inner=0, outer=0; bool blocks=false; };
    bool band(int body, Band& b) const { const auto i=rings_.find(body); if (i==rings_.end()) return false; const RingSet& s=i->second->set; b={s.inner*s.radius,s.outer*s.radius,s.blocks}; return true; }
    double through(int body, Vec p) const { const auto i=rings_.find(body); return i==rings_.end() ? 1 : held(*i->second,std::hypot(p.x,p.z)/i->second->set.radius,p); }
    /// The place in the plane nearest to `p` along the radius, no farther than `reach`, m, where there are blocks at all: rings are mostly gaps.
    bool dense(int body, Vec p, double reach, Vec& at) const {
        const auto i=rings_.find(body); if (i==rings_.end() || !i->second->set.blocks) return false;
        const Ring& g=*i->second; const RingSet& s=g.set; const double r=std::hypot(p.x,p.z); if (r<=0) return false; const Vec d{p.x/r,0,p.z/r};
        const int n=s.profileWidth*2; const double step=(s.outer-s.inner)/n*s.radius, in=s.inner*s.radius; const auto depth=[&](double q) { return depthOf(s,held(g,q/s.radius,d*q),0); };
        double most=0; for (int k=0;k<n;k+=2) most=std::max(most,double(depth(in+(k+.5)*step)));
        const double enough=std::min(.08,most*.3); if (most<=0) return false;
        if (depth(r)>=enough) { at=d*r; return true; }
        double best=std::min(reach,1e12); bool any=false;
        for (int k=0;k<n;++k) if (const double q=in+(k+.5)*step;std::fabs(q-r)<best && depth(q)>=enough) { best=std::fabs(q-r); at=d*q; any=true; }
        return any;
    }
    /// A block near a place in the rings that the camera can fly to, made for the asking: at, radius.
    Nearest pick(int body, Vec p, double least=.5) {
        Nearest n; const auto i=rings_.find(body); if (i==rings_.end() || !i->second->set.blocks) return n;
        const Ring& g=*i->second; const Here h=here(g,p); const bool sparse=g.set.rocks<1;         // a crowd has one near by, in dust the next may be a kilometre away
        for (int k=0;k<(sparse ? 4 : 3);++k) search(g,k,h,sparse ? 3000 : kKinds[k].cell*12,least,n);
        if (n.radius>0) n.at=p+h.at.out(n.at);
        return n;
    }
    /// How far the nearest thing of these rings is: the scene takes its unit from it, so that nothing near is cut off.
    bool roams(int body) const override { return has(body); }
    double nearest(int body, Vec eye, double) override {
        const auto i=rings_.find(body); if (i==rings_.end()) return 1e30;
        const RingSet& s=i->second->set; const double r=std::hypot(eye.x,eye.z), side=std::max({s.inner*s.radius-r,r-s.outer*s.radius,0.0}), over=std::max(std::fabs(eye.y)-(s.blocks ? 8 : 0),0.0);
        return std::max(std::hypot(side,over),s.blocks ? std::min(std::max(closest(body,eye).gap,.01),20.0) : 1.0);
    }
    bool has(int body) const { return rings_.count(body)>0; }
    int drawn() const { return drawnCount_; }
    int casting() const { return castCount_; }
    double gatherMs() const { return gatherMs_; }
    const std::string& error() const { return error_; }
    /// The shadows of the stones, 32 MB: only while stones are drawn one by one.
    void rest(gfx::Device& dev, int body) override {
        if (!rings_.count(body)) return;
        for (auto& m:map_) drop(dev,m);
        for (auto& [i,r]:rings_) for (auto& q:r->shade) q.there=false;
    }
    void shutdown(gfx::Device& dev) override {
        for (auto& [i,r]:rings_) drop(dev,r->map);
        rings_.clear(); far_.shutdown(dev); for (auto& m:map_) drop(dev,m);
        for (auto* l:{&bodies_,&casters_}) for (auto& t:l->maps) drop(dev,t);
        for (auto* p:{&body_,&cast_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; }
        for (auto* p:{&bodyShader_,&castShader_}) { if (p->valid()) dev.destroyShader(*p); *p={}; }
        for (auto* p:{&index_,&dirs_}) { if (p->valid()) dev.destroyBuffer(*p); *p={}; }
        ok_=false;
    }

private:
    static constexpr int kCount=6, kMarched=5, kLods=6;
    using Kind=RingKind;
    static constexpr Kind kKinds[kCount]={{1,5.0,1,.08,1,1},{3,1.95,2,.18,3,4},{7,.80,5,.48,7,22},{18,.31,13,1.25,9,110},{32,.175,24,2.4,8,250},{72,.077,52,5,8,600}};
    static constexpr double kMeshPixels[kCount]={8,8,8,10,14,18};  // radius of the largest block where meshes end

    struct Block {     // as kBlock
        float proj[16]; float lens[4]; float4 x, y, z; float clip[4];
        float4 sun, light, eye, slab, radial, band, giant, split, last, more;
        std::int32_t cellB[kMarched][4]; float4 cellF[kMarched]; std::int32_t wakeB[2][4]; float4 wakeF[2];
        float4 shadeX, shadeY, shadeZ, shadeOff[2], torch[4], matter, takes[2], halo, turn;
    };
    // A shadow map stays as drawn until the eye leaves its middle or the blocks have moved by a point of it.
    struct Shade { double r=0, y=0, turn=0, clock=0; bool there=false; };
    struct Stone { Vec at; double a, full; std::uint32_t id; };       // the middle of its cell from the corner of its chunk; full: as large as its number says, a: as it is now
    struct Drawn { float x, y, z, a; std::uint32_t id; float spin; };              // from the eye: outwards, up, along
    // Blocks of a part of one band: its strip, layer and the eighth of cells along; shares of the larger kinds there, how far around the clumps it was made.
    struct Chunk { int kind=0, strip=0, layer=0; std::int64_t band=0, along=0; std::vector<Stone> blocks; std::uint32_t used=0; double open=1, wake=0, most[3]={}, made=0; };
    struct Name { std::int32_t band, along, part; bool operator==(const Name&) const=default; struct Mix { std::size_t operator()(const Name& n) const { return hash(std::uint32_t(n.band),std::uint32_t(n.along),std::uint32_t(n.part),77); } }; };
    // The eye in the flying frame and among the bands of every kind.
    struct Here { RingFlow::Spot at; RingFlow::Row row[kCount]; double day=0; };
    struct Box { Vec corner, size; double gap() const { const auto o=[](double a, double l) { return std::max({a,-a-l,0.0}); }; return std::hypot(o(corner.x,size.x),o(corner.y,size.y),o(corner.z,size.z)); } };
    struct Ring {
        RingSet set; std::vector<std::uint8_t> profile; gfx::TextureHandle map; Block block{}; Shade shade[2]; Vec ray{}; bool near=false; RingFlow flow; Here here; double arcs=0;
        std::unordered_map<Name,Chunk,Name::Mix> chunks; std::uint32_t frame=0;
    };
    struct Range { std::uint32_t first=0, count=0; };
    // Blocks go to the GPU in a texture, two points each: the engine's GL backend has no streams that step per instance.
    struct Table { gfx::TextureHandle maps[3]; int rows[3]={}, at=0; gfx::TextureHandle now() const { return maps[at]; } };

    bool maps(gfx::Device& dev) {
        bool all=true;
        for (auto& m:map_) if (!m.valid()) { gfx::TextureDesc d; d.width=d.height=quality_.shadow; d.format=gfx::PixelFormat::Depth; d.renderTarget=true; d.compare=true; d.label="ring shadows"; m=dev.createTexture(d); all=all && m.valid(); }
        return all;
    }
    Ring* find(const Frame& f) { const auto i=rings_.find(f.body); return !ok_ || i==rings_.end() || f.pixels<1 ? nullptr : i->second.get(); }

    static std::uint32_t hash(std::uint32_t x, std::uint32_t y, std::uint32_t z, std::uint32_t s) {
        std::uint32_t h=s*0x9E3779B1u; h=(h^x)*0x85EBCA77u; h^=h>>15; h=(h^y)*0xC2B2AE3Du; h^=h>>13; h=(h^z)*0x27D4EB2Fu; h^=h>>16; return (h*0x165667B1u)^(h>>11);
    }
    static double r01(std::uint32_t h) { return double(h&0xffffffu)/16777215.0; }
    static double soft(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.0,1.0); return t*t*(3-2*t); }
    // Value of noised() of kNoise with the cell in whole numbers.
    static double noise(std::int64_t bx, std::int64_t by, double fx, double fy, std::uint32_t s) {
        const double f[3]={fx,fy,0}; double u[3]; for (int i=0;i<3;++i) u[i]=f[i]*f[i]*f[i]*(f[i]*(f[i]*6-15)+10);
        double v=0;
        for (int c=0;c<4;++c) {
            const int x=c&1, y=c>>1; const std::uint32_t h=hash(std::uint32_t(bx+x),std::uint32_t(by+y),0,s);
            const double z=double(h&0xffffu)/32767.5-1, a=double(h>>16)*9.58738e-5, r=std::sqrt(std::max(0.0,1-z*z));
            v+=(x ? u[0] : 1-u[0])*(y ? u[1] : 1-u[1])*(r*std::cos(a)*(fx-x)+r*std::sin(a)*(fy-y));
        }
        return v;
    }
    // Every kind has a lattice of its own place: walls of cells that fall together show as a straight cut through the field,
    // because no block stands across a wall.
    static double shiftX(int k) { constexpr double f[kCount]={.37,.83,.13,.59,.29,.67}; return f[k]*RingFlow::kBand; }
    static double shiftZ(int k) { constexpr double f[kCount]={.61,.21,.47,.89,.71,.33}; return f[k]; }
    static Here here(const Ring& g, Vec p) { Here h; h.at=g.flow.spot(p); for (int k=0;k<kCount;++k) h.row[k]=g.flow.row(h.at,shiftX(k)); h.day=g.flow.day(); return h; }
    static double rideOf(const Chunk& c) { return (double(c.band)+.5)*RingFlow::kBand+shiftX(c.kind); }
    /// Cells of a kind from the start of its lattice to the eye, along one band.
    static double cellsAlong(const Here& h, int k, std::int64_t band) { return h.row[k].along(band)*kKinds[k].many+shiftZ(k); }
    static Box boxOf(const Here& h, const Chunk& c) {
        const Kind& k=kKinds[c.kind]; const auto& w=h.row[c.kind];
        return {{double(c.band-w.band)*RingFlow::kBand-w.in+c.strip*k.wide*k.cell,c.layer*8*k.cell-k.half-h.at.y,(double(c.along*8)-cellsAlong(h,c.kind,c.band))*k.cell},{std::min(k.wide,k.many-c.strip*k.wide)*k.cell,std::min(8,k.high-c.layer*8)*k.cell,8*k.cell}};
    }
    static std::int64_t down(std::int64_t a, std::int64_t b) { return a>=0 ? a/b : -((b-1-a)/b); }
    // A block of a cell: size, then to and fro at an even speed; two that would meet turn back, as after a soft knock. As stoneOf() of kRing.
    static double sizeOf(int k, std::uint32_t id) { const double u=r01(id); return kKinds[k].radius*(.35+.65*u*u); }
    static double toAndFro(double x) { return std::fabs((x-std::floor(x))*4-2)-1; }
    static Vec sway(int k, const Stone& b, double day) { return sway(k,b.id,b.full,day); }
    static Vec sway(int k, std::uint32_t id, double full, double day) {
        const double room=std::max(kKinds[k].cell*.5-full*.87,0.0); const auto go=[&](int s, std::uint32_t m) { return room*toAndFro(double(id>>s&255u)/255+std::max(1.0,std::floor(kKinds[k].often*(.4+1.2*r01(id*m))+.5))*day); };
        return {go(0,0x85EBCA77u),go(8,0xC2B2AE3Du),go(16,0x27D4EB2Fu)};
    }
    // Its spin: a millimetre or two a second at the surface, as knocks leave it, so crumbs turn in minutes and houses in hours. As spinOf() of kRing.
    static double spinOf(std::uint32_t id, double full, double day) { const double n=(1+std::floor(20.6/full*(.4+1.2*r01(id*0x9E3779B1u))))*day; return 2*planet::kPi*(n-std::floor(n)); }
    static Vec onBall(std::uint32_t h) { const double z=double(h&0xffffu)/32767.5-1, w=double(h>>16)*9.58738e-5, r=std::sqrt(std::max(0.0,1-z*z)); return {r*std::cos(w),r*std::sin(w),z}; }
    static Vec turned(Vec v, Vec n, double a) { const double c=std::cos(a), s=std::sin(a); return v*c+planet::cross(n,v)*s+n*(planet::dot(n,v)*(1-c)); }
    static std::uint32_t axisOf(std::uint32_t id) { std::uint32_t h=id*0x165667B1u; return h^(h>>15); }
    // Where the clumps are, a block grows and wanes as they pass over it: none comes from nothing.
    static double grown(double u, double share, double wake) { return wake<=0 ? (u<share ? 1 : 0) : std::clamp((share-u)/(share*.12+1e-9),0.0,1.0); }
    static double wakes(const RingSet& s, double r) { double k=0; for (const auto& w:s.wakes) k=std::max(k,w.strength*soft(w.from-.004,w.from+.004,r)*(1-soft(w.to-.004,w.to+.004,r))); return k; }
    // Along and across the clumps, in their own lengths: two sizes. As uWakeB, uWakeF and wake() of kRing.
    static constexpr double kWake[2][2]={{60,340},{23,95}}, kPitch=21*planet::kPi/180, kAround=1.2e8;
    static void wakeAt(double x, double y, double out[2][2]) {       // m from the planet's radius outwards, m around at kAround in the flying frame
        for (int i=0;i<2;++i) { out[i][0]=(x*std::cos(kPitch)+y*std::sin(kPitch))/kWake[i][0]; out[i][1]=(-x*std::sin(kPitch)+y*std::cos(kPitch))/kWake[i][1]; }
    }
    static double clump(double x, double y) {
        double w[2][2], a=0; wakeAt(x,y,w);
        for (int i=0;i<2;++i) a+=(i ? .8 : 1.5)*noise(std::int64_t(std::floor(w[i][0])),std::int64_t(std::floor(w[i][1])),w[i][0]-std::floor(w[i][0]),w[i][1]-std::floor(w[i][1]),std::uint32_t(90+i));
        return a;
    }
    /// At a place given from the eye.
    static double clump(const RingSet& s, const Here& h, Vec p) { return clump(h.at.r+p.x-s.radius,(h.at.turn+p.z/h.at.r)*kAround); }
    // Transparency straight down at a distance from the centre, radii; the finer ringlets of ring() are too smooth to matter here.
    static double held(const Ring& r, double at, Vec p) {
        const double u=(at-r.set.inner)/(r.set.outer-r.set.inner)*r.set.profileWidth-.5; if (u<0 || u>=r.set.profileWidth-1) return 1;
        const int i=int(u), m=r.set.profileHeight; const auto row=[&](int j) { const std::size_t k=(std::size_t((j%m+m)%m)*r.set.profileWidth+i)*4; const double a=r.profile[k+3], b=r.profile[k+7]; return a+(b-a)*(u-i); };
        double open=row(0); if (m>1) { const double v=(.5+(std::atan2(-p.z,p.x)+r.arcs)/(2*planet::kPi))*m-.5, j=std::floor(v); open=std::lerp(row(int(j)),row(int(j)+1),v-j); }
        return 1-(1-open/255)*r.set.gain;
    }
    static constexpr double kArea=1.055;                // mean shadow of a block over the square of the largest radius
    static double share(const RingSet& s, int kind, double depth) {
        double rest=depth, part=0; for (int j=0;j<=kind;++j) { part=std::min(rest*s.takes[j],kKinds[j].most); rest-=part; }
        const Kind& k=kKinds[kind]; return std::min(part*k.cell*k.cell*k.cell/(kArea*k.radius*k.radius*2*k.half),.8);
    }
    static double depthOf(const RingSet& s, double held, double wake) {
        const double t=-std::log(std::clamp(std::pow(std::clamp(held,.003,.9999),std::exp(1.7*wake)),.003,.9999)), from=s.rocksFrom*s.drawn;
        return t*s.rocks/s.drawn*(from>0 ? soft(from*.5,from,t) : 1);
    }
    /// How far the surface of a block is from its middle in a direction, shares of its size: hull() and relief() of kShape.
    static double skin(std::uint32_t id, double a, Vec d) {
        double sum=1; for (std::uint32_t i=0;i<10;++i) { const std::uint32_t h=hash(i,id&0xffffu,id>>16,31); sum+=std::pow(std::max(planet::dot(d,onBall(h))/(.52+.40*r01(h*7919u)),0.0),18); }
        const Vec off{double(id&63u),double(id>>6&63u),double(id>>12&63u)}; double h=0, f=1.25, amp=.12;
        for (std::uint32_t j=0;j<9 && a/f>=.0022;++j) {
            const double x[3]={d.x*f+off.x,d.y*f+off.y,d.z*f+off.z}; double g[3], u[3], v=0; std::int64_t b[3]; for (int i=0;i<3;++i) { b[i]=std::int64_t(std::floor(x[i])); g[i]=x[i]-double(b[i]); u[i]=g[i]*g[i]*g[i]*(g[i]*(g[i]*6-15)+10); }
            for (int c=0;c<8;++c) { const int q[3]={c&1,c>>1&1,c>>2}; const Vec n=onBall(hash(std::uint32_t(b[0]+q[0]),std::uint32_t(b[1]+q[1]),std::uint32_t(b[2]+q[2]),3+j)); v+=(q[0] ? u[0] : 1-u[0])*(q[1] ? u[1] : 1-u[1])*(q[2] ? u[2] : 1-u[2])*(n.x*(g[0]-q[0])+n.y*(g[1]-q[1])+n.z*(g[2]-q[2])); }
            h+=v*amp; f*=2.13; amp*=j<2 ? .62 : .47;
        }
        return 1.10/std::pow(sum,1/18.)*(1+h);
    }
    /// The nearest block of a chunk to the eye of `h`: its place from there.
    static void near(const Ring& g, const Here& h, const Chunk& c, double least, Nearest& n) {
        const Box box=boxOf(h,c); constexpr double kPushed=3; if (c.blocks.empty() || box.gap()-kKinds[c.kind].radius-kPushed>n.gap) return;
        for (const Stone& b:c.blocks) if (b.a>=least) {
            Vec to=box.corner+b.at+sway(c.kind,b,h.day); if (planet::length(to)-b.a*1.25-(c.kind ? kPushed : 0)>=n.gap) continue;
            double size; to=pushed(g,h,c,b,to,1,size); const double far=planet::length(to); if (size<least || size<b.a*.1 || far-size*1.25>=n.gap) continue;
            const double gap=far<size*4 && far>0 ? far-size*skin(b.id,size,turned(to*(-1/far),onBall(axisOf(b.id)),-spinOf(b.id,b.full,h.day))) : far-size; if (gap<n.gap) n={to,size,gap,rideOf(c)};
        }
    }
    /// The same among all blocks of one kind, shell after shell of chunks, no farther than `far`. Nothing is kept.
    static void search(const Ring& r, int k, const Here& h, double far, double least, Nearest& n) {
        const Kind& kind=kKinds[k]; if (kind.radius<least) return; const double wide=kind.wide*kind.cell, side=kind.cell*8; const int most=int(far/wide)+1;
        const std::int64_t x=h.row[k].band*kind.strips+std::int64_t(h.row[k].in/wide);
        for (int q=0;q<=most && (q-1)*wide<n.gap;++q) for (int a=-q;a<=q;++a) {
            const std::int64_t band=down(x+a,kind.strips), z=std::int64_t(std::floor(cellsAlong(h,k,band)/8)); const int to=int(std::ceil(q*wide/side)), from=std::abs(a)==q || q==0 ? 0 : int(std::ceil((q-1)*wide/side))+1;
            for (int b=from;b<=to;++b) for (int s=0;s<(b ? 2 : 1);++s) for (int y=0;y<kind.layers;++y) { Chunk c; c.kind=k; c.band=band; c.strip=int(x+a-band*kind.strips); c.layer=y; c.along=z+(s ? -b : b); fill(r,h,c); near(r,h,c,least,n); }
        }
    }

    static double pixelOf(const Frame& f, const Lens& l) { return 2*l.wide[1]/std::max(f.height,1); }
    double meshEnd(int kind, double pixel) const { return kKinds[kind].radius/(kMeshPixels[kind]*std::max(pixel,quality_.finest)); }

    /// The part of the block that the camera's shift of the frame changes: antialiasing moves it between prepare() and opaque().
    static void look(Ring& r, const Frame& f) {
        Block& b=r.block; const Lens lens=Lens::of(f); const auto& h=r.here.at;
        const auto p=f.camera.proj(float(f.width)/float(f.height),false); for (int c=0;c<4;++c) for (int i=0;i<4;++i) b.proj[c*4+i]=p.at(i,c);
        std::copy(lens.wide,lens.wide+4,b.lens); std::copy(lens.clip,lens.clip+4,b.clip); b.x=pack(h.in(lens.x)); b.y=pack(h.in(lens.y)); b.z=pack(h.in(lens.z));
    }
    void block(Ring& r, const Frame& f) {
        Block& b=r.block; const RingSet& s=r.set; const Lens lens=Lens::of(f); r.here=here(r,f.eye); const Here& h=r.here; look(r,f);
        const Vec sun=h.at.in(planet::normalize(f.turn[0]*double(f.sun.x)+f.turn[1]*double(f.sun.y)+f.turn[2]*double(f.sun.z)));
        b.sun=pack(sun,1-s.flattening); b.light={f.sunColor.x,f.sunColor.y,f.sunColor.z,0}; f.torch.pack(b.torch,[&](aiverse::render::float3 v) { return h.at.in(f.toBodyAxis(v)); });
        const double R=s.radius, d=std::max(h.at.r,1.0), pixel=pixelOf(f,lens);
        b.eye=pack(Vec{h.at.r/R,h.at.y/R,0},R);
        const bool near=s.blocks && std::fabs(f.eye.y)<3e7 && d/R>s.inner-.05 && d/R<s.outer+.05;
        b.slab={float(f.eye.y),float(d/R),near ? 1.f : 0.f,float(wakes(s,d/R))};
        b.radial={1,0,float(std::cos(kPitch)),float(std::sin(kPitch))};
        b.band={float(s.inner),float(s.outer),float((s.outer-s.inner)/s.profileWidth),float(s.gain)};
        b.giant={s.shine.x*.10f,s.shine.y*.10f,s.shine.z*.10f,float(pixel)};
        const auto at=[](float4& v,int i) -> float& { return i==0 ? v.x : i==1 ? v.y : i==2 ? v.z : v.w; };
        for (int k=0;k<4;++k) at(b.split,k)=float(meshEnd(k,pixel));
        b.last={float(meshEnd(4,pixel)),float(meshEnd(5,pixel)),float(s.lift),0}; b.more={1.f/quality_.shadow,0,float(kShadow[0]),float(kShadow[1])};
        for (int k=0;k<kMarched;++k) {
            const Kind& kind=kKinds[k]; const auto& w=h.row[k]; const double y=(h.at.y+kind.half)/kind.cell, z=cellsAlong(h,k,w.band), v=w.v*kind.many; const auto whole=[](double x) { return std::bit_cast<std::int32_t>(std::uint32_t(std::int64_t(std::floor(std::clamp(x,-9e15,9e15))))); };
            b.cellB[k][0]=whole(double(w.band)*kind.many); b.cellB[k][1]=whole(y); b.cellB[k][2]=whole(z); b.cellB[k][3]=whole(v); b.cellF[k]={float(w.in/kind.cell),float(y-std::floor(y)),float(z-std::floor(z)),float(v-std::floor(v))};
        }
        { const double a=(r.arcs-std::atan2(h.at.s,h.at.c))/(2*planet::kPi); b.turn={float(h.row[0].w),float(h.day),float(a-std::floor(a)),s.profileHeight>1 ? 1.f : 0.f}; }
        b.matter={float(s.rocks/s.drawn),float(s.dustHalf),float(s.rocksFrom*s.drawn),s.waves ? 1.f : 0.f}; b.takes[0]={float(s.takes[0]),float(s.takes[1]),float(s.takes[2]),float(s.takes[3])}; b.takes[1]={float(s.takes[4]),float(s.takes[5]),float(s.halo.high),float(s.afar)}; b.halo={float(s.halo.from),float(s.halo.to),float(s.halo.depth),0};
        double w[2][2]; wakeAt(h.at.r-R,h.at.turn*kAround,w);
        for (int i=0;i<2;++i) { const double x=std::floor(w[i][0]), y=std::floor(w[i][1]); b.wakeB[i][0]=std::int32_t(x); b.wakeB[i][1]=std::int32_t(y); b.wakeB[i][2]=0; b.wakeF[i]={float(w[i][0]-x),float(w[i][1]-y),0,0}; }
        // From high over them a shadow may lag by a pixel or two: a block makes up to two millimetres a second, and the star turns about the flying axes
        // once an orbit. Both maps are drawn along one ray, kept until the star has left it by a little: maps and look-ups never disagree.
        const double blur=2*pixel*std::max(std::fabs(h.at.y)-8,0.0), lag=std::min(blur/.002,120.0);
        const bool turned=planet::length(sun-r.ray)>std::clamp(blur/10,2e-3,1e-2); if (turned) r.ray=sun;
        const Vec ray=r.ray, sx=planet::normalize(planet::cross(std::fabs(ray.y)>.9 ? Vec{1,0,0} : Vec{0,1,0},ray)), sy=planet::cross(ray,sx);
        b.shadeX=pack(sx); b.shadeY=pack(sy); b.shadeZ=pack(ray);
        for (int m=0;m<2;++m) {
            Shade& q=r.shade[m]; const auto off=[&] { return Vec{h.at.r-q.r,h.at.y-q.y,std::remainder(h.at.turn-q.turn,2*planet::kPi)*h.at.r}; };
            fresh_[m]=near && (!q.there || planet::length(off())>kSlack[m] || std::fabs(r.flow.clock()-q.clock)>std::max(kStale[m],lag) || turned);
            if (!near) q.there=false; else if (fresh_[m]) q={h.at.r,h.at.y,h.at.turn,r.flow.clock(),true};
            const Vec o=near ? off() : Vec{}; b.shadeOff[m]=pack({planet::dot(o,sx),planet::dot(o,sy),planet::dot(o,ray)});
        }
    }

    // Every kind is dealt out by itself, so a small block may drift into a large one: the large one shoves it aside, and what lies deep
    // in it wanes, else all of that would sit on its surface like warts. p: from the eye; size: of the block; much: 0..1.
    static Vec pushed(const Ring& g, const Here& h, const Chunk& c, const Stone& b, Vec p, double much, double& size) {
        size=b.a;
        for (int j=0;j<std::min(c.kind,3) && much>0;++j) {
            const Kind& k=kKinds[j]; const auto& w=h.row[j]; const double x=(p.x+w.in)/k.cell, y=(p.y+h.at.y+k.half)/k.cell; const auto bx=std::int64_t(std::floor(x-.5)), by=std::int64_t(std::floor(y-.5));
            for (int i=0;i<2;++i) {
                const std::int64_t n=down(bx+i,k.many); const double start=cellsAlong(h,j,w.band+n), z=start+p.z/k.cell; const auto bz=std::int64_t(std::floor(z-.5));
                for (int q=0;q<4;++q) {
                    const std::int64_t iy=by+(q&1), iz=bz+(q>>1); if (iy<0 || iy>=k.high) continue;
                    const std::uint32_t t=hash(std::uint32_t(w.band*k.many+bx+i),std::uint32_t(iy),std::uint32_t(iz),std::uint32_t(200+j)); const double u=r01(t); if (u>=c.most[j]) continue;
                    const std::uint32_t id=mixed(t); double a=sizeOf(j,id); const Vec cell{(double(bx+i)+.5)*k.cell-w.in,(double(iy)+.5)*k.cell-k.half-h.at.y,(double(iz)+.5-start)*k.cell}, to=p-(cell+sway(j,id,a,h.day)); double l=planet::length(to); if (l>=a+b.a*.85) continue;
                    if (c.wake>0) { a*=grown(u,share(g.set,j,depthOf(g.set,c.open,c.wake*clump(g.set,h,cell))),c.wake); if (l>=a+b.a*.85) continue; }
                    size*=1-much*(1-soft(.55,1.02,l/a)); p=p+(l>1e-6 ? to*(1/l) : Vec{0,1,0})*((a+b.a*.85-l)*much);
                }
            }
        }
        return p;
    }
    static std::uint32_t mixed(std::uint32_t h) { const std::uint32_t q=h*0x9E3779B1u; return q^(q>>15); }

    // Blocks of up to 8 cells a side, made once and kept while they are near; where there are clumps, made again as these pass over them.
    const Chunk& chunk(Ring& r, const Here& h, int kind, std::int64_t band, int strip, int layer, std::int64_t along) {
        const Name name{std::int32_t(band),std::int32_t(along),std::int32_t(kind*4096+layer*64+strip)};
        auto [i,fresh]=r.chunks.try_emplace(name); Chunk& c=i->second; c.used=r.frame;
        if (fresh) { c.kind=kind; c.band=band; c.strip=strip; c.layer=layer; c.along=along; }
        if (fresh || (c.wake>0 && std::fabs(around(h,c)-c.made)>1)) fill(r,h,c);
        return c;
    }
    static double around(const Here& h, const Chunk& c) { return std::remainder(h.at.turn+boxOf(h,c).corner.z/h.at.r,2*planet::kPi)*kAround; }
    static void fill(const Ring& r, const Here& h, Chunk& c) {
        const Kind& k=kKinds[c.kind]; const Box box=boxOf(h,c); const double at=h.at.r+box.corner.x+box.size.x*.5, d=at/r.set.radius; const Vec mid=h.at.out({at,0,box.corner.z+box.size.z*.5});
        c.blocks.clear(); c.open=held(r,d,mid); c.wake=wakes(r.set,d); c.made=around(h,c); if (c.open>.9995) return;
        const auto part=[&](int j, double wake) { return share(r.set,j,depthOf(r.set,c.open,wake)); };
        const double most=part(c.kind,c.wake*1.1); for (int j=0;j<std::min(c.kind,3);++j) c.most[j]=part(j,c.wake*1.1);
        const std::int64_t x0=c.band*k.many+c.strip*k.wide, z0=c.along*8; const int nx=std::min(k.wide,k.many-c.strip*k.wide), y1=std::min(c.layer*8+8,k.high);
        for (int z=0;z<8;++z) for (int x=0;x<nx;++x) {
            double here=-1;
            for (int y=c.layer*8;y<y1;++y) {
                const std::uint32_t q=hash(std::uint32_t(x0+x),std::uint32_t(y),std::uint32_t(z0+z),std::uint32_t(200+c.kind)); const double u=r01(q); if (u>=most) continue;
                const Vec cell{(x+.5)*k.cell,(y-c.layer*8+.5)*k.cell,(z+.5)*k.cell}; if (here<0) here=c.wake>0 ? part(c.kind,c.wake*clump(r.set,h,box.corner+cell)) : most;
                const std::uint32_t id=mixed(q); const double full=sizeOf(c.kind,id), a=full*grown(u,here,c.wake); if (a>full*.03) c.blocks.push_back({cell,a,full,id});
            }
        }
    }
    static constexpr double kStale[2]={2.5,10};         // seconds of the ring until the shadows are drawn anew, at least: the blocks have gone by a point of the map
    static constexpr double kShadow[2]={12,84}, kSlack[2]={1,6};        // half widths of the two shadow maps and how far the eye goes before a new one, m

    bool gather(Ring& r, const Frame& f) {
        const Here& h=r.here; Lens l=Lens::of(f); const double pixel=pixelOf(f,l), R=r.set.radius, d=h.at.r/R; const Vec lx=h.at.in(l.x), ly=h.at.in(l.y), lz=h.at.in(l.z);
        if (r.block.slab.z<1 || std::fabs(f.eye.y)>meshEnd(0,pixel)+8 || d<r.set.inner-.001 || d>r.set.outer+.001) { r.chunks.clear(); return false; }
        ++r.frame;
        // From within, nothing is seen past seven mean free paths of the thinnest place around.
        const double through=std::fabs(f.eye.y)<8 ? 7*16/depthOf(r.set,held(r,d,f.eye),-.6*r.block.slab.w) : 1e9;
        const Vec sx{r.block.shadeX.x,r.block.shadeX.y,r.block.shadeX.z}, sy{r.block.shadeY.x,r.block.shadeY.y,r.block.shadeY.z};
        const double wideL=l.wide[0]+std::fabs(l.wide[2]*l.wide[0]), tall=l.wide[1]+std::fabs(l.wide[3]*l.wide[1]), kx=std::sqrt(1+wideL*wideL), ky=std::sqrt(1+tall*tall);
        for (int k=0;k<kCount;++k) {
            const Kind& kind=kKinds[k]; const double end=std::min(meshEnd(k,pixel),through), cast=k<3 && fresh_[1] ? kShadow[1] : k<5 && fresh_[0] ? kShadow[0] : 0, reach=std::max(end,k<3 ? cast*1.5 : cast), side=kind.cell*8; const auto& w=h.row[k];
            const auto b0=std::int64_t(std::floor((w.in-reach)/RingFlow::kBand)), b1=std::int64_t(std::floor((w.in+reach)/RingFlow::kBand));
            for (std::int64_t b=b0;b<=b1;++b) {
                const double start=cellsAlong(h,k,w.band+b); const auto z0=std::int64_t(std::floor((start-reach/kind.cell)/8)), z1=std::int64_t(std::floor((start+reach/kind.cell)/8));
                for (int strip=0;strip<kind.strips;++strip) {
                    const double wide=std::min(kind.wide,kind.many-strip*kind.wide)*kind.cell, x=double(b)*RingFlow::kBand-w.in+(strip*kind.wide)*kind.cell; if (x>reach || x+wide<-reach) continue;
                    for (std::int64_t z=z0;z<=z1;++z) for (int y=0;y<kind.layers;++y) {
                        const double tallC=std::min(8,kind.high-y*8)*kind.cell; const Vec o{x,y*side-kind.half-h.at.y,(double(z*8)-start)*kind.cell}, c=o+Vec{wide*.5,tallC*.5,side*.5}; const double far=planet::length(c), about=std::sqrt(wide*wide+tallC*tallC+side*side)*.5+kind.radius*1.5+(k ? 1 : 0);
                        const double vx=planet::dot(c,lx), vy=planet::dot(c,ly), vz=-planet::dot(c,lz);
                        const bool seen=far<end+about && vz>-about && std::fabs(vx)-wideL*vz<about*kx && std::fabs(vy)-tall*vz<about*ky;
                        const double px=std::fabs(planet::dot(c,sx)), py=std::fabs(planet::dot(c,sy)); const bool casts=cast>0 && std::max(px,py)<cast+about && (k<3 || far<cast+about);
                        if (!seen && !casts) continue;
                        const Chunk& q=chunk(r,h,k,w.band+b,strip,y,z);
                        for (const Stone& s:q.blocks) {
                            Vec p=o+s.at+sway(k,s,h.day); double t=planet::length(p); double size=s.a; if (!casts && t>=end) continue;
                            if (k && t<end) { p=pushed(r,h,q,s,p,1-soft(.6,1,t/end),size); if (size<s.a*.1) continue; t=std::min(planet::length(p),end*.9999); }       // the march knows nothing of it
                            const Drawn b{float(p.x),float(p.y),float(p.z),float(size),s.id,float(spinOf(s.id,s.full,h.day))};
                            if (seen && t<end) { const double n=size/std::max(t-size,.02)/pixel; lists_[n>260 ? 0 : n>70 ? 1 : n>22 ? 2 : n>9 ? 3 : 4].push_back(b); }
                            if (!casts) continue;
                            const double u=std::max(std::fabs(planet::dot(p,sx)),std::fabs(planet::dot(p,sy)))-s.a;
                            if (fresh_[0] && u<kShadow[0]) casts_[std::size_t(s.a>.6 ? 2 : s.a>.2 ? 3 : s.a>.1 ? 4 : 5)].push_back(b);
                            if (fresh_[1] && k<3 && u<kShadow[1]) casts_[std::size_t(kLods+(s.a>1.2 ? 3 : s.a>.5 ? 4 : 5))].push_back(b);
                        }
                    }
                }
            }
        }
        for (auto i=r.chunks.begin();i!=r.chunks.end();) i=r.frame-i->second.used>90 ? r.chunks.erase(i) : std::next(i);
        return true;
    }

    // Balls of triangles, finer and finer; the shader makes a block of a direction.
    bool meshes(gfx::Device& dev) {
        std::vector<float> dirs; std::vector<std::uint32_t> index;
        const int subdiv[kLods]={5,4,3,2,1,0};
        for (int l=0;l<kLods;++l) {
            const double g=(1+std::sqrt(5.0))/2; std::vector<Vec> v; for (const Vec& p:{Vec{-1,g,0},{1,g,0},{-1,-g,0},{1,-g,0},{0,-1,g},{0,1,g},{0,-1,-g},{0,1,-g},{g,0,-1},{g,0,1},{-g,0,-1},{-g,0,1}}) v.push_back(planet::normalize(p));
            std::vector<std::uint32_t> t={0,11,5,0,5,1,0,1,7,0,7,10,0,10,11,1,5,9,5,11,4,11,10,2,10,7,6,7,1,8,3,9,4,3,4,2,3,2,6,3,6,8,3,8,9,4,9,5,2,4,11,6,2,10,8,6,7,9,8,1};
            for (int s=0;s<subdiv[l];++s) {
                std::map<std::pair<std::uint32_t,std::uint32_t>,std::uint32_t> mid; std::vector<std::uint32_t> n;
                const auto half=[&](std::uint32_t a,std::uint32_t b) { const auto [i,fresh]=mid.try_emplace({std::min(a,b),std::max(a,b)},std::uint32_t(v.size())); if (fresh) v.push_back(planet::normalize(v[a]+v[b])); return i->second; };
                for (std::size_t i=0;i<t.size();i+=3) { const auto a=t[i], b=t[i+1], c=t[i+2], d=half(a,b), e=half(b,c), f=half(c,a); n.insert(n.end(),{a,d,f,b,e,d,c,f,e,d,e,f}); }
                t=std::move(n);
            }
            ranges_[l]={std::uint32_t(index.size()),std::uint32_t(t.size())}; const auto first=std::uint32_t(dirs.size()/3);
            for (const auto i:t) index.push_back(first+i);
            for (const Vec& p:v) dirs.insert(dirs.end(),{float(p.x),float(p.y),float(p.z)});
        }
        gfx::BufferDesc b; b.type=gfx::BufferType::Index; b.size=index.size()*4; b.data=index.data(); b.label="ring block triangles"; index_=dev.createBuffer(b);
        b.type=gfx::BufferType::Vertex; b.size=dirs.size()*sizeof(float); b.data=dirs.data(); b.label="ring block directions"; dirs_=dev.createBuffer(b);
        return dirs_.valid() && index_.valid();
    }
    bool pipeline(gfx::Device& dev, gfx::PipelineHandle& p, gfx::ShaderHandle& s, const char* label, const std::string& vertex, const std::string& fragment, bool depth) {
        gfx::ShaderDesc d; d.glslVertex=vertex.c_str(); d.glslFragment=fragment.c_str(); d.textureSlots=depth ? 1 : 4; d.uniformSlots=1;     // slot 1 belongs to the engine's frame and has to stay as it is
        d.label=label; s=dev.createShader(d);
        if (!s.valid()) { error_=std::string(label)+": "+dev.lastError(); return false; }
        gfx::PipelineDesc q; q.shader=s; q.attrs[0]={0,gfx::VertexFormat::Float3,0}; q.attrCount=1; q.stride=12;
        q.indexType=gfx::IndexType::UInt32; q.cull=gfx::CullMode::None; q.depthOnly=depth; q.label=label; if (depth) { q.depthBiasConstant=1; q.depthBiasSlope=1.5f; }
        p=dev.createPipeline(q); if (!p.valid()) error_=std::string(label)+": "+dev.lastError();
        return p.valid();
    }
    template<std::size_t N> bool upload(gfx::Device& dev, const std::array<std::vector<Drawn>,N>& lists, std::array<Range,N>& ranges, Table& to) {
        std::size_t n=0; for (std::size_t i=0;i<N;++i) { ranges[i]={std::uint32_t(n),std::uint32_t(lists[i].size())}; n+=lists[i].size(); }
        if (!n) return true;
        const int rows=int((n+kWide-1)/kWide); table_.resize(std::size_t(rows)*kWide*8); float* v=table_.data();
        for (const auto& l:lists) for (const Drawn& s:l) { const float q[8]={s.x,s.y,s.z,s.a,float(s.id&0xffffu),float(s.id>>16),s.spin,0}; std::copy(q,q+8,v); v+=8; }
        to.at=(to.at+1)%3; auto& t=to.maps[to.at];
        if (to.rows[to.at]<rows) {
            drop(dev,t); gfx::TextureDesc d; d.width=kWide*2; d.height=to.rows[to.at]=std::max(16,rows*3/2); d.format=gfx::PixelFormat::RGBA32F; d.filter=gfx::Filter::Nearest; d.label="ring blocks";
            const std::vector<float> none(std::size_t(d.height)*kWide*8); d.data=none.data(); t=dev.createTexture(d);
        }
        if (!t.valid()) { ranges={}; return false; }
        dev.updateTexture(t,0,0,kWide*2,rows,table_.data(),kWide*2*16); return true;
    }
    template<std::size_t N> void draw(gfx::Device& dev, Block block, const std::array<Range,N>& ranges, int a, int b) {
        for (int i=a;i<b;++i) if (const auto& r=ranges[std::size_t(i)];r.count) { block.light.w=float(r.first); dev.setUniforms(0,&block,sizeof(block)); const auto& m=ranges_[std::size_t(i%kLods)]; dev.drawIndexed(m.count,m.first,0,r.count); }
    }

    static constexpr int kWide=256;             // blocks in a row of a table
    RingQuality quality_;
    bool ok_=false;
    int drawnCount_=0, castCount_=0;
    double gatherMs_=0;
    bool fresh_[2]={};
    std::string error_;
    std::map<int,std::unique_ptr<Ring>> rings_;
    std::array<std::vector<Drawn>,kLods> lists_;
    std::array<std::vector<Drawn>,kLods*2> casts_;
    std::array<Range,kLods> drawn_{}, ranges_{};
    std::array<Range,kLods*2> cast2_{};
    std::vector<float> table_;
    Table bodies_, casters_;
    gfx::TextureHandle map_[2];
    gfx::BufferHandle index_, dirs_;
    gfx::ShaderHandle bodyShader_, castShader_;
    gfx::PipelineHandle body_, cast_;
    Program far_;

    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 {
  mat4 uProj; vec4 uLens,uX,uY,uZ,uClip;
  vec4 uSun;       // towards the star; one minus the flattening of the planet
  vec4 uLight;     // and the first block of the table to draw
  vec4 uEye;       // in radii of the planet; the radius
  vec4 uSlab;      // eye over the plane, metres; its distance from the axis, radii; may there be blocks; strength of the clumps
  vec4 uRadial;    // 1, 0; cosine and sine of the clumps' slant
  vec4 uBand;      // inner and outer edge, one point of the profile, gain
  vec4 uGiant;     // light of the planet; angle of a pixel
  vec4 uSplit,uLast;   // how far the meshes of every kind reach; light of the sheet from afar
  vec4 uMore;      // point of the shadow maps, which one is being drawn, their half widths
  // The eye in the band of every kind: cells across from its wall, up, along; and how much farther along it is in every next band.
  ivec4 uCellB[5]; vec4 uCellF[5]; ivec4 uWakeB[2]; vec4 uWakeF[2];
  vec4 uShadeX,uShadeY,uShadeZ,uShadeOff[2];     // axes of the shadow maps; the eye in each of them
  vec4 aTorch,aTorchAt,aTorchTo,aTorchSpot;     // the searchlight, see Layer.h
  vec4 uMatter;    // blocks per unit of the drawn depth; half the height of the dust, m; drawn depth from which there are blocks; waves of the moons
  vec4 uTakes[2]; vec4 uHalo;    // shares of the six sizes, the last two: height of the cloud in radii; its edges and depth
  vec4 uTurn;      // how that grows from band to band; share of the day gone; how far the profile has turned; has it rows
};
)";
public:
    /// hash(), r01(), grad(), noised(): the noise on whole cells, for other layers too.
    static constexpr const char* kNoise=R"(
uint rowOf(int x,int y,uint s){ uint h=s*0x9E3779B1u; h=(h^uint(x))*0x85EBCA77u; h^=h>>15; h=(h^uint(y))*0xC2B2AE3Du; return h^h>>13; }   // the part of hash() that a run of cells along z shares
uint cellOf(uint h,int z){ h=(h^uint(z))*0x27D4EB2Fu; h^=h>>16; return h*0x165667B1u^h>>11; }
uint hash(ivec3 p,uint s){ return cellOf(rowOf(p.x,p.y,s),p.z); }
float r01(uint h){ return float(h&0xffffffu)/16777215.; }
vec3 grad(uint h){ float z=float(h&0xffffu)/32767.5-1., a=float(h>>16)*9.58738e-5, r=sqrt(max(0.,1.-z*z)); return vec3(r*cos(a),r*sin(a),z); }
vec4 noisedAt(ivec3 b,vec3 x,uint s){                      // gradient noise and its slope; the cell may be named in whole numbers
  ivec3 i=ivec3(floor(x)); vec3 f=x-vec3(i), u=f*f*f*(f*(f*6.-15.)+10.), du=30.*f*f*(f*(f-2.)+1.); i+=b;
  vec3 ga=grad(hash(i,s)),gb=grad(hash(i+ivec3(1,0,0),s)),gc=grad(hash(i+ivec3(0,1,0),s)),gd=grad(hash(i+ivec3(1,1,0),s)),ge=grad(hash(i+ivec3(0,0,1),s)),gf=grad(hash(i+ivec3(1,0,1),s)),gg=grad(hash(i+ivec3(0,1,1),s)),gh=grad(hash(i+ivec3(1,1,1),s));
  float va=dot(ga,f),vb=dot(gb,f-vec3(1,0,0)),vc=dot(gc,f-vec3(0,1,0)),vd=dot(gd,f-vec3(1,1,0)),ve=dot(ge,f-vec3(0,0,1)),vf=dot(gf,f-vec3(1,0,1)),vg=dot(gg,f-vec3(0,1,1)),vh=dot(gh,f-vec3(1,1,1));
  return vec4(va+u.x*(vb-va)+u.y*(vc-va)+u.z*(ve-va)+u.x*u.y*(va-vb-vc+vd)+u.y*u.z*(va-vc-ve+vg)+u.z*u.x*(va-vb-ve+vf)+(-va+vb+vc-vd+ve-vf-vg+vh)*u.x*u.y*u.z,
    ga+u.x*(gb-ga)+u.y*(gc-ga)+u.z*(ge-ga)+u.x*u.y*(ga-gb-gc+gd)+u.y*u.z*(ga-gc-ge+gg)+u.z*u.x*(ga-gb-ge+gf)+(-ga+gb+gc-gd+ge-gf-gg+gh)*u.x*u.y*u.z
    +du*(vec3(vb,vc,ve)-va+u.yzx*vec3(va-vb-vc+vd,va-vc-ve+vg,va-vb-ve+vf)+u.zxy*vec3(va-vb-ve+vf,va-vb-vc+vd,va-vc-ve+vg)+u.yzx*u.zxy*(-va+vb+vc-vd+ve-vf-vg+vh))); }
vec4 noised(vec3 x,uint s){ return noisedAt(ivec3(0),x,s); }
)";
private:
    // The ring as measured, how it is dealt out, and what lies between the blocks.
    static constexpr const char* kRing=R"(
uniform sampler2D tex1;
const vec4 KIND[6]=vec4[6](vec4(16.,5.0,8.,.08),vec4(5.3333333,1.95,5.3333333,.18),vec4(2.2857143,.80,5.7142857,.48),vec4(.88888889,.31,5.7777778,1.25),vec4(.5,.175,6.,2.4),vec4(.22222222,.077,5.7777778,5.));
const int MANY[5]=int[5](1,3,7,18,32); const float OFTEN[5]=float[5](1.,4.,22.,110.,250.);
float takes(int k){ return k<4?uTakes[0][k]:uTakes[1][k-4]; }
// Density waves that the moons raise at their resonances: where (radii), wavelength times distance from there (km2), strength.
// Places from the motions of the moons and Saturn's gravity, lengths for 400 kg/m2 (Tiscareno et al. 2007): computed, see docs/rings.md.
const vec3 WAVE[14]=vec3[14](vec3(1.597001,1377.,1.),vec3(2.050468,429.,.6),vec3(2.078517,756.,1.),vec3(2.088858,386.,.6),vec3(2.117434,349.,.6),vec3(2.139535,318.,.6),vec3(2.157139,292.,.55),vec3(2.168675,672.,1.),vec3(2.183418,251.,.5),vec3(2.193223,313.,.5),vec3(2.195161,941.,1.),vec3(2.207821,289.,.5),vec3(2.219951,268.,.5),vec3(2.227815,599.,1.));
vec3 lin(vec3 c){ return mix(c/12.92,pow((c+.055)/1.055,vec3(2.4)),step(.04045,c)); }
vec4 ring(vec3 p,float r,float w){                               // colour and how much light passes straight down, over a width w (radii)
  float u=(r-uBand.x)/(uBand.y-uBand.x); if(u<0.||u>1.) return vec4(0,0,0,1);
  vec4 c=textureLod(tex1,vec2(u,uTurn.w>0.?.5+uTurn.z+atan(-p.z,p.x)/6.2831853:.5),max(log2(w*1.2/uBand.z),0.)); c.rgb=lin(c.rgb); float t=c.a, keep=smoothstep(.004,.03,u)*smoothstep(1.,.985,u);
  float amp=smoothstep(0.,.15,1.-t)*smoothstep(0.,.25,t+.12), own=uMatter.y>0.?.3:1., l=uBand.z*3.; for(int k=0;k<9;k++){ float f=smoothstep(1.2*w,3.*w,l); if(f<=0.) break; float n=noised(vec3(r/l,3.3,7.7),uint(40+k)).x; t=clamp(t+n*f*amp*.24,0.,1.); c.rgb*=1.+n*f*.34*own; l*=.5; }
  if(uMatter.w>0.&&uEye.w*w<8e3) for(int k=0;k<14;k++){ float x=(r-WAVE[k].x)*uEye.w*1e-3; if(x<=0.||x>320.) continue; float len=WAVE[k].y/max(x,4.), f=smoothstep(2.*uEye.w*w*1e-3,5.*uEye.w*w*1e-3,len)*exp(-x*x/(1.6e4*(.5+WAVE[k].z)))*smoothstep(0.,14.,x)*WAVE[k].z, v=cos(3.14159*x*x/WAVE[k].y); v=v*.6+v*abs(v)*.4; t=clamp(t-v*f*.16*amp*2.,0.,1.); c.rgb*=1.+v*f*.30; }
  c.rgb*=mix(1.,mix(1.,.5,smoothstep(.62,.82,c.a)),smoothstep(.1,.3,c.r));      // C and Cassini's division: blocks about half as bright as in A and B
  return vec4(c.rgb,mix(1.,max(1.-(1.-t)*uBand.w,1e-4),keep)); }
float clump(vec2 q,float foot){                           // q: metres outwards and around from the eye
  float a=0.; if(uSlab.w<=0.) return 0.; q.y*=1.2e8/(uSlab.y*uEye.w); for(int k=0;k<2;k++){ vec2 l=k==0?vec2(60.,340.):vec2(23.,95.); float f=smoothstep(.75*l.x,.2*l.x,foot); if(f<=0.) break; vec2 s=vec2(q.x*uRadial.z+q.y*uRadial.w,-q.x*uRadial.w+q.y*uRadial.z)/l; a+=f*noisedAt(uWakeB[k].xyz,uWakeF[k].xyz+vec3(s,0.),uint(90+k)).x*(k==0?1.5:.8); } return a*uSlab.w; }
vec2 around(vec3 p){ return vec2(dot(p.xz,uRadial.xy),dot(p.xz,vec2(-uRadial.y,uRadial.x))); }
// Unevenness of the crowd that no single block shows any more: heaps of blocks as round grains close up, longer and longer streaks along the orbit farther out,
// from a foot to tens of kilometres. The cells are those of the clumps, split and joined by twos, so a heap keeps its place. Heaps have a lit side.
void split(int c,float x,int n,out int e,out float f){ if(n<0){ f=x*exp2(float(-n)); float g=floor(f); e=(c<<-n)+int(g); f-=g; } else { e=c>>n; f=(float(c-(e<<n))+x)*exp2(float(-n)); } }
float grain(vec3 p,float foot){
  vec2 q=around(p); q.y*=1.2e8/(uSlab.y*uEye.w); vec2 x=uWakeF[0].xy+vec2(q.x*uRadial.z+q.y*uRadial.w,-q.x*uRadial.w+q.y*uRadial.z)/vec2(60.,340.), b=floor(x), tilt=vec2(0.); x-=b; ivec2 c=ivec2(b)+uWakeB[0].xy; float a=0.; int n0=clamp(int(floor(log2(max(foot,.01)/24.))),-9,10);
  for(int j=0;j<6;j++){ int n=n0+j; float l=60.*exp2(float(n)), w=smoothstep(3.*foot,10.*foot,l); if(w<=0.) continue; ivec2 e; vec2 f; split(c.x,x.x,n,e.x,f.x); split(c.y,x.y,n-(n<-2?2:n<0?1:0),e.y,f.y); vec4 v=noisedAt(ivec3(e,0),vec3(f,0.),uint(80+n)); float k=w*clamp(9./sqrt(l),.24,.95)*smoothstep(9e4,2e4,l); a+=v.x*k; tilt+=v.yz*k*smoothstep(200.,30.,l); }
  vec2 s=vec2(dot(uSun.xz,uRadial.xy),dot(uSun.xz,vec2(-uRadial.y,uRadial.x))); s=vec2(s.x*uRadial.z+s.y*uRadial.w,-s.x*uRadial.w+s.y*uRadial.z);
  return clamp((1.+a*.85)*(1.-.34*dot(tilt,s)),.18,1.9); }
// Single blocks too far or too many to be walked to: round, lit from the side, a few pixels large, with holes between. They lie at the depth where the look
// ends, on shells round the eye that double in size, at rest among the blocks, so they stay whole for a look along the plane too. None is larger than the largest
// block (cells of eight metres). Farther out only grit of a pixel or two is left, each grain for a heap of blocks: larger ones looked like balls strewn over a sheet.
float open=1.;                                             // how full the crowd is there: a hole lets the light behind it through
float pebbles(vec3 d,float t){
  float n=log2(max(t,1.)), b=floor(n), w=smoothstep(.4,.6,n-b), full=0., lit=0.; int size=int(floor(log2(uGiant.w*5.))); float grit=smoothstep(1.2e3,4.5e3,t);
  for(int i=0;i<2;i++){ float part=i==0?1.-w:w; if(part<.01) continue; float c0=mix(.15,.80,grit), l0=mix(.4,.86,grit);
    for(int j=0;j<3;j++){ int s=int(b)+i, l=s+size+j; uint seed=uint(120+l); if(l>3){ l=s+size; if(j>1) break; seed=uint(120+l+40*j); } vec3 x=uCellF[0].xyz+d*exp2(float(s))/16.+vec3(.37,.61,.83)*float(j), q=floor(x), f; ivec3 c=ivec3(q)+uCellB[0].xyz, e; x-=q; split(c.x,x.x,l-4,e.x,f.x); split(c.y,x.y,l-4,e.y,f.y); split(c.z,x.z,l-4,e.z,f.z);
      uint h=hash(e,seed); float r=(.2+.27*r01(h))*(l>3?.62:1.); vec3 o=f-mix(vec3(r),vec3(1.-r),vec3(r01(h*0x85EBCA77u),r01(h*0xC2B2AE3Du),r01(h*0x27D4EB2Fu))); vec3 y=o*(1.+.4*vec3(r01(h*0x9E3779B9u),r01(h*0x7F4A7C15u),r01(h*0x94D049BBu))); float g=dot(y,y)/(r*r); if(g>=1.||r01(h*7919u)>.9) continue; vec3 v=normalize(y-d*r*sqrt(1.-g)), m=v; float cut=0.;
      for(int p=0;p<5;p++){ vec3 n=grad(hash(ivec3(p),h)); float a=dot(v,n)*(1.05+.35*r01(h*uint(p*2+3))); if(a>cut){ cut=a; m=n; } }      // broken ice has faces: the nearest of some planes lends the ball its light and cuts its edge
      float k=smoothstep(1.,.7,g*max(cut,.8)*max(cut,.8)); if(k<=0.) continue; v=normalize(v+m*2.2); c0=mix(c0,1.,k); l0=mix(l0,(.38+mix(1.45,1.9,grit)*max(dot(v,uSun.xyz),0.))*(.8+.4*r01(h*0x165667B1u)),k); }
    full+=part*c0; lit+=part*l0; }
  open=full; return lit; }
// What the crowd looks like where no block is drawn: t: way to the plane, deep: where the look ends in the crowd.
float crowd(vec3 d,float t,float deep,float foot){ float steep=smoothstep(.05,.3,abs(d.y))*smoothstep(200.,900.,t), a=1.; if(steep>0.&&foot<6e3) a=mix(1.,grain(d*t,foot),steep*smoothstep(6e3,2e3,foot)); float w=smoothstep(6e4,8e3,deep); a=mix(a,1.,.8*w*(1.-smoothstep(1.2e3,4.5e3,deep))); if(w>0.){ a*=mix(1.,pebbles(d,deep),w); open=mix(1.,open,w); } return a; }
// Light let through where the crowd is that full.
float gaps(float T){ return pow(max(T,1e-4),.35+.65*open); }
float depthOf(float held,float c,float foot){ float t=-log(clamp(pow(clamp(held,.003,.9999),exp(1.7*c-.5*uSlab.w*smoothstep(12.,45.,foot))),.003,.9999)); return t*uMatter.x*(uMatter.z>0.?smoothstep(uMatter.z*.5,uMatter.z,t):1.); }
float partOf(int k,float tau){ float rest=tau, part=0.; for(int j=0;j<=k;j++){ part=min(rest*takes(j),KIND[j].w); rest-=part; } return part; }
float share(int k,float tau){ vec4 K=KIND[k]; return min(partOf(k,tau)*K.x*K.x*K.x/(1.055*K.y*K.y*2.*K.z),.8); }
float reach(int k){ return k<5?KIND[k].y/uGiant.w*1.1:uLast.y; }       // a block of this kind is a pixel wide there, or its meshes end
float drawn(int k,float t){ float e=reach(k); return clamp((e-t)/(e*(k<5?.5:.3)),0.,1.); }    // share of the kind drawn as blocks at a distance
// Opacity met between a and b along d by what is not drawn as blocks; every kind in its own slab, the eye at height y.
float haze(float tau,float y,vec3 d,float a,float b){ float sum=0., rest=tau, inv=1./(abs(d.y)<1e-5?(d.y<0.?-1e-5:1e-5):d.y); for(int k=0;k<6;k++){ vec4 K=KIND[k]; float part=min(rest*takes(k),K.w), e=reach(k), s=e*(k<5?.5:.3), z0=(-K.z-y)*inv, z1=(K.z-y)*inv, p=clamp(min(z0,z1),a,b), q=clamp(max(z0,z1),a,b), x0=clamp(p,e-s,e), x1=clamp(q,e-s,e); rest-=part; sum+=part/(2.*K.z)*((x1-x0)*((x0+x1)*.5-e+s)/s+max(q-max(p,e),0.)); } return sum; }
// The lattice of a kind in motion. lane(): the cell of the eye along a band n bands farther out and the place in it. A block of a cell: size, way to its middle.
int lane(int k,int n,out float f){ float m=float(n); f=uCellF[k].z+m*(uCellF[k].w+m*uTurn.x*float(MANY[k])); float b=floor(f); f-=b; return uCellB[k].z+n*uCellB[k].w+int(b); }
int bandOf(int x,int m){ return x>=0?x/m:-((m-1-x)/m); }
vec3 stoneOf(int k,uint id,out float a){ float u=r01(id); a=KIND[k].y*(.35+.65*u*u); vec3 n=max(floor(OFTEN[k]*(.4+1.2*vec3(r01(id*0x85EBCA77u),r01(id*0xC2B2AE3Du),r01(id*0x27D4EB2Fu)))+.5),1.), x=vec3(id&255u,id>>8&255u,id>>16&255u)/255.+n*uTurn.y; return (abs(fract(x)*4.-2.)-1.)*max(KIND[k].x*.5-a*.87,0.); }
float grown(float u,float s){ return uSlab.w<=0.?(u<s?1.:0.):clamp((s-u)/(s*.12+1e-9),0.,1.); }
vec3 turned(vec3 v,uint id,float a){ uint h=id*0x165667B1u; h^=h>>15; vec3 n=grad(h); float c=cos(a), s=sin(a); return v*c+cross(n,v)*s+n*(dot(n,v)*(1.-c)); }
float spinOf(uint id,float a){ return 6.2831853*fract((1.+floor(20.6/a*(.4+1.2*r01(id*0x9E3779B1u))))*uTurn.y); }
float planetShade(vec3 p,float w){ vec3 e=vec3(p.x,p.y/uSun.w,p.z), s=vec3(uSun.x,uSun.y/uSun.w,uSun.z); float b=dot(e,s)/dot(s,s); vec3 m=e-s*b; w=max(w*2.,.0012); return b<0.?smoothstep(-w,w,length(m)-1.):1.; }
// Light of the sheet per unit of opacity: bright on the side of the star, what seeps through on the other.
// Looked at straight along the light every block hides its own shadow: a bright spot a degree wide around the shadow of the eye.
float sheetLight(float T,float same,float ph){ return mix(.42*pow(T,.6),(.52+.2*ph*ph)*(1.+.38*exp(-(1.-ph)*4e3)),same); }
// Dust throws light on, not back: rings of it blaze with the star behind them.
float dustLight(vec3 d){ float f=max(dot(d,uSun.xyz),0.), b=max(-dot(d,uSun.xyz),0.); f*=f; f*=f; f*=f; return .34+.18*b*b+1.2*f+3.2*f*f*f*f; }
)";
    // A block: a ball cut by planes, as things break, with ever finer relief. d: direction, finest: metres.
    static constexpr const char* kShape=R"(
vec4 hull(vec3 d,uint id){                                // slope and size of a rounded polyhedron along d
  float s=1.; vec3 g=d; for(int i=0;i<10;i++){ uint h=hash(ivec3(i,int(id&0xffffu),int(id>>16)),31u); vec3 n=grad(h); float k=1./(.52+.40*r01(h*7919u)), x=max(dot(d,n)*k,0.), y=x*x; y*=y; y*=y; y*=y*x*x; s+=y; g+=n*(k*y/max(x,1e-4)); }      // x^18: faces and edges, not a potato
  float G=pow(s,1./18.); return vec4(normalize(g),1.10/G); }
vec4 relief(vec3 d,uint id,float a,float finest,out vec3 slope){ // displacement, its slope, and hollows for the colour
  slope=vec3(0.); float h=0., f=1.25, amp=.12, low=0., mid=0.; vec3 off=vec3(id&63u,id>>6&63u,id>>12&63u);
  for(int j=0;j<12;j++){ float l=a/f, w=smoothstep(finest*1.5,finest*4.,l); if(w<=0.||l<.0022) break; vec4 n=noised(d*f+off,uint(3+j)); float r=j<3?1.:1.-.45*abs(n.x)*2.; h+=n.x*amp*w; slope+=n.yzw*(amp*f*w*r); if(j<3) low+=n.x*amp; else mid+=n.x*amp*w; f*=2.13; amp*=j<2?.62:.47; }
  return vec4(h,low,mid,0.); }
)";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec3 aDir; uniform highp sampler2D tex0;
out vec3 vDir,vAt; flat out uint vId; flat out float vA; flat out float vSpin;
void main(){ int n=int(uLight.w)+gl_InstanceID; ivec2 i=ivec2(n%256*2,n/256); vec4 aAt=texelFetch(tex0,i,0), k=texelFetch(tex0,i+ivec2(1,0),0); uint id=uint(k.x)|uint(k.y)<<16; vec3 d=aDir, s;
  float A=aAt.w, foot=max(length(aAt.xyz)-A,.02)*uGiant.w; float r=hull(d,id).w*(1.+relief(d,id,A,max(foot*1.5,A*.03),s).x);
  vec3 p=aAt.xyz+turned(d,id,k.z)*r*A; vDir=d; vAt=p; vId=id; vA=A; vSpin=k.z; vec3 v=vec3(dot(p,uX.xyz),dot(p,uY.xyz),dot(p,uZ.xyz))/uClip.w; gl_Position=uProj*vec4(place(v),1.); }
)";
    static constexpr const char* kCast=R"(
layout(location=0) in vec3 aDir; uniform highp sampler2D tex0;
void main(){ int n=int(uLight.w)+gl_InstanceID; ivec2 i=ivec2(n%256*2,n/256); vec4 aAt=texelFetch(tex0,i,0), k=texelFetch(tex0,i+ivec2(1,0),0); uint id=uint(k.x)|uint(k.y)<<16; vec3 d=aDir, s;
  vec3 p=aAt.xyz+turned(d,id,k.z)*(hull(d,id).w*(1.+relief(d,id,aAt.w,max(aAt.w*.02,.01),s).x)*aAt.w); float w=uMore.y>.5?uMore.w:uMore.z;
  gl_Position=vec4(dot(p,uShadeX.xyz)/w,dot(p,uShadeY.xyz)/w,clamp(-dot(p,uShadeZ.xyz)/220.,-1.,1.),1.); }
)";
    // Ice in the crowd: the star, what the neighbours pass on, the planet. The mean over a crowd is that of the sheet.
    static constexpr const char* kLight=R"(
vec3 iceLight(vec3 ice,vec3 N,vec3 d,float y,float tau,float cover,float cave){
  float up=uSun.y>0.?1.:-1., deep=clamp((6.-y*up)/12.,0.,1.), nl=max(dot(N,uSun.xyz),0.), back=max(dot(-d,uSun.xyz),0.); back*=back; back*=back;
  float fill=exp(-tau*deep*.35); return ice*(nl*cover*1.7*(1.+.35*back*back)+(.09*fill+.015+(.13+.30*(1.-exp(-tau*.5)))*(.5+.5*N.y*up)*fill)*cave); }
vec3 iceOf(vec3 c,uint id){ return mix(c*.95,vec3(dot(c,vec3(.33)))*1.02,r01(id*31u)*.25)*(.66+.48*r01(id*7919u)); }
)";
    static constexpr const char* kFragment=R"(
in vec3 vDir,vAt; flat in uint vId; flat in float vA; flat in float vSpin; layout(location=0) out vec4 o;
uniform highp sampler2DShadow tex2,tex3;
vec3 inShade(vec3 p,int m){ return vec3(dot(p,uShadeX.xyz),dot(p,uShadeY.xyz),dot(p,uShadeZ.xyz))+uShadeOff[m].xyz; }
float lit(vec3 p,vec3 N,out float seen){
  float turn=fract(52.98*fract(dot(gl_FragCoord.xy,vec2(.0671,.00584))))*6.283; vec2 k=vec2(cos(turn),sin(turn)); mat2 R=mat2(k.x,k.y,-k.y,k.x); const vec2 P[6]=vec2[6](vec2(.1,.2),vec2(-.6,.35),vec2(.5,-.55),vec2(.75,.5),vec2(-.35,-.7),vec2(-.1,.9));
  float w0=uMore.z, w1=uMore.w, s=0.; vec3 c0=inShade(p+N*w0*uMore.x*3.,0), c1=inShade(p+N*w1*uMore.x*3.,1);
  float a=1.-smoothstep(w0*.85,w0*.97,max(abs(c0.x),abs(c0.y))), b=1.-smoothstep(w1*.85,w1*.97,max(abs(c1.x),abs(c1.y))), deep=1.-smoothstep(170.,210.,abs(c1.z)); a*=deep; b*=deep;      // the maps hold 220 m along the light: farther on all would be dark
  if(a>0.){ float l=0.; for(int i=0;i<6;i++) l+=texture(tex2,vec3(c0.xy/w0*.5+.5+R*P[i]*uMore.x*1.6,.5-(c0.z+.024)/440.)); s+=a*l/6.; }
  if(b>0.&&a<1.){ float l=0.; for(int i=0;i<6;i++) l+=texture(tex3,vec3(c1.xy/w1*.5+.5+R*P[i]*uMore.x*1.3,.5-(c1.z+.1)/440.)); s+=(1.-a)*b*l/6.; }
  seen=max(a,b); return s+1.-seen; }
uint crystal(vec3 x,uint s,out float gap){                 // the nearest of the crystals around a place and how far the seam with the next one is
  vec3 b=floor(x-.5); float f1=9., f2=9.; uint id=0u; for(int i=0;i<8;i++){ vec3 c=b+vec3(i&1,i>>1&1,i>>2&1); uint h=hash(ivec3(c),s); vec3 o=c+.5+(vec3(h&255u,h>>8&255u,h>>16&255u)/255.-.5)*.8-x; float l=dot(o,o); if(l<f1){ f2=f1; f1=l; id=h; } else f2=min(f2,l); }
  gap=sqrt(f2)-sqrt(f1); return id*0x9E3779B1u; }
void main(){
  vec3 d=normalize(vDir), look=normalize(vAt), e=turned(look,vId,-vSpin), slope; float t=length(vAt), foot=t*uGiant.w; vec4 h=hull(d,vId), q=relief(d,vId,vA,foot,slope);
  vec3 N=normalize(h.xyz-(slope-h.xyz*dot(slope,h.xyz))); if(dot(N,e)>.0) N=normalize(N-e*dot(N,e)*1.02);
  float r=uSlab.y+around(vAt).x/uEye.w; vec4 g=ring(uEye.xyz+vAt/uEye.w,r,uBand.z*.02); float tau=depthOf(g.a,clump(around(vAt),0.),0.), y=uSlab.x+vAt.y, up=uSun.y>0.?1.:-1.;
  float seen, cover=lit(vAt,turned(h.xyz,vId,vSpin),seen), deep=clamp((6.-y*up)/12.,0.,1.), fine=(partOf(3,tau)+partOf(4,tau))*smoothstep(uMore.z*.8,uMore.z,t)+partOf(5,tau);
  cover*=exp(-mix(tau,fine,seen)*deep/max(abs(uSun.y),.12)*.55);
  float cave=clamp(1.+q.y*1.3+q.z*3.2,.45,1.25); vec3 ice=iceOf(g.rgb,vId);
  float dust=noised(d*3.1+vec3(vId&31u),9u).x+.6*noised(d*11.+vec3(vId&15u),8u).x; ice*=mix(vec3(1.),vec3(.80,.72,.62),smoothstep(.12,.55,dust-q.z*4.)*.55); ice=mix(ice,vec3(dot(ice,vec3(.3,.5,.2)))*1.14,smoothstep(.0,.5,-dust+q.z*5.)*.5);
  // Frost, seen from arm's length: crystals of a few millimetres and finer ones on them, each with its own faces.
  float shiny=clamp(g.r*5.,0.,1.);                         // coal has no spangles
  float near=1.-smoothstep(.0006,.0025,foot); if(near>0.){ vec3 x=d*vA/.0045; vec4 n=noised(x*.6,21u); N=normalize(N+(n.yzw-N*dot(n.yzw,N))*.3*near); ice*=1.+n.x*.25*near; vec3 H=normalize(turned(uSun.xyz,vId,-vSpin)-e), M=N;
    for(int j=0;j<3;j++){ float size=j==0?.0036:j==1?.0012:.0004, w=1.-smoothstep(size*.12,size*.45,foot); if(w<=0.) break; float gap; uint k=crystal(d*vA/size+vec3(vId&63u),uint(77+j),gap);
      vec3 g=grad(k); N=normalize(N+(g-M*dot(g,M))*(j==0?.42:.34)*w); ice*=1.+((r01(k*31u)-.5)*.22+.06-.27*(1.-smoothstep(0.,.32,gap)))*w; ice+=pow(max(dot(normalize(M+g*.8),H),0.),200.)*cover*w*1.8*shiny; } }
  N=turned(N,vId,vSpin); e=look;
  float dark=planetShade(uEye.xyz+vAt/uEye.w,0.)*.985+.015; vec3 L=iceLight(ice,N,e,y,tau,cover,cave); L+=ice*uGiant.rgb*max(dot(N,normalize(-(uEye.xyz+vAt/uEye.w)))*.6+.4,0.);
  // What hangs between the eye and the block.
  float T=exp(-haze(tau,uSlab.x,e,0.,t)); float same=abs(uSlab.x)<8.?.6:step(0.,uSlab.x*uSun.y), ph=max(dot(e,-uSun.xyz),0.);
  L=L*T+g.rgb*sheetLight(g.a,same,ph)*(1.-T); o=vec4(rtsEncodeScene(L*dark*uLight.rgb+ice*torchLight(vAt,N)*cave*T),1.); }
)";
    // The sheet, and blocks of a few pixels in it.
    static constexpr const char* kFar=R"(
// Measured transparency at a place, coarse as held() of Rings: a block is there or not by its own radius, not by where the ray meets the plane.
float heldAt(vec3 q){ vec3 p=uEye.xyz+q/uEye.w; float u=(uSlab.y+around(q).x/uEye.w-uBand.x)/(uBand.y-uBand.x); return u<0.||u>1.?1.:1.-(1.-textureLod(tex1,vec2(u,uTurn.w>0.?.5+uTurn.z+atan(-p.z,p.x)/6.2831853:.5),0.).a)*uBand.w; }
vec4 held01;                                               // the same at both ends of the way through the crowd, and where these are
bool strike(int k,vec3 d,float t0,float t1,out float tHit,out vec3 N,out uint id,out float gone){      // walks the cells of one kind; gone: metres left out
  int most=t0<25.&&min(held01.x,held01.y)<.6?64:48; vec4 K=KIND[k]; float c=K.x, a=K.y; gone=0.; vec3 F=vec3(uCellF[k].xy,0.), s=sign(d+1e-20), di=c/max(abs(d),1e-6), f=F+d*t0/c; ivec3 i=ivec3(floor(f)); int m=MANY[k], n=bandOf(i.x,m), in_=i.x-n*m, z=lane(k,n,F.z); f.z+=F.z; i.z=int(floor(f.z)); f-=vec3(i); vec3 tn=mix(f,1.-f,step(0.,d))*di; uint row=0u; bool fresh=true; float t=0., L=t1-t0, p=share(k,depthOf(min(held01.x,held01.y),uSlab.w*1.1,0.)); int ny=int(2.*K.z/c+.5);
  for(int j=0;j<most;j++){ int yy=i.y+uCellB[k].y; if(yy>=0&&yy<ny){ if(fresh){ row=rowOf(i.x+uCellB[k].x,yy,uint(200+k)); fresh=false; } uint h=cellOf(row,i.z+z); float u=r01(h); if(u<p){ uint q=h*0x9E3779B1u; q^=q>>15; float A; vec3 cell=(vec3(i)+.5-F)*c, to=cell+stoneOf(k,q,A); float D=length(to);
      if(D>=(k<4?uSplit[k]:uLast.x)){ float w=drawn(k,D); vec3 x=to-d*dot(to,d); float R=A*.86, g=R*R-dot(x,x); if(g>0.&&r01(h*7919u)<w){ if(uSlab.w>0.||abs(held01.x-held01.y)>.004){ R*=grown(u,share(k,depthOf(mix(held01.x,held01.y,clamp((D-held01.z)/held01.w,0.,1.)),clump(around(cell),0.),0.))); g=R*R-dot(x,x); } if(g>0.){ tHit=dot(to,d)-sqrt(g); if(tHit>0.){ id=q; float turn=spinOf(q,A); N=turned(hull(turned(normalize(d*tHit-to),q,-turn),q).xyz,q,turn); return true; } } } } } }
    t=min(tn.x,min(tn.y,tn.z)); if(t>L) return false; if(t==tn.x){ fresh=true; tn.x+=di.x; i.x+=int(s.x); in_+=int(s.x); if(in_<0||in_>=m){ n+=int(s.x); in_-=int(s.x)*m; z=lane(k,n,F.z); f.z=F.z+d.z*(t0+t)/c; i.z=int(floor(f.z)); f.z-=float(i.z); tn.z=t+(d.z>=0.?1.-f.z:f.z)*di.z; } } else if(t==tn.y){ fresh=true; tn.y+=di.y; i.y+=int(s.y); } else { tn.z+=di.z; i.z+=int(s.z); } }
  gone=max(L-t,0.); return false; }
float shaded(int k,vec3 p,float tau){                      // does a block of this kind stand between a place and the star
  vec4 K=KIND[k]; float c=K.x; vec3 d=uSun.xyz, F=vec3(uCellF[k].xy,0.), s=sign(d+1e-20), di=c/max(abs(d),1e-6), f=F+p/c; ivec3 i=ivec3(floor(f)); int m=MANY[k], n=bandOf(i.x,m), in_=i.x-n*m, z=lane(k,n,F.z); f.z+=F.z; i.z=int(floor(f.z)); f-=vec3(i); vec3 tn=mix(f,1.-f,step(0.,d))*di; float q0=share(k,tau), high=(uCellF[k].y+float(uCellB[k].y))*c+p.y; int ny=int(2.*K.z/c+.5); float gone=0.;
  for(int j=0;j<12;j++){ int yy=i.y+uCellB[k].y; if(yy<0||yy>=ny) return 1.; uint h=hash(ivec3(i.x+uCellB[k].x,yy,i.z+z),uint(200+k)); if(r01(h)<q0){ uint q=h*0x9E3779B1u; q^=q>>15; float A; vec3 to=(vec3(i)+.5-F)*c+stoneOf(k,q,A)-p, x=to-d*dot(to,d); if(dot(x,x)<A*A*.55&&dot(to,d)>0.&&dot(to,to)>A*A*1.1) return 0.; }
    gone=min(tn.x,min(tn.y,tn.z)); if(gone==tn.x){ tn.x+=di.x; i.x+=int(s.x); in_+=int(s.x); if(in_<0||in_>=m){ n+=int(s.x); in_-=int(s.x)*m; z=lane(k,n,F.z); f.z=F.z+(p.z+d.z*gone)/c; i.z=int(floor(f.z)); f.z-=float(i.z); tn.z=gone+(d.z>=0.?1.-f.z:f.z)*di.z; } } else if(gone==tn.y){ tn.y+=di.y; i.y+=int(s.y); } else { tn.z+=di.z; i.z+=int(s.z); } }
  float left=(d.y>0.?2.*K.z-high:high)/max(abs(d.y),1e-3)-gone; return exp(-partOf(k,tau)*max(left,0.)/(2.*K.z)); }
void main(){
  vec3 d=lensRay(vUv); float along=lensAlong(d), R=uEye.w, pix=uGiant.w, y=uSlab.x, tr=abs(d.y)<1e-9?-1.:-y/d.y; bool inside=uSlab.z>0.&&abs(y)<8.; if(tr<=0.&&!inside) discard;
  float ph=max(dot(d,-uSun.xyz),0.), sl=max(abs(d.y),.012); vec3 c=vec3(0.), beam=vec3(0.); float T=1., tz=max(tr,0.);
  // Where the planet stands in the way.
  float solid=1e30; { vec3 e=vec3(uEye.x,uEye.y/uSun.w,uEye.z), v=vec3(d.x,d.y/uSun.w,d.z); float A=dot(v,v), B=dot(e,v), q=B*B-A*(dot(e,e)-1.); if(q>0.&&B<0.) solid=(-B-sqrt(q))/A*R; }
  bool near=uSlab.z>0.&&(inside||tr*pix<5.6), dusty=uMatter.y>0.;
  if(dusty&&!near) T=1.; else if(!near){ vec3 p=uEye.xyz+d*(tr/R); float r=length(p.xz), w=min(tr/R*pix*mix(1.,1./sl,abs(dot(normalize(p.xz),normalize(d.xz+1e-9)))),.02); vec4 g=ring(p,r,w); float foot=tr*pix/max(sqrt(sl),.1); if(uSlab.z>0.) g.rgb*=crowd(d,tr,tr,foot); if(uSlab.z>0.&&foot<45.) g.a=mix(exp(-depthOf(g.a,clump(around(d*tr),foot),foot)),g.a,smoothstep(26.,45.,foot)); float same=step(0.,-d.y*uSun.y); T=gaps(pow(max(g.a,1e-4),min(1./sl,12.))); c=g.rgb*(1.-T)*sheetLight(g.a,same,ph)*(planetShade(p,w)*.985+.015)*mix(1.,uLast.z,smoothstep(1e6,2e7,tr)); if(aTorch.x>0.) beam=g.rgb*(1.-T)*torchLight(d*tr,vec3(0.,-sign(d.y),0.))*.7; }
  else { float inv=1./(abs(d.y)<1e-5?(d.y<0.?-1e-5:1e-5):d.y), ta=(-8.-y)*inv, tb=(8.-y)*inv, t0=max(min(ta,tb),0.), t1=min(max(ta,tb),4e4); if(t1<=t0) discard;
    float tm=clamp(tr>0.?tr:t0,t0,min(t1,t0+3e3)), foot=pix*tm/max(sqrt(abs(d.y)),.1); vec3 q=d*tm; float r=uSlab.y+around(q).x/R; vec4 g=ring(uEye.xyz+q/R,r,max(foot/R,1e-9)); float tau=depthOf(g.a,clump(around(q),foot),foot), best=t1, late=0.; vec3 sheet=g.rgb; bool hit=false; vec3 N=vec3(0.); uint id=0u; int kind=0; held01=vec4(heldAt(d*t0),heldAt(d*t1),t0,max(t1-t0,1e-3));
    for(int k=0;k<5;k++){ vec4 K=KIND[k]; float s0=k<4?uSplit[k]:uLast.x; vec2 z=vec2(-K.z-y,K.z-y)*inv; float a0=max(max(min(z.x,z.y),0.),s0-K.y), a1=min(min(max(z.x,z.y),best),reach(k)); if(a1<=a0) continue; float th, gone; vec3 n; uint i2; if(strike(k,d,a0,a1,th,n,i2,gone)&&th<best){ best=th; hit=true; N=n; id=i2; kind=k; } late+=partOf(k,tau)*gone/(2.*K.z)*drawn(k,a1); }
    tz=hit?best:t1; float same=inside?.6:step(0.,y*uSun.y); T=exp(-haze(tau,y,d,t0,tz)-late); if(T<.95){ float a=crowd(d,tm,clamp(min(tz,max(t0,30.)+60./max(tau,.02)),t0,tz),foot), k=smoothstep(.95,.88,T); sheet*=mix(1.,a,k); T=mix(T,gaps(T),k); } vec3 p=uEye.xyz+d*(tm/R); float dark=planetShade(p,0.)*.985+.015; c=sheet*sheetLight(g.a,same,ph)*(1.-T);
    if(hit){ float yy=y+d.y*best, up=uSun.y>0.?1.:-1., deep=clamp((6.-yy*up)/12.,0.,1.), near2=0., cover=1.; vec3 at=d*best+N*.01; for(int k=max(kind-1,0);k<=min(kind+1,4);k++){ near2+=partOf(k,tau); if(cover>0.) cover*=shaded(k,at,tau); } cover*=exp(-max(tau-near2,0.)*deep/max(abs(uSun.y),.12)*.55); vec3 ice=iceOf(g.rgb,id), b=iceLight(ice,N,d,yy,tau,cover,1.)+ice*uGiant.rgb*max(dot(N,normalize(-p))*.6+.4,0.); c+=T*b; beam=ice*torchLight(d*best,N)*T; T=0.; }
    c*=dark; if(aTorch.x>0.) beam+=g.rgb*aTorch.rgb*torchBeam(d*tm)*.35*(1.-(hit?1.:T)); }
  if(dusty){                                               // the dust before what was found, or behind an empty place
    float H=uMatter.y, inv=1./(abs(d.y)<1e-6?(d.y<0.?-1e-6:1e-6):d.y), a=(-H-y)*inv, b=(H-y)*inv, lo=max(min(a,b),0.), hi=min(max(a,b),min(solid,T<=0.?tz:1e30)), len=min(hi-lo,24.*H), thin=mix(.10,uTakes[1].w,smoothstep(1e5,8e6,max(abs(y),abs(tr)))); vec3 add=vec3(0.); float D=1., lit=dustLight(d);
    if(len>0.){ float tm=clamp(tr>0.?tr:lo,lo,lo+len); vec3 p=uEye.xyz+d*(tm/R); float r=length(p.xz), w=min(tm/R*pix/max(sl,.05),.02); vec4 g=ring(p,r,max(w,1e-7)); float up=mix(1.,uLast.z,smoothstep(1e6,2e7,tm)); D=exp(-min(-log(max(g.a,1e-4))*len/(2.*H)*thin,3.)); add=g.rgb*(1.-D)*lit*up*(planetShade(p,w)*.985+.015); if(T>.9995) tz=lo>0.?tm:max(tm,2e3); if(aTorch.x>0.) beam+=g.rgb*(1.-D)*aTorch.rgb*torchBeam(d*tm)*.35; }
    if(uHalo.z>0.){                                        // the thick cloud: a short walk through it
      float B=dot(uEye.xyz,d), Q=B*B-dot(uEye.xyz,uEye.xyz)+uHalo.y*uHalo.y; if(Q>0.){ float s=sqrt(Q), t0=max(-B-s,0.), t1=min(-B+s,solid/R), mid=clamp(-uEye.y/(abs(d.y)<1e-5?1e-5:d.y),t0,t1), od=0., day=0.; if(t1>t0){
        for(int i=0;i<20;i++){ bool on=i>=10; float a=(float(on?i-10:9-i)+.5)*.1, l=on?t1-mid:mid-t0, dt=l*a*.2; vec3 p=uEye.xyz+d*(mid+(on?a*a:-a*a)*l); float r=length(p.xz), k=smoothstep(uHalo.x-.04,uHalo.x+.10,r)*smoothstep(uHalo.y,uHalo.y-.05,r), h=uTakes[1].z*mix(1.,.35,smoothstep(uHalo.x,uHalo.y,r)), q=k*exp(-abs(p.y)/h)/(2.*h)*dt*uHalo.z*thin; od+=q; day+=q*planetShade(p,.02); }
        if(od>1e-4){ float U=exp(-od); if(T>.9995&&D>.9995) tz=max(t0*R,2e3); add=add*U+vec3(.30,.24,.18)*(1.-U)*lit*(day/od)*mix(1.,uLast.z,smoothstep(1e6,2e7,length(uEye.xyz)*R-R)); D*=U; } } } }
    c=c*D+add; T*=D; }
  if(T>.9995) discard; gl_FragDepth=lensDepth(tz,along); o=vec4(rtsEncodeScene(c*uLight.rgb+beam),1.-T); }
)";
};

} // namespace genesis::world
