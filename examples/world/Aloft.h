#pragma once
// The air over a settlement whose houses hang (src/Grove.h, DwellAloft.h), for those of its people who have wings: where they alight and how they get from one floor to the next.
//   const auto h=aloft::hold(town, work);                 the floor of a hanging house, its walls, its door and the bare boards before it; none: h.half 0
//   aloft::Air air; air.set(perches, trunks, ground, tall);  const auto way=air.way(from, to);        metres of the town: x east, z north, y over the radius of the planet
// A way goes up, round the trunks, over the roofs and down. Nobody flies through a trunk, a house or a hill, and nobody higher than it takes. No renderer: aloft_check.cpp.
#include "AbodePlan.h"
#include <functional>

namespace genesis::world::aloft {
struct Point3 { double x=0, y=0, z=0; };
/// A hanging house as those see it who alight there. In the axes of the house: its floor lies between -half and half both ways, `in` is the middle of the door's sill, `out` the way out of it.
struct Hold { double half=0, floor=0, top=0, in[2]{}, out[2]{1,0}, free=0; };      // free: metres of bare floor before the sill; top: metres of the ridge over the floor
/// One of them where it stands. y: metres of its floor over the radius of the planet; turn: its x against the clock from the east.
struct Perch { double x=0, y=0, z=0, turn=0; Hold hold;
    std::array<double,2> out(double a, double b) const { const double c=std::cos(turn), s=std::sin(turn); return {x+a*c-b*s,z+a*s+b*c}; }
    std::array<double,2> in(double X, double Z) const { const double c=std::cos(turn), s=std::sin(turn); X-=x; Z-=z; return {X*c+Z*s,Z*c-X*s}; }
    bool over(double X, double Z, double more=0) const { const auto p=in(X,Z); return std::max(std::fabs(p[0]),std::fabs(p[1]))<hold.half+more; }
    /// A place on the boards before the door: ahead 0 at the sill .. 1 at the rim, aside -1..1.
    std::array<double,2> landing(double ahead, double aside) const { const double d=hold.free*ahead, a=std::min(.45,hold.free*.35)*aside, m=hold.half-.12; return out(std::clamp(hold.in[0]+hold.out[0]*d-hold.out[1]*a,-m,m),std::clamp(hold.in[1]+hold.out[1]*d+hold.out[0]*a,-m,m)); }
    std::array<double,2> inside() const { return out(hold.in[0]-hold.out[0]*.35,hold.in[1]-hold.out[1]*.35); }
};
struct Post { double x=0, z=0, r=.3; };

inline Hold hold(const mass::Mass& m, const mass::Raised* r) {
    Hold o; const auto h=abode::hung(m,r); if (!(h.floor>0)) return o; o.floor=h.floor; double lo[2]{1e9,1e9}, hi[2]{-1e9,-1e9}; const mass::Leaf* door=nullptr;
    for (const auto& l:r->leaves) { const bool deck=l.out[2]>.99 && std::all_of(l.rim.begin(),l.rim.end(),[&](const auto& p) { return std::fabs(p[2]-h.floor)<.2; }); for (const auto& p:l.rim) { if (deck) o.half=std::max({o.half,double(std::fabs(p[0])),double(std::fabs(p[1]))}); else { o.top=std::max(o.top,double(p[2])-h.floor); for (std::size_t a=0;a<2;++a) { lo[a]=std::min(lo[a],double(p[a])); hi[a]=std::max(hi[a],double(p[a])); } } } if (l.moves && !door) door=&l; }
    for (const auto& p:r->poles) o.top=std::max({o.top,double(p.a[2])-h.floor,double(p.b[2])-h.floor}); if (o.half<=0) return o;
    const auto rim=[&](const double at[2], const double w[2]) { double d=1e9; for (int a=0;a<2;++a) if (std::fabs(w[a])>1e-6) d=std::min(d,((w[a]>0 ? o.half : -o.half)-at[a])/w[a]); return std::max(d,0.); };
    if (door) { double low=1e9, n=0; for (const auto& p:door->rim) low=std::min(low,double(p[2])); for (const auto& p:door->rim) if (p[2]<low+.1) { o.in[0]+=p[0]; o.in[1]+=p[1]; ++n; } o.in[0]/=n; o.in[1]/=n; const double l=std::hypot(door->out[0],door->out[1]); if (l>1e-3) { o.out[0]=door->out[0]/l; o.out[1]=door->out[1]/l; } else { const double k=std::max(std::hypot(o.in[0],o.in[1]),1e-6); o.out[0]=o.in[0]/k; o.out[1]=o.in[1]/k; } }
    else for (const auto& w:r->skin.ways) if (!(w.what&1)) { o.in[0]=w.at[0]; o.in[1]=w.at[1]; const double l=std::hypot(w.out[0],w.out[1]); if (l>1e-3) { o.out[0]=w.out[0]/l; o.out[1]=w.out[1]/l; } door=r->leaves.data(); break; }
    if (!door && hi[0]>lo[0]) { double best=-1; for (int k=0;k<4;++k) { const std::size_t a=std::size_t(k&1); const double e=k&2 ? -1 : 1, wide=o.half-(e>0 ? hi[a] : -lo[a]); if (wide<=best) continue; best=wide; o.out[a]=e; o.out[1-a]=0; o.in[a]=e>0 ? hi[a] : lo[a]; o.in[1-a]=(lo[1-a]+hi[1-a])/2; } }      // nobody said where the door is: where the most room is before a wall
    o.free=rim(o.in,o.out); return o;
}
inline Hold hold(const abode::Town& t, std::size_t mass) { return mass<t.masses.size() ? hold(t.masses[mass],mass<t.raised.size() ? &t.raised[mass] : nullptr) : Hold{}; }

/// Metres a second at which a body on wings goes from place to place: twice the wind it makes when it hangs in the air, there it spends about the least for a metre. Its wings sweep a disc as wide as it is tall for every pair.
inline double speed(double massKg, double heightM, int pairs, double gravityMs2, double airKg) { if (pairs<=0 || !(massKg>0) || !(heightM>0)) return 0; const double area=pairs*.785*heightM*heightM; return std::clamp(2*std::sqrt(massKg*gravityMs2/(2*std::max(airKg,.05)*area)),1.5,16.); }

class Air {
public:
    using Ground=std::function<double(double x, double z)>;      // metres over the radius
    void set(std::vector<Perch> perches, std::vector<Post> posts, Ground ground, double tall) { perches_=std::move(perches); posts_=std::move(posts); ground_=std::move(ground); tall_=tall; }
    template<class F> void level(const F& f) { for (auto& p:perches_) if (const double y=f(p);std::isfinite(y)) p.y=y; }
    bool any() const { return !perches_.empty(); }
    const std::vector<Perch>& perches() const { return perches_; }
    double ground(double x, double z) const { const double h=ground_ ? ground_(x,z) : 0; return std::isfinite(h) ? h : 0; }
    /// The house over whose floor the place is, -1: none.
    int perch(double x, double z) const { for (std::size_t i=0;i<perches_.size();++i) if (perches_[i].over(x,z)) return int(i); return -1; }
    /// Where the feet are that stand there.
    double floor(double x, double z) const { const int p=perch(x,z); return p<0 ? ground(x,z) : perches_[std::size_t(p)].y; }
    /// Room that a body needs to the bark of a trunk: its wings reach as far as it is tall.
    double room() const { return 1.05*tall_; }
    /// The way through the air, a point every half metre or so. high: of its own over what it must, so that not all go in one layer.
    std::vector<Point3> way(Point3 a, Point3 b, double high=0) const {
        std::vector<std::array<double,2>> line{{a.x,a.z}}; round(line,{a.x,a.z},{b.x,b.z},0); std::vector<Point3> o; const double step=.5;
        for (std::size_t i=0;i+1<line.size();++i) { const double l=std::hypot(line[i+1][0]-line[i][0],line[i+1][1]-line[i][1]); const int n=std::max(1,int(std::ceil(l/step))); for (int k=i ? 1 : 0;k<=n;++k) o.push_back({line[i][0]+(line[i+1][0]-line[i][0])*k/n,0,line[i][1]+(line[i+1][1]-line[i][1])*k/n}); }
        for (int turn=0;turn<6;++turn) { auto q=o; for (std::size_t i=1;i+1<o.size();++i) { const Point3 m{(o[i-1].x+o[i].x*2+o[i+1].x)/4,0,(o[i-1].z+o[i].z*2+o[i+1].z)/4}; if (clear(m.x,m.z)>=std::min(0.,clear(o[i].x,o[i].z))) q[i]=m; } o=std::move(q); }      // no corners
        // What it must be over: the ground, and whatever house lies under it. Before that much is reached nobody goes on, and it is held no longer than it is needed.
        const std::size_t n=o.size(); std::vector<double> need(n); const double over=.6*tall_, steep=1.1; for (std::size_t i=0;i<n;++i) { double h=ground(o[i].x,o[i].z)+1.2*tall_+high; for (const auto& p:perches_) if (std::hypot(p.x-o[i].x,p.z-o[i].z)<1.5*p.hold.half+room()) { const auto q=p.in(o[i].x,o[i].z); const double out=std::max(std::fabs(q[0]),std::fabs(q[1])); if (out<p.hold.half+.6*tall_) h=std::max(h,p.y+(walls(p,q) ? p.hold.top : 0)+over); } need[i]=h; }
        need[0]=std::max(a.y+.3*tall_,need[0]*(perch(a.x,a.z)<0 ? 0 : 1)); need[n-1]=std::max(b.y+.3*tall_,need[n-1]*(perch(b.x,b.z)<0 ? 0 : 1)); for (std::size_t i=1;i<n;++i) need[i]=std::max(need[i],need[i-1]-steep*step); for (std::size_t i=n-1;i-->0;) need[i]=std::max(need[i],need[i+1]-steep*step); for (std::size_t i=0;i<n;++i) o[i].y=need[i];
        std::vector<Point3> all; const auto up=[&](Point3 from, Point3 to) { const int m=std::max(1,int(std::ceil(std::fabs(to.y-from.y)/step))); for (int k=0;k<m;++k) all.push_back({from.x+(to.x-from.x)*k/m,from.y+(to.y-from.y)*k/m,from.z+(to.z-from.z)*k/m}); }; up(a,o.front()); all.insert(all.end(),o.begin(),o.end()-1); up(o.back(),b); all.push_back(b); return all;
    }
    /// Metres that are left beside the nearest trunk, below 0: too near.
    double clear(double x, double z) const { double d=1e9; for (const auto& p:posts_) d=std::min(d,std::hypot(p.x-x,p.z-z)-p.r-room()); return d; }
private:
    /// Over the walls and not over the bare boards before the door.
    static bool walls(const Perch& p, std::array<double,2> q) { const auto& h=p.hold; const double a=(q[0]-h.in[0])*h.out[0]+(q[1]-h.in[1])*h.out[1]; return a<.25; }
    void round(std::vector<std::array<double,2>>& line, std::array<double,2> a, std::array<double,2> b, int depth) const {
        const double dx=b[0]-a[0], dz=b[1]-a[1], l=std::hypot(dx,dz); const Post* worst=nullptr; double deep=.02, side=0, at=0; if (depth<8 && l>1e-6) for (const auto& p:posts_) { const double u=((p.x-a[0])*dx+(p.z-a[1])*dz)/l; if (u<.3 || u>l-.3) continue; const double s=((p.x-a[0])*dz-(p.z-a[1])*dx)/l, in=p.r+room()-std::fabs(s); if (in>deep) { deep=in; worst=&p; side=s>0 ? -1 : 1; at=u; } }
        if (!worst) { line.push_back(b); return; } (void)at; const double r=worst->r+room()*1.12; const std::array<double,2> m{worst->x+dz/l*side*r,worst->z-dx/l*side*r}; round(line,a,m,depth+1); round(line,m,b,depth+1);
    }
    std::vector<Perch> perches_; std::vector<Post> posts_; Ground ground_; double tall_=1;
};
} // namespace genesis::world::aloft
