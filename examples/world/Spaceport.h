#pragma once
// A layer of the world viewer: the rockets of an invented people. A pad on the ground, a rocket as large as its planet asks for (src/Rocketry.h), its flame
// and its smoke, stages that fall away, what it brings up. Everything of a launch is a function of the seconds since lift-off, so it can be run at any speed,
// stopped and run back. Forms: RocketForm.h. Assumptions, what is counted and what is drawn: docs/spaceflight.md.
#include "Air.h"
#include "Layer.h"
#include "LiftForm.h"
#include "FerryForm.h"
#include "GrownHull.h"
#include "HullForm.h"
#include "VesselForm.h"
#include "MineForm.h"
#include "Matter.h"
#include "Orbits.h"
#include "RoadForm.h"
#include "RocketForm.h"
#include "Shade.h"
#include "Volume.h"
#include "engine/render/Shaders.h"
#include <cstring>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace genesis::world {

struct SpaceportSpec {
    double lat=0, lon=0, turn=90;           // of the pad; degrees from north the rocket leans to: 90 is where the planet turns to
    unsigned people=1; int craft=-1; double load=7;       // tonnes to a low orbit; craft: rocket::Craft, below zero: by the number of the people
    rocket::flight::World world; float soil[3]{.30f,.22f,.14f};
    std::optional<rocket::ascent::Means> means;       // the stuffs of its planet; without them: what its craft has
    /// The way its people found by itself (src/Upways.h): hold: 0 the rocket's own push, 1 a tube on a slope, 3 wings; gives: what burns (1 powder, 2 spirit, 3 oil, 4 gas, 5 hydrogen); high, speed, tilt: where the rocket is let go, m over the mean ground, m/s; length: of the road; stuff: weigh::Stuff of it all.
    struct Road { int hold=0, gives=3, stuff=-1; double high=0, speed=0, tilt=0, length=0; }; std::optional<Road> road;
    bool fire=false;                        // a rocket, also where its people have a better way (LiftForm.h)
    bool wet=true;                          // there is water to throw under the flame: the cloud at the pad is steam, else dust
};

class Spaceport final : public Layer {
public:
    using Height=std::function<double(int body, Vec direction)>;        // of the ground over the radius, m; NaN while nobody knows
    static constexpr double kSeen=2.5e6, kIgnite=-3.2, kArms=-6;
    Spaceport(std::function<void()> sun, std::function<const Air*(int)> air, Height height, bool lean=false, bool paged=false) : sun_(std::move(sun)), air_(std::move(air)), height_(std::move(height)), lean_(lean), paged_(paged) {}
    const char* name() const override { return "spaceport"; }
    const std::string& error() const { return error_; }
    void instant(bool on) { instant_=on; }

    void set(int body, double radius, const SpaceportSpec& s) {
        body_=body; radius_=radius; spec_=s; spec_.world.radius=radius; taste_=rocket::Taste::of(s.people,s.craft); up_=planet::direction(s.lat,s.lon); wear_=taste_; hold_=0; rocket::flight::Start from; if (s.road) { using F=rocket::flight::Fuel; static constexpr F fuels[]{F::Powder,F::Spirit,F::Oil,F::Methane,F::Hydrogen}; taste_.low=taste_.high=fuels[std::clamp(s.road->gives,1,5)-1]; wear_=rocket::of(taste_,s.road->stuff); if (s.road->hold) from={s.road->high,s.road->speed,s.road->tilt}; hold_=s.road->hold; } launch_=rocket::flight::launch(spec_.world,s.load,taste_.low,taste_.high,from);
        const Vec east=planet::normalize(planet::cross({0,1,0},up_)), north=planet::cross(up_,east); const double a=s.turn*planet::kPi/180; x_=east*std::sin(a)+north*std::cos(a); y_=planet::cross(up_,x_); level_=NAN; stoodAt_=1e30; raised_=-1; made_=false; falls_.clear(); sunk_.clear(); probe_.clear(); settled_=-1; lift_=s.fire || s.road ? rocket::Lift{} : design(); stowed_=false; if (lean_ && other()) stow();
        if (other()) { form_={}; form_.length=lift_.length; form_.width=lift_.width; pad_={}; pad_.deck=lift_.deck; pad_.reach=lift_.reach; } else if (launch_.can()) { form_=rocket::build(wear_,launch_,!hold_); if (hold_) thrown(); if (!hold_) pad_=rocket::pad(taste_,form_,spec_.world.pressure>100); fall(); }
    }
    rocket::Lift design() const { return rocket::lift(taste_,spec_.world,spec_.load*1000,spec_.means ? *spec_.means : rocket::meansOf(taste_.craft)); }
    /// The mesh of a launch place without fire is tens of megabytes: a phone has it only while somebody is near enough to see the place.
    static constexpr double kPlace=60000;
    void stow() { auto& m=lift_.base; drain(m.points); drain(m.index); drain(m.light); drain(upright_); drain(laidLow_); sunk_.clear(); stowed_=true; }
    void unstow(gfx::Device& dev) { lift_=design(); auto& m=lift_.base; m.points.shrink_to_fit(); m.index.shrink_to_fit(); m.settle(); m.light.shrink_to_fit(); for (auto* b:{&base_.points,&base_.index}) if (b->valid()) dev.destroyBuffer(*b); base_=load(dev,m); sunk_.clear(); probe_.clear(); relaid_=true; stowed_=false; }
    /// The rocket gets its first height and pace from something else, that stays behind or flies on.
    bool helped() const { return hold_!=0; }
    bool winged() const { return hold_==3; }
    /// Seconds before the rocket is let go in which something moves already.
    double lead() const { return winged() ? climb_.ends-climb_.starts+kDrop : helped() ? sledge_.seconds+2 : 0; }
    const rocket::carrier::Design& carrier() const { return carrier_; }
    /// What of x is taken by the road, m.
    std::array<double,2> strip() const { return winged() ? std::array<double,2>{-carrier_.roll-70,650.} : helped() ? std::array<double,2>{-spec_.road->length/2-60,spec_.road->length/2+30} : std::array<double,2>{0,0}; }
    /// What flies besides. into(body, jd, v): a direction or a way of space in the turning axes of a body; pole: of its planet, axes of space.
    void fleet(const orbits::Reach& r, orbits::Sky sky, std::function<Vec(int,double,Vec)> into, Vec pole, int planets=0) {
        reach_=r; sky_=std::move(sky); into_=std::move(into); ships_.clear(); round_.clear(); const double mu=sky_.mu(body_), low=sky_.low(body_); round_=orbits::satellites(spec_.people,r.satellites,mu,low,spec_.world.day,pole); home_=orbits::circle(mu,low*1.02,pole,std::fabs(spec_.lat)*planet::kPi/180+.12,1.1*spec_.people,2.3);
        for (std::size_t i=0;i<r.targets.size();++i) ships_.push_back(orbits::voyage(sky_,body_,r.targets[i],int(i)>=int(r.targets.size())-planets,spec_.people+unsigned(i),pole)); wide_=dwelt_.can ? rocket::span(dwelt_) : 16+26*hamlet::dice(spec_.people,980);
    }
    /// The ships of its people by the steps of its history, and where some of them lie together: `at` is the middle, axes of the body.
    /// Ships that the model has worked out (src/Shipwright.h), berths after those of the yard; the first of them is the one that goes to other planets.
    void built(std::vector<rocket::Hull> v, double tall) { built_=std::move(v); tall_=tall; stale_=aged_=true; }
    /// The home in orbit and what flies there with nobody aboard, worked out as the ships are (src/Outpost.h): eyes[0] looks down, eyes[1] passes words on.
    void homes(rocket::Hull home, std::vector<rocket::Hull> eyes) { dwelt_=std::move(home); eyes_=std::move(eyes); if (dwelt_.can) wide_=rocket::span(dwelt_); aged_=true; }
    /// The ship they will send to another star (src/Farship.h). It is there only while somebody looks at it, for its year has not come.
    void far(rocket::Hull h) { far_=std::move(h); aged_=true; } void showFar(bool on) { farOn_=on; }
    /// What they have at a small body (MineForm.h). One that was brought goes round their planet, forty of its radii out or under `room`, clear of the nearest moon; one that was not stays near on its own year round the star, `days` long.
    void mine(const rocket::Mine& q, double days, Vec pole, double room=1e30) { mine_=q; aged_=true; if (!q.can || body_<0) return; const double r=q.far ? 1.2e9 : std::min(radius_*40,room), n=2*planet::kPi/(std::max(days,1.)*86400); lode_=orbits::circle(q.far ? n*n*r*r*r : sky_.mu(body_),r,pole,.35,1.7*spec_.people,.8*spec_.people+1); }
    bool mines() const { return mine_.can; }
    double gathered() const { return rocket::gathered(taste_,mine_); }
    /// A ship that is being put together beside the station: so many flights bring all of it, one starts every so many days, at `first` three of five parts of them had come.
    void raise(int flights, double every, double first) { flights_=built_.empty() ? 0 : flights; every_=std::max(every,.01); began_=first; aged_=true; }
    bool raising() const { return flights_>0; }
    int flights() const { return flights_; }
    /// How many had come at a date. A ship that is whole leaves, and the next is begun.
    int come(double jd) const { if (flights_<=0) return 0; const double n=std::floor((jd-began_)/every_)+std::floor(flights_*.6); return int(n-std::floor(n/(flights_+1))*(flights_+1)); }
    struct Berth { int hull=0; Vec at, nose, side; }; void berths(std::vector<Berth> b) { berths_=std::move(b); }
    /// Does its people go up without fire, and how?
    bool other() const { return lift_.go.can; }
    const rocket::Lift& lift() const { return lift_; }
    bool can() const { return other() || launch_.can(); }
    /// The craft for the folk of the station and the first thing they ever put up (src/Ferry.h): how many there are and where they wait follows from the station.
    void shuttle(rocket::ferry::Ferry f, rocket::ferry::First o) { ferry_=std::move(f); first_=o; quay_={}; if (ferry_.can && dwelt_.can) quay_=rocket::ferry::quay(dwelt_,ferry_); aged_=true; }
    int ferries() const { return int(quay_.berths.size()); }
    /// Where the one that has left hangs, axes of the station: [0] the way out from its berth, [1].z how far, clear of all that waits there.
    std::array<rocket::shape::V,2> leaves() const { using V=rocket::shape::V; V m; double far=0; for (const auto& b:quay_.berths) { m=m+b.at; far=std::max(far,rocket::shape::length(b.at+b.out*ferry_.length())); } if (rocket::shape::length(m)<1e-3) m={0,0,1}; if (quay_.r>0) { m={0,0,quay_.to.z>0 ? 1. : -1.}; far=std::max(far,std::fabs(quay_.to.z)); if (m.z*dwelt_.boom>0 && !dwelt_.sheets.empty()) { m.z=-m.z; for (const auto& s:dwelt_.fins) for (const V& p:s.rim) far=std::max(far,p.z*m.z); for (const auto& b:dwelt_.bodies) far=std::max(far,b.at.z*m.z+b.half+b.r); } }      // not among the sheets
        m=rocket::shape::unit(m); for (const auto& s:dwelt_.fins) for (const V& p:s.rim) far=std::max(far,rocket::shape::dot(p,m)); return {m,V{0,0,far+std::max(ferry_.length(),ferry_.open*2)*2.2+6}}; }
    /// Seconds from the start until it is in its orbit.
    double lasts() const { return other() ? lift_.go.path.back().t : launch_.way.empty() ? 0 : launch_.way.back().t; }
    int ships() const { return int(ships_.size()); }
    const orbits::Voyage& ship(int i) const { return ships_[std::size_t(i)]; }
    const orbits::Sky& sky() const { return sky_; }
    double wheel() const { return wide_; }
    static constexpr double kShip=74;      // m, length of a ship
    /// A thing in orbit at a date: the body it is told from, its place and the way it flies in the axes of that body, half its size.
    struct Seen { int body=-1; Vec at, nose; double size=1, middle=0; orbits::Voyage::Where where; };
    Seen seen(int kind, int i, double jd) const {      // 0 a satellite, 1 the station, 2 a ship, 3 the rock they take metal from, 4 the ship that is put together, 5 the one that will go to another star, 6 one of the ferries: 0 the one on its way with its end open for the fall, the others wait at the station
        Seen o; if (!into_) return o; if (kind==4) { if (!raising() || !reach_.station) return o; o=seen(1,0,jd); const auto& h=built_[built_.size()>1]; o.at=o.at-o.nose*(wide_+rocket::span(h)*3+60); o.size=rocket::span(h); if (come(jd)<flights_*.88) { double core=4; for (const auto& b:h.bodies) core=std::max(core,std::sqrt(b.at.x*b.at.x+b.at.y*b.at.y+b.at.z*b.at.z)+b.r+b.half); o.size=std::min(o.size,core); } return o; } if (kind==3) { if (!mine_.can) return o; const double t=jd-2451545; o.body=body_; o.at=into_(body_,jd,lode_.at(t)); o.nose=into_(body_,jd,lode_.way(t)); o.size=mine_.wide*1.1; return o; }
        if (kind==5) { if (!far_.can) return o; o.body=body_; const double t=jd-2451545; o.at=into_(body_,jd,home_.at(t)); o.nose=into_(body_,jd,home_.way(t)); const auto b=rocket::shape::around(far_); o.size=b.r; o.at=o.at+o.nose*(wide_+b.r*4); return o; }
        if (kind==6) { if (!reach_.station || i>=std::max(1,ferries())) return o; if (!ferries()) return o; o=seen(1,0,jd); const Vec q0=o.at; const auto ax=still(o.at,o.nose,sun_at_); const auto by=[&](rocket::shape::V v) { return ax[0]*v.x+ax[1]*v.y+ax[2]*v.z; }; const double l=ferry_.length(); if (i>0) { const auto& b=quay_.berths[std::size_t(i-1)]; o.at=o.at+by(b.at)+by(b.out)*(l*.5); o.nose=by(b.out); o.size=std::max(l*.62,ferry_.wide*1.3); return o; }
            const auto way=leaves(); o.size=std::max(l*.6,ferry_.open*1.1); o.at=o.at+by(way[0]*way[1].z); { const Vec out=by(way[0]), light=planet::normalize(sun_at_-out*planet::dot(sun_at_,out)+planet::normalize(q0)*.02); o.nose=planet::normalize(planet::cross(out,light)*.75+light*.5+out*.05); } return o; }
        if (kind==2) { if (i>=ships()) return o; o.where=ships_[std::size_t(i)].when(sky_,jd); o.body=o.where.about; o.at=into_(o.body,jd,o.where.at); o.nose=into_(o.body,jd,o.where.nose); o.size=kShip/2; return o; }
        if (kind==1 ? !reach_.station : i>=int(round_.size())) return o; const auto& c=kind==1 ? home_ : round_[std::size_t(i)]; const double t=jd-2451545; o.body=body_; o.at=into_(body_,jd,c.at(t)); o.nose=into_(body_,jd,c.way(t)); o.size=kind==1 ? wide_ : i==0 && first_.ball>0 ? first_.ball+first_.rod*.8 : 6; if (kind==0 && i>0 && !eyes_.empty()) { const auto b=rocket::shape::around(eyes_[std::min<std::size_t>(i%3 ? 1 : 0,eyes_.size()-1)]); o.size=b.r; o.middle=b.middle; } return o; }      // middle: how far above that point, away from the planet, the middle of it is, m

