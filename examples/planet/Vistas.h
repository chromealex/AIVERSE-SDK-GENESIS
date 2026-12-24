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
// [lat, lon, turn, seed] among its numbers (Look::kept).
// Dunes and floors of salt come only where they are asked for: the places of all the other planets stay where they were.
// Never on a body with a measured relief. Everything is worked out in doubles from the direction alone, so tiles meet; `step` only
// decides what a mesh can carry. No renderer here.
#include "Ground.h"
#include "Rivers.h"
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
    struct Pool { double x=0, y=0, a=0, b=0, level=0; };         // a lake: middle, half sizes, metres over the plain in its middle
    struct Eye { double x=0, y=0, up=2, tx=0, ty=0, tup=0; };    // where to stand and where to look, metres from the middle; up: over the ground there
    Kind kind=None;
    Vec at, ahead, aside;                                        // the middle; x runs ahead, y to its left
    std::uint32_t seed=0;
    double reach=0;                                              // nothing changes beyond, metres
    double base=0, bx=0, by=0;                                   // the plain that stands for the land here: height over the radius and its slopes
    double tall=0, wide=0, warmC=10;
    double trees=0, herbs=0;                                     // of the land round it, 0..1
    bool wet=false, frozen=false;                                // water can stand here; as ice
    std::vector<Butte> buttes;
    struct Tower { float x, y, tall, wide, co, si; };             // no height: none in its square
    struct Grid { double cell=0; int side=0; std::vector<Tower> at; };       // squares of `cell` metres round the middle
    std::array<Grid,2> towers;                                   // great ones and small ones
    Pool pool;
    Eye eye;
    double plain(double x, double y) const { return base+bx*x+by*y; }
};

class Vistas final : public Surface, private Waves {
public:
    static constexpr double kCell=85000;                         // metres, the least side of a square with one place
    Vistas(std::unique_ptr<Surface> land, const Ground& ground) : land_(std::move(land)), ground_(ground), R_(land_->radius()), level_(std::max(0,int(std::floor(std::log2(R_*kPi/2/kCell))))) {
        const Look& l=ground.planet(); const double g=std::max(l.gravityG,.05);
        high_=std::clamp(std::pow(g,-.5),.6,1.7);                // strong gravity holds lower walls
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
        const Vista* v=near(d); double x, y;
        if (!v || !local(*v,d,x,y)) return deep;
        Form f; f.h=land_->height(d,step); shape(*v,x,y,step,f);
        return f.own>0 ? std::max(deep,f.water) : deep;          // no tree in a lake or a river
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
        const double step=tile.side(R_)/n; const int w=n+3;
        std::vector<const Vista*> all; around(tile,step,all);
        if (all.empty()) return;
        std::vector<Form> forms; if (cover) forms.resize(std::size_t(w*w));
        bool any=false;
        for (int j=0;j<w;++j) for (int i=0;i<w;++i) {
            const Vec d=tile.at(double(i-1)/n,double(j-1)/n); double& h=height[j*w+i]; double x=0, y=0;
            for (const Vista* v:all) if (local(*v,d,x,y)) {
                Form f; f.h=h; shape(*v,x,y,step,f);
                if (f.own<=0) break;
                f.x=float(x); f.y=float(y); f.of=v; any=true; f.lift=f.h-h; h=level(f,step);
                if (cover) forms[std::size_t(j*w+i)]=f;
                break;
            }
        }
        if (any && cover) for (int j=0;j<w;++j) for (int i=0;i<w;++i) if (const Form& f=forms[std::size_t(j*w+i)]; f.of) {
            const int a=std::clamp(i,1,w-2), b=std::clamp(j,1,w-2); const double* q=height+b*w+a;
            const double sx=(q[1]-q[-1])/(2*step), sy=(q[w]-q[-w])/(2*step); Cover& c=cover[j*w+i];
            paint(f,std::hypot(sx,sy),(q[1]+q[-1]+q[w]+q[-w]-4*q[0])/step,step,height[j*w+i],c);
            if (f.brink<-1e8 || f.of->frozen || f.own<.9) continue;
            // The line of the water runs between the points of the mesh, by how deep it is on one side and how high the land on the other.
            const Form* at=&forms[std::size_t(b*w+a)]; const double deep=f.brink-f.bed; double most=0;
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
    /// How a camera over the ground is told to stand there: the point in the middle of the picture, metres to it, degrees from straight down and from north.
    struct Pose { double lat=0, lon=0, distance=0, tilt=0, heading=0; };
    /// The place on the planet that has the star overhead when it stands in the gap of a Gate, half behind the last of the mountains. It goes down
    /// due west or comes up due east there, as at the equinox of any planet that turns; false for other kinds and where the star never moves.
    bool dusk(const Vista& v, double& lat, double& lon) const {
        if (v.kind!=Vista::Gate || ground_.planet().locked) return false;
        const auto e=seat(v); const Vec stand=at(v,e.x,e.y), eye=stand*(R_+std::max(height(stand,4),std::max(sea(),-1e5))+e.up); double high=-1;
        for (double x=e.x+400;x<32000;x+=80) { const Vec d=at(v,x,e.y); high=std::max(high,dot(normalize(d*(R_+std::max(height(d,60),std::max(sea(),-1e5)))-eye),stand)); }
        const double up=std::asin(high)+.002; const Vec level=normalize(v.ahead-stand*dot(v.ahead,stand)), star=level*std::cos(up)+stand*std::sin(up); lat=latitude(star); lon=longitude(star); return true;
    }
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
            ++seen; if (v) {
                auto& to=by[v->kind]; if (std::find(to.begin(),to.end(),v)==to.end()) to.push_back(v); }
        }
        std::vector<const Vista*> out;
        for (std::size_t round=0;round<8 && int(out.size())<count;++round) for (int k=1;k<Vista::kKinds && int(out.size())<count;++k) if (by[std::size_t(k)].size()>round) out.push_back(by[std::size_t(k)][round]);
        return out;
    }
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
    struct Form {
        double h=0, lift=0, own=0;                               // height; metres over the land that was; how much of the place is here, 0..1
        double water=-std::numeric_limits<double>::infinity();   // the level of a lake or a river over this point
        double bare=0, strata=0, tone=0;                         // naked rock whatever the slope; how much its beds show; brightness
        double wood=-1, meadow=-1;                               // plants asked for, below 0: as the land has them
        double bloom=0, foam=0, gravel=0;                        // flowers; falling water; pebbles that a river has laid down
        double sand=0, salt=0;                                   // blown sand and a crust of salt over all else, 0..1
        double brink=-1e9, bed=0;                                // near water: its level there and the ground under it
        Rivers::Bed river;                                       // what a river has made here; inside 0: nothing
        float x=0, y=0; const Vista* of=nullptr;
    };
    std::unique_ptr<Surface> land_;
    const Ground& ground_;
    double R_, high_=1;
    int level_;
    std::uint32_t seed_=0;
    mutable std::map<std::uint64_t,Vista> known_;                // of this worker; worked out again when it has gone

    // ----- numbers -------------------------------------------------------------------------------------------------
    struct Dice { std::uint32_t s; double next() { s+=0x6D2B79F5u; std::uint32_t t=(s^(s>>15))*(s|1u); t^=t+(t^(t>>7))*(t|61u); return double(t^(t>>14))/4294967296.; } double in(double a, double b) { return a+(b-a)*next(); } };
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
        const auto i=known_.find(key); const Vista* v=i!=known_.end() ? &i->second : &known_.emplace(key,found(face,x,y)).first->second;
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
    double lifted(Vec d, double step, double h) const {
        if (step>1500) return h;
        const Vista* v=near(d); double x, y;
        if (!v || !local(*v,d,x,y)) return h;
        Form f; f.h=h; shape(*v,x,y,step,f);
        return f.own>0 ? level(f,step) : h;
    }
    static double level(const Form& f, double) { return std::floor(std::max(f.h,f.water)*1048576+.5)/1048576; }

