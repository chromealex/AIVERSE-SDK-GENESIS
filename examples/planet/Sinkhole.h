#pragma once
// The way into a flooded hall (examples/world/GrottoForm.h, Deep) as it stands in the sea bed: a pale bank of lime with a round dark hole in it, as the blue holes of the Earth.
// Rain hollowed the lime out while the sea stood lower, the roof fell in, the sea came back. All of it is imagined, on an own planet only. No renderer.
//
//   ground=Sinkhole::over(std::move(ground),lat,lon,seed);       // the place stays where it is, the bank comes up from the bed that is there
#include "Patches.h"

namespace genesis::planet {

/// A rock that comes up from the bed to where weed gets light enough: the forest under water (Kelp) stands on it, and its dark weed is seen from over the sea. On a bed as high as that nothing changes.
class WeedBank final : public Patch {
public:
    static constexpr double kTop=37, kFlat=52, kWood=36, kTallest=220;       // metres: of water over the rock; half of its level part; how far the forest goes
    WeedBank(double lat, double lon, double bed, std::uint32_t seed) : Patch(lat,lon,kFlat+25+1.7*std::min(kTallest,std::max(0.,-kTop-bed))), top_(std::min(-kTop,bed+kTallest)), seed_(seed) {}
    static std::unique_ptr<Surface> over(std::unique_ptr<Surface> land, double lat, double lon, std::uint32_t seed) {
        const double bed=land->height(direction(lat,lon),30)-land->sea(); if (bed>-kTop-3) return land; std::vector<std::unique_ptr<Patch>> one; one.push_back(std::make_unique<WeedBank>(lat,lon,bed,seed)); return std::make_unique<Patches>(std::move(land),std::move(one));
    }
    double lay(double x, double y, double step, double h, Cover*) const override {
        const double r=std::hypot(x,y), way=std::atan2(y,x), edge=kFlat*(.82+.18*cloud(std::cos(way)*2.1,std::sin(way)*2.1,1,seed_+1)), in=ramp(reach,edge,r); if (in<=0) return h;
        const double top=top_+1.6*clouds(x,y,34,step,seed_+2); return h>top ? h : h+(top-h)*in;
    }
    static auto dress(double lat, double lon, double R, std::uint32_t seed) {
        return [one=std::make_shared<WeedBank>(lat,lon,-60.,seed),R](Vec d, double step, Cover& c) {
            double x, y; one->flat(d,R,x,y); const double wood=ramp(kWood+12,kWood-6,std::hypot(x,y)+9*clouds(x,y,19,step,one->seed_+3)), weed=wood*(.72+.28*ramp(-.3,.3,clouds(x,y,6,step,one->seed_+4)));
            lie(c,{.sand=.1,.rock=.9},wood); tint(c,{.052,.056,.018},weed);
        };
    }
private:
    double top_; std::uint32_t seed_;
};

class Sinkhole final : public Patch {
public:
    static constexpr double kRim=25, kThroat=10, kFunnel=10, kDeep=36, kFlat=95;       // metres: radius of the edge and of the throat; the throat and the floor under the bank; half of the bank's level part
    static constexpr double kTop=11, kTallest=160;       // of water over the bank, for light to reach it and the hole to be seen from over the sea; from a deeper bed it comes up only so far
    /// `bed`: height of the sea bed that was there, metres.
    Sinkhole(double lat, double lon, double bed, std::uint32_t seed) : Patch(lat,lon,kFlat+slope(bed)), top_(std::min(-kTop,bed+kTallest)), seed_(seed) {}
    static std::unique_ptr<Surface> over(std::unique_ptr<Surface> land, double lat, double lon, std::uint32_t seed) {
        const double bed=land->height(direction(lat,lon),30)-land->sea(); if (bed>-kTop-3) return land;      // no water for it
        std::vector<std::unique_ptr<Patch>> one; one.push_back(std::make_unique<Sinkhole>(lat,lon,bed,seed)); return std::make_unique<Patches>(std::move(land),std::move(one));
    }
    double top() const { return top_; }
    double lay(double x, double y, double step, double h, Cover*) const override {
        const double r=std::hypot(x,y), way=std::atan2(y,x), u=std::cos(way), v=std::sin(way);
        // The outline of the bank has bays, its flank is a ramp of rubble; the farthest bay ends before the reach.
        const double edge=kFlat*(.80+.20*cloud(u*2.1,v*2.1,1,seed_+1)), in=ramp(reach,edge,r); if (in<=0) return h;
        const double bank=top_+.9*clouds(x,y,46,step,seed_+2)-1.2*ramp(45,edge,r), low=std::min(h,bank); double o=low+(bank-low)*in; o=std::max(o,std::min(h,top_+4));
        // The hole: a lip that has slumped, a funnel, a wall. Every part is metres wide, a sheer one would stand as teeth between two steps of a mesh.
        const double wave=1+.10*cloud(u*1.7,v*1.7,1,seed_+3), q=r/wave, funnel=ramp(kRim,kThroat+1,q), wall=ramp(kThroat+1,kThroat-4,q); o-=kFunnel*(.35*funnel+.65*funnel*funnel)+(kDeep-kFunnel)*wall;
        return o;
    }
    /// What lies on it, for Seabed::Still::dress: pale lime sand with a few heads of coral, bare rock down the funnel, dark in the throat, where nothing pale stays and no light comes to.
    static auto dress(double lat, double lon, double R, std::uint32_t seed) {
        return [one=std::make_shared<Sinkhole>(lat,lon,-60.,seed),R](Vec d, double step, Cover& c) {
            double x, y; one->flat(d,R,x,y); const std::uint32_t s=one->seed_; const double r=std::hypot(x,y), u=x/std::max(r,1e-6), v=y/std::max(r,1e-6), q=r/(1+.10*cloud(u*1.7,v*1.7,1,s+3));
            const double pale=ramp(kFlat*1.5,kFlat*.95,r+14*clouds(x,y,40,step,s+5)), coral=ramp(.12,.42,clouds(x,y,17,step,s+4))*ramp(kRim-1,kRim+6,q)*pale, dark=ramp(kRim-1,kThroat+2,q);
            lie(c,{.sand=1},pale); tint(c,{.62,.60,.50},pale); lie(c,{.sand=.45,.rock=.55},coral); tint(c,{.25,.21,.13},coral*.7); lie(c,{.sand=.1,.rock=.9},dark); tint(c,{.10,.10,.09},dark); tint(c,{.012,.013,.015},ramp(kThroat+2,kThroat-1,q));
        };
    }
private:
    static double slope(double bed) { return 30+1.9*std::min(kTallest,std::max(0.,-kTop-bed)); }
    double top_; std::uint32_t seed_;
};
} // namespace genesis::planet
