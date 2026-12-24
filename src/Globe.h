#pragma once
// GENESIS globe: the whole planet as maps, from its own numbers, to be seen from orbit and flown
// down to the ground (examples/atlas/orbit.js draws them; docs/globe.md).
//
// The model knows how much sea a planet has, how warm and wet every latitude is, what its ground
// is made of and what grows there. It does not know where the continents of an exoplanet lie:
// nobody does. So the placement is drawn from a seed and everything else follows from the planet:
//
//   relief     water-lubricated rocky planets get moving plates: continents, collision belts,
//              ridges, trenches, volcano chains; dry ones a single plate: old highlands, lava
//              plains, shield volcanoes, rifts. Heights scale as 1/g (rock strength), as in Biome.h
//   rivers     where rain falls the belts are cut by rivers: stream-power erosion
//              dh/dt = U - K A^m S (Howard 1994; implicit solver of Braun & Willett 2013), with
//              the drainage area weighted by the model's rain
//   craters    kept where neither rain nor thick air wipes them: depth 1.04 D^0.3 km on the Moon
//              (Pike 1977), scaled by gravity; numbers fall as D^-2
//   sea        fills the lowest ground until it covers the model's ocean share exactly
//   climate    the latitude bands of Biome.h (rings around the substellar point on a locked
//              planet), cooled with height; moisture is carried by the circulation cells' winds
//              from the sea inland, rains out on slopes and leaves deserts in their lee
//   ice, life  ice where the warm month stays frozen; trees and grass from warmth and rain, only
//              if the planet's stage has plants; bare ground keeps the colour of its minerals
//   clouds     noise carried along the planet's own winds: jets, cyclones where rotation makes
//              them, showers over warm wet seas, a deck over the day side of a locked wet planet
//
// Measured relief (Earth) can replace the drawn one; the climate, life and clouds stay the model's.
//
// Presentation only: nothing here feeds the simulation. Doubles and floats with +, -, *, / and
// sqrt and the portable functions of DetMath.h; the result does not depend on the thread count.
#include "Biome.h"
#include "DetMath.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <queue>
#include <string>
#include <thread>
#include <vector>

