#pragma once
// The forest of a planet: Terra's trees standing where examples/planet/Wood.h says. A layer of the world viewer on AIVERSE's
// public RHI; the engine itself is not touched. GLSL ES 3.00.
//
//   near      models of three levels, one draw for a level of a variant
//   farther   cards: every model photographed from 8 sides and 3 heights when a planet's wood starts
//   to the horizon  stands: one card for a row of a dozen trees, put together from the same pictures in the fragment shader
//   from afar the ground itself, groundGlsl(): colour and relief of crowns too small to draw
//
// Cards and stands of the whole wood are ONE draw: all tiles lie in one texture (Pool), one list of corners names what is in sight, the
// nearest first, so the depth test drops what others hide. The list is made anew only when the eye has moved or turned, see list().
//
// Each tree changes at a distance of its own and through a dither, so no ring runs through the wood. The three are lit by the
// same light and agree in brightness. Metres from the eye in the body's axes everywhere; +Y of a model is up.
//
// The trees of a tile come from a worker, planet::growWood(), by wants() and give().
#include "Etc.h"
#include "../planet/Wood.h"
#include "Air.h"
#include "Closeup.h"
#include "Layer.h"
#include "Roots.h"
#include "Trample.h"
#include <algorithm>
#include <cstring>
#include <array>
#include <bit>
#include <functional>
#include <map>
#include <memory>
#include <numeric>
#include <unordered_map>
#include <utility>

namespace genesis::world {
using aiverse::render::mat4; using aiverse::render::float3;

/// How the wood is lit. `shade`: GLSL with float sunShade(vec3 scene, vec3 normal), scene axes and units, may use tex0, U1 and airGlsl().
/// The shade of the clouds comes with it. bind() sets them.
struct ForestLight {
    std::string shade="float sunShade(vec3 p,vec3 n){ return 1.; }\n";
    std::function<void(gfx::Device&, int body)> bind;
};
/// A species as tools/plants/pack.py wrote it: KIND.bin after inflate and the names of its picture()s.
struct ForestModel {
    std::string_view bin;
    std::string leaves, relief, bark, rind={};     // rind: relief of the bark, for plants of src/FloraFile.h, whose four pictures hold colours of their own
};
/// The wood of one planet, from plants.canopy of globe.json.
struct ForestPlan {
    planet::Wood wood;                          // as Surface::wood() has it
    float leaf[3]{.022f,.086f,.007f}, bark[3]{.33f,.25f,.18f};
    float green=.64f;                           // how far the leaf is drawn to the living green of the Earth, whose measured colour is that of a whole landscape; below 0: a leaf of another world keeps its own colour, with so much of the grey that every skin mirrors
};
/// What towns say about trees: Cities.h. `changes` grows when an answer may have become another one; 0: no towns yet.
struct ForestTown {
    std::function<unsigned()> changes;
    std::function<bool(int body, Vec direction)> taken;                                                     // a house, a road or water stands there
    struct Tree { Vec foot; float age=.5f; int kind=0; };                                                   // metres from the centre; 0..1; oak, birch, spruce, pine, palm, shrub
    std::function<void(int body, Vec direction, double metres, const std::function<void(const Tree&)>&)> trees;     // the single trees of streets and yards
    std::function<bool(int body, Vec direction)> burnt;                                                     // lava lies there: no tree, and none planted beside it as in a town
    double lamps=1;                                                                                         // brightness of the streets at night
    /// A tree that is known by name: metres across its foot, height; floor, grip: metres up where a house holds on to it, 0 for none; there the trunk passes through the foot's own plumb line as thick as a cone of that girth.
    struct Stem { Vec foot; double girth=0, high=0, floor=0, grip=0; std::uint32_t id=0; double crown=0; };      // crown: metres across that of one they planted, of any kind of the land
    std::function<bool(int body, Vec direction)> told;                                                      // every tree of this place is one of the stems: nothing wild
    std::function<void(int body, const std::function<void(const Stem&)>&)> stems;
};
struct ForestQuality {
    double models[3]={2.5,6.5,12};               // to here a level is drawn, in crowns: every spray, a finer mesh's sprays, half of them and larger (halved()). The files' third mesh keeps its crown worse than a card, it only casts shadows
    double few=8;                               // from here a quarter of the sprays, larger still; 0: never
    double all=80, dense=200, cards=200, high=420;         // to here every tree has its card, and for an eye above them; to here half of them, for an eye among the trees and for one far above them, who looks along no crowns
    double stands[2]={650,1700};                // farther: stands, to here of the nearer level, to here of the farther one; 0: none
    int cell=128, variants=3;                   // pixels of a card's picture; trees of one kind, two where they would not fit
    double town=4500;                           // metres to which the trees of streets and yards stand
    double leaves=2.6, rind=3.4;                // metres to which cards give way to leaves and bark is a relief; 0: never
    int twigs=150, faces=2400;                 // of those at most, the nearest ones
    double shoots=7, round=1.6; int bits=900;   // metres to which the thin shoots between boughs and sprays are drawn, 0: never; to which they are a relief as well, of how many pieces
    double floor=60; bool half=false;           // metres to which the plants of the floor of a wood stand (WoodKind::storey); half: every other one
    bool spare=false;                           // what near leaves and bark are made of is fetched when somebody stands in a crown, see dress()
    bool coarse=false;                          // far models are the files' own third mesh
    static ForestQuality phone() { ForestQuality q{{.8,4,4},0,36,36,100,150,{330,800},64,2,1500}; q.leaves=.6; q.rind=1; q.twigs=12; q.faces=160; q.shoots=3; q.round=.6; q.bits=80; q.floor=26; q.half=true; q.coarse=true; q.spare=true; return q; }
};

class Forest final : public Layer {
public:
    explicit Forest(ForestLight light={}, ForestQuality quality={}) : light_(std::move(light)), q_(quality) {}
    const char* name() const override { return "forest"; }

    bool init(gfx::Device& dev) override {
        clipZero_=dev.info().clipDepthZeroToOne;
        const std::string wood=std::string(kPlaceGlsl)+kWood+Trample::kGlsl+roots::kGlsl, lit=wood+airGlsl(5)+light_.shade;
        gfx::PipelineDesc p; p.stride=sizeof(Vertex); p.indexType=gfx::IndexType::UInt16; p.cull=gfx::CullMode::None; p.attrCount=4;
        p.attrs[0]={0,gfx::VertexFormat::Float4,0}; p.attrs[1]={1,gfx::VertexFormat::Float2,16}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,24}; p.attrs[3]={3,gfx::VertexFormat::UByte4N,28};
        auto cast=p; cast.depthOnly=true; cast.depthBiasConstant=2; cast.depthBiasSlope=2.5f;
        auto card=p; card.attrCount=0; card.stride=0; card.indexType=gfx::IndexType::UInt32;
        auto cardCast=card; cardCast.depthOnly=true; cardCast.depthBiasConstant=2; cardCast.depthBiasSlope=2.5f;
        auto snap=p; snap.colorAttachmentCount=2; snap.additionalColorFormats[0]=gfx::PixelFormat::RGBA8;
        const std::vector<gfx::PixelFormat> two{gfx::PixelFormat::RGBA8,gfx::PixelFormat::RGBA8};
        // Those that take the cards are built behind the picture: bake() asks when they are ready.
        dev.setDeferredShaderBuild(true);
        const bool snaps=snap_.init(dev,"forest pictures",wood+kModelHead+kSnapVs,wood+kModelIn+kSpray+kSnapFs,snap,error_) &&
               full(dev,hollow_,"forest hollows",{std::string(kHollowFs),3,1,two}) && full(dev,half_,"forest halves",{std::string(kHalfFs),2,1,two});
        dev.setDeferredShaderBuild(false);
        bool ready=snaps && model_.init(dev,"forest models",lit+kAirOn+kModelHead+kModelVs,lit+Closeup::kNoise+Closeup::kOwnBark+kModelIn+kSpray+kDither+kModelFs,p,error_) &&
               modelCast_.init(dev,"forest model shadows",wood+kAirOff+kModelHead+kModelVs,wood+kModelIn+kSpray+kDither+kModelCastFs,cast,error_) &&
               card_.init(dev,"forest cards",lit+kAirOn+kCardVs,lit+kCardIn+kDither+kCardFs,card,error_) &&
               cardCast_.init(dev,"forest card shadows",wood+kAirOff+kCardVs,wood+kCardIn+kDither+kCardCastFs,cardCast,error_) &&
               (q_.leaves<=0 || close_.init(dev,lit+kAirOn,lit+kLeafLight+kDither,error_));
        if (ready && q_.shoots>0) { auto s=p; s.shader=model_.shader; s.indexType=gfx::IndexType::UInt32; s.label="forest shoots"; shoots_=dev.createPipeline(s); ready=shoots_.valid(); }
        return ready;
    }

    void picture(gfx::Device& dev, const std::string& name, const planet::Picture& p, bool repeat) {
        if (pictures_[name].valid()) return;
        gfx::TextureDesc d; d.width=p.width; d.height=p.height; d.data=p.rgba; d.mipmaps=true; d.repeat=repeat; d.label="forest picture"; pictures_[name]=dev.createTexture(d);
    }
    /// The same, packed (Etc.h).
    void packed(gfx::Device& dev, const std::string& name, int side, const std::uint8_t* bytes, std::size_t size, bool repeat) {
        if (auto& t=pictures_[name]; !t.valid()) t=etcPicture(dev,side,bytes,size,repeat,"forest picture");
    }
    /// A species for every planet that asks for it by name; its pictures must be there. The bytes may go away after the call.
    bool model(gfx::Device& dev, const std::string& name, const ForestModel& m) {
        if (species_.count(name)) return true;
        for (const auto& n:{m.leaves,m.relief}) if (const auto i=pictures_.find(std::string(n)); i==pictures_.end() || !i->second.valid()) return true;      // they went while this was on its way
        if (!begin(dev,name,m)) return false;
        while (makes_.count(name)) if (!more(dev,name)) return false;
        return true;
    }
    /// The same in parts, a mesh at each call of more(): a whole tree at once is a tenth of a second of a phone's flight. The bytes are copied.
    bool begin(gfx::Device& dev, const std::string& name, const ForestModel& m) {
        if (species_.count(name) || makes_.count(name)) return true;
        Making k; k.bin=std::string(m.bin); k.model={{},m.leaves,m.relief,m.bark,m.rind}; k.spare=q_.spare; k.roots=roots::style(name);
        if (!open(dev,k)) { world::drop(dev,k.out.leaves.data); return spoilt(name); }
        makes_[name]=std::move(k); return true;
    }
    bool making(const std::string& name) const { return makes_.count(name)>0; }
    bool more(gfx::Device& dev, const std::string& name) {
        const auto i=makes_.find(name); if (i==makes_.end()) return true;
        Making& k=i->second; if (!mesh(dev,k)) { if (k.dress) { makes_.erase(i); return true; } fell(dev,k.out); makes_.erase(i); return spoilt(name); }
        if (k.next<k.count) return true;
        if (k.dress) { dressed(name.substr(0,name.size()-1),k); makes_.erase(i); return true; }
        Species s=std::move(k.out); const ForestModel m=k.model; makes_.erase(i);
        for (const auto& v:s.variants) for (const auto& l:v.level) if (!l.count) { fell(dev,s); return spoilt(name); }
        for (const auto& n:{m.leaves,m.relief}) if (const auto p=pictures_.find(n); p==pictures_.end() || !p->second.valid()) { fell(dev,s); return true; }      // they went meanwhile
        s.skin[0]=pictures_[m.leaves]; s.skin[1]=pictures_[m.relief]; s.skin[2]=pictures_[m.bark]; s.skin[3]=pictures_[s.own ? m.rind : m.bark]; if (s.own) { for (auto& v:s.variants) v.low=0; species_[name]=std::move(s); return true; }
        s.rind=Closeup::rindOf(m.bark); s.sheds=sheds(name); s.needles=planet::needled(name); if (planet::formed(name)) for (auto& v:s.variants) v.low=0;
        species_[name]=std::move(s); return true;
    }
    bool has(const std::string& model) const { return species_.count(model)>0; }
    /// What Closeup.h stands on is a megabyte or two for every tree, and only an eye in its crown sees it: with ForestQuality::spare it is not kept.
    /// Then `bare` asks for the file of a model once more, dress() takes it, and more(name+"*") works it out like a new tree.
    std::function<void(const std::string&)> bare;
    bool dress(gfx::Device& dev, const std::string& name, std::string_view bin) {
        const auto w=wanted_.find(name); if (w==wanted_.end() || !species_.count(name) || makes_.count(name+"*")) return false;
        Making k; k.bin=std::string(bin); k.dress=w->second.variants; k.roots=roots::style(name); if (!open(dev,k)) return false;
        makes_[name+"*"]=std::move(k); return true;
    }
    /// The trees people plant: what a town here still lacks, names with commas; asks() says once that there is something new.
    std::string lacks(int body) const {
        std::string o; const auto l=lands_.find(body); if (l==lands_.end()) return o;
        for (std::size_t i=0;i<kPark.size();++i) if (l->second->wanted>>i&1 && l->second->park[i]<0) { if (!o.empty()) o+=','; o+=kPark[i].model; }
        return o;
    }
    bool asks(int body) { const auto l=lands_.find(body); return l!=lands_.end() && std::exchange(l->second->asks,false); }
    bool grows(int body) const { return lands_.count(body)>0; }
    /// The wood of a body; its species must be there. Once more for the same body: the trees of its towns that have come since, and plants grown on the spot
    /// (planet::Wood::own) that were not ready at first: of those the main tree is enough to begin with.
    bool add(int body, const ForestPlan& plan) {
        if (const auto l=lands_.find(body); l!=lands_.end()) { parks(*l->second); join(*l->second); return true; }
        auto p=std::make_unique<Land>(); p->plan=plan; const auto& w=plan.wood; const int most=int(w.kinds.size())*q_.variants>kForms ? std::min(q_.variants,2) : q_.variants;
        for (std::size_t n=0;n<w.kinds.size();++n) {
            const auto& kind=w.kinds[n]; const std::string name(kind.model); const auto s=species_.find(name);
            if (s==species_.end() && !(w.own && n && grown(name))) { error_="forest: no model "+name; return false; }
            p->first.push_back(int(p->forms.size()));
            for (int v=0;v<(s==species_.end() || s->second.own ? most : std::min(int(s->second.variants.size()),most)) && p->forms.size()<kForms;++v) { p->forms.push_back({nullptr,v,{}}); if (s!=species_.end()) fit(p->forms.back(),s->second,kind,w); }
            p->count.push_back(int(p->forms.size())-p->first.back()); p->dead.push_back(-1);
            if (!p->count.back()) { error_="forest: too many kinds"; return false; }
        }
        // Here and there a conifer that died standing.
        for (std::size_t k=0;k<w.kinds.size();++k) if (planet::needled(w.kinds[k].model) && p->forms.size()+kPlanted*3<kForms) { Form f=p->forms[std::size_t(p->first[k])]; f.size.w=kDead; f.size.y*=.8f; p->dead[k]=int(p->forms.size()); p->forms.push_back(f); }
        parks(*p); lands_[body]=std::move(p); return true;
    }
    /// The light a body stands in, its block in scene axes; every frame before the main pass. Without it no trees are drawn.
    void light(int body, const Air& a) { if (const auto l=lands_.find(body); l!=lands_.end()) { l->second->air=a; l->second->year=a.block.season; } }
    void rest(gfx::Device& dev, int body) override { if (const auto i=lands_.find(body); i!=lands_.end()) { i->second->shutdown(dev); lands_.erase(i); if (lands_.empty()) strip(dev); } }
    /// The page has to bring models and pictures anew: no planet with a wood is near any more.
    std::function<void()> felled;
    bool stocked(const ForestPlan& plan) const { const auto& all=plan.wood.kinds; for (std::size_t i=0;i<all.size();++i) if (const std::string name(all[i].model); !has(name) && !(plan.wood.own && i && grown(name))) return false; return !all.empty(); }
    /// Models that come one by one, made on the spot (planet/Herbs.h).
    static bool grown(std::string_view name) { return name.starts_with("gen:"); }

    /// Tiles without trees yet. The answer is planet::growWood().
    void wants(std::vector<Want>& out) override { out.insert(out.end(),needs_.begin(),needs_.end()); needs_.clear(); }
    void give(gfx::Device&, int body, const planet::Tile& tile, const std::uint8_t* bytes, std::size_t size) override {
        const auto i=lands_.find(body); if (i==lands_.end()) return;
        Land& land=*i->second; Patch& p=land.patches[key(tile)]; p.planted=true; p.born=now_;
        double m[3]; if (size<sizeof m+sizeof(planet::Tree)) return;
        std::memcpy(m,bytes,sizeof m); p.grove.middle={m[0],m[1],m[2]}; p.grove.trees.resize((size-sizeof m)/sizeof(planet::Tree));
        std::memcpy(p.grove.trees.data(),bytes+sizeof m,p.grove.trees.size()*sizeof(planet::Tree)); p.fresh=true;
        if (planet::standLevel(tile.level,land.level)) {
            const bool far=tile.level==land.level-planet::kStandFar; const double wide=land.plan.wood.crownM*planet::kStandGap*1.5*(far ? 2 : 1);
            for (auto& t:p.grove.trees) {        // as kStandVs reads them: kind: width below zero; keep: 2 more on the farther level; model: the first form, 64 times the second and its share
                const auto form=[&](int k) { const auto i=std::min(std::size_t(k),land.count.size()-1); return land.first[i]+std::min(int(part(t.a*977.f)*float(land.count[i])),land.count[i]-1); };
                t.model=float(form(int(t.kind))+64*form(int(t.model)))+part(t.model); t.kind=-float(wide); t.keep+=far ? 2.f : 0.f;
                p.reach=std::max(p.reach,double(std::sqrt(t.x*t.x+t.y*t.y+t.z*t.z))+land.plan.wood.heightM+wide);
            }
            return;
        }
        shaped(land,p);
    }
    void again(int body, const planet::Tile* t) override { if (const auto i=lands_.find(body); i!=lands_.end()) for (auto& [k,p]:i->second->patches) if (!t || k==key(*t)) p.planted=false; }
    /// Trees that stand on no ground of the planet, as those of its islands (Isles.h). The list takes the place of the one before.
    void guests(int body, std::vector<planet::Grove> list) { if (const auto i=lands_.find(body); i!=lands_.end()) { i->second->coming=std::move(list); i->second->called=true; } }
    bool hosts(int body) const { const auto i=lands_.find(body); return i!=lands_.end() && (i->second->called || !i->second->aloft.empty()); }
    void town(ForestTown t) { town_=std::move(t); }
    /// Feet and trunks that lay plants of the floor and low shrubs down; null: nobody does.
    const Trample* trample=nullptr;
    /// Open ground for a camera that stands: no trunk within r metres of the line from a to b, metres from the centre of the body. The list takes the place of the one before.
    struct Glade { Vec a, b; double r=0; };
    void glade(int body, std::vector<Glade> list) {
        const auto touch=[&] { const auto i=lands_.find(gladeOf_); if (i==lands_.end()) return; for (auto& [k,p]:i->second->patches) if (std::any_of(glades_.begin(),glades_.end(),[&](const Glade& g) { return apart(g,p.grove.middle)<g.r+p.reach; })) p.town=0; };
        touch(); gladeOf_=body; glades_=std::move(list); touch();
    }
    /// Whether a crown stands between the eye and a place, both metres from the centre of the body. Only what is near the eye can hide a whole animal.
    bool hides(int body, Vec eye, Vec to) const {
        const auto i=lands_.find(body); if (i==lands_.end() || !i->second->drawn) return false;
        const Land& l=*i->second; const Vec way=to-eye, up=planet::normalize(eye); const double all=planet::length(way), far=std::min(all,150.); if (all<1) return false;
        const Vec d=way*(1/all);
        for (const auto& s:l.shown) {
            if (s.d>far) break;
            for (const auto& t:s.patch->grove.trees) {
                if (planet::storeyOf(t.age)>1) continue;
                const Form& form=l.forms[std::size_t(t.model)]; const Shape own=shape(t,form.low()); const bool street=t.keep>=kStreet; const double H=street ? t.keep-kStreet : form.size.x*own.high, W=street ? t.age*10 : form.size.y*own.wide;
                const Vec crown=s.patch->grove.middle+Vec{t.x,t.y,t.z}+up*(H*.65)-eye; const double along=std::clamp(planet::dot(crown,d),0.,all-1); if (along>far) continue;
                const Vec off=crown-d*along; const double high=planet::dot(off,up), side=planet::length(off-up*high);
                if (std::hypot(side/std::max(W*.75,.1),high/std::max(H*.33,.1))<1) return true;
            }
        }
        return false;
    }
    /// A plant by the outline of its model, stood across the way one looks; from above, where that is an edge, by its trunk and the ball of its crown, as hides() has it.
    double told(int body, Vec eye, Vec dir, double far, Told& out) const override {
        const auto i=lands_.find(body); if (i==lands_.end() || !i->second->drawn || i->second->forms.empty()) return -1; const Land& l=*i->second; const Vec up=planet::normalize(eye); const auto dot=[](Vec a, Vec b) { return planet::dot(a,b); };
        double best=std::min(far,4000.); const planet::Tree* hit=nullptr; double high=0, wide=0;
        for (const auto& s:l.shown) {
            if (s.d>best) break; if (s.patch->planted) { const Vec c=s.patch->grove.middle-eye; const double along=planet::dot(c,dir), r=s.patch->reach+60; if (s.patch->reach>0 && planet::dot(c,c)-along*along>r*r) continue; }
            for (const auto& t:s.patch->grove.trees) {
                if (t.model<0 || std::size_t(t.model)>=l.forms.size()) continue; const Vec foot=s.patch->grove.middle+Vec{t.x,t.y,t.z}, off=foot-eye; const double along=planet::dot(off,dir); if (along<-40 || along>best+40) continue;
                const Form& form=l.forms[std::size_t(t.model)]; const Shape own=shape(t,form.low()); const bool street=t.keep>=kStreet, low=planet::storeyOf(t.age)>0; const double H=street ? t.keep-kStreet : form.size.x*own.high, W=street ? t.age*10 : form.size.y*own.wide; if (planet::dot(off,off)-along*along>(H+W)*(H+W)*1.2) continue;
                // A thing a few pixels wide is pressed with a finger as well as a wide one.
                const double slack=std::max(along,0.)*.004, crown=balloon(eye,dir,foot+up*(H*(low ? .5 : .65)),up,std::max(W*(low ? .85 : .75),slack),std::max(H*(low ? .5 : .33),slack),dot), stem=post(eye,dir,foot,up,std::max(low ? .02 : H*.02,slack),H*.6,dot);
                double flat=-1; const Vec level=dir-up*planet::dot(dir,up); const double bent=planet::dot(level,level);
                if (form.species && bent>.09) if (const double q=planet::dot(off,level)/bent;q>0 && q<best) { const Vec p=dir*q-off; const double y=planet::dot(p,up), x=planet::length(p-up*y); const auto& side=form.species->variants[std::size_t(form.variant)].side; for (const double e:{x,-x}) if (W>0 && H>0 && side.covers(e/W,y/H,slack/std::max(W,H))) flat=q; }
                for (const double q:{crown,stem,flat}) if (q>0 && q<best) { best=q; hit=&t; high=H; wide=W; }
            }
        }
        if (!hit) return -1; const auto& t=*hit; const bool street=t.keep>=kStreet; const int form=int(t.model); std::string_view name; const planet::WoodKind* kind=nullptr; bool dead=false;
        for (std::size_t p=0;p<kPlanted;++p) if (l.park[p]>=0 && form>=l.park[p] && form<l.park[p]+l.parked[p]) name=kPark[p].model;
        if (name.empty()) for (std::size_t k=0;k<l.plan.wood.kinds.size() && k<l.first.size();++k) if ((form>=l.first[k] && form<l.first[k]+l.count[k]) || (k<l.dead.size() && l.dead[k]==form)) { kind=&l.plan.wood.kinds[k]; name=kind->model; dead=k<l.dead.size() && l.dead[k]==form; }
        out=Told("plant"); out.text("model",name).number("high",high).number("wide",2*wide).number("storey",planet::storeyOf(t.age)).yes("street",street).yes("dead",dead).yes("sapling",t.age<0 && !planet::storeyOf(t.age)).yes("bare",bald(l.forms[std::size_t(form)],l) && !dead);
        if (!street && !planet::storeyOf(t.age)) out.number("grown",std::clamp(double(t.age),0.,1.)).number("lone",1-std::clamp(double(t.keep),0.,1.));
        if (kind) { double sum=0; for (const auto& k:l.plan.wood.kinds) if (k.storey==kind->storey) sum+=k.share; out.number("share",sum>0 ? kind->share/sum : NAN).number("from",kind->from).number("full",kind->full).number("fade",kind->fade).number("to",kind->to).yes("yearly",kind->yearly).number("open",kind->open).yes("bush",kind->bush); }
        if (const auto* s=l.forms[std::size_t(form)].species) { const auto& side=s->variants[std::size_t(l.forms[std::size_t(form)].variant)].side; out.side(side,side.wide()*wide,side.tall()*high); }
        return best;
    }
    /// Trunks, not bushes nor what grows on the floor: those bend or are stepped through.
    void stands(int body, Vec at, double reach, double least, std::vector<Boulder>& out) const override {
        const auto i=lands_.find(body); if (i==lands_.end()) return; const Land& l=*i->second; if (l.forms.empty() || l.count.empty()) return;
        for (const auto& [k,p]:l.patches) { if (!p.planted || p.grove.trees.empty() || planet::length(p.grove.middle-at)>reach+std::max(p.reach,300.)) continue;
            for (const auto& t:p.grove.trees) {
                if (t.kind<0 || t.age<0 || planet::storeyOf(t.age)) continue; const Vec foot=p.grove.middle+Vec{t.x,t.y,t.z}; if (planet::length(foot-at)>reach+2) continue; const bool street=t.keep>=kStreet;
                if (!street && l.plan.wood.kinds[std::min(std::size_t(t.kind),l.count.size()-1)].bush) continue; const std::size_t f=std::min(std::size_t(std::max(t.model,0.f)),l.forms.size()-1); const double H=street ? t.keep-kStreet : l.forms[f].size.x*shape(t,l.forms[f].low()).high; if (H<1.5 || H<least) continue;
                out.push_back({foot,std::clamp(H*.022,.06,1.2),H}); } }
    }
    /// For stills: nothing grows in, everything stands at once.
    void instant(bool on) { instant_=on; }
    /// For a caller with a shadow map of its own: metres round the eye that it covers. Farther a tree shades itself.
    void shadowReach(double metres) { fixed_=metres; }

