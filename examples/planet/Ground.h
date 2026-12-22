#pragma once
// The ground of a whole planet, from the maps of genesis_globe (docs/globe.md) down to centimetres. No renderer, no JSON,
// no files: the caller fills Look and Maps. The shapes are those of the first viewer (examples/atlas/orbit.js and
// landforms.js), so a planet keeps its face.
//
// Nothing may change when the camera comes closer, details are only added. Every size of relief therefore stands on its
// own lattice, 40 960 m / 2^k wide and fixed to the planet; `step`, the distance between samples, only decides which sizes
// are too fine to be shown.
//
// Two ways lead to the same ground. The edges of a tile and single places are worked out in doubles from the direction
// alone, so neighbours meet. Inside a tile the relief many times wider than the tile is taken at a few nodes and blended,
// and the rest is worked out in floats counted from the tile's middle.
#include "Ice.h"
#include "Noise.h"
#include <algorithm>
#include <array>
#include <limits>
#include <span>
#include <vector>

namespace genesis::planet {

struct Color { float r=0, g=0, b=0; };               // linear

// What globe.json says.
struct Look {
    double radiusM=6371000, gravityG=1, rainMm=0, pressurePa=101325, coldC=-19, hotC=36, craterShare=1, crownM=8;
    std::uint64_t seed=0;
    bool sea=false, cratered=false, icy=false, canopy=false, herbs=false, overcast=false, earth=false;
    bool measuredRelief=false, measuredColor=false, locked=false;
    Color soil{.26f,.2f,.13f}, rock{.19f,.18f,.17f}, sand{.42f,.32f,.17f}, leaf, herb, water{.0025f,.011f,.024f};
};
// Height is width x width/2 in metres. Life (trees, herbs, ice) and ground (sand, warmth, tone) are half as wide, three
// bytes a pixel; seen is a measured colour of any width, sRGB, and may be empty.
struct Fields {
    int width=0, seenWidth=0;
    std::vector<float> height;
    std::vector<std::uint8_t> life, ground, seen;
    // The differences of height.bin, already out of zlib: the low bytes, then the high ones.
    static std::vector<float> heights(std::span<const std::uint8_t> raw,int width) {
        const auto n=std::size_t(width)*std::size_t(width/2);
        std::vector<float> h(raw.size()==2*n ? n : 0);
        std::uint16_t last=0;
        for (std::size_t i=0;i<h.size();++i) {
            if (i%std::size_t(width)==0) last=0;
            const unsigned zig=unsigned(raw[i])|unsigned(raw[n+i])<<8;
            last=std::uint16_t(last+std::uint16_t((zig>>1)^(0u-(zig&1u))));
            const int v=std::int16_t(last);
            h[i]=float(v>0 ? v*2 : v*8);
        }
        return h;
    }
    bool whole() const {
        const auto n=std::size_t(width)*std::size_t(width/2);
        return width>=8 && height.size()==n && life.size()==n/4*3 && ground.size()==n/4*3 &&
               (seen.empty() || seen.size()==std::size_t(seenWidth)*std::size_t(seenWidth/2)*3);
    }
};

// Measured heights finer than the map: of the Earth, downloaded for the tiles in sight. The answer may depend on the
// direction and the mesh only, never on the tile, or neighbours would not meet.
class Survey {
public:
    static constexpr double dry=-100000;
    struct Place {
        double height=0;                             // metres above the sea; the bed under water; smooth between the measurements
        double water=dry;                            // the level of the sea or the lake here and on its shores, `dry` on land that lies below it behind a dam
        double spacing=30;                           // metres between the measurements; must change smoothly from place to place, or the drawn relief would have a step
        // How the height grows to the east and to the north, metres a metre. A survey that knows it saves four questions; not a number: they are asked.
        double east=std::numeric_limits<double>::quiet_NaN(), north=std::numeric_limits<double>::quiet_NaN();
    };
    virtual ~Survey()=default;
    /// The finest spacing a mesh of `step` metres is given; 0 where the map is good enough.
    virtual double spacing(double step) const=0;
    /// False where nothing is at hand: the map stands in.
    virtual bool at(Vec direction,double step,Place&) const=0;
};

class Ground final : public Surface, private Lattice {
public:
    // Tiles of up to `cells` squares a side, a multiple of eight.
    Ground(const Look& look,Fields maps,int cells=128) : look(look), maps(std::move(maps)), largest(cells) {
        R=look.radiusM;
        seed=std::uint32_t(std::uint64_t(double(look.seed))%100003);     // the first viewer reads the seed as a double
        wet=std::clamp(look.rainMm/300,0.,1.);
        const double p=look.pressurePa;
        // How many cells hold a crater, where bowls give way to terraces and peaks, the smallest crater the air lets through.
        crater=look.cratered ? std::clamp(1.15-p/1e5,.12,1.)*(look.rainMm>20 || p>2e4 ? .4 : 1)*look.craterShare : 0;
        terraced=18000*.165/std::max(look.gravityG,.02)*(look.icy ? .15 : 1);
        smallest=3000*std::pow(p/9.2e6,.6)+.4;
        larger=crater>0 && !look.measuredRelief && !look.measuredColor ? 2 : 0;
        airless=p<2000;
        beds=!look.overcast;
        lapse=std::clamp(6.5*look.gravityG,0.,10.);
        const double weak=1/std::max(look.gravityG,.35);
        for (int k=0;k<sizes;++k) light[std::size_t(k)]=std::pow(weak,lerp(.12,.65,ramp(800,20000,wave(k))));   // weak gravity holds higher mountains, but rubble rests at the same angle
        const auto n=std::size_t(cells+3);
        points.resize(n*((n+kLanes-1)/kLanes));
        nodeStates.resize(std::size_t(cells/kLanes+1)*std::size_t(cells/kLanes/kLanes+1));
        nodeValues.resize(std::size_t(cells/kLanes+1)*std::size_t(cells/kLanes+1)*numbers);
        rowValues.resize(std::size_t(cells/kLanes+1)*numbers);
        if (look.earth) loadSeas();
    }
    double radius() const override { return R; }
    double sea() const override { return look.sea ? 0 : -std::numeric_limits<double>::infinity(); }
    const Look& planet() const { return look; }
    /// Must outlive the ground; to be set between two calls of fill().
    void measure(const Survey* s) { survey=s; }
    /// The level of the water at a place, metres above the radius; -infinity where no water can stand.
    double water(Vec direction,double step) const {
        Survey::Place q;
        if (!survey || survey->spacing(step)<=0 || !survey->at(normalize(direction),step,q)) return sea();
        return q.water>Survey::dry ? q.water : -std::numeric_limits<double>::infinity();
    }

    double height(Vec direction,double step) const override {
        std::array<Vec,kLanes> d;
        d.fill(normalize(direction));
        State<Exact> s;
        direct(s,d,step);
        return s.coarse[0]+s.fine[0];
    }
    void fill(const Tile& tile,int n,double* height,Cover* cover) const override {
        if (n<kLanes || n>largest || n%kLanes) return;
        const double step=tile.side(R)/n;
        const int row=n+3, groups=(row+kLanes-1)/kLanes;
        const Frame<Real> frame=blend(tile,n,step);
        const double base=frame.base;
        const IceField<Real> ice(iceKind(),frame,step);
        std::array<Vec,kLanes> d;
        for (int j=0;j<row;++j) {
            if (frame.nodes) rowOfNodes(n,j-1);
            for (int g=0;g<groups;++g) {
                // Groups start at the tile's corner; the border before it and what follows the last cell fill the last one.
                std::array<int,kLanes> at;
                for (int l=0;l<kLanes;++l) at[std::size_t(l)]=g*kLanes+l<=n ? g*kLanes+l : g*kLanes+l==n+1 ? n+1 : -1;
                for (int l=0;l<kLanes;++l) d[std::size_t(l)]=tile.at(double(at[std::size_t(l)])/n,double(j-1)/n);
                Point& p=points[std::size_t(j)*std::size_t(groups)+std::size_t(g)];
                Real dx, dy, dz;
                for (int l=0;l<kLanes;++l) {
                    const Vec q=d[std::size_t(l)];
                    p.n.x[l]=float(q.x); p.n.y[l]=float(q.y); p.n.z[l]=float(q.z);
                    dx[l]=float((q.x-frame.middle.x)*R); dy[l]=float((q.y-frame.middle.y)*R); dz[l]=float((q.z-frame.middle.z)*R);
                }
                const Vec3<Real> P{dx,dy,dz};
                if (frame.nodes) fromNodes(p.s,n,at);
                else start(p.s,d,step,base);
                climb(p.s,frame,P,p.n,step,frame.first,sizes);
                land(p.s,frame,P,step);
                freeze(p.s,ice,P,p.n,base);
            }
        }
        const auto value=[&](int i,int j) -> std::pair<Point&,int> {     // i, j from -1 to n+1
            const int c=i<0 ? n+2 : i;
            return {points[std::size_t(j+1)*std::size_t(groups)+std::size_t(c/kLanes)],c%kLanes};
        };
        const auto high=[&](int i,int j) { auto [p,l]=value(i,j); return p.s.coarse[l]+p.s.fine[l]; };
        for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) height[(j+1)*row+i+1]=base+double(high(i,j));
        edges(tile,n,step,height);
        if (cover) paint(n,step,height,cover);
    }

private:
    Look look;
    Fields maps;
    const Survey* survey=nullptr;
    int largest, larger=0;
    double R=0, wet=0, crater=0, terraced=18000, smallest=.4, lapse=6.5;
    std::uint32_t seed=0;
    bool airless=false, beds=false;
    std::array<double,sizes> light{};

