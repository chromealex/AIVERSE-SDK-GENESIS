#pragma once
// What carries the large bridges of the cities: the generator of the engine (ARCHON, sixteen schemes, five materials), bent to a bridge of
// Great.h. It works for 12 to 320 m, so a longer hanging bridge is made at a scale and a long row of spans in pieces of eight; it stands its
// piers at equal distances, so its length is stretched between them until they are where the map has them. The road, the parapets and the
// lamps of the generator are left out: the cities have their own.
#include "../planet/Great.h"
#include "engine/roads/RoadBridgeAdapter.h"
namespace genesis::world {
class Archon {
public:
    static town::Bearers build(const town::Great& g, const std::vector<double>& ends, double bed, double water, int detail) {
        town::Bearers out; if (ends.size()<2) return out; const std::size_t n=ends.size()-1, most=8;
        if (g.tall() || n<=most || g.scheme==town::Floating) { piece(g,ends,bed,water,detail,false,out); return out; }
        // Every piece but the first begins one span early: that span gives it its first pier and is left out.
        for (std::size_t a=0;a<n;a+=most) { const std::size_t from=a ? a-1 : 0, to=std::min(a+most,n); piece(g,{ends.begin()+std::ptrdiff_t(from),ends.begin()+std::ptrdiff_t(to)+1},bed,water,detail,a>0,out); }
        return out;
    }
private:
    static void piece(const town::Great& g, const std::vector<double>& ends, double bed, double water, int detail, bool late, town::Bearers& out) {
        using namespace aiverse::lib::systems; const double L=ends.back()-ends.front(); if (L<12) return;
        auto scheme=g.scheme; const std::size_t spans=std::min<std::size_t>(ends.size()-1,12); if (scheme==town::Suspended && spans<3) scheme=town::CableStayed_;
        const bool three=scheme==town::Bascule || scheme==town::LiftSpan || scheme==town::SwingSpan;
        BridgeSpec q; q.scheme=BridgeScheme(scheme); q.material=BridgeMaterialSystem(g.stuff); const double k=std::max({L/320,g.width/36.,bed/40,1.});       // metres of the bridge in one of the generator
        q.length=float(L/k); q.width=float(std::clamp(g.width/k,4.,36.)); q.deckHeight=float(std::clamp(bed/k,2.5,40.)); q.waterLevel=float(std::clamp((bed-water)/k,.1,double(q.deckHeight)*.75)); q.footingDepth=.5f; q.streetLamps=false; q.sidewalks=false; q.spans=std::uint32_t(spans);
        q.detail=detail>=2 ? BuildingDetailMode::Lod2 : g.length>700 && !g.tall() ? BuildingDetailMode::Lod2 : BuildingDetailMode::Standard;
        const auto b=generateBridge(aiverse::roads::defaultRoadBridgeStyle(),q); if (!b) return;
        // Where the generator has its piers, and where they belong.
        const auto had=bridgeDetail::computeBridgeSpanJoints(q); std::vector<double> from, to; for (std::size_t i=0;i<had.size() && had.size()==ends.size();++i) from.push_back(had[i]*k), to.push_back(ends[i]-ends.front()); if (from.empty()) from=to={0,L};
        const double rigid=three ? 0 : 2.4*std::min(k,2.);       // a pier keeps its thickness
        const auto along=[&](double x) { if (x<=0 || x>=L) return x; std::size_t i=1; while (i+1<from.size() && from[i]<x) ++i; const double a=from[i-1], e=from[i], u=to[i-1], v=to[i], r=std::min({rigid,(e-a)*.2,(v-u)*.2}); if (x<a+r) return u+x-a; if (x>e-r) return v+x-e; return u+r+(x-a-r)/(e-a-2*r)*(v-u-2*r); };
        const double deck=q.scheme==BridgeScheme::Pontoon ? std::max(1.2,double(q.waterLevel))+1.1 : q.deckHeight, slab=.36, thick=.75, over=1.35, across=g.width/q.width;      // thick: how much more our deck has than its
        double top=0; for (const auto& v:b.structure.mesh.vertices) top=std::max(top,v.pos[1]-deck); double grow=k; if (g.high>0 && g.tall() && top>4) grow=std::clamp((g.high-water)/top,k*.55,k*2.2);      // the map knows how high the pylons are
        // Under the road no more room is taken than there is over the water.
        const double body=(scheme==town::TrussBelow ? std::clamp(b.mainSpan/8.5,2.6,6.5) : scheme==town::Suspended ? 3.2 : scheme==town::Haunched || scheme==town::Cantilevered || scheme==town::HungFrame ? b.girderDepth*1.75 : b.girderDepth)*k, room=std::max(water-1.6,.35), press=scheme==town::ArchBelow || scheme==town::Framed ? 1 : std::min(1.,room/std::max(body,.1));
        const double foot=(deck+q.footingDepth)*k;
        const auto up=[&](double y) { y-=deck; if (y>0) return y*(y*k>over+1 ? grow : k)-(y*k>over+1 ? (grow-k)*(over+1)/k : 0); y=-y*k; if (y<slab*k) return -y; y-=slab*k; const double deep=y<body ? y*press : body*press+(y-body)*std::max(1.,(bed-body*press-thick)/std::max(foot-body-slab*k,.5)); return -(slab*k+thick+deep); };
        const auto& mats=b.structure.mesh.materials; const auto& V=b.structure.mesh.vertices; std::vector<std::int64_t> is(V.size(),-1); const double begin=late ? to[1]-3.2*std::min(k,1.5) : -1e9;
        for (const auto& part:b.structure.mesh.parts) {
            const auto& id=mats[std::size_t(part.material)].id; const int stuff=id=="concrete" ? (g.tall() && g.stuff==3 ? 2 : 0) : id=="stone" ? 1 : id=="timber" ? 4 : id=="pad" || id=="light" ? -1 : 2; if (stuff<0) continue;
            for (std::size_t t=0;t+2<part.indices.size();t+=3) { double lo=1e9, hi=-1e9, x0=1e9, x1=-1e9; for (int c=0;c<3;++c) { const auto& v=V[part.indices[t+std::size_t(c)]]; lo=std::min(lo,double(v.pos[1])); hi=std::max(hi,double(v.pos[1])); x0=std::min(x0,double(v.pos[0])); x1=std::max(x1,double(v.pos[0])); }
                if ((lo>deck-slab-.02 && hi<deck+over) || x1<.65 || x0>q.length-.65 || along((x0+x1)*.5*k)<begin) continue;      // the road and what runs along it; the banks
                const auto& u=V[part.indices[t]]; const auto& w=V[part.indices[t+1]]; const auto& z=V[part.indices[t+2]]; double face=0; for (int c=0;c<3;++c) { const int d=(c+1)%3, e=(c+2)%3; face+=(double(w.pos[d]-u.pos[d])*(z.pos[e]-u.pos[e])-double(w.pos[e]-u.pos[e])*(z.pos[d]-u.pos[d]))*(u.nrm[c]+w.nrm[c]+z.nrm[c]); }
                for (int n=0;n<3;++n) { const int c=face<0 && n ? 3-n : n; const auto i=part.indices[t+std::size_t(c)]; if (is[i]<0) { const auto& v=V[i]; is[i]=std::int64_t(out.points.size()); out.points.push_back({float(ends.front()+along(v.pos[0]*k)),float(up(v.pos[1])),float((v.pos[2]-q.width*.5)*across),v.nrm[0],v.nrm[1],v.nrm[2]}); } out.index[std::size_t(stuff)].push_back(std::uint32_t(is[i])); } } }
    }
};
/// From here on the cells of the cities have their large bridges built.
inline void bridgesFromEngine() { town::greatWorks=&Archon::build; }
}
