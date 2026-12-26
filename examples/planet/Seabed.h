#pragma once
// The bed of the seas: a Surface laid over another one. On land it changes nothing. Under water it adds the forms the ground
// leaves out there and says what the bed is made of, dry and without light: whoever draws the water dims it.
//
//   shelf    sand with the ripples waves leave, blocks fallen from ledges, reefs grown over each other in warm shallow seas,
//            brown weed on cold rock
//   deep     mud, mounds of those who dig in it, bare basalt with pillows of lava, red clay below 4.5 km, nodules of manganese
//
// Forms stand on the planet's own lattices (Noise.h): coming closer only adds smaller ones, and what lives on the bed
// (examples/world/SeaLife.h) asks patch() for the very same places.
#include "Ground.h"
#include "Noise.h"
#include "Tile.h"
#include "Volcanoes.h"
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string_view>
#include <utility>
#include <vector>

namespace genesis::planet {

class Seabed final : public Surface, private Lattice {
public:
    struct Model {
        std::uint32_t seed=1;
        double coldC=-19, hotC=36;                      // what 0 and 255 of `warmth` mean
        double reefC=24.5;                              // reefs need water warmer than this
        double reefY=1.2;                               // sine of the latitude they reach; Earth .5
        std::array<float,3> rock{.19f,.18f,.17f};       // linear reflectance of the land's rock
        int width=0;                                    // of the maps below, equirectangular like Picture
        std::vector<std::uint8_t> warmth, ice;
    };
    /// What the bed is at a place, shares 0..1.
    struct Kind { float height=0, reef=0, rock=0, up=1; };
    static constexpr int kPatch=96;                     // a side of patch() in steps

    Seabed(std::unique_ptr<Surface> land, Model model) : land_(std::move(land)), m_(std::move(model)), R_(land_->radius()), sea_(land_->sea()), fire_(dynamic_cast<const Volcanoes*>(land_.get())) {}

