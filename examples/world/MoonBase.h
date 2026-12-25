#pragma once
// A layer of the world viewer: the base of an invented people on a moon of its own planet. src/Lunar.h says why there, what stands and since when; MoonBaseForm.h how it looks;
// planet/MoonGround.h levels the ground under it. Here it is drawn: walls that rise out of the ground while they are built, covered ways between them, those who leap from
// one to the other, hoops and striders, dust that falls as stones do, light on the ground, and from afar one point of light. Everything that moves is a function of the seconds.
#include "../planet/MoonGround.h"
#include "Air.h"
#include "Layer.h"
#include "Suit.h"
#include "Shade.h"
#include "Volume.h"
#include "engine/render/Shaders.h"
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include "Matter.h"
#include <vector>

namespace genesis::world {

struct MoonBaseSpec {
    aiverse::genesis::lunar::Base base; aiverse::genesis::lunar::Manner manner=aiverse::genesis::lunar::Manner::Cast; double year=0;       // manner: how the people builds; year: of its history
    unsigned people=1; float soil[3]{.12f,.11f,.10f}; Vec planet{1,0,0}; float shine[3]{0,0,0}; double wide=0, starHalf=.00465, flux=1; lunar::Wearer wearer;       // seed of the people's colours; way to its planet in the axes of the moon; light of the planet on the ground, share of the star's; angular radius of the planet and of the star, rad; light of the star beside that on the Earth; whom their suits are cut on
};

class MoonBase final : public Layer {
public:
    using Height=std::function<double(int body, Vec direction)>; using Kind=aiverse::genesis::nation::Kind; using Manner=aiverse::genesis::lunar::Manner; using V=camp::V;
    static constexpr double kNearby=30000, kFine=260, kHand=900; static constexpr int kDots=240, kPools=24, kMatter=8, kPieces=lunar::Tailor::Pieces+2;      // metres: anything stands to be drawn; forms with everything; those who move
    MoonBase(std::function<void()> sun, std::function<const Air*(int)> air, Height height, bool paged=false) : sun_(std::move(sun)), air_(std::move(air)), height_(std::move(height)), paged_(paged) {}
    const char* name() const override { return "moonbase"; }
    const std::string& error() const { return error_; }
    int body() const { return body_; }
    bool roams(int body) const override { return body==body_; }

    void set(int body, double radius, MoonBaseSpec s) {
        body_=body; radius_=radius; spec_=std::move(s); taste_=rocket::Taste::of(spec_.people); hue_=lunar::hue(spec_.manner,taste_,spec_.soil); const auto d=spec_.base.site.dir; up_=planet::normalize({d.x,d.y,d.z}); east_=planet::normalize(planet::cross({0,1,0},up_)); north_=planet::cross(up_,east_); stale_=true; plan();
    }
    /// Another year of the same base.
    void year(double y) { if (y==spec_.year) return; spec_.year=y; plan(); }
    const aiverse::genesis::nation::Town& town() const { return town_; }
    /// A place of the base: metres to the east, to the north, over the ground there.
    Vec place(double x, double z, double high) const { const Vec d=planet::normalize(up_*radius_+east_*x+north_*z); return d*(radius_+ground(x,z)+high); }
    Vec east() const { return east_; } Vec north() const { return north_; } Vec up() const { return up_; }
    /// Where somebody or something that moves is at a time: kind 0 on foot, 1 a hoop, 2 a strider; metres to the east and to the north. False: there is none such.
    bool moving(int kind, int n, double t, double& x, double& z) const { for (const auto& w:walkers_) if (w.kind==kind && n--==0) { const double whole=w.length*2, s=std::fmod(t*w.pace+w.from*whole,whole); const auto a=planet::MoonGround::along(w.way,s>w.length ? 1-(s-w.length)/w.length : s/w.length); x=a[0]; z=a[1]; return true; } return false; }
    double brightness() const { return magnitude_; }
    /// Lamps lie on the ground of this body and the banks at the walls take its colour: its depth and its sheet are needed.
    bool lights(int body) const { return body==body_ && shown_ && (off_<2500 || (!pools_.empty() && night_>0)); }
    /// People walk there, or its mirror greets the one who looks: the picture goes on.
    bool stirs(int body, double seconds) const { return seconds-greeted_<1 || (body==body_ && shown_ && off_<kHand*4 && town_.population>0); }
    /// Somebody goes about so near that a picture mixed with the ones before it would show the ground through them.
    bool walks(int body) const { return body==body_ && shown_ && off_<kHand && town_.population>0; }
    const Matter& matter() const { return matter_; }
    bool sheet(gfx::Device& dev, const std::string& name, const std::uint8_t* form, const std::uint8_t* look) { const int i=Matter::sheet(name); if (i<0) return false; matter_.lay(dev,i,form,look); return true; }

    bool init(gfx::Device& dev) override {
        if (!made_) { if (!matter_.init(dev)) return broken(dev,"moonbase, matter"); made_=true; } const bool many=paged_ || Suns::many>0; air_at_=many ? 4 : 1; const std::string apart=Suns::many ? "#define SUNS_APART\n" : "", v=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+apart+airGlsl(air_at_)+kBlock+kVertex, f=std::string(AIVERSE_GLSL_FRAME)+apart+airGlsl(air_at_)+kBlock+(many ? pagedShadowGlsl()+sunsShade("cAt.w") : std::string(kShadowGlsl))+Matter::glsl(kMatter)+"uniform highp sampler2D tex"+std::to_string(kMatter+2)+";\nuniform highp sampler2D tex"+std::to_string(kMatter+3)+";\n#define SHEET tex"+std::to_string(kMatter+2)+"\n#define DEEP tex"+std::to_string(kMatter+3)+"\n"+kNoise+footing::glsl()+kFragment, c=std::string(kBlock)+kCast;
        gfx::ShaderDesc d; d.uniformSlots=many ? kSunUniforms : 3; d.textureSlots=many ? kSunTextures : kMatter+4; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.label="moonbase"; shader_=dev.createShader(d); if (!shader_.valid()) return broken(dev,"moonbase");
        d.uniformSlots=1; d.textureSlots=0; d.glslVertex=c.c_str(); d.glslFragment="in float v_z; layout(std140) uniform U0 { vec4 cRight, cAhead, cUp, cAt, cSoil, cHow, cShine, cHome, cWall; mat4 cClip; vec4 cLens; }; void main() { if(v_z>cHow.w) discard; }\n"; d.label="moonbase, shadow"; cast_=dev.createShader(d); if (!cast_.valid()) return broken(dev,"moonbase, shadow");
        gfx::PipelineDesc p; p.shader=shader_; p.stride=sizeof(hamlet::Point); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="moonbase"; p.attrCount=5; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4,12}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,16}; p.attrs[3]={3,gfx::VertexFormat::Float2,20}; p.attrs[4]={4,gfx::VertexFormat::UByte4N,28}; pipe_=dev.createPipeline(p);
        p.blend=gfx::BlendMode::Premultiplied; p.depthWrite=false; p.label="moonbase, soil"; soilPipe_=dev.createPipeline(p); p.blend=gfx::BlendMode::Opaque; p.depthWrite=true;
        p.shader=cast_; p.attrCount=1; p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; p.label="moonbase, shadow"; castPipe_=dev.createPipeline(p); if (!pipe_.valid() || !soilPipe_.valid() || !castPipe_.valid()) return broken(dev,"moonbase");
        const std::string q=std::string(kPlaceGlsl)+kDotVertex; gfx::ShaderDesc e; e.glslVertex=q.c_str(); e.glslFragment=kDotFragment; e.uniformSlots=1; e.label="moonbase, points"; dot_=dev.createShader(e); if (!dot_.valid()) return broken(dev,"moonbase, points"); gfx::PipelineDesc o; o.shader=dot_; o.indexType=gfx::IndexType::None; o.cull=gfx::CullMode::None; o.blend=gfx::BlendMode::Premultiplied; o.depthWrite=false; o.label="moonbase, points"; dotPipe_=dev.createPipeline(o);
        if (!dotPipe_.valid() || !pool_.init(dev,"moonbase, light",{std::string(kPlaceGlsl)+kLensBlock+kLensGlsl+kPool,2,2,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true})) return broken(dev,"moonbase, light"); return true;
    }
    bool suns(gfx::Device& dev) override { dev.waitIdle(); drop(dev); return init(dev); }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || town_.plots.empty()) return; off_=planet::length(f.eye-up_*radius_); shown_=off_<kNearby; items_.clear(); dots_.clear(); pools_.clear();
        const Vec sun=planet::normalize(f.toBodyAxis(f.sun)); night_=std::clamp(1-(planet::dot(sun,up_)+.02)/.10,0.,1.);
        if (!shown_) { far(f); return; }
        if (stale_ || std::fabs(f.seconds-settled_)>(waits_ ? .4 : 2)) { settled_=f.seconds; settle(); } if (stale_) { ways(dev); stale_=false; }
        stand(dev,f); if (off_<kHand*4 && town_.population>0) move(dev,f);
    }
    void casts(const Frame& f, Casts& out) override {
        if (f.body!=body_ || !shown_ || off_>9000) return; if (moved_) { log_.again(1); moved_=false; } const double r=std::max(town_.radius,60.)+60; if (log_.tell(1,f.eye,300)) out.changed.push_back({up_*(radius_+level_[0]),r}); for (const auto& i:items_) if (i.moves && !i.part) out.moving.push_back({i.at,4}); log_.sweep();
    }
    void shadow(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || !shown_) return; dev.setPipeline(castPipe_); for (const auto& i:items_) { if (!(i.moves ? f.column.moves() : f.column.still())) continue; const double r=i.form->size*i.wide; const Vec c=mid(i); if (planet::length(c-f.eye)>9000+r || r<f.column.texel || !f.column.meets(c-f.eye,r)) continue; put(dev,f,i,f.sunClip,0,i.form->casts); }
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || !shown_) return; const Air* a=air_(f.body); if (!a || !a->sheets) return; const double pixel=2*std::tan(f.camera.fovY*.5)/f.height; bool any=false; std::vector<std::pair<double,const Item*>> soil;
        for (const auto& i:items_) { const double r=i.form->size*i.wide, d=std::max(planet::length(mid(i)-f.eye)-r,.1); if (2*r/d<pixel || f.needed(mid(i),r)<1) continue; if (!any) { any=true; dev.setPipeline(pipe_); sun_(); a->bind(dev,air_at_); matter_.bind(dev,kMatter); if (f.groundSheet.valid()) dev.setTexture(kMatter+2,f.groundSheet); if (f.groundDepth.valid()) dev.setTexture(kMatter+3,f.groundDepth); } put(dev,f,i,{},0,i.form->solid); if (i.form->solid<i.form->count) soil.push_back({d,&i}); }
        // The soil at the walls lies over the ground that is drawn already and lets it through where it thins out: the farthest first.
        if (soil.empty()) return; std::sort(soil.begin(),soil.end(),[](const auto& a, const auto& b) { return a.first>b.first; }); dev.setPipeline(soilPipe_); for (const auto& [d,i]:soil) put(dev,f,*i,{},i->form->solid,i->form->count);
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return; if (shown_ && !pools_.empty() && f.groundDepth.valid()) light(dev,f); if (!dots_.empty()) points(dev,f);
    }
    double nearest(int body, Vec eye, double) override { double best=1e300; if (body==body_ && shown_) for (const auto& i:items_) if (!i.part) best=std::min(best,std::max(planet::length(mid(i)-eye)-i.form->size*i.wide,1.)); return best; }
    void rest(gfx::Device& dev, int body) override { if (body==body_) release(dev); }
    void shutdown(gfx::Device& dev) override { release(dev); drop(dev); matter_.shutdown(dev); made_=false; }
    std::size_t triangles() const { std::size_t n=0; for (const auto& i:items_) n+=i.form->count/3; return n; }