    /// What the square holds: a few places are looked at, and each land gets the form that belongs to it.
    Vista found(int face, int cx, int cy) const {
        Vista none; Dice dice{hash(face*4096+level_,cx,seed_)^hash(cy,face,seed_+31)};
        const Look& l=ground_.planet(); const Vec keptAt=direction(l.kept.lat,l.kept.lon); bool kept=!l.kept.kind.empty();
        if (kept) { double p, q; const int m=1<<level_; kept=faceOf(keptAt,p,q)==face && std::clamp(int((p+1)/2*m),0,m-1)==cx && std::clamp(int((q+1)/2*m),0,m-1)==cy; }
        if (!kept && dice.next()>.82) return none;
        Vista best; double most=.12;
        const Tile square{face,level_,cx,cy};
        for (int k=0;k<(kept ? 1 : 6);++k) {
            const double px=dice.in(.30,.70), py=dice.in(.30,.70);      // one after the other: compilers take the arguments of one call in different orders
            const Vec d=kept ? keptAt : square.at(px,py); const double turn=kept ? l.kept.turn : dice.next()*2*kPi; const std::uint32_t own=kept ? l.kept.seed : dice.s;
            const Vec east=normalize(std::fabs(d.y)>.9999 ? Vec{0,0,1} : cross({0,1,0},d)), north=cross(d,east);
            // The plain that fits the land best, and how far the land departs from it.
            std::array<Vec,8> ring, wide; const double far=7000;
            for (int i=0;i<8;++i) { const double c=std::cos(i*kPi/4), s=std::sin(i*kPi/4); ring[std::size_t(i)]=normalize(d+(east*c+north*s)*(far/R_)); wide[std::size_t(i)]=normalize(d+(east*std::cos(i*kPi/4+.4)+north*std::sin(i*kPi/4+.4))*(far*.45/R_)); }
            std::array<double,8> a, b; ground_.heights(ring,2000,a); if (l.sea && *std::max_element(a.begin(),a.end())<-260) { dice.next(); continue; }
            if (std::array<double,8> sand{}; ground_.drowned(ring.data(),8,sand.data()) && *std::max_element(sand.begin(),sand.end())>.05) { dice.next(); continue; }      // giant dunes would bury it
            ground_.heights(wide,2000,b);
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
            // Where a star stands low for ever, or, on a planet that turns, wherever it goes down.
            w[Vista::Braids]=l.sea ? 2.0*land*flat*ramp(.35,.6,s.trees)*ramp(23,15,temp)*ramp(-2,3,temp) : 0;
            const Vec dusk=l.locked ? normalize(Vec{1,0,0}-d*d.x) : east*(own&1 ? 1. : -1.);       // to the star; land that falls away there leaves it no mountains to go down behind
            w[Vista::Gate]=ramp(-.030,-.008,gx*dot(dusk,east)+gy*dot(dusk,north))*(l.sea ? 1.1*ramp(12,60,above) : 1.0*air)*ramp(500,100,off)*(!l.locked ? 1 : d.x>.030 && d.x<.066 ? 5 : 0);
            if (kept) for (int q=1;q<Vista::kKinds;++q) w[q]=l.kept.kind==Vista::kNames[q] ? 9 : 0;
            // Sand and salt stand only where they are asked for; there, rivers of stones and gaps between mountains wait to be asked too. A kind left out
            // takes no throw of the dice, so the places of planets made before it stay where they were.
            const auto asked=[&](int q) { return l.vistas.find(Vista::kNames[q])!=std::string::npos; }; const bool sandy=asked(Vista::Dunes) || asked(Vista::Playa);
            for (int q=1;q<Vista::kKinds;++q) if (q>=Vista::Dunes && !asked(q) && (q<=Vista::Playa || sandy)) continue; else if (const double v=w[q]*(.35+dice.next())*(asked(q) ? 4 : 1); v>most) {
                most=v; best=Vista{}; best.kind=Vista::Kind(q); best.at=d; best.ahead=east*std::cos(turn)+north*std::sin(turn);
                if (q==Vista::Gate) best.ahead=dusk;
                best.aside=cross(d,best.ahead)*(own&64 ? -1. : 1.); best.seed=own;
                // The slope of the land in the axes of the place, laid flatter: a composition stands on level ground.
                const double c=dot(best.ahead,east), z=dot(best.ahead,north), ax=gx*c+gy*z, ay=(gy*c-gx*z)*(own&64 ? -1. : 1.); best.base=mean; best.bx=ax*.6; best.by=ay*.6; best.warmC=temp; best.trees=s.trees; best.herbs=s.herbs; best.wet=l.sea; best.frozen=temp<-4;
            }
        }
        if (best.kind) compose(best);
        return best;
    }

