#pragma once
// The living things around an eye under water: what stands on the bed near by, who swims there, how they move. No renderer here:
// draw() gives rows of numbers for Undersea.h.
//
// What sits on the bed is laid on a grid fixed to the globe, so it is where it was when you come back. The bed comes in tiles of
// about 36 m that somebody else works out (a worker of the page): ask() says which are missing, take() brings one.
#include "SeaKinds.h"
#include "Shoal.h"
#include "../../src/Swimming.h"
#include "../planet/Tile.h"
#include <algorithm>
#include <array>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <unordered_map>

namespace genesis::world {

/// Sizes of a model, metres: known as soon as it is loaded.
struct LifeShape { double half=1, length=1, low=0, high=1; int levels=1; bool grown=false; };      // grown: moved by its joints, with four levels of thousands of faces to few (DescendedSea.h)
/// One body in the frame: place in metres from the eye in the body's axes, size; which way its head points, phase; its back, share of the stroke
/// and how much of it is drawn, see packed().
struct LifeRow {
    float at[3], size, ahead[3], phase, up[3], much;
    /// much: whole hundredths. share: 1 all of it, .3 the first three tenths of its grains, -.3 all but those: two levels of detail that
    /// change places add up to one body without a seam.
    static float packed(double much, double share) { return float(std::floor(std::clamp(much,0.,9.)*100)+(std::clamp(share,-1.,1.)+1)*.49); }
};
struct LifeLot { const LifeModel* kind; int level; std::vector<LifeRow> rows; double half, length; };
struct LifeSeen { const LifeModel* kind; Vec top; double distance, score; bool still; std::uint32_t id=0; };      // id: of that swimmer for find(), 0: it sits
/// One swimmer: metres from the centre of the planet, the way its head points, half its size.
struct LifeOne { const LifeModel* kind=nullptr; Vec at, ahead; double radius=1; int many=1, doing=0; };      // doing: 0 swims, 1 drifts, 2 stands, 3 walks on the bed, 4 hops over it, 5 eats there

class SeaLife {
public:
    struct View {
        Vec eye;                        // metres from the centre, body axes
        double radius=1;                // of the sea
        Vec look;                       // unit, body axes
        double bed=-4000;               // height of the bed under the eye over the sea
        double sst=15;                  // temperature of the surface, C
        double sight=60;                // how far one sees in this water, m
        double dark=0;                  // 1: only the lamp lights
        double pixels=1000;             // of a metre at one metre
        double seconds=0, dt=0;
        std::array<Vec,4> sides{};      // of the picture, unit vectors that point into it
        double solarHigh=1e9;           // on a planet with one side to its star: degrees of the star above the horizon
        bool still=false, phone=false;  // everything at once, for pictures
    };
    using Shapes=std::function<const LifeShape*(const std::string& file)>;     // null: not loaded yet, and it is asked for

    explicit SeaLife(Shapes shapes) : shapes_(std::move(shapes)) {}
    void earth() { reset(); earth_=true; seas_.reset(); swim_=life::earthSwimmers(); sit_=life::earthSitters(); }
    void computed(std::string_view text) { reset(); earth_=false; seas_=std::make_unique<life::Computed>(text); swim_=seas_->swim; sit_=seas_->sit; }
    void none() { reset(); earth_=false; seas_.reset(); swim_.clear(); sit_.clear(); }
    void seed(std::uint32_t s) { rnd_=Dice(s,7,9); }

    // ----- the bed near by ---------------------------------------------------------------------------------------------
    /// Tiles of the bed that are missing around the eye, the nearest first.
    std::vector<planet::Tile> missing() const {
        std::vector<planet::Tile> all; for (const auto& t:near_) if (!patches_.contains(key(t))) all.push_back(t);
        return all;
    }
    /// (Seabed::kPatch+1)^2 places of a tile; null when it lies on land.
    void take(const planet::Tile& t, const Bed* bed) {
        auto p=std::make_unique<Patch>();
        p->tile=t;
        if (bed) p->bed.assign(bed,bed+std::size_t(kSide*kSide));
        patches_[key(t)]=std::move(p);
    }
    /// What the bed is in a direction, as far as its tile is there; else half bare rock.
    Bed kind(Vec d) const {
        double a, b; const int face=planet::faceOf(d,a,b);
        for (const auto& t:near_) {
            if (t.face!=face) continue;
            const double q=std::ldexp(1.,t.level-1), u=(a+1)*q-t.x, w=(b+1)*q-t.y; if (u<0 || u>1 || w<0 || w>1) continue;
            const auto i=patches_.find(key(t)); if (i==patches_.end() || !i->second || i->second->bed.empty()) break;
            const Patch& p=*i->second; return {float(lerp2(p,u,w,&Bed::height)),float(lerp2(p,u,w,&Bed::reef)),float(lerp2(p,u,w,&Bed::rock)),float(lerp2(p,u,w,&Bed::up))};
        }
        return {0,0,.5f,1};
    }
    double ready() const { if (near_.empty()) return 1; int n=0; for (const auto& t:near_) { const auto i=patches_.find(key(t)); n+=i!=patches_.end() && i->second; } return double(n)/double(near_.size()); }

    /// Models that will be wanted here, the most useful first: to load them before the eye goes under.
    std::vector<std::string> wanted(const View& v) {
        std::vector<std::string> out;
        const auto add=[&](const std::string& f) { if (std::find(out.begin(),out.end(),f)==out.end()) out.push_back(f); };
        const Haunt e=haunt(v);
        for (const auto& s:sit_) if (e.bed>s.deep.from-12 && e.bed<s.deep.to+25 && s.holds({float(-e.bed),1,s.hard ? 1.f : 0.f,1},near(e))>0) add(s.m.file);
        for (const auto& s:swim_) if (fits(s,e,v)) add(s.m.file);
        return out;
    }
    /// The bed around an eye that is on its way down: what ask() names then is what the dive begins with.
    void approach(const View& v) { move(v); around(v); }
    void enter() { herds_.clear(); clock_=0; luck_=rnd_(); first_=true; }

