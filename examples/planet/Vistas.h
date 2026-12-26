#pragma once
// Places worth a journey: a Surface laid over the ground of a planet that nobody has seen. The ground alone is the same everywhere in its
// climate; here the planet gets landmarks that stand out from it, each composed as a painter would: one main form, lesser ones beside it,
// water or a clearing in front, a way for the eye to go, and a point from which it is all seen.
//
//   nothing is stored: a square of the planet holds at most one place, which follows from the seed and from what the ground is like there
//   the forms are those of the Earth: towers of limestone (Guilin, Ha Long), table mountains (Monument Valley), canyons and their loops,
//   a lone volcano over its lake (Fuji), a drowned caldera (Crater Lake), a valley cut by ice (Yosemite), a horn (Matterhorn),
//   pinnacles (Bryce, Cappadocia), painted hills (Zhangye), a sea of dunes (Rub al Khali), a floor of salt (Uyuni, Chott el Djerid),
//   a river in many arms between wooded slopes (Alaska), a gap between mountains where the star goes down
//
// A planet may ask for more of some kinds: "vistas": "canyon,buttes" among its numbers, by kNames; they still need the land that suits them.
// Which place a square gets changes when kinds are added here. One that something was built at is kept by the planet: camp.kind and camp.place
// [lat, lon, turn, seed] among its numbers, or kept: [{kind, place}, ...] for others (Look::kept).
// Dunes and floors of salt come only where they are asked for: the places of all the other planets stay where they were.
// Never on a body with a measured relief. Everything is worked out in doubles from the direction alone, so tiles meet; `step` only
// decides what a mesh can carry. No renderer here.
#include "Ground.h"
#include "Regions.h"
#include "Heat.h"
#include "Lake.h"
#include "Rivers.h"
#include "Turbid.h"
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace genesis::planet {

struct Vista {
    enum Kind : std::uint8_t { None, Towers, Bay, Buttes, Canyon, Loops, Cone, Caldera, Valley, Horn, Hoodoos, Stripes, Dunes, Playa, Braids, Gate, kKinds };
    static constexpr const char* kNames[kKinds]={"","towers","bay","buttes","canyon","loops","cone","caldera","valley","horn","hoodoos","stripes","dunes","playa","braids","gate"};
    struct Butte { double x, y, a, b, co, si, tall; };           // middle, half sizes, turn, height over the plain
    struct Pool { double x=0, y=0, a=0, b=0, level=0, co=1, si=0; };      // a lake: middle, half sizes, metres over the plain in its middle, how it is turned
    struct Eye { double x=0, y=0, up=2, tx=0, ty=0, tup=0; };    // where to stand and where to look, metres from the middle; up: over the ground there
    Kind kind=None;
    Vec at, ahead, aside;                                        // the middle; x runs ahead, y to its left
    std::uint32_t seed=0;
    double reach=0;                                              // nothing changes beyond, metres
    double base=0, bx=0, by=0;                                   // the plain that stands for the land here: height over the radius and its slopes
    double tall=0, wide=0, warmC=10;
    double trees=0, herbs=0;                                     // of the land round it, 0..1
    double rough=0;                                              // how far the mountains of the planet reach here, 0..1
    bool wet=false, frozen=false;                                // water can stand here; as ice
    std::vector<Butte> buttes;
    struct Tower { float x, y, tall, wide, co, si; std::uint32_t own; };      // no height: none in its square
    struct Grid { double cell=0; int side=0; std::vector<Tower> at; };       // squares of `cell` metres round the middle
    std::array<Grid,2> towers;                                   // great ones and small ones
    struct Fire { bool awake=false; double mouth=0, floor=0, lake=0, melt=0, x=0, y=0, way=0; double east[2]{1,0}, north[2]{0,1}; };      // a volcano's crater: radius, floor and level of the melt over `base`, radius of the lake of lava in it; the vent on its flank and where that lies seen from the middle; x and y of the place in the east and the north
    /// A side valley of a glacier: where it leaves the greater one, which way it climbs, how it bends; its floor at the mouth and at the head, metres.
    struct Branch { double x, y, co, si, length, half, low, high, bend, wall; };
    std::vector<Branch> ice;
    Pool pool;
    /// The river of a place, from where it springs to where it ends, by x: along its middle line its level only ever falls. Beyond both ends the table goes on as the land does.
    struct Course {
        static constexpr double kStep=50;
        double from=0, head=0, mouth=0, grow=1; int down=1;      // where the water rises and where it reaches the lake it ends in; metres until it is full grown; which way along x it runs
        std::vector<double> level;                               // of the water, over the radius; empty: no river
        Pool spring, end;
        explicit operator bool() const { return !level.empty(); }
        double at(double x) const { const double q=std::clamp((x-from)/kStep,0.,double(level.size()-1)-1e-9); const auto k=std::size_t(q); return level[k]+(level[k+1]-level[k])*(q-double(k)); }
        /// How much of the river there is, 0..1: a brook at its spring, all of it further down, nothing beyond its ends.
        double full(double x) const { const double u=(x-head)*down, on=std::clamp(u/50,0.,1.)*std::clamp(1-(x-mouth)*down/50,0.,1.), t=std::clamp(u/grow,0.,1.); return on*(.30+.70*t*t*(3-2*t)); }
        /// It widens where it comes to the lake and drops its sand.
        double wide(double x) const { const double t=std::clamp(1-((mouth-x)*down-end.a)/1100,0.,1.); return 1+.7*t*t*(3-2*t); }
    } course;
    Eye eye;
    Fire fire;
    double plain(double x, double y) const { return base+bx*x+by*y; }
};

class Vistas final : public Surface, private Waves {
public:
    static constexpr double kCell=85000;                         // metres, the least side of a square with one place
    Vistas(std::unique_ptr<Surface> land, const Ground& ground) : land_(std::move(land)), ground_(ground), R_(land_->radius()), regions_(ground), level_(std::max(0,int(std::floor(std::log2(R_*kPi/2/kCell))))) {
        const Look& l=ground.planet(); const double g=std::max(l.gravityG,.05);
        high_=std::clamp(std::pow(g,-.5),.6,1.7);                // strong gravity holds lower walls
        icy_=ground_.planet().icy;
        seed_=std::uint32_t(l.seed^(l.seed>>32));
    }
    /// Whether a planet has such places at all: only one whose relief is drawn.
    static bool suits(const Look& l) { return !l.measuredRelief && !l.measuredColor && !l.earth && l.radiusM>1e6; }

    const Surface* under() const override { return land_.get(); }
    double radius() const override { return R_; }
    double warmth(Vec d) const override { return land_->warmth(d); }
    double sea() const override { return land_->sea(); }
    double water(Vec direction, double step) const override {
        const Vec d=normalize(direction); const double deep=land_->water(d,step); if (step>1500) return deep;
        const double h=land_->height(d,step); const Vista* v=near(d); double x, y;
        if (v && local(*v,d,x,y)) { Form f; f.h=h; shape(*v,x,y,step,f); if (f.own>0) return std::max(deep,f.water); }
        const auto o=regions_.land(d,step,h,near_); return o.brink>o.bed ? std::max(deep,o.brink) : deep;          // no tree in a lake or a river
    }
    double height(Vec direction, double step) const override {
        const Vec d=normalize(direction); const double h=land_->height(d,step);
        return lifted(d,step,h);
    }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override {
        land_->heights(d,step,h);
        for (std::size_t i=0;i<8;++i) h[i]=lifted(d[i],step,h[i]);
    }
    void fill(const Tile& tile, int n, double* height, Cover* cover) const override {
        land_->fill(tile,n,height,cover);
        const double step=tile.side(R_)/n; const int w=n+3; if (step>Regions::kCoarse) return;
        std::vector<const Vista*> all; around(tile,step,all);
        // The country round the places first; they stand on the ground as it was and pass into it where they end.
        std::vector<Regions::Land> country(std::size_t(w*w)); bool wide=false;
        {
            for (int j=0;j<w;++j) for (int i=0;i<w;++i) { auto& o=country[std::size_t(j*w+i)]=regions_.land(tile.at(double(i-1)/n,double(j-1)/n),step,height[j*w+i],near_); wide|=o.own>0; }
        }
        if (all.empty() && !wide) return;
        std::vector<Form> forms; if (cover) forms.resize(std::size_t(w*w));
        bool any=false;
        for (int j=0;j<w;++j) for (int i=0;i<w;++i) {
            const Vec d=tile.at(double(i-1)/n,double(j-1)/n); double& h=height[j*w+i]; double x=0, y=0; bool placed=false;
            for (const Vista* v:all) if (local(*v,d,x,y)) {
                Form f; f.h=h; shape(*v,x,y,step,f);
                if (f.own<=0) break;
                Regions::Land& o=country[std::size_t(j*w+i)]; const double left=beside(f), more=(o.own>0 ? o.lift : 0)*left; f.h+=more; f.bed+=more; o.h=f.h; o.own*=left; o.beds*=left; o.bare*=left; o.salt*=left; o.lift=more; o.brink=-1e9;
                f.x=float(x); f.y=float(y); f.of=v; any=placed=true; f.lift=f.h-h; h=level(f,step);
                if (cover) forms[std::size_t(j*w+i)]=f;
                break;
            }
            if (const auto& o=country[std::size_t(j*w+i)];o.own>0 && !placed) h=round(o.h);
        }
        if (wide && cover) {
            for (int j=0;j<w;++j) for (int i=0;i<w;++i) if (const auto& o=country[std::size_t(j*w+i)];o.own>.004) {
                const int a=std::clamp(i,1,w-2), b=std::clamp(j,1,w-2); const double* q=height+b*w+a;
                regions_.paint(o,tile.at(double(i-1)/n,double(j-1)/n),std::hypot((q[1]-q[-1])/(2*step),(q[w]-q[-w])/(2*step)),step,cover[j*w+i]); }
        }
        if (any && cover) for (int j=0;j<w;++j) for (int i=0;i<w;++i) if (const Form& f=forms[std::size_t(j*w+i)]; f.of) {
            const int a=std::clamp(i,1,w-2), b=std::clamp(j,1,w-2); const double* q=height+b*w+a;
            const double sx=(q[1]-q[-1])/(2*step), sy=(q[w]-q[-w])/(2*step); Cover& c=cover[j*w+i];
            paint(f,std::hypot(sx,sy),(q[1]+q[-1]+q[w]+q[-w]-4*q[0])/step,step,height[j*w+i],c);
            if (f.brink<-1e8 || f.of->frozen || f.own<.9) continue;
            // The line of the water runs between the points of the mesh, by how deep it is on one side and how high the land on the other.
            const Form* at=&forms[std::size_t(b*w+a)]; const double deep=f.brink-f.bed; double most=0; c.deep=float(c.lake>127 ? std::max(deep,.001) : std::min(deep,0.));
            if (at->brink>-1e8) for (const Form* o:{at+1,at-1,at+w,at-w}) if (o->of && o->brink>-1e8) most=std::max(most,std::fabs(o->brink-o->bed-(at->brink-at->bed)));
            if (most>0) { const double share=std::clamp(.5+deep/(2*most),0.,1.); c.lake=std::uint8_t(c.lake>127 ? std::max(128.,std::ceil(share*255)) : std::min(127.,share*255)); }
            if (c.lake>127) wade(f,tile.at(double(i-1)/n,double(j-1)/n),deep,step,c); else c.shoal=std::uint8_t(std::clamp(f.river.washed*f.own,0.,1.)*255);
        }
    }

    /// The place of the square a direction lies in; null where it holds none.
    const Vista* near(Vec d) const {
        double a, b; const int face=faceOf(d,a,b), m=1<<level_;
        return cell(face,std::clamp(int((a+1)*.5*m),0,m-1),std::clamp(int((b+1)*.5*m),0,m-1));
    }
    /// How much of the wide land that belongs to places (Regions.h) lies at a point, 0..1.
    double country(Vec d) const { return regions_.land(d,30,land_->height(d,30),near_).own; }
    /// The wide land at a point, for whoever asks after its rivers.
    Regions::Land wide(Vec d, double step) const { return regions_.land(d,step,land_->height(d,step),near_); }
    /// How a camera over the ground is told to stand there: the point in the middle of the picture, metres to it, degrees from straight down and from north.
    struct Pose { double lat=0, lon=0, distance=0, tilt=0, heading=0; };
    /// The place on the planet that has the star overhead when it stands in the gap of a Gate, its whole disc just clear of the last mountains (a
    /// very wide one half behind them). It goes down due west or comes up due east there, as at the equinox of any planet that turns; false for
    /// other kinds and where the star never moves.
    bool dusk(const Vista& v, double& lat, double& lon) const {
        if (v.kind!=Vista::Gate || ground_.planet().locked) return false;
        const Vec stand=at(v,v.eye.x,v.eye.y); const double up=skyline(v)+over(); const Vec level=normalize(v.ahead-stand*dot(v.ahead,stand)), star=level*std::cos(up)+stand*std::sin(up); lat=latitude(star); lon=longitude(star); return true;
    }
    /// Whether the star of a locked planet, which never moves, is seen over what stands before the eye of a Gate. True for all the rest.
    bool open(const Vista& v) const { return v.kind!=Vista::Gate || !ground_.planet().locked || std::asin(std::clamp(at(v,v.eye.x,v.eye.y).x,-1.,1.))>skyline(v)+over()*.8; }
    Pose pose(const Vista& v) const {
        const auto e=seat(v); const auto top=[&](Vec d) { return R_+std::max(height(d,4),std::max(sea(),-1e5)); };
        const Vec stand=at(v,e.x,e.y), eye=stand*(top(stand)+e.up), aim=at(v,e.tx,e.ty)*(R_+v.plain(e.tx,e.ty)+e.tup)-eye; const Vec level=normalize(aim-stand*dot(aim,stand));
        // Such a camera looks at the ground, so never over the horizon; a farther point under the same look keeps the picture.
        for (double down=std::max(-std::asin(dot(normalize(aim),stand)),.012);down<1.5;down=down*1.25+.004) {
            const Vec way=level*std::cos(down)-stand*std::sin(down); double was=0;
            for (double t=e.up*.5;t<30000;was=t,t+=std::max(t*.02,2.)) if (Vec q=eye+way*t; length(q)<top(normalize(q))) {
                double a=was, b=t; for (int k=0;k<14;++k) { const double m=(a+b)*.5; const Vec w=eye+way*m; (length(w)<top(normalize(w)) ? b : a)=m; }
                const Vec w=normalize(eye+way*b), back=way*-1, ahead=normalize(way-w*dot(way,w)), east=normalize(std::fabs(w.y)>.9999 ? Vec{0,0,1} : cross({0,1,0},w)), north=cross(w,east);
                if (const double tilt=std::acos(std::clamp(dot(back,w),-1.,1.)); tilt<1.555) return {latitude(w),longitude(w),b,tilt*180/kPi,std::atan2(dot(ahead,east),dot(ahead,north))*180/kPi};
                break;
            }
        }
        return {latitude(v.at),longitude(v.at),v.reach,60,0};
    }
    /// Up to `count` of the finest places all over the planet, as unlike each other as it has them.
    std::vector<const Vista*> finest(int count, int looks=1200) const {
        std::vector<std::vector<const Vista*>> by(Vista::kKinds); const int m=1<<level_;
        for (int k=0, seen=0;k<looks*5 && seen<looks;++k) {
            const std::uint32_t h=hash(k,977,seed_), g=hash(int(h),k,seed_+5); const int face=int(h%6u), x=int((h>>8)%unsigned(m)), y=int((g>>8)%unsigned(m));
            const double noon=ground_.planet().locked ? Tile{face,level_,x,y}.at(.5,.5).x : 1; if (noon<0 || (noon>.12 && noon<.25)) continue;
            const auto* v=cell(face,x,y); if (noon<.25 && !(v && v->kind==Vista::Gate)) continue;      // where the star never rises there is nothing to look at; at the edge of the day it never goes down
            ++seen; if (v && open(*v)) {
                auto& to=by[v->kind]; if (std::find(to.begin(),to.end(),v)==to.end()) to.push_back(v); }
        }
        std::stable_partition(by[Vista::Cone].begin(),by[Vista::Cone].end(),[](const Vista* v) { return v->fire.awake; });      // one at work before those asleep
        // A planet that is hot enough shows one at work, however rare they are on it.
        if (auto& cones=by[Vista::Cone]; cones.empty() || !cones.front()->fire.awake) for (const auto& b:fires(12)) if (!ground_.planet().locked || b.place->at.x>.25) { cones.insert(cones.begin(),b.place); break; }
        std::vector<const Vista*> out;
        for (std::size_t round=0;round<8 && int(out.size())<count;++round) for (int k=1;k<Vista::kKinds && int(out.size())<count;++k) if (by[std::size_t(k)].size()>round) out.push_back(by[std::size_t(k)][round]);
        return out;
    }
    /// Every volcano at work on the planet, `most` at the utmost, in an order that never changes: a sample of the planet, not all of it on a large one, but never none where there is one.
    /// With the number of its square, by which burns() finds it again.
    struct Burning { std::uint32_t square; const Vista* place; };
    std::vector<Burning> fires(int most) const {
        std::vector<Burning> out; if (awakeShare(ground_.planet().heat)<=0) return out; const int m=1<<level_, all=6*m*m;
        for (int k=0;k<all && (k<3000 || out.empty()) && int(out.size())<most;++k) { const auto n=std::uint32_t(std::int64_t(k)*7919%all); if (const auto* v=burns(n)) out.push_back({n,v}); }
        return out;
    }
    /// All of them within so many metres of a direction.
    std::vector<Burning> firesNear(Vec mid, double reach) const {
        std::vector<Burning> out; if (awakeShare(ground_.planet().heat)<=0) return out; const int m=1<<level_; const Vec e=normalize(std::fabs(mid.y)>.9999 ? Vec{0,0,1} : cross({0,1,0},mid)), n=cross(mid,e); const double step=R_*1.1/m; const int k=int(std::ceil(reach/step));
        for (int j=-k;j<=k;++j) for (int i=-k;i<=k;++i) {
            double a, b; const int face=faceOf(normalize(mid+e*(i*step/R_)+n*(j*step/R_)),a,b); const auto sq=std::uint32_t((face*m+std::clamp(int((a+1)*.5*m),0,m-1))*m+std::clamp(int((b+1)*.5*m),0,m-1));
            if (std::none_of(out.begin(),out.end(),[&](const Burning& q) { return q.square==sq; })) if (const auto* v=burns(sq); v && length(v->at-mid)*R_<reach) out.push_back({sq,v});
        }
        return out;
    }
    /// What comes out of the depths, mW/m2 (Heat.h).
    double heat() const { return ground_.planet().heat; }
    const Vista* burns(std::uint32_t square) const { const auto m=1u<<level_; if (square>=6*m*m) return nullptr; const auto* v=cell(int(square/(m*m)),int(square/m%m),int(square%m)); return v && v->fire.awake ? v : nullptr; }
    /// The point of view of a place, over the ground as it is, high enough to see what it looks at.
    Vista::Eye seat(const Vista& v) const {
        auto e=v.eye; const auto top=[&](double x, double y) { return std::max(height(at(v,x,y),4),sea()); };
        const double foot=top(e.x,e.y), aim=v.plain(e.tx,e.ty)+e.tup, l=std::hypot(e.tx-e.x,e.ty-e.y); double lift=0;
        for (int k=1;k<40;++k) { const double t=k/40.*std::min(1.,2600/l), x=e.x+(e.tx-e.x)*t, y=e.y+(e.ty-e.y)*t; lift=std::max(lift,(top(x,y)+4-(foot+e.up)*(1-t)-aim*t)/(1-t*.999)); }
        e.up+=std::min(lift,260.); return e;
    }
    /// A river leaves only what it could carry: the great blocks of a dry land do not lie in its bed, its boulders come from boulders().
    bool swept(Vec d, double r) const override {
        if (r>.24) if (const Vista* v=near(d); v && v->wet) if (double x, y; local(*v,d,x,y)) { Form f; f.h=0; shape(*v,x,y,1,f); if (f.river.inside*f.own>.35 && f.river.height<1.6) return true; }
        if (r>.24 && ground_.planet().sea) if (const auto o=regions_.land(d,1,land_->height(d,1),near_); o.brink>-1e8 && o.bed-o.brink<.5) return true;
        return land_->swept(d,r);
    }
    void boulders(const Tile& t, double least, double most, std::vector<Boulder>& out) const override {
        land_->boulders(t,least,most,out); if (most<.28 || least>1.1 || t.side(R_)>500) return;
        const Vec mid=t.at(.5,.5); const Vista* v=near(mid); double x, y; if (!v || v->frozen || !v->wet || !local(*v,mid,x,y)) return;
        const double far=t.side(R_)*.8, k=std::ldexp(1.,t.level); constexpr double c=Rivers::kRock;
        for (int j=int(std::floor((y-far)/c));j<=int(std::floor((y+far)/c));++j) for (int i=int(std::floor((x-far)/c));i<=int(std::floor((x+far)/c));++i) if (Rivers::Rock o; Rivers::rock(i,j,v->seed,o) && o.r>=least && o.r<most) {
            const Vec d=at(*v,o.x,o.y); double a, b; if (faceOf(d,a,b)!=t.face || int((a+1)/2*k)!=t.x || int((b+1)/2*k)!=t.y) continue;
            Form f; f.h=land_->height(d,.05); shape(*v,o.x,o.y,.05,f); if (f.own<.9 || f.river.inside<.5 || f.brink<-1e8 || f.brink-f.bed>o.r*.9 || f.bed-f.brink>1.2) continue;      // in the deep none would be seen
            out.push_back({d,o.r,f.bed,hash(i,j,v->seed+195)});
        }
    }
    /// The direction of a place so many metres ahead and to the left of a vista's middle.
    Vec at(const Vista& v, double x, double y) const { return normalize(v.at+v.ahead*(x/R_)+v.aside*(y/R_)); }

private:
    /// How far the middle of the star's disc stands over the skyline to be seen, radians.
    double over() const { const double r=std::max(ground_.planet().starRad,.0045); return .001+(r>.009 ? r*.45 : r*1.15); }
    /// The height of the skyline in the gap, radians over the level: the mountains out to the farthest that can stand there, and the woods on them. Looked for over the width of the disc.
    double skyline(const Vista& v) const {
        const auto e=seat(v); const Look& l=ground_.planet(); const Vec stand=at(v,e.x,e.y), eye=stand*(R_+std::max(height(stand,4),std::max(sea(),-1e5))+e.up); const double wide=std::min(std::max(l.starRad,.0045),.02), wood=l.canopy && v.trees>.05 ? l.wood.heightM*1.35 : 0; double high=-1;
        for (int side=-1;side<2;++side) for (double x=400;x<140000;x+=x<32000 ? 90 : 450) {
            const Vec d=at(v,e.x+x,e.y+side*wide*x); const double h=std::max(height(d,60),std::max(sea(),-1e5)); high=std::max(high,dot(normalize(d*(R_+h+wood*ramp(.45,.25,(h-v.base)/v.tall))-eye),stand)); }
        return std::asin(high);
    }
    struct Form {
        double h=0, lift=0, own=0;                               // height; metres over the land that was; how much of the place is here, 0..1
        double mouth=0;                                          // of a river that has just run into this lake
        double water=-std::numeric_limits<double>::infinity();   // the level of a lake or a river over this point
        double bare=0, strata=0, tone=0;                         // naked rock whatever the slope; how much its beds show; brightness
        double granite=0, moss=0;                                // rock of a trough of ice; green that hangs on it
        double wood=-1, meadow=-1;                               // plants asked for, below 0: as the land has them
        double bloom=0, foam=0, gravel=0;                        // flowers; falling water; pebbles that a river has laid down
        double lava=0, warm=0, melt=0;                           // the skin of set lava, dark; ground too warm for snow; under a lake of melt, where no stone lies
        double tint=1;                                           // how far the place gives the ground its colour, rock and plants: near its own forms only
        double sand=0, salt=0;                                   // blown sand and a crust of salt over all else, 0..1
        double brink=-1e9, bed=0;                                // near water: its level there and the ground under it
        Rivers::Bed river;                                       // what a river has made here; inside 0: nothing
        float x=0, y=0; const Vista* of=nullptr;
    };
    std::unique_ptr<Surface> land_;
    const Ground& ground_;
    double R_, high_=1; bool icy_=false;
    Regions regions_;
    Regions::Lands near_=[this](Vec d) -> const std::vector<const Regions::Anchor*>& { return lands(d); };
    int level_;
    std::uint32_t seed_=0;
    mutable std::map<std::uint64_t,std::vector<const Regions::Anchor*>> lands_;
    mutable std::map<std::uint64_t,Regions::Anchor> anchors_;    // by square; the places themselves are heavy and wait until somebody comes to them
    mutable std::map<std::uint64_t,Vista> known_;                // of this worker; worked out again when it has gone

    // ----- numbers -------------------------------------------------------------------------------------------------
    /// Throws for the arguments of one call are taken into an array first: compilers count arguments in different orders, and the same planet has to come out.
    struct Dice { std::uint32_t s; double next() { s+=0x6D2B79F5u; std::uint32_t t=(s^(s>>15))*(s|1u); t^=t+(t^(t>>7))*(t|61u); return double(t^(t>>14))/4294967296.; } double in(double a, double b) { return a+(b-a)*next(); } };
    /// Slow noise all over the planet, about -1..1, waves of `l` metres.
    double broad(Vec d, double l, std::uint32_t s) const {
        const double x=d.x*R_/l+.31, y=d.y*R_/l+.57, z=d.z*R_/l+.13, fx=std::floor(x), fy=std::floor(y), fz=std::floor(z), u=x-fx, v=y-fy, w=z-fz; double o=0;
        const auto fade=[](double t) { return t*t*t*(t*(t*6-15)+10); }; const double a=fade(u), b=fade(v), c=fade(w);
        for (int k=0;k<8;++k) { const int i=k&1, j=(k>>1)&1, q=k>>2; const std::uint32_t h=hash(int(fx)+i,int(fy)+j,hash(int(fz)+q,7,s)); o+=(i ? a : 1-a)*(j ? b : 1-b)*(q ? c : 1-c)*(((h&1023u)/511.5-1)*(u-i)+(((h>>10)&1023u)/511.5-1)*(v-j)+(((h>>20)&1023u)/511.5-1)*(w-q)); }
        return o*1.5;
    }
    /// Waves of `l` and the finer ones a mesh can carry, each half as wide.
    static double rough(double x, double y, double l, int sizes, double keep, std::uint32_t s, double step) {
        double o=0, a=1; for (int k=0;k<sizes;++k,l*=.5,a*=keep) { const double w=seen(l,step); if (w<=0) break; o+=a*w*wave(x,y,l,s+unsigned(k)*17u); } return o;
    }

    // ----- where they are ------------------------------------------------------------------------------------------
    bool local(const Vista& v, Vec d, double& x, double& y) const {
        const Vec q=d-v.at; if (dot(q,q)*R_*R_>v.reach*v.reach) return false;
        x=dot(q,v.ahead)*R_; y=dot(q,v.aside)*R_; return true;
    }
    const Vista* cell(int face, int x, int y) const {
        const std::uint64_t key=(std::uint64_t(face)<<48)|(std::uint64_t(x)<<24)|std::uint64_t(y);
        const auto i=known_.find(key); const Vista* v=i!=known_.end() ? &i->second : &known_.emplace(key,whole(face,x,y)).first->second;
        return v->kind ? v : nullptr;
    }
    void around(const Tile& t, double step, std::vector<const Vista*>& out) const {
        if (step>1500 || t.level+3<level_) return;               // smaller than a step of the mesh
        const Vec mid=t.at(.5,.5); const double half=length(t.at(0,0)-mid)*1.12+2*step/R_;
        const auto take=[&](int x, int y) { if (const Vista* v=cell(t.face,x,y); v && length(v->at-mid)<half+v->reach/R_) out.push_back(v); };
        // A place keeps clear of the sides of its square, so a tile asks its own squares alone.
        if (t.level>=level_) { const int s=t.level-level_; take(t.x>>s,t.y>>s); return; }
        const int s=level_-t.level; for (int j=0;j<1<<s;++j) for (int i=0;i<1<<s;++i) take((t.x<<s)+i,(t.y<<s)+j);
    }
    /// How much of the wide land is left at a point of a place: none where the place holds, so that its water lies level.
    static double beside(const Form& f) { return 1-ramp(0,.88,f.own); }
    double lifted(Vec d, double step, double h) const {
        if (step>Regions::kCoarse) return h;
        const double more=regions_.land(d,step,h,near_).h-h; if (step>1500) return round(h+more);
        const Vista* v=near(d); double x, y;
        if (!v || !local(*v,d,x,y)) return more!=0 ? round(h+more) : h;
        Form f; f.h=h; shape(*v,x,y,step,f); f.h+=more*beside(f);
        return f.own>0 ? level(f,step) : round(h+more);
    }
    static double round(double h) { return std::floor(h*1048576+.5)/1048576; }
    static bool gives(const Vista& v, Regions::Anchor& a) {
        // The land a place asks for round it. A mountain that stands alone, dunes and rivers in their woods ask for none.
        a.at=v.at; a.ahead=v.ahead; a.aside=v.aside; a.far=130000; a.much=1; a.reach=v.kind==Vista::Canyon ? 19500 : 19000;
        switch (v.kind) {
        case Vista::Canyon: case Vista::Loops: a.kind=Regions::Canyons; return true;
        case Vista::Buttes: a.kind=Regions::Tables; return true;
        case Vista::Hoodoos: case Vista::Stripes: a.kind=Regions::Badlands; return true;
        case Vista::Towers: case Vista::Bay: a.kind=Regions::Karst; return true;
        case Vista::Playa: a.kind=Regions::Salt; return true;
        case Vista::Valley: case Vista::Horn: a.kind=Regions::Alps; a.much=1-.8*ramp(.55,.9,v.rough); if (a.much>.25) return true; a.much=0; a.far=a.reach*1.25; return true;      // in the mountains of the planet itself they have their land already
        case Vista::Gate: a.gap=true; a.far=150000; return true;
        default: a.much=0; a.far=a.reach*1.25; return true;      // only its own ground
        }
    }
    /// The places whose land can reach the square of a direction.
    const std::vector<const Regions::Anchor*>& lands(Vec d) const {
        double a, b; const int face=faceOf(d,a,b), m=1<<level_; return lands(face,std::clamp(int((a+1)*.5*m),0,m-1),std::clamp(int((b+1)*.5*m),0,m-1));
    }
    const std::vector<const Regions::Anchor*>& lands(int face, int x, int y) const {
        const std::uint64_t key=(std::uint64_t(face)<<48)|(std::uint64_t(x)<<24)|std::uint64_t(y);
        if (const auto i=lands_.find(key);i!=lands_.end()) return i->second;
        std::vector<const Regions::Anchor*> out; const Tile t{face,level_,x,y}; const Vec mid=t.at(.5,.5), east=normalize(std::fabs(mid.y)>.9999 ? Vec{0,0,1} : cross({0,1,0},mid)), north=cross(mid,east); const double half=length(t.at(0,0)-mid)*1.12;
        const auto take=[&](Vec at, double far) {
            double p, q; const int side=faceOf(at,p,q), m=1<<level_, cx=std::clamp(int((p+1)*.5*m),0,m-1), cy=std::clamp(int((q+1)*.5*m),0,m-1); const std::uint64_t own=(std::uint64_t(side)<<48)|(std::uint64_t(cx)<<24)|std::uint64_t(cy);
            auto i=anchors_.find(own); if (i==anchors_.end()) { Regions::Anchor o; const Vista v=found(side,cx,cy); if (!v.kind || !gives(v,o)) o.far=0; else if (far>0 && !o.gap && o.much>0) o.far=far, o.much=1; i=anchors_.emplace(own,o).first; }
            const auto& o=i->second; if (o.far>0 && length(o.at-mid)<half+o.far/R_ && std::find(out.begin(),out.end(),&o)==out.end()) out.push_back(&o);
        };
        for (const auto& k:ground_.planet().kept) take(direction(k.lat,k.lon),420000);
        constexpr double apart=32000; const int n=int(std::ceil((half*R_+150000)/apart));
        for (int j=-n;j<=n;++j) for (int i=-n;i<=n;++i) take(normalize(mid+east*(i*apart/R_)+north*(j*apart/R_)),0);
        return lands_.emplace(key,std::move(out)).first->second;
    }
    static double level(const Form& f, double) { return std::floor(std::max(f.h,f.water)*1048576+.5)/1048576; }

    /// What the square holds: a few places are looked at, and each land gets the form that belongs to it. Its sizes and companions come with compose().
    Vista found(int face, int cx, int cy) const {
        Vista none; Dice dice{hash(face*4096+level_,cx,seed_)^hash(cy,face,seed_+31)};
        const Look& l=ground_.planet(); const Look::Kept* kept=nullptr; Vec keptAt;
        for (const auto& k:l.kept) { double p, q; const int m=1<<level_; const Vec d=direction(k.lat,k.lon); if (faceOf(d,p,q)==face && std::clamp(int((p+1)/2*m),0,m-1)==cx && std::clamp(int((q+1)/2*m),0,m-1)==cy) kept=&k, keptAt=d; }
        if (!kept && dice.next()>.82) return none;
        const bool melt=l.vistas.find("melt")!=std::string::npos; const Surface& base=melt ? *land_ : static_cast<const Surface&>(ground_);      // rivers of rock have made that land anew (Melt.h): only volcanoes stand on it
        Vista best; double most=.12;
        const Tile square{face,level_,cx,cy};
        for (int k=0;k<(kept ? 1 : 6);++k) {
            const double px=dice.in(.30,.70), py=dice.in(.30,.70);      // one after the other: compilers take the arguments of one call in different orders
            const Vec d=kept ? keptAt : square.at(px,py); const double turn=kept ? kept->turn : dice.next()*2*kPi; const std::uint32_t own=kept ? kept->seed : dice.s;
            const Vec east=normalize(std::fabs(d.y)>.9999 ? Vec{0,0,1} : cross({0,1,0},d)), north=cross(d,east);
            // The plain that fits the land best, and how far the land departs from it.
            std::array<Vec,8> ring, wide; const double far=7000;
            for (int i=0;i<8;++i) { const double c=std::cos(i*kPi/4), s=std::sin(i*kPi/4); ring[std::size_t(i)]=normalize(d+(east*c+north*s)*(far/R_)); wide[std::size_t(i)]=normalize(d+(east*std::cos(i*kPi/4+.4)+north*std::sin(i*kPi/4+.4))*(far*.45/R_)); }
            std::array<double,8> a, b; base.heights(ring,2000,a); if (l.sea && *std::max_element(a.begin(),a.end())<-260) { dice.next(); continue; }
            if (std::array<double,8> sand{}; ground_.drowned(ring.data(),8,sand.data()) && *std::max_element(sand.begin(),sand.end())>.05) { dice.next(); continue; }      // giant dunes would bury it
            base.heights(wide,2000,b);
            double mean=0, gx=0, gy=0; for (int i=0;i<8;++i) { mean+=(a[std::size_t(i)]+b[std::size_t(i)])/16; gx+=a[std::size_t(i)]*std::cos(i*kPi/4)/(4*far); gy+=a[std::size_t(i)]*std::sin(i*kPi/4)/(4*far); }
            double off=0, low=1e9, high=-1e9; for (int i=0;i<8;++i) { off+=std::fabs(a[std::size_t(i)]-mean-far*(gx*std::cos(i*kPi/4)+gy*std::sin(i*kPi/4)))/8; low=std::min({low,a[std::size_t(i)],b[std::size_t(i)]}); high=std::max({high,a[std::size_t(i)],b[std::size_t(i)]}); }
            const auto s=ground_.site(d); const double steep=std::hypot(gx,gy), above=l.sea ? low : 1e4, flat=ramp(420,60,off)*ramp(.09,.02,steep);
            const double temp=s.warmC, green=std::max(s.trees,s.herbs*.6), drought=1-ramp(.10,.45,s.trees), ice=s.ice, air=ramp(100,2000,l.pressurePa), cool=ramp(17,6,temp);
            const double land=ramp(12,60,above)*(1-ice), rocky=l.icy ? 0 : 1; double w[Vista::kKinds]{};
            if (l.sea) {
                w[Vista::Towers]=1.15*land*flat*ramp(9,15,temp)*ramp(.25,.5,green);
                w[Vista::Bay]=2.2*ramp(-160,-70,mean)*ramp(8,-12,mean)*ramp(5,12,temp)*(1-ice)*ramp(.02,.008,steep);
                w[Vista::Buttes]=1.6*land*flat*drought; w[Vista::Canyon]=1.5*land*flat*ramp(350,800,above)*(.45+.55*drought); w[Vista::Loops]=1.2*land*flat*ramp(180,350,above)*(.35+.65*drought);
                w[Vista::Cone]=1.1*land*ramp(500,100,off); w[Vista::Caldera]=1.1*land*ramp(500,100,off); w[Vista::Valley]=1.3*land*flat*ramp(60,30,temp)*ramp(.08,.3,green); w[Vista::Horn]=1.3*ramp(12,60,above)*ramp(500,100,off)*cool;
                w[Vista::Hoodoos]=1.1*land*flat*(.3+.7*drought); w[Vista::Stripes]=1.3*land*flat*drought; w[Vista::Dunes]=w[Vista::Playa]=1.2*land*flat*drought;
            } else {
                w[Vista::Buttes]=1.2*flat*air*rocky; w[Vista::Canyon]=1.2*flat; w[Vista::Loops]=.7*flat*air*rocky; w[Vista::Cone]=.8*ramp(500,100,off)*rocky; w[Vista::Horn]=ramp(500,100,off)*(l.icy ? 1.2 : .5*air); w[Vista::Hoodoos]=flat*air*rocky; w[Vista::Valley]=l.icy ? flat : 0;
                w[Vista::Stripes]=l.flows || l.hotC>400 ? 0 : flat*air*rocky; w[Vista::Dunes]=w[Vista::Playa]=1.2*flat*air*rocky;
            }
            // Nothing is strewn evenly over a planet. Horns, troughs of ice and gaps between summits belong to its mountain belts, volcanoes to their
            // edges, tables, canyons and pinnacles to old plateaus some hundreds of kilometres wide, towers to beds of limestone; all else is empty plain.
            const double range=ramp(.60,.88,s.mountain), plateau=ramp(.24,.42,broad(d,1500e3,seed_+401u)+.35*broad(d,420e3,seed_+402u)), karst=ramp(.12,.30,broad(d,1300e3,seed_+403u)+.35*broad(d,400e3,seed_+404u)), arc=std::max(ramp(.10,.30,s.mountain)*ramp(.95,.6,s.mountain),ramp(.30,.42,broad(d,700e3,seed_+405u)));
            // Within them too they keep together, some side by side, then nothing for a day's march.
            const double knots=ramp(-.04,.12,broad(d,300e3,seed_+406u)+.5*broad(d,130e3,seed_+407u));
            const auto wanted=[&](int q) { return l.vistas.find(Vista::kNames[q])!=std::string::npos; };
            for (int q:{Vista::Buttes,Vista::Canyon,Vista::Loops,Vista::Hoodoos,Vista::Stripes}) w[q]*=plateau*(wanted(q) ? 1 : knots);
            for (int q:{Vista::Towers,Vista::Bay}) w[q]*=karst*(q==Vista::Bay || wanted(q) ? 1 : knots);
            for (int q:{Vista::Cone,Vista::Caldera}) w[q]*=arc;
            w[Vista::Valley]=range*(l.sea ? 1.5*ramp(12,60,above)*ramp(60,30,temp) : l.icy ? 1.1 : air*.5); w[Vista::Horn]=range*(l.sea ? 1.5*ramp(12,60,above)*cool : l.icy ? 1.1 : .6*air);
            // Where a star stands low for ever, or, on a planet that turns, wherever it goes down.
            w[Vista::Braids]=l.sea ? 2.0*land*flat*ramp(.35,.6,s.trees)*ramp(23,15,temp)*ramp(-2,3,temp)*std::max(plateau,ramp(.15,.40,s.mountain)) : 0;
            const Vec dusk=l.locked ? normalize(Vec{1,0,0}-d*d.x) : east*(own&1 ? 1. : -1.);       // to the star; land that falls away there leaves it no mountains to go down behind
            w[Vista::Gate]=ramp(-.030,-.008,gx*dot(dusk,east)+gy*dot(dusk,north))*(l.sea ? 1.1*ramp(12,60,above) : 1.0*air)*std::max(range,ramp(500,100,off)*(l.locked ? 1. : ramp(.10,.35,s.mountain)))*(!l.locked ? 1 : d.x>.030 && d.x<.066 ? 5 : 0);
            if (melt) for (int q=1;q<Vista::kKinds;++q) if (q!=Vista::Cone) w[q]=0;
            if (kept) for (int q=1;q<Vista::kKinds;++q) w[q]=kept->kind==Vista::kNames[q] ? 9 : 0;
            // Sand and salt stand only where they are asked for; there, rivers of stones and gaps between mountains wait to be asked too. A kind left out
            // takes no throw of the dice, so the places of planets made before it stay where they were.
            const auto asked=[&](int q) { return l.vistas.find(Vista::kNames[q])!=std::string::npos; }; const bool sandy=asked(Vista::Dunes) || asked(Vista::Playa);
            for (int q=1;q<Vista::kKinds;++q) if (q>=Vista::Dunes && !asked(q) && (q<=Vista::Playa || sandy)) continue; else if (const double v=w[q]*(.35+dice.next())*(asked(q) ? 4 : 1); v>most) {
                most=v; best=Vista{}; best.kind=Vista::Kind(q); best.at=d; best.ahead=east*std::cos(turn)+north*std::sin(turn);
                if (q==Vista::Gate) best.ahead=dusk;
                best.aside=cross(d,best.ahead)*(own&64 ? -1. : 1.); best.seed=own;
                // The slope of the land in the axes of the place, laid flatter: a composition stands on level ground.
                const double c=dot(best.ahead,east), z=dot(best.ahead,north), ax=gx*c+gy*z, ay=(gy*c-gx*z)*(own&64 ? -1. : 1.); best.base=mean; best.bx=ax*.6; best.by=ay*.6; best.warmC=temp; best.rough=s.mountain; best.trees=s.trees; best.herbs=s.herbs; best.wet=l.sea; best.frozen=temp<-4;
                if (q==Vista::Valley || q==Vista::Horn) { best.base=std::max(mix(mean,low,.55),l.sea ? 25. : -1e9); best.bx*=.3; best.by*=.3; }      // cut into the mountains, not set on them
            }
        }
        return best;
    }
    Vista whole(int face, int cx, int cy) const { Vista v=found(face,cx,cy); if (v.kind) compose(v); return v; }

    /// Sizes, companions, water and the point of view.
    void compose(Vista& v) const {
        Dice r{v.seed*2654435761u+17u}; const double g=high_, size=.62+.38*((hash(int(v.seed&0xffffu),int(v.seed>>16),61u)&1023)/1023.);      // no two spread equally far
        // Numbers in braces are drawn from left to right with every compiler, arguments of a call are not.
        const auto pool=[&](std::array<double,5> q) { if (v.wet) v.pool={q[0],q[1],q[2],q[3],v.bx*q[0]+v.by*q[1]-q[4]}; };
        switch (v.kind) {
        case Vista::Towers: v.reach=19000*size; v.tall=r.in(300,430)*g; v.wide=r.in(330,440); v.eye={-2300,r.in(-300,300),r.in(90,150),1400,200,v.tall*.42}; drain(v); stand(v); break;
        case Vista::Bay:    v.reach=19000*size; v.tall=r.in(200,300)*g; v.wide=r.in(380,520); v.bx=v.by=0; v.eye={-2100,r.in(-300,300),r.in(30,75),1500,300,v.tall*.30}; stand(v); break;
        case Vista::Buttes: {
            v.reach=19000*size; v.tall=r.in(280,390)*g; const double turn=r.in(-.4,.4);
            const auto add=[&](std::array<double,6> q) { v.buttes.push_back({q[0],q[1],q[2],q[3],std::cos(q[4]),std::sin(q[4]),v.tall*q[5]}); };
            // Three great ones at unequal distances, the middle of the picture left open; needles beside them; tables on the horizon.
            const double w=r.in(.8,1.25); add({600*w,-1250,r.in(230,330),r.in(130,190),turn+.3,1}); add({700,-740,34,26,0,.86}); add({2300*w,900,r.in(260,380),r.in(170,240),turn-.5,.96}); add({2150*w,1420+r.in(-90,90),40,30,1,.80});
            add({5200*w,r.in(-600,100),r.in(240,330),r.in(200,260),turn+1.2,1.05}); add({6600,3300,r.in(700,1200),r.in(400,700),turn,.9}); add({7600,-3600,r.in(900,1500),r.in(500,800),turn-.3,1.0});
            for (int k=0;k<3;++k) add({3600+k*170+r.in(-30,30),2050.+k*60,r.in(16,30),r.in(14,24),r.in(0,3),r.in(.45,.75)});
            add({-1300,3900,r.in(400,700),r.in(260,400),turn+.8,.75});
            v.eye={-1500,r.in(-200,200),r.in(12,40),2200,-60,v.tall*.40};
            // What is left of the same bed far around, in strings and heaps, ever smaller.
            for (int k=0;k<64;++k) { const double a=r.in(0,6.2832), d=r.in(5200,17500), x=d*std::cos(a), y=d*std::sin(a), size=r.in(.25,1)*ramp(20000,6000,d)+.12, spin=r.in(0,3.14), flat=r.in(.35,.8), high=r.in(.35,.95); if ((x>0 && std::fabs(y)<x*.35 && d<9000) || wave(x,y,5200,v.seed+13)<.02) continue; v.buttes.push_back({x,y,1250*size,1250*size*flat,std::cos(spin),std::sin(spin),v.tall*high*mix(.55,1,size)}); } break; }
        case Vista::Canyon: v.reach=19500; v.tall=std::min(r.in(800,1300)*g,sunk(v,.88)); v.wide=r.in(1.9,2.4)*v.tall; v.eye={-2600,v.wide*1.12,r.in(20,60),1800,-v.wide*.1,-v.tall*.55}; if (ground_.planet().pressurePa<2000) v.eye={-3200,v.wide*.75,r.in(300,420),2600,-v.wide*.1,-v.tall*.5}; break;
        case Vista::Loops:  v.reach=17000; v.tall=std::min(r.in(260,360)*g,sunk(v,.85)); v.wide=r.in(200,270); v.eye={-900,0,60,500,0,-v.tall}; break;
        case Vista::Cone:   v.reach=19000; v.wide=r.in(9500,12000); v.tall=std::clamp(v.wide*r.in(.29,.35)*std::min(g,1.2),1700.,3700.); pool({-std::max(v.wide*.86,v.tall*3.3-r.in(0,500)),r.in(-500,500),r.in(900,1300),r.in(1700,2400),12}); v.eye={0,v.pool.y+r.in(-300,300),r.in(5,14),0,0,v.tall*.36}; ashore(v); {
            // The crater is as wide as those of the Earth's great cones; the wall is broken down on the side of the eye, and there, under the rim, the flank has opened.
            auto& c=v.fire; const double top=v.tall*steep(kMouth); c.awake=(hash(int(v.seed),83,seed_)&0xffff)/65536.<awakeShare(ground_.planet().heat); c.mouth=v.wide*kMouth; c.floor=top-c.mouth*r.in(.42,.60)*std::min(g,1.3); c.way=kPi+r.in(-.75,.75);
            const double out=c.mouth*1.9; c.x=out*std::cos(c.way); c.y=out*std::sin(c.way); if (c.awake) { c.lake=c.mouth*r.in(.34,.46); c.melt=c.floor-r.in(9,16); const Vec east=normalize(std::fabs(v.at.y)>.9999 ? Vec{0,0,1} : cross({0,1,0},v.at)), north=cross(v.at,east); c.east[0]=dot(v.ahead,east); c.east[1]=dot(v.aside,east); c.north[0]=dot(v.ahead,north); c.north[1]=dot(v.aside,north); } break; }
        case Vista::Caldera: v.reach=17000; v.wide=r.in(1900,2700); v.tall=r.in(720,980)*g; if (v.wet) v.pool={0,0,v.wide,v.wide,v.tall*.30}; v.eye={-v.wide,0,r.in(14,40),v.wide*.15,v.wide*.40,v.tall*.40}; for (double x=v.wide*.6;x<v.wide*1.4;x+=12) if (brim(v,-x,0)>18) { v.eye.x=-x; break; } break;
        case Vista::Valley: if (v.wet) v.bx=std::fabs(v.bx);      // its floor climbs to its head, or no water would run out of it
            v.reach=19000; v.tall=r.in(850,1150)*g; v.wide=r.in(640,860); pool({-2500,-60,r.in(420,620),r.in(130,190),5}); v.eye={-5200,r.in(-100,100),r.in(90,190),4500,0,v.tall*.42}; {
            // Side valleys by turns on the left and on the right, left hanging over the great one; it ends in a fork under the highest summits.
            int side=r.next()<.5 ? 1 : -1; for (double x=-9500+r.in(0,1500);x<6300;x+=r.in(1300,2500),side=-side) { const double o[]{r.in(.15,.75),r.in(4200,7600),r.in(170,340),r.in(.20,.42),r.in(.55,.90)}; branch(v,r,x,way(v,x),std::atan2(side,o[0]),o[1],o[2],v.tall*o[3],v.tall*o[4],1); }
            for (int k:{1,-1}) { const double turn=k*r.in(.42,.85), length=r.in(5000,7800); { const double o[]{r.in(.35,.6),r.in(.6,.95)}; branch(v,r,7300,way(v,7300),turn,length,v.wide*o[0],0,v.tall*o[1],2); } } break; }
        case Vista::Horn:   v.reach=19000; v.tall=r.in(1500,2500)*std::min(g,1.25); v.wide=v.tall*r.in(1.15,1.35); pool({-v.tall*r.in(3.0,3.3),r.in(-200,200),r.in(260,380),r.in(420,620),6}); v.eye={-v.tall*3.4,v.pool.y+r.in(-120,120),r.in(4,10),0,0,v.tall*.42}; ashore(v); {
            // The valley that the eye looks up parts round the foot of the horn; others start behind it and run away from it.
            const double foot=-v.wide*.98, from=-v.reach; v.ice.push_back({from,0,1,0,foot-from,r.in(750,950),0,v.tall*.03,0,v.tall*.30});
            for (int k:{1,-1}) { const double o[]{r.in(.80,1.15),r.in(1.5,2.3),r.in(260,420),r.in(.22,.38)}; branch(v,r,foot,0,k*o[0],v.wide*o[1],o[2],v.tall*.05,v.tall*o[3],1); }
            int side=r.next()<.5 ? 1 : -1; for (double x=foot-r.in(900,2000);x>-14000;x-=r.in(1500,3000),side=-side) { const double o[]{r.in(.1,.7),r.in(3600,6800),r.in(200,360),r.in(.06,.16),r.in(.22,.38)}; branch(v,r,x,0,std::atan2(side,o[0]),o[1],o[2],v.tall*o[3],v.tall*o[4],1); }
            const int behind=3+int(r.next()*2.99); const double turn=r.in(-.3,.3); for (int k=0;k<behind;++k) { const double a=turn+(k-(behind-1)*.5)*2.6/behind+r.in(-.15,.15), in=v.wide*r.in(.75,1.0), out=in+r.in(5500,9500); { const double o[]{r.in(-.12,.12),r.in(260,460),r.in(.0,.10),r.in(.20,.34)}; branch(v,r,out*std::cos(a),out*std::sin(a),a+kPi+o[0],out-in,o[1],v.tall*o[2],v.tall*o[3],1); } }
            break; }
        case Vista::Hoodoos: v.reach=16000*size; v.tall=r.in(210,300)*g; v.wide=r.in(1100,1500); v.eye={v.wide*.5,-420,r.in(10,24),-v.wide*.9,500,v.tall*.42}; for (double x=-v.wide*.2;x<v.wide*1.6;x+=8) if (lip(v,x,v.eye.y)>5) { v.eye.x=x; break; } break;
        case Vista::Stripes: v.reach=18000*size; v.tall=r.in(140,210)*g; v.wide=r.in(620,850); v.eye={-1900,r.in(-200,200),r.in(130,190),900,0,v.tall*.3}; break;
        case Vista::Dunes:  v.reach=19500*size; v.wide=r.in(760,980)*g; v.tall=v.wide*r.in(.13,.16); {
            // On the crest of a great one, whence it winds away before the eye and the next stand behind it.
            const double y=r.in(-300,300); double top=-1; v.eye={-3000,y,r.in(9,16),1500,y,v.tall*.45};
            for (double x=-4600;x<-1800;x+=12) if (const auto d=dune(v,x,y,20);d.up>top) { top=d.up; v.eye.x=x; }
            // The way the crest goes, a kilometre on.
            const double e=v.eye.x; double best=-1; for (int k=-14;k<=14;++k) { const double t=k*.07, x=e+900*std::cos(t), w=y+900*std::sin(t); double low=1e9; for (int j=1;j<=6;++j) low=std::min(low,dune(v,e+(x-e)*j/6,y+(w-y)*j/6,20).up); if (low>best) { best=low; v.eye.tx=x; v.eye.ty=w; } }
            v.eye.tup=top*.9; break; }
        case Vista::Playa: {
            // Water that comes once in many years and dries again leaves a floor as level as a sea: tables stand round it, far off.
            v.reach=19000; v.bx=v.by=0; v.wide=r.in(6200,7600); v.tall=r.in(260,340)*g;
            const auto add=[&](double x, double y, double a, double b, double t, double tall) { v.buttes.push_back({x,y,a,b,std::cos(t),std::sin(t),v.tall*tall}); };
            { const double o[]{r.in(900,1300),r.in(420,560),r.in(1.2,1.9)}; add(8900,-2100,o[0],o[1],o[2],1); } { const double o[]{r.in(420,560),r.in(300,380)}; add(9700,1700,o[0],o[1],.4,.82); } add(8600,3900,60,44,0,.6); { const double o[]{r.in(700,1000),r.in(400,600)}; add(7300,-6200,o[0],o[1],.9,.9); }
            v.eye={-4200,r.in(-200,200),r.in(4,9),5000,-300,v.tall*.12}; break; }
        case Vista::Braids: v.reach=19000; v.tall=r.in(750,1000)*g; v.wide=r.in(150,200); v.eye={-3500,-r.in(480,680),r.in(560,680),-900,-60,0}; break;
        case Vista::Gate: {
            v.reach=20000; v.tall=r.in(1800,2300)*std::min(g,1.25);
            // A great one at the left, a long shoulder at the right, both falling to the gap; range behind range in it, as high as the star will stand.
            const auto add=[&](double x, double y, double turn, double half, double tall, double size) { v.buttes.push_back({x+r.in(-200,200),y+r.in(-150,150),size*v.tall,half,std::cos(turn),std::sin(turn),tall*v.tall}); };
            const double low=ground_.planet().locked ? std::clamp((std::tan(std::asin(v.at.x))*15500+60)/v.tall*.90,.12,.75) : r.in(.30,.38), across=kPi/2;
            add(1300,3300,across+.25,2300,.92,1.15); add(-1300,-4300,across-.55,2700,.98,1.15); add(4600,3600,across-.2,2600,.80,1.0); add(4300,-4200,across+.3,2300,.72,1.0);
            add(7800,900,across+.12,4200,low*.72,.62); add(10200,-700,across-.10,5200,low*.92,.72); add(12700,500,across,6500,low*1.12,.8);
            add(-4500,-1500,across-.3,900,.16,.42); add(-4100,2000,across+.5,900,.13,.40);
            v.eye={-6300,0,r.in(150,220),9000,0,v.tall*.30}; break; }
        default: break;
        }
        if (v.kind==Vista::Canyon || v.kind==Vista::Loops || v.kind==Vista::Valley || v.kind==Vista::Braids) drain(v);
    }
    // ----- the river of a place, from its spring to its lake --------------------------------------------------------
    /// The way to the middle line of the river, metres, plus on its left. In a valley and among stones it is a line over x, elsewhere it winds.
    static double toRiver(const Vista& v, double x, double y, Rivers::Guide* to=nullptr) {
        if (v.kind==Vista::Towers) return river(x,y,4300,.55,v.seed,to);
        if (v.kind==Vista::Canyon) return river(x,y,9000,.5,v.seed,to);
        // Before the eye the great loop; farther on each bend has a size of its own, and there are straight reaches between them. Towards its ends it is young and steep and runs nearly straight.
        const auto pull=[&](double a, double off) { return 1.35*mix(1,std::clamp(.62+1.1*wave(a,900.,4100,v.seed+23),.12,1.15),off)*mix(1,.30,ramp(.46,.62,std::fabs(a)/v.reach)); };
        const auto at=[&](double px, double py, double off, double swing, Rivers::Guide* g) { return river(off>0 ? px+off*(900*wave(px,py,5200,v.seed+19)+380*wave(px,py,2300,v.seed+20)) : px,off>0 ? py+off*(1900*wave(px,py,6100,v.seed+21)+700*wave(px,py,2600,v.seed+22)) : py,2300,swing,v.seed,g); };
        const double off=ramp(900,3600,std::hypot(x,y)), swing=pull(x,off), way=at(x,y,off,swing,to);
        if (to && off>0) { const double gx=at(x+8,y,off,swing,nullptr)-way, gy=at(x,y+8,off,swing,nullptr)-way, all=std::hypot(gx,gy)+1e-9; to->rx=gy/all; to->ry=-gx/all; }      // the water runs along the bent line
        return way;
    }
    static double bend(const Vista& v, double a) { const double p=(v.seed%628u)*.01; return 420*std::sin(a/1900+p)-420*std::sin(p-1.8)+(v.seed&2 ? -2900 : 2900)*std::pow(ramp(1200,8200,a),1.2); }
    /// Where that line passes at x; `near`: where it passed a step before.
    static double passes(const Vista& v, double x, double near) {
        if (v.kind==Vista::Valley) return way(v,x)+170*std::sin(x/830)+60*std::sin(x/310+1);
        if (v.kind==Vista::Braids) return bend(v,x);
        const double was=toRiver(v,x,near); if (was==0) return near;
        for (double d=25;d<6000;d+=25) for (const double s:{1.,-1.}) if ((toRiver(v,x,near+s*d)>0)!=(was>0)) {
            double a=near+s*(d-25), b=near+s*d; for (int k=0;k<14;++k) { const double m=(a+b)/2; ((toRiver(v,x,m)>0)==(was>0) ? a : b)=m; } return (a+b)/2; }
        return near;
    }
    /// How deep a canyon is cut, 0..1 of its depth: towards its ends it is younger, shallow, narrow, at last a groove in the plain.
    static double grown(const Vista& v, double x, double y, double own) { return std::min(ramp(.05,.95,own),ramp(.99,.60,std::fabs(x)/v.reach+.10*wave(x,y,5000,v.seed+17))); }
    /// How high the water would stand there if it followed the land.
    static double bank(const Vista& v, double x, double y, double own) {
        const double p=v.plain(x,y); return v.kind==Vista::Towers ? p-6 : v.kind==Vista::Valley ? p-4 : v.kind==Vista::Braids ? p-5 : p-v.tall*mix(.12,1,grown(v,x,y,own))-3;
    }
    /// Finds where the river springs, which way it runs and the lake it ends in, and lays its level so that it only falls.
    void drain(Vista& v) const {
        if (!v.wet) return;
        constexpr double s=Vista::Course::kStep; const int half=int(v.reach/s), n=2*half+1; const auto many=std::size_t(n); const bool cut=v.kind==Vista::Canyon || v.kind==Vista::Loops, valley=v.kind==Vista::Valley;
        std::vector<double> y(many), own(many), land(many); y[std::size_t(half)]=passes(v,0,0);
        for (const int d:{1,-1}) for (int k=1;k<=half;++k) y[std::size_t(half+d*k)]=passes(v,d*k*s,y[std::size_t(half+d*(k-1))]);
        const auto x=[&](int k) { return (k-half)*s; }; for (int k=0;k<n;++k) { const auto i=std::size_t(k); own[i]=owned(v,x(k),y[i]); land[i]=bank(v,x(k),y[i],own[i]); }
        // As far as the ground is the place's own.
        const double last=valley ? 6900 : v.reach; int lo=half, hi=half; while (lo>1 && own[std::size_t(lo-1)]>.985) --lo; while (hi<n-2 && own[std::size_t(hi+1)]>.985 && x(hi+1)<last) ++hi;
        // It runs to the lower end, out of a valley always.
        const int down=valley || v.bx*(x(hi)-x(lo))+v.by*(y[std::size_t(hi)]-y[std::size_t(lo)])>0 ? -1 : 1, first=down>0 ? lo : hi, end=down>0 ? hi : lo;
        Dice r{v.seed*1664525u+77u}; Vista::Pool p; p.a=v.kind==Vista::Loops ? r.in(420,560) : cut ? r.in(850,1150) : r.in(650,950); p.b=v.kind==Vista::Loops ? r.in(170,220) : cut ? r.in(280,360) : v.kind==Vista::Braids ? r.in(300,400) : valley ? r.in(210,280) : r.in(420,600);
        int at=-1;
        for (int k=end;(k-first)*down>40;k-=down) {
            const double u=x(k), w=y[std::size_t(k)]; const int j=std::clamp(k-down*6,1,n-2); const double t=std::atan2(y[std::size_t(j+1)]-y[std::size_t(j-1)],2*s), c=std::cos(t), q=std::sin(t);
            if (cut && std::fabs(u)>v.reach*.56) continue;
            if (std::fabs(u-v.eye.x)<p.a*2.2 && std::fabs(w-v.eye.y)<p.b*2.5+500) continue;                                              // the eye keeps its ground
            if (v.pool.a>0 && std::fabs(u-v.pool.x)<v.pool.a*2+p.a*2) { if (std::fabs(u-v.pool.x)<v.pool.a) break; continue; }
            bool fits=true; for (int e=0;e<8 && fits;++e) { const double a=p.a*1.7*std::cos(e*kPi/4), b=p.b*1.7*std::sin(e*kPi/4); fits=owned(v,u+a*c-b*q,w+a*q+b*c)>.93; }
            if (fits) { p.x=u; p.y=w; p.co=c; p.si=q; at=k; break; }
        }
        const bool pooled=valley && v.pool.a>0; if (at<0 && !pooled) return;                                                       // no room for a lake: a dry bed
        if (at<0) p={}, at=half+int(std::lround(v.pool.x/s));                                                                   // the lake of the valley is the last one
        if ((at-first)*down<30) return;
        const double sea=ground_.planet().sea ? 2. : -1e9, pool=v.base+v.pool.level, x0=v.pool.x-v.pool.a*1.6, x1=v.pool.x+v.pool.a*1.6; auto level=land; double now=1e9;
        for (int k=first;;k+=down) {
            const auto i=std::size_t(k); double h=std::max(land[i],sea); if (pooled) h=x(k)>x1 ? std::max(h,pool) : x(k)<x0 ? std::min(h,pool) : pool;
            if (now<1e8) h=std::max(h,now-s*.16);              // out of a lake that lies high over the valley it comes down over some hundred metres, not in one fall
            // In its great loops, which run back as far as forth, it is as slow as the lake it comes to.
            now=std::min(now-(pooled && x(k)>=x0 && x(k)<=x1 ? 0 : s*2e-4),h); now=std::max(now,sea); level[i]=now; if (k==at) break;
        }
        if (v.kind==Vista::Loops) for (int k=first;k!=at;k+=down) if (std::fabs(x(k))<v.reach*.54) level[std::size_t(k)]=now;
        const double top=level[std::size_t(first)]; const int flat=int(p.a*1.5/s);
        for (int k=at+down;k>=0 && k<n;k+=down) { const double far=std::abs(k-at)-flat; level[std::size_t(k)]=mix(now,land[std::size_t(k)],ramp(0,1800/s,far)); }
        for (int k=at;k!=first && (at-k)*down<=flat;k-=down) level[std::size_t(k)]=now;                                             // the lake lies level
        for (int k=at-down*(flat+1);(k-first)*down>=0 && level[std::size_t(k)]>level[std::size_t(k+down)]+s*.16;k-=down) level[std::size_t(k)]=level[std::size_t(k+down)]+s*.16;      // nor does it fall into it
        for (int k=first-down;k>=0 && k<n;k-=down) level[std::size_t(k)]=mix(top,land[std::size_t(k)],ramp(0,1800/s,std::abs(k-first)));
        auto& o=v.course; o.from=x(0); o.down=down; o.mouth=x(at); p.level=now-v.base; o.end=p; const int up=first+down*(v.kind==Vista::Braids ? 24 : 5); o.head=x(up); o.grow=std::clamp(std::fabs(o.mouth-o.head)*.42,900.,5200.);
        const double t=std::atan2(y[std::size_t(up+2)]-y[std::size_t(up-2)],4*s); auto& g=o.spring; g.x=o.head; g.y=y[std::size_t(up)]; g.co=std::cos(t); g.si=std::sin(t); 
        if (v.kind==Vista::Braids) { g.a=r.in(560,760); g.b=r.in(230,300); } else { g.a=r.in(70,100); g.b=r.in(52,75); }
        const int rim=int(std::ceil(g.a*1.5/s)); const double lies=level[std::size_t(up+down*rim)]; g.level=lies-v.base; for (int k=-rim;k<=rim;++k) level[std::size_t(std::clamp(up+k,0,n-1))]=lies;      // so high that it runs over where the river leaves it
        o.level=std::move(level);
    }
    /// How far the land beside the river gives way to it, metres to add: all of it `near` the line, nothing `far` from it.
    static double yields(const Vista& v, double x, double follows, double way, double near, double far) { if (!v.course || std::fabs(way)>=far) return 0; return (v.course.at(x)-follows)*ramp(far,near,std::fabs(way)); }
    /// The spring and the lake at the two ends. `steep`: the shore passes into the land within this share of the lake's size.
    void ends(const Vista& v, double x, double y, double step, double steep, Form& f) const {
        if (!v.course) return;
        const auto& g=v.course.spring; const double dx=x-g.x, dy=y-g.y, r=std::hypot(dx,dy);
        if (v.kind!=Vista::Braids && r<1000) {                   // the water comes out from under a step of rock
            const double size=std::sqrt(g.a*g.b), back=-(dx*g.co+dy*g.si)*v.course.down/std::max(r,1.), out=r-size*1.75-size*.5*wave(x,y,size*1.6,v.seed+201)+std::min(8*crag(x,y,42,4,v.seed+202,step),12.), tall=v.kind==Vista::Valley ? 14 : 30;
            const double on=ramp(-.05,.55,back+.25*wave(x,y,size*2,v.seed+203)), face=ramp(0,std::max(20.,step*2),out);
            f.h+=on*tall*face*ramp(1000,160,r)*(1+.25*wave(x,y,130,v.seed+204)); const double wall=on*ramp(-14,2,out)*ramp(60,24,out); f.bare=std::max(f.bare,wall*.95); f.tint=std::max({f.tint,wall,ramp(size*4,size,r)}); if (f.wood>0) f.wood*=1-wall;
        }
        lake(v,g,x,y,step,f,v.kind==Vista::Braids ? steep : 1.1); lake(v,v.course.end,x,y,step,f,steep);
        // Where hardly anything grows more water dries up than runs out: the last lake is a salt one.
        if (const auto& e=v.course.end;e.a>0) if (const double dry=ramp(.40,.12,std::max(v.trees,v.herbs));dry>0) {
            const double size=std::min(e.a,e.b); if (std::hypot(x-e.x,y-e.y)>e.a*3) return; const double shore=shoreAt(v,e,x,y,step), ring=ramp(-size*.05,0,shore)*ramp(size*(.75+.4*wave(x,y,size*.7,v.seed+205)),size*.05,shore);
            f.salt=std::max(f.salt,dry*ring*(.80+.25*wave(x,y,60,v.seed+206))); f.wood*=1-dry*ring; f.meadow=std::max(f.meadow,0.)*(1-dry*ring); }
    }
    /// The line that the great glacier of a valley followed.
    static double way(const Vista& v, double x) { const double p=v.seed%7u; return 420*std::sin(x/2900+p)*ramp(-8000,-2000,x)+(v.seed&4 ? -1500 : 1500)*ramp(-6000,-17000,x)*ramp(-6000,-17000,x); }
    /// A side valley with its own, `deep` generations of them.
    static void branch(Vista& v, Dice& r, double x, double y, double turn, double length, double half, double low, double high, int deep) {
        const double bend=r.in(-.50,.50);
        // Two glaciers do not cross: this one ends where it comes near another.
        const std::size_t before=v.ice.size(); for (double t=.22;t<1.01;t+=.06) { const double u=t*length, w=bend*u*t, px=x+u*std::cos(turn)-w*std::sin(turn), py=y+u*std::sin(turn)+w*std::cos(turn); bool close=false;
            for (std::size_t k=0;k<before;++k) { const auto& b=v.ice[k]; const double dx=px-b.x, dy=py-b.y, a=dx*b.co+dy*b.si, q=std::clamp(a/b.length,0.,1.), far=std::hypot(dy*b.co-dx*b.si-b.bend*a*q,a<0 ? a : std::max(a-b.length,0.)); if (far<(half+b.half)*1.2+500 && std::hypot(px-x,py-y)>(half+b.half)*1.2+900) close=true; }
            if (close) { length*=t-.06; break; } }
        if (length<half*4.5) return;
        v.ice.push_back({x,y,std::cos(turn),std::sin(turn),length,half,low,high,bend,v.tall*r.in(.10,.24)}); if (deep<=0) return;
        int side=r.next()<.5 ? 1 : -1; const int many=length>5200 ? 2 : 1;
        for (int k=0;k<many;++k,side=-side) {
            const double t=(k+r.in(.45,.80))/many*.86, u=t*length, w=bend*u*t, c=std::cos(turn), s=std::sin(turn), more=turn+std::atan(2*bend*t)+side*r.in(.75,1.25), floor=mix(low,high,t*t);
            { const double o[]{r.in(.34,.55),r.in(.5,.8),r.in(.04,.12),r.in(.06,.22)}; branch(v,r,x+u*c-w*s,y+u*s+w*c,more,length*o[0],half*o[1],floor+v.tall*o[2],std::max(high,floor)+v.tall*o[3],deep-1); }
        }
    }
    /// Land that glaciers have cut to pieces, metres over the plain: each lies in a trough with a bowl at its head, and what is left between two of
    /// them is a ridge, a summit where three meet. `edge`: metres from the nearest floor.
    /// `wild`: the mountains that stand there anyway; they are cut, and near a valley raised where they would leave it without walls.
    double carved(const Vista& v, double x, double y, double step, double wild, double start, double shoulder, double& edge) const {
        const double calm=v.kind==Vista::Horn ? ramp(1500,5500,std::hypot(x,y)) : 1, wx=x+calm*520*wave(x,y,3100,v.seed+171)+110*wave(x,y,900,v.seed+172), wy=y+calm*520*wave(x,y,3100,v.seed+173)+110*wave(x,y,900,v.seed+174), steep=.50*(1+.35*wave(x,y,2600,v.seed+175)), walls=1+.5*wave(x,y,1500,v.seed+177); double best=start;
        for (const auto& b:v.ice) {
            const double dx=wx-b.x, dy=wy-b.y, u=dx*b.co+dy*b.si, t=std::clamp(u/b.length,0.,1.), w=dy*b.co-dx*b.si-b.bend*u*t;
            const double past=u<0 ? -u : std::max(u-b.length,0.), far=std::hypot(w,past); if (const double free=far-b.half*2; b.low+std::max((far-b.half*1.3)*steep*.8,free>b.wall*1.7 ? free*steep*.95+b.wall*.3 : 0.)>best+300 && free>=edge) continue;
            // The floor climbs in steps, a lip of rock before each basin; the last is the bowl under the headwall.
            const double at=t*3, k=std::floor(at), stair=(k+ramp(.55,.95,at-k))/3, floor=mix(b.low,b.high,.45*t*t+.55*stair*stair), wide=b.half*(1+.55*ramp(.80,1,t))*(1+.30*wave(u,b.x,900,v.seed+176));
            const double e=far-wide, wall=b.wall*walls, q=far/wide, up=(q<1.6 ? .13*std::pow(q,2.4) : .13*3.09+.46*(q-1.6))*wide*ramp(6,2.5,q)+(e<=0 ? 0 : wall*(1-std::exp(-std::pow(e/(wall*1.1),1.7)))+e*steep);      // a trough: round below, walls, then the open slope
            edge=std::min(edge,e); const double h=floor+up+(e<0 ? 14*wave(x,y,300,v.seed+178)*ramp(0,90,-e) : 0), gap=std::max(120-std::fabs(best-h),0.)/120; best=std::min(best,h)-gap*gap*30;
        }
        const double kx=wx+260*wave(x,y,1300,v.seed+183), ky=wy+260*wave(x,y,1300,v.seed+184), a=1-1.9*std::fabs(wave(kx,ky,4200,v.seed+179)), c=1-1.9*std::fabs(wave(kx,ky,1700,v.seed+185)), d=(1-1.9*std::fabs(wave(kx,ky,720,v.seed+186)))*seen(720,step);
        const double stand=shoulder*(.30+.62*a+.30*c*(.4+.6*std::max(a,0.))+.12*d*std::max(a,0.)+.25*wave(x,y,5200,v.seed+181))-.30*std::max(edge-900,0.)-.22*std::max(std::hypot(x,y)-v.reach*.42,0.); wild+=shoulder*(.34*a+.16*c+.07*d)*ramp(.80,.35,std::hypot(x,y)/v.reach); const double over=std::max(wild,stand)+std::max(260-std::fabs(wild-stand),0.)*std::max(260-std::fabs(wild-stand),0.)/1040;      // crests that wind and part, lower ones between them
        const double near=std::max(260-std::fabs(best-over),0.); best=std::min(best,over)-near*near/1040;
        const double body=ramp(30,420,edge)*ramp(.02,.25,best/v.tall); return best+body*(48*crag(x,y,620,5,v.seed+182,step)+20*rough(x,y,300,3,.5,v.seed+180,step));
    }
    /// Rows and families that the joints of the rock have left, 0 in the open ground between them.
    static double family(const Vista& v, double x, double y) {
        const double jx=x+420*wave(x,y,2600,v.seed+7), jy=y+420*wave(x,y,2600,v.seed+8), row=std::min(std::fabs(wave(jx*.55,jy,2900,v.seed+5)),std::fabs(wave(jx,jy*.6,4100,v.seed+6))+.03); return ramp(.21,.05,row)*ramp(-.45,.05,wave(x,y,3600,v.seed+9));
    }
    /// Where the towers stand: in families with gaps, never in the water's way, the tallest a little back from it, where the eye is led.
    static void stand(Vista& v) {
        const bool bay=v.kind==Vista::Bay; const double clear=bay ? 420 : 260;
        for (int scale=0;scale<2;++scale) {
            auto& g=v.towers[std::size_t(scale)]; g.cell=v.wide*(scale ? .52 : 1); g.side=2*(int((scale ? 13000 : v.reach)/g.cell)+1); g.at.resize(std::size_t(g.side*g.side),Vista::Tower{});
            for (int j=0;j<g.side;++j) for (int i=0;i<g.side;++i) {
                const std::uint32_t h=hash(i-g.side/2,j-g.side/2,v.seed+71u+unsigned(scale)*9u); const auto part=[&](int k) { return ((h>>(k*6))&63)/63.; };
                const double px=(i-g.side/2+.5+(part(0)-.5)*.62)*g.cell, py=(j-g.side/2+.5+(part(1)-.5)*.62)*g.cell, away=std::hypot(px,py); if (away>v.reach) continue;
                const double hero=std::exp(-(std::pow((px-1500)/900,2)+std::pow((py-300)/700,2)));
                // They stand in rows and families as the joints of the rock ran, with open ground between: along lines that wind and part, thick here, thin there.
                const double group=family(v,px,py);
                if (part(2)>.05+(scale ? .80 : .95)*group*ramp(17500,8000,away+4200*wave(px,py,7000,v.seed+14))+hero) continue;
                const double from=std::fabs(river(px,py,bay ? 5200 : 4300,.55,v.seed)); if (from<clear+g.cell*.30) continue;
                if (v.course) { bool wet=false; for (const auto* p:{&v.course.end,&v.course.spring}) wet|=p->a>0 && std::hypot(px-p->x,py-p->y)<p->a*4+g.cell && shoreAt(v,*p,px,py,8)<std::min(p->a,p->b)*.45+g.cell*.45; if (wet) continue; }
                const double tall=v.tall*(scale ? .20+.40*part(3) : .40+.50*part(3)+.55*hero)*(bay ? 1 : .55+.45*ramp(clear,clear+1300,from))*(.8+.4*part(4)), wide=g.cell*(scale ? .17+.09*part(4) : .145+.115*part(4)*part(4)+.03*part(1)), turn=part(0)*6.28;
                g.at[std::size_t(j*g.side+i)]={float(px),float(py),float(tall),float(wide),float(std::cos(turn)),float(std::sin(turn)),hash(int(h&0xffffu),int(h>>16),v.seed+79u)};
            }
        }
    }
    /// The eye on the near bank of the lake, just clear of the water.
    void ashore(Vista& v) const {
        if (!(v.pool.a>0)) { v.eye.x=v.kind==Vista::Cone ? -std::max(v.wide*.95,v.tall*3.7) : -v.tall*3.6; return; }
        for (double x=v.pool.x-v.pool.a*.4;x>v.pool.x-v.pool.a*2.2;x-=6) if (shoreAt(v,v.pool,x,v.eye.y,1)>7) { v.eye.x=x; return; }
    }
    /// How deep the land may be cut without letting the sea in.
    double sunk(const Vista& v, double share) const { return ground_.planet().sea ? std::max((v.base-(std::fabs(v.bx)+std::fabs(v.by))*6000)*share,40.) : 1e9; }

    // ----- what they look like -------------------------------------------------------------------------------------
    /// The way to a winding line, metres, plus on its left; the line turns back on itself where `swing` is large.
    static double river(double x, double y, double l, double swing, std::uint32_t s, Rivers::Guide* to=nullptr) {
        const double p=(s%628u)*.01;
        const auto f=[&](double a, double b) { const double u=a+swing*.9*l*.16*std::sin(b/l*6.2832*1.05+p)+.12*l*std::sin(a/l*1.7+p*2); return b+.05*l*std::sin(a/l*2.3+p*3)-swing*l*.30*std::sin(u/l*6.2832+p); };
        const double e=l*.002, v=f(x,y), gx=(f(x+e,y)-v)/e, gy=(f(x,y+e)-v)/e, way=v/std::sqrt(gx*gx+gy*gy+.02);
        if (to) { const double g=std::hypot(gx,gy)+1e-9; to->way=way; to->rx=gy/g; to->ry=-gx/g; to->bend=std::sin((x+swing*.9*l*.16*std::sin(y/l*6.2832*1.05+p)+.12*l*std::sin(x/l*1.7+p*2))/l*6.2832+p)*std::min(swing*1.3,1.); }
        return way;
    }
    /// Metres from the water's edge of the lake, plus on land.
    static double shoreAt(const Vista& v, const Vista::Pool& p, double x, double y, double step) {
        const double size=std::min(p.a,p.b), dx=x-p.x, dy=y-p.y;
        return (std::hypot((dx*p.co+dy*p.si)/p.a,(dy*p.co-dx*p.si)/p.b)-1)*size+size*(.46*wave(x,y,size*1.1,v.seed+61)+.19*wave(x,y,size*.37,v.seed+62))+rough(x,y,size*.12,5,.5,v.seed+63,step)*size*.02;
    }
    /// Metres outwards from the rim of a caldera.
    static double brim(const Vista& v, double x, double y) {
        const double r=std::hypot(x,y)+1e-3, a=x/r, b=y/r; return r-v.wide*(1+.30*(b*b-.45)+.10*double(v.seed%3u)*a*b+.34*wave(a*1.5,b*1.5+9,1,v.seed+61)+.15*wave(a*3.4+5,b*3.4,1,v.seed+60)+.03*wave(a*6,b*6,1,v.seed+62));
    }
    /// Metres back from the edge of the tableland over an amphitheatre of pinnacles, plus on top.
    static double lip(const Vista& v, double x, double y) { return bowl(v,x,y)-v.wide*2.1+ramp(700,3500,std::fabs(y))*2600*wave(x,y,5600,v.seed+90)+ramp(500,1800,std::fabs(y))*900*wave(x,y,2300,v.seed+87)+390*wave(x,y,1600,v.seed+91)+130*wave(x,y,480,v.seed+92); }
    /// The amphitheatre is open on the far side and spreads along the edge: no ring.
    static double bowl(const Vista& v, double x, double y) { const double a=x+v.wide*1.6; return std::hypot(a<0 ? a*.12 : a,y*.30); }
    /// Rock broken along its joints: sharp ribs between hollows, about -.5...5.
    static double crag(double x, double y, double l, int sizes, std::uint32_t s, double step) {
        double o=0, a=1; for (int k=0;k<sizes;++k,l*=.46,a*=.52) { const double w=seen(l,step); if (w<=0) break; o+=a*w*(.33-std::fabs(wave(x,y,l,s+unsigned(k)*17u))); } return o;
    }
    /// Where it is warm and wet the woods climb far up the walls, 0..1.
    static double lush(const Vista& v) { return ramp(8,24,v.warmC)*ramp(.2,.6,v.trees); }
    /// A lake in the land: its bed, its banks, its water. `h` is the land without it; its shore passes into that within `steep` of its size.
    void lake(const Vista& v, double x, double y, double step, Form& f) const { lake(v,v.pool,x,y,step,f,1.1); }
    void lake(const Vista& v, const Vista::Pool& p, double x, double y, double step, Form& f, double steep) const {
        if (!(p.a>0)) return;
        const double size=std::min(p.a,p.b), dx=x-p.x, dy=y-p.y; if (std::hypot((dx*p.co+dy*p.si)/p.a,(dy*p.co-dx*p.si)/p.b)>3.2) return;
        const double shore=shoreAt(v,p,x,y,step), top=v.base+p.level;
        const double bank=top+(shore<0 ? std::max(shore*.10,-size*.12) : shore*.035+.4*ramp(0,6,shore));
        f.h=mix(bank,f.h,ramp(0,size*steep,shore));
        if (shore<step*.5 && f.h<top+step*.05) { f.water=top; f.mouth=f.river.inside*std::max(f.river.run,.3); f.river={}; f.gravel=0; }
        if (shore<step*4+3) f.brink=top;
        if (shore>0) { f.meadow=std::max(f.meadow,ramp(size*.9,size*.1,shore)*.9); f.wood=std::min(f.wood<0 ? 1. : f.wood,ramp(size*.03,size*.35,shore)); }
    }
    /// A river that the land leads, its bed `half` metres to each side of the line (Rivers.h).
    static void stream(const Vista& v, Rivers::Guide g, double half, double x, double y, double step, Form& f, double size, double calm=0) {
        if (!v.course) return;
        const double full=v.course.full(x)*ramp(.90,.97,f.own), level=v.course.at(x); half*=v.course.wide(x); g.rx*=v.course.down; g.ry*=v.course.down; const auto o=Rivers::stream(g,x,y,half,full,v.seed,step,calm,size); if (o.height>1e8) return;
        // No land beside it lies under its level, and none falls away in a step.
        const double e=std::max(std::fabs(g.way)-half,0.); if (f.water<-1e29) f.h+=std::max(level+1.3+std::min(e*.02,1.5)-f.h,0.)*ramp(half*5,half,e)*Rivers::begins(full);
        // A brook too weak to have cut its bed runs in a dip of the land all the same.
        if (f.water<-1e29) f.h-=std::max(f.h-level-.9-.1*e,0.)*ramp(half*1.6,0,e)*ramp(0,.2,full);
        flow(o,level,step,f);
    }
    /// The ground that a river has made, laid into the land.
    static void flow(const Rivers::Bed& o, double level, double step, Form& f) {
        if (o.inside<=0) return;
        const double h=level+o.height; if (f.water>-1e29 && f.h<=std::max(mix(f.h,h,o.inside),level-.4)) return;      // in a lake that is deeper it is still
        f.h=mix(f.h,h,o.inside); f.river=o; f.gravel=std::max(f.gravel,o.gravel*.95);
        if (f.wood>0) f.wood*=1-ramp(.02,.5,std::max(o.washed,o.inside*ramp(1.6,.8,o.height))); f.meadow=std::max(f.meadow,0.)*(1-o.washed);
        if (f.h<level && o.inside>.5) f.water=level;               // where the river has made the ground: beside it no water stands over lower land
        if (f.h<level+step*2+3) f.brink=level;
    }
    /// What one sees where the water stands: the bed as deep as the light goes, the way it runs, where it breaks.
    void wade(const Form& f, Vec d, double deep, double step, Cover& c) const {
        const Vista& v=*f.of; const auto& r=f.river;
        // Rock round a crater gives no mud, gravel little, a meadow much.
        const double soft=std::clamp(v.kind==Vista::Caldera ? .10 : r.inside>0 ? .42-.25*r.sand-.10*f.gravel : .50,0.,1.);
        c.murk=std::uint8_t(std::lround(255*Turbid::at({d*R_,deep,r.run,soft,f.mouth,seed_,step})));
        c.shoal=std::uint8_t(std::clamp(254*std::exp(-std::max(deep,0.)/1.1),0.,254.)+1); if (r.run<=.02) return;
        const Vec to=v.ahead*r.rx+v.aside*r.ry, east=normalize(std::fabs(d.y)>.9999 ? Vec{0,0,1} : cross({0,1,0},d)), north=cross(d,east); const double k=127*std::clamp(r.run,.05,1.);
        c.flow[0]=std::uint8_t(std::lround(128+k*dot(to,east))); c.flow[1]=std::uint8_t(std::lround(128+k*dot(to,north)));
        double froth=.45*r.riffle; if (step<.7) froth=std::max(froth,Rivers::wake(double(f.x),double(f.y),r.rx,r.ry,deep,v.seed)*std::max(r.run*1.2,.8*std::sqrt(r.run)));
        c.froth=std::uint8_t(std::clamp(froth,0.,1.)*255);
    }
    /// Beds of rock seen on a wall: a way from top to foot with cliffs and ledges between them. t: 0 at the foot, 1 on top.
    static double ledges(double t, int beds, std::uint32_t s) {
        if (t<=0 || t>=1) return t<=0 ? 0 : 1;
        const double at=t*beds; const int k=int(at); const double u=at-k, hard=.55+.4*((hash(k,3,s)&255)/255.), wall=.80-.35*hard;      // the share of the way before the cliff
        const double y=u<wall ? u/wall*(1-hard) : 1-hard+hard*(u-wall)/(1-wall); return (k+y)/beds;
    }

    /// How much of a place is at a point, 0..1. No place has a rim of its own. How far it goes differs from side to side, by lobes and bays of every size, and so does the way it runs out.
    static double owned(const Vista& v, double x, double y) {
        const double q=std::hypot(x,y)/v.reach; if (q>=.995) return 0;
        if (q<=.26) return 1;                                    // so near the middle it always is
        {
            const bool even=v.kind==Vista::Canyon || v.kind==Vista::Loops || v.kind==Vista::Braids || v.kind==Vista::Buttes, many=v.kind==Vista::Towers || v.kind==Vista::Bay; const double loose=ramp(.26,.62,q)*(even ? .35 : many ? 1.5 : v.ice.empty() ? 1 : .85);
            const double ragged=wave(x,y,v.reach*.78,v.seed+1)+.55*wave(x,y,v.reach*.31,v.seed+3)+.14*wave(x,y,v.reach*.12,v.seed+4)+.05*wave(x,y,v.reach*.045,v.seed+6), out=q+loose*(.13+.50*ragged), width=std::min(.52+.30*wave(x,y,v.reach*.55,v.seed+10),.71); return ramp(.97,.97-width,out)*ramp(.99,.88,q);
        }
    }
    void shape(const Vista& v, double x, double y, double step, Form& f) const {
        f.own=owned(v,x,y); if (f.own<=0) return;
        const double land=f.h; form(v,x,y,step,f);
        // Rock breaks along its beds and joints: every bed of a wall stands a little further out or in than the one above it, and is broken in places of its own. A height
        // over the plain has no overhangs, so the place is asked again some metres aside, as many as the bed there has moved.
        const bool stone=v.kind==Vista::Valley || v.kind==Vista::Horn || v.kind==Vista::Gate || v.kind==Vista::Caldera; const double much=stone && step<40 ? ramp(.15,.5,f.bare) : 0;
        if (much>0) {
            double dx=0, dy=0, bent=1.1*wave(x,y,460,v.seed+161);
            for (int k=0;k<2;++k) {
                const double thick=k ? 17 : 72, wide=k ? 26 : 105, far=seen(wide,step)*(k ? 1.4 : 5.5); if (far<=0) break;
                const double at=(f.h-v.base)/thick+bent, b=std::floor(at), t=ramp(.40,1,at-b); const auto one=[&](double bed, unsigned n) { return wave(x+bed*913,y-bed*571,wide,v.seed+163u+unsigned(k)*4u+n); };
                dx+=far*mix(one(b,0),one(b+1,0),t); dy+=far*mix(one(b,1),one(b+1,1),t); bent=1.4*wave(x,y,90,v.seed+162);
            }
            const double own=f.own; f=Form{}; f.of=&v; f.x=x; f.y=y; f.own=own; f.h=land; form(v,x+dx*much,y+dy*much,step,f);
        }
        frame(v,x,y,f); if (f.own<1) f.tint*=ramp(.12,.80,f.own+.30*(1-f.own)*wave(x,y,v.reach*.09,v.seed+12));
        // A river leaves with its ground, lakes lie level. Where nearly all is the place's own the bed keeps its level: a hundredth of the land over a deep canyon is metres, and the river ran up to its last lake.
        const double own=mix(f.own,1,f.river.inside*ramp(.95,.985,f.own)); if (own<1 && f.river.inside>0) f.water=mix(land,f.water,own), f.brink=mix(land,f.brink,own);
        f.h=mix(land,f.h,own); f.bed=f.h; if (f.own<.9) f.water=-std::numeric_limits<double>::infinity();
        if (v.kind==Vista::Bay && f.h<0) f.wood=f.meadow=-1;
    }
    /// The bare shape of a place over the land it stands on, f.h.
    void form(const Vista& v, double x, double y, double step, Form& f) const {
        const double q=std::hypot(x,y)/v.reach, land=f.h, plain=v.plain(x,y); f.lift=land-plain;
        // Water asks for level ground, a mountain that stands by itself only under its middle.
        const double kept=v.kind==Vista::Cone ? mix(.06,.95,ramp(.45,1.05,(q*v.reach+2500*wave(x,y,6100,v.seed+11))/v.wide)) : v.kind==Vista::Buttes || v.kind==Vista::Stripes || v.kind==Vista::Hoodoos || v.kind==Vista::Dunes ? .3 : .06; f.h=plain+(land-plain)*kept;
        switch (v.kind) {
        case Vista::Towers: case Vista::Bay: towers(v,x,y,step,f); break;
        case Vista::Buttes: buttes(v,x,y,step,f); break;
        case Vista::Canyon: case Vista::Loops: canyon(v,x,y,step,f); break;
        case Vista::Cone: cone(v,x,y,step,f); break;
        case Vista::Caldera: caldera(v,x,y,step,f); break;
        case Vista::Valley: valley(v,x,y,step,f); break;
        case Vista::Horn: horn(v,x,y,step,f); break;
        case Vista::Hoodoos: hoodoos(v,x,y,step,f); break;
        case Vista::Stripes: stripes(v,x,y,step,f); break;
        case Vista::Dunes: dunes(v,x,y,step,f); break;
        case Vista::Playa: playa(v,x,y,step,f); break;
        case Vista::Braids: braids(v,x,y,step,f); break;
        case Vista::Gate: gate(v,x,y,step,f); break;
        default: break;
        }
    }
    // Nothing stands before the eye; trees at the sides frame the picture.
    void frame(const Vista& v, double x, double y, Form& f) const {
        if (const auto& e=v.eye;f.wood>0 && e.up<90) {
            const double tx=e.tx-e.x, ty=e.ty-e.y, l=std::hypot(tx,ty)+1, a=((x-e.x)*tx+(y-e.y)*ty)/l, b=std::fabs((y-e.y)*tx-(x-e.x)*ty)/l, open=ramp(-60,-25,a)*ramp(1000-e.up*8,500-e.up*4,a)*ramp(1.25,.85,b/(34+std::max(a,0.)*.52));
            f.wood*=1-open; f.meadow=std::max(f.meadow,open); f.bloom=std::max(f.bloom,open*.8*ramp(-.2,.4,wave(x,y,90,v.seed+2)));
        }
    }

    struct One { double up=0, side=9, wall=0, flat=0, tone=0; };
    /// Whole steps, each with a short steep side instead of a break.
    static double blocks(double v) { const double k=std::floor(v); return k+ramp(.8,1,v-k); }
    /// One tower and what has grown together with it. No two are alike: blunt ones, sharp ones, blocks with a level top, some with half the head
    /// fallen off. Grooves that rain has cut run down the walls, beds stand out as ledges where bushes hold, water leaves dark stains and hollows.
    static One tower(const Vista& v, const Vista::Tower& o, double dx, double dy, double x, double y, double step, bool bay, double best) {
        One out; const std::uint32_t q=o.own; const auto part=[&](int n) { return ((q>>(n*5))&31)/31.; }; const double wide=double(o.wide), co=double(o.co), si=double(o.si);
        double fold=0, groove=0, torn=-1e9; bool known=false;                // worked out for the first column that this point can belong to
        const int many=part(0)<.42 ? 1 : part(0)<.78 ? 2 : 3;
        for (int k=0;k<many;++k) {
            const std::uint32_t w=k ? hash(k,int(q&0xffffffu),v.seed+86u) : q; const auto own=[&](int n) { return ((w>>(n*5))&31)/31.; };
            const double turn=own(1)*6.2832, off=k ? wide*(.62+.45*own(2)) : 0, size=wide*(k ? .48+.34*own(3) : 1), tall=double(o.tall)*(k ? .42+.50*own(4) : 1), px=dx-off*std::cos(turn), py=dy-off*std::sin(turn);
            const double longer=.72+.56*own(5), a=(px*co+py*si)*longer, b=(py*co-px*si)/longer, plain=std::hypot(a,b); if (plain>size*3.7) continue;
            // Beyond the wall there is only the foot, and what stands here already may be higher than that.
            if (plain/size*.6-.15>1.2 && (bay ? .03 : .15)*tall+8<=std::max(best,out.up)) continue;
            if (!known) { known=true; fold=.24*wave(x,y,wide*1.5,v.seed+81)+.15*wave(x,y,wide*.62,v.seed+82)*seen(wide*.62,step); groove=(.36-std::fabs(wave(x,y,wide*.24,v.seed+83)))*seen(wide*.24,step)+.55*(.33-std::fabs(wave(x,y,wide*.10,v.seed+84)))*seen(wide*.10,step)+.4*(.33-std::fabs(wave(x,y,11,v.seed+85)))*seen(11,step); }
            const double t=plain/size*(1+fold)-.10*(.75+.7*wave(x,y,wide*.9,v.seed+95))*groove*ramp(.25,.7,plain/size); if (t>2.6) continue;
            // From a needle to a block: where the head ends, how far it is rounded.
            const double kind=own(2), rim=kind<.22 ? mix(.34,.54,own(3)) : mix(.60,.84,own(3)), bow=kind<.22 ? .30 : mix(.05,.24,own(1)), foot=bay ? .03 : .15, edge=std::min(1.13,rim+mix(.26,.48,own(4))+step*2/size*.5);
            double head;
            if (t<rim) head=1-bow*(t/rim)*(t/rim);
            else if (t<edge) {
                // The wall by its beds: cliffs, and ledges between them, the same height all round.
                const double z=1-(t-rim)/(edge-rim); const int beds=3+int(own(0)*4.9); head=mix(foot,1-bow,mix(z,ledges(z,beds,w+87u),.92*seen(size*.22,step)));
            } else head=foot*std::pow(std::max(0.,1-(t-edge)/1.45),1.7);
            double up=head*tall;
            // Half of the head has come down and lies below as blocks.
            double fallen=0; if (own(5)>.66) { const double way=own(0)*6.2832, down=(px*std::cos(way)+py*std::sin(way))/size+.25*wave(x,y,size*.7,v.seed+88), cut=tall*(.93-.95*std::max(down+.12+.05*blocks(3*wave(x,y,size*.55,v.seed+96)),0.)+.16*crag(x,y,size*.42,4,v.seed+97,step)); up=std::min(up,std::max(cut,tall*(foot+.12))); fallen=ramp(.5,1.,down)*ramp(2.2,1.2,t); }
            up+=tall*.055*ramp(.98,.80,t/edge)*(crag(x,y,size*.5,3,v.seed+89,step)-.1);      // the top is no dome of plaster
            // Blocks and earth at its foot; no step where one tower ends and the next begins.
            const double rubble=std::max(fallen,ramp(edge*.98,edge*1.08,t)*ramp(1.9,1.3,t)*(bay ? 0 : .8))*ramp(0,3,up); if (rubble>0) { if (torn<-1e8) torn=5*crag(x,y,34,4,v.seed+91,step)+2; up+=rubble*torn; }
            if (up<=out.up) continue;
            out.up=up; out.side=t; out.wall=ramp(rim*.93,rim*1.03,t)*ramp(edge*1.10,edge*1.0,t);
            const double z=std::clamp(1-(t-rim)/(edge-rim),0.,1.), beds=3+int(own(0)*4.9), at=z*beds-std::floor(z*beds); out.flat=out.wall*ramp(.50,.25,at)*ramp(-.35,.1,wave(x,y,size*.35,v.seed+90));
            const double round=std::atan2(py,px)*size, streak=wave(round,up*.10,13,v.seed+92)*seen(13,step)+.7*wave(round,up*.16,37,v.seed+93)*seen(37,step), hollow=ramp(.42,.62,wave(round,up*1.3,58,v.seed+94))*seen(58,step);
            out.tone=out.wall*(.42*streak-1.0*hollow+.22*groove-.10);
        }
        return out;
    }

    // Limestone that rain has dissolved, all but the hardest: towers on a plain, a river winding between them; or in the sea.
    void towers(const Vista& v, double x, double y, double step, Form& f) const {
        const bool bay=v.kind==Vista::Bay; const double floor=bay ? -v.tall*.13-9-8*wave(x,y,2600,v.seed+3) : f.h;
        Rivers::Guide g0; const double way=bay ? 1e4 : toRiver(v,x,y,&g0), open=std::fabs(way), clear=260;
        double top=0, side=1e9, wall=0, flat=0, tone=0;
        for (const auto& g:v.towers) if (seen(g.cell,step)>0) {
            const int cx=int(std::floor(x/g.cell))+g.side/2, cy=int(std::floor(y/g.cell))+g.side/2;
            for (int j=std::max(cy-1,0);j<=std::min(cy+1,g.side-1);++j) for (int i=std::max(cx-1,0);i<=std::min(cx+1,g.side-1);++i) {
                const auto& o=g.at[std::size_t(j*g.side+i)]; const double dx=x-double(o.x), dy=y-double(o.y), wide=double(o.wide), near=dx*dx+dy*dy; if (!(o.tall>0) || near>wide*wide*18) continue;
                const One one=tower(v,o,dx,dy,x,y,step,bay,top); if (one.up<=top) continue;
                top=one.up; side=one.side; wall=one.wall; flat=one.flat; tone=one.tone;
            }
        }
        if (top>0) {
            f.strata=.25*wall; f.bare=wall*.9*(1-.55*flat); f.tone=tone; f.wood=std::max(mix(.95,.10,wall),flat*.8); f.meadow=mix(.6,.35,wall);
            if (bay && floor+top>-1) { const double wash=ramp(4.5,1.5,floor+top)*wall; f.tone-=.75*wash; f.wood*=1-wash; }      // the sea has eaten a groove along its level
        } else { const double grove=.5+.5*wave(x,y,520,v.seed+15)+.3*wave(x,y,170,v.seed+16); const bool full=ground_.planet().wood.closed; f.wood=(full ? ramp(.15,.45,grove)*.95 : ramp(.62,.9,grove)*.8)*ramp(clear*.5,clear*1.6,open); f.meadow=1;
            if (!bay && v.wet) f.wood=std::max(f.wood,.92*ramp(50,86,open+16*wave(x,y,60,v.seed+26))*ramp(300,120,open+60*wave(x,y,210,v.seed+27))*ramp(.38,.62,.5+.6*wave(x,y,190,v.seed+28)+.25*wave(x,y,52,v.seed+29)));        // thickets that drink from the river
            f.bloom=ramp(.2,.6,wave(x,y,420,v.seed+18)); }
        f.tint=std::max({top>0 ? 1. : 0.,ramp(.05,.5,family(v,x,y)),ramp(1300+600*wave(x,y,900,v.seed+17),200,open)});
        f.h=(bay ? floor : f.h+yields(v,x,v.plain(x,y)-6,way,160,2400))+top*seen(v.wide,step);
        if (!bay) ends(v,x,y,step,1.1,f), stream(v,g0,70,x,y,step,f,70,1);
    }

    // What is left of a table of sandstone: a cap of hard rock, a wall, a skirt of rubble at the angle it rests.
    void buttes(const Vista& v, double x, double y, double step, Form& f) const {
        double top=0, wall=0, skirt=0, close=1e9, torn=-1e9;
        for (const auto& b:v.buttes) {
            const double dx=x-b.x, dy=y-b.y; close=std::min(close,(std::hypot(dx,dy)-(b.a+b.b)*.5)/(b.tall+b.b*.8)); const double least=std::min(b.a,b.b), out=least+b.tall*1.1; if (std::fabs(dx)>b.a+b.b+b.tall || std::fabs(dy)>b.a+b.b+b.tall || step>least*2) continue;
            const double u=std::fabs(dx*b.co+dy*b.si)/b.a, w=std::fabs(dy*b.co-dx*b.si)/b.b, q=std::pow(u*u*u+w*w*w,1/3.);
            double s=(q-1)*least/std::max(q>0 ? std::sqrt((u/b.a*b.b)*(u/b.a*b.b)+w*w)/std::max(q,1e-6) : 1,.35); if (s>out) continue;      // metres from the wall, about
            s+=least*(.20*wave(x,y,least*1.3,v.seed+21)+.08*wave(x,y,least*.45,v.seed+22))+std::min(least*.10,11.)*crag(x,y,60,3,v.seed+23,step);
            const double foot=b.tall*.42, big=ramp(45,130,least); double cap=b.tall;
            if (big>0) {
                // One plateau was cut into all of these, so they stand about as high; but its beds lean, frost and floods have eaten each in its own way.
                // Gullies run back into the walls, pieces of the edge have come down to a lower bed, and of some only a stump of the last bed is left.
                const std::uint32_t q=hash(int(std::lround(b.x)),int(std::lround(b.y)),v.seed+34); const auto part=[&](int n) { return ((q>>(n*6))&63)/63.; };
                const double way=6.28*part(0), bent=(dx*std::cos(way)+dy*std::sin(way))/std::max(b.a,b.b);
                if (s<least*.5) s+=big*ramp(least*.5,least*.25,s)*seen(least*.3,step)*least*(.34*ramp(.17,0,std::fabs(wave(x,y,least*1.15,v.seed+35)))+.16*ramp(.15,0,std::fabs(wave(x,y,least*.52,v.seed+36))));
                double lower=.060*bent*(.6+part(1))+.055*wave(x,y,least*.75,v.seed+37)+.045*crag(x,y,least*.45,4,v.seed+38,step);
                const double fallen=least*std::max(0.,.10+.34*wave(x,y,least*.9,v.seed+39)); lower-=(.11+.08*part(2))*ramp(-fallen-least*.05,-fallen,s)*ramp(.02,.08,fallen/least);
                if (part(3)<.55) { const double left=least*(.42+.22*wave(x,y,least*.7,v.seed+40)); lower-=(.13+.12*part(4))*ramp(-left-least*.06,-left,s); }
                cap*=1+big*lower;
            }
            const double lean=std::max(b.tall*.075,step*1.3);
            const double up=s<-lean ? cap*(1-.02*ramp(-lean*4,-lean,s)) : s<0 ? foot+(cap*.98-foot)*ledges(-s/lean,3,v.seed+31) : foot*std::pow(std::max(0.,1-s/(foot*1.9)),1.35);
            const double fell=ramp(foot*1.9,0,s)*ramp(0,foot*.25,s); if (fell>0 && torn<-1e8) torn=22*crag(x,y,90,4,v.seed+27,step);
            const double all=up+(fell>0 ? fell*torn : 0); if (all>top) { top=all; wall=ramp(lean*.6,-lean*.2,s)*ramp(-lean*2.2,-lean*.9,s); skirt=s>0 ? ramp(foot*1.9,0,s) : 0; }
        }
        // The plain itself: low swells, a dry river, sand in the hollows.
        const double wash=std::fabs(river(x,y-150,3600,.45,v.seed+24)+22*wave(x,y,170,v.seed+20)+9*wave(x,y,45,v.seed+19)), dry=1-ramp(0,4,top), bed=ramp(70,8,wash)*dry;
        f.h+=(9*wave(x,y,900,v.seed+25)+3.5*wave(x,y,260,v.seed+26))*seen(260,step)-4*ramp(70,14,wash)*dry+top;
        f.tint=std::max({wall,skirt,ramp(260,70,wash)*.7,ramp(2.6+1.5*wave(x,y,1500,v.seed+15)+.8*wave(x,y,420,v.seed+16),.3,close)});      // the red dust lies where the walls shed it
        f.strata=std::max({wall,skirt*.85,.8*(1-bed)}); f.bare=std::max(wall,skirt*.45); f.tone=-.10*skirt+.35*bed;
        f.wood=(.05*ramp(.3,.7,wave(x,y,300,v.seed+28))+.30*ramp(110,60,wash)*ramp(24,50,wash)); f.meadow=(.18+.3*ramp(0,.6,wave(x,y,350,v.seed+29))+.35*ramp(160,60,wash))*(1-bed);
    }

    // A river that kept its bed while the land rose: walls in steps of hard and soft beds, side valleys; or loops cut straight down.
    void canyon(const Vista& v, double x, double y, double step, Form& f) const {
        const bool loops=v.kind==Vista::Loops, dead=ground_.planet().pressurePa<2000;
        Rivers::Guide g; const double way=toRiver(v,x,y,&g), d=std::fabs(way), young=grown(v,x,y,f.own); double wide=v.wide*mix(.22,1,young);
        const double half=(loops ? 45 : 60)*mix(.4,1,young); double t=(d-half)/wide+.16*wave(x,y,v.wide*.8,v.seed+41)*ramp(0,.4,d/wide)+rough(x,y,v.wide*.28,5,.52,v.seed+42,step)*(loops ? .06 : .05);
        if (!loops && !dead) {                                   // side valleys, deep where they meet the river
            const double a=std::fabs(wave(x,y,3600,v.seed+43)+.35*wave(x,y,1300,v.seed+44)), b=std::fabs(wave(x,y,1500,v.seed+45));
            // Some run far back into the land, some hardly begin, not alike on the two sides.
            const double run=1+ramp(4000,9000,std::hypot(x,y))*std::clamp(1.5*wave(x,y+(way>0 ? 4e4 : 0),5600,v.seed+18)-.12,-.62,.75); wide*=run;
            t=std::min(t,std::min(a*3.1+d/(wide*3.4)+.05,b*2.6+d/(wide*1.7)+.12));
        }
        // The edge itself: floods have bitten into it, and the land behind it is worn into low swells and steps, not planed.
        const double edge=dead ? 0 : ramp(.62,.95,t)*ramp(2.6,1.2,t); if (edge>0) t-=edge*(.24*ramp(.16,0,std::fabs(wave(x,y,1250,v.seed+50)))*seen(200,step)+.11*ramp(.16,0,std::fabs(wave(x,y,430,v.seed+51)))*seen(70,step));
        const double worn=dead ? 0 : ramp(.80,1.02,t)*(26*wave(x,y,2100,v.seed+52)+15*wave(x,y,640,v.seed+53)*seen(640,step)+15*crag(x,y,260,4,v.seed+54,step)-18*ramp(1.5,1.0,t)*std::max(0.,wave(x,y,900,v.seed+56)))
            // Farther back stumps of a bed that once lay over all of it.
            +(dead ? 0 : v.tall*ramp(1.35,1.9,t)*(.10*ramp(.10,.22,wave(x,y,2700,v.seed+57)+.10*crag(x,y,520,3,v.seed+58,step))+.06*ramp(.16,.26,wave(x,y,1500,v.seed+59))));
        const double beyond=t; t=std::clamp(t,0.,1.); const double most=v.tall*mix(.12,1,young), tall=most-yields(v,x,v.plain(x,y)-most-3,way,half,wide*.9), drop=tall*(1-(dead ? std::pow(ramp(-.25,1,t),.8)+.022*crag(x,y,170,4,v.seed+49,step)*ramp(0,.15,t)*ramp(1,.7,t) : loops ? mix(std::pow(t,.8),ledges(t,3,v.seed+46),.6) : ledges(t,7,v.seed+46)));
        const double land=mix(f.h,v.plain(x,y)+f.lift,.75*ramp(1.05,2.4,beyond)); f.h=land-drop+worn;
        f.tint=dead ? 1 : ramp(1.75+.7*wave(x,y,1700,v.seed+15)+.35*wave(x,y,480,v.seed+16),1.0,beyond);      // the bare beds end where the soil of the plain begins
        // On top the beds lie bare, in low steps.
        f.strata=dead ? 0 : 1; f.bare=dead ? 0 : (loops ? .75 : mix(.55,.35,ramp(.9,1,t)))*(ground_.planet().sea ? 1 : ramp(1,.9,t)); f.wood=t>=1 ? .10*ramp(.1,.6,wave(x,y,420,v.seed+47)) : t<.06 ? .5 : .04; f.meadow=t<.08 ? .8 : .22;
        // Where the land is green the beds show on the steep only: soil and plants hold on the ledges and on top, as in the country around.
        if (!dead) { const double green=ground_.planet().sea ? std::max(v.trees*.9,v.herbs*.55) : 0; f.strata*=1-.55*green; f.bare*=1-.80*green; f.wood=mix(f.wood,.9,green); f.meadow=mix(f.meadow,.9,green); }
        f.h+=ramp(1,1.25,beyond)*(loops ? 7 : 4)*wave(x,y,240,v.seed+48)*seen(240,step);      // from the edge on, little by little: no lip
        ends(v,x,y,step,.45,f); stream(v,g,half,x,y,step,f,loops ? 45 : 60);
    }

    // A volcano that stands alone: slopes that steepen to the top, ravines, a lake at its foot that gives it back. Its crater is a hole that fell in:
    // the rim is as high as the rock that happened to stand there, slices of the wall have slid and lie as steps, stones have run down over them to the
    // floor, and nothing on the floor points to its middle. One at work holds a lake of lava in a pit of the floor; its flows are laid by Fires.h.
    static constexpr double kMouth=.028;                         // radius of the crater, of the foot
    static double steep(double t) { constexpr double k=3.1; return (std::exp(-k*t)-std::exp(-k))/(1-std::exp(-k)); }
    /// Metres outwards from the rim of its crater; a, b: the way there from the middle, one long.
    static double rimOf(const Vista& v, double r, double a, double b, double x, double y, double step) {
        const double m=v.fire.mouth; return r-m*(1+.17*wave(a*1.3+7,b*1.3,1,v.seed+141)+.10*wave(a*3.1,b*3.1+3,1,v.seed+142)+.045*wave(a*9,b*9,1,v.seed+143))-m*.045*rough(x,y,m*.22,4,.55,v.seed+144,step);
    }
    /// Tongues of old lava from under the rim: thickness, 0 where none lies, and `old`, how long ago, 0 the last .. 1.
    static double tongues(const Vista& v, double x, double y, double step, double& old) {
        double thick=0; const double r=std::hypot(x,y); if (r<v.fire.mouth*1.15 || r>v.wide*.62) return 0;
        for (int i=0;i<7;++i) {
            Dice q{v.seed*31u+unsigned(i)*7919u}; const double way=i ? i*.898+q.in(-.3,.3)+v.fire.way : v.fire.way, from=v.fire.mouth*q.in(1.3,2.6), to=v.wide*q.in(.26,.60), half=v.wide*q.in(.007,.014), age=q.next();
            const double t=(r-from)/(to-from), c=std::cos(way), s=std::sin(way); if (t<0 || t>1.05 || x*c+y*s<0) continue;
            // It winds between the ribs, widens where the slope eases and ends in lobes.
            const double w=x*-s+y*c-half*(3.2*wave(r,i*900.+100,v.wide*.12,v.seed+145)+1.1*wave(r,i*700.,v.wide*.035,v.seed+146))*ramp(0,.3,t), wide=half*(.45+1.25*t)*(1+.5*wave(r,w*.6+i*500,half*3.5,v.seed+147)+.25*rough(x,y,half*1.2,3,.5,v.seed+148,step))*std::sqrt(std::max(0.,1-ramp(.8,1.04,t))), e=wide-std::fabs(w);
            if (e<=0) continue; const double bank=half*.13*ramp(0,half*.28,e)*(1+.55*ramp(half*.75,half*.3,e)*ramp(.9,.5,t))*seen(half*.8,step)*ramp(0,.05,t); if (bank>thick) { thick=bank; old=age; }
        }
        return thick;
    }
    void cone(const Vista& v, double x, double y, double step, Form& f) const {
        const auto& c=v.fire; const double r=std::hypot(x,y), a=r>1 ? x/r : 1, b=r>1 ? y/r : 0, s=rimOf(v,r,a,b,x,y,step), m=c.mouth, bent=(m+std::max(s,0.))*(1+.05*wave(a*1.6+3,b*1.6,1,v.seed+51)*ramp(0,m*2,s)+ramp(.25,.8,r/v.wide)*(.15*wave(a*1.1,b*1.1+7,1,v.seed+48)+.10*wave(x,y,v.wide*.45,v.seed+49)+.05*wave(x,y,v.wide*.16,v.seed+50))), t=bent/v.wide, up=t<1.25 ? std::max(steep(t),0.) : 0;
        double h=v.tall*up; const double far=ramp(0,m*.9,s);
        const double flank=far*ramp(1,.45,t), sway=.55*wave(x,y,v.wide*.2,v.seed+52)+.16*wave(x,y,v.wide*.06,v.seed+61), worn=ramp(-.35,.30,wave(x,y,v.wide*.17,v.seed+62));
        const double rib=.6*std::fabs(wave(a*4.2+sway,b*4.2-sway,1,v.seed+53))+.4*std::fabs(wave(a*10+sway*2,b*10+sway,1,v.seed+54)); double lift=0, burnt=0, old=0;
        h+=v.tall*flank*(.044*(rib-.24)*(.22+.78*worn)+.011*rough(x,y,520,5,.55,v.seed+55,step)*(1.5-worn));
        // How high the rim still stands: peaks and saddles, the lowest where the flank opened.
        const double low=std::exp(-std::pow(std::remainder(std::atan2(y,x)-c.way,2*kPi)/.30,2)), crest=m*(.21*wave(a*1.7+2,b*1.7,1,v.seed+149)+.13*wave(a*4.4,b*4.4+6,1,v.seed+150)+.055*wave(a*13,b*13,1,v.seed+151)-.22*low);
        if (s>0) {
            h+=crest*std::pow(ramp(m*1.5,0,s),1.6)-m*.16*low*ramp(m*2.6,m*.5,s)*ramp(0,m*.5,s);
            h+=m*.05*crag(x,y,m*.16,4,v.seed+152,step)*ramp(m*.7,0,s)*ramp(0,m*.10,s);
        } else {
            // The wall, from the rim to the floor: a cliff, slid steps, a fan of stones. Near the middle no word is left of the direction.
            const double top=v.tall*steep(kMouth)+crest, d=-s/m, run=.40+.10*wave(a*2.3+5,b*2.3,1,v.seed+153), w=std::clamp(d/run,0.,1.), slid=ramp(-.15,.35,wave(a*2.1,b*2.1+11,1,v.seed+154));
            const double cliff=w<.16 ? w/.16*.46 : w<.55 ? .46+(w-.16)/.39*.36 : .82+.18*(1-std::pow(1-(w-.55)/.45,1.6)), steps=mix(cliff,ledges(1-std::clamp(w*1.05-.02,0.,1.),4,v.seed+155)*-1+1,.65*slid);
            const double floor=c.floor+m*(.030*wave(x,y,m*.55,v.seed+156)+.045*std::max(0.,wave(x,y,m*.24,v.seed+157))+.016*crag(x,y,m*.10,5,v.seed+158,step));
            h=mix(top,floor,steps)+m*(.075*crag(x,y,m*.17,5,v.seed+159,step)-.05*std::fabs(wave(a*m,b*m,m*.13,v.seed+160))*seen(m*.13,step))*ramp(0,.05,w)*ramp(1,.62,w);
            burnt=ramp(.75,1.05,w);
            if (c.lake>0) {                                      // the pit of the melt: its wall stands over the lake, a shelf of set lava in front of it
                const double e=shoreOfLake(x*c.east[0]+y*c.east[1],x*c.north[0]+y*c.north[1],c.lake,false,step); if (e>-m*.35) { const double wall=c.melt+std::max(-e,0.)*1.9+m*ramp(m*.22,m*.34,-e)+3.2*ramp(0,3,-e)+m*.03*crag(x,y,m*.06,4,v.seed+161,step)*ramp(0,9,-e); h=e>0 ? c.melt-3 : std::min(h,wall); burnt=std::max(burnt,ramp(m*.35,m*.1,-e)); f.melt=ramp(-1,1,e); }
            } else {                                             // cold for long: a second, lesser fall of the floor, off the middle, half filled with stones
                const double px=x-m*.13, py=y+m*.10, e=m*.23*(1+.55*wave(px,py,m*.30,v.seed+162)+.22*wave(px,py,m*.11,v.seed+163))-std::hypot(px,py*1.25); if (e>-m*.05) h-=m*.105*ramp(-m*.02,m*.09,e)*(1+.35*wave(px,py,m*.2,v.seed+164)); }
        }
        // A vent on the flank has built a heap of spatter, open downhill; the land under the crater is level.
        if (const double qx=x-c.x, qy=y-c.y, d=std::hypot(qx,qy), size=m*.30;d<size*1.3) { const double out=(qx*std::cos(c.way)+qy*std::sin(c.way))/std::max(d,1.), hole=ramp(size*.32,size*.12,d); h+=size*.42*(ramp(size*1.15,size*.26,d)*(1-.85*ramp(.35,.95,out)*ramp(0,size*.3,d))-.9*hole)*(1+.3*wave(x,y,size*.5,v.seed+165)); burnt=std::max(burnt,ramp(size*1.3,size*.8,d)); }
        const double thick=tongues(v,x,y,step,old); if (thick>0) { h+=thick*(1+.30*rough(x,y,34,4,.6,v.seed+166,step)); lift=ramp(0,3,thick)*(c.awake ? mix(1,.55,old) : mix(.7,.25,old)); }
        // Small cones of later fires on its skirt: they sit where one crack opened, close to each other, and have run together or been breached.
        for (int i=0;i<5;++i) {
            const std::uint32_t q=hash(i,7,v.seed+57); const auto part=[&](int n) { return ((q>>(n*8))&255)/255.; }; const double w=c.way+2.1+(i<4 ? .22*(part(0)-.5) : 2.2), at=v.wide*(.40+.085*i+.05*part(1)), px=x-at*std::cos(w), py=y-at*std::sin(w), size=130+330*part(2)*part(2);
            const double d=std::hypot(px,py)*(1+.45*wave(px+i*900.,py,size*1.1,v.seed+168)+.18*wave(px,py+i*700.,size*.35,v.seed+169)); if (d<size) h+=size*.42*(ramp(1,.12,d/size)-.35*ramp(.26,.08,d/size));
        }
        const double under=ramp(m*3,m*1.4,r); f.h=mix(f.h,v.base,under)+h;
        // Seen from above no line of its colours goes round it: rock comes far down on ribs and in some parts, elsewhere sand, soil and woods climb high.
        const double climb=up*std::exp(1.25*wave(x,y,v.wide*.42,v.seed+47)+.65*wave(x,y,v.wide*.13,v.seed+63)+.4*wave(x,y,v.wide*.04,v.seed+64)+2.2*(rib-.3)*worn*ramp(1,.4,t)); f.tint=std::max({lift,burnt,ramp(.02,.42,climb)}); if (v.pool.a>0) f.tint=std::max(f.tint,ramp(1500,200,shoreAt(v,v.pool,x,y,step)));
        f.bare=std::max(v.trees>.05 ? ramp(.28,.55,climb) : .5,std::max(lift,burnt)); f.tone=-.25*ramp(.2,.6,climb); f.wood=ramp(.42,.20,climb)*(.55+.45*ramp(-.3,.3,wave(x,y,700,v.seed+58)))*(1-lift*.8); f.meadow=ramp(.55,.25,climb)*(1-lift);
        f.bloom=.6*ramp(.1,.5,wave(x,y,300,v.seed+59))*ramp(.1,.02,climb)*(1-lift); f.lava=std::max(lift,burnt*(c.awake ? .85 : .35)); f.warm=c.awake ? std::max(ramp(m*1.6,m*.4,s),ramp(m*.7,m*.2,std::hypot(x-c.x,y-c.y))) : 0;
        lake(v,x,y,step,f);
    }

    // The mountain that blew itself away: a ring of walls round water, a young cone in it, off the middle.
    void caldera(const Vista& v, double x, double y, double step, Form& f) const {
        const double r=std::hypot(x,y)+1e-3, a=x/r, b=y/r, s=brim(v,x,y), edge=r-s;
        const double crest=v.tall*(.80+.36*wave(a*2.2+4,b*2.2,1,v.seed+63)+.12*wave(a*7+4,b*7,1,v.seed+69)), water=v.tall*.30, deep=water-v.tall*.35; double h;
        if (s>0) h=crest*std::pow(std::max(0.,1-s/(6400*(1+.45*wave(a*1.3,b*1.3+3,1,v.seed+59)+.20*wave(x,y,2600,v.seed+58)))),2.2)+v.tall*.05*rough(x,y,900,5,.5,v.seed+64,step)*ramp(6600,0,s)*ramp(0,260,s);
        else { const double soft=std::max(22.,step*1.6), t=std::clamp((soft*std::log(1+std::exp(std::min(-s/soft,60.)))-soft*.6931*std::exp(s/v.tall*4))/(v.tall*.95),0.,1.), gully=std::fabs(wave(a*v.wide,b*v.wide,230,v.seed+65)); h=crest+(deep-crest)*(t<.25 ? t*2 : .5+(t-.25)*.6667)-v.tall*.11*gully*ramp(.04,.32,t)*ramp(1,.5,t)+v.tall*.05*crag(x,y,150,4,v.seed+66,step)*ramp(0,.08,t); }
        const double ix=x-v.wide*.36, iy=y-v.wide*.30, size=v.wide*.21, lie=(v.seed%628)*.01, along=ix*std::cos(lie)+iy*std::sin(lie), over=iy*std::cos(lie)-ix*std::sin(lie)+.35*size*wave(along,0,size*1.7,v.seed+60);
        // An island of cinders and lava: longer than wide, with tongues and coves.
        const double d=std::hypot(along*.78,over*1.45)*(1+.38*wave(ix,iy,size*.95,v.seed+67)+.16*wave(ix,iy,size*.36,v.seed+61)+.07*wave(ix,iy,size*.13,v.seed+62)*seen(size*.13,step));
        if (d<size && s<0) h=std::max(h,deep+(water-deep+size*.34)*std::pow(1-d/size,1.15)*1.25*(1+.22*crag(x,y,size*.42,4,v.seed+56,step))-size*.10*ramp(size*.14,0,d));
        f.h=v.plain(x,y)*(1-ramp(edge*1.6,edge*.9,r))+v.base*ramp(edge*1.6,edge*.9,r)+h+(f.h-v.plain(x,y));
        if (v.wet && s<0 && f.h<v.base+water+step*.05) f.water=v.base+water;
        if (v.wet && s<0 && f.h<v.base+water+step*4+3) f.brink=v.base+water;
        const double wall=s<0 ? 1 : ramp(120,0,s); f.tint=s<0 ? 1 : ramp(.03,.30,h/v.tall+.12*wave(x,y,1100,v.seed+57)); f.bare=wall*.6; f.strata=.35*wall; f.wood=s>0 ? .95*ramp(.35,.62,.55+.4*wave(x,y,600,v.seed+68)) : .5; f.meadow=.6; if (s<0 && d<size) f.wood=.8;
    }

    // Ice has cut a trough through granite: a flat floor, walls a kilometre high, domes over them, one cut in half at the head of it.
    void valley(const Vista& v, double x, double y, double step, Form& f) const {
        // Its two sides are not alike. They meet behind its head: there one passes into the other.
        const double axis=y-way(v,x); if (x<7300 || std::fabs(axis)>220) { valley(v,x,y,step,axis>0 ? 1 : 0,f); return; }
        Form o=f; const double t=ramp(-220,220,axis); valley(v,x,y,step,0,o); valley(v,x,y,step,1,f);
        const double h=mix(o.h,f.h,t), bare=mix(o.bare,f.bare,t); if (t<.5) f=o; f.h=h; f.bare=bare;
    }
    void valley(const Vista& v, double x, double y, double step, double side, Form& f) const {
        const double axis=y-way(v,x), w=std::hypot(axis,std::max(x-7300,0.)), closed=ramp(6200,7300,x);
        // Prows and bays of the walls, not the same on the two sides.
        const double prow=.9*wave(x+side*9000,axis*.22,1900,v.seed+71)+.34*wave(x+side*5000,axis*.35,700,v.seed+72), floor=v.wide*(1-.35*closed)*(1+.18*prow);
        const double along=x+side*9000, easy=ramp(-.05,.55,wave(x+side*7000,axis*.3,2300,v.seed+70)), high=v.tall*(.84+.42*wave(x+side*4000,axis*.6,2600,v.seed+74)+.10*wave(x,axis,700,v.seed+69)), foot=high*mix(.24,.50,easy), steep=std::max(high*mix(.34,.62,easy),step*3), run=foot+steep;
        // Frost has opened the joints of the rock: buttresses with bays between them, and gullies from the edge down, each with a cone of rubble at its mouth.
        const double far=w-floor-330*prow, lift=std::clamp((far-foot)/steep,-.2,1.2)*high, gully=ramp(.11+.07*wave(along,0,2300,v.seed+48),.01,std::fabs(wave(along,axis*.10,900,v.seed+63)+.20*wave(along,axis*.45,260,v.seed+64)))*seen(260,step);
        // No crack runs from top to foot: the blocks shift with every bed.
        const double split=68*crag(along,axis*.4+lift*.35,330,2,v.seed+73,step)+30*crag(along+lift*.22,lift*.55,96,4,v.seed+65,step);
        const double s=far-ramp(-foot,0,far-foot)*split-gully*ramp(foot*.5,run,far)*ramp(run*2.6,run,far)*steep*.95, t=(s-foot)/steep, sag=.09*wave(along,axis*.2,820,v.seed+62)+.035*wave(along,axis,210,v.seed+61);
        const double way=std::clamp(t+sag*ramp(0,.2,t)*ramp(1,.8,t),0.,1.), few=ramp(.5,.7,easy), shelf=mix(ledges(way,5,v.seed+60),ledges(way,3,v.seed+60),few), whole=ramp(-.25,.35,wave(along,lift*.8,560,v.seed+59)), rubble=.10+.09*gully+.05*std::fabs(wave(along,0,430,v.seed+58));
        double h=high*(s<=0 ? 0 : s<foot ? rubble*std::pow(s/foot,1.5) : t<1 ? mix(rubble,.94,mix(std::pow(t,.92),shelf,mix(1.,.6,whole))) : .94+.06*ramp(run,run*2.2,s)); const double wall=ramp(-.10,.06,t)*ramp(1.25,.97,t), top=ramp(run*.95,run*1.6,s);
        h+=wall*4.5*crag(x,y,34,3,v.seed+57,step)+ramp(.02,.5,s/foot)*ramp(.2,-.1,t)*9*crag(x,y,48,3,v.seed+56,step)+ramp(.9,1.05,t)*ramp(run*2.4,run,s)*22*crag(x,y,170,4,v.seed+55,step);
        h+=top*(120*high_*std::max(0.,wave(x,y,1500,v.seed+75))+60*std::max(0.,wave(x,y,620,v.seed+76)));      // domes
        // Behind the walls the land climbs on to the ridges between the side valleys.
        double edge=s; h=carved(v,x,y,step,f.lift,h+.52*std::max(s-run*1.15,0.),v.tall*2.5,edge); const double line=h/v.tall/(1+.9*lush(v)), ridge=ramp(1.05,1.6,line);
        // The one that everybody comes for: a dome with its face sheared off.
        const double hx=x-5300, hy=y-(v.seed&1 ? 900 : -900), face=(v.seed&1 ? -1 : 1)*hy*.9-hx*.42, d=std::sqrt(hx*hx*.8+hy*hy*1.25);
        if (d<1500) { const double dome=v.tall*1.42*std::sqrt(std::max(0.,1-std::pow(d/1050,2.6))), sheer=face+(icy_ ? 70*crag(x,y,310,4,v.seed+68,step)+40*wave(x,y,520,v.seed+45) : 0), cut=sheer>40 ? (icy_ ? std::pow(ramp(560,40,sheer),.8) : ramp(150,40,sheer)) : 1, one=dome*cut;      // frost has broken the face where all is ice
             if (one>h) h=one; else h=std::max(h*mix(1,.9,ramp(40,150,face)*ramp(1050,930,d)),one); }
        f.h+=h+yields(v,x,v.plain(x,y)-4,axis,60,v.wide*1.4);
        // Water that falls from a side valley left hanging.
        const double fx=x-1500-(v.seed%5u)*260; if (v.wet && axis>0 && std::fabs(fx)<60 && s>foot*.8 && s<run*1.05) { const double half=5+13*ramp(run,foot,s); f.foam=ramp(half,half*.4,std::fabs(fx+7*wave(0,s,60,v.seed+77))); f.h-=6*f.foam; }
        const double glade=.5+.5*wave(x,y,640,v.seed+78)+.22*wave(x,y,190,v.seed+79);
        // Bays are darker than prows; water that seeps from a ledge leaves short dark tongues; where it is warm and wet, green hangs on whatever holds soil.
        const double stain=ramp(.08,.45,wave(along,h*.10,26,v.seed+66))*ramp(-.1,.3,wave(along,h*.7,260,v.seed+67))*seen(26,step), cut=ramp(0,120,edge);
        f.moss=wall*cut*std::min(1.,v.herbs*1.4)*ramp(4,20,v.warmC)*.85*ramp(.10,.34,.7*wave(along,h*1.1,190,v.seed+54)+.55*wave(along,h*.8,52,v.seed+53)*seen(52,step)+.45*wave(along,h*.7,21,v.seed+50)*seen(21,step)+.20*(1-whole)-.15*std::clamp(split/45,-1.,1.));
        f.moss=std::max(f.moss,(1-wall)*ramp(0,.3,s/foot)*.95*lush(v)*ramp(-.55,-.15,wave(x,y,310,v.seed+47)+.5*wave(x,y,90,v.seed+46)*seen(90,step)));
        f.bare=ground_.planet().sea ? std::max({wall*.30,top*.30*(1-lush(v)),ridge*.7}) : wall*.6; f.granite=std::max(wall,.6*f.bare);
        f.tone=-.30*std::max(f.bare-wall,0.)+wall*(-.18-.30*ramp(.12,.02,std::fabs(wave(along*.15,h,170,v.seed+49)))+.42*std::clamp(split/45,-1.,.7)+.20*wave(along,h*.8,150,v.seed+52)+.16*wave(along,h*1.3,41,v.seed+51)*seen(41,step)-.50*stain-.30*gully); const bool full=ground_.planet().wood.closed; f.wood=mix(s>0 ? (full ? .97 : .85) : (full ? ramp(.10,.35,glade) : ramp(.50,.78,glade)*.95),full ? .85 : .45,top)*ramp(1.25,.95,line); f.meadow=(1-.4*top)*ramp(1.6,1.1,line); f.bloom=ramp(.1,.55,wave(x,y,170,v.seed+80)+.4*wave(x,y,45,v.seed+81))*(s<0 ? .8 : 0);
        lake(v,x,y,step,f); ends(v,x,y,step,.8,f);
        if (v.wet && x<7400) {
            // Its bed is the wider one, the stream finds its own way in it.
            const double t=170/830.*std::cos(x/830)+60/310.*std::cos(x/310+1)+420/2900.*std::cos(x/2900+(v.seed%7u)), q=std::sqrt(1+t*t);
            stream(v,{(axis-170*std::sin(x/830)-60*std::sin(x/310+1))/q,.6*std::sin(x/310+1),1/q,t/q},30,x,y,step,f,30);
        }
    }

    // Glaciers eating a mountain from three or four sides leave a horn, sharp ridges, bowls with lakes under them.
    void horn(const Vista& v, double x, double y, double step, Form& f) const {
        double best=0, bare=0; const double wx=x+v.wide*(.07*wave(x,y,v.wide*.55,v.seed+81)+.022*wave(x,y,v.wide*.17,v.seed+82)), wy=y+v.wide*(.07*wave(x,y,v.wide*.55,v.seed+83)+.022*wave(x,y,v.wide*.17,v.seed+84));
        for (int k=0;k<3;++k) {                                  // the one, and at times a lesser one or two on the ridges behind it
            const std::uint32_t q=hash(k,11,v.seed); if (k && (q>>28)>9u) continue; const auto part=[&](int n) { return ((q>>(n*5))&31)/31.; }; const double less=.52+.24*part(0), away=1.0+.8*part(1), to=(k==1 ? 1 : -1)*(.35+1.1*part(2));
            const double tall=v.tall*(k ? less : 1), size=v.wide*(k ? .62+.40*less : 1), px=wx-(k ? v.wide*away*std::cos(to) : 0), py=wy-(k ? v.wide*away*std::sin(to) : 0), turn=k ? part(3)*1.5 : .15+.5*part(3);
            if (std::hypot(px,py)>size*1.7) continue;
            // Faces of a pyramid, each hollowed by its own glacier; between two of them an edge like a knife.
            double t=-1e9, next=-1e9, along=0; const int faces=part(4)<.45 ? 3 : 4;
            for (int i=0;i<faces;++i) { const double a=turn+i*6.2832/faces+.25*(((q>>(i*3))&7)/7.-.5), c=std::cos(a), n=std::sin(a), e=(px*c+py*n)/size; if (e>t) { next=t; t=e; along=py*c-px*n; } else next=std::max(next,e); }
            const double gap=t-next, u=std::clamp(1-std::max(t,std::hypot(px,py)/size*.60),0.,1.), face=ramp(0,.05,gap)*ramp(.02,.12,u);
            const double up=.34*u+.66*std::pow(u,2.1)-.135*ramp(0,.38,gap)*4*u*(1-u)*ramp(0,.2,u)+face*ramp(.95,.7,u)*(.030*(.35-std::fabs(wave(along+k*999.,t*size*.22,360,v.seed+85)))+.014*(.35-std::fabs(wave(along+k*999.,t*size*.30,130,v.seed+86)))*seen(130,step));
            bare=mix(bare,u,ramp(-60,60,up*tall-best)); best=std::max(best,up*tall);
        }
        double steep=ramp(.10,.30,bare); best+=steep*crag(x,y,150,4,v.seed+87,step)*25;
        double edge=1e9; const double around=carved(v,x,y,step,f.lift,1e5,v.tall*1.05,edge); steep=mix(steep,ground_.planet().sea ? .5*ramp(.35,.62,around/v.tall) : 0,ramp(-60,60,around-best)); best=std::max(best,around);
        f.h+=std::max(best,0.); f.tone=-.05; const double line=best/v.tall/(1+1.2*lush(v)); f.bare=steep*.75*mix(1,ramp(.15,.45,line),lush(v));
        f.wood=ramp(.22,.10,line)*ramp(.45,.75,.55+.45*wave(x,y,560,v.seed+88)); f.meadow=ramp(.38,.2,line); f.bloom=ramp(.0,.5,wave(x,y,170,v.seed+89))*ramp(.12,.03,line);
        lake(v,x,y,step,f);
    }

    // The edge of a tableland that falls apart into fins, windows and pinnacles, in an amphitheatre open to one side.
    void hoodoos(const Vista& v, double x, double y, double step, Form& f) const {
        const double round=bowl(v,x,y)+1, a0=x+v.wide*1.6, ax=a0<0 ? a0*.12 : a0, edge=lip(v,x,y);
        const double t=std::clamp(-edge/v.wide,0.,1.), up=v.tall*(1-ramp(0,1,t)*.35-.65*t)*ramp(9500,1500,edge+2200*wave(x,y,4300,v.seed+89));
        const double zone=ramp(0,.05,t)*ramp(.95,.55,t); double cut=0;
        if (zone>0) {
            // Fins run down the slope, joints break them into needles.
            const double nx=ax/round, ny=y*.30/round, down=x*nx+y*ny+18*wave(x,y,170,v.seed+93), along=y*nx-x*ny+14*wave(x,y,140,v.seed+94); double deep=1;
            for (int scale=0;scale<2;++scale) {
                const double a=scale ? 26 : 58, b=scale ? 40 : 96; if (seen(a,step)<=0) continue; const double u=along/a, w=down/b, fu=std::floor(u), fw=std::floor(w); double gap=1;
                for (int j=-1;j<=1;++j) for (int i=-1;i<=1;++i) { const std::uint32_t h=hash(int(fu)+i,int(fw)+j,v.seed+95u+unsigned(scale)); const double cx=fu+i+.5+((h&255)/255.-.5)*.5, cy=fw+j+.5+(((h>>8)&255)/255.-.5)*.5, big=.25+.15*((h>>16)&255)/255.; const double q=std::hypot(u-cx,w-cy)/big; gap=std::min(gap,.42*((h>>24)&255)/255.*(scale ? .6 : 1)+.10*q*q+.75*ramp(.45,1.25,q)); }
                // A needle: a blunt tip, a neck, a foot; no two of one height.
                deep=scale ? std::min(deep,mix(1,gap,.62)) : gap;
            }
            cut=deep*(46+44*ramp(.06,.35,t))*high_*zone;
        }
        f.h+=up-cut+rough(x,y,30,4,.5,v.seed+97,step)*1.6*zone; f.strata=std::max(zone,ramp(0,.1,t)*.6); f.bare=std::max(zone,.25*ramp(0,.1,t)); f.tone=.30*zone; f.tint=std::max(zone,edge>0 ? ramp(900+700*wave(x,y,1200,v.seed+88),60,edge) : ramp(-1.9*v.wide,-.9*v.wide,edge+500*wave(x,y,1200,v.seed+88)));
        f.wood=t<=0 ? .55*ramp(.35,.7,.5+.5*wave(x,y,420,v.seed+98)) : t>=.9 ? .45 : .10*cut/60; f.meadow=t<=0 ? .7 : .5;
    }

    // Old mud and sand in bright beds, tilted, folded and washed into soft ridges.
    void stripes(const Vista& v, double x, double y, double step, Form& f) const {
        const double wx=x+160*wave(x,y,1300,v.seed+101), wy=y+160*wave(x,y,1300,v.seed+102), a=1-std::fabs(wave(wx*.7,wy,v.wide,v.seed+103))*1.9, b=1-std::fabs(wave(wx,wy,v.wide*.36,v.seed+104))*1.8;
        const double broad=.5+.5*wave(x,y,3200,v.seed+105), ridge=std::max(a,0.)*(.45+.55*broad)*mix(ramp(-.20,.25,wave(x,y,4300,v.seed+99)),1,ramp(6500,3000,std::hypot(x,y))); double h=v.tall*(std::pow(ridge,1.25)+.26*std::max(b,0.)*ramp(.1,.6,ridge));
        const double c=std::fabs(wave(wx,wy,95,v.seed+106))+.5*std::fabs(wave(wx,wy,42,v.seed+107))*seen(42,step); h-=9*c*seen(95,step)*ramp(.05,.35,ridge)*ramp(1.05,.7,ridge);
        f.h+=h; f.strata=1; f.tint=ramp(.02,.22,ridge+.10*wave(x,y,520,v.seed+100)); f.bare=ramp(.06,.2,ridge); f.wood=0; f.meadow=.3*(1-f.bare);
    }

    /// Ridges of sand across the wind: a long back that steepens to the crest, a slip face at the angle dry sand rests, whatever the height. u: metres down the wind.
    static double ridge(double u, double l, double tall) {
        const double p=u/l-std::floor(u/l), slip=std::clamp(tall/(l*.60),.05,.42), up=1-slip;
        const double a=p/up, b=(1-p)/slip; return tall*(p<up ? a*a*(1.75-.75*a) : b*(1+.12*b*(1-b)));
    }
    /// One too low for a slip face: the lee side is steeper, no edge.
    static double lesser(double u, double l, double tall) { const double p=u/l-std::floor(u/l); return tall*(p<.66 ? ramp(0,.66,p) : ramp(1,.66,p)); }
    struct Dune { double up=0, slip=0, tall=0; };                 // metres; how much of a slip face this is, 0..1; the height of the crest here
    // A sea of dunes: great crests that wind away from the eye, lesser ones on their backs, ripples of a stride on those; no slip face carries any.
    static Dune dune(const Vista& v, double x, double y, double step) {
        const double turn=1.12+.0011*double(v.seed%256u), c=std::cos(turn), q=std::sin(turn), near=wave(x,y,1250,v.seed+122); Dune o;
        const double u=x*c+y*q+v.wide*(.62*wave(x,y,3400,v.seed+121)+.24*near)+14*wave(x,y,210,v.seed+123)*seen(210,step);
        o.tall=v.tall*std::clamp(.62+.55*wave(x,y,2300,v.seed+124)+.25*near,.16,1.15); // A crest is sharper than a coarse mesh can follow: there it is rounded over four of its steps, or it breaks into teeth.
        const double w=std::min(step*1.9,v.wide*.09); o.up=(ridge(u-w,v.wide,o.tall)+2*ridge(u,v.wide,o.tall)+ridge(u+w,v.wide,o.tall))*.25*seen(v.wide,step);
        const double p=u/v.wide-std::floor(u/v.wide), face=std::clamp(o.tall/(v.wide*.60),.05,.42), back=ramp(1-face*1.02,1-face*1.5,p)*ramp(.02,.3,p); o.slip=ramp(1-face,1-face*.8,p);
        // The wind of another season built these: they cross the great ones aslant, here in trains, there not at all.
        for (int k=0;k<3;++k) {
            const double l=k==0 ? 150 : k==1 ? 31 : 6.4, w=seen(l,step); if (w<=0) break; const double t=turn+(k==0 ? .42 : k==1 ? -.25 : .12), sway=l*(.75*wave(x,y,l*4.1,v.seed+126u+unsigned(k))+.22*wave(x,y,l*1.7,v.seed+129u+unsigned(k)));
            const double much=std::clamp((k==2 ? .7 : .30)+.85*wave(x,y,l*5.3,v.seed+132u+unsigned(k)),0.,1.); o.up+=w*back*lesser(x*std::cos(t)+y*std::sin(t)+sway,l,l*(k==0 ? .050 : k==1 ? .040 : .028)*much);
        }
        return o;
    }
    void dunes(const Vista& v, double x, double y, double step, Form& f) const {
        const double field=ramp(.05,.95,f.own)*mix(ramp(-.5,.1,wave(x,y,6200,v.seed+119)),1,ramp(8500,4500,std::hypot(x,y))); const Dune d=dune(v,x,y,step);
        f.h+=d.up*field; f.sand=field; f.wood=0; f.meadow=0; f.tone=field*(.12*(d.up/std::max(v.tall,1.)-.4)-.10*d.slip);
    }
    // The floor of a lake that is gone: a crust of salt, broken into plates by its own growth, their rims pushed up; brown clay towards the shore.
    void playa(const Vista& v, double x, double y, double step, Form& f) const {
        const double shore=std::hypot(x*.92,y)-v.wide*(1+.38*wave(x,y,6400,v.seed+141)+.13*wave(x,y,2100,v.seed+142)+.10*wave(x,y,800,v.seed+144)+.04*wave(x,y,290,v.seed+139))-60*wave(x,y,380,v.seed+143)*seen(380,step), floor=v.base-9;
        const double land=f.h; f.h=mix(floor,std::max(land,floor+.6),ramp(0,1500,shore)); f.wood=0; f.meadow=0;
        if (shore>300) { const double flat=f.h; buttes(v,x,y,step,f); f.h=mix(flat,f.h,ramp(300,800,shore)); }
        const double in=ramp(260,-420,shore); f.tint=std::max({in,ramp(700+500*wave(x,y,900,v.seed+140),0,shore),shore>300 ? f.tint : 0.}); if (in<=0) return;
        double rim=0, tone=0;
        for (int k=0;k<2;++k) {                                  // plates of a room, thinner cracks in them
            const double l=k ? 2.6 : 11; if (seen(l,step)<=0) break; const double px=(x+l*.35*wave(x,y,l*2.3,v.seed+145))/l, py=(y+l*.35*wave(x,y,l*2.3,v.seed+146))/l, fx=std::floor(px), fy=std::floor(py); double a=9, b=9; std::uint32_t whose=0;
            for (int j=-1;j<=1;++j) for (int i=-1;i<=1;++i) { const std::uint32_t g=hash(int(fx)+i,int(fy)+j,v.seed+147u+unsigned(k)); const double d=std::hypot(fx+i+.5+((g&255)/255.-.5)*.8-px,fy+j+.5+(((g>>8)&255)/255.-.5)*.8-py); if (d<a) { b=a; a=d; whose=g; } else b=std::min(b,d); }
            const double edge=(b-a)*l*.5, w=seen(l*.35,step)*(k ? .45 : 1); rim+=w*std::exp(-edge*edge/(k ? .010 : .055)); tone+=w*((((whose>>16)&255)/255.)-.5)*(k ? .05 : .10);
        }
        const double old=ramp(-.45,.35,wave(x,y,900,v.seed+149)+.4*wave(x,y,240,v.seed+150));
        f.h+=in*(.13*std::min(rim,1.2)+.25*wave(x,y,420,v.seed+148)*seen(420,step)); f.salt=in*(.55+.45*old)*ramp(1500,-900,shore+500*wave(x,y,1100,v.seed+151)); f.salt=std::max(f.salt,in*.35); f.tone=tone+.16*std::min(rim,1.)-.10*(1-old);
    }

    // A river with more stones than it can carry: it lays them down, loses its way among them and runs in many arms; woods to the edge of the stones.
    void braids(const Vista& v, double x, double y, double step, Form& f) const {
        const double e0=8, bent=bend(v,x), turn=(bend(v,x+e0)-bent)/e0, axis=(y-bent)/std::sqrt(1+turn*turn), w=std::fabs(axis), side=axis>0 ? 1 : 0;
        const double bed=v.wide*(1+.55*wave(x,0,1300,v.seed+121))+.10*v.wide*wave(x,axis,130,v.seed+122), edge=w-bed;
        const double from=w-bed-150-420*(.5+.5*wave(x+side*6000,axis*.2,1700,v.seed+123)), run=1900*(1+.25*wave(x+side*3000,0,2600,v.seed+124)), high=v.tall*(1+.35*wave(x+side*4000,axis*.4,2900,v.seed+125)+.10*wave(x+side*800,axis,800,v.seed+126));
        const double t=std::clamp(from/run,0.,1.6), up=t<1 ? t*t*(3-2*t) : 1+.10*ramp(1,1.6,t), spur=.33-std::fabs(wave(x+side*900+w*.3,axis*.30,1150,v.seed+127)), gully=.33-std::fabs(wave(x+side*700-w*.2,axis*.35,380,v.seed+120));
        f.h+=yields(v,x,v.plain(x,y)-5,w,v.wide*1.2,v.wide*7)+high*up*(1+(.62*spur+.20*gully*seen(380,step))*ramp(.03,.40,t))+rough(x,y,260,5,.5,v.seed+128,step)*14*ramp(0,.15,t);
        f.wood=.97; f.meadow=.6; f.tint=ramp(4200+1700*wave(x,y,2600,v.seed+119)+700*wave(x,y,800,v.seed+118),700,w);
        if (!v.course) return;
        ends(v,x,y,step,.9,f);
        if (const double full=v.course.full(x)*ramp(.90,.97,f.own);edge<=120 && full>0) stones(v,x,axis,turn,full,step,f);
    }
    static void stones(const Vista& v, double x, double axis, double turn, double full, double step, Form& f) {
        auto o=Rivers::arms(x,axis,v.wide,full,v.seed,step); if (o.inside<=0) return;
        const double level=v.course.at(x), g=v.course.down*std::sqrt(1+turn*turn), rx=(o.rx-o.ry*turn)/g; o.ry=(o.rx*turn+o.ry)/g; o.rx=rx;        // from along the valley to the axes of the place
        if (f.water<-1e29) f.h=std::max(f.h,mix(f.h,level+1.4,ramp(0,.5,o.inside))); flow(o,level,step,f); f.wood=o.inside>.5 ? f.wood*ramp(1.0,1.35,o.height) : f.wood;
    }

    // Mountains on both sides, range behind range between them, each paler than the one before: the star goes down in the gap.
    void gate(const Vista& v, double x, double y, double step, Form& f) const {
        const double wx=x+520*wave(x,y,3300,v.seed+139)+260*wave(x,y,1500,v.seed+141)+90*wave(x,y,480,v.seed+142), wy=y+520*wave(x,y,3300,v.seed+140)+260*wave(x,y,1500,v.seed+143)+90*wave(x,y,480,v.seed+144); double best=0, bare=0;
        for (std::size_t k=0;k<v.buttes.size();++k) {
            const auto& b=v.buttes[k]; const double px=wx-b.x, py=wy-b.y, u=px*b.co+py*b.si, w=py*b.co-px*b.si, past=std::max(std::fabs(u)-b.b,0.); if (std::fabs(w)>b.a*1.7 || past>b.a*1.7) continue;
            // A crest with summits and saddles, and spurs that run down from it on both sides with ravines between them.
            const std::uint32_t q=v.seed+151u+unsigned(k)*13u; const double end=std::min(std::fabs(u)/b.b,1.6), crest=(k<4 ? 1-.50*std::pow(end,1.4) : 1-.12*end*end)*(1+.20*wave(u,0,1900,q)+.13*wave(u,0,700,q+1)+.22*(.3-std::fabs(wave(u,0,520,q+3))));
            const double spur=std::fabs(wave(u+w*.25,w*.30+(w>0 ? 5e3 : 0),b.a*.62,q+2))*ramp(0,.12,std::fabs(w)/b.a), away=std::hypot(past,w)/b.a, d=away*(1+.55*(spur-.25)*ramp(.03,.35,away)), t=std::clamp(1-d,0.,1.), up=crest*(.62*t+.38*t*t);
            bare=mix(bare,t,ramp(-60,60,up*b.tall-best)); best=std::max(best,up*b.tall);
        }
        // They are the fronts of a mountain country: crests that wind and part go on from them on both sides, lower and lower.
        const double aside=ramp(1900,6200,std::fabs(y)-std::max(x,0.)*.06)*ramp(-15000,-5000,x+5000*wave(x,y,4800,v.seed+159)), kx=wx+420*wave(x,y,2100,v.seed+152), ky=wy+420*wave(x,y,2100,v.seed+153), a=1-1.9*std::fabs(wave(kx,ky,4600,v.seed+154)), c=1-1.9*std::fabs(wave(kx,ky,1900,v.seed+155)), e=(1-1.9*std::fabs(wave(kx,ky,800,v.seed+156)))*seen(800,step);
        const double country=v.tall*aside*(.62+.38*wave(x,y,7000,v.seed+157))*std::max(.20+.46*a+.24*c*(.4+.6*std::max(a,0.))+.10*e*std::max(a,0.),0.), meet=std::max(300-std::fabs(best-country),0.); bare=mix(bare,std::max(bare,.7*ramp(.2,.6,country/v.tall)),ramp(-60,60,country-best)); best=std::max(best,country)+meet*meet/1200*ramp(0,300,std::max(best,country));
        const double body=ramp(20,420,best); best+=body*(170*crag(x,y,1300,7,v.seed+145,step)+30*rough(x,y,380,4,.5,v.seed+146,step));
        const double line=best/v.tall;
        best=std::max(best,f.lift*ramp(2200,6500,std::fabs(y)));      // beside the gap the mountains that stand there anyway
        f.h+=std::max(best,0.)+(1-body)*(26*wave(x,y,1500,v.seed+147)+9*wave(x,y,420,v.seed+148)); const double woods=1+1.5*lush(v); f.bare=ramp(.30,.55,line/woods)*ramp(.1,.4,bare); f.tone=-.08; f.tint=std::max(ramp(.03,.16,line+.05*wave(x,y,900,v.seed+158)),.0);
        f.wood=ramp(.30,.16,line/woods)*ramp(.40,.7,.55+.45*wave(x,y,620,v.seed+149)); f.meadow=ramp(.45,.25,line/woods); f.bloom=ramp(.1,.5,wave(x,y,170,v.seed+150))*ramp(.1,.03,line);
    }

    // ----- what lies there -----------------------------------------------------------------------------------------
    /// Beds of the rock by height, from pale to dark, 0..1 each; a few thick ones, thin ones between them.
    static void bed(double h, double& red, double& pale, std::uint32_t s, double thick) {
        red=pale=0; double w=1; for (int k=0;k<3;++k,thick*=.37,w*=.6) { const double at=h/thick+.35*k; const int i=int(std::floor(at)); const double u=at-i; const auto part=[&](int n, int m) { return ((hash(i+n,k,s)>>(m*8))&255)/255.-.5; }; const double t=ramp(.80,1,u); red+=w*mix(part(0,0),part(1,0),t); pale+=w*mix(part(0,1),part(1,1),t); }
    }
    void paint(const Form& f, double slope, double bend, double step, double h, Cover& c) const {
        const Vista& v=*f.of; const Look& l=ground_.planet(); const double x=f.x, y=f.y; double own=f.own;
        if (f.water>-1e29 && f.water>=f.h-1e-6 && own>=.9 && v.frozen) {
            const double white=ramp(-.1,.5,wave(x,y,150,v.seed+110)+.5*wave(x,y,40,v.seed+109)); c.ice=255; c.wet=0; c.sand=c.rock=c.grass=c.trees=c.soil=0; c.snow=std::uint8_t(230*white);
            c.color[0]=std::uint8_t(mix(120,232,white)); c.color[1]=std::uint8_t(mix(176,238,white)); c.color[2]=std::uint8_t(mix(205,245,white)); return; }
        const bool under=f.water>-1e29 && f.water>=f.h-1e-6 && own>=.9;       // painted first as the bed that is seen through the water
        if (l.sea && h<=0 && !under) return;
        const Cover before=c; own*=f.tint;
        const double held=l.sea ? .20*std::max(v.trees,v.herbs*.6) : 0, cliff=ramp(.55+held,1.15+held,slope*(1+.6*ramp(20,300,step))+.16*wave(x,y,46,v.seed+107)*seen(46,step)), bare=std::clamp(std::max(cliff*ramp(.02,.25,f.own),f.bare*ramp(.02,.45,own)),0.,1.)*(1-f.moss);
        // Snow as cold as the new height makes it.
        const double temp=v.warmC-std::clamp(6.5*l.gravityG,0.,10.)*(h-v.base)/1000, cold=l.sea ? ramp(-1.5,-7,temp+2.2*wave(x,y,260,v.seed+111)+1.1*wave(x,y,60,v.seed+112))*ramp(1.5,.75,slope) : 0;
        const double was=1-c.snow/255., snow=std::clamp(std::max(cold*ramp(60,260,f.lift),c.snow/255.*mix(1,ramp(1.4,.7,slope),own)),0.,1.)*(1-f.warm);
        const auto lin=[](std::uint8_t b) { const double q=b/255.; return q*q; }; double col[3]={lin(c.color[0]),lin(c.color[1]),lin(c.color[2])};
        const double mott=.5*wave(x,y,170,v.seed+113)+.35*rough(x,y,37,4,.6,v.seed+114,step), wood=f.wood>=0 ? f.wood*std::min(1.,v.trees*1.7)*ramp(1.0+.5*f.moss,.55+.5*f.moss,slope) : c.trees/255., herb=f.meadow>=0 ? f.meadow*std::min(1.,.25+v.herbs*1.4) : c.grass/255.;
        const double green=(1-bare)*(1-snow), trees=l.canopy ? mix(c.trees/255.,wood,own)*(1-bare*.92)*(1-snow) : 0, grass=l.herbs ? mix(c.grass/255.,herb,own)*green : 0;
        // Bare rock: the planet's own, in beds where it has them; iron stains it where there was water and air.
        double red=0, pale=0; const double rust=l.sea || (l.pressurePa>300 && l.hotC<200 && l.soil.r>l.soil.b*1.5f) ? 1 : l.icy ? 0 : l.pressurePa>300 ? .5 : .12; const double lay=v.kind==Vista::Stripes ? h+.34*x+.12*y+10*wave(x,y,300,v.seed+115) : h-(v.bx*x+v.by*y)+6*wave(x,y,900,v.seed+116);
        if (f.strata>0) bed(lay,red,pale,v.seed+117,v.kind==Vista::Stripes ? 46 : v.kind==Vista::Hoodoos ? 34 : 88);
        const double k=f.strata, bright=std::exp((.55+.5*(1-rust))*pale*k+f.tone+.30*mott-.22*std::clamp(bend*.6,-1.,1.)*0); double rock[3]={l.rock.r,l.rock.g,l.rock.b};
        if (k>0 && rust>0) {
            const bool vivid=v.kind==Vista::Stripes; const double iron=std::clamp(.62+.9*red,0.,1.), light=vivid ? .34 : .27;
            const double hue[3]={light*mix(1.10,1.28,iron),light*mix(.92,vivid ? .50 : .60,iron),light*mix(.70,vivid ? .30 : .34,iron)}; const double much=std::min(1.,k*1.1)*rust; for (int i=0;i<3;++i) rock[i]=mix(rock[i],hue[i],much);
        } else if (l.sea && f.granite+ramp(.2,.3,f.tone)>0) { const double sun[3]={.29,.265,.23}, damp[3]={.200,.188,.165}, much=.6*std::max(f.granite,ramp(.2,.3,f.tone)); double granite[3]; for (int i=0;i<3;++i) granite[i]=mix(sun[i],damp[i],f.granite*std::min(1.,v.herbs*1.4)*ramp(4,20,v.warmC)); for (int i=0;i<3;++i) rock[i]=mix(rock[i],granite[i],much); }
        // Where it rains, rock weathers to the colour of the soil that comes of it, here more, there less, and no edge between the two is even.
        if (l.sea && l.pressurePa>2000) { const double soil[3]={l.soil.r,l.soil.g,l.soil.b}, much=(1-.8*std::min(k*1.1,1.))*(1-.6*f.granite)*std::clamp(.58+.55*mott+.25*wave(x,y,640,v.seed+108),.12,.92); for (int i=0;i<3;++i) rock[i]=mix(rock[i],soil[i]*.72,much); }
        double ground[3]; const double floor=std::min(1.,k*1.2)*own*(1-grass)*.75*rust; for (int i=0;i<3;++i) ground[i]=mix(col[i],rock[i]*1.02,floor);
        // Meadow and wood in the colours of the planet's plants.
        const double herbC[3]={l.herb.r,l.herb.g,l.herb.b}, leafC[3]={l.leaf.r,l.leaf.g,l.leaf.b}, soilC[3]={l.soil.r,l.soil.g,l.soil.b};
        const double lum=(l.leaf.r*.3+l.leaf.g*.6+l.leaf.b*.1), crownC[3]={lum*1.02,lum*1.05,lum*.52};
        for (int i=0;i<3;++i) {
            double g=mix(ground[i],mix(herbC[i],soilC[i],.22)*(1+.5*mott),own*grass*.9);
            g=mix(g,(leafC[i]*.5+crownC[i]*.5)*.62*(1+.4*mott),own*std::min(1.,trees*1.1)*ramp(1,3,step)*.94);
            col[i]=mix(g,rock[i]*bright,bare);
        }
        if (f.lava>0) for (int i=0;i<3;++i) { const double skin=(i==2 ? .036 : i ? .037 : .040)*std::exp(.45*mott+.25*wave(x,y,9,v.seed+167)*seen(9,step)), aged=mix(skin,rock[i]*bright*.55,.30); col[i]=mix(col[i],std::min(aged,col[i]),f.lava*own); }
        if (f.bloom>0 && l.herbs && grass>.2) {
            // Flowers in drifts, two colours of them a place, chosen against the green.
            static constexpr double kinds[5][3]={{.34,.17,.36},{.60,.43,.06},{.58,.56,.50},{.50,.10,.07},{.20,.22,.46}};
            const auto& p=kinds[v.seed%5u]; const auto& q=kinds[(v.seed/5u+1+v.seed)%5u]; const double t=ramp(-.2,.2,wave(x,y,110,v.seed+118)), much=f.bloom*own*grass*(.10+.32*ramp(-.1,.4,wave(x,y,24,v.seed+119)))*(1-trees); for (int i=0;i<3;++i) col[i]=mix(col[i],mix(p[i],q[i],t),much);
        }
        for (int i=0;i<3;++i) col[i]=mix(col[i],i==2 ? .89 : i ? .85 : .82,std::max(0.,(snow-(1-was))/std::max(was,.02))*(snow>1-was ? 1 : 0));
        if (const double s=f.sand*own;s>0) { const double q=std::exp(f.tone+.10*mott); const double sand[3]={l.sand.r,l.sand.g,l.sand.b}; for (int i=0;i<3;++i) col[i]=mix(col[i],sand[i]*q,s*(1-bare)); }
        if (const double s=f.salt*own;s>0) { static constexpr double crust[3]={.68,.645,.585}; const double q=std::exp(f.tone+.10*mott); for (int i=0;i<3;++i) col[i]=mix(col[i],std::min(crust[i]*q,.82),s*(1-bare)); }
        if (f.gravel>0) { const double grey=.125*(1+.35*mott)*(1+.25*wave(x,y,24,v.seed+134)*seen(24,step)); const auto light=[](double r, double g, double b) { return std::max(.3*r+.6*g+.1*b,.02); }; const double all=light(l.rock.r,l.rock.g,l.rock.b), here=light(col[0],col[1],col[2]), near=.6*(1-std::clamp(std::max(v.herbs,v.trees),0.,1.)), own3[3]={mix(l.rock.r/all,col[0]/here,near),mix(l.rock.g/all,col[1]/here,near),mix(l.rock.b/all,col[2]/here,near)}; for (int i=0;i<3;++i) col[i]=mix(col[i],mix(grey,here*.8,near*.75)*mix(1.,own3[i],.8),f.gravel*own);
            if (f.river.sand>0) for (int i=0;i<3;++i) { static constexpr double pale[3]={.36,.29,.19}; col[i]=mix(col[i],pale[i]*(1+.16*mott),f.gravel*own*f.river.sand); } }
        const double foam=f.foam; for (int i=0;i<3;++i) col[i]=mix(col[i],.80,foam);
        const auto byte=[](double q) { return std::uint8_t(std::clamp(q,0.,1.)*255+.5); };
        for (int i=0;i<3;++i) c.color[i]=byte(std::sqrt(std::clamp(col[i],.002,1.)));
        const double white=std::max(snow,f.gravel>0 ? 0. : foam), open=1-white, sands=mix(c.sand/255.,f.sand>0 ? f.sand : f.salt>0 ? 0 : c.sand/255.,own)*(1-bare); c.snow=byte(white); const double stone=std::max({bare,c.rock/255.*(1-own)*(1-f.sand),.7*f.gravel*own*(1-f.river.sand)}), rest=std::min(std::max(sands,.85*f.gravel*own*f.river.sand),1-stone); c.rock=byte(open*stone); c.sand=byte(open*rest); c.grass=byte(grass*(1-rest)); c.trees=byte(trees);
        c.soil=byte(l.pressurePa<2000 ? 0 : open*(1-stone-rest)); if (f.sand+f.salt>0) c.clear=byte(std::max(f.sand,std::min(1.,f.salt*2.2)*.93)*own); if (c.lava && bare>.5) c.lava=0;
        if (f.lava>.3 && (l.sea || l.flows) && white<.5) c.lava=byte(f.lava*own);
        // Away from its forms the place leaves the ground as it was.
        if (const double much=std::max({ramp(0,.16,own),ramp(0,.2,bare),ramp(0,.15,std::fabs(white-before.snow/255.)),ramp(0,.1,foam)});much<1) {
            const auto part=[&](std::uint8_t a, std::uint8_t b) { return std::uint8_t(mix(a,b,much)+.5); };
            for (int i=0;i<3;++i) c.color[i]=part(before.color[i],c.color[i]);
            c.snow=part(before.snow,c.snow); c.rock=part(before.rock,c.rock); c.sand=part(before.sand,c.sand); c.grass=part(before.grass,c.grass); c.trees=part(before.trees,c.trees); c.soil=part(before.soil,c.soil); c.clear=part(before.clear,c.clear);
        }
        // Wet ground is dark: a band as wide as the water climbs between the grains, and all of the bed.
        if (f.brink>-1e8) { const double wet=std::max(under ? 1. : 0.,ramp(.14,.02,f.bed-f.brink+.05*fine(x,y,1.3,v.seed+182,step)+.03*fine(x,y,.4,v.seed+183,step))); for (auto& e:c.color) e=std::uint8_t(e*(1-.27*wet)+.5); }
        if (f.melt>0) c.clear=std::max(c.clear,byte(f.melt));
        if (under) { c.lake=255; c.sand=c.rock=c.snow=c.grass=c.trees=c.ice=c.lava=0; c.soil=0; c.wet=255; }
    }
};

/// The places of a planet, for whoever lists them; null where it has none.
inline const Vistas* vistasOf(const Surface* s) { for (;s;s=s->under()) if (const auto* o=dynamic_cast<const Vistas*>(s)) return o; return nullptr; }

} // namespace genesis::planet
