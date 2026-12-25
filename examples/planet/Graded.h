#pragma once
// Roads lie on graded ground: nobody drives over the small folds that Ground.h thinks up between two measurements. A Surface over another Surface;
// the streets of Cities.h are painted on the ground, so a road is level as soon as the ground under it is. No renderer here.
//
// The profile of a road comes from the measured heights of one zoom (Heights::wide), smoothed along the road; crossings and the border of a cell have
// one height for all who meet there. Beside a road the shoulder is level too, then the ground goes over into its own shape. Likely, not surveyed.
#include "Town.h"
#include <list>
#include <memory>

namespace genesis::planet {

class Graded final : public Surface {
public:
    static constexpr double kFinest=16, kCoarsest=40;       // metres: a mesh of tiles with a wider step waits for no roads; nothing is graded beyond the second
    static constexpr double kShoulder=3, kReach=48;         // metres beside the road: level; where the ground is its own again
    static constexpr double kQuay=1.2;                      // metres over the sea of the lowest road
    static constexpr double kBeach=4;                       // metres over the sea from which a bank is as gentle as inland
    static constexpr double kFall=.6;                       // the steepest bank, a slope of loose stones: metres a metre
    static constexpr double kCoast=48;                      // metres: a road looks for the sea as far as this
    explicit Graded(std::unique_ptr<Surface> ground) : ground_(std::move(ground)) {}
    const Surface* under() const override { return ground_.get(); }
    double radius() const override { return ground_->radius(); }
    double warmth(Vec d) const override { return ground_->warmth(d); }
    double sea() const override { return ground_->sea(); }

    /// Whether the roads of a cell of zoom 14 are here; one that is asked for stays longer.
    bool has(int x, int y) const { for (auto i=belts_.begin();i!=belts_.end();++i) if (i->x==x && i->y==y) { belts_.splice(belts_.begin(),belts_,i); return true; } return false; }
    /// Takes the roads of a cell. measured: metres at a direction, false where a road has no ground of its own: over water, whose bed it gives below zero, or unknown.
    void lay(const town::Cell& c, const std::function<bool(Vec,double&)>& measured) {
        if (has(int(c.x),int(c.y))) return;
        belts_.push_front(Belt(c,measured)); while (belts_.size()>kKept) belts_.pop_back();
    }
    /// The cells of zoom 14 whose roads reach a direction.
    template <class F> static void cells(Vec d, F&& f) {
        const double lat=latitude(d); if (std::fabs(lat)>84) return;
        const double u=(longitude(d)/360+.5)*kCells, v=(.5-std::asinh(std::tan(lat*kPi/180))/(2*kPi))*kCells, e=Belt::kRim; int x0=int(std::floor(u-e)), x1=int(std::floor(u+e)), y0=int(std::floor(v-e)), y1=int(std::floor(v+e));
        for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) f((x+kCells)%kCells,y,u-x,v-y);
    }

    double height(Vec d, double step) const override { const double h=ground_->height(d,step); return step>kCoarsest ? h : graded(d,h,step); }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override { ground_->heights(d,step,h); if (step<=kCoarsest) for (std::size_t i=0;i<8;++i) h[i]=graded(normalize(d[i]),h[i],step); }
    void fill(const Tile& tile, int n, double* height, Cover* cover) const override {
        ground_->fill(tile,n,height,cover); if (belts_.empty() || tile.side(radius())/n>kFinest) return;
        const double step=tile.side(radius())/n;
        for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) {
            const auto at=std::size_t((j+1)*(n+3)+i+1); auto& h=height[at]; const double own=h; h=graded(normalize(tile.at(double(i)/n,double(j)/n)),own,step);
            if (cover && h>own+.05 && cover[at].lake>127) { auto& c=cover[at]; c.lake=c.shoal=0; c.deep=-1e9f; c.trees=0; c.soil=200; }        // a dam through a marsh (Marsh.h)
            // What the ground painted there is a bed seen through water. Out of the water stand the stones of the bank.
            if (cover && h!=own && own<=sea() && h>sea() && ground_->water(normalize(tile.at(double(i)/n,double(j)/n)),step)>own) { auto& c=cover[at]; c.color[0]=112; c.color[1]=99; c.color[2]=85; c.rock=235; c.sand=20; c.soil=c.grass=c.trees=0; c.wet=std::uint8_t(std::clamp(255*(1-(h-sea())/2.5),0.,255.)); }
        }
    }