    /// Whoever else has animals of these models to show, called every frame with the way to add one: metres from the eye, where its head and
    /// its back point, size, phase, share of the stroke.
    using Put=std::function<void(const LifeModel&, Vec at, Vec ahead, Vec up, double size, double phase, double much)>;
    std::function<void(const Put&)> guests;
    /// A frame. The rows are sorted by model, kind and level of detail.
    const std::vector<LifeLot>& draw(const View& v) {
        move(v);
        around(v);
        lots_.clear(); index_.clear(); seen_.clear();
        const Haunt e=haunt(v);
        // What sits.
        const double gap=height_-v.bed, far=std::min(v.sight,v.phone ? 24. : 46.);
        if (gap<80) for (const auto& t:near_) {
            const auto i=patches_.find(key(t));
            if (i==patches_.end() || !i->second || i->second->bed.empty()) continue;
            Patch& p=*i->second;
            if (!p.settled) { if (settledNow_ && !v.still) continue; settle(p,e,v); p.age=0; settledNow_=true; }     // one a frame
            p.age+=v.dt;
            for (const Seat& q:p.seats) {
                const LifeShape* m=shapes_(q.kind->m.file);
                if (!m) continue;
                const double s=scale(q.kind->m), half=m->half*s;
                const Vec at=q.dir*(v.radius+q.height-.05*q.size*half)-v.eye;
                const double d=planet::length(at), most=std::min(v.sight,std::max(far,half*14));
                if (d>most) continue;
                // What came late or is only just near enough takes shape, it does not jump out.
                double& since=loaded_.try_emplace(q.kind,v.seconds).first->second; since=std::min(since,v.seconds);
                const double k=q.size, share=v.still ? 1 : std::min(life::smooth(most,most*.75,d),life::smooth(0,.9,std::min(p.age,v.seconds-since)));
                put(v,q.kind->m,*m,true,1,k*s,at-q.up*(q.kind->rooted ? 0 : m->low*k*s*q.kind->m.form[1]),q.ahead,q.up,q.phase,1,share);
            }
        }
        settledNow_=false;
        // Who moves.
        clock_-=v.dt;
        if (clock_<=0 || v.still) { clock_=1; census(v,e); }
        if (guests) guests([&](const LifeModel& k, Vec at, Vec ahead, Vec up, double size, double phase, double much) { if (const LifeShape* m=shapes_(k.file)) put(v,k,*m,false,30,size,at-up*(m->low*size*k.form[1]),ahead,up,phase,much); });
        beside_.clear(); for (const auto& [s,h]:herds_) if (s->way==Swims::Walk) if (const LifeShape* m=shapes_(s->m.file)) for (const auto& a:h.all) beside_.push_back({&a,a.p[0],a.p[2],m->length*scale(s->m)*a.size*(s->m.move==14 ? .35 : .55)});
        for (auto& [s,h]:herds_) for (auto& a:h.all) {
            const LifeShape* m=shapes_(s->m.file);
            if (!m) continue;
            swim(*s,h,a,*m,v,std::min(v.dt,.05));
            const double half=m->half*scale(s->m), length=m->length*scale(s->m);
            const Vec at=place(a.p)-v.eye, ahead=axes(a.v);
            if (&a==h.all.data() && !v.still) {      // GIVEN(sea hush): one and a half to five minutes; by what a call brings in and how many hunters hear it. Who sings with folds in its throat has the air for it down to a hundred metres only (Elemans et al. 2024)
                if (h.hush<0) h.hush=20+100*rnd_(); h.hush-=std::min(v.dt,.05); const double near=planet::length(at); const bool scared=length<4 && near<1.5+2*length;
                if (h.hush<=0 || (scared && h.hush<60)) { h.hush=90+210*rnd_(); if (near<400 && cries_.size()<16 && !(s->m.voice.ends_with("],1]") && a.p[1]<-100)) cries_.push_back({&s->m,at,a.size,length*a.size,scared ? 1 : 0}); } }
            if (s->way==Swims::School) {
                const double k=scale(s->m), dt=std::min(v.dt,.05); const bool loose=s->m.loose || s->m.file=="lanternfish";
                Shoal::Around o; o.guide=a.p; o.ahead=a.v; o.feared=a.id<=trusts_ && trusts_-a.id<kSchool ? V3{here_[0],here_[1]+1e5,here_[2]} : here_; o.speed=s->speed; o.turn=std::clamp(s->speed/std::max(length,.08)*1.1,.5,3.5); o.shy=2.2+half*3; o.bare=1.1+half*1.5; o.rate=beating(s->m,s->speed,length*a.size); o.ceiling=-half*.4;
                o.floor=[&](double x, double z) { return bedNear(x,z,v)+std::min(s->off.from,.3); };
                if (a.school.empty()) {
                    a.school.fill(a.many,m->grown && !loose ? half*2.6 : length*(loose ? 9 : length>1 ? 1.5 : .95),loose ? 0 : 1,rnd_,a.p,a.v,s->speed);
                    if (v.still) for (int i=0;i<40;++i) { for (std::size_t c=0;c<3;++c) o.guide[c]+=a.v[c]*s->speed*.04; a.school.step(.04,o); }     // a school that has been under way
                } else a.school.step(dt,o);
                now_=a.id-1; for (const auto& q:a.school.fish()) { ++now_;
                    const Vec b=place(q.at)-v.eye, f=axes(q.way), level=planet::normalize(planet::cross(f,up_));
                    // It leans into the turn, and beats harder the faster it goes.
                    const Vec u=planet::normalize(up_-f*planet::dot(up_,f)+level*(q.bend*.5));
                    put(v,s->m,*m,false,s->count,a.size*q.size*k,b,f,u,q.phase,std::min(1.5,.55+.45*std::hypot(q.way[0],q.way[1],q.way[2])/s->speed+.3*std::fabs(q.bend)));
                }
                now_=0; continue;
            }
            Vec f=ahead, u;
            if ((s->way==Swims::Drift || s->way==Swims::Stand) && s->m.move!=1) {
                f=planet::normalize(ahead-up_*planet::dot(ahead,up_));
                u=planet::normalize(up_+f*(.22*std::sin(a.phase*.13+a.luck*9)));
                f=planet::normalize(f-u*planet::dot(f,u));
            } else if (s->way==Swims::Walk) {      // it stands as the bed slopes under its feet
                const double r=half*.6, fx=a.v[0]*r, fz=a.v[2]*r; const auto b=[&](double x, double z) { return bedNear(a.p[0]+x,a.p[2]+z,v); };
                const Vec along=ahead*(2*r)+up_*(b(fx,fz)-b(-fx,-fz)), side=planet::normalize(planet::cross(ahead,up_)), over=side*(2*r)+up_*(b(-fz,fx)-b(fz,-fx)); u=planet::normalize(planet::cross(over,along)); f=planet::normalize(along);
            } else u=planet::normalize(up_-f*planet::dot(up_,f));
            now_=a.id; put(v,s->m,*m,false,s->count,a.size*scale(s->m),at,f,u,a.phase,s->m.move==14 ? 1-a.calm : 1); now_=0;
        }
        std::stable_sort(lots_.begin(),lots_.end(),[](const LifeLot& a, const LifeLot& b) { return clear(a.kind->file)<clear(b.kind->file); });
        std::sort(seen_.begin(),seen_.end(),[](const LifeSeen& a, const LifeSeen& b) { return a.score*(a.still ? .45 : 1)>b.score*(b.still ? .45 : 1); });
        return lots_;
    }
    /// Who calls. In the water too a call tells the hunters where one is: a kind is still for minutes, and calls to its own, or in alarm when the eye comes too near. The page knows which of them are dumb.
    struct Cry { const LifeModel* kind; Vec at; double size=1, length=1; int why=0; };
    std::vector<Cry> cries() { return std::exchange(cries_,{}); }
    /// The kinds in the last frame, those that fill it most first.
    const std::vector<LifeSeen>& seen() const { return seen_; }
    /// A swimmer by its number, as long as it is in the water near by. A school has a number for each of its fish.
    std::optional<LifeOne> find(std::uint32_t id) const { std::optional<LifeOne> o; each([&](std::uint32_t own, const auto& one) { if (own!=id) return false; o=one(); return true; }); return o; }
    /// The first one on a ray, 0: none; its body is taken as a ball, wider by `slack` radians.
    std::uint32_t struck(Vec eye, Vec dir, double far, double slack) const {
        std::uint32_t best=0; each([&](std::uint32_t own, const auto& one) { const LifeOne o=one(); const Vec to=o.at-eye; const double way=planet::dot(to,dir), off=std::sqrt(std::max(planet::dot(to,to)-way*way,0.)); if (way>0 && way<far && off<o.radius*.7+way*slack) { far=way; best=own; } return false; }); return best;
    }
    /// The one the camera goes along with is not afraid of it. 0: nobody.
    void trust(std::uint32_t id) { trusts_=id; }
    /// Bodies one sees through: how much of them is left at their edge. 0: solid.
    static double clear(const std::string& file) { return file=="moonjelly" ? 1 : file=="crownjelly" ? .6 : file=="atolla" ? .5 : file=="plan_radial" || file.ends_with("~") ? .8 : 0; }
    Haunt haunt(const View& v) const {
        const Vec d=planet::normalize(v.eye);
        Haunt e;
        e.lat=planet::latitude(d); e.lon=planet::longitude(d); e.bed=-v.bed; e.z=std::max(0.,v.radius-planet::length(v.eye)); e.sst=v.sst; e.reef=reef_; e.luck=luck_;
        if (earth_) {
            e.basin=life::basin(e.lat,e.lon);
            for (const auto& q:life::kVents) if (const double m=life::metres(q.lat,q.lon,e.lat,e.lon);m<400) { e.vent=true; e.ventLat=q.lat; e.ventLon=q.lon; e.ventM=m; }
        } else if (seas_) e.sea=seas_->at(v.solarHigh<1e8 ? -v.solarHigh : e.lat,e.bed,e.sst);
        return e;
    }

private:
    static constexpr int kSide=planet::Seabed::kPatch+1;
    static constexpr double kTurn=2*planet::kPi, kGlide=.42;       // kGlide: how steep a glider goes, as Swimming.h has it
    // Numbers that are the same for the same three seeds.
    struct Dice {
        std::uint32_t h=1;
        Dice(std::int64_t a, std::int64_t b, std::int64_t c) {
            h=std::uint32_t(a)*0x9E3779B1u^std::uint32_t(b)*0x85EBCA77u^std::uint32_t(c)*0xC2B2AE3Du;
            h=(h^h>>15)*0x2C1B3C6Du; h=(h^h>>12)*0x297A2D39u; h^=h>>15;
        }
        double operator()() { h=(h^h>>15)*0x2C1B3C6Du+0x6D2B79F5u; const std::uint32_t t=(h^h>>14)*(h|61); return ((t^t>>12))/4294967296.; }
    };
    struct Seat { const Sitter* kind; Vec dir, ahead, up; double height, size, phase; };
    struct Patch { planet::Tile tile; std::vector<Bed> bed; std::vector<Seat> seats; bool settled=false; double age=0; };
    using V3=std::array<double,3>;                      // metres east, up from the sea, north of where the dive began
    struct Body { std::uint32_t id=0; V3 p{}, v{}, goal{}, home{}; bool aims=false, housed=false, rises=false; double phase=0, size=1, luck=0; int many=0; Shoal school; double halt=0, pace=1, calm=0; };      // of those with feet: seconds it still stands, share of its speed, how far it has settled
    struct Herd { std::vector<Body> all; bool gone=false; double hush=-1; std::vector<const Seat*> homes; };
    struct Key { std::uint64_t a, b; bool operator<(const Key& o) const { return a!=o.a ? a<o.a : b<o.b; } };
    static Key key(const planet::Tile& t) { return {std::uint64_t(t.face)<<32|std::uint32_t(t.x),std::uint64_t(t.level)<<32|std::uint32_t(t.y)}; }

