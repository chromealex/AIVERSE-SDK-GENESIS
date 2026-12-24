// Trees of invented planets, grown by the engine's Terra from skeletons of our own. Part of species.h.
//
// Each has one trait that its world asks for (examples/planet/Flora.h says where which one stands):
//   terrace     flat storeys of leaves with air between them: a thick wet air gives light from all sides, so the lower ones live too; lianas
//   skyroof     a bare pillar on board roots with one flat roof high over the others: storms of a hot wet world, little hold in thin soil
//   veil        boughs that hang to the ground: rain runs off them, a small gravity lets them grow long
//   cloudtree   a giant with cushions of small leaves on heavy level limbs: half the weight of the Earth lets wood reach far out
//   redwood     a conifer giant: a fluted foot, a trunk bare to two fifths, a narrow torn crown of drooping boughs
//   woven       several stems wound round each other and grown together, a wide low dome, lianas
//   column      ribbed green columns that carry no leaves but at their tips: a dim star and a double weight, water kept in the stem
//   frondtree   a stout low trunk with a full head of fronds: the same weight, but a warm wet air
//   fern        fronds from the ground, for the shade of all of them
// The skeletons are drawn by numbers, no plant of the Earth is copied. Lengths in millimetres, as in TerraWeaveArborGrowth.h.
#pragma once
#include "engine/world/TerraWeaveArborForms.h"
#include "engine/world/TerraWeaveArborGrowthMesh.h"
#include <array>
#include <cmath>
#include <string_view>
#include <vector>

