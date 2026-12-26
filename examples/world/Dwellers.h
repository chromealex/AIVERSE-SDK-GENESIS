#pragma once
// The daily life of a settlement (docs/town-life.md): who of those who live there is where and what they do. src/Nation.h says which houses, fields and roads there
// are, how many sleep and work in each and what the town is short of; here every one of them near the camera gets a home, a trade and a day. No renderer: Herd.h draws
// what beasts() hands out, dwellers_check.cpp runs whole days without a window.
//
//   Dwellers d; d.set(town, era, folk, customs, year);            again with another version or year: who still has a home keeps going from where they stand
//   d.step(eye, dt, sky, threats, free);                 metres of the town, x east, z north; dt: seconds of the clock on the wall, not of the planet's
//   d.all()                                              everybody; inside: behind a door, not to be drawn
//   d.awake(), d.lit(home)                               which windows shine
//
// The hour gives the aim (sleep, work, a meal, the fire), the aim gives an errand, an errand is a list of steps: go there along the roads, do that for so long. So a
// smith walks to the smithy, hammers, goes home to eat. Rain and cold send them indoors, a beast of prey sends the children to the houses and the hunters against it.
// Nobody is told what to do frame by frame, and the same number of a person gives the same trade, pace and habits.
// How they greet, quarrel, play, rest, and turn to a neighbour or a visitor is theirs too: manner() takes it from the body (src/Manner.h, docs/manners.md); without it nobody does.
// Who has wings and lives in houses that hang (wings(), Aloft.h) goes nowhere on foot: up from the boards before the door, round the trunks, over the roofs, down before another door or on the ground.
#include "Aloft.h"
#include "Beast.h"
#include "Customs.h"
#include "Haul.h"
#include "Township.h"
#include "../../src/Selves.h"
#include "../../src/Manner.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <vector>

namespace genesis::world {
namespace nation=aiverse::genesis::nation; namespace kindred=aiverse::genesis::kindred; namespace selves=aiverse::genesis::selves; namespace borne=aiverse::genesis::borne;

enum class Trade : std::uint8_t { Child, Gather, Hunt, Farm, Herd, Craft, Smith, Build, Trade, Study, Fish, Elder, Digger };
inline constexpr int kTrades=13;

class Dwellers {
    /// std::hypot minds numbers no town has, and takes several times as long; this is asked a thousand times a step.
    static double offBy(double x, double z) { return std::sqrt(x*x+z*z); }
public:
    using Point=nation::Point; using Free=std::function<bool(double x, double z)>;      // may somebody stand there: dry, not too steep
    static constexpr double kReach=420, kHurry=2.1;                                      // metres from the camera from which on nobody is counted; a run against the walk
    static constexpr std::size_t kMost=600;
    /// Of a house, and of the hands of a workplace, so many are counted at most: a tower holds thousands, who would all need errands of their own, and One::id has room for no more.
    static constexpr int kHouse=32, kCamp=256;      // round the one fire of a camp without houses there may be more
    /// The weather and the hour. hour: 0..24, 12 when the sun is highest, however long the day; warm: degrees C now; rain, storm: 0..1; dark: 0 day .. 1 night; star: where it stands, radians from north to east.
    struct Sky { double hour=12, warm=15, rain=0, storm=0, dark=0; std::int64_t day=0; double star=0; };
    struct Step {      // four thousand people keep a hundred of these each: small
        float x=0, z=0, seconds=0, face=NAN; int slot=-1; Deed deed=Deed::Stand; bool carry=false, run=false, inside=false;
        Step()=default; Step(double x_, double z_, Deed d, double s, double f, bool c, bool r, bool in, int n) : x(float(x_)), z(float(z_)), seconds(float(s)), face(float(f)), slot(n), deed(d), carry(c), run(r), inside(in) {}
    };      // face: radians from north to east, NAN: as they came
    enum class Heeds : std::uint8_t { None, Threat, Visitor, One };
    struct One {
        selves::Self self;      // how it differs from the body of its people
        std::uint32_t id=0; int home=-1, work=-1, node=0, hearth=-1, well=-1; Trade trade=Trade::Farm; double age=30, size=1, pace=1.3, early=0;      // home, work: places in plots(); early: hours before the others; hearth, well: the nearest of a city
        double x=0, z=0, turn=0, walked=0, blend=1; Deed was=Deed::Stand, act=Deed::Stand; bool inside=false, indoors=false;       // walked: metres, the pose goes by it
        Aim aim=Aim::Sleep; bool wet=false; std::vector<Step> todo; std::size_t at=0; double left=0, stuck=0, ghost=0, owed=0; std::uint32_t turnNo=0, slot=0, group=0; Point mid; double order=0; int leads=-1; std::vector<aloft::Point3> sky; Point goal; double y=0, gone=0, fast=0; float gaze=0, nod=0, heed=0, cool=0, seen=0; Heeds to=Heeds::None; std::uint32_t whom=0;      // gaze, nod: as in Beast; heed: seconds until they look for something else to look at, cool: until they greet again, seen: a visitor has been near them for so long; to, whom: what they look at, a place in all(). group: with whom they speak, mid: the middle of them; order: Customs::Seat; leads: an animal of tame(); sky: the way through the air, empty for who stands on something, goal: where it ends, y: metres over the radius, gone: metres of it that are flown, fast: metres a second
        bool child() const { return trade==Trade::Child; }
        float airC=15, rain=0;      // what the air was like when they last went out of a door: they have dressed for that
    };
    /// Animals of the pens: which pen, where, what. The caller knows of what kind they are.
    struct Tame { std::uint32_t id=0; int pen=-1; double x=0, z=0, tx=0, tz=0, turn=0, walked=0, blend=1, left=0, size=1; Deed was=Deed::Stand, act=Deed::Stand; std::uint32_t turnNo=0, leader=0; };      // leader: the number of who leads it

    /// Where some of them dig. Before set().
    void dig(const Quarry& p) { pit_=p; }
    /// How their body lets them behave to each other.
    void manner(const aiverse::genesis::Manner& m) { manner_=m; }
    const aiverse::genesis::Manner& manner() const { return manner_; }
    /// How high the eye of who looks on is over the ground: near it that is a visitor, far above nobody they could know of. Until told: nobody.
    void visitor(double high) { high_=high; }
    /// They fly, so many metres a second, and live in houses that hang. After it set(): the houses of the plan are gone, everybody has a bed up there. 0 or no house: on foot again.
    void wings(double speed, aloft::Air air) { wing_=air.any() ? speed : 0; air_=std::move(air); town_={}; all_.clear(); tame_.clear(); }
    bool flies() const { return wing_>0; }
    const aloft::Air& air() const { return air_; }
    /// The floors may lie otherwise once the ground is known better. f(perch): metres over the radius.
    template<class F> void level(const F& f) { air_.level(f); }
    /// Metres of their feet over the ground under them: in the air, or on boards.
    double lift(const One& q) const { return flies() ? (q.sky.empty() ? air_.floor(q.x,q.z) : q.y)-air_.ground(q.x,q.z) : 0; }
    void set(const nation::Town& told, nation::Era era, const kindred::Traits& folk, const Customs& customs, double year=0, std::array<double,3> heart={1,.42,.12}) {      // heart: the light of the hearth
        nation::Town own; if (flies()) own=hung(told,year); const nation::Town& t=flies() ? own : told;
        const bool other=t.id!=town_.id || t.body!=town_.body; if (!other && town_.version==t.version && town_.population==t.population && era==era_) return;
        std::map<std::uint32_t,One> old; if (!other) for (auto& q:all_) old.emplace(q.id,std::move(q)); std::map<std::uint32_t,Tame> herd; if (!other) for (auto& q:tame_) herd.emplace(q.id,q);
        std::vector<std::uint32_t> was; for (const auto& p:town_.plots) was.push_back(p.id); town_=t; era_=era; folk_=folk; customs_=customs; heart_=heart; year_=year; all_.clear(); tame_.clear(); slots_.clear(); if (other) placed_=false; hearth_=well_=-1; body_=std::clamp(folk.heightM/1.72,.6,1.7);
        fires_.clear(); std::vector<int> wells; for (std::size_t i=0;i<t.plots.size();++i) { const auto& p=t.plots[i]; if (p.kind==nation::Kind::Hearth) { if (hearth_<0) hearth_=int(i); fires_.push_back(int(i)); } if (p.kind==nation::Kind::Well && stands(p)) { if (well_<0) well_=int(i); wells.push_back(int(i)); } } grown_.assign(t.plots.size(),0); fence();
        streets_.set(t);
        const auto kin=selves::people(folk,t.population,std::clamp(1-t.needs.food,0.,1.)); const selves::Ages ages(kin); kin_=kin;
        // The means of a house go by its place among the others: the larger ones are those of the rich, and what is alike is told apart by its number.
        { std::vector<int> homes; for (std::size_t i=0;i<t.plots.size();++i) if (t.plots[i].sleepers>0) homes.push_back(int(i)); const auto rank=[&](int i) { const auto& p=t.plots[std::size_t(i)]; return p.wealth+.12*dice(p.id,37); }; std::sort(homes.begin(),homes.end(),[&](int a, int b) { return std::pair{rank(a),a}<std::pair{rank(b),b}; });
            const double gini=kin.oneMother ? .05 : int(era)==0 ? wardrobe::kGathers : int(era)<3 ? wardrobe::kGardens : wardrobe::kPloughs; means_.assign(t.plots.size(),1.f); for (std::size_t i=0;i<homes.size();++i) means_[std::size_t(homes[i])]=float(wardrobe::means((double(i)+.5)/double(homes.size()),gini)*(.6+.8*kin.plenty)); }
        // Trades: the workers of a place first, then the shares of the town; who is a child or old is told by the number.
        struct Seat { int plot; Trade trade; }; std::vector<Seat> seats; for (std::size_t i=0;i<t.plots.size();++i) { const auto& p=t.plots[i]; if (stands(p)) for (int k=0;k<std::min(p.workers,kHouse);++k) seats.push_back({int(i),tradeOf(p.kind)}); }
        std::stable_sort(seats.begin(),seats.end(),[&](const Seat& a, const Seat& b) { return dice(t.plots[std::size_t(a.plot)].id,std::uint32_t(a.plot)+77)<dice(t.plots[std::size_t(b.plot)].id,std::uint32_t(b.plot)+77); }); std::size_t seat=0; int digs=pit_.node>=0 && pit_.node<int(t.nodes.size()) && pit_.spots>0 ? pit_.crew : 0; int counted=0; for (const auto& p:t.plots) if (stands(p)) counted+=std::min(p.sleepers,p.kind==nation::Kind::Hearth ? kCamp : kHouse); const double called=3.*digs/std::max(counted,1);
        for (std::size_t i=0;i<t.plots.size();++i) { const auto& p=t.plots[i]; if (p.gone<=year_ && p.gone<nation::kNever) continue;
            for (int k=0;k<std::min(p.sleepers,p.kind==nation::Kind::Hearth ? kCamp : kHouse);++k) { One q; q.id=p.id*std::uint32_t(kHouse)+std::uint32_t(k); q.home=int(i); const auto life=std::max(folk.lifeYears,10.);
                q.age=ages.of(key(q.id)); const double tall=selves::height(kin,q.age); q.trade=tall<kGoesAsChild ? Trade::Child : q.age>life*.78 ? Trade::Elder : Trade::Gather;      // so many of each as the law of deaths leaves (src/Selves.h)
                q.pace=folk.walkMps*(.86+.28*dice(q.id,3))*(q.child() ? std::sqrt(tall) : q.trade==Trade::Elder ? .66 : 1);      // legs swing as pendulums: a pace goes as the root of their length
                q.early=1.6*dice(q.id,4)-.8+(q.trade==Trade::Elder ? .4 : 0);
                if (q.trade==Trade::Gather && digs>0 && dice(q.id,23)<called) { q.trade=Trade::Digger; --digs; } else if (q.trade==Trade::Gather) { if (seat<seats.size() && dice(q.id,5)<.75) { q.work=seats[seat].plot; q.trade=seats[seat++].trade; } else q.trade=roving(dice(q.id,6)); }
                q.self=selves::self(kin,{key(q.id),(std::uint64_t(t.id)<<32|p.id)*0x9e3779b97f4a7c15ull,t.id,heavy(q.trade),risk(q.trade)},q.age,q.child() ? selves::kChild : 1); q.size=q.self.size;
                if (const auto it=old.find(q.id);it!=old.end()) { auto& o=it->second; o.home=q.home; o.work=q.work; o.trade=q.trade; o.todo.clear(); o.at=0; o.left=0; o.slot=o.group=0; o.leads=-1; if (o.node>=int(t.nodes.size())) o.node=0; q=std::move(o); } else { q.node=p.node; q.x=p.door.x; q.z=p.door.z; q.inside=q.indoors=true; if (!other) q.left=2+40*dice(q.id,7); }
                q.hearth=nearest(fires_,p,hearth_); q.well=city() ? nearest(wells,p,well_) : well_; if (q.hearth>=0) grown_[std::size_t(q.hearth)]+=q.trade!=Trade::Child; all_.push_back(std::move(q)); }
            if (p.kind==nation::Kind::Pen && stands(p)) { const int n=std::clamp(int(p.width*p.depth/14),2,9); for (int k=0;k<n;++k) { Tame q; q.id=p.id*32u+std::uint32_t(k); if (const auto it=herd.find(q.id);it!=herd.end()) q=it->second; else { q.size=.82+.3*dice(q.id,41); const auto s=within(p,dice(q.id,42),dice(q.id,43),1.2); q.x=q.tx=s.x; q.z=q.tz=s.z; q.turn=6.283*dice(q.id,44); q.left=9*dice(q.id,45); } q.pen=int(i); q.leader=0; tame_.push_back(q); } } }
    }