    Shapes shapes_;
    bool earth_=false;
    std::unique_ptr<life::Computed> seas_;
    std::vector<Swimmer> swim_;
    std::vector<Sitter> sit_;
    std::map<Key,std::unique_ptr<Patch>> patches_;
    std::vector<planet::Tile> near_;
    std::map<const Swimmer*,Herd> herds_;
    struct Beside { const Body* who; double x, z, wide; }; std::vector<Beside> beside_;      // those with feet, metres
    std::vector<LifeLot> lots_;
    std::map<std::tuple<std::string,const LifeModel*,int>,std::size_t> index_;
    std::vector<LifeSeen> seen_; std::vector<Cry> cries_; std::uint32_t born_=0, trusts_=0, now_=0;      // now_: the number of the one that is put into the picture
    static constexpr std::uint32_t kSchool=1024;      // numbers of one body: the fish of a school each have one
    template<class Take> void each(const Take& take) const {
        for (const auto& [s,h]:herds_) { const LifeShape* m=shapes_(s->m.file); if (!m) continue; const double k=scale(s->m), half=m->half*k; const LifeModel* kind=&s->m;
            for (const Body& a:h.all) { if (s->way!=Swims::School || a.school.empty()) { if (take(a.id,[&]{ return LifeOne{kind,place(a.p),axes(a.v),half*a.size,int(h.all.size()),s->way==Swims::Drift ? 1 : s->way==Swims::Stand ? 2 : s->way!=Swims::Walk ? 0 : a.halt>0 ? 5 : s->m.move==14 ? 4 : 3}; })) return; continue; }
                const auto& fish=a.school.fish(); for (std::size_t i=0;i<fish.size() && i<kSchool;++i) if (take(a.id+std::uint32_t(i),[&]{ return LifeOne{kind,place(fish[i].at),axes(fish[i].way),half*a.size*fish[i].size,int(fish.size())}; })) return; } }
    }
    Dice rnd_{1,7,9};
    double clock_=0, luck_=.5, reef_=0, height_=0;
    Vec up_{0,1,0}, east_, north_, look_;               // at the eye
    Vec origin_, east0_, north0_;                       // where the dive began
    V3 here_{};
    double radius_=1; bool settledNow_=false, first_=true;   // first_: nobody has looked yet, so they may be anywhere
    std::map<const Sitter*,double> loaded_;             // when the model of a kind was there

