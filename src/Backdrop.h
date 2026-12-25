#pragma once
// GENESIS backdrop: the small life and the sea zones around a viewpoint on a biome map.
//
// Microfauna.h says which swarms a biome has and Depths.h what its sea holds at every
// depth; Landscape.h says where the biomes lie on a game map. This header joins them: for a
// viewpoint, a month and an hour it lists what a renderer has to draw nearby.
//
//   motes       particles of the swarms of the biome under each of them: midges and
//               butterflies over the land, krill and sea sparkle in the sea
//   dwellers    the swimmers of the twilight zone, the dark zone and the floor, each in its
//               own zone; at night a share of the twilight zone rises to feed (the sunlit
//               zone's fish are the game's own swimmers)
//   growths     what stands on the bed: reef builders down to their light limit, vent
//               chimneys on the deep floor
//   water       how light and what colour the water is at a depth, for the bed and for a
//               camera below the surface
//
// Depth on a map. A map's sea is a few metres deep, a planet's a hundred (shelf) or
// thousands (ocean). Every marine biome's column is stretched over the map's basin: its
// floor lies at the deepest point of the map (`basinMm`), so all its zones are on the map in
// their right order and proportions. Animals keep their real size.
//
// Nothing is stored and nothing is simulated: positions are functions of the seed, the tile
// and the time, in integer millimetres, the same in both numeric modes. This is background,
// not population: the numbers are a drawing budget.
#include "Landscape.h"
#include "Microfauna.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

namespace aiverse::genesis::backdrop {
using I=std::int64_t;

struct Mote {
    micro::Kind kind=micro::Kind::midges;
    int biome=0;
    I xMm=0, yMm=0, zMm=0;          // map position, y up
    I dxMm=0, dzMm=0;               // where it goes: displacement over the next 50 ms
    I sizeMm=0, wingHz=0;
    std::array<I,3> color{}, glow{};
    I glowPermille=0;               // light on now
    std::uint32_t salt=0;           // the same for one particle at all times
};

struct Dweller {
    std::uint64_t id=0;             // stable
    int biome=0, layer=0;           // Column::layers index
    depths::Zone zone=depths::Zone::twilight;
    I xMm=0, yMm=0, zMm=0;
    I yaw4096=0;                    // heading from +X toward +Z, 1/4096 turns
    I speedMmS=0;
    I sizePermille=1000;            // length against the layer's plan
    bool glows=false, risen=false;  // makes light; came up for the night
};

enum class Growth { branching, massive, vent };
struct Stand {
    Growth kind=Growth::branching;
    int biome=0;
    I xMm=0, yMm=0, zMm=0;          // foot on the bed
    I heightMm=0;
    I yaw4096=0;
    std::array<I,3> color{};
};

// The water at a depth: brightness as an adapted eye sees it (1000 at the surface, 0 where the
// last usable light ends) and the colour the light has left.
struct Water { I lightPermille=1000; std::array<I,3> color{1000,1000,1000}; };

class Backdrop {
public:
    Backdrop()=default;
    // basinMm: how far below the sea the deepest bed of the map lies (basin()).
    Backdrop(const biome::Atlas& atlas,landscape::Map map,I basinMm,std::uint64_t seed=0x6261636bULL)
        : atlas_(&atlas), map_(std::move(map)), basinMm_(std::max<I>(basinMm,1000)), seed_(seed) {
        fields_=micro::fields(atlas);
        columns_.resize(atlas.biomes.size());
        for (const auto& b:atlas.biomes)
            if (biome::marine(b.kind)) columns_[std::size_t(b.id)]=depths::column(atlas,b);
    }
    bool valid() const { return atlas_!=nullptr; }
    const biome::Atlas& atlas() const { return *atlas_; }
    const landscape::Map& map() const { return map_; }
    I basinMm() const { return basinMm_; }
    I seaMm() const { return map_.layout().seaHeightMm; }
    // The sea column of a biome, null on land.
    const depths::Column* column(int biome) const {
        if (biome<0 || std::size_t(biome)>=columns_.size() || columns_[std::size_t(biome)].layers.empty()) return nullptr;
        return &columns_[std::size_t(biome)];
    }
    // Map depth (mm) to the planet's depth in a column (m), and back.
    I planetM(const depths::Column& c,I depthMm) const { return std::clamp<I>(depthMm,0,basinMm_)*c.floorM/basinMm_; }
    I mapMm(const depths::Column& c,I depthM) const { return depthM*basinMm_/std::max<I>(c.floorM,1); }