private:
    struct Made { gfx::BufferHandle points, index; std::uint32_t count=0, casts=0, solid=0; V mid; double size=0, top=0; };
    struct Item { const Made* form=nullptr; Vec at, x, y, z; double wide=1; float seed=0, lamp=1, cut=1e6f; bool moves=false, part=false; };
    struct Block { float right[4], ahead[4], up[4], at[4], soil[4], how[4], shine[4], home[4], wall[4], clip[16], lens[4]; };
    struct Pool { Vec at; double high, power; V colour; };
    struct Walker { planet::MoonGround::Way way; double length, from, pace; unsigned seed; int kind; };

    bool broken(gfx::Device& dev, const char* what) { error_=std::string(what)+": "+std::string(dev.lastError())+pool_.error(); return false; }
    Vec mid(const Item& i) const { const auto& m=i.form->mid; return i.at+i.x*m.x+i.y*m.y+i.z*m.z; }
    double ground(double x, double z) const { const double h=height_(body_,planet::normalize(up_*radius_+east_*x+north_*z)); return std::isfinite(h) ? h : std::isfinite(level_[0]) ? level_[0] : 0; }

    void plan() {
        town_=aiverse::genesis::lunar::town(spec_.base,spec_.year); magnitude_=aiverse::genesis::lunar::magnitude(aiverse::genesis::lunar::lamps(town_),spec_.base.moon.far); feet_.assign(town_.plots.size(),NAN); stale_=true; moved_=true; smelts_=false; for (const auto& p:town_.plots) smelts_|=p.kind==Kind::Refinery && p.progress>=1; walkers_.clear(); if (town_.population<=0) return;
        // Who goes where: people between the dwellings and to what they tend, hoops and striders on the long ways.
        std::vector<planet::MoonGround::Way> roads; for (const auto& w:spec_.base.ways) if (w.built<=spec_.year && !w.tunnel) roads.push_back({w.a.x,w.a.z,w.b.x,w.b.z}); const auto d=[&](std::size_t i, unsigned k) { return hamlet::dice(unsigned(spec_.base.seed)+unsigned(i)*31,k); }; const auto g=aiverse::genesis::lunar::gait(spec_.base.moon.gravity); const double ride=aiverse::genesis::lunar::roverSpeed(spec_.base.moon.gravity)*1.6;
        const int hoops=std::min(int(roads.size()),1+town_.population/60), striders=std::min(int(roads.size())/2,town_.population/40); for (int i=0;i<hoops+striders && !roads.empty();++i) { const auto& w=roads[std::size_t(i)%roads.size()]; const double l=std::hypot(w.bx-w.ax,w.bz-w.az); if (l>40) walkers_.push_back({w,l,d(std::size_t(i),1),i<hoops ? ride : ride*.45,unsigned(i),i<hoops ? 1 : 2}); }
        std::vector<std::array<double,2>> doors; for (const auto& p:town_.plots) if (p.progress>=1 && p.kind!=Kind::LandingPad && p.kind!=Kind::OreMine) { const double r=reach(p.kind)+1.8, a=p.heading; doors.push_back({p.x+r*std::sin(a),p.z+r*std::cos(a)}); } const int most=std::min(town_.population/3+2,30); for (int i=0;i<most && doors.size()>1;++i) { const auto a=std::size_t(d(std::size_t(i),5)*doors.size())%doors.size(); std::size_t b=(a+1)%doors.size(); double best=1e18; for (std::size_t k=0;k<doors.size();++k) if (k!=a) { const double q=std::hypot(doors[k][0]-doors[a][0],doors[k][1]-doors[a][1])*(.6+d(std::size_t(i),unsigned(20+k))); if (q<best && q>4) { best=q; b=k; } } const planet::MoonGround::Way w{doors[a][0],doors[a][1],doors[b][0],doors[b][1]}; walkers_.push_back({w,std::max(std::hypot(w.bx-w.ax,w.bz-w.az),4.),d(std::size_t(i),6),g.speed*(.75+.3*d(std::size_t(i),7)),unsigned(i),0}); }
    }
    static double reach(Kind k) { switch (k) { case Kind::Dome: return 18; case Kind::Refinery: return 14; case Kind::IceMine: return 8; case Kind::Lander: return 5; case Kind::SolarField: return 11; default: return 6.5; } }
    /// Heights of the ground under everything: they change while finer ground comes in.
    /// Things stand once the ground under them is here; until all do it is asked for often, by the clock and not by pictures: a slow computer makes few.
    void settle() { level_[0]=height_(body_,up_); waits_=!std::isfinite(level_[0]); for (std::size_t i=0;i<town_.plots.size();++i) { const auto& p=town_.plots[i]; const double h=height_(body_,planet::normalize(up_*radius_+east_*p.x+north_*p.z)); waits_|=!std::isfinite(h); if (std::isfinite(h) && !(std::fabs(h-feet_[i])<.03)) { feet_[i]=h; moved_=true; if (std::isfinite(feet_[i])) stale_=true; } } }

    Made load(gfx::Device& dev, hamlet::Mesh& m, lunar::Laid laid={}) {
        Made o; const auto p=m.packed(); if (p.empty()) return o; gfx::BufferDesc b; b.type=gfx::BufferType::Vertex; b.size=p.size()*sizeof(hamlet::Point); b.data=p.data(); b.label="moonbase"; o.points=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=m.index.size()*4; b.data=m.index.data(); o.index=dev.createBuffer(b); o.count=std::uint32_t(m.index.size()); o.casts=o.count-std::uint32_t(laid.quiet); o.solid=o.count-std::uint32_t(laid.soil); o.mid=(m.low+m.high)*.5; const auto h=(m.high-m.low)*.5; o.size=std::sqrt(camp::dot(h,h)); o.top=m.high.z; return o;
    }
    enum Part { kPod, kGarden, kHeart, kPetals, kSmelter, kEmber, kShaft, kComb, kStem, kDrops, kLander, kHoops, kCabin, kCarrier, kLeg, kWorn };      // kWorn, the last: kind is a piece of a suit and whose
    /// A form when it is asked for the first time; four of each dwelling, so that no two neighbours are alike.
    const Made& form(gfx::Device& dev, int part, int kind, bool near) {
        const int key=part*64+kind*2+near; auto [i,fresh]=forms_.try_emplace(key); if (!fresh) return i->second; const lunar::Fine f{near ? 1 : 0}; const double g=spec_.base.moon.gravity; const unsigned s=unsigned(spec_.base.seed%100000)+unsigned(kind)*97u+unsigned(part)*7u; hamlet::Mesh m; lunar::Laid laid; const auto k=spec_.manner;
        switch (part) { case kPod: m=lunar::pod(k,hue_,g,s,f,false); break; case kGarden: m=lunar::pod(k,hue_,g,s,f,true); break; case kHeart: m=lunar::heart(k,hue_,g,s,f); break; case kPetals: m=lunar::petals(hue_,s,f); break; case kSmelter: m=lunar::smelter(hue_,f); break; case kEmber: m=lunar::ember(hue_,f); break; case kShaft: m=lunar::shaft(hue_,f); break; case kComb: m=lunar::comb(hue_,planet::MoonGround::kPit-4,f); break; case kStem: m=lunar::stem(hue_,g,f); break;
            case kDrops: m=lunar::ringOfDrops(hue_,22,f); break; case kLander: m=lunar::lander(hue_,taste_,f); break; case kHoops: m=lunar::hoop(hue_,f); break; case kCabin: m=lunar::cabin(hue_,taste_,f); break; case kCarrier: m=lunar::carrier(hue_,taste_,f); break; case kWorn: { const lunar::Tailor t{k,spec_.wearer,lunar::dress(k,hue_,taste_,spec_.wearer,unsigned(kind/kPieces)),f,unsigned(kind/kPieces)}; m=kind%kPieces==kPieces-1 ? lunar::whole(t) : t.piece(kind%kPieces); break; } default: m=lunar::limb(hue_.second,lunar::kGlaze,.17,.07,f); }
        // Everything that stands is rooted; what only came down for a while, and what moves, is not.
        if (part==kPod || part==kGarden || part==kHeart || part==kSmelter || part==kEmber || part==kShaft || part==kStem || part==kPetals) { footing::Ask a; a.seed=s; a.most=near ? 9000 : 700; if (!near) { a.stones=0; a.slumps=0; a.step=1.4; } if (part==kHeart) { a.high=1.5; a.wide=6.5; a.most=near ? 16000 : 900; } if (part==kPetals) { a.slumps=0; a.stones=.5; } if ((part==kPod || part==kGarden) && k!=Manner::Spun && k!=Manner::Grown) a.gates.push_back({0,7.4,2.6}); laid=lunar::rooted(m,a,hue_,wall()); }
        i->second=load(dev,m,laid); return i->second;
    }
    lunar::Stuff wall() const { return spec_.manner==Manner::Cast ? lunar::kBaked : spec_.manner==Manner::Blown ? lunar::kIce : spec_.manner==Manner::Spun ? lunar::kWoven : lunar::kSkin; }
    /// Covered ways: ribbed tubes half in the ground, all in one mesh from the middle of the base.
    void ways(gfx::Device& dev) {
        free(dev,tubes_); hamlet::Mesh m; m.lit(1,0,.3,.3); const Vec zero=up_*(radius_+level_[0]); const auto own=[&](Vec p) { const Vec d=p-zero; return V{planet::dot(d,east_),planet::dot(d,north_),planet::dot(d,up_)}; }; const auto stuff=spec_.manner==Manner::Cast ? lunar::kBaked : spec_.manner==Manner::Blown ? lunar::kIce : spec_.manner==Manner::Spun ? lunar::kWoven : lunar::kSkin;
        footing::Ask lie; lie.seed=unsigned(spec_.base.seed%9973); lie.high=.85; lie.wide=3.2; lie.stones=.45; lie.slumps=.3; lie.most=90000; for (const auto& p:town_.plots) if (p.kind==Kind::Habitat || p.kind==Kind::Greenhouse) lie.gates.push_back({p.x,p.z,5});
        for (const auto& w:spec_.base.ways) if (w.tunnel && w.built<=spec_.year) { const double l=std::hypot(w.b.x-w.a.x,w.b.z-w.a.z); if (l<9) continue; const int n=std::clamp(int(l/1.1),6,90); std::vector<V> at; const planet::MoonGround::Way q{w.a.x,w.a.z,w.b.x,w.b.z}; for (int i=0;i<=n;++i) { const auto p=planet::MoonGround::along(q,double(i)/n); at.push_back(own(place(p[0],p[1],.55))); } { std::vector<footing::P> low; for (const auto& p:at) low.push_back({p.x,p.y,p.z-.55}); for (auto& e:footing::along(low,1.15)) lie.feet.push_back(std::move(e)); } const auto line=[&](double t) { const double u=std::clamp(t,0.,1.)*n; const int i=std::min(int(u),n-1); return at[std::size_t(i)]+(at[std::size_t(i+1)]-at[std::size_t(i)])*(u-i); }; m.lit(1,spec_.manner==Manner::Cast ? 0 : .35,.3,.3); lunar::coat(m,14,n*2,[&](double u, double t) { const V p=line(t), d=camp::unit(line(t+.02)-line(t-.02)), x=camp::unit(camp::cross({0,0,1},d)), y=camp::cross(d,x); const double r=1.28*(1+.07*std::pow(std::fabs(std::sin(lunar::kPi*t*l/2.3)),.5)); return p+x*(r*std::cos(2*lunar::kPi*u))+y*(r*std::sin(2*lunar::kPi*u)); },[&](double u, double t, V) { return lunar::Dab{lunar::operator*(hue_.wall,.92),stuff,u*8,t*l,.8,spec_.manner==Manner::Cast ? 0. : .35}; }); }
        if (!m.points.empty()) { const auto laid=lunar::rooted(m,lie,hue_,wall()); tubes_=load(dev,m,laid); }
    }

    void stand(gfx::Device& dev, const Frame& f) {
        const Vec zero=up_*(radius_+level_[0]); if (tubes_.count) items_.push_back({&tubes_,zero,east_,north_,up_}); const double power=town_.population>0 ? std::max(town_.power,.2) : 0; const Vec sun=planet::normalize(f.toBodyAxis(f.sun)); struct Lit { double weight; Pool p; }; std::vector<Lit> lit; const V L{hue_.light.r,hue_.light.g,hue_.light.b};
        for (std::size_t i=0;i<town_.plots.size();++i) { const auto& p=town_.plots[i]; const double h=std::isfinite(feet_[i]) ? feet_[i] : level_[0]; const Vec at=planet::normalize(up_*radius_+east_*p.x+north_*p.z)*(radius_+h), up=planet::normalize(at); double turn=p.heading; const int v=int(p.seed%4); int part=kPod, kind=v; double sink=0;
            const auto facing=[&](Vec d) { const Vec e=d-up*planet::dot(d,up); return std::atan2(planet::dot(e,east_),planet::dot(e,north_)); };
            switch (p.kind) { case Kind::Habitat: case Kind::CaveShelter: break; case Kind::Greenhouse: part=kGarden; break; case Kind::Dome: part=kHeart; kind=v&1; break; case Kind::SolarField: part=kPetals; kind=v&1; turn=facing(sun); break; case Kind::Refinery: part=kSmelter; kind=0; break; case Kind::Reactor: part=kEmber; kind=0; break; case Kind::IceMine: part=kShaft; kind=0; break; case Kind::OreMine: part=kComb; kind=0; turn=std::fmod(f.julianDay*1.7,1.)*2*planet::kPi+f.seconds*.004; sink=2.4; break; case Kind::Mast: part=kStem; kind=0; turn=facing(spec_.planet); break; case Kind::LandingPad: part=kDrops; kind=0; break; case Kind::Lander: part=kLander; kind=0; break; case Kind::RoverPark: continue; default: continue; }
            const double far=planet::length(at-f.eye); const auto& m=form(dev,part,kind,far<kFine*(part==kHeart ? 2 : 1)); Item o; o.form=&m; o.at=at-up*sink; o.y=planet::normalize(north_*std::cos(turn)+east_*std::sin(turn)); o.y=planet::normalize(o.y-up*planet::dot(o.y,up)); o.x=planet::cross(o.y,up); o.z=up; o.seed=float(p.seed%977); o.lamp=float(p.progress>=1 ? power*(.55+.45*hamlet::dice(p.seed,3)) : 0); if (p.progress<1) o.cut=float(m.top*p.progress+.05); o.moves=part==kComb; items_.push_back(o);
            if (p.progress>=1 && power>0) { double watts=0, high=3; switch (part) { case kPod: watts=5; high=2.8; break; case kGarden: watts=7; high=2.6; break; case kHeart: watts=70; high=9; break; case kSmelter: watts=60; high=9; break; case kDrops: watts=30; high=6; break; case kLander: watts=7; high=4; break; case kShaft: watts=8; break; case kEmber: watts=5; break; case kStem: watts=6; high=6; break; default: break; } if (watts>0) { Pool q{at+up*high,high,watts*power,part==kSmelter ? V{1,.42,.14} : part==kEmber ? V{1,.12,.03} : part==kGarden ? V{.68,.34,1} : L}; lit.push_back({watts/(far*far+400),q}); } } }
        const std::size_t n=std::min<std::size_t>(lit.size(),kPools); std::partial_sort(lit.begin(),lit.begin()+std::ptrdiff_t(n),lit.end(),[](const Lit& a, const Lit& b) { return a.weight>b.weight; }); for (std::size_t i=0;i<n;++i) pools_.push_back(lit[i].p);
    }

    /// A stick from a to b as an item: `side` tells where its x goes.
    void stick(const Made& m, Vec a, Vec b, Vec side, double thick, float seed) { const Vec d=b-a; const double l=std::max(planet::length(d),1e-4); Item o; o.form=&m; o.at=a; o.z=d; const Vec z=d*(1/l); o.y=planet::normalize(planet::cross(z,side)); o.x=planet::cross(o.y,z)*thick; o.y=o.y*thick; o.wide=std::max(l,1.); o.seed=seed; o.moves=o.part=true; items_.push_back(o); }
    /// A joint between a and b, a bone of length p and one of length q, bent towards `to`.
    static Vec joint(Vec a, Vec b, double p, double q, Vec to) { const Vec d=b-a; const double l=std::clamp(planet::length(d),1e-4,(p+q)*.999), x=(p*p-q*q+l*l)/(2*l); const Vec e=planet::normalize(d), n=planet::normalize(to-e*planet::dot(to,e)); return a+e*x+n*std::sqrt(std::max(p*p-x*x,0.)); }

    void move(gfx::Device& dev, const Frame& f) {
        const double g=spec_.base.moon.gravity, t=f.seconds; const auto gait=aiverse::genesis::lunar::gait(g); for (const auto& w:walkers_) {
            const double whole=w.length*2, s=std::fmod(t*w.pace+w.from*whole,whole); const bool back=s>w.length; const auto where=[&](double q) { const double k=std::clamp(back ? 1-(q-w.length)/w.length : q/w.length,0.,1.); return planet::MoonGround::along(w.way,k); }; const auto a=where(s), b=where(std::min(s+.4,back ? whole : w.length)), c=where(std::max(s-.4,back ? w.length : 0.)); const Vec at=place(a[0],a[1],0); const double far=planet::length(at-f.eye); if (far>kHand*(w.kind ? 3 : 1)) continue;
            const Vec up=planet::normalize(at), y=planet::normalize((east_*(b[0]-c[0])+north_*(b[1]-c[1]))-up*planet::dot(east_*(b[0]-c[0])+north_*(b[1]-c[1]),up)), x=planet::cross(y,up); const bool near=far<70+90*(w.kind>0); const float seed=float(w.seed*7+3);
            if (w.kind==1) { const double r=s/lunar::kHoop, sway=.05*std::sin(t*.9+w.seed); const Vec o=at+up*(lunar::kHoop-.04), side=planet::normalize(x+up*sway), top=planet::cross(side,y); Item h; h.form=&form(dev,kHoops,0,near); h.at=o; h.x=side; h.y=y*std::cos(-r)+top*std::sin(-r); h.z=top*std::cos(-r)-y*std::sin(-r); h.seed=seed; h.moves=true; items_.push_back(h); Item q=h; q.form=&form(dev,kCabin,0,near); q.y=y; q.z=top; q.part=true; items_.push_back(q); dust(f,at-y*.6,y,up,x,w.pace,g,w.seed,t,far); pools_.push_back({at+y*5+up*1.8,1.8,2.5,{hue_.light.r,hue_.light.g,hue_.light.b}}); continue; }
            if (w.kind==2) { const double step=2.6, phase=s/step; const Vec o=at+up*(2.5+.06*std::sin(phase*4*planet::kPi)); Item h; h.form=&form(dev,kCarrier,0,near); h.at=o; h.x=x; h.y=y; h.z=up; h.seed=seed; h.moves=true; items_.push_back(h); const auto& leg=form(dev,kLeg,0,near); for (int i=0;i<6;++i) { const int side=i&1 ? 1 : -1, row=i/2; const double u=phase+(((i&1)+row)&1 ? .5 : 0), n=std::floor(u), k=u-n, lift=k<.5 ? 0 : std::sin((k-.5)*2*planet::kPi), ahead=(k<.5 ? .5-2*k : -.5+hamlet::ease(.5,1,k))*step*.5; const Vec hip=o+x*(side*1.1)+y*(2.1-2.1*row), foot=at+x*(side*2.9)+y*(2.4-2.4*row+ahead)+up*(.75*lift+height(at+x*(side*2.9)+y*(2.4-2.4*row+ahead),at)); const Vec knee=joint(hip,foot,2.3,2.9,up*1.+x*(side*.45)); stick(leg,hip,knee,y,1,seed+i); stick(leg,knee,foot,y,.8,seed+i); } continue; }
            // On foot, in a suit cut on the body of this people (Suit.h). No two are of one height.
            const auto l=aiverse::genesis::lunar::leap(gait,t*w.pace/gait.speed+w.from*20); const int whose=int(w.seed%4)*kPieces; const double tall=.95+.08*hamlet::dice(w.seed,3); const auto wear=[&](int piece, bool fine, V o, V px, V py, V pz) { const auto out=[&](V v) { return (x*v.x+y*v.y+up*v.z)*tall; }; Item h; h.form=&form(dev,kWorn,whose+piece,fine); h.at=at+out(o); h.x=out(px); h.y=out(py); h.z=out(pz); h.seed=seed; h.moves=true; h.part=piece!=lunar::Tailor::Trunk && piece!=kPieces-1; items_.push_back(h); };
            if (far>140) { wear(kPieces-1,false,{0,0,std::max(l.up,0.)},{1,0,0},{0,1,0},{0,0,1}); continue; } for (const auto& q:lunar::pose(spec_.wearer,l,t*w.pace/gait.speed*planet::kPi/(gait.air+gait.ground)+w.from*20)) wear(q.piece,far<32,q.o,q.x,q.y,q.z);
        }
    }
    double height(Vec p, Vec from) const { const double h=height_(body_,planet::normalize(p)), k=height_(body_,planet::normalize(from)); const double q=h-k; return std::isfinite(q) ? std::clamp(q,-1.,1.) : 0; }
    /// What the hoop throws up behind it: each grain flies its own parabola and is down after a second or two.
    void dust(const Frame& f, Vec at, Vec y, Vec up, Vec x, double speed, double g, unsigned seed, double t, double far) {
        if (far>220) return; for (int i=0;i<70 && dots_.size()<std::size_t(kDots);++i) { const double every=70/45., q=t/every+i/70., n=std::floor(q), age=(q-n)*every; const unsigned k=unsigned(n)*71u+unsigned(i)*13u+seed*977u; const double rise=(.25+.75*hamlet::dice(k,1))*speed*.55, back=(.15+.5*hamlet::dice(k,2))*speed, side=(hamlet::dice(k,3)-.5)*speed*.35; double px, py; if (!aiverse::genesis::lunar::thrown(g,-back,rise,age,px,py)) continue; const Vec p=at-y*(speed*age)+y*px+up*(py+.03)+x*(side*age+(hamlet::dice(k,4)-.5)*.7); const auto s=f.toScene(p); dots_.push_back({s.x,s.y,s.z,-float(.035+.05*hamlet::dice(k,5))}); }
    }
    /// From afar all of it is one point, as bright as its lamps are.
    void far(const Frame& f) {
        if (town_.population<=0) return; const Vec at=up_*(radius_+std::max(town_.radius,20.)); const double d=planet::length(at-f.eye); if (planet::dot(at,f.eye-at)<0 && planet::length(planet::cross(f.eye,planet::normalize(at-f.eye)))<radius_) return; const double m=aiverse::genesis::lunar::magnitude(aiverse::genesis::lunar::lamps(town_),d), glow=std::clamp(std::pow(10,-.4*(m-3.2)),0.,1.6)*night_;
        // By day the mirror of the smelter greets the planet: seen only from there, as a star that comes and goes on the edge of the moon.
        double greet=0; if (night_<.5 && smelts_ && spec_.wide>0 && planet::dot(planet::normalize(f.eye-at),planet::normalize(spec_.planet))>std::cos(spec_.wide)) { if (f.pixels>1.5) greeted_=f.seconds; greet=std::clamp(std::pow(10,-.4*(aiverse::genesis::lunar::glint(aiverse::genesis::lunar::kGlass,spec_.flux,spec_.starHalf,d)-3.2)),0.,1.6)*aiverse::genesis::lunar::sweep(f.seconds,spec_.starHalf,spec_.wide); }
        const double shine=std::max(glow,greet); if (shine<.02) return; const auto p=f.toScene(at); dots_.push_back({p.x,p.y,p.z,float(shine)});
    }

    void points(gfx::Device& dev, const Frame& f) {
        struct { float clip[16]; float how[4], tone[4], grain[4]; float4 at[kDots]; } u{}; const auto clip=f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view(); std::memcpy(u.clip,clip.m,64); const double size=Dot::size(f.height)*2.2; u.how[0]=float(size/f.width); u.how[1]=float(size/f.height); u.how[2]=float(1/(std::tan(f.camera.fovY*.5)*f.unit)); u.how[3]=float(f.height)/float(f.width); u.tone[0]=float(hue_.light.r*.6+.4); u.tone[1]=float(hue_.light.g*.6+.4); u.tone[2]=float(hue_.light.b*.6+.4); const float day=float(1-night_)*.32f; u.grain[0]=spec_.soil[0]*f.sunColor.x*day*1.2f; u.grain[1]=spec_.soil[1]*f.sunColor.y*day*1.2f; u.grain[2]=spec_.soil[2]*f.sunColor.z*day*1.2f; const auto n=std::min(dots_.size(),std::size_t(kDots)); std::copy(dots_.begin(),dots_.begin()+std::ptrdiff_t(n),u.at); dev.setPipeline(dotPipe_); dev.setUniforms(0,&u,sizeof u); dev.draw(std::uint32_t(n*6));
    }
    /// Lamps on the ground: the depth of the ground tells where it lies.
    void light(gfx::Device& dev, const Frame& f) {
        const Lens l=Lens::of(f); const auto turned=[&](Vec v) { const auto q=f.toSceneAxis(v); return float4{q.x,q.y,q.z,0}; }; struct { float lens[4]; float4 x, y, z; float clip[4]; } v{}; std::copy(l.wide,l.wide+4,v.lens); std::copy(l.clip,l.clip+4,v.clip); v.x=turned(l.x); v.y=turned(l.y); v.z=turned(l.z); struct { float4 up, soil, at[kPools+4], tone[kPools+4]; } u{}; u.up=turned(up_); const int n=int(std::min<std::size_t>(pools_.size(),kPools+4)); u.up.w=float(n); u.soil={spec_.soil[0],spec_.soil[1],spec_.soil[2],f.groundSheet.valid() ? 1.f : 0.f};
        for (int i=0;i<n;++i) { const auto& p=pools_[std::size_t(i)]; const auto q=f.toSceneAxis(p.at-f.eye); u.at[i]={q.x,q.y,q.z,float(p.high)}; const float k=float(p.power*(.5+5.5*night_)); u.tone[i]={float(p.colour.x)*k,float(p.colour.y)*k,float(p.colour.z)*k,0}; } pool_.use(dev); dev.setTexture(0,f.groundDepth); dev.setTexture(1,f.groundSheet.valid() ? f.groundSheet : f.groundDepth); dev.setUniforms(0,&v,sizeof v); dev.setUniforms(1,&u,sizeof u); dev.draw(3);
    }
    void put(gfx::Device& dev, const Frame& f, const Item& i, const aiverse::render::mat4& clip, std::uint32_t from, std::uint32_t to) {
        if (!i.form->points.valid()) return; Block b{}; const auto set=[&](float* o, Vec v) { const auto q=f.toSceneAxis(v); o[0]=float(q.x/f.unit); o[1]=float(q.y/f.unit); o[2]=float(q.z/f.unit); }; const auto o=f.toScene(i.at); set(b.right,i.x); set(b.ahead,i.y); set(b.up,i.z); b.at[0]=o.x; b.at[1]=o.y; b.at[2]=o.z; b.at[3]=float(f.unit); std::copy(spec_.soil,spec_.soil+3,b.soil); b.soil[3]=float(night_); b.how[0]=float(2*std::tan(f.camera.fovY*.5)/f.height); b.how[1]=i.seed; b.how[2]=i.lamp; b.how[3]=i.cut; std::copy(spec_.shine,spec_.shine+3,b.shine); const auto h=f.toSceneAxis(spec_.planet); b.home[0]=h.x; b.home[1]=h.y; b.home[2]=h.z; b.home[3]=i.part || i.moves ? 0.f : 1.f; b.wall[0]=float(hue_.light.r); b.wall[1]=float(hue_.light.g); b.wall[2]=float(hue_.light.b); b.wall[3]=f.groundSheet.valid() ? 1.f : 0.f; std::memcpy(b.clip,clip.m,sizeof b.clip); const Lens l=Lens::of(f); std::copy(l.clip,l.clip+3,b.lens); b.lens[3]=f.groundDepth.valid() ? 1.f : 0.f; dev.setVertexBuffer(i.form->points); dev.setIndexBuffer(i.form->index); dev.setUniforms(0,&b,sizeof b); dev.drawIndexed(to-from,from);
    }
    static void free(gfx::Device& dev, Made& m) { for (auto* b:{&m.points,&m.index}) if (b->valid()) dev.destroyBuffer(*b); m=Made{}; }
    void release(gfx::Device& dev) { items_.clear(); for (auto& [k,m]:forms_) free(dev,m); forms_.clear(); free(dev,tubes_); stale_=true; }
    void drop(gfx::Device& dev) { for (auto* p:{&pipe_,&soilPipe_,&castPipe_,&dotPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto* s:{&shader_,&cast_,&dot_}) { if (s->valid()) dev.destroyShader(*s); *s={}; } pool_.shutdown(dev); }

    std::function<void()> sun_; std::function<const Air*(int)> air_; Height height_; Matter matter_; bool made_=false, paged_=false, shown_=false, smelts_=false, stale_=true, moved_=true; int air_at_=1, body_=-1; bool waits_=true; double settled_=-9; double radius_=1, greeted_=-9, off_=0, night_=0, magnitude_=99, level_[1]{NAN}; MoonBaseSpec spec_; rocket::Taste taste_; lunar::Hue hue_; std::string error_; Vec up_, east_, north_;
    aiverse::genesis::nation::Town town_; std::vector<double> feet_; std::vector<Walker> walkers_; std::vector<Item> items_; std::vector<Pool> pools_; std::vector<float4> dots_; std::map<int,Made> forms_; Made tubes_; CastLog log_;
    gfx::ShaderHandle shader_, cast_, dot_; gfx::PipelineHandle pipe_, soilPipe_, castPipe_, dotPipe_; Program pool_;

    // cAt.w: metres of a unit. cHow: how wide a pixel is at a metre; seed; lamps on; height up to which it is built. cSoil.w: night. cShine: light of the planet; cHome: the way to it, w: it stands on the ground; cWall: colour of the lamps, w: the ground's own colours are here. cLens: Lens::clip, w: the depth of the ground is here.
    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { vec4 cRight, cAhead, cUp, cAt, cSoil, cHow, cShine, cHome, cWall; mat4 cClip; vec4 cLens; };
)";
    static constexpr const char* kCast=R"(