    const Surface& land() const { return *land_; }
    const Surface* under() const override { return land_.get(); }
    /// The volcanoes under this bed; null when it was laid over bare ground.
    const Volcanoes* volcanoes() const { return fire_; }
    Surface& land() { return *land_; }
    /// Depths somebody measured, more than the map knows: a wreck lies there. The bed is brought to them over ten kilometres and is calm around.
    struct Deep { Vec at; double metres=0; };
    void deeps(std::vector<Deep> d) { deeps_=std::move(d); }
    /// A bed whose lie is laid by hand (Patches.h) and measured: no hills are added within `inner` metres, all of them from `outer` on. Its depth is left alone.
    /// `dress` says what lies there, over the bed's own colours, and keeps the reefs off; empty: the bed is as elsewhere.
    struct Still { Vec at; double inner=0, outer=0; std::function<void(Vec,double,Cover&)> dress={}; };
    void stills(std::vector<Still> s) { stills_=std::move(s); }
    /// The heights the ground under this bed was measured with, to be told of when Ground::measure() is.
    void measure(const Survey* s) { survey_=s; broken_.clear(); }
    /// Places whose measured heights a tile leans on besides its own, by the mesh they are asked with. How broken the country round a tile is
    /// comes from kilometres beyond its edge: worked out before those heights are there, neighbours made by two workers do not meet.
    /// Never those of a draft: Survey::sketch() is off while they are asked for.
    std::vector<std::pair<double,std::vector<Vec>>> leans(const Tile& tile, int n) const {
        const double cube=cubeOf(tile.side(R_)/n);
        std::set<std::array<double,3>> corners;
        for (int j=-1;j<=17;++j) for (int i=-1;i<=17;++i) for (int k=0;k<8;++k) {       // a little to every side, not to miss a cube the tile only touches
            const Vec p=tile.at(i/16.,j/16.)*(R_/cube); const auto c=[&](double v, int bit) { return std::floor(v+(k>>bit&1 ? .15 : -.15)); };
            const double x=c(p.x,0), y=c(p.y,1), z=c(p.z,2);
            for (int q=0;q<8;++q) corners.insert({x+(q&1),y+(q>>1&1),z+(q>>2&1)});
        }
        std::vector<std::pair<double,std::vector<Vec>>> o(2);
        for (const auto& c:corners) { const Around a=around({c[0],c[1],c[2]},cube); o[0].first=a.far; o[1].first=a.fine; o[0].second.insert(o[0].second.end(),a.wide.begin(),a.wide.end()); o[1].second.insert(o[1].second.end(),a.close.begin(),a.close.end()); }
        return o;
    }
    /// Land below the level of the sea that no sea reaches (Heights::sunken): no bed there. Asked down to kSunken.
    void drained(std::function<bool(Vec)> dry) { dry_=std::move(dry); }
    bool drained(Vec d, double h) const { return dry_ && h<sea_ && h>sea_-kSunken && dry_(d); }
    double radius() const override { return R_; }
    double sea() const override { return sea_; }
    double height(Vec direction, double step) const override {
        const Vec d=normalize(direction);
        double h=land_->height(d,step);
        const double calm=sound(d,h), z=sea_-h;
        if (!(z>0) || drained(d,h)) return h;
        const auto skin=fire_ ? fire_->skin(d) : Volcanoes::Skin{};
        static const Frame<Exact> whole{};
        Three<Exact> n{Exact(d.x),Exact(d.y),Exact(d.z)};
        return h+shape<Exact>(whole,n*Exact(R_),n,Exact(z),Exact(warm(d)),Exact(calm),Exact(rugged(d,step)),Exact(skin.lava),Exact(skin.own),Exact(skin.crust*(1-skin.pale)),Exact(skin.stack),step).add[0];
    }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override {
        land_->heights(d,step,h);
        for (std::size_t i=0;i<8;++i) if (h[i]<sea_) h[i]=height(d[i],step);
    }
    void fill(const Tile& tile, int n, double* height, Cover* cover) const override {
        land_->fill(tile,n,height,cover);
        const int row=n+3, groups=(row+kLanes-1)/kLanes;
        bool sounded=false;
        for (const auto& d:deeps_) sounded|=length(tile.at(.5,.5)-d.at)*R_<kSounded+tile.side(R_);
        for (const auto& q:stills_) sounded|=length(tile.at(.5,.5)-q.at)*R_<q.outer+tile.side(R_);
        calm_.clear();          // empty: no measured depth near this tile
        if (sounded) {
            calm_.resize(std::size_t(row*row));
            for (int j=0;j<row;++j) for (int i=0;i<row;++i) calm_[std::size_t(j*row+i)]=float(sound(tile.at(double(i-1)/n,double(j-1)/n),height[j*row+i]));
        }
        double low=1e30;
        for (int i=0;i<row*row;++i) low=std::min(low,height[i]);
        if (!(low<sea_)) return;
        const double step=tile.side(R_)/n;
        dryAt_.assign(std::size_t(row*row),0);
        if (dry_) for (int j=0;j<row;++j) for (int i=0;i<row;++i) dryAt_[std::size_t(j*row+i)]=drained(tile.at(double(i-1)/n,double(j-1)/n),height[j*row+i]);
        shapes_.resize(std::size_t(row)*std::size_t(groups));
        const Frame<Real> f=frame(tile);
        const bool hot=fire_ && fire_->near(tile);
        for (int j=0;j<row;++j) for (int g=0;g<groups;++g) {
            Three<Real> P, up;
            Real z, w, r, c(0), young(0), own(0), ore(0), stack(0);
            for (int l=0;l<kLanes;++l) {
                const int i=std::min(g*kLanes+l,row-1);
                const Vec d=tile.at(double(i-1)/n,double(j-1)/n), p=(d-f.middle)*R_;
                P.x[l]=float(p.x); P.y[l]=float(p.y); P.z[l]=float(p.z); up.x[l]=float(d.x); up.y[l]=float(d.y); up.z[l]=float(d.z);
                z[l]=dryAt_[std::size_t(j*row+i)] ? -1.f : float(sea_-height[j*row+i]); w[l]=float(warm(d)); r[l]=z[l]>0 ? float(rugged(d,step)) : 0.f; if (sounded) c[l]=calm_[std::size_t(j*row+i)];
                if (hot) { const auto k=fire_->skin(d); young[l]=k.lava; own[l]=k.own; ore[l]=k.crust*(1-k.pale); stack[l]=k.stack; }
            }
            auto& s=shapes_[std::size_t(j)*std::size_t(groups)+std::size_t(g)];
            if (!any(z>Real(0))) { s={}; continue; }
            s=shape<Real>(f,P,up,z,w,c,r,young,own,ore,stack,step);
            for (int l=0;l<kLanes;++l) if (g*kLanes+l<row) height[j*row+g*kLanes+l]+=double(s.add[l]);
        }
        edges(tile,n,step,height);
        if (cover) paint(f,tile,n,step,height,cover);
    }
    /// The bed of a small tile for whoever lives on it: (kPatch+1)^2 places. False on land.
    bool patch(const Tile& tile, Kind* out) const {
        constexpr int n=kPatch, row=n+3;
        heights_.resize(row*row); covers_.resize(row*row);
        fill(tile,n,heights_.data(),covers_.data());
        const double per=n/(2*tile.side(R_));
        bool wet=false;
        for (int j=0;j<=n;++j) for (int i=0;i<=n;++i) {
            const int k=(j+1)*row+i+1;
            const double* h=&heights_[std::size_t(k)];
            const double x=(h[1]-h[-1])*per, y=(h[row]-h[-row])*per;
            const auto& s=shapes_[std::size_t(j+1)*std::size_t((row+kLanes-1)/kLanes)+std::size_t((i+1)/kLanes)];
            const int l=(i+1)%kLanes;
            const bool under=*h<sea_ && !drained(tile.at(double(i)/n,double(j)/n),*h);
            wet|=under;
            *out++={float(*h),under ? s.reef[l] : 0.f,under ? s.rocky[l] : 0.f,float(1/std::sqrt(1+x*x+y*y))};
        }
        return wet;
    }
    /// Mean temperature of the air at a place, C.
    double airC(Vec d) const { return lerp(m_.coldC,m_.hotC,mild(d)); }

private:
    std::unique_ptr<Surface> land_;
    Model m_;
    double R_, sea_;
    const Volcanoes* fire_;
    static constexpr double kSunken=450;             // m; the shore of the Dead Sea lies 430 under the ocean
    std::function<bool(Vec)> dry_;
    mutable std::vector<std::uint8_t> dryAt_;
    std::vector<Deep> deeps_;
    std::vector<Still> stills_;
    static constexpr double kSounded=12000;
    mutable std::vector<float> calm_;
    template<class F> struct Shape { F add{0}, reef{0}, rocky{0}, stone{0}, tint{0}, hollow{0}; };
    mutable std::vector<Shape<Real>> shapes_;
    mutable std::vector<double> heights_;
    mutable std::vector<Cover> covers_;