    int ahead(gfx::Device&, const Frame& f, std::vector<Want>& out) override {
        Land* l=find(f); if (!l || f.altitude<-20) return 0; const double crown=l->plan.wood.crownM, zoom=std::exchange(l->zoom,std::clamp(f.camera.proj(1,false).at(1,1)*f.height/2300.0,.5,2.5)), near=std::min(l->zoom,1.5), cards=std::clamp(f.altitude*2.8,q_.cards*crown*near,q_.high*crown*near);
        if (f.altitude>cards) { l->zoom=zoom; return 0; }
        l->comes=now_;          // the cards are taken on the way
        auto shown=std::move(l->shown), far=std::move(l->far); auto needs=std::move(needs_); l->shown.clear(); l->far.clear(); needs_.clear(); const auto was=std::tuple(l->share,l->farShare,all_,floor_); tally_=0;
        choose(*l,f,cards); out.insert(out.end(),needs_.begin(),needs_.end());
        l->shown=std::move(shown); l->far=std::move(far); needs_=std::move(needs); l->zoom=zoom; std::tie(l->share,l->farShare,all_,floor_)=was; return tally_;
    }
    void prepare(gfx::Device& dev, const Frame& f) override {
        Land* l=find(f); if (!l) return; if (l->called) receive(*l);
        // The dither between two models is for a camera that goes. Where it stands every tree and every leaf comes to one of them, or a grid of dots would stay in the picture.
        band_=instant_ ? 0 : planet::length(f.eye-stood)>.002 ? std::min(1.f,band_+float(f.dt)*4) : std::max(0.f,band_-float(f.dt)*1.25f); stood=f.eye; part_=instant_ ? share_ : part_+std::clamp(share_-part_,-.6*f.dt,.6*f.dt);
        now_=l->at=f.seconds; l->drawn=false; l->shown.clear(); l->far.clear(); l->runs.clear(); l->castRuns.clear(); l->share=1;
        const double crown=l->plan.wood.crownM, wide=f.camera.proj(1,false).at(1,1);
        const double among=4.5*crown, own=f.altitude*2.6;                    // 2.6: what World.cpp gives the map over open ground
        wide_=fixed_<=0 && own<among; shadowReach_=fixed_>0 ? fixed_ : std::max(own,among);
        l->zoom=std::clamp(wide*f.height/2300.0,.5,2.5);                    // a long lens and a large picture bring trees nearer
        const double near=std::min(l->zoom,1.5), cards=std::clamp(f.altitude*2.8,q_.cards*crown*near,q_.high*crown*near), early=std::max(cards,q_.high*crown*near)*1.6;    // the cards are taken on the way down, a form a frame, to be there when they are needed
        std::fill(l->ground,l->ground+2,float4{-2,-1,0,0});
        const bool under=f.altitude<-20;
        // Cards are pictures of the models: fewer leaves, other pictures. In fifths, and not while somebody still turns the year.
        if (const float bare=std::round(l->year.z*5)/5; bare==l->wantBare) l->turned=now_; else if (instant_ || !l->shot || now_-l->turned>.4) l->wantBare=bare;
        if ((f.altitude<early || now_-l->comes<1) && !under) { l->near=now_; bake(dev,*l); }
        else if (now_-l->near>30) l->forget(dev);        // the cards are 180 MB: they go when the eye has been far from trees, or under the sea, for a while
        l->stands[0]=q_.stands[0]*crown*std::min(l->zoom,1.5); l->stands[1]=q_.stands[1]*crown*std::min(l->zoom,1.5);
        if (f.altitude>cards || under) { block(*l,f,cards); ground(*l,f,0); return; }
        choose(*l,f,cards);
        if (!l->shot) {        // the ground keeps the colour of the wood until there are cards; the tiles are on their way meanwhile
            l->share=std::min(l->share,.5*l->shoot.part()); l->shown.clear(); block(*l,f,cards); ground(*l,f,cards); return;
        }
        settle(*l,f); fill(dev,*l,f); block(*l,f,cards); ground(*l,f,cards); list(dev,*l,f,cards); l->drawn=true;
        const double late=now_-(l->patches.size()>700 ? 4 : 20);
        for (auto i=l->patches.begin();i!=l->patches.end();) {
            if (i->second.seen<late && (i->second.planted || i->second.seen<now_-60)) { l->pool.give(i->second); i=l->patches.erase(i); } else ++i;
        }
    }
    void shadow(gfx::Device& dev, const Frame& f) override {
        Land* l=find(f); if (!l || !l->drawn || f.column.moving || (!f.column.pages && f.column.half<1e299 && f.column.half>shadowReach_*1.3)) return;     // the widest map: the ground has its own shade there
        Block b=l->block; std::memcpy(b.clip,f.sunClip.m,sizeof b.clip); b.face=f.column.lamp ? pack(f.column.to*-1) : b.sun; b.face.w=1;
        if (f.column.pages) b.turn[2].w=0;              // pieces drawn at different times have to fit: no wind
        const int k=f.column.level; const bool own=!f.column.pages && f.column.half<1e299 && !f.column.lamp && k<4 && (l->sorted>>k&1);
        draw(dev,f,*l,b,own ? l->mapRuns[k] : l->castRuns,modelCast_,cardCast_,true);
    }
    void casts(const Frame& f, Casts& out) override {
        Land* l=find(f); if (!l || !l->drawn) return;
        if (const float bare=std::round(l->year.z*10)/10; bare!=l->castBare) { l->castBare=bare; for (auto& [k,p]:l->patches) p.cast=false; }      // leaves have fallen or come
        if (l->list.late) return;                                           // the kept shadows hear of a tile when the list has it
        for (const auto& s:l->shown) {
            auto& p=*const_cast<Patch*>(s.patch); if (s.d>shadowReach_) { p.cast=false; continue; }
            const bool grows=!instant_ && now_-p.born<.7; if (p.cast && !grows) continue;
            p.cast=true; out.changed.push_back({p.grove.middle,p.reach+l->plan.wood.heightM*1.5});
        }
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        Land* l=find(f); if (!l || !l->drawn || !l->air.sheets) return;
        Block b=l->block; clip(b,f); draw(dev,f,*l,b,l->runs,model_,card_,false);          // the camera trembles between prepare() and here
    }
    double brush(int body, Vec eye, double seconds) const override {
        return beside_!=body ? 1e300 : std::min(close_.any() ? close_.nearest(eye-besideEye_,besideEye_,seconds) : 1e300,leaf_<1e300 ? std::max(leaf_-planet::length(eye-besideEye_)-.004,0.) : 1e300); }
    double ready() const override { double s=1; for (const auto& [i,l]:lands_) if (l->at==now_) s=std::min({s,l->farShare,l->shoot.on && l->shot ? std::min(l->share,.98+.019*l->shoot.part()) : l->share}); return s; }     // a still picture goes on being drawn while the share grows
    /// Among trees the sun's map covers the nearest ones, however low the eye is.
    void light(aiverse::render::Renderer3D& r, const Frame& f) override {
        const Land* l=find(f); if (!l || !l->drawn || !wide_) return;
        const auto v=f.camera.view(); const float s=float(shadowReach_/f.unit), y=float(-f.altitude/f.unit), h=float(l->plan.wood.heightM*1.7/f.unit), n=std::max(std::hypot(v.at(2,0),v.at(2,2)),1e-3f);
        const float3 mid{-v.at(2,0)/n*s*.45f,y,-v.at(2,2)/n*s*.45f};
        r.setShadowBounds(mid-float3{s,h,s},mid+float3{s,h,s});
    }
    /// How large the picture of a card that is behind is drawn (Tempo::share()): needles with bodies of their own come only from as near as so many pixels show them, and as many fewer of them.
    void share(double k) { share_=k; }
    const std::string& error() const { return error_; }
    int trees() const { return drawnModels_; }
    /// Triangles of the models in sight; cards, shoots and shadows come on top.
    std::size_t triangles() const { return drawnTriangles_; }
    int cards() const { return drawnCards_; }

    /// The wood in the ground's own shader, for the constants in block `slot`; bindGround() sets them.
    ///   void woodGround(vec3 p, vec3 up, vec3 view, float trees, inout vec3 colour, inout vec3 normal)
    /// p: metres from the eye, view: to the eye, all in the body's axes; trees: Cover::trees / 255; colour: linear reflectance.
    static std::string groundGlsl(int slot) { return "layout(std140) uniform U"+std::to_string(slot)+kGround; }
    static void bindGround(gfx::Device& dev, const Forest* forest, int body, int slot) {
        static constexpr GroundBlock none{}; const GroundBlock* b=&none;
        if (forest) if (const auto i=forest->lands_.find(body); i!=forest->lands_.end()) b=&i->second->land;
        dev.setUniforms(slot,b,sizeof *b);
    }

    /// The constants the layer's own shaders share, block U4, for a caller that draws beside it in the same axes.
    static std::string kShared() { return kWood; }
    void bindShared(gfx::Device& dev, const Frame& f, int body, bool sunward) const {
        const auto i=lands_.find(body); if (i==lands_.end()) return;
        Block b=i->second->block; if (sunward) std::memcpy(b.clip,f.sunClip.m,sizeof b.clip); dev.setUniforms(4,&b,sizeof b);
    }

    void shutdown(gfx::Device& dev) override {
        for (auto& [i,l]:lands_) l->shutdown(dev);
        lands_.clear(); felled={}; strip(dev);
        close_.shutdown(dev); for (auto& b:picked_) if (b.valid()) { dev.destroyBuffer(b); b={}; }
        if (shoots_.valid()) dev.destroyPipeline(shoots_); shoots_={};
        for (auto* s:{&model_,&modelCast_,&card_,&cardCast_,&snap_}) s->shutdown(dev);
        hollow_.shutdown(dev); half_.shutdown(dev);
    }

private:
    bool spoilt(const std::string& name) { error_="forest: "+name+" is not a model of tools/plants/pack.py"; return false; }
    void strip(gfx::Device& dev) {
        if (species_.empty() && pictures_.empty()) return;
        for (auto& [n,t]:pictures_) world::drop(dev,t);
        for (auto& [n,s]:species_) fell(dev,s);
        stood_.clear(); species_.clear(); pictures_.clear(); if (felled) felled();
    }
    static constexpr std::size_t kForms=64;
    static constexpr float kDead=9;                                         // the hue of a form that died: no needles, silver wood
    /// Trees that people plant. Metres of a grown one in a street: height, radius of the crown.
    struct Park { std::string_view model; float high, wide, tint, hue; };
    enum Planted { Linden, Maple, Plane, Chestnut, Poplar, Birch, BlueSpruce, kPlanted };
    static constexpr std::array<Park,kPlanted> kPark{{{"linden",13,4.3f,1,.05f},{"maple",12,4.8f,1.08f,.08f},{"plane",17,5.8f,1.05f,.12f},{"chestnut",14,5.4f,.86f,0},{"poplar",21,2,.95f,.04f},{"silver-birch",14,2.9f,1.15f,.15f},{"blue-spruce",12,2.6f,.92f,-.85f}}};
    /// Shares of the broad trees in the streets of a place, in hundredths; the rest are oaks of the wood.
    using Mix=std::array<int,kPlanted>;
    static Mix mix(double lat, double lon) {
        const double l=std::fabs(lat);
        if (l<26) return {};
        if (lat<0) return {0,15,50,0,15,0,0};
        if (lon<-30) return {24,36,30,0,0,0,0};                             // North America
        if (lat>54 || (lat>44 && lon>22)) return {44,28,0,0,6,14,0};       // the north and the east of Europe, Siberia
        if (lon>95) return {15,20,55,0,10,0,0};                             // the east of Asia
        if (lat<42) return {16,0,50,0,14,0,0};                              // round the Mediterranean and east of it
        return {22,13,45,20,0,0,0};                                         // the west and the middle of Europe
    }
    static constexpr int kSides=8, kRises=3, kInRow=512, kMost=4096;       // trees in a row of a data texture; rows
    struct Vertex { float at[4], uv[2]; std::uint8_t normal[4], top[4]; };  // at.w: phase of the spray, +2 on leaves
    struct Mesh { gfx::BufferHandle vertices, indices; std::uint32_t count=0; };
    /// What Closeup.h stands on: corners of the cards (below left and right, above left and right) and of the bark, shares of height and crown.
    struct Twig { float at[4][3], hang[3], bow[3][3]; float phase, sway[2], open; int cell; bool turned; };
    struct Skin { float at[3], normal[3], open, radius, turn[2], along; };
    /// Wood the meshes leave out, from tools/plants/wood.cpp: strands of points, 5 mm, radius 0.1 mm. Limbs join the finest mesh, shoots are a mesh of their own.
    struct Ball { float3 at; float r; };
    struct Wooden { float step=.005f, thick=1e-4f, tile=0; std::vector<std::uint8_t> strands; std::vector<std::array<std::int16_t,4>> points; std::size_t limbs=0; };
    struct Lump { std::size_t first, count; bool thin; };                   // of faces, to pass by the far ones
    struct Leafage { std::vector<float3> at; std::vector<std::uint16_t> faces; std::vector<Ball> lumps; };      // of a plant with pictures of its own: triangles, metres; a ball for every kLump of them
    static constexpr std::size_t kLump=48;
    struct Variant { double height=1, crown=1, bark=1, low=0; Outline side; std::vector<std::array<float,3>> bole; bool palm=false; Leafage leafage; Mesh level[3], shoots, half, few; std::vector<Twig> twigs; std::vector<Skin> skin; std::vector<std::uint32_t> faces; std::vector<Lump> lumps; Wooden wood; std::size_t stalks=0, thin=~std::size_t(0); bool dressed=false; double touched=0; };      // bole: the middle of the trunk and its radius as shares of the crown, from the ground to half of the height; dressed: what Closeup.h stands on is here; the faces from `stalks` on are leaf stalks and nuts of a palm
    struct Species { std::vector<Variant> variants; gfx::TextureHandle skin[4]; Closeup::Leaves leaves; int rind=0; bool sheds=false, needles=false, own=false, leafy=false; float tile=1, depth=0, glow[2]{}; float4 coat[2]{{1,0,0,0},{}}; };      // sheds: bare in winter; needles: a conifer; coat: the block U3 of Closeup::kOwnBark
    /// Trees that shed their leaves in the cold. Those of hot countries never meet it (planet/Season.h).
    static bool sheds(std::string_view n) { for (const std::string_view k:{"oak","elder","birch","shrub","linden","maple","plane","chestnut","poplar","silver-birch"}) if (n==k) return true; return false; }
    struct Stood { const Variant* variant=nullptr; std::array<float,7> key{}; long used=0; std::vector<float3> skin, way; std::vector<Ball> twigs, faces, lumps; mutable std::vector<Ball> leaves; };      // near(): a tree in metres round its own foot
    struct Form { const Species* species; int variant; float4 size; bool posed=false; float low() const { return species ? float(species->variants[std::size_t(variant)].low) : 0.f; } };      // posed: its cards are there; asked of plants that come one by one
    /// What of a tree's distances does not change: nearer() over its own share, and shorter() as max(far, floor * reach / floor_).
    struct Way { float near, far, floor; };
    struct Patch { planet::Grove grove; std::vector<planet::Tree> whole, later; unsigned town=0; int row=-1, rows=0; std::size_t grown=0, stay=0; double reach=0, seen=0, born=0, view=-1e9; bool planted=false, fresh=false, cast=false; std::vector<Way> ways; unsigned sized=0; };     // ways: of each tree while it is in the pool, by the sizes of the forms numbered `sized`; later: trees whose model is on its way; cast: the kept shadows know of it
    struct Run { int form, level; std::uint32_t first, count; };
    struct Block { float clip[16]; float4 turn[3], eye, up, sun, face, leaf, bark, reach, more, forms[kForms], low[kForms/4], year{}, shed[kForms/4]{}, small[kForms/4]{}, floor{}; };
    struct GroundBlock { float4 leaf{}, bark{}, reach{-2,-1,0,0}, cell[3]{}, part[3]{}; };
    struct Shown { const Patch* patch; double d; bool seen; };
    /// The trees of all tiles in one texture, a tile from the start of a row; `places` says for every row where the middle of its tile is from the eye.
    struct Pool {
        gfx::TextureHandle trees, places; int rows=0; std::map<int,int> free; std::vector<float4> at; unsigned lost=0;      // free: first row and how many; lost: grows when rows are taken back
        void give(Patch& p) { if (p.row>=0) give(p.row,p.rows); p.row=-1; p.rows=0; }
        void give(int row, int n) {
            auto i=free.emplace(row,n).first; ++lost;
            if (const auto k=std::next(i); k!=free.end() && k->first==i->first+i->second) { i->second+=k->second; free.erase(k); }
            if (i!=free.begin()) if (const auto k=std::prev(i); k->first+k->second==i->first) { k->second+=i->second; free.erase(i); }
        }
        int take(int n) { for (auto i=free.begin();i!=free.end();++i) if (i->second>=n) { const int row=i->first, left=i->second-n; free.erase(i); if (left) free[row+n]=left; return row; } return -1; }
        void drop(gfx::Device& dev) { world::drop(dev,trees); world::drop(dev,places); rows=0; free.clear(); at.clear(); ++lost; }
    };
    /// What the list of corners was made for. `casters`: of each near tile the corners of its trees.
    struct List {
        struct Part { Vec middle; double reach; std::uint32_t first, count; };
        Vec eye, look; double slack=0, cards=0; std::uint64_t what=0; float lens=0, wide=0; std::uint32_t first=0, count=0; std::vector<Part> casters;
        struct Tile { Vec middle; double born; int row, rows; }; std::vector<Tile> tiles; unsigned lost=0; double made=-1e9; bool late=false;      // the tiles it was made of; Pool::lost of then; when; late: it waits with what has come since
    };
    static constexpr int kMips=5;
    /// Cards being taken: the two sheets to come and, of the size of one form's pictures, what they pass through.
    struct Shoot {
        bool on=false; std::size_t next=0, forms=0; int cols=2, rows=kRises; double since=0; float bare=0;
        gfx::TextureHandle skin, shape, colour, bend, depth, fine[2][kMips];
        double part() const { return on && forms ? double(next)/double(forms) : 0; }
        void clear(gfx::Device& dev) { for (auto* t:{&colour,&bend,&depth}) world::drop(dev,*t); for (auto& f:fine) for (auto& t:f) world::drop(dev,t); on=false; next=forms=0; }
        void stop(gfx::Device& dev) { world::drop(dev,skin); world::drop(dev,shape); clear(dev); }
    };
    struct Land {
        ForestPlan plan; std::vector<Form> forms; std::vector<float> sizes; unsigned sized=1; std::vector<int> first, count, dead; int level=0;      // dead: the form of a kind that died standing, -1: none; level: planet::woodLevel(); sizes: smaller() of every form, `sized` counts their changes
        std::unordered_map<std::uint64_t,Patch> patches; std::vector<Patch> aloft; std::vector<planet::Grove> coming; bool called=false; std::vector<Shown> shown, far; Pool pool; List list; double stands[2]{}, farShare=1; std::vector<Run> runs, castRuns, mapRuns[4]; unsigned sorted=0;       // mapRuns: those that stand in one of the nested maps, for the maps in `sorted`
        struct RindRun { const Form* form; int first, count; bool fine, green, thin; }; std::vector<RindRun> rinds; float leaves=0, needles=0, rind=0, round=0;      // Closeup.h: metres to which it comes in this frame
        Air air; gfx::TextureHandle skin, shape, trees; int room=0; std::vector<std::uint8_t> sent;
        Block block{}; GroundBlock land; float4 ground[2]; double share=1, zoom=1; double at=-1, near=0, comes=-1e9; bool drawn=false, joined=false; Patch street;      // comes: when a flight to a place among its trees was last under way
        float4 year{}; float bakedBare=0, wantBare=0, castBare=0; double turned=0;      // the season (Air::block); the share of fallen leaves the cards were made with and that of the next ones; when it became another
        std::array<int,kPlanted> park=[] { std::array<int,kPlanted> a; a.fill(-1); return a; }(), parked{}; unsigned wanted=0; double since=-1; bool asks=false, waits=false; std::vector<ForestTown::Stem> stems; double stemmed=-1e9; bool budding=false; Vec streetEye;      // forms of the planted trees, how many of each, which are needed
        std::size_t shot=0; int cols=2, rows=kRises; Shoot shoot;           // forms on the sheets `skin` and `shape`, and how they lie there; planted trees that came later wait for the next ones
        bool posed(std::size_t park_) const { return park[park_]>=0 && std::size_t(park[park_]+parked[park_])<=shot; }
        void forget(gfx::Device& dev) { shoot.stop(dev); world::drop(dev,skin); world::drop(dev,shape); shot=0; }
        void shutdown(gfx::Device& dev) { patches.clear(); aloft.clear(); street.row=-1; pool.drop(dev); forget(dev); world::drop(dev,trees); }
    };
    struct Shader {
        gfx::ShaderHandle shader; gfx::PipelineHandle pipe; std::string v, f;
        bool init(gfx::Device& dev, const char* label, std::string vs, std::string fs, gfx::PipelineDesc p, std::string& error) {
            v=std::move(vs); f=std::move(fs);
            gfx::ShaderDesc d; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.textureSlots=16; d.uniformSlots=7; d.label=label; shader=dev.createShader(d);
            if (shader.valid()) { p.shader=shader; p.label=label; pipe=dev.createPipeline(p); }
            if (!pipe.valid()) error=std::string(label)+": "+dev.lastError();
            return pipe.valid();
        }
        void shutdown(gfx::Device& dev) { if (pipe.valid()) dev.destroyPipeline(pipe); if (shader.valid()) dev.destroyShader(shader); pipe={}; shader={}; }
    };

    /// Which model each tree has, and how far they stand from the middle.
    void shaped(const Land& land, Patch& p) const {
        p.fresh=true; if (q_.half) std::erase_if(p.grove.trees,[](const planet::Tree& t) { return planet::storeyOf(t.age)>1 && !planet::woodStays(t.a); });
        for (auto& t:p.grove.trees) {
            const std::size_t k=std::min(std::size_t(planet::kindOf(t)),land.count.size()-1); const float own=t.a*977.f;
            t.model=float(land.first[k]+std::min(int((own-std::floor(own))*float(land.count[k])),land.count[k]-1));
            if (land.dead[k]>=0 && t.age>.25f && part(t.a*389.3f)<.022f) t.model=float(land.dead[k]);
            p.reach=std::max(p.reach,double(std::sqrt(t.x*t.x+t.y*t.y+t.z*t.z))+(planet::storeyOf(t.age)>1 ? 2 : land.plan.wood.heightM));
        }
        if (land.plan.wood.own) std::erase_if(p.grove.trees,[&](const planet::Tree& t) { const bool waits=!land.forms[std::size_t(t.model)].posed; if (waits) p.later.push_back(t); return waits; });
    }
    /// A tree keeps its proportions, give or take a third for the planet's crown; a plant with a height of its own keeps them as they are.
    static void fit(Form& f, const Species& s, const planet::WoodKind& kind, const planet::Wood& w) {
        f.species=&s; f.variant=std::min(f.variant,int(s.variants.size())-1); const auto& a=s.variants[std::size_t(f.variant)];
        const double high=kind.metres>0 ? kind.metres : w.heightM*kind.tall, own=high*a.crown/a.height, wish=w.crownM*.54*kind.wide;
        const double wide=kind.bush || kind.metres>0 ? own : std::clamp(std::sqrt(own*wish),own*.75,own*1.35);
        f.size={float(high),float(wide),float(kind.tint),float(kind.hue)};
    }
    /// Plants that have come since: bake() takes their cards with all the others, and then they stand (posed()).
    void join(Land& l) {
        if (!l.plan.wood.own) return; const auto& w=l.plan.wood;
        for (std::size_t k=0;k<w.kinds.size();++k) { const auto s=species_.find(std::string(w.kinds[k].model)); if (s!=species_.end()) for (int v=0;v<l.count[k];++v) if (auto& f=l.forms[std::size_t(l.first[k]+v)]; !f.species) { fit(f,s->second,w.kinds[k],w); l.joined=true; } }
    }
    void posed(Land& l) const {
        if (!l.plan.wood.own) return; for (auto& f:l.forms) f.posed=f.species!=nullptr;
        const auto call=[&](Patch& p) { if (p.later.empty()) return; auto more=std::move(p.later); p.later.clear(); if (!p.whole.empty()) { p.grove.trees=std::move(p.whole); p.whole.clear(); } p.grove.trees.insert(p.grove.trees.end(),more.begin(),more.end()); shaped(l,p); p.town=0; p.cast=false; };
        for (auto& [k,p]:l.patches) call(p); for (auto& p:l.aloft) call(p);
    }
    static std::uint64_t key(const planet::Tile& t) { return std::uint64_t(t.x)<<36|std::uint64_t(t.y)<<8|std::uint64_t(t.level)<<3|std::uint64_t(t.face); }
    Land* find(const Frame& f) { const auto i=lands_.find(f.body); return i==lands_.end() || f.pixels<200 ? nullptr : i->second.get(); }
    bool full(gfx::Device& dev, Program& p, const char* label, Program::Desc d) { if (p.init(dev,label,std::move(d))) return true; error_=p.error(); return false; }