    Water water(int biome,I depthMm) const {
        const auto* c=column(biome);
        return c ? water(*c,planetM(*c,depthMm)) : Water{};
    }
    // Ten decades of light lie between noon and the last a deep-sea eye can use (Depths.h), and
    // eyes adapt by the decade: brightness falls evenly with the decades. Red is gone within the
    // sunlit zone, green within the upper twilight; the last light is blue.
    static Water water(const depths::Column& c,I depthM) {
        Water w;
        if (depthM<=0) return w;
        const I sunlit=std::max<I>(c.layers.front().bottomM,1);
        const I kBlue=std::max<I>(c.kPerKm/2,10);
        const I ln=depthM<=sunlit ? c.kPerKm*depthM : c.kPerKm*sunlit+kBlue*(depthM-sunlit);   // x 1000
        w.lightPermille=std::clamp<I>(1000-ln*100/2303,0,1000);
        w.color={depths::detail::expNeg(depthM*3000/sunlit),depths::detail::expNeg(depthM*700/sunlit),1000};
        w.color[0]=std::max<I>(w.color[0],40); w.color[1]=std::max<I>(w.color[1],180);
        return w;
    }

    // Swarm particles within radiusMm of (xMm, zMm). heightAt(xMm, zMm): the ground in mm.
    // quality 1000 = the swarms' full numbers near the viewer, thinning to nothing at the
    // radius; budget caps the total.
    template<class Height>
    void motes(I xMm,I zMm,I radiusMm,int month,I hourTenths,I timeMs,I quality,std::size_t budget,
               Height&& heightAt,std::vector<Mote>& out) const {
        out.clear();
        if (!atlas_) return;
        // Lights and wings show from afar, a midge from a few steps: the far-seen swarms fill
        // half the budget first, over the whole radius. Whole tiles, nearest first, so what does
        // not fit is always the farthest.
        std::vector<micro::Particle> now, next;
        for (const bool far:{true,false}) for (const std::size_t cap=far ? budget/2 : budget; const auto& [d,tx,tz]:tiles(xMm,zMm,radiusMm,kMoteTile)) {
            const I thin=std::clamp<I>((radiusMm-d)*1000/std::max<I>(radiusMm,1),0,1000);
            if (thin<=0 || out.size()>=cap) break;
            for (int id:present(tx,tz,kMoteTile,heightAt)) {
                const auto& f=fields_[std::size_t(id)];
                auto active=micro::now(*atlas_,f,month,hourTenths);
                std::erase_if(active,[&](const auto& a) { return seenFar(f.swarms[std::size_t(a.swarm)])!=far; });
                if (active.empty()) continue;
                // The same dice for both times: `next` is where each particle will be in 50 ms.
                const auto seed=landscape::detail::hash(seed_,std::uint64_t(id));
                const I q=quality*thin/1000;
                const std::size_t room=cap-out.size();
                micro::particles(f,active,seed,tx,tz,kMoteTile,timeMs,q,room,now,false);
                micro::particles(f,active,seed,tx,tz,kMoteTile,timeMs+50,q,room,next,false);
                const auto* c=column(id);
                for (std::size_t i=0;i<now.size() && out.size()<cap;++i) {
                    const auto& p=now[i];
                    const auto& s=f.swarms[std::size_t(p.swarm)];
                    Mote m;
                    m.xMm=tx*kMoteTile+p.xMm; m.zMm=tz*kMoteTile+p.yMm;
                    const I ground=heightAt(m.xMm,m.zMm);
                    // Every particle belongs to the biome under it, so swarms end where their biome does.
                    if (map_.biome(m.xMm,m.zMm,ground)!=id) continue;
                    if (c) {
                        m.yMm=seaMm()-std::max<I>(mapMm(*c,-p.zMm)/1000,20);
                        if (m.yMm<ground+20) continue;
                    } else m.yMm=ground+std::max<I>(p.zMm,0);
                    m.kind=s.kind; m.biome=id;
                    m.dxMm=next[i].xMm-p.xMm; m.dzMm=next[i].yMm-p.yMm;
                    m.sizeMm=s.sizeMm; m.wingHz=s.wingHz; m.color=s.color; m.glow=s.glow; m.glowPermille=p.glowPermille;
                    m.salt=std::uint32_t(landscape::detail::hash(seed^std::uint64_t(tx)*0x9e3779b1ULL^std::uint64_t(tz),i*2+far));
                    out.push_back(m);
                }
            }
        }
    }