    // Brings the height at a place to the measured depths near it; 1: level mud under a wreck, no hills or rock. The shore keeps its place,
    // but fine heights know a bay as dry land where a ship lies: there is water.
    double sound(Vec d, double& h) const {
        double calm=0;
        for (const auto& q:deeps_) {
            const double a=length(d-q.at)*R_;
            if (a>kSounded) continue;
            const double w=ramp(kSounded,1500,a)*lerp(ramp(.25,.9,(sea_-h)/q.metres),1.,ramp(2500,1500,a));
            h=lerp(h,sea_-q.metres,w); calm=std::max(calm,ramp(2600,900,a));
        }
        for (const auto& q:stills_) if (const double a=length(d-q.at)*R_; a<q.outer) calm=std::max(calm,ramp(q.outer,q.inner,a));
        return calm;
    }
    double look(const std::vector<std::uint8_t>& map, Vec d) const {
        if (map.empty()) return 0;
        const int w=m_.width, h=w/2;
        const double c=std::hypot(d.x,d.z), u=c<1e-12 ? 0 : std::atan2(-d.z,d.x)/(2*kPi)+.5, v=.5-std::atan2(d.y,c)/kPi;
        const double a=u*w-.5, b=std::clamp(v*h-.5,0.,h-1.), x=std::floor(a), y=std::min(std::floor(b),h-2.), p=a-x, q=b-y;
        const auto at=[&](int i, int j) { const int o=((int(x)+i)%w+w)%w; return double(map[std::size_t(int(y)+j)*std::size_t(w)+std::size_t(o)]); };
        return lerp(lerp(at(0,0),at(1,0),p),lerp(at(0,1),at(1,1),p),q)/255;
    }
    double mild(Vec d) const { return look(m_.warmth,d); }         // 0..1 between coldC and hotC
    double warmth(Vec d) const override { return airC(d); }
    // Where reefs can grow, as far as warmth goes.
    /// How broken the land is, 0 for a plain covered with mud: hills within kilometres and the slope right here leave the rock bare.
    /// Worked out at the corners of cubes in space, so tiles that meet agree, and coarser for large tiles.
    static double cubeOf(double step) { double cube=1200; while (cube<step*32) cube*=2; return cube; }
    double rugged(Vec d, double step) const {
        const double cube=cubeOf(step);
        const Vec p=d*(R_/cube); const double x=std::floor(p.x), y=std::floor(p.y), z=std::floor(p.z), u=p.x-x, v=p.y-y, w=p.z-z;
        double o=0;
        for (int k=0;k<8;++k) {
            const Vec at{x+(k&1),y+(k>>1&1),z+(k>>2&1)};
            o+=(k&1 ? u : 1-u)*(k&2 ? v : 1-v)*(k&4 ? w : 1-w)*broken(at,cube);
        }
        return o;
    }
    /// Where the land is asked for the corner of a cube: five places 4 km apart, then three close together. Wide cubes ask a wide mesh, so
    /// that a large tile leans on no more than a few pieces of the survey.
    struct Around { std::array<Vec,5> wide; std::array<Vec,3> close; double far=0, fine=0, near=0; };
    Around around(Vec at, double cube) const {
        const Vec d=normalize(at), a=normalize(cross(std::fabs(d.y)<.9 ? Vec{0,1,0} : Vec{1,0,0},d)), b=cross(d,a);
        const auto q=[&](double x, double y) { return normalize(d+a*(x/R_)+b*(y/R_)); };
        Around o; o.fine=cube/20; o.far=std::max(o.fine,960.); o.near=cube/8;
        const double w=std::max(4000.,o.far*4);
        o.wide={q(0,0),q(w,0),q(-w,0),q(0,w),q(0,-w)}; o.close={q(0,0),q(o.near,0),q(0,o.near)};
        return o;
    }
    double broken(Vec at, double cube) const {
        const std::array<std::int64_t,4> key{std::int64_t(at.x),std::int64_t(at.y),std::int64_t(at.z),std::int64_t(cube)};
        const auto known=survey_ ? survey_->arrivals() : 0;
        if (const auto f=broken_.find(key);f!=broken_.end() && (!f->second.guess || f->second.known==known)) return f->second.value;
        if (broken_.size()>20000) broken_.clear();
        const auto before=survey_ ? survey_->guesses() : 0;
        // A draft asks here as well, and what it gets is kept for every tile after it: from the few wide pieces of a draft it was another number, and a
        // worker that had made one laid its tiles a hand higher or lower than all the others did.
        const bool drafts=survey_ && survey_->sketch(false);
        const Around o=around(at,cube);
        double s[5], m=0, q=0; for (int k=0;k<5;++k) m+=(s[k]=land_->height(o.wide[std::size_t(k)],o.far))/5; for (double e:s) q+=(e-m)*(e-m)/5;
        const double here=land_->height(o.close[0],o.fine), slope=std::hypot(land_->height(o.close[1],o.fine)-here,land_->height(o.close[2],o.fine)-here)/o.near;
        const double value=ramp(120,900,std::sqrt(q))*.75+ramp(.10,.45,slope)*.5;
        if (survey_) survey_->sketch(drafts);
        broken_[key]={value,known,survey_ && survey_->guesses()!=before};
        return value;
    }
    struct Rugged { double value=0; std::uint64_t known=0; bool guess=false; };      // guess: worked out before the survey had what it takes
    mutable std::map<std::array<std::int64_t,4>,Rugged> broken_;
    const Survey* survey_=nullptr;
    double warm(Vec d) const {
        const double t=(m_.reefC-m_.coldC)/std::max(1.,m_.hotC-m_.coldC);
        double free=1; for (const auto& q:stills_) if (q.dress) if (const double a=length(d-q.at)*R_; a<q.outer) free=std::min(free,ramp(q.inner,q.outer,a));
        return free*ramp(t-.03,t+.03,mild(d))*(1-look(m_.ice,d))*(1-ramp(m_.reefY-.05,m_.reefY+.05,std::fabs(d.y)));
    }
    Frame<Real> frame(const Tile& tile) const {
        Frame<Real> f;
        f.middle=tile.at(.5,.5);
        for (int k=0;k<sizes;++k) {
            const Vec q=turned(k,f.middle*R_)*(1/wave(k));
            const double v[3]={q.x,q.y,q.z};
            for (std::size_t i=0;i<3;++i) { const double b=std::floor(v[i]); f.plain[std::size_t(k)].c[i]=std::uint32_t(std::int64_t(b)); f.plain[std::size_t(k)].f[i]=v[i]-b; }
        }
        return f;
    }