    static void fell(gfx::Device& dev, Species& s) {
        world::drop(dev,s.leaves.data);
        for (auto& v:s.variants) for (auto* m:{&v.level[0],&v.level[1],&v.level[2],&v.shoots,&v.half,&v.few}) { if (m->vertices.valid()) dev.destroyBuffer(m->vertices); if (m->indices.valid()) dev.destroyBuffer(m->indices); }
    }
    /// A species on its way: which mesh is next and where its bytes begin.
    struct Making { std::string bin; ForestModel model; Species out; std::vector<Wooden> wood; std::uint32_t next=0, count=0; std::size_t at=0; bool spare=false; unsigned dress=0; roots::Style roots; std::map<std::uint32_t,double> feet; };      // dress: the variants whose twigs and bark are wanted, nothing goes to the card; feet: radius of each trunk at the ground
    std::map<std::string,Making> makes_;
    struct Wanted { unsigned variants=0; double asked=-1e9; }; std::map<std::string,Wanted> wanted_;
    static bool open(gfx::Device& dev, Making& k) {
        const auto* b=reinterpret_cast<const std::uint8_t*>(k.bin.data()); const std::size_t size=k.bin.size();
        const auto word=[&](std::size_t at) { std::uint32_t v; std::memcpy(&v,b+at,4); return v; };
        if (size<4) return false;
        const std::uint32_t n=word(0); constexpr std::size_t head=24; std::size_t at=4+n*head;
        if (n<1 || n>64 || at>size) return false;
        std::size_t tail=at; for (std::uint32_t i=0;i<n;++i) tail+=std::size_t(word(4+i*head+8))*28+std::size_t(word(4+i*head+12))*2;
        if (tail+44<=size && !std::memcmp(b+tail,"OWN2",4)) {
            float f[10]; std::memcpy(f,b+tail+4,40); tail+=44; k.out.own=true; k.out.tile=std::max(f[0],.001f); k.out.depth=f[1]; k.out.glow[0]=f[2]; k.out.glow[1]=f[3]; k.out.coat[0]={k.out.tile,f[1],f[4],f[5]}; k.out.coat[1]={f[6],f[7],f[8],0}; k.out.leafy=f[9]>.5f; k.wood=wooden(b+tail,size-tail); for (auto& w:k.wood) w.tile=k.out.tile;
        } else if (tail<size && Closeup::load(dev,b+tail,size-tail,k.out.leaves)) k.wood=wooden(b+tail+k.out.leaves.bytes,size-tail-k.out.leaves.bytes);
        if (k.dress) world::drop(dev,k.out.leaves.data);
        k.count=n; k.at=at; return true;
    }
    static bool mesh(gfx::Device& dev, Making& making) {
        const auto* b=reinterpret_cast<const std::uint8_t*>(making.bin.data()); const std::size_t size=making.bin.size(); constexpr std::size_t head=24; std::size_t& at=making.at; Species& out=making.out; auto& wood=making.wood;
        const auto word=[&](std::size_t at) { std::uint32_t v; std::memcpy(&v,b+at,4); return v; };
        const std::uint32_t i=making.next++;
        {
            const std::size_t h=4+i*head; const std::uint32_t v=word(h), l=word(h+4), nv=word(h+8), ni=word(h+12);
            const std::size_t bytes=std::size_t(nv)*28+std::size_t(ni)*2;
            if (v>7 || l>2 || nv>65535 || at+bytes>size) return false;
            if (making.dress && (l || !(making.dress>>v&1))) { at+=bytes; return true; }
            std::vector<std::uint8_t> raw(std::size_t(nv)*28); std::vector<std::uint16_t> index(ni);
            {
                const auto planes=[&](std::uint8_t* o, std::size_t count, std::size_t width) { for (std::size_t p=0;p<width;++p) { std::uint8_t a=0; for (std::size_t k=0;k<count;++k) { a=std::uint8_t(a+*(b+at+p*count+k)); o[k*width+p]=a; } } };
                planes(raw.data(),nv,28); at+=raw.size(); planes(reinterpret_cast<std::uint8_t*>(index.data()),ni,2); at-=raw.size();
                std::uint16_t a=0; for (auto& k:index) k=a=std::uint16_t(a+k);
            }
            at+=bytes;
            if (out.variants.size()<=v) out.variants.resize(v+1);
            Variant& w=out.variants[v]; w.height=word(h+16)/1000.0; w.crown=word(h+20)/1000.0; w.bark=1/2048.0;
            std::vector<Vertex> to(nv); std::vector<float> leaves;
            for (std::size_t k=0;k<nv;++k) {
                std::int16_t s[8]; std::uint16_t uv[2]; std::memcpy(s,&raw[k*28],16); std::memcpy(uv,&raw[k*28+16],4); Vertex& q=to[k];
                const double part[3]={w.crown,w.height,w.crown}; const bool leaf=s[7]>0;
                for (std::size_t a=0;a<3;++a) q.at[a]=float(s[a]/32767.0*2+s[4+a]/8192.0/part[a]);
                if (leaf) leaves.push_back(q.at[1]);
                q.at[3]=std::fabs(float(s[3])/32767.f)*.999f+(leaf ? 2.f : 0.f);
                for (std::size_t a=0;a<2;++a) q.uv[a]=float(leaf ? uv[a]/65535.0 : uv[a]*w.bark);
                for (std::size_t a=0;a<4;++a) { q.normal[a]=std::uint8_t(std::int8_t(raw[k*28+20+a])+128); q.top[a]=std::uint8_t(std::int8_t(raw[k*28+24+a])+128); }
            }
            if (l==1 && !leaves.empty()) { const auto tenth=leaves.begin()+std::ptrdiff_t(leaves.size()/14); std::nth_element(leaves.begin(),tenth,leaves.end()); w.low=std::clamp(double(*tenth),0.,.7); }
            if (l==0) { boled(to,index,w); w.side=Outline::of(index.size(),[&](std::size_t k) { const auto& q=to[index[k]].at; return std::array<double,2>{q[0],q[1]}; },0); }
            if (l<2 && !out.own) rooted(making,int(v),l==0,w,to,index);
            if (l==0) {
                if (v<wood.size()) { w.wood=std::move(wood[v]); auto more=to; auto wide=std::vector<std::uint32_t>(index.begin(),index.end()); tubes(w,0,w.wood.limbs,more,wide,nullptr); if (more.size()<65536) { to=std::move(more); index.assign(wide.begin(),wide.end()); } }
                if (out.own) skins(to,index,w); else close(to,index,w);
                if (making.spare) undress(w); else { lump(w,0); w.dressed=true; }
                if (making.dress) return true;
            }
            if (l==1) { w.half=halved(dev,to,index,w.palm,out.own,2); if (!w.palm) w.few=halved(dev,to,index,w.palm,out.own,4); }
            Mesh& mesh=w.level[l]; mesh.count=std::uint32_t(index.size());
            gfx::BufferDesc d; d.label="tree"; d.size=to.size()*sizeof(Vertex); d.data=to.data(); mesh.vertices=dev.createBuffer(d);
            d.type=gfx::BufferType::Index; d.size=index.size()*2; d.data=index.data(); mesh.indices=dev.createBuffer(d);
            if (!mesh.vertices.valid() || !mesh.indices.valid()) return false;
        }
        return true;
    }
    /// The same crown of half the sprays, each larger, for trees so far that nobody can tell: half the triangles.
    /// One spray of `of` stays, 2 or 4, and grows.
    static Mesh halved(gfx::Device& dev, const std::vector<Vertex>& v, const std::vector<std::uint16_t>& index, bool& palm, bool own, int of) {
        std::vector<int> root(v.size()); std::iota(root.begin(),root.end(),0);
        const auto top=[&](int i) { while (root[std::size_t(i)]!=i) i=root[std::size_t(i)]=root[std::size_t(root[std::size_t(i)])]; return i; };
        for (std::size_t i=0;i+2<index.size();i+=3) for (int k=1;k<3;++k) root[std::size_t(top(index[i+std::size_t(k)]))]=top(index[i]);
        struct Part { float middle[3]{}; int count=0; bool gone=false; }; std::map<int,Part> parts;
        for (std::size_t i=0;i<v.size();++i) if (v[i].at[3]>1.5f) { auto& p=parts[top(int(i))]; ++p.count; for (int a=0;a<3;++a) p.middle[a]+=v[i].at[a]; }
        // More than half of a palm are the round stalks of its fronds, thinner than a pixel from afar. Its third mesh has every leaf and
        // plain stalks: a third of the triangles and a fuller crown than half of the leaves would give.
        const int card=own ? 15 : 6; const auto small=[&](const Part& p) { return own ? p.count<=card : p.count==4 || p.count==6; };
        int stalks=0; for (const auto& [k,p]:parts) stalks+=p.count>card; if ((palm=stalks>8)) return {};
        // Neighbours in the file grow side by side: one of each two goes. Only true cards.
        int n=0; for (auto& [k,p]:parts) if (small(p)) p.gone=n++%of!=0;
        if (n<40) { if (of==2) palm=own; return {}; }
        const float wider=of==2 ? 1.36f : 1.8f; std::vector<Vertex> out; std::vector<std::uint16_t> ix, as(v.size(),65535);
        for (const auto i:index) {
            const auto part=v[i].at[3]>1.5f ? parts.find(top(int(i))) : parts.end(); if (part!=parts.end() && part->second.gone) continue;
            if (as[i]==65535) { as[i]=std::uint16_t(out.size()); auto q=v[i]; if (part!=parts.end() && small(part->second)) for (int a=0;a<3;++a) { const float m=part->second.middle[a]/float(part->second.count); q.at[a]=m+(q.at[a]-m)*wider; } out.push_back(q); }
            ix.push_back(as[i]);
        }
        Mesh m; m.count=std::uint32_t(ix.size()); if (ix.size()&1) ix.push_back(0); gfx::BufferDesc d; d.label="tree, thin"; d.size=out.size()*sizeof(Vertex); d.data=out.data(); m.vertices=dev.createBuffer(d);
        d.type=gfx::BufferType::Index; d.size=ix.size()*2; d.data=ix.data(); m.indices=dev.createBuffer(d); return m;
    }
    static std::vector<Wooden> wooden(const std::uint8_t* b, std::size_t size) {
        const auto word=[&](std::size_t at) { std::uint32_t v; std::memcpy(&v,b+at,4); return std::size_t(v); };
        const bool scaled=size>=16 && !std::memcmp(b,"WOO2",4); if (size<8 || (!scaled && std::memcmp(b,"WOOD",4)) || word(scaled ? 12 : 4)>8) return {};
        std::vector<Wooden> all(word(scaled ? 12 : 4)); std::size_t at=scaled ? 16 : 8; if (scaled) for (auto& w:all) { std::memcpy(&w.step,b+4,4); std::memcpy(&w.thick,b+8,4); }
        for (auto& w:all) {
            if (at+12>size) return {};
            const std::size_t limbs=word(at), strands=limbs+word(at+4), n=word(at+8); at+=12; if (strands>size || n>size || at+strands+n*7>size) return {};
            w.limbs=limbs; w.strands.assign(b+at,b+at+strands); at+=strands; w.points.resize(n); if (std::accumulate(w.strands.begin(),w.strands.end(),std::size_t(0))!=n) return {};
            std::vector<std::uint8_t> raw(n*8); for (std::size_t p=0;p<7;++p) { std::uint8_t a=0; for (std::size_t i=0;i<n;++i) raw[i*8+p]=a=std::uint8_t(a+b[at++]); }
            if (n) std::memcpy(w.points.data(),raw.data(),raw.size());
        }
        return all;
    }
    /// Where the trunk runs: cuts through the bark, each beside the one below it.
    static void boled(const std::vector<Vertex>& v, const std::vector<std::uint16_t>& index, Variant& w) {
        constexpr int n=48; std::vector<std::vector<std::array<double,3>>> cuts(n+1); for (std::size_t i=0;i+2<index.size();i+=3) { const Vertex* q[3]={&v[index[i]],&v[index[i+1]],&v[index[i+2]]}; if (q[0]->at[3]>1.5f) continue;
            const float lo=std::min({q[0]->at[1],q[1]->at[1],q[2]->at[1]}), hi=std::max({q[0]->at[1],q[1]->at[1],q[2]->at[1]}); for (int k=std::max(1,int(std::ceil(lo*2*n)));k<=n && k<=hi*2*n;++k) { const float y=float(k)/(2*n); double p[2][2]; int m=0; for (int e=0;e<3 && m<2;++e) { const auto &a=*q[e], &b=*q[(e+1)%3]; if ((a.at[1]<y)==(b.at[1]<y)) continue; const double t=(y-a.at[1])/(b.at[1]-a.at[1]); p[m][0]=a.at[0]+(b.at[0]-a.at[0])*t; p[m++][1]=a.at[2]+(b.at[2]-a.at[2])*t; } if (m==2) cuts[std::size_t(k)].push_back({(p[0][0]+p[1][0])/2,(p[0][1]+p[1][1])/2,std::hypot(p[0][0]-p[1][0],p[0][1]-p[1][1])}); } }
        w.bole.assign(n+1,{}); double x=0, z=0, r=.1; for (int k=1;k<=n;++k) { const double near=r*1.6+.008; for (int turn=0;turn<4;++turn) { double sx=0, sz=0, all=0, far=0; for (const auto& c:cuts[std::size_t(k)]) if (const double d=std::hypot(c[0]-x,c[1]-z);d<near) { sx+=c[0]*c[2]; sz+=c[1]*c[2]; all+=c[2]; far+=d*c[2]; } if (all<=0) break; x=sx/all; z=sz/all; r=far/all; } w.bole[std::size_t(k)]={float(x),float(z),float(r)}; }
        w.bole[0]=w.bole[1];
    }
    static std::array<double,3> boleAt(const Variant& w, double share) { const double q=std::clamp(share*2,0.,1.)*double(w.bole.size()-1); const auto i=std::min(std::size_t(q),w.bole.size()-2); const double t=q-double(i); std::array<double,3> o{}; for (std::size_t k=0;k<3;++k) o[k]=w.bole[i][k]*(1-t)+w.bole[i+1][k]*t; return o; }
    /// A stem as a tree of the wood; one that carries a house is the form whose trunk is as thick there as it was reckoned and runs straightest, moved so that it goes through the hole in the floor. False while no form is here.
    static bool stemmed(const Land& l, const ForestTown::Stem& s, Vec middle, planet::Tree& t) {
        const auto& all=l.plan.wood.kinds; const float a=float(planet::wood::hash(47,int(s.id),0,0)>>8)/16777216.f; const auto usable=[&](std::size_t k) { return k<l.count.size() && !all[k].bush && all[k].storey==0 && (all[k].metres>0 ? all[k].metres : l.plan.wood.heightM*all[k].tall)>.45*s.high; }; Vec foot=s.foot;
        const auto put=[&](std::size_t k, float age, float keep, float model) { const Vec d=foot-middle; t={float(d.x),float(d.y),float(d.z),a,age,float(k),keep,model}; return true; };
        if (!(s.floor>0)) { double sum=0; for (std::size_t k=0;k<all.size();++k) if (usable(k)) sum+=all[k].share; double left=part(a*613.f)*sum; for (std::size_t k=0;k<all.size();++k) if (usable(k) && (left-=all[k].share)<=0) { const int m=l.first[k]+std::min(int(part(a*977.f)*float(l.count[k])),l.count[k]-1); if (s.crown>0) return l.forms[std::size_t(m)].posed && put(k,float(s.crown*.05)*(.88f+.24f*part(a*211.f)),kStreet+float(s.high)*(.88f+.24f*part(a*337.f)),float(m)); return l.forms[std::size_t(m)].posed && put(k,.62f+.36f*part(a*211.f),.85f,float(m)); } return false; }
        double best=1e9, W=0; std::size_t kind=0; int form=-1; const double need=.5*s.girth*(1-s.floor/s.high);
        for (std::size_t k=0;k<all.size();++k) if (usable(k)) for (int v=0;v<l.count[k];++v) { const auto& f=l.forms[std::size_t(l.first[k]+v)]; if (!f.posed || !f.species) continue; const auto& w=f.species->variants[std::size_t(f.variant)]; if (w.bole.size()<2 || w.palm) continue; const auto up=boleAt(w,s.floor/s.high), low=boleAt(w,s.grip/s.high); if (!(up[2]>0)) continue;
            const double wish=need/(up[2]*f.size.y), k1=std::clamp(wish,.7,1.4), wide=f.size.y*k1, drift=std::hypot(up[0]-low[0],up[1]-low[1])*wide, bad=3*std::fabs(std::log(wish/k1))+.4*std::fabs(std::log(k1))+drift/need+.3*std::fabs(std::log(s.high/f.size.x))+.25*part(a*float(31+v*7+int(k)*13)); if (bad<best) { best=bad; W=wide; kind=k; form=l.first[k]+v; } }
        if (form<0) return false; const auto& f=l.forms[std::size_t(form)]; const auto c=boleAt(f.species->variants[std::size_t(f.variant)],s.floor/s.high); const Vec up=planet::normalize(foot), e=std::fabs(up.y)<.99 ? planet::normalize(Vec{up.z,0,-up.x}) : Vec{1,0,0}, g=planet::cross(up,e); const double turn=double(a)*39.7, C=std::cos(turn), S=std::sin(turn), y=s.floor/s.high; const Vec x=e*C+g*S, z=g*C-e*S;      // axes() of the shader
        foot=foot-x*(c[0]*W+.07*part(a*131.7f)*s.high*y*y)-z*(c[1]*W); return put(kind,float(W*.1),kStreet+float(s.high),float(form));
    }
    /// Roots for a model that came without them (Roots.h), as part of its mesh: with six sides near by, with four farther off.
    static void rooted(Making& m, int variant, bool fine, const Variant& w, std::vector<Vertex>& v, std::vector<std::uint16_t>& index) {
        if (!m.roots.count) return; auto [f,first]=m.feet.try_emplace(std::uint32_t(variant),0.);
        if (first) {        // the middle one of the distances of the bark just over the ground
            std::vector<double> r; for (const auto& q:v) if (const double y=q.at[1]*w.height; q.at[3]<1.5f && y>-.01*w.height && y<.05*w.height) if (const double d=std::hypot(q.at[0],q.at[2])*w.crown; d<.12*w.height) r.push_back(d);
            if (r.size()>5) { std::nth_element(r.begin(),r.begin()+std::ptrdiff_t(r.size()/2),r.end()); f->second=r[r.size()/2]; }
        }
        const int sides=fine ? 6 : 4; const std::size_t step=fine ? 1 : 2; const auto all=roots::grown(m.roots,f->second,w.height,variant*31+m.roots.count); const auto b=[](double k) { return std::uint8_t(std::lround(k*127)+128); };
        for (std::size_t s=0;s<all.size();++s) {
            std::vector<roots::Node> l; for (std::size_t i=0;i<all[s].size();i+=step) l.push_back(all[s][i]); if ((all[s].size()-1)%step) l.push_back(all[s].back());
            const std::size_t base=v.size(); if (base+l.size()*std::size_t(sides+1)>65000) return; double along=double(s)*.37;
            for (std::size_t i=0;i<l.size();++i) {
                const Vec d=planet::normalize(l[std::min(i+1,l.size()-1)].at-l[i ? i-1 : 0].at), x=planet::normalize(planet::cross(d,Vec{0,1,0})), z=planet::cross(x,d); if (i) along+=planet::length(l[i].at-l[i-1].at);
                for (int a=0;a<=sides;++a) {
                    const double t=6.283185307*(a%sides)/sides; const Vec o=x*std::cos(t)+z*std::sin(t), q=l[i].at+o*l[i].r; Vertex e;
                    e.at[0]=float(q.x/w.crown); e.at[1]=float(q.y/w.height); e.at[2]=float(q.z/w.crown); e.at[3]=float(s%97)/100.f; e.uv[0]=float(a)/float(sides); e.uv[1]=float(along*2.0833);
                    e.normal[0]=b(o.x); e.normal[1]=b(o.y); e.normal[2]=b(o.z); e.normal[3]=b(.42+.3*std::max(o.y,0.)); e.top[0]=b(d.x); e.top[1]=b(d.y); e.top[2]=b(d.z); e.top[3]=128; v.push_back(e);
                }
                if (i) for (int a=0;a<sides;++a) { const int q=int(base)+int(i-1)*(sides+1)+a, up=q+sides+1; for (const int k:{q,q+1,up,q+1,up+1,up}) index.push_back(std::uint16_t(k)); }
            }
        }
    }
    /// Strands `from`..`to` as tubes. skin: for Closeup.h too, which close() makes for the limbs.
    static void tubes(const Variant& w, std::size_t from, std::size_t to, std::vector<Vertex>& v, std::vector<std::uint32_t>& index, std::vector<Skin>* skin) {
        std::size_t p=0; for (std::size_t s=0;s<from;++s) p+=w.wood.strands[s];
        for (std::size_t s=from;s<to;++s) {
            const std::size_t n=w.wood.strands[s]; if (n<2) { p+=n; continue; }
            const auto at=[&](std::size_t i) { const auto& q=w.wood.points[p+i]; const double s=w.wood.step==.005f ? .005 : double(w.wood.step); return Vec{q[0]*s,q[1]*s,q[2]*s}; };
            const double fine=w.wood.tile>0 ? double(w.wood.thick) : 1e-4; const int sides=w.wood.points[p][3]*fine>.012 ? 4 : 3; const std::uint32_t base=std::uint32_t(v.size()); double along=double(s*37%101)*.03; Vec x{1,0,0};
            for (std::size_t i=0;i<n;++i) {
                const Vec c=at(i), d=planet::normalize(at(std::min(i+1,n-1))-at(i ? i-1 : 0)+Vec{0,1e-9,0}); const double r=w.wood.points[p+i][3]*fine;
                x=x-d*planet::dot(x,d); if (planet::length(x)<.1) x=planet::cross(d,std::fabs(d.x)<.8 ? Vec{1,0,0} : Vec{0,0,1}); x=planet::normalize(x); const Vec z=planet::cross(d,x); if (i) along+=planet::length(c-at(i-1));
                const double inside=std::min(1.,std::hypot(std::hypot(c.x,c.z)/w.crown,(c.y/w.height-.55)/.45)), open=.34+.5*inside*inside;
                for (int a=0;a<=sides;++a) {
                    const double t=6.283185307*(a%sides)/sides; const Vec o=x*std::cos(t)+z*std::sin(t), q=c+o*r; Vertex e; e.at[0]=float(q.x/w.crown); e.at[1]=float(q.y/w.height); e.at[2]=float(q.z/w.crown); e.at[3]=float(s%997)/1000.f;
                    e.uv[0]=float(a)/float(sides); e.uv[1]=float(along*2.0833); if (w.wood.tile>0) { e.uv[0]=float(std::min(a,sides-a)*6.283185307*r/sides/w.wood.tile); e.uv[1]=float(-along/w.wood.tile); } const auto b=[](double k) { return std::uint8_t(std::lround(k*127)+128); }; e.normal[0]=b(o.x); e.normal[1]=b(o.y); e.normal[2]=b(o.z); e.normal[3]=b(open); e.top[0]=b(d.x); e.top[1]=b(d.y); e.top[2]=b(d.z); e.top[3]=std::uint8_t(128-std::lround(127*std::clamp(1-r/.0255,.01,1.)));      // below zero: how thin
                    v.push_back(e);
                    if (skin) { const double turn=6.283185307*a/sides; skin->push_back({{e.at[0],e.at[1],e.at[2]},{float(o.x),float(o.y),float(o.z)},float(open),float(r),{float(std::cos(turn)),float(std::sin(turn))},e.uv[1]}); if (w.wood.tile>0) { std::copy(e.uv,e.uv+2,skin->back().turn); skin->back().along=0; } }
                }
                if (i) for (int a=0;a<sides;++a) { const std::uint32_t q=base+std::uint32_t(int(i-1)*(sides+1)+a), up=q+std::uint32_t(sides+1); index.insert(index.end(),{q,q+1,up,q+1,up+1,up}); }
            }
            p+=n;
        }
    }
    /// The same pieces of a plant with pictures of its own: every corner of its bark keeps its place in the picture and learns how round it is there.
    static void skins(const std::vector<Vertex>& v, const std::vector<std::uint16_t>& index, Variant& w) {
        const auto n=[](std::uint8_t b) { return float(b)*2.0079f/255-1.0079f; }; const auto metres=[&](const Vertex& q) { return Vec{q.at[0]*w.crown,q.at[1]*w.height,q.at[2]*w.crown}; }; const auto normal=[&](const Vertex& q) { return Vec{n(q.normal[0]),n(q.normal[1]),n(q.normal[2])}; };
        std::vector<int> as(v.size(),-1); std::map<std::array<float,3>,float> round; const auto place=[](const Vertex& q) { return std::array<float,3>{q.at[0],q.at[1],q.at[2]}; };
        for (std::size_t i=0;i+2<index.size();i+=3) {
            const Vertex* q[3]={&v[index[i]],&v[index[i+1]],&v[index[i+2]]};
            if (q[0]->at[3]>1.5f) { auto& l=w.leafage; for (int k=0;k<3;++k) { auto& to=as[index[i+std::size_t(k)]]; if (to<0) { to=int(l.at.size()); const Vec m=metres(*q[k]); l.at.push_back({float(m.x),float(m.y),float(m.z)}); } l.faces.push_back(std::uint16_t(to)); } continue; }
            for (int k=0;k<3;++k) { const Vertex &a=*q[k], &b=*q[(k+1)%3]; const double turn=planet::length(normal(a)-normal(b)), r=turn>.02 ? planet::length(metres(a)-metres(b))/turn : 9; for (const auto* e:{&a,&b}) { auto [at,first]=round.try_emplace(place(*e),float(r)); if (!first) at->second=std::min(at->second,float(r)); } }
        }
        for (std::size_t i=0;i+2<index.size();i+=3) { if (v[index[i]].at[3]>1.5f) continue;
            for (int k=0;k<3;++k) { const auto from=index[i+std::size_t(k)]; const auto& q=v[from]; if (as[from]<0) { as[from]=int(w.skin.size()); w.skin.push_back({{q.at[0],q.at[1],q.at[2]},{n(q.normal[0]),n(q.normal[1]),n(q.normal[2])},n(q.normal[3]),round[place(q)],{q.uv[0],q.uv[1]},std::max(n(q.top[3]),0.f)}); } w.faces.push_back(std::uint32_t(as[from])); } }
        w.stalks=w.faces.size(); auto& l=w.leafage;
        for (std::size_t i=0;i<l.faces.size();i+=kLump*3) { const std::size_t end=std::min(l.faces.size(),i+kLump*3); float3 m{}; for (std::size_t k=i;k<end;++k) m=m+l.at[l.faces[k]]*(1.f/float(end-i)); float r=0; for (std::size_t k=i;k<end;++k) { const auto e=l.at[l.faces[k]]-m; r=std::max(r,std::sqrt(e.x*e.x+e.y*e.y+e.z*e.z)); } l.lumps.push_back({m,r}); }
    }
    static void undress(Variant& w) { drain(w.leafage.at); drain(w.leafage.faces); drain(w.leafage.lumps); drain(w.twigs); drain(w.skin); drain(w.faces); drain(w.lumps); w.stalks=0; w.thin=~std::size_t(0); w.dressed=false; }
    /// What came goes to the trees that stand, with their shoots if those are out already.
    void dressed(const std::string& name, Making& k) {
        wanted_.erase(name); const auto s=species_.find(name); if (s==species_.end()) return;
        for (std::size_t i=0;i<std::min(s->second.variants.size(),k.out.variants.size());++i) if (Variant& from=k.out.variants[i], &to=s->second.variants[i]; from.dressed && !to.dressed) {
            if (to.shoots.count) { std::vector<Vertex> v; std::vector<std::uint32_t> index; sprouts(from,v,index); }
            to.leafage=std::move(from.leafage); to.twigs=std::move(from.twigs); to.skin=std::move(from.skin); to.faces=std::move(from.faces); to.lumps=std::move(from.lumps); to.stalks=from.stalks; to.thin=from.thin; to.dressed=true; to.touched=now_;
        }
    }
    /// The bodies of trees that somebody is beside are asked for, those left half a minute ago go.
    void wear(const Species& s, const Variant& v) {
        const_cast<Variant&>(v).touched=now_; if (v.dressed || !bare) return;
        for (const auto& [name,k]:species_) if (&k==&s) { auto& w=wanted_[name]; w.variants|=1u<<(&v-s.variants.data()); if (now_-w.asked>30) { w.asked=now_; bare(name); } }
    }
    void doff() {
        for (auto& [name,s]:species_) for (auto& v:s.variants) if (v.dressed && now_-v.touched>30) { std::erase_if(stood_,[&](const auto& o) { return o->variant==&v; }); undress(v); }
    }
    static void lump(Variant& w, std::size_t from) {
        for (std::size_t i=from;i<w.faces.size();) {
            const std::size_t end=std::min(w.faces.size(),i<w.stalks ? std::min(i+144,w.stalks) : i+144); Lump l{}; l.first=i; l.count=end-i; l.thin=i>=w.thin; w.lumps.push_back(l); i=end;
        }
    }
    /// The shoots of a tree that somebody comes close to: made then, most trees never need them.
    static void shoot(gfx::Device& dev, Variant& w) {
        std::vector<Vertex> v; std::vector<std::uint32_t> index; sprouts(w,v,index); drain(w.wood.points); drain(w.wood.strands); w.shoots.count=std::uint32_t(index.size()); if (index.empty()) return;
        gfx::BufferDesc d; d.label="shoots"; d.size=v.size()*sizeof(Vertex); d.data=v.data(); w.shoots.vertices=dev.createBuffer(d); d.type=gfx::BufferType::Index; d.size=index.size()*4; d.data=index.data(); w.shoots.indices=dev.createBuffer(d);
    }
    static void sprouts(Variant& w, std::vector<Vertex>& v, std::vector<std::uint32_t>& index) {
        std::vector<Skin> skin; tubes(w,w.wood.limbs,w.wood.strands.size(),v,index,&skin); if (index.empty() || !w.dressed) return;
        const std::uint32_t base=std::uint32_t(w.skin.size()); const std::size_t from=w.faces.size(); w.skin.insert(w.skin.end(),skin.begin(),skin.end()); const bool palm=w.stalks<from; if (!palm) w.stalks=from+index.size(); w.thin=from; for (const auto i:index) w.faces.push_back(base+i); lump(w,from);
    }
    /// The cards and the bark of the finest mesh as pieces.
    static void close(std::vector<Vertex>& v, const std::vector<std::uint16_t>& index, Variant& w) {
        std::vector<int> root(v.size()); std::iota(root.begin(),root.end(),0);
        const auto top=[&](int i) { while (root[std::size_t(i)]!=i) i=root[std::size_t(i)]=root[std::size_t(root[std::size_t(i)])]; return i; };
        for (std::size_t i=0;i+2<index.size();i+=3) for (int k=1;k<3;++k) root[std::size_t(top(index[i+std::size_t(k)]))]=top(index[i]);
        const auto n=[](std::uint8_t b) { return float(b)*2.0079f/255-1.0079f; }; const auto leaf=[&](std::size_t i) { return v[i].at[3]>1.5f; };
        std::unordered_map<int,std::vector<int>> parts; for (std::size_t i=0;i<v.size();++i) parts[top(int(i))].push_back(int(i));
        std::vector<int> as(v.size(),-1); std::vector<char> green(v.size(),0); std::vector<std::vector<Vec>> middles;
        const auto metres=[&](const Vertex& q) { return Vec{q.at[0]*w.crown,q.at[1]*w.height,q.at[2]*w.crown}; };
        const auto stalk=[&](const std::vector<int>& all) {
            std::map<int,std::vector<int>> rings; for (const int i:all) rings[int(std::lround(-v[std::size_t(i)].uv[1]*65535))].push_back(i);
            std::vector<Vec> line; for (const auto& [y,ring]:rings) { Vec c; for (const int i:ring) c=c+metres(v[std::size_t(i)])*(1.0/double(ring.size())); line.push_back(c); }
            Vec x{1,0,0}; double along=double(v[std::size_t(all[0])].at[3])*40; std::size_t k=0;
            for (const auto& [y,ring]:rings) {
                const Vec d=planet::normalize(line[std::min(k+1,line.size()-1)]-line[k ? k-1 : 0]+Vec{0,1e-9,0}); x=x-d*planet::dot(x,d); if (planet::length(x)<.1) x=planet::cross(d,Vec{0,1,1e-3}); x=planet::normalize(x); const Vec z=planet::cross(x,d); if (k) along+=planet::length(line[k]-line[k-1]);
                for (const int i:ring) { const auto& q=v[std::size_t(i)]; const Vec e=metres(q)-line[k]; const double a=std::atan2(planet::dot(e,z),planet::dot(e,x)); Skin s{}; for (int j=0;j<3;++j) { s.at[j]=q.at[j]; s.normal[j]=n(q.normal[j]); }
                    s.open=n(q.normal[3]); s.radius=float(std::max(planet::length(e),.002)); s.turn[0]=float(std::cos(a)); s.turn[1]=float(std::sin(a)); s.along=float(along); as[std::size_t(i)]=int(w.skin.size()); green[std::size_t(i)]=1; w.skin.push_back(s); }
                ++k;
            }
            if (planet::length(line.front()-line.back())>.8) middles.push_back(std::move(line));
        };
        for (const auto& [r,all]:parts) {
            if (leaf(std::size_t(r))) {
                if (all.size()!=4 && all.size()!=6) { for (const int i:all) v[std::size_t(i)].top[3]=0; stalk(all); continue; }      // of a palm: d.w below zero
                float lo[2]={9,9}, hi[2]={-9,-9}; for (const int i:all) for (int a=0;a<2;++a) { lo[a]=std::min(lo[a],v[std::size_t(i)].uv[a]); hi[a]=std::max(hi[a],v[std::size_t(i)].uv[a]); }
                Twig t{}; float face[3]{}; for (const int i:all) for (int a=0;a<3;++a) face[a]+=n(v[std::size_t(i)].normal[a]); t.phase=v[std::size_t(r)].at[3]-2; const float mid=(lo[0]+hi[0])/2, half=(lo[1]+hi[1])/2; float middle[3]{}, sides[3]{}; const int cells=int(std::round(1/(hi[0]-lo[0]))); int seen=0;
                for (const int i:all) { const auto& q=v[std::size_t(i)]; const bool up=q.uv[1]<half; t.sway[up]+=std::max(n(q.top[3]),0.f)/float(all.size()/2); t.open+=n(q.normal[3])/float(all.size());
                    if (std::fabs(q.uv[0]-mid)<(hi[0]-lo[0])*.2f) { for (int a=0;a<3;++a) middle[a]+=q.at[a]/2; continue; }
                    const int k=(q.uv[0]>mid ? 1 : 0)+(up ? 2 : 0); seen|=1<<k; for (int a=0;a<3;++a) { t.at[k][a]=q.at[a]; sides[a]+=q.at[a]/4; } }
                if (seen!=15) continue;
                if (all.size()==6) for (int a=0;a<3;++a) t.hang[a]=sides[a]-middle[a];
                t.cell=(int(half*float(cells))*cells+int(mid*float(cells)))%4;
                const Vec X{(t.at[1][0]-t.at[0][0])*w.crown,(t.at[1][1]-t.at[0][1])*w.height,(t.at[1][2]-t.at[0][2])*w.crown}, Y{(t.at[2][0]-t.at[0][0])*w.crown,(t.at[2][1]-t.at[0][1])*w.height,(t.at[2][2]-t.at[0][2])*w.crown};
                const Vec hang{t.hang[0]*w.crown,t.hang[1]*w.height,t.hang[2]*w.crown}, Z=planet::cross(X,Y); 
                t.turned=(planet::length(hang)>.01 ? -planet::dot(Z,hang) : planet::dot(Z,{face[0],face[1],face[2]}))>0;      // axes() of the shader mirror a tree
                w.twigs.push_back(t); continue;
            }
            // Rings of one stem: every corner learns its place round it, so the bark has no seam.
            std::unordered_map<int,std::vector<int>> rings; for (const int i:all) rings[int(std::lround(v[std::size_t(i)].uv[1]*2048))].push_back(i);
            for (const auto& [y,ring]:rings) {
                float a=9e9f, b=-9e9f, c[3]{}; for (const int i:ring) { a=std::min(a,v[std::size_t(i)].uv[0]); b=std::max(b,v[std::size_t(i)].uv[0]); }
                for (const int i:ring) if (v[std::size_t(i)].uv[0]<b || ring.size()<2) for (int k=0;k<3;++k) c[k]+=v[std::size_t(i)].at[k]/float(std::max<std::size_t>(ring.size()-1,1));
                for (const int i:ring) { const auto& q=v[std::size_t(i)]; const float turn=b>a ? (q.uv[0]-a)/(b-a)*6.2831853f : 0; Skin s{};
                    const float dx=(q.at[0]-c[0])*float(w.crown), dy=(q.at[1]-c[1])*float(w.height), dz=(q.at[2]-c[2])*float(w.crown);
                    for (int k=0;k<3;++k) { s.at[k]=q.at[k]; s.normal[k]=n(q.normal[k]); } s.open=n(q.normal[3]); s.radius=std::sqrt(dx*dx+dy*dy+dz*dz); s.turn[0]=std::cos(turn); s.turn[1]=std::sin(turn); s.along=q.uv[1]+float(r%64)*3.1f;
                    as[std::size_t(i)]=int(w.skin.size()); w.skin.push_back(s); }
            }
        }
        for (const char part:{0,1}) { if (part) w.stalks=w.faces.size(); for (std::size_t i=0;i+2<index.size();i+=3) if (as[index[i]]>=0 && green[index[i]]==part) for (int k=0;k<3;++k) w.faces.push_back(std::uint32_t(as[index[i+std::size_t(k)]])); }
        // The leaflets of a palm sit on its stalk, which bends more than a card can.
        if (!middles.empty()) for (auto& t:w.twigs) {
            const auto on=[&](float y) { double p[3]; for (int a=0;a<3;++a) p[a]=((t.at[0][a]+t.at[1][a])*(1-y)+(t.at[2][a]+t.at[3][a])*y)*.5-t.hang[a]; return Vec{p[0]*w.crown,p[1]*w.height,p[2]*w.crown}; };
            const auto to=[](const std::vector<Vec>& l, Vec p) { Vec best=l[0]; for (std::size_t i=0;i+1<l.size();++i) { const Vec e=l[i+1]-l[i], q=l[i]+e*std::clamp(planet::dot(p-l[i],e)/std::max(planet::dot(e,e),1e-9),0.0,1.0); if (planet::length(q-p)<planet::length(best-p)) best=q; } return best; };
            const std::vector<Vec>* own=nullptr; double least=.35; for (const auto& l:middles) if (const double d=planet::length(to(l,on(.3f))-on(.3f))+planet::length(to(l,on(0))-on(0)); d<least) { least=d; own=&l; }
            if (own) for (int k=0;k<3;++k) { const Vec p=on(float(k)*.35f), o=to(*own,p)-p; t.bow[k][0]=float(o.x/w.crown); t.bow[k][1]=float(o.y/w.height); t.bow[k][2]=float(o.z/w.crown); }
        }
    }