    void reset() { patches_.clear(); near_.clear(); herds_.clear(); lots_.clear(); seen_.clear(); loaded_.clear(); origin_={}; reef_=0; clock_=0; }
    /// Radians of the stroke a second at speed v: tails (1, 2) and fins (3, 5) as fast as the way they push the body asks; whatever goes otherwise, by its own number.
    static double beating(const LifeModel& m, double v, double length) { namespace s=aiverse::genesis::swimming; const bool tail=m.move==1 || m.move==2, fins=m.move==3 || m.move==5; return tail || fins ? 2*planet::kPi*s::beats(v,length,tail ? s::kTail : s::kFins) : m.rate; }
    static double scale(const LifeModel& m) { return m.scale>0 ? m.scale : 1; }
    static Haunt near(Haunt e) { e.ventM=0; return e; }
    static double hyp(const V3& a, const V3& b) { return std::hypot(a[0]-b[0],a[1]-b[1],a[2]-b[2]); }

    // Where the eye is in the dive's own frame.
    void move(const View& v) {
        radius_=v.radius; up_=planet::normalize(v.eye); height_=planet::length(v.eye)-v.radius; look_=v.look;
        const auto frame=[](Vec u, Vec& e, Vec& n) { e=planet::normalize(std::fabs(u.y)>.9999 ? Vec{0,0,1} : planet::cross({0,1,0},u)); n=planet::cross(u,e); };
        frame(up_,east_,north_);
        if (planet::length(origin_)<.5 || planet::length(up_-origin_)*radius_>4e4) { origin_=up_; east0_=east_; north0_=north_; herds_.clear(); }
        const Vec d=up_-origin_;
        here_={planet::dot(d,east0_)*radius_,height_,planet::dot(d,north0_)*radius_};
    }
    Vec direction(double x, double z) const { return planet::normalize(origin_+east0_*(x/radius_)+north0_*(z/radius_)); }
    Vec place(const V3& p) const { return planet::normalize(v3(p[0],p[2]))*(radius_+p[1]); }
    Vec v3(double x, double z) const { const double a=x/radius_, b=z/radius_; return east0_*a+north0_*b+origin_*std::sqrt(std::max(0.,1-a*a-b*b)); }
    Vec axes(const V3& v) const { return planet::normalize(east_*v[0]+up_*v[1]+north_*v[2]); }

    // The tiles around the eye, the nearest first.
    void around(const View& v) {
        const int level=int(std::lround(std::log2(radius_*planet::kPi/2/36)));
        const double reach=height_-v.bed>60 ? .4 : v.phone ? .8 : 1.15, side=radius_*planet::kPi/2*std::ldexp(1.,-level);
        near_.clear();
        std::vector<std::pair<double,planet::Tile>> all;
        // Places on a ring find the tiles, also past the edge of a face of the cube.
        for (int i=-3;i<=3;++i) for (int j=-3;j<=3;++j) {
            const double x=i*reach/3, y=j*reach/3;
            if (std::hypot(x,y)>reach*1.01) continue;
            const Vec d=planet::normalize(up_+east_*(x*side/radius_)+north_*(y*side/radius_));
            double a, b; const int face=planet::faceOf(d,a,b); const double q=std::ldexp(1.,level-1);
            planet::Tile t{face,level,std::int32_t(std::floor((a+1)*q)),std::int32_t(std::floor((b+1)*q))};
            if (std::none_of(all.begin(),all.end(),[&](const auto& o) { return o.second==t; })) all.push_back({planet::length(t.at(.5,.5)-up_),t});
        }
        std::sort(all.begin(),all.end(),[](const auto& a, const auto& b) { return a.first<b.first; });
        for (const auto& [d,t]:all) near_.push_back(t);
        if (patches_.size()>48) std::erase_if(patches_,[&](const auto& p) { return p.second && std::none_of(near_.begin(),near_.end(),[&](const auto& t) { return p.second->tile==t; }) && (forget(*p.second),true); });
        double sum=0; int n=0;
        for (const auto& t:near_) if (const auto i=patches_.find(key(t));i!=patches_.end() && i->second) for (std::size_t k=0;k<i->second->bed.size();k+=97) { sum+=i->second->bed[k].reef; ++n; }
        if (n) reef_=sum/n;
    }
    void forget(const Patch& p) { for (auto& [s,h]:herds_) std::erase_if(h.homes,[&](const Seat* q) { return q>=p.seats.data() && q<p.seats.data()+p.seats.size(); }); }