    /// Sizes, companions, water and the point of view.
    void compose(Vista& v) const {
        Dice r{v.seed*2654435761u+17u}; const double g=high_;
        // Numbers in braces are drawn from left to right with every compiler, arguments of a call are not.
        const auto pool=[&](std::array<double,5> q) { if (v.wet) v.pool={q[0],q[1],q[2],q[3],v.bx*q[0]+v.by*q[1]-q[4]}; };
        switch (v.kind) {
        case Vista::Towers: v.reach=11000; v.tall=r.in(300,430)*g; v.wide=r.in(330,440); v.eye={-2300,r.in(-300,300),r.in(90,150),1400,200,v.tall*.42}; stand(v); break;
        case Vista::Bay:    v.reach=12000; v.tall=r.in(200,300)*g; v.wide=r.in(380,520); v.bx=v.by=0; v.eye={-2100,r.in(-300,300),r.in(30,75),1500,300,v.tall*.30}; stand(v); break;
        case Vista::Buttes: {
            v.reach=12000; v.tall=r.in(280,390)*g; const double turn=r.in(-.4,.4);
            const auto add=[&](std::array<double,6> q) { v.buttes.push_back({q[0],q[1],q[2],q[3],std::cos(q[4]),std::sin(q[4]),v.tall*q[5]}); };
            // Three great ones at unequal distances, the middle of the picture left open; needles beside them; tables on the horizon.
            const double w=r.in(.8,1.25); add({600*w,-1250,r.in(230,330),r.in(130,190),turn+.3,1}); add({700,-740,34,26,0,.86}); add({2300*w,900,r.in(260,380),r.in(170,240),turn-.5,.96}); add({2150*w,1420+r.in(-90,90),40,30,1,.80});
            add({5200*w,r.in(-600,100),r.in(240,330),r.in(200,260),turn+1.2,1.05}); add({6600,3300,r.in(700,1200),r.in(400,700),turn,.9}); add({7600,-3600,r.in(900,1500),r.in(500,800),turn-.3,1.0});
            for (int k=0;k<3;++k) add({3600+k*170+r.in(-30,30),2050.+k*60,r.in(16,30),r.in(14,24),r.in(0,3),r.in(.45,.75)});
            add({-1300,3900,r.in(400,700),r.in(260,400),turn+.8,.75});
            v.eye={-1500,r.in(-200,200),r.in(12,40),2200,-60,v.tall*.40}; break; }
        case Vista::Canyon: v.reach=14000; v.tall=std::min(r.in(800,1300)*g,sunk(v,.88)); v.wide=r.in(1.9,2.4)*v.tall; v.eye={-2600,v.wide*1.12,r.in(20,60),1800,-v.wide*.1,-v.tall*.55}; if (ground_.planet().pressurePa<2000) v.eye={-3200,v.wide*.75,r.in(300,420),2600,-v.wide*.1,-v.tall*.5}; break;
        case Vista::Loops:  v.reach=9000; v.tall=std::min(r.in(260,360)*g,sunk(v,.85)); v.wide=r.in(200,270); v.eye={-900,0,60,500,0,-v.tall}; break;
        case Vista::Cone:   v.reach=19000; v.wide=r.in(9500,12000); v.tall=std::clamp(v.wide*r.in(.29,.35)*std::min(g,1.2),1700.,3700.); pool({-std::max(v.wide*.86,v.tall*3.3-r.in(0,500)),r.in(-500,500),r.in(900,1300),r.in(1700,2400),12}); v.eye={0,v.pool.y+r.in(-300,300),r.in(5,14),0,0,v.tall*.36}; ashore(v); break;
        case Vista::Caldera: v.reach=11000; v.wide=r.in(1900,2700); v.tall=r.in(720,980)*g; if (v.wet) v.pool={0,0,v.wide,v.wide,v.tall*.30}; v.eye={-v.wide,0,r.in(14,40),v.wide*.15,v.wide*.40,v.tall*.40}; for (double x=v.wide*.6;x<v.wide*1.4;x+=12) if (brim(v,-x,0)>18) { v.eye.x=-x; break; } break;
        case Vista::Valley: v.reach=15000; v.tall=r.in(850,1150)*g; v.wide=r.in(640,860); pool({-2500,-60,r.in(420,620),r.in(130,190),5}); v.eye={-5200,r.in(-100,100),r.in(90,190),4500,0,v.tall*.42}; break;
        case Vista::Horn:   v.reach=14000; v.tall=r.in(1700,2300)*std::min(g,1.25); v.wide=v.tall*r.in(1.15,1.35); pool({-v.tall*r.in(3.0,3.3),r.in(-200,200),r.in(260,380),r.in(420,620),6}); v.eye={-v.tall*3.4,v.pool.y+r.in(-120,120),r.in(4,10),0,0,v.tall*.42}; ashore(v); break;
        case Vista::Hoodoos: v.reach=8000; v.tall=r.in(210,300)*g; v.wide=r.in(1100,1500); v.eye={v.wide*.5,-420,r.in(10,24),-v.wide*.9,500,v.tall*.42}; for (double x=-v.wide*.2;x<v.wide*1.6;x+=8) if (lip(v,x,v.eye.y)>5) { v.eye.x=x; break; } break;
        case Vista::Stripes: v.reach=9000; v.tall=r.in(140,210)*g; v.wide=r.in(620,850); v.eye={-1900,r.in(-200,200),r.in(130,190),900,0,v.tall*.3}; break;
        case Vista::Dunes:  v.reach=15000; v.wide=r.in(760,980)*g; v.tall=v.wide*r.in(.13,.16); {
            // On the crest of a great one, whence it winds away before the eye and the next stand behind it.
            const double y=r.in(-300,300); double top=-1; v.eye={-3000,y,r.in(9,16),1500,y,v.tall*.45};
            for (double x=-4600;x<-1800;x+=12) if (const auto d=dune(v,x,y,20);d.up>top) { top=d.up; v.eye.x=x; }
            // The way the crest goes, a kilometre on.
            const double e=v.eye.x; double best=-1; for (int k=-14;k<=14;++k) { const double t=k*.07, x=e+900*std::cos(t), w=y+900*std::sin(t); double low=1e9; for (int j=1;j<=6;++j) low=std::min(low,dune(v,e+(x-e)*j/6,y+(w-y)*j/6,20).up); if (low>best) { best=low; v.eye.tx=x; v.eye.ty=w; } }
            v.eye.tup=top*.9; break; }
        case Vista::Playa: {
            // Water that comes once in many years and dries again leaves a floor as level as a sea: tables stand round it, far off.
            v.reach=15000; v.bx=v.by=0; v.wide=r.in(6200,7600); v.tall=r.in(260,340)*g;
            const auto add=[&](double x, double y, double a, double b, double t, double tall) { v.buttes.push_back({x,y,a,b,std::cos(t),std::sin(t),v.tall*tall}); };
            add(8900,-2100,r.in(900,1300),r.in(420,560),r.in(1.2,1.9),1); add(9700,1700,r.in(420,560),r.in(300,380),.4,.82); add(8600,3900,60,44,0,.6); add(7300,-6200,r.in(700,1000),r.in(400,600),.9,.9);
            v.eye={-4200,r.in(-200,200),r.in(4,9),5000,-300,v.tall*.12}; break; }
        case Vista::Braids: v.reach=12000; v.tall=r.in(750,1000)*g; v.wide=r.in(150,200); v.eye={-3500,-r.in(480,680),r.in(560,680),-900,-60,0}; break;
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
    }
    /// Where the towers stand: in families with gaps, never in the water's way, the tallest a little back from it, where the eye is led.
    static void stand(Vista& v) {
        const bool bay=v.kind==Vista::Bay; const double clear=bay ? 420 : 260;
        for (int scale=0;scale<2;++scale) {
            auto& g=v.towers[std::size_t(scale)]; g.cell=v.wide*(scale ? .52 : 1); g.side=2*(int((scale ? 8000 : v.reach)/g.cell)+1); g.at.resize(std::size_t(g.side*g.side),Vista::Tower{});
            for (int j=0;j<g.side;++j) for (int i=0;i<g.side;++i) {
                const std::uint32_t h=hash(i-g.side/2,j-g.side/2,v.seed+71u+unsigned(scale)*9u); const auto part=[&](int k) { return ((h>>(k*6))&63)/63.; };
                const double px=(i-g.side/2+.5+(part(0)-.5)*.62)*g.cell, py=(j-g.side/2+.5+(part(1)-.5)*.62)*g.cell, away=std::hypot(px,py); if (away>v.reach) continue;
                const double hero=std::exp(-(std::pow((px-1500)/900,2)+std::pow((py-300)/700,2)));
                if (part(2)>(scale ? .42 : .30)+.75*(.5+.5*wave(px,py,2300,v.seed+5))*ramp(9500,5000,away)+hero) continue;
                const double from=std::fabs(river(px,py,bay ? 5200 : 4300,.55,v.seed)); if (from<clear+g.cell*.30) continue;
                const double tall=v.tall*(scale ? .20+.40*part(3) : .40+.50*part(3)+.55*hero)*(bay ? 1 : .55+.45*ramp(clear,clear+1300,from))*(.8+.4*part(4)), wide=g.cell*(scale ? .17+.09*part(4) : .145+.115*part(4)*part(4)+.03*part(1)), turn=part(0)*6.28;
                g.at[std::size_t(j*g.side+i)]={float(px),float(py),float(tall),float(wide),float(std::cos(turn)),float(std::sin(turn))};
            }
        }
    }
    /// The eye on the near bank of the lake, just clear of the water.
    void ashore(Vista& v) const {
        if (!(v.pool.a>0)) { v.eye.x=v.kind==Vista::Cone ? -std::max(v.wide*.95,v.tall*3.7) : -v.tall*3.6; return; }
        for (double x=v.pool.x-v.pool.a*.4;x>v.pool.x-v.pool.a*2.2;x-=6) if (shoreAt(v,x,v.eye.y,1)>7) { v.eye.x=x; return; }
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
    static double shoreAt(const Vista& v, double x, double y, double step) {
        const auto& p=v.pool; const double size=std::min(p.a,p.b);
        return (std::hypot((x-p.x)/p.a,(y-p.y)/p.b)-1)*size+size*(.30*wave(x,y,size*1.1,v.seed+61)+.11*wave(x,y,size*.37,v.seed+62))+rough(x,y,size*.12,5,.5,v.seed+63,step)*size*.02;
    }
    /// Metres outwards from the rim of a caldera.
    static double brim(const Vista& v, double x, double y) {
        const double r=std::hypot(x,y)+1e-3, a=x/r, b=y/r; return r-v.wide*(1+.10*wave(a*1.5,b*1.5+9,1,v.seed+61)+.03*wave(a*6,b*6,1,v.seed+62));
    }
    /// Metres back from the edge of the tableland over an amphitheatre of pinnacles, plus on top.
    static double lip(const Vista& v, double x, double y) { return std::hypot(x+v.wide*1.6,y*.72)-v.wide*2.1+330*wave(x,y,1500,v.seed+91)+110*wave(x,y,480,v.seed+92); }
    /// Rock broken along its joints: sharp ribs between hollows, about -.5...5.
    static double crag(double x, double y, double l, int sizes, std::uint32_t s, double step) {
        double o=0, a=1; for (int k=0;k<sizes;++k,l*=.46,a*=.52) { const double w=seen(l,step); if (w<=0) break; o+=a*w*(.33-std::fabs(wave(x,y,l,s+unsigned(k)*17u))); } return o;
    }
    /// A lake in the land: its bed, its banks, its water. `h` is the land without it.
    void lake(const Vista& v, double x, double y, double step, Form& f) const {
        const auto& p=v.pool; if (!(p.a>0)) return;
        const double size=std::min(p.a,p.b); if (std::hypot((x-p.x)/p.a,(y-p.y)/p.b)>3.2) return;
        const double shore=shoreAt(v,x,y,step), top=v.base+p.level;
        const double bank=top+(shore<0 ? std::max(shore*.10,-size*.12) : shore*.035+.4*ramp(0,6,shore));
        f.h=mix(bank,f.h,ramp(0,size*1.1,shore));
        if (shore<step*.5 && f.h<top+step*.05) { f.water=top; f.river={}; }
        if (shore<step*4+3) f.brink=top;
        if (shore>0) { f.meadow=std::max(f.meadow,ramp(size*.9,size*.1,shore)*.9); f.wood=std::min(f.wood<0 ? 1. : f.wood,ramp(size*.03,size*.35,shore)); }
    }
    /// A river that the land leads, its bed `half` metres to each side of the line (Rivers.h).
    static void stream(const Vista& v, const Rivers::Guide& g, double half, double level, double x, double y, double step, Form& f, double calm=0) {
        const auto o=Rivers::stream(g,x,y,half,ramp(.88,.999,f.own),v.seed,step,calm); if (o.height>1e8) return;
        // No land beside it lies under its level, and none falls away in a step.
        const double e=std::max(std::fabs(g.way)-half,0.); f.h+=std::max(level+1.3+std::min(e*.02,1.5)-f.h,0.)*ramp(half*5,half,e);
        flow(o,level,step,f);
    }
    /// The ground that a river has made, laid into the land.
    static void flow(const Rivers::Bed& o, double level, double step, Form& f) {
        if (o.inside<=0) return;
        const double h=level+o.height; f.h=mix(f.h,h,o.inside); f.river=o; f.gravel=std::max(f.gravel,o.gravel*.95);
        if (f.wood>0) f.wood*=1-ramp(.02,.5,std::max(o.washed,o.inside*ramp(1.6,.8,o.height))); f.meadow=std::max(f.meadow,0.)*(1-o.washed);
        if (f.h<level) f.water=level;
        if (f.h<level+step*2+3) f.brink=level;
    }
    /// What one sees where the water stands: the bed as deep as the light goes, the way it runs, where it breaks.
    static void wade(const Form& f, Vec d, double deep, double step, Cover& c) {
        const Vista& v=*f.of; const auto& r=f.river; c.shoal=std::uint8_t(std::clamp(254*std::exp(-std::max(deep,0.)/1.1),0.,254.)+1); if (r.run<=.02) return;
        const Vec to=v.ahead*r.rx+v.aside*r.ry, east=normalize(std::fabs(d.y)>.9999 ? Vec{0,0,1} : cross({0,1,0},d)), north=cross(d,east); const double k=127*std::clamp(r.run,.05,1.);
        c.flow[0]=std::uint8_t(std::lround(128+k*dot(to,east))); c.flow[1]=std::uint8_t(std::lround(128+k*dot(to,north)));
        double froth=.45*r.riffle; if (step<.7) froth=std::max(froth,Rivers::wake(double(f.x),double(f.y),r.rx,r.ry,deep,v.seed)*r.run*1.2);
        c.froth=std::uint8_t(std::clamp(froth,0.,1.)*255);
    }
    /// Beds of rock seen on a wall: a way from top to foot with cliffs and ledges between them. t: 0 at the foot, 1 on top.
    static double ledges(double t, int beds, std::uint32_t s) {
        if (t<=0 || t>=1) return t<=0 ? 0 : 1;
        const double at=t*beds; const int k=int(at); const double u=at-k, hard=.55+.4*((hash(k,3,s)&255)/255.), wall=.80-.35*hard;      // the share of the way before the cliff
        const double y=u<wall ? u/wall*(1-hard) : 1-hard+hard*(u-wall)/(1-wall); return (k+y)/beds;
    }

    void shape(const Vista& v, double x, double y, double step, Form& f) const {
        const double r=std::hypot(x,y), rim=r/v.reach+.05*wave(x,y,v.reach*.3,v.seed+1); f.own=ramp(.98,.74,rim);
        if (f.own<=0) return;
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
        frame(v,x,y,f); f.h=mix(land,f.h,f.own); f.bed=f.h; if (f.own<.9) f.water=-std::numeric_limits<double>::infinity();
        if (v.kind==Vista::Bay && f.h<0) f.wood=f.meadow=-1;
    }
    /// The bare shape of a place over the land it stands on, f.h.
    void form(const Vista& v, double x, double y, double step, Form& f) const {
        const double land=f.h, plain=v.plain(x,y); f.h=plain+(land-plain)*(v.kind==Vista::Buttes || v.kind==Vista::Stripes || v.kind==Vista::Hoodoos || v.kind==Vista::Dunes ? .3 : .06);      // water asks for level ground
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

    // Limestone that rain has dissolved, all but the hardest: towers on a plain, a river winding between them; or in the sea.
    void towers(const Vista& v, double x, double y, double step, Form& f) const {
        const bool bay=v.kind==Vista::Bay; const double floor=bay ? -v.tall*.13-9-8*wave(x,y,2600,v.seed+3) : f.h;
        Rivers::Guide g0; const double way=bay ? 1e4 : river(x,y,4300,.55,v.seed,&g0), open=std::fabs(way), clear=260;
        double top=0, side=1e9;
        for (const auto& g:v.towers) if (seen(g.cell,step)>0) {
            const int cx=int(std::floor(x/g.cell))+g.side/2, cy=int(std::floor(y/g.cell))+g.side/2;
            for (int j=std::max(cy-1,0);j<=std::min(cy+1,g.side-1);++j) for (int i=std::max(cx-1,0);i<=std::min(cx+1,g.side-1);++i) {
                const auto& o=g.at[std::size_t(j*g.side+i)]; const double dx=x-double(o.x), dy=y-double(o.y), wide=double(o.wide), near=dx*dx+dy*dy; if (!(o.tall>0) || near>wide*wide*16) continue;
                const double stretch=double(o.wide)>0 ? .75+.5*std::fabs(double(o.co)) : 1, a=(dx*double(o.co)+dy*double(o.si))*stretch, b=(dy*double(o.co)-dx*double(o.si))/stretch, plain=std::hypot(a,b); if (plain>wide*3.2) continue;
                const double d=plain*(1+.22*wave(x,y,wide*1.5,v.seed+81)); if (d>wide*2.6) continue;
                // A rounded head, walls that lean by a few degrees, a foot of rubble and trees.
                const double t=d/wide, head=t<.70 ? 1-.22*(t/.70)*(t/.70) : t<1.12 ? mix(.78,.17,std::pow((t-.70)/.42,.85)) : .17*std::pow(std::max(0.,1-(t-1.12)/1.4),1.7);
                if (head*double(o.tall)>top) { top=head*double(o.tall); side=t; }
            }
        }
        if (top>0) {
            const double wall=ramp(.62,.80,side)*ramp(1.25,1.05,side), old=top;
            top+=wall*(26*crag(x,y,60,4,v.seed+91,step)); top=std::max(top,old*.5);
            f.strata=.25*wall; f.bare=wall*.35; f.wood=mix(.95,.25,wall); f.meadow=.6;
        } else { const double grove=.5+.5*wave(x,y,520,v.seed+15)+.3*wave(x,y,170,v.seed+16); f.wood=ramp(.62,.9,grove)*.8*ramp(clear*.5,clear*1.6,open); f.meadow=1;
            if (!bay && v.wet) f.wood=std::max(f.wood,.92*ramp(50,86,open+16*wave(x,y,60,v.seed+26))*ramp(300,120,open+60*wave(x,y,210,v.seed+27))*ramp(.38,.62,.5+.6*wave(x,y,190,v.seed+28)+.25*wave(x,y,52,v.seed+29)));        // thickets that drink from the river
            f.bloom=ramp(.2,.6,wave(x,y,420,v.seed+18)); }
        f.h=(bay ? floor : f.h)+top*seen(v.wide,step);
        if (!bay && v.wet) stream(v,g0,70,v.plain(x,y)-6,x,y,step,f,1);
    }

    // What is left of a table of sandstone: a cap of hard rock, a wall, a skirt of rubble at the angle it rests.
    void buttes(const Vista& v, double x, double y, double step, Form& f) const {
        double top=0, wall=0, skirt=0;
        for (const auto& b:v.buttes) {
            const double dx=x-b.x, dy=y-b.y, least=std::min(b.a,b.b), out=least+b.tall*1.1; if (std::fabs(dx)>b.a+b.b+b.tall || std::fabs(dy)>b.a+b.b+b.tall || step>least*2) continue;
            const double u=std::fabs(dx*b.co+dy*b.si)/b.a, w=std::fabs(dy*b.co-dx*b.si)/b.b, q=std::pow(u*u*u+w*w*w,1/3.);
            double s=(q-1)*least/std::max(q>0 ? std::sqrt((u/b.a*b.b)*(u/b.a*b.b)+w*w)/std::max(q,1e-6) : 1,.35); if (s>out) continue;      // metres from the wall, about
            s+=least*(.20*wave(x,y,least*1.3,v.seed+21)+.08*wave(x,y,least*.45,v.seed+22))+std::min(least*.10,11.)*crag(x,y,60,3,v.seed+23,step);
            const double foot=b.tall*.42, big=ramp(45,130,least); double cap=b.tall;
            if (big>0) {
                // One plateau was cut into all of these, so they stand about as high; but its beds lean, frost and floods have eaten each in its own way.
                // Gullies run back into the walls, pieces of the edge have come down to a lower bed, and of some only a stump of the last bed is left.
                const std::uint32_t q=hash(int(std::lround(b.x)),int(std::lround(b.y)),v.seed+34); const auto part=[&](int n) { return ((q>>(n*6))&63)/63.; };
                const double way=6.28*part(0), bent=(dx*std::cos(way)+dy*std::sin(way))/std::max(b.a,b.b);
                if (s<least*.5) s+=big*seen(least*.3,step)*least*(.34*ramp(.17,0,std::fabs(wave(x,y,least*1.15,v.seed+35)))+.16*ramp(.15,0,std::fabs(wave(x,y,least*.52,v.seed+36))));
                double lower=.060*bent*(.6+part(1))+.055*wave(x,y,least*.75,v.seed+37)+.045*crag(x,y,least*.45,4,v.seed+38,step);
                const double fallen=least*std::max(0.,.10+.34*wave(x,y,least*.9,v.seed+39)); lower-=(.11+.08*part(2))*ramp(-fallen-least*.05,-fallen,s)*ramp(.02,.08,fallen/least);
                if (part(3)<.55) { const double left=least*(.42+.22*wave(x,y,least*.7,v.seed+40)); lower-=(.13+.12*part(4))*ramp(-left-least*.06,-left,s); }
                cap*=1+big*lower;
            }
            const double lean=std::max(b.tall*.075,step*1.3);
            const double up=s<-lean ? cap*(1-.02*ramp(-lean*4,-lean,s)) : s<0 ? foot+(cap*.98-foot)*ledges(-s/lean,3,v.seed+31) : foot*std::pow(std::max(0.,1-s/(foot*1.9)),1.35);
            if (up>top) { top=up; wall=ramp(lean*.6,-lean*.2,s)*ramp(-lean*2.2,-lean*.9,s); skirt=s>0 ? ramp(foot*1.9,0,s) : 0; }
        }
        // The plain itself: low swells, a dry river, sand in the hollows.
        const double wash=std::fabs(river(x,y-150,3600,.45,v.seed+24)+22*wave(x,y,170,v.seed+20)+9*wave(x,y,45,v.seed+19)), bed=ramp(70,8,wash)*(top>0 ? 0 : 1);
        f.h+=(9*wave(x,y,900,v.seed+25)+3.5*wave(x,y,260,v.seed+26))*seen(260,step)-4*ramp(70,14,wash)*(top>0 ? 0 : 1)+top+skirt*(crag(x,y,90,4,v.seed+27,step)*22);
        f.strata=std::max({wall,skirt*.85,.8*(1-bed)}); f.bare=std::max(wall,skirt*.45); f.tone=-.10*skirt+.35*bed;
        f.wood=(.05*ramp(.3,.7,wave(x,y,300,v.seed+28))+.30*ramp(110,60,wash)*ramp(24,50,wash)); f.meadow=(.18+.3*ramp(0,.6,wave(x,y,350,v.seed+29))+.35*ramp(160,60,wash))*(1-bed);
    }

    // A river that kept its bed while the land rose: walls in steps of hard and soft beds, side valleys; or loops cut straight down.
    void canyon(const Vista& v, double x, double y, double step, Form& f) const {
        const bool loops=v.kind==Vista::Loops, dead=ground_.planet().pressurePa<2000; const double l=loops ? 2300 : 9000, way=river(x,y,l,loops ? 1.35 : .5,v.seed), d=std::fabs(way);
        const double half=loops ? 45 : 60; double t=(d-half)/v.wide+.16*wave(x,y,v.wide*.8,v.seed+41)*ramp(0,.4,d/v.wide)+rough(x,y,v.wide*.28,5,.52,v.seed+42,step)*(loops ? .06 : .05);
        if (!loops && !dead) {                                   // side valleys, deep where they meet the river
            const double a=std::fabs(wave(x,y,3600,v.seed+43)+.35*wave(x,y,1300,v.seed+44)), b=std::fabs(wave(x,y,1500,v.seed+45));
            t=std::min(t,std::min(a*3.1+d/(v.wide*3.4)+.05,b*2.6+d/(v.wide*1.7)+.12));
        }
        // The edge itself: floods have bitten into it, and the land behind it is worn into low swells and steps, not planed.
        const double edge=dead ? 0 : ramp(.62,.95,t)*ramp(2.6,1.2,t); if (edge>0) t-=edge*(.24*ramp(.16,0,std::fabs(wave(x,y,1250,v.seed+50)))*seen(200,step)+.11*ramp(.16,0,std::fabs(wave(x,y,430,v.seed+51)))*seen(70,step));
        const double worn=dead ? 0 : ramp(.80,1.02,t)*(26*wave(x,y,2100,v.seed+52)+15*wave(x,y,640,v.seed+53)*seen(640,step)+15*crag(x,y,260,4,v.seed+54,step)-18*ramp(1.5,1.0,t)*std::max(0.,wave(x,y,900,v.seed+56)))
            // Farther back stumps of a bed that once lay over all of it.
            +(dead ? 0 : v.tall*ramp(1.35,1.9,t)*(.10*ramp(.10,.22,wave(x,y,2700,v.seed+57)+.10*crag(x,y,520,3,v.seed+58,step))+.06*ramp(.16,.26,wave(x,y,1500,v.seed+59))));
        t=std::clamp(t,0.,1.); const double drop=v.tall*(1-(dead ? std::pow(ramp(-.25,1,t),.8)+.022*crag(x,y,170,4,v.seed+49,step)*ramp(0,.15,t)*ramp(1,.7,t) : loops ? mix(std::pow(t,.8),ledges(t,3,v.seed+46),.6) : ledges(t,7,v.seed+46)));
        const double land=f.h; f.h=land-drop+worn;
        // On top the beds lie bare, in low steps.
        f.strata=dead ? 0 : 1; f.bare=dead ? 0 : loops ? .75 : mix(.55,.35,ramp(.9,1,t)); f.wood=t>=1 ? .10*ramp(.1,.6,wave(x,y,420,v.seed+47)) : t<.06 ? .5 : .04; f.meadow=t<.08 ? .8 : .22;
        if (t>=1) f.h+=(loops ? 7 : 4)*wave(x,y,240,v.seed+48)*seen(240,step);
        if (v.wet) { Rivers::Guide g; if (d<half*6) { river(x,y,l,loops ? 1.35 : .5,v.seed,&g); stream(v,g,half,v.plain(x,y)-v.tall-3,x,y,step,f); } }
    }

    // A volcano that stands alone: slopes that steepen to the top, ravines, a crater; a lake at its foot that gives it back.
    void cone(const Vista& v, double x, double y, double step, Form& f) const {
        const double r=std::hypot(x,y), a=x/(r+30), b=y/(r+30), bent=r*(1+.05*wave(a*1.6+3,b*1.6,1,v.seed+51)), t=bent/v.wide, k=3.1, mouth=v.wide*.028;
        const double full=(std::exp(-k*std::max(t,mouth/v.wide))-std::exp(-k))/(1-std::exp(-k)), up=t<1.25 ? std::max(full,0.): 0;
        double h=v.tall*up;
        const double flank=ramp(.02,.10,t)*ramp(1,.45,t), sway=.35*wave(x,y,v.wide*.2,v.seed+52);
        const double rib=.6*std::fabs(wave(a*4.2+sway,b*4.2-sway,1,v.seed+53))+.4*std::fabs(wave(a*10+sway*2,b*10+sway,1,v.seed+54));
        h+=v.tall*flank*(.050*(rib-.24)+.006*rough(x,y,420,5,.5,v.seed+55,step));
        if (bent<mouth*1.25) h-=v.tall*.045*ramp(mouth*1.05,mouth*.45,bent)+v.tall*.010*wave(a*2,b*2+5,1,v.seed+56);
        // Small cones of later fires on its skirt.
        for (int i=0;i<4;++i) { const std::uint32_t q=hash(i,7,v.seed+57); const double w=(q&1023)/1023.*6.28, at=v.wide*(.5+.4*((q>>10)&1023)/1023.), d=std::hypot(x-at*std::cos(w),y-at*std::sin(w)), s=260+240*((q>>20)&255)/255.; if (d<s) h+=s*.45*(ramp(1,.12,d/s)-.35*ramp(.24,.08,d/s)); }
        f.h+=h; const double snowy=v.tall*up;
        f.bare=v.trees>.05 ? ramp(.30,.46,up) : .5; f.tone=-.25*ramp(.2,.6,up); f.wood=ramp(.36,.22,snowy/v.tall)*(.55+.45*ramp(-.3,.3,wave(x,y,700,v.seed+58))); f.meadow=ramp(.45,.25,up);
        f.bloom=.6*ramp(.1,.5,wave(x,y,300,v.seed+59))*ramp(.1,.02,up);
        lake(v,x,y,step,f);
    }

    // The mountain that blew itself away: a ring of walls round water, a young cone in it, off the middle.
    void caldera(const Vista& v, double x, double y, double step, Form& f) const {
        const double r=std::hypot(x,y)+1e-3, a=x/r, b=y/r, s=brim(v,x,y), edge=r-s;
        const double crest=v.tall*(.80+.36*wave(a*2.2+4,b*2.2,1,v.seed+63)+.12*wave(a*7+4,b*7,1,v.seed+69)), water=v.tall*.30, deep=water-v.tall*.35; double h;
        if (s>0) h=crest*std::pow(std::max(0.,1-s/(v.reach*.58)),2.2)+v.tall*.05*rough(x,y,900,5,.5,v.seed+64,step)*ramp(v.reach*.6,0,s);
        else { const double soft=std::max(22.,step*1.6), t=std::clamp((soft*std::log(1+std::exp(std::min(-s/soft,60.)))-soft*.6931*std::exp(s/v.tall*4))/(v.tall*.95),0.,1.), gully=std::fabs(wave(a*v.wide,b*v.wide,230,v.seed+65)); h=crest+(deep-crest)*(t<.25 ? t*2 : .5+(t-.25)*.6667)-v.tall*.11*gully*ramp(.04,.32,t)*ramp(1,.5,t)+v.tall*.05*crag(x,y,150,4,v.seed+66,step)*ramp(0,.08,t); }
        const double ix=x-v.wide*.36, iy=y-v.wide*.30, d=std::hypot(ix,iy)*(1+.12*wave(ix,iy,420,v.seed+67)), size=v.wide*.21;
        if (d<size && s<0) h=std::max(h,deep+(water-deep+size*.34)*std::pow(1-d/size,1.15)*1.25-size*.10*ramp(size*.14,0,d));
        f.h=v.plain(x,y)*(1-ramp(edge*1.6,edge*.9,r))+v.base*ramp(edge*1.6,edge*.9,r)+h+(f.h-v.plain(x,y));
        if (v.wet && s<0 && h<water+step*.05) f.water=v.base+water;
        const double wall=s<0 ? 1 : ramp(120,0,s); f.bare=wall*.6; f.strata=.35*wall; f.wood=s>0 ? .95*ramp(.35,.62,.55+.4*wave(x,y,600,v.seed+68)) : .5; f.meadow=.6; if (s<0 && d<size) f.wood=.8;
    }

    // Ice has cut a trough through granite: a flat floor, walls a kilometre high, domes over them, one cut in half at the head of it.
    void valley(const Vista& v, double x, double y, double step, Form& f) const {
        const double axis=y-420*std::sin(x/2900+(v.seed%7u))*ramp(-8000,-2000,x), side=axis>0 ? 1 : 0, w=std::fabs(axis);
        const double gate=ramp(-7800,-2200,x)*ramp(11500,8500,x)*ramp(9500,5500,w), closed=ramp(5200,8300,x);
        // Prows and bays of the walls, not the same on the two sides.
        const double prow=.9*wave(x+side*9000,axis*.22,1900,v.seed+71)+.34*wave(x+side*5000,axis*.35,700,v.seed+72), floor=v.wide*(1-closed)*(1+.18*prow);
        const double s=w-floor-330*prow-crag(x+side*700,axis*.5,520,2,v.seed+73,step)*110, easy=ramp(-.05,.55,wave(x+side*7000,axis*.3,2300,v.seed+70)), high=v.tall*(.84+.42*wave(x+side*4000,axis*.6,2600,v.seed+74)+.10*wave(x,axis,700,v.seed+69)), run=std::max(high*mix(.22,.95,easy),step*3.5);
        double slab=.16*easy*(1-2*std::fabs(std::fmod(std::max(s,0.)/run*3,1.)-.5)), up=s<=0 ? 0 : s<run*.55 ? .20*std::pow(s/(run*.55),1.4) : s<run ? mix(.20,.93,std::pow((s-run*.55)/(run*.45),.9)) : .93+.07*ramp(run,run*2.6,s);
        double h=high*(up+slab*ramp(0,.2,up)*ramp(1,.8,up)); const double wall=ramp(run*.45,run*.6,s)*ramp(run*1.25,run*.95,s)*(1-.35*easy*ramp(-.2,.3,wave(x,y,240,v.seed+68))), top=ramp(run*.95,run*1.6,s);
        h+=top*(170*high_*std::max(0.,wave(x,y,1500,v.seed+75))+60*std::max(0.,wave(x,y,620,v.seed+76)));      // domes
        // The one that everybody comes for: a dome with its face sheared off.
        const double hx=x-5300, hy=y-(v.seed&1 ? 900 : -900), face=(v.seed&1 ? -1 : 1)*hy*.9-hx*.42, d=std::sqrt(hx*hx*.8+hy*hy*1.25);
        if (d<1500) { const double dome=v.tall*1.42*std::sqrt(std::max(0.,1-std::pow(d/1050,2.6))), cut=face>40 ? ramp(150,40,face) : 1, one=dome*cut; if (one>h) h=one; else if (d<1050 && face>40) h=std::max(h*.9,one); }
        f.h+=h*gate;
        // Water that falls from a side valley left hanging.
        const double fx=x-1500-(v.seed%5u)*260; if (v.wet && axis>0 && std::fabs(fx)<60 && s>run*.40 && s<run*1.05) { const double half=5+13*ramp(run,run*.5,s); f.foam=ramp(half,half*.4,std::fabs(fx+7*wave(0,s,60,v.seed+77)))*gate; f.h-=6*f.foam; }
        const double glade=.5+.5*wave(x,y,640,v.seed+78)+.22*wave(x,y,190,v.seed+79);
        f.bare=std::max(wall,top*.40)*gate; f.tone=.45*f.bare+wall*(.55*wave(x+side*300,h*.10,120,v.seed+66)+.35*wave(x+side*300,h*.07,38,v.seed+67)*seen(38,step)-.12); f.wood=mix(s>0 ? .85 : ramp(.50,.78,glade)*.95,.35,top*gate); f.meadow=1-.5*top*gate; f.bloom=ramp(.1,.55,wave(x,y,170,v.seed+80)+.4*wave(x,y,45,v.seed+81))*(s<0 ? .8 : 0);
        if (v.wet && gate>.02) {                                 // the river comes to the lake at the level of the lake
            const double level=v.plain(x,y)-4, near=v.pool.a>0 ? ramp(1500,0,shoreAt(v,x,y,step)) : 0;
            // Its bed is the wider one, the stream finds its own way in it.
            const double t=170/830.*std::cos(x/830)+60/310.*std::cos(x/310+1)+420/2900.*std::cos(x/2900+(v.seed%7u)), q=std::sqrt(1+t*t);
            stream(v,{(axis-170*std::sin(x/830)-60*std::sin(x/310+1))/q,.6*std::sin(x/310+1),1/q,t/q},30,mix(level,v.base+v.pool.level,near),x,y,step,f);
        }
        lake(v,x,y,step,f);
    }

    // Glaciers eating a mountain from three or four sides leave a horn, sharp ridges, bowls with lakes under them.
    void horn(const Vista& v, double x, double y, double step, Form& f) const {
        double best=0, bare=0; const double wx=x+v.wide*(.07*wave(x,y,v.wide*.55,v.seed+81)+.022*wave(x,y,v.wide*.17,v.seed+82)), wy=y+v.wide*(.07*wave(x,y,v.wide*.55,v.seed+83)+.022*wave(x,y,v.wide*.17,v.seed+84));
        static constexpr double set[6][3]={{0,0,1},{.55,1.55,.62},{.35,-1.70,.55},{1.6,.55,.68},{1.9,-1.1,.60},{2.4,2.3,.5}};
        for (int k=0;k<6;++k) {
            const std::uint32_t q=hash(k,11,v.seed); const double tall=v.tall*set[k][2]*(k ? .85+.3*(q&255)/255. : 1), size=v.wide*(k ? .62+.45*set[k][2] : 1), px=wx-v.wide*set[k][0], py=wy-v.wide*set[k][1], turn=k ? ((q>>8)&255)/255.*1.5 : .35;
            if (std::hypot(px,py)>size*1.7) continue;
            // Faces of a pyramid, each hollowed by its own glacier; between two of them an edge like a knife.
            double t=-1e9, next=-1e9, along=0; const int faces=k%2 ? 3 : 4;
            for (int i=0;i<faces;++i) { const double a=turn+i*6.2832/faces+.25*(((q>>(i*3))&7)/7.-.5), c=std::cos(a), n=std::sin(a), e=(px*c+py*n)/size; if (e>t) { next=t; t=e; along=py*c-px*n; } else next=std::max(next,e); }
            const double gap=t-next, u=std::clamp(1-std::max(t,std::hypot(px,py)/size*.60),0.,1.), face=ramp(0,.05,gap)*ramp(.02,.12,u);
            const double up=.34*u+.66*std::pow(u,2.1)-.135*ramp(0,.38,gap)*4*u*(1-u)*ramp(0,.2,u)+face*ramp(.95,.7,u)*(.030*(.35-std::fabs(wave(along+k*999.,t*size*.22,360,v.seed+85)))+.014*(.35-std::fabs(wave(along+k*999.,t*size*.30,130,v.seed+86)))*seen(130,step));
            if (up*tall>best) { best=up*tall; bare=u; }
        }
        const double steep=ramp(.10,.30,bare); best+=steep*crag(x,y,150,4,v.seed+87,step)*25;
        f.h+=std::max(best,0.); f.bare=steep*.75; f.tone=-.05; const double line=best/v.tall;
        f.wood=ramp(.22,.10,line)*ramp(.45,.75,.55+.45*wave(x,y,560,v.seed+88)); f.meadow=ramp(.38,.2,line); f.bloom=ramp(.0,.5,wave(x,y,170,v.seed+89))*ramp(.12,.03,line);
        lake(v,x,y,step,f);
    }

    // The edge of a tableland that falls apart into fins, windows and pinnacles, in an amphitheatre open to one side.
    void hoodoos(const Vista& v, double x, double y, double step, Form& f) const {
        const double bow=std::hypot(x+v.wide*1.6,y*.72)-v.wide*2.1, edge=lip(v,x,y);
        const double t=std::clamp(-edge/v.wide,0.,1.), up=v.tall*(1-ramp(0,1,t)*.35-.65*t);
        const double zone=ramp(0,.05,t)*ramp(.95,.55,t); double cut=0;
        if (zone>0) {
            // Fins run down the slope, joints break them into needles.
            const double nx=(x+v.wide*1.6)/(bow+v.wide*2.1), ny=y*.72/(bow+v.wide*2.1), down=x*nx+y*ny+18*wave(x,y,170,v.seed+93), along=y*nx-x*ny+14*wave(x,y,140,v.seed+94); double deep=1;
            for (int scale=0;scale<2;++scale) {
                const double a=scale ? 26 : 58, b=scale ? 40 : 96; if (seen(a,step)<=0) continue; const double u=along/a, w=down/b, fu=std::floor(u), fw=std::floor(w); double close=9, low=0;
                for (int j=-1;j<=1;++j) for (int i=-1;i<=1;++i) { const std::uint32_t h=hash(int(fu)+i,int(fw)+j,v.seed+95u+unsigned(scale)); const double cx=fu+i+.5+((h&255)/255.-.5)*.5, cy=fw+j+.5+(((h>>8)&255)/255.-.5)*.5, big=.25+.15*((h>>16)&255)/255.; const double q=std::hypot(u-cx,w-cy)/big; if (q<close) { close=q; low=((h>>24)&255)/255.; } }
                // A needle: a blunt tip, a neck, a foot; no two of one height.
                const double gap=std::min(1.,.42*low*(scale ? .6 : 1)+.10*close*close+.75*ramp(.45,1.25,close)); deep=scale ? std::min(deep,mix(1,gap,.62)) : gap;
            }
            cut=deep*(46+44*ramp(.06,.35,t))*high_*zone;
        }
        f.h+=up-cut+rough(x,y,30,4,.5,v.seed+97,step)*1.6*zone; f.strata=std::max(zone,ramp(0,.1,t)*.6); f.bare=std::max(zone,.25*ramp(0,.1,t)); f.tone=.30*zone;
        f.wood=t<=0 ? .55*ramp(.35,.7,.5+.5*wave(x,y,420,v.seed+98)) : t>=.9 ? .45 : .10*cut/60; f.meadow=t<=0 ? .7 : .5;
    }

    // Old mud and sand in bright beds, tilted, folded and washed into soft ridges.
    void stripes(const Vista& v, double x, double y, double step, Form& f) const {
        const double wx=x+160*wave(x,y,1300,v.seed+101), wy=y+160*wave(x,y,1300,v.seed+102), a=1-std::fabs(wave(wx*.7,wy,v.wide,v.seed+103))*1.9, b=1-std::fabs(wave(wx,wy,v.wide*.36,v.seed+104))*1.8;
        const double broad=.5+.5*wave(x,y,3200,v.seed+105), ridge=std::max(a,0.)*(.45+.55*broad); double h=v.tall*(std::pow(ridge,1.25)+.26*std::max(b,0.)*ramp(.1,.6,ridge));
        const double c=std::fabs(wave(wx,wy,95,v.seed+106))+.5*std::fabs(wave(wx,wy,42,v.seed+107))*seen(42,step); h-=9*c*seen(95,step)*ramp(.05,.35,ridge)*ramp(1.05,.7,ridge);
        f.h+=h; f.strata=1; f.bare=ramp(.06,.2,ridge); f.wood=0; f.meadow=.3*(1-f.bare);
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
        const double field=ramp(.97,.70,std::hypot(x,y)/v.reach); const Dune d=dune(v,x,y,step);
        f.h+=d.up*field; f.sand=field; f.wood=0; f.meadow=0; f.tone=field*(.12*(d.up/std::max(v.tall,1.)-.4)-.10*d.slip);
    }
    // The floor of a lake that is gone: a crust of salt, broken into plates by its own growth, their rims pushed up; brown clay towards the shore.
    void playa(const Vista& v, double x, double y, double step, Form& f) const {
        const double shore=std::hypot(x*.92,y)-v.wide*(1+.16*wave(x,y,5200,v.seed+141)+.05*wave(x,y,1500,v.seed+142))-60*wave(x,y,380,v.seed+143)*seen(380,step), floor=v.base-9;
        const double land=f.h; f.h=mix(floor,std::max(land,floor+.6),ramp(0,1500,shore)); f.wood=0; f.meadow=0;
        if (shore>300) buttes(v,x,y,step,f);
        const double in=ramp(260,-420,shore); if (in<=0) return;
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
        const double p=(v.seed%628u)*.01, e0=8; const auto line0=[&](double a) { return 420*std::sin(a/1900+p)-420*std::sin(p-1.8)+(v.seed&2 ? -2900 : 2900)*std::pow(ramp(1200,8200,a),1.2); };      // far away it turns and is lost behind a spur
        const double bend=line0(x), turn=(line0(x+e0)-bend)/e0, axis=(y-bend)/std::sqrt(1+turn*turn), w=std::fabs(axis), side=axis>0 ? 1 : 0;
        const double bed=v.wide*(1+.55*wave(x,0,1300,v.seed+121))+.10*v.wide*wave(x,axis,130,v.seed+122), edge=w-bed;
        const double from=w-bed-150-420*(.5+.5*wave(x+side*6000,axis*.2,1700,v.seed+123)), run=1900*(1+.25*wave(x+side*3000,0,2600,v.seed+124)), high=v.tall*(1+.35*wave(x+side*4000,axis*.4,2900,v.seed+125)+.10*wave(x+side*800,axis,800,v.seed+126));
        const double t=std::clamp(from/run,0.,1.6), up=t<1 ? t*t*(3-2*t) : 1+.10*ramp(1,1.6,t), spur=.33-std::fabs(wave(x+side*900+w*.3,axis*.30,1150,v.seed+127)), gully=.33-std::fabs(wave(x+side*700-w*.2,axis*.35,380,v.seed+120));
        f.h+=high*up*(1+(.62*spur+.20*gully*seen(380,step))*ramp(.03,.40,t))+rough(x,y,260,5,.5,v.seed+128,step)*14*ramp(0,.15,t);
        f.wood=.97; f.meadow=.6;
        const double level=v.plain(x,bend)-5; if (edge>120) return;
        auto o=Rivers::arms(x,axis,v.wide,ramp(.88,.999,f.own),v.seed,step); if (o.inside<=0) return;
        const double g=std::sqrt(1+turn*turn), rx=(o.rx-o.ry*turn)/g; o.ry=(o.rx*turn+o.ry)/g; o.rx=rx;        // from along the valley to the axes of the place
        if (!v.wet) o.height=std::max(o.height,.02);
        f.h=std::max(f.h,mix(f.h,level+1.4,ramp(70,0,edge))); flow(o,level,step,f); f.wood=o.inside>.5 ? f.wood*ramp(1.0,1.35,o.height) : f.wood;
    }

    // Mountains on both sides, range behind range between them, each paler than the one before: the star goes down in the gap.
    void gate(const Vista& v, double x, double y, double step, Form& f) const {
        const double wx=x+260*wave(x,y,1500,v.seed+141)+90*wave(x,y,480,v.seed+142), wy=y+260*wave(x,y,1500,v.seed+143)+90*wave(x,y,480,v.seed+144); double best=0, bare=0;
        for (std::size_t k=0;k<v.buttes.size();++k) {
            const auto& b=v.buttes[k]; const double px=wx-b.x, py=wy-b.y, u=px*b.co+py*b.si, w=py*b.co-px*b.si, past=std::max(std::fabs(u)-b.b,0.); if (std::fabs(w)>b.a*1.7 || past>b.a*1.7) continue;
            // A crest with summits and saddles, and spurs that run down from it on both sides with ravines between them.
            const std::uint32_t q=v.seed+151u+unsigned(k)*13u; const double end=std::min(std::fabs(u)/b.b,1.6), crest=(k<4 ? 1-.50*std::pow(end,1.4) : 1-.12*end*end)*(1+.20*wave(u,0,1900,q)+.13*wave(u,0,700,q+1)+.22*(.3-std::fabs(wave(u,0,520,q+3))));
            const double spur=std::fabs(wave(u+w*.25,w*.30+(w>0 ? 5e3 : 0),b.a*.62,q+2)), away=std::hypot(past,w)/b.a, d=away*(1+.55*(spur-.25)*ramp(.03,.35,away)), t=std::clamp(1-d,0.,1.), up=crest*(.62*t+.38*t*t);
            if (up*b.tall>best) { best=up*b.tall; bare=t; }
        }
        const double body=ramp(20,420,best); best+=body*(170*crag(x,y,1300,7,v.seed+145,step)+30*rough(x,y,380,4,.5,v.seed+146,step));
        const double line=best/v.tall; f.h+=std::max(best,0.)+(1-body)*(26*wave(x,y,1500,v.seed+147)+9*wave(x,y,420,v.seed+148)); f.bare=ramp(.30,.55,line)*ramp(.1,.4,bare); f.tone=-.08;
        f.wood=ramp(.30,.16,line)*ramp(.40,.7,.55+.45*wave(x,y,620,v.seed+149)); f.meadow=ramp(.45,.25,line); f.bloom=ramp(.1,.5,wave(x,y,170,v.seed+150))*ramp(.1,.03,line);
    }

    // ----- what lies there -----------------------------------------------------------------------------------------
    /// Beds of the rock by height, from pale to dark, 0..1 each; a few thick ones, thin ones between them.
    static void bed(double h, double& red, double& pale, std::uint32_t s, double thick) {
        red=pale=0; double w=1; for (int k=0;k<3;++k,thick*=.37,w*=.6) { const double at=h/thick+.35*k; const int i=int(std::floor(at)); const double u=at-i; const auto part=[&](int n, int m) { return ((hash(i+n,k,s)>>(m*8))&255)/255.-.5; }; const double t=ramp(.80,1,u); red+=w*mix(part(0,0),part(1,0),t); pale+=w*mix(part(0,1),part(1,1),t); }
    }
    void paint(const Form& f, double slope, double bend, double step, double h, Cover& c) const {
        const Vista& v=*f.of; const Look& l=ground_.planet(); const double own=f.own, x=f.x, y=f.y;
        if (f.water>-1e29 && f.water>=f.h-1e-6 && own>=.9 && v.frozen) {
            const double white=ramp(-.1,.5,wave(x,y,150,v.seed+110)+.5*wave(x,y,40,v.seed+109)); c.ice=255; c.wet=0; c.sand=c.rock=c.grass=c.trees=c.soil=0; c.snow=std::uint8_t(230*white);
            c.color[0]=std::uint8_t(mix(120,232,white)); c.color[1]=std::uint8_t(mix(176,238,white)); c.color[2]=std::uint8_t(mix(205,245,white)); return; }
        const bool under=f.water>-1e29 && f.water>=f.h-1e-6 && own>=.9;       // painted first as the bed that is seen through the water
        if (l.sea && h<=0 && !under) return;
        const double cliff=ramp(.55,1.15,slope*(1+.6*ramp(20,300,step))), bare=std::clamp(std::max(cliff,f.bare),0.,1.)*ramp(.02,.25,own);
        // Snow as cold as the new height makes it.
        const double temp=v.warmC-std::clamp(6.5*l.gravityG,0.,10.)*(h-v.base)/1000, cold=l.sea ? ramp(1.5,-5,temp+4*wave(x,y,260,v.seed+111)+2*wave(x,y,60,v.seed+112))*ramp(1.5,.75,slope) : 0;
        const double was=1-c.snow/255., snow=std::clamp(std::max(cold*ramp(60,260,f.lift),c.snow/255.*mix(1,ramp(1.4,.7,slope),own)),0.,1.);
        const auto lin=[](std::uint8_t b) { const double q=b/255.; return q*q; }; double col[3]={lin(c.color[0]),lin(c.color[1]),lin(c.color[2])};
        const double mott=.5*wave(x,y,170,v.seed+113)+.35*rough(x,y,37,4,.6,v.seed+114,step), wood=f.wood>=0 ? f.wood*std::min(1.,v.trees*1.7)*ramp(1.0,.55,slope) : c.trees/255., herb=f.meadow>=0 ? f.meadow*std::min(1.,.25+v.herbs*1.4) : c.grass/255.;
        const double green=(1-bare)*(1-snow), trees=l.canopy ? mix(c.trees/255.,wood,own)*(1-bare*.92)*(1-snow) : 0, grass=l.herbs ? mix(c.grass/255.,herb,own)*green : 0;
        // Bare rock: the planet's own, in beds where it has them; iron stains it where there was water and air.
        double red=0, pale=0; const double rust=l.sea || (l.pressurePa>300 && l.hotC<200 && l.soil.r>l.soil.b*1.5f) ? 1 : l.icy ? 0 : l.pressurePa>300 ? .5 : .12; const double lay=v.kind==Vista::Stripes ? h+.34*x+.12*y+10*wave(x,y,300,v.seed+115) : h-(v.bx*x+v.by*y)+6*wave(x,y,900,v.seed+116);
        if (f.strata>0) bed(lay,red,pale,v.seed+117,v.kind==Vista::Stripes ? 46 : v.kind==Vista::Hoodoos ? 34 : 88);
        const double k=f.strata, bright=std::exp((.55+.5*(1-rust))*pale*k+f.tone+.30*mott-.22*std::clamp(bend*.6,-1.,1.)*0); double rock[3]={l.rock.r,l.rock.g,l.rock.b};
        if (k>0 && rust>0) {
            const bool vivid=v.kind==Vista::Stripes; const double iron=std::clamp(.62+.9*red,0.,1.), light=vivid ? .34 : .27;
            const double hue[3]={light*mix(1.10,1.28,iron),light*mix(.92,vivid ? .50 : .60,iron),light*mix(.70,vivid ? .30 : .34,iron)}; const double much=std::min(1.,k*1.1)*rust; for (int i=0;i<3;++i) rock[i]=mix(rock[i],hue[i],much);
        } else if (l.sea && f.tone>.2) { const double granite[3]={.36,.35,.33}; for (int i=0;i<3;++i) rock[i]=mix(rock[i],granite[i],.8); }
        double ground[3]; const double floor=std::min(1.,k*1.2)*own*(1-grass)*.75*rust; for (int i=0;i<3;++i) ground[i]=mix(col[i],rock[i]*1.02,floor);
        // Meadow and wood in the colours of the planet's plants.
        const double herbC[3]={l.herb.r,l.herb.g,l.herb.b}, leafC[3]={l.leaf.r,l.leaf.g,l.leaf.b}, soilC[3]={l.soil.r,l.soil.g,l.soil.b};
        const double lum=(l.leaf.r*.3+l.leaf.g*.6+l.leaf.b*.1), crownC[3]={lum*1.02,lum*1.05,lum*.52};
        for (int i=0;i<3;++i) {
            double g=mix(ground[i],mix(herbC[i],soilC[i],.22)*(1+.5*mott),own*grass*.9);
            g=mix(g,(leafC[i]*.5+crownC[i]*.5)*.62*(1+.4*mott),own*std::min(1.,trees*1.1)*ramp(1,3,step)*.94);
            col[i]=mix(g,rock[i]*bright,bare);
        }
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
        // Wet ground is dark: a band as wide as the water climbs between the grains, and all of the bed.
        if (f.brink>-1e8) { const double wet=std::max(under ? 1. : 0.,ramp(.14,.02,f.bed-f.brink+.05*fine(x,y,1.3,v.seed+182,step)+.03*fine(x,y,.4,v.seed+183,step))); for (auto& e:c.color) e=std::uint8_t(e*(1-.27*wet)+.5); }
        if (under) { c.lake=255; c.sand=c.rock=c.snow=c.grass=c.trees=c.ice=c.lava=0; c.soil=0; c.wet=255; }
    }
};

/// The places of a planet, for whoever lists them; null where it has none.
inline const Vistas* vistasOf(const Surface* s) { for (;s;s=s->under()) if (const auto* o=dynamic_cast<const Vistas*>(s)) return o; return nullptr; }

} // namespace genesis::planet