    // ---- pictures for the cards ------------------------------------------------------------------------------------------
    /// All forms in one picture stopped the scene for 100 to 700 ms on a Mac, so one form a frame. The sheets before stay in use until the new ones are whole.
    void bake(gfx::Device& dev, Land& l) {
        Shoot& s=l.shoot; if (!s.on && l.shot==l.forms.size() && l.bakedBare==l.wantBare && !l.joined) return;
        if (l.joined && s.on) s.next=0;
        l.joined=false;
        if (!s.on) { s.on=true; s.since=now_; s.next=0; s.forms=l.forms.size(); s.bare=l.wantBare; s.cols=s.forms>10 ? 4 : 2; s.rows=kRises*((int(s.forms)+s.cols-1)/s.cols); }
        if (s.bare!=l.wantBare) { s.bare=l.wantBare; s.next=0; }              // the season went on meanwhile
        if (!s.skin.valid()) {
            if (!instant_ && now_-s.since<5) {                               // these passes wait for their programs, and so would the picture
                using S=gfx::Device::PipelineColorWarmStatus; bool waits=false; dev.setDeferredShaderBuild(true);
                for (const auto p:{snap_.pipe,hollow_.pipeline(),half_.pipeline()}) waits|=dev.warmPipelineColorStatus(p,gfx::PixelFormat::RGBA8)==S::Pending;
                dev.setDeferredShaderBuild(false); if (waits) return;
            }
            const int w=kSides*cellOf(l), h=kRises*cellOf(l); const auto sheet=[&](int k) { return target(dev,w>>k,h>>k,gfx::PixelFormat::RGBA8,false,"forest snap"); };
            gfx::TextureDesc d; d.width=s.cols*w; d.height=s.rows*cellOf(l); d.renderTarget=true; d.mipLevels=kMips; d.label="forest cards"; s.skin=dev.createTexture(d); s.shape=dev.createTexture(d);
            gfx::TextureDesc z; z.width=w; z.height=h; z.format=gfx::PixelFormat::Depth; z.filter=gfx::Filter::Nearest; z.renderTarget=true; s.depth=dev.createTexture(z);
            s.colour=sheet(0); s.bend=sheet(0); for (auto& f:s.fine) for (int k=0;k<kMips;++k) f[k]=sheet(k);
            if (!instant_) return;
        }
        do { if (l.forms[s.next].species) snap(dev,l,s.next); ++s.next; } while ((instant_ || !l.forms[s.next-1].species) && s.next<s.forms);
        if (s.next<s.forms) return;
        world::drop(dev,l.skin); world::drop(dev,l.shape); l.skin=std::exchange(s.skin,{}); l.shape=std::exchange(s.shape,{}); l.shot=s.forms; l.bakedBare=s.bare; l.cols=s.cols; l.rows=s.rows; s.clear(dev);
        posed(l); l.street.town=0; for (auto& [k,q]:l.patches) q.town=0;               // planted trees whose cards are there now take their places
    }
    /// One form from all sides, through its own small sheets into its place on the large ones.
    void snap(gfx::Device& dev, Land& l, std::size_t i) {
        const Shoot& s=l.shoot; const Form& f=l.forms[i]; const Variant& v=f.species->variants[std::size_t(f.variant)]; const int w=kSides*cellOf(l), h=kRises*cellOf(l);
        gfx::RenderTargetPassDesc p; p.colorCount=2; p.colors[0].texture=s.colour; p.colors[1].texture=s.bend; const float flat[4]={.5f,.9f,.5f,.7f}; std::copy(flat,flat+4,p.colors[1].clearColor); p.depth.texture=s.depth; p.requireLinkedPrograms=true;
        Block b{}; b.year=l.year; b.year.x=0; b.year.w=0; b.year.z=s.bare; b.leaf=color(l.plan.leaf,1); b.bark=color(l.plan.bark,.5f); b.bark.w=l.plan.green; b.more={float(kSides),float(kRises),float(cellOf(l)),0};
        if (dev.beginRenderTargets(p)) {
            dev.setPipeline(snap_.pipe); dev.setUniforms(4,&b,sizeof b);
            for (int k=0;k<4;++k) dev.setTexture(k<3 ? 1+k : 8,f.species->skin[k]);
            dev.setVertexBuffer(v.level[1].vertices); dev.setIndexBuffer(v.level[1].indices);
            for (int r=0;r<kRises;++r) for (int a=0;a<kSides;++a) {
                const double e=kRise[r]*planet::kPi/180, t=2*planet::kPi*a/kSides;
                const float4 u[3]={{float(v.height),float(v.crown),f.size.w,0},{float(std::cos(e)*std::cos(t)),float(std::sin(e)),float(std::cos(e)*std::sin(t)),0},{float(a),float(r),flag(f),f.species->own ? 1.f : 0.f}};
                dev.setUniforms(0,u,sizeof u); dev.drawIndexed(v.level[1].count);
            }
            dev.endPass();
        }
        const int left=int(i)%s.cols*w, low=int(i)/s.cols*h;                // from below, as gl_FragCoord counts; a viewport is told from above
        const auto pass=[&](const Program& g, gfx::TextureHandle x, gfx::TextureHandle y, gfx::TextureHandle to, gfx::TextureHandle to2, int step, int mip=-1) {
            if (!openTargets(dev,{to,to2},false,true,std::max(mip,0))) return;
            float u[4]={float(step),0,0,0};
            if (mip>=0) { const int H=(s.rows*cellOf(l))>>mip; dev.setViewport({left>>mip,H-((low+h)>>mip),w>>mip,h>>mip}); u[1]=float(left>>mip); u[2]=float(low>>mip); }
            g.use(dev); dev.setTexture(0,x); dev.setTexture(1,y); if (&g==&hollow_) dev.setTexture(2,s.depth); dev.setUniforms(0,u,sizeof u); dev.draw(3); dev.endPass(); };
        // The gaps between the sprays go dark, then every coarser level is the mean of the finer one.
        pass(hollow_,s.colour,s.bend,s.fine[0][0],s.fine[1][0],cellOf(l));
        for (int k=0;k<kMips;++k) { if (k) pass(half_,s.fine[0][k-1],s.fine[1][k-1],s.fine[0][k],s.fine[1][k],2); pass(half_,s.fine[0][k],s.fine[1][k],s.skin,s.shape,1,k); }
    }
    static float4 color(const float* c, float k) { return {c[0]*k,c[1]*k,c[2]*k,1}; }

    // ---- which trees stand in this frame ---------------------------------------------------------------------------------
    void choose(Land& l, const Frame& f, double cards) {
        const auto& w=l.plan.wood; const int near=planet::woodLevel(f.radius,w), far=std::max(near-2,0); const double eye=planet::length(f.eye), foot=eye-f.altitude, all=std::clamp(f.altitude*6,q_.all*w.crownM*l.zoom,q_.dense*w.crownM*l.zoom);      // from above the gaps would show
        all_=all; l.level=near;
        const auto view=f.camera.view(), proj=f.camera.proj(float(f.width)/float(f.height),false);
        const auto seen=[&](Vec c, double r) {
            const auto s=f.toScene(c); const auto v=view*float4{s.x,s.y,s.z,1}; r/=f.unit;
            for (int a=0;a<2;++a) for (float g:{-1.f,1.f}) {
                const float x=(a ? v.y*proj.at(1,1) : v.x*proj.at(0,0))+v.z*proj.at(a,2), n=std::hypot(proj.at(a,a),proj.at(a,2)*g+1.f);
                if (-v.z+g*x<-float(r)*n) return false;
            }
            return v.z<r;
        };
        int wanted=0, have=0;
        const auto away=[&](const planet::Tile& t) { return std::max(planet::length(t.at(.5,.5)*foot-f.eye)-t.side(f.radius)*.72,0.0); };
        const auto patch=[&](const planet::Tile& t, double d) -> Patch* {
            Patch& p=l.patches[key(t)]; p.seen=now_; ++wanted;
            if (p.planted) { ++have; return &p; }
            needs_.push_back({f.body,t,1/(d+w.crownM)*(seen(t.at(.5,.5)*foot,t.side(f.radius)*.8+w.heightM) ? 4 : 1)*(t.level==near ? 1 : 2)});
            return nullptr;
        };
        const auto show=[&](Patch* p, double d) { if (p && !(p->grove.trees.empty() && p->whole.empty())) l.shown.push_back({p,d,seen(p->grove.middle,p->reach)}); };
        const auto walk=[&](auto&& self, const planet::Tile& t) -> void {
            const double d=away(t); if (d>cards || (t.level>0 && planet::dot(t.at(.5,.5),f.eye)<0)) return;
            const auto child=[&](int i, int n) { const int k=1<<n; return planet::Tile{t.face,t.level+n,t.x*k+i%k,t.y*k+i/k}; };
            if (t.level<far) { for (int i=0;i<4;++i) self(self,child(i,1)); return; }
            const int deep=near-far, n=1<<(2*deep);
            Patch& big=l.patches[key(t)]; big.seen=now_; if (f.needed(t.at(.5,.5)*foot,t.side(f.radius)*.8+w.heightM)>0) big.view=now_;
            const bool idle=now_-big.view>Frame::kIdle;                     // behind the camera the large one is enough
            if (d<=all && !(idle && big.planted)) {                         // all of its small tiles, or the large one until they are there
                if (idle) patch(t,d);
                std::vector<std::pair<Patch*,double>> set; bool whole=true;
                for (int i=0;i<n;++i) { const auto c=child(i,deep); const double e=away(c); Patch* p=patch(c,e); whole&=p!=nullptr; set.push_back({p,e}); }
                if (whole) { for (const auto& [p,e]:set) show(p,e); return; }
            }
            show(patch(t,d),d);
        };
        for (int face=0;face<6;++face) walk(walk,{face,0,0,0});
        // The floor of the wood: small tiles round the eye alone. It thins out from a quarter of the way on (shorter()), a meadow in the open is seen farther.
        floor_=std::any_of(w.kinds.begin(),w.kinds.end(),[](const auto& k) { return k.storey>1; }) ? q_.floor*std::min(l.zoom,1.5)*(w.lush>=.3 ? 1.4 : 1.1) : 0;
        if (floor_>0 && f.altitude<floor_) {
            const int deep=planet::floorLevel(f.radius,w); const Vec at=planet::normalize(f.eye), one=planet::normalize(planet::cross(std::fabs(at.y)<.9 ? Vec{0,1,0} : Vec{1,0,0},at)), two=planet::cross(at,one); const double step=48*.6; const int far_=int(floor_/step)+1; std::vector<std::uint64_t> had;
            for (int j=-far_;j<=far_;++j) for (int i=-far_;i<=far_;++i) {
                double a, b; const int face=planet::faceOf(planet::normalize(at+one*(i*step/foot)+two*(j*step/foot)),a,b); const double k=std::ldexp(1.,deep); const auto cell=[&](double x) { return int(std::clamp((x+1)/2*k,0.,k-1)); }; const planet::Tile t{face,deep,cell(a),cell(b)};
                if (const auto n=key(t); std::find(had.begin(),had.end(),n)==had.end()) { had.push_back(n); if (const double d=away(t);d<floor_) show(patch(t,d),d); } } }
        for (auto& p:l.aloft) if (const double d=std::max(planet::length(p.grove.middle-f.eye)-p.reach,0.);d<cards) { p.seen=now_; show(&p,d); }
        l.share=wanted ? double(have)/wanted : 1; tally_+=wanted; wanted=have=0;
        // Stands: all of them that are in the picture, behind the last trees.
        if (near>planet::kStandFar+2 && q_.stands[1]>0) {
            const auto stand=[&](const planet::Tile& t, double d) {
                if (f.needed(t.at(.5,.5)*foot,t.side(f.radius)*.8+w.heightM)<=0) { if (const auto i=l.patches.find(key(t)); i!=l.patches.end()) i->second.seen=now_; return; }
                Patch& p=l.patches[key(t)]; p.seen=now_; ++wanted;
                if (!p.planted) { needs_.push_back({f.body,t,.02/(d+w.crownM)}); return; }
                ++have; if (!p.grove.trees.empty()) l.far.push_back({&p,d,seen(p.grove.middle,p.reach)});
            };
            const int top=near-planet::kStandFar;
            const auto look=[&](auto&& self, const planet::Tile& t) -> void {
                const double d=away(t), size=t.side(f.radius); if (d>l.stands[1] || (t.level>0 && planet::dot(t.at(.5,.5),f.eye)<0)) return;
                const auto child=[&](int i) { return planet::Tile{t.face,t.level+1,t.x*2+i%2,t.y*2+i/2}; };
                if (t.level<top) { for (int i=0;i<4;++i) self(self,child(i)); return; }
                if (d+size*1.45>l.stands[0]*.9) stand(t,std::max(d,l.stands[0]*.9));
                if (d<l.stands[0]) for (int i=0;i<4;++i) { const auto c=child(i); const double e=away(c); if (e<l.stands[0] && e+c.side(f.radius)*1.45>cards*.55) stand(c,std::max(e,cards*.55)); }
            };
            for (int face=0;face<6;++face) look(look,{face,0,0,0});
            std::sort(l.far.begin(),l.far.end(),[](const Shown& a, const Shown& b) { return a.d<b.d; });
        }
        l.farShare=wanted ? double(have)/wanted : 1; tally_+=wanted;
        std::sort(l.shown.begin(),l.shown.end(),[](const Shown& a, const Shown& b) { return a.d<b.d; });
    }
    int tally_=0;                                                           // tiles choose() asked about
    static constexpr float kStreet=10;                                      // Tree::keep of a town's tree begins here
    static float part(float x) { return x-std::floor(x); }

    /// Forms for the planted trees whose models are there; bake() takes the cards anew, and only then these trees are planted.
    /// A grove of the guests that stood there already stays as it is and does not grow in anew.
    void receive(Land& land) {
        auto was=std::move(land.aloft); land.aloft.clear(); land.called=false; land.shown.clear(); land.far.clear();
        for (auto& g:land.coming) {
            const auto k=std::find_if(was.begin(),was.end(),[&](const Patch& p) { return p.grove.trees.size()==g.trees.size() && planet::length(p.grove.middle-g.middle)<.01; });
            if (k!=was.end()) { land.aloft.push_back(std::move(*k)); was.erase(k); continue; }
            Patch& p=land.aloft.emplace_back(); p.planted=true; p.born=now_; p.grove=std::move(g); shaped(land,p);
        }
        for (auto& p:was) land.pool.give(p);
        land.coming.clear();
    }
    void parks(Land& l) {
        for (std::size_t i=0;i<kPark.size();++i) {
            const auto s=species_.find(std::string(kPark[i].model)); if (l.park[i]>=0 || s==species_.end()) continue;
            const Park& p=kPark[i]; const int n=std::min(int(s->second.variants.size()),int(kForms-l.forms.size())); if (n<1) continue;
            l.park[i]=int(l.forms.size()); l.parked[i]=n; for (int v=0;v<n;++v) l.forms.push_back({&s->second,v,{p.high,p.wide,p.tint,p.hue}});
        }
    }