    // All that one size of relief hands to the next. Only numbers: nodes are blended field by field.
    template<class F> struct State {
        F coarse, fine;                              // metres, waves above and below 100 m
        F hollow, high, steep, dug, laid;            // high: near the crests so far; dug: by craters; laid: how fresh the ground is
        F dune, lee, dunes;
        F map, ice, trees, herbs, sand, warmth, tone, mountain, fold, inland, deep, rolling;
        F water, finer;                              // the level of the water here; metres between the measurements of a survey, 0 on the map
        F thick, layered;                            // of the beds of rock: how thick they are, metres, and where they show
        F patch[6];                                  // patches of colour, from tens of kilometres to a hand; the last: whole countries
        Three<F> slope, before, earlier, bend;       // slopes now, one and two sizes back; how far the ground is pushed aside
        F bedRock, keep;
        F iced, glaze;                               // ice on it, 2 on water, 1 on land, below zero a crust; Cover::ice
        Three<F> broad, icing;                       // the slope of the wide relief, the way ice flows; its colour
    };
    static constexpr std::size_t numbers=sizeof(State<Real>)/sizeof(Real);
    struct Point { Three<Real> n; State<Real> s; };
    mutable std::vector<Point> points;
    mutable std::vector<State<Exact>> nodeStates;
    mutable std::vector<float> nodeValues, rowValues;



    template<class F> static GENESIS_LANES F softMin(const F& a,const F& b,const F& k) { const F m=most(k-planet::size(a-b),F(0))/k; return least(a,b)-m*m*k*F(.25); }

    // Craters of one size, 0.2 to 0.4 of a cell across; there are four times more of half the size, as on the Moon. Each has
    // its own age: a fresh one is deep, with a sharp uneven rim, streaked walls, hummocky ejecta and rays; an old one is worn
    // down to a shallow dish. Past `terraced` metres walls slump into terraces round a flat floor with a central peak.
    template<class F> struct Crater { F height, tone, laid; };
    template<class F> Crater<F> craters(const std::array<std::uint32_t,3>& from,const Three<F>& at,const Three<F>& n,std::uint32_t s,const F& keep,double l,double step) const {
        const F half(.5), zero(0), unit(1);
        const Three<F> f{at.x-half,at.y-half,at.z-half}, fl{whole(f.x),whole(f.y),whole(f.z)}, w=f-fl;
        const Bits x=cells(fl.x)+Bits(from[0]), y=cells(fl.y)+Bits(from[1]), z=cells(fl.z)+Bits(from[2]);
        Crater<F> sum{zero,zero,zero};
        const auto up=[](const Three<F>& a,double k,const Three<F>& b) { const F q(k); return Three<F>{a.x*q+b.x,a.y*q+b.y,a.z*q+b.z}; };
        for (unsigned k=0;k<8;++k) {
            const Bits X=x+Bits(k&1), Y=y+Bits((k>>1)&1), Z=z+Bits(k>>2), q=hash(X,Y,Z,s);
            const F a=one<F>(q);
            if (!any(a<keep)) continue;
            const Three<F> r=three<F>(q);
            const F e7(.7);
            Three<F> c{w.x-F(double(k&1))-(r.x-half)*e7,w.y-F(double((k>>1)&1))-(r.y-half)*e7,w.z-F(double(k>>2))-(r.z-half)*e7};
            const F off=dot(c,n);
            c=c-n*off;
            const F d2=dot(c,c), aside=planet::size(off);
            const F by=pick(a<keep,pick(aside<F(.36),pick(d2<F(.54*.54),unit,zero),zero),zero);
            if (!any(by>zero)) continue;             // most cells hold nothing for these eight places
            const F d=root(d2);
            const Three<F> e=three<F>(hash(X,Y,Z,s+101u));
            const F rad=F(.2)/root(unit+F(3)*e.x), px=rad*F(l/step);
            const F seen=by*smooth(.45,1.3,px)*smooth(.36,.27,aside)*smooth(zero,F(.08)*keep+F(.004),keep-a);
            if (!any(seen>zero)) continue;
            const Three<F> sd{a*F(61.7),e.z*F(43),e.x*F(37)};
            const F age=l>1000 ? power(e.y,.8) : root(e.y), big=F(2*l/terraced)*rad, cx=smooth(.6,1.7,big), f1=smooth(1.5,4,px), f2=smooth(5,12,px);
            const bool near=any(f1>zero), close=any(f2>zero);
            const Three<F> v=c*(unit/most(d,F(1e-5))), p=c*(unit/rad);
            F t=d/rad;
            const auto flat=e.z<F(.10);
            if (any(flat)) {                         // a flat hit leaves an oval
                Three<F> ax=cross(n,Three<F>{r.x-F(.499),r.y-F(.499),r.z-F(.499)});
                ax=ax*(unit/root(dot(ax,ax)));
                const Three<F> o=p+ax*(dot(p,ax)*F(.35));
                t=pick(flat,root(dot(o,o)),t);
            }
            const F reach=smooth(3.6,2.6,t);         // far out the ground is only a little raised, and round
            if (any(reach>zero)) t*=unit+reach*(F(.10)*bump(up(v,1.15,sd),3)+(near ? F(.05)*bump(up(v,2.7,sd),4)*f1 : zero));   // no rim is a circle
            const F edge=smooth(.25,.9,t)*smooth(2.4,1.2,t);
            if (near && any(edge>zero)) t+=edge*(mix(F(.045),F(.11),cx)*bump(up(p,2.3,sd),5)*f1+(close ? F(.025)*bump(up(p,6.1,sd),6)*f2 : zero));
            const F worn=age*age*(F(3)-F(2)*age), low=power(most(big,unit),-.7), dep=F(.33)*low*mix(unit,F(.20),worn), rim=F(.075)*low*mix(unit,F(.30),worn);
            const F tf=mix(mix(F(.16),F(.40),worn),F(.64),cx);
            F tw=t;
            const F walls=smooth(1.2,1.0,t);
            const bool inside=any(walls>zero);
            if (inside && any(cx>zero)) {            // terraces
                const F u=clamp01((t-tf)/(unit-tf)), y0=u*F(2.6)+F(1.7)*bump(up(p,1.6,sd),7)+F(.5)*bump(up(p,4.1,sd),17);
                F co, si;
                turn(y0,co,si);
                const F st=u-si*F(.050)*clamp(F(.75)+F(1.3)*bump(up(p,2.1,sd),18),F(.1),unit)*cx*(unit-worn)*u*(unit-u)*F(4)*f1;
                tw=pick((t>tf),pick(t<unit,tf+(unit-tf)*st,t),t);
            }
            F in=rim-(rim+dep)*(unit-power(tw,1.7))/(unit-power(tf,1.7)), bed=-dep;
            F out=rim*power(most(t,F(.7)),-3.1)*smooth(.54,.34,d);
            if (near && inside) {                    // chutes run down the walls, the floor is hummocky, a peak of raised rock
                const F wall=smooth(tf,mix(tf,unit,half),t)*smooth(1.08,.92,t);
                F rough=F(.030)*bump(up(p,3.7,sd),8);
                if (close) rough+=((unit-worn)*F(.022)*bump(v*F(11)+up(p,1.6,sd),9)*most(bump(up(p,1.7,sd),16)+F(.25),zero)+F(.010)*bump(up(p,9,sd),15))*f2;
                in+=walls*wall*(unit-e7*worn)*f1*low*rough;
                bed+=walls*dep*F(.14)*bump(up(p,3.4,sd),10)*f1;
                if (any(cx>zero)) bed+=cx*mix(unit,F(.4),worn)*dep*F(.62)*exp2(t*t*F(-43.28))*(unit+F(1.1)*bump(up(p,5,sd),11)*f1);
            }
            const F beyond=smooth(.85,1.15,t)*reach;
            if (near && any(beyond>zero)) {
                F ej=bump(v*F(4.3)+n*(t*F(.8))+sd,12);
                if (close) ej+=e7*bump(up(p,5.3,sd),13)*f2;
                out+=rim*(unit-e7*worn)*F(.55)*ej*beyond*power(most(t,unit),-2.2)*smooth(.54,.34,d)*f1;
            }
            const F bowl=softMin(-softMin(-in,-bed,(F(.05)+F(.10)*worn)*low),out,mix(F(.02),F(.16),worn)*low+F(.12)/most(px,unit));
            const F within=smooth(1.06,.80,t), young=smooth(.38,.08,age);
            F ray(0);
            if (airless && any(young>zero)) ray=young*smooth(.54,.20,d)*(F(.30)*smooth(1.9,.8,t)+F(.55)*most(bump(up(v,3.7,sd),14)+F(.12),zero)*smooth(.7,1.2,t));
            sum.height=sum.height*(unit-within*seen*F(.8))+bowl*rad*seen;
            sum.tone+=(ray-F(.42)*within*dep*(unit-t*t*F(.6)))*seen;
            sum.laid=most(sum.laid,young*smooth(2.2,1.1,t)*seen);
        }
        return sum;
    }