layout(location=0) in vec3 a_at; out float v_z;
void main(){ v_z=a_at.z; gl_Position=cClip*vec4(cAt.xyz+cRight.xyz*a_at.x+cAhead.xyz*a_at.y+cUp.xyz*a_at.z,1.); }
)";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_c; layout(location=3) in vec2 a_uv; layout(location=4) in vec4 a_l;
out vec3 v_pos; out vec3 v_n; out vec3 v_own; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky; out vec4 v_c; out vec4 v_l; out vec2 v_uv; flat out float v_stuff;
void main(){ vec3 n=a_n.xyz/127.5-1., s=cAt.xyz+cRight.xyz*a_at.x+cAhead.xyz*a_at.y+cUp.xyz*a_at.z, up=normalize(s*cAt.w+aEye.xyz); float mu=dot(up,aTo.xyz), r=max(length(s*cAt.w+aEye.xyz),aSize.x);
#ifdef SUNS
  airUp=up;
#endif
  // A thread is never thinner than the eye can follow it.
  if(int(a_n.w+.5)==7) s+=normalize(cRight.xyz*n.x+cAhead.xyz*n.y+cUp.xyz*n.z)*max(length(s)*cHow.x*.62-.022/cAt.w,0.);
  v_pos=s; v_own=a_at; v_n=normalize(cRight.xyz*n.x/dot(cRight.xyz,cRight.xyz)+cAhead.xyz*n.y/dot(cAhead.xyz,cAhead.xyz)+cUp.xyz*n.z/dot(cUp.xyz,cUp.xyz)); v_c=vec4(a_c.rgb*a_c.rgb,a_c.a); v_l=a_l; v_uv=a_uv; v_stuff=a_n.w;
  v_sun=airSunAt(r,mu)*.31830989*smoothstep(-.012,.012,mu); v_sky=airy()?airSky(mu)*.31830989:vec3(0.); airThrough(normalize(s),length(s)*cAt.w,v_haze,v_left); gl_Position=u_viewProj*vec4(place(s),1.); }
)";
    // Stuffs of MoonBaseForm.h: 0 baked ground, 1 glaze, 2 living skin, 3 ice, 4 petal, 5 mirror, 6 metal, 7 thread, 8 lamp, 9 suit, 10 pane, 11 hot, 12 woven, 13 soil, 14 stone, 15 glass before a face, 16 enamel, 17 wound thread, 18 crust.
    static constexpr const char* kNoise=R"(