    // Trees give way to houses and roads, a few tiles a frame, and the single trees of the map come in.
    void settle(Land& l, const Frame& f) {
        const unsigned now=(town_.changes ? town_.changes() : 0)+1; const auto taken=[&](Vec at) { return town_.taken && town_.taken(f.body,planet::normalize(at)); };
        const auto open=[&](Vec at) { return (town_.burnt && town_.burnt(f.body,planet::normalize(at))) || (town_.told && town_.told(f.body,planet::normalize(at))) || (f.body==gladeOf_ && std::any_of(glades_.begin(),glades_.end(),[&](const Glade& g) { return apart(g,at)<g.r; })); };
        int left=instant_ ? 1<<20 : 3;
        for (const auto& s:l.far) {
            auto& p=*const_cast<Patch*>(s.patch); if (s.d>7000 || !left) break;
            if (p.town==now) continue;
            p.town=now; --left; auto all=p.whole.empty() ? p.grove.trees : std::move(p.whole); p.whole.clear(); std::vector<planet::Tree> free;
            for (const auto& t:all) { const Vec at=p.grove.middle+Vec{t.x,t.y,t.z}; if (!taken(at) && !open(at)) free.push_back(t); }
            if (free.size()==p.grove.trees.size()) { if (free.size()<all.size()) p.whole=std::move(all); continue; }
            if (free.size()<all.size()) p.whole=std::move(all);
            p.grove.trees=std::move(free); p.fresh=true;
        }
        for (const auto& s:l.shown) {
            auto& p=*const_cast<Patch*>(s.patch); if (s.d>7000 || !left) break;
            if (p.town==now) continue;
            p.town=now; --left; auto all=p.whole.empty() ? p.grove.trees : std::move(p.whole); p.whole.clear();
            // What stands by a street or a house gets the light of the lamps: the fraction of `model`, from the ground the town has taken around; one road through a wood has none.
            const Vec up=planet::normalize(p.grove.middle), x=planet::normalize(planet::cross(std::fabs(up.y)<.9 ? Vec{0,1,0} : Vec{1,0,0},up)), z=planet::cross(up,x);
            const Mix shares=mix(planet::latitude(up),planet::longitude(up)); const int broad=std::accumulate(shares.begin(),shares.end(),0); bool planted=false;
            std::vector<planet::Tree> free; bool same=all.size()==p.grove.trees.size();
            for (auto t:all) {
                const Vec at=p.grove.middle+Vec{t.x,t.y,t.z}; if (taken(at) || open(at)) continue;
                int near=0; for (const Vec& d:{x*14.0,x*-14.0,z*14.0,z*-14.0,(x+z)*25.0,(x+z)*-25.0,(x-z)*25.0,(z-x)*25.0}) near+=taken(at+d);
                const float was=t.model; t.model=std::floor(was)+std::clamp((near-1)*.3f,0.f,.9f);
                // What grows in the middle of a town was planted there: no taiga in a park.
                if (broad && t.age>=0 && near>0 && !l.plan.wood.kinds[std::min(std::size_t(planet::kindOf(t)),l.count.size()-1)].bush) {
                    int far=near; for (const Vec& d:{x*90.0,x*-90.0,z*90.0,z*-90.0,(x+z)*130.0,(x+z)*-130.0,(x-z)*130.0,(z-x)*130.0}) far+=taken(at+d);
                    const int c=int(part(t.a*613.f)*float(broad)); int kind=-1; for (int i=0, sum=0;i<kPlanted && kind<0;++i) if (c<(sum+=shares[std::size_t(i)])) kind=i;
                    if (far>=6 && kind>=0) {
                        const auto i=std::size_t(kind); const Park& tree=kPark[i]; if (!(l.wanted>>kind&1)) { l.wanted|=1u<<kind; l.asks=true; }
                        if (l.posed(i)) { const float grow=std::clamp(t.age,0.f,1.f); planted=true; t.model=float(l.park[i]+int(part(t.a*977.f)*float(l.parked[i])))+part(t.model); t.keep=kStreet+tree.high*(.5f+.6f*grow)*(.9f+.2f*part(t.a*43.3f)); t.age=tree.wide*(.6f+.5f*grow)*.1f; }
                    }
                }
                same&=t.model==was; free.push_back(t);
            }
            if (same && free.size()==all.size()) continue;
            if (planted || free.size()<all.size()) p.whole=std::move(all);
            p.grove.trees=std::move(free); p.fresh=true; p.cast=false;
        }
        if (!town_.trees) return;
        Patch& q=l.street; const double reach=q_.town;
        bool grown=false; if (town_.stems && f.altitude<reach && std::fabs(now_-l.stemmed)>1.5) {      // the ground under them gets finer as one comes nearer, and their forms come one by one
            l.stemmed=now_; std::vector<ForestTown::Stem> stems; town_.stems(f.body,[&](const ForestTown::Stem& s) { stems.push_back(s); }); grown=l.budding || stems.size()!=l.stems.size(); for (std::size_t i=0;i<stems.size() && !grown;++i) grown=stems[i].id!=l.stems[i].id || planet::length(stems[i].foot-l.stems[i].foot)>.02; if (grown) l.stems=std::move(stems); }
        if (f.altitude<reach && (grown || q.town!=now || (l.waits && now_-l.since>=20) || planet::length(l.streetEye-f.eye)>reach*.12)) {
            // A street is planted with one kind; the next one may have another.
            const auto& all=l.plan.wood.kinds; const auto kind=[&](std::string_view model) { for (std::size_t k=0;k<all.size();++k) if (all[k].model==model) return int(k); return 0; };
            const int oak=kind("oak"), birch=kind("birch"), fever=kind("fever-tree"), own[6]={-1,birch,kind("spruce"),kind("pine"),kind("cocos"),kind("shrub")};
            const Vec here=planet::normalize(f.eye); const Mix shares=mix(planet::latitude(here),planet::longitude(here)); const bool hot=std::fabs(planet::latitude(here))<26;
            const unsigned had=l.wanted; bool wait=false;
            if (q.town==0) q.born=now_;
            q.town=now; l.streetEye=f.eye; q.grove.middle=planet::normalize(f.eye)*f.radius; q.grove.trees.clear(); q.reach=reach*1.1; q.fresh=true; q.cast=false;
            town_.trees(f.body,planet::normalize(f.eye),reach,[&](const ForestTown::Tree& t) {
                const Vec at=t.foot;
                const std::uint32_t h=planet::wood::hash(41,int(std::floor(at.x)),int(std::floor(at.y)),int(std::floor(at.z))); const Vec d=at-q.grove.middle; const float a=float(h>>8)/16777216.f;
                const Vec block=at*(1/140.0); const std::uint32_t c=planet::wood::hash(43,int(std::floor(block.x)),int(std::floor(block.y)),int(std::floor(block.z)))%100;
                int k=t.kind>0 && t.kind<6 ? own[t.kind] : hot && c>=65 ? fever : oak, p=t.kind==1 && !hot ? Birch : t.kind==2 ? BlueSpruce : t.kind==6 ? Plane : t.kind==7 ? Chestnut : -1;
                if (t.kind<1 || t.kind>5) for (int i=0, sum=0;i<kPlanted && p<0;++i) if (int(c)<(sum+=shares[std::size_t(i)])) p=i;
                const float grow=std::clamp(t.age,0.f,1.f);
                if (p>=0) {
                    l.wanted|=1u<<p; const auto i=std::size_t(p); const Park& tree=kPark[i];
                    if (l.posed(i)) {
                        q.grove.trees.push_back({float(d.x),float(d.y),float(d.z),a,tree.wide*(.5f+.7f*grow)*(.9f+.2f*part(a*71.9f))*.1f,float(k),kStreet+tree.high*(.58f+.42f*grow)*(.92f+.16f*part(a*43.3f)),float(l.park[i]+int(part(a*977.f)*float(l.parked[i])))+.9f});
                        return;
                    }
                    if (l.since<0) l.since=now_;
                    if (!instant_ && now_-l.since<20) { wait=true; return; }        // its model is on the way; if it never comes, a tree of the wood stands there
                }
                const bool bush=all[std::size_t(k)].bush, slim=t.kind==2 || k==birch;
                // Gardeners' sizes in metres, not the wood's: kStreet and more in `keep` is the height, `age` a tenth of the crown's radius.
                const float high=bush ? 1.1f+grow : (7+5*grow)*(.92f+.16f*part(a*43.3f)), wide=bush ? .7f+.5f*grow : std::clamp(1.4f+3.4f*grow,2.3f,3.5f)*(slim ? .75f : 1.f)*(.9f+.2f*part(a*71.9f));
                q.grove.trees.push_back({float(d.x),float(d.y),float(d.z),a,wide*.1f,float(k),kStreet+high,float(l.first[std::size_t(k)]+int(part(a*977.f)*float(l.count[std::size_t(k)])))+.9f});
            });
            l.budding=false; for (const auto& s:l.stems) { planet::Tree t; if (stemmed(l,s,q.grove.middle,t)) q.grove.trees.push_back(t); else l.budding=true; }
            if (l.wanted!=had) { l.asks=true; l.since=now_; }
            l.waits=wait;
        }
        if (!q.grove.trees.empty() && f.altitude<reach*1.4) l.shown.insert(l.shown.begin(),{&q,0,true});
    }

    /// A small plant is a small tree seen from farther off: by how much its distance counts.
    /// Pixels of a card's picture. Plants grown on the spot: as many forms as fit, with large leaves, some of them low and near, so one size for all, in a phone too.
    int cellOf(const Land& l) const { return l.plan.wood.own ? 96 : q_.cell; }
    float smaller(const Land& l, const Form& f) const { const float k=std::max(f.species && f.species->own ? .6f : 1.f,float(l.plan.wood.crownM*.5)/std::max(f.size.y,.01f)); return k<1 || l.plan.wood.lush<.3 ? k : k*1.6f; }      // a flowering floor is so full that its plants give way to their simpler meshes sooner; below 1: a grown plant with a crown wider than the wood's, whose card would come too near
    float nearer(const Land& l, const planet::Tree& t) const { const int s=planet::storeyOf(t.age); if (!s && t.age<0) return 2.2f; const float k=smaller(l,l.forms[std::size_t(t.model)]); return s ? std::max(k,1.f) : t.keep>=kStreet ? (t.age>1.4f ? .25f/t.age : 1.f) : std::min(k,1.f); }     // a crown wider than 28 m, one of its kind in a land: its leaves show from afar
    /// The same for the distance to which it has a card at all. reach: that of a grown tree.
    /// Beside the great trees of a file (Wood::lush) what stands under them is hidden by them soon.
    static float under(const Land& l) { return l.plan.wood.lush>=.3 ? 3.f : 1.f; }
    float shorter(const Land& l, const planet::Tree& t, float reach) const { const int s=planet::storeyOf(t.age); if (!s) return t.age<0 ? 5.f : 1.f; const float k=std::max(under(l),smaller(l,l.forms[std::size_t(t.model)])*.7f); return s>1 ? std::max(k,reach/(float(std::max(floor_,1.))*(.25f+.75f*part(t.age*173.3f)))) : k; }
    static float spread(const planet::Tree& t) { return .9f+.2f*part(t.a*97.f); }
    /// The ways of a tile's trees: every frame asks for them, and most trees are left out by nothing else. Null for a tile that is not in the pool yet.
    const std::vector<Way>* ways(const Land& l, const Patch& patch) const {
        auto& p=const_cast<Patch&>(patch); if (p.fresh || p.row<0) return nullptr;
        if (p.sized!=l.sized || p.ways.size()!=p.grove.trees.size()) {
            p.sized=l.sized; p.ways.clear(); p.ways.reserve(p.grove.trees.size());
            for (const auto& t:p.grove.trees) { const bool low=planet::storeyOf(t.age)>1; p.ways.push_back({nearer(l,t)/spread(t),low ? std::max(under(l),smaller(l,l.forms[std::size_t(t.model)])*.7f) : shorter(l,t,0),low ? 1/(.25f+.75f*part(t.age*173.3f)) : 0.f}); }
        }
        return &p.ways;
    }
    /// A model that comes later may be of another size: then the ways are measured anew.
    void measure(Land& l) const {
        bool same=l.sizes.size()==l.forms.size(); l.sizes.resize(l.forms.size());
        for (std::size_t k=0;k<l.forms.size();++k) { const float s=smaller(l,l.forms[k]); same&=l.sizes[k]==s; l.sizes[k]=s; }
        if (!same) ++l.sized;
    }
    // Models of this frame, sorted into runs of one mesh, and the sheets of new cards.
    void fill(gfx::Device& dev, Land& l, const Frame& f) {
        const float crown=float(l.plan.wood.crownM*l.zoom), lim[3]={float(q_.models[0])*crown,float(q_.models[1])*crown,float(q_.models[2])*crown};
        const auto view=f.camera.view(), proj=f.camera.proj(float(f.width)/float(f.height),false);
        // The lists stay from frame to frame, only their contents go.
        const std::size_t kinds=l.forms.size()*3; int made=0; auto& [look,cast,sprout,few]=heaps_; auto& maps=sunHeaps_; l.sorted=0; unsigned sunned=0; measure(l);
        const auto empty=[&](std::vector<std::vector<Inst>>& heap, std::size_t n) { heap.resize(n); for (auto& h:heap) h.clear(); }; for (auto& h:heaps_) empty(h,kinds);
        const Vec up=planet::normalize(f.eye); float across[2][2]; for (int a=0;a<2;++a) for (int g=0;g<2;++g) across[a][g]=std::hypot(proj.at(a,a),proj.at(a,2)*(g ? 1.f : -1.f)+1.f);
        for (int k=0;k<f.mapCount;++k) { l.mapRuns[f.maps[k].level].clear(); if (f.maps[k].half<=shadowReach_*1.3) { l.sorted|=1u<<f.maps[k].level; sunned|=1u<<k; empty(maps[std::size_t(k)],kinds); } }
        const double tall=l.plan.wood.heightM*1.3; double wide=1; for (const auto& t:l.plan.wood.alone) if (t.wide>14) wide=std::max(wide,t.wide/2.5); drawnModels_=0;
        for (const auto& s:l.shown) {
            if (s.d>lim[2]*(l.plan.wood.own ? 2.1 : 1.25)*wide+tall) break;
            const Vec o=s.patch->grove.middle-f.eye;
            const float grown=instant_ ? 1.f : std::min(1.f,.75f+float(now_-s.patch->born)*.5f);
            const auto& trees=s.patch->grove.trees; const auto* ways=this->ways(l,*s.patch); const float most=lim[2]*1.1f;
            for (std::size_t n=0;n<trees.size();++n) {
                const auto& t=trees[n]; const float x=float(o.x+t.x), y=float(o.y+t.y), z=float(o.z+t.z), way=x*x+y*y+z*z, much=ways ? (*ways)[n].near : nearer(l,t)/spread(t);
                if (way*much*much>=most*most) continue;
                const float d=std::sqrt(way), e=d*much;
                const Form& form=l.forms[std::size_t(t.model)]; const Shape own=shape(t,form.low()); const bool street=t.keep>=kStreet;
                const float H=(street ? t.keep-kStreet : form.size.x*own.high)*grown, W=(street ? t.age*10 : form.size.y*own.wide)*grown;
                Inst i{{x,y,z,2},{H,W,t.a,(.80f+.4f*part(t.a*17.3f))*form.size.z+4*(street ? 16.f : std::round(own.open*15))+128*std::round(part(t.model)*10)}}; i.press.w=float(planet::fallOf(t)); if (d<45) { const Vec w=pressed(f.body,s.patch->grove.middle,t,H,W); i.press={float(w.x),float(w.y),float(w.z),i.press.w}; }
                int level=e<lim[0] ? 0 : e<lim[1] ? 1 : 2; const std::size_t m=std::size_t(t.model)*3;
                if (d<shadowReach_) {
                    cast[m+std::size_t(e<lim[0]*2 ? 1 : 2)].push_back(i);
                    // Every map takes only what stands in its column: the finest is some metres wide, and all of the wood was drawn into it.
                    const Vec middle=Vec{x,y,z}+up*(H*.5);
                    for (int k=0;k<f.mapCount;++k) if ((sunned>>k&1) && f.maps[k].meets(middle,H*.6+W*1.3)) maps[std::size_t(k)][m+std::size_t(e<lim[0]*2 && f.maps[k].texel<.08 ? 1 : 2)].push_back(i);
                }
                const auto p=f.toScene(f.eye+Vec{x,y,z}+up*(H*.5)); const auto v=view*float4{p.x,p.y,p.z,1}; const float r=float((H*.5+W)/f.unit);
                bool in=v.z<r; for (int a=0;a<2 && in;++a) for (int g=0;g<2;++g) in&=-v.z+(g ? 1.f : -1.f)*((a ? v.y : v.x)*proj.at(a,a)+v.z*proj.at(a,2))>-r*across[a][g];
                if (!in) continue;
                ++drawnModels_;
                // Just past a limit the finer model leaves through the dither while the coarser one comes.
                for (int k=0;k<3;++k) if (e>=lim[k] && e<lim[k]*1.1f) { Inst q=i; q.at.w=-std::max((e/lim[k]-1)*10,.004f); (k==2 && q_.few>0 && form.species->variants[std::size_t(form.variant)].few.count ? few : look)[m+std::size_t(k)].push_back(q); i.at.w=-q.at.w; }
                // The far part of the last level has a mesh of its own, `few`; the two change places through the dither as well.
                const float thin=float(q_.few)*crown; auto& last=thin>0 && e>=thin && form.species->variants[std::size_t(form.variant)].few.count ? few : look;
                if (&last==&few && e<thin*1.1f && e<lim[2]) { Inst q=i; q.at.w=-std::max((e/thin-1)*10,.004f); look[m+2].push_back(q); i.at.w=-q.at.w; }
                if (e<lim[2]) (level==2 ? last : look)[m+std::size_t(level)].push_back(i);
                if (level==0 && q_.shoots>0) {      // a crown within reach
                    const Vec up=planet::normalize(f.eye+Vec{x,y,z}); const double high=std::clamp(-planet::dot(Vec{x,y,z},up),0.,double(H)*1.1); if (planet::length(Vec{x,y,z}+up*high)>q_.shoots+W*1.3) continue;
                    auto& own=const_cast<Species*>(form.species)->variants[std::size_t(form.variant)];
                    if (!own.shoots.count && !own.wood.points.empty() && (instant_ || !made++)) shoot(dev,own);
                    if (own.shoots.count) sprout[m].push_back(i);
                }
            }
        }
        near(dev,l,f);
        auto& all=standing_; all.clear();
        const auto lay=[&](std::vector<std::vector<Inst>>& from, std::vector<Run>& runs) {
            for (std::size_t level=0;level<3;++level) for (std::size_t k=level;k<kinds;k+=3) if (!from[k].empty()) { runs.push_back({int(k/3),int(k%3),std::uint32_t(all.size()),std::uint32_t(from[k].size())}); all.insert(all.end(),from[k].begin(),from[k].end()); } };
        // The nearest level first, and near trees first within a run (the tiles come sorted): what they hide costs nothing.
        lay(look,l.runs); const std::size_t before=l.runs.size(); lay(sprout,l.runs); for (std::size_t k=before;k<l.runs.size();++k) l.runs[k].level=3; const std::size_t thinner=l.runs.size(); lay(few,l.runs); for (std::size_t k=thinner;k<l.runs.size();++k) l.runs[k].level=4; lay(cast,l.castRuns); for (int k=0;k<f.mapCount;++k) if (sunned>>k&1) lay(maps[std::size_t(k)],l.mapRuns[f.maps[k].level]);
        const int rows=int((all.size()+kInRow-1)/kInRow);
        if (rows>l.room) { l.sent.clear(); world::drop(dev,l.trees); l.room=std::max(rows*3/2,8); l.trees=data(dev,l.room,nullptr,3); }
        if (rows) {      // while the camera stands nothing goes to the card
            all.resize(std::size_t(rows)*kInRow); const auto size=all.size()*sizeof(Inst);
            const auto* bytes=reinterpret_cast<const std::uint8_t*>(all.data());
            if (l.sent.size()<size || std::memcmp(l.sent.data(),bytes,size)) { dev.updateTexture(l.trees,0,0,kInRow*3,rows,all.data(),kInRow*int(sizeof(Inst))); l.sent.assign(bytes,bytes+size); }
        }
        store(dev,l,f);
    }
    /// New tiles go into the pool; every row learns where its tile is now.
    void store(gfx::Device& dev, Land& l, const Frame& f) {
        Pool& q=l.pool; const auto need=[](const Patch& p) { return int((p.grove.trees.size()+kInRow-1)/kInRow); }; int more=0;
        const auto each=[&](auto&& what) { for (const auto* v:{&l.shown,&l.far}) for (const auto& s:*v) what(*const_cast<Patch*>(s.patch)); };
        const auto put=[&](Patch& p) {
            const int n=need(p); if (!p.fresh) return; q.give(p); if (!n) { p.fresh=false; return; }
            p.row=q.take(n); if (p.row<0) { more+=n; return; }
            p.rows=n; p.fresh=false;
            // Those seen from farthest first: list() stops where a tile is too far for the rest.
            const auto grown=std::partition(p.grove.trees.begin(),p.grove.trees.end(),[](const planet::Tree& t) { return t.age>=0 || planet::storeyOf(t.age)==1; }), stay=std::partition(p.grove.trees.begin(),grown,[](const planet::Tree& t) { return t.keep>=kStreet || planet::woodStays(t.a); });
            p.grown=std::size_t(grown-p.grove.trees.begin()); p.stay=std::size_t(stay-p.grove.trees.begin()); auto trees=p.grove.trees; trees.resize(std::size_t(n)*kInRow); dev.updateTexture(q.trees,0,p.row,kInRow*2,n,trees.data(),kInRow*int(sizeof(planet::Tree))); };
        each(put);
        if (more && q.rows>=kMost) more=0;              // a very long lens: what does not fit is left out, the nearest came first
        if (more) {        // no room, or only in pieces: a larger one, and everything anew
            const int had=q.rows; int all=more; each([&](Patch& p) { all+=p.rows; }); q.drop(dev); for (auto& [k,p]:l.patches) { p.row=-1; p.rows=0; p.fresh=true; } for (auto& p:l.aloft) { p.row=-1; p.rows=0; p.fresh=true; } l.street.row=-1; l.street.rows=0; l.street.fresh=true;
            q.rows=std::min(std::max({all*3/2,had+had/4,64}),kMost); q.free[0]=q.rows; q.trees=data(dev,q.rows,nullptr); q.at.assign(std::size_t(q.rows),{});
            gfx::TextureDesc d; d.width=1; d.height=q.rows; d.format=gfx::PixelFormat::RGBA32F; d.filter=gfx::Filter::Nearest; d.label="tiles of trees"; q.places=dev.createTexture(d); more=0; each(put);
        }
        bool moved=false;
        const auto place=[&](const auto& p, Vec middle) { if (p.row<0) return; const float4 o=pack(middle-f.eye,instant_ ? 1.f : std::min(1.f,.75f+float(now_-p.born)*.5f)); auto& a=q.at[std::size_t(p.row)]; if (!std::memcmp(&a,&o,sizeof o)) return; moved=true; std::fill_n(q.at.begin()+p.row,p.rows,o); };
        if (l.list.lost==q.lost) for (const auto& t:l.list.tiles) place(t,t.middle);      // the list may still show some that have given way to others
        each([&](Patch& p) { place(p,p.grove.middle); });
        if (moved) dev.updateTexture(q.places,0,0,1,q.rows,q.at.data(),int(sizeof(float4)));
    }
    /// The leaves and the bark within arm's reach: Closeup.h. A point of a tree goes where kModelVs puts it, less the wind.
    void near(gfx::Device& dev, Land& l, const Frame& f) {
        if (q_.spare) doff();
        close_.begin(); beside_=f.body; besideEye_=f.eye; leaf_=1e300; l.rinds.clear(); l.leaves=l.needles=l.rind=l.round=0; if (q_.leaves<=0) return;
        struct Own { Vec foot, x, up, z, press; double sx=0, sz=0; float H, W, a, tint, light, low, to; const Form* form; };
        struct Found { float d; int tree, piece; bool aside=false; }; std::vector<Own> trees; std::vector<Found> twigs, faces, thin;
        const float most=float(std::max(q_.leaves,q_.rind)); const Vec down=planet::normalize(f.eye); if (f.altitude>l.plan.wood.heightM*1.6+40) return;
        for (const auto& s:l.shown) {
            if (s.d>l.plan.wood.heightM*1.5+40) break;
            const Vec o=s.patch->grove.middle-f.eye;
            for (const auto& t:s.patch->grove.trees) {
                const Form& form=l.forms[std::size_t(t.model)]; const bool street=t.keep>=kStreet;
                // Out of reach even as the largest that shape() makes of its form: most of them are.
                const float x=float(o.x)+t.x, y=float(o.y)+t.y, z=float(o.z)+t.z, much=std::max(t.age,1.f), wide=(street ? t.age*10 : form.size.y*1.85f*much)*1.5f+most, tall=(street ? t.keep-kStreet : form.size.x*1.35f*much)*1.15f+most; if (x*x+y*y+z*z>wide*wide+tall*tall) continue;
                const Shape own=shape(t,form.low()); Own q; q.form=&form;
                q.H=street ? t.keep-kStreet : form.size.x*own.high; q.W=street ? t.age*10 : form.size.y*own.wide; q.foot=o+Vec{t.x,t.y,t.z};
                const double away=planet::length(q.foot-down*planet::dot(q.foot,down)), h=-planet::dot(q.foot,down); if (away>q.W*1.5+most || h>q.H*1.15+most || h<-most) continue;
                q.up=planet::normalize(q.foot+f.eye); q.a=t.a; roots::along(planet::fallOf(t),t.a,q.sx,q.sz); const Vec e=planet::normalize(std::fabs(q.up.y)<.99 ? Vec{q.up.z,0,-q.up.x} : Vec{1,0,0}), g=planet::cross(q.up,e); const double c=std::cos(t.a*39.7f), n=std::sin(t.a*39.7f); q.x=e*c+g*n; q.z=g*c-e*n;
                q.tint=(.80f+.4f*part(t.a*17.3f))*form.size.z; q.light=std::round(part(t.model)*10)/9; const float open=(street ? 16.f : std::round(own.open*15))/15.f; q.low=form.low();
                q.press=pressed(f.body,s.patch->grove.middle,t,q.H,q.W); q.to=open>1.02f && q.low>.1f ? (q.H>4 ? std::max(q.low,std::min(3.2f/q.H,.45f)) : q.low) : q.low*(1-.8f*open);
                wear(*form.species,form.species->variants[std::size_t(form.variant)]); trees.push_back(q);
            }
        }
        const auto level=[&](const Own& t, const float* p, Vec* n) {
            const float y=p[1]<t.low ? p[1]*t.to/std::max(t.low,.01f) : t.to+(p[1]-t.low)*(1-t.to)/(1-t.low), wide=float(planet::wood::smooth(.05,.3,std::hypot(p[0],p[2]))), turn=wide>0 ? std::atan2(p[2],p[0]) : 0;
            const float k=1+wide*(.12f*std::sin(2*turn+t.a*41+y*5)+.07f*std::sin(3*turn-y*7+t.a*83)); return roots::laid(Vec{p[0]*t.W*k+.07f*part(t.a*131.7f)*t.H*y*y,y*t.H,p[2]*t.W*k},t.sx,t.sz,t.H,n);
        };
        const auto local=[&](const Own& t, const float* p) { return level(t,p,nullptr); };
        const auto world=[&](const Own& t, Vec p) { return t.foot+Trample::bend(t.x*p.x+t.up*p.y+t.z*p.z,t.up,t.press,t.H,t.W); };
        const auto leant=[&](const Own& t) { return planet::dot(t.press,t.press)>1e-6; };
        // What stands still is worked out once for a tree: the places of its bark, the balls round its lumps, faces and cards.
        std::vector<const Stood*> known(trees.size()); const auto wide=[](const Vec& p) { return float3{float(p.x),float(p.y),float(p.z)}; }; ++round_;
        for (std::size_t k=0;k<trees.size();++k) {
            const Own& t=trees[k]; const Variant& v=t.form->species->variants[std::size_t(t.form->variant)]; const std::array<float,7> key{t.H,t.W,t.a,t.low,t.to,float(t.sx),float(t.sz)};
            auto s=std::find_if(stood_.begin(),stood_.end(),[&](const auto& s) { return s->variant==&v && s->key==key; });
            if (s==stood_.end()) { if (stood_.size()>=std::max<std::size_t>(8,trees.size())) stood_.erase(std::min_element(stood_.begin(),stood_.end(),[](const auto& a, const auto& b) { return a->used<b->used; })); stood_.push_back(std::make_unique<Stood>()); s=stood_.end()-1; (*s)->variant=&v; (*s)->key=key; }
            Stood& o=**s; o.used=round_; known[k]=&o;
            if (o.twigs.empty()) for (const auto& w:v.twigs) { const Vec p=local(t,w.at[0]), q=local(t,w.at[3]); o.twigs.push_back({wide((p+q)*.5),float(planet::length(p-q)*.5)}); }
            for (std::size_t i=o.skin.size();i<v.skin.size();++i) { const auto& n=v.skin[i].normal; Vec way{n[0],n[1],n[2]}; o.skin.push_back(wide(level(t,v.skin[i].at,&way))); o.way.push_back(wide(way)); }      // shoots come later than the rest
            const auto at=[&](std::size_t i) { const float3& p=o.skin[v.faces[i]]; return Vec{p.x,p.y,p.z}; };
            for (std::size_t i=o.faces.size()*3;i+2<v.faces.size();i+=3) { const Vec a=at(i), b=at(i+1), c=at(i+2), m=(a+b+c)*(1/3.0); o.faces.push_back({wide(m),float(std::max({planet::length(a-m),planet::length(b-m),planet::length(c-m)}))}); }
            for (std::size_t i=o.lumps.size();i<v.lumps.size();++i) { const auto& l=v.lumps[i]; Vec m; for (std::size_t f=l.first/3;f<(l.first+l.count)/3;++f) m=m+Vec{o.faces[f].at.x,o.faces[f].at.y,o.faces[f].at.z}*(3.0/double(l.count)); double q=0; for (std::size_t f=l.first/3;f<(l.first+l.count)/3;++f) q=std::max(q,planet::length(Vec{o.faces[f].at.x,o.faces[f].at.y,o.faces[f].at.z}-m)+o.faces[f].r); o.lumps.push_back({wide(m),float(q)}); }
        }
        for (std::size_t k=0;k<trees.size();++k) {
            const Own& t=trees[k]; const Stood& o=*known[k]; const Variant& v=*o.variant; const Vec e{-planet::dot(t.foot,t.x),-planet::dot(t.foot,t.up),-planet::dot(t.foot,t.z)}; const float3 eye=wide(e);
            const bool bent=leant(t); const auto away=[&](const Ball& b) { if (bent) return float(planet::length(world(t,{b.at.x,b.at.y,b.at.z}))-b.r); const float x=b.at.x-eye.x, y=b.at.y-eye.y, z=b.at.z-eye.z; return std::sqrt(x*x+y*y+z*z)-b.r; };
            if (t.form->species->own) leaf_=std::min(leaf_,bent ? underfoot(v,t,world) : beside(v,o,t.H,t.W,e,local,t));
            if (t.form->species->leaves.valid() && !bald(*t.form,l)) for (std::size_t i=0;i<o.twigs.size();++i) if (const float d=away(o.twigs[i]);d<q_.leaves) twigs.push_back({d,int(k),int(i)});
            for (std::size_t n=0;n<v.lumps.size();++n) { const auto& l=v.lumps[n]; const double most=l.thin ? q_.round : q_.rind; if (!bent && away(o.lumps[n])>most) continue;
                for (std::size_t f=l.first/3;f<(l.first+l.count)/3;++f) if (const float d=away(o.faces[f]);d<most) (l.thin ? thin : faces).push_back({d,int(k),int(f*3)}); }
        }
        // Too many of them: they come from less far, all of them.
        const auto limit=[](std::vector<Found>& v, int count, double reach) { if (int(v.size())>count) { std::nth_element(v.begin(),v.begin()+count,v.end(),[](const Found& a, const Found& b) { return a.d<b.d; }); reach=std::max(double(v[std::size_t(count)].d),.05); v.resize(std::size_t(count)); } return float(reach); };
        l.needles=l.leaves=limit(twigs,q_.twigs,q_.leaves); l.rind=limit(faces,q_.faces,q_.rind); l.round=limit(thin,q_.bits,q_.round); faces.insert(faces.end(),thin.begin(),thin.end());
        // Needles have thousands of bodies a twig, each thinner than a pixel of a small picture (share()): then they come from less far, and fewer of them. A broad leaf keeps its own.
        if (part_<1) {
            const auto rest=std::stable_partition(twigs.begin(),twigs.end(),[&](const Found& i) { return trees[std::size_t(i.tree)].form->species->leaves.kind!=Closeup::kNeedle; });
            std::vector<Found> thin_(rest,twigs.end()); twigs.erase(rest,twigs.end()); const double reach=std::min(double(l.leaves),q_.leaves*part_);
            std::erase_if(thin_,[&](const Found& i) { return i.d>=reach; }); l.needles=limit(thin_,std::max(1,int(q_.twigs*part_*part_)),reach); twigs.insert(twigs.end(),thin_.begin(),thin_.end());
        }
        const auto at=[](Vec p, float w) { return pack(p,w); };
        struct Group { const Closeup::Leaves* leaves; int cell; bool fine; std::vector<Closeup::Card> cards, aside; }; std::vector<Group> groups;
        const Sides side(f);                                                // what stands beside the picture is not drawn, nearest() has it all the same
        for (const auto& i:twigs) {
            const Own& t=trees[std::size_t(i.tree)]; const Species& s=*t.form->species; const Twig& w=s.variants[std::size_t(t.form->variant)].twigs[std::size_t(i.piece)]; Vec p[4]; for (int k=0;k<4;++k) p[k]=local(t,w.at[k]);
            const Vec base=(p[0]+p[1])*.5, top=(p[2]+p[3])*.5, across=(p[1]-p[0]+p[3]-p[2])*.5, hang{w.hang[0]*t.W,w.hang[1]*t.H,w.hang[2]*t.W}; const auto way=[&](Vec v) { Vec q=t.x*v.x+t.up*v.y+t.z*v.z; if (leant(t)) Trample::bend(t.up*std::max(base.y,.001),t.up,t.press,t.H,t.W,Trample::kLow,&q); return q; };
            const auto bow=[&](int k) { return Vec{w.bow[k][0]*t.W,w.bow[k][1]*t.H,w.bow[k][2]*t.W}; };
            const bool fine=i.d<Closeup::kFine*(s.leaves.kind==Closeup::kNeedle ? part_ : 1); auto g=std::find_if(groups.begin(),groups.end(),[&](const Group& g) { return g.leaves==&s.leaves && g.cell==w.cell && g.fine==fine; }); if (g==groups.end()) { groups.push_back({&s.leaves,w.cell,fine,{},{}}); g=groups.end()-1; }
            double loose=0; for (int k=0;k<3;++k) loose=std::max(loose,planet::length(bow(k))); const double tall=planet::length(top-base), size=std::max(tall,planet::length(across));
            const bool seen=side.meet(world(t,(base+top)*.5),tall*.5+size*.8+loose*1.5+planet::length(hang)*2+t.H*.014+.06);
            (seen ? g->cards : g->aside).push_back({at(world(t,base-hang),w.phase),at(way(across),w.sway[0]),at(way(top-base),w.sway[1]),at(way(hang),t.tint),at(t.foot,t.a),{t.H,float(base.y)/t.H,float(top.y)/t.H,w.open},{t.light,t.form->size.w,w.turned ? -1.f : 1.f,0},{at(way(bow(0)),0),at(way(bow(1)),0),at(way(bow(2)),0)}});
        }
        for (auto& g:groups) { const auto seen=int(g.cards.size()); g.cards.insert(g.cards.end(),g.aside.begin(),g.aside.end()); close_.cards(*g.leaves,g.cell,g.cards,g.fine,seen); }
        const auto green=[&](const Found& i) { const Form& f=*trees[std::size_t(i.tree)].form; return std::size_t(i.piece)>=f.species->variants[std::size_t(f.variant)].stalks; };
        const auto shoots=[&](const Found& i) { const Form& f=*trees[std::size_t(i.tree)].form; return std::size_t(i.piece)>=f.species->variants[std::size_t(f.variant)].thin; }; const auto sort=[&](const Found& i) { return int(green(i))+2*int(shoots(i)); };
        for (auto& i:faces) { const Own& t=trees[std::size_t(i.tree)]; const Ball& b=known[std::size_t(i.tree)]->faces[std::size_t(i.piece/3)]; i.aside=!side.meet(world(t,Vec{b.at.x,b.at.y,b.at.z}),b.r*1.8+t.H*.014+.05); }
        std::stable_sort(faces.begin(),faces.end(),[&](const Found& a, const Found& b) { const auto *p=trees[std::size_t(a.tree)].form, *q=trees[std::size_t(b.tree)].form; return p!=q ? p<q : sort(a)!=sort(b) ? sort(a)<sort(b) : a.aside<b.aside; });
        for (const bool fine:{true,false}) { int n=0; for (const auto& i:faces) {
            if ((i.d<1.1f)!=fine) continue; const Own& t=trees[std::size_t(i.tree)]; const Variant& v=t.form->species->variants[std::size_t(t.form->variant)]; Closeup::Face q;
            const double thick=t.W/v.crown;      // a slim tree has a slim stem
            for (int k=0;k<3;++k) { const Skin& s=v.skin[v.faces[std::size_t(i.piece+k)]]; const float3& place=known[std::size_t(i.tree)]->skin[v.faces[std::size_t(i.piece+k)]]; const Vec p{place.x,place.y,place.z}; const float3& way=known[std::size_t(i.tree)]->way[v.faces[std::size_t(i.piece+k)]]; Vec out=planet::normalize(t.x*way.x+t.up*way.y+t.z*way.z); if (leant(t)) Trample::bend(t.x*p.x+t.up*p.y+t.z*p.z,t.up,t.press,t.H,t.W,Trample::kLow,&out); q.corner[k]={at(world(t,p),float(p.y)/t.H),at(out,float(s.radius*thick)),{s.turn[0],s.turn[1],t.form->species->own ? s.along*4.032f : float(s.along*t.H/v.height*1.2),s.open}}; }
            q.foot=at(t.foot,t.a); q.more={t.H,t.tint,t.light,0}; close_.face(q,fine);
            if (l.rinds.empty() || l.rinds.back().form!=t.form || l.rinds.back().fine!=fine || l.rinds.back().green!=green(i) || l.rinds.back().thin!=shoots(i)) l.rinds.push_back({t.form,n,0,fine,green(i),shoots(i)}); if (!i.aside) ++l.rinds.back().count; ++n; } }
        close_.upload(dev);
    }
    /// How a plant leans under what walks here: those of the floor and low shrubs, never a tree. Wood gives way less than a stem.
    Vec pressed(int body, Vec middle, const planet::Tree& t, double high, double wide) const {
        const int s=planet::storeyOf(t.age); if (!trample || t.age>=0 || t.keep>=kStreet || !trample->any(body)) return {};
        return trample->press(middle+Vec{t.x,t.y,t.z},high,wide)*(s>1 ? 1. : .6);
    }
    /// The same as beside() for a plant that is trodden down: its leaves are where the foot has put them.
    template<class World, class Own> static double underfoot(const Variant& v, const Own& t, const World& world) {
        const auto& l=v.leafage; double best=1e300; const auto at=[&](std::size_t i) { const float3& p=l.at[l.faces[i]]; return world(t,roots::laid({p.x/v.crown*t.W,p.y/v.height*t.H,p.z/v.crown*t.W},t.sx,t.sz,t.H)); };
        if (planet::length(t.foot)>.6+t.H+t.W*1.5) return best;
        for (std::size_t i=0;i+2<l.faces.size();i+=3) best=std::min(best,Closeup::away(at(i),at(i+1),at(i+2)));
        return best>.5 ? 1e300 : std::max(best-.03*t.W-.022*std::min(1.f,t.H/2),0.);
    }
    /// Metres from the eye to the nearest leaf of a plant with pictures of its own, its wind counted in; only what lies within half a metre is looked at.
    template<class Local, class Own> static double beside(const Variant& v, const Stood& known, double H, double W, Vec eye, const Local& local, const Own& t) {
        const auto& l=v.leafage; double best=1e300; const double grow=std::max(W/v.crown,H/v.height)*1.25, sway=H*.014+.03+.07*H+(std::fabs(t.sx)+std::fabs(t.sz))*std::min(W*1.7,.30*H)+W*.6*std::hypot(t.sx,t.sz);
        const auto at=[&](std::size_t i) { const float3& p=l.at[l.faces[i]]; const float q[3]={float(p.x/v.crown),float(p.y/v.height),float(p.z/v.crown)}; return local(t,q); };
        const Vec from{eye.x/W*v.crown,eye.y/H*v.height,eye.z/W*v.crown}; const double least=std::min(W/v.crown,H/v.height)*.8;
        for (std::size_t n=0;n<l.lumps.size();++n) {
            const auto& b=l.lumps[n]; if ((planet::length(Vec{b.at.x,b.at.y,b.at.z}-from)-b.r)*least>.5+sway+.2*W*(grow>0)) continue;
            // On this very tree the lump has a ball of its own, worked out when the eye first comes that near: what a slope and a gust may do had to be allowed for above, and a tall tree has hundreds of lumps as near as that.
            const std::size_t first=n*kLump*3, last=std::min(l.faces.size(),(n+1)*kLump*3); if (known.leaves.empty()) known.leaves.assign(l.lumps.size(),{{},-1}); Ball& own=known.leaves[n];
            if (own.r<0) { Vec m; std::vector<Vec> q; for (std::size_t i=first;i<last;++i) { q.push_back(at(i)); m=m+q.back(); } m=m*(1./double(std::max<std::size_t>(q.size(),1))); double r=0; for (const Vec& p:q) r=std::max(r,planet::length(p-m)); own={{float(m.x),float(m.y),float(m.z)},float(r+.001)}; }
            if (planet::length(Vec{own.at.x,own.at.y,own.at.z}-eye)-own.r>std::min(best,.5)) continue;
            for (std::size_t i=first;i+2<last;i+=3) best=std::min(best,Closeup::away(at(i)-eye,at(i+1)-eye,at(i+2)-eye));
        }
        return best>.5 ? 1e300 : std::max(best-H*.012*std::min(1.,eye.y/H)*std::min(1.,eye.y/H)-.022*std::min(1.,H/2),0.);
    }
    /// A tree beside its form: shares of the height and crown, and how far down the boughs of one that is young or stands in the open reach. As shaped() in kWood.
    struct Shape { float high, wide, open; };
    static Shape shape(const planet::Tree& t, float low) {
        using planet::wood::smooth; if (const int s=planet::storeyOf(t.age)) { const float g=.72f+.56f*(t.age+(s>1 ? 4.f : 2.f)); return {g*(.9f+.2f*part(t.a*43.3f)),g*(.86f+.28f*part(t.a*71.9f)),1.f}; }
        const float lone=1-float(smooth(.2,.65,t.keep)), open=std::max(lone,1-float(smooth(.1,.65,t.age))), young=.6f+.4f*float(smooth(0,.3,(t.keep-t.a)/std::max(t.keep,.02f)));
        return {(.42f+.74f*t.age)*young*(.86f+.28f*part(t.a*43.3f))*(1-.5f*low*open),(.5f+.78f*t.age)*young*(.84f+.36f*part(t.a*71.9f))*(1+.2f*lone),open};
    }
    /// So few leaves are left that none is drawn by itself.
    static bool bald(const Form& f, const Land& l) { return f.size.w==kDead || (f.species->sheds && l.year.z>.5f); }
    struct Inst { float4 at, size, press{}; };                                       // at.w: 2 whole, 0..1 coming, below 0 leaving; size: height, crown, number, tint + 4 * fifteenths of Shape::open, 16 of them: a town's tree, + 128 * ninths of the light of lamps; press: Trample::press() and planet::fallOf()
    static gfx::TextureHandle data(gfx::Device& dev, int rows, const void* what, int texels=2) {
        gfx::TextureDesc d; d.width=kInRow*texels; d.height=rows; d.format=gfx::PixelFormat::RGBA32F; d.filter=gfx::Filter::Nearest; d.data=what; d.label="trees"; return dev.createTexture(d);
    }