    static double lerp2(const Patch& p, double u, double w, float Bed::*what) {
        const double x=std::clamp(u,0.,1.)*(kSide-1), y=std::clamp(w,0.,1.)*(kSide-1); const int i=std::min(kSide-2,int(x)), j=std::min(kSide-2,int(y));
        const auto at=[&](int a, int b) { return double(p.bed[std::size_t((j+b)*kSide+i+a)].*what); };
        return life::mix(life::mix(at(0,0),at(1,0),x-i),life::mix(at(0,1),at(1,1),x-i),y-j);
    }
    /// Height of the bed at a place of the dive's frame.
    double bedNear(double x, double z, const View& v) const {
        const Vec d=direction(x,z);
        double a, b; const int face=planet::faceOf(d,a,b);
        for (const auto& t:near_) {
            if (t.face!=face) continue;
            const double q=std::ldexp(1.,t.level-1), u=(a+1)*q-t.x, w=(b+1)*q-t.y;
            if (u<0 || u>1 || w<0 || w>1) continue;
            const auto i=patches_.find(key(t));
            if (i==patches_.end() || !i->second || i->second->bed.empty()) break;
            return lerp2(*i->second,u,w,&Bed::height);
        }
        return v.bed;
    }

    // A grid of every kind over a tile, one draw of luck a cell, kept if the bed there suits it.
    void settle(Patch& p, const Haunt& around, const View& v) {
        p.settled=true;
        const planet::Tile& t=p.tile;
        const double size=t.side(radius_), mid=lerp2(p,.5,.5,&Bed::height), thin=v.phone ? .5 : 1;
        Haunt e=around;
        const Vec c=t.at(.5,.5); e.lat=planet::latitude(c); e.lon=planet::longitude(c); e.bed=-mid;
        if (earth_) e.basin=life::basin(e.lat,e.lon);
        for (std::size_t si=0;si<sit_.size();++si) {
            const Sitter& s=sit_[si];
            if (-mid<s.deep.from-12 || -mid>s.deep.to+25 || !(s.holds({float(mid),1,s.hard ? 1.f : 0.f,1},near(e))>0)) continue;
            const int n=std::max(1,int(std::lround(size/s.grid)));
            Dice r(std::int64_t(t.x)*7+t.face,std::int64_t(t.y)*13,std::int64_t(si)+1);
            for (int a=0;a<n;++a) for (int b=0;b<n;++b) {
                const double u=(a+r())/n, w=(b+r())/n, luck=r(), k=life::mix(s.size.from,s.size.to,std::pow(r(),1.6)), yaw=r()*kTurn, phase=r()*kTurn, h=lerp2(p,u,w,&Bed::height);
                if (-h<s.deep.from || -h>s.deep.to) continue;
                const Vec d=t.at(u,w);
                if (e.vent) e.ventM=life::metres(planet::latitude(d),planet::longitude(d),e.ventLat,e.ventLon);
                const Bed q{float(h),float(lerp2(p,u,w,&Bed::reef)),float(lerp2(p,u,w,&Bed::rock)),float(lerp2(p,u,w,&Bed::up))};
                if (luck>s.share*thin*s.holds(q,e)) continue;
                const double g=1.2/(kSide-1), sx=(lerp2(p,u+g,w,&Bed::height)-lerp2(p,u-g,w,&Bed::height))/(2*g*size), sy=(lerp2(p,u,w+g,&Bed::height)-lerp2(p,u,w-g,&Bed::height))/(2*g*size);
                const Vec across=planet::normalize(t.at(1,.5)-t.at(0,.5)), along=planet::normalize(t.at(.5,1)-t.at(.5,0));
                const Vec N=planet::normalize(d-across*(sx*s.tilt)-along*(sy*s.tilt)), side=planet::normalize(planet::cross(N,std::fabs(N.y)>.9 ? Vec{1,0,0} : Vec{0,1,0}));
                p.seats.push_back({&s,d,side*std::cos(yaw)+planet::cross(N,side)*std::sin(yaw),N,h,k,phase});
            }
        }
    }