    /// The axes of the station: its axle lies in the plane of its way, across the light.
    std::array<Vec,3> still(Vec at, Vec way, Vec sun) const { const Vec up=planet::normalize(at), z=planet::normalize(planet::cross(up,way)), side=planet::normalize(planet::cross(z,std::fabs(planet::dot(z,sun))<.98 ? sun : planet::normalize(at+z*(radius_*.3)))); return {planet::cross(side,z),side,z}; }
    /// Which of the craft that wait at the station to look at, and from where: nothing of the station between, light on it and the station behind. sun: axes of the body.
    struct View { int which=0; Vec way{1,0,0}; };
    View waits(double jd, Vec sun, double reach, bool docked=true) const {
        if (!docked) { View o; if (!ferries()) return o; sun_at_=sun; const auto q=seen(1,0,jd); const auto ax=still(q.at,q.nose,sun); const auto w=leaves()[0]; const Vec out=ax[0]*w.x+ax[1]*w.y+ax[2]*w.z, up=planet::normalize(q.at); o.way=planet::normalize(out*.75+(sun-out*planet::dot(sun,out))*.75+up*.15); return o; }
        View o; if (!ferries()) return o; sun_at_=sun; using V=rocket::shape::V; namespace d=rocket::shape::detail; const auto q=seen(1,0,jd); const auto ax=still(q.at,q.nose,sun); const V light{planet::dot(ax[0],sun),planet::dot(ax[1],sun),planet::dot(ax[2],sun)}; double wide=0, low=0, high=0, best=-1e300; const double L=ferry_.length(), far=std::max(L*.62,ferry_.wide*1.3)*reach;
        for (const auto& b:dwelt_.bodies) if (b.turns) { const V a=d::foot(b), c=d::head(b); const double r=b.r+b.skin; low=std::min(low,std::min(a.z,c.z)-r); high=std::max(high,std::max(a.z,c.z)+r); wide=std::max(wide,std::max(std::hypot(a.x,a.y),std::hypot(c.x,c.y))+r); }
        for (std::size_t i=0;i+1<quay_.berths.size();++i) { const auto& e=quay_.berths[i]; const V at=e.at+e.out*(L*.5); for (int k=0;k<120;++k) { const double z=1-(k+.5)/60, a=k*2.399963, s=std::sqrt(1-z*z); const V w{s*std::cos(a),s*std::sin(a),z}, eye=at+w*far; double score=std::min(dot(w,light),.75)*2-std::fabs(dot(w,e.out))*1.2-.8*std::fabs(dot(w,light)-.6);
            for (const auto& b:dwelt_.bodies) if (!b.turns) score-=8*std::max(0.,1-std::max(0.,d::between(at,eye,d::foot(b),d::head(b))-b.r-b.skin)/(ferry_.wide+.3)); for (int j=1;j<=16 && wide>0;++j) { const V p=at+w*(far*j/16.); if (p.z>low-.5 && p.z<high+.5 && std::hypot(p.x,p.y)<wide+.5) score-=1.5; }
            for (const auto& b:dwelt_.bars) if (b.group!=2) score-=(d::between(at+w*(L*.3),eye,b.a,b.b)<L*.35 ? .25+std::min(b.r,1.)*2 : 0); for (const auto& f:dwelt_.fins) for (int j=1;j<=10;++j) { const V p=at+w*(far*j/10.); V c; double r=0; for (const auto& u:f.rim) c=c+u*(1./double(f.rim.size())); for (const auto& u:f.rim) r=std::max(r,rocket::shape::length(u-c)); if (rocket::shape::length(p-c)<r) score-=.5; }
            for (std::size_t j=0;j<quay_.berths.size();++j) if (j!=i) { const auto& n=quay_.berths[j]; if (d::between(at+w*(L*.4),eye,n.at,n.at+n.out*L)<ferry_.wide*1.6) score-=2; } if (score>best) { best=score; o.which=int(i)+1; o.way=ax[0]*w.x+ax[1]*w.y+ax[2]*w.z; } } }
        return o;
    }
    /// How far out a ship reaches, m: one of the model has skins much wider than its hull, and they face the star.
    double wide(int i) const { if (i<0 || i>=ships()) return kShip/2; const std::size_t k=ships_[std::size_t(i)].planet ? 0 : 1; return k<built_.size() ? rocket::span(built_[k]) : kShip/2; }
    /// The part of the rocket that still flies: its middle and half its length.
    Seen rocket(double t) const { const auto p=pose(t); if (winged() && t<0) { const auto c=carried(t); const double k=std::clamp(t/kDrop+1,0.,1.); Seen o; o.body=body_; o.nose=c.nose; o.at=c.at*(1-k)+(p.at+p.nose*(form_.length/2))*k; o.size=std::max(carrier_.length,carrier_.span)*.5*(1-k)+form_.length/2*k; return o; } if (other()) { Seen o; o.body=body_; o.nose=p.nose; o.at=p.at; o.size=form_.length/2; if (lift_.go.way==rocket::ascent::Way::Beam && p.now.stage==0) { const auto b=blown(t); o.at=o.at+up_*(b[1]*.5); o.size=std::max(o.size,b[1]*.75); } return o; } const double foot=form_.stages.empty() ? 0 : form_.stages[std::size_t(std::clamp(p.now.stage,0,int(form_.stages.size())-1))].foot; Seen o; o.body=body_; o.nose=p.nose; o.size=std::max((form_.length-foot)/2,4.); o.at=p.at+p.nose*((form_.length+foot)/2); return o; }
    /// A place on the ground to watch a launch from: aside, on a rise if there is one, with nothing between it and the pad.
    Vec stand() {
        const auto on=[&](double x, double y, double up) { const Vec d=planet::normalize(place(x,y,0)); const double h=height_(body_,d); return d*(radius_+(std::isfinite(h) ? h : stands() ? level_ : 0)+up); };
        // How far under the line of sight the ground keeps, m; below zero: something hides the foot of the rocket.
        const auto sees=[&](Vec e, Vec to) { double o=1e9; for (int k=1;k<14;++k) { const Vec m=e+(to-e)*(k/15.), d=planet::normalize(m); const double h=height_(body_,d); if (std::isfinite(h)) o=std::min(o,planet::length(m)-radius_-h); } return o; };
        // What is pushed up a mountain comes from far below and leaves over the top: all of that way has to be seen.
        const bool pushed=helped() && !winged(); const auto open=[&](Vec e) { if (!pushed) return sees(e,place(0,0,pad_.deck)); double o=1e9; for (double t:{-3.,-1.5,0.,3.,7.}) o=std::min(o,sees(e,pose(t).at)); return o; };
        if (stands() && !(std::fabs(stoodAt_-level_)<5)) { stoodAt_=level_; double best=-1e9; if (pushed) { for (double x:{-20.,30.,90.,160.}) for (double y:{-60.,-85.,-120.,-170.,-230.}) { const Vec e=on(x,y,6); const double s=std::clamp(open(e),-40.,2.)+y*.012-std::fabs(x-60)*.004; if (s>best) { best=s; watch_[0]=x; watch_[1]=y; } } } else for (double near:{2.6,3.4,4.4}) for (int i=-5;i<=5;++i) for (int g:{-1,1}) { const double a=g*(planet::kPi/2+i*.14), far=form_.length*near+pad_.reach*.45, x=far*std::cos(a), y=far*std::sin(a); const Vec e=on(x,y,2.2); const double s=std::min(open(e),1.)*3+std::min(planet::length(e)-planet::length(place(0,0,0)),14.)*.7-std::fabs(i)*.4-(near-2.6)*2; if (s>best) { best=s; watch_[0]=x; watch_[1]=y; } } }
        double up=2.2; for (;up<24 && open(on(watch_[0],watch_[1],up))<.5;up+=2) {} raised_=raised_<0 ? up : raised_+(up-raised_)*.04; return on(watch_[0],watch_[1],raised_);
    }
    /// Has what flies gone behind the ground for who stands there? Then he can only follow it.
    bool hidden(Vec from, Vec at) const { if (!helped() || t_<(winged() ? 90-lead() : 1.)) return false; for (int k=1;k<20;++k) { const Vec m=from+(at-from)*(k/20.), d=planet::normalize(m); const double h=height_(body_,d); if (std::isfinite(h) && planet::length(m)-radius_-h<-4) return true; } return false; }
    /// Is something of it on its way now, or its smoke still there?
    bool busy() const { return t_>-20-lead() && t_<lasts()+120; }

    int body() const { return body_; }
    const SpaceportSpec& spec() const { return spec_; }
    const orbits::Reach& reach() const { return reach_; }
    bool roams(int body) const override { return body==body_ || flocks_.count(body); }
    const rocket::flight::Launch& launch() const { return launch_; }
    const rocket::Taste& taste() const { return taste_; }
    /// Seconds from lift-off that are shown: below zero the countdown.
    void clock(double t) { if (std::fabs(t-t_)>20) fresh_=true; t_=t; }
    double clock() const { return t_; }
    /// Is the ground under the pad known, so that places can be asked for?
    bool stands() const { return std::isfinite(level_); }
    double deck() const { return pad_.deck; }
    double reaches() const { return pad_.reach; }
    double length() const { return form_.length; }
    /// A place of the pad: metres along the lean, to the left of it and up from its ground.
    Vec place(double along, double left, double high) const { return up_*(radius_+(stands() ? level_ : 0)+high)+x_*along+y_*left; }
    /// Where the rocket is at a time and how it stands: its nose, and the side that was towards the lean on the pad.
    struct Pose { Vec at, nose, side; rocket::flight::Moment now; };
    Pose pose(double t) const {
        if (other()) return risen(t); if (helped()) return let(t);
        const auto m=launch_.at(t); const double c=std::cos(m.along), s=std::sin(m.along); const Vec d=up_*c+x_*s, e=x_*c-up_*s; Pose p; p.now=m; p.nose=d*std::sin(m.tilt)+e*std::cos(m.tilt); p.side=e*std::sin(m.tilt)-d*std::cos(m.tilt);
        const double base=radius_+(stands() ? level_ : 0)+pad_.deck; p.at=d*(base+m.high); return p; }