    // ----- one thing in a cell of the lattice, standing on the ground --------------------------------------------------
    template<class F> struct Dome { F high, tone, round; };       // height in cells, a number of its own, its share of its size
    /// keep: share of cells that have one; r0..r1: size in cells; block: 0 round, else a stone with five uneven sides.
    template<class F> static Dome<F> domes(const std::array<std::uint32_t,3>& from, const Three<F>& at, const Three<F>& n, std::uint32_t s, const F& keep, double r0, double r1, bool block) {
        const F half(.5), unit(1), zero(0);
        Dome<F> best{zero,zero,zero};
        if (!any(keep>zero)) return best;
        const Three<F> f{at.x-half,at.y-half,at.z-half}, fl{whole(f.x),whole(f.y),whole(f.z)}, w=f-fl;
        const Bits x=cells(fl.x)+Bits(from[0]), y=cells(fl.y)+Bits(from[1]), z=cells(fl.z)+Bits(from[2]);
        for (unsigned k=0;k<8;++k) {
            const unsigned i=k&1, j=(k>>1)&1, l=k>>2;
            const Bits h=hash(x+Bits(i),y+Bits(j),z+Bits(l),s);
            const F a=one<F>(h);
            if (!any(a<keep)) continue;
            const Three<F> r=three<F>(h);
            Three<F> c{F(double(i))+(r.x-half)*F(.6)-w.x,F(double(j))+(r.y-half)*F(.6)-w.y,F(double(l))+(r.z-half)*F(.6)-w.z};
            const F off=dot(c,n), on=smooth(.42,.30,size(off));      // cells whose thing hangs over or under the ground
            if (!any(on>zero)) continue;
            c=c-n*off;
            const F rad=mix(F(r0),F(r1),fract(a*F(53.3)));
            Three<F> e{r.y-half+F(.001),r.z-half+F(.001),r.x-half+F(.001)};
            e=e*(unit/root(dot(e,e)));
            c=c+e*(dot(c,e)*(F(.24)*r.z-F(.12)));
            F d=root(dot(c,c)), high;
            if (block) {
                Three<F> t=e-n*dot(e,n)+n*F(1e-4);
                t=t*(unit/root(dot(t,t)));
                const F qx=dot(c,t), qy=dot(c,cross(n,t));
                F g(0);
                for (int side=0;side<5;++side) {
                    const F v=fract(a*F(91.7+37.3*side)+r.x);
                    F co, si;
                    turn((F(double(side))+(v-half)*F(.4))*F(.2),co,si);
                    g=most(g,(qx*co+qy*si)/(F(.70)+F(.34)*fract(v*F(7.3))));
                }
                d=mix(d,g,F(.45))/rad;
                const F body=(F(.72)+F(.45)*r.x)*power(most(unit-d*d*d,zero),.9), top=F(.50)+F(.34)*r.y+(r.z-F(.35))*qx/rad*F(.8)+F(.25)*qy/rad;
                const F m=clamp01(half+half*(top-body)*F(1/.16));
                high=most(mix(top,body,m)-F(.16)*m*(unit-m),zero)*mix(unit,body,F(.15));
            } else {
                d=d/rad;
                high=root(most(unit-d*d,zero));
            }
            high=pick(d<unit,high,zero)*rad*on*smooth(zero,F(.05),keep-a);
            const auto more=high>best.high;
            best.high=pick(more,high,best.high); best.tone=pick(more,fract(a*F(17.3)),best.tone); best.round=pick(more,high/rad,best.round);
        }
        return best;
    }