namespace aiverse::terraweave::otherworld {
using namespace arbor_growth_detail;

/// Which skeleton: kept in a number of the form that only whorled crowns read.
enum Shape : std::uint32_t { Terrace=16, Skyroof=15, Veil=14, Cloud=13, Woven=12, Column=11 };
inline std::uint32_t shapeOf(const ArborGrowthForm& f) { return f.crown==ArborCrown::Round && f.boughsPerWhorl>10 ? f.boughsPerWhorl : 0; }

inline std::array<ArborSpecies,9> species() {
    std::array<ArborSpecies,9> out; ArborGrowthForm f;
    const auto shape=[&](Shape s, int high, int wide, int trunk, int base) { f={}; f.boughsPerWhorl=s; f.heightCm=high; f.crownRadiusCm=wide; f.trunkRadiusCm=trunk; f.crownBasePermille=std::uint32_t(base); };
    shape(Terrace,3600,940,66,400); f.stepCm=36; f.masses=5; f.lights=7600; f.twigCm=40; f.twigs=2; out[0]={"terrace","terrace","terrace_bark",f,1350};
    shape(Skyroof,4600,1250,85,740); f.stepCm=48; f.limbs=7; f.lights=5200; f.twigCm=46; f.twigs=2; out[1]={"skyroof","skyroof","skyroof_bark",f,1250};
    shape(Veil,2200,800,46,120); f.stepCm=34; f.limbs=9; f.masses=150; f.twigCm=30; f.masses=60; out[2]={"veil","veil","veil_bark",f,1750};
    shape(Cloud,6200,2100,215,340); f.stepCm=60; f.limbs=13; f.lights=8800; f.twigCm=52; f.twigs=2; out[3]={"cloudtree","cloudtree","cloudtree_bark",f,1000,{1,1,1},10,2500};
    f={}; f.crown=ArborCrown::Whorled; f.heightCm=5200; f.crownRadiusCm=720; f.trunkRadiusCm=125; f.boughsPerWhorl=5; f.whorlCm=112; f.taperPermille=520; f.crownBasePermille=390; f.droopPermille=900; f.boughRisePermille=80;
    f.twigs=1; f.twigCm=40; f.twigRisePermille=0; f.leanPermille=6; f.stepCm=40; f.wanderPermille=240; out[4]={"redwood","spruce","redwood_bark",f,1900};
    shape(Woven,3800,1500,150,560); f.stepCm=44; f.limbs=6; f.lights=6400; f.twigCm=44; f.twigs=2; out[5]={"woven","woven","woven_bark",f,720,{1,1,1},7,1900};
    shape(Column,900,210,27,60); f.stepCm=12; f.limbs=9; f.twigCm=14; out[6]={"column","column","column_bark",f,700};
    f={}; f.crown=ArborCrown::Palm; f.heightCm=760; f.crownRadiusCm=390; f.trunkRadiusCm=34; f.crownBasePermille=520; f.bolePermille=560; f.limbs=44; f.stepCm=12; f.wanderPermille=60; f.droopPermille=1000; f.leanPermille=90; f.twigCm=96;
    out[7]={"frondtree","palm","palm_bark",f};
    f.heightCm=170; f.crownRadiusCm=150; f.trunkRadiusCm=6; f.crownBasePermille=60; f.bolePermille=210; f.limbs=15; f.stepCm=5; f.droopPermille=700; f.leanPermille=30; f.twigCm=46; out[8]={"fern","palm","palm_bark",f};
    return out;
}

/// The leaves; `kind` is the species asked for, because fronds are known to the engine by one name only.
inline bool leaf(std::string_view name, std::string_view kind, LeafForm& f) {
    f=LeafForm{};
    if (name=="terrace") { f.lengthCm=24; f.widthCm=9.5f; f.petioleCm=2.5f; f.widest=.46f; f.shoulder=.95f; f.veins=13; f.veinRise=.55f; f.gloss=.9f; f.curl=.45f; f.fold=.3f; f.hair=0; return true; }      // glossy, with a tip that lets the rain run off
    if (name=="skyroof") { f.lengthCm=13; f.widthCm=4.2f; f.petioleCm=0; f.widest=.58f; f.shoulder=.9f; f.veins=11; f.gloss=.6f; f.curl=.3f; f.fingers=7; return true; }
    if (name=="veil") { f.lengthCm=13; f.widthCm=1.7f; f.petioleCm=.5f; f.widest=.42f; f.shoulder=1.1f; f.veins=16; f.veinRise=1.1f; f.gloss=.5f; f.curl=.5f; return true; }
    if (name=="cloudtree") { f.lengthCm=4.6f; f.widthCm=3.9f; f.petioleCm=1.1f; f.widest=.5f; f.shoulder=.7f; f.veins=6; f.gloss=.55f; f.curl=.15f; f.hair=.3f; return true; }
    if (name=="woven") { f.lengthCm=17; f.widthCm=13; f.petioleCm=6; f.widest=.42f; f.shoulder=.8f; f.lobes=3; f.lobeDepth=.55f; f.veins=5; f.veinRise=.8f; f.gloss=.6f; f.curl=.35f; return true; }
    if (name=="column") { f.lengthCm=5.5f; f.widthCm=1.5f; f.petioleCm=.1f; f.widest=.45f; f.shoulder=.6f; f.veins=2; f.fold=.05f; f.gloss=.8f; f.curl=.1f; f.hair=0; return true; }
    if (name=="palm" && (kind=="frondtree" || kind=="fern")) { f.kind=LeafKind::Blade; f.lengthCm=43; f.widthCm=4.8f; f.petioleCm=0; f.widest=.26f; f.shoulder=.75f; f.veins=11; f.fold=.3f; f.curl=.35f; f.hair=.2f; f.gloss=.5f; return true; }
    return false;
}

struct Maker : Grower {
    const ArborGrowthForm& f; std::int64_t H, R, step; std::vector<std::int32_t> ropes;      // nodes of lianas: thick enough to be drawn from afar
    static P round(std::int64_t turn, std::int64_t rise=0) { return {icos(turn),rise*kOne/1000,isin(turn)}; }
    P spot(std::int32_t i) const { return at(i); }
    /// A stem that a point of its own leads: path(share of its length 0..1000).
    template<class F> std::int32_t along(std::int32_t from, int pieces, F&& path) { for (int i=1;i<=pieces;++i) from=add(path(std::int64_t(i)*1000/pieces),from); return from; }
    /// Lights in a flat round cushion: thick in the middle, most near its upper skin.
    void cushion(std::vector<P>& to, P c, std::int64_t r, std::int64_t high, int count, int hollow=0) {
        for (int i=0;i<count;++i) {
            const auto turn=rng.range(0,65535), away=isqrt(rng.range(std::int64_t(hollow)*hollow,1000000)), room=isqrt(1000000-away*away*9/10), up=1000-rng.range(0,1000)*rng.range(0,1000)/1000*13/10;
            to.push_back(c+P{icos(turn)*away/1000*r/kOne,up*room/1000*high/1000,isin(turn)*away/1000*r/kOne});
        }
    }
    /// Shoots that hang from a node with a small leafy twig at every other step.
    void hang(std::int32_t from, std::int64_t length, std::int64_t bit, std::int64_t twig, P drift, int every=1, bool rope=false) {
        std::int32_t n=from; P p=at(from), d=drift; const auto low=std::max<std::int64_t>(H*3/100,1);
        for (std::int64_t gone=0, k=0;gone<length;gone+=bit,++k) {
            d=unit(d+P{rng.range(-300,300),-kOne*28/100,rng.range(-300,300)}); p=p+scaled(d,bit,kOne); if (p.y<low) break;
            n=add(p,n); if (rope) ropes.push_back(n);
            if (k%every==0) { const auto turn=rng.range(0,65535); add(p+scaled(unit(round(turn)+P{0,-kOne*6/10,0}),twig*rng.range(70,120)/100,kOne),n); }
        }
    }
    void twigs() {      // as the engine has them
        const std::size_t grown=out.nodes.size(); std::vector<int> depth(grown,0);
        for (std::size_t i=grown;i-->1;) if (const auto q=out.nodes[i].parent;q>=0) depth[std::size_t(q)]=std::max(depth[std::size_t(q)],depth[i]+1);
        const std::int64_t length=std::int64_t(f.twigCm)*10, bit=std::max<std::int64_t>(20,length/3);
        for (std::size_t i=2;i<grown;++i) {
            if (depth[i]>5 || out.nodes[i].parent<0) continue;
            const P d=unit(at(std::int32_t(i))-at(out.nodes[i].parent)), side=unit({-d.z,0,d.x}), over=unit({side.y*d.z-side.z*d.y,side.z*d.x-side.x*d.z,side.x*d.y-side.y*d.x});
            for (std::uint32_t k=0;k<f.twigs;++k) { const auto a=std::int64_t(i)*kGolden+std::int64_t(k)*65536/f.twigs+rng.range(-5000,5000);
                line(at(std::int32_t(i)),std::int32_t(i),scaled(side,icos(a),kOne)+scaled(over,isin(a),kOne)+scaled(d,80,100)+P{0,kOne*15/100,0},length*rng.range(65,120)/100,bit,f.wanderPermille/2,{}); }
        }
    }
    /// Lianas: from the wood between two heights, some to the ground.
    void lianas(int count, std::int64_t low, std::int64_t high, std::int64_t off) {
        std::vector<std::int32_t> seats; for (std::size_t i=2;i<out.nodes.size();++i) { const P p=at(std::int32_t(i)); if (p.y>low && p.y<high && isqrt(p.x*p.x+p.z*p.z)>off && out.nodes[i].children) seats.push_back(std::int32_t(i)); }
        for (int i=0;i<count && !seats.empty();++i) { const auto s=seats[std::size_t(rng.next()%seats.size())]; hang(s,at(s).y*rng.range(35,105)/100,420,220,P{0,-kOne,0},2,true); }
    }
    void colonise(std::vector<P> lights) { colonize(std::move(lights),step,std::max<std::int64_t>(R*12/10,step*10),step*14/10,f.droopPermille,f.wanderPermille); }

