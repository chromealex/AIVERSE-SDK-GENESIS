// The wood the meshes of the site leave out: limbs thinner than 5 cm and the shoots that carry the sprays of leaves, from the
// trunk to every single card of the finest level. Without them the sprays hang in the air beside their boughs. Forest.h draws them.
//
//   clang++ -std=c++20 -O2 -I$AIVERSE_ROOT tools/plants/wood.cpp -o wood && ./wood OUT VARIANTS SPECIES...
//   python3 tools/plants/pack.py --near OUT examples/atlas/plants       # OUT has KIND.near of near.cpp too: both go behind the meshes
//
// The trees must be those of KIND.bin: oak and shrub come from AIVERSE cf0fc7d1f (-DOLD), the others from 5.1.0 since d8f2725f.
//
// KIND.wood, little endian: "WOOD", uint32 variants; a variant: uint32 limbs, uint32 shoots, uint32 points; for every strand
// uint8 its points; then the points as 7 planes of bytes, each a running difference: int16x3 of 5 mm, uint8 radius of 0.1 mm.
#include "engine/world/TerraWeaveArborForms.h"
#include "engine/world/TerraWeaveArborGrowthMesh.h"
#ifdef OLD
#include "engine/world/TerraWeaveLeafSprig.h"
#else
#include "engine/world/TerraWeaveCardSprig.h"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <string>
using namespace aiverse::terraweave; using namespace aiverse::terraweave::grown_detail;

#ifdef OLD
static LeafSprig cardSprig(const ArborSpecies& s, std::uint64_t seed) { return makeSprig(s.leaf,seed); }
static float cardSprigCm(const ArborSpecies& s, std::uint64_t first) { float cm=0; for (int k=0;k<4;++k) cm=std::max(cm,makeSprig(s.leaf,first+std::uint64_t(k)).sizeCm); return cm; }
static GrownTierSettings speciesTier(const ArborSpecies&, TreeLOD level, float cm) { return grownTier(level,cm); }
#endif

struct Point { V3 p; float r=0; };
using Line=std::vector<Point>;
/// The nearest place on a line, no farther than `most` along it (segments and shares of them).
static std::pair<float,float> nearestOn(const Line& l, V3 p, float most) {
    float best=1e9f, at=0;
    for (std::size_t i=0;i+1<l.size() && float(i)<most;++i) {
        const V3 e=l[i+1].p-l[i].p; const float t=std::clamp(dot(p-l[i].p,e)/std::max(dot(e,e),1e-6f),0.f,std::min(1.f,most-float(i))), d=length(l[i].p+e*t-p);
        if (d<best) { best=d; at=float(i)+t; }
    }
    return {at,best};
}
static Point on(const Line& l, float at) {
    const std::size_t i=std::min(std::size_t(at),l.size()-1), j=std::min(i+1,l.size()-1); const float t=at-float(i); return {l[i].p+(l[j].p-l[i].p)*t,l[i].r+(l[j].r-l[i].r)*t};
}
/// Points a straight line may do without.
static void thin(const Line& l, std::size_t a, std::size_t b, float room, std::vector<char>& keep) {
    float worst=room; std::size_t at=0; const V3 e=l[b].p-l[a].p;
    for (std::size_t i=a+1;i<b;++i) { const float t=std::clamp(dot(l[i].p-l[a].p,e)/std::max(dot(e,e),1e-6f),0.f,1.f), d=length(l[i].p-l[a].p-e*t); if (d>worst) { worst=d; at=i; } }
    if (at) { keep[at]=1; thin(l,a,at,room,keep); thin(l,at,b,room,keep); }
}