    void clip(Block& b, const Frame& f) const { const auto m=f.camera.proj(float(f.width)/float(f.height),clipZero_)*f.camera.view(); std::memcpy(b.clip,m.m,sizeof b.clip); }
    void block(Land& l, const Frame& f, double cards) {
        Block& b=l.block; clip(b,f);
        for (int i=0;i<3;++i) b.turn[i]=pack(f.turn[i],i==0 ? 1/f.unit : i==1 ? f.radius : std::fmod(f.seconds,4096));
        const Vec sun=f.turn[0]*double(f.sun.x)+f.turn[1]*double(f.sun.y)+f.turn[2]*double(f.sun.z);
        b.eye=pack(f.eye,band_); b.up=pack(planet::normalize(f.eye),l.plan.wood.heightM); b.sun=pack(sun,std::min(shadowReach_,1e9)); b.face={0,0,0,0};
        b.leaf=color(l.plan.leaf,1); b.leaf.w=float(town_.lamps); b.bark=color(l.plan.bark,.5f); b.bark.w=l.plan.green;
        b.reach={float(q_.models[2]*l.plan.wood.crownM*l.zoom),float(cards),float(all_),float(q_.town)};
        b.more={float(l.cols*kSides),float(l.rows),float(cellOf(l)),float(2/(f.camera.proj(1,false).at(1,1)*f.height))};
        for (std::size_t i=0;i<l.forms.size();++i) { b.forms[i]=l.forms[i].size; (&b.low[i/4].x)[i%4]=l.forms[i].low(); if (const auto* s=l.forms[i].species) { (&b.shed[i/4].x)[i%4]=s->own ? (s->leafy ? 2 : 4)+std::min(s->glow[0],1.f) : flag(l.forms[i]); (&b.small[i/4].x)[i%4]=smaller(l,l.forms[i]); } } b.year=l.year; b.floor={float(std::max(floor_,1.)),under(l),0,0};
    }
    /// 1: sheds its leaves, -1: a conifer, of which one or the other turns red.
    static float flag(const Form& f) { return f.species->sheds ? 1.f : f.species->needles && f.size.w!=kDead ? -1.f : 0.f; }
    void ground(Land& l, const Frame& f, double cards) {
        GroundBlock& g=l.land; const float* c=l.plan.leaf; const float lum=c[0]*.3f+c[1]*.6f+c[2]*.1f, to[3]={1.02f,1.05f,.52f};
        for (int i=0;i<3;++i) (&g.leaf.x)[i]=(c[i]*.36f+to[i]*lum*.64f)*.74f;        // leaves as the cards show them, less what crowns shade of each other
        if (l.plan.wood.own && l.plan.wood.leaf[1]>0) for (int i=0;i<3;++i) (&g.leaf.x)[i]=l.plan.wood.leaf[i]*.91f+l.plan.bark[i]*.035f;      // these let the light through, and boughs are seen among them: measured against their cards
        g.leaf.w=1; g.bark=color(l.plan.bark,.5f); g.bark.w=float(2/(f.camera.proj(1,false).at(1,1)*f.height));
        g.reach=cards>0 ? float4{float(cards*.32),float(cards*.72),0,0} : float4{-2,-1,0,0}; g.reach.z=float(std::min(shadowReach_,1e9)); { const double s=std::clamp((l.share-.55)/.45,0.0,1.0); g.reach.w=float(s*s*(3-2*s)); }      // the ground lets go of its colour when the trees are there
        const double lam[3]={1.3,3.7,11};
        for (int i=0;i<3;++i) { const double w=l.plan.wood.crownM*lam[i]; const Vec q=f.eye*(1/w), k{std::floor(q.x),std::floor(q.y),std::floor(q.z)}; g.cell[i]=pack(k,w); g.part[i]=pack(q-k); }
    }

    /// The four sides of the picture, for places from the eye in metres and the body's axes.
    struct Sides {
        float4 o, x, y, z; float unit, side[4][5];                           // side*(p,1)+radius*[4] below zero: outside
        explicit Sides(const Frame& f) {
            const auto view=f.camera.view(), proj=f.camera.proj(float(f.width)/float(f.height),false); const auto to=[&](Vec v) { const auto p=f.toScene(f.eye+v); return view*float4{p.x,p.y,p.z,1}; };
            unit=1.1f/float(f.unit); o=to({}); x=to({1,0,0}); y=to({0,1,0}); z=to({0,0,1});
            for (int k=0;k<4;++k) {
                const int a=k>>1; const float g=k&1 ? 1.f : -1.f, m=proj.at(a,2)*g-1.f, n=std::hypot(proj.at(a,a),proj.at(a,2)*g+1.f)/float(f.unit);
                const auto one=[&](const float4& v) { return g*(a ? v.y : v.x)*proj.at(a,a)+v.z*m; };
                side[k][3]=one(o); side[k][0]=one(x)-side[k][3]; side[k][1]=one(y)-side[k][3]; side[k][2]=one(z)-side[k][3]; side[k][4]=n*1.1f;
            }
        }
        bool meet(float a, float b, float c, float r) const { if (x.z*a+y.z*b+z.z*c-o.z*(a+b+c-1)>r*unit) return false; for (const auto& p:side) if (p[0]*a+p[1]*b+p[2]*c+p[3]<=-r*p[4]) return false; return true; }
        bool meet(Vec p, double r) const { return meet(float(p.x),float(p.y),float(p.z),float(r)); }
    };
    /// The corners of every card in sight, near ones first, then of those that may cast a shadow. A card has four corners and two triangles:
    /// gl_VertexID is its place in the pool times four and the corner. Cards the shader would throw away are not in it. It is made with some
    /// slack, so it serves until the eye has gone or turned through that, or trees have come or gone.
    void list(gfx::Device& dev, Land& l, const Frame& f, double cards) {
        List& own=l.list; const auto view=f.camera.view(), proj=f.camera.proj(float(f.width)/float(f.height),false); const Vec up=planet::normalize(f.eye), look=f.toBodyAxis({-view.at(2,0),-view.at(2,1),-view.at(2,2)});
        const float bodies=float(q_.models[2]*l.plan.wood.crownM*l.zoom)*.99f; const double slack=std::max(bodies*.05,3.);
        std::uint64_t what=l.pool.lost; const auto stir=[&](std::uint64_t v) { what=(what^v)*0x9E3779B97F4A7C15ull; what^=what>>29; };
        for (const auto& s:l.shown) stir(std::uint64_t(s.patch->row)*2+(s.d<=shadowReach_)); for (const auto& s:l.far) stir(std::uint64_t(s.patch->row)+(1u<<20)); stir(std::uint64_t(shadowReach_/8));
        const bool holds=own.count+own.casters.size()>0 && own.lost==l.pool.lost && planet::length(f.eye-own.eye)<own.slack && planet::dot(look,own.look)>.9976 && std::fabs(cards/own.cards-1)<.02 && proj.at(1,1)>=own.lens*.98f && proj.at(1,1)<own.lens*1.2f && proj.at(0,0)>=own.wide*.98f;
        // While tiles come one after another the list was made anew in most frames: those that came wait for each other. What went leaves at once.
        own.late=holds && what!=own.what && !instant_ && now_>=own.made && now_-own.made<kGather; if (holds && (what==own.what || own.late)) return;
        own.what=what; own.eye=f.eye; own.look=look; own.slack=slack; own.cards=cards; own.lens=proj.at(1,1); own.wide=proj.at(0,0); own.casters.clear(); own.tiles.clear(); own.lost=l.pool.lost; own.made=now_; found_.clear(); listed_.clear();
        for (const auto* v:{&l.shown,&l.far}) for (const auto& s:*v) if (s.patch->row>=0) own.tiles.push_back({s.patch->grove.middle,s.patch->born,s.patch->row,s.patch->rows});
        const Sides side(f);
        const float wide=float(slack), reach=float(cards)*1.03f+wide, all=float(all_)*.95f-wide, town=float(q_.town)*.87f+wide, ring=float(l.stands[0]), last=float(l.stands[1]);
        std::array<std::uint32_t,kShelves+1> shelf{};
        const auto corners=[&](std::uint32_t tree) { const auto v=tree*4; listed_.insert(listed_.end(),{v,v+1,v+2,v+2,v+1,v+3}); };
        const auto add=[&](std::uint32_t tree, float x, float y, float z, float d, float H, float r) {
            const float cx=x+float(up.x)*H*.5f, cy=y+float(up.y)*H*.5f, cz=z+float(up.z)*H*.5f; r+=wide+d*.075f;      // .075: the turn it is good for
            if (!side.meet(cx,cy,cz,r)) return;
            const auto k=std::min((std::bit_cast<std::uint32_t>(d+1.f)-0x3f800000u)>>20,kShelves-1); ++shelf[k+1]; found_.push_back({tree,k});      // eight shelves to every doubling, by the bits of the number
        };
        for (const auto& s:l.shown) {
            const Patch& p=*s.patch; if (p.row<0) continue; const bool casts=s.d<=shadowReach_; if (!casts && !near(s,f,up)) continue;
            const Vec o=p.grove.middle-f.eye; const auto& trees=p.grove.trees; const auto base=std::uint32_t(p.row*kInRow), from=std::uint32_t(listed_.size());
            const std::size_t most=s.d-wide>std::max(double(reach)*.2,floor_) ? s.d-wide*2>all_ ? p.stay : p.grown : trees.size();
            const auto* ways=this->ways(l,p); const float low=reach/float(std::max(floor_,1.));
            for (std::size_t i=0;i<most;++i) {
                const auto& t=trees[i]; const Way way=ways ? (*ways)[i] : Way{nearer(l,t)/spread(t),shorter(l,t,reach),0}; const float x=float(o.x)+t.x, y=float(o.y)+t.y, z=float(o.z)+t.z, d=std::sqrt(x*x+y*y+z*z); const bool street=t.keep>=kStreet;
                if ((d+wide)*way.near<bodies) continue;      // stands there as a model
                if (street ? d>town : (d-wide)*std::max(way.far,way.floor*low)>reach) continue;
                if (d-wide*2>all+wide && d>all_ && !planet::woodStays(t.a)) continue;
                const Form& form=l.forms[std::size_t(t.model)]; const float H=street ? t.keep-kStreet : form.size.x*1.35f;
                if (casts) corners(base+std::uint32_t(i));
                add(base+std::uint32_t(i),x,y,z,d,H,H*.6f+(street ? t.age*10 : form.size.y*1.9f)*1.3f);
            }
            if (listed_.size()>from) own.casters.push_back({p.grove.middle,p.reach,from,std::uint32_t(listed_.size())-from});
        }
        for (const auto& s:l.far) {
            const Patch& p=*s.patch; if (p.row<0 || p.grove.trees.empty()) continue; const Vec o=p.grove.middle-f.eye; const bool far=p.grove.trees[0].keep>=2;
            for (std::size_t i=0;i<p.grove.trees.size();++i) {
                const auto& t=p.grove.trees[i]; const float x=float(o.x)+t.x, y=float(o.y)+t.y, z=float(o.z)+t.z, d=std::sqrt(x*x+y*y+z*z);
                if (far ? d<ring*.9f-wide || d>last+wide : d<float(cards)*.55f-wide || d>ring+wide) continue;
                add(std::uint32_t(p.row*kInRow)+std::uint32_t(i),x,y,z,d,float(l.plan.wood.heightM),float(l.plan.wood.heightM)-t.kind*.5f);
            }
        }
        const auto start=std::uint32_t(listed_.size()); own.count=std::uint32_t(found_.size()*6); own.first=start; listed_.resize(start+own.count);
        for (std::size_t k=1;k<shelf.size();++k) shelf[k]+=shelf[k-1];
        for (const auto& [tree,k]:found_) { std::uint32_t* q=listed_.data()+start+std::size_t(shelf[k]++)*6; const auto v=tree*4; q[0]=v; q[1]=v+1; q[2]=v+2; q[3]=v+2; q[4]=v+1; q[5]=v+3; }
        if (listed_.empty()) return;
        auto& b=picked_[turn_=(turn_+1)%3];                                  // of three in turn: the card may still read the last one
        if (!b.valid()) { gfx::BufferDesc d; d.type=gfx::BufferType::Index; d.usage=gfx::Usage::Dynamic; d.size=listed_.size()*6; d.label="forest corners in sight"; b=dev.createBuffer(d); }
        dev.updateBuffer(b,listed_.data(),listed_.size()*4);
    }
    /// In the picture, or would be after a turn the list is good for.
    static bool near(const Shown& s, const Frame& f, Vec) { return s.seen || f.needed(s.patch->grove.middle,s.patch->reach+(s.d+s.patch->reach)*.08)>=1; }
    void draw(gfx::Device& dev, const Frame& f, const Land& l, const Block& b, const std::vector<Run>& runs, const Shader& models, const Shader& cards, bool cast) {
        const auto light=[&] { dev.setUniforms(4,&b,sizeof b); if (cast) return; if (light_.bind) light_.bind(dev,f.body); l.air.bind(dev,5); };
        if (!cast) drawnTriangles_=0;
        if (!runs.empty()) {
            dev.setPipeline(models.pipe); light(); dev.setTexture(4,l.trees); const Species* last=nullptr; bool thin=false;
            for (const auto& r:runs) {
                const Form& form=l.forms[std::size_t(r.form)]; const Variant& v=form.species->variants[std::size_t(form.variant)]; const bool shoots=r.level==3; const Mesh& m=shoots ? v.shoots : r.level==4 ? v.few : cast || r.level<2 || q_.coarse || v.palm ? v.level[r.level] : v.half.count ? v.half : v.level[1]; if (shoots!=thin) { thin=shoots; dev.setPipeline(thin ? shoots_ : models.pipe); light(); dev.setTexture(4,l.trees); last=nullptr; }
                if (form.species!=last) { last=form.species; for (int s=0;s<4;++s) dev.setTexture(s<3 ? 1+s : 8,last->skin[s]); }
                const float4 u[3]={{float(v.height),float(v.crown),form.size.w,float(v.low)},{cast || !form.species->leaves.valid() || bald(form,l) ? 0.f : form.species->leaves.kind==Closeup::kNeedle ? l.needles : l.leaves,cast ? 0.f : shoots ? l.round : l.rind,shoots ? float(q_.shoots) : 0.f,flag(form)},{float(r.first),form.species->own ? 1.f : 0.f,form.species->glow[0],form.species->glow[1]}};
                dev.setUniforms(0,u,sizeof u); if (!cast) dev.setUniforms(3,form.species->coat,sizeof form.species->coat); dev.setVertexBuffer(m.vertices); dev.setIndexBuffer(m.indices); dev.drawIndexed(m.count,0,0,r.count); if (!cast) drawnTriangles_+=std::size_t(m.count/3)*r.count;
            }
        }
        if (!cast && close_.any()) {
            close_.drawLeaves(dev,light,l.leaves,l.needles);
            for (const auto& r:l.rinds) if (const auto& s=*r.form->species; s.own) close_.drawOwn(dev,light,r.first,r.count,r.fine,s.skin[2],s.skin[3],{s.tile,s.depth,s.glow[1],0},s.coat,r.thin ? l.round : l.rind); else close_.drawRind(dev,light,r.first,r.count,r.fine,r.green ? Closeup::Stalk : r.form->species->rind,r.form->size,r.thin ? l.round : l.rind);
        }
        if (!l.pool.trees.valid()) return;
        dev.setPipeline(cards.pipe); light(); dev.setTexture(1,l.skin); dev.setTexture(2,l.shape); dev.setTexture(3,l.pool.places); dev.setTexture(4,l.pool.trees); dev.setIndexBuffer(picked_[turn_]);
        const float4 u[3]={{0,0,0,0},{float(l.stands[0]),float(l.stands[1]),0,0},{0,0,0,0}}; dev.setUniforms(0,u,sizeof u);
        if (!cast) { drawnCards_=int(l.list.count/6); if (l.list.count) dev.drawIndexed(l.list.count,l.list.first); return; }
        // Neighbours in the list that this map holds go together.
        std::uint32_t from=0, count=0; const auto lay=[&] { if (count) dev.drawIndexed(count,from); count=0; };
        for (const auto& p:l.list.casters) { if (!f.column.meets(p.middle-f.eye,p.reach+60)) continue; if (count && from+count!=p.first) lay(); if (!count) from=p.first; count+=p.count; }
        lay();
    }

