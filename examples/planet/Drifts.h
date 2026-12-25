#pragma once
// Rubble and drifts of a dry body, from hundreds of metres down to a hand: a Surface over another Surface. Loose stones lie in swarms with
// bare ground between them, and the larger ones stand in a bank of fines; where there is wind, a tail of it lies behind them.
// Compared with Pancam's panorama of Gusev (NASA/JPL-Caltech/Cornell) and Mastcam-Z's of Jezero (NASA/JPL-Caltech/ASU). Illustrative: no
// single stone is a measured one. No renderer here.
//
// A bank belongs to a place of the lattice of Scree, whether its stone is drawn or not, so ground and stones agree without a word.
#include "Noise.h"
#include "Scree.h"
#include <memory>
#include <vector>

namespace genesis::planet {

class Drifts final : public Surface {
public:
    /// `wind`: there is enough air to carry sand.
    Drifts(std::unique_ptr<Surface> ground, bool wind) : ground_(std::move(ground)), wind_(wind), R_(ground_->radius()) {}
    const Surface& land() const { return *ground_; }
    const Surface* under() const override { return ground_.get(); }
    double radius() const override { return R_; }
    double warmth(Vec d) const override { return ground_->warmth(d); }
    double sea() const override { return ground_->sea(); }

    /// Share of the ground that rubble covers, 0..1; the same for stones of every size.
    bool litter(const Vec* d, int n, double* o) const override {
        for (int i=0;i<n;i+=kLanes) { const Exact l=field(some(d+i,std::min(kLanes,n-i)),0).litter; for (int k=0;k<std::min(kLanes,n-i);++k) o[i+k]=l.v[k]; }
        std::vector<double> sand(std::size_t(std::max(n,0)));
        if (ground_->drowned(d,n,sand.data())) for (int i=0;i<n;++i) o[i]*=1-sand[std::size_t(i)];
        return true;
    }
    bool windy() const override { return wind_; }

    double height(Vec d, double step) const override {
        std::array<Vec,8> all; all.fill(d); std::array<double,8> h;
        lift(all,step,h);
        return ground_->height(d,step)+h[0];
    }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override {
        std::array<double,8> own;
        ground_->heights(d,step,h); lift(d,step,own);
        for (std::size_t i=0;i<8;++i) h[i]+=own[i];
    }
    void fill(const Tile& t, int n, double* height, Cover* cover) const override {
        ground_->fill(t,n,height,cover);
        const double step=t.side(R_)/n;
        if (step>kWidest) return;
        const int w=n+3, count=w*w;
        const bool blown=wind_ && !(cobbles()>0);         // where a stream left the stones, the fines between them are its sand, not dust
        std::vector<Vec> at(static_cast<std::size_t>(count));
        for (int j=0;j<w;++j) for (int i=0;i<w;++i) at[std::size_t(j*w+i)]=t.at(double(i-1)/n,double(j-1)/n);
        std::vector<Heap> own(static_cast<std::size_t>(count));
        std::vector<Seat> seats;
        const Vec middle=t.at(.5,.5);
        gather(middle,t.side(R_)*.80+2*step,step,seats);
        for (const Seat& s : seats) {
            const auto [x,y]=on(t,s.at);
            const double reach=kReach*s.r/step*1.5+2;           // a face stretches its tiles by up to a third
            const int i0=std::max(0,int(x*n+1-reach)), i1=std::min(w-1,int(x*n+1+reach)+1), j0=std::max(0,int(y*n+1-reach)), j1=std::min(w-1,int(y*n+1+reach)+1);
            for (int j=j0;j<=j1;++j) for (int i=i0;i<=i1;++i) own[std::size_t(j*w+i)].join(heap(s,at[std::size_t(j*w+i)],step));
        }
        // From high above only the widest swarms are left, and alone they would lie on the land as the spots of a leopard: they come up on the way down.
        const double clear=.2+.8*ease((10-step)/8);
        std::vector<double> under(static_cast<std::size_t>(count)); const bool sea=ground_->drowned(at.data(),count,under.data());
        for (int i=0;i<count;i+=kLanes) {
            const int m=std::min(kLanes,count-i);
            const Field f=field(some(&at[std::size_t(i)],m),step);
            for (int k=0;k<m;++k) {
                Cover& c=cover[i+k]; const Heap& o=own[std::size_t(i+k)];
                // Bare rock, ice and wet ground keep their own shape; a dune and a floor of salt hold no rubble.
                const double loose=(1-c.rock/255.)*(1-c.snow/255.)*(1-c.ice/255.)*(1-c.wet/255.)*(1-c.clear/255.)*(sea ? 1-under[std::size_t(i+k)] : 1), l=f.litter.v[k];
                height[i+k]+=o.lift()+f.lift.v[k];
                const double fines=loose*std::max(o.share,blown ? .75*bare(l) : 0.);
                c.sand=std::uint8_t(std::lround(c.sand+(255-c.sand)*fines));
                if (blown) {     // the stones too small to be drawn are darker than the dust between them
                    const double tone=1-loose*(.30*(.4+(l-.4)*clear)*(1-o.share)-.10*fines);
                    for (auto& e : c.color) e=std::uint8_t(std::clamp(std::lround(e*std::sqrt(tone)),0l,255l));
                }
            }
        }
    }

private:
    using Seat=Scree::Seat;
    static constexpr double kWidest=60;             // metres of a step that still tells rubble from bare ground
    static constexpr double kReach=6;               // of a drift, radii of its stone
    std::unique_ptr<Surface> ground_;
    bool wind_; double R_;