    // ----- the forms ---------------------------------------------------------------------------------------------------
    template<class F> Shape<F> shape(const Frame<F>& f, const Three<F>& P, const Three<F>& up, const F& depth, const F& warm, const F& calm, const F& rough, const F& young, const F& own, const F& ore, const F& stack, double step) const {
        const F unit(1), zero(0), z=most(depth,zero), on=smooth(.4,7,z), far=smooth(60,900,z);
        const F broad=value(f,4,P,m_.seed+901u), patchy=value(f,7,P,m_.seed+902u);
        Shape<F> o;
        o.rocky=clamp01(rough+smooth(.05,.55,broad+patchy*F(.45))*mix(F(.55),F(.35),far))*(unit-calm);
        o.reef=warm*smooth(1.5,4,z)*smooth(55,25,z)*smooth(-.80,-.25,patchy+broad*F(.5)+value(f,10,P,m_.seed+903u)*F(.25));
        o.rocky=most(o.rocky,most(young,ore)); o.reef=o.reef*(unit-young);
        const F loose=(unit-o.rocky)*(unit-o.reef), bare=smooth(.35,.7,o.rocky)*(unit-o.reef), hard=most(o.rocky,o.reef*F(.55));
        // Hills of kilometres ask whether the country is rock, not whether this patch of it is: turned on and off by patches of a hundred metres
        // they stood as pillars.
        const F country=clamp01(rough+smooth(-.6,1.0,broad)*mix(F(.55),F(.35),far))*(unit-calm)*(unit-o.reef);
        const bool shallow=any(z<F(70)), reefs=any(o.reef>F(.02)), abyss=any(far>F(.3)) || any(young>F(.05)), plain=any(loose>F(.05));
        F add(0), below(0);
        for (int k=2;k<sizes-1;++k) {
            const double l=wave(k), shown=ramp(1.9,3.6,l/step);
            if (shown<=0) break;
            const F w=F(shown)*on*mix(unit,F(ramp(9,1.5,l)*.6),calm);
            const auto& from=f.plain[std::size_t(k)].c;
            const Three<F> x=lattice<F>(f.plain[std::size_t(k)],k,P), n=turned(k,up);
            const F nz=noise<false>(from,x,m_.seed+910u+unsigned(k)).v;
            const double small=ramp(200,2,l);
            const F ridge=F(.42)-F(1.5)*root(nz*nz+F(.01)), v=mix(nz,ridge,(l>300 ? smooth(.15,.95,country) : bare)*F(.75));       // bare rock breaks into ledges
            // On a plain of mud rock shows through in places, but the lie of the land stays gentle: only broken country is steep.
            const F firm=mix(l>300 ? country : hard,most(rough*rough,most(young,o.reef*F(.55))),far*F(ramp(5,30,l)));
            const F slope=mix(F(lerp(.022,.006,small)),F(lerp(.17,.13,small)),firm)*F(std::min(1.,1300/l));     // what is wider and higher the map would know
            add+=least(slope*F(l)*mix(F(.25),unit,most(far,F(small))),z*F(.3))*w*v*(unit-own*F(.85*ramp(12,60,l)));
            o.hollow+=v*F(shown*.10*ramp(60,4,l))*o.rocky;
            if (reefs && l<1.6) {                       // knobs and folds of the colonies themselves
                const F knob=F(.45)-F(1.9)*root(nz*nz+F(.0016));
                add+=knob*F(l*(l>.3 ? .20 : .13))*w*o.reef*(F(.6)+F(.8)*o.tint); below+=knob*F(shown*(l>.3 ? .5 : .35));
            }
            if (l<2.6 && l>.04) {                       // blocks fallen from the ledges; in the deep the smaller ones, as the nodules, are stones of Scree.h
                const auto d=domes(from,x,n,m_.seed+930u,mix((F(.10)+F(.35)*o.rocky)*smooth(-.35,.4,patchy*F(.5)+nz)*(unit-o.reef)*(l<1 ? smooth(90,60,z) : unit-far*smooth(.75,.35,o.rocky)),F(.80),ore*F(ramp(2.2,.7,l))),.10,.36,true);
                const F h=least(d.high*F(l)*(F(.45)+F(.3)*d.tone)*F(lerp(1,.55,ramp(.7,2.4,l))),z*F(.5))*w;
                add+=h; o.stone=most(o.stone,smooth(0,.05,d.high)*F(shown)); o.tint=pick(d.high>zero,d.tone,o.tint);
            }
            if (l<9.5 && l>.15 && any(stack>zero)) {    // blocks a volcano has thrown out, heaped or alone in its ash
                const auto d=domes(from,x,n,m_.seed+945u,stack*(l>.7 ? F(l>2.4 ? .42 : .62) : F(.62)*smooth(.76,.95,stack)),.10,.42,true);
                const F h=least(d.high*F(l)*(F(.50)+F(.35)*d.tone),z*F(.5))*w;
                add+=h; o.stone=most(o.stone,smooth(0,.05,d.high)*F(shown)); o.tint=pick(d.high>zero,most(d.tone,F(.05)),o.tint);
            }
            if (reefs && k>=13 && k<=17) {              // heads of coral grown over each other
                const auto d=domes(from,x,n,m_.seed+950u,o.reef*F(k<14 ? .40 : .55),.20,.46,false);
                add+=least(d.high*d.round*F(l*(k<14 ? 1.25 : .9)),z*F(.45))*w;
                o.hollow+=pick(d.high>zero,(d.round-F(.4))*F(shown*.5),zero); o.tint=mix(o.tint,d.tone,pick(d.high>zero,F(.6),zero));
            }
            if (abyss && k>=14 && k<=16) {              // pillows of lava
                const F there=most(bare*smooth(.4,.7,far),young)*(unit-ore*F(.8));        // under a talus of fallen chimneys no pillow shows
                const auto d=domes(from,x,n,m_.seed+960u,F(.92)*smooth(.1,.3,there),.34,.52,false);
                add+=d.high*mix(d.round,unit,F(.4))*F(l*.75)*w*there; o.hollow+=pick(d.high>zero,(d.round-F(.5))*F(shown*.6),zero)*there; o.tint=pick(d.high>zero,d.tone,o.tint);
            }
            if (k==15 && abyss && plain) {              // mounds of those who dig
                const auto d=domes(from,x,n,m_.seed+980u,F(.14)*smooth(.3,.5,far)*smooth(.5,.4,o.rocky),.12,.30,false);
                add+=d.high*d.round*d.round*F(l*.42)*w;
            }
            if ((k==16 || k==17) && shallow && plain) { // ripples the waves leave on sand
                const F there=loose*smooth(70,25,z);
                const Three<F> across{F(.80)+patchy*F(.8),F(.25)-patchy*F(.4),F(.55)};
                const auto s=stripes(from,x,across,1.6,m_.seed+990u);
                add+=F(l*.055)*(s.c*F(.5)+s.s*F(.18))*w*there; o.hollow+=s.c*F(shown*.18)*there;
            }
        }
        o.hollow+=below*o.reef*F(.45);
        o.add=pick(depth>zero,least(add,z*F(.8)),zero);
        o.reef*=on; o.stone*=on;
        return o;
    }