private:
    static constexpr int kCells=16384; static constexpr std::size_t kKept=40;
    struct Mix { double sum=0, share=0, near=1e9; };
    /// The roads of one cell on a grid of 8 m or so: metres to the edge of the nearest one, and the height the ground should have.
    struct Belt {
        static constexpr int kSide=256, kPad=8, kAll=kSide+2*kPad+1; static constexpr double kRim=double(kPad-1)/kSide;
        int x=0, y=0; std::vector<float> high; std::vector<std::uint8_t> away;       // away: quarters of a metre; 255: no road near
        Belt(const town::Cell& c, const std::function<bool(Vec,double&)>& measured) : x(int(c.x)), y(int(c.y)) {
            using namespace town; const double unit=c.metres/kUnit;
            struct Knot { Point p; double h=0, own=0, most=1e9; bool land=true, pinned=false; }; std::vector<Knot> knots; std::unordered_map<std::uint64_t,int> id; struct Link { int a, b; float half; }; std::vector<Link> links;
            const auto knot=[&](Point p) { const auto [i,fresh]=id.try_emplace(std::uint64_t(std::uint32_t(p.x))<<32|std::uint32_t(p.y),int(knots.size())); if (fresh) { Knot k; k.p=p; knots.push_back(k); } return i->second; };
            for (const auto& r:c.roads) {
                if (r.bridge || r.tunnel || r.line.size()<2 || !(r.way<=Pedestrian || r.way>=Rail) || r.way==NoWay) continue;
                const float half=r.way>=Rail ? 2.5f : r.wide*.5f+(r.way>=Primary && r.way<=Living && !r.link ? 2.5f : .5f); int was=knot(r.line[0]);
                for (std::size_t i=1;i<r.line.size();++i) { const Point a=r.line[i-1], b=r.line[i]; const int n=std::max(1,int(std::ceil(std::hypot(b.x-a.x,b.y-a.y)*unit/kStep)));
                    for (int k=1;k<=n;++k) { const int now=k==n ? knot(b) : knot({std::int32_t(std::lround(a.x+double(b.x-a.x)*k/n)),std::int32_t(std::lround(a.y+double(b.y-a.y)*k/n))}); if (now!=was) links.push_back({was,now,half}); was=now; } }
            }
            if (links.empty()) return;
            for (auto& k:knots) {      // a mean over the width of two measurements, water counts as a low shore (or a road at the foot of a cliff climbs it), the same for both cells that meet at a border
                double sum=0; int n=0; bool wet=false; for (int j=-1;j<=1;++j) for (int i=-1;i<=1;++i) { double h=0; if (measured(c.direction(k.p.x+i*25/unit,k.p.y+j*25/unit),h)) sum+=h, ++n, wet|=h<=kQuay; else if (!i && !j) k.land=false; else if (h<0) sum+=kQuay, ++n, wet=true; }
                k.own=k.h=n ? sum/n : 0; k.land&=n>0; if (k.land && wet) k.h=std::min(k.h,k.most=highest(c,k.p,measured));
                k.pinned=k.p.x<=2 || k.p.y<=2 || k.p.x>=kUnit-2 || k.p.y>=kUnit-2;
            }
            std::vector<double> all(knots.size()), share(knots.size());
            for (int round=0;round<kRounds;++round) {
                std::fill(all.begin(),all.end(),0.); std::fill(share.begin(),share.end(),0.);
                for (const auto& l:links) { const auto &a=knots[std::size_t(l.a)], &b=knots[std::size_t(l.b)]; if (!a.land || !b.land) continue; all[std::size_t(l.a)]+=b.h; ++share[std::size_t(l.a)]; all[std::size_t(l.b)]+=a.h; ++share[std::size_t(l.b)]; }
                for (std::size_t i=0;i<knots.size();++i) if (auto& k=knots[i];share[i]>0 && !k.pinned) { k.h=k.h*.5+all[i]/share[i]*.5; if (round<kRounds-12) k.h=std::min(k.h,k.most); }
            }
            // Every point of the grid near a road: the nearest road counts most, and where two are as near they agree half way.
            constexpr auto all2=std::size_t(kAll)*kAll; std::vector<Mix> mix(all2); const double cell=double(kUnit)/kSide, metres=cell*unit;
            for (const auto& l:links) { const auto &a=knots[std::size_t(l.a)], &b=knots[std::size_t(l.b)]; if (!a.land || !b.land) continue;
                const double ax=a.p.x/cell+kPad, ay=a.p.y/cell+kPad, dx=(b.p.x-a.p.x)/cell, dy=(b.p.y-a.p.y)/cell, l2=dx*dx+dy*dy, reach=(kReach+l.half)/metres+1.5;
                const int i0=std::max(0,int(std::min(ax,ax+dx)-reach)), i1=std::min(kAll-1,int(std::max(ax,ax+dx)+reach)+1), j0=std::max(0,int(std::min(ay,ay+dy)-reach)), j1=std::min(kAll-1,int(std::max(ay,ay+dy)+reach)+1);
                for (int j=j0;j<=j1;++j) for (int i=i0;i<=i1;++i) { const double t=l2>0 ? std::clamp(((i-ax)*dx+(j-ay)*dy)/l2,0.,1.) : 0, off=std::hypot(i-ax-dx*t,j-ay-dy*t)*metres; auto& m=mix[std::size_t(j)*kAll+std::size_t(i)];
                    const double q=off+2, w=1/(q*q*q*q); m.sum+=(a.h+(b.h-a.h)*t)*w; m.share+=w; m.near=std::min(m.near,off-l.half); } }
            high.assign(all2,0); away.assign(all2,255); for (std::size_t i=0;i<all2;++i) if (mix[i].share>0) { high[i]=float(mix[i].sum/mix[i].share); away[i]=std::uint8_t(std::clamp(std::lround((mix[i].near+kIn)*4),0l,255l)); }
        }
        /// How high a road may lie by the sea: so that a bank of loose stones ends at the water, and cut into the slope no deeper than a third. Else it would stand on a wall.
        static double highest(const town::Cell& c, town::Point p, const std::function<bool(Vec,double&)>& measured) {
            const double unit=c.metres/town::kUnit; double here=0, sea=kCoast; if (!measured(c.direction(p.x,p.y),here)) return 1e9;
            for (int a=0;a<12;++a) { const double e=std::cos(a*kPi/6), n=std::sin(a*kPi/6); for (double m=6;m<sea;m+=6) { double h=0; if (!measured(c.direction(p.x+e*m/unit,p.y+n*m/unit),h) ? h<0 : h<=kQuay) { sea=m; break; } } }
            return sea>=kCoast ? 1e9 : std::max(kQuay+kFall*std::max(sea-kShoulder-5,0.),here*.7);
        }
        static constexpr double kStep=12, kIn=8; static constexpr int kRounds=90;      // a road is smoothed over 80 m to both sides
        /// u, v: 0..1 in the cell and a little beyond. False: no road near.
        bool at(double u, double v, double& h, double& off) const {
            if (away.empty()) return false; u=u*kSide+kPad; v=v*kSide+kPad; const int i=int(std::floor(u)), j=int(std::floor(v)); if (i<0 || j<0 || i>=kAll-1 || j>=kAll-1) return false;
            double sum=0, share=0; off=0; for (int k=0;k<4;++k) { const auto at=std::size_t(j+(k>>1))*kAll+std::size_t(i+(k&1)); const double w=((k&1) ? u-i : 1-u+i)*((k>>1) ? v-j : 1-v+j); off+=w*(away[at]*.25-kIn); if (away[at]<255) sum+=w*high[at], share+=w; }
            if (share<=0) return false; h=sum/share; return true;
        }
    };
    double graded(Vec d, double own, double step) const {
        if (belts_.empty()) return own;
        double sum=0, share=0, near=1e9;
        cells(d,[&](int x, int y, double u, double v) { for (const auto& b:belts_) if (b.x==x && b.y==y) { double h, off; if (b.at(u,v,h,off)) { const double q=std::max(off,0.)+2, w=1/(q*q*q*q); sum+=h*w; share+=w; near=std::min(near,off); } break; } });
        if (share<=0) return own;
        const double to=sum/share; if (near<=kShoulder) return to;
        // No bank is a ruled one: the ground beside a road wavers as wind and rain leave it.
        const Vec at=d*radius(); const double wave=waver(at*(1/9.))*.6+waver(at*(1/3.7))*.4, off=(near-kShoulder)*(1+.3*wave);
        // As steep as one in four, no shorter than a dozen metres and gone where the roads end.
        const double wide=std::clamp(std::fabs(to-own)*4,12.,kReach-kShoulder), t=std::clamp(off/wide,0.,1.), gentle=own+(to-own)*(1-t*t*(3-2*t));
        // Towards the sea it is a slope of stones that ends at the shore: the bed beside a coast road is not lifted out of the water.
        if (const double high=own-sea(); to>own && high<kBeach && ground_->water(d,step)>=sea()) {
            const double q=std::clamp(high/kBeach,0.,1.), stones=to-kFall*std::max(off,near-kShoulder)-2*std::max(-high,0.); return std::max(own,stones+(gentle-stones)*q*q*(3-2*q));
        }
        return gentle;
    }
    static double waver(Vec p) {
        const auto at=[](std::int64_t x, std::int64_t y, std::int64_t z) { std::uint64_t h=std::uint64_t(x)*0x9E3779B97F4A7C15ull^std::uint64_t(y)*0xC2B2AE3D27D4EB4Full^std::uint64_t(z)*0x165667B19E3779F9ull; h=(h^h>>29)*0xBF58476D1CE4E5B9ull; return double((h^h>>32)&0xffffff)/8388607.5-1; };
        const double x=std::floor(p.x), y=std::floor(p.y), z=std::floor(p.z); const auto s=[](double f) { return f*f*(3-2*f); }; const double u=s(p.x-x), v=s(p.y-y), w=s(p.z-z); double o=0;
        for (int k=0;k<8;++k) o+=at(std::int64_t(x)+(k&1),std::int64_t(y)+(k>>1&1),std::int64_t(z)+(k>>2))*((k&1) ? u : 1-u)*((k>>1&1) ? v : 1-v)*((k>>2) ? w : 1-w); return o;
    }
    std::unique_ptr<Surface> ground_; mutable std::list<Belt> belts_;
};
inline Graded* gradedOf(Surface* s) { for (;s;s=const_cast<Surface*>(s->under())) if (auto* o=dynamic_cast<Graded*>(s)) return o; return nullptr; }

} // namespace genesis::planet