    /// One step. eye: metres of the town; threats: beasts of prey, the same metres.
    void step(Point eye, double dt, const Sky& sky, const std::vector<Point>& threats={}, const Free& free={}) {
        sky_=sky; free_=&free; if (all_.empty()) return; dt=std::clamp(dt,0.,.25); const bool jump=!placed_ || std::fabs(std::remainder(sky.hour-hour_,24.))>.6; hour_=sky.hour; placed_=true; threats_=threats; seconds_+=dt;
        if (jump) { slots_.clear(); for (auto& q:all_) { q.todo.clear(); q.at=0; q.slot=0; q.left=0; arrive(q); } }
        near_.clear(); const auto off2=[&](std::size_t i) { const double dx=all_[i].x-eye.x, dz=all_[i].z-eye.z; return dx*dx+dz*dz; }; for (std::size_t i=0;i<all_.size();++i) if (off2(i)<kReach*kReach) near_.push_back(i);
        if (near_.size()>kMost) { std::nth_element(near_.begin(),near_.begin()+kMost,near_.end(),[&](std::size_t a, std::size_t b) { return off2(a)<off2(b); }); near_.resize(kMost); std::sort(near_.begin(),near_.end()); }
        // Far from the camera the errands go on without walls and neighbours, a few times a second.
        std::size_t next=0; for (std::size_t i=0;i<all_.size();++i) { if (next<near_.size() && near_[next]==i) { ++next; live(all_[i],dt+all_[i].owed,true); all_[i].owed=0; } else if ((all_[i].owed+=dt)>.12) { live(all_[i],all_[i].owed,false); all_[i].owed=0; } } part(dt); if (manner_.known) regard(eye,dt); for (auto& q:tame_) graze(q,dt);
    }
    /// Places to keep clear of, metres of the town: carriers on their way. Until told otherwise.
    void yield(std::vector<Point> to) { carts_=std::move(to); }
    /// Places of those near the camera who are in the open.
    std::vector<Point> open() const { std::vector<Point> o; for (auto i:near_) if (!all_[i].inside) o.push_back({all_[i].x,all_[i].z}); return o; }
    /// Where their feet have worn the ground: a square map of the town, `half` metres to its edge, x east, rows from south to north; 255: bare. The errands of some days of everybody
    /// are laid over each other, so a trail is where many go, and a field, a well, the fire have their bare places. The roads are in it too. heals: how fast plants close it again (heals()).
    std::vector<std::uint8_t> worn(double half, int side, int turns=6, double heals=1) const {
        Dwellers d=*this; const Free anywhere; d.free_=&anywhere; d.threats_.clear(); d.sky_=Sky{}; std::vector<float> sum(std::size_t(side*side),0.f); const double cell=2*half/side;
        const auto tread=[&](double x, double z, float much) {      // a foot is smaller than a cell: shared among four
            if (pit_.node>=0 && offBy(x-pit_.x,z-pit_.z)<pit_.rim-1) return;      // the floor of a pit is bare all over
            const double u=(x/half*.5+.5)*side-.5, v=(z/half*.5+.5)*side-.5; const int i=int(std::floor(u)), j=int(std::floor(v)); if (i<0 || j<0 || i+1>=side || j+1>=side) return; const float a=float(u-i), b=float(v-j); auto* q=&sum[std::size_t(j*side+i)];
            q[0]+=much*(1-a)*(1-b); q[1]+=much*a*(1-b); q[side]+=much*(1-a)*b; q[side+1]+=much*a*b; };
        // Walls by squares of 24 metres, for a step asks only what stands about it.
        struct Wall { double x, z, r, doorX, doorZ, open; }; std::vector<Wall> walls; std::map<std::pair<int,int>,std::vector<int>> about; const auto square=[](double v) { return int(std::floor(v/24)); }; if (!flies()) for (const auto& p:town_.plots) if (solid(p.kind) && p.gone>year_ && p.built<=year_) { const double r=.5*std::min(p.width,p.depth)+.35*body_; for (int a=square(p.x-r);a<=square(p.x+r);++a) for (int b=square(p.z-r);b<=square(p.z+r);++b) about[{a,b}].push_back(int(walls.size())); walls.push_back({p.x,p.z,r,p.door.x,p.door.z,std::max(r-offBy(p.door.x-p.x,p.door.z-p.z),0.)+.9*body_}); }
        const auto beside=[&](double x0, double z0, double x1, double z1, auto&& f) { for (int a=square(std::min(x0,x1));a<=square(std::max(x0,x1));++a) for (int b=square(std::min(z0,z1));b<=square(std::max(z0,z1));++b) if (const auto at=about.find({a,b}); at!=about.end()) for (const int i:at->second) f(walls[std::size_t(i)]); }; std::vector<Wall> round;
        for (int t=0;t<turns;++t) { d.slots_.clear(); for (auto& q:d.all_) {
            const auto& home=d.town_.plots[std::size_t(q.home)]; const auto f=d.front(home); q.x=home.door.x+f.x*.55; q.z=home.door.z+f.z*.55; q.node=home.node; q.inside=q.indoors=false; q.leads=-1; q.turnNo=std::uint32_t(5000+t*7); q.aim=t%6==4 ? Aim::Meal : t%6==5 ? Aim::Rest : Aim::Work; d.plan(q);
            double x=q.x, z=q.z; const double own=(dice(q.id,81+std::uint32_t(t))+dice(q.id,91+std::uint32_t(t))-1)*.7*body_;      // nobody treads in the very same line
            for (auto& s:q.todo) if (!s.inside) beside(s.x,s.z,s.x,s.z,[&](const Wall& p) { const double ex=s.x-p.x, ez=s.z-p.z, m=offBy(ex,ez); if (m<p.r && m>1e-6 && offBy(s.x-p.doorX,s.z-p.doorZ)>1.3*body_) { s.x=p.x+ex/m*p.r; s.z=p.z+ez/m*p.r; } });      // where a road runs under a house that came later, they walk beside it
            for (const auto& s:q.todo) { const double dx=s.x-x, dz=s.z-z, l=offBy(dx,dz); if (l>1e-3) { round.clear(); if (l>2 && !s.inside) beside(x,z,s.x,s.z,[&](const Wall& p) { const double u=std::clamp(((p.x-x)*dx+(p.z-z)*dz)/(l*l),0.,1.); if (offBy(x+dx*u-p.x,z+dz*u-p.z)<p.r && std::none_of(round.begin(),round.end(),[&](const Wall& o) { return o.x==p.x && o.z==p.z; })) round.push_back(p); });      // a house in the way is gone round, also one's own when its door looks away
                    for (double w=0;w<l;w+=cell*.5) { const double k=w/l, px=x+dx*k, pz=z+dz*k, bend=own+.6*body_*(std::sin(px*.23+pz*.11)+std::sin(pz*.31-px*.17+1.3))*std::sin(kPi*k)*std::min(1.,l/12); double at=px+dz/l*bend, to=pz-dx/l*bend; for (const auto& h:round) { const double ex=at-h.x, ez=to-h.z, m=offBy(ex,ez), far=h.r*(1+.35*std::exp(-m/h.r)); if (m<far && m>1e-6 && offBy(at-h.doorX,to-h.doorZ)>h.open) { at=h.x+ex/m*far; to=h.z+ez/m*far; } } tread(at,to,float(cell*.5/1.1)); } }
                if (!s.inside && s.seconds>4) for (int k=0;k<7;++k) { const double a=k*2.4+q.id, r=.32*body_*std::sqrt(double(k)); tread(s.x+r*std::sin(a),s.z+r*std::cos(a),.22f); } x=s.x; z=s.z; } } }
        std::vector<std::uint8_t> out(sum.size()); for (std::size_t i=0;i<sum.size();++i) out[i]=std::uint8_t(255*(1-std::exp(-sum[i]*1.1f/float(cell*heals))+.5f/255)); return out;
    }
    /// How fast a trodden meadow closes again, against one of a mild wet land: plants need water and warmth for it, and in the wood and the steppe alike most of them bear about one step a day for a year before half are gone.
    /// GIVEN(trodden): trampling trials on Earth find that 25 to 500 passes take half the cover, by the plants.
    static double heals(double warmC, double rainMm) { return .3+1.1*std::clamp((warmC+4)/22,0.,1.)*std::clamp(rainMm/1100,0.,1.2); }
    /// The models of the page: numbers of Herd::kind(), -1: not here yet.
    struct Look { std::array<int,2> grown{-1,-1}; int elder=-1, child=-1, tame=-1; bool castes=false; };      // castes: grown and elder are who digs, who guards and who nurses
    static constexpr std::uint32_t kFirst=0xd0000000u;
    /// Everybody near the camera who is not behind a door, as Herd.h draws them. up, x, z: the middle of the town, its east and north; stride(kind): metres of one cycle of the walk.
    template<class Stride> std::vector<Beast> beasts(Vec up, Vec x, Vec z, double radius, const Look& look, const Stride& stride, const Haul* haul=nullptr) const {
        std::vector<Beast> out; const bool burns=sky_.dark>.05; const auto put=[&](Beast& b, double px, double pz, double turn, double walked) { b.dir=planet::normalize(up*radius+x*px+z*pz); Vec e=planet::cross({0,1,0},b.dir); e=planet::length(e)>1e-9 ? planet::normalize(e) : Vec{1,0,0}; const Vec n=planet::cross(b.dir,e), w=x*std::sin(turn)+z*std::cos(turn); b.heading=std::atan2(planet::dot(w,e),planet::dot(w,n)); b.phase=walked/std::max(stride(b.kind)*b.size,.05); };
        for (auto i:near_) { const auto& q=all_[i]; if (q.inside) continue; Beast b; b.id=kFirst+(q.id&0x0fffffffu); b.kind=q.child() ? look.child : look.castes ? caste(look,key(q.id)) : q.trade==Trade::Elder ? look.elder : look.grown[q.id&1]; if (b.kind<0) b.kind=look.grown[0]; if (b.kind<0) continue; b.size=float(q.child() && look.child>=0 && b.kind==look.child ? q.size/selves::kChild : q.size); b.self=q.self; const auto coat=this->coat(q); for (int i=0;i<3;++i) b.tint[i]=float(coat[std::size_t(i)]); b.need=need(q); b.was=q.was; b.act=q.act; b.blend=float(q.blend); b.led=true; b.gaze=q.gaze; b.nod=q.nod; b.stalks=manner_.gaze==aiverse::genesis::manners::Gaze::Stalks; const double felt=shows(q); if (const double k=felt*manner_.use(moodOf(q.act),SignalPart::Colour);k>0) flush(b.tint,moodOf(q.act),k); put(b,q.x,q.z,q.turn,q.walked); if (flies()) if (!q.sky.empty() || air_.perch(q.x,q.z)>=0) { b.flies=true; b.high=q.sky.empty() ? air_.floor(q.x,q.z) : q.y; }
            double most=0; const auto lamp=[&](double x, double y, double z, double r, double g, double bl) { const double dx=x-q.x, dz=z-q.z, s=std::sin(q.turn), c=std::cos(q.turn), power=std::max({r,g,bl})/(.3+dx*dx+dz*dz); if (power<=most) return; most=power; b.lamp={dz*s-dx*c,y,dx*s+dz*c}; b.glow[0]=float(r); b.glow[1]=float(g); b.glow[2]=float(bl); };
            if (burns) for (const int f:fires_) { const Point fire{town_.plots[std::size_t(f)].x,town_.plots[std::size_t(f)].z}; if (offBy(fire.x-q.x,fire.z-q.z)>=14*body_) continue; const double k=sky_.dark*(.9+.1*std::sin(seconds_*9.1)*std::sin(seconds_*5.3+1)); lamp(fire.x,.55*body_,fire.z,1.5*k*heart_[0],1.5*k*heart_[1],1.5*k*heart_[2]); }
            if (customs_.speech==Speech::Flash && q.group && !strides(q.act)) { const auto& l=customs_.light; const double tall=folk_.heightM*q.size, k=says(q)*(.25+.75*sky_.dark); lamp(q.x+.42*body_*std::sin(q.turn),.66*tall,q.z+.42*body_*std::cos(q.turn),.55*k*l[0],.55*k*l[1],.55*k*l[2]); }
            if (const double k=felt*manner_.use(moodOf(q.act),SignalPart::Light)*(.2+.8*sky_.dark);k>0) { const auto& l=customs_.light; const double tall=folk_.heightM*q.size; lamp(q.x+.4*body_*std::sin(q.turn),.66*tall,q.z+.4*body_*std::cos(q.turn),.6*k*l[0],.6*k*l[1],.6*k*l[2]); }
            out.push_back(b); }
        if (look.tame>=0) for (const auto& q:tame_) { Beast b; b.id=kFirst+0x08000000u+(q.id&0x07ffffffu); b.kind=look.tame; b.size=float(q.size); b.was=q.was; b.act=q.act; b.blend=float(q.blend); put(b,q.x,q.z,q.turn,q.walked); out.push_back(b); }
        // Who walks beside a carrier, and the beast that bears or draws it.
        if (haul) for (const auto& w:haul->all()) { if (!w.led || w.out<=0) continue; Point at; Beast b; b.was=Deed::Stand; b.act=Deed::Walk; b.blend=float(std::clamp(w.pace/.7,0.,1.)); for (int k=0;haul->walker(w,at,k);++k) { b.id=kFirst+0x0c000000u+((w.id*8u+std::uint32_t(k))&0x03ffffffu); const auto who=(w.id+std::uint32_t(k))&1; b.kind=look.grown[who]>=0 ? look.grown[who] : look.grown[0]; const auto own=key(w.id*8u+std::uint32_t(k)+0x0c000000u); b.self=selves::self(kin_,{own,own+1,town_.id,.9,1},kin_.grownYears+(.7*kin_.lifeYears-kin_.grownYears)*dice(w.id+std::uint32_t(k)*977u,2)); b.size=b.self.size; const auto coat=clothes(w.id+std::uint32_t(k)*977u,w.id*8u+std::uint32_t(k)); for (int i=0;i<3;++i) b.tint[i]=float(coat[std::size_t(i)]); b.need={true,float(sky_.warm),float(sky_.rain),.75f,.45f,1.f,false,w.id+std::uint32_t(k)*977u,w.id*8u+std::uint32_t(k)}; if (b.kind>=0) { put(b,at.x,at.z,w.turn,w.walked+.37*k); out.push_back(b); } }
            if (look.tame>=0) for (int k=0;haul->beast(w,at,k);++k) { b.id=kFirst+0x0c000000u+((w.id*8u+4u+std::uint32_t(k))&0x03ffffffu); b.kind=look.tame; b.size=float(haul->cart().known ? 1 : w.size/body_); put(b,at.x,at.z,w.turn,w.walked+.21*k); out.push_back(b); } }
        return out;
    }
    /// What one of them has dressed for: the air they went out into, their work, their age and what their house can pay (src/Wardrobe.h).
    wardrobe::Need need(const One& q) const {
        wardrobe::Need n; n.on=true; n.airC=q.airC; n.rain=q.rain; n.work=float(q.trade==Trade::Elder ? .1 : heavy(q.trade)); n.life=float(q.age/std::max(folk_.lifeYears,1.)); n.child=q.child(); n.self=q.id; n.house=q.home>=0 ? town_.plots[std::size_t(q.home)].id : q.id; n.means=q.home>=0 && std::size_t(q.home)<means_.size() ? means_[std::size_t(q.home)] : 1.f; return n; }
    /// What they wear: a house has its colour, light, dark, red or grey, and everybody a shade of their own.
    std::array<double,3> coat(const One& q) const { return clothes(q.home>=0 ? town_.plots[std::size_t(q.home)].id : q.id,q.id); }
    static std::array<double,3> clothes(std::uint32_t house, std::uint32_t id) {
        static constexpr double of[6][3]{{1.02,1,.97},{.60,.54,.50},{.98,.70,.52},{1.24,1.22,1.18},{.74,.77,.84},{.86,.74,.58}}; const auto &a=of[std::size_t(dice(house,30)*6)%6], &b=of[std::size_t(dice(id,34)*6)%6];
        const double other=dice(id,35)<.3 ? .75 : .18*dice(id,36), shade=.88+.24*dice(id,31); std::array<double,3> o; for (std::size_t i=0;i<3;++i) o[i]=(a[i]+(b[i]-a[i])*other)*shade; return o;
    }
    /// What somebody bears, as their people came to it (src/Borne.h): full on the way back, and the empty vessel on the way there. x, z: metres of the town, lift: over the ground under them; turn: where it looks.
    // GIVEN(errands): who fetches what: diggers earth, builders what the house is made of, smiths and two gatherers in five fuel, who comes from a well water, the others food. By how many hours a year each load takes a house.
    borne::Load bears(const One& q) const { using borne::Load; if (q.wet) return Load::Water; switch (q.trade) { case Trade::Digger: return Load::Earth; case Trade::Build: return Load::Build; case Trade::Smith: case Trade::Craft: return Load::Fuel; case Trade::Gather: return dice(q.id,61)<.4 ? Load::Fuel : Load::Food; default: return Load::Food; } }
    struct Held { borne::Load what=borne::Load::Food; bool full=true; double x=0, z=0, lift=0, turn=0, size=1; std::uint32_t id=0; };
    std::vector<Held> held(Point eye, double within=110) const {
        using borne::By; std::vector<Held> o; if (burdens.empty()) return o; for (auto i:near_) { const auto& q=all_[i]; if (q.inside || q.child() || q.at>=q.todo.size() || offBy(q.x-eye.x,q.z-eye.z)>within) continue; const bool full=q.todo[q.at].carry && (q.act==Deed::Carry || !q.sky.empty() || q.act==Deed::Stand || q.act==Deed::Look); if (!full && (!(strides(q.act) || !q.sky.empty()) || q.act==Deed::Run || std::none_of(q.todo.begin()+std::ptrdiff_t(q.at),q.todo.end(),[](const Step& s) { return s.carry; }))) continue;
            const auto load=bears(q); const auto* b=borne::on(burdens,year_,load); if (!b || (!full && b->in<int(borne::In::Pot))) continue; const double tall=folk_.heightM*q.size, s=std::sin(q.turn), c=std::cos(q.turn), bob=strides(q.act) ? .008*tall*std::sin(q.walked*7/tall) : 0, r=b->radius*q.size, half=b->in==int(borne::In::Tied) ? r : b->high*q.size/2; double ahead=0, side=0, up=.5*tall;
            switch (By(b->by)) { case By::Hands: ahead=.09*tall+r; up=.55*tall; break; case By::Back: ahead=-.07*tall-r; up=.64*tall; break; case By::Head: up=tall+half; break; case By::Shoulder: side=.12*tall; up=.82*tall+half; break; case By::Yoke: up=.83*tall; ahead=-.03*tall; break; case By::Top: up=.62*tall+half; ahead=-.2*tall; break; case By::Under: ahead=.10*tall; up=.30*tall-half; break; default: ahead=-.45*tall-r; up=.45*tall; }
            o.push_back({load,full,q.x+s*ahead+c*side,q.z+c*ahead-s*side,lift(q)+up+bob,q.turn,q.size,q.id}); }
        return o;
    }
    std::vector<borne::Burden> burdens;      // what they carry by hand (Town::burdens); nothing: nobody reckoned it, and nothing is shown
    /// How brightly somebody shines who speaks with light, 0..1: in a meeting a wave runs through the figure, among few it is a pattern by turns.
    double says(const One& q) const {
        if (!q.group || strides(q.act)) return 0; if (q.group==1) { const double u=q.order*2.2-seconds_*.42, w=.5+.5*std::cos(2*kPi*u); return std::pow(w,5)*(.8+.2*dice(q.id,33)); }
        const auto turn=std::uint32_t(seconds_/4.5), who=std::uint32_t(dice(q.group,turn)*3); if (q.slot%3!=who) return .06; const double t=seconds_*5; const auto n=std::uint32_t(t); const double a=dice(q.group^turn*977u,n)>.42, b=dice(q.group^turn*977u,n+1)>.42, f=t-n; return a+(b-a)*f*f*(3-2*f);
    }
    /// Words that began within the last `dt` seconds, of a people that is heard when it speaks: f(who, force 0..1, pitch 0..1). In a meeting all speak in a wave, among few one by turns.
    template<class F> void words(double dt, const F& f) const {
        if (manner_.known) for (auto i:near_) { const auto& q=all_[i]; if (q.inside || !feels(q.act)) continue; const auto m=moodOf(q.act); const double k=manner_.use(m,SignalPart::Voice); if (k<=0) continue; const double each=m==SignalMood::Anger ? .9 : m==SignalMood::Greet ? 1.2 : .6, t=seconds_/each+dice(q.id,64); if (std::floor(t)==std::floor(t-dt/each)) continue; f(q,k*(m==SignalMood::Anger ? .9 : m==SignalMood::Fear ? .7 : .5),m==SignalMood::Anger ? .1 : m==SignalMood::Fear ? .95 : .4+.4*dice(q.id,std::uint32_t(t))); }      // a threat is low, as from a large body, a cry of fear high
        if (customs_.speech==Speech::Flash || customs_.speech==Speech::Roots) return; const double each=customs_.speech==Speech::Knock ? .38 : customs_.speech==Speech::Thrum ? 1.7 : .56;
        for (auto i:near_) { const auto& q=all_[i]; if (q.inside || !q.group || strides(q.act)) continue; const double t=(q.group==1 ? seconds_-q.order*5.2 : seconds_)/each, was=t-dt/each; const auto n=std::int64_t(std::floor(t)); if (n==std::int64_t(std::floor(was))) continue; const auto k=std::uint32_t(n);
            if (q.group==1) { if (k%8<3 && q.id%5==0) f(q,.55,.35+.3*dice(k%8,5)); continue; } const auto turn=std::uint32_t(seconds_/4.5), who=std::uint32_t(dice(q.group,turn)*3); if (q.slot%3==who && dice(q.group^turn*977u,k)>.3) f(q,.35+.4*dice(q.id,k),dice(q.id,k*3u)); }
    }
    const Customs& customs() const { return customs_; }
    const std::vector<One>& all() const { return all_; }
    const std::vector<Tame>& tame() const { return tame_; }
    const nation::Town& town() const { return town_; }
    /// Those of all() that are counted now.
    const std::vector<std::size_t>& near() const { return near_; }
    /// Share of the people who are not asleep: for windows seen from afar.
    double awake(double hour, std::int64_t day=0) const { int n=0; constexpr int all=72; for (int i=0;i<all;++i) n+=customs_.aim(hour,day,std::uint32_t(i),1.6*dice(std::uint32_t(i),4)-.8)!=Aim::Sleep; return double(n)/all; }
    /// Somebody sits at home and is not asleep.
    bool lit(std::uint32_t plot) const { for (const auto& q:all_) if (q.home>=0 && town_.plots[std::size_t(q.home)].id==plot && q.inside && q.indoors && q.aim!=Aim::Sleep) return true; return false; }
    /// Where the fire of the town burns: the middle of its hearth; false without one.
    bool fire(Point& at) const { if (hearth_<0) return false; const auto& p=town_.plots[std::size_t(hearth_)]; at={p.x,p.z}; return true; }
    static const char* name(Trade t) { static constexpr const char* n[kTrades]{"child","gatherer","hunter","farmer","herder","craftsman","smith","builder","trader","learned","fisher","elder","digger"}; return n[int(t)]; }
    static double dice(std::uint32_t a, std::uint32_t b) { std::uint32_t h=a*2654435761u^(b+1)*0x9e3779b1u; h^=h>>15; h*=0x85ebca6bu; h^=h>>13; h*=0xc2b2ae35u; h^=h>>16; return double(h)/4294967296.; }
    static bool roofed(nation::Kind k) { using K=nation::Kind; return k==K::Home || k==K::Store || k==K::Hall || k==K::Workshop || k==K::Smithy; }
    /// Walls nobody walks through.
    static bool solid(nation::Kind k) { using K=nation::Kind; return k==K::Home || k==K::Store || k==K::Workshop || k==K::Smithy || k==K::Hall || k==K::Mill || k==K::Factory || k==K::Power || k==K::Tower || k==K::Mast || k==K::Shrine; }

