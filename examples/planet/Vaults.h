#pragma once
// Vaults of rime: ice that settles out of freezing fog for ages and closes over a hollow from both sides, a solid body with an underside, so that
// one can go under it. Wells and cracks lead through it from the top, as moulins do through a glacier. No renderer.
// Metres; y=0 is the ground at the feet, x runs from foot to foot, z along the vault. The same numbers always give the same vault.
//
//   VaultNumbers n; n.span=std::min(n.span,VaultShape::widest(gravityG));      // no wider than ice bears
//   VaultShape v(n);   v.solid<F>(places,step)                                 // below zero inside, about metres
//   meshIceberg(v,step,from,to)                                                // closed; v.box(step,from,to) holds all of it
//   v.hit(eye,dir,far)                                                         // for a camera: metres to the ice, below zero: none
#include "Iceberg.h"

namespace genesis::planet {

struct VaultNumbers {
    std::uint32_t seed=1;
    double span=200, rise=80, thick=14, length=520;     // free width under it, height of the hollow, ice at the crown, metres along
    int wells=5; double well=9;                         // round shafts through the crown and their width
    int cracks=2; double crack=3;                       // clefts across it and their width
};

class VaultShape : Lattice {
public:
    static constexpr double kIce=917;                   // kg/m3
    explicit VaultShape(const VaultNumbers& n) : n_(n) {
        std::uint32_t at=0; const auto r=[&](double a, double b) { return a+(b-a)*bergPart(n.seed*2654435761u+7u,(++at)*0x9E3779B1u); };
        const int m=std::clamp(n.wells,0,kMost), c=std::clamp(n.cracks,0,kMost);
        for (int i=0;i<m;++i) wells_.push_back({r(-.30,.30)*n.span,((i+r(.25,.75))/m-.5)*n.length*.8,n.well*.5*r(.75,1.),r(0,2*kPi)});
        for (int i=0;i<c;++i) cracks_.push_back({((i+r(.3,.7))/c-.5)*n.length*.8,r(-.35,.35),n.crack*.5*r(.8,1.),r(0,2*kPi)});
    }
    /// The widest span, metres, whose ice bears no more than `stress` at the crown: a parabola under its own weight presses with rho g L^2 / (8 f), however thick
    /// it is. flat: rise over span. At 0.5 MPa and -60 C ice shortens by some hundredths of a percent in a year (Glen's law, Cuffey & Paterson 2010), so such
    /// a vault lasts for centuries, and only while new rime makes up for it.
    static double widest(double gravityG, double flat=.4, double stress=.5e6) { return 8*flat*stress/(kIce*9.81*std::max(gravityG,.01)); }
    /// What presses on the crown of this one, Pa.
    double stress(double gravityG) const { return kIce*9.81*gravityG*n_.span*n_.span/(8*n_.rise); }

    const VaultNumbers& numbers() const { return n_; }
    double length() const { return std::max(n_.length,n_.span*1.7+7*n_.thick); }
    double top() const { return n_.rise+n_.thick*1.8; }
    /// Its wells: x, z and radius at the crown, for whoever leads a camera through.
    std::array<double,3> well(int i) const {
        const auto& w=wells_[std::size_t(i)]; const auto along=[&](double l, std::uint32_t s) { return noise<false>(kNo,Vec3<Exact>{Exact(.3),Exact(.6),Exact(w[1]/l)},n_.seed+s).v.v[0]; };
        const double slim=1-.42*smooth(-.45,.45,Exact(along(n_.span*.8,31)*.75+along(n_.span*.3,32)*.25)).v[0];
        return {w[0]*slim+along(n_.span*1.5,34)*n_.span*.34,w[1],w[2]*slim};
    }
    int wells() const { return int(wells_.size()); }