    // ----- maps ----------------------------------------------------------------------------------------------------
    struct Window { std::array<int,4> x, y; std::array<double,4> wx, wy, sx, sy; };
    static std::array<double,4> spline(double t) {
        const double s=1-t;
        return {s*s*s/6,(3*t*t*t-6*t*t+4)/6,(3*s*s*s-6*s*s+4)/6,t*t*t/6};
    }
    static std::array<double,4> splineSlope(double t) {
        const double s=1-t;
        return {-s*s/2,(3*t*t-4*t)/2,(-3*s*s+4*s)/2,t*t/2};
    }
    static Window window(double u,double v,int w) {
        const int h=w/2;
        const double a=u*w-.5, b=v*h-.5, x=std::floor(a), y=std::floor(b);
        Window o;
        o.wx=spline(a-x); o.wy=spline(b-y); o.sx=splineSlope(a-x); o.sy=splineSlope(b-y);
        for (int i=0;i<4;++i) {
            o.x[std::size_t(i)]=((int(x)+i-1)%w+w)%w;
            o.y[std::size_t(i)]=std::clamp(int(y)+i-1,0,h-1);
        }
        return o;
    }
    static Vec pixels(const std::vector<std::uint8_t>& m,int w,const Window& q) {
        Vec o;
        for (std::size_t j=0;j<4;++j) for (std::size_t i=0;i<4;++i) {
            const auto* p=&m[(std::size_t(q.y[j])*std::size_t(w)+std::size_t(q.x[i]))*3];
            o=o+Vec{double(p[0]),double(p[1]),double(p[2])}*(q.wx[i]*q.wy[j]/255);
        }
        return o;
    }
    static void onMap(const Vec& n,double& u,double& v) {
        const double c=std::hypot(n.x,n.z);
        u=(c<1e-9 ? 0 : std::atan2(-n.z,n.x))/(2*kPi)+.5;
        v=.5-std::atan2(n.y,c)/kPi;
    }
    // What the maps say at eight places; heights count from `base`.
    template<class F> void start(State<F>& s,const std::array<Vec,kLanes>& d,double step,double base) const {
        zero(s);
        Exact bx(0), by(0);
        // A drawn map is as smooth as its pixels of 20 km: slow noise bends its lines, so shores get bays and ranges spurs.
        if (!look.measuredRelief) for (int k=0;k<6;++k) {
            const double l=wave(k), w=ramp(1.9,3.6,l/step);
            if (w<=0) break;
            const auto q=noise<true>({0,0,0},scaled(d,k),seed+unsigned(k)*7u+601u).d;
            const Exact a(w*l*(k ? .10 : .07));
            bx+=q.x*a; by+=q.y*a;
        }
        const bool surveyed=survey && survey->spacing(step)>0;
        s.water=F(look.sea ? 0. : Survey::dry);
        using T=std::remove_cvref_t<decltype(s.map.v[0])>;
        std::array<Vec,kLanes> east, north;
        Exact spread, h;
        for (int l=0;l<kLanes;++l) {
            const Vec n=d[std::size_t(l)];
            const double c=std::hypot(n.x,n.z), per=ramp(.10,.30,c)/(2*kPi*R);
            double u, v;
            onMap(n,u,v);
            u+=bx[l]*per/std::max(c,.12); v+=by[l]*per*2;
            const Window q=window(u,v,maps.width), half=window(u,v,maps.width/2);
            const auto cell=[&](std::size_t i,std::size_t j) { return double(maps.height[std::size_t(q.y[j])*std::size_t(maps.width)+std::size_t(q.x[i])]); };
            const double h0=cell(1,1);
            double m=0, mm=0, x=0, y=0;
            for (std::size_t j=0;j<4;++j) for (std::size_t i=0;i<4;++i) {
                const double e=cell(i,j)-h0, w=q.wx[i]*q.wy[j];
                m+=e*w; mm+=e*e*w; x+=e*q.sx[i]*q.wy[j]; y+=e*q.wx[i]*q.sy[j];
            }
            const double px=R*2*kPi/maps.width;
            spread[l]=std::sqrt(std::max(mm-m*m,0.)); h[l]=m+h0;
            if (surveyed) {
                Survey::Place q;
                if (measured(n,step,q,x,y,px,c)) {
                    h[l]=q.height;
                    s.water[l]=static_cast<T>(q.water); s.finer[l]=static_cast<T>(q.spacing);
                }
            }
            east[std::size_t(l)]=normalize({n.z+1e-9,0,-n.x}); north[std::size_t(l)]=cross(n,east[std::size_t(l)]);
            const Vec g=east[std::size_t(l)]*(x/(px*std::max(c,.05)))-north[std::size_t(l)]*(y/px);
            s.slope.x[l]=T(g.x); s.slope.y[l]=T(g.y); s.slope.z[l]=T(g.z);
            const Vec life=pixels(maps.life,maps.width/2,half), gr=pixels(maps.ground,maps.width/2,half);
            s.trees[l]=T(life.x); s.herbs[l]=T(life.y); s.ice[l]=T(life.z);
            s.sand[l]=T(gr.x*(1-life.z)); s.warmth[l]=T(gr.y); s.tone[l]=T(gr.z);
            s.coarse[l]=T(h[l]-base);
        }
        s.before=s.earlier=s.broad=s.slope;
        s.map=F(h);
        const F unit(1);
        const F above=s.map-s.water;
        s.inland=look.sea ? pick(s.finer>F(0),unit,smooth(-20,260,above)) : unit;      // measured shores need no calm
        s.deep=look.sea ? smooth(-60,-900,above) : F(0);
        s.fold=F(smooth(35,520/std::max(look.gravityG,.4),spread))*s.inland;
        s.mountain=most(s.fold,F(.45*wet)*smooth(500,2200,s.map)*s.inland);
        s.rolling=look.measuredRelief ? F(.2)+F(.8)*F(smooth(4,80,spread)) : unit;      // a plain that was measured flat stays flat
        s.high=unit; s.dune=F(.5);
        if (beds) {
            const double g=std::max(look.gravityG,.4);
            s.thick=F(mix(Exact(38/g),Exact(95/g),smooth(-.3,.3,noise<false>({0,0,0},scaled(d,1),seed+912u).v)));
            s.layered=F(noise<false>({0,0,0},scaled(d,0),seed+911u).v);
        }
        // Sand seas: the real ones of the Earth, elsewhere where the map has loose sand.
        if (look.earth) {
            F sea(0);
            bool found=false;
            for (int l=0;l<kLanes;++l) for (const Sea& q : seas) if (dot(d[std::size_t(l)],q.middle)>q.reach) found=true;
            if (found) {
                const Exact rough=noise<false>({0,0,0},scaled(d,0),seed+901u).v*Exact(.22)+noise<false>({0,0,0},scaled(d,2),seed+902u).v*Exact(.07);
                for (int l=0;l<kLanes;++l) for (const Sea& q : seas) {
                    if (dot(d[std::size_t(l)],q.middle)<=q.reach) continue;
                    const Vec o=d[std::size_t(l)]-q.middle;
                    const double in=ramp(1.12,.80,std::hypot(dot(o,q.east)/q.e,dot(o,q.north)/q.n)+rough[l]);
                    if (in>double(sea[l])) sea[l]=std::remove_cvref_t<decltype(sea.v[0])>(in);
                }
                s.sand=most(s.sand,sea*(unit-s.ice)*smooth(.45,.1,s.mountain)*mix(unit,dry(s),F(.5)));
            }
        }
        s.dunes=smooth(.25,.62,s.sand)*(unit-s.mountain)*(look.sea ? smooth(8,40,above) : unit);
    }
    // A place of the survey and its slope, in units of the map's pixels as start() has it.
    bool measured(Vec n,double step,Survey::Place& q,double& x,double& y,double px,double c) const {
        if (!survey->at(n,step,q)) return false;
        if (std::isfinite(q.east) && std::isfinite(q.north)) { x=q.east*px*std::max(c,.05); y=-q.north*px; return true; }
        Survey::Place a, b;
        const double wide=std::max(survey->spacing(step),1.);      // the mesh, not the measurements: two kilometres aside nothing may be at hand
        const Vec e=normalize({n.z+1e-9,0,-n.x})*(wide/R), o=cross(n,e);
        if (survey->at(normalize(n+e),step,a) && survey->at(normalize(n-e),step,b)) x=(a.height-b.height)/(2*wide)*px*std::max(c,.05);
        if (survey->at(normalize(n+o),step,a) && survey->at(normalize(n-o),step,b)) y=-(a.height-b.height)/(2*wide)*px;
        return true;
    }
    template<class F> static F dry(const State<F>& s) { return F(1)-clamp01(s.trees+s.herbs); }
    template<class F> static void zero(State<F>& s) { auto* p=reinterpret_cast<F*>(&s); for (std::size_t i=0;i<numbers;++i) p[i]=F(0); }
    Three<Exact> scaled(const std::array<Vec,kLanes>& d,int k) const {
        Three<Exact> P;
        for (int l=0;l<kLanes;++l) { P.x[l]=d[std::size_t(l)].x*R; P.y[l]=d[std::size_t(l)].y*R; P.z[l]=d[std::size_t(l)].z*R; }
        return turned(k,P)*Exact(1/wave(k));
    }
    struct Sea { Vec middle, east, north; double e, n, reach; };
    std::vector<Sea> seas;
    void loadSeas() {                                // latitude, longitude, half sizes north and east in kilometres
        static constexpr double table[][4]={
            {31,7,200,250},{31,1,120,220},{25,-3,250,350},{27,-6.5,90,220},{27.5,7.5,80,150},{24.8,13,170,180},{27,12.5,70,230},{24.5,21.5,150,180},
            {27,25.7,320,130},{28.5,21.8,200,170},{18,13,200,350},{22,28,150,200},{19.5,-7,250,350},{18.5,-14,120,200},{20,50.5,230,600},{28.3,41,110,200},
            {25,47,280,50},{21.9,58.7,90,45},{30,59.5,120,50},{39.5,59.5,180,350},{42.5,64,200,250},{38.9,83,210,480},{40.3,102.3,110,130},{38.3,104.5,90,100},
            {45.2,87.5,120,230},{27,70.8,230,180},{-24.5,15.2,190,60},{-25.5,20.5,250,200},{-25,137.3,230,180},{-21,125,200,350},{-28.5,128.5,200,380},{-24.5,125.5,130,200},
            {32,-114.3,45,60},{32.9,-106.3,20,12},{37.75,-105.55,9,9},{-5.9,-80.7,60,40}};
        for (const auto& s : table) {
            const Vec c=direction(s[0],s[1]), e=normalize({c.z,0,-c.x});
            seas.push_back({c,e,cross(c,e),s[3]/6371,s[2]/6371,std::cos(std::max(s[2],s[3])/6371*1.6)});
        }
    }