    bool init(gfx::Device& dev) override {
        if (!laid_ && !(laid_=matter_.init(dev,lean_))) return broken(dev,"spaceport, matter"); const bool many=paged_ || Suns::many>0; air_at_=many ? 4 : 1; const std::string apart=Suns::many ? "#define SUNS_APART\n" : "", v=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+apart+airGlsl(air_at_)+kBlock+kVertex, f=std::string(AIVERSE_GLSL_FRAME)+apart+airGlsl(air_at_)+kBlock+(many ? pagedShadowGlsl()+sunsShade("cAt.w") : std::string(kShadowGlsl))+Matter::glsl(kMatter,lean_)+kFragment, c=std::string(kBlock)+kCast;
        gfx::ShaderDesc d; d.uniformSlots=many ? kSunUniforms : 3; d.textureSlots=many ? kSunTextures : kMatter+2; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.label="spaceport"; shader_=dev.createShader(d); if (!shader_.valid()) return broken(dev,"spaceport");
        d.uniformSlots=1; d.textureSlots=0; d.glslVertex=c.c_str(); d.glslFragment="void main() {}\n"; d.label="spaceport, shadow"; cast_=dev.createShader(d); if (!cast_.valid()) return broken(dev,"spaceport, shadow");
        gfx::PipelineDesc p; p.shader=shader_; p.stride=sizeof(hamlet::Point); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="spaceport"; p.attrCount=5;
        p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4,12}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,16}; p.attrs[3]={3,gfx::VertexFormat::Float2,20}; p.attrs[4]={4,gfx::VertexFormat::UByte4N,28};
        pipe_=dev.createPipeline(p); p.shader=cast_; p.attrCount=1; p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; p.label="spaceport, shadow"; castPipe_=dev.createPipeline(p); if (!pipe_.valid() || !castPipe_.valid()) return broken(dev,"spaceport");
        const std::string hooks="uniform highp sampler3D tex0; uniform highp sampler2D tex1;\n"+airGlsl(2)+kCloudBlock+kCloud;
        if (!noise_.init(dev,64) || !march_.init(dev,hooks,1+CloudAir::kTextures,true) || !place_.init(dev,"spaceport, smoke",{std::string(kPlaceGlsl)+kLensBlock+kLensGlsl+VolumePass::kAtGlsl+airGlsl(3)+kPut,3+CloudAir::kTextures,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true}) ||
            !flame_.init(dev,"spaceport, flame",{std::string(kPlaceGlsl)+kLensBlock+kLensGlsl+airGlsl(1)+kFlame,1+CloudAir::kTextures,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true})) { error_="spaceport: "+noise_.error()+march_.error()+place_.error()+flame_.error()+std::string(dev.lastError()); return false; }
        { const std::string q=std::string(kPlaceGlsl)+kDotVertex; gfx::ShaderDesc e; e.glslVertex=q.c_str(); e.glslFragment=kDotFragment; e.uniformSlots=1; e.label="spaceport, points"; dot_=dev.createShader(e); if (!dot_.valid()) return broken(dev,"spaceport, points"); gfx::PipelineDesc o; o.shader=dot_; o.indexType=gfx::IndexType::None; o.cull=gfx::CullMode::None; o.blend=gfx::BlendMode::Premultiplied; o.depthWrite=false; o.label="spaceport, points"; dotPipe_=dev.createPipeline(o); if (!dotPipe_.valid()) return broken(dev,"spaceport, points"); }
        { const std::string q=std::string(kPlaceGlsl)+airGlsl(0)+kLineBlock+kLineVertex, w=std::string(kLineBlock)+kLineFragment; gfx::ShaderDesc e; e.glslVertex=q.c_str(); e.glslFragment=w.c_str(); e.uniformSlots=3; e.textureSlots=3; e.label="spaceport, strands"; line_=dev.createShader(e); if (!line_.valid()) return broken(dev,"spaceport, strands"); gfx::PipelineDesc o; o.shader=line_; o.indexType=gfx::IndexType::None; o.cull=gfx::CullMode::None; o.blend=gfx::BlendMode::Premultiplied; o.depthWrite=false; o.label="spaceport, strands"; linePipe_=dev.createPipeline(o); if (!linePipe_.valid()) return broken(dev,"spaceport, strands"); }
        return true;
    }
    /// Where the craft with wings is and how it stands: its nose, and what is under it.
    struct Stand { Vec at, nose, side; }; static constexpr double kDrop=3;
    Stand carried(double t) const {
        const auto& c=carrier_; const double s=t+kDrop, floor=radius_+(stands() ? level_ : 0)+bed(0)+.36+c.legs, goal=releaseHigh(); auto p=climb_.at(std::min(s,0.)+climb_.ends); double left=0, turn=0, roll=0, along=p.along; if (s>0) { const double g=spec_.world.gravity, R=p.speed*p.speed/(g*.42), q=std::max(s-1.5,0.), w=p.speed/R; turn=w*(q-6*(1-std::exp(-q/6))); along+=p.speed*std::min(s,1.5)+R*std::sin(turn); left=R*(1-std::cos(turn)); roll=-.40*(1-std::exp(-q/5)); }
        const double a=along/radius_, C=std::cos(a), S=std::sin(a), up=std::clamp(p.high/std::max(spec_.road->high,1.),0.,1.); const Vec d=up_*C+x_*S, e0=x_*C-up_*S, e=e0*std::cos(turn)+y_*std::sin(turn), y=y_*std::cos(turn)-e0*std::sin(turn); const double tilt=p.tilt+std::atan(slopeOf(p.along))*(p.high<=0); Stand o; o.nose=d*std::sin(tilt)+e*std::cos(tilt); const Vec down=e*std::sin(tilt)-d*std::cos(tilt); o.side=down*std::cos(roll)+y*std::sin(roll);
        o.at=p.high<=0 ? place(p.along,0,bed(p.along)+.36+c.legs) : d*(floor+(goal-floor)*up)+y_*left; return o; }
    /// The rocket and its pad: off, only what is in orbit is there.
    void flies(bool on) { flies_=on; }
    /// The pictures of its stuffs (Matter.h), by name.
    bool sheet(gfx::Device& dev, const std::string& name, const std::uint8_t* form, const std::uint8_t* look) { const int i=Matter::sheet(name); if (i<0) return false; matter_.lay(dev,i,form,look); return true; }
    bool suns(gfx::Device& dev) override { dev.waitIdle(); drop(dev); return init(dev); }

    void prepare(gfx::Device& dev, const Frame& f) override {
        flock(dev,f); lines_.clear(); if (f.body!=body_) return; shown_=false; smoky_=false; if (!can() || !flies_) return; if (!made_) make(dev);
        const double off=planet::length(f.eye-place(0,0,0)); if (off<150000) { const double h=ground(); if (std::isfinite(h) && !(std::fabs(h-level_)<.01)) { level_=h; moved_=true; } } if (!stands()) { if (off<60000) return; level_=0; }
        if (helped() && off<20000) { lay(); settle(dev,f); } now_=pose(t_); if (other()) { if (lean_ && stowed_ && off<kPlace) unstow(dev); else if (lean_ && !stowed_ && off>kPlace*1.3) stow(); if (off<20000) settle(dev,f); trace(f); if (std::min(off,planet::length(f.eye-now_.at))<kSeen) { shown_=true; present(f); } return; } if (std::min(off,planet::length(f.eye-now_.at))>kSeen) return; shown_=true; stage(f); burn(f); smoke(dev,f);
    }
    void casts(const Frame& f, Casts& out) override {
        if (f.body!=body_ || !shown_) return; const Vec p=place(0,0,0); if (moved_) { log_.again(1); moved_=false; } const double r=pad_.reach+form_.length; if (planet::length(p-f.eye)<r+8000 && log_.tell(1,f.eye,300)) out.changed.push_back({p,r});
        const bool on=parked(); if (on!=stood_) { stood_=on; out.changed.push_back({now_.at+up_*(form_.length*.5),form_.length*.7+20}); } movers(f,out.moving); log_.sweep();
    }
    void movers(const Frame& f, std::vector<Casts::Ball>& out) const override {
        if (f.body!=body_ || !shown_) return; if (!parked() && planet::length(now_.at-f.eye)<12000) out.push_back({now_.at+now_.nose*(form_.length*.5),form_.length*.7+20});
        if (winged() && t_<300) { const auto c=carried(t_); if (planet::length(c.at-f.eye)<12000) out.push_back({c.at,carrier_.span*.6+carrier_.length*.6}); }
    }
    void shadow(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || !shown_) return; dev.setPipeline(castPipe_); const bool still=parked();
        for (const auto& i:list_) { if (!((i.stands || still) ? f.column.still() : f.column.moves())) continue; const double r=i.size(); const Vec c=mid(i); if (planet::length(c-f.eye)>12000+r || r<f.column.texel || !f.column.meets(c-f.eye,r)) continue; put(dev,f,i,f.sunClip); }
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        const Air* a=air_(f.body); if (!a || !a->sheets) return; const double pixel=2*std::tan(f.camera.fovY*.5)/f.height; bool any=false;
        std::vector<Item> none; const auto fl=flocks_.find(f.body); for (const auto* list:{f.body==body_ && shown_ ? &list_ : &none,fl!=flocks_.end() ? &fl->second.items : &none}) for (const auto& i:*list) { const double r=i.size(), d=std::max(planet::length(mid(i)-f.eye)-r,.1); if (2*r/d<pixel || f.needed(mid(i),r)<1) continue; if (!any) { any=true; dev.setPipeline(pipe_); sun_(); a->bind(dev,air_at_); matter_.bind(dev,kMatter); } put(dev,f,i,{}); }
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        const Air* a=air_(f.body); if (!a || !a->sheets) return; const auto fl=flocks_.find(f.body); if (fl!=flocks_.end()) dots(dev,f,fl->second); if (f.body==body_ && !lines_.empty()) strands(dev,f,*a); if (f.body!=body_ || !shown_) { if (fl==flocks_.end() || fl->second.fires.empty()) return; }
        const Lens l=Lens::of(f); const auto turned=[&](Vec v) { const auto q=f.toSceneAxis(v); return float4{q.x,q.y,q.z,0}; }; struct { float lens[4]; float4 x, y, z; float clip[4]; } v{}; std::copy(l.wide,l.wide+4,v.lens); std::copy(l.clip,l.clip+4,v.clip); v.x=turned(l.x); v.y=turned(l.y); v.z=turned(l.z);
        const bool here=f.body==body_ && shown_; const auto smoke=[&] { if (!smoky_ || !here) return; place_.use(dev); dev.setTexture(0,march_.color()); dev.setTexture(1,march_.far()); dev.setTexture(2,f.groundDepth); a->bind(dev,3); dev.setUniforms(0,&v,sizeof v); dev.draw(3); };
        const auto blow=[&](Fire u, Vec at, Vec nose) { if (u.how.x<=0) return; const auto o=f.toSceneAxis(at-f.eye); u.at.x=o.x; u.at.y=o.y; u.at.z=o.z; const auto w=f.toSceneAxis(nose*-1.); u.way.x=w.x; u.way.y=w.y; u.way.z=w.z; flame_.use(dev); dev.setTexture(0,noise_.body()); a->bind(dev,1); dev.setUniforms(0,&v,sizeof v); dev.setUniforms(1,&u,sizeof u); dev.draw(3); }; const auto flame=[&] { if (here) blow(fire_,fireAt_,now_.nose); };
        if (fl!=flocks_.end()) for (const auto& i:fl->second.fires) blow(i.fire,i.at,i.nose); if (!here) return;
        if (planet::length(f.eye-place(0,0,40))<planet::length(f.eye-fireAt_)) { flame(); smoke(); } else { smoke(); flame(); }
    }
    double nearest(int body, Vec eye, double) override { double best=1e300; if (const auto q=flocks_.find(body); q!=flocks_.end()) for (const auto& i:q->second.items) best=std::min(best,std::max(planet::length(mid(i)-eye)-i.size(),2.)); if (body!=body_ || !shown_) return best; for (const auto& i:list_) best=std::min(best,std::max(planet::length(mid(i)-eye)-i.size(),2.)); return best; }
    double ready() const override { return !shown_ || other() || smoky_ || t_<(helped() ? 0 : kIgnite) ? 1 : .9*noise_.share(); }
    void rest(gfx::Device& dev, int body) override { if (body==body_) { if (made_) release(dev); for (auto& m:craft_) free(dev,m); for (auto& m:parts_) free(dev,m); for (auto& m:hulls_) free(dev,m); stale_=true; flocks_.clear(); } }
    void shutdown(gfx::Device& dev) override { release(dev); for (auto& m:craft_) free(dev,m); for (auto& m:parts_) free(dev,m); for (auto& m:hulls_) free(dev,m); stale_=true; flocks_.clear(); drop(dev); matter_.shutdown(dev); laid_=false; }
    std::size_t triangles() const { std::size_t n=0; for (const auto& i:list_) n+=i.form->count/3; return n; }
    std::size_t bytes() const { return bytes_; }

