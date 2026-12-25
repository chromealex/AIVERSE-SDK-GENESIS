#pragma once
// GENESIS landscape: the planet's biome atlas (Biome.h) laid out on a game map.
//
// A game map is a few hundred metres to a few kilometres across; the planet's
// biomes are hundreds of kilometres wide. The layout compresses the planet onto
// the map along three axes, so that one map shows the biome the player stands in
// and its neighbours, where the planet puts them:
//
//   latitude    north (-Z on the map) is toward the planet's north pole; one map
//               metre is `tenthsPerKm / 1000` tenths of a degree (default 1, so a
//               10-degree band is 100 m of map)
//   elevation   the map's relief, exaggerated `planetMetresPerMetre` times around
//               the home elevation: valleys reach the lowland biome, hilltops the
//               montane one (altitudinal zonation comes from the planet's lapse rate)
//   side        east of `leewardXMm` the map is the leeward interior of the land
//               mass (rain shadow), west of it the windward coast side
//
// Borders are not straight: the latitude and the side boundary are warped by
// integer value noise, and a point within `ecotoneMm` of a border draws from
// both biomes (pick(): a jittered sample), so forests thin out into grassland
// instead of ending at a line. Everything here is integer arithmetic on
// millimetres and a seed, so a map is identical in both numeric modes and on
// every platform; a renderer only turns its colours into vertex colours.
//
// What a map gives a game:
//   biome(x, z, h)        the biome at a point (-1: none, e.g. a barren planet)
//   pick(x, z, h, salt)   the biome at a point with the ecotone mixed in
//   ground(biome, month)  soil, ground-cover colour and cover, snow: the season's look
//   plant(biome, layer)   that biome's plant plan of a layer (PlantPlan.h), null if none grows
//   find(biome, ...)      map points inside a biome (migration targets, spawn points)
#include "Biome.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <string>
#include <unordered_map>
#include <vector>

namespace aiverse::genesis::landscape {
using I=std::int64_t;
namespace bm=biome;

inline constexpr I kNoLeeward=std::numeric_limits<I>::max()/4;

struct Layout {
    I originLatTenths=0;          // latitude at z = 0
    I tenthsPerKm=1000;           // latitude change per map km toward -Z (north)
    I baseElevationM=0;           // planet elevation at map height baseHeightMm
    I baseHeightMm=0;
    I planetMetresPerMetre=100;   // relief exaggeration
    I seaHeightMm=0;              // map sea level: below it the map is sea
    I leewardXMm=kNoLeeward;      // x beyond this (warped) is the leeward side
    bool leewardEast=true;        // false: leeward lies west of leewardXMm
    I warpMm=9000;                // border warp amplitude
    I warpPeriodMm=40000;         // border warp wavelength
    I ecotoneMm=7000;             // width of the mixed band along a border
    I ecotoneElevationMm=1500;    // the same across an altitude border, in map height
    std::uint64_t seed=0x6c616e64ULL;
};

// One sample of the map: where on the planet the point is.
struct Site { I latTenths=0, elevationM=0; bool leeward=false, sea=false; };

// The season's look of a biome's ground, linear RGB in thousandths.
struct Ground {
    std::array<I,3> soil{}, cover{};
    I coverPermille=0;            // share of the ground the cover hides
    I snowPermille=0;             // snow lying this month
    I dryPermille=0;              // how dry (straw-coloured) the cover is this month
};

namespace detail {
inline std::uint64_t mix(std::uint64_t x) {
    x^=x>>33; x*=0xff51afd7ed558ccdULL; x^=x>>33; x*=0xc4ceb9fe1a85ec53ULL; x^=x>>33;
    return x;
}
inline std::uint64_t hash(std::uint64_t a,std::uint64_t b) { return mix(a*0x9e3779b97f4a7c15ULL^mix(b)); }
inline I floorDiv(I a,I b) { return a>=0 ? a/b : -((-a+b-1)/b); }
// Value noise in [-1000, 1000] at a point (mm), lattice period p (mm), smooth (cubic fade) between knots.
inline I noise(std::uint64_t seed,I x,I z,I p) {
    p=std::max<I>(p,1);
    const I ix=floorDiv(x,p), iz=floorDiv(z,p);
    const I fx=(x-ix*p)*1000/p, fz=(z-iz*p)*1000/p;
    const auto knot=[&](I a,I b) { return I(hash(seed,std::uint64_t(a)*0x1f1f1f1fULL^std::uint64_t(b))%2001)-1000; };
    const auto fade=[](I t) { return t*t/1000*(3000-2*t)/1000; };
    const I u=fade(fx), v=fade(fz);
    const I a=knot(ix,iz), b=knot(ix+1,iz), c=knot(ix,iz+1), d=knot(ix+1,iz+1);
    const I top=a+(b-a)*u/1000, bottom=c+(d-c)*u/1000;
    return top+(bottom-top)*v/1000;
}
// Two octaves, in [-1000, 1000].
inline I warp(std::uint64_t seed,I x,I z,I p) { return (noise(seed,x,z,p)*2+noise(seed^0x5bd1e995ULL,x,z,std::max<I>(p/2,1)))/3; }
inline I lerp(I a,I b,I t) { return a+(b-a)*t/1000; }
inline std::array<I,3> lerp(const std::array<I,3>& a,const std::array<I,3>& b,I t) {
    return {lerp(a[0],b[0],t),lerp(a[1],b[1],t),lerp(a[2],b[2],t)};
}
} // namespace detail

class Map {
public:
    Map()=default;
    Map(const bm::Atlas& atlas,Layout layout) : atlas_(&atlas), layout_(layout) {}