    // ----- relief --------------------------------------------------------------------------------------------------
    // A dune from trough (0) to crest (1): the back steepens to the crest, the slip face is straight down to a short foot.
    template<class F> static F profile(const F& p,const F& slip) {
        const F up=F(1)-slip, a=p/up, b=(F(1)-p)/slip;
        return pick(p<up,a*a*(F(2.2)-F(1.2)*a)*F(.55)+a*a*a*F(.45),pick(b<F(.25),b*b*F(16./7),b*F(8./7)-F(1./7)));
    }
    template<class F> struct Waves { F height, seen, lee; };
    // Crests run along whole numbers of cells, so they do not break between tiles; slow noise bends them and lets them die
    // out. One wind rules, the others blow only where it would blow into the ground.
    template<class F> Waves<F> waves(const Frame<F>& f,int k,const Three<F>& P,const Three<F>& n,double tall,double step) const {
        const double l=wave(k), face=tall*1.9/l;
        const Three<F> x=lattice<F>(f.plain[std::size_t(k)],k,P), m=turned(k,n);
        const F wide=value(f,k-2,P,seed+931u+unsigned(k)), near=value(f,k-1,P,seed+941u+unsigned(k)), unit(1), zero(0);
        const F bend=wide*F(1.15)+near*F(.42), lift=clamp(F(.68)+near*F(.75)+wide*F(.45),F(.06),F(1.35));
        const F along[3]={x.x,x.y,x.z}, tilt[3]={unit-m.x*m.x,unit-m.y*m.y,unit-m.z*m.z};
        F q[3], total(0);
        for (int i=0;i<3;++i) {                      // to the power of forty
            const F a=most(tilt[i],zero), a2=a*a, a4=a2*a2, a8=a4*a4, a16=a8*a8;
            q[i]=a16*a16*a8*F(i==0 ? 1 : i==1 ? .02 : .0004)+F(1e-7);
            total+=q[i];
        }
        Waves<F> o{zero,zero,zero};
        for (int i=0;i<3;++i) {
            const F share=q[i]/total, w=share*smooth(.02,.03,share);
            if (!any(w>zero)) continue;
            const F p=fract(along[i]+(i==1 ? -bend : bend)), slip=clamp(most(F(face)*lift,F(step*3/l))*root(most(tilt[i],F(.05))),F(.02),F(.45));
            o.seen+=w*profile(p,slip)*lift;
            o.lee+=w*most(smooth(unit-slip*F(1.4),unit-slip,p),unit-smooth(0,.10,p))*least(lift*F(2),unit);
        }
        o.height=o.seen*F(tall);
        return o;
    }
    // Sizes of relief from k0 up to k1, each on the slopes the last one left. P counts from the frame's middle.
    template<class F> void climb(State<F>& s,const Frame<F>& f,const Three<F>& P,const Three<F>& n,double step,int k0,int k1) const {
        const F unit(1), zero(0);
        struct Spot { int k; std::uint32_t s; int patch; double much; };
        static constexpr Spot spots[]={{0,28,0,1},{1,29,0,.7},{2,30,0,.6},{3,31,0,.5},{4,31,1,1},{5,32,1,.5},{6,33,1,.3},{8,34,2,1},{9,35,2,.6},{10,36,2,.4},
                                       {12,37,3,1},{13,38,3,.7},{14,39,3,.5},{16,40,4,1},{18,41,4,.7}};
        for (const Spot& q : spots) {
            const double shown=ramp(2,4,wave(q.k)/step);
            if (q.k>=k0 && q.k<k1 && shown>0) s.patch[q.patch]+=value(f,q.k,P,seed+q.s)*F(q.much*shown);
        }
        if (k0==0 && !f.nodes) s.patch[5]=value(f,sizes,P,seed+26u)+F(.7)*value(f,sizes+1,P,seed+27u);
        if (!any(s.deep<unit)) return;
        const F mt=s.mountain, wild=F(wet)+mt;
        const bool ranges=any(mt>zero), running=any(wild>F(.15)), sandy=any(s.dunes>zero);
        if (k0==0 && !f.nodes) for (int k=sizes;k<sizes+larger;++k) {    // craters between the pixels of the map and the first size, where no spacecraft has measured the ground
            const double l=wave(k);
            const auto c=craters(f.plain[std::size_t(k)].c,lattice<F>(f.plain[std::size_t(k)],k,P),turned(k,n),seed+unsigned(k-sizes)*7u+401u,F(crater)*(unit-s.ice),l,step);
            const F on=(unit-F(.85)*s.laid)*(unit-s.deep);
            s.coarse+=c.height*F(l)*on; s.dug+=c.height*F(l)*on; s.hollow+=c.tone*on; s.laid=most(s.laid,c.laid);
        }
        for (int k=k0;k<k1;++k) {
            const double l=wave(k), shown=ramp(1.9,3.6,l/step);
            if (shown<=0) break;
            const F w=F(shown)*unknown(s,l);
            const std::uint32_t id=seed+unsigned(k)*7u;
            const auto& from=f.pushed[std::size_t(k)];
            const Three<F> x=lattice<F>(from,k,P+s.bend);
            const Noise<F> nz=noise<true>(from.c,x,id);
            const Three<F> dn=back(k,nz.d);
            // Plains roll, ranges are rough: the big folds carry the height, their flanks are finer and calmer, crests are
            // broken rock, valleys are filled. Fields of sand and ice are smooth at small sizes.
            const double small=ramp(400,20,l), rough=k<4 ? .215 : k==4 ? .18 : k==5 ? .145 : k==6 ? .12 : k<9 ? .10 : .09+.05*small;
            const F calm=unit-s.ice*(unit-F(.8)*mt);
            F slope;
            if (l<1) slope=F(.022*l)*(unit-F(.75)*s.ice)+F(.004);
            else {
                const F range=F(rough)*mix(unit,F(.30)+F(.80)*s.high,F(ramp(1,5,k)));
                const F plain=mix(F(.0085),F(.017),F(small)*(unit-F(.6)*s.sand))*mix(s.rolling,unit,F(small));
                slope=mix(plain,range,k<4 ? mix(s.fold,mt,F(k*.25)) : mt)*(F(.45)+F(.55)*calm)*F(airless ? 1.25 : 1);
            }
            const F tilt=slope*w*F(light[std::size_t(k)])*mix(F(.45),unit,s.inland)*(unit-s.deep);
            F v=nz.v;
            Three<F> dv=dn;
            if (ranges && l>30) {                    // folds with a crest a little worn: the gullies need a slope without jumps
                const F sv=root(v*v+F(.004)), q=unit-sv*F(1.9), much=mt*F(.8);
                dv=mix(dn,dn*(v/sv*F(-1.5)),much);
                v=mix(v,q*F(.8)-F(.35),much);
                s.high=mix(s.high,clamp01(q*F(1.35))*(F(.35)+F(.65)*s.high),w*F(ramp(24000,9000,l)));
            }
            F add=v*tilt*F(l);
            s.slope=s.slope+(dv-n*dot(dv,n))*tilt;
            if (k<2) s.bend=s.bend+dn*F(l*.05);
            // Gullies: water, or falling rock, carves stripes down the slope of two sizes back.
            if (running && l<24000 && l>24) {
                const F turn=root(dot(s.earlier,s.earlier));
                F cut=smooth(.012,.32,root(dot(s.slope,s.slope)))*smooth(0,.03,turn)*smooth(.15,.45,wild)*F(lerp(.35,1,wet))*(unit-F(.7)*s.ice*(unit-F(.7)*mt))*(unit-F(.8)*s.sand)
                    *mix(unit,F(.25)+F(1.1)*smooth(-.30,.35,nz.v),mt)*(unit-F(.55*ramp(1500,150,l))*mt);
                if (survey) cut*=pick(s.finer>zero,F(.6)*smooth(-.05,.45,nz.v),unit);      // a measured flank turns too little to break the stripes up: here and there, not a comb
                if (any(cut>zero)) {
                    const Three<F> side=cross(n,s.earlier*(unit/(turn+F(1e-5))));
                    const auto st=stripes(from.c,x,turned(k,side),1.35,id+3u);
                    const F deep=cut*w*F(.052*light[std::size_t(k)])*s.inland;
                    add+=deep*F(l)*(st.c-F(.35));
                    s.slope=s.slope-side*(st.s*deep*F(6.8));
                    s.hollow+=cut*st.c*w*F(.16*ramp(12000,300,l));
                }
            }
            if (crater>0 && l>1.5 && l*.2>step*.45) {
                const double share=crater*ramp(smallest,smallest*6,l);
                if (share>.004) {
                    const auto c=craters(from.c,x,turned(k,n),id+5u,F(share)*unknown(s,l*.3)*(unit-F(.75)*s.sand)*(unit-s.ice),l,step);
                    const F on=unit-F(.85)*s.laid, high=c.height*F(l)*on;
                    add+=high; s.dug+=high; s.hollow+=c.tone*on; s.laid=most(s.laid,c.laid);
                }
            }
            if (sandy && (k==5 || k==7 || k==9)) {   // giant dunes, dunes on their backs, low ones on those; nothing stands on a slip face
                const Waves<F> d=waves(f,k,P,n,l*(k==5 ? .100 : k==7 ? .072 : .034),step);
                const F supply=k==5 ? s.dunes : s.dunes*mix(F(.25),unit,s.dune)*(unit-s.lee);
                add=add*(unit-F(.85)*s.dunes)+d.height*supply*w;
                if (k==5) s.dune=clamp01(d.seen);
                s.lee=most(s.lee,d.lee*s.dunes);
                s.hollow+=(d.seen-F(.4))*F(.25)*w*supply;
            }
            s.earlier=s.before; s.before=s.slope;
            if (k<6) s.broad=s.slope;
            if (l>20) s.steep=root(dot(s.slope,s.slope));
            if (l>100) s.coarse+=add; else s.fine+=add;
        }
    }
    // What the finished relief decides: beds of rock, valley floors, woods.
    template<class F> void land(State<F>& s,const Frame<F>& f,const Three<F>& P,double step) const {
        const F unit(1), zero(0), h=s.map-s.water, base(f.base), level=base-s.water, drawn=pick(s.finer>zero,zero,unit);     // from here on heights count from the water
        const bool open=any(drawn>zero);
        // Beds lie flat; the land between them is their tops, the way down a wall and the rubble under it.
        if (beds && open) {                          // measured cliffs stand by themselves
            F flat=drawn*(unit-smooth(0,.35,s.dunes))*dry(s)*(unit-s.ice)*(unit-s.mountain)*(unit-smooth(0,1,s.deep));
            if (look.sea) flat*=smooth(20,90,h);
            flat*=smooth(.006,.05,s.steep);          // no escarpment runs over level ground
            if (any(flat>zero)) flat*=smooth(-.12,.22,s.layered+F(.15)*s.mountain);
            if (any(flat>zero)) {
                // The thickness changes with the place, so the count of beds below needs all the digits of both.
                const F thick=s.thick+F(f.thick), wavy=F(18)*value(f,7,P,seed+913u);
                F y, bed;
                for (int l=0;l<kLanes;++l) {
                    using T=std::remove_cvref_t<decltype(y.v[0])>;
                    const double a=(f.base+double(s.coarse[l])-double(s.dug[l])+double(wavy[l]))/(f.thick+double(s.thick[l])), b=std::floor(a);
                    y[l]=T(a-b); bed[l]=T(b);
                }
                F e=clamp(most(s.steep,F(.004))*F(std::max(22.,step*2.5))/thick,F(.012),F(.34));
                const F t0=clamp01(unit-e*F(3.6)), low=F(.10)*least(t0*F(5),unit), foot=low*y/most(t0,F(1e-3));
                const F rubble=mix(low,F(.46),(y-t0)/most(unit-e-t0,F(1e-3))), cliff=mix(F(.46),unit,(y-unit+e)/e);
                const F hard=smooth(.42,.62,one<F>(hash(cells(bed),Bits(17u),Bits(3u),915u)));   // some beds are hard, most are not
                const F up=mix(y,pick(y<t0,foot,pick(y<unit-e,rubble,cliff)),hard);
                s.coarse+=(up-y)*thick*flat;
                e*=most(hard,F(.02));
                const F wall=smooth(unit-e*F(1.3),unit-e*F(.8),y)*flat;
                s.bedRock=wall*F(.9);
                s.hollow-=F(.35)*flat*smooth(t0,unit-e*F(.999),y)*(unit-wall);
            }
        }
        // Rivers drain the land: hollows above the sea fill up to a flat floor, they are not holes down to it.
        if (look.sea && open) {
            const F floor=drawn*smooth(12,90,h)*least(h*F(.45),h-F(8));
            if (any(floor>zero)) {
                const F q=s.coarse+(level-floor), m=F(6)+F(.10)*planet::size(h-floor);
                s.coarse=mix(s.coarse,(floor-level)+F(.5)*(q+root(q*q+m*m)),smooth(0,12,floor));
            }
        }
        // Woods: groves and glades of three sizes, more trees in hollows and along rivers, fewer on steep ground.
        if (look.canopy && any(s.trees>F(.02)) && any(s.deep<unit)) {
            const int k=int(std::clamp(std::floor(std::log2(widest/(std::clamp(look.crownM,2.,20.)*1.7))+.5),0.,24.));
            F grove(0);
            double lost=0;
            for (int j=6;j>=2;j-=2) {
                const int q=std::max(k-j,0);
                const double a=j==6 ? .55 : j==4 ? .50 : .38, w=ramp(2,4.5,wave(q)/step);
                const auto& from=f.pushed[std::size_t(q)];
                if (w>0) grove+=F(a*w)*noise<false>(from.c,lattice<F>(from,q,P+s.bend),77u+unsigned(j)).v;
                lost+=a*(1-w)*.35;
            }
            F moist=clamp(s.hollow*F(-.45),F(-.12),F(.30));
            if (look.sea) { const F r=(s.coarse+level-h*F(.55))/(F(10)+F(.06)*h); moist+=drawn*F(.28)*exp2(least(r*r,F(40))*F(-1.4427))*smooth(12,60,h); }
            const double e=.16+lost;
            s.keep=(smooth(-e,e,grove+(s.trees-F(.42))*F(1.25)+moist)*mix(F(.5),unit,s.trees)*(unit-smooth(.55,1.0,s.steep))+F(.03)*s.trees)*smooth(.0,.02,s.trees);
            if (look.sea) s.keep*=smooth(3,8,s.coarse+s.fine+level);
        }
        // A measured shore stays where it is: what is drawn neither lifts islands out of the water nor floods the land. Lakes keep their floor.
        if (survey && look.sea && any(s.finer>zero)) {
            const F q=s.coarse+s.fine+level, u=h*pick(h<zero,F(.8),F(.25));
            const F under=pick(s.water<F(-.5),h,pick(s.water>F(.5),h,clamp(q,u*F(1.75)-unit,u)))-q;
            s.coarse+=pick(s.finer>zero,pick(h<zero,under,most(u-q,zero)),zero);
        }
    }