    // ----- those who move ------------------------------------------------------------------------------------------------
    double reach(const Swimmer& s, double half, const View& v) const {
        const bool many=s.count>20;
        const double far=std::clamp(half*(many ? 60 : 30),many ? 5. : 2.4,std::max(v.sight*.62,5.));
        return v.dark>.5 ? std::min(far,5+half*6) : far;
    }
    // A place near the eye for a kind; ahead: where the eye looks.
    bool spot(const Swimmer& s, double half, bool ahead, const View& v, Dice& q, V3& out) const {
        const double R=reach(s,half,v), close=std::max(half*(s.count>20 ? 5 : 1.9),.8);
        const double head=std::atan2(planet::dot(look_,east_),planet::dot(look_,north_)), tilt=std::asin(std::clamp(planet::dot(look_,up_),-1.,1.));
        for (int k=0;k<9;++k) {
            const double a=ahead ? head+(q()-.5)*1.3 : q()*kTurn, d=life::mix(close,R,ahead ? .15+.5*q() : std::sqrt(q())), x=here_[0]+std::sin(a)*d, z=here_[2]+std::cos(a)*d, b=bedNear(x,z,v);
            double y;
            if (s.way==Swims::Walk || s.way==Swims::Stand) y=b+s.off.from;
            else {
                const double lo=std::max(-s.deep.to,b+s.off.from+half*.3), hi=std::min({-s.deep.from,b+s.off.to,-half*.6-.2});
                if (lo>hi) continue;
                y=std::clamp(here_[1]+(ahead ? std::tan(std::clamp(tilt,-.9,.9))*d : 0)+(q()-.5)*std::min(d*.6,14.),lo,hi);
            }
            if (std::fabs(y-here_[1])>v.sight) continue;
            out={x,y,z}; return true;
        }
        return false;
    }
    /// How far a body still stands out from the water; in the dark no farther than the lamp shows it.
    static double visible(double half, const View& v) { return v.dark>.5 ? std::min(v.sight,17+half*3) : v.sight; }
    /// Out of the picture, with room to spare for a turn of the head.
    bool aside(const V3& p, double r, const View& v) const {
        const Vec at=place(p)-v.eye; const double far=planet::length(at);
        for (const Vec& q:v.sides) if (planet::dot(q,at)<-r-.4-far*.05) return true;
        return false;
    }
    /// The size of a kind with all who swim together.
    double crowd(const Swimmer& s, double half) const { return s.way==Swims::School ? half*2*std::cbrt(double(s.count))*(s.m.loose || s.m.file=="lanternfish" ? 7 : 1.2) : half; }
    // A place where nobody sees them come from: past the side of the picture, or, for the large, out of the haze ahead.
    bool hidden(const Swimmer& s, double half, const View& v, Dice& q, V3& out) const {
        const double R=reach(s,half,v), all=crowd(s,half), edge=visible(half,v)+all, head=std::atan2(planet::dot(look_,east_),planet::dot(look_,north_));
        const bool haze=q()<(half>=1 ? .7 : half>.25 || s.way==Swims::School ? .25 : 0) && s.way!=Swims::Walk;
        for (int k=0;k<14;++k) {
            const bool ahead=haze && k<6; const double a=ahead ? head+(q()-.5)*1.2 : q()*kTurn, d=ahead ? edge*(1+.05*q()) : std::max(all*1.6+1.5,R*(.7+.6*q()));
            const double x=here_[0]+std::sin(a)*d, z=here_[2]+std::cos(a)*d, b=bedNear(x,z,v); double y;
            if (s.way==Swims::Walk || s.way==Swims::Stand) y=b+s.off.from;
            else { const double lo=std::max(-s.deep.to,b+s.off.from+half*.3), hi=std::min({-s.deep.from,b+s.off.to,-half*.6-.2}); if (lo>hi) continue; y=std::clamp(here_[1]+(q()-.5)*std::min(d*.5,14.),lo,hi); }
            out={x,y,z}; if (ahead ? planet::length(place(out)-v.eye)>edge*.98 : aside(out,all,v)) return true;
        }
        return false;
    }
    static bool fits(const Swimmer& s, const Haunt& e, const View& v) { return e.z>s.deep.from-12 && e.z<s.deep.to+15 && (s.off.to>200 || e.bed-e.z<std::min(s.off.to+22,v.sight*.8)) && s.where && s.where(e); }
    Body body(const V3& p, Dice& q) { const double a=q()*kTurn; Body b; b.id=(born_=(born_+kSchool)%(1u<<24))+1; b.p=p; b.v={std::sin(a),0,std::cos(a)}; b.phase=q()*20; b.size=.82+.3*q(); b.luck=q(); return b; }