    const bm::Atlas& atlas() const { return *atlas_; }
    const Layout& layout() const { return layout_; }
    bool valid() const { return atlas_!=nullptr; }

    // Where on the planet a map point lies (warped borders, no ecotone mixing).
    Site site(I xMm,I zMm,I heightMm) const {
        const auto& l=layout_;
        Site s;
        const I wz=detail::warp(l.seed,xMm,zMm,l.warpPeriodMm)*l.warpMm/1000;
        // The rain-shadow line runs north-south: warp it more, along z, so it meanders.
        const I wx=detail::warp(l.seed^0xa5a5a5a5ULL,xMm/3,zMm,l.warpPeriodMm)*l.warpMm*5/2000;
        // North is -Z: latitude grows toward -Z.
        s.latTenths=std::clamp<I>(l.originLatTenths-(zMm+wz)*l.tenthsPerKm/1000000,-899,899);
        s.sea=heightMm<l.seaHeightMm;
        if (s.sea) s.elevationM=std::min<I>(-1,(heightMm-l.seaHeightMm)*l.planetMetresPerMetre/1000);
        else s.elevationM=std::max<I>(0,l.baseElevationM+(heightMm-l.baseHeightMm)*l.planetMetresPerMetre/1000);
        if (l.leewardXMm<kNoLeeward) s.leeward=l.leewardEast ? xMm+wx>l.leewardXMm : xMm+wx<l.leewardXMm;
        return s;
    }

    // The biome at a point; -1 when the atlas has none there.
    int biome(I xMm,I zMm,I heightMm) const { return lookup(site(xMm,zMm,heightMm)); }

    // The biome at a point with the ecotone mixed in: the sample is jittered by up to the
    // ecotone width (and in height across altitude borders), so near a border a share of the
    // samples falls on the other side. salt makes independent picks at the same point.
    int pick(I xMm,I zMm,I heightMm,std::uint64_t salt) const {
        const auto& l=layout_;
        const auto h=detail::hash(l.seed^0x7069636bULL,salt);
        const I jx=I(h%2001)-1000, jz=I((h>>16)%2001)-1000, jh=I((h>>32)%2001)-1000;
        Site s=site(xMm+jx*l.ecotoneMm/2000,zMm+jz*l.ecotoneMm/2000,heightMm);
        if (!s.sea) s.elevationM=std::max<I>(0,s.elevationM+jh*l.ecotoneElevationMm/2000*l.planetMetresPerMetre/1000);
        return lookup(s);
    }