    IceKind iceKind() const { return {R,seed,look.pressurePa<2000 ? .22 : 1.,look.pressurePa<2000 ? 1. : 0.}; }
    // Ice has the last word: floes on the water, glaciers, the crust of a moon that still breaks (an old one has craters instead).
    template<class F> void freeze(State<F>& s,const IceField<F>& field,const Three<F>& P,const Three<F>& n,double base) const {
        const F unit(1), zero(0);
        s.iced=s.glaze=zero; s.icing={zero,zero,zero};
        if (look.icy && look.pressurePa<2000 && !look.sea) {
            const double fresh=ramp(.55,.25,look.cratered ? look.craterShare : 0);
            if (fresh<=0) return;
            const auto i=field.crust(P,n);
            s.fine+=i.up*F(fresh); s.iced=F(-fresh); s.glaze=i.bare*F(fresh); s.icing=IceField<F>::color(i,zero);
            return;
        }
        if (!any(s.ice>F(.004))) return;
        const F level=F(base)-s.water, h=s.coarse+s.fine+level, wet=look.sea ? pick(h<=zero,unit,zero) : zero;
        if (const F share=wet*s.ice; any(share>F(.004))) {
            auto i=field.sea(P,n,share);
            i.up*=smooth(0,-1.5,h);                  // no cliff where the ice lies on the beach
            F top=h; Three<F> color{zero,zero,zero};
            const F clear=field.lay(i,zero,top,color), there=wet*pick(top>h,unit,pick(top<h,unit,zero));
            s.fine+=(top-h)*wet; s.glaze=clear*wet; s.iced=there*F(2); s.icing=color*there;
        }
        if (const F share=(unit-wet)*s.ice; any(share>F(.4))) {
            const auto i=field.land(P,n,share,s.broad); const F on=(unit-wet)*i.share;
            s.fine+=i.up*(unit-wet); s.glaze+=i.bare*(unit-wet); s.iced+=on; s.icing=s.icing+IceField<F>::color(i,zero)*(unit-wet);
        }
    }