    /// A number of their own of somebody of this people, the same whenever one asks.
    static std::uint64_t key(std::uint32_t id) { return (std::uint64_t(id)+1)*0x9e3779b97f4a7c15ull; }
    /// Which body one of a house with one mother has: who digs, who guards, who nurses.
    int caste(const Look& look, std::uint64_t key) const { const int w=selves::work(kin_,key); return w==0 ? look.grown[0] : w==1 ? look.grown[1] : look.elder; }

    /// The five deeds that say how somebody feels.
    static bool feels(Deed d) { return d==Deed::Greet || d==Deed::Threat || d==Deed::Fear || d==Deed::Play; }

private:
    static constexpr double kGoesAsChild=.775;      // height: between the body made for a child and the one of a grown one, as many times from either
    /// How hard the body works, and how often it is hurt against who stays at home.
    static double heavy(Trade t) { switch (t) { case Trade::Smith: case Trade::Digger: return 1; case Trade::Build: return .9; case Trade::Farm: case Trade::Fish: return .7; case Trade::Hunt: case Trade::Gather: case Trade::Herd: return .6; case Trade::Trade: return .2; case Trade::Study: return 0; default: return .4; } }
    static double risk(Trade t) { return t==Trade::Hunt ? 3 : t==Trade::Smith || t==Trade::Build || t==Trade::Digger || t==Trade::Fish ? 2 : 1; }
    using SignalPart=aiverse::genesis::manners::Part; using SignalMood=aiverse::genesis::manners::Mood;
    using Kind=nation::Kind; using Plot=nation::Plot;
    static constexpr double kPi=3.14159265358979323846;
    static double turned(double a) { return std::remainder(a,2*kPi); }
    /// A city has squares, each with its own fire; the errands of its people lie between the houses.
    bool city() const { return fires_.size()>1; }
    int nearest(const std::vector<int>& of, const Plot& to, int none) const { int best=none; double least=1e18; for (const int i:of) if (const double d=offBy(town_.plots[std::size_t(i)].x-to.x,town_.plots[std::size_t(i)].z-to.z);d<least) { least=d; best=i; } return best; }
    int aside(int least) const { return std::max(least,int(town_.plots.size())+1); }      // seats that belong to no plot are numbered from here on
    bool stands(const Plot& p) const { return p.progress>=1 && p.gone>year_; }
    static Trade tradeOf(Kind k) { switch (k) { case Kind::Field: return Trade::Farm; case Kind::Pen: return Trade::Herd; case Kind::Smithy: return Trade::Smith; case Kind::Market: return Trade::Trade; case Kind::Hall: case Kind::Shrine: return Trade::Study; case Kind::Dock: return Trade::Fish; case Kind::Store: return Trade::Gather; default: return Trade::Craft; } }
    Trade roving(double u) const { const auto& j=town_.jobs; const double w=j.gather+.25*j.farm+.4*town_.needs.wood, h=j.hunt, b=j.build+.05; u*=w+h+b; return u<w ? Trade::Gather : u<w+h ? Trade::Hunt : Trade::Build; }
    Point front(const Plot& p) const { return {std::sin(p.heading),std::cos(p.heading)}; }
    /// A place of the plot by shares of its width and depth, `edge` metres from its rim.
    static Point within(const Plot& p, double u, double v, double edge) { const double a=(u-.5)*std::max(p.width-2*edge,.2), b=(v-.5)*std::max(p.depth-2*edge,.2), s=std::sin(p.heading), c=std::cos(p.heading); return {p.x+c*a+s*b,p.z-s*a+c*b}; }
    bool free(double x, double z) const { return (!*free_ || (*free_)(x,z)) && !holed({x,z}); }
    /// In the pit or on its heap, where nobody has an errand but those who dig.
    bool holed(Point p) const { return pit_.node>=0 && (offBy(p.x-pit_.x,p.z-pit_.z)<pit_.rim+1.5 || offBy(p.x-pit_.heapX,p.z-pit_.heapZ)<pit_.heap+1); }
    bool open(Point a, Point b) const { const int n=2+int(offBy(b.x-a.x,b.z-a.z)/6); for (int i=1;i<=n;++i) if (!free(a.x+(b.x-a.x)*i/n,a.z+(b.z-a.z)*i/n)) return false; return true; }