private:
    struct Made { gfx::BufferHandle points, index; std::uint32_t count=0; camp::V low, high, mid; double size=0; };
    struct Item { const Made* form=nullptr; Vec at, x, y, z; float frost=0, soot=0, shine=0, seed=0; bool stands=false; double grown=0; double size() const { return grown>0 ? grown : form->size; } };
    struct Block { float right[4], ahead[4], up[4], at[4], soil[4], how[4], fire[4], glow[4], clip[16]; };
    struct Cloud { float4 at, east, north, up, sun, eye, pad, wide, fire, glow, tint, way, knot[16]; };
    struct Fire { float4 at, way, how, tone, more; };
    /// Something far longer than it is wide, in the axes of the body: its middle, half its width; over: how much of that width it fills; own: light of its own.
    struct Line { std::vector<Vec> at; double wide=1, over=1; float4 tone, own; };
    static constexpr int kKnots=96;
    struct Fall { double from=0; std::vector<std::array<double,3>> way; };       // seconds after lift-off; high, along, turn, one every second

    struct Burning { Fire fire; Vec at, nose; }; static constexpr int kDots=240;
    struct Flock { std::vector<Item> items; std::vector<float4> dots; std::vector<Burning> fires; };

    bool parked() const { return helped() ? t_<-lead()-1 : t_<kArms-20; }
    /// What throws the rocket, worked out for the rocket as it is drawn.
    void thrown() {
        const auto& r=*spec_.road; const auto& w=spec_.world; const double H=rocket::flight::airScale(w), dense=w.pressure*w.molar/(8.314*w.temperature); const auto& m=rocket::weigh::kMatter[std::size_t(std::clamp(r.stuff,0,rocket::weigh::kStuffs-1))]; pad_={}; bed_={}; lift_={};
        if (winged()) { const rocket::carrier::Air a{w.gravity,dense,w.pressure,H}; carrier_=rocket::carrier::design(a,{m.strong,m.dense},{launch_.mass,form_.length,form_.width},r.high,r.speed); if (!carrier_.can) { hold_=0; return; } climb_=rocket::carrier::climb(carrier_,r.high,r.speed,r.tilt); pad_.reach=62; pad_.deck=1+carrier_.legs; }
        else { sledge_=rocket::carrier::sledge(w.gravity,r.tilt,launch_.mass,r.speed,r.length); pad_.reach=80; pad_.deck=rocket::kTubes+rocket::rides(sledge_,form_.width); } }
    /// The road lies on a smooth line over the real ground: m over the ground at its zero.
    double bed(double x) const { return bed_[0]+bed_[1]*x+bed_[2]*x*x; }
    double slopeOf(double x) const { return bed_[1]+2*bed_[2]*x; }
    double releaseHigh() const { return radius_+spec_.road->high+4.5*spec_.world.gravity+rocket::hangs(carrier_,form_.width)+std::sin(spec_.road->tilt)*form_.length/2; }
    /// Turned round the planet from the pad to where the rocket is let go.
    double ahead() const { return winged() ? (climb_.along+climb_.at(climb_.ends).speed*kDrop-form_.length/2)/radius_ : 0; }
    /// Metres from the middle of the planet at which a height of the flight that was counted is drawn.
    double drawn(double high) const { return winged() ? radius_+high : helped() ? radius_+(stands() ? level_ : 0)+bed(0)+pad_.deck+high-spec_.road->high : radius_+(stands() ? level_ : 0)+pad_.deck+high; }
    /// The rocket that is carried or pushed, and after it is let go.
    Pose let(double t) const {
        const auto& r=*spec_.road; Pose p; const auto way=[&](double angle, double tilt, double at) { const double c=std::cos(angle), s=std::sin(angle); const Vec d=up_*c+x_*s, e=x_*c-up_*s; p.nose=d*std::sin(tilt)+e*std::cos(tilt); p.side=e*std::sin(tilt)-d*std::cos(tilt); p.at=d*at; };
        const double t0=winged() ? r.tilt : std::atan(slopeOf(0)); if (t>=0) { const auto m=launch_.at(t); p.now=m; const double k=std::clamp(t/(winged() ? 7 : 4),0.,1.), q=k*k*(3-2*k); p.now.tilt=t0+(m.tilt-t0)*q; way(ahead()+m.along,p.now.tilt,drawn(m.high)); return p; }
        p.now=launch_.at(0); p.now.push=0; p.now.t=t; p.now.stage=0; const double g=spec_.world.gravity; double high=r.high;
        if (!winged()) { const double a=sledge_.pull, s=std::max(t+sledge_.seconds,0.), x=std::max(-r.length/2+.5*a*s*s,-r.length/2); p.now.speed=a*s; const double tilt=std::atan(slopeOf(x)); p.now.tilt=tilt; p.nose=up_*std::sin(tilt)+x_*std::cos(tilt); p.side=x_*std::sin(tilt)-up_*std::cos(tilt); p.at=place(x,0,bed(x))-p.side*pad_.deck; high+=x*std::sin(tilt); }
        else if (t>-kDrop) { high+=.5*g*(kDrop*kDrop-(t+kDrop)*(t+kDrop)); const double v=climb_.at(climb_.ends).speed; way(ahead()+v*t/radius_,r.tilt,radius_+high); p.now.speed=v; }
        else { const auto c=carried(t); p.nose=c.nose; p.side=c.side; p.at=c.at+c.side*rocket::hangs(carrier_,form_.width)-c.nose*(form_.length/2); const auto q=climb_.at(t+kDrop+climb_.ends); p.now.speed=q.speed; p.now.tilt=q.tilt; high=planet::length(p.at)-radius_; }
        p.now.high=high; p.now.ambient=spec_.world.pressure*std::exp(-std::max(high,0.)/rocket::flight::airScale(spec_.world)); return p; }
    /// Lays the bed anew when finer ground is known: the best smooth line, lifted until no ground stands over it.
    void lay() {
        if (!stands() || asks_++%20) return; const auto q=strip(); constexpr int n=41; double x[n], h[n]; int m=0; const double side=winged() ? carrier_.span*.6 : 3; for (int i=0;i<n;++i) { const double at=q[0]+(q[1]-q[0])*i/(n-1); double most=-1e9, sum=0; int k=0; for (double y:{-side,0.,side}) { const double g=height_(body_,planet::normalize(place(at,y,0)))-level_; if (std::isfinite(g)) { most=std::max(most,g); sum+=g; ++k; } } if (k==3) { x[m]=at; h[m++]=most; } } if (m<n*2/3) return;
        const double S=std::max(std::fabs(q[0]),std::fabs(q[1])); double a[3][4]{}; for (int i=0;i<m;++i) { const double u=x[i]/S, v[3]{1,u,u*u}; for (int j=0;j<3;++j) { for (int k=0;k<3;++k) a[j][k]+=v[j]*v[k]; a[j][3]+=v[j]*h[i]; } } for (int j=0;j<3;++j) { const double d=a[j][j]; if (std::fabs(d)<1e-9) return; for (int k=j;k<4;++k) a[j][k]/=d; for (int i=0;i<3;++i) if (i!=j) { const double e=a[i][j]; for (int k=j;k<4;++k) a[i][k]-=e*a[j][k]; } }
        std::array<double,3> b{a[0][3],a[1][3]/S,std::clamp(a[2][3]/(S*S),-2.4e-5,2.4e-5)}; if (b[2]!=a[2][3]/(S*S)) { double sx=0, sy=0, sxx=0, sxy=0; for (int i=0;i<m;++i) { const double y=h[i]-b[2]*x[i]*x[i]; sx+=x[i]; sy+=y; sxx+=x[i]*x[i]; sxy+=x[i]*y; } b[1]=(m*sxy-sx*sy)/(m*sxx-sx*sx); b[0]=(sy-b[1]*sx)/m; }
        double over=0; for (int i=0;i<m;++i) over=std::max(over,h[i]-(b[0]+b[1]*x[i]+b[2]*x[i]*x[i])); b[0]+=winged() ? std::min(over,4.) : over; double off=0; for (double u:{q[0],0.,q[1]}) off=std::max(off,std::fabs(b[0]+b[1]*u+b[2]*u*u-bed(u))); if (off>.12) { bed_=b; relaid_=true; } }
    /// Where a craft is that goes up without fire.
    Pose risen(double t) const {
        const auto m=lift_.go.at(std::max(t,0.)); Pose p; p.now={}; p.now.t=t; p.now.high=m.high; p.now.along=m.along; p.now.speed=m.speed; p.now.tilt=m.tilt; p.now.push=m.push; p.now.stage=m.part; p.now.ambient=spec_.world.pressure*std::exp(-m.high/(.85*rocket::flight::airScale(spec_.world)));
        const double c=std::cos(m.along), s=std::sin(m.along); const Vec d=up_*c+x_*s, e=x_*c-up_*s; p.nose=d*std::sin(m.tilt)+e*std::cos(m.tilt); p.side=e*std::sin(m.tilt)-d*std::cos(m.tilt); p.at=d*(radius_+(stands() ? level_ : 0)+pad_.deck+m.high); return p; }
    /// The bladder at a time: metres across and tall. It swells as the air round it thins, first sideways.
    std::array<double,2> blown(double t) const { const auto& a=lift_.go; const double h=a.at(std::max(t,0.)).high, k=std::exp(h/(.85*rocket::flight::airScale(spec_.world))/3), all=a.full/a.wide; const double round=std::log(std::max(k,1.))/std::log(all); return {a.wide*k*(.90+.10*round),a.wide*k*(1.22-.22*round)*1.28}; }
    /// Has the ground that is drawn changed under it since it was set there? A few of its places are asked in every frame, others in the next, for finer ground may come at any time and anywhere.
    bool stirred() {
        const auto& r=lift_.roots; if (sunk_.size()!=r.size() || probe_.size()!=r.size()) { probe_.assign(r.size(),NAN); asked_=0; } bool any=false; const double least=std::max(.04,planet::length(eye_-place(0,0,0))*2.5e-4);
        for (std::size_t n=std::min<std::size_t>(200,r.size());n-->0;asked_=(asked_+1)%r.size()) { const auto i=asked_; const auto& q=r[i]; const double h=height_(body_,planet::normalize(place(q.x,q.y,0)))-level_; if (std::isfinite(h) && !(std::fabs(h-probe_[i])<least)) { probe_[i]=h; any=true; } } return any;
    }
    /// What stands on the ground is set on it: anew when finer ground has come.
    void settle(gfx::Device& dev, const Frame& f) {
        auto& m=lift_.base; eye_=f.eye; if (lift_.roots.empty() || (!stirred() && !relaid_)) return; const auto bedAt=[&](double x) { return hold_ ? bed(x) : 0.; }; const bool all=relaid_; relaid_=false; if (sunk_.size()!=lift_.roots.size()) { sunk_.assign(lift_.roots.size(),0); laidLow_.clear(); for (const auto& d:lift_.drapes) laidLow_.resize(laidLow_.size()+d.to-d.from,0.f); upright_.clear(); for (const auto& p:m.points) upright_.push_back(p.z); }
        std::vector<double> now=sunk_; double most=0; for (std::size_t i=0;i<now.size();++i) { const auto& q=lift_.roots[i]; const double h=height_(body_,planet::normalize(place(q.x,q.y,0))); if (std::isfinite(h)) now[i]=std::clamp(h-level_-bedAt(q.x),-90.,60.); most=std::max(most,std::fabs(now[i]-sunk_[i])); }
        std::vector<float> low=laidLow_; std::size_t at=0; for (const auto& d:lift_.drapes) for (auto k=d.from;k<d.to;++k,++at) { const double h=height_(body_,planet::normalize(place(m.points[k].x,m.points[k].y,0))); if (std::isfinite(h)) low[at]=float(std::clamp(h-level_-bedAt(m.points[k].x),-90.,80.)); most=std::max(most,double(std::fabs(low[at]-laidLow_[at]))); }
        if (most<.02 && !all) return; if (hold_) for (std::size_t k=0;k<m.points.size();++k) m.points[k].z=float(upright_[k]+bed(m.points[k].x)); sunk_=std::move(now); laidLow_=std::move(low); at=0; for (const auto& d:lift_.drapes) for (auto k=d.from;k<d.to;++k,++at) m.points[k].z=float(upright_[k]+bedAt(m.points[k].x))+laidLow_[at];
        for (std::size_t i=0;i<sunk_.size();++i) { const auto& q=lift_.roots[i]; for (auto k=q.from;k<q.to;++k) { const double z=upright_[k], hold=q.tall>0 ? std::clamp(1-z/q.tall,0.,1.) : 1; m.points[k].z=float(z+sunk_[i]*hold+bedAt(m.points[k].x)); } }
        const auto p=m.packed(); if (base_.points.valid()) dev.destroyBuffer(base_.points); gfx::BufferDesc b; b.type=gfx::BufferType::Vertex; b.size=p.size()*sizeof(hamlet::Point); b.data=p.data(); b.label="spaceport"; base_.points=dev.createBuffer(b); moved_=true;
    }
    void present(const Frame& f) {
        list_.clear(); fire_=Fire{}; glow_=0; const Vec zero=place(0,0,0); using W=rocket::ascent::Way; if (planet::length(f.eye-zero)<kPlace && !stowed_) list_.push_back({&base_,zero,x_,y_,up_,0,0,0,1,true});
        Item i; i.form=&load_; i.seed=10; i.at=now_.at; i.z=now_.nose; i.x=now_.side; i.y=planet::cross(i.z,i.x); list_.push_back(i); fireAt_=now_.at;
        if (lift_.go.way==W::Beam) { const auto b=blown(t_); const bool on=now_.now.stage==0; Item q; q.form=&arm_; q.seed=20; const double sway=on ? .03*std::sin(t_*.35) : 0; const Vec z=planet::normalize(up_+x_*sway), x=planet::normalize(planet::cross(y_,z)); q.at=on ? now_.at+now_.nose*(lift_.length*.47) : up_*(radius_+(stands() ? level_ : 0)+pad_.deck+lift_.go.top+lift_.length*.47+std::min(t_-lift_.go.parts[0],600.)*3); q.x=x*b[0]; q.y=planet::cross(z,x)*b[0]; q.z=z*(b[1]/1.28); q.grown=std::max(b[0],b[1]); list_.push_back(q);
            if (!on && t_<lasts()) { const double r=3.2, ratio=1e5; fireAt_=now_.at-now_.nose*(lift_.length*.55); fire_.how={float(std::clamp((t_-lift_.go.parts[0])/3,0.,1.)*now_.now.push),float(r),float(r*34),.30f}; fire_.tone={.80f,.90f,1.f,.10f}; fire_.more={float(std::fmod(f.seconds,1000.)),1,float(ratio*0+400),1e6f}; fire_.at.w=float(r); fire_.way.w=0; glow_=fire_.how.x*.5; } }
    }
    /// What is seen of it from afar: the thread, the tubes, the beam.
    void trace(const Frame& f) {
        using W=rocket::ascent::Way; const auto& g=lift_.go; const double base=radius_+(stands() ? level_ : 0), far=planet::length(f.eye); const auto c=[](const rocket::Colour& k, double o) { return float4{float(k.r*o),float(k.g*o),float(k.b*o),0}; };
        if (g.way==W::Thread) { Line l; const double z0=planet::length(f.eye-place(0,0,0))>500 ? 335 : lift_.near-40, k=std::log(g.top/z0)/(kKnots-1); for (int i=0;i<kKnots;++i) l.at.push_back(up_*(base+z0*std::exp(k*i))); l.wide=lift_.rope; l.tone=c(rocket::mix(taste_.hull,taste_.second,.3),1.3); lines_.push_back(l); }
        else if (g.way==W::River) { const auto& b=lift_.belt; const double all=2*b.rise+b.level, x0=planet::length(f.eye-place(0,0,0))>900 ? 90 : lift_.near-30; for (int s:{-1,1}) { Line l; for (int i=0;i<kKnots;++i) { const double q=double(i)/(kKnots-1), x=x0+(all-x0)*(.35*q*q*q*q+.65*q*q), a=x/radius_; l.at.push_back((up_*std::cos(a)+x_*std::sin(a))*(base+b.high(x)+3)+y_*(s*lift_.apart/2)); } l.wide=lift_.rope; l.tone=c(rocket::mix(taste_.second,{.36,.26,.19,1},.6),1.2); l.own=c(taste_.glow,.05); lines_.push_back(l); } }
        else if (g.way==W::Beam && g.parts.size()>1 && t_>g.parts[0]-20 && t_<g.parts[1] && far<radius_*3) { const double on=std::clamp((t_-g.parts[0]+20)/18,0.,1.)*std::clamp((g.parts[1]-t_)/3,0.,1.), H=.85*rocket::flight::airScale(spec_.world), rho=spec_.world.pressure*spec_.world.molar/(8.314*spec_.world.temperature); const Vec to=now_.at-now_.nose*(lift_.length*.4);
            for (std::size_t i=0;i<lift_.lights.size();++i) { const auto& p=lift_.lights[i]; const Vec from=place(p.x,p.y,p.z); Line l; for (int j=0;j<kKnots;++j) { const double q=std::pow(double(j)/(kKnots-1),2.4); l.at.push_back(from+(to-from)*q); } l.wide=2.6; l.over=0; l.tone={float(H),float(base),0,0}; l.own=c(taste_.glow,on*rho*.10); lines_.push_back(l); } }
    }
    void strands(gfx::Device& dev, const Frame& f, const Air& a) {
        const double pixel=2*std::tan(f.camera.fovY*.5)/f.height; bool any=false; const auto clip=f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view(); for (const auto& l:lines_) { struct { float clip[16], how[4]; float4 tone, own, at[kKnots], side[kKnots]; } u{}; std::memcpy(u.clip,clip.m,64); const int n=int(l.at.size()); if (n<2 || n>kKnots) continue; if (!any) { any=true; dev.setPipeline(linePipe_); a.bind(dev,0); }
            for (int i=0;i<n;++i) { const Vec d=planet::normalize(l.at[std::size_t(std::min(i+1,n-1))]-l.at[std::size_t(std::max(i-1,0))]), to=f.eye-l.at[std::size_t(i)]; const double away=std::max(planet::length(to),1.), least=.62*pixel*away, w=std::max(l.wide,least); Vec s=planet::cross(d,to); const double q=planet::length(s); s=q>1e-6 ? s*(1/q) : f.toBodyAxis({1,0,0}); const auto p=f.toScene(l.at[std::size_t(i)]), e=f.toSceneAxis(s); u.at[i]={p.x,p.y,p.z,float(w/f.unit)}; u.side[i]={e.x,e.y,e.z,float(l.wide/w)}; }
            u.how[0]=float(f.unit); u.how[1]=float(n-1); u.how[2]=float(l.over); u.how[3]=float(std::fmod(f.seconds,1000.)); u.tone=l.tone; u.own=l.own; dev.setUniforms(0,&u,sizeof u); dev.draw(std::uint32_t((n-1)*6)); }
    }

    bool broken(gfx::Device& dev, const char* what) { error_=std::string(what)+": "+std::string(dev.lastError()); return false; }
    Vec mid(const Item& i) const { const auto& m=i.form->mid; return i.at+i.x*m.x+i.y*m.y+i.z*m.z; }
    /// Stages that have done their work fall as stones do, slowed by the air.
    void fall() {
        const auto& w=spec_.world; const double mu=w.gravity*w.radius*w.radius, spin=w.day>0 ? 2*planet::kPi/w.day : 0, H=rocket::flight::airScale(w), dense=w.pressure*w.molar/(8.314*w.temperature);
        for (std::size_t k=0;k<launch_.parted.size();++k) { Fall q; q.from=launch_.parted[k]; const auto a=launch_.at(q.from-1), b=launch_.at(q.from); double r=w.radius+b.high, t=b.along, vr=b.high-a.high, va=(b.along-a.along)*r+spin*r, turn=0; const auto& s=launch_.stages[k]; const double drag=.5*dense*.9*s.length*s.width/std::max(s.dry,1.);
            for (int i=0;i<2400 && r>=w.radius-5;++i) { q.way.push_back({r-w.radius,t,turn}); for (int j=0;j<4;++j) { const double u=va-spin*r, v=std::sqrt(u*u+vr*vr), c=std::min(drag*std::exp(-std::max(r-w.radius,0.)/H)*v*(w.pressure>0),3.); vr+=(-mu/(r*r)+va*va/r-c*vr)*.25; va+=(-va*vr/r-c*u)*.25; r+=vr*.25; t+=u/r*.25; turn+=.02; } } falls_.push_back(std::move(q)); }
    }
    Made load(gfx::Device& dev, hamlet::Mesh& m) {
        Made o; const auto p=m.packed(); gfx::BufferDesc b; b.type=gfx::BufferType::Vertex; b.size=p.size()*sizeof(hamlet::Point); b.data=p.data(); b.label="spaceport"; o.points=dev.createBuffer(b); bytes_+=b.size; b.type=gfx::BufferType::Index; b.size=m.index.size()*4; b.data=m.index.data(); o.index=dev.createBuffer(b); bytes_+=b.size; o.count=std::uint32_t(m.index.size());
        o.low=m.low; o.high=m.high; o.mid=(m.low+m.high)*.5; const auto h=(m.high-m.low)*.5; o.size=std::sqrt(camp::dot(h,h)); return o;
    }
    /// Half of a nose, what lies on the side g of its middle.
    static hamlet::Mesh half(const hamlet::Mesh& m, int g) { hamlet::Mesh o=m; o.settle(); o.index.clear(); for (std::size_t i=0;i+2<m.index.size();i+=3) { double x=0; for (int k=0;k<3;++k) x+=m.points[m.index[i+std::size_t(k)]].x; if (x*g>0) for (int k=0;k<3;++k) o.index.push_back(m.index[i+std::size_t(k)]); } return o; }
    void make(gfx::Device& dev) {
        made_=true; bytes_=0; stages_.clear(); if (other()) { if (!stowed_) base_=load(dev,lift_.base); load_=load(dev,lift_.craft); if (!lift_.bladder.index.empty()) arm_=load(dev,lift_.bladder); return; } for (auto& s:form_.stages) stages_.push_back(load(dev,s.mesh)); for (int g:{0,1}) { auto h=half(form_.top.mesh,g ? 1 : -1); nose_[g]=load(dev,h); } if (hold_) { lift_.base={}; lift_.roots.clear(); lift_.drapes.clear(); sunk_.clear(); if (winged()) rocket::field(lift_,taste_,wear_,carrier_,strip()[0],strip()[1]); else rocket::tubes(lift_,taste_,wear_,sledge_,spec_.road->length,form_.width,form_.length); base_=load(dev,lift_.base); auto m=winged() ? rocket::carried(wear_,carrier_,form_.width,form_.length) : rocket::sledge(taste_,sledge_,form_.width,form_.length); arm_=load(dev,m); if (winged()) for (int g:{0,1}) { auto l=rocket::legs(wear_,carrier_,form_.width,g); legs_[g]=load(dev,l); } relaid_=true; } else { base_=load(dev,pad_.mesh); arm_=load(dev,pad_.arm); } auto sat=rocket::satellite(taste_,spec_.load<1 ? 0 : 1,std::min(form_.width*.8,3.5)); load_=load(dev,sat);
    }
    static void free(gfx::Device& dev, Made& m) { for (auto* b:{&m.points,&m.index}) if (b->valid()) dev.destroyBuffer(*b); m=Made{}; }
    void release(gfx::Device& dev) { const auto go=[&](Made& m) { free(dev,m); }; for (auto& s:stages_) go(s); stages_.clear(); for (auto* m:{&nose_[0],&nose_[1],&legs_[0],&legs_[1],&base_,&arm_,&load_}) go(*m); list_.clear(); made_=false; bytes_=0; }
    void drop(gfx::Device& dev) { for (auto* p:{&pipe_,&castPipe_,&dotPipe_,&linePipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto* s:{&shader_,&cast_,&dot_,&line_}) { if (s->valid()) dev.destroyShader(*s); *s={}; } noise_.shutdown(dev); march_.shutdown(dev); place_.shutdown(dev); flame_.shutdown(dev); }

    /// The satellites, the station and the ships that are told from this body.
    void flock(gfx::Device& dev, const Frame& f) {
        flocks_.erase(f.body); if (!into_ || body_<0) return; Flock o; const double jd=f.julianDay, R=f.radius; const Vec sun=planet::normalize(f.toBodyAxis(f.sun)); const double pixel=2*std::tan(f.camera.fovY*.5)/f.height;
        if (aged_) { for (auto& m:craft_) free(dev,m); for (auto& m:parts_) free(dev,m); aged_=false; } enum { kBall, kLong, kDish, kWheel, kNear, kFar, kWing, kWingNear, kOff, kMine=kOff+4, kRaised };      // kOff: the same four as they look from far away
        const auto grown=[&](int k) { k-=k>=kOff ? kOff-kNear : 0; return k==kFar || k==kWing ? 0 : 1; }; const auto made=[&](int k) { return k>=kNear && k!=kMine && std::size_t(grown(k))<built_.size(); }; const auto along_=[&](int k) { return made(k) ? rocket::span(built_[std::size_t(grown(k))])*2 : kShip; }; const auto form=[&](int k) -> const Made& { auto& m=craft_[std::size_t(k)]; if (!m.points.valid()) { auto mesh=k==kBall && first_.ball>0 ? rocket::firstborn(taste_,first_) : k<=kDish ? rocket::satellite(taste_,k,k ? 2.6 : 1.) : k==kWheel ? rocket::station(taste_,wide_) : k==kMine ? rocket::mined(taste_,mine_,tall_) : made(k) ? rocket::grown(taste_,built_[std::size_t(grown(k))],tall_,(k-kNear)%4>=2 ? 2 : 1,k>=kOff) : rocket::ship(taste_,kShip,k==kFar); m=load(dev,mesh); } return m; };
        const auto add=[&](int k, Vec at, Vec x, Vec y, Vec z, double seen, float seed) { const double far=planet::length(at-f.eye), size=k==kBall && first_.ball>0 ? first_.ball+first_.rod : k<=kDish ? 3 : k==kWheel ? wide_ : along_(k)/2; if (far>seen) return false; const double along=planet::dot(at,sun), off=planet::length(at-sun*along); const bool lit=along>0 || off>R;
            if (size*2/std::max(far-size,1.)>pixel*1.2) { Item i; i.form=&form(made(k) && far>size*.9 ? k+kOff-kNear : k); i.at=at-(k>=kNear && !made(k) ? z*(along_(k)/2) : Vec{}); i.x=x; i.y=y; i.z=z; i.seed=seed; o.items.push_back(i); }
            else if (o.dots.size()<std::size_t(kDots)) { const auto p=f.toScene(at); const double fade=std::min(1.,(seen-far)/(seen*.3)); o.dots.push_back({p.x,p.y,p.z,float((lit ? 1 : k==kWheel ? .25 : 0)*fade*(k<=kDish ? .55 : 1.1))}); } return true; };
        // One that the model has made: its body, what of it goes round, and its sheets, which follow the star. side: across the light, in the plane of z.
        const auto whole=[&](const rocket::Hull& h, std::size_t slot, Vec at, Vec z, double angle, double folk, float seed) { const Vec across=planet::cross(z,std::fabs(planet::dot(z,sun))<.98 ? sun : planet::normalize(at+z*(R*.3))), side=planet::normalize(across), x=planet::cross(side,z); const double size=rocket::span(h), far=planet::length(at-f.eye); const bool off=far>size*(h.spin>0 ? .9 : 6);
            const auto put=[&](int part, Vec a, Vec b, Vec c, Vec p) { auto& m=parts_[slot+(off ? 3 : 0)+std::size_t(part==2 ? 2 : part==4 ? 1 : 0)]; if (!m.points.valid()) { auto mesh=rocket::grown(taste_,h,folk,part,off); if (mesh.index.empty()) return; m=load(dev,mesh); } Item i; i.form=&m; i.at=p; i.x=a; i.y=b; i.z=c; i.seed=seed; o.items.push_back(i); };
            if (h.spin>0) { put(3,x,side,z,at); put(4,x*std::cos(angle)+side*std::sin(angle),side*std::cos(angle)-x*std::sin(angle),z,at); } else put(1,x,side,z,at); if (!h.sheets.empty()) { const Vec wx=planet::cross(side,sun); put(2,wx,side,planet::cross(wx,side),at+z*h.boom); } };
        const auto near=[&](Vec at, double size) { const double far=planet::length(at-f.eye); return size*2/std::max(far-size,1.)>pixel*1.2; };
        if (f.body==body_) { for (std::size_t i=0;i<round_.size();++i) { const auto q=seen(0,int(i),jd); const Vec up=planet::normalize(q.at), y=planet::cross(up,q.nose); if (const std::size_t e=i%3 ? 1 : 0; i>0 && e<eyes_.size() && near(q.at,rocket::span(eyes_[e]))) { whole(eyes_[e],6+e*6,q.at,up,0,.1,float(50+i)); continue; } add(i==0 ? kBall : i%3 ? kLong : kDish,q.at,y,q.nose*-1.,up,R*7,float(50+i)); }
            if (reach_.station) { const auto q=seen(1,0,jd); const Vec up=planet::normalize(q.at), z=planet::normalize(planet::cross(up,q.nose)), x0=q.nose, y0=planet::cross(z,x0); if (dwelt_.can && near(q.at,wide_)) whole(dwelt_,0,q.at,z,std::fmod(.314*std::remainder(jd-2451545,1.)*86400,2*planet::kPi),tall_,49); else { const double rate=std::sqrt(.35*spec_.world.gravity/wide_), a=std::fmod(rate*std::remainder(jd-2451545,1.)*86400,2*planet::kPi); add(kWheel,q.at,x0*std::cos(a)+y0*std::sin(a),y0*std::cos(a)-x0*std::sin(a),z,R*30,49); } } }
        // What waits there for its folk: as many as they need to leave all at once, each where the station keeps still.
        sun_at_=sun; if (f.body==body_ && reach_.station && ferries()) { const auto q=seen(1,0,jd); if (near(q.at,wide_)) { const auto ax=still(q.at,q.nose,sun); const auto by=[&](rocket::shape::V v) { return ax[0]*v.x+ax[1]*v.y+ax[2]*v.z; }; const auto part=[&](std::size_t slot, auto build) -> const Made& { auto& m=parts_[slot]; if (!m.points.valid()) { auto mesh=build(); m=load(dev,mesh); } return m; };
            const double reach=ferry_.length(), way=planet::length(q.at-f.eye); if (near(q.at,reach)) { const bool off=way>wide_*2+60; Item i; i.form=&part(off ? 27 : 26,[&] { return rocket::necked(taste_,quay_,ferry_,tall_,off); }); i.at=q.at; i.x=ax[0]; i.y=ax[1]; i.z=ax[2]; i.seed=49; o.items.push_back(i);
                for (std::size_t k=0;k+1<quay_.berths.size();++k) { const auto& b=quay_.berths[k]; Item c; c.at=q.at+by(b.at); const bool away=planet::length(c.at-f.eye)>reach*9; c.form=&part(away ? 25 : 24,[&] { return rocket::ferried(taste_,ferry_,tall_,away); }); c.z=by(b.out); c.x=planet::normalize(planet::cross(std::fabs(planet::dot(c.z,ax[2]))<.9 ? ax[2] : ax[0],c.z)); c.y=planet::cross(c.z,c.x); c.seed=float(90+k); o.items.push_back(c); }
                const auto go=seen(6,0,jd); Item c; c.at=go.at-go.nose*(reach*.5); const bool away=planet::length(go.at-f.eye)>go.size*12; c.form=&part(away ? 29 : 28,[&] { return rocket::ferried(taste_,ferry_,tall_,away,false); }); c.z=go.nose; c.x=planet::normalize(planet::cross(planet::normalize(go.at),c.z)); c.y=planet::cross(c.z,c.x); c.seed=89; o.items.push_back(c); } } }
        if (f.body==body_ && farOn_ && far_.can) { const auto q=seen(5,0,jd); if (near(q.at,q.size)) whole(far_,18,q.at,q.nose,std::fmod(std::min(.314,std::sqrt(.4*spec_.world.gravity/std::max(far_.spin,1.)))*std::remainder(jd-2451545,1.)*86400,2*planet::kPi),tall_,53); }
        if (f.body==body_ && raising() && reach_.station) { const auto q=seen(4,0,jd); const int n=come(jd); auto& m=craft_[kRaised]; const double far=planet::length(q.at-f.eye); if (q.size*2/std::max(far-q.size,1.)>pixel*1.5) { if (!m.points.valid() || raisedAt_!=n) { free(dev,m); auto mesh=rocket::raising(taste_,built_[built_.size()>1],tall_,double(n)/flights_); m=load(dev,mesh); raisedAt_=n; }
                Item i; i.form=&m; i.at=q.at; i.z=q.nose; i.y=planet::normalize(planet::cross(sun-i.z*planet::dot(sun,i.z),i.z)); i.x=planet::cross(i.y,i.z); i.seed=61; o.items.push_back(i); }
            else if (far<R*30 && o.dots.size()<std::size_t(kDots)) { const auto p=f.toScene(q.at); const double along=planet::dot(q.at,sun); if (along>0 || planet::length(q.at-sun*along)>R) o.dots.push_back({p.x,p.y,p.z,.8f}); } }
        if (f.body==body_ && mine_.can) { const auto q=seen(3,0,jd); const double far=planet::length(q.at-f.eye), wide=rocket::gathered(taste_,mine_); if (wide*2/std::max(far-wide,1.)>pixel*1.5) { Item i; i.form=&form(kMine); i.at=q.at; i.z=sun; i.x=planet::normalize(planet::cross(std::fabs(planet::dot(q.nose,sun))<.95 ? q.nose : planet::normalize(q.at),sun)); i.y=planet::cross(i.z,i.x); i.seed=70; o.items.push_back(i); }
            else if (far<R*400 && o.dots.size()<std::size_t(kDots)) { const auto p=f.toScene(q.at); o.dots.push_back({p.x,p.y,p.z,.9f}); } }
        for (int i=0;i<ships();++i) { const auto q=seen(2,i,jd); if (q.body!=f.body) continue; const Vec side=planet::normalize(planet::cross(q.nose,std::fabs(planet::dot(q.nose,sun))<.98 ? sun : planet::normalize(q.at))), x=planet::cross(side,q.nose); const bool far=ships_[std::size_t(i)].planet; const int body=far ? kFar : kNear; const bool turned=made(body); const std::size_t before=o.items.size(); const bool there=add(far ? kFar : kNear,q.at,turned ? x : side,turned ? side : x*-1.,q.nose,R*400,float(60+i));
            if (turned && o.items.size()>before && !built_[std::size_t(grown(body))].sheets.empty()) { Item w; const int wing=far ? kWing : kWingNear; w.form=&form(planet::length(q.at-f.eye)>rocket::span(built_[std::size_t(grown(body))])*.9 ? wing+kOff-kNear : wing); w.at=q.at+q.nose*built_[std::size_t(grown(body))].boom; w.x=planet::cross(side,sun); w.y=side; w.z=planet::cross(w.x,w.y); w.seed=float(60+i); o.items.push_back(w); }      // its skins turn about their booms to the star
            if (!there || q.where.burns<=0 || !built_.empty()) continue;
            Burning b; b.at=q.at-q.nose*(kShip/2); b.nose=q.nose; const float r=float(kShip*.075*.45); b.fire.how={float(q.where.burns),r*2.4f,r*40,.36f}; b.fire.tone={.62f,.60f,1.f,.03f}; b.fire.more={float(std::fmod(f.seconds,1000.)),3,900,1e6f}; b.fire.at.w=r; b.fire.way.w=r*1.38f; if (planet::length(b.at-f.eye)<4e5) o.fires.push_back(b); }
        if (f.body==body_ && !berths_.empty()) { if (stale_) { for (auto& m:hulls_) free(dev,m); hulls_.assign(built_.size(),{}); stale_=false; }
            for (const auto& b:berths_) { if (b.hull<0 || b.hull>=int(hulls_.size())) continue; auto& m=hulls_[std::size_t(b.hull)]; if (!m.points.valid()) { auto mesh=rocket::grown(taste_,built_[std::size_t(b.hull)],tall_); m=load(dev,mesh); } Item i; i.form=&m; i.z=b.nose; i.x=b.side; i.y=planet::cross(i.z,i.x); i.at=b.at; i.seed=float(80+b.hull); o.items.push_back(i); } }
        if (!o.items.empty() || !o.dots.empty()) flocks_[f.body]=std::move(o);
    }
    void dots(gfx::Device& dev, const Frame& f, const Flock& o) {
        if (o.dots.empty()) return; struct { float clip[16]; float how[4]; float4 at[kDots]; } u{}; const auto clip=f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view(); std::memcpy(u.clip,clip.m,64); const double size=Dot::size(f.height)*2.6; u.how[0]=float(size/f.width); u.how[1]=float(size/f.height); std::copy(o.dots.begin(),o.dots.end(),u.at); dev.setPipeline(dotPipe_); dev.setUniforms(0,&u,sizeof u); dev.draw(std::uint32_t(o.dots.size()*6));
    }

    /// How high its floor lies: over the middle, and not under what rises round it.
    double ground() const { const double h=height_(body_,up_); if (!std::isfinite(h)) return h; std::array<double,12> q; for (int i=0;i<12;++i) { const double a=i*planet::kPi/6, r=pad_.reach*.36; q[std::size_t(i)]=height_(body_,planet::normalize(up_*radius_+x_*(r*std::cos(a))+y_*(r*std::sin(a)))); if (!std::isfinite(q[std::size_t(i)])) q[std::size_t(i)]=h; } std::sort(q.begin(),q.end()); return std::clamp((q[8]+q[9])/2,h,h+8); }
    /// What there is to draw at this moment, and where.
    void stage(const Frame&) {
        list_.clear(); const Vec ground=place(0,0,0); list_.push_back({&base_,ground,x_,y_,up_,0,0,0,1,true});
        const double away=std::clamp((t_-kArms)/5,0.,1.), swing=away*away*(3-2*away)*1.45; for (std::size_t i=0;i<pad_.arms.size();++i) { const int g=i&1 ? 1 : -1; const double c=std::cos(swing), s=std::sin(swing)*g; list_.push_back({&arm_,ground+y_*pad_.tower*.92+x_*(g*1.2)+up_*pad_.arms[i],x_*c+y_*s,y_*c-x_*s,up_,0,0,0,float(i+2),away<=0}); }
        const auto cold=float(t_<0 ? 1 : std::clamp(1-t_/70,0.,1.)); const auto axes=[&](const Pose& p, Item& i) { i.z=p.nose; i.x=p.side; i.y=planet::cross(i.z,i.x); };
        const int now=t_<=0 ? 0 : now_.now.stage; for (int k=0;k<int(stages_.size());++k) { Item i; i.form=&stages_[std::size_t(k)]; i.seed=float(10+k); i.frost=cold; const auto& part=form_.stages[std::size_t(k)];
            const bool off=k<int(falls_.size()) && t_>=falls_[std::size_t(k)].from; i.soot=float(k==0 ? std::clamp(t_/60,0.,1.) : 0);
            if (!off) { axes(now_,i); i.at=now_.at+now_.nose*(part.foot-foot()); if (k<now) continue; }
            else { const auto& q=falls_[std::size_t(k)]; const double s=t_-q.from, A=ahead(); const auto n=std::size_t(s); if (n+1>=q.way.size()) continue; const double w=s-double(n); const auto &a=q.way[n], &b=q.way[n+1]; const auto m=[&](int j) { return a[std::size_t(j)]+(b[std::size_t(j)]-a[std::size_t(j)])*w; }; const Pose p0=pose(q.from); const double al=m(1), turn=-m(2)*s/(s+25); const Vec d=up_*std::cos(al+A)+x_*std::sin(al+A), e=x_*std::cos(al+A)-up_*std::sin(al+A);
                const double tilt=p0.now.tilt+turn; i.z=d*std::sin(tilt)+e*std::cos(tilt); i.x=e*std::sin(tilt)-d*std::cos(tilt); i.y=planet::cross(i.z,i.x); i.soot=1; const Vec at=d*drawn(m(0)); i.at=at-i.z*(std::min(1.2*s*s,14*s)); }      // small motors pull it back
            list_.push_back(i); }
        if (winged() && t_<900) { const auto c=carried(t_); Item i; i.form=&arm_; i.seed=20; i.at=c.at; i.z=c.nose; i.x=c.side; i.y=planet::cross(i.z,i.x); list_.push_back(i);
            const double up=std::clamp((t_+kDrop+climb_.ends-4)/7,0.,1.), fold=up*up*(3-2*up)*1.52; for (int g:{0,1}) { const auto h=rocket::hinge(carrier_,g); const double C=std::cos(fold), S=std::sin(fold)*(g ? -1 : 1); Item l=i; l.form=&legs_[g]; l.at=c.at+c.side*h.x+c.nose*h.z; l.x=c.side*C-c.nose*S; l.z=c.nose*C+c.side*S; list_.push_back(l); } }
        else if (hold_==1) { const double a=sledge_.pull, L=spec_.road->length/2, x=t_<=0 ? 0 : std::min(spec_.road->speed*t_-.5*a*std::min(t_,sledge_.seconds)*std::min(t_,sledge_.seconds)-std::max(t_-sledge_.seconds,0.)*spec_.road->speed,L); Item i; i.form=&arm_; i.seed=20; if (t_<=0) { axes(now_,i); i.at=now_.at; } else { const double tilt=std::atan(slopeOf(x)); i.z=up_*std::sin(tilt)+x_*std::cos(tilt); i.x=x_*std::sin(tilt)-up_*std::cos(tilt); i.y=planet::cross(i.z,i.x); i.at=place(x,0,bed(x))-i.x*pad_.deck; } list_.push_back(i); }
        // The nose parts where there is no air left to press on what it hides.
        const double open=opens(), s=t_-open; const Vec top=now_.at+now_.nose*(form_.top.foot-foot()); for (int g:{0,1}) { Item i; i.form=&nose_[g]; i.seed=30; axes(now_,i); i.at=top; if (s>0) { if (s>90) continue; const double a=(g ? 1 : -1)*std::min(s*.35,40.); const Vec z=i.z*std::cos(a)+i.x*std::sin(a), x=i.x*std::cos(a)-i.z*std::sin(a); i.at=top+i.x*((g ? 1 : -1)*(form_.width*.1+s*4))-i.z*(s*s*2.2); i.z=z; i.x=x; } list_.push_back(i); }
        if (s>0) { Item i; i.form=&load_; i.seed=40; axes(now_,i); i.at=top+i.z*(form_.width*.5+load_.size*.45+std::max(t_-launch_.way.back().t-20,0.)*.6); list_.push_back(i); }
    }
    double opens() const { double t=launch_.parted.empty() ? launch_.way.back().t*.6 : launch_.parted[0]+8; while (t<launch_.way.back().t-20 && launch_.at(t).ambient>2) t+=2; return t; }
    double foot() const { return 0; }
    int bells() const { return form_.stages[std::size_t(std::max(now_.now.stage,0))].bells; }

    void burn(const Frame& f) {
        const auto& m=now_.now; fire_=Fire{}; const int k=std::max(m.stage,0); const auto& s=launch_.stages[std::size_t(k)]; const auto& part=form_.stages[std::size_t(k)]; fireAt_=now_.at+now_.nose*(part.foot-foot()); double push=helped() && t_<1 ? std::clamp(t_/.8,0.,1.) : t_<kIgnite ? 0 : t_<0 ? std::clamp((t_-kIgnite)/1.6,0.,1.) : t_>=launch_.way.back().t ? 0 : m.push; const double r=part.ring+part.bell, ambient=std::max(t_<=0 ? spec_.world.pressure : m.ambient,.01), ratio=s.exit/ambient;
        // Where the engine's gas presses as much as the air the flame stays a column; higher up it opens like a fan and grows pale.
        const double spread=std::clamp(.028+.16*std::log10(std::max(ratio,1.)),.028,.46), pale=1/(1+std::pow(std::max(ratio,1.),.5)*.5); const auto b=rocket::flight::burn(s.fuel); double lengthy=r*(16+9*std::log10(std::max(ratio,.5)+.5)); static constexpr float tone[5][4]{{1,.62,.30,1.5f},{1,.50,.17,1},{.40,.46,1,.30f},{.55,.50,.95f,.16f},{1,.62,.36f,.46f}}; const auto* c=tone[int(s.fuel)]; (void)b;
        const double high=planet::length(fireAt_)-planet::length(place(0,0,0)); fire_.how={float(push),float(r),float(lengthy),float(spread)}; fire_.tone={c[0],c[1],c[2],float(c[3]*pale)}; fire_.more={float(std::fmod(f.seconds,1000.)),float(part.bells),float(std::clamp(ratio,.05,1e4)),float(high)}; fire_.at.w=float(part.bell); fire_.way.w=float(part.ring);
        glow_=push*c[3]*(k ? .4 : 1); }

    void smoke(gfx::Device& dev, const Frame& f) {
        const Air* air=air_(body_); const auto& w=spec_.world; if (!air || !air->sheets || t_<(helped() ? .05 : kIgnite) || w.pressure<=300 || t_>1500) { fresh_=true; return; } if (!noise_.step(dev,instant_ ? 1<<20 : 6) || !march_.ready(dev) || !place_.ready(dev)) return;
        const double A=ahead(), h0=helped() ? launch_.start.high : 0, deck=helped() ? 0 : pad_.deck; const Vec X=x_*std::cos(A)-up_*std::sin(A), U=up_*std::cos(A)+x_*std::sin(A), zero=helped() ? U*drawn(h0) : place(0,0,0), to=f.eye-zero; if (planet::length(to)>400000) return; Cloud u{}; const double H=rocket::flight::airScale(w), high=now_.now.high-h0, L=form_.length, R=form_.width/2, t=t_-kIgnite;
        u.at={float(planet::dot(to,X)),float(planet::dot(to,y_)),float(planet::dot(to,U)),float(std::fmod(f.seconds,3600.))}; u.east=pack(X); u.north=pack(y_); u.up=pack(U); u.sun=pack(planet::normalize(f.toBodyAxis(f.sun))); u.eye=pack(f.eye);
        // The cloud at the pad: thrown out along the trench, then it rises, spreads and thins out.
        const double fed=std::clamp(t/3.,0.,1.), S=(R*5+5)*1.5, grow=1-std::exp(-t/9), out=S*.9+L*1.25*grow, size=(L*.16+R*1.5)*fed+L*.62*grow+std::pow(t,.75)*1.1, tall=(L*.10+R)*fed+L*.42*grow+std::pow(t,.8)*1.3; const double thin=std::exp(-std::max(t-14,0.)/60);
        u.pad={float(out),float(size),float(size*.92),float(tall)}; u.wide={float(winged() ? 0 : fed*thin*7/size*(helped() ? .6 : 1)),float(std::max(t-2,0.)*1.6),float(std::max(t-2,0.)*.7),float(t)};
        // The way it went up. Knots stand closer near the ground: height = top (i/15)^2.
        const auto& s=launch_.stages[0]; const double burnt=fire_.how.z*.45, top=t_>0 ? std::min(std::max(high+deck-burnt,1.),std::min(H*5.2,launch_.orbit*.8)) : 0; static constexpr double thick[]{4.5,2.0,1.0,.9,1.1};
        std::size_t j=0; for (int i=0;i<16;++i) { const double z=top*i*i/225., h=std::max(z-deck,0.)+h0; while (j+1<launch_.way.size() && launch_.way[j+1].high<h) ++j; const auto &a=launch_.way[j], &b=launch_.way[std::min(j+1,launch_.way.size()-1)]; const double k=b.high>a.high ? std::clamp((h-a.high)/(b.high-a.high),0.,1.) : 0, when=a.t+(b.t-a.t)*k, along=(a.along+(b.along-a.along)*k)*radius_, speed=std::max(a.speed+(b.speed-a.speed)*k,25.), age=std::max(t_-when,0.);
            const double wind=2+13*std::min((z+h0)/H,1.6), turn=.4+1.3*z/H+taste_.seed%6, wide=R*2.2+std::min(age,900.)*.25+2.1*std::pow(age,.72)*(1+z/H*.8); const double ice=std::exp(-std::pow(((z+h0)/H-1.25)/.28,2.))*1.6, tau=(thick[int(s.fuel)]*std::pow(260/speed,.35)*std::exp(-(z+h0)/H*.22)+ice)*std::exp(-age/(s.fuel==rocket::flight::Fuel::Powder ? 420 : 160));
            u.knot[i]={float(along+wind*age*std::cos(turn)),float(wind*age*std::sin(turn)),float(wide),float(tau/(2*wide))}; }
        u.way={float(top),float(top>1 ? 1/top : 0),float(R*2.2),float(planet::length(f.eye))}; const Vec fire=fireAt_-now_.nose*(fire_.how.z*.18)-zero; u.fire={float(planet::dot(fire,X)),float(planet::dot(fire,y_)),float(planet::dot(fire,U)),float(R*3)}; const float g=float(glow_*R*R*fed*90); u.glow={fire_.tone.x*g,fire_.tone.y*g,fire_.tone.z*g,float(R*R*6)};
        const bool steam=spec_.wet; u.tint={steam ? .93f : .35f+spec_.soil[0]*1.1f,steam ? .93f : .33f+spec_.soil[1]*1.1f,steam ? .93f : .30f+spec_.soil[2]*1.1f,s.fuel==rocket::flight::Fuel::Oil ? .55f : .90f};
        const Lens lens=Lens::of(f); VolumePass::Shot q; q.lens=lens; q.move=fresh_ ? Vec{} : f.eye-was_; q.reset=fresh_; const double part=lean_ ? 3 : 2; q.width=std::max(2,int(f.width/part)); q.height=std::max(2,int(f.height/part)); q.steps=lean_ ? 40 : 84; q.most=t<30 ? .75f : .9f;
        for (int i=instant_ ? 12 : 1;i>0;--i) { smoky_=march_.draw(dev,noise_,q,[&] { dev.setTexture(1,f.groundDepth); air->bind(dev,2); dev.setUniforms(1,&u,sizeof u); }); q.move={}; q.reset=false; } was_=f.eye; fresh_=false;
    }

    void put(gfx::Device& dev, const Frame& f, const Item& i, const aiverse::render::mat4& clip) {
        if (!i.form->points.valid()) return; Block b{}; const auto set=[&](float* o, Vec v) { const auto q=f.toSceneAxis(v); o[0]=float(q.x/f.unit); o[1]=float(q.y/f.unit); o[2]=float(q.z/f.unit); }; const auto o=f.toScene(i.at); set(b.right,i.x); set(b.ahead,i.y); set(b.up,i.z); b.at[0]=o.x; b.at[1]=o.y; b.at[2]=o.z; b.at[3]=float(f.unit);
        std::copy(spec_.soil,spec_.soil+3,b.soil); b.soil[3]=i.stands && i.form==&base_ ? 1.f : 0.f; b.how[0]=float(2*std::tan(f.camera.fovY*.5)/f.height); b.how[1]=i.frost; b.how[2]=i.soot; b.how[3]=i.seed; const auto p=f.toScene(fireAt_-now_.nose*(fire_.how.z*.18)); b.fire[0]=p.x; b.fire[1]=p.y; b.fire[2]=p.z; const double r=form_.width/2; b.fire[3]=float(r*3); const float g=float(glow_*r*r*60); b.glow[0]=fire_.tone.x*g; b.glow[1]=fire_.tone.y*g; b.glow[2]=fire_.tone.z*g; if (i.soot<0) { const auto& k=taste_.glow; const float e=.8f; b.glow[0]=float(k.r*k.r)*e; b.glow[1]=float(k.g*k.g)*e; b.glow[2]=float(k.b*k.b)*e; } std::memcpy(b.clip,clip.m,sizeof b.clip);
        dev.setVertexBuffer(i.form->points); dev.setIndexBuffer(i.form->index); dev.setUniforms(0,&b,sizeof b); dev.drawIndexed(i.form->count);
    }

    std::function<void()> sun_; std::function<const Air*(int)> air_; Height height_; bool lean_=false, paged_=false, instant_=false; int air_at_=1, body_=-1; double radius_=1, level_=NAN, t_=-60, glow_=0; SpaceportSpec spec_; rocket::Taste taste_; rocket::flight::Launch launch_; rocket::Rocket form_; rocket::Pad pad_; std::string error_;
    Vec up_, x_, y_, fireAt_, was_; Pose now_; bool made_=false, shown_=false, moved_=false, smoky_=false, fresh_=true, stood_=true; std::vector<Fall> falls_; std::vector<Made> stages_; Made nose_[2], legs_[2], base_, arm_, load_; std::vector<Item> list_; std::size_t bytes_=0; Fire fire_{}; CastLog log_;
    double raised_=-1, watch_[2]{200,300}, stoodAt_=1e30; bool flies_=true; orbits::Reach reach_; orbits::Sky sky_; std::function<Vec(int,double,Vec)> into_; std::vector<orbits::Circle> round_; orbits::Circle home_; std::vector<orbits::Voyage> ships_; double wide_=30; std::array<Made,14> craft_; std::array<Made,30> parts_; rocket::ferry::Ferry ferry_; rocket::ferry::First first_; rocket::ferry::Quay quay_; mutable Vec sun_at_{1,0,0}; rocket::Hull far_; bool farOn_=false; rocket::Hull dwelt_; std::vector<rocket::Hull> eyes_; int flights_=0, raisedAt_=-1; double every_=5, began_=2451545; rocket::Mine mine_; orbits::Circle lode_; std::vector<float> laidLow_; std::vector<double> probe_; std::size_t asked_=0; Vec eye_; std::vector<rocket::Hull> built_; double tall_=1.7; std::vector<Berth> berths_; std::vector<Made> hulls_; bool stale_=true, aged_=false; std::map<int,Flock> flocks_;
    gfx::ShaderHandle shader_, cast_, dot_, line_; gfx::PipelineHandle pipe_, castPipe_, dotPipe_, linePipe_; rocket::Lift lift_; rocket::Taste wear_; int hold_=0; unsigned asks_=0; bool relaid_=false, stowed_=false; std::array<double,3> bed_{}; rocket::carrier::Design carrier_; rocket::carrier::Climb climb_; rocket::carrier::Sledge sledge_; std::vector<Line> lines_; std::vector<double> sunk_; std::vector<float> upright_; double settled_=-1; Matter matter_; bool laid_=false; static constexpr int kMatter=8; Noise noise_; VolumePass march_; Program place_, flame_;

    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { vec4 cRight, cAhead, cUp, cAt, cSoil, cHow, cFire, cGlow; mat4 cClip; };
)";
    static constexpr const char* kCast=R"(