    // Swimmers of the zones below the sunlit one within radiusMm. dayPermille: 0 midnight, 500 noon.
    template<class Height>
    void dwellers(I xMm,I zMm,I radiusMm,I dayPermille,I timeMs,std::size_t budget,Height&& heightAt,std::vector<Dweller>& out) const {
        out.clear();
        if (!atlas_) return;
        const I hour=((dayPermille%1000)+1000)%1000;
        const bool night=!atlas_->climate.locked && (hour<230 || hour>=770);
        for (const auto& [d,tx,tz]:tiles(xMm,zMm,radiusMm,kSeaTile)) {
            if (d>radiusMm || out.size()>=budget) break;
            for (int layer=1;layer<4;++layer) for (int k=0;k<kPerZone;++k) {
                auto h=landscape::detail::hash(seed_^0x64776c6cULL,landscape::detail::hash(std::uint64_t(tx)*0x1f1f1f1fULL^std::uint64_t(tz),std::uint64_t(layer*64+k)));
                const std::uint64_t id=h;
                const I hx=tx*kSeaTile+roll(h,kSeaTile), hz=tz*kSeaTile+roll(h,kSeaTile);
                const I bed=heightAt(hx,hz), deep=seaMm()-bed;
                const int b=deep>0 ? map_.biome(hx,hz,bed) : -1;
                const auto* c=column(b);
                if (!c) continue;
                // Columns have two to four layers: the floor is always the last.
                const int at=layer==3 ? int(c->layers.size())-1 : layer;
                if (layer<3 && std::size_t(at)+1>=c->layers.size()) continue;
                const auto& l=c->layers[std::size_t(at)];
                // How many: what the zone eats against the sunlit zone's production, by its root.
                const I npp=std::max<I>(c->layers.front().foodMgM2,1);
                if (roll(h,1000)>=std::clamp<I>(bodyplan::sqrtP(l.foodMgM2*1000/npp)*2,150,1000)) continue;
                const I top=mapMm(*c,l.topM), bottom=std::min(mapMm(*c,l.bottomM),deep-150);
                const bool floor=l.zone==depths::Zone::floor;
                if (!floor && bottom<=top) continue;                  // the bed lies above this zone here
                if (floor && deep*4<basinMm_) continue;               // the shore is not the column's floor
                Dweller w;
                w.id=id; w.biome=b; w.layer=at; w.zone=l.zone;
                I y=floor ? bed+120 : seaMm()-(top+roll(h,std::max<I>(bottom-top,1)));
                w.risen=!floor && night && roll(h,1000)<l.migratePermille;
                if (w.risen) y=seaMm()-std::max<I>(top*(300+roll(h,500))/1000,150);
                // A slow loop around home; half a body length a second.
                const I length=std::max<I>(l.plan.lengthMm,20);
                w.speedMmS=std::max<I>(length/(floor ? 8 : 2),10);
                const I r=600+roll(h,1400), phase=roll(h,4096), sense=roll(h,2) ? 1 : -1;
                const I period=std::max<I>(r*6283/w.speedMmS,1);      // ms per loop
                const I turn=phase+sense*((timeMs%period)*4096/period);
                w.xMm=hx+r*micro::detail::cos4096(turn)/1000;
                w.zMm=hz+r*micro::detail::sin4096(turn)/1000;
                w.yaw4096=((turn+sense*1024)%4096+4096)%4096;
                const I under=heightAt(w.xMm,w.zMm);
                if (seaMm()-under<300) continue;
                w.yMm=std::clamp<I>(floor ? under+120 : y+micro::detail::sin4096(turn*2)*80/1000,under+100,seaMm()-100);
                // Mass spreads by a third either way around the zone's; length is its cube root.
                w.sizePermille=std::max<I>(bodyplan::icbrt(l.sizePermille*(700+roll(h,600))*1000),100);
                w.glows=roll(h,1000)<l.glowPermille;
                if (out.size()<budget) out.push_back(w);
            }
        }
    }

    // Reefs and vents standing on the bed within radiusMm.
    template<class Height>
    void stands(I xMm,I zMm,I radiusMm,std::size_t budget,Height&& heightAt,std::vector<Stand>& out) const {
        out.clear();
        if (!atlas_) return;
        for (const auto& [d,tx,tz]:tiles(xMm,zMm,radiusMm,kSeaTile)) {
            if (d>radiusMm || out.size()>=budget) break;
            for (int k=0;k<kReefPerTile && out.size()<budget;++k) {
                auto h=landscape::detail::hash(seed_^0x72656566ULL,landscape::detail::hash(std::uint64_t(tx)*0x1f1f1f1fULL^std::uint64_t(tz),std::uint64_t(k)));
                Stand s;
                s.xMm=tx*kSeaTile+roll(h,kSeaTile); s.zMm=tz*kSeaTile+roll(h,kSeaTile);
                s.yMm=heightAt(s.xMm,s.zMm);
                const I deep=seaMm()-s.yMm;
                if (deep<250) continue;
                s.biome=map_.biome(s.xMm,s.zMm,s.yMm);
                const auto* c=column(s.biome);
                if (!c) continue;
                s.yaw4096=roll(h,4096);
                if (c->reef.present && planetM(*c,deep)<=c->reef.builderDepthM) {
                    s.kind=c->reef.shape[0]=='m' ? Growth::massive : Growth::branching;
                    // Colonies grow where the light is and never out of the water.
                    s.heightMm=std::min<I>(250+roll(h,900)*c->reef.growthMmYear/10,deep*7/10);
                    // The builders' colour is their algae's, over pale to rosy skeletons.
                    const I mixin=250+roll(h,450);
                    static constexpr std::array<std::array<I,3>,4> skin{{{820,560,420},{780,420,470},{700,660,380},{560,470,700}}};
                    s.color=landscape::detail::lerp(skin[std::size_t(roll(h,4))],c->plankton.phytoColor,mixin);
                } else if (k==0 && c->vents.perThousandKm>0 && deep*10>=basinMm_*6 && roll(h,60)<c->vents.perThousandKm*2) {
                    s.kind=Growth::vent;
                    s.heightMm=600+roll(h,1400);
                    s.color={90,80,75};
                } else continue;
                out.push_back(s);
            }
        }
    }