    // ----- what the hour asks -----
    bool foul() const { return sky_.rain>.45 || sky_.storm>.4 || sky_.warm<folk_.coldC || sky_.warm>folk_.hotC; }
    Aim aim(const One& q) const {
        if (!threats_.empty()) { double d=1e9; for (const auto& t:threats_) d=std::min(d,offBy(t.x-q.x,t.z-q.z)); if (d<(q.aim==Aim::Flee || q.aim==Aim::Defend ? 110 : 70)) { if (q.inside) return q.aim; return q.trade==Trade::Hunt || (q.trade==Trade::Smith && d<40) ? Aim::Defend : Aim::Flee; } }
        const Aim a=customs_.aim(sky_.hour,sky_.day,q.id,q.early,q.child()); if (a==Aim::Sleep) return a; return foul() && dice(q.id,8)<.55+.6*std::max({sky_.rain,sky_.storm,double(sky_.warm<folk_.coldC)}) ? Aim::Shelter : a;
    }

    // ----- on wings -----
    static constexpr std::uint32_t kAloft=900000;      // from here on count the houses that hang
    const aloft::Perch* perch(const Plot& p) const { return flies() && p.id>=kAloft && p.id-kAloft<air_.perches().size() ? &air_.perches()[p.id-kAloft] : nullptr; }
    /// The town as they live in it: under every roof of the plan slept somebody who has a bed up in the air now.
    nation::Town hung(nation::Town t, double year) const {
        int beds=0; for (const auto& p:t.plots) if (solid(p.kind) && p.progress>=1 && p.gone>year) beds+=p.sleepers; std::erase_if(t.plots,[&](const Plot& p) { return solid(p.kind) || (p.kind!=Kind::Hearth && air_.perch(p.x,p.z)>=0); });
        const auto& all=air_.perches(); if (!beds) beds=t.population; for (std::size_t i=0;i<all.size();++i) { const auto& h=all[i]; Plot p; p.id=kAloft+std::uint32_t(i); p.kind=Kind::Home; p.x=h.x; p.z=h.z; const auto in=h.out(h.hold.in[0],h.hold.in[1]), to=h.out(h.hold.in[0]+h.hold.out[0],h.hold.in[1]+h.hold.out[1]); p.door={in[0],in[1]}; p.heading=std::atan2(to[0]-in[0],to[1]-in[1]); p.width=p.depth=2*h.hold.half; p.progress=1; p.sleepers=int((i+1)*std::size_t(beds)/all.size()-i*std::size_t(beds)/all.size()); t.plots.push_back(p); }
        return t;
    }
    /// The plan knows nothing of what hangs over it: a place under somebody's walls is one on the boards before their door.
    void bare(Step& s) const { if (!flies() || s.inside) return; const int p=air_.perch(s.x,s.z); if (p<0) return; const auto& h=air_.perches()[std::size_t(p)]; const auto in=h.in(s.x,s.z); if ((in[0]-h.hold.in[0])*h.hold.out[0]+(in[1]-h.hold.in[1])*h.hold.out[1]>-.25) return; const auto to=h.landing(.55,std::remainder(s.x+s.z,2.)); s.x=to[0]; s.z=to[1]; }
    /// Off the ground and on the way there; from the middle of another way too.
    void launch(One& q, const Step& s) { const bool up=!q.sky.empty(); const aloft::Point3 from{q.x,up ? q.y : air_.floor(q.x,q.z),q.z}, to{s.x,air_.floor(s.x,s.z),s.z}; q.sky=air_.way(from,to,1.6*body_*dice(q.id,88)); q.goal={s.x,s.z}; q.gone=0; if (!up) q.fast=0; q.y=from.y; q.inside=q.indoors=false; go(q,Deed::Fly); }
    /// True: they are in the air, or just left it.
    bool soar(One& q, const Step& s, double dt) {
        const double far=offBy(s.x-q.x,s.z-q.z); if (q.sky.empty()) { if (q.left>0 || s.inside || (far<2.2*body_ && air_.perch(q.x,q.z)==air_.perch(s.x,s.z))) return false; launch(q,s); } else if (offBy(q.goal.x-s.x,q.goal.z-s.z)>.05) launch(q,s);
        const double all=double(q.sky.size()-1)*kSky, most=wing_*(q.child() ? .8 : q.trade==Trade::Elder ? .75 : 1)*(s.run ? 1.35 : 1)*(.9+.2*dice(q.id,89)), grab=2.2; q.fast=std::min({q.fast+grab*dt,most,.25+std::sqrt(2*grab*std::max(all-q.gone,0.))}); q.gone+=q.fast*dt; follow(q,dt);
        if (q.gone>=all) { q.sky.clear(); q.x=s.x; q.z=s.z; q.fast=0; go(q,Deed::Stand); } return true;
    }
    static constexpr double kSky=.5;      // metres from point to point of a way, more or less
    void follow(One& q, double dt) {
        const double at=std::clamp(q.gone/kSky,0.,double(q.sky.size()-1)); const std::size_t i=std::min(std::size_t(at),q.sky.size()-1), j=std::min(i+1,q.sky.size()-1), k=std::min(i+3,q.sky.size()-1); const double f=at-double(i); const auto &a=q.sky[i], &b=q.sky[j], &c=q.sky[k]; q.x=a.x+(b.x-a.x)*f; q.z=a.z+(b.z-a.z)*f; q.y=a.y+(b.y-a.y)*f;
        const double dx=c.x-a.x, dz=c.z-a.z, tx=offBy(dx,dz)>.2 ? dx : q.goal.x-q.x, tz=offBy(dx,dz)>.2 ? dz : q.goal.z-q.z; if (offBy(tx,tz)>.3) q.turn=turned(q.turn+std::clamp(turned(std::atan2(tx,tz)-q.turn),-3.4*dt,3.4*dt));
    }
    /// To the boards before the door of a neighbour, and a word there.
    bool visit(One& q, double seconds) {
        if (!flies()) return false; for (std::uint32_t k=0;k<6;++k) { const int i=int(dice(q.id,900+q.turnNo*7+k)*double(town_.plots.size())); const auto& p=town_.plots[std::size_t(i)]; const auto* h=perch(p); if (!h || i==q.home) continue; const int s=claim(q,i,2); if (s<0) continue; const auto at=h->landing(.62,s ? .9 : -.9), other=h->landing(.62,s ? -.9 : .9);
            const bool two=slots_.count(seatKey(i,1-s))>0; for (int n=0;n<4;++n) stay(q,at[0],at[1],n%2 ? Deed::Sit : two ? (n ? Deed::Talk : greets()) : Deed::Look,seconds/4*(.6+.8*dice(q.id,910+q.turnNo+std::uint32_t(n))),std::atan2(other[0]-at[0],other[1]-at[1])); return true; }
        return false;
    }