layout(location=0) in vec3 a_at;
void main(){ gl_Position=cClip*vec4(cAt.xyz+cRight.xyz*a_at.x+cAhead.xyz*a_at.y+cUp.xyz*a_at.z,1.); }
)";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_c; layout(location=3) in vec2 a_uv; layout(location=4) in vec4 a_l;
out vec3 v_pos; out vec3 v_n; out vec3 v_own; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky; out vec4 v_c; out vec4 v_l; out vec2 v_uv; flat out float v_stuff;
// The table of the air ends at its top. Farther out a star that stands under the level may be clear of the planet: what counts is where its ray comes into the air.
vec3 starAt(float r,float mu){ float y=aSize.y, b=r*sqrt(max(1.-mu*mu,0.)); if(r<=y) return airSunAt(r,mu); return mu>=0.||b>=y?airSunAt(y,1.):airSunAt(y,-sqrt(max(1.-b*b/(y*y),0.))); }
void main(){ vec3 n=a_n.xyz/127.5-1., s=cAt.xyz+cRight.xyz*a_at.x+cAhead.xyz*a_at.y+cUp.xyz*a_at.z, up; if(abs(a_l.g-.5)<.05) s+=normalize(cRight.xyz*n.x+cAhead.xyz*n.y+cUp.xyz*n.z)*length(s)*cHow.x*.55;      // a thread is never thinner than a point of the picture
  up=normalize(s*cAt.w+aEye.xyz); float mu=dot(up,aTo.xyz), r=max(length(s*cAt.w+aEye.xyz),aSize.x);
#ifdef SUNS
  airUp=up;
#endif
  v_pos=s; v_own=a_at; v_n=normalize(cRight.xyz*n.x+cAhead.xyz*n.y+cUp.xyz*n.z); v_c=vec4(a_c.rgb*a_c.rgb,a_c.a); v_l=a_l; v_uv=a_uv; v_stuff=a_n.w;
  // Over the air the sky is black and only the lit planet below shines back.
  float dip=sqrt(max(1.-aSize.x*aSize.x/(r*r),0.)), thin=airy()?exp(-max(r-aSize.x,0.)/20000.):0.; v_sun=starAt(r,mu)*.31830989*smoothstep(-.012,.012,mu+dip); v_sky=(airy()?airSky(mu):vec3(0.))*thin*.31830989; airThrough(normalize(s),length(s)*cAt.w,v_haze,v_left); gl_Position=u_viewProj*vec4(place(s),1.); }
)";
    // Stuffs of RocketForm.h: 0 poured glass, 1 living skin, 2 threads, 3 ice, 4 cut rock, 5 reef, 6 burnt, 7 hard ground, 8 lamp, 9 glass, 10 sail, 11 dark.
    static constexpr const char* kFragment=R"(