    // The marine biomes that lie on the map within halfMm of the origin, largest first.
    template<class Height>
    std::vector<int> seas(I halfMm,I stepMm,Height&& heightAt) const {
        std::vector<std::pair<I,int>> n(columns_.size());
        for (std::size_t i=0;i<n.size();++i) n[i]={0,int(i)};
        for (I z=-halfMm;z<=halfMm;z+=stepMm) for (I x=-halfMm;x<=halfMm;x+=stepMm) {
            const I y=heightAt(x,z);
            if (y>=seaMm()) continue;
            const int b=map_.biome(x,z,y);
            if (column(b)) ++n[std::size_t(b)].first;
        }
        std::stable_sort(n.begin(),n.end(),[](const auto& a,const auto& b) { return a.first>b.first; });
        std::vector<int> out;
        for (const auto& [count,b]:n) if (count>0) out.push_back(b);
        return out;
    }

    static constexpr I kMoteTile=8000, kSeaTile=12000;
    static constexpr int kPerZone=5, kReefPerTile=40;

private:
    static bool seenFar(const micro::Swarm& s) {
        return s.kind==micro::Kind::butterflies || s.kind==micro::Kind::moths || s.glow[0]+s.glow[1]+s.glow[2]>0;
    }
    static I roll(std::uint64_t& h,I n) { h=landscape::detail::mix(h+0x9e3779b97f4a7c15ULL); return I(h%std::uint64_t(std::max<I>(n,1))); }
    // Tiles whose centre is within the radius plus half a diagonal: {distance to the tile, x, z}, nearest first.
    static std::vector<std::array<I,3>> tiles(I x,I z,I radius,I side) {
        std::vector<std::array<I,3>> out;
        const I n=radius/side+1, cx=landscape::detail::floorDiv(x,side), cz=landscape::detail::floorDiv(z,side);
        for (I j=-n;j<=n;++j) for (I i=-n;i<=n;++i) {
            const I dx=(cx+i)*side+side/2-x, dz=(cz+j)*side+side/2-z;
            const I d=std::max<I>(bodyplan::isqrt(dx*dx+dz*dz)-side*7/10,0);
            if (d<=radius) out.push_back({d,cx+i,cz+j});
        }
        std::sort(out.begin(),out.end());
        return out;
    }
    // Biomes under the corners, edges and centre of a tile.
    template<class Height>
    std::vector<int> present(I tx,I tz,I side,Height& heightAt) const {
        std::vector<int> ids;
        for (int j=0;j<3;++j) for (int i=0;i<3;++i) {
            const I x=tx*side+side*i/2, z=tz*side+side*j/2;
            const int b=map_.biome(x,z,heightAt(x,z));
            if (b>=0 && std::find(ids.begin(),ids.end(),b)==ids.end()) ids.push_back(b);
        }
        std::sort(ids.begin(),ids.end());
        return ids;
    }

    const biome::Atlas* atlas_=nullptr;
    landscape::Map map_;
    I basinMm_=1000;
    std::uint64_t seed_=0;
    std::vector<micro::Field> fields_;
    std::vector<depths::Column> columns_;
};

// Depth of the deepest bed below seaMm on a grid of the map's middle, for Backdrop's basin.
template<class Height>
inline I basin(I seaMm,I halfMm,I stepMm,Height&& heightAt) {
    I low=seaMm;
    for (I z=-halfMm;z<=halfMm;z+=stepMm) for (I x=-halfMm;x<=halfMm;x+=stepMm) low=std::min<I>(low,heightAt(x,z));
    return std::max<I>(seaMm-low,1000);
}
} // namespace aiverse::genesis::backdrop