    // Two tiles that meet work their common edge out from the same directions, so they give the same bits.
    void edges(const Tile& tile, int n, double step, double* height) const {
        std::array<Vec,kLanes> d;
        std::array<int,kLanes> to;
        int have=0;
        static const Frame<Exact> whole{};
        const auto flush=[&] {
            Three<Exact> u;
            Exact z, w, r, c(0), young(0), own(0), ore(0), stack(0);
            for (int l=0;l<kLanes;++l) {
                const std::size_t k=std::size_t(l<have ? l : 0);
                const double base=bases_[k];
                u.x[l]=d[k].x; u.y[l]=d[k].y; u.z[l]=d[k].z; z[l]=sea_-base; w[l]=warm(d[k]); r[l]=rugged(d[k],step); if (fire_) { const auto q=fire_->skin(d[k]); young[l]=q.lava; own[l]=q.own; ore[l]=double(q.crust*(1-q.pale)); stack[l]=q.stack; }
                if (!calm_.empty()) c[l]=double(calm_[std::size_t(to[k])]);
            }
            const auto s=shape<Exact>(whole,u*Exact(R_),u,z,w,c,r,young,own,ore,stack,step);
            for (int l=0;l<have;++l) height[to[std::size_t(l)]]=std::floor((bases_[std::size_t(l)]+s.add[l])*1048576+.5)/1048576;
            have=0;
        };
        const int row=n+3, groups=(row+kLanes-1)/kLanes;
        const auto put=[&](int i, int j) {
            const int at=(j+1)*row+i+1;
            const double was=double(shapes_[std::size_t(j+1)*std::size_t(groups)+std::size_t((i+1)/kLanes)].add[(i+1)%kLanes]), base=std::floor((height[at]-was)*1048576+.5)/1048576;
            if (!(base<sea_) || dryAt_[std::size_t(at)]) return;
            d[std::size_t(have)]=tile.at(double(i)/n,double(j)/n); to[std::size_t(have)]=at; bases_[std::size_t(have)]=base;
            if (++have==kLanes) flush();
        };
        for (int i=0;i<=n;++i) { put(i,0); put(i,n); }
        for (int j=1;j<n;++j) { put(0,j); put(n,j); }
        if (have) flush();
    }
    mutable std::array<double,kLanes> bases_{};