namespace aiverse::genesis::globe {
using I=std::int64_t;

struct Input {
    biome::Planet planet;
    std::uint64_t seed=1;
    bool rocky=true;             // false: a deep envelope, no ground to draw
    bool plants=true;            // plants grow (stage plants or animals)
    bool landPlants=true;
    bool liquidWater=true;
    bool overcast=false;         // a planet-wide cloud deck (Venus)
    double ageGyr=4.57;
    double radiusKm=6371;
    double waterOceans=1;
    double cloudCover=-1;        // share of the sky under cloud (of the day side on a locked planet); below 0: from the rain
    double sandSea=0;            // share of a dry planet that lies under one sea of sand; rock stands out of it as islands. 0: sand gathers in patches
    double storms=0;             // share of the sky of a dry planet under storms of sand; 0: none
    // Posed by whoever makes a planet up; 1 is what the model gives.
    double rise=1;               // heights of mountains
    double cratering=1;          // how many craters
    double volcanoes=1;          // how many volcanoes; more than 1 also buries craters
    int width=2048;              // equirectangular, height = width / 2
    std::vector<float> relief;   // measured heights above sea level, metres, width x width/2; empty: drawn
};

struct Maps {
    int w=0, h=0;
    std::vector<float> height;               // metres above sea level (above the mean ground on a dry planet)
    std::vector<float> temperature;          // annual mean, C, at the ground
    std::vector<float> warm;                 // warmest month, C, at the ground
    std::vector<float> rain;                 // mm a year
    std::vector<float> trees, grass, ice;    // shares, 0..1
    std::vector<float> sand;                 // loose fines: dunes and dust, 0..1
    std::vector<float> tone;                 // slow variation of the ground's colour, 0..1
    std::vector<float> cloud, cirrus;        // opacity 0..1
    // The same sky as a layer with a thickness, for a renderer that draws clouds as bodies; empty without separate clouds.
    std::vector<float> cloudAmount;          // 0..1, the edge of a cloud at .2
    std::vector<float> cloudVeil;            // cirrus, 0..1
    std::vector<float> cloudTop;             // how high the clouds of the place reach, share of the layer 0..1
    double cloudWindMS=0;                    // wind that carries the clouds, m/s; it turns with every circulation cell
    int cloudCells=0;                        // circulation cells in a hemisphere, 0 on a locked planet
    bool sandStorms=false;                   // the layer is no cloud but sand carried by the wind, from the ground up
    double cloudBaseM=1000, cloudTopM=11000; // the layer: where rising air condenses, where it stops (tropopause)
    double sandLine=0;                       // the shore of the sea of sand, metres; 0: there is none
    float low=0, high=0;                     // height range
    double oceanShare=0, cloudShare=0, iceShare=0, treeShare=0;
    bool plates=false;
    bool shell=false;                        // the whole sea is frozen for good: its ice is the ground
    int craters=0;
};

namespace detail {
struct V { double x=0,y=0,z=0; };
inline V operator+(V a,V b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline V operator-(V a,V b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline V operator*(V a,double s) { return {a.x*s,a.y*s,a.z*s}; }
inline double dot(V a,V b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline V cross(V a,V b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline V unit(V a) { const double l=std::sqrt(dot(a,a)); return l>0 ? a*(1/l) : V{0,1,0}; }
inline double clamp01(double v) { return v<0 ? 0 : v>1 ? 1 : v; }
inline double smooth(double a,double b,double v) { const double t=clamp01((v-a)/(b-a)); return t*t*(3-2*t); }
inline double mix(double a,double b,double t) { return a+(b-a)*t; }
inline double sq(double v) { return v*v; }

inline std::uint32_t hash(std::uint32_t x,std::uint32_t y,std::uint32_t z,std::uint32_t s) {
    std::uint32_t h=s*0x9E3779B1u;
    h=(h^x)*0x85EBCA77u; h^=h>>15;
    h=(h^y)*0xC2B2AE3Du; h^=h>>13;
    h=(h^z)*0x27D4EB2Fu; h^=h>>16;
    return h*0x165667B1u^(h>>11);
}
struct Random {
    std::uint64_t s;
    std::uint64_t next() {
        std::uint64_t z=(s+=0x9E3779B97F4A7C15ull);
        z=(z^(z>>30))*0xBF58476D1CE4E5B9ull; z=(z^(z>>27))*0x94D049BB133111EBull;
        return z^(z>>31);
    }
    double u() { return double(next()>>11)*(1.0/9007199254740992.0); }
    V sphere() {
        const double z=2*u()-1, a=2*dmath::detail::kPi*u(), r=std::sqrt(std::max(0.0,1-z*z));
        return {r*dmath::cos(a),z,r*dmath::sin(a)};
    }
};
// Gradient noise in three dimensions, about -1..1.
inline double noise(V p,std::uint32_t seed) {
    const double fx=std::floor(p.x), fy=std::floor(p.y), fz=std::floor(p.z);
    const auto ix=std::uint32_t(std::int32_t(fx)), iy=std::uint32_t(std::int32_t(fy)), iz=std::uint32_t(std::int32_t(fz));
    const double x=p.x-fx, y=p.y-fy, z=p.z-fz;
    const auto fade=[](double t) { return t*t*t*(t*(t*6-15)+10); };
    const double u=fade(x), v=fade(y), w=fade(z);
    double c[8];
    for (int k=0;k<8;++k) {
        const int dx=k&1, dy=(k>>1)&1, dz=k>>2;
        const std::uint32_t h=hash(ix+std::uint32_t(dx),iy+std::uint32_t(dy),iz+std::uint32_t(dz),seed);
        const double gx=double(h&1023)/511.5-1, gy=double((h>>10)&1023)/511.5-1, gz=double((h>>20)&1023)/511.5-1;
        c[k]=gx*(x-dx)+gy*(y-dy)+gz*(z-dz);
    }
    const double a=mix(mix(c[0],c[1],u),mix(c[2],c[3],u),v), b=mix(mix(c[4],c[5],u),mix(c[6],c[7],u),v);
    return mix(a,b,w)*1.5;
}
inline double fbm(V p,int octaves,std::uint32_t seed,double gain=.5) {
    double a=1, s=0, n=0;
    for (int i=0;i<octaves;++i) { s+=a*noise(p,seed+std::uint32_t(i)*101u); n+=a; a*=gain; p=p*2.03+V{11.7,-5.3,3.1}; }
    return s/n;
}
inline double ridged(V p,int octaves,std::uint32_t seed) {
    double a=1, s=0, n=0, prev=1;
    for (int i=0;i<octaves;++i) {
        double r=1-std::abs(noise(p,seed+std::uint32_t(i)*131u))*1.7;
        r=std::max(r,0.0); r*=r;
        s+=a*r*prev; n+=a; prev=clamp01(r*1.4); a*=.5; p=p*2.07+V{-3.7,9.1,5.5};
    }
    return s/n;
}
template<class F> inline void rows(int n,F f) {
#if defined(__EMSCRIPTEN__) && !defined(__EMSCRIPTEN_PTHREADS__)
    for (int y=0;y<n;++y) f(y);              // a page without shared memory has no threads
#else
    const int t=std::clamp(int(std::thread::hardware_concurrency()),1,16);
    if (t==1) { for (int y=0;y<n;++y) f(y); return; }
    std::vector<std::thread> pool;
    for (int k=0;k<t;++k) pool.emplace_back([&,k] { for (int y=k;y<n;y+=t) f(y); });
    for (auto& q:pool) q.join();
#endif
}
// The grid: pixel centres, x from longitude -180, y from the north pole; +Y north, longitude 0 at +X, east towards -Z.
struct Grid {
    int w, h;
    std::vector<double> sinLat, cosLat, sinLon, cosLon;
    explicit Grid(int width): w(width), h(width/2), sinLat(std::size_t(h)), cosLat(std::size_t(h)), sinLon(std::size_t(w)), cosLon(std::size_t(w)) {
        for (int y=0;y<h;++y) {
            const double a=dmath::detail::kPi*(.5-(y+.5)/h);
            sinLat[std::size_t(y)]=dmath::sin(a); cosLat[std::size_t(y)]=dmath::cos(a);
        }
        for (int x=0;x<w;++x) {
            const double a=2*dmath::detail::kPi*((x+.5)/w-.5);
            sinLon[std::size_t(x)]=dmath::sin(a); cosLon[std::size_t(x)]=dmath::cos(a);
        }
    }
    std::size_t at(int x,int y) const { return std::size_t(y)*std::size_t(w)+std::size_t(x); }
    V dir(int x,int y) const {
        const auto X=std::size_t(x), Y=std::size_t(y);
        return {cosLat[Y]*cosLon[X],sinLat[Y],-cosLat[Y]*sinLon[X]};
    }
    // Pixel coordinates of a direction (fractions of pixels, x wraps).
    void uv(V d,double& x,double& y) const {
        const double lon=dmath::atan2(-d.z,d.x), lat=dmath::atan2(d.y,std::sqrt(d.x*d.x+d.z*d.z));
        x=(lon/(2*dmath::detail::kPi)+.5)*w-.5; y=(.5-lat/dmath::detail::kPi)*h-.5;
    }
    float sample(const std::vector<float>& f,double x,double y) const {
        y=std::clamp(y,0.0,double(h-1));
        const double fx=std::floor(x), fy=std::floor(y);
        const int x0=((int(fx)%w)+w)%w, x1=(x0+1)%w, y0=int(fy), y1=std::min(y0+1,h-1);
        const float tx=float(x-fx), ty=float(y-fy);
        const float a=f[at(x0,y0)]*(1-tx)+f[at(x1,y0)]*tx, b=f[at(x0,y1)]*(1-tx)+f[at(x1,y1)]*tx;
        return a*(1-ty)+b*ty;
    }
};
inline std::vector<float> resize(const std::vector<float>& f,const Grid& a,const Grid& b) {
    std::vector<float> out(std::size_t(b.w)*std::size_t(b.h));
    rows(b.h,[&](int y) { for (int x=0;x<b.w;++x) out[b.at(x,y)]=a.sample(f,(x+.5)*a.w/b.w-.5,(y+.5)*a.h/b.h-.5); });
    return out;
}
// Separable blur, wider in longitude towards the poles (a constant width in kilometres).
inline void blur(std::vector<float>& f,const Grid& g,double pixels) {
    if (pixels<.5) return;
    std::vector<float> t(f.size());
    for (int pass=0;pass<2;++pass) {
        rows(g.h,[&](int y) {
            const int r=std::min(int(pixels/std::max(g.cosLat[std::size_t(y)],.02)+.5),g.w/2-1);
            double s=0;
            for (int k=-r;k<=r;++k) s+=f[g.at((k+g.w)%g.w,y)];
            for (int x=0;x<g.w;++x) {
                t[g.at(x,y)]=float(s/(2*r+1));
                s+=f[g.at((x+r+1)%g.w,y)]-double(f[g.at((x-r+g.w)%g.w,y)]);
            }
        });
        const int r=std::max(int(pixels+.5),1);
        rows(g.w,[&](int x) {
            double s=0;
            for (int k=-r;k<=r;++k) s+=t[g.at(x,std::clamp(k,0,g.h-1))];
            for (int y=0;y<g.h;++y) {
                f[g.at(x,y)]=float(s/(2*r+1));
                s+=t[g.at(x,std::min(y+r+1,g.h-1))]-double(t[g.at(x,std::max(y-r,0))]);
            }
        });
    }
}
// The height below which `share` of the sphere lies.
inline double level(const std::vector<float>& h,const Grid& g,double share) {
    float lo=h[0], hi=h[0];
    for (float v:h) { lo=std::min(lo,v); hi=std::max(hi,v); }
    const int n=16384;
    std::vector<double> bin(std::size_t(n),0.0);
    double total=0;
    for (int y=0;y<g.h;++y) for (int x=0;x<g.w;++x) {
        const double c=g.cosLat[std::size_t(y)];
        bin[std::size_t(std::min(int((h[g.at(x,y)]-lo)/std::max(hi-lo,1e-6f)*n),n-1))]+=c; total+=c;
    }
    double s=0;
    for (int i=0;i<n;++i) {
        if (s+bin[std::size_t(i)]>=share*total) return lo+(hi-lo)*(i+(share*total-s)/std::max(bin[std::size_t(i)],1e-12))/n;
        s+=bin[std::size_t(i)];
    }
    return hi;
}

// Rivers: drains every cell to the sea and lowers the ground by the stream-power law, `steps` implicit
// steps. h in metres, uplift in metres per step, wet: relative rain.
inline void rivers(std::vector<float>& h,const std::vector<float>& uplift,const std::vector<float>& wet,const Grid& g,
                   double radiusKm,double k,int steps) {
    const std::size_t n=h.size();
    const double cell=2*dmath::detail::kPi*radiusKm/g.w;              // km at the equator
    std::vector<std::int32_t> to(n), order; order.reserve(n);
    std::vector<float> run(n), fill(n);
    std::vector<double> area(n);
    for (int step=0;step<steps;++step) {
        // Priority flood (Barnes et al. 2014) from the sea: receivers, a filled surface and an upstream order.
        std::fill(to.begin(),to.end(),-1); order.clear();
        std::vector<char> seen(n,0);
        using Node=std::pair<float,std::int32_t>;
        std::priority_queue<Node,std::vector<Node>,std::greater<Node>> q;
        for (std::size_t i=0;i<n;++i) if (h[i]<=0) seen[i]=1;
        if (std::find(seen.begin(),seen.end(),1)==seen.end()) seen[std::size_t(std::min_element(h.begin(),h.end())-h.begin())]=1;
        for (int y=0;y<g.h;++y) for (int x=0;x<g.w;++x) if (seen[g.at(x,y)]) {
            bool edge=false;
            for (int d=0;d<4 && !edge;++d) {
                const int yy=y+(d==0)-(d==1), xx=(x+(d==2)-(d==3)+g.w)%g.w;
                edge=yy>=0 && yy<g.h && !seen[g.at(xx,yy)];
            }
            if (edge) q.push({h[g.at(x,y)],std::int32_t(g.at(x,y))});
        }
        while (!q.empty()) {
            const auto [z,i]=q.top(); q.pop();
            const int x=int(i%g.w), y=int(i/g.w);
            if (to[std::size_t(i)]>=0) order.push_back(i);
            for (int dy=-1;dy<=1;++dy) for (int dx=-1;dx<=1;++dx) if (dx || dy) {
                const int yy=y+dy;
                if (yy<0 || yy>=g.h) continue;
                const auto j=g.at((x+dx+g.w)%g.w,yy);
                if (seen[j]) continue;
                seen[j]=1; to[j]=i;
                const double cx=cell*std::max(g.cosLat[std::size_t(y)],.02);
                run[j]=float(std::sqrt(sq(dx*cx)+sq(dy*cell)));
                fill[j]=std::max(h[j],z+.05f);
                q.push({fill[j],std::int32_t(j)});
            }
        }
        for (std::size_t i=0;i<n;++i) area[i]=cell*cell*std::max(g.cosLat[i/std::size_t(g.w)],.02)*wet[i];
        for (std::size_t i=order.size();i-->0;) area[std::size_t(to[std::size_t(order[i])])]+=area[std::size_t(order[i])];
        for (const auto i32:order) {
            const auto i=std::size_t(i32), r=std::size_t(to[i]);
            const double base=std::max(h[r],0.f), top=std::max(h[i],fill[i]*.35f+h[i]*.65f)+uplift[i];
            const double f=k*std::sqrt(area[i])/std::max(run[i],1.f);
            h[i]=float(std::max((top+f*base)/(1+f),base+.02));
        }
    }
}

struct Plate { V centre, pole; double weight, speed, land; };
} // namespace detail

/// Whether the sea of a planet is frozen for good and covers most of it.
inline bool frozenOver(const Input& in) { const auto& e=in.planet.env; return in.rocky && !in.liquidWater && in.relief.empty() && e.ocean_permille>=500 && e.temperature_C< -40; }

inline Maps make(const Input& in) {
    using namespace detail;
    const auto& e=in.planet.env;
    const Grid G(in.width);
    Maps m; m.w=G.w; m.h=G.h;
    const std::size_t N=std::size_t(G.w)*std::size_t(G.h);
    const double g=std::clamp(double(e.gravity_mg)/1000,.1,5.0), R=in.radiusKm;
    // Frozen water of a planet that never thaws lies where it is coldest (the caps of Mars), unless there
    // is enough of it to stay an ice-covered sea.
    const double water0=std::clamp(double(e.ocean_permille)/1000,0.0,1.0);
    const bool caps=!in.liquidWater && water0<.5;
    const double air=double(e.pressure_Pa)/101325;
    // A small world without air: too little heat for volcanoes and rifts, too small for the heights of a planet. Water frozen all
    // over it is no sea but its crust, as hard as rock in that cold, and keeps craters.
    const bool moon=in.rocky && air<.003 && (R<1900 || g<.25);
    // The sea of a cold planet frozen to its bed or for kilometres down is its crust too: a white shell with ridges and cracks, under air as well.
    m.shell=!moon && frozenOver(in);
    const double sea=caps || m.shell || (moon && !in.liquidWater) ? 0 : water0;
    const bool wetGround=in.liquidWater && e.rain_mm>20;
    const auto seed=std::uint32_t(in.seed^(in.seed>>32));
    Random rnd{in.seed*0x2545F4914F6CDD1Dull+7};
    const auto cells=biome::atlas(in.planet);
    const bool locked=cells.climate.locked;

    // ---- relief -------------------------------------------------------------------------
    m.plates=in.rocky && in.waterOceans>.05 && in.liquidWater;
    const Grid C(in.width/2);
    const std::size_t NC=std::size_t(C.w)*std::size_t(C.h);
    const double relief=in.rise/g, shape=std::min(1/g,2.2)*in.rise;
    std::vector<float> h;
    const bool measured=in.relief.size()==N;
    if (measured) h=in.relief;
    else if (!in.rocky) h.assign(N,0.f);
    else if (m.plates) {
        std::vector<Plate> plates;
        const int count=std::clamp(int(11*std::sqrt(R/6371)*std::sqrt(R/6371)+rnd.u()*5),7,28);
        const double landShare=1-sea;
        for (int i=0;i<count;++i) {
            Plate p;
            p.centre=rnd.sphere();
            for (int tries=0;tries<20;++tries) {            // plates keep apart
                double nearest=9;
                for (const auto& o:plates) nearest=std::min(nearest,dot(o.centre-p.centre,o.centre-p.centre));
                if (nearest>.35) break;
                p.centre=rnd.sphere();
            }
            p.pole=rnd.sphere(); p.speed=.4+rnd.u()*.6; p.weight=(rnd.u()-.5)*.35;
            p.land=rnd.u()<.25+.65*landShare ? .35+.5*rnd.u() : -.55-.35*rnd.u();
            plates.push_back(p);
        }
        std::vector<float> base(NC), up(NC), none(NC,1.f), crust(NC), gaps(NC), pushes(NC);
        const auto warpAt=[&](V d) { return V{fbm(d*2.1,5,seed+1),fbm(d*2.1,5,seed+2),fbm(d*2.1,5,seed+3)}; };
        rows(C.h,[&](int y) { for (int x=0;x<C.w;++x) {
            const V d=C.dir(x,y), warp=warpAt(d);
            // Boundaries wander: the plate map is looked up through a warp.
            const V p=unit(d+warp*.42);
            int a=0,b=0; double da=99, db=99;
            for (int i=0;i<count;++i) {
                const V q=p-plates[std::size_t(i)].centre;
                const double s=std::sqrt(dot(q,q))+plates[std::size_t(i)].weight;
                if (s<da) { b=a; db=da; a=i; da=s; } else if (s<db) { b=i; db=s; }
            }
            const Plate& A=plates[std::size_t(a)], &B=plates[std::size_t(b)];
            const double gap=(db-da)*R/2;                       // km from the boundary, about
            const V drift=cross(A.pole,p)*A.speed-cross(B.pole,p)*B.speed;
            const auto i=C.at(x,y);
            gaps[i]=float(gap); pushes[i]=float(dot(drift,unit(B.centre-A.centre)));   // >0 closing
            // Continental crust: the plate's cargo, broken up by its own noise.
            const double shape=fbm(d*1.55+warp*.55,7,seed+11,.54);
            crust[i]=float(mix((A.land+B.land)/2,A.land,.5+.5*smooth(0,900,gap))*.62+shape*1.15);
        } });
        // As much continent as the sea leaves dry, and its drowned shelves.
        const float shore=float(level(crust,C,std::clamp(sea*.93,.0,.985)));
        rows(C.h,[&](int y) { for (int x=0;x<C.w;++x) {
            const V d=C.dir(x,y), warp=warpAt(d);
            const double gap=gaps[C.at(x,y)], push=pushes[C.at(x,y)], c=crust[C.at(x,y)]-shore;
            const double land=smooth(-.22,.28,c);
            // Belts where plates close, rifts and ridges where they part.
            const double along=.45+.9*clamp01(.5+fbm(d*3.1,3,seed+21));
            const double wide=260+240*clamp01(.5+fbm(d*2.7,3,seed+22));   // the Andes to Tibet
            const double belt=std::max(push,0.0)*along*(sq(1/(1+sq(gap/wide)))+.4*sq(1/(1+sq(gap/(wide*2.6)))));
            const double old=smooth(.5,.8,.5+.5*fbm(d*2.3+warp,4,seed+31))*.22;    // worn ranges of old collisions
            const double peaks=.35+.9*ridged(d*7.0+warp*1.6,5,seed+41);
            double z=mix(-4300,420,land)+c*380;
            z+=mix(.35,1.0,land)*belt*peaks*5200*relief;
            z+=land*old*peaks*3000*relief;
            const double open=std::max(-push,0.0);
            z+=open*(1-land)*1700*relief/(1+sq(gap/420));       // mid-ocean ridge
            z-=open*land*1100*relief/(1+sq(gap/70));            // rift valley
            z-=std::max(push,0.0)*(1-land)*3200*relief*smooth(170,20,std::abs(gap-60));   // trench
            const double coast=1-smooth(0,.16,std::abs(c-.02));
            z+=(fbm(d*9.0,6,seed+51)*260+fbm(d*22.0,4,seed+52)*120*coast)*relief;
            base[C.at(x,y)]=float(z);
            up[C.at(x,y)]=float((belt+old*.6)*land*peaks);
        } });
        // Hotspots: chains of shield volcanoes trailing across their plate. The plume pulses and the plate turns, so they
        // stand at uneven distances, off the line, large and small, some grown together.
        Random odd{seed+77};
        const int hotspots=std::clamp(int(9*in.volcanoes+.5),0,40);
        for (int i=0;i<hotspots;++i) {
            const V c=rnd.sphere(), way=unit(cross(rnd.sphere(),c));
            const double tall=(4200+rnd.u()*4200)*relief;
            const int chain=3+int(rnd.u()*6);
            struct Shield { V at; double tall, wide; };
            std::vector<Shield> shields;
            const V side=cross(c,way);
            double along=0, off=0;
            for (int k=0;k<chain;++k) {
                const double big=.45+.75*odd.u();
                shields.push_back({unit(c+way*along+side*off),tall*(1-k*.13)*big,(95.0-k*7)*(.55+.6*big)});
                along+=.010+.036*odd.u(); off+=(odd.u()-.5)*.022+.004*k*(i%2 ? 1 : -1);
            }
            rows(C.h,[&](int y) { for (int x=0;x<C.w;++x) {
                const V d=C.dir(x,y);
                if (dot(d,c)<.92) continue;
                double add=0;
                for (int k=0;k<chain;++k) {
                    const Shield& s=shields[std::size_t(k)];
                    const V q=s.at-d;
                    const double near=std::sqrt(dot(q,q))*R/s.wide;
                    if (near>1.5) continue;
                    const double r=near*(1+.28*fbm(d*70.0,3,seed+78));
                    add=std::max(add,s.tall*std::max(0.0,1-r)*(1-.4*r));
                }
                base[C.at(x,y)]+=float(add);
            } });
        }
        const double s0=level(base,C,sea);
        for (auto& z:base) z-=float(s0);
        // Rain cuts the belts; without rain they stay raw.
        if (wetGround) {
            const double wetK=std::sqrt(std::clamp(double(e.rain_mm)/900,.05,3.0));
            for (auto& u:up) u*=float(170*relief);
            rivers(base,up,none,C,R,.0125*wetK,14);
        }
        h=resize(base,C,G);
        std::vector<float> fine(N), flat(N,0.f), wet(N,1.f);
        rows(G.h,[&](int y) { for (int x=0;x<G.w;++x) {
            const V d=G.dir(x,y);
            const float z=h[G.at(x,y)];
            const double rough=smooth(150,2600*relief,z);
            const double r=ridged(d*26.0,5,seed+61)-.45, f=fbm(d*31.0,5,seed+62);
            fine[G.at(x,y)]=float(z+(z>0 ? rough*r*900*relief+f*(40+rough*260)*relief : f*90*relief));
            if (z>0 && fine[G.at(x,y)]<1) fine[G.at(x,y)]=1;
        } });
        h=fine;
        if (wetGround) rivers(h,flat,wet,G,R,.012,5);
    } else {
        // One plate: an old cratered crust, half of it flooded by lava, and volcanoes that stay in place.
        const V low=rnd.sphere();
        // The craters make the relief of a moon: 20 km from the deepest to the highest on one as large as ours, 9 km on one of 200 km, like Mimas.
        const double span=moon ? .012*dmath::exp(.6*dmath::log(1737/R))*R*1000*in.rise : m.shell ? 1800*in.rise : 0;      // ice flows: the mountains of a shell are low
        const int shields=moon || m.shell ? 0 : std::clamp(int((air>10 ? 34 : 7)*in.volcanoes+.5),0,90);
        std::vector<std::array<double,3>> size; std::vector<V> where;
        const V hot=unit(cross(low,rnd.sphere()));
        for (int i=0;i<shields;++i) {
            where.push_back(air>10 ? rnd.sphere() : unit(hot+rnd.sphere()*.34));
            const double r=air>10 ? 120+rnd.u()*260 : 150+rnd.u()*170;
            size.push_back({r,(air>10 ? 900+rnd.u()*2600 : 4200+rnd.u()*2900)*std::min(1/g,2.7)*in.rise,r*(.10+.07*rnd.u())});
        }
        h.assign(N,0.f);
        std::vector<float> rough(N);
        rows(G.h,[&](int y) { for (int x=0;x<G.w;++x) {
            const V d=G.dir(x,y);
            const V warp{fbm(d*1.8,5,seed+1),fbm(d*1.8,5,seed+2),fbm(d*1.8,5,seed+3)};
            const double side=dot(d,low)+fbm(d*1.3+warp*.6,6,seed+4)*.75;
            const double high=1-smooth(-.12,.22,side-.1);
            if (moon || m.shell) {      // plains of old lava only where the body was large enough to melt
                const double plains=smooth(700,1300,R);
                rough[G.at(x,y)]=float(mix(1,high,plains));
                h[G.at(x,y)]=float(span*((high-.5)*.20*plains+fbm(d*1.7+warp*.8,4,seed+5)*.24+fbm(d*7+warp,5,seed+6)*(.03+.05*high)));
                continue;
            }
            double z=mix(-1500,1100,high)*shape*(air>10 ? .5 : 1.0);
            z+=(fbm(d*4.2+warp,7,seed+5,.55)*900+ridged(d*6+warp*1.5,6,seed+6)*(air>10 ? 700 : 480)*(.25+.75*high))*shape*.8;
            // Wrinkle ridges of the plains.
            z+=(1-high)*ridged(d*17+warp*3,4,seed+7)*120;
            const double bulge=dot(d,hot);
            if (air<=10) z+=smooth(.55,.98,bulge)*3600*shape*.6;
            // A rift system radiating from the bulge.
            const V side2=unit(cross(hot,low));
            const double axis=dot(d,cross(hot,side2))+fbm(d*7+warp,5,seed+8)*.035, along=dot(d,side2);
            const double width=.012+.03*smooth(.25,.75,along)*(.6+.8*clamp01(.5+fbm(d*5,3,seed+9)));
            if (along>.12 && dot(d,hot)>-.15) {
                const double cut=smooth(1.25,.72,std::abs(axis)/width)*smooth(.12,.3,along)*smooth(.97,.85,along);
                z-=cut*(air>10 ? 1500 : 5200)*shape*.6;
            }
            for (std::size_t i=0;i<where.size();++i) {
                const V q=d-where[i];
                const double r=std::sqrt(dot(q,q))*R;
                if (r>size[i][0]*1.4) continue;
                const double t=r/size[i][0]+fbm(d*40,3,seed+10)*.05;
                double add=size[i][1]*std::max(0.0,1-t)*(1.15-.35*t);
                if (t<1.05 && t>.93 && air<=10) add+=size[i][1]*.06;             // scarp at the foot
                if (r<size[i][2]) add-=size[i][1]*.13*smooth(1,.75,r/size[i][2]);   // caldera
                z+=add;
            }
            rough[G.at(x,y)]=float(high);
            h[G.at(x,y)]=float(z);
        } });
        // Craters the air lets through and nothing has wiped away.
        const double keep=(in.sandSea>0 ? .3 : 1.0)*std::clamp(in.ageGyr/4.5,.1,1.5)*(air>10 ? .035 : air>.2 ? .25 : 1.0)*(m.shell ? .06 : in.waterOceans>.05 && e.pressure_Pa>300 ? .8 : 1.15)*
            std::clamp(in.cratering,0.0,4.0)/(1+.6*std::max(in.volcanoes-1,0.0));      // the ice of a frozen sea is young
        const double finest=R*2*dmath::detail::kPi/G.w*2.2, smallest=moon ? finest : std::max(finest,30.0);
        const int most=int(5200*keep*sq(R/3390)*sq(43/smallest));
        struct Crater { V c; double r, depth; float fresh; };
        std::vector<Crater> list;
        for (int i=0;i<most;++i) {
            Crater c; c.c=rnd.sphere();
            const double u=rnd.u(), fresh=rnd.u();
            const double D=std::min(smallest/std::sqrt(std::max(u,1e-5)),R*.34);
            double x,y; G.uv(c.c,x,y);
            const bool old=G.sample(rough,x,y)>.5f;
            if (!old && fresh<.82) continue;
            c.r=D/2; c.depth=1040*dmath::exp(.3*dmath::log(D))*std::sqrt(.165/g)*(.25+.75*fresh*fresh)*(old ? 1.0 : .9); c.fresh=float(fresh);
            if (moon) c.depth=std::min(c.depth,200*D*(.3+.7*fresh));      // a small one is a bowl, a fifth as deep as it is wide (Pike 1977)
            list.push_back(c);
        }
        std::sort(list.begin(),list.end(),[](const Crater& a,const Crater& b) { return a.r>b.r; });
        m.craters=int(list.size());
        for (const auto& c:list) {
            double cx,cy; G.uv(c.c,cx,cy);
            const double pix=2*dmath::detail::kPi*R/G.w, reach=c.r*2.6;
            const int ry=int(reach/pix)+2;
            const float ground=G.sample(h,cx,cy);
            const std::uint32_t s2=seed+std::uint32_t(c.r*977);
            for (int y=std::max(int(cy)-ry,0);y<=std::min(int(cy)+ry,G.h-1);++y) {
                const int rx=std::min(int(reach/pix/std::max(G.cosLat[std::size_t(y)],.01))+2,G.w/2-1);
                for (int xx=int(cx)-rx;xx<=int(cx)+rx;++xx) {
                    const int x=((xx%G.w)+G.w)%G.w;
                    const V d=G.dir(x,y), q=d-c.c;
                    const double t=std::sqrt(dot(q,q))*R/c.r*(1+.10*fbm(d*(R/c.r)*1.4,3,s2));
                    if (t>2.6) continue;
                    auto& z=h[G.at(x,y)];
                    const double rim=c.depth*.28;
                    if (t<1) {
                        const double wall=smooth(.62,1,t), peak=c.r>14 && c.r<90 ? .22*c.depth*std::max(0.0,1-t/.2) : 0;
                        const double floor=ground-c.depth*.72+peak+c.depth*.03*fbm(d*300,2,s2+5);
                        z=float(mix(mix(floor,z,.12),std::max<double>(z,ground*.5+z*.5)+rim,wall));
                    } else z+=float(rim*(1/(t*t*t))*smooth(2.6,1.3,t)*(.8+.4*ridged(d*(R/c.r)*2.2,2,s2+9)));
                }
            }
        }
        if (moon) for (auto& z:h) { const double t=z/(span*.62); z=float(span*.62*t/std::sqrt(1+t*t)); }      // hollows in hollows add up; ice and rock would give way
        const double s0=sea>0 ? level(h,G,sea) : level(h,G,.5);
        for (auto& z:h) z-=float(s0);
        if (wetGround) { std::vector<float> flat(N,0.f), wet(N,1.f); rivers(h,flat,wet,G,R,.01,5); }
    }
    // A sea of sand fills the low ground nearly even: what lay a kilometre deep is left as a hollow of eighty metres. The rest stands above its shores.
    const bool buried=in.sandSea>0 && sea<=0 && !measured && in.rocky && !moon && e.pressure_Pa>300;
    if (buried) {
        const double top=level(h,G,std::min(in.sandSea,.97)), low=double(*std::min_element(h.begin(),h.end())), deep=(top-low)*.08;
        for (auto& z:h) z=float(z<top ? deep-(top-z)*.08 : deep+(z-top));
        m.sandLine=deep;
    }
    m.height=h;

    // ---- climate ------------------------------------------------------------------------
    // Sea-level temperatures and rain of the bands (Biome.h), read back from its cells.
    std::array<double,biome::bands> tMean{}, tWarm{}, wetBand{}, dryBand{}, seaRain{};
    for (const auto& c:cells.cells) {
        const auto b=std::size_t(c.band);
        if (c.ground==biome::Ground::deep || c.ground==biome::Ground::shelf) seaRain[b]=double(c.rainYearMm);
        if (c.landClass==0) {
            const double up=6.5*double(c.elevationM)/1000*g;
            tMean[b]=double(c.meanMilliC)/1000+up; tWarm[b]=double(c.warmMilliC)/1000+up;
            (c.ground==biome::Ground::windward ? wetBand : dryBand)[b]=double(c.rainYearMm);
        }
    }
    if (sea>=.999 || seaRain[8]+seaRain[9]>0) for (std::size_t b=0;b<biome::bands;++b) if (tWarm[b]==0 && tMean[b]==0)
        for (const auto& c:cells.cells) if (std::size_t(c.band)==b) { tMean[b]=double(c.meanMilliC)/1000; tWarm[b]=double(c.warmMilliC)/1000; }
    const auto band=[&](const std::array<double,biome::bands>& v,double latDeg) {
        const double f=std::clamp((latDeg+85)/10,0.0,double(biome::bands-1));
        const auto i=std::size_t(std::min(int(f),biome::bands-2));
        return mix(v[i],v[i+1],f-double(i));
    };
    // The coordinate the climate follows: latitude, or 90 degrees minus the angle from the star.
    const auto climateLat=[&](V d) {
        const double s=std::clamp(locked ? -d.x : d.y,-1.0,1.0);
        return dmath::atan2(s,std::sqrt(std::max(0.0,1-s*s)))*180/dmath::detail::kPi;
    };
    // Moisture: the wind of each circulation cell carries it from the sea; a few passes along the rows,
    // on a locked planet a plain distance from the sea.
    std::vector<float> small=resize(h,G,C), moist(NC,0.f);
    const double nc=double(cells.climate.nCells);
    for (std::size_t i=0;i<NC;++i) moist[i]=small[i]<=0 && sea>0 ? 1.f : 0.f;
    if (sea>0 && !locked) {
        rows(C.h,[&](int y) {
            const double lat=std::abs(.5-(y+.5)/C.h)*2;                        // 0 equator .. 1 pole
            const bool east=int(lat*nc)%2==0;                                  // trades blow from the east
            const double km=2*dmath::detail::kPi*R*std::max(C.cosLat[std::size_t(y)],.05)/C.w;
            double q=.5; float last=0;
            for (int k=0;k<2*C.w;++k) {
                const int x=east ? C.w-1-k%C.w : k%C.w;
                const auto i=C.at(x,y);
                const float z=std::max(small[i],0.f);
                if (small[i]<=0) q+=(1-q)*std::min(km/500,1.0);
                else { q-=q*std::min(km/2100,1.0); q-=q*std::min(std::max(z-last,0.f)*g/2600.0,.5); }
                last=z; moist[i]=float(q);
            }
        });
    }
    blur(moist,C,C.w/2048.0*7);
    if (sea>0) for (std::size_t i=0;i<NC;++i) {
        moist[i]=float(clamp01(moist[i]*(small[i]>0 ? 1.0 : 1.2)));
    }
    m.temperature.resize(N); m.warm.resize(N); m.rain.resize(N); m.trees.resize(N); m.grass.resize(N); m.ice.resize(N);
    m.sand.resize(N); m.tone.resize(N); m.cloud.resize(N); m.cirrus.resize(N);
    const bool water=sea>0;
    const double frost=e.pressure_Pa<100 ? 0 : 1;
    rows(G.h,[&](int y) { for (int x=0;x<G.w;++x) {
        const V d=G.dir(x,y);
        const auto i=G.at(x,y);
        const double wob=fbm(d*5.5,5,seed+71), lat=climateLat(d)+wob*5;
        const double z=std::max(double(h[i]),0.0), lapse=(in.overcast ? 7.7 : std::min(6.5*g,9.0*g))*z/1000*(e.pressure_Pa>2000 ? 1 : .25);
        const double q=C.sample(moist,(x+.5)*C.w/G.w-.5,(y+.5)*C.h/G.h-.5);
        const bool dry=h[i]>0 || !water;
        // The bands average land and sea: land alone swings about half as much again, and high plateaus warm up in summer.
        const double t=band(tMean,lat)-lapse, swing=band(tWarm,lat)-band(tMean,lat), warm=band(tWarm,lat)-lapse*.7+(dry && water ? swing*(.35+.45*(1-clamp01(q)))*smooth(-25,-12,t) : 0);
        double r=dry ? mix(band(dryBand,lat),band(wetBand,lat),smooth(.12,.95,q+wob*.12)) : band(seaRain,lat);
        if (dry && water) r*=dmath::exp(-std::max(z-1800,0.0)*g/2600);                       // the vapour stays below
        m.temperature[i]=float(t); m.warm[i]=float(warm); m.rain[i]=float(r);
        // Ice: land where the warm month does not melt a year's snow, sea where the year averages below -9 C.
        const bool snows=water && frost>0;
        double ice=0;
        if (snows) {
            const double speck=fbm(d*24,4,seed+72)*3.2;
            if (dry) ice=smooth(2.5,-2.5,warm+speck*.6+6*(1-std::min(r/700,1.0)))*(e.rain_mm>20 ? smooth(8,60,r) : smooth(-55,-90,t+speck*3));
            else ice=smooth(-6.5,-10.5,t+speck*1.2);
        }
        m.ice[i]=float(ice);
        // Plants: a growing season (warm month above ~6 C for trees, 1 C for herbs) and water for it.
        if (in.plants && dry && in.landPlants) {
            const double need=std::max(180.0,220+22*std::max(t,-5.0));                  // evaporative demand, mm
            const double humid=r/need*(1+wob*.25);
            const double heat=smooth(62,46,warm);
            m.trees[i]=float(smooth(.72,1.55,humid)*smooth(5.5,12,warm)*heat*(1-ice));
            m.grass[i]=float(smooth(.34,1.05,humid)*smooth(-1,6,warm)*heat*(1-ice));
        }
        // Dunes and dust gather in dry, low, flat land.
        const double arid=water || wetGround ? smooth(.62,.26,r/std::max(180.0,220+22*std::max(t,-5.0))) : .55;
        const double patch=smooth(.05,.42,fbm(d*4.4,5,seed+81)+.12-z*g/9000);
        m.sand[i]=float(buried ? std::max(smooth(70,-10,double(h[i])-m.sandLine),.45*patch) : e.pressure_Pa>300 ? arid*patch : 0);
        m.tone[i]=float(clamp01(.5+.85*fbm(d*2.6+V{fbm(d*3,4,seed+82),fbm(d*3,4,seed+83),0}*.6,7,seed+84,.56)));
    } });

    if (caps && !moon && water0>0) {
        std::vector<float> cold2(N);
        rows(G.h,[&](int y) { for (int x=0;x<G.w;++x) {
            const auto i=G.at(x,y); const V d=G.dir(x,y);
            cold2[i]=float(m.temperature[i]*.35+55*(1-std::abs(climateLat(d))/90)*(locked ? 0 : 1)+4.5*fbm(d*8.0,6,seed+73)+2.2*ridged(d*30.0,3,seed+74));
        } });
        const double cut=level(cold2,G,water0);
        for (std::size_t i=0;i<N;++i) { m.ice[i]=float(smooth(cut+.5,cut-.5,cold2[i])); m.sand[i]*=1-m.ice[i]; }
    }

    // ---- clouds -------------------------------------------------------------------------
    const bool wetAir=e.rain_mm>5 && e.pressure_Pa>2000;
    if (wetAir || in.overcast || !in.rocky) {
        // Winds on the coarse grid: jets that turn with every circulation cell, eddies, cyclones.
        std::vector<float> ue(NC), un(NC);
        struct Low { V c; double r, spin; };
        std::vector<Low> lows;
        const double turn=24.0/std::max(double(in.planet.dayHours),4.0);        // rotation, Earth 1
        if (in.rocky && !in.overcast && turn>.15) for (int i=0;i<34;++i) {
            Low l; const double hemi=rnd.u()<.5 ? -1 : 1, lat=(.55+.55*rnd.u())*hemi, lon=2*dmath::detail::kPi*rnd.u();
            l.c={dmath::cos(lat)*dmath::cos(lon),dmath::sin(lat),-dmath::cos(lat)*dmath::sin(lon)};
            l.r=(700+900*rnd.u())/R*(turn>1 ? 1/std::sqrt(turn) : 1); l.spin=hemi*(.7+.6*rnd.u()); lows.push_back(l);
        }
        const double bands2=in.rocky ? nc : 7;
        rows(C.h,[&](int y) { for (int x=0;x<C.w;++x) {
            const V d=C.dir(x,y);
            const V east=unit(V{d.z,0,-d.x})*-1.0, north=cross(d,east)*-1.0;
            const double a=dmath::atan2(d.y,std::sqrt(std::max(0.0,1-d.y*d.y)));
            double u=-dmath::cos(2*bands2*a)*(in.rocky ? .55 : 1.3)*C.cosLat[std::size_t(y)], v=0;
            if (in.overcast) u=-1.6*C.cosLat[std::size_t(y)];
            // Eddies: the curl of a noise potential.
            const double eps=.02;
            const auto pot=[&](V p) { return fbm(p*3.4,4,seed+91,.55); };
            const double here=pot(d);
            const double de=(pot(unit(d+east*eps))-here)/eps, dn=(pot(unit(d+north*eps))-here)/eps;
            const double eddy=in.overcast ? .08 : in.rocky ? .26 : .07;
            u+=-dn*eddy; v+=de*eddy;
            for (const auto& l:lows) {
                const V q=d-l.c; const double r=std::sqrt(dot(q,q))/l.r;
                if (r>3) continue;
                const double s=l.spin*2.1*r*dmath::exp(-r*r*1.1);
                const V t=unit(cross(l.c,d));                               // counter-clockwise in the north
                u+=dot(t,east)*s; v+=dot(t,north)*s;
                u-=dot(q,east)/l.r*.25*dmath::exp(-r*r); v-=dot(q,north)/l.r*.25*dmath::exp(-r*r);
            }
            ue[C.at(x,y)]=float(u); un[C.at(x,y)]=float(v);
        } });
        const double peakRain=*std::max_element(seaRain.begin(),seaRain.end());
        const bool bodies=in.rocky && !in.overcast;
        std::vector<float> field(N), high(N), bias(N), amount(bodies ? N : 0), veil(amount), deep(amount), shallow(amount);
        const int steps=22; const double dt=.0075;
        rows(G.h,[&](int y) { for (int x=0;x<G.w;++x) {
            const V d=G.dir(x,y); V p=d; const auto i=G.at(x,y);
            V mid=d, near2=d, fresh=d;
            for (int k=0;k<steps;++k) {
                double px,py; C.uv(p,px,py);
                const double u=C.sample(ue,px,py), v=C.sample(un,px,py);
                const V east=unit(V{p.z,0,-p.x})*-1.0, north=cross(p,east)*-1.0;
                p=unit(p-east*(u*dt)-north*(v*dt));
                if (k==2) fresh=p;
                if (k==steps/4) near2=p;
                if (k==steps/2) mid=p;
            }
            const double lat=climateLat(d)+4*fbm(d*3,3,seed+92);
            if (!in.rocky || in.overcast) {
                const double a=dmath::atan2(p.y,std::sqrt(std::max(0.0,1-p.y*p.y)));
                const double stripes=fbm(V{a*9,fbm(p*2.2,3,seed+93)*.8,3.7},4,seed+94);
                field[i]=float(stripes*.9+fbm(p*5.0,6,seed+95,.55)*.7); high[i]=float(fbm(mid*7.0,6,seed+96,.55));
                bias[i]=0;
                continue;
            }
            const double wet=band(seaRain,lat)/std::max(peakRain,1.0);
            const double large=fbm(p*3.1,7,seed+93,.57), streak=ridged(mid*6.5,6,seed+94)-.42;
            // Showers: clumps over warm wet water and land; closed cells over cool seas.
            const double warm=smooth(14,26,m.temperature[i]);
            const double clump=fbm(mid*13.0,5,seed+95,.62);
            double lowsAdd=0;
            for (const auto& l:lows) {
                const V q=d-l.c; const double r=std::sqrt(dot(q,q))/l.r;
                if (r<2.2) lowsAdd+=.34*dmath::exp(-r*r*.8)-.1*dmath::exp(-r*r*18);
            }
            double deck=0;
            if (locked) { const double c=d.x; deck=.24*smooth(.2,.95,c)-.35*smooth(.1,-.5,c); }   // day-side convection
            const double landDry=h[i]>0 ? -.30*smooth(.75,.2,m.rain[i]/std::max(double(e.rain_mm),1.0)) : 0;
            // Fine structure drifts only a little: old filaments mix away, new cells keep forming.
            const double cells2=fbm(near2*34.0,5,seed+99,.6), broken=smooth(-.35,.45,fbm(d*5.0,3,seed+89));
            field[i]=float(large*1.0+streak*.34*(1-warm*.5)+clump*(.20+.30*warm)+cells2*(.16+.30*broken));
            bias[i]=float((wet-.55)*.55+lowsAdd+deck+landDry);
            const double wisps=ridged(mid*4.0+V{0,0,fbm(mid*9.0,3,seed+97)*.5},6,seed+98)*.7+large*.5;
            high[i]=float(wisps+bias[i]*.6);

            // The layer with a thickness. Lows: a head wound around the middle, a front that trails from it, dry air behind it.
            const double t=m.temperature[i], sun=locked ? d.x : 0;
            double swirl=0, storm=0;
            for (const auto& l:lows) {
                const V q=d-l.c; const double r=std::sqrt(dot(q,q))/l.r;
                if (r>3) continue;
                const V e2=unit(V{l.c.z,0,-l.c.x})*-1.0, n2=cross(l.c,e2)*-1.0;
                const double ex=dot(q,e2)/l.r, ny=dot(q,n2)/l.r*(l.spin>0 ? 1 : -1), turned=1.9*dmath::log(r+.12)+1.1*large;
                // The angle from the arm of a spiral that ends as a front towards the equator.
                const double c=dmath::cos(turned), k=dmath::sin(turned), along=(-ny*c-ex*k)/std::max(r,.02), aside=(ex*c-ny*k)/std::max(r,.02);
                const double arm=smooth(.35,1,along)*dmath::exp(-r*r*.24), head=dmath::exp(-r*r*2.6), dry=smooth(.1,.9,-aside)*dmath::exp(-(r-.8)*(r-.8)*2.4);
                swirl+=(.50*arm+.34*head-.34*dry-.16*dmath::exp(-r*r*40))*std::abs(l.spin); storm=std::max(storm,(.8*arm+.6*head)*std::abs(l.spin));
            }
            // A locked planet: the air rises under the star and sinks at night (Yang, Cowan & Abbot 2013).
            const double rise=locked ? .42*smooth(-.05,.80,sun)-.55*smooth(.15,-.45,sun) : 0;
            const double parched=h[i]>0 ? -.34*smooth(.75,.2,m.rain[i]/std::max(double(e.rain_mm),1.0)) : 0;
            // Low sheets lie over cool water beside warm air and over the polar seas; little rain falls from them.
            const double cool=h[i]>0 ? .25 : 1, sheet=locked ? 0 : cool*(.30*smooth(17,6,t)*smooth(-22,-4,t)+.22*smooth(20,24,t)*smooth(.62,.35,wet)*smooth(-.1,.35,fbm(d*2.2,3,seed+88)));
            const double puffs=fbm(fresh*13.0,6,seed+95,.62), grain=fbm(fresh*34.0,5,seed+99,.6), cluster=fbm(mid*5.5+V{0,mid.y*6,0},4,seed+87,.5);
            const double lift=(wet-.55)*.70+swirl+rise+parched;
            amount[i]=float(large*.85+streak*.30*(1-warm*.5)+warm*cluster*.85+puffs*(.20+.34*warm)+grain*(.14+.24*broken)+lift+sheet);
            veil[i]=float(wisps+lift*.6);
            // Towers where warm wet air rises, thick layers along the fronts, shallow clouds elsewhere.
            const double tower=locked ? .85*smooth(.35,.95,sun) : warm*smooth(.45,.9,wet);
            deep[i]=float(std::max(tower*(.55+.9*puffs),std::min(storm,1.0)*.72)); shallow[i]=float(.09+.09*smooth(-.4,.4,large)+.06*warm);
        } });
        if (!in.rocky || in.overcast) for (std::size_t i=0;i<N;++i) {
            m.cloud[i]=float(clamp01(.5+field[i]*.55)); m.cirrus[i]=float(clamp01(.5+high[i]*.7));
        } else {
            for (std::size_t i=0;i<N;++i) field[i]+=bias[i];
            // The share of sky that looks cloudy from above: Earth ~0.55, more with more vapour, none in thin dry air.
            const double share=std::clamp(.72*std::sqrt(double(e.rain_mm)/892)*std::min(std::sqrt(air+.05),1.05)+.02,.04,.88);
            const double cut=level(field,G,1-share), cutHigh=level(high,G,1-share*.75);
            for (std::size_t i=0;i<N;++i) {
                m.cloud[i]=float(smooth(-.10,locked ? 1.15 : .62,field[i]-cut));
                m.cirrus[i]=float(clamp01((high[i]-cutHigh)*1.6)*.7);
            }
            // The layer: rising air condenses where it has cooled to its dew point and stops at the tropopause,
            // whose temperature is about three quarters of the ground's (the skin temperature of a grey air).
            double hot=-200, mean=0, area=0;
            for (int y=0;y<G.h;++y) for (int x=0;x<G.w;++x) { const double t=m.temperature[G.at(x,y)], c=G.cosLat[std::size_t(y)]; hot=std::max(hot,t); mean+=c*t; area+=c; }
            const double kelvin=mean/area+273.15, fall=6.5*g/1000, cold=.745*kelvin-273.15;
            m.cloudBaseM=std::clamp(850/g*sq(kelvin/288)*mix(1.6,1,clamp01(double(e.rain_mm)/700)),300.0,3500.0);
            m.cloudTopM=std::clamp((hot-cold)/fall,m.cloudBaseM+1500,30000.0);
            // Earth's clouds ride at some 10 m/s, twice the wind at the ground; elsewhere as its surface wind.
            m.cloudWindMS=10*double(bodyplan::surfaceWind(e,bodyplan::factors(e).density))/1000;
            m.cloudCells=locked ? 0 : std::max(1,int(cells.climate.nCells));
            // The share of sky is the climate model's own when the caller knows it; on a locked planet that is the day side's.
            const double sky=in.cloudCover<0 ? share : std::clamp(locked ? in.cloudCover*.5+.04 : in.cloudCover,.04,.88);
            const double edge=level(amount,G,1-sky), edgeHigh=level(veil,G,1-sky*.75);
            m.cloudAmount.resize(N); m.cloudVeil.resize(N); m.cloudTop.resize(N);
            for (std::size_t i=0;i<N;++i) {
                const double over=amount[i]-edge;
                m.cloudAmount[i]=float(clamp01(over>0 ? .2+.8*(1-dmath::exp(-1.1*over)) : .2+.88*over));
                m.cloudVeil[i]=float(clamp01((veil[i]-edgeHigh)*1.6)*.7);
                const double reach=clamp01((m.temperature[i]-cold)/std::max(hot-cold,1.0));   // cold air has a low ceiling
                m.cloudTop[i]=float(clamp01(mix(shallow[i],std::max<double>(shallow[i],reach),clamp01(deep[i])*smooth(-.05,.45,over))+std::max(double(h[i])*.9,0.0)/(m.cloudTopM-m.cloudBaseM)));   // air climbs over the mountains
            }
        }
    } else if (in.storms>0 && in.rocky && e.pressure_Pa>2000) {
        // Storms of sand on a dry planet: fields a thousand kilometres wide with a steep front, over the sand they are made of. They reach as high as the air
        // is stirred by the day, some kilometres (on the Earth walls of dust are 1 to 3 km high, the stirred air over the Sahara 5 to 6).
        m.sandStorms=true; m.cloudBaseM=-1500; m.cloudTopM=5500; m.cloudCells=locked ? 0 : std::max(1,int(cells.climate.nCells));
        m.cloudWindMS=18;                    // as fast as a front of dust goes over the Sahara; slower wind lifts little
        std::vector<float> f(N);
        rows(G.h,[&](int y) { for (int x=0;x<G.w;++x) {
            const V d=G.dir(x,y); const auto i=G.at(x,y);
            const V bent{fbm(d*2.3,4,seed+101),fbm(d*2.3,4,seed+102),fbm(d*2.3,4,seed+103)};
            // The belts where the wind of a circulation cell is strongest, away from its calm edges and from the caps.
            const double lat=std::abs(climateLat(d)), blows=smooth(3,14,lat)*smooth(68,50,lat);
            f[i]=float(fbm(d*3.0+bent*.9,6,seed+104,.55)+.30*blows+.22*m.sand[i]-.6*m.ice[i]);
        } });
        const double edge=level(f,G,1-std::min(in.storms,.8));
        m.cloudAmount.resize(N); m.cloudVeil.assign(N,0.f); m.cloudTop.resize(N);
        for (std::size_t i=0;i<N;++i) {
            const double over=double(f[i])-edge;
            m.cloudAmount[i]=float(clamp01(over>0 ? .27+.7*(1-dmath::exp(-7*over)) : .27+1.6*over)); m.cloudTop[i]=float(mix(.30,.92,smooth(0,.30,over)));
        }
    }

    // ---- what came out ----------------------------------------------------------------------
    double area=0, s=0, ic=0, cl=0, tr=0;
    m.low=m.height[0]; m.high=m.height[0];
    for (int y=0;y<G.h;++y) for (int x=0;x<G.w;++x) {
        const auto i=G.at(x,y); const double c=G.cosLat[std::size_t(y)];
        area+=c; if (water && m.height[i]<=0) s+=c;
        ic+=c*m.ice[i]; cl+=c*std::max(m.cloud[i],m.cirrus[i]*.6f); tr+=c*m.trees[i];
        m.low=std::min(m.low,m.height[i]); m.high=std::max(m.high,m.height[i]);
    }
    m.oceanShare=s/area; m.iceShare=ic/area; m.cloudShare=cl/area; m.treeShare=tr/area;
    return m;
}
} // namespace aiverse::genesis::globe