    // Once a second: who should be here, who has gone out of sight.
    void census(const View& v, const Haunt& e) {
        const auto half=[&](const Swimmer& s) { const auto* m=shapes_(s.m.file); return m ? m->half*scale(s.m) : 0.; };
        int big=0;
        for (const auto& [s,h]:herds_) big+=half(*s)>2;
        for (std::size_t si=0;si<swim_.size();++si) {
            const Swimmer& s=swim_[si];
            const auto i=herds_.find(&s);
            if (!fits(s,e,v)) {
                if (i==herds_.end()) continue;
                i->second.gone=true;
                if (std::all_of(i->second.all.begin(),i->second.all.end(),[&](const Body& a) { const double r=half(s); return hyp(a.p,here_)>visible(r,v)+crowd(s,r) || aside(a.p,crowd(s,r),v); })) herds_.erase(i);
                continue;
            }
            if (i!=herds_.end()) { i->second.gone=false; continue; }
            const LifeShape* m=shapes_(s.m.file);
            if (!m) continue;
            const double r=m->half*scale(s.m);
            if (r>2 && s.m.file!="manta") { if (big || (!v.still && rnd_()>.12)) continue; ++big; }        // one large animal at a time
            Dice fixed(std::int64_t(si),5,std::lround(e.lat*50)); Dice& q=v.still ? fixed : rnd_;
            const int n=std::max(1,int(std::lround(s.count*(v.phone ? .4 : 1)*(s.count>1 ? .75+.5*q() : 1))));
            Herd h; V3 p;
            // Those who are there when the eye comes may be anywhere; whoever comes later swims in from where it was not seen.
            const auto come=[&](double ahead) { return v.still || first_ ? spot(s,r,v.still || q()<ahead,v,q,p) : hidden(s,r,v,q,p); };
            if (s.way==Swims::School) {
                if (!come(.6)) continue;
                Body a=body(p,q);
                a.many=n;
                h.all.push_back(std::move(a));
            } else for (int k=0;k<n;++k) if (come(.5)) h.all.push_back(body(p,q));
            if (!h.all.empty()) herds_[&s]=std::move(h);
        }
        if (earth_) clowns(v,e);
        first_=false;
    }
    // They live in the arms of an anemone and nowhere else.
    void clowns(const View& v, const Haunt& e) {
        if (!life::west(e) || !life::within(e.lon,90,175) || !life::within(e.lat,-21,31) || (e.lon>143 && e.lat<-19) || e.z>18) return;
        const Swimmer& kind=life::clownfish(e.lon>143);
        if (!shapes_(kind.m.file)) return;
        auto& h=herds_[&kind];
        for (const auto& t:near_) {
            const auto i=patches_.find(key(t));
            if (i==patches_.end() || !i->second) continue;
            for (const Seat& s:i->second->seats) {
                if (s.kind->m.file!="anemone" || std::find(h.homes.begin(),h.homes.end(),&s)!=h.homes.end()) continue;
                const Vec o=s.dir-origin_; const double x=planet::dot(o,east0_)*v.radius, z=planet::dot(o,north0_)*v.radius;
                if (std::hypot(x-here_[0],z-here_[2])>14) continue;
                h.homes.push_back(&s);
                Dice q(std::int64_t(s.phase*1e6),3,1);
                for (int k=0;k<3+q()*2;++k) { Body a=body({x+(q()-.5)*.3,s.height+.24*s.size+q()*.16,z+(q()-.5)*.3},q); a.housed=true; a.home={x,s.height+.27*s.size,z}; a.size=k ? .55+.3*q() : 1; h.all.push_back(std::move(a)); }
            }
        }
        if (std::erase_if(h.all,[&](const Body& a) { return std::hypot(a.p[0]-here_[0],a.p[2]-here_[2])>24; })) h.homes.clear();
    }
    void swim(const Swimmer& s, Herd& h, Body& a, const LifeShape& m, const View& v, double dt) {
        if (s.way==Swims::Stand) return;
        const double half=m.half*scale(s.m), length=m.length*scale(s.m), far=std::max(hyp(a.p,here_),1e-6), R=reach(s,half,v);
        const V3 d{here_[0]-a.p[0],here_[1]-a.p[1],here_[2]-a.p[2]};
        double speed=s.speed; const bool feet=s.way==Swims::Walk, hops=feet && s.m.move==14;
        if (a.housed) {
            if (!a.aims || hyp(a.goal,a.p)<.05 || rnd_()<dt*.5) { a.goal={a.home[0]+(rnd_()-.5)*.42,a.home[1]+rnd_()*.22,a.home[2]+(rnd_()-.5)*.42}; a.aims=true; }
            speed=.16;
        } else {
            const double all=crowd(s,half), gone=visible(half,v)+all;
            if (far>std::max(R*1.9,6.) && (far>gone*1.12 || (far<gone*.9 && aside(a.p,all*1.5,v)))) {       // left behind and out of sight: it comes again from where one does not see it
                if (h.gone) return;
                if (V3 p;hidden(s,half,v,rnd_,p)) { const V3 was=a.p; a.p=p; a.aims=false; a.school.move({a.p[0]-was[0],a.p[1]-was[1],a.p[2]-was[2]}); }
            }
            speed*=1+1.3*life::smooth(R*1.1,R*2,far);       // who is on the way here does not dawdle
            // GIVEN(bed meal): where it came to, and about every quarter of a minute on the way, it eats for 6 to 25 seconds; by how much lies on that bed and how much such a body needs.
            if (feet && a.halt<=0 && a.aims && (hyp(a.goal,a.p)<std::max(length*.8,.25) || (a.pace>=1 && rnd_()<dt*.06))) a.halt=6+19*rnd_();
            if (!a.aims || hyp(a.goal,a.p)<std::max(length*.8,.25) || (a.halt<=0 && rnd_()<dt*.03)) {
                if (!spot(s,half,rnd_()<.55,v,rnd_,a.goal) && !a.aims) a.goal={a.p[0]+a.v[0],a.p[1],a.p[2]+a.v[2]};
                a.aims=true;
            }
        }
        const double l=std::max(1e-4,hyp(a.goal,a.p));
        V3 w{(a.goal[0]-a.p[0])/l,std::clamp((a.goal[1]-a.p[1])/l,-.45,.45),(a.goal[2]-a.p[2])/l};
        if (s.way==Swims::Glide) {      // down to the bed or to the end of what one sees, then up again; the bladder fills or empties at the turn
            const double top=std::min(-s.deep.from,here_[1]+std::min(v.sight*.5,22.)), low=std::max({-s.deep.to,bedNear(a.p[0],a.p[2],v)+s.off.from,here_[1]-std::min(v.sight*.5,22.)});
            if (a.p[1]>=top) a.rises=false; else if (a.p[1]<=low) a.rises=true;
            const double flat=std::max(std::hypot(w[0],w[2]),1e-4), c=std::cos(kGlide)/flat; w={w[0]*c,std::sin(kGlide)*(a.rises ? 1 : -1),w[2]*c};
        }
        const double shy=a.id==trusts_ ? 0 : a.many ? life::smooth(3,1,far)*.6 : half<1 && !a.housed ? life::smooth(1.3,.4,far) : half>=1 ? life::smooth(half*1.5+1.2,half,far) : 0;
        if (shy>0) { w={w[0]-d[0]/far*2*shy,w[1]-d[1]/far*shy,w[2]-d[2]/far*2*shy}; speed*=1+1.6*shy; }
        double agile=1, most=1e9;
        if (feet) {      // it stops and starts within a step; who hops comes down first, and turns in the air: feet that stand do not slide round
            w[1]=0; double own=0; for (const auto& q:beside_) if (q.who==&a) own=q.wide;
            for (const auto& q:beside_) if (q.who!=&a) { const double x=a.p[0]-q.x, z=a.p[2]-q.z, off=std::hypot(x,z), room=own+q.wide; if (off<room && off>1e-6) { const double k=2.5*(1-off/room); w[0]+=x/off*k; w[2]+=z/off*k; if (off<.7*room) a.halt=0; } }      // nobody walks through another
            if (shy>.3) a.halt=0; a.halt-=dt; const bool stands=a.halt>0; const double u=a.phase/kTurn-std::floor(a.phase/kTurn), duty=s.m.main[0], stride=s.speed*kTurn/std::max(s.m.rate,1e-6)*a.size;
            if (!stands) a.pace=std::min(1.,a.pace+dt/.7); else if (hops) { double left=.5*duty-u; left-=std::floor(left); if (a.pace<=0 || left>.999) a.pace=0; else { a.pace=std::clamp(left/(.4*duty),.08,1.); most=left*stride; if (speed*a.pace*dt>=most) a.pace=0; } } else a.pace=std::max(0.,a.pace-dt/.7);
            a.calm+=((a.pace<=0 ? 1. : 0.)-a.calm)*(1-std::exp(-dt*2.5)); agile=a.pace; if (hops) agile=u>duty ? agile/(1-duty) : 0; if (a.pace<=0 && most<1e8) speed=most/std::max(dt,1e-9); else speed*=a.pace; }
        const double turn=1-std::exp(-dt*agile*std::clamp((feet ? s.speed : speed)/std::max(length,.08)*1.6,.25,5.));
        V3 n{life::mix(a.v[0],w[0],turn),life::mix(a.v[1],w[1],turn),life::mix(a.v[2],w[2],turn)};
        const double k=std::max(std::hypot(n[0],n[1],n[2]),1e-6), step=speed*(s.way==Swims::Drift ? .6+.4*std::sin(a.phase) : 1)*dt;
        for (std::size_t i=0;i<3;++i) { a.v[i]=n[i]/k; a.p[i]+=a.v[i]*step; }
        const double b=bedNear(a.p[0],a.p[2],v);
        if (s.way==Swims::Walk) a.p[1]=life::mix(a.p[1],b+s.off.from,.3);
        else { const double lo=b+std::max(s.off.from,half*.35); a.p[1]=std::clamp(a.p[1],lo,std::max(lo,-half*.5-.1)); }
        if (s.way==Swims::Glide) a.phase+=((a.rises ? planet::kPi : 0)-a.phase)*(1-std::exp(-dt*.8));         // 0: heavy, half a turn: light
        else if (s.m.move==8) a.phase+=step*kTurn*.6/(.1*std::max(length*a.size,1e-6));       // a foot stands for .1 of the length in .6 of the step, as in Undersea.h
        else if (s.m.move>=10) a.phase+=step*s.m.rate/std::max(s.speed*a.size,1e-6);       // a beat carries it as far as Swimming.h says, however fast it goes
        else if (s.m.move==1 || s.m.move==2 || s.m.move==3 || s.m.move==5) a.phase+=dt*beating(s.m,speed,length*a.size)*(.9+.2*a.luck);
        else a.phase+=dt*s.m.rate*(.7+.6*a.luck)*(1+shy);
    }