in vec3 v_pos; in vec3 v_n; in vec3 v_own; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; in vec4 v_c; in vec4 v_l; in vec2 v_uv; flat in float v_stuff;
layout(location=0) out vec4 o_color;
float dice(vec3 i){ i=mod(i,289.); return fract(sin(dot(i,vec3(127.1,311.7,74.7)))*4375.8547); }
float speck(vec3 p){ vec3 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(mix(dice(i),dice(i+vec3(1,0,0)),f.x),mix(dice(i+vec3(0,1,0)),dice(i+vec3(1,1,0)),f.x),f.y),mix(mix(dice(i+vec3(0,0,1)),dice(i+vec3(1,0,1)),f.x),mix(dice(i+vec3(0,1,1)),dice(i+vec3(1,1,1)),f.x),f.y),f.z); }
float many(vec3 p){ return speck(p)*.55+speck(p*2.13+7.)*.28+speck(p*4.7+3.)*.17; }
float line(float x,float step,float w,float foot){ float d=abs(fract(x/step+.5)-.5)*step, a=max(foot,w); return smoothstep(a,a*.35,d)*min(w/a,1.); }
void main(){
  int s=int(v_stuff+.5); vec3 up=normalize(v_pos*cAt.w+aEye.xyz), v=-normalize(v_pos), n=normalize(v_n), skew=cross(dFdx(v_pos)*cAt.w*256.,dFdy(v_pos)*cAt.w*256.), face=dot(skew,skew)>1e-24?normalize(skew):n;
  if(v_l.g>.95&&dot(n,v)<0.) discard;      // the other side of a sheet
  float foot=length(v_pos)*cAt.w*cHow.x; if(dot(face,v)<0.) face=-face; if(dot(n,face)<0.) n=-n;
  vec3 p=v_own+cHow.w*13.7, base=v_c.rgb; float near=smoothstep(.12,.02,foot), rough=mix(.9,.18,v_c.a), metal=0., a=many(p*.4), b=many(p*2.7), dirt=v_l.b, frost=0., lift=dot(n,up);
  float wrap=0.; vec3 bump=vec3(speck(p*1.1),speck(p*1.1+9.),speck(p*1.1+17.))-.5;
  float thin_=0., own_=0., clear=1.;
  if(s<6||s==12){ // the stuffs of Matter.h, in the axes of the thing and its true size
    int what=s==0?1:s==1?2:s==2?4:s==3?5:s==4?6:s==5?7:8; vec3 z=vec3(length(cRight.xyz),length(cAhead.xyz),length(cUp.xyz)); mat3 B=mat3(cRight.xyz/z.x,cAhead.xyz/z.y,cUp.xyz/z.z); vec3 q=v_own*z*cAt.w;
    Stuff m=matter(what,q,v_uv,n*B,v*B,base,cHow.w*.37,foot,vec4(0.,cSoil.w*.55*dirt,0.,.35),cSoil.rgb); float lum=dot(m.tint,vec3(.3,.6,.1))/max(dot(base,vec3(.3,.6,.1)),.004); base=mix(m.tint,base*min(lum,2.),s==2?.8:s==1||s==12?.55:.3); n=normalize(B*m.n); rough=m.rough; thin_=m.thin; own_=m.glow; clear=m.open;
    if(s==0){ float flow=speck(vec3(v_uv.x*.5,v_uv.y*.10,cHow.w)); base*=.6+.8*flow; metal=.05; }
    else if(s==2){ vec2 w=vec2(v_uv.x+v_uv.y,v_uv.x-v_uv.y)/.22; float g=smoothstep(.12,.03,foot), over=step(.5,fract((floor(w.x)+floor(w.y))*.5)); vec2 e=abs(fract(w)-.5)*2.; base*=mix(1.,.55+.75*(over>.5?1.-e.x*e.x:1.-e.y*e.y),g); wrap=.45; }
    else if(s==4){ float cut=line(v_uv.y,1.35,.02,foot)*.6+line(v_uv.x+floor(v_uv.y/1.35)*.9,1.9,.018,foot)*.6; base*=1.-.45*cut; }
    if(s==1||s==3) wrap=.45; }
  else if(s==6){ float h=v_uv.y; base*=.7+.6*speck(vec3(v_uv.x*3.,h*.6,1.)); base=mix(base,vec3(.30,.20,.30),.25*smoothstep(.4,.8,speck(vec3(h*3.,1.,1.)))); metal=.25; rough=.55; }
  else if(s==7){ // ground made hard, burnt about the middle
    vec2 q=v_own.xy; base*=.70+.45*(a-.5)+.30*(b-.5)+.25*speck(vec3(q*.12,2.)); float net=abs(speck(vec3(q*.35,1.))-.5)+.5*abs(speck(vec3(q*.9,6.))-.5); base*=1.-.45*smoothstep(.045,.0,net)*smoothstep(.4,.05,foot); base=mix(base,cSoil.rgb*1.05,smoothstep(.52,.80,many(p*.09+4.))*.5*smoothstep(.6,.9,lift));
    float over=smoothstep(.25,.75,dirt*1.25-.12+.5*(many(p*.55+2.)-.5)+.35*(speck(p*5.)-.5)); base=mix(base,cSoil.rgb*(.80+.40*b),over); if(dirt>.80&&(dirt-.80)*5.>speck(p*3.1)*.6+dice(floor(p*24.))*.4) discard; rough=.92; }
  else if(s==13){ // a way worn into the soil: ruts, and no edge
    float out_=1.-v_c.r, rut=v_c.g, g=many(vec3(p.xy*1.3,3.)), h=speck(vec3(p.xy*9.,1.)); if(out_*out_*1.35+.9*(g-.5)+.35*(h-.5)>.62) discard; base=cSoil.rgb*(.86-.26*rut*smoothstep(.25,.6,g+.1)-.10*(1.-out_))*(.80+.40*g)*(.85+.3*h); rough=.95; }
  else if(s==14){ // soil heaped against a wall, ragged where it ends
    if(v_uv.x>.44+.40*many(v_own*vec3(1.3,1.3,.2)+3.)+.22*speck(v_own*vec3(7.,7.,.5))) discard; vec3 z=vec3(length(cRight.xyz),length(cAhead.xyz),length(cUp.xyz)); mat3 B=mat3(cRight.xyz/z.x,cAhead.xyz/z.y,cUp.xyz/z.z); Stuff m=mtGround(v_own,n*B,cSoil.rgb,vec3(0.),0.,0.,cHow.w*.37); base=cSoil.rgb*clamp(dot(m.tint,vec3(.3,.6,.1))/max(dot(cSoil.rgb,vec3(.3,.6,.1)),.004),.25,1.5)*mix(1.,.74,v_l.a); n=normalize(B*m.n); rough=m.rough; }
  else if(s==12){ // a thin skin blown tight: veins, and the light behind it comes through
    vec2 q=v_uv*vec2(1.,1.4); float net=min(abs(speck(vec3(q*.9,1.))-.5),abs(speck(vec3(q*2.3,4.))-.5)*1.4); base*=1.-.45*smoothstep(.05,.0,net); base*=.86+.28*a; rough=.24; wrap=1.5; }
  else if(s==15){ // a small body: dust in its hollows, bare metal where it was broken
    float g=many(p*.11), h=many(p*.9+5.), k=speck(p*7.); vec3 d=vec3(speck(p*.33),speck(p*.33+9.),speck(p*.33+17.))+.5*vec3(speck(p*1.7+3.),speck(p*1.7+13.),speck(p*1.7+23.))*smoothstep(3.,.4,foot)-.75; n=normalize(n+d*.55); float bare=smoothstep(.52,.66,g+.25*(h-.5))*v_c.a; base*=mix(.55+.7*h,1.5,bare)*(.85+.3*k*near); metal=.75*bare; rough=mix(.95,.42,bare); }
  else if(s==16){ base*=.0; rough=.9; }
  else if(s==17){ metal=.85; rough=.34; base*=.8+.4*speck(vec3(v_uv*.7,3.)); }
  else if(s==9) rough=.07; else if(s==10){ float g=max(line(v_uv.x,.55,.012,foot),line(v_uv.y,.55,.012,foot)); base*=.6+.9*speck(vec3(v_uv*2.2,2.)); base=mix(base,vec3(.30,.26,.20),g*.35); rough=.18; metal=.3; }
  if(s<6&&v_l.b>.62&&cSoil.w>.5){ // soil that slid down the wall and dust thrown on it
    float k=(v_l.b-.62)*2.6316+.62*(a-.5)+.40*(b-.5)+.18*(speck(p*9.)-.5), d=clamp(smoothstep(.62,.90,k)*.92+.35*smoothstep(.25,.8,k)*smoothstep(.40,.65,many(p*1.4+11.)),0.,1.); base=mix(base,cSoil.rgb*(.86+.28*speck(p*21.)),d); rough=mix(rough,.96,d); metal*=1.-d; own_*=1.-d; }
  if(s<6){ // the breath of the flame and of the cold tank behind it
    float runs=speck(vec3(v_uv.x*2.3,v_uv.y*.12,cHow.w))*.6+speck(vec3(v_uv.x*8.,v_uv.y*.25,1.))*.4; base=mix(base,vec3(.028,.025,.023),max(cHow.z,0.)*smoothstep(.36,.75,runs*.5+.45-v_own.z*.012)*.85); base*=1.-min(dirt,.62)*.35*smoothstep(.52,.80,runs);
    frost=cHow.y*v_l.a*smoothstep(.42,.70,many(vec3(v_uv*vec2(.8,.35),2.))+.20*(b-.5)); base=mix(base,vec3(.80,.84,.88),frost*.6); rough=mix(rough,.85,frost); }
  if(cSoil.w>.5&&(s<6||s==7)){ float burn=smoothstep(64.,8.,length(v_own.xy)+22.*(a-.5))*smoothstep(9.,2.,v_own.z); base=mix(base,vec3(.050,.045,.042),burn*.72); }
  float open=v_l.r*clear, mu=dot(up,aTo.xyz), far=length(v_pos*cAt.w+aEye.xyz), dip=sqrt(max(1.-aSize.x*aSize.x/(far*far),0.)), day=smoothstep(-.012,.03,mu+dip), night=smoothstep(.10,-.05,mu), nl=max(dot(n,aTo.xyz),0.)*smoothstep(-.02,.08,dot(face,aTo.xyz)), shade=nl>0.?sunShade(v_pos,face):0., nv=clamp(dot(n,v),.02,1.);
  // The ground gives light back, also to a craft high over it: less, the smaller the planet in its sky.
  float wide=aSize.x*aSize.x/(far*far); vec3 ground=mix(cSoil.rgb,vec3(.30,.31,.33),dip)*(v_sun*max(mu,0.)+v_sky)*wide, diffuse=v_sun*nl*shade*day+open*(v_sky*(.5+.5*lift)+ground*(.5-.5*lift));
  diffuse+=v_sun*day*wrap*.22*pow(.5+.5*dot(n,aTo.xyz),2.)*(.35+.65*shade+.0); vec3 F0=mix(vec3(.04),base,metal), h=normalize(v+aTo.xyz); float al=max(rough*rough,.01), a2=al*al, nh=max(dot(n,h),0.), D=a2/(3.14159265*pow(nh*nh*(a2-1.)+1.,2.)), k=al*.5, vis=.25/((nv*(1.-k)+k)*(max(nl,.001)*(1.-k)+k)); vec3 F=F0+(1.-F0)*pow(1.-max(dot(h,v),0.),5.);
  if(thin_>0.) diffuse+=(v_sun*day*(.85*max(-dot(n,aTo.xyz),0.)*(s==12?1.:shade)+.12)+v_sky*.3)*thin_*vec3(1.15,.85,.65);
  vec3 re=reflect(-v,n); float t=dot(re,up)+dip, soft=.05+rough*.9; vec3 seen=airRound(re,rough,mix(ground,v_sky*mix(1.6,1.05,smoothstep(0.,.7,t)),smoothstep(-soft,soft,t)))*open, Fs=F0+(max(vec3(1.-rough),F0)-F0)*pow(1.-nv,5.);
  vec3 c=base*(1.-metal)*diffuse+seen*Fs+v_sun*3.14159265*min(D*vis,40.)*F*nl*shade*day;
#ifdef SUNS
  c+=base*(1.-metal)*moreLight(v_pos,n,face,v,.12,1.,1.);
#endif
  // The flame lights what stands round it.
  if(cHow.z<0.){ if(s<6){ // so large a ship has streets: windows by districts, from afar a glimmer
    vec2 e=v_uv/vec2(12.,7.5), i=floor(e), g=abs(fract(e)-.5); float where_=smoothstep(.46,.62,speck(vec3(e*.026,cHow.w))*.7+speck(vec3(e*.12,3.))*.3), on=step(1.-.62*where_,dice(vec3(i,2.))), seen_=smoothstep(.9,.25,foot/7.5), box_=smoothstep(.30,.24,g.x)*smoothstep(.27,.20,g.y); c+=cGlow.rgb*mix(.62*where_*.22,on*box_*(.4+.9*dice(vec3(i,5.))),seen_); } }
  else { vec3 l=(cFire.xyz-v_pos)*cAt.w; float d2=dot(l,l)+cFire.w*cFire.w; l*=inversesqrt(d2); vec3 e=normalize(l+v); c+=cGlow.rgb/d2*(base*(1.-metal)*(max(dot(n,l),0.)*.9+.06)+F0*pow(max(dot(n,e),0.),mix(60.,6.,rough))*1.5)*open; }
  // Lamps on masts look at the rocket when it is dark.
  if(cHow.y>0.||cSoil.w>.5) c+=base*(1.-metal*.6)*vec3(1.,.90,.74)*(.035+.05*smoothstep(.9,-.2,lift))*night*open*smoothstep(400.,60.,v_own.z);
  if(own_>0.&&(s==1||s==12)) c+=base*own_*night*.012;
  if(s==8) c=v_c.rgb*(.50+1.7*night);
  if(s==16){ vec3 m=v_own*.10+cHow.w; float skin=many(m+.35*many(m*2.3)), crack=smoothstep(.10,.0,abs(skin-.5)); float edge=.45+.55*max(dot(n,v),0.); c=v_c.rgb*mix(.45,2.1,max(crack,smoothstep(.64,.46,skin)*.6))*edge; }
  if(aTorch.x>0.) c+=(base*(1.-metal)+F0*.4*metal)*torchOn(v_pos,n,face,cAt.w);
  o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.);
}
)";
    static constexpr const char* kLineBlock="layout(std140) uniform U0 { mat4 lClip; vec4 lHow,lTone,lOwn,lAt[96],lSide[96]; };\n";
    // A strand from knot to knot, turned to the eye, never thinner than a point of the picture: where it would be, it lets through what is behind.
    static constexpr const char* kLineVertex=R"(