    // The season's ground of a biome. Cover: the ground layer's foliage (the shrub layer's where
    // no ground layer grows), over bare soil as much as it covers. Soil: dark where it rains well
    // for the warmth, sand where it does not. The cover dries to straw in the months a biome
    // grows little (a dry season or a cold one); snow lies in months below freezing with any rain.
    Ground ground(int biomeId,int month) const {
        Ground g;
        if (biomeId<0 || std::size_t(biomeId)>=atlas_->biomes.size()) return g;
        const auto& b=atlas_->biomes[std::size_t(biomeId)];
        const int m=((month%bm::months)+bm::months)%bm::months;
        const I meanC=b.meanMilliC/1000;
        // Rain against what the warmth evaporates: 1000 = moist.
        const I wet=std::clamp<I>(b.rainYearMm*1000/std::max<I>(300+60*std::max<I>(meanC,0),1),0,1000);
        const std::array<I,3> sand{540,450,240}, loam{170,120,75}, rock{230,215,200};
        g.soil=detail::lerp(sand,loam,wet);
        if (b.kind==bm::Kind::barren) g.soil=rock;
        const plantplan::Plan* cover=plant(biomeId,plantplan::Layer::ground);
        if (!cover) cover=plant(biomeId,plantplan::Layer::shrub);
        if (cover) {
            g.cover=cover->leafColor;
            g.coverPermille=std::clamp<I>(cover->coverPermille,0,1000);
        }
        // The climate shows in the sward: dry biomes' cover is sparse and pale, cold ones' grey-olive
        // (lichen, sedge), and a closed canopy shades its floor dark with litter.
        const std::array<I,3> pale{380,330,140}, olive{170,175,110}, litter{75,55,30};
        g.cover=detail::lerp(g.cover,pale,(1000-wet)*6/10);
        if (b.meanMilliC<4000) g.cover=detail::lerp(g.cover,olive,std::clamp<I>((4000-b.meanMilliC)/12,0,700));
        if (const auto* crown=plant(biomeId,plantplan::Layer::canopy)) {
            const I shade=std::clamp<I>(crown->coverPermille,0,1000);
            g.cover=detail::lerp(g.cover,litter,shade*(crown->leaf==plantplan::Leaf::needle ? 8 : 5)/10);
            g.coverPermille=std::max(g.coverPermille,shade*7/10);
        }
        // Growth of this month against the biome's best month.
        I best=1;
        for (auto v:b.growth) best=std::max(best,v);
        const I grow=std::clamp<I>(b.growth[std::size_t(m)]*1000/best,0,1000);
        g.dryPermille=std::clamp<I>((700-grow)*1000/700,0,1000)*7/10;
        const std::array<I,3> straw{430,330,130};
        g.cover=detail::lerp(g.cover,straw,g.dryPermille);
        const I t=b.tempMilliC[std::size_t(m)];
        if (b.kind==bm::Kind::ice || b.kind==bm::Kind::seaIce) g.snowPermille=1000;
        else if (t<0 && b.rainMm[std::size_t(m)]>3) g.snowPermille=std::clamp<I>(-t/4,0,1000);
        return g;
    }

    // A biome's plant plan of a layer, null if the layer does not grow there.
    const plantplan::Plan* plant(int biomeId,plantplan::Layer layer) const {
        if (biomeId<0 || std::size_t(biomeId)>=atlas_->biomes.size()) return nullptr;
        for (const auto& p:atlas_->biomes[std::size_t(biomeId)].plants)
            if (p.layer==layer && p.viable && p.coverPermille>0) return &p;
        return nullptr;
    }

    // Map points of a biome on a grid of `stepMm` over the square |x|,|z| <= halfMm, nearest to
    // (x0, z0) first. heightAt(xMm, zMm) gives the map height there.
    template<class Height>
    std::vector<std::array<I,2>> find(int biomeId,I halfMm,I stepMm,I x0,I z0,Height&& heightAt,std::size_t most=1) const {
        struct P { I d, x, z; };
        std::vector<P> all;
        stepMm=std::max<I>(stepMm,1);
        for (I z=-halfMm;z<=halfMm;z+=stepMm) for (I x=-halfMm;x<=halfMm;x+=stepMm)
            if (biome(x,z,heightAt(x,z))==biomeId) all.push_back({(x-x0)*(x-x0)/1000+(z-z0)*(z-z0)/1000,x,z});
        std::stable_sort(all.begin(),all.end(),[](const P& a,const P& b) { return a.d<b.d; });
        std::vector<std::array<I,2>> out;
        for (std::size_t i=0;i<all.size() && out.size()<most;++i) out.push_back({all[i].x,all[i].z});
        return out;
    }

private:
    int lookup(const Site& s) const {
        // The atlas resolves sites in steps of half a degree and 25 m; cache by that key.
        const I lat=s.latTenths/5*5, elev=s.sea ? std::min<I>(-1,s.elevationM/25*25) : s.elevationM/25*25;
        const std::uint64_t key=(std::uint64_t(lat+1000)<<40)^(std::uint64_t(elev+100000)<<2)^(s.leeward ? 1u : 0u)^(s.sea ? 2u : 0u);
        if (const auto it=cache_.find(key); it!=cache_.end()) return it->second;
        const int id=bm::biomeAt(*atlas_,lat,elev,s.leeward);
        cache_.emplace(key,id);
        return id;
    }