    struct Field { Exact litter, lift; };
    struct Heap {
        double up=0, down=0, share=0;
        void join(const Heap& o) { up=std::max(up,o.up); down=std::min(down,o.down); share=std::max(share,o.share); }      // in any order the same bits
        double lift() const { return up+down; }
    };
    static double ease(double t) { t=std::clamp(t,0.,1.); return t*t*(3-2*t); }
    static double bare(double litter) { return ease((.22-litter)/.22); }
    static std::pair<double,double> on(const Tile& t, Vec d) {
        const Face& f=kFaces[t.face]; const double k=std::max(dot(d,f.out),1e-3), s=std::ldexp(2.0,-t.level);
        return {(std::atan(dot(d,f.across)/k)*4/kPi+1)/s-t.x,(std::atan(dot(d,f.along)/k)*4/kPi+1)/s-t.y};
    }
    Vec3<Exact> some(const Vec* d, int n) const {
        Vec3<Exact> o;
        for (int k=0;k<kLanes;++k) { const Vec& e=d[std::min(k,n-1)]; o.x.v[k]=e.x*R_; o.y.v[k]=e.y*R_; o.z.v[k]=e.z*R_; }
        return o;
    }
    /// Swarms of 300 m down to 2 m, and the low swells and lumps of the ground they lie on. A wave goes before it is two steps wide.
    static Field field(const Vec3<Exact>& p, double step) {
        const auto wave=[&](int k, double size, std::uint32_t seed) { return Lattice::bump(Lattice::turned(k,p)*Exact(1/size),seed); };
        const auto keep=[&](double size) { return ease((.5-step/size)*4); };
        const auto part=[&](int k, double size, std::uint32_t seed, double much) { const double m=much*keep(size); return m>0 ? wave(k,size,seed)*Exact(m) : Exact(0.); };
        const Exact wide=part(0,310,811u,.8)+part(1,83,812u,.9), mid=part(2,21,813u,1.), small=part(0,5.3,814u,.8), least_=part(1,1.7,815u,.55);
        Field f{smooth(-.30,.45,wide+mid+small+least_),Exact(0.)};
        const Exact l=f.litter;
        f.lift=mid*Exact(.16)+small*Exact(.05)+(part(2,.71,816u,.030)+part(0,.31,817u,.014)+part(1,.13,818u,.006))*(Exact(.25)+l);
        return f;
    }
    /// Places of the larger stones round `d` that hold a drift.
    void gather(Vec d, double around, double step, std::vector<Seat>& out) const {
        out.clear();
        std::vector<Vec> dirs; std::vector<Seat> all;
        double a, b; const int face=faceOf(d,a,b);
        for (int l=Scree::first(R_);l<=Scree::last(R_);++l) {
            const double cell=Tile{0,l,0,0}.side(R_)/Scree::kSide;
            if (cell>Scree::kBanked*20 || cell<Scree::kBanked || cell*.22<step*1.6) continue;
            const double most=Scree::share(1,cell,cobbles()), places=std::ldexp(double(Scree::kSide),l), x=(a+1)*.5*places, y=(b+1)*.5*places, r=(around+kReach*.22*cell)/cell*1.5+1;
            for (auto j=std::int64_t(std::floor(y-r));j<=std::int64_t(std::floor(y+r));++j) for (auto i=std::int64_t(std::floor(x-r));i<=std::int64_t(std::floor(x+r));++i) {
                const Tile t{face,l,std::int32_t(i>>5),std::int32_t(j>>5)};
                Seat s=Scree::seat(t,int(i&31),int(j&31),cell);
                if (s.bank<=0 || s.a>most) continue;
                // A face stretches its cells by up to a third, and none is narrower than two thirds.
                const double far=(around+kReach*s.r)/cell*1.5;
                if (std::fabs(double(t.x)*Scree::kSide+s.u*Scree::kSide-x)>far || std::fabs(double(t.y)*Scree::kSide+s.v*Scree::kSide-y)>far) continue;
                s.at=t.at(s.u,s.v); all.push_back(s); dirs.push_back(s.at);
            }
        }
        static_assert(Scree::kSide==32);
        std::vector<double> much(dirs.size());
        litter(dirs.data(),int(dirs.size()),much.data());
        for (std::size_t i=0;i<all.size();++i) if (all[i].a<=Scree::share(much[i],all[i].cell,cobbles()) && !swept(all[i].at,all[i].r)) out.push_back(all[i]);      // no heap without its stone
    }
    /// The bank round a stone and the tail behind it.
    Heap heap(const Seat& s, const Vec& d, double step) const {
        const Vec p=(d-s.at)*(R_/s.r);
        const double q=dot(p,p); if (q>kReach*kReach) return {};
        const double seen=ease((.62-step/s.r)/.34); if (seen<=0) return {};
        const double away=std::sqrt(q);
        Heap o; o.up=s.bank*ease((1.95-away)/1.15); o.share=ease((1.9-away)/.7)*std::min(1.,s.bank*4);
        if (wind_) {
            const Vec east=normalize(cross(normalize(Vec{.31,.94,.12}),s.at)); const double u=dot(p,east), v=dot(p,cross(s.at,east)), length=2+s.bank*9;
            const double run=u/length, wide=std::max(.95-.75*run,.1), side=v/wide;
            if (run<1) { const double back=ease((u+.1)/.7)*std::pow(1-std::max(run,0.),1.4)*std::exp(-1.7*side*side); o.up=std::max(o.up,s.bank*1.75*back); o.share=std::max(o.share,ease(back*3)*std::min(1.,s.bank*6)); }
            o.down=-.10*std::exp(-((u+1.45)*(u+1.45)*5+v*v*.9));            // scoured out in front
        }
        o.up*=seen*s.r; o.down*=seen*s.r; o.share*=seen;
        return o;
    }
    void lift(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const {
        h.fill(0); if (step>kWidest) return;
        const Exact own=field(some(d.data(),8),step).lift;
        double around=0; for (const Vec& e : d) around=std::max(around,length(e-d[0])*R_);
        std::vector<Seat> seats; gather(d[0],around,step,seats);
        for (std::size_t i=0;i<8;++i) { Heap o; for (const Seat& s : seats) o.join(heap(s,d[i],step)); h[i]=own.v[i]+o.lift(); }
    }
};

} // namespace genesis::planet