float dice(vec3 i){ i=mod(i,289.); return fract(sin(dot(i,vec3(127.1,311.7,74.7)))*4375.8547); }
float speck(vec3 p){ vec3 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(mix(dice(i),dice(i+vec3(1,0,0)),f.x),mix(dice(i+vec3(0,1,0)),dice(i+vec3(1,1,0)),f.x),f.y),mix(mix(dice(i+vec3(0,0,1)),dice(i+vec3(1,0,1)),f.x),mix(dice(i+vec3(0,1,1)),dice(i+vec3(1,1,1)),f.x),f.y),f.z); }
float many(vec3 p){ return speck(p)*.55+speck(p*2.13+7.)*.28+speck(p*4.7+3.)*.17; }
)";
    static constexpr const char* kFragment=R"(
in vec3 v_pos; in vec3 v_n; in vec3 v_own; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; in vec4 v_c; in vec4 v_l; in vec2 v_uv; flat in float v_stuff;
layout(location=0) out vec4 o_color;
float line(float x,float step,float w,float foot){ float d=abs(fract(x/step+.5)-.5)*step, a=max(foot,w); return smoothstep(a,a*.35,d)*min(w/a,1.); }
// Suits: how high the cloth, the enamel, the thread or the crust stands at a place of its own, metres.
float worn(int s,vec3 p){ return s==9?many(vec3(p.xy*34.,p.z*62.))*.0040+speck(p*700.)*.00016:s==16?many(p*21.)*.0009:s==17?many(vec3(p.xy*90.,p.z*40.))*.0011:many(p*34.)*.0036+many(p*120.)*.0012; }
// The nearest an egg is met along a ray; below zero: it is missed.
float egg(vec3 o,vec3 d,vec3 c,vec3 r){ vec3 q=(o-c)/r, w=d/r; float a=dot(w,w), b=dot(q,w), h=b*b-a*(dot(q,q)-1.); return h<0.?-1.:(-b-sqrt(h))/a; }
void main(){
  if(v_own.z>cHow.w) discard; int s=int(v_stuff+.5); vec3 up=normalize(v_pos*cAt.w+aEye.xyz), v=-normalize(v_pos), n=normalize(v_n), skew=cross(dFdx(v_pos)*cAt.w*256.,dFdy(v_pos)*cAt.w*256.), face=dot(skew,skew)>1e-24?normalize(skew):n;
  float foot=length(v_pos)*cAt.w*cHow.x; if(dot(face,v)<0.) face=-face; if(dot(n,face)<0.) n=-n;
  vec3 p=v_own+mod(cHow.y,31.)*3.7, base=v_c.rgb, own=vec3(0.); float near=smoothstep(.10,.015,foot), rough=mix(.92,.12,v_c.a), metal=0., a=many(p*.55), b=many(p*3.1), lamp=v_l.g*cHow.z;
  // What a wall is made of comes from Matter.h: the soil itself, melted and laid ring upon ring, so darker than the dust it was; glaze, living skin, ice, weave.
  int what=s==0?0:s==1?1:s==2?2:s==3?5:s==12?4:s==14?6:-1; float through=0., seen_=1., gone=0.;
  if(what>=0){ mat3 house=mat3(normalize(cRight.xyz),normalize(cAhead.xyz),normalize(cUp.xyz)); vec3 tint=s==14?cSoil.rgb*(.80+.40*dice(floor(p*.3))):s==0?mix(base,cSoil.rgb*vec3(1.12,1.0,.88),.86):base; Stuff m=matter(what,v_own,v_uv,n*house,v*house,tint,mod(cHow.y,31.),foot,vec4(0.,s==14?.15:cHome.w>.5?.25:.0,0.,.35),cSoil.rgb);
    base=m.tint; if(s==0) base=.62*mix(base,cSoil.rgb*dot(base,vec3(.3,.6,.1))/max(dot(cSoil.rgb,vec3(.3,.6,.1)),.01),.5); n=normalize(house*m.n); if(dot(n,v)<-.2) n=normalize(v_n)*sign(dot(v_n,v)); rough=m.rough; metal=m.metal; seen_=m.open; through=m.thin; if(s==2||s==3) own=mix(cWall.rgb,s==3?vec3(.45,.75,1.):cWall.rgb,.35)*lamp*m.glow*(.18+.5*m.thin); }
  // The soil at the wall is that of the ground around, trodden at the doors: darker and smooth. It is laid over the ground and thins out, see footVeil().
  vec3 here=cSoil.rgb; if(cWall.w>.5&&(s==13||s==14||v_l.b>.4)){ vec4 g=texelFetch(SHEET,clamp(ivec2(gl_FragCoord.xy*.5),ivec2(0),textureSize(SHEET,0)-1),0); if(g.a<5e4) here=g.rgb; }
  float veil=1.; if(s==13){ float rise=9.; if(cLens.w>.5){ float w=1./gl_FragCoord.w, z=cLens.x/(1.-texelFetch(DEEP,clamp(ivec2(gl_FragCoord.xy*.5),ivec2(0),textureSize(DEEP,0)-1),0).r+cLens.y); rise=(z/w-1.)*length(v_pos)*cAt.w*abs(dot(v,up)); } veil=footVeil(v_uv.x,p,rise,foot); if(veil<.004) discard; gone=1.-veil;
    mat3 house=mat3(normalize(cRight.xyz),normalize(cAhead.xyz),normalize(cUp.xyz)); Stuff m=mtGround(v_own,n*house,vec3(1.),vec3(0.),0.,0.,mod(cHow.y,31.)); vec3 tint=clamp(m.tint,.25,1.5); base=here*mix(mix(vec3(dot(tint,vec3(.3,.6,.1))),tint,.25)*1.25,vec3(1.),gone*.8)*mix(1.,.78,v_l.a); n=normalize(mix(normalize(house*m.n),up,max(.5*v_l.a,gone))); rough=m.rough; seen_=mix(m.open,1.,max(.4,gone)); }
  else if(what>=0&&s!=14){      // soil that slid down the wall and dust thrown on it: it ends along the bank, not along a level line
    float k=v_l.b+.62*(a-.5)+.40*(b-.5)+.18*(speck(p*9.)-.5), d=smoothstep(.62,.90,k)*.92+.35*smoothstep(.25,.8,k)*smoothstep(.40,.65,many(p*1.4+11.)); base=mix(base,here*(.68+.26*speck(p*21.)),clamp(d,0.,1.)*(v_l.b>.31?1.:0.)); rough=mix(rough,.96,d); metal*=1.-d; own*=1.-d; }
  if(s==4){ float mid=line(v_uv.x,50.,.018,foot), side=line(v_uv.y-abs(v_uv.x)*1.1,.23,.010,foot); base=mix(base,vec3(.10,.075,.05),max(mid,side*.6)); rough=.22; }
  else if(s==5){ metal=1.; rough=.10+.10*b; } else if(s==6){ base*=.75+.40*a; metal=.65; rough=mix(.50,.26,b); }
  else if(s==7){ metal=.3; rough=.4; }
  else if(s==9||s>=16){      // worn: folds, chips, strands; the dust of the place clings to it, most of all below
    float e=max(foot*.8,.0008), h0=worn(s,p), fine=smoothstep(.006,.0012,foot), chip=many(p*88.)+.10*(many(p*9.)-.5); vec3 g=vec3(worn(s,p+vec3(e,0.,0.)),worn(s,p+vec3(0.,e,0.)),worn(s,p+vec3(0.,0.,e)))-h0, w=(normalize(cRight.xyz)*g.x+normalize(cAhead.xyz)*g.y+normalize(cUp.xyz)*g.z)/e; w*=smoothstep(.02,.004,foot); n=normalize(n-(w-n*dot(w,n)));
    if(s==9){ base*=.70+.55*many(vec3(p.xy*34.,p.z*62.)); rough=.74; } else if(s==16){ float bare=smoothstep(.715,.74,chip), scratch=smoothstep(.93,.99,speck(vec3(p.x*260.,p.y*260.,p.z*14.)))*fine; vec3 cell=vec3(p*52.); float crack=smoothstep(.07,.0,abs(speck(cell)-.5))*smoothstep(.45,.7,many(p*11.))*fine; base=mix(base*(.72+.50*many(p*9.))*(1.-.45*crack),vec3(.085,.060,.045),max(bare,scratch*.5)); rough=mix(mix(.24,.52,many(p*13.)),.62,bare); }
    else if(s==17){ float strand=abs(fract((v_uv.y*1.0+v_uv.x*.35)*260.)-.5)*2.; base*=mix(1.,.62+.50*strand,fine)*(.84+.30*many(p*15.)); rough=.70; } else { float vein=smoothstep(.55,.25,many(p*120.))*fine; base*=(.55+.80*many(p*30.))*(1.-.45*vein); rough=mix(.34,.62,many(p*18.)); own=cWall.rgb*lamp*(.35+.65*a); through=.10; }
    float dust=clamp(.16+(v_l.b-.30)*1.25,0.,1.), lie=smoothstep(.80-dust*.95,1.25-dust*.95,many(p*17.)*.75+.25*speck(p*160.)+.18*max(dot(n,up),0.)); base=mix(base,cSoil.rgb*1.05,lie*.92); rough=mix(rough,.95,lie); }
  else if(s==10){ own=cWall.rgb*lamp*(.35+.35*a); base*=.10; rough=.06; }
  // Close to the ground less light comes in.
  float open=mix(v_l.r,1.,gone)*seen_*(cHome.w>.5&&s<13?mix(1.,.34,smoothstep(.45,1.,v_l.b)):1.), mu=dot(up,aTo.xyz), day=smoothstep(-.012,.03,mu), nl=max(dot(n,aTo.xyz),0.)*smoothstep(-.02,.08,dot(s==13?n:face,aTo.xyz)), shade=nl>0.?sunShade(s==13?v_pos+up*(.05+foot*3.+.20*gone)/cAt.w:v_pos,s==13?up:face):0., nv=clamp(dot(n,v),.02,1.), lift=dot(n,up);
  // No sky: only the lit ground around and the planet overhead fill the shadows.
  vec3 ground=cSoil.rgb*(v_sun*max(mu,0.)+v_sky), home=cShine.rgb*aSun.rgb*.31830989, diffuse=v_sun*nl*shade*day+open*(v_sky*(.5+.5*lift)+ground*(.5-.5*lift)*.85+home*max(dot(n,cHome.xyz),0.));
  diffuse*=mix(1.,.55+.45*seen_,step(0.,float(what))); if(s==13) diffuse*=mix(.55+.45*smoothstep(.40,.72,v_l.r),1.,gone); else if(s<13&&v_l.b>.31) diffuse*=1.-.35*smoothstep(.90,1.,v_l.b);      // the seam itself lies in its own shade
  if(through>0.) diffuse+=v_sun*max(-dot(n,aTo.xyz),0.)*through*day; vec3 F0=s==13?vec3(0.):mix(vec3(.04),base,metal), h=normalize(v+aTo.xyz); float al=max(rough*rough,.01), a2=al*al, nh=max(dot(n,h),0.), D=a2/(3.14159265*pow(nh*nh*(a2-1.)+1.,2.)), k=al*.5, vis=.25/((nv*(1.-k)+k)*(max(nl,.001)*(1.-k)+k)); vec3 F=s==13?vec3(0.):F0+(1.-F0)*pow(1.-max(dot(h,v),0.),5.);
  vec3 re=reflect(-v,n); float t=dot(re,up), soft=.03+rough*.7; vec3 seen=mix(ground,v_sky,smoothstep(-soft,soft,t))*open, Fs=s==13?vec3(0.):F0+(max(vec3(1.-rough),F0)-F0)*pow(1.-nv,5.);
  vec3 c=base*(1.-metal)*diffuse+seen*Fs+v_sun*3.14159265*min(D*vis,30.)*F*nl*shade*day+own*(.07+.42*cSoil.w);
#ifdef SUNS
  c+=base*(1.-metal)*moreLight(v_pos,n,face,v,.12,1.,1.);
#endif
  // Lamps near the ground throw their light back up on the walls.
  c+=base*(1.-metal*.6)*cWall.rgb*cHow.z*.55*cSoil.w*open*(.6-.4*lift)*exp(-max(v_own.z,0.)*.16);
  if(s==8){      // a thick pane: behind it a room with things in it that move against the pane as one walks by, brighter where its lamp hangs; the pane itself shines a little
    vec3 w=vec3(dot(v,normalize(cRight.xyz)),dot(v,normalize(cAhead.xyz)),dot(v,normalize(cUp.xyz))), q=v_own-w*(.9/max(nv,.35)), r=v_own-w*(.35/max(nv,.35)); float things=smoothstep(.40,.56,many(q*vec3(1.7,1.7,2.3)+cHow.y)), near_=smoothstep(.60,.66,many(r*2.6+cHow.y*2.)), room=(.30+.95*many(q*.8+3.))*mix(.42,1.,things)*(1.-.6*near_*smoothstep(.12,.02,foot))*mix(.45,1.,nv);
    c=v_c.rgb*mix(vec3(1.),vec3(1.,.80,.55),1.-things)*(v_l.g*cHow.z*(.9+1.9*cSoil.w)*room+.02)+seen*.06+v_sun*3.14159265*min(D*vis,30.)*.04*nl*shade*day; }
  if(s==15){      // a clear shell, and in it a head: an egg, a muzzle or a beak, two eyes, all found along the ray; uv: the size of the head, its kin and the size of its eyes
    vec3 X=normalize(cRight.xyz), Y=normalize(cAhead.xyz), Z=normalize(cUp.xyz), d=-vec3(dot(v,X),dot(v,Y),dot(v,Z)), o=v_own/v_uv.x, L=vec3(dot(aTo.xyz,X),dot(aTo.xyz,Y),dot(aTo.xyz,Z)), N=vec3(0.,0.,1.); int kin=int(v_uv.y+.001); float eye=fract(v_uv.y+.001)*1.12, best=1e3; int hit=0; o.y-=.02;
    vec3 c0=vec3(0.,.02,.02), r0=kin==0?vec3(.33,.38,.37):kin==1?vec3(.24,.42,.33):vec3(.33,.34,.40), c1=kin==0?vec3(0.,.36,-.14):kin==1?vec3(0.,.42,-.12):vec3(0.,.36,-.08), r1=kin==0?vec3(.15,.25,.13):kin==1?vec3(.17,.30,.15):vec3(.07,.17,.08), ce=kin==0?vec3(.185,.275,.035):kin==1?vec3(.205,.20,.05):vec3(.165,.285,.03);
    float t=egg(o,d,c0,r0); if(t>0.&&t<best){ best=t; hit=1; N=normalize((o+d*t-c0)/(r0*r0)); } t=egg(o,d,c1,r1); if(t>0.&&t<best){ best=t; hit=2; N=normalize((o+d*t-c1)/(r1*r1)); } for(int g=0;g<2;g++){ vec3 q=vec3(g==0?-ce.x:ce.x,ce.yz); t=egg(o,d,q,vec3(eye)); if(t>0.&&t<best){ best=t; hit=3+g; N=(o+d*t-q)/eye; } }
    vec3 at_=o+d*best, skin=v_c.rgb, light=v_sun*shade*day*smoothstep(-.05,.10,dot(face,aTo.xyz)), fill=open*ground*.55+home*.5+cWall.rgb*lamp*(.05+.30*cSoil.w); vec3 in_=skin*.03*fill;
    if(hit==1||hit==2){ float hair=many(vec3(at_.x*46.,at_.z*46.,at_.y*13.)), side=abs(at_.x), ring=length(vec3(side,at_.yz)-ce)/eye; skin=mix(skin,skin*1.35+vec3(.16,.14,.11),smoothstep(.02,-.20,at_.z)*.8); skin=mix(skin,skin*vec3(.16,.13,.11),smoothstep(1.75,1.20,ring)); if(kin==0&&hit==2) skin=mix(skin,vec3(.02),smoothstep(.55,.585,at_.y)); if(kin==2&&hit==2) skin=vec3(.42,.27,.10); skin*=.62+.70*hair; N=normalize(N+.35*(vec3(speck(at_*60.),speck(at_*60.+9.),speck(at_*60.+17.))-.5)); in_=skin*(light*max(dot(N,L),0.)+fill*(.55-.45*N.z)); }
    else if(hit>=3){ vec3 look=normalize(vec3(hit==3?-.22:.22,1.,.0)); float q=dot(N,look), iris=smoothstep(.62,.66,q), pupil=smoothstep(.86,.89,q); vec3 col=mix(vec3(.035,.022,.014),vec3(.50,.26,.055)*(.55+.9*speck(N*19.)),iris); col=mix(col,vec3(.004),pupil); vec3 R=reflect(d,N); in_=col*(light*max(dot(N,L),0.)+fill)+vec3(.6)*light*pow(max(dot(R,L),0.),90.)*6.+fill*.10*smoothstep(.2,.7,-R.z); }
    bool amber=v_c.a<.7&&v_c.a>.35, living=v_c.a<.35; vec3 tint=amber?vec3(.95,.74,.46):living?vec3(.70,.92,.78):vec3(.95,.90,.80), coat=amber?vec3(.10,.07,.035):living?vec3(.05,.07,.06):vec3(.16,.11,.050), f0=coat+(1.-coat)*pow(1.-nv,5.); float smear=speck(p*vec3(31.,31.,9.))*speck(p*90.)*.05;
    c=in_*tint*tint*(1.-f0)+seen*f0+v_sun*3.14159265*min(D*vis,60.)*(coat+.04)*nl*shade*day+light*smear*max(dot(n,aTo.xyz),0.)*.6; }
  if(s==11) c=v_c.rgb*mix(.35,1.,b)*2.6*max(v_l.g,.25)*(s==11?max(cHow.z,.2):1.);
  // The rim that is being laid down now still glows.
  if(cHow.w<1e5) c+=vec3(1.,.34,.07)*3.*exp(-max(cHow.w-v_own.z,0.)*5.)*(.5+b);
  if(aTorch.x>0.) c+=(base*(1.-metal)+F0*.4*metal)*torchOn(v_pos,n,face,cAt.w);
  o_color=vec4(rtsEncodeScene(c*v_left+v_haze)*veil,veil);
}
)";
    // w>0: a point of light, as bright; w<0: a grain of dust so many metres wide.
    static constexpr const char* kDotVertex=R"(