    // ----- frames --------------------------------------------------------------------------------------------------
    template<class F> void origins(Frame<F>& f,Vec bend) const {
        for (int k=0;k<sizes+2;++k) for (int moved=0;moved<2;++moved) {
            const Vec q=turned(k,moved ? f.middle*R+bend : f.middle*R)*(1/wave(k));
            auto& o=(moved ? f.pushed : f.plain)[std::size_t(k)];
            const double v[3]={q.x,q.y,q.z};
            for (std::size_t i=0;i<3;++i) { const double b=std::floor(v[i]); o.c[i]=std::uint32_t(std::int64_t(b)); o.f[i]=v[i]-b; }
        }
    }
    // Folds wider than the pixels of a measured map are in the map already.
    template<class F> F unknown(const State<F>& s,double l) const {
        const F map(look.measuredRelief ? 1-ramp(.8,2.2,l*maps.width/(2*kPi*R)) : 1);
        if (!survey) return map;
        return pick(s.finer>F(0),F(1)-smooth(1.6,4.4,F(l)/most(s.finer,F(1))),map);
    }
    // Eight places in doubles from their directions alone.
    void direct(State<Exact>& s,const std::array<Vec,kLanes>& d,double step,int upto=sizes) const {
        static const Frame<Exact> whole{};           // the planet's own middle
        Three<Exact> n, P;
        for (int l=0;l<kLanes;++l) { n.x[l]=d[std::size_t(l)].x; n.y[l]=d[std::size_t(l)].y; n.z[l]=d[std::size_t(l)].z; }
        P=n*Exact(R);
        start(s,d,step,0);
        climb(s,whole,P,n,step,0,upto);
        if (upto==sizes) { land(s,whole,P,step); freeze(s,IceField<Exact>(iceKind(),whole,step),P,n,0); }
    }
    // Relief many times wider than the tile is smooth over it: it is worked out at every eighth sample and blended.
    Frame<Real> blend(const Tile& tile,int n,double step) const {
        Frame<Real> f;
        f.middle=tile.at(.5,.5);
        const double side=tile.side(R);
        std::array<Vec,kLanes> d;
        Vec bend;
        int first=0;
        const int m=n/kLanes, per=m/kLanes+1;
        const double finer=survey ? survey->spacing(step) : 0;      // between nodes the survey must be smooth too
        if (m>=3 && side<(look.measuredRelief ? 10000 : 900) && (finer<=0 || step*kLanes*2<finer)) {   // the maps are smooth over a tile; drawn ones only past the bends of their shores, which end at 1.3 km
            // Rims of craters and crests of dunes are sharp: nodes would blunt them unless they are far wider than the tile.
            while (first<sizes && wave(first)>=side*(crater>0 ? 128 : 8)) ++first;
            State<Exact> s;
            d.fill(f.middle);
            for (int c=0;c<4;++c) d[std::size_t(c)]=tile.at(c&1,c>>1);
            start(s,d,step,0);
            bool sandy=false;
            for (int l=0;l<kLanes;++l) sandy|=s.dunes[l]>0;
            if (sandy) first=std::min(first,5);
            f.nodes=true;
        }
        if (f.nodes) {
            for (int j=0;j<=m;++j) for (int g=0;g<per;++g) {
                for (int l=0;l<kLanes;++l) d[std::size_t(l)]=tile.at(double(std::min(g*kLanes+l,m))/m,double(j)/m);
                direct(nodeStates[std::size_t(j*per+g)],d,step,first);
            }
            const auto& mid=nodeStates[std::size_t(m/2*per+m/2/kLanes)];
            const int l=m/2%kLanes;
            f.base=mid.coarse[l]; f.thick=mid.thick[l]; f.first=first;
            bend={mid.bend.x[l],mid.bend.y[l],mid.bend.z[l]};
            for (int j=0;j<=m;++j) for (int i=0;i<=m;++i) {
                const auto& s=nodeStates[std::size_t(j*per+i/kLanes)];
                float* to=&nodeValues[std::size_t(j*(m+1)+i)*numbers];
                const auto* from=reinterpret_cast<const Exact*>(&s);
                for (std::size_t q=0;q<numbers;++q) to[q]=float(from[q][i%kLanes]);
                to[index(&State<Real>::coarse)]=float(s.coarse[i%kLanes]-f.base);
                to[index(&State<Real>::thick)]=float(s.thick[i%kLanes]-f.thick);
                const std::size_t b=index(&State<Real>::bend);
                to[b]=float(s.bend.x[i%kLanes]-bend.x); to[b+1]=float(s.bend.y[i%kLanes]-bend.y); to[b+2]=float(s.bend.z[i%kLanes]-bend.z);
            }
        } else {
            State<Exact> s;
            d.fill(f.middle);
            start(s,d,step,0);
            f.base=s.map[0];
        }
        origins(f,bend);
        return f;
    }
    template<class M> static std::size_t index(M State<Real>::*field) {
        static const State<Real> s{};
        return std::size_t(reinterpret_cast<const char*>(&(s.*field))-reinterpret_cast<const char*>(&s))/sizeof(Real);
    }
    static std::array<float,4> cubic(double t) {
        return {float(-t*(t-1)*(t-2)/6),float((t+1)*(t-1)*(t-2)/2),float(-(t+1)*t*(t-2)/2),float((t+1)*t*(t-1)/6)};
    }
    static int span(double at,int m) { return std::clamp(int(std::floor(at)),1,m-2); }
    void rowOfNodes(int n,int j) const {
        const int m=n/kLanes, y=span(double(j)/kLanes,m);
        const auto w=cubic(double(j)/kLanes-y);
        const float* from=&nodeValues[std::size_t((y-1)*(m+1))*numbers];
        const std::size_t row=std::size_t(m+1)*numbers;
        const float* near=&nodeValues[std::size_t(std::clamp((j+kLanes/2)/kLanes,0,m)*(m+1))*numbers];
        for (std::size_t q=0;q<row;++q) rowValues[q]=from[q]*w[0]+from[q+row]*w[1]+from[q+2*row]*w[2]+from[q+3*row]*w[3];
        if (survey) for (std::size_t q=index(&State<Real>::water);q<row;q+=numbers) rowValues[q]=near[q];
    }
    void fromNodes(State<Real>& s,int n,const std::array<int,kLanes>& at) const {
        const int m=n/kLanes;
        Real w[4];
        std::array<int,kLanes> x;
        bool same=true;
        for (int l=0;l<kLanes;++l) {
            const double t=double(at[std::size_t(l)])/kLanes;
            x[std::size_t(l)]=span(t,m); same&=x[std::size_t(l)]==x[0];
            const auto c=cubic(t-x[std::size_t(l)]);
            for (int i=0;i<4;++i) w[i][l]=c[std::size_t(i)];
        }
        auto* to=reinterpret_cast<Real*>(&s);
        const auto nearest=[&] {                     // a level of water is there or not, nothing between
            for (int l=0;l<kLanes;++l) s.water[l]=rowValues[std::size_t(std::clamp((at[std::size_t(l)]+kLanes/2)/kLanes,0,m))*numbers+index(&State<Real>::water)];
        };
        if (same) {
            const float* from=&rowValues[std::size_t(x[0]-1)*numbers];
            for (std::size_t q=0;q<numbers;++q) to[q]=Real(from[q])*w[0]+Real(from[q+numbers])*w[1]+Real(from[q+2*numbers])*w[2]+Real(from[q+3*numbers])*w[3];
        } else for (int l=0;l<kLanes;++l) {
            const float* from=&rowValues[std::size_t(x[std::size_t(l)]-1)*numbers];
            for (std::size_t q=0;q<numbers;++q) to[q][l]=from[q]*w[0][l]+from[q+numbers]*w[1][l]+from[q+2*numbers]*w[2][l]+from[q+3*numbers]*w[3][l];
        }
        if (survey) nearest();
    }
    void edges(const Tile& tile,int n,double step,double* height) const {
        std::array<Vec,kLanes> d;
        std::array<double*,kLanes> to;
        int have=0;
        State<Exact> s;
        const auto flush=[&] {
            for (int l=have;l<kLanes;++l) d[std::size_t(l)]=d[0];
            direct(s,d,step);
            for (int l=0;l<have;++l) *to[std::size_t(l)]=std::floor((s.coarse[l]+s.fine[l])*1048576+.5)/1048576;     // a micrometre: directions of two faces differ in the last digit
            have=0;
        };
        const auto put=[&](int i,int j) {
            d[std::size_t(have)]=tile.at(double(i)/n,double(j)/n); to[std::size_t(have)]=height+(j+1)*(n+3)+i+1;
            if (++have==kLanes) flush();
        };
        for (int i=0;i<=n;++i) { put(i,0); put(i,n); }
        for (int j=1;j<n;++j) { put(0,j); put(n,j); }
        if (have) flush();
    }