int main(int argc, char** argv) {
    if (argc<4) { std::fprintf(stderr,"wood OUT VARIANTS SPECIES...\n"); return 2; }
    for (int n=3;n<argc;++n) {
        const ArborSpecies* found=findArborSpecies(argv[n]); if (!found) { std::fprintf(stderr,"no species %s\n",argv[n]); return 2; }
        const ArborSpecies& s=*found; const float card=cardSprigCm(s,98); const std::uint32_t variants=std::uint32_t(std::atoi(argv[2]));
        std::string out="WOOD"; const auto word=[&](std::uint32_t v) { out.append(reinterpret_cast<const char*>(&v),4); }; word(variants);
        float foot[4]; for (std::uint64_t k=0;k<4;++k) { foot[k]=0; for (const auto& t:cardSprig(s,98+k).stems) if (!t.path.empty() && t.path[0].y<1) foot[k]=std::max(foot[k],t.r0); foot[k]=std::max(foot[k],.12f); }
        for (std::uint32_t v=0;v<variants;++v) {
            // As the engine's tools/terrain/plants.cpp grows them.
            ArborGrowthForm form=s.form; const std::uint64_t h=detail::mix64(1000003ull+std::uint64_t(v)*7919+s.name.size()*104729);
            form.heightCm=std::int32_t(form.heightCm*std::int64_t(88+h%25)/100); form.crownRadiusCm=std::int32_t(form.crownRadiusCm*std::int64_t(86+(h>>16)%29)/100);
            const auto g=growArbor(form,h); auto tier=speciesTier(s,TreeLOD::High,card); const float thick=std::min(tier.thinnestCm,float(form.trunkRadiusCm)*.2f), middle=std::min(.7f,thick*.3f);
            const auto all=growthSprigs(g,{}); const auto cards=thinSprigs(all,tier.sprigs,tier.grow,tier.sprigCm,form.crown==ArborCrown::Whorled ? float(form.heightCm) : 0.f,float(form.crownRadiusCm));
            // Every chain of buds as a line. `drawn`: the points of it that the mesh has.
            std::vector<Line> line(g.chains.size()); std::vector<std::size_t> drawn(g.chains.size()); std::vector<std::vector<float>> place(g.chains.size());
            for (std::size_t c=0;c<g.chains.size();++c) {
                const auto& chain=g.chains[c]; Line l; for (const auto i:chain) l.push_back({at(g,i),radius(g,i)});
                std::size_t k=0; if (l[std::min<std::size_t>(1,l.size()-1)].r>=thick) { k=std::min<std::size_t>(2,l.size()); while (k<l.size() && l[k].r>=thick) ++k; }
                if (k<2) k=0;
                const auto smooth=[&](std::size_t a, std::size_t b) { for (int pass=0;pass<2;++pass) for (std::size_t i=a+1;i+1<b;++i) l[i].p=l[i].p*.5f+(l[i-1].p+l[i+1].p)*.25f; };
                if (k) smooth(0,k); smooth(k ? k-1 : 0,l.size());
                if (c) {      // it starts on its parent as that one is drawn
                    const auto& mother=line[std::size_t(g.chainParent[c])]; if (!k) { l[0].p=on(mother,nearestOn(mother,l[0].p,1e9f).first).p; l[0].r=std::min(l[0].r,l[std::min<std::size_t>(1,l.size()-1)].r*1.25f); }
                }
                std::vector<char> keep(l.size(),0); keep.front()=keep.back()=1;
                if (k) for (std::size_t i=0;i<k;++i) keep[i]=i%tier.stride==0 || i+1==k;
                thin(l,k ? k-1 : 0,l.size()-1,1.4f,keep);
                Line few; for (std::size_t i=0;i<l.size();++i) if (keep[i]) { few.push_back(l[i]); if (i+1==k) drawn[c]=few.size(); }
                place[c].resize(l.size()); for (std::size_t i=0;i<l.size();++i) place[c][i]=nearestOn(few,l[i].p,1e9f).first;
                line[c]=std::move(few);
            }
            // A shoot from the wood to the foot of every card. Cards enlarged for the mesh reach back past their bud.
            std::vector<float> need(g.chains.size(),0); std::vector<char> used(g.chains.size(),0); std::vector<Line> shoots, limbs; float longest=0, sum=0;
            std::map<std::array<int,3>,std::vector<std::size_t>> buds; const auto cell=[](V3 p) { return std::array<int,3>{int(std::floor(p.x/8)),int(std::floor(p.y/8)),int(std::floor(p.z/8))}; };
            for (std::size_t i=1;i<g.nodes.size();++i) buds[cell(at(g,std::int32_t(i)))].push_back(i);
            for (const auto& q:cards) {
                const float size=tier.sprigCm*q.scale; const V3 foot0=q.at-q.along*(size*.02f);
                // Its bud: the foot before the card grew.
                V3 bud=q.at; { const float own=q.scale; float least=1e9f; for (const float room:{90.f,360.f}) if (least>9e8f) for (const auto& a:all) if (a.variant==q.variant && a.open>=0) { const V3 e=a.at-q.at; if (std::fabs(e.x)>room || std::fabs(e.y)>room || std::fabs(e.z)>room || dot(a.along,q.along)<.99999f) continue; const float d=length(q.at+q.along*(tier.sprigCm*(own-a.scale))-a.at); if (d<least) { least=d; bud=a.at; } } }
                std::size_t node=0; float least=1e9f; const auto c0=cell(bud); for (int x=-1;x<2;++x) for (int y=-1;y<2;++y) for (int z=-1;z<2;++z) if (const auto b=buds.find({c0[0]+x,c0[1]+y,c0[2]+z}); b!=buds.end()) for (const auto i:b->second) if (const float d=length(at(g,std::int32_t(i))-bud); d<least) { least=d; node=i; }
                if (!node) for (std::size_t i=1;i<g.nodes.size();++i) if (const float d=length(at(g,std::int32_t(i))-bud); d<least) { least=d; node=i; }      // long steps of a giant
                if (!node) continue;
                std::size_t c=std::size_t(g.nodes[node].chain), bestC=c; const auto& chain=g.chains[c]; float upTo=place[c][std::size_t(std::find(chain.begin(),chain.end(),std::int32_t(node))-chain.begin())], best=1e9f, bestAt=0, arc=0;
                for (;;) {
                    const Line& l=line[c]; const V3 from=on(l,upTo).p;
                    for (float t=upTo;t>=0;t-=.125f) { const V3 e=foot0-on(l,t).p; const float d=length(e), cost=d+.12f*(arc+length(on(l,t).p-from))+std::max(0.f,-dot(e,q.along)); if (cost<best) { best=cost; bestC=c; bestAt=t; } }
                    arc+=length(l[0].p-from); if (!c || arc>size*1.5f+60) break;
                    const std::size_t up=std::size_t(g.chainParent[c]); upTo=nearestOn(line[up],l[0].p,1e9f).first; c=up;
                }
                used[bestC]=1; need[bestC]=std::max(need[bestC],bestAt); const Point a=on(line[bestC],bestAt); const V3 b=q.at+q.along*(size*.03f); const float far=length(b-a.p);
                longest=std::max(longest,far); sum+=far;
                const float end=std::max(std::min(foot[q.variant&3]*size/card,a.r*1.1f),.12f), start=std::max(std::min(a.r*.9f,end*1.5f),end);
                Line l{{a.p,start}}; const V3 lead=b-q.along*(far*.45f); const int pieces=far>16 ? 3 : far>9 ? 2 : 1;
                for (int i=1;i<=pieces;++i) { const float t=float(i)/float(pieces); l.push_back({a.p*((1-t)*(1-t))+lead*(2*t*(1-t))+b*(t*t),start+(end-start)*t}); }
                shoots.push_back(std::move(l));
            }
            for (std::size_t c=g.chains.size();c-->1;) if (used[c] || drawn[c]) { const auto up=std::size_t(g.chainParent[c]); used[up]=1; need[up]=std::max(need[up],nearestOn(line[up],line[c][0].p,1e9f).first); }
            for (std::size_t c=0;c<g.chains.size();++c) {
                const Line& l=line[c]; const float from=drawn[c] ? float(drawn[c]-1) : 0; if (need[c]<=from) continue;
                Line own; for (std::size_t i=std::size_t(from);float(i)<need[c] && i<l.size();++i) own.push_back(l[i]);
                own.push_back(on(l,need[c])); std::size_t cut=0; while (cut<own.size() && own[cut].r>=middle) ++cut;
                if (cut>1) limbs.push_back({own.begin(),own.begin()+std::ptrdiff_t(cut)});
                if (cut<own.size()) { Line rest(own.begin()+std::ptrdiff_t(cut ? cut-1 : 0),own.end()); if (rest.size()>1) shoots.push_back(std::move(rest)); }
            }
            std::string counts, bytes; std::vector<std::array<std::int16_t,4>> points;
            for (auto* group:{&limbs,&shoots}) {      // neighbours together: smaller, and Forest.h finds the near ones in lumps
                const auto key=[](const Line& l) { std::uint64_t k=0; const std::uint32_t q[3]={std::uint32_t(l[0].p.x+8192),std::uint32_t(l[0].p.y+512),std::uint32_t(l[0].p.z+8192)}; for (int b=14;b>=0;--b) for (const auto w:q) k=k<<1|((w>>b)&1); return k; };
                std::stable_sort(group->begin(),group->end(),[&](const Line& a, const Line& b) { return key(a)<key(b); });
                for (const auto& l:*group) { counts.push_back(char(std::min<std::size_t>(l.size(),255))); for (std::size_t i=0;i<std::min<std::size_t>(l.size(),255);++i) { const auto w=[](float v) { return std::int16_t(std::lround(v*2)); }; points.push_back({w(l[i].p.x),w(l[i].p.y),w(l[i].p.z),std::int16_t(std::clamp(std::lround(l[i].r*100),1l,255l))}); } }
            }
            word(std::uint32_t(limbs.size())); word(std::uint32_t(shoots.size())); word(std::uint32_t(points.size())); out+=counts;
            for (int k=0;k<7;++k) { std::uint8_t last=0; for (const auto& p:points) { const auto b=std::uint8_t(std::uint16_t(p[std::size_t(k/2)])>>(k%2*8)); out.push_back(char(std::uint8_t(b-last))); last=b; } }
            std::size_t inLimbs=0; for (const auto& l:limbs) inLimbs+=l.size();
            std::printf("%s %u: %zu cards, %zu limbs of %zu points, %zu shoots of %zu; from wood to card %.0f cm, at most %.0f\n",argv[n],v,cards.size(),limbs.size(),inLimbs,shoots.size(),points.size()-inLimbs,sum/float(cards.size()),longest);
        }
        std::ofstream(std::string(argv[1])+"/"+argv[n]+".wood",std::ios::binary)<<out;
    }
}