    ForestLight light_; ForestQuality q_; ForestTown town_; std::string error_;
    std::unordered_map<std::string,Species> species_; std::unordered_map<int,std::unique_ptr<Land>> lands_; std::vector<Want> needs_; std::unordered_map<std::string,gfx::TextureHandle> pictures_;
    std::array<std::vector<std::vector<Inst>>,4> heaps_, sunHeaps_; std::vector<Inst> standing_;      // fill(): models by form and level; in each map of the sun
    static constexpr std::uint32_t kShelves=160; gfx::BufferHandle picked_[3]; std::vector<std::uint32_t> listed_; std::vector<std::pair<std::uint32_t,std::uint32_t>> found_; int turn_=0;
    std::vector<std::unique_ptr<Stood>> stood_; long round_=0;
    /// Metres from a place to the middle line of a glade, heights left out.
    static double apart(const Glade& g, Vec at) { const double r=planet::length(g.a); const Vec p=planet::normalize(at)*r, a=g.a, e=planet::normalize(g.b)*r-a; return planet::length(p-a-e*std::clamp(planet::dot(p-a,e)/std::max(planet::dot(e,e),1e-9),0.,1.)); }
    std::vector<Glade> glades_; int gladeOf_=-1; Vec stood; float band_=1;
    Closeup close_; int beside_=-1; Vec besideEye_; Shader model_, modelCast_, card_, cardCast_, snap_; gfx::PipelineHandle shoots_; Program hollow_, half_;
    double share_=1, part_=1;                // share(), and where it has come to: little by little, no leaf jumps
    double leaf_=1e300, floor_=0;            // metres from the eye of near() to the nearest leaf beside() found; to which the floor of a wood is drawn
    double now_=0, shadowReach_=400, fixed_=0, all_=1000; bool instant_=false, clipZero_=false, wide_=false; int drawnModels_=0, drawnCards_=0; std::size_t drawnTriangles_=0;
    static constexpr double kGather=.12;                                    // seconds that new tiles wait for each other
    static constexpr double kRise[3]={8,36,66};

    // ---- shaders ---------------------------------------------------------------------------------------------------------
    static constexpr const char* kWood=R"(
layout(std140) uniform U4 { mat4 w_clip; vec4 w_turn[3]; vec4 w_eye,w_up,w_sun,w_face,w_leaf,w_bark,w_reach,w_more; vec4 w_forms[64],w_low[16]; vec4 w_year,w_shed[16],w_small[16],w_floor; };
// w_low: where the crown begins, share of the height. w_forms: height, crown, brightness, hue of the leaf. w_turn.w: 1/metres of a scene unit, radius, seconds. w_up.w: height of a tree. w_sun.w: reach of the shadow map. w_eye.w: see fade(). w_face: the sun when it looks.
// w_reach: of the models, of the cards, of all trees, of a town's. w_more: columns and rows of pictures, pixels of one, size of a pixel at one metre.
layout(std140) uniform U0 { vec4 d_form,d_view,d_at; };
vec3 toScene(vec3 p){ return vec3(dot(w_turn[0].xyz,p),dot(w_turn[1].xyz,p),dot(w_turn[2].xyz,p))*w_turn[0].w; }
void axes(vec3 up,float a,out vec3 x,out vec3 z){ vec3 e=normalize(abs(up.y)<.99?vec3(up.z,0.,-up.x):vec3(1.,0.,0.)), f=cross(up,e); float t=a*39.7, c=cos(t), s=sin(t); x=e*c+f*s; z=f*c-e*s; }
vec3 toned(float k,float hue){ if(hue>5.) return vec3(k); if(hue>.29&&hue<.33) hue=0.; return k*vec3(1.+max(hue,0.),1.,1.+max(-hue,0.)*4.); }
// Shares of a form's height and crown, how low its boughs reach: Shape in the code.
vec3 shaped(float a,float age,float keep,float low){ if(age<-.999){ float g=.72+.56*(age+(age<-2.5?4.:2.)); return vec3(g*(.9+.2*fract(a*43.3)),g*(.86+.28*fract(a*71.9)),1.); }
  float lone=1.-smoothstep(.2,.65,keep), open=max(lone,1.-smoothstep(.1,.65,age)), young=.6+.4*smoothstep(0.,.3,(keep-a)/max(keep,.02));
  return vec3(mix(.42,1.16,age)*young*(.86+.28*fract(a*43.3))*(1.-.5*low*open),mix(.5,1.28,age)*young*(.84+.36*fract(a*71.9))*(1.+.2*lone),floor(open*15.+.5)/15.); }
vec3 young(vec3 c,vec3 tint,float r){ return mix(c,w_bark.rgb*.5*tint,smoothstep(.022,.006,r)); }      // and its thin wood is brown; r: metres
float bare(float low,float open,float H){ return open>1.02&&low>.1?(H>4.?max(low,min(3.2/H,.45)):low):low*(1.-.8*open); }      // where the crown of such a tree begins
float lumps(float turn,float y,float a){ return 1.+.12*sin(2.*turn+a*41.+y*5.)+.07*sin(3.*turn-y*7.+a*83.); }      // no two crowns have one outline
float lean(float a){ return .07*fract(a*131.7); }
float lamps(vec3 up,float high){ return smoothstep(.05,-.07,dot(up,w_sun.xyz))*w_leaf.a*exp(-high/11.); }     // of a street, from below; Cities.h lights its houses so
vec3 greens(){ if(w_bark.w<0.) return mix(w_leaf.rgb,vec3(dot(w_leaf.rgb,vec3(.3,.6,.1))),-w_bark.w); return mix(w_leaf.rgb,vec3(1.02,1.05,.52)*dot(w_leaf.rgb,vec3(.3,.6,.1)),w_bark.w); }
vec3 barked(vec3 c){ if(d_form.z>5.) return vec3(dot(c,vec3(.5,.4,.1)))*vec3(1.35,1.3,1.22); c*=.5/max(.5,max(c.r,max(c.g,c.b)));      // a birch is white, not brown; a stem that stores water is as green as a leaf; no bark shines
  if(d_form.z>.29&&d_form.z<.33) return mix(c,greens()*2.3*dot(c,vec3(.3,.6,.1))/max(dot(w_bark.rgb,vec3(.3,.6,.1)),.01),.8);
  return mix(c,vec3(dot(c,vec3(.35,.45,.2)))*1.25,.8*step(.1,d_form.z)*step(d_form.z,.18)); }
float lost(float sheds){ return d_form.z>5.?.95:w_year.z*max(sheds,0.); }      // the share of leaves that is gone; what a dead conifer keeps is brown
vec3 leafed(vec3 c){ return d_form.z>5.?dot(c,vec3(.3,.6,.1))*vec3(1.5,.95,.6):c; }
// w_year: snow, withered grass, fallen leaves, yellow ones; w_shed: 1 for forms that shed their leaves, -1 for conifers, 2 and their living light for those with colours of their own (src/FloraFile.h), 4 and that where they have no leaves. w_small, w_floor: nearer() and shorter() in the code. One tree turns before another, birches to gold, some to rust.
vec3 turned(vec3 tint,float a,float sheds){ if(sheds<0.) return fract(a*613.7)>.986?tint*vec3(1.2,.8,.62):tint*mix(vec3(.50,.74,1.02),vec3(.92,.96,.84),fract(a*29.3)*fract(a*29.3)); if(sheds>1.5) return tint; float k=clamp(w_year.w*sheds*1.6-.6*fract(a*53.7),0.,1.); vec3 y=mix(vec3(.165,.105,.018),vec3(.125,.047,.016),smoothstep(.5,.95,fract(a*19.3))); return k>0.?mix(tint,y*(.8+.4*fract(a*7.7))/greens(),k*.92):tint; }
vec3 white(vec3 c,vec3 N,vec3 up,float much){ return mix(c,vec3(.80,.83,.87),w_year.x*much*smoothstep(.25,.9,dot(N,up))); }
)";
    static constexpr const char* kAirOff="#define LIGHT(p,up)\n#define LIVES 0.\n";
    // Light is the same for a whole tree: worked out at its foot.
    static constexpr const char* kAirOn=R"(
flat out vec3 vSun; flat out vec3 vSky; out vec3 vHaze; out vec3 vLeft;
void woodLight(vec3 b,vec3 p,vec3 up){ float r=length(b+w_eye.xyz), mu=dot(up,w_sun.xyz); vSun=airSun(max(r,w_turn[1].w+1.),mu)*smoothstep(-.02,.03,mu); vSky=airSky(mu);
  float t=length(p); airWalk(w_eye.xyz,p/max(t,1e-3),w_sun.xyz,0.,t,3,vHaze,vLeft); vHaze*=aOzone.w; airMist(toScene(p/max(t,1e-3))/w_turn[0].w,t,vHaze,vLeft); }
#define LIGHT(p,up) woodLight(b,p,up)
#define LIVES aLife.x
)";
    static constexpr const char* kModelHead=R"(
layout(location=0) in vec4 a_at; layout(location=1) in vec2 a_uv; layout(location=2) in vec4 a_n; layout(location=3) in vec4 a_d;
)";
    static constexpr const char* kModelVs=R"(
uniform highp sampler2D tex4;
out vec3 vP; out vec3 vN; out vec3 vD; out vec3 vUp; out vec4 vQ; out vec3 vTint; out float vAo; out vec2 vLamp; flat out float vFade;
void main(){
  int i=int(d_at.x)+gl_InstanceID; ivec2 at=ivec2(i%512*3,i/512); vec4 A=texelFetch(tex4,at,0), S=texelFetch(tex4,at+ivec2(1,0),0); vec4 press=texelFetch(tex4,at+ivec2(2,0),0);
  vec3 b=A.xyz, up=normalize(b+w_eye.xyz), x, z; float H=S.x, W=S.y, a=S.z, leaf=step(1.5,a_at.w), ph=a_at.w-2.*leaf; axes(up,a,x,z); mat3 M=mat3(x,up,z);
  vec4 n=a_n*2.0079-1.0079, d=a_d*2.0079-1.0079; float open=floor(mod(S.w,128.)*.25)/15., low=d_form.w, to=bare(low,open,H), y=a_at.y<low?a_at.y*to/max(low,.01):to+(a_at.y-low)*(1.-to)/(1.-low), wide=smoothstep(.05,.3,length(a_at.xz));
  vec3 pl=vec3(a_at.x,y,a_at.z)*vec3(W,H,W); pl.xz*=mix(1.,lumps(wide>0.?atan(a_at.z,a_at.x):0.,y,a),wide); pl.x+=lean(a)*H*y*y; vec3 own=pl; pl=rootLaid(pl,rootFall(press.w,a),H,n.xyz);
  float T=w_turn[2].w, gust=(sin(T*.9+dot(b+w_eye.xyz,x)*.05)*.6+sin(T*.37+a*9.)*.5)*.5, flut=sin(T*(3.1+ph*4.)+ph*60.+a*30.);
  vec3 q=M*pl+x*gust*H*.014*(pl.y/H)*(pl.y/H)+(x*flut+up*flut*.6)*max(d.w,0.)*.022*leaf;
  vec3 nrm=M*n.xyz; vP=b+trodden(q,up,press.xyz,H,W,nrm); vN=normalize(nrm); vD=d_at.y>.5&&leaf<.5?own:M*d.xyz; vUp=up; vQ=vec4(a_uv,leaf,leaf>.5&&d.w<-.99?-ph-.001:leaf>.5?ph:d_at.y>.5?max(d.w,0.)*4.032:max(-d.w,0.)); vTint=toned(mod(S.w,4.)*(.86+.28*fract(ph*31.7)),d_form.z); if(leaf>.5) vTint=turned(vTint,a,d_view.w); vAo=n.w; vFade=A.w; vLamp=LIVES>0.||d_at.y>.5?vec2(-1.-a,pl.y):vec2(lamps(up,pl.y)*floor(S.w/128.)/9.,0.); LIGHT(vP,up);
  vec3 s=toScene(vP); gl_Position=w_clip*vec4(w_face.w>.5?s:place(s),1.); }
)";
    static constexpr const char* kModelIn=R"(
in vec3 vP; in vec3 vN; in vec3 vD; in vec3 vUp; in vec4 vQ; in vec3 vTint; in float vAo; in vec2 vLamp; flat in float vFade;
uniform sampler2D tex1,tex2,tex3,tex8;   // leaves: brightness, light let through, wood, cover; their relief; bark. Of a plant with pictures of its own: colour and cover, relief of the leaves, colour of the rind, its relief
)";
    // Small pictures of leaves average to air: keep the crown closed.
    static constexpr const char* kSpray=R"(
vec4 spray(){ vec4 c=texture(tex1,vQ.xy); vec2 w=fwidth(vQ.xy)*float(textureSize(tex1,0).x); c.a*=1.+max(0.,log2(max(w.x,w.y)))*.22; return c; }
// Leaves fall one by one, the twigs of a spray stay. bare: the share that has fallen.
vec3 ownColour(vec3 c){ return c*(c*(c*.305306+.682171)+.012523); }      // from sRGB
// The relief of a picture on a surface that says nothing but where its places are: u to the right, v down; mirrored or not.
vec3 ownRelief(vec3 N,vec3 p,vec2 uv,vec2 m){ vec3 a=dFdx(p), b=dFdy(p); vec2 c=dFdx(uv), d=dFdy(uv); vec3 e=cross(b,N), f=cross(N,a), T=e*c.x+f*d.x, B=e*c.y+f*d.y; float k=inversesqrt(max(max(dot(T,T),dot(B,B)),1e-30)); return normalize(T*(k*m.x)-B*(k*m.y)+N*sqrt(max(.05,1.-dot(m,m)))); }
vec2 ownTilt(vec4 r){ return r.xy*2.00787-1.00787; }
bool fallen(vec4 c,float bare){ if(bare<.01||c.b>.3) return false; vec2 q=floor(vQ.xy*48.); return fract(sin(dot(q,vec2(12.99,78.23))+vQ.w*91.)*43758.5)<bare*1.02; }
)";
    static constexpr const char* kDither=R"(
float grain(){ return fract(52.9829189*fract(dot(floor(gl_FragCoord.xy),vec2(.06711056,.00583715)))); }
// w_eye.w: how wide the change between two models is, 1 on the way, 0 where the camera stands: then the half that has more takes all.
// Between two shapes the dither blends only on the way: at rest it stands as a net of dots, so there everything takes one side.
void fade(float f){ if(f>=1.) return; float k=clamp((abs(f)-.5)/max(w_eye.w,.001)+.5,0.,1.), g=grain()*.998+.001; if(f>0.?g>=k:g<k) discard; }
)";
    static constexpr const char* kModelCastFs=R"(
void main(){ if(vQ.z>.5){ vec4 c=spray(); if(c.a<.5||fallen(c,lost(d_view.w))) discard; vec2 q=floor(vQ.xy*72.); if(fract(sin(dot(q,vec2(12.99,78.23))+vQ.w*91.)*43758.5)<.34) discard; } }   // crowns let spots of sun through
)";
    static constexpr const char* kLeafLight=R"(
layout(location=0) out vec4 o; flat in vec3 vSun; flat in vec3 vSky; in vec3 vHaze; in vec3 vLeft;
vec3 skyOn(vec3 N,vec3 up,float ao){ return mix(vSky,vec3(dot(vSky,vec3(.3333))),.45)*mix(.45,1.,.5+.5*dot(N,up))*ao*1.15; }
vec3 bounce(float mu,float ao){ return vSun*max(mu,0.)*(vec3(.05,.055,.03)*mix(1.,.4,ao)+vec3(.13,.155,.07)*(.45+.55*ao)); }   // from the ground and from the leaves around
void put(vec3 L){ o=vec4(rtsEncodeScene(L*.31831*vLeft+vHaze),1.); }
// The light the living give at night (docs/film-planets.md). a: the number of the tree, 0..1; some give much, most a little, each breathes in its own time.
float ownDark(float mu,float glow){ return max(lifeDark(mu)*(.10+1.4*glow),.7*glow*(1.-smoothstep(-.16,.05,mu))); }      // of a plant that says itself how much it gives; it needs no planet that glows
float lifeOf(float a){ return (.30+1.25*smoothstep(.45,.95,fract(a*61.3)))*(.80+.20*sin(aLife.z*(.35+.5*fract(a*7.1))+a*97.)); }
// Dots of light on a leaf, each at a place and of a size of its own; finer than the pixel they become their mean.
float lifeDice(vec2 c){ return fract(sin(dot(c,vec2(127.1,311.7)))*43758.5); }
float lifeDots(vec2 uv,float n,float share){ vec2 q=uv*n, c=floor(q); float h=lifeDice(c), k=.10+.20*lifeDice(c+7.), w=max(fwidth(q.x),fwidth(q.y)), d=length(fract(q)-.5-(vec2(lifeDice(c+3.),lifeDice(c+5.))-.5)*(.9-2.*k)); return mix(step(1.-share,h)*smoothstep(k,k*.25,d),share*.05,smoothstep(.12,.5,w)); }
// Patches, 0..1: which leaves of a crown are lit.
float lifePatch(vec2 p){ vec2 c=floor(p), f=p-c; f=f*f*(3.-2.*f); return mix(mix(lifeDice(c),lifeDice(c+vec2(1.,0.)),f.x),mix(lifeDice(c+vec2(0.,1.)),lifeDice(c+1.),f.x),f.y); }
)";
    // The searchlight: g: where its shadow is read, back: share of its light that comes through a leaf.
    static constexpr const char* kTorch=R"(
vec3 torched(vec3 g,vec3 N,vec3 G,vec3 alb,float ao,float back){
#ifdef TORCH_SHADE
  if(aTorch.x>0.){ float k=w_turn[0].w; vec3 p=toScene(vP)/k, n=toScene(N)/k; return alb*(torchLight(p,n)+torchLight(p,-n)*back)*(3.14159*mix(.55,1.,ao)*torchShade(toScene(g),toScene(G)/k))+alb*torchBack(p,n)*(3.14159*ao); }
#endif
  return vec3(0.); }
)";
    static inline const std::string kModelFs=std::string(kLeafLight)+kTorch+R"(
void main(){ fade(vFade); float leafy=step(.5,vQ.z), near=leafy>.5&&vQ.w>=0.?d_view.x:d_view.y, away=length(vP); if(d_view.z>0.) fade(clamp((d_view.z-away)/(d_view.z*.3),.004,1.)); if(near>0.&&away<near) fade(min(-(near-away)/(near*.22),-1e-4)); vec4 c=spray(); if(leafy>.5&&(c.a<.5||fallen(c,lost(d_view.w))||abs(dot(normalize(cross(dFdx(vP),dFdy(vP))),normalize(vP)))<.06+.22*mix(fract(vQ.w*57.),grain(),min(w_eye.w,1.))*(d_at.y>.5?.35:1.))) discard;   // a spray seen from its edge is a streak, not leaves
  vec3 bk=texture(tex3,vQ.xy).rgb, m;
  vec3 up=normalize(vUp), G=normalize(vN), V=normalize(-vP), Y=normalize(vD-G*dot(vD,G)+1e-5), X=cross(Y,G);
  if(leafy>.5) m=texture(tex2,vQ.xy).xyz*2.-1.; else { m=vec3(bk.g,bk.b,0.)*2.-1.; m.z=sqrt(max(.05,1.-dot(m.xy,m.xy))); X=-X; }
  vec3 N=normalize(X*m.x*1.15+Y*m.y*1.15+G*max(m.z,.25)*.9); float mu=dot(up,w_sun.xyz);
  bool own=d_at.y>.5; Bark coat; vec4 R=vec4(.5,.5,.6,.6); if(own){ if(leafy>.5){ R=texture(tex2,vQ.xy); vec2 t=ownTilt(R); N=normalize(X*t.x+Y*t.y+G*sqrt(max(.1,1.-dot(t,t)))); } else { coat=barkOf(tex3,tex8,vQ.xy,vD,vQ.w,away,dot(G,up),dot(G,barkShade(up))); R=vec4(0.,0.,coat.high,coat.rough); N=ownRelief(G,vP,vQ.xy,coat.tilt); } }
  vec3 g=vP+(leafy>.5?w_sun.xyz*(own?min(.35,d_form.x*.3):.35)*(.25+1.5*fract(c.r*7.3+c.b+vQ.w*13.)):vec3(0.));   // leaves of one spray lie at different depths
  float sh=sunShade(toScene(g),toScene(leafy>.5?normalize(G+w_sun.xyz*.6):G)/w_turn[0].w);
  float s=c.r/.62; s=mix(s,s*s,.6); vec3 leaf=leafed(greens()*vTint*(.18+.80*s)*mix(vec3(1.),vec3(1.25,1.1,.7),fract(vQ.w*57.)*.35))+.0015;
  vec3 rind=young(barked(w_bark.rgb*(.30+2.7*bk.r*bk.r)*vTint),vTint*(.6+.65*bk.r),leafy>.5||vQ.w<=0.?1.:.0255-vQ.w*.0255), alb=leafy>.5?mix(leaf,w_bark.rgb*.55*s,smoothstep(.4,.8,c.b)):rind;
  if(own){ alb=(leafy>.5?ownColour(c.rgb):coat.alb)*vTint*(leafy>.5?mix(vec3(1.),vec3(1.14,1.05,.84),fract(vQ.w*57.)*.35):vec3(1.)); s=leafy>.5?.62+R.b*.8:s; bk.r=leafy>.5?bk.r:R.b*.6;
    // Under the lens a texel is not flat: small veins, paler than what lies between them when light falls on them and brighter when it comes through, cushions between, dust.
    if(leafy>.5&&away<4.){ vec2 q=vQ.xy*float(textureSize(tex1,0).x); float px=max(length(dFdx(q)),length(dFdy(q)))*.7, vein, high, mott; if(px<1.1){ leafLens(q,px,vein,high,mott); alb*=clamp(.95+.20*mott+.34*vein,.4,1.6); R.b*=clamp(1.-.45*vein+.3*mott,.3,1.5); R.a=clamp(max(R.a,.34)+.10*mott+.14*vein,.05,1.);
      float size=length(dFdx(vP))/max(length(dFdx(q)),1e-4), h=high*size*.10*smoothstep(1.1,.5,px); vec3 dx=dFdx(vP), dy=dFdy(vP), a=cross(dy,N), b=cross(N,dx); float det=dot(dx,a); vec3 g=sign(det)*(dFdx(h)*a+dFdy(h)*b); N=normalize(abs(det)*N-g*min(1.,1.5*abs(det)/max(length(g),1e-20))); } } }
  alb=white(alb,leafy>.5?normalize(N+G):N,up,mix(.7,.3,lost(d_view.w)));
  float nl=dot(N,w_sun.xyz), ao=.2+.8*clamp(vAo,0.,1.); if(own&&leafy<.5){ float hole=clamp(coat.pit,0.,1.)*mix(.35,1.,clamp(o_rind.y/.012,.12,1.)); ao*=1.-.68*hole; sh*=1.-.75*hole; } float k=leafy>.5?max(nl*.72+.18,0.)*mix(.75,1.,smoothstep(-.4,.4,dot(G,w_sun.xyz))):max(nl,0.);
  float back=leafy*(max(-nl,0.)*.30+.10+pow(max(dot(-V,w_sun.xyz),0.),4.)*.85); vec3 through=alb*vec3(1.25,1.2,.45);   // yellower, strongest against the sun
  if(own) through=alb*mix(vec3(1.),alb/max(max(alb.r,max(alb.g,alb.b)),.01),.6)*1.9*R.b;
  vec3 behind=own?leafy*through*(skyOn(-N,up,ao)*mix(vec3(.55,.60,.25),vec3(.85),sh)+bounce(mu,ao)*.8):vec3(0.);      // the light of the sky comes through a leaf as well: no crown is black against it. In the shade it has come through other leaves before
  vec3 L=alb*(vSun*k*sh*(leafy>.5?mix(.55,1.,ao):mix(.3,1.,smoothstep(.4,.8,vAo)))+skyOn(N,up,ao)+bounce(mu,ao)+vec3(1.,.62,.32)*max(vLamp.x,0.)*mix(.5,4.,leafy)*(.62-.38*dot(N,up))*mix(.35,1.,ao))+through*vSun*back*sh*mix(.4,1.,ao)+behind;
  vec3 h=normalize(V+w_sun.xyz); float nh=max(dot(N,h),0.), fr=.04+.96*pow(1.-max(dot(V,h),0.),5.); if(own){ float e=mix(110.,5.,sqrt(R.a)); L+=(vSun*sh*max(nl,0.)*fr*pow(nh,e)*(e+2.)*.07+vSky*(1.-R.a)*.05*pow(1.-max(dot(N,V),0.),3.)+leafy*vSky*mix(.18,1.,sh)*mix(.15,1.,smoothstep(-.2,.5,dot(reflect(-V,N),up)))*(.035+(max(1.-R.a,.04)-.035)*pow(1.-max(dot(N,V),0.),5.))*.8*(1.-.8*R.a))*ao; }
  else if(leafy>.5) L+=(vSun*sh*max(nl,0.)*fr*pow(nh,22.)*1.7+vSky*.012*pow(1.-max(dot(N,V),0.),3.))*ao;
  float dark=1.8*(own?ownDark(mu,leafy>.5?d_at.z:d_at.w):lifeDark(mu)); if(dark>0.){ float a=-1.-vLamp.x, own=lifeOf(a)*dark; vec3 tone=lifeTone(.12+.55*fract(a*23.7));
    // Leaves: their veins faintly and dots along them; bark: threads in its cracks, most of them near the root. What is lit so lights the leaves around.
    if(leafy>.5){ float lit=smoothstep(.38,.85,lifePatch(vQ.xy*9.+vQ.w*37.)), vein=smoothstep(.55,1.15,s); L+=own*(tone*lit*(.05+.75*vein*vein+1.8*lifeDots(vQ.xy,46.,.22))+alb*tone*1.1*ao); }
    else { vec3 at=L; float low=exp(-max(vLamp.y,0.)*.35), vein=smoothstep(.42,.10,bk.r)*smoothstep(.40,.62,textureLod(tex3,vQ.xy*.21+a,3.).r+.12*low); L+=own*(lifeTone(.80+.2*fract(a*5.3))*vein*(.25+1.9*low)+alb*tone*.9);
      L=mix(at+dark*(lifeTone(.80+.2*fract(a*5.3))*vein*(.22+1.5*low)+alb*lifeTone(.4)*.7),L,smoothstep(8.,40.,length(vP))); } }      // at arm's length it is the bark of Closeup.h
  put(L+torched(vP,N,G,alb,ao,.35*leafy)); }
)";
    // A tree's picture is chosen between the two nearest by the dither: no card turns at a stroke.
    static constexpr const char* kCardVs=R"(