    // ----- errands -----
    void to(One& q, double x, double z, bool carry=false, bool run=false) { q.todo.push_back({x,z,Deed::Stand,0,NAN,carry,run,false,-1}); }
    void stay(One& q, double x, double z, Deed d, double seconds, double face=NAN, bool carry=false, bool run=false) { q.todo.push_back({x,z,d,seconds,face,carry,run,false,-1}); }
    /// Along the roads to a node, on the right hand side.
    void along(One& q, int node, bool carry=false, bool run=false) {
        if (node<0 || node>=int(town_.nodes.size()) || q.node==node) return; if (flies()) { q.node=node; return; } std::vector<int> each; const auto way=streets_.way(town_,q.node,node,&each); if (way.empty()) { q.node=node; return; } const double wide=town_.roads[std::size_t(each.back())].width;
        const double side=std::min(.42,.12+wide*.12)+wide*.16*dice(q.id,9); 
        for (std::size_t i=0;i<way.size();++i) { const Point a=way[i ? i-1 : 0], b=way[i+1<way.size() ? i+1 : i]; const double dx=b.x-a.x, dz=b.z-a.z, l=std::max(offBy(dx,dz),1e-6); Point p{way[i].x+dz/l*side,way[i].z-dx/l*side};
            for (const int f:fires_) if (const Point fire{town_.plots[std::size_t(f)].x,town_.plots[std::size_t(f)].z}; std::fabs(p.x-fire.x)<square()) if (const double d=offBy(p.x-fire.x,p.z-fire.z), r=square();d<r) { double ux=p.x-fire.x, uz=p.z-fire.z; if (d<.8) { ux=dz/l; uz=-dx/l; } const double m=std::max(offBy(ux,uz),1e-6); p={fire.x+ux/m*r,fire.z+uz/m*r}; }      // round the square and those who meet there
            to(q,p.x,p.z,carry,run);
            // Not everybody walks straight through: one looks round, puts the load down, waits at the edge of the road for who comes behind.
            if (!run && i>0 && i+1<way.size() && (pit_.node<0 || offBy(way[i].x-pit_.x,way[i].z-pit_.z)>pit_.rim+4) && dice(q.id,600+q.turnNo*23+std::uint32_t(i))<.10) { const double out=(side+.9*body_)*(1+.5*dice(q.id,601+q.turnNo)), u=dice(q.id,602+q.turnNo*5+std::uint32_t(i)); const Point e{way[i].x+dz/l*out,way[i].z-dx/l*out}; if (walled(e,.4*body_)<0 && free(e.x,e.z)) stay(q,e.x,e.z,u<.35 ? Deed::Look : u<.55 ? Deed::Sit : u<.75 ? Deed::Talk : Deed::Stand,5+16*dice(q.id,603+q.turnNo+std::uint32_t(i)),std::atan2(-dz,dx)+2.2*(dice(q.id,604+q.turnNo)-.5),carry && u>.75); } }
        q.node=node;
    }
    void toDoor(One& q, const Plot& p, bool carry=false, bool run=false) { if (const auto* h=perch(p)) { const auto at=h->landing(.6,1.6*dice(q.id,87)-.8); if (run) to(q,at[0],at[1],carry,run); else stay(q,at[0],at[1],Deed::Look,.8+1.6*dice(q.id,86+q.turnNo),NAN,carry); return; } along(q,p.node,carry,run); const auto f=front(p); to(q,p.door.x+f.x*.55,p.door.z+f.z*.55,carry,run); }
    void enter(One& q, int plot, double seconds, bool carry=false, bool run=false) { const auto& p=town_.plots[std::size_t(plot)]; toDoor(q,p,carry,run); const auto f=front(p); Step s; s.x=p.door.x-f.x*.45; s.z=p.door.z-f.z*.45; if (const auto* h=perch(p)) { const auto in=h->inside(); s.x=in[0]; s.z=in[1]; } s.seconds=seconds; s.carry=carry; s.run=run; s.inside=true; q.todo.push_back(s); }
    void leave(One& q, const Plot& p, bool carry=false) { if (const auto* h=perch(p)) { const auto at=h->landing(.6,1.6*dice(q.id,87)-.8); stay(q,at[0],at[1],dice(q.id,85+q.turnNo)<.4 ? Deed::Sit : Deed::Look,1.5+5*dice(q.id,84+q.turnNo),p.heading,carry); return; } const auto f=front(p); to(q,p.door.x+f.x*.55,p.door.z+f.z*.55,carry); }
    static std::uint32_t seatKey(int plot, int slot) { return std::uint32_t(plot+1)*512u+std::uint32_t(slot); }
    /// A seat of `n` at a place that nobody has, -1: all are taken.
    int claim(One& q, int plot, int n) { if (q.slot) { slots_.erase(q.slot); q.slot=0; } if (n<=0) return -1; const int from=int(dice(q.id,100+q.turnNo)*n); for (int k=0;k<n;++k) { const int s=(from+k)%n; const auto key=seatKey(plot,s); if (slots_.count(key)) continue; slots_[key]=q.id; q.slot=key; return s; } return -1; }
    double square() const { return 9.4*body_; }      // metres round the fire that no way crosses
    double ring(int i) const { return (1.75+.95*i)*body_; }
    int find(Kind k, std::uint32_t salt, const One& q) const {
        if (city()) { int best=-1; double least=1e18; const auto& h=town_.plots[std::size_t(q.home)]; for (std::size_t i=0;i<town_.plots.size();++i) if (const auto& p=town_.plots[i]; p.kind==k && stands(p)) if (const double d=(offBy(p.x-h.x,p.z-h.z)+20)*(.5+dice(salt,std::uint32_t(i)));d<least) { least=d; best=int(i); } return best; }      // one of the nearest
        int n=0, best=-1; for (std::size_t i=0;i<town_.plots.size();++i) if (town_.plots[i].kind==k && stands(town_.plots[i]) && salt%std::uint32_t(++n)==0) best=int(i); return best; }
    /// At the fire: rings of seats that look at it.
    bool sit(One& q, double seconds) {
        if (q.hearth<0) return false; const auto& p=town_.plots[std::size_t(q.hearth)]; constexpr int count[3]{8,13,18}; int s=claim(q,q.hearth,8), row=0, base=0; if (s<0) { s=claim(q,q.hearth,39); if (s<0) return false; while (s>=base+count[row]) base+=count[row++]; }
        const double a=2*kPi*(s-base+.5*(row%2))/count[row]+.13*(dice(q.id,11)-.5), r=ring(row); const Point at{p.x+r*std::sin(a),p.z+r*std::cos(a)}; along(q,p.node); if (row==0) to(q,p.x+ring(2)*1.15*std::sin(a),p.z+ring(2)*1.15*std::cos(a)); const double face=std::atan2(p.x-at.x,p.z-at.z);
        for (int i=0;i<4;++i) stay(q,at.x,at.z,row<2 ? (dice(q.id,140+q.turnNo*5+std::uint32_t(i))<.2 ? Deed::Talk : manner_.known && dice(q.id,150+q.turnNo*5+std::uint32_t(i))<.45 ? Deed::Rest : Deed::Sit) : i%2 ? Deed::Talk : Deed::Stand,seconds/4*(.7+.6*dice(q.id,120+q.turnNo+std::uint32_t(i))),face); return true;
    }
    /// How one looks who speaks or listens: with light they stand still, through the ground they sit with their backs to each other, who knocks does it with a stone.
    Deed speaks(bool tells, int turn) const { switch (customs_.speech) { case Speech::Roots: return Deed::Sit; case Speech::Knock: return tells ? Deed::Build : Deed::Stand; case Speech::Thrum: return Deed::Stand; case Speech::Flash: return tells && turn%2 ? Deed::Talk : Deed::Stand; default: return tells ? Deed::Talk : turn%3==1 ? Deed::Stand : Deed::Look; } }
    /// The meeting of the round (Customs.h): everybody has a seat in the figure.
    bool meet(One& q, double seconds) {
        if (q.hearth<0) return false; const auto& p=town_.plots[std::size_t(q.hearth)]; const int most=std::min(int(grown_[std::size_t(q.hearth)]*.9)+1,110); int s=-1; for (int i=0;i<most && s<0;++i) if (const auto key=seatKey(q.hearth+2*aside(500),i);!slots_.count(key)) { s=i; slots_[key]=q.id; q.slot=key; } if (s<0) return false;
        const auto seat=customs_.seat(s,most,sky_.star); const Point at{p.x+seat.x*body_,p.z+seat.z*body_}; if (!free(at.x,at.z) || walled(at,.25)>=0) return false; along(q,p.node); const double r=offBy(seat.x,seat.z), k=1.03*body_*9.4/std::max(r,.1); if (r<7.8) to(q,p.x+seat.x*k,p.z+seat.z*k); q.group=1; q.mid={p.x,p.z}; q.order=seat.order;
        const Deed how=customs_.speech==Speech::Roots || (customs_.speech==Speech::Call && s%3==0) ? Deed::Sit : customs_.speech==Speech::Knock && s%2 ? Deed::Build : customs_.speech==Speech::Call ? Deed::Talk : Deed::Stand; for (int i=0;i<3;++i) stay(q,at.x,at.z,how,seconds/3,seat.face); return true;
    }
    /// In threes on the square: one tells, the others listen, by turns.
    bool chat(One& q, double seconds) {
        if (q.hearth<0) return false; const auto& p=town_.plots[std::size_t(q.hearth)]; constexpr int groups=9; const int s=claim(q,q.hearth+aside(400),groups*3); if (s<0) return false; const int g=s/3; const double a=2*kPi*(g+.3*dice(town_.id+std::uint32_t(q.hearth-hearth_),std::uint32_t(g)+60))/groups, r=square()+(1.2+2.2*dice(town_.id+std::uint32_t(q.hearth-hearth_),std::uint32_t(g)+70))*body_, b=2*kPi*(s%3)/3.+a, near=.58*customs_.apart*body_;
        const Point mid{p.x+r*std::sin(a),p.z+r*std::cos(a)}, at{mid.x+near*std::sin(b),mid.z+near*std::cos(b)}; if (!free(at.x,at.z) || walled(at,.3)>=0) return false; along(q,p.node); q.todo.resize(q.todo.empty() ? 0 : q.todo.size()-1);
        for (int i=0;i<5;++i) stay(q,at.x,at.z,speaks((i+s)%3==0,i+s),seconds/5,std::atan2(mid.x-at.x,mid.z-at.z)+(customs_.speech==Speech::Roots ? kPi : 0)); q.group=1000+std::uint32_t(g+(q.hearth-hearth_)*groups); q.mid=mid; return true;
    }
    /// Outside in front of a workshop, a smithy, a shrine: side by side, `out` metres before the wall.
    bool before(One& q, int plot, Deed d, double seconds, double out, bool facingWall, bool carry=false) {
        const auto& p=town_.plots[std::size_t(plot)]; const int n=std::max(1,int(p.width/(1.35*body_))); const int s=claim(q,plot,n*2); if (s<0) return false; const auto f=front(p); const double u=((s%n)+.5)/n-.5, off=p.depth/2+(out+(s/n)*1.5)*body_; const Point at{p.x+std::cos(p.heading)*u*p.width+f.x*off,p.z-std::sin(p.heading)*u*p.width+f.z*off};
        if (offBy(at.x-p.door.x,at.z-p.door.z)<.55*body_ || !free(at.x,at.z)) return false; along(q,p.node,carry); const double face=facingWall ? p.heading+kPi : p.heading+.7*(dice(q.id,12)-.5); for (int i=0;i<3;++i) { stay(q,at.x,at.z,d,seconds/3*.86,face,carry && !i); stay(q,at.x,at.z,i%2 ? Deed::Look : Deed::Stand,seconds/3*.14,face); } return true;
    }
    /// Nobody makes a trail of their own: from the end of a path a few of them lead out, and one leaves the nearest where it is no longer on the way. `at` itself where there is none.
    Point fork(Point n, Point at) const { const double dx=at.x-n.x, dz=at.z-n.z, l=offBy(dx,dz); if (l<14*body_ || flies()) return at; const double own=6*dice(std::uint32_t(std::int64_t(n.x*8)*7919+std::int64_t(n.z*8)),7), wide=.55, a=std::round((std::atan2(dx,dz)-own)/wide)*wide+own, r=l*.66; const Point m{n.x+r*std::sin(a),n.z+r*std::cos(a)}; return walled(m,.6)<0 && open(n,m) && open(m,at) ? m : at; }
    /// A place in the open round the town, reached from the end of a path.
    bool afield(One& q, double least, double most, Point& at, bool carry=false) {
        const auto roll=[&](std::uint32_t i) { return dice(q.id,200+q.turnNo*11+i); }; for (std::uint32_t k=0;k<8;++k) { const double a=2*kPi*(dice(q.id,13)+.12*roll(k)+.13*k), r=least+(most-least)*roll(k+20); at={r*std::sin(a),r*std::cos(a)}; if (!free(at.x,at.z) || walled(at,1)>=0) continue; if (flies()) return true;
            int best=0; double d=1e18; for (std::size_t i=0;i<town_.nodes.size();++i) if (streets_.joined(int(i))) if (const double e=offBy(town_.nodes[i].x-at.x,town_.nodes[i].z-at.z)+.02*offBy(town_.nodes[i].x,town_.nodes[i].z);e<d) { d=e; best=int(i); } const Point n=town_.nodes.empty() ? Point{} : town_.nodes[std::size_t(best)]; if (!open(n,at)) continue; along(q,best,carry); if (const Point m=fork(n,at);m.x!=at.x || m.z!=at.z) to(q,m.x,m.z,carry); return true; }
        return false;
    }
    /// What was brought goes to a store, or home where there is none.
    void deliver(One& q) { int s=find(Kind::Store,std::uint32_t(dice(q.id,14+q.turnNo)*997),q); if (s<0) s=q.home; enter(q,s,5+6*dice(q.id,15+q.turnNo),true); leave(q,town_.plots[std::size_t(s)]); }

