#pragma once
// GENESIS wild flora: the generated plants of a planet, ready for a game. The twin of Wildlife.h.
//
// Herbarium.h says what grows on a planet, from its numbers, storey by storey; FloraGrow.h grows a body. Here each becomes a .glb with
// pictures of bark and leaves inside, at three distances. A plant stands still: the wind is the renderer's matter.
//
// Same numbers, same plants, same bytes. No files, no renderer. src/Kit.h hands them to games.
#include "FloraGrow.h"
#include "GameGlb.h"
#include "Herbarium.h"
#include "Wildlife.h"

namespace aiverse::genesis::wildflora {
using creature::V;
using I=bodyplan::I;

struct Options {
    std::uint64_t seed=0;      // 0: from the planet's numbers
    int most=16;               // kinds
};

struct Kind {
    int number=0;              // stable for a planet and a seed
    std::string layer;         // canopy, shrub, ground; shore: at the edge of the water
    std::string description;   // "tree of the roof with an umbrella crown and feathered leaves, 21 m"
    double heightM=1, wideM=1; // of a grown one, by its numbers; the width of the crown
    double share=1;            // of the plants of its layer
    double warmFrom=-60, warmTo=80, rainFrom=0, rainTo=1e5;   // yearly means where it lives, C and mm
    int open=0;                // 1: wants the open, -1: only under others, 0: both
    V leaf, stem;              // linear colours
    herbarium::Species species;
};

namespace detail {
inline const char* layer(herbarium::Storey s) {
    using S=herbarium::Storey;
    switch (s) {
        case S::emergent: case S::roof: case S::middle: return "canopy";
        case S::understorey: case S::shrub: case S::climber: return "shrub";
        case S::floor: return "ground";
        case S::shore: return "shore";
        default: return "";    // guests sit on the boughs of others, there is no place for them on the ground
    }
}
// How many of a storey stand to one of the roof.
inline double crowd(herbarium::Storey s) {
    using S=herbarium::Storey;
    switch (s) { case S::emergent: return .1; case S::middle: return .55; case S::understorey: return .65; case S::climber: return .35; default: return 1; }
}
inline std::string describe(const herbarium::Species& s) {
    static constexpr const char* storeys[]{"giant over the roof of the wood","tree of the roof","tree of the middle storey","plant of the shade","shrub","plant of the floor","plant of the water's edge","climber","guest"};
    static constexpr const char* bodies[]{"","cap","column","pads","barrel","bladder","cup","tube","sail","coil","coral","bracket","lattice","cushion","puffball"};
    static constexpr const char* crowns[]{"a cone for a crown","a narrow crown","a round crown","an umbrella crown","a crown like a vase","hanging boughs","a crown in tiers"};
    static constexpr const char* blades[]{"narrow","oval","heart-shaped","round","arrow-shaped","lobed","hand-shaped","strap","needle","scale","fan","spoon-shaped","star-shaped","ribbon","thread"};
    const auto& g=s.genome;
    std::string out=storeys[int(s.storey)], with;
    const auto add=[&](const std::string& t) { with+=(with.empty() ? " with " : " and ")+t; };
    if (g.flesh.form!=flora::Form::none) out+=std::string(", ")+bodies[int(g.flesh.form)];
    if (g.wood.present && s.tallM>2) add(crowns[int(g.wood.outline)]);
    if (g.leaf.present) {
        const auto c=g.leaf.compound;
        add(c==flora::Compound::simple || c==flora::Compound::trifoliate ? std::string(blades[int(g.leaf.blade)])+" leaves" :
            c==flora::Compound::frond ? "fronds" : c==flora::Compound::palmate ? "leaves like open hands" : "feathered leaves");
    }
    char tall[32];
    std::snprintf(tall,sizeof tall,s.tallM<1 ? ", %.0f cm" : s.tallM<10 ? ", %.1f m" : ", %.0f m",s.tallM<1 ? std::max(1.,s.tallM*100) : s.tallM);
    return out+with+tall;
}
inline std::string picture(const flora::Image& m,int channels) {
    std::vector<std::uint8_t> px(std::size_t(m.w)*std::size_t(m.h)*std::size_t(channels));
    for (std::size_t i=0;i<px.size()/std::size_t(channels);++i) for (int c=0;c<channels;++c) px[i*std::size_t(channels)+std::size_t(c)]=m.px[i*4+std::size_t(c)];
    return png::encode(m.w,m.h,channels,px);
}
// x and y of the normal are in the relief picture, z follows.
inline std::string normals(const flora::Image& m) {
    std::vector<std::uint8_t> px(std::size_t(m.w)*std::size_t(m.h)*3);
    for (std::size_t i=0;i<px.size()/3;++i) {
        const double x=(m.px[i*4]-128)/127., y=(m.px[i*4+1]-128)/127.;
        px[i*3]=m.px[i*4]; px[i*3+1]=m.px[i*4+1];
        px[i*3+2]=std::uint8_t(std::lround(127.5+127.5*std::sqrt(std::max(0.,1-x*x-y*y))));
    }
    return png::encode(m.w,m.h,3,px);
}
// Mean roughness where the picture is not empty.
inline float rough(const flora::Skin& s) {
    double sum=0, n=0;
    for (std::size_t i=3;i<s.relief.px.size();i+=4) if (s.colour.px[i]>127) { sum+=s.relief.px[i]/255.; ++n; }
    return float(n>0 ? sum/n : .8);
}
} // namespace detail

// What grows on the planet, trees first. Empty where the model lets no plant live.
inline std::vector<Kind> kinds(const biome::Planet& planet,const Options& o={},V soil={.18,.12,.08},V sand={.3,.24,.16},V cover={.06,.1,.03}) {
    const auto like=wildlife::input(planet,o.seed,soil,sand,cover);
    herbarium::Input in;
    in.planet=like.planet; in.seed=like.seed; in.starK=like.starK; in.airKg=like.airKg;
    in.soil=soil; in.sand=sand; in.cover=cover;
    std::vector<Kind> out;
    int number=0;
    for (auto& s:herbarium::make(in,std::clamp(o.most,1,32))) {
        ++number;
        Kind k;
        k.number=number;
        k.layer=detail::layer(s.storey);
        if (k.layer.empty()) continue;
        k.description=detail::describe(s);
        k.heightM=s.tallM; k.wideM=s.wideM;
        k.share=s.share*detail::crowd(s.storey);
        k.warmFrom=s.warmFrom; k.warmTo=s.warmTo; k.rainFrom=s.rainFrom; k.rainTo=s.rainTo; k.open=s.open;
        const auto& g=s.genome;
        k.leaf=g.leaf.present ? g.leaf.top*.75+g.leaf.under*.1+g.leaf.young*.15 : g.flesh.form!=flora::Form::none ? g.flesh.skin : g.rind.base;
        k.stem=g.rind.base;
        k.species=std::move(s);
        out.push_back(std::move(k));
    }
    static constexpr const char* order[]{"canopy","shrub","ground","shore"};
    const auto rank=[](const Kind& k) { return int(std::find(std::begin(order),std::end(order),k.layer)-std::begin(order)); };
    std::stable_sort(out.begin(),out.end(),[&](const Kind& a,const Kind& b) { return rank(a)<rank(b); });
    for (auto& k:out) {
        double sum=0;
        for (const auto& q:out) if (q.layer==k.layer) sum+=q.share;
        k.species.share=k.share/std::max(sum,1e-9);
    }
    for (auto& k:out) k.share=k.species.share;
    return out;
}

struct Body { std::string glb; int faces=0; double tall=1, wide=1; };   // wide: across the crown

// One plant as a .glb. texture: side of the picture of leaves, the bark has half of it. variant: another plant of
// the same kind. A tree takes up to some seconds: call it on a worker thread.
inline Body body(const Kind& kind,int texture=512,int variant=0) {
    if (texture<128 || texture>4096) throw std::invalid_argument("wildflora: side of the pictures 128..4096");
    if (variant<0 || variant>7) throw std::invalid_argument("wildflora: variant 0..7");
    const auto model=flora::grow(kind.species.genome,texture,variant+1);
    const auto& v=model.variants.back();
    gameglb::Asset a;
    a.name="plant";
    int slot[2]{-1,-1};
    const auto material=[&](int which) {
        if (slot[which]>=0) return slot[which];
        const auto& skin=which ? model.leaves : model.rind;
        gameglb::Material m;
        m.name=which ? "leaf" : "bark";
        m.base=int(a.pictures.size()); a.pictures.push_back(detail::picture(skin.colour,which ? 4 : 3));
        m.normal=int(a.pictures.size()); a.pictures.push_back(detail::normals(skin.relief));
        m.roughness=detail::rough(skin);
        if (which) { m.cutoff=.5f; m.doubleSided=true; }
        a.materials.push_back(std::move(m));
        return slot[which]=int(a.materials.size())-1;
    };
    static constexpr float pixels[flora::kLevels]{0,400,110};
    Body out;
    out.tall=v.height; out.wide=v.crown*2;
    for (int l=0;l<flora::kLevels;++l) {
        gameglb::Level level;
        level.maxPixels=pixels[l];
        for (int which=0;which<2;++which) {
            const auto& mesh=which ? v.level[l].leaf : v.level[l].rind;
            if (mesh.index.empty()) continue;
            gameglb::Part p;
            p.material=material(which);
            p.index=mesh.index;
            for (const auto& q:mesh.vertices) {
                const V n=creature::unit(q.n);
                for (double x:{q.p.x,q.p.y,q.p.z}) p.positions.push_back(float(x));
                for (double x:{n.x,n.y,n.z}) p.normals.push_back(float(x));
                p.uvs.push_back(float(q.u)); p.uvs.push_back(float(q.v));
                // Deep in the crown less light comes from the sky.
                const auto shade=std::uint8_t(std::lround(255*(.42+.58*std::clamp(q.open,0.,1.))));
                for (int c=0;c<3;++c) p.tints.push_back(shade);
                p.tints.push_back(255);
            }
            if (!l) out.faces+=int(p.index.size()/3);
            level.parts.push_back(std::move(p));
        }
        if (!level.parts.empty()) a.levels.push_back(std::move(level));
    }
    if (a.levels.empty()) throw std::runtime_error("wildflora: "+kind.description+" has no body");
    out.glb=gameglb::write(a);
    return out;
}

// A rough look for tools that draw triangles of one colour, as wildlife::draft.
inline wildlife::Draft draft(const Kind& kind,int variant=0) {
    const auto model=flora::grow(kind.species.genome,256,variant+1);
    const auto& level=model.variants.back().level[flora::kLevels-1];
    wildlife::Draft out;
    for (int which=0;which<2;++which) {
        const auto& mesh=which ? level.leaf : level.rind;
        const auto& image=which ? model.leaves.colour : model.rind.colour;
        const auto base=std::uint32_t(out.positions.size()/3);
        for (const auto& q:mesh.vertices) for (double x:{q.p.x,q.p.y,q.p.z}) out.positions.push_back(float(x));
        for (std::size_t i=0;i<mesh.index.size();i+=3) {
            double u=0, v=0;
            for (std::size_t k=0;k<3;++k) { u+=mesh.vertices[mesh.index[i+k]].u/3; v+=mesh.vertices[mesh.index[i+k]].v/3; }
            u-=std::floor(u); v-=std::floor(v);
            const auto* c=image.at(std::min(int(u*image.w),image.w-1),std::min(int(v*image.h),image.h-1));
            if (which && c[3]<90) continue;          // a hole between the leaves
            for (std::size_t k=0;k<3;++k) out.index.push_back(base+mesh.index[i+k]);
            out.colours.push_back({c[0],c[1],c[2]});
        }
    }
    return out;
}
} // namespace aiverse::genesis::wildflora