    // ----- what lies there ---------------------------------------------------------------------------------------------
    void paint(const Frame<Real>& f, const Tile& tile, int n, double step, const double* height, Cover* cover) const {
        const int row=n+3, groups=(row+kLanes-1)/kLanes;
        const bool hot=fire_ && fire_->near(tile);
        const Real unit(1), zero(0);
        const auto rgb=[](double r, double g, double b) { return Three<Real>{Real(r),Real(g),Real(b)}; };
        const auto patch=[&](int k, const Three<Real>& P, std::uint32_t s) { const double w=ramp(2,4,wave(k)/step); return w>0 ? value(f,k,P,m_.seed+s)*Real(w) : Real(0); };
        for (int j=0;j<row;++j) for (int g=0;g<groups;++g) {
            const auto& s=shapes_[std::size_t(j)*std::size_t(groups)+std::size_t(g)];
            Three<Real> P;
            Real z, slope, bend, cold, young(0), crust(0), pale(0), iron(0), ash(0), pumice(0), mats(0);
            bool under=false;
            for (int l=0;l<kLanes;++l) {
                const int i=std::min(g*kLanes+l,row-1), x=std::clamp(i,1,row-2), y=std::clamp(j,1,row-2);
                const double* q=height+y*row+x;
                const double hx=(q[1]-q[-1])*.5/step, hy=(q[row]-q[-row])*.5/step;
                slope[l]=float(1/std::sqrt(1+hx*hx+hy*hy)); bend[l]=float((4*q[0]-q[1]-q[-1]-q[row]-q[-row])/step*2.2);
                z[l]=dryAt_[std::size_t(j*row+i)] ? -1.f : float(sea_-height[j*row+i]); under|=z[l]>0;
                const Vec d=tile.at(double(i-1)/n,double(j-1)/n), p=(d-f.middle)*R_;
                P.x[l]=float(p.x); P.y[l]=float(p.y); P.z[l]=float(p.z);
                const double t=(m_.reefC-m_.coldC)/std::max(1.,m_.hotC-m_.coldC);
                cold[l]=float(1-ramp(t-.18,t,mild(d)));
                if (hot) { const auto k=fire_->skin(d); young[l]=k.lava; crust[l]=k.crust; pale[l]=k.pale; iron[l]=k.iron; ash[l]=k.ash; pumice[l]=k.pumice; mats[l]=k.mats; }
            }
            if (!under) continue;
            bend=clamp(bend,Real(-1),Real(1));
            const Real n2=patch(8,P,34)+patch(9,P,35)*Real(.6)+patch(10,P,36)*Real(.4), n3=patch(12,P,37)+patch(13,P,38)*Real(.7)+patch(14,P,39)*Real(.5), n4=patch(16,P,40)+patch(18,P,41)*Real(.7);
            const Real far=smooth(80,900,z), red=smooth(4800,5900,z), hollow=clamp(s.hollow,Real(-.5),Real(.5));
            const Three<Real> shell=mix(rgb(.60,.52,.38),rgb(.33,.28,.20),cold), mud=mix(rgb(.265,.215,.155),rgb(.235,.165,.115),red);
            const Three<Real> loose=mix(shell,mud,far)*(unit+n3*Real(.10)+n4*Real(.10)+n2*Real(.05));
            const Three<Real> stone=mix(rgb(m_.rock[0]*.8,m_.rock[1]*.8,m_.rock[2]*.8),rgb(.045,.043,.043),far)*(unit+(s.tint-Real(.5))*Real(.5)+n3*Real(.25)+n4*Real(.22));
            // Mud and sand settle on what lies flat; steep faces stay bare.
            const Real settled=smooth(.62,.94,slope+n3*Real(.05)-bend*Real(.12));
            Real bare=clamp01(s.rocky*Real(1.25)-settled*mix(Real(.85),Real(.62),far));
            bare=mix(bare,unit,young*(unit-settled*Real(.18)));                                // no mud has fallen on it yet
            bare=most(bare,s.stone*mix(Real(.7),Real(1),smooth(.35,0,settled-Real(.62))));      // dust lies thin on stones: from above they are dark spots on the mud
            Three<Real> col=mix(loose,mix(stone,rgb(.020,.019,.021)*(unit+(s.tint-Real(.5))*Real(.6)+n4*Real(.35)),young),bare);
            if (any(crust>zero)) {                      // what the springs leave: rust and black sulphide, or pale lime, silica and sulphur
                const Three<Real> rust=mix(rgb(.040,.036,.034)*(unit+(s.tint-Real(.5))*Real(1.1)+n4*Real(.5)),mix(rgb(.155,.060,.018),rgb(.23,.135,.040),smooth(-.1,.7,n4)),smooth(.12,.85,n3+n4*Real(.5))), lime=mix(rgb(.62,.60,.54),rgb(.55,.50,.27),smooth(.1,.6,n3)*(unit-pale));
                col=mix(col,mix(rust,lime,pale),crust*smooth(-.55,.25,n3+n4*Real(.5)+crust-Real(.35)));
            }
            if (any(ash>zero)) col=mix(col,mix(rgb(.040,.038,.037)*(unit+n3*Real(.30)+n4*Real(.45)),rgb(.075,.067,.060)*(unit+(s.tint-Real(.5))*Real(.9)+n4*Real(.6)+hollow*Real(.7)),s.stone),ash*Real(.94));
            if (any(pumice>zero)) col=mix(col,mix(rgb(.048,.045,.043),mix(rgb(.155,.148,.136),rgb(.070,.062,.056),smooth(.30,.95,s.tint+n3*Real(.3)))*(unit+n4*Real(.55)+hollow*Real(.6)),s.stone)*(unit+n3*Real(.15)),pumice*Real(.95));
            if (any(iron>zero)) {                       // rust in flakes: thick in the hollows, thin on what stands out
                const Three<Real> rust=mix(mix(rgb(.036,.014,.006),rgb(.098,.036,.009),smooth(-.5,.5,n3+n4*Real(.4))),rgb(.150,.082,.022),smooth(.35,1,n2+n4*Real(.6)));
                col=mix(col,rust*(unit+n4*Real(.35)),smooth(-.75,.15,n3*Real(.8)+n2*Real(.5)+iron*Real(1.5)-Real(.75)+hollow)*iron*Real(.95));
            }
            if (any(mats>zero)) col=mix(col,mix(rgb(.30,.295,.28),rgb(.20,.19,.155),smooth(0,.8,n4)),smooth(.25,.75,n3+n4*Real(.35)+mats*Real(.7)-Real(.2))*mats*Real(.85));
            if (any(s.reef>zero)) {                     // a skin of coralline pink, brown and ochre colonies with sand between
                const Real a=patch(13,P,71)+patch(15,P,72)*Real(.6), b=patch(14,P,73)+patch(16,P,74)*Real(.6);
                // Every head has the colour of its own kind: brown and ochre most of all, some olive, some pink or violet.
                const Real t=s.tint, own=t+a*Real(.06);
                Three<Real> grown=mix(rgb(.17,.095,.045),rgb(.34,.23,.085),smooth(.05,.35,own));
                grown=mix(grown,rgb(.15,.19,.065),smooth(.42,.48,own)); grown=mix(grown,rgb(.40,.28,.16),smooth(.60,.66,own));
                grown=mix(grown,rgb(.34,.12,.17),smooth(.78,.82,own)); grown=mix(grown,rgb(.20,.13,.27),smooth(.90,.93,own));
                grown=mix(grown,rgb(.36,.13,.16),smooth(.25,.7,b)*Real(.55));                                                   // crusts of coralline algae between them
                grown=mix(grown,rgb(.46,.40,.29),smooth(.45,.8,a*b*Real(2)+n4*Real(.3))*Real(.5));
                col=mix(col,grown*most((unit+n4*Real(.45)+bend*Real(.35))*(Real(.95)+hollow*Real(.9)),Real(.15)),s.reef*smooth(.30,.55,s.reef+hollow*Real(.9)+n3*Real(.25)));
            }
            const Real weed=(unit-far)*cold*smooth(40,8,z)*s.rocky;
            col=mix(col,rgb(.075,.062,.018)*(unit+n4*Real(.6)),weed*smooth(-.2,.5,n3+n2)*Real(.85));     // brown algae on cold rock
            col=col*most(unit+bend*Real(.20)+hollow*Real(.7),Real(.1));
            const auto byte=[](float v) { return std::uint8_t(std::clamp(v,0.f,1.f)*255+.5f); };
            for (int l=0;l<kLanes;++l) {
                const int i=g*kLanes+l;
                if (i>=row || !(z[l]>0)) continue;
                Cover& c=cover[j*row+i];
                // The beach goes on under the water: its wet sand turns into the sand of the bed over the first metre, not along a line.
                const Cover beach=c; const float in=std::clamp(z[l],0.f,1.f), clean=1-beach.silt/255.f, deep=clean*std::max(in*in*(3-2*in),std::max(float(bare[l]),float(s.reef[l])));      // a creek keeps its mud: no shell sand, no rock swept bare
                c={}; c.wet=255; c.silt=beach.silt; c.rock=byte(clean*std::max(bare[l],s.reef[l])); c.sand=byte(clean*(1-far[l])*(1-c.rock/255.f)); c.soil=byte((1-clean*(1-far[l]))*(1-c.rock/255.f)); c.lava=byte(bare[l]*std::max(young[l],.7f*far[l])*(1-crust[l]));
                c.color[0]=byte(std::sqrt(std::max(col.x[l],.002f))); c.color[1]=byte(std::sqrt(std::max(col.y[l],.002f))); c.color[2]=byte(std::sqrt(std::max(col.z[l],.002f)));
                for (int k=0;k<3;++k) c.color[k]=std::uint8_t(beach.color[k]+(c.color[k]-beach.color[k])*deep+.5f);
                for (const auto& q:stills_) if (q.dress) if (const Vec d=normalize(tile.at(double(i-1)/n,double(j-1)/n)); length(d-q.at)*R_<q.outer) q.dress(d,step,c);
            }
        }
    }
};
/// The bed among the surfaces laid over each other; null: a body without a sea.
inline Seabed* bedOf(Surface* s) { for (;s;s=const_cast<Surface*>(s->under())) if (auto* o=dynamic_cast<Seabed*>(s)) return o; return nullptr; }
} // namespace genesis::planet