uniform highp sampler2D tex4,tex3; flat out vec3 vStand;
out vec3 vP; out vec3 vUp; out vec2 vU; out vec3 vTint; out vec2 vLow; flat out mat3 vM; flat out vec4 vCell; flat out vec4 vBend; flat out float vSide; out vec2 vLamp; flat out float vFade; flat out float vLimb; flat out float vStem; flat out vec3 vOwn;
// A stand: an upright card across the view, its foot along the slope. What stands on it: stand() in kCardIn.
// d_view: metres to which the nearer level reaches and the farther. Cards go and the nearer level comes, that goes and the farther comes, all by one dither.
void stand(vec3 b,vec3 up,vec4 A,vec4 S,int k){
  vec3 x, z; axes(up,0.,x,z); vec2 fall=(vec2(mod(S.x,4096.),floor(S.x/4096.))/4095.-.5)*3.; float d=length(b), wide=-S.y, keep=mod(S.z,2.), far=step(2.,S.z); int m=int(S.w), one=m%64, two=m/64;
  float come=far>.5?smoothstep(d_view.x*.9,d_view.x,d):smoothstep(w_reach.y*.55,w_reach.y,d), go=far>.5?smoothstep(d_view.y*.75,d_view.y,d):smoothstep(d_view.x*.9,d_view.x,d);
  vec3 v=normalize(b), n=normalize(up-x*fall.x-z*fall.y), r=normalize(cross(v,up)); go=max(go,smoothstep(.6,.85,dot(-v,n)));      // from above rows would show: there the ground has the crowns
  vFade=come<1.?min(come-1.,-1e-4):1.-go; float H=max(w_forms[one].x,w_forms[two].x)*1.14; if(come<1.&&go>0.) vFade=0.;
  vec2 q=vec2(k%2,k/2); float s=(q.x-.5)*wide, fallTo=dot(vec2(dot(v,x),dot(v,z)),fall)+clamp(dot(-v,up),0.,1.), rise=clamp(fallTo,-1.2,1.2)*wide/1.5, low=H*.2+abs(rise)*.5; H+=abs(rise)*.5; vU=vec2(q.x*wide,mix(-low,H,q.y)); vP=b+r*s+up*(dot(vec2(dot(r,x),dot(r,z)),fall)*s+vU.y);
  vec3 to=normalize(cross(r,up)); vM=mat3(r,up,dot(to,v)>0.?-to:to); float el=degrees(asin(clamp(dot(-v,up),0.,1.)));
  vStand=vec3(wide,keep,clamp((el-8.)/28.,0.,2.)); vCell=vec4(float(one),float(two),fract(S.w),A.w); vBend=vec4(0.); vSide=rise; vTint=vec3(1.); vUp=up; vLow=vec2(1.,keep); vLamp=vec2(LIVES>0.?-1.-A.w:0.,H*.5); vLimb=.5; vStem=0.; { float sheds=w_shed[one/4][one%4]; vOwn=vec3(step(1.5,sheds)*(sheds-(sheds>3.5?3.:1.)),w_up.w,0.); }
  if(vFade==0.||come<=0.||w_forms[one].x<=0.){ vP=b; gl_Position=vec4(2.,2.,2.,1.); LIGHT(vP,up); return; } LIGHT(vP,up); gl_Position=w_clip*vec4(place(toScene(vP)),1.); }
void main(){
  int i=gl_VertexID/4, k=gl_VertexID%4; ivec2 at=ivec2(i%512*2,i/512); vec4 A=texelFetch(tex4,at,0), S=texelFetch(tex4,at+ivec2(1,0),0), O=texelFetch(tex3,ivec2(0,at.y),0);
  float a=A.w, age=S.x, keep=S.z, model=floor(S.w), lit=fract(S.w)/.9; vec3 b=O.xyz+A.xyz, up=normalize(b+w_eye.xyz), x, z; vStand=vec3(0.); if(S.y<-1.){ stand(b,up,A,S,k); return; } axes(up,a,x,z); vM=mat3(x,up,z);
  float d=length(b), small=w_small[int(model)/4][int(model)%4], under=step(age,-.999), e=d*mix(age<0.?2.2:keep>=10.?(age>1.4?.25/age:1.):min(small,1.),max(small,1.),under)/(.9+.2*fract(a*97.)), less=under>.5?max(max(w_floor.y,small*.7),age<-2.5?w_reach.y/(w_floor.x*(.25+.75*fract(age*173.3))):0.):age<0.?5.:1., stay=step(fract(a*331.7),.4999999), thin=smoothstep(.62,.95,d/w_reach.z);
  vFade=e>=w_reach.x*1.1?2.:max((e/w_reach.x-1.)*10.,0.);
  float gone=keep>=10.?smoothstep(w_reach.w*.75,w_reach.w*.86,d):smoothstep(w_reach.y*.55,w_reach.y,d*less); if(gone>0.) vFade=min(vFade,1.)*(1.-gone);   // the ground takes its colour over meanwhile
  float size=O.w*mix(1.-thin,1.,stay), low=w_low[int(model)/4][int(model)%4];
  vec4 F=w_forms[int(model)]; vStem=step(.29,F.w)*step(F.w,.33); vec3 own=shaped(a,age,keep,low); bool street=keep>=10.; float H=(street?keep-10.:F.x*own.x)*size, W=(street?age*10.:F.y*own.y)*size*mix(1.,1.3,thin*stay); if(street) own.z=16./15.;
  vec3 v=w_face.w>.5?-w_face.xyz:normalize(b+up*H*.5), r=normalize(cross(v,up+.001)), u=cross(r,v), w=-(v*vM);
  float el=degrees(asin(clamp(w.y,0.,1.))), row=el<36.?(el-8.)/28.:1.+(el-36.)/30., sn=max(w.y,0.), cs=sqrt(1.-sn*sn);
  vec2 q=vec2(k%2,k/2), half_=vec2(W*1.3,H*.56*cs+W*1.3*sn);
  vCell=vec4(mod(atan(w.z,w.x)/6.2831853*8.+8.,8.),clamp(row,0.,2.),mod(model,w_more.x/8.)*8.,floor(model*8./w_more.x)*3.); vU=q; vBend=vec4(low,bare(low,own.z,H),H*max(cs,.25)/(2.*half_.y),a); vSide=atan(dot(r,z),dot(r,x));
  vTint=toned((.80+.4*fract(a*17.3))*F.z,F.w); { float sheds=w_shed[int(model)/4][int(model)%4]; vOwn=vec3(step(1.5,sheds)*(sheds-(sheds>3.5?3.:1.)),under>.5?H:w_up.w,sheds>3.5?0.:F.y*own.y*1.3/max(F.x*own.x*.56,.01)); if(sheds>1.5) sheds=0.; vec3 plain=vTint; vTint=turned(vTint,a,sheds); sheds=max(sheds,0.); vTint=mix(vTint,plain,w_year.z*sheds); vLimb=mix(.7,.25,w_year.z*sheds); } vUp=up; vLow=vec2(under>.5?0.:q.y,street?0.:keep); vLamp=LIVES>0.||vOwn.x>.5?vec2(-1.-a,q.y*H):vec2(lamps(up,q.y*H)*lit,0.); vP=b+up*H*.5+r*(q.x*2.-1.)*half_.x+u*(q.y*2.-1.)*half_.y;      // twigs hold less snow than needles
  vP+=x*lean(a)*H*q.y*q.y;
  if(vFade<=0.||size<.03){ vP=b; gl_Position=vec4(2.,2.,2.,1.); LIGHT(vP,up); return; } LIGHT(vP,up);
  vec3 s=toScene(vP); gl_Position=w_clip*vec4(w_face.w>.5?s:place(s),1.); }
)";
    static constexpr const char* kCardIn=R"(
in vec3 vP; in vec3 vUp; in vec2 vU; in vec3 vTint; in vec2 vLow; flat in mat3 vM; flat in vec4 vCell; flat in vec4 vBend; flat in float vSide; in vec2 vLamp; flat in float vFade; flat in float vLimb; flat in float vStem; flat in vec3 vOwn; flat in vec3 vStand; uniform sampler2D tex1,tex2;
// The place in the picture for a place on the card: the picture shows the form, the card its tree with lower boughs and lumps of its own.
vec2 drawn(vec2 q){ float y=(q.y-.5)/vBend.z+.5, f=y<vBend.y?y*vBend.x/max(vBend.y,.01):vBend.x+(y-vBend.y)*(1.-vBend.x)/(1.-vBend.y), s=q.x*2.-1.;
  s/=mix(1.,lumps(vSide+(s<0.?3.14159:0.),clamp(y,0.,1.),vBend.w),smoothstep(.04,.23,abs(s))); return mix(vec2(.02),vec2(.98),clamp(vec2(s*.5+.5,q.y+(f-y)*step(0.,y)*step(y,1.)*vBend.z),0.,1.)); }
vec3 leafHash(vec2 p){ uvec2 u=uvec2(ivec2(p)+4096); uint h=u.x*0x85EBCA77u^u.y*0xC2B2AE3Du; h=(h^(h>>15))*0x27D4EB2Fu; h^=h>>13; return vec3(h&1023u,(h>>10)&1023u,(h>>20)&1023u)/1023.; }
vec4 card(out vec4 shape){ vec2 p=drawn(vU); vec2 g=floor(gl_FragCoord.xy), n=mix(vec2(.5),fract(vec2(dot(g,vec2(.7548777,.5698403)),dot(g,vec2(.5698403,.3247180)))),min(w_eye.w,1.)), f=vCell.xy; vec3 own=vec3(1.,0.,0.);
  vec2 dx=dFdx(p)/w_more.xy*.62, dy=dFdy(p)/w_more.xy*.62;   // the choice of a picture must not blur it
  // Nearer than its picture is sharp, a grown plant's card is laid with leaves: each takes colour, side and presence whole from the picture at its middle. So the outline is one of leaves, not of texels, and no memory goes into it.
  float big=vOwn.x>.5&&vOwn.z>0.?1./(w_more.z*max(length(vec2(dFdx(p.y),dFdy(p.y))),1e-5)):0.;
  if(big>1.3){ vec2 at=vec2(floor(f.x+.5),floor(f.y+.5)); vec4 m=textureLod(tex2,(vec2(mod(at.x,8.),min(at.y,2.))+vCell.zw+p)/w_more.xy,0.);
    if(length(m.xyz*2.-1.)<.88){ float fine=exp2(clamp(floor(log2(big/3.2)+n.x*.12),-1.,3.)); vec2 k=w_more.z*.74*fine*vec2(vOwn.z,1.), t=p*k, c0=floor(t-.5), best=t; float least=9.;
      for(int i=0;i<4;i++){ vec2 q=c0+vec2(i&1,i>>1); vec3 h=leafHash(q+floor(vBend.w*977.)); vec2 e=q+.12+.76*h.xy, v=t-e; float a=h.z*6.2831853; vec2 l=vec2(cos(a),sin(a)); v=vec2(dot(v,l),dot(v,vec2(-l.y,l.x))); float d=abs(v.y+.25*v.x*v.x)*1.5+v.x*v.x*.75; if(d<least){ least=d; best=e; own=vec3(h.z,h.xy-.5); n=mix(vec2(.5),h.yx,min(w_eye.w,1.)); } }
      best=clamp(best/k,vec2(.02),vec2(.98)); m=textureLod(tex2,(vec2(mod(at.x,8.),min(at.y,2.))+vCell.zw+best)/w_more.xy,0.); if(length(m.xyz*2.-1.)>.88) best=p, own=vec3(.5,0.,0.), least=.4;      // wood is not cut into leaves
      p=mix(p,best,smoothstep(1.3,1.9,big)); own.x=mix(1.,(.78+.44*own.x)*(1.20-.46*min(least,.8)),smoothstep(1.3,2.6,big)); own.yz*=.5*smoothstep(1.3,2.6,big); } }
  f=vec2(mod(floor(f.x+n.x),8.),min(floor(f.y+n.y),2.))+vCell.zw; vec2 u=(f+p)/w_more.xy;
  vec4 c=textureGrad(tex1,u,dx,dy); if(c.a<.45) discard; c.rgb/=max(c.a,.05); shape=textureGrad(tex2,u,dx,dy); if(vOwn.x>.5){ c.rgb*=own.x; shape.xy+=own.yz*length(shape.xyz*2.-1.); } return c; }
)";
    // A stand. Its trees stand at all depths of its piece of ground, and on a slope, or seen from above, the far ones higher (vSide: metres from the first to the last), so no rows show: every tree of a row takes a picture, a height, a shade of its own from its number. Where a tree stands before another is the dark of the wood, nowhere else: at the edge of a wood a slab of it would show.
    static constexpr const char* kStandFs=R"(
// Four dice of a tree by its place in the row, its row, its stand.
vec4 dice4(float c,int row){ uint h=uint(int(c)+4096)*0x9E3779B1u^uint(row+1)*0x85EBCA77u^uint(int(vCell.w*65536.))*0xC2B2AE3Du; h^=h>>15u; h*=0x2c1b3c6du; h^=h>>13u; return vec4(h&255u,h>>8u&255u,h>>16u&255u,h>>24u)/256.; }
vec4 stand(out vec3 N,out vec4 shape,out vec3 tint){
  vec2 dx=dFdx(vU), dy=dFdy(vU); vec4 F=w_forms[int(vCell.x)]; float gap=F.y*1.55, sn=sin(radians(8.+28.*vStand.z)), cs=sqrt(1.-sn*sn), g=mix(.5,grain(),min(w_eye.w,1.)), shade=0.;
  for(int i=0;i<3;i++){ float q=vU.x/gap+float(i)*.37, c=floor(q), h; vec4 R=dice4(c,i); h=R.x; if(h>vStand.y*1.25) continue; float h2=R.y; int m=int(h2<vCell.z?vCell.y:vCell.x); if(w_forms[m].x<=0.) m=int(vCell.x); vec4 G=w_forms[m];
    float H=G.x*(.62+.5*R.z), W=G.y*(.8+.35*h2), at=(c+.5-float(i)*.37+(h2-.5)*.3)*gap, y=vU.y-vSide*((float(i)+R.w)/3.-.5); if(at<W||at>vStand.x-W) continue;
    shade+=step(abs(vU.x-at),W*1.4)*step(-H*.04,y)*step(y,H*.62);
    vec2 full=vec2(W*2.6,2.*(H*.56*cs+W*1.3*sn)), p=vec2((vU.x-at)/full.x+.5,(y-H*.5)*cs/full.y+.5); if(any(lessThan(p,vec2(.02)))||any(greaterThan(p,vec2(.98)))) continue;
    float side=floor(h*53.)-8.*floor(floor(h*53.)/8.), row=min(floor(vStand.z+g),2.), cols=w_more.x/8.; vec2 f=vec2(side+mod(float(m),cols)*8.,row+floor(float(m)/cols)*3.), k=.62*vec2(1.,cs)/full/w_more.xy, u=(f+p)/w_more.xy;
    vec4 t=textureGrad(tex1,u,dx*k,dy*k); if(t.a<.42) continue; t.rgb/=t.a; vec4 n=textureGrad(tex2,u,dx*k,dy*k); vec3 o=n.xyz*2.-1.; float w=side*.78539816, C=cos(w), Z=sin(w);
    N=normalize(vM*vec3(o.x*Z-o.z*C,o.y,o.x*C+o.z*Z)); shape=vec4(n.xyz,n.a*smoothstep(-.1,.6,y/H)); tint=turned(toned((.8+.4*h2)*G.z,G.w),fract(h*7.13+h2),w_shed[m/4][m%4]); return t; }
  if(shade<1.5||vStand.y<.305) discard;      // the lone trees of open land (planet/Wood.h, kSparseStand) have no wood behind them
  N=vM[1]; shape=vec4(.5,.5,1.,.12); tint=vec3(1.); return vec4(sqrt(greens()*.45*F.z),1.); }
)";
    static constexpr const char* kCardCastFs="void main(){ vec4 s; card(s); }\n";
    static inline const std::string kCardFs=std::string(kLeafLight)+kTorch+kStandFs+R"(
void main(){ fade(vFade); vec4 m, c; vec3 up=normalize(vUp), N, tint=vTint; if(vStand.x>0.) c=stand(N,m,tint); else { c=card(m); N=normalize(vM*(m.xyz*2.-1.)+up*.02); } vec3 alb=c.rgb*c.rgb*tint, V=normalize(-vP); float ao=.2+.8*m.a, mu=dot(up,w_sun.xyz), nl=dot(N,w_sun.xyz), d=length(vP); alb=white(alb,N,up,vLimb);
  float sh=sunShade(toScene(vP+w_sun.xyz*vOwn.y*.5),toScene(up)/w_turn[0].w), k=max(nl*.72+.18,0.)*mix(.72,1.1,smoothstep(-.4,.4,nl));
  float back=max(-nl,0.)*.30+.10+pow(max(dot(-V,w_sun.xyz),0.),4.)*.85; vec3 through=alb*vec3(1.25,1.2,.45)*(1.-vStem);
  vec3 behind=vec3(0.); if(vOwn.x>.5) { through=alb*mix(vec3(1.),alb/max(max(alb.r,max(alb.g,alb.b)),.01),.6)*1.9*clamp((1.-length(m.xyz*2.-1.))/.55,0.,.8); behind=through*(skyOn(-N,up,ao)*mix(vec3(.55,.60,.25),vec3(.85),sh)+bounce(mu,ao)*.8); }      // kSnapFs wrote it so
  else if(w_bark.w<0.){ vec3 one=vec3(1.), t=alb/max(dot(alb,one),1e-4), g=greens()*vTint, l=g/max(dot(g,one),1e-4), w=w_bark.rgb/max(dot(w_bark.rgb,one),1e-4); through*=1.-smoothstep(-.02,.06,distance(t,l)-distance(t,w)); }      // light goes through leaves, not through wood
  sh*=smoothstep(0.,.3,m.a)*mix(1.,mix(.25,1.,smoothstep(.1,.75,vLow.x)),vLow.y*smoothstep(w_sun.w*.55,w_sun.w,d));   // beyond the shadow map the lower half stands in the shade of the neighbours
  float dark=1.8*(vOwn.x>.5?ownDark(mu,vOwn.x-1.):lifeDark(mu)); if(vOwn.x>.5) c.g=max(c.r,max(c.g,c.b)); vec3 own=vec3(0.); if(dark>0.){ float a=-1.-vLamp.x; vec2 spot=vStand.x>0.?vU*.05:vU; vec3 tone=lifeTone(.12+.55*fract(a*23.7)); own=lifeOf(a)*dark*smoothstep(0.,.3,m.a)*(tone*smoothstep(.30,.80,lifePatch(spot*vec2(11.,14.)+a*91.))*(.02+.55*smoothstep(.16,.50,c.g)+1.5*lifeDots(spot*vec2(1.,1.3)+a,52.,.25)*smoothstep(.10,.3,c.g))+alb*tone*1.1*ao); }
  put(own+alb*(vSun*k*sh*mix(.55,1.,ao)+skyOn(N,up,ao)+bounce(mu,ao)+vec3(1.,.62,.32)*max(vLamp.x,0.)*3.5*(.62-.38*dot(N,up))*mix(.35,1.,ao))+through*vSun*back*sh*mix(.4,1.,ao)+behind+torched(vP,N,N,alb,ao,.35)*smoothstep(0.,.3,m.a)); }
)";
    static constexpr const char* kSnapVs=R"(
out vec3 vP; out vec3 vN; out vec3 vD; out vec3 vUp; out vec4 vQ; out vec3 vTint; out float vAo; out vec2 vLamp; flat out float vFade;
void main(){ vec3 v=-d_view.xyz, up=vec3(0.,1.,0.), r=normalize(cross(v,up)), u=cross(r,v), q=a_at.xyz*d_form.yxy; float leaf=step(1.5,a_at.w), ph=a_at.w-2.*leaf; vec4 n=a_n*2.0079-1.0079;
  vP=v; vN=n.xyz; vD=a_d.xyz*2.0079-1.0079; vUp=up; vLamp=vec2(0.); vQ=vec4(a_uv,leaf,ph); vTint=vec3(.86+.28*fract(ph*31.7)); vAo=n.w; vFade=2.;
  vec3 c=q-up*d_form.x*.5; float sn=d_view.y, cs=sqrt(1.-sn*sn); vec2 s=clamp(vec2(dot(c,r)/(d_form.y*1.3),dot(c,u)/(d_form.x*.56*cs+d_form.y*1.3*sn))*.96,-1.,1.)*.5+.5;
  gl_Position=vec4((d_at.xy+s)/w_more.xy*2.-1.,dot(c,v)/(d_form.x+d_form.y*2.),1.); }
)";
    static constexpr const char* kSnapFs=R"(
layout(location=0) out vec4 oS; layout(location=1) out vec4 oN;
void main(){ float leafy=step(.5,vQ.z); vec4 c=spray(); if(leafy>.5&&(c.a<.5||fallen(c,lost(d_at.z)))) discard; vec3 bk=texture(tex3,vQ.xy).rgb, G=normalize(vN), m=leafy>.5?texture(tex2,vQ.xy).xyz*2.-1.:vec3(0.,0.,1.), Y=normalize(vD-G*dot(vD,G)+1e-5), X=cross(Y,G);
  float s=c.r/.62; s=mix(s,s*s,.6); vec3 leaf=leafed(greens()*vTint*(.18+.80*s)*mix(vec3(1.),vec3(1.25,1.1,.7),fract(vQ.w*57.)*.35))+.0015, alb=leafy>.5?mix(leaf,w_bark.rgb*.55*s,smoothstep(.4,.8,c.b)):barked(w_bark.rgb*(.30+2.7*bk.r*bk.r));
  oN=vec4(normalize(X*m.x*.8+Y*m.y*.8+G)*.5+.5,clamp(vAo,0.,1.));
  if(d_at.w>.5){ vec4 R=leafy>.5?texture(tex2,vQ.xy):vec4(.5,.5,0.,1.); vec2 t=ownTilt(R); alb=ownColour(leafy>.5?c.rgb:bk)*vTint; oN.xyz=normalize(X*t.x*.8+Y*t.y*.8+G)*(leafy>.5?1.-.55*R.b:1.)*.5+.5; }      // the shorter a normal, the more light goes through
  oS=vec4(sqrt(clamp(alb,0.,1.)),1.); }
)";
    // What lies deeper than its surroundings in a picture is dark: the gaps between the sprays, which a card has no depth for.
    static constexpr const char* kHollowFs=R"(
layout(std140) uniform U0 { vec4 uCell; }; uniform sampler2D tex0,tex1; uniform highp sampler2D tex2; in vec2 vUv; layout(location=0) out vec4 oS; layout(location=1) out vec4 oN;
void main(){ ivec2 p=ivec2(gl_FragCoord.xy), c=ivec2(uCell.x), lo=p/c*c, hi=lo+c-1; oS=texelFetch(tex0,p,0); vec4 m=texelFetch(tex1,p,0); oN=m; if(oS.a<.5) return; float d=texelFetch(tex2,p,0).r, s=0., n=0.;
  for(int i=0;i<40;i++){ float r=1.+13.*sqrt((float(i)+.5)/40.), a=float(i)*2.39996; ivec2 q=p+ivec2(round(vec2(cos(a),sin(a))*r)); if(any(lessThan(q,lo))||any(greaterThan(q,hi))) continue; float e=(d-texelFetch(tex2,q,0).r)*uCell.x; n+=1.; s+=clamp(e/r*2.2,0.,1.)*step(e,40.); }
  oN=vec4(m.rgb,m.a*pow(1.-s/max(n,1.),1.1)); }
)";
    // uStep: texels a side, and in yz where the picture lies on its sheet.
    static constexpr const char* kHalfFs=R"(
layout(std140) uniform U0 { vec4 uStep; }; uniform sampler2D tex0,tex1; layout(location=0) out vec4 oS; layout(location=1) out vec4 oN;
void main(){ int n=int(uStep.x); ivec2 p=(ivec2(gl_FragCoord.xy)-ivec2(uStep.yz))*n; oS=oN=vec4(0.); for(int i=0;i<n*n;i++){ ivec2 q=p+ivec2(i%n,i/n); oS+=texelFetch(tex0,q,0); oN+=texelFetch(tex1,q,0); } oS/=float(n*n); oN/=float(n*n); }
)";
    static constexpr const char* kGround=R"( { vec4 g_leaf,g_bark,g_far,g_cell[3],g_part[3]; };
vec3 woodTone=vec3(1.);      // the caller's: how the crowns there differ from the common ones, where a satellite has seen them
float woodHash(ivec3 c){ uvec3 u=uvec3(c); uint h=u.x*0x85EBCA77u; h^=h>>15; h=(h^u.y)*0xC2B2AE3Du; h^=h>>13; h=(h^u.z)*0x27D4EB2Fu; h^=h>>16; h*=0x165667B1u; h^=h>>11; return float(h>>8)/8388607.5-1.; }
vec4 woodNoise(ivec3 cell,vec3 p){ vec3 k=floor(p), f=p-k, u=f*f*f*(f*(f*6.-15.)+10.), du=30.*f*f*(f*(f-2.)+1.); ivec3 i=cell+ivec3(k);
  float a=woodHash(i),b=woodHash(i+ivec3(1,0,0)),c=woodHash(i+ivec3(0,1,0)),d=woodHash(i+ivec3(1,1,0)),e=woodHash(i+ivec3(0,0,1)),g=woodHash(i+ivec3(1,0,1)),h=woodHash(i+ivec3(0,1,1)),l=woodHash(i+ivec3(1,1,1));
  float k0=a,k1=b-a,k2=c-a,k3=e-a,k4=a-b-c+d,k5=a-c-e+h,k6=a-b-e+g,k7=-a+b+c-d+e-g-h+l;
  return vec4(k0+k1*u.x+k2*u.y+k3*u.z+k4*u.x*u.y+k5*u.y*u.z+k6*u.z*u.x+k7*u.x*u.y*u.z,du*vec3(k1+k4*u.y+k6*u.z+k7*u.y*u.z,k2+k5*u.z+k4*u.x+k7*u.z*u.x,k3+k6*u.x+k5*u.y+k7*u.x*u.y)); }
void woodGround(vec3 p,vec3 up,vec3 view,float trees,inout vec3 colour,inout vec3 normal){
  if(g_leaf.a<=0.||trees<=.004) return; float away=length(p), far=max(smoothstep(g_far.x,g_far.y,away),1.-g_far.w), near=1.-far, dim=smoothstep(g_far.z*.55,g_far.z*1.15,away)*near;
  colour*=1.-.6*dim*smoothstep(0.,.8,trees);        // under the trees that stand there, beyond the shadow map
  if(far<=0.) return; float cover=(1.-exp(-1.5*trees/clamp(dot(up,view),.22,1.)))*far, light=0.; vec3 bump=vec3(0.);
  for(int i=0;i<3;i++){ float lam=g_cell[i].w, w=smoothstep(1.5,4.,lam/(away*g_bark.w)); if(w>0.){ vec4 z=woodNoise(ivec3(g_cell[i].xyz),g_part[i].xyz+p/lam); bump+=z.yzw*w*(i==0?.55:.3); light+=z.x*w*(i==0?.6:.22); } }
  colour=mix(colour,g_leaf.rgb*woodTone*(1.+light),cover); normal=normalize(mix(normal,normalize(up+normal*.6-(bump-up*dot(bump,up))*.7),cover)); }
)";
};

} // namespace genesis::world