    const bm::Atlas* atlas_=nullptr;
    Layout layout_;
    mutable std::unordered_map<std::uint64_t,int> cache_;
};

// The home of a game: a land biome where the planet's grazers live. Preference: a biome its
// grazers leave in the lean season (so the map shows a migration), then the largest by area.
// -1 on a planet with no such biome.
inline int home(const bm::Atlas& at,bool preferMigrants=true) {
    int best=-1;
    bool bestMigrates=false;
    for (const auto& b:at.biomes) {
        if (bm::marine(b.kind) || !b.animals[std::size_t(bodyplan::Niche::grazer)].present) continue;
        bool migrates=false;
        for (const auto& m:at.migrations) migrates|=m.niche==bodyplan::Niche::grazer && m.from==b.id;
        migrates&=preferMigrants;
        if (best<0 || (migrates && !bestMigrates) ||
            (migrates==bestMigrates && b.areaPpm>at.biomes[std::size_t(best)].areaPpm)) { best=b.id; bestMigrates=migrates; }
    }
    return best;
}

// The land biome of a latitude (tenths of a degree), else the planet's home biome; -1: none.
inline int placeBiome(const bm::Atlas& at,int latitudeTenths) {
    const int b=bm::biomeAt(at,latitudeTenths,200);
    return b>=0 && !bm::marine(at.biomes[std::size_t(b)].kind) ? b : home(at);
}

// The cell of a biome closest to its mean latitude and elevation: where on the planet the
// home of a map lies (cells of one class are equal in area, so the largest says nothing).
inline const bm::Cell* anchor(const bm::Atlas& at,int biomeId) {
    if (biomeId<0 || std::size_t(biomeId)>=at.biomes.size()) return nullptr;
    const auto& b=at.biomes[std::size_t(biomeId)];
    const bm::Cell* best=nullptr;
    I bestScore=0;
    for (int i:b.cells) {
        const auto& c=at.cells[std::size_t(i)];
        const I score=std::abs(c.latTenths-b.latMeanTenths)*20+std::abs(c.elevationM-b.elevationM);
        if (!best || score<bestScore) { best=&c; bestScore=score; }
    }
    return best;
}

// A layout that puts a biome's largest cell at map height homeHeightMm around the origin. The
// other side of the land mass begins `sideMm` east of the origin (west when home is leeward).
inline Layout around(const bm::Atlas& at,int biomeId,I homeHeightMm,I seaHeightMm,I sideMm=45000) {
    Layout l;
    l.seaHeightMm=seaHeightMm;
    l.baseHeightMm=homeHeightMm;
    const auto* c=anchor(at,biomeId);
    if (!c) return l;
    l.originLatTenths=c->latTenths;
    l.baseElevationM=std::max<I>(c->elevationM,0);
    // Home windward: the leeward interior begins sideMm east. Home leeward: the map is leeward
    // east of a line sideMm west of the origin, so the windward coast is a strip in the far west.
    l.leewardXMm=c->ground==bm::Ground::leeward ? -sideMm : sideMm;
    l.leewardEast=true;
    return l;
}

// When the niche's animals of a biome are about, from the atlas (Biome.h activity):
// dayPermille 0 = midnight, 500 = noon. Always true for a cathemeral animal.
inline bool active(const bm::Animal& a,I dayHours,I dayPermille) {
    const I dayTenths=std::max<I>(dayHours*10,1);
    if (a.activeHoursTenths>=dayTenths) return true;
    if (a.activeHoursTenths<=0) return false;
    const I now=((dayPermille%1000+1000)%1000)*dayTenths/1000;
    const I from=((a.activeStartTenths%dayTenths)+dayTenths)%dayTenths;
    const I since=(now-from+dayTenths)%dayTenths;
    if (std::string(a.activity)=="crepuscular") {
        // Reported from dusk: half the span around dusk, half around dawn (mirrored about noon).
        const I quarter=std::max<I>(a.activeHoursTenths/4,1);
        const I dusk=(from+quarter)%dayTenths, dawn=(dayTenths-dusk+dayTenths)%dayTenths;
        const auto near=[&](I c) { const I d=(now-c+dayTenths)%dayTenths; return d<quarter || dayTenths-d<=quarter; };
        return near(dusk) || near(dawn);
    }
    return since<a.activeHoursTenths;
}

// The month (0..11, from the northern spring equinox) of a time of year, as Biome.h moment().
inline int month(I yearPermille) { return int(((((yearPermille%1000)+1000)%1000)*bm::months/1000)%bm::months); }

// Whether a migration is under way in a month: from `leave` up to (not including) `back`, cyclic.
inline bool away(const bm::Migration& m,int monthNow) {
    if (m.leave==m.back) return false;
    return m.leave<m.back ? monthNow>=m.leave && monthNow<m.back : monthNow>=m.leave || monthNow<m.back;
}
} // namespace aiverse::genesis::landscape