layout(std140) uniform U0 { mat4 dClip; vec4 dHow, dTone, dGrain; vec4 dAt[240]; }; out vec2 vAt; flat out vec4 vTone;
void main(){ int q=gl_VertexID/6, k=gl_VertexID%6; vec4 a=dAt[q]; vec2 e=k==0?vec2(-1,-1):k==1||k==4?vec2(1,-1):k==2||k==3?vec2(-1,1):vec2(1,1); vec4 p=dClip*vec4(place(a.xyz),1.); float k0=length(place(a.xyz))/max(length(a.xyz),1e-6); vec2 dot_=dHow.xy*p.w, real=vec2(dHow.w,1.)*(-a.w)*dHow.z*k0; float thin=a.w<0.?min(real.y/dot_.y,1.):1.; p.xy+=e*(a.w<0.?max(real,dot_):dot_); vAt=e; vTone=a.w>0.?vec4(dTone.rgb*a.w,a.w*.4):vec4(dGrain.rgb,thin*thin*.42); gl_Position=p; }
)";
    static constexpr const char* kDotFragment=R"(
in vec2 vAt; flat in vec4 vTone; layout(location=0) out vec4 o;
void main(){ float a=exp(-dot(vAt,vAt)*2.6); if(a<.05) discard; o=vec4(rtsEncodeScene(vTone.rgb*(vTone.a<.42?1.:1.)*a)*(vTone.a<=.42?1.:1.),vTone.a*a); }
)";
    static constexpr const char* kLensBlock="layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip; };\nin vec2 vUv;\n";
    // Of a lamp h metres over level ground: E = I h / d^3. Softer near its foot, for no lamp is a point.
    static constexpr const char* kPool=R"(