    template<class F> F solid(const Vec3<F>& place, double step) const {
        // No vault is a pipe: its way bends, and here it is narrow and low, there as wide as asked and never wider.
        const auto along=[&](double l, std::uint32_t s) { return noise<false>(kNo,Vec3<F>{F(.3),F(.6),place.z*F(1/l)},n_.seed+s).v; };
        const F slim=F(1)+smooth(-.45,.45,along(n_.span*.8,31)*F(.75)+along(n_.span*.3,32)*F(.25))*F(-.42), low=F(1)+smooth(-.4,.4,along(n_.span*.55,33))*F(-.34);
        const F bent=place.x-along(n_.span*1.5,34)*F(n_.span*.34);
        const Vec3<F> P{bent/slim,pick(place.y>F(0),place.y/low,place.y),place.z};
        return ice(P,step)*least(slim,low);
    }
    template<class F> F ice(const Vec3<F>& P, double step) const {
        const F unit(1), none(0); const double a=n_.span*.5, b=n_.rise, t=n_.thick;
        // Rime grows in lobes: the hollow and the back swell each in its own way, the wide ones first. Never inwards by more than a third of the ice.
        const auto swell=[&](double l, std::uint32_t s) { const double w=ramp(2,4,l/step); return w<=0 ? F(0) : noise<false>(kNo,turned(int(s%3u),P)*F(1/l),n_.seed+s).v*F(w); };
        const F wide=swell(t*4.2,11), mid=swell(t*1.4,12), fine=swell(t*.45,13), small=swell(t*.14,14);
        const F x=P.x, y=most(P.y,none), inner=shell(x,y,a,b)+(wide*F(.16)+mid*F(.10)+small*F(.02))*F(t);
        const F foot=unit-clamp01(y*F(1/b)), outer=shell(x,y,a+t*2.1,b+t)-foot*F(t*.5)-(wide*F(.30)+mid*F(.24)+fine*F(.12)+small*F(.03))*F(t);
        F f=most(outer,-inner);
        // Ribs hang under it along the wind, thin edges down.
        const F rib=planet::size(noise<false>(kNo,Vec3<F>{P.x*F(1/(t*1.3)),F(.4),P.z*F(1/(t*9))},n_.seed+21u).v);
        f=f-smooth(.22,0,rib)*smooth(t*.9,0,planet::size(inner))*F(t*.22*ramp(2,4,t*.5/step));
        f=most(f,planet::size(P.z)-F(n_.length*.5)-(wide*F(1.6)+mid*F(.7))*F(t));        // the open mouths are ragged
        for (const auto& w:wells_) {       // a well winds a little and widens to the bottom, as falling water and warm air leave it
            const F low=clamp01((F(b+t)-P.y)*F(1/(b+t))), dx=P.x-F(w[0])-sway(P.y,w[3])*F(w[2]*.35), dz=P.z-F(w[1])-sway(P.y,w[3]+2)*F(w[2]*.35);
            f=most(f,F(w[2])*(unit+low*F(.5))-root(dx*dx+dz*dz+F(1e-6))-(mid+fine)*F(.05*w[2]));
        }
        for (const auto& c:cracks_) f=most(f,F(c[2])*(F(.45)+F(.55)*clamp01(P.y*F(1/(b+t))))-planet::size(P.z-F(c[0])-P.x*F(c[1])-sway(P.x*F(12/a),c[3])*F(c[2])));
        return most(f,-P.y-F(t*.5));       // the feet stand in the ground
    }
    /// Shares of rime and clear ice, light in hollows, for the mesh.
    void look(const Vec3<Real>& P, const Real& up, double step, IcebergShape::Look* out) const {
        const Real inner=shell(P.x,most(P.y,Real(0)),n_.span*.5,n_.rise), under=smooth(n_.thick*.5,0,inner); (void)step;
        const Real rime=smooth(-.45,.35,up)*(Real(1)-under*Real(.8));
        for (int l=0;l<kLanes;++l) out[l]={rime[l],(1-rime[l])*(.35f+.65f*under[l]),0.f};
    }
    void box(double step, std::array<int,3>& from, std::array<int,3>& to) const {
        const double w=n_.span*.85+n_.thick*3.4, d=n_.length*.5+n_.thick*2.6; const auto cells=[&](double v) { return int(std::ceil(v/step))+2; };
        from={-cells(w),-cells(n_.thick*.5),-cells(d)}; to={cells(w),cells(top()),cells(d)};
    }
    double at(Vec p, double step=.2) const { const Vec3<Exact> q{Exact(p.x),Exact(p.y),Exact(p.z)}; return solid(q,step).v[0]; }
    /// Metres along `dir` (of length 1) to the ice; below zero: none within `far`, or the eye is in it.
    double hit(Vec eye, Vec dir, double far) const {
        double t=0; for (int i=0;i<400 && t<far;++i) {
            const double f=at(eye+dir*t); if (f<=0) return i ? t : -1; if (f<.02) return t; t+=std::max(f*.45,.02);
        }
        return -1;
    }

private:
    static constexpr int kMost=24; static constexpr std::array<std::uint32_t,3> kNo{};
    VaultNumbers n_; std::vector<std::array<double,4>> wells_, cracks_;      // x, z, radius, phase; z, slant, half width, phase

    /// About metres outside of a half ellipse of half width a and height b.
    template<class F> static F shell(const F& x, const F& y, double a, double b) {
        const F u=x*F(1/a), v=y*F(1/b), k=root(u*u+v*v+F(1e-9)), g=root(u*u*F(1/(a*a))+v*v*F(1/(b*b))+F(1e-12)); return k*(k-F(1))*least(F(1)/g,F(2/std::min(a,b)*a*b));
    }
    template<class F> static F sway(const F& y, double phase) { F u=y*F(.055)+F(phase*.31); u=fract(u)*F(2)-F(1); return u*(F(1)-planet::size(u))*F(4); }
};

} // namespace genesis::planet
