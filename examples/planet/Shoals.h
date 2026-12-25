#pragma once
// A planet under a sea one can wade through for hours: wide shoals knee-deep, worn flat by waves that never stop, of grey silt with low swells, banks and
// the ripples a current leaves, and between them hollows and channels tens of metres deep. globe.json says how deep both are: "shallowM", "deepM". Miller's planet of "Interstellar" (docs/film-planets.md);
// no known body is like it. At the bottom of some hollows there are hot springs with mats of microbes, which the film does not have. No renderer here.
#include "Noise.h"
#include "Tile.h"
#include <memory>
#include <vector>

namespace genesis::planet {

/// Hot springs of planet Miller, invented (docs/film-planets.md), degrees. The first is the one the page flies to (site/films/films.js).
struct Spring { double lat, lon; };
inline constexpr Spring kSprings[]{{16.4,-9.2},{21.7,31.5},{-14.3,12.8},{-27.9,-22.4},{38.2,2.1},{-6.1,-47.3},{4.8,55.6},{-41.5,27.7}};
struct Outlet { double east, north, size; };        // m from the middle of a spring; radius of the mouth
inline constexpr int kOutlets=9;
inline Outlet outletOf(int spring, int k) {
    std::uint32_t h=std::uint32_t(spring*131+k*17+7)*0x9E3779B1u; const auto next=[&] { h=(h^h>>15)*0x2C1B3C6Du+0x6D2B79F5u; return ((h^h>>14)&0xffffff)/16777216.; };
    const double to=k*2.39996+next()*.8, r=k ? 4.1*std::sqrt(k+.3)*(.8+.4*next()) : 0; return {r*std::cos(to),r*std::sin(to),k ? .35+.55*next() : 1.};
}

class Shoals final : public Surface {
public:
    /// land: tells the warmth of the place, nothing else of it is left. depth: of the shoals, deep: of the hollows, metres. silt: linear reflectance of the bed, dry.
    Shoals(std::unique_ptr<Surface> land, double depth, double deep, std::array<double,3> silt) : land_(std::move(land)), depth_(depth), deep_(std::max(deep-depth,0.)), silt_(silt), R_(land_->radius()) {
        for (const auto& s:kSprings) { const Vec up=direction(s.lat,s.lon), east=normalize(cross({0,1,0},up)); springs_.push_back({up,east,cross(up,east)}); } }
    double radius() const override { return R_; }
    double sea() const override { return 0; }
    double water(Vec, double) const override { return 0; }
    double warmth(Vec d) const override { return land_->warmth(d); }
    /// Of a spring: a place so many metres off its middle, a direction.
    Vec at(int spring, double east, double north) const { const Frame& f=springs_[std::size_t(spring)]; return normalize(f.up+f.east*(east/R_)+f.north*(north/R_)); }
    double depth() const { return depth_; }
    double height(Vec d, double step) const override { std::array<Vec,kLanes> all; all.fill(normalize(d)); return form(all,step).height.v[0]; }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override {
        static_assert(kLanes==8); const Exact q=form(d,step).height; for (std::size_t i=0;i<8;++i) h[i]=q.v[i]; }
    void fill(const Tile& t, int n, double* height, Cover* cover) const override {
        const double step=t.side(R_)/n; const int w=n+3, count=w*w; std::array<Vec,kLanes> d;
        for (int k=0;k<count;k+=kLanes) {
            const int m=std::min(kLanes,count-k);
            for (int i=0;i<kLanes;++i) { const int e=k+std::min(i,m-1); d[std::size_t(i)]=t.at(double(e%w-1)/n,double(e/w-1)/n); }
            const Form f=form(d,step);
            for (int i=0;i<m;++i) {
                height[k+i]=f.height.v[i]; Cover& c=cover[k+i]; c={}; const double s=std::clamp(.5+.5*f.tone.v[i],0.,1.); c.sand=std::uint8_t(std::lround(150+90*s)); c.soil=std::uint8_t(255-c.sand); c.wet=255;
                for (std::size_t e=0;e<3;++e) {
                    const double bare=silt_[e]*(.80+.40*s)*(1-.6*f.low[std::size_t(i)]), mat=f.mat[std::size_t(i)]; c.color[e]=std::uint8_t(std::lround(std::sqrt(std::clamp(bare+(f.skin[std::size_t(i)][e]-bare)*mat,0.,1.))*255));
                }
            }
        }
    }

private:
    static constexpr double kShore=.08, kSpread=.06;
    struct Form { Exact height, tone; std::array<double,kLanes> low{}, mat{}; std::array<std::array<double,3>,kLanes> skin{}; };      // low: 1 at the bottom of a hollow, where the finest and darkest silt lies; mat: share and colour of the microbes
    std::unique_ptr<Surface> land_; double depth_, deep_; std::array<double,3> silt_; double R_;
    struct Frame { Vec up, east, north; };
    std::vector<Frame> springs_;
    static double soft(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    /// Colours of the mats by how far the water has cooled: pale where it comes out, then yellow, orange, rust and dark green, as round hot springs on land.
    static std::array<double,3> skin(double t) {
        static constexpr double table[][4]={{0,.62,.60,.52},{.10,.55,.52,.36},{.24,.50,.38,.07},{.44,.44,.19,.03},{.66,.20,.07,.03},{.84,.045,.075,.03},{1,.03,.05,.03}};
        for (int i=1;i<7;++i) if (t<table[i][0] || i==6) { const double k=std::clamp((t-table[i-1][0])/(table[i][0]-table[i-1][0]),0.,1.); std::array<double,3> c; for (int e=0;e<3;++e) c[std::size_t(e)]=table[i-1][e+1]+(table[i][e+1]-table[i-1][e+1])*k; return c; }
        return {};
    }
    static double keep(double size, double step) { return Lattice::ramp(1.6,4,size/step); }        // what this mesh can not show is left out
    Form form(const std::array<Vec,kLanes>& d, double step) const {
        Vec3<Exact> p; for (int k=0;k<kLanes;++k) { const Vec& e=d[std::size_t(k)]; p.x.v[k]=e.x*R_; p.y.v[k]=e.y*R_; p.z.v[k]=e.z*R_; }
        const auto part=[&](int k, double size, std::uint32_t seed, double much) { const double m=much*keep(size,step); return m>0 ? Lattice::bump(Lattice::turned(k,p)*Exact(1/size),seed)*Exact(m) : Exact(0.); };
        const Exact wide=part(0,41000,901u,.55)+part(1,6100,902u,.45), mid=part(2,830,903u,.5)+part(0,170,904u,.35), small=part(1,31,905u,.18)+part(2,7.3,906u,.10);
        // Ripples some decimetres apart, across the way of the waves: long along the meridians.
        Vec3<Exact> q=p; q.y=q.y*Exact(.22); const double fine=keep(.45,step); const Exact ripple=fine>0 ? Lattice::bump(q*Exact(1/.45),907u)*Exact(.035*fine) : Exact(0.);
        // Hollows: a third of the sea. What cuts them is as wide as the swells, so their shores wind.
        const Exact cut=part(1,310000,911u,.55)+part(0,38000,912u,.55)+part(2,5200,913u,.40)+part(1,700,914u,.16)+part(0,95,915u,.05);
        const Exact fuzz=part(2,1.3,916u,.5)+part(0,.37,917u,.45)+part(1,.09,918u,.35);
        // A coarse mesh leaves out the smaller bends of the shores: there it has the mean of what they do, or its tiles would be shallower and lighter than the finer ones beside them.
        double lost=0; for (const auto& [size,much]:{std::pair{310000.,.55},{38000.,.55},{5200.,.40},{700.,.16},{95.,.05}}) { const double k=keep(size,step); lost+=much*much*(1-k*k); }
        const double half=std::sqrt(.21*.21+kSpread*lost);
        Form f; const Exact all=wide*Exact(.5)+mid*Exact(.6)+small; f.tone=wide+mid+small*Exact(1.5);
        for (int k=0;k<kLanes;++k) {
            const double low=std::clamp(.5+(cut.v[k]-kShore-.21)/(2*half),0.,1.); double hollow=low*low*(3-2*low), mound=0;
            for (std::size_t i=0;i<springs_.size();++i) {
                const Vec q=d[std::size_t(k)]-springs_[i].up; const double e=dot(q,springs_[i].east)*R_, n=dot(q,springs_[i].north)*R_, r=std::hypot(e,n); if (dot(d[std::size_t(k)],springs_[i].up)<0 || r>1500) continue;
                hollow=std::max(hollow,1-soft(300,1500,r)); if (r>60 || step>4) continue;
                // One field of warmth of all mouths; its edge is ragged, tongues of it run off with the water.
                double cold=1; for (int o=0;o<kOutlets;++o) { const Outlet w=outletOf(int(i),o); const double far=std::hypot(e-w.east,n-w.north), to=far/(w.size*(7.5+2.5*std::sin(std::atan2(n-w.north,e-w.east)*3+o*1.7))); cold=std::min(cold,to*(1+.30*small.v[k]/.28)+.12*mid.v[k]); mound+=w.size*.45*std::exp(-far*far/(1.7*w.size*w.size)); }
                const double grain=fuzz.v[k]; cold=std::clamp(cold+.16*grain,0.,1.); f.mat[std::size_t(k)]=1-soft(.84,1,cold); f.skin[std::size_t(k)]=skin(cold); for (double& c:f.skin[std::size_t(k)]) c*=1+.45*grain;
                mound+=.05*(1-soft(.5,1,cold))*(grain+.5);        // cushions a hand high
            }
            f.height.v[k]=std::min(-depth_*(1-.55*std::clamp(all.v[k],-1.,1.))+ripple.v[k],-.3*depth_)-deep_*hollow+mound; f.tone.v[k]-=1.2*hollow; f.low[std::size_t(k)]=hollow;
        }
        return f;
    }
};
} // namespace genesis::planet