    void work(One& q) {
        const auto roll=[&](std::uint32_t i) { return dice(q.id,300+q.turnNo*17+i); }; Point at;
        switch (q.trade) {
        case Trade::Farm: if (q.work>=0) { const auto& p=town_.plots[std::size_t(q.work)]; along(q,p.node); { const Point n=q.node>=0 && q.node<int(town_.nodes.size()) ? Point(town_.nodes[std::size_t(q.node)]) : p.door; const Point m=fork(n,p.door); if (m.x!=p.door.x || m.z!=p.door.z) to(q,m.x,m.z); to(q,p.door.x,p.door.z); } const double row=(claim(q,q.work,5)+.5)/5; const int n=11; const double from=roll(1)*.45; for (int i=0;i<n;++i) { const double v=(row-.5)*.86, u=std::clamp(from+i*1.7*body_/p.width,.04,.96)-.5; const auto s=within(p,.5+u*std::sqrt(1-4*v*v)*.92,.5+v,.8);      // a field is round
                stay(q,s.x,s.z,Deed::Dig,16+18*roll(std::uint32_t(2+i%6)),p.heading+kPi/2); stay(q,s.x,s.z,roll(std::uint32_t(8+i%4))<.4 ? Deed::Look : Deed::Stand,1.5+2*roll(std::uint32_t(12+i%4))); } to(q,p.door.x,p.door.z); if (roll(16)<.45) { back(q,p.door,true); } return; } break;
        case Trade::Herd: if (q.work>=0) { const auto& p=town_.plots[std::size_t(q.work)]; if (roll(5)<.6 && caravan(q)) return; if (roll(1)<.35 && afield(q,town_.radius*.8,town_.radius+30,at)) { stay(q,at.x,at.z,Deed::Dig,9+9*roll(2)); toDoor(q,p,true); } else toDoor(q,p); const auto s=within(p,.12+.76*roll(3),.94,.1); const auto f=front(p); stay(q,s.x+f.x*.8,s.z+f.z*.8,Deed::Stand,8+14*roll(4),p.heading+kPi); return; } break;
        case Trade::Craft: if (q.work>=0 && before(q,q.work,Deed::Work,160+200*roll(1),1.15,false)) return; if (q.work>=0) { enter(q,q.work,60+80*roll(2)); return; } break;
        case Trade::Smith: if (q.work>=0 && before(q,q.work,Deed::Build,140+180*roll(1),1.3,false)) return; if (q.work>=0) { enter(q,q.work,40+60*roll(2)); return; } break;
        case Trade::Trade: if (q.work>=0) { const auto& p=town_.plots[std::size_t(q.work)]; const int s=claim(q,q.work,14); if (s>=0) { along(q,p.node,roll(1)<.4); const auto w=within(p,((s%7)+.5)/7,s<7 ? .2 : .75,.5); for (std::uint32_t i=0;i<4;++i) for (int k=0;k<4;++k) stay(q,w.x,w.z,roll(2+(i+std::uint32_t(k))%4)<.5 ? Deed::Talk : Deed::Stand,9+10*roll(6+i),p.heading+(s<7 ? 0 : kPi)); return; } } break;
        case Trade::Study: if (q.work>=0) { if (roll(1)<.4 && before(q,q.work,Deed::Talk,30+20*roll(2),1.6,false)) return; enter(q,q.work,90+90*roll(3)); return; } break;
        case Trade::Fish: if (q.work>=0) { const auto& p=town_.plots[std::size_t(q.work)]; along(q,p.node); const int s=std::max(0,claim(q,q.work,4)); const auto w=within(p,s%2 ? .85 : .15,.45+.25*(s/2),.3); to(q,p.door.x,p.door.z); stay(q,w.x,w.z,Deed::Sit,70+80*roll(1),p.heading+(s%2 ? kPi/2 : -kPi/2)); if (roll(2)<.6) { to(q,p.door.x,p.door.z,true); deliver(q); } return; } break;
        case Trade::Hunt: if (!city() && roll(1)<.8 && afield(q,town_.radius+60,town_.radius+190,at)) { for (int i=0;i<3;++i) { stay(q,at.x,at.z,i%2 ? Deed::Look : Deed::Stand,6+9*roll(std::uint32_t(2+i))); Point n{at.x+(roll(std::uint32_t(5+i))-.5)*50,at.z+(roll(std::uint32_t(8+i))-.5)*50}; if (free(n.x,n.z)) at=n; } back(q,at,roll(12)<.5); return; } break;
        case Trade::Build: { if (city() && roll(3)<.7) break; std::vector<int> open; for (std::size_t i=0;i<town_.plots.size();++i) { const auto& p=town_.plots[i]; if (p.progress<1 && p.gone>year_ && p.kind!=Kind::Field) open.push_back(int(i)); } int site=!open.empty() ? open[std::size_t(roll(1)*open.size())%open.size()] : -1; if (site<0) for (int k=0;k<6 && site<0;++k) { const auto i=std::size_t(roll(std::uint32_t(20+k))*town_.plots.size())%town_.plots.size(); if (town_.plots[i].kind==Kind::Home && stands(town_.plots[i])) site=int(i); } if (site<0) break;
            const auto& p=town_.plots[std::size_t(site)]; const int s=claim(q,site,8); if (s<0) break; if (roll(2)<.5) { const int from=find(Kind::Store,q.id,q); if (from>=0) { enter(q,from,4); leave(q,town_.plots[std::size_t(from)],true); } } const bool load=!q.todo.empty(); const int side=s/2; const double u=s%2 ? .72 : .28, o=.62*body_; const double w=side%2 ? p.depth : p.width, d=side%2 ? p.width : p.depth, h=p.heading+side*kPi/2; const Point f{std::sin(h),std::cos(h)}, r{std::cos(h),-std::sin(h)}; const Point a{p.x+f.x*(d/2+o)+r.x*(u-.5)*w,p.z+f.z*(d/2+o)+r.z*(u-.5)*w}; if (!free(a.x,a.z) || walled(a,.15)>=0) break;
            along(q,p.node,load); if (side) { const auto m=front(p); const double k=u<.5 ? -1 : 1, e=side==1 ? 1 : side==3 ? -1 : k; const Point c{std::cos(p.heading),-std::sin(p.heading)}; const double W=p.width/2+.9*body_, D=p.depth/2+.9*body_; to(q,p.x+m.x*D+c.x*e*W,p.z+m.z*D+c.z*e*W,load); if (side==2) to(q,p.x-m.x*D+c.x*e*W,p.z-m.z*D+c.z*e*W,load); } for (std::uint32_t i=0;i<9;++i) { stay(q,a.x,a.z,Deed::Build,12+16*roll(6+i%3),h+kPi); stay(q,a.x,a.z,Deed::Look,2+2*roll(9+i%3),h+kPi); } return; }
        case Trade::Elder: if (roll(1)<.45 && sit(q,60+60*roll(2))) return; if (roll(3)<.5 && chat(q,40)) return; if (const int s=find(Kind::Shrine,q.id,q);s>=0 && roll(4)<.4 && before(q,s,Deed::Stand,25,1.4,true)) return; enter(q,q.home,80+90*roll(5)); return;
        case Trade::Child: play(q); return;
        case Trade::Digger: if (quarry(q)) return; break;
        default: break;
        }
        if (city()) { rounds(q); return; }
        // Wood, berries, roots, stones: out to the edge of the town and back with a load.
        if (roll(30)<.2+.5*town_.needs.water && water(q)) return;
        if (afield(q,town_.radius*.85+8,town_.radius+50,at)) { for (std::uint32_t i=0;i<9;++i) { stay(q,at.x,at.z,roll(31+i%3)<.6 ? Deed::Dig : Deed::Work,12+16*roll(34+i%3)); Point n{at.x+(dice(q.id,q.turnNo*31+i*2)-.5)*8,at.z+(dice(q.id,q.turnNo*31+i*2+1)-.5)*8}; if (free(n.x,n.z)) at=n; } back(q,at,true); return; }
        if (chat(q,30)) return; enter(q,q.home,40+40*roll(50));
    }
    /// What there is to do in a city: a load from a store to who works with it, a look at the market, a word before the door of a neighbour. Some of it in a row, so the lanes are walked all day.
    void rounds(One& q) {
        const auto roll=[&](std::uint32_t i) { return dice(q.id,1000+q.turnNo*31+i); }; const auto& home=town_.plots[std::size_t(q.home)];
        for (std::uint32_t k=0;k<3;++k) { const double u=roll(k); const auto salt=std::uint32_t(q.id+q.turnNo*7+k);
            if (u<.34) { const int from=find(Kind::Store,salt,q), to=find(roll(k+4)<.7 ? Kind::Workshop : Kind::Smithy,salt,q); if (from<0 || to<0) continue; enter(q,from,4+5*roll(k+7)); leave(q,town_.plots[std::size_t(from)],true); const auto& p=town_.plots[std::size_t(to)]; toDoor(q,p,true); const auto f=front(p); stay(q,p.door.x+f.x*1.1*body_,p.door.z+f.z*1.1*body_,Deed::Work,6+8*roll(k+10),p.heading+kPi,true); }
            else if (u<.62) { const int m=find(Kind::Market,salt,q); if (m<0) continue; const auto& p=town_.plots[std::size_t(m)]; const auto w=within(p,roll(k+13),1,-1.3*body_); if (!free(w.x,w.z) || walled(w,.3)>=0) continue; along(q,p.node); stay(q,w.x,w.z,Deed::Look,5+9*roll(k+16),p.heading+kPi); stay(q,w.x,w.z,roll(k+19)<.6 ? Deed::Talk : Deed::Stand,8+16*roll(k+22),p.heading+kPi+1.4*(roll(k+25)-.5)); }
            else { int best=-1; double least=1e18; for (std::uint32_t i=0;i<12;++i) { const int o=int(dice(salt,40+i)*double(town_.plots.size())); const auto& p=town_.plots[std::size_t(o)]; if (o==q.home || !roofed(p.kind) || !stands(p)) continue; if (const double d=offBy(p.x-home.x,p.z-home.z);d<least) { least=d; best=o; } } if (best<0) continue; const auto& p=town_.plots[std::size_t(best)]; const auto f=front(p); toDoor(q,p); stay(q,p.door.x+f.x*body_,p.door.z+f.z*body_,roll(k+28)<.6 ? Deed::Talk : Deed::Look,9+16*roll(k+31),p.heading+kPi+(roll(k+34)-.5)); if (roll(k+37)<.4) enter(q,best,15+30*roll(k+38)); } }
        if (q.todo.empty() && !chat(q,30)) enter(q,q.home,40+40*roll(50));
    }
    /// Down the ramp and some spells with the spade at the foot of the wall. Some stay and loosen, the others go out with a full basket: good soil to the town, the rest round the rim to the heap and down again.
    bool quarry(One& q) {
        if (pit_.node<0 || pit_.node>=int(town_.nodes.size()) || pit_.spots<=0) return false; const auto roll=[&](std::uint32_t i) { return dice(q.id,800+q.turnNo*29+i); }; along(q,pit_.node); const Point foot=town_.nodes[std::size_t(pit_.node)];
        if (offBy(q.x-pit_.x,q.z-pit_.z)<pit_.rim) to(q,foot.x,foot.z);      // from one place at the wall to the next by the foot of the ramp: only from there the floor is even all the way
        const Point at=pit_.spot[std::size_t(std::max(claim(q,-2,pit_.spots),0))]; const double a=std::atan2(at.x-foot.x,at.z-foot.z);
        const bool cuts=dice(q.id,26)<.45; for (std::uint32_t i=0;i<(cuts ? 9u : 3u);++i) { const double k=.5*body_*(roll(3+i%4)-.5), x=at.x+k*std::cos(a), z=at.z-k*std::sin(a); stay(q,x,z,Deed::Dig,14+16*roll(7+i%4),a+.5*(dice(q.id,q.turnNo*37+i)-.5)); if (roll(11+i%4)<.5) stay(q,x,z,roll(15+i%4)<.5 ? Deed::Look : Deed::Stand,2+3*roll(19+i%4)); } if (cuts) return true; to(q,foot.x,foot.z,true);      // some loosen, the others bear it out
       
        if (roll(23)<pit_.used) { deliver(q); return true; }
        // The points of the road that lie in the pit, from its foot to its mouth.
        std::vector<Point> up; for (const auto& road:town_.roads) if (road.to==pit_.node) { double least=1e18; std::size_t gate=0; for (std::size_t i=0;i<road.way.size();++i) if (const double d=offBy(road.way[i].x-pit_.gateX,road.way[i].z-pit_.gateZ);d<least) { least=d; gate=i; } for (std::size_t i=road.way.size();i-->gate;) up.push_back(road.way[i]); } if (up.empty()) { deliver(q); return true; }
        const double side=.3*body_; const auto line=[&](bool out) { for (std::size_t k=0;k<up.size();++k) { const std::size_t i=out ? k : up.size()-1-k; const Point p=up[i], e=up[std::min(i+1,up.size()-1)], b=up[i ? i-1 : 0]; const double dx=(e.x-b.x)*(out ? 1 : -1), dz=(e.z-b.z)*(out ? 1 : -1), l=std::max(offBy(dx,dz),1e-6); to(q,p.x+dz/l*side,p.z-dx/l*side,out); } };
        line(true); const double from=std::atan2(pit_.gateX-pit_.x,pit_.gateZ-pit_.z), way=turned(std::atan2(pit_.heapX-pit_.x,pit_.heapZ-pit_.z)-from), turnTo=std::fabs(way)>2.6 && dice(q.id,25)<.5 ? way-std::copysign(2*kPi,way) : way, far=std::max(pit_.rim+1.2*body_,offBy(pit_.gateX-pit_.x,pit_.gateZ-pit_.z)*.98); const int n=std::max(3,int(std::fabs(turnTo)/.35));
        const double hx=pit_.heapX-pit_.x, hz=pit_.heapZ-pit_.z, hl=std::max(offBy(hx,hz),1e-6); const Point dump{pit_.x+hx/hl*std::min(hl,far+1.5*body_)+(roll(24)-.5)*5*hz/hl,pit_.z+hz/hl*std::min(hl,far+1.5*body_)-(roll(24)-.5)*5*hx/hl};
        const auto arc=[&](bool there) { for (int i=1;i<n;++i) { const double b=from+turnTo*(there ? i : n-i)/n, e=far+(there ? .5 : -.5)*body_; to(q,pit_.x+e*std::sin(b),pit_.z+e*std::cos(b),there); } }; arc(true); stay(q,dump.x,dump.z,Deed::Work,5+4*roll(25),std::atan2(hx,hz)); arc(false); line(false); q.node=pit_.node; return true;
    }
    /// One of the animals of the pen goes along on a rope: out to where something grows or lies, a load on its back, to a store, and back.
    bool caravan(One& q) {
        if (flies()) return false; int own=-1; for (std::size_t i=0;i<tame_.size();++i) if (tame_[i].pen==q.work && !tame_[i].leader && (own<0 || dice(tame_[i].id,q.turnNo)<.4)) own=int(i); if (own<0) return false; const auto& p=town_.plots[std::size_t(q.work)]; const auto f=front(p); toDoor(q,p); stay(q,p.door.x+f.x*.9,p.door.z+f.z*.9,Deed::Stand,5,p.heading+kPi); Point at; if (!afield(q,town_.radius*.8,town_.radius+45,at)) { q.todo.clear(); return false; }
        q.leads=own; tame_[std::size_t(own)].leader=q.id; stay(q,at.x,at.z,Deed::Dig,16+12*dice(q.id,600+q.turnNo)); const auto n=town_.nodes[std::size_t(q.node)]; to(q,n.x,n.z); if (const int s=find(Kind::Store,q.id,q);s>=0) { const auto& o=town_.plots[std::size_t(s)]; toDoor(q,o); stay(q,o.door.x+front(o).x,o.door.z+front(o).z,Deed::Work,12,o.heading+kPi); } toDoor(q,p); stay(q,p.door.x+f.x*.9,p.door.z+f.z*.9,Deed::Stand,4,p.heading+kPi); return true;
    }
    /// Home from the open: to the nearest path, then to a store if there is something to bring.
    void back(One& q, Point at, bool load) { if (flies()) { if (load) deliver(q); return; } const auto n=town_.nodes.empty() ? Point{} : town_.nodes[std::size_t(q.node)]; if (const Point m=fork(n,at);m.x!=at.x || m.z!=at.z) to(q,m.x,m.z,load); to(q,n.x,n.z,load); if (load) deliver(q); }
    bool water(One& q) { if (q.well<0) return false; const auto& p=town_.plots[std::size_t(q.well)]; const int s=claim(q,q.well,6); if (s<0) return false; along(q,p.node); const double a=2*kPi*s/6., r=std::max(p.width,p.depth)/2+.55*body_; stay(q,p.x+r*std::sin(a),p.z+r*std::cos(a),Deed::Work,7+7*dice(q.id,400+q.turnNo),a+kPi); q.wet=true; enter(q,q.home,10,true); leave(q,town_.plots[std::size_t(q.home)]); return true; }
    void play(One& q) {
        const auto roll=[&](std::uint32_t i) { return dice(q.id,500+q.turnNo*13+i); }; const auto& home=town_.plots[std::size_t(q.home)]; const bool square=q.hearth>=0 && dice(q.id,16)<.7; const int node=square ? town_.plots[std::size_t(q.hearth)].node : home.node; along(q,node); const Point mid=square ? Point{town_.plots[std::size_t(q.hearth)].x,town_.plots[std::size_t(q.hearth)].z} : Point{home.door.x+front(home).x*3,home.door.z+front(home).z*3};
        for (std::uint32_t k=0;k<9;++k) { const std::uint32_t i=k%4; const double a=2*kPi*dice(q.id,q.turnNo*23+k), r=square ? this->square()+4*body_*roll(i+4) : 2.5*roll(i+4); const Point at{mid.x+r*std::sin(a),mid.z+r*std::cos(a)}; if (!free(at.x,at.z) || walled(at,.4)>=0) continue; stay(q,at.x,at.z,roll(i+8)<.3 ? Deed::Dig : roll(i+8)<(manner_.known ? .8 : .6) ? (manner_.known ? Deed::Play : Deed::Talk) : Deed::Look,2+5*roll(i+12),NAN,false,roll(i+16)<.65); }
        if (q.todo.empty()) enter(q,q.home,30);
    }
    /// The next errand for the aim of the hour.
    void plan(One& q) {
        ++q.turnNo; q.todo.clear(); q.at=0; q.left=0; q.group=0; q.wet=false; if (q.leads>=0) { tame_[std::size_t(q.leads)].leader=0; q.leads=-1; } if (q.slot) { slots_.erase(q.slot); q.slot=0; } const auto roll=[&](std::uint32_t i) { return dice(q.id,700+q.turnNo*19+i); }; const bool roof=q.home!=q.hearth && q.home>=0; const auto& home=town_.plots[std::size_t(q.home)];
        if (q.indoors) { if (q.aim==Aim::Flee || ((q.aim==Aim::Sleep || q.aim==Aim::Shelter) && offBy(q.x-home.door.x,q.z-home.door.z)<1.2)) { Step s; s.x=q.x; s.z=q.z; s.inside=true; s.seconds=60+60*roll(0); q.todo.push_back(s); return; } double best=1e9; const Plot* p=&home; for (const auto& o:town_.plots) if (const double d=offBy(o.door.x-q.x,o.door.z-q.z);d<best) { best=d; p=&o; } if (best<2) { leave(q,*p); q.node=p->node; } }
        if (flies() && !q.child() && (q.aim==Aim::Rest || q.aim==Aim::Meet || q.aim==Aim::Meal || (q.aim==Aim::Work && q.work<0)) && roll(40)<.38 && visit(q,16+34*roll(41))) return;
        switch (q.aim) {
        case Aim::Sleep: if (q.hearth>=0 && q.trade==Trade::Hunt && dice(q.id,17)<.12 && sit(q,120)) return; if (!roof) { if (!sit(q,200)) chat(q,120); } else enter(q,q.home,120); break;
        case Aim::Flee: {      // the nearest door that is not behind the beast, straight across
            int best=-1; double least=1e18; for (std::size_t i=0;i<town_.plots.size();++i) { const auto& p=town_.plots[i]; if (!stands(p) || !roofed(p.kind)) continue; double d=offBy(p.door.x-q.x,p.door.z-q.z); for (const auto& t:threats_) { const double w=offBy(p.door.x-t.x,p.door.z-t.z); if (w<14) d+=60; if ((p.door.x-q.x)*(t.x-q.x)+(p.door.z-q.z)*(t.z-q.z)>0) d+=std::max(0.,45-w); } if (d<least) { least=d; best=int(i); } }
            if (best>=0) { q.node=town_.plots[std::size_t(best)].node; enter(q,best,45,false,true); } else { const auto& t=threats_.empty() ? Point{} : threats_[0]; const double a=std::atan2(q.x-t.x,q.z-t.z); to(q,q.x+40*std::sin(a),q.z+40*std::cos(a),false,true); if (manner_.known) stay(q,q.x+40*std::sin(a),q.z+40*std::cos(a),Deed::Fear,5,a+kPi); } break; }
        case Aim::Shelter: { const bool run=(sky_.storm>.6 || sky_.rain>.8) && q.trade!=Trade::Elder; if (roof) enter(q,q.home,90,false,run); else if (!sit(q,60)) chat(q,30); break; }
        case Aim::Defend: { Point t=threats_.empty() ? Point{} : threats_[0]; for (const auto& o:threats_) if (offBy(o.x-q.x,o.z-q.z)<offBy(t.x-q.x,t.z-q.z)) t=o; const double a=std::atan2(q.x-t.x,q.z-t.z)+.5*(dice(q.id,18)-.5), r=13+5*dice(q.id,19); Point at{t.x+r*std::sin(a),t.z+r*std::cos(a)}; if (!free(at.x,at.z)) at={q.x,q.z}; stay(q,at.x,at.z,manner_.known ? Deed::Threat : Deed::Alert,4,a+kPi,false,true); break; }
        case Aim::Meal: { const double r=roll(1); if (q.well>=0 && r<.18 && !q.child() && water(q)) break; if (roof && r<.62) { enter(q,q.home,60+80*roll(2)); break; } if (sit(q,60+50*roll(3)) || chat(q,40)) break; enter(q,q.home,60); break; }
        case Aim::Rest: { const double r=roll(1); if (q.child() && r<.5) { play(q); break; } if (const int s=find(Kind::Hall,0,q);s>=0 && r>.86) { enter(q,s,90+60*roll(2)); break; } if (r<(era_==nation::Era::Wander ? .85 : .55) && sit(q,90+90*roll(3))) break; if (r<.8 && chat(q,50+40*roll(4))) break; if (roof) enter(q,q.home,80+90*roll(5)); else if (!sit(q,60)) chat(q,40); break; }
        case Aim::Meet: if (q.child()) { play(q); break; } if (meet(q,150) || chat(q,50)) break; enter(q,q.home,80); break;
        case Aim::Work: work(q); break;
        }
        if (q.todo.empty()) stay(q,q.x,q.z,Deed::Stand,3+3*roll(9));        if (q.todo.capacity()>q.todo.size()*5/4+4) q.todo.shrink_to_fit();
    }
    /// Somebody comes to a town in the middle of its day: everyone is somewhere along an errand.
    void arrive(One& q) {
        const auto& p=town_.plots[std::size_t(q.home)]; q.node=p.node; q.x=p.door.x; q.z=p.door.z; q.inside=q.indoors=false; out(q); q.sky.clear(); q.aim=aim(q); plan(q); double whole=0, x=q.x, z=q.z; const auto long_=[&](const Step& s) { const double v=flies() ? wing_*.7 : q.pace*(s.run ? kHurry : 1); return offBy(s.x-x,s.z-z)/v+s.seconds; }; for (const auto& s:q.todo) { whole+=long_(s); x=s.x; z=s.z; }
        x=q.x; z=q.z; double u=whole*(q.aim==Aim::Sleep ? .999 : dice(q.id,20+q.turnNo)); for (q.at=0;q.at<q.todo.size();++q.at) { bare(q.todo[q.at]); const auto& s=q.todo[q.at]; const double t=long_(s); if (u>t && q.at+1<q.todo.size()) { u-=t; x=s.x; z=s.z; continue; } const double go=t-s.seconds; if (u<go && flies() && !s.inside) { q.x=x; q.z=z; launch(q,s); q.gone=u/go*double(q.sky.size()-1)*kSky; q.fast=wing_*.8; follow(q,9); q.left=0; } else if (u<go) { const double k=u/go; q.x=x+(s.x-x)*k; q.z=z+(s.z-z)*k; q.turn=std::atan2(s.x-x,s.z-z); q.left=0; q.act=q.was=gait(s); } else { q.x=s.x; q.z=s.z; q.left=std::max(.1,t-u); q.act=q.was=s.deed; q.inside=q.indoors=s.inside; q.turn=std::isfinite(s.face) ? s.face : std::atan2(s.x-x,s.z-z); } break; }
        q.blend=1; q.walked=9*dice(q.id,21);
    }
    /// Behind a door they put on what the air asks for: nobody changes before the eye.
    void out(One& q) const { q.airC=float(std::round(sky_.warm)); q.rain=float(std::round(sky_.rain*4)/4); }
    static Deed gait(const Step& s) { return s.run ? Deed::Run : s.carry ? Deed::Carry : Deed::Walk; }
    static void go(One& q, Deed d) { if (d==q.act) return; if (q.blend<.5) std::swap(q.was,q.act); if (d==q.act) { q.blend=1-q.blend; return; } q.was=q.act; q.act=d; q.blend=0; }
    void live(One& q, double dt, bool close) {
        if (q.inside) out(q); q.blend=std::min(1.,q.blend+dt/.45); q.ghost=std::max(0.,q.ghost-dt); if (q.inside && q.at>=q.todo.size() && q.left>0) { q.left-=dt; return; }
        const Aim a=aim(q); const bool alarm=a==Aim::Flee || a==Aim::Defend; const bool loaded=q.at<q.todo.size() && (q.todo[q.at].carry || (q.trade==Trade::Digger && offBy(q.x-pit_.x,q.z-pit_.z)<pit_.rim+offBy(pit_.heapX-pit_.x,pit_.heapZ-pit_.z)));      // out of a pit there is one way
        if (a!=q.aim && (alarm || !loaded || q.at>=q.todo.size())) { q.aim=a; plan(q); } if (q.at>=q.todo.size()) { q.aim=a; plan(q); }
        bare(q.todo[q.at]); const Step s=q.todo[q.at]; const double dx=s.x-q.x, dz=s.z-q.z, far=offBy(dx,dz); const bool last=s.seconds>0; const double near=s.inside ? .4 : last ? .06 : .45; if (flies() && soar(q,s,dt)) return;
        if (far>near && q.left<=0) {
            if (q.indoors && !s.inside) q.inside=q.indoors=false; go(q,gait(s)); const double off=turned(std::atan2(dx,dz)-q.turn), quick=s.run ? 7. : 4.2; q.turn=turned(q.turn+std::clamp(off,-quick*dt,quick*dt));
            const double ease=q.blend*q.blend*(3-2*q.blend), v=q.pace*(s.run ? kHurry : s.carry ? .86 : 1)*(strides(q.was) ? 1 : ease)*std::clamp(1.3-std::fabs(off)*1.1,.1,1.), step=std::min(far,v*dt); const double nx=q.x+dx/far*step, nz=q.z+dz/far*step;
            q.x=nx; q.z=nz; q.walked+=step; if (close && !s.inside && q.ghost<=0 && !flies()) if (const int w=walled({q.x,q.z},.28*body_);w>=0 && offBy(q.x-town_.plots[std::size_t(w)].door.x,q.z-town_.plots[std::size_t(w)].door.z)>.9*body_) slide(q,town_.plots[std::size_t(w)],s,step);
            if (offBy(s.x-q.x,s.z-q.z)>far-.25*step) { if ((q.stuck+=dt)>1.6) { q.stuck=0; q.ghost=2.5; } } else q.stuck=std::max(0.,q.stuck-dt); return;
        }
        if (!last) { ++q.at; q.stuck=0; return; }
        if (q.left<=0) { q.left=s.seconds; if (s.inside) q.inside=q.indoors=true; } if (!s.inside) go(q,s.deed); if (std::isfinite(s.face)) { const double off=turned(s.face-q.turn); q.turn=turned(q.turn+std::clamp(off,-3.2*dt,3.2*dt)); } if ((q.left-=dt)<=0) { q.left=0; ++q.at; }
    }
    /// The number of the house within `edge` metres of whose walls the place is, -1: none.
    int walled(Point a, double edge) const {
        for (auto it=std::lower_bound(fence_.begin(),fence_.end(),std::pair<std::int64_t,int>{lot(a.x,a.z),-1});it!=fence_.end() && it->first==lot(a.x,a.z);++it) { const auto& p=town_.plots[std::size_t(it->second)]; const double dx=a.x-p.x, dz=a.z-p.z, r=(p.width+p.depth)*.5+edge; if (dx*dx+dz*dz>r*r) continue; const double s=std::sin(p.heading), c=std::cos(p.heading); if (std::fabs(c*dx-s*dz)<p.width/2+edge && std::fabs(s*dx+c*dz)<p.depth/2+edge) return it->second; } return -1;
    }
    /// The walls by squares of the ground, for walled(): a city has thousands. Nobody asks for more than kEdge metres round a wall.
    static constexpr double kLot=16, kEdge=2.5;
    static std::int64_t lot(double x, double z) { return std::int64_t(std::floor(x/kLot))*(1ll<<32)+std::int64_t(std::floor(z/kLot)); }
    void fence() { fence_.clear(); for (std::size_t i=0;i<town_.plots.size();++i) { const auto& p=town_.plots[i]; if (!solid(p.kind) || p.gone<=year_ || p.progress<.05) continue; const double r=offBy(p.width,p.depth)*.5+kEdge; for (double x=std::floor((p.x-r)/kLot);x<=std::floor((p.x+r)/kLot);++x) for (double z=std::floor((p.z-r)/kLot);z<=std::floor((p.z+r)/kLot);++z) fence_.push_back({lot((x+.5)*kLot,(z+.5)*kLot),int(i)}); } std::sort(fence_.begin(),fence_.end()); }
    /// Out of a wall and on along it, the way that is shorter to where they want to go.
    void slide(One& q, const Plot& p, const Step& to, double step) const {
        const double s=std::sin(p.heading), c=std::cos(p.heading), e=.28*body_, W=p.width/2+e, D=p.depth/2+e; const auto in=[&](double x, double z) { const double dx=x-p.x, dz=z-p.z; return Point{c*dx-s*dz,s*dx+c*dz}; }; Point a=in(q.x,q.z), t=in(to.x,to.z); if (W-std::fabs(a.x)<D-std::fabs(a.z)) { a.x=a.x<0 ? -W : W; const double way=t.x*a.x>0 && std::fabs(t.x)>=W ? t.z-a.z : (std::fabs(t.z)>D ? t.z : a.z+t.z*.2); a.z+=way<0 ? -step : step; } else { a.z=a.z<0 ? -D : D; const double way=t.z*a.z>0 && std::fabs(t.z)>=D ? t.x-a.x : (std::fabs(t.x)>W ? t.x : a.x+t.x*.2); a.x+=way<0 ? -step : step; }
        const double x=p.x+c*a.x+s*a.z-q.x, z=p.z-s*a.x+c*a.z-q.z, k=std::min(1.,2.2*step/std::max(offBy(x,z),1e-9)); q.x+=x*k; q.z+=z*k;
    }
    /// Nobody walks through anybody: who walks gives way, to the right.
    void part(double dt) {
        const double r=.52*body_; cells_.clear(); const auto cell=[&](double x, double z) { return (std::int64_t(std::floor(x/r))<<32)^(std::int64_t(std::floor(z/r))&0xffffffff); }; const auto aloft_=[&](const One& q) { return flies() && (!q.sky.empty() || air_.perch(q.x,q.z)>=0); }; for (auto i:near_) if (!all_[i].inside && !aloft_(all_[i])) cells_.push_back({cell(all_[i].x,all_[i].z),i}); std::sort(cells_.begin(),cells_.end());
        for (auto i:near_) { auto& q=all_[i]; if (q.inside || !strides(q.act) || q.ghost>0 || aloft_(q)) continue; const double hadX=q.x, hadZ=q.z; for (int a=-1;a<=1;++a) for (int b=-1;b<=1;++b) { const auto key=cell(q.x+a*r,q.z+b*r); for (auto it=std::lower_bound(cells_.begin(),cells_.end(),std::pair<std::int64_t,std::size_t>{key,0});it!=cells_.end() && it->first==key;++it) { if (it->second==i) continue; const auto& p=all_[it->second]; const double dx=q.x-p.x, dz=q.z-p.z, d=offBy(dx,dz), least=r*(q.size+p.size)*.5; if (d>=least) continue; const double push=std::min(least-d,1.1*dt), ux=d>1e-4 ? dx/d : std::cos(q.turn), uz=d>1e-4 ? dz/d : -std::sin(q.turn); q.x+=(ux+.6*std::cos(q.turn))*push; q.z+=(uz-.6*std::sin(q.turn))*push; } } if (const double d=offBy(q.x-hadX,q.z-hadZ), most=1.8*dt;d>most) { q.x=hadX+(q.x-hadX)*most/d; q.z=hadZ+(q.z-hadZ)*most/d; } }
        for (const auto& c:carts_) for (auto i:near_) { auto& q=all_[i]; const double dx=q.x-c.x, dz=q.z-c.z, d=offBy(dx,dz), least=1.25*body_; if (q.inside || d>=least || d<1e-4 || aloft_(q)) continue; const double push=std::min(least-d,1.4*dt); q.x+=dx/d*push; q.z+=dz/d*push; }
    }
    // ----- near by -----
    Deed greets() const { return manner_.known ? Deed::Greet : Deed::Talk; }
    static SignalMood moodOf(Deed d) { return d==Deed::Threat ? SignalMood::Anger : d==Deed::Fear ? SignalMood::Fear : d==Deed::Play ? SignalMood::Play : SignalMood::Greet; }
    /// How strongly the feeling is seen now, 0..1: it swells and ebbs.
    double shows(const One& q) const { return !manner_.known || !feels(q.act) ? 0 : q.blend*(.65+.35*std::sin(seconds_*(q.act==Deed::Threat ? 7 : 3.2)+q.id%7)); }
    /// Skin that changes: anger dark, for the cells of colour are spread wide; fear pale, for they are drawn together; the rest bright.
    static void flush(float (&tint)[3], SignalMood m, double k) { static constexpr double to[int(SignalMood::count)][3]{{1.25,1.2,.85},{.5,.34,.32},{1.5,1.5,1.5},{1.3,1.05,1.3}}; for (int i=0;i<3;++i) tint[i]*=float(1+k*(to[int(m)][i]-1)); }
    static bool idle(Deed d) { return d==Deed::Stand || d==Deed::Look || d==Deed::Walk; }
    bool loaded(const One& q) const { return q.at<q.todo.size() && (q.todo[q.at].carry || q.todo[q.at].run || q.todo[q.at].inside); }
    /// May this one be stopped for a moment: on their feet, nothing in the hands, no danger, on open ground.
    bool stops(const One& q) const { return !flies() && !q.inside && !q.indoors && idle(q.act) && !loaded(q) && !q.group && q.leads<0 && q.ghost<=0 && q.at<q.todo.size() && q.aim!=Aim::Flee && q.aim!=Aim::Defend && !(q.trade==Trade::Digger && holed({q.x,q.z})); }
    /// Before they go on with what they were at: this, there.
    static void first(One& q, std::initializer_list<Step> what) { auto& s=q.todo[q.at]; if (q.left>0) { s.seconds=float(std::max(q.left,.5)); q.left=0; } q.todo.insert(q.todo.begin()+std::ptrdiff_t(q.at),what); }
    /// Two who come towards each other. The one who came sees to both: they stand as their senses ask, once in a long while it is a quarrel, and the smaller gives way.
    void greet(One& a, One& b) {
        const double dx=b.x-a.x, dz=b.z-a.z, d=std::max(offBy(dx,dz),1e-6), ux=dx/d, uz=dz/d, apart=std::max(double(manner_.meetM),.75*body_)*.5*(a.size+b.size)/2; const bool beside=manner_.meet==aiverse::genesis::manners::Meet::Beside; const Point mid{(a.x+b.x)/2,(a.z+b.z)/2}; const double sx=beside ? uz : ux, sz=beside ? -ux : uz, off=beside ? .75*body_ : std::min(apart,d/2);
        const Point p{mid.x-sx*off,mid.z-sz*off}, q{mid.x+sx*off,mid.z+sz*off}; for (const auto& e:{p,q}) if (!free(e.x,e.z) || walled(e,.35*body_)>=0) return;
        const double face=std::atan2(ux,uz); const auto pair=a.id^(b.id*31u)^std::uint32_t(seconds_/60); a.cool=float(70+80*dice(a.id,pair)); b.cool=float(70+80*dice(b.id,pair)); const bool angry=!a.child() && !b.child() && !folk_.oneMother && dice(pair,71)<.02;      // GIVEN(manners.quarrel): one meeting of fifty is a quarrel, none among the daughters of one mother; until needs of the town are felt by each of them
        const auto step=[](Point at, Deed d, double s, double f) { return Step(at.x,at.z,d,s,f,false,false,false,-1); }; const double fa=face, fb=beside ? face : face+kPi;
        if (!angry) { const double s=2.7+.8*dice(pair,72); first(a,{step(p,Deed::Greet,s,fa)}); first(b,{step(q,Deed::Greet,s,fb)}); return; }
        One &less=a.size<b.size ? a : b, &more=a.size<b.size ? b : a; const Point l=&less==&a ? p : q, m=&less==&a ? q : p; const double fl=face+(&less==&a ? 0 : kPi), away=fl+kPi; Point back{l.x+2.2*body_*std::sin(away),l.z+2.2*body_*std::cos(away)}; if (!free(back.x,back.z) || walled(back,.35*body_)>=0) back=l; first(more,{step(m,Deed::Threat,4.6,fl+kPi)}); first(less,{step(l,Deed::Threat,2.4,fl),step(back,Deed::Fear,2.4,fl)});
    }
    /// What everybody near turns to, and how: a beast of prey, a visitor within the distance they keep, who stands or walks next to them.
    void regard(Point eye, double dt) {
        using aiverse::genesis::manners::Gaze; const double tall=folk_.heightM, room=manner_.roomM; const bool guest=high_<2.5*std::max(tall,1.7); seen_.clear(); for (auto i:near_) if (!all_[i].inside) seen_.push_back({float(all_[i].x),float(all_[i].z),std::uint32_t(i)}); const float reach=float(std::max(3.2*body_,manner_.meetM+1.6*body_)), reach2=reach*reach; const bool still=manner_.gaze==Gaze::Round; const double k=1-std::exp(-dt*5.5);
        for (auto i:near_) { auto& q=all_[i]; if (q.inside) { q.gaze=q.nod=0; q.to=Heeds::None; continue; } q.cool=std::max(0.f,q.cool-float(dt)); const double ex=eye.x-q.x, ez=eye.z-q.z, far2=ex*ex+ez*ez; const bool by=guest && far2<room*room; q.seen=by ? q.seen+float(dt) : std::max(0.f,q.seen-float(dt)*.1f);
            if ((q.heed-=float(dt))<=0) { const auto n=std::uint32_t(seconds_*4); q.heed=float(.7+.7*dice(q.id,n)); q.to=Heeds::None; float least=reach2; std::uint32_t whom=~0u; for (const auto& o:seen_) { const float dx=o.x-float(q.x), dz=o.z-float(q.z), d=dx*dx+dz*dz; if (d<least && o.i!=i) { least=d; whom=o.i; } }
                if (!threats_.empty()) for (const auto& t:threats_) if (offBy(t.x-q.x,t.z-q.z)<60) q.to=Heeds::Threat; if (q.to==Heeds::None && by && (q.seen<9 || dice(q.id,n+1)<.35)) { q.to=Heeds::Visitor; if (q.cool<=0 && stops(q)) guestBy(q,ex,ez,std::sqrt(far2)); } else if (q.to==Heeds::None && whom!=~0u) { auto& o=all_[whom]; const auto rel=[](const One& a, const One& b) { return std::fabs(turned(std::atan2(b.x-a.x,b.z-a.z)-a.turn)); };
                    if (q.cool<=0 && o.cool<=0 && strides(q.act) && stops(q) && stops(o) && rel(q,o)<1.2 && rel(o,q)<1.5) { greet(q,o); q.to=o.to=Heeds::One; q.whom=whom; o.whom=std::uint32_t(i); } else if (dice(q.id,n+2)<.6 && rel(q,o)<1.7) { q.to=Heeds::One; q.whom=whom; } } }
            // Who digs or strikes looks at the work.
            double want=0, down=0; if (q.to!=Heeds::None && !still && q.act!=Deed::Dig && q.act!=Deed::Build && q.act!=Deed::Work && q.act!=Deed::Run) { double tx=eye.x, tz=eye.z, high=high_; if (q.to==Heeds::Threat) { double d=1e18; for (const auto& t:threats_) if (const double e=offBy(t.x-q.x,t.z-q.z);e<d) { d=e; tx=t.x; tz=t.z; } high=.6; } else if (q.to==Heeds::One) { const auto& o=all_[q.whom]; tx=o.x; tz=o.z; high=.9*tall*o.size*(o.act==Deed::Sit ? .55 : 1); }
                const double dx=tx-q.x, dz=tz-q.z, off=turned(std::atan2(dx,dz)-q.turn); if (std::fabs(off)<2) { want=off; const bool one=manner_.gaze==Gaze::Aside || manner_.gaze==Gaze::Sway || manner_.gaze==Gaze::Listen; if (one) want-=std::copysign(double(manner_.turn),want); if (manner_.gaze==Gaze::Sway) want+=.2*std::sin(seconds_*2.4+q.id%11); down=std::clamp(std::atan2(.9*tall*q.size*(q.act==Deed::Sit ? .55 : 1)-high,std::max(offBy(dx,dz),.4)),-.6,.6); } }
            q.gaze+=float((-std::clamp(want,-1.25,1.25)-q.gaze)*k); q.nod+=float((down-q.nod)*k); }
    }
    /// A stranger near by: some greet once, the shy step back and look round, the others only look.
    void guestBy(One& q, double ex, double ez, double far) {
        const double at=std::atan2(ex,ez); q.cool=float(60+90*dice(q.id,73)); const double u=dice(q.id,74+std::uint32_t(seconds_/90)); if (manner_.shy>.45 && far<(.25+.5*manner_.shy)*manner_.roomM && u<manner_.shy) { const double a=at+kPi+.8*(u-.4), r=2.6*body_; const Point p{q.x+r*std::sin(a),q.z+r*std::cos(a)}; if (free(p.x,p.z) && walled(p,.35*body_)<0) first(q,{Step(p.x,p.z,far<2.2*body_ ? Deed::Fear : Deed::Look,3.2,at,false,false,false,-1)}); }
        else if (far<.75*manner_.roomM && u<.6) first(q,{Step(q.x,q.z,Deed::Greet,2.8,at,false,false,false,-1)});
    }
    void graze(Tame& q, double dt) {
        const auto& p=town_.plots[std::size_t(q.pen)]; q.blend=std::min(1.,q.blend+dt/.6);
        if (q.leader) { const One* who=nullptr; for (const auto& o:all_) if (o.id==q.leader) who=&o; if (!who || who->leads<0) q.leader=0; else if (!who->inside && (who->at>0 || offBy(who->x-q.x,who->z-q.z)<8)) { const double dx=who->x-q.x, dz=who->z-q.z, far=offBy(dx,dz), rope=1.9*body_; const Deed d=far>rope ? Deed::Walk : Deed::Stand; if (d!=q.act && q.blend>=1) { q.was=q.act; q.act=d; q.blend=0; }
            if (far>rope*.94) { q.turn=turned(q.turn+std::clamp(turned(std::atan2(dx,dz)-q.turn),-2.4*dt,2.4*dt)); const double s=std::min(far-rope*.94,std::min(1.6*who->pace,(far-rope*.94)*1.5)*dt); q.x+=dx/far*s; q.z+=dz/far*s; q.walked+=s; } q.tx=q.x; q.tz=q.z; return; } }
        if (const auto f=front(p);std::fabs((q.x-p.x)*f.z-(q.z-p.z)*f.x)>p.width/2 || std::fabs((q.x-p.x)*f.x+(q.z-p.z)*f.z)>p.depth/2) { if (offBy(q.x-p.door.x,q.z-p.door.z)<12) { q.tx=p.x; q.tz=p.z; } else { q.x=q.tx=p.x; q.z=q.tz=p.z; } } const auto go=[&](Deed d) { if (d==q.act) return; q.was=q.act; q.act=d; q.blend=0; }; const double dx=q.tx-q.x, dz=q.tz-q.z, far=offBy(dx,dz);
        if (far>.15) { const double off=turned(std::atan2(dx,dz)-q.turn); q.turn=turned(q.turn+std::clamp(off,-1.4*dt,1.4*dt)); if (std::fabs(off)>.6) { return; } go(Deed::Walk); const double s=std::min(far,.55*q.blend*dt); bool blocked=false; for (const auto& o:tame_) if (&o!=&q && o.pen==q.pen && offBy(q.x+dx/far*s-o.x,q.z+dz/far*s-o.z)<1.15*body_ && offBy(q.x+dx/far*s-o.x,q.z+dz/far*s-o.z)<offBy(q.x-o.x,q.z-o.z)) blocked=true; if (blocked) { q.tx=q.x; q.tz=q.z; q.left=1+3*dice(q.id,50+q.turnNo); return; } q.x+=dx/far*s; q.z+=dz/far*s; q.walked+=s; return; }
        if ((q.left-=dt)>0) return; ++q.turnNo; const double u=dice(q.id,51+q.turnNo*3), night=sky_.dark; if (u<.28*(1-night)) { const auto s=within(p,dice(q.id,52+q.turnNo*3),dice(q.id,53+q.turnNo*3),1.2); q.tx=s.x; q.tz=s.z; return; } go(night>.5 ? (u<.8 ? Deed::Lie : Deed::Stand) : u<.75 ? Deed::Graze : Deed::Look); q.left=6+16*u;
    }

    Quarry pit_; nation::Town town_; nation::Era era_=nation::Era::Wander; kindred::Traits folk_; selves::People kin_; std::vector<float> means_; Customs customs_; std::array<double,3> heart_{1,.42,.12}; double year_=0, body_=1, hour_=0, seconds_=0; bool placed_=false; int hearth_=-1, well_=-1; std::vector<int> fires_, grown_; Streets streets_;
    std::vector<One> all_; std::vector<Tame> tame_; std::vector<std::size_t> near_; std::map<std::uint32_t,std::uint32_t> slots_; std::vector<std::pair<std::int64_t,std::size_t>> cells_; std::vector<std::pair<std::int64_t,int>> fence_; std::vector<Point> threats_, carts_; Sky sky_; const Free* free_=nullptr; aloft::Air air_; double wing_=0; aiverse::genesis::Manner manner_; double high_=1e9; struct Seen { float x, z; std::uint32_t i; }; std::vector<Seen> seen_;
};

} // namespace genesis::world