out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky; out vec3 v_side; out vec3 v_to; out float v_over; out float v_v; out float v_thin; out float v_long; flat out vec3 v_star;
// The table of the air ends at its top. Farther out a star that stands under the level may be clear of the planet: what counts is where its ray comes into the air.
vec3 starAt(float r,float mu){ float y=aSize.y, b=r*sqrt(max(1.-mu*mu,0.)); if(r<=y) return airSunAt(r,mu); return mu>=0.||b>=y?airSunAt(y,1.):airSunAt(y,-sqrt(max(1.-b*b/(y*y),0.))); }
void main(){ v_star=aTo.xyz; int q=gl_VertexID/6, k=gl_VertexID%6, i=q+(k==1||k==4||k==5?1:0); float g=k==0||k==1||k==4?-1.:1.;
  vec4 a=lAt[i], b=lSide[i]; vec3 s=a.xyz+b.xyz*a.w*g; vec3 e=s*lHow.x+aEye.xyz; float r=max(length(e),aSize.x), mu=dot(e/length(e),aTo.xyz), dip=sqrt(max(1.-aSize.x*aSize.x/(r*r),0.)), thin=airy()?exp(-max(r-aSize.x,0.)/20000.):0.;
  v_sun=starAt(r,mu)*.31830989*smoothstep(-.012,.012,mu+dip); v_sky=(airy()?airSky(mu):vec3(0.))*thin*.31830989+v_sun*.08*dip; airThrough(normalize(s),length(s)*lHow.x,v_haze,v_left); v_side=b.xyz; v_to=-normalize(s); v_over=b.w; v_v=g; v_long=float(i); v_thin=lHow.z>0.?1.:exp(-max(length(e)-lTone.y,0.)/lTone.x); gl_Position=lClip*vec4(place(s),1.); }
)";
    static constexpr const char* kLineFragment=R"(