    void terrace() {
        const std::int32_t foot=add({0,-step*3/4,0},-1); std::vector<std::int32_t> trunk{add({},foot)}; const auto bend=rng.range(0,65535);
        while (at(trunk.back()).y<H*95/100) { const auto y=at(trunk.back()).y; trunk.push_back(add({icos(bend+y*30000/H)*R*4/100/kOne,y+step,isin(bend+y*30000/H)*R*4/100/kOne},trunk.back())); }
        std::vector<P> lights; const int storeys=int(f.masses), each=int(f.lights)/storeys; auto turn=rng.range(0,65535);
        for (int s=0;s<storeys;++s) {
            const std::int64_t y=H*f.crownBasePermille/1000+(H*96/100-H*f.crownBasePermille/1000)*s/(storeys-1)+(s && s<storeys-1 ? rng.range(-H*3/100,H*3/100) : 0), wide=R*(1000-520*s*s/((storeys-1)*(storeys-1)))/1000*rng.range(84,112)/100;
            const auto from=trunk[std::min(trunk.size()-1,std::size_t(std::max<std::int64_t>(1,(y-H*2/100)/step)))];
            const int limbs=s==storeys-1 ? 3 : 5; const P c=at(from);
            for (int k=0;k<limbs;++k) { turn+=65536/limbs+rng.range(-4000,4000); line(c,from,round(turn,330),wide*62/100,step,60,{0,-kOne*5/100,0}); }
            turn+=9000; const P off=round(turn); for (int k=0;k<4;++k) {      // four leaves of one storey, none as high as the next
                const P way=round(turn+k*16384+rng.range(-5000,5000)); const auto away=wide*rng.range(34,52)/100; cushion(lights,{c.x+(way.x*away+off.x*wide*12/100)/kOne,y+rng.range(-H*18/1000,H*18/1000),c.z+(way.z*away+off.z*wide*12/100)/kOne},wide*rng.range(44,62)/100,H*34/1000,each/4);
            }
        }
        colonise(std::move(lights)); twigs(); lianas(26,H*36/100,H*75/100,R*30/100);
    }
    void skyroof() {
        const std::int32_t foot=add({0,-step*3/4,0},-1); std::int32_t top=line({},add({},foot),{rng.range(-120,120),kOne,rng.range(-120,120)},H*68/100,step,26,{0,kOne*5/100,0});
        std::vector<P> lights; const P c=at(top); auto turn=rng.range(0,65535);
        for (std::uint32_t k=0;k<f.limbs;++k) { turn+=65536/f.limbs+rng.range(-3500,3500); const auto from=k%3 ? top : out.nodes[std::size_t(out.nodes[std::size_t(top)].parent)].parent; line(at(from),from,round(turn,900),R*rng.range(62,80)/100,step,70,{0,-kOne*9/100,0}); }
        for (int k=0;k<13;++k) { const auto a=std::int64_t(k)*kGolden+rng.range(-3000,3000), away=R*isqrt(std::int64_t(2*k+1)*1000000/26)/1000*82/100; cushion(lights,{c.x+icos(a)*away/kOne,H*93/100-away*away/R*9/100+rng.range(-H/60,H/60),c.z+isin(a)*away/kOne},R*rng.range(24,34)/100,H*36/1000,int(f.lights)/13); }
        colonise(std::move(lights)); twigs(); lianas(18,H*60/100,H*90/100,R*25/100);
    }
    void veil() {
        const std::int32_t foot=add({0,-step*3/4,0},-1); const std::int32_t top=line({},add({},foot),{rng.range(-300,300),kOne,rng.range(-300,300)},H*40/100,step,60);
        auto turn=rng.range(0,65535); std::vector<std::int32_t> tips;
        for (std::uint32_t k=0;k<f.limbs;++k) {      // arches: up and out, then over
            turn+=kGolden; const std::int64_t rise=k<3 ? 2400 : 1250; const auto l=line(at(top),top,round(turn,rise),H*rng.range(40,52)/100,step,60,{0,-kOne*4/100,0});
            for (int j=0;j<4;++j) { std::int32_t from=l; for (int q=0;q<j*4 && out.nodes[std::size_t(from)].parent>top;++q) from=out.nodes[std::size_t(from)].parent;
                const auto side=turn+rng.range(-11000,11000); auto n=from; P d=round(side,500); for (int q=0;q<9;++q) { d=unit(d+P{0,-kOne*13/100,0}); n=add(at(n)+scaled(d,step,kOne),n); if (q>0) tips.push_back(n); add(at(n)+scaled(unit(round(rng.range(0,65535),500)),320,kOne),n); } } }
        for (const auto t:tips) for (int k=0;k<(rng.range(0,2) ? 2 : 1);++k) hang(t,at(t).y*rng.range(35,95)/100,300,150,round(rng.range(0,65535),-300));
    }
    void cloud() {
        const std::int32_t foot=add({0,-step*3/4,0},-1); std::vector<std::int32_t> trunk{add({},foot)}; const auto bend=rng.range(0,65535);
        while (at(trunk.back()).y<H*84/100) { const auto y=at(trunk.back()).y, sway=isin(y*52000/H)*R*9/100/kOne; trunk.push_back(add({icos(bend)*sway/kOne,y+step,isin(bend)*sway/kOne},trunk.back())); }
        std::vector<P> lights; auto turn=rng.range(0,65535); const int each=int(f.lights)/int(f.limbs+2);
        for (std::uint32_t k=0;k<f.limbs;++k) {
            turn+=kGolden+rng.range(-2500,2500); const std::int64_t share=std::int64_t(k)*1000/(f.limbs-1), y=H*f.crownBasePermille/1000+H*46/100*share/1000, reach=R*(1000-480*share/1000)/1000*rng.range(70,102)/100;
            const auto from=trunk[std::min(trunk.size()-1,std::size_t(y/step))], end=line(at(from),from,round(turn,240),reach*82/100,step,90,{0,kOne*5/100,0}); const P c=at(end);
            cushion(lights,{c.x,c.y+H*18/1000,c.z},R*rng.range(32,44)/100,H*58/1000,each);
            if (k%2==0) { std::int32_t half=end; for (int q=0;q<int(reach/step*4/10);++q) half=out.nodes[std::size_t(half)].parent; const auto two=line(at(half),half,round(turn+(k%4 ? 9000 : -9000),420),reach*34/100,step,90,{0,kOne*5/100,0}); cushion(lights,at(two)+P{0,H*16/1000,0},R*27/100,H*46/1000,each*6/10); }
        }
        cushion(lights,at(trunk.back())+P{0,H*6/100,0},R*46/100,H*75/1000,each*2); colonise(std::move(lights)); twigs();
    }
    void woven() {
        const std::int32_t foot=add({0,-step*3/4,0},-1); const std::int32_t root=add({},foot); const std::int64_t bole=H*52/100; std::vector<std::int32_t> tops; const auto turn0=rng.range(0,65535);
        for (int k=0;k<7;++k) {      // four stems turn one way, three the other
            const std::int64_t way=k<4 ? 1 : -1, start=turn0+(k<4 ? k*16384 : k*21845+6000)+rng.range(-2500,2500), turns=rng.range(44000,60000)*way, wide=R*rng.range(150,205)/1000;
            tops.push_back(along(root,int(bole/step),[&](std::int64_t t) { const std::int64_t u=t-480, r=wide*(300+u*u*(t<480 ? 3400 : 2300)/1000000*1)/1000; const auto a=start+turns*t/1000; return P{icos(a)*r/kOne,bole*t/1000,isin(a)*r/kOne}; }));
        }
        std::vector<P> lights;
        for (std::size_t k=0;k<tops.size();++k) { const P p=at(tops[k]); const P out_=unit({p.x,0,p.z}); const auto end=line(p,tops[k],out_+P{0,kOne*85/100,0},R*rng.range(50,66)/100,step,60,{0,-kOne*4/100,0}); (void)end; }
        for (int k=0;k<17;++k) { const auto a=std::int64_t(k)*kGolden+rng.range(-3000,3000), away=R*isqrt(std::int64_t(2*k+1)*1000000/34)/1000*84/100; cushion(lights,{icos(a)*away/kOne,H*93/100-away*away/R*H/R*19/100+rng.range(-H/70,H/70),isin(a)*away/kOne},R*rng.range(20,31)/100,H*5/100,int(f.lights)/17); }
        colonise(std::move(lights)); twigs(); lianas(34,H*45/100,H*86/100,R*28/100);
    }
    void column() {
        const std::int32_t foot=add({0,-step*3/4,0},-1); std::vector<std::int32_t> tips;
        const auto rise=[&](std::int32_t from, std::int64_t turn, std::int64_t outward, std::int64_t to) {      // out, a round knee, then straight up
            auto n=from; P d=round(turn,150); for (std::int64_t gone=0;gone<outward;gone+=step) { d=unit(d+P{0,kOne*std::min<std::int64_t>(900,gone*1100/outward)/2600,0}); n=add(at(n)+scaled(d,step,kOne),n); }
            while (at(n).y<to) { d=unit(d+P{0,kOne*45/100,0}+rng.jitter(25)); n=add(at(n)+scaled(d,step,kOne),n); } tips.push_back(n); return n; };
        std::vector<std::int32_t> trunk{add({},foot)}; const P lean{rng.range(-110,110),kOne,rng.range(-110,110)}; while (at(trunk.back()).y<H*97/100) trunk.push_back(line(at(trunk.back()),trunk.back(),lean,step,step,18)); tips.push_back(trunk.back());
        auto turn=rng.range(0,65535);
        for (std::uint32_t k=0;k<f.limbs;++k) {
            turn+=kGolden+rng.range(-3000,3000); const std::int64_t y=H*(17+std::int64_t(k)*48/f.limbs+rng.range(0,4))/100; const auto from=trunk[std::min(trunk.size()-1,std::size_t(y/step))]; const auto high=y+(H-y)*rng.range(48,96)/100, wide=R*rng.range(48,82)/100;
            const auto n=rise(from,turn,wide,high);
            if (k%3==0) { auto h=n; while (at(h).y>y+(high-y)*45/100) h=out.nodes[std::size_t(h)].parent; rise(h,turn+rng.range(-9000,9000),R*24/100,high*rng.range(82,97)/100); }
        }
        for (const auto t:tips) for (int k=0;k<16;++k) line(at(t),t,round(rng.range(0,65535)+k*kGolden,k<7 ? 900 : 2400),std::int64_t(f.twigCm)*10,std::int64_t(f.twigCm)*5,30);
        const std::size_t grown=out.nodes.size(); for (std::size_t i=8;i<grown;++i) if (out.nodes[i].children && rng.range(0,2)==0) { const auto a=rng.range(0,65535); const P d=round(a,250); add(at(std::int32_t(i))+scaled(d,f.trunkRadiusCm*7,kOne),std::int32_t(i)); }      // tufts on the ribs
    }
};

/// Thickness by the shoots a branch feeds, and the branches: as growArbor() ends.
inline void finish(ArborGrowth& out) {
    auto& nodes=out.nodes;
    for (std::size_t i=nodes.size();i-->0;) { nodes[i].load=std::max<std::int64_t>(nodes[i].load,1); if (nodes[i].parent>=0) nodes[std::size_t(nodes[i].parent)].load+=nodes[i].load; }
    const std::int64_t trunk=std::int64_t(out.form.trunkRadiusCm)*10000, total=std::max<std::int64_t>(1,nodes[0].load);
    for (auto& n:nodes) n.radiusUm=std::int32_t(std::max<std::int64_t>(900,trunk*isqrt(n.load*1000000/total)/1000));
    std::vector<std::vector<std::int32_t>> kids(nodes.size()); for (std::size_t i=1;i<nodes.size();++i) kids[std::size_t(nodes[i].parent)].push_back(std::int32_t(i));
    struct Start { std::int32_t node, root, chain; }; std::vector<Start> starts{{0,-1,-1}};
    for (std::size_t s=0;s<starts.size();++s) {
        const Start start=starts[s]; std::vector<std::int32_t> chain; if (start.root>=0) chain.push_back(start.root); const auto id=std::int32_t(out.chains.size());
        for (std::int32_t i=start.node;;) {
            chain.push_back(i); nodes[std::size_t(i)].chain=id; const auto& k=kids[std::size_t(i)]; if (k.empty()) break;
            const auto main=*std::max_element(k.begin(),k.end(),[&](std::int32_t a, std::int32_t b) { const auto& x=nodes[std::size_t(a)]; const auto& y=nodes[std::size_t(b)]; return x.load!=y.load ? x.load<y.load : a>b; });
            for (const auto q:k) if (q!=main) starts.push_back({q,i,id});
            i=main;
        }
        out.chains.push_back(std::move(chain)); out.chainParent.push_back(start.chain);
    }
}

inline ArborGrowth grow(const ArborGrowthForm& form, std::uint64_t seed) {
    validateArborGrowth(form); ArborGrowth out; out.form=form; out.seed=seed; const auto shape=shapeOf(form);
    Maker m{{out,{detail::mix64(seed^0x6f74686572776f72ull)}},form,std::int64_t(form.heightCm)*10,std::int64_t(form.crownRadiusCm)*10,std::int64_t(form.stepCm)*10,{}};
    if (shape==Terrace) m.terrace(); else if (shape==Skyroof) m.skyroof(); else if (shape==Veil) m.veil(); else if (shape==Cloud) m.cloud(); else if (shape==Woven) m.woven(); else m.column();
    finish(out); for (const auto i:m.ropes) out.nodes[std::size_t(i)].radiusUm=std::max(out.nodes[std::size_t(i)].radiusUm,38000);
    const float fat=float(form.trunkRadiusCm)*10000;
    if (shape==Column) for (auto& n:out.nodes) {      // columns keep their width to a round tip
        const float y=float(n.y)/float(m.H); if (!n.children || n.load<3) { n.radiusUm=1500; continue; }
        n.radiusUm=std::int32_t(fat*(n.chain ? .60f : .95f-.30f*std::clamp(y,0.f,1.f)));
    }
    if (shape==Column) for (std::size_t i=out.nodes.size();i-->1;) if (out.nodes[i].children>7) { std::size_t q=i; for (const float k:{.42f,.78f,.93f}) { out.nodes[q].radiusUm=std::int32_t(float(out.nodes[q].radiusUm)*k); q=std::size_t(out.nodes[q].parent); } }
    // A giant's trunk tapers slowly: it carries its own weight, not only the shoots.
    if (shape==Cloud || shape==Skyroof || shape==Terrace) for (auto& n:out.nodes) if (n.chain==0) { const float y=float(n.y)/float(m.H), most=shape==Cloud ? 1.f-.62f*y : 1.f-.45f*y; if (n.load>40) n.radiusUm=std::max(n.radiusUm,std::int32_t(fat*most*std::min(1.f,float(n.load)/900.f))); }
    if (shape==Woven) for (auto& n:out.nodes) if (float(n.y)<float(m.H)*.52f && n.load>200) n.radiusUm=std::int32_t(fat*(.34f+.10f*float(detail::mix64(seed+std::uint64_t(n.chain))%100)*.01f));
    return out;
}

/// Board roots: thin walls that run out from the foot of the trunk. Part of the wood's mesh.
inline void boards(ArborMesh& out, const ArborGrowth& g, int count, float high, float reach, std::uint32_t stride) {
    using namespace grown_detail; const float r=float(g.form.trunkRadiusCm), phase=6.2831853f*grown_detail::unit(g.seed,41); const int steps=stride>4 ? 3 : stride>2 ? 6 : 12;
    for (int k=0;k<count;++k) {
        const float a=phase+6.2831853f*(float(k)+.5f*grown_detail::unit(g.seed,50+std::uint32_t(k)))/float(count), H=high*(.65f+.5f*grown_detail::unit(g.seed,60+std::uint32_t(k))), L=reach*(.7f+.5f*grown_detail::unit(g.seed,70+std::uint32_t(k))), bend=(grown_detail::unit(g.seed,80+std::uint32_t(k))-.5f)*.7f;
        for (const float hand:{-1.f,1.f}) {
            const std::uint32_t base=std::uint32_t(out.vertices.size());
            for (int i=0;i<=steps;++i) {      // from under the ground at its far end up to the trunk
                const float t=float(i)/float(steps), far=r*.45f+L*(1-t)*(1-t)*.55f+L*(1-t)*.45f, turn=a+bend*(1-t)*(1-t), top=H*t*t*(.35f+.65f*t);
                const V3 way{std::cos(turn),0,std::sin(turn)}, side{-way.z*hand,0,way.x*hand}; const float thick=r*(.035f+.10f*t);
                for (int j=0;j<=3;++j) {
                    const float y=-r*.35f+(top+r*.35f)*float(j)/3, wide=thick*(j==3 ? .25f : 1+.9f*(1-float(j)/3)); const V3 p=way*far+side*wide; ArborVertex v; v.x=p.x; v.y=y; v.z=p.z;
                    const V3 n=normalize(side+V3{0,j==3 ? 1.2f : .12f,0}); v.nx=n.x; v.ny=n.y; v.nz=n.z; v.u=far/120; v.v=y/120; v.material=0; v.owner=0; v.color=rgba(.42f+.35f*float(j)/3,0); out.vertices.push_back(v);
                }
            }
            for (int i=0;i<steps;++i) for (int j=0;j<3;++j) { const std::uint32_t q=base+std::uint32_t(i*4+j); arbor_detail::addTriangle(out,q,q+1,q+4); arbor_detail::addTriangle(out,q+1,q+5,q+4); }
        }
    }
}
inline ArborMesh mesh(const ArborGrowth& g, const std::vector<std::int32_t>& owner, const std::vector<ArborSprigPlace>& sprigs, GrownTierSettings s, bool nuts) {
    const auto shape=shapeOf(g.form);
    if (!nuts && g.form.crown==ArborCrown::Palm) {      // no nuts on a fern
        ArborMesh out; s.thinnestCm=std::min(s.thinnestCm,float(g.form.trunkRadiusCm)*s.thinnestShare); appendGrownWood(out,g,owner,s); appendSprigCards(out,sprigs,s,sprigCardColumns(s,g.form.crown)); s.sprigCm=0; appendFrondStalks(out,g,owner,s); return out;
    }
    ArborMesh out=buildGrownMesh(g,owner,sprigs,s); const float H=float(g.form.heightCm);
    ArborMesh foot; if (shape==Skyroof) boards(foot,g,7,H*.135f,H*.10f,s.stride); else if (shape==Terrace) boards(foot,g,5,H*.075f,H*.065f,s.stride); else return out;
    const auto n=std::uint32_t(foot.vertices.size()); for (auto& i:out.indices) i+=n; for (auto& v:out.vertices) foot.vertices.push_back(v); for (auto i:out.indices) foot.indices.push_back(i); return foot;      // the wood stands before the leaves
}
} // namespace aiverse::terraweave::otherworld