layout(std140) uniform U1 { vec4 lUp, lSoil, lAt[28], lTone[28]; }; uniform sampler2D tex0, tex1; layout(location=0) out vec4 o;
void main(){ vec3 d=lensRay(vUv); vec2 n=vec2(textureSize(tex0,0)); ivec2 q=clamp(ivec2(vUv*n),ivec2(0),ivec2(n)-1); float along=lensAlong(d), t=lensFar(1.-texelFetch(tex0,q,0).r,along); if(t>9000.) discard; vec3 p=d*t, e=vec3(0.); for(int i=0;i<int(lUp.w);i++){ vec3 l=lAt[i].xyz-p; float h=max(dot(l,lUp.xyz),.4), r=dot(l,l)+2.; e+=lTone[i].rgb*h/(r*sqrt(r)); }
  vec3 soil=lSoil.w>.5?texelFetch(tex1,q,0).rgb:lSoil.rgb; e*=soil*2.2; if(max(e.r,max(e.g,e.b))<4e-4) discard; float near=min(t*2.6*uLens.y/n.y/max(-dot(d,lUp.xyz),.004),t*.08)+.22; gl_FragDepth=lensDepth(max(t-near,.05),along);      // the depth is half as fine as the picture:: a step nearer, or the ground hides its own light; it falls on the thin soil at the walls too, or that would show its edge at night
  o=vec4(rtsEncodeScene(e),0.); }
)";
};

} // namespace genesis::world