flat in vec3 v_star; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; in vec3 v_side; in vec3 v_to; in float v_over; in float v_v; in float v_thin; in float v_long; layout(location=0) out vec4 o;
void main(){ if(lHow.z<=0.){ float a=exp(-v_v*v_v*3.)*v_thin*v_over; o=vec4(rtsEncodeScene(lOwn.rgb*a*v_left),0.); return; }
  vec3 to=normalize(v_to), n=normalize(normalize(v_side)*v_v+to*sqrt(max(1.-v_v*v_v,0.))); float nl=max(dot(n,normalize(v_star)),0.), a=v_over*smoothstep(1.,.75,abs(v_v)); vec3 c=lTone.rgb*(v_sun*mix(nl,.45,step(v_over,.6))+v_sky)+lOwn.rgb; o=vec4(rtsEncodeScene((c*v_left+v_haze)*a),a); }
)";
    static constexpr const char* kDotVertex=R"(
layout(std140) uniform U0 { mat4 dClip; vec4 dHow; vec4 dAt[240]; }; out vec2 vAt; flat out float vLit;
void main(){ int q=gl_VertexID/6, k=gl_VertexID%6; vec4 a=dAt[q]; vec2 e=k==0?vec2(-1,-1):k==1||k==4?vec2(1,-1):k==2||k==3?vec2(-1,1):vec2(1,1); vec4 p=dClip*vec4(place(a.xyz),1.); p.xy+=e*dHow.xy*p.w; vAt=e; vLit=a.w; gl_Position=vLit>0.?p:vec4(2.,2.,2.,1.); }
)";
    static constexpr const char* kDotFragment=R"(
in vec2 vAt; flat in float vLit; layout(location=0) out vec4 o;
void main(){ float a=exp(-dot(vAt,vAt)*2.6)*vLit; if(a<.02) discard; o=vec4(rtsEncodeScene(vec3(1.,.97,.90)*a),a*.4); }
)";
    static constexpr const char* kLensBlock="layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip; };\nin vec2 vUv;\n";
    // sAt: the eye from the pad, along the lean, left of it, up; seconds. sPad: how far out the two heaps lie, their half axes. sWide: matter, drift, age. sFire: the flame from the pad. sKnot: the trail at heights sWay.x (i/15)^2: its middle, radius, matter.
    static constexpr const char* kCloudBlock="layout(std140) uniform U1 { vec4 sAt,sEast,sNorth,sUp,sSun,sEye,sPad,sWide,sFire,sGlow,sTint,sWay,sKnot[16]; };\n";
    static constexpr const char* kCloud=R"(
vec3 here(vec3 p){ return sAt.xyz+vec3(dot(p,sEast.xyz),dot(p,sNorth.xyz),dot(p,sUp.xyz)); }
float volumeEnd(vec2 uv,vec3 d){ vec2 n=vec2(textureSize(tex1,0)); float h=1.-texelFetch(tex1,clamp(ivec2(uv*n),ivec2(0),ivec2(n)-1),0).r; return lensFar(h,lensAlong(d)); }
bool box(vec3 r,vec3 lo,vec3 hi,float end,out vec2 s){ vec3 a=(lo-sAt.xyz)/r, b=(hi-sAt.xyz)/r, m=min(a,b), M=max(a,b); s=vec2(max(max(m.x,m.y),max(m.z,.05)),min(min(M.x,M.y),min(M.z,end))); return s.y>s.x; }
vec3 padSize(){ return vec3(sPad.x+sPad.y*1.5,sPad.z*1.5,sPad.w*1.75); }
bool volumeSpan(vec3 d,float end,out vec2 span){ vec3 r=vec3(dot(d,sEast.xyz),dot(d,sNorth.xyz),dot(d,sUp.xyz)); r=mix(r,vec3(1e-6),lessThan(abs(r),vec3(1e-6))); vec3 z=padSize(), o=vec3(sWide.yz,0.); vec2 a, b; bool A=sWide.x>1e-6&&box(r,vec3(-z.xy,-25.)+o,vec3(z.xy,z.z)+o,end,a), B=false;
  if(sWay.x>1.){ vec2 lo=vec2(1e9), hi=vec2(-1e9); for(int i=0;i<16;i++){ float w=sKnot[i].z*1.5; lo=min(lo,sKnot[i].xy-w); hi=max(hi,sKnot[i].xy+w); } B=box(r,vec3(lo,0.),vec3(hi,sWay.x),end,b); }
  span=A&&B?vec2(min(a.x,b.x),max(a.y,b.y)):A?a:b; return A||B; }
// Metres over the edge of the heaps at the pad (below zero: inside), in their half height.
float heaps(vec3 q){ q.xy-=sWide.yz; float x=abs(q.x); vec3 u=vec3((x-sPad.x*.62)/(sPad.y+sPad.x*.38),q.y/sPad.z,(q.z-sPad.w*.35)/sPad.w); float a=length(u)-1.; vec3 w=vec3(q.x/(sPad.y*.75),q.y/(sPad.z*.75),(q.z-sPad.w*.45)/(sPad.w*1.05)); float b=length(w)-1., h=clamp(.5+.5*(b-a)/.35,0.,1.); return mix(b,a,h)-.35*h*(1.-h); }
vec4 knot(float z){ float k=clamp(sqrt(max(z,0.)*sWay.y),0.,1.)*15.; int i=min(int(k),14); return mix(sKnot[i],sKnot[i+1],k-float(i)); }
float eddy(vec3 q,float size,float t,float foot){ vec3 s=q/(size*2.6)+vec3(0.,0.,-t); float l=max(0.,log2(foot/(size*2.6)*64.)); vec4 a=textureLod(tex0,s,l), b=textureLod(tex0,s*2.7+vec3(.3,.1,-t*.8),l+1.4), c=textureLod(tex0,s*7.3+vec3(.7,.2,-t*1.1),l+2.9); return (a.r-.5)*1.05+(b.r-.5)*.75+(c.g-.5)*.42; }
float padSmoke(vec3 q,float foot){ if(sWide.x<=1e-6) return 0.; float e=heaps(q); if(e>.75||q.z<-25.) return 0.; float size=min(sPad.y,sPad.w), n=eddy(q-vec3(sWide.yz,0.)-vec3(sign(q.x)*sPad.x*.3,0.,0.),size,sWide.w*.012,foot); return sWide.x*smoothstep(.06,-.22,e-n*1.05)*(.55+.9*clamp(n+.5,0.,1.)); }
float trail(vec3 q,float foot){ if(sWay.x<1.||q.z<0.||q.z>sWay.x) return 0.; vec4 k=knot(q.z); vec4 u=knot(q.z+k.z); vec2 lean=(u.xy-k.xy)/max(u.z*0.+k.z,1.); vec2 o=q.xy-k.xy; float g=length(lean), r=g>.01?length(vec2(dot(o,lean/g)*inversesqrt(1.+g*g),dot(o,vec2(-lean.y,lean.x)/g))):length(o); if(r>k.z*1.7) return 0.;
  float n=eddy(vec3(o,q.z),k.z*1.15,sAt.w*.004,foot); return k.w*2.2*smoothstep(.12,-.45,r/k.z-1.+.25-n*1.15)*smoothstep(sWay.x,sWay.x-k.z*2.,q.z); }
float matter(vec3 q,float foot){ return max(padSmoke(q,foot),trail(q,foot)); }
float volumeStep(vec3 p,float t,float foot,float last){ vec3 q=here(p); float h=1e9; if(sWide.x>1e-6){ float e=heaps(q), m=min(sPad.z,sPad.w); h=max((e-.75)*m*.7,m*.085); }
  if(sWay.x>1.){ vec4 k=knot(clamp(q.z,0.,sWay.x)); float up=max(q.z-sWay.x,0.); h=min(h,max((length(q.xy-k.xy)-k.z*1.7)*.42+up*.3,k.z*.16)); }
  h=max(h,foot*.6); return last>1e-9?min(h,max(.45/last,foot*.5)):h; }
vec4 volumeMatter(vec3 p,float foot){ vec3 q=here(p); float a=padSmoke(q,foot), b=trail(q,foot); return a+b>1e-7?vec4(mix(sTint.rgb,vec3(sTint.w),b/(a+b)*smoothstep(0.,200.,q.z)),max(a,b)):vec4(0.); }
vec3 volumeLight(vec3 p,vec3 d,vec4 m,float foot){ vec3 c=sEye.xyz+p, q=here(p), l=vec3(dot(sSun.xyz,sEast.xyz),dot(sSun.xyz,sNorth.xyz),dot(sSun.xyz,sUp.xyz)); float r=length(c), mu=dot(c,sSun.xyz)/r, a=dot(d,sSun.xyz), w=q.z<sPad.w*1.7&&sWide.x>1e-6?min(sPad.y,sPad.w):knot(q.z).z, od=(matter(q+l*w*.12,w*.1)*.22+matter(q+l*w*.38,w*.2)*.36+matter(q+l*w*.95,w*.4)*.75)*w;
  float dark=exp(-min(m.a*w*.8,3.)); vec3 sky=airSky(mu)*exp(-max(r-aSize.x,0.)/14000.), o=airSunAt(max(r,aSize.x+2.),mu)*smoothstep(-.12,-.02,mu+(r-aSize.x>5000.?.08:0.))*volumeMany(od*1.7,a)*1.75+sky*(.07+.20*dark);
  vec3 e=sFire.xyz-q; float d2=dot(e,e); return o+sGlow.rgb/(d2+sGlow.w)*exp(-min(sqrt(d2)*m.a*.30,3.2)); }
vec3 volumeGlow(vec3 p,vec4 m){ return vec3(0.); }
)";
    static constexpr const char* kPut=R"(
uniform sampler2D tex0,tex1,tex2; layout(location=0) out vec4 o;
void main(){ vec3 d=lensRay(vUv), L, T; float along=lensAlong(d), t; vec2 n=vec2(textureSize(tex2,0)); float end=lensFar(1.-texelFetch(tex2,clamp(ivec2(vUv*n),ivec2(0),ivec2(n)-1),0).r,along);
  vec4 g=volumeAt(tex0,tex1,vUv,end,t); if(t<=0.||g.a>.997) discard; airThrough(d,t,L,T); gl_FragDepth=lensDepth(t,along); o=vec4(rtsEncodeScene(g.rgb*T+L*(1.-g.a)),1.-g.a); }
)";
    // The flame, axes of the scene, metres from the eye. fAt: where the mouths stand, radius of one; fWay: where it blows, how far out they stand; fHow: thrust, radius of all, length, spread; fTone: colour, brightness; fMore: seconds, mouths, pressure at the mouth in that of the air, height over the pad.
    static constexpr const char* kFlame=R"(
layout(std140) uniform U1 { vec4 fAt,fWay,fHow,fTone,fMore; }; uniform highp sampler3D tex0; layout(location=0) out vec4 o;
void main(){ vec3 d=lensRay(vUv), w=fWay.xyz, q=-fAt.xyz; float L=fHow.z*(.75+.25*fHow.x), end=min(L,max(fMore.w,fHow.y*1.5)), R=fHow.y*1.25+L*fHow.w*1.35, k=dot(d,w), z0=dot(q,w);
  vec3 a=q-w*z0, b=d-w*k; float A=max(dot(b,b),1e-9), B=dot(a,b), C=dot(a,a)-R*R, D=B*B-A*C; if(D<=0.) discard; D=sqrt(D); vec2 s=vec2(-B-D,-B+D)/A; float kk=abs(k)<1e-5?1e-5:k; vec2 z=vec2(-z0,end-z0)/kk; s=vec2(max(max(s.x,min(z.x,z.y)),.1),min(s.y,max(z.x,z.y))); if(s.y<=s.x) discard;
  vec3 x=normalize(abs(w.y)<.9?cross(w,vec3(0,1,0)):cross(w,vec3(1,0,0))), y=cross(w,x), glow=vec3(0.); float veil=0., h=(s.y-s.x)/36., jit=fract(52.98*fract(dot(gl_FragCoord.xy,vec2(.0671,.00584)))), mid=0., sum=0., n=fMore.y, round_=n==7.?6.:n==5.?4.:n, turn=round_==4.?.785398:0.;
  for(int i=0;i<36;i++){ float t=s.x+h*(float(i)+jit); vec3 p=q+d*t; float zz=dot(p,w), u=zz/L; vec2 e=vec2(dot(p,x),dot(p,y)); float r=length(e), join=smoothstep(0.,fHow.y*5.,zz), one=fAt.w*.86+zz*fHow.w, all=fHow.y*.92+zz*fHow.w;
    float m=1e9; if(n>1.&&join<1.){ float a=atan(e.y,e.x)-turn, st=6.2831853/round_, c=(floor(a/st+.5))*st+turn; m=length(e-fWay.w*vec2(cos(c),sin(c))); if(n==7.||n==5.) m=min(m,r); } else m=r;
    vec3 np=vec3(e/fHow.y*.22,zz/fHow.y*.085-fMore.x*2.6); float turb=textureLod(tex0,np,0.).r-.5, fine=textureLod(tex0,np*2.7+.3,0.).g-.5, f=(turb*1.1+fine*.6)*smoothstep(0.,.35,u)*.9;
    float g=mix(exp(-pow(m/one,2.)*2.2),0.,join)+exp(-pow(max(r/all+f*.8,0.),2.)*2.4)*join, fade=pow(max(1.-u,0.),1.25)/(1.+pow(zz*fHow.w/fHow.y,1.6)*1.8);
    // Shock diamonds: where the gas and the air press alike they stand close together.
    float cell=fHow.y*(n>1.?.9:2.2)*max(sqrt(fMore.z),.6), knots=fMore.z<12.?exp(-u*7.)*pow(.5+.5*cos(6.2831853*zz/cell),6.)*exp(-pow(m/one,2.)*9.):0.;
    float core=exp(-pow(m/(one*.55),2.)*2.)*exp(-u*5.), e1=g*fade*(1.+f*1.2); glow+=(fTone.rgb*mix(vec3(1.),vec3(1.1,.72,.42),step(.5,fTone.w)*smoothstep(.1,.8,u+r/all*.35))*e1*fTone.w*1.25+mix(fTone.rgb,vec3(1.),.55)*(core*1.5+knots*2.2)*(.35+.65*fTone.w))*h; veil+=e1*h*fTone.w; mid+=t*e1; sum+=e1; }
  glow*=fHow.x*4.5/fHow.y; veil=1.-exp(-veil*fHow.x*.55/fHow.y); if(max(glow.r,glow.b)<1e-4) discard; float t=sum>1e-6?mid/sum:s.x; vec3 H, T; airThrough(d,t,H,T); gl_FragDepth=lensDepth(max(t,s.x),lensAlong(d)); o=vec4(rtsEncodeScene(glow*T+H*veil),veil); }
)";
};

} // namespace genesis::world