    // ----- what lies there -----------------------------------------------------------------------------------------
    static Three<Real> color(const Color& c) { return {Real(c.r),Real(c.g),Real(c.b)}; }
    static Real luma(const Three<Real>& c) { return c.x*Real(.3)+c.y*Real(.59)+c.z*Real(.11); }
    static double luma(const Color& c) { return c.r*.3+c.g*.59+c.b*.11; }
    void paint(int n,double step,const double* height,Cover* cover) const {
        const int row=n+3, groups=(row+kLanes-1)/kLanes;
        // Seen from space, slopes are averaged away: what is steep there is told from slopes drawn steeper.
        const double drawn=1+(airless ? 2.1 : 1.3)*ramp(400,9000,step), per=.5/step;
        for (int j=-1;j<=n+1;++j) for (int g=0;g<groups;++g) {
            const Point& p=points[std::size_t(j+1)*std::size_t(groups)+std::size_t(g)];
            Real hx, hy, bend, h;
            std::array<int,kLanes> at;
            for (int l=0;l<kLanes;++l) {
                const int c=g*kLanes+l, i=c<=n+1 ? c : -1;
                at[std::size_t(l)]=i;
                // The border has no neighbours of its own: it takes the slope of the sample beside it.
                const int x=std::clamp(i,0,n), y=std::clamp(j,0,n);
                const double* q=height+(y+1)*row+x+1;
                hx[l]=float((q[1]-q[-1])*per); hy[l]=float((q[row]-q[-row])*per);
                bend[l]=float((q[1]+q[-1]+q[row]+q[-row]-4*q[0])/step);
                h[l]=float(height[(j+1)*row+i+1]);
            }
            const Real slope=(hx*hx+hy*hy)*Real(drawn*drawn), steep=Real(1)-Real(1)/root(Real(1)+slope);
            Cover out[kLanes];
            shade(out,p,h,steep,clamp(bend*Real(-2.2),Real(-1),Real(1)),step);
            for (int l=0;l<kLanes;++l) if (g*kLanes+l<=n+1 || g*kLanes+l==n+2) cover[(j+1)*row+at[std::size_t(l)]+1]=out[l];
        }
    }
    void shade(Cover (&out)[kLanes],const Point& p,const Real& h,const Real& steep,const Real& bend,double step) const {
        const State<Real>& s=p.s;
        const Real unit(1), zero(0), mt=s.mountain, wide=s.patch[1], mid=s.patch[2], fine=s.patch[3], finest=s.patch[4];
        const Real mott=(s.patch[0]+wide)*Real(.30)+mid*Real(.32)+fine*Real(.28), tone=(s.tone-Real(.5))*Real(1.3)+s.patch[0]*Real(.22);
        const double bare=look.herbs ? 0 : 1;
        Real temp=mix(Real(look.coldC),Real(look.hotC),s.warmth)-Real(lapse/1000)*most(h-most(s.map,zero),Real(-3000));
        // The climate of the model is some ten degrees too warm on the Earth's middle latitudes: annual mean by latitude (North 1975), nine degrees
        // of summer above it, warmer over high plateaus.
        if (look.earth) temp=least(temp,Real(38.2)-p.n.y*p.n.y*Real(42.9)+most(s.map,zero)*Real(.0016)-most(h,zero)*Real(.0065));
        const Real above=h-s.water;                   // the water
        const Real hollow=clamp01(s.hollow*Real(.5)+Real(.5));
        const Three<Real> uSoil=color(look.soil), uSand=color(look.sand);
        // Bare ground: soil on the flats, rock on slopes and crests, loose sand in its fields.
        Real rocky=clamp01(smooth(.10,.34,steep+mott*Real(.10)+most(bend,zero)*Real(.05))+mt*Real(.18)+smooth(.1,.6,mott+tone)*Real(.22*bare));
        rocky=most(rocky,s.bedRock);
        Real sandy=smooth(.36,.62,s.sand*Real(.80)+mott*Real(.42)+tone*Real(.45))*(unit-smooth(.12,.40,steep));
        Real herbMap=s.herbs, trees=s.trees;
        const Three<Real> sand=mix(uSand,uSoil,Real(.35*bare))*(unit+mott*Real(.24)+tone*Real(.22)+finest*Real(.08));
        const Three<Real> soil=uSoil*(unit+tone*Real(lerp(.75,1.05,bare))+mott*Real(.48)+finest*Real(.14));
        Real co, layer;
        turn((h+wide*Real(90)+mid*Real(22))*Real(1/(19*2*kPi)),co,layer);
        const Three<Real> rock=color(look.rock)*((unit+tone*Real(.45)+mott*Real(.34)+finest*Real(.20))*(unit+layer*Real(.2)*smooth(.16,.42,steep)*Real(.6)));
        Three<Real> col=mix(mix(soil,rock,rocky),sand,sandy);
        if (look.sea) {
            const Real beach=smooth(4.5,1.2,above+mid*Real(2))*smooth(.22,.05,steep)*(unit-Real(.55)*most(trees,herbMap));
            const Three<Real> strand=mix(uSand,Three<Real>{Real(.36),Real(.32),Real(.25)},Real(.4));
            col=mix(col,strand*mix(Real(.62),Real(1.05),smooth(.2,2,above)),beach*Real(.85));
            sandy=most(sandy,beach); trees*=unit-beach; herbMap*=unit-beach;
        }
        if (!maps.seen.empty()) {                    // the colour a satellite saw gives the tone, the drawn ground its pattern
            Three<Real> seen;
            for (int l=0;l<kLanes;++l) {
                double u, v;
                onMap({double(p.n.x[l]),double(p.n.y[l]),double(p.n.z[l])},u,v);
                const Vec c=pixels(maps.seen,maps.seenWidth,window(u,v,maps.seenWidth));
                seen.x[l]=float(c.x*c.x); seen.y[l]=float(c.y*c.y); seen.z[l]=float(c.z*c.z);
            }
            const double near=ramp(8000,200,step);
            const Real k=luma(col)*Real(1/luma(look.soil));
            col=mix(seen,mix(seen,col*(luma(seen)/most(luma(col),Real(.01))),Real(.3*near))*clamp(k,Real(.45),Real(1.7)),Real(lerp(.12,.8,near)));
        }
        Real grass(0);
        if (look.herbs) {
            Real straw=smooth(.85,.15,herbMap+mott*Real(.45)+tone*Real(.3));
            straw=most(straw,Real(.85)*smooth(12,21,temp+mott*Real(3))*smooth(.34,.04,trees+mott*Real(.10)));   // hot open country is straw most of the year
            grass=clamp01(herbMap*Real(1.2)+(mott*Real(.62)+tone*Real(.3))*(unit-herbMap*Real(.5)))*smooth(.46,.20,steep)*(unit-rocky*Real(.8));
            const Real e(.006);
            const Three<Real> herb=color(look.herb), leaf=color(look.leaf);
            const Three<Real> blade=mix(mix(herb,uSoil,Real(.24))+Three<Real>{e,e,e},mix(herb,uSoil,Real(.70))*Real(1.15),straw)*(unit+fine*Real(.28)+finest*Real(.34)+tone*Real(.25));
            col=mix(col,blade,grass*Real(.93));
            // Woods: their crowns from afar; near, where a viewer stands the trees, the floor under them.
            const double afar=ramp(1,3,step);
            const Real lum=Real(look.leaf.r*.3+look.leaf.g*.6+look.leaf.b*.1);
            const Three<Real> crown=mix(leaf,Three<Real>{Real(1.02),Real(1.05),Real(.52)}*lum,Real(.5))*Real(.62)+uSoil*Real(.02);
            col=mix(col,(uSoil*Real(.42)+leaf*Real(.12))*(unit+fine*Real(.3)+finest*Real(.3)),s.keep*Real(.55*(1-afar)))*(unit-s.keep*Real(.22*(1-afar)));
            col=mix(col,crown*(unit+mott*Real(.30)+tone*Real(.30)),least(unit,s.keep*Real(1.15))*Real(afar*.94));
        }
        // Snow: where the map says partly, the heights have it. A sample of kilometres holds both snow and ground.
        const double far=ramp(150,3000,step);
        // Its edge follows the land: up the heights, into hollows and onto slopes turned from the star; the rest is weather, in
        // patches from whole countries to a hand, the wide ones the strongest.
        const Three<Real> star=look.locked ? Three<Real>{unit,zero,zero} : Three<Real>{p.n.x,zero,p.n.z};
        const Real shade=clamp(dot(s.slope,star-p.n*dot(star,p.n)),Real(-.5),Real(.5));
        const Real edge=s.ice*(unit-s.ice)*Real(4), rise=clamp((h-most(s.map,zero))*Real(1./900),Real(-.6),Real(.6));
        const Real drift=shade*Real(.55)+(Real(.5)-hollow)*Real(-.5), weather=s.patch[5]*Real(.34)+s.patch[0]*Real(.15)+wide*Real(.10)+mid*Real(.08)+fine*Real(.06)+finest*Real(.04);
        const Real ice=clamp01(s.ice+edge*(rise*mix(Real(.40),Real(.9),mt)*Real(1-.6*far)+drift*Real(.6)));
        const Real thaw=most(mix(Real(2.6),Real(.7),mt),Real(2.6*far));
        const Real cold=look.rainMm>20 ? smooth(thaw-Real(1.3),-thaw-Real(1.3),temp-shade*Real(14)+weather*Real(9)+bend*Real(1.5)-steep*Real(4))*(unit-s.sand) : zero;
        const Real snow=clamp01(most(smooth(.38-.14*far,.56+.18*far,ice+weather*smooth(.0,.30,s.ice)-most(bend,zero)*Real(.10)),cold))
            *smooth(mix(Real(.42),Real(.62),ice),mix(Real(.24),Real(.40),ice),steep+fine*Real(.03));
        const Real pale=unit+mid*Real(.05)+finest*Real(.03);
        col=mix(col,Three<Real>{Real(.82),Real(.85),Real(.89)}*pale,snow);
        col=col*(unit+bend*mix(Real(.22),Real(.05),snow)+(hollow-Real(.5))*mix(Real(.75),Real(.10),snow));
        Real under(0);
        if (look.sea && any(above<=zero)) {              // clear water absorbs red first
            const Three<Real> bed=mix(uSand,uSoil,Real(.35))*Real(.8), deep=color(look.water);
            const auto through=[&](double k) { return exp2(most(least(above,zero)*Real((2*k+.03)*1.4427),Real(-40))); };
            const Three<Real> seen{deep.x+(bed.x-deep.x)*through(.34),deep.y+(bed.y-deep.y)*through(.055),deep.z+(bed.z-deep.z)*through(.022)};
            under=pick(above<=zero,unit,zero);
            col=mix(col,seen,under);
        }
        // Ice: on land no crevasse is deep enough to show rock, but a wall is.
        const auto floating=s.iced>Real(1.5);
        const Real frozen=clamp01(s.iced)*pick(floating,unit,unit-smooth(.38,.50,steep)), glaze=s.glaze*pick(s.iced>zero,frozen,unit);
        if (any(s.iced<zero)) { const Real on=most(zero-s.iced,zero)*Real(.72); col.x*=mix(unit,s.icing.x*Real(1/.69),on); col.y*=mix(unit,s.icing.y*Real(1/.74),on); col.z*=mix(unit,s.icing.z*Real(1/.79),on); }
        col=mix(col,s.icing,frozen);
        const Real white=mix(pick(s.iced<zero,snow*(unit-glaze),snow),pick(above>zero,unit-s.glaze,zero),frozen);
        const Real herb=grass*(unit-sandy)*(unit-frozen), dryLand=unit-under, open=dryLand*(unit-snow)*(unit-frozen);
        const auto byte=[](float v) { return std::uint8_t(std::clamp(v,0.f,1.f)*255+.5f); };
        const Three<Real> shown{root(most(col.x,Real(.002))),root(most(col.y,Real(.002))),root(most(col.z,Real(.002)))};
        const Real sands=pick(above<=zero,look.sea ? unit : zero,zero)+open*sandy, rocks=open*(unit-sandy)*rocky, soils=airless ? zero : open*(unit-sandy)*(unit-rocky), woods=pick(white>Real(.4),zero,s.keep)*dryLand*(unit-frozen);
        const Real damp=look.sea ? most(under,smooth(2.5,.3,above)*(unit-frozen)) : zero;
        for (int l=0;l<kLanes;++l) {
            Cover& c=out[l];
            c.sand=byte(sands[l]); c.soil=byte(soils[l]); c.rock=byte(rocks[l]); c.snow=byte(white[l]*dryLand[l]); c.ice=byte(glaze[l]);
            c.grass=byte(herb[l]*open[l]); c.trees=byte(woods[l]); c.wet=byte(damp[l]);
            c.color[0]=byte(shown.x[l]); c.color[1]=byte(shown.y[l]); c.color[2]=byte(shown.z[l]);
        }
    }
};
} // namespace genesis::planet