    void put(const View& v, const LifeModel& kind, const LifeShape& m, bool still, int count, double k, Vec at, Vec ahead, Vec up, double phase, double much, double share=1) {
        const double form=std::max({kind.form[0],kind.form[1],kind.form[2]}), r=m.half*k*form, d=planet::length(at);
        if (d-r>v.sight) return;
        for (const Vec& p:v.sides) if (planet::dot(p,at)<-r*1.1) return;
        const double size=r/std::max(d,.1)*v.pixels;
        if (size<.7 || share<=.01) return;
        // Levels change places over a tenth of the size at which they do: both are drawn there, each with its share of the grains.
        const double fine=still ? 170 : count>20 ? 120 : 55, mid=still ? 42 : count>100 ? 40 : 14; const int last=m.levels-1, close=m.levels>3 ? 1 : 0, more=(v.phone ? 1 : 0)+close;
        const double a=life::smooth(fine*.9,fine*1.1,size), b=life::smooth(mid*.9,mid*1.1,size);       // 1: this fine
        const auto add=[&](int level, double part) {
            const auto [i,fresh]=index_.try_emplace({kind.file,&kind,level},lots_.size());
            if (fresh) lots_.push_back({&kind,level,{},m.half,m.length});
            lots_[i->second].rows.push_back({{float(at.x),float(at.y),float(at.z)},float(k),{float(ahead.x),float(ahead.y),float(ahead.z)},float(std::fmod(phase,kTurn*64)),{float(up.x),float(up.y),float(up.z)},LifeRow::packed(much,part)}); };
        if (m.grown) {
            const double from[3]={count>8 ? 260. : 150.,count>8 ? 100. : 60.,22.}, wide=v.phone ? 1.6 : 1; int l=0; while (l<last && size<from[l]*wide*1.1) ++l; const double full=l ? life::smooth(from[l-1]*wide*.9,from[l-1]*wide*1.1,size) : 0; if (full<=0 || share<1) add(l,share); else { add(l-1,full); add(l,-full); }
            noted(v,kind,m,still,k,at,size,d); return; }
        // A plant with a model for the nearest metres shows it where the eye is among its blades, however tall it stands; a phone never does.
        if (close && !v.phone) {
            const double tall=m.high*k*kind.form[1], along=std::clamp(-planet::dot(at,up),0.,tall), way=planet::length(at+up*along), g=v.still ? double(way<kNearPlant*.87) : life::smooth(kNearPlant,kNearPlant*.75,way);
            if (g>=1) add(0,share); else if (g>0 && share>=1) { add(0,g); add(1,-g); }
            if (g>=1 || (g>0 && share>=1)) { noted(v,kind,m,still,k,at,size,d); return; }
        }
        const int near=std::min((a>0 ? 0 : 1)+more,last), next=std::min((a>0 ? 1 : 2)+more,last); const double part=a>0 ? a : b;
        if (near==next || part>=1 || share<1 || v.still) add(part>.5 ? near : next,share); else if (part<=0) add(next,1); else { add(near,part); add(next,-part); }
        noted(v,kind,m,still,k,at,size,d);
    }
    static constexpr double kNearPlant=5;       // metres
    void noted(const View& v, const LifeModel& kind, const LifeShape& m, bool still, double k, Vec at, double size, double d) {
        const double r=m.half*k*std::max({kind.form[0],kind.form[1],kind.form[2]}), score=size*life::smooth(v.sight,v.sight*.4,d);
        const auto q=std::find_if(seen_.begin(),seen_.end(),[&](const LifeSeen& o) { return o.kind->name==kind.name && o.kind->latin==kind.latin; });
        const LifeSeen now{&kind,at+up_*std::min(r*.75,m.high*k*kind.form[1]),d,score,still,now_};
        if (q==seen_.end()) seen_.push_back(now); else if (q->score<score) *q=now;
    }
};
} // namespace genesis::world
