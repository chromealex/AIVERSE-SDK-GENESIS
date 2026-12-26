#pragma once
// Who lives where on a planet, and what the animals do: herds and flocks that belong to tiles of about 1.3 km, so they stand in the
// same places whatever the camera does. The species, their lands and ground come from fauna.json; nothing here knows a name.
// No renderer: World.cpp hands the list to Herd.h, and fauna_check.cpp runs the rules without a window.
#include "Beast.h"
#include "FaunaPlace.h"
#include "Habits.h"
#include "../../src/Selves.h"
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>

namespace genesis::world {

class Fauna {
public:
    struct Range { double lo=-1e30, hi=1e30; bool in(double v) const { return v>=lo && v<=hi; } };
    struct Land { double south=-90, north=90, west=-180, east=180; };
    static bool within(const Land& l, double lat, double lon) { return lat>=l.south && lat<=l.north && ((lon>=l.west && lon<=l.east) || (lon-360>=l.west && lon-360<=l.east) || (lon+360>=l.west && lon+360<=l.east)); }
    /// Of a people that lives here with bodies of its own land: what decides how its people differ (src/Selves.h).
    struct Selves { aiverse::genesis::selves::People people; aiverse::genesis::selves::Ages ages; explicit Selves(const aiverse::genesis::selves::People& p) : people(p), ages(p) {} };
    struct Kind {
        std::shared_ptr<const Selves> selves;                   // none: beasts
        std::vector<Land> lands;                                // none: anywhere
        Range trees, grass, ice, sand, warm, high;              // shares 0..1, degrees Celsius of the year, metres above the sea
        Range rise;                                             // metres the ground goes up and down within 70 m
        Rolling::Ways wheel;                                    // of those that roll
        int least=3, most=8;                                    // animals together
        double share=1;                                         // against the other kinds of the same place
        bool made=false;                                        // given by the numbers of an invented planet or by a film, see Fauna::shore
        double low=0, top=0;                                    // metres over the ground between which it flies; 0: it walks
        double speed=1, length=1, tall=1, stride=1;             // of the grown animal; metres a second, metres
        double run=0, runStride=0; bool lies=false, guards=false, crawls=false;             // of its model: metres a second, 0: it only walks; metres; whether it can lie down
        float tone=1;
        double sight=2600;                                      // metres, by the picture's pixels
        bool flaps=false;                                       // a flyer that never glides: pairs and small flocks in straight lines with wide turns, not circles
        bool dark=false;                                        // keeps under the ground while a sun lights the place
        bool hunts=false;                                       // alone or in twos, and does not graze
        bool folk=false;                                        // people: they neither graze nor lie about, and nobody hunts them
        int beast=-1;                                           // Herd::kind(), -1 until the model is here
        Room room;                                              // what a body of it takes: guessed by its length until the model is here
        double glade=0, spread=0;                               // metres: a grove of what cannot walk, a ring round the open place where a herd may stand
        double faces=1e9;                                       // of a grove: all turned one way, radians from north towards east; kStar: to a star that never moves; otherwise anyhow
        static constexpr double kStar=1e6;
        /// A look inside the kind: sex, age, coat. Without a model of its own it is drawn with the kind's.
        struct Form {
            double share=1, low=.92, high=1.06;                 // against the other looks; sizes against the grown animal
            float tint[3]{1,1,1};
            int least=0, most=1000;                             // in one herd; `least` come before all others
            bool young=false, own=false;                        // a calf; a model of its own
            int season=0, turn=-1;                              // 1: worn while the sun of the year stands high there, -1: while it stands low, 0: always; the look it changes for then
            int beast=-1; double speed=1, stride=1, run=0, runStride=0; bool lies=false, guards=false, crawls=false; Room room;       // of that model
        };
        bool roosts=false; double roost[2]{}, above[2]{};       // one flock more, always about this place (latitude, longitude), metres over its ground: between cliffs, at rocks in the air
        std::vector<Form> forms;                                // none: all look alike
        double young=.2;                                        // share of calves
        std::vector<int> with;                                  // kinds that graze in the same herd
        bool flies() const { return top>0; }
        bool rooted() const { return spread>0; }
        int slot() const { return flies() ? 1 : rooted() ? 2 : 0; }     // a cell holds one herd, one flock and one grove
    };
    struct Ask { planet::Tile tile; double weight=0; };
    struct Found { int kind=-1; Vec dir; double distance=30, tilt=80; };
    struct Near { int kind=0, count=0; double distance=0; Vec over; double lift=0; std::uint32_t id=0; };     // over, lift: the middle of the herd, above the highest head; id: the grown animal next to it
    using Height=std::function<bool(Vec,double&)>;               // of the loaded ground over the radius

    /// Metres: places and models are made ready from this height down, so that a herd stands there before it can be seen.
    static constexpr double kReady=60000, kFar=9000, kNear=1500, kGrove=3500, kFew=1400, kStray=1.9, kSoon=400;      // kSoon: how far outside the sight of a herd its models are fetched; kFew: how far off the small groups between the herds are kept; kStray: how far stragglers of a grove stand, in its own radii
    /// How far a kind is larger than a pixel of `sharp` radians.
    double sight(const Kind& k, double sharp) const { return std::clamp(.5*std::hypot(std::max(k.length,1.2),k.tall)*1.1/(.8*sharp),kNear,k.rooted() ? kGrove : kFar); }

    void set(double radius, std::uint32_t seed, std::vector<Kind> kinds) {
        radius_=radius; seed_=seed; kinds_=std::move(kinds); level_=faunaLevel(radius); cells_.clear(); few_.clear(); near_.clear(); seek_={}; out_.clear(); host_.clear(); wing_={};
        for (auto& k:kinds_) { if (!k.room.known) k.room=Room::guess(k.length,k.tall); for (auto& f:k.forms) if (f.own && !f.room.known) f.room=k.room; }
        hosts_=std::any_of(kinds_.begin(),kinds_.end(),[](const Kind& k) { return k.made && !k.rooted(); });
    }
    /// Metres a second the wind blows at the eye just now; below 0: nobody knows, that of a usual day.
    double wind=-1;
    /// What of stones and trunks stands within so many metres of a place and is higher than that (Layer::stands). Without it nobody goes round anything.
    std::function<void(Vec, double, double, std::vector<Boulder>&)> boulders;
    /// How much light falls on a place, of a clear noon; without it nobody of the dark comes out.
    std::function<double(Vec)> light;
    /// How much of the months of courting it is there, 0 .. 1; without it as on the mean of a year.
    std::function<double(Vec)> courts;
    /// How high the sun of the year stands at a place: 1 at midsummer, -1 at midwinter; without it nobody changes the coat.
    std::function<double(Vec)> summer;
    bool any() const { return !kinds_.empty(); }
    Kind& kind(int i) { return kinds_[std::size_t(i)]; }
    int kinds() const { return int(kinds_.size()); }

    /// Height over the radius from which on land is dry. Where kinds are `made` one herd more stands beside every place people come to look at, so that
    /// nobody has to search for the animals of a world: at that place, while the camera is still on its way.
    double shore=-1e30;
    /// The eye, or where it is going to be, metres from the middle of the body. A view from kilometres off shows no herd, however large: there a flock
    /// flies between the eye and the place. `fresh`: the picture is still being made, or the camera is not there yet, so nobody springs up before it.
    Vec from; bool fresh=false;
    /// One frame. foot: under the eye; look: the place looked at, or where the camera is going to land; sharp: radians in a pixel.
    /// The list is good until the next call.
    const std::vector<Beast>& step(Vec foot, Vec look, double altitude, double pace, const Height& height, double sharp=.0006) {
        out_.clear(); near_.clear(); asks_.clear(); ++frame_; sharp_=sharp;
        if (kinds_.empty()) return out_;
        double range=0; for (auto& k:kinds_) range=std::max(range,k.sight=sight(k,sharp));
        if (altitude<kReady) { gather(foot,look,altitude,range+kNear*.5); if (hosts_) { receive(foot,look,altitude,height); escort(foot,look,altitude,height); } }
        search();
        for (auto* h:near_) { double dt=pace;
            const Kind& k=kinds_[std::size_t(h->kind)]; if (k.wheel.as==Rolling::As::Ball && h->far>k.sight+Habits::kDrift+100) for (auto& m:h->all) if (std::hypot(m.x,m.y)>Habits::kDrift*.6) { m.x*=.1; m.y*=.1; }      // blown away and out of sight: the next one comes with the wind from the other side
            if (h->far>shown(*h)) continue;       // only made ready
            h->owed+=std::min(dt,.1); if (!k.flies() && h->far>kNear && (frame_+h->turn)%6) dt=0; else dt=std::exchange(h->owed,0.0);
            if (courts && (frame_+h->turn)%300==0) h->courts=courts(h->dir);
            if (summer && (frame_+h->turn)%300==0) h->season=summer(h->dir)<0 ? -1 : 1;
            if (dt>0) { if (k.flies()) soar(*h,k,dt); else if (!k.rooted()) live(*h,dt,height); }
            if (k.dark) { const double open=light && light(h->dir)<.03 ? 1 : 0; h->out=h->out<0 ? open : std::clamp(h->out+(open>.5 ? pace/8 : -pace/5),0.0,1.0); if (h->out<=0) continue; }
            // A flock keeps its height over one place. What is loaded of the ground changes with the camera, so it comes to a new measure of that place slowly.
            if (double base=h->base; !k.flies()) { if (height(h->dir,base)) h->base=base; } else if (h->hangs && height(h->over,base)) h->base+=h->all.empty() || h->all[0].high<-1e29 ? base-h->base : std::clamp(base-h->base,-1.5*pace,1.5*pace);
            if (k.flies()) rise(*h,k,std::min(pace,.1),height);
            for (One& m:h->all) {
                moult(*h,m); const int model=modelOf(m); if (model<0) continue;
                Beast b; b.id=m.id; b.kind=model; b.dir=at(*h,m.x,m.y); b.heading=m.yaw; b.phase=m.phase; b.size=m.size; b.self=m.self; b.need=m.need; b.was=m.was; b.act=m.act; b.blend=float(m.blend); b.gape=float(m.own.gape); b.curl=float(smooth(m.own.ride.curl)); b.rolled=m.own.ride.rolled/std::max(.01f,m.size); b.butts=float(m.own.butts); b.cry=m.own.cry; b.force=m.own.force; b.why=std::uint8_t(m.own.why); b.voice=float(m.own.voice); b.rooted=k.rooted(); if (!b.rooted) b.dirt=h->dirt; b.low=b.rooted && k.tall<k.length*.6; for (int c=0;c<3;++c) b.tint[c]=m.tint*(m.form<0 ? 1 : kinds_[std::size_t(m.kind)].forms[std::size_t(m.form)].tint[c]);
                if (k.rooted()) {       // a grove is seen less far than its height would let it: there each body grows out of the ground at its own distance, none springs up
                    const double far=h->small ? std::min(k.sight,kFew) : k.sight, end=far*(.62+.38*double(m.id*2654435761u>>8&1023)/1023), w=std::clamp((end-h->far)/(far*.3),0.0,1.0); if (w<.02) continue; b.size*=float(w*w*(3-2*w)); }
                if (k.flies()) { b.flies=true; b.high=m.high; if (h->out>=0 && h->out<1) { double under=h->base; height(b.dir,under); b.high=under+(m.high-under)*h->out*h->out-k.tall*(1-h->out); } b.lift=std::max(1.5,b.high-h->base); }
                if (!k.flies() && h->out>=0 && h->out<1) b.lift=-k.tall*1.1*(1-h->out);      // out of the ground, and back under it
                out_.push_back(b);
            }
        }
        if (few_.size()>1500) std::erase_if(few_,[&](const auto& c) { return c.second.seen+600<frame_; });
        if (cells_.size()>8000) std::erase_if(cells_,[&](const auto& c) { return c.second.seen+600<frame_; });
        return out_;
    }
    /// Kinds in sight or soon to be, for their models to be fetched and kept: a land of hundreds of kinds has thirty of them within ten kilometres, most
    /// too small to be seen from there. Who stands where the camera is going to land counts as near.
    /// Whether a look of a kind is asked for: one of a season is only where somebody wears it or is about to.
    bool worn(int kind, int form) const {
        const auto& f=kinds_[std::size_t(kind)].forms[std::size_t(form)]; if (!f.season) return true;
        for (const auto* h:near_) if (h->kind==kind || h->guests==kind) for (const auto& m:h->all) if (m.kind==kind && (m.form==form || (f.season==h->season && m.form>=0 && kinds_[std::size_t(kind)].forms[std::size_t(m.form)].turn==form))) return true;
        return false; }
    std::vector<int> present() const {
        std::vector<int> v; for (const auto* h:near_) if (std::min(h->far,length(h->dir-look_)*radius_)<shown(*h)+kSoon) for (int k:{h->kind,h->guests}) if (k>=0 && std::find(v.begin(),v.end(),k)==v.end()) v.push_back(k);
        return v;
    }
    std::vector<Near> herds() const {
        std::vector<Near> v; for (const auto* h:near_) for (int who:{h->kind,h->guests}) { if (who<0 || h->out==0 || (h->out<0 && kinds_[std::size_t(who)].dark)) continue; const Kind& k=kinds_[std::size_t(who)]; if (h->far>(k.rooted() ? k.spread*2 : 2600)) continue; double x=0, y=0, up=0, n=0; for (const auto& m:h->all) { if (m.kind!=who) continue; x+=m.x; y+=m.y; up=std::max(up,k.flies() && m.high>-1e29 ? m.high-h->base : m.lift); ++n; }
            if (n>0) { std::uint32_t id=0; double best=1e30; for (const auto& m:h->all) if (m.kind==who && modelOf(m)>=0) if (const double d=std::hypot(m.x-x/n,m.y-y/n)+(m.own.calf ? 1e6 : 0);d<best) { best=d; id=m.id; }
                v.push_back({who,int(n),h->far,at(*h,x/n,y/n),h->base+up+k.tall*1.15,id}); } } return v;
    }

    /// One animal in sight by its number: its kind, its look (Kind::forms, -1: none), what it does, a calf or not, how many of its kind are with it.
    struct About { int kind=-1, form=-1, count=0; Deed act=Deed::Stand; bool calf=false; double size=1; };
    About about(std::uint32_t id) const {
        for (const auto* h:near_) for (const auto& m:h->all) if (m.id==id) {
            About a{m.kind,m.form,0,m.act,m.own.calf,m.size}; for (const auto& o:h->all) a.count+=o.kind==m.kind; return a; }
        return {};
    }

    /// Tiles the workers still have to look at.
    const std::vector<Ask>& asks() const { return asks_; }
    void give(const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) {
        std::vector<Site> sites(size/sizeof(Site)); if (!sites.empty()) std::memcpy(sites.data(),bytes,sites.size()*sizeof(Site));
        if (t.level==level_+kFewer) { if (!sites.empty()) few(t,sites[0]); else few_[key(t)].here=true; return; }
        if (t.level==level_) { settle(t,sites.empty() ? Site{} : sites[0]); return; }
        if (!seek_.on) return;
        for (const auto& s:sites) { const planet::Tile c{t.face,level_,s.x,s.y}; const int slot=kinds_[std::size_t(seek_.kind)].slot();
            const double far=length(faunaSpot(c)-seek_.from)*radius_;
            if (seek_.kind==pick(c,s,slot) && (slot!=1 || s.trees<30+far/4000)) seek_.near.push_back({c,far}); }     // birds are looked at from a glade, if one is not too far
        std::sort(seek_.near.begin(),seek_.near.end(),[](const Place& a, const Place& b) { return a.far<b.far; });
        std::erase_if(seek_.wait,[&](const planet::Tile& w) { return w==t; });
    }

    /// Looks for the nearest herd of a kind: first around `from`, or around the middle of its nearest land when `from` is outside.
    void seek(int kind, Vec from) {
        seek_={}; seek_.on=true; seek_.kind=kind; const Kind& k=kinds_[std::size_t(kind)];
        const double lat=planet::latitude(from), lon=planet::longitude(from);
        if (!k.lands.empty() && std::none_of(k.lands.begin(),k.lands.end(),[&](const Land& l) { return within(l,lat,lon); })) {
            Vec best=from; double d=1e9; for (const auto& l:k.lands) { const Vec m=planet::direction((l.south+l.north)/2,(l.west+l.east)/2); if (length(m-from)<d) { d=length(m-from); best=m; } } from=best; }
        seek_.from=from;
        for (int down:{3,6}) if (level_-down>0) seek_.tiles.push_back({tile(from,level_-down),-1});
        // Then the whole planet in squares of three hundred kilometres, the nearest first.
        const int l=std::clamp(level_-8,1,5), n=1<<l; for (int f=0;f<6;++f) for (int y=0;y<n;++y) for (int x=0;x<n;++x) { const planet::Tile t{f,l,x,y}; const Vec c=t.at(.5,.5); const double a=planet::latitude(c), o=planet::longitude(c), room=100.0/n+1;
            if (!k.lands.empty() && std::none_of(k.lands.begin(),k.lands.end(),[&](const Land& q) { return within({q.south-room,q.north+room,q.west-room*2,q.east+room*2},a,o); })) continue;
            seek_.tiles.push_back({t,length(c-from)}); }
        std::stable_sort(seek_.tiles.begin(),seek_.tiles.end(),[](const Place& a, const Place& b) { return a.far<b.far; });
    }
    bool seeking() const { return seek_.on; }
    /// Once, when the search is over; kind -1: nobody anywhere.
    bool found(Found& f) { if (!seek_.done) return false; f=seek_.found; seek_={}; return true; }
    /// Whether a kind lives on such a place: slot, see Kind::slot().
    static bool fits(const Kind& k, int slot, double lat, double lon, const Site& s) { return k.slot()==slot && (k.lands.empty() || std::any_of(k.lands.begin(),k.lands.end(),[&](const Land& l) { return within(l,lat,lon); })) &&
        k.trees.in(s.trees/255.) && k.grass.in(s.grass/255.) && k.ice.in(s.ice/255.) && k.sand.in(s.sand/255.) && k.warm.in(s.warm) && k.high.in(s.height) && (!s.whole || k.rise.in(s.rise)); }

private:
    struct One { std::uint32_t id=0; int kind=0, form=-1; double x=0, y=0, yaw=0, toX=0, toY=0, phase=0, left=0, blend=1, beat=1, lift=0, round=30, high=-1e30, climb=0, over=0, pass=0; float size=1, tint=1; Deed was=Deed::Stand, act=Deed::Stand; Habits::Own own; aiverse::genesis::selves::Self self; aiverse::genesis::wardrobe::Need need; };
    struct Flock { bool awake=false, tight=false, warned=false; double hush=8, ear=0, courts=.4; int season=1; Dirt dirt; Habits::Band bands[2]; bool hangs=false, small=false; Vec over; double calm=0; int kind=0, guests=-1; Vec dir, e, n; double base=0, room=1, reach=130, face=0, goalX=0, goalY=0, wait=30, far=0, owed=0, low=0, top=0, wide=1, out=-1; std::uint32_t dice=1, turn=0; std::vector<One> all; std::vector<Stand> others; double extent=1e4; Rocks rocks; mutable std::vector<Rocks::One> seen; std::uint64_t laid=0;
        double roll() { dice^=dice<<13; dice^=dice>>17; dice^=dice<<5; return double(dice>>8)/16777216.0; } };
    struct Host { Vec place; bool set=false; std::unique_ptr<Flock> flock; };
    struct Cell { Site site; bool here=false; std::uint64_t seen=0; std::unique_ptr<Flock> flocks[3]; };
    struct Few { bool here=false; std::uint64_t seen=0; std::unique_ptr<Flock> flocks[3]; };
    struct Place { planet::Tile tile; double far=0; };
    struct Seek { bool on=false, done=false; int kind=0; Vec from; std::vector<Place> tiles, near; std::vector<planet::Tile> wait; std::size_t next=0; int tried=0; Found found; };

    static std::uint64_t key(const planet::Tile& t) { return std::uint64_t(t.face)<<60^std::uint64_t(std::uint32_t(t.x))<<30^std::uint64_t(std::uint32_t(t.y)); }
    static planet::Tile tile(Vec d, int level) { double a, b; const int f=planet::faceOf(d,a,b); const double m=std::ldexp(1.0,level); return {f,level,std::int32_t(std::clamp((a+1)/2*m,0.0,m-1)),std::int32_t(std::clamp((b+1)/2*m,0.0,m-1))}; }
    Vec at(const Flock& h, double x, double y) const { return planet::normalize(h.dir+(h.e*x+h.n*y)*(1/radius_)); }
    static double turned(double a) { return std::atan2(std::sin(a),std::cos(a)); }
    static double smooth(double f) { return f<=0 ? 0 : f>=1 ? 1 : f*f*(3-2*f); }

    std::uint32_t dice(const planet::Tile& t, int slot) const { std::uint32_t h=faunaDice(t)^seed_*2654435761u^std::uint32_t(slot)*0x5bd1e995u; h^=h>>15; h*=0x2c1b3c6du; h^=h>>12; return h ? h : 1; }
    /// The model of one animal, -1 until it is here.
    /// Metres from the eye within which a herd is drawn.
    double shown(const Flock& h) const {
        const Kind& k=kinds_[std::size_t(h.kind)]; const double far=std::max(k.sight,h.guests<0 ? 0 : kinds_[std::size_t(h.guests)].sight)+300;
        return h.small ? std::min(far,std::max(300.,.5*std::hypot(k.length,k.tall)/(1.5*sharp_))) : far;
    }
    /// Another season has come: the coat goes once the new one is here.
    void moult(const Flock& h, One& m) const {
        if (m.form<0) return; const auto& k=kinds_[std::size_t(m.kind)]; const auto& f=k.forms[std::size_t(m.form)]; if (!f.season || f.season==h.season || f.turn<0 || std::size_t(f.turn)>=k.forms.size()) return;
        const auto& n=k.forms[std::size_t(f.turn)]; if ((n.own ? n.beast : k.beast)>=0) m.form=f.turn; }
    int modelOf(const One& m) const { const Kind& k=kinds_[std::size_t(m.kind)]; return m.form>=0 && k.forms[std::size_t(m.form)].own ? k.forms[std::size_t(m.form)].beast : k.beast; }
    bool roostsIn(const Kind& k, const planet::Tile& t) const { return k.roosts && k.flies() && tile(planet::direction(k.roost[0],k.roost[1]),level_)==t; }
    /// The kind that lives in a cell, -1 for none. Hangs on the tile and its site only.
    int pick(const planet::Tile& t, const Site& s, int slot) const {
        if (slot==1) for (std::size_t i=0;i<kinds_.size();++i) if (roostsIn(kinds_[i],t)) return int(i);
        if (!s.dry) return -1;
        std::uint32_t d=dice(t,slot); const auto roll=[&] { d=d*1664525u+1013904223u; return double(d>>8)/16777216.0; };
        const double trees=s.trees/255., luck=roll(); if (luck>(slot==2 ? .92 : slot==1 ? .45 : .66*(1-.75*trees))) return -1;      // herds keep to open land
        const Vec p=faunaSpot(t); const double lat=planet::latitude(p), lon=planet::longitude(p); double sum=0;
        for (const auto& k:kinds_) if (fits(k,slot,lat,lon,s)) sum+=k.share;
        if (sum<=0) return -1;
        double q=roll()*sum; int last=-1; for (std::size_t i=0;i<kinds_.size();++i) if (fits(kinds_[i],slot,lat,lon,s)) { last=int(i); if ((q-=kinds_[i].share)<=0) break; }
        return last;
    }
    std::unique_ptr<Flock> flock(const planet::Tile& t, const Site& s, int slot, int who=-1, bool small=false) {
        const int i=who<0 ? pick(t,s,slot) : who; if (i<0) return nullptr;
        const Kind& k=kinds_[std::size_t(i)]; auto h=std::make_unique<Flock>(); h->kind=i; h->dice=dice(t,slot)^0x9e3779b9u; if (!h->dice) h->dice=1; for (int j=0;j<4;++j) h->roll();
        h->dir=faunaSpot(t); if (s.soil[0]+s.soil[1]+s.soil[2]) { auto& o=h->dirt; o.known=true; o.seed=dice(t,slot); for (int c=0;c<3;++c) o.rgb[c]=float(s.soil[c]*s.soil[c])/65025; o.sand=s.sand/255.f; o.grass=s.grass/255.f; o.shore=s.shore/255.f; o.snow=s.ice/255.f; } if (summer) h->season=summer(h->dir)<0 ? -1 : 1; h->low=k.low; h->top=k.top; if (roostsIn(k,t)) { h->dir=planet::direction(k.roost[0],k.roost[1]); h->low=k.above[0]; h->top=k.above[1]; h->wide=4; h->hangs=true; h->over=h->dir; }
        h->e=planet::normalize(planet::cross(std::fabs(h->dir.y)<.9999 ? Vec{0,1,0} : Vec{1,0,0},h->dir)); h->n=planet::cross(h->dir,h->e); h->base=s.height;
        int n=k.least+int(h->roll()*(k.most-k.least+1)), guests=0; if (small) n=std::clamp(int(std::lround(n*(.25+.35*h->roll()))),1,6);
        // Some herds graze together with others of the same land.
        if (!small && !k.with.empty() && h->roll()<.6) { const int w=k.with[std::size_t(h->roll()*double(k.with.size()))%k.with.size()]; const Kind& g=kinds_[std::size_t(w)];
            if (fits(g,slot,planet::latitude(h->dir),planet::longitude(h->dir),s)) { h->guests=w; guests=std::max(1,int((g.least+h->roll()*(g.most-g.least+1))*.6)); n+=guests; } }
        h->room=std::max(k.length,guests ? kinds_[std::size_t(h->guests)].length : 0)*1.9*std::sqrt(double(n)); h->face=h->roll()*2*planet::kPi; h->wait=20+60*h->roll(); h->turn=h->dice%6;
        if (k.rooted()) { if (small) { h->small=true; grow(*h,k,t,2+int(h->roll()*(3+k.most*.06)),0,std::ldexp(radius_*planet::kPi/2,-level_-kFewer)*.7); } else grow(*h,k,t,n,k.glade,k.spread); return h; } if (small) { h->small=h->tight=true; h->reach=h->room+30; h->wide=.6; }
        // Among groves the herd keeps to its glade.
        for (const auto& g:kinds_) if (g.rooted() && slot==0) { h->tight=true; h->reach=std::min(h->reach,std::max(h->room+5,g.glade)); }
        for (int j=0;j<n;++j) { One m; m.id=++ids_; m.kind=i; if (guests && h->roll()*(n-j)<guests) { m.kind=h->guests; --guests; } const Kind& own=kinds_[std::size_t(m.kind)];
            const bool young=j>1 && h->roll()<own.young; // beside one another, not in one another
            for (int q=0;q<30;++q) { const double r=h->room*std::sqrt((j+h->roll())/n)*(1+q*.03), a=j*2.39996+h->roll(); m.x=r*std::cos(a); m.y=r*std::sin(a)*.8;
                if (std::none_of(h->all.begin(),h->all.end(),[&](const One& o) { return std::hypot(o.x-m.x,o.y-m.y)<between(m,o)*1.15; })) break; }
            m.yaw=h->face+(h->roll()-.5)*2.2; m.size=float(young ? .52+.2*h->roll() : .92+.14*h->roll()); m.tint=float(.88+.24*h->roll())*own.tone; if (!own.forms.empty()) choose(*h,own,m,young); else if (own.selves) be(*h,own,m,j,s);
            m.beat=.9+.2*h->roll(); m.phase=h->roll(); m.left=1+8*h->roll(); m.act=m.was=!own.hunts && !own.folk && h->roll()<.62 ? Deed::Graze : rest(*h);
            if (k.flies()) { const double b=h->roll()*2*planet::kPi; m.round=(22+26*h->roll())*std::pow(std::max(1.0,k.speed/9),1.5)*(h->wide>1 ? 1.8 : 1); m.x=m.round*std::cos(b)+40*h->wide*h->wide*(h->roll()-.5); m.y=m.round*std::sin(b)+40*h->wide*h->wide*(h->roll()-.5); m.yaw=-b;
                m.act=m.was=Deed::Glide; m.size=float(.94+.1*h->roll()); m.left=4+30*h->roll(); m.lift=h->low+h->roll()*(h->top-h->low);
                if (k.flaps) { m.act=m.was=Deed::Fly; m.x=(j%2)*k.length*2.2-j*k.length*2.5*std::sin(h->face)+h->roll(); m.y=-j*k.length*2.5*std::cos(h->face)+h->roll(); m.yaw=h->face; m.beat=1; m.lift=h->all.empty() ? m.lift : h->all[0].lift+(h->roll()-.5)*k.length*3; m.lift=std::clamp(m.lift,h->low,h->top); } }
            m.own.calf=own.selves ? m.need.child : young; h->all.push_back(m); }
        h->bands[0]={.room=h->room,.face=h->face,.count=int(h->all.size())}; if (k.hunts && slot==0 && !h->tight) game(*h,k,s); return h;
    }
    /// One of a people: five to a fire, the first two of them grown.
    // GIVEN(fires): five to a fire; work between who sits and who digs; by what each of them does all day, once such peoples have a day of their own.
    void be(Flock& h, const Kind& k, One& m, int j, const Site& s) {
        namespace S=aiverse::genesis::selves; const auto& p=k.selves->people; const std::uint64_t key=S::detail::mix(std::uint64_t(h.roll()*4294967296.)<<32|std::uint32_t(j)), fire=S::detail::mix(std::uint64_t(std::abs(planet::latitude(h.dir)*1e4))<<32^std::uint64_t(std::int64_t(planet::longitude(h.dir)*1e4))^std::uint64_t(j/5)<<58);
        double years=k.selves->ages.of(key); if (j%5<2) for (int i=1;years<p.grownYears && i<40;++i) years=k.selves->ages.of(key+std::uint64_t(i)); const bool child=years<p.grownYears; const double work=child ? .25 : .25+.6*S::detail::even(key,70);
        m.self=S::self(p,{key,fire,p.seed,work,1+2*double(!child && work>.6)},years); m.size=m.self.size; m.tint=1; m.need={true,float(s.warm),0,float(work),float(years/p.lifeYears),float(aiverse::genesis::wardrobe::means(S::detail::even(fire,71),aiverse::genesis::wardrobe::kGathers)),child,std::uint32_t(fire),std::uint32_t(key)}; }
    /// Not far from a pack there is often what it is after, so that its hunt can be seen.
    void game(Flock& h, const Kind& k, const Site& s) {
        const double lat=planet::latitude(h.dir), lon=planet::longitude(h.dir); double sum=0; const auto weight=[&](const Kind& g) { return !g.hunts && !g.folk && !g.dark && !g.rooted() && g.length>k.length*.25 && g.length<k.length*2.4 && g.tall<k.tall*3 && fits(g,0,lat,lon,s) ? g.share : 0.; };
        for (const auto& g:kinds_) sum+=weight(g); if (sum<=0 || h.roll()>.75) return;
        double q=h.roll()*sum; int who=-1; for (std::size_t i=0;i<kinds_.size();++i) if (const double w=weight(kinds_[i]);w>0) { who=int(i); if ((q-=w)<=0) break; }
        const Kind& g=kinds_[std::size_t(who)]; const int n=std::clamp(int(g.least+h.roll()*3),2,7); auto& b=h.bands[1]; b.room=g.length*1.9*std::sqrt(double(n)); const double a=h.roll()*2*planet::kPi, r=std::max(30.,h.room+b.room+k.length*7); b.goalX=std::sin(a)*r; b.goalY=std::cos(a)*r; b.face=a; b.count=n; h.guests=who;
        for (int j=0;j<n;++j) { One m; m.id=++ids_; m.kind=who; m.own.band=1; const bool young=j>1 && h.roll()<g.young; m.own.calf=young; for (int t=0;t<30;++t) { const double l=b.room*std::sqrt((j+h.roll())/n)*(1+t*.03), c=j*2.39996+h.roll(); m.x=b.goalX+l*std::cos(c); m.y=b.goalY+l*std::sin(c); if (std::none_of(h.all.begin(),h.all.end(),[&](const One& o) { return std::hypot(o.x-m.x,o.y-m.y)<between(m,o)*1.15; })) break; }
            m.yaw=a+(h.roll()-.5)*2.2; m.size=float(young ? .52+.2*h.roll() : .92+.14*h.roll()); m.tint=float(.88+.24*h.roll())*g.tone; if (!g.forms.empty()) choose(h,g,m,young); m.beat=.9+.2*h.roll(); m.phase=h.roll(); m.left=1+7*h.roll(); m.act=m.was=h.roll()<.62 ? Deed::Graze : rest(h); h.all.push_back(m); }
    }
    double between(const One& a, const One& b) const { return a.kind==b.kind ? kinds_[std::size_t(a.kind)].length : (kinds_[std::size_t(a.kind)].length+kinds_[std::size_t(b.kind)].length)/2; }
    /// Sex, age and coat of one animal, by the shares of the looks and what the herd has already.
    static void choose(Flock& h, const Kind& k, One& m, bool young) {
        if (young && std::none_of(k.forms.begin(),k.forms.end(),[](const auto& f) { return f.young; })) young=false;     // a calf looks like the grown ones, only small
        const auto open=[&](std::size_t f) { return k.forms[f].young==young && (!k.forms[f].season || k.forms[f].season==h.season) && std::count_if(h.all.begin(),h.all.end(),[&](const One& o) { return o.kind==m.kind && o.form==int(f); })<k.forms[f].most; };
        for (std::size_t f=0;f<k.forms.size() && m.form<0;++f) if (open(f) && std::count_if(h.all.begin(),h.all.end(),[&](const One& o) { return o.kind==m.kind && o.form==int(f); })<k.forms[f].least) m.form=int(f);
        double sum=0; for (std::size_t f=0;f<k.forms.size();++f) if (open(f)) sum+=k.forms[f].share;
        double q=h.roll()*sum; if (m.form<0) for (std::size_t f=0;f<k.forms.size();++f) if (open(f)) { m.form=int(f); if ((q-=k.forms[f].share)<=0) break; }
        if (m.form<0) return;
        const auto& f=k.forms[std::size_t(m.form)]; if (m.size>.8f || f.young) m.size=float(f.low+(f.high-f.low)*h.roll());
    }
    /// Clumps with gaps between them, thinner towards the edge and with stragglers far beyond it, so that no ring shows; no two trunks in one another.
    /// Each keeps to the tile it belongs to, and those between the groves keep off the grove, so that none has to know of another.
    void grow(Flock& h, const Kind& k, const planet::Tile& t, int n, double glade, double spread) {
        const double cells=std::ldexp(1.0,t.level), edge=k.length*.7*cells/(radius_*planet::kPi/2); const Vec grove=faunaSpot({t.face,level_,t.x>>(t.level-level_),t.y>>(t.level-level_)});
        const auto own=[&](double x, double y) { const Vec d=at(h,x,y); double a, b; if (planet::faceOf(d,a,b)!=t.face) return false; const double u=(a+1)/2*cells-t.x, v=(b+1)/2*cells-t.y;
            return u>edge && u<1-edge && v>edge && v<1-edge && (!h.small || length(d-grove)*radius_>k.spread*kStray); };
        h.room=spread; const double a0=h.roll()*2*planet::kPi, a1=h.roll()*2*planet::kPi;
        for (int j=0;j<n;++j) { One m; bool free=false;
            for (int q=0;q<24 && !free;++q) { double r=glade+(spread-glade)*std::pow(h.roll(),.8); if (!h.small && j%4==3) r+=spread*(kStray-1)*std::pow(h.roll(),2.); const double a=h.roll()*2*planet::kPi; m.x=r*std::cos(a); m.y=r*std::sin(a); m.size=float(k.tall>20 || k.glade<k.tall ? .82+.26*h.roll() : .5+.6*std::sqrt(h.roll()));     // a village is built to the measure of its people
                if (!own(m.x,m.y)) continue;
                if (h.roll()>.55+.45*std::sin(m.x*.045+a0)*std::sin(m.y*.05+a1)) continue;
                free=std::none_of(h.all.begin(),h.all.end(),[&](const One& o) { return std::hypot(o.x-m.x,o.y-m.y)<k.length*.55*(o.size+m.size); }); }
            if (!free) continue;
            m.id=++ids_; m.kind=h.kind; m.yaw=h.roll()*2*planet::kPi; if (k.faces<=Kind::kStar) m.yaw=(k.faces<Kind::kStar ? k.faces : std::atan2(h.e.x,h.n.x))+(m.yaw-planet::kPi)*.03;      // a locked planet has its star over (1,0,0)
            m.tint=float(.82+.32*h.roll())*k.tone; m.phase=h.roll(); h.all.push_back(m); }
    }
    static Deed rest(Flock& h) { return h.roll()<.6 ? Deed::Look : Deed::Stand; }
    void settle(const planet::Tile& t, const Site& s) {
        auto& c=cells_[key(t)]; c.here=true; c.seen=frame_; c.site=s;
        for (int slot=0;slot<3;++slot) if (!c.flocks[slot] && (slot || s.rise<56)) c.flocks[slot]=flock(t,s,slot);
    }
    /// A small group between the herds, so that who flies over a living land by chance meets somebody: many where it is green, few in the desert, on the ice and among dense trees; on an invented world, whose open land has plants too, never few.
    void few(const planet::Tile& t, const Site& s) {
        auto& c=few_[key(t)]; c.here=true; c.seen=frame_; if (!s.dry) return;
        const planet::Tile whole{t.face,level_,t.x>>kFewer,t.y>>kFewer}; const Vec p=faunaSpot(t); const double lat=planet::latitude(p), lon=planet::longitude(p), trees=s.trees/255., green=std::min(1.,s.grass/255.*1.5+trees);
        for (int slot=0;slot<3;++slot) {
            if (c.flocks[slot] || (!slot && (s.rise>=40 || trees>.6 || length(p-faunaSpot(whole))*radius_<130))) continue;       // there the herd itself stands
            std::uint32_t d=dice(t,slot+11); const auto roll=[&] { d=d*1664525u+1013904223u; return double(d>>8)/16777216.0; }; roll();
            if (roll()>(slot==2 ? .7 : (slot ? .5 : .75*(1-.5*trees))*(hosts_ ? .6+.4*green : .3+.7*green))) continue;
            double sum=0; const auto weight=[&](const Kind& k) { return !k.roosts && fits(k,slot,lat,lon,s) ? k.share*(slot==2 ? 1 : std::min(1.,6/std::max(k.length,.1)))*(k.hunts ? .5 : 1) : 0.; };      // the giants keep to their herds
            for (const auto& k:kinds_) sum+=weight(k); double q=roll()*sum; int who=-1; if (sum>0) for (std::size_t i=0;i<kinds_.size();++i) if (const double w=weight(kinds_[i]);w>0) { who=int(i); if ((q-=w)<=0) break; }
            if (who<0) continue; c.flocks[slot]=flock(t,s,slot,who,true);
            // Some of the flocks are on their way high over the land, where the camera flies.
            if (slot==1) { auto& h=*c.flocks[slot]; const double q2=roll(), up=q2*q2*450; h.low+=up; h.top+=up; for (auto& m:h.all) m.lift+=up; } }
    }
    /// The herds around the camera and around the place it looks at or goes to.
    void gather(Vec foot, Vec look, double altitude, double range) {
        const double apart=length(look-foot)*radius_; look_=look;
        if (altitude<kFar*2) around(foot,foot,altitude,range);
        // From high up what counts is the place of the landing; a tilted camera looks past the first circle.
        if (altitude>=kFar*2 || apart>range*.5) around(look,foot,altitude,std::min(range,4500.0));
        if (altitude<kFew*1.5) { const double range2=kFew, step=std::ldexp(radius_*planet::kPi/2,-level_-kFewer)*.7; const Vec e=planet::normalize(planet::cross(std::fabs(foot.y)<.99 ? Vec{0,1,0} : Vec{1,0,0},foot)), n=planet::cross(foot,e); const int k=int(std::ceil(range2/step));
            for (int y=-k;y<=k;++y) for (int x=-k;x<=k;++x) { if (x*x+y*y>k*k) continue; const planet::Tile t=tile(planet::normalize(foot+(e*(x*step)+n*(y*step))*(1/radius_)),level_+kFewer); auto& c=few_[key(t)]; if (c.seen==frame_) continue; c.seen=frame_;
                if (!c.here) { asks_.push_back({t,.5/(1+length(t.at(.5,.5)-foot)*radius_/1200)}); continue; }
                for (const auto& p:c.flocks) if (Flock* h=p.get(); h && h->all.size()) { h->far=std::hypot(length(h->dir-foot)*radius_,altitude); near_.push_back(h); } } }
        std::sort(near_.begin(),near_.end(),[](const Flock* a, const Flock* b) { return a->far<b->far; });
    }
    /// The herd at the place the eye looks at. It comes only where nobody of the land is near by, and out of sight: before the camera is there, or far off.
    void receive(Vec foot, Vec look, double altitude, const Height& height) {
        const double way=std::hypot(length(look-foot)*radius_,altitude);
        // Who was met stays until nobody can see it, also when the eye looks elsewhere.
        std::erase_if(host_,[&](Host& h) { if (h.flock) h.flock->far=std::hypot(length(h.flock->dir-foot)*radius_,altitude); return length(look-h.place)*radius_>900 && (!h.flock || h.flock->far>kinds_[std::size_t(h.flock->kind)].sight+300); });
        for (auto& h:host_) if (h.flock && !h.flock->all.empty()) near_.insert(near_.begin(),h.flock.get());
        if (std::any_of(host_.begin(),host_.end(),[&](const Host& h) { return length(look-h.place)*radius_<=900; })) return;
        Host o;
        if (way>250 || frame_<200) {
            const planet::Tile t=tile(look,level_); const auto c=cells_.find(key(t)); if (c==cells_.end() || !c->second.here) { asks_.push_back({t,3}); return; }
            const Vec e=planet::normalize(planet::cross(std::fabs(look.y)<.9999 ? Vec{0,1,0} : Vec{1,0,0},look)), n=planet::cross(look,e); const auto spot=[&](double x, double y) { return planet::normalize(look+(e*x+n*y)*(1/radius_)); };
            for (const Flock* h:near_) if (const Kind& k=kinds_[std::size_t(h->kind)];!k.flies() && !k.rooted() && !k.dark && length(h->dir-look)*radius_<150) { o.place=look; o.set=true; host_.push_back(std::move(o)); return; }
            // Whoever may live here, the well visible first; by the place alone, so it is the same herd the next time.
            const Site& s=c->second.site; const double lat=planet::latitude(look), lon=planet::longitude(look); double sum=0; const auto weight=[&](const Kind& k) { return fits(k,0,lat,lon,s) && (!k.dark || (light && light(look)<.03)) ? k.share*std::clamp(k.tall,.3,2.) : 0.; };
            for (const auto& k:kinds_) sum+=weight(k); std::uint32_t d=dice(t,7)^std::uint32_t(std::int32_t(lat*600))*2654435761u^std::uint32_t(std::int32_t(lon*600))*0x85ebca77u; d^=d>>13; d*=0x5bd1e995u; d^=d>>15;
            double q=double(d>>8)/16777216.0*sum; int who=-1; if (sum>0) for (std::size_t i=0;i<kinds_.size();++i) if (const double w=weight(kinds_[i]);w>0) { who=int(i); if ((q-=w)<=0) break; }
            if (who<0) { o.place=look; o.set=true; host_.push_back(std::move(o)); return; }
            const double first=std::clamp(way*.05,14.,60.)+kinds_[std::size_t(who)].length*1.5;
            for (int i=0;i<40;++i) {
                const double a=double(d%628)*.01+i*2.39996, r=first+i*3.2, x=std::sin(a)*r, y=std::cos(a)*r; double h; if (!height(spot(x,y),h)) return;      // the ground is not here yet
                double low=h, high=h; bool all=true; for (int j=0;j<6;++j) { double z; all=all && height(spot(x+std::sin(j*1.0472)*16,y+std::cos(j*1.0472)*16),z); low=std::min(low,z); high=std::max(high,z); }
                if (!all) return; if (low<shore || high-low>13) continue;
                o.flock=flock(t,s,0,who); o.flock->dir=spot(x,y); o.flock->base=h; o.flock->e=planet::normalize(planet::cross(std::fabs(o.flock->dir.y)<.9999 ? Vec{0,1,0} : Vec{1,0,0},o.flock->dir)); o.flock->n=planet::cross(o.flock->dir,o.flock->e); o.flock->reach=o.flock->room+22; break;
            }
            o.place=look; o.set=true;
        }
        if (!o.set) return;
        if (o.flock && !o.flock->all.empty()) { o.flock->far=std::hypot(length(o.flock->dir-foot)*radius_,altitude); near_.insert(near_.begin(),o.flock.get()); }
        host_.push_back(std::move(o));
    }
    /// The flock between the eye and the place it looks at from afar.
    void escort(Vec foot, Vec look, double altitude, const Height& height) {
        auto& o=wing_; if (o.set && length(look-o.place)*radius_>900 && (fresh || !o.flock || o.flock->far>kinds_[std::size_t(o.flock->kind)].sight+300)) o={};
        const auto fly=[&](const Flock& h) { near_.insert(near_.begin(),wing_.flock.get()); wing_.flock->far=std::hypot(length(h.dir-foot)*radius_,altitude-h.low); };
        if (o.set || !fresh || length(from)<radius_*.5) { if (o.flock) fly(*o.flock); return; }
        const planet::Tile t=tile(look,level_); const auto c=cells_.find(key(t)); if (c==cells_.end() || !c->second.here) { asks_.push_back({t,3}); return; }
        const Site& s=c->second.site; const double lat=planet::latitude(look), lon=planet::longitude(look); int who=-1; double best=0;
        for (std::size_t i=0;i<kinds_.size();++i) { const Kind& k=kinds_[i]; if (k.dark || k.length<.3 || !fits(k,1,lat,lon,s)) continue; const double w=k.share*std::min(k.length,4.); if (w>best) { best=w; who=int(i); } }
        double floor; if (who<0) { o.place=look; o.set=true; return; } if (!height(look,floor)) return;
        const Kind& k=kinds_[std::size_t(who)]; const Vec to=look*(radius_+floor)-from; const double way=length(to), off=std::clamp(k.length*55,38.,300.); if (way<off*2) { o.place=look; o.set=true; return; }
        const Vec p=from+to*(off/way), up=planet::normalize(p); double under; if (!height(up,under)) return;
        const double over=length(p)-radius_-under, lift=length(p)-radius_-floor; o.place=look; o.set=true; if (over<12) return;
        o.flock=flock(t,s,1,who); auto& h=*o.flock; h.hangs=true; h.over=look; h.dir=up; h.base=floor; h.wide=.35; h.low=std::max(lift-over+8,lift-off*.2); h.top=std::max(h.low+2,lift);
        h.e=planet::normalize(planet::cross(std::fabs(up.y)<.9999 ? Vec{0,1,0} : Vec{1,0,0},up)); h.n=planet::cross(up,h.e);
        for (auto& m:h.all) { m.lift=h.low+h.roll()*(h.top-h.low); if (!k.flaps) { m.x*=.5; m.y*=.5; } } fly(h);
    }
    void around(Vec from, Vec foot, double altitude, double range) {
        const Vec e=planet::normalize(planet::cross(std::fabs(from.y)<.99 ? Vec{0,1,0} : Vec{1,0,0},from)), n=planet::cross(from,e); const double step=std::ldexp(radius_*planet::kPi/2,-level_)*.6; const int k=int(std::ceil(range/step));
        for (int y=-k;y<=k;++y) for (int x=-k;x<=k;++x) { if (x*x+y*y>k*k) continue;
            const planet::Tile t=tile(planet::normalize(from+(e*(x*step)+n*(y*step))*(1/radius_)),level_); auto& c=cells_[key(t)]; if (c.seen==frame_) continue; c.seen=frame_;
            if (!c.here) { const Vec m=t.at(.5,.5); asks_.push_back({t,.6/(1+std::min(length(m-foot),length(m-look_))*radius_/2500)}); continue; }
            for (const auto& p:c.flocks) if (Flock* h=p.get(); h && h->all.size()) { h->far=std::hypot(length(h->dir-foot)*radius_,altitude); near_.push_back(h); } }
    }
    void search() {
        auto& s=seek_; if (!s.on || s.done) return;
        const Kind& k=kinds_[std::size_t(s.kind)]; const bool air=k.flies();
        // The best of what was glimpsed from afar is looked at with care.
        // The tile around the place itself answers first: what stands right there wins over what a farther tile happened to bring sooner.
        while (!s.near.empty() && std::find(s.wait.begin(),s.wait.end(),s.tiles[0].tile)==s.wait.end()) {
            const auto c=cells_.find(key(s.near[0].tile));
            if (c==cells_.end() || !c->second.here) { asks_.push_back({s.near[0].tile,9}); return; }
            c->second.seen=frame_; Flock* h=c->second.flocks[k.slot()].get(); s.near.erase(s.near.begin());
            if (h && h->kind==s.kind && !h->all.empty() && h->wide<=1) {
                // Of a grove the best grown body at the glade is looked at, with the others behind it. A tree with a village is looked at from the glade:
                // farther off the wood round it stands before the lens.
                Vec dir=h->dir; if (k.rooted()) { const auto& m=*std::max_element(h->all.begin(),h->all.end(),[&](const One& a, const One& b) { const auto fit=[&](const One& o) { return o.size-std::hypot(o.x,o.y)/k.spread; }; return fit(a)<fit(b); }); dir=at(*h,m.x,m.y); }
                // A herd walks about the place it belongs to: whoever asked from beside it gets the animal next to him, anybody else the one in its middle.
                else if (!air) { double x=dot(s.from-h->dir,h->e)*radius_, y=dot(s.from-h->dir,h->n)*radius_;
                    if (std::hypot(x,y)>h->reach*1.5) { x=y=0; for (const auto& m:h->all) { x+=m.x/double(h->all.size()); y+=m.y/double(h->all.size()); } }
                    double least=1e30; for (const auto& m:h->all) if (const double off=std::hypot(m.x-x,m.y-y); m.kind==s.kind && off<least) { least=off; dir=at(*h,m.x,m.y); } }      // guests of another kind walk among them
                s.found={s.kind,dir,air ? std::clamp(k.length*3.4,k.length<1 ? 7. : 26.,90.) : k.rooted() ? (k.tall>20 ? 36.0 : std::max(5.0,std::hypot(k.tall,k.length)*(k.tall>k.length*1.6 ? 3.6 : 2.2))) : h->room*1.5+k.tall*5,air ? 88.0 : k.rooted() ? (k.tall>20 ? 87.0 : 83.0) : 80.0}; if (air) welcome(*h,k); s.done=true; s.on=false; return; }
            if (++s.tried>200) { s.done=true; s.on=false; return; }
        }
        while (s.wait.size()<4 && s.next<s.tiles.size()) s.wait.push_back(s.tiles[s.next++].tile);
        for (const auto& t:s.wait) asks_.push_back({t,8});
        if (s.wait.empty()) { s.done=true; s.on=false; }
    }
    /// Somebody comes to look: for a minute the flock turns low over one place, one above another.
    static void welcome(Flock& h, const Kind& k) { h.calm=60; h.goalX=h.goalY=0;
        for (std::size_t i=0;i<h.all.size();++i) { auto& m=h.all[i]; m.high=-1e30; const double b=double(i)*2.4; m.round=std::max({4.5,k.length*1.7,k.speed*.9})+double(i)*.7; m.x=m.round*std::cos(b); m.y=m.round*std::sin(b); m.yaw=-b; m.lift=std::max(1.6,std::min(k.low,3.0))+double(i)*std::max(.6,k.tall*.35); m.was=m.act=i%2 || k.flaps ? Deed::Fly : Deed::Glide; m.blend=1; } }

    static void go(One& m, Deed d, double left) { if (d!=m.act) { m.was=m.act; m.act=d; m.blend=0; } m.left=left; }
    void soar(Flock& h, const Kind& k, double dt) {     // circles to the left on a rising stream of air, now and then a few beats back towards its middle
        h.calm=std::max(0.0,h.calm-dt); for (auto& m:h.all) Habits::voice(m,dt); h.hush-=dt;
        // Who flies in a flock keeps in touch, seldom; one that flies alone calls at dawn and at dusk only.
        if (h.hush<0 && !h.all.empty() && (h.ear-=dt)<0) { h.ear=4; const double now=light ? light(h.dir) : .5; const bool dim=now>.004 && now<.12; if (h.roll()<(dim ? .03+.06*h.courts : h.all.size()>1 ? .012 : 0)) Habits::call(h,h.all[std::size_t(h.roll()*double(h.all.size()))%h.all.size()],Habits::Ways{.length=k.length},1,Habits::Why::Kin); }
        for (auto& m:h.all) { m.left-=dt; m.blend=std::min(1.0,m.blend+dt/.7); const double off=std::hypot(m.x-h.goalX,m.y-h.goalY); const bool glides=m.act==Deed::Glide, calm=h.calm>0;
            if (!k.flaps && (m.left<0 || (glides && off>130*h.wide))) go(m,glides ? Deed::Fly : Deed::Glide,glides ? 2+3*h.roll()+off/90 : 14+30*h.roll());
            if (calm || m.act==Deed::Glide) m.yaw-=dt*k.speed/m.round*(calm ? 1 : .3+.7*m.blend); else if (off>(k.flaps ? 110 : 60)*h.wide) m.yaw+=std::clamp(turned(std::atan2(h.goalX-m.x,h.goalY-m.y)-m.yaw),-.7*dt,.7*dt);
            m.x+=std::sin(m.yaw)*k.speed*dt; m.y+=std::cos(m.yaw)*k.speed*dt;
            if (calm) continue;
            // Back to its own circle and height after a guest.
            m.round=std::max(m.round,std::min(m.round+dt*2,22*std::pow(std::max(1.0,k.speed/9),1.5)));
            m.lift=m.lift<h.low ? m.lift+dt*.8 : k.flaps ? m.lift : std::clamp(m.lift+dt*(m.act==Deed::Glide ? .35 : -1.1),h.low,h.top); }
    }
    /// Up and down: each keeps the height of its flight and goes over what stands in its way in good time, never faster than such an animal can climb.
    void rise(Flock& h, const Kind& k, double dt, const Height& height) const {
        const double clear=std::max(1.5,k.tall), fast=1+k.speed*.45; const bool seen=h.far<kNear;
        for (auto& m:h.all) {
            if (m.high<-1e29 || (frame_+m.id)%(h.far>kNear ? 40 : 10)==0) { double z; m.over=-1e30; for (double ahead:{0.,1.5,3.5}) if (height(at(h,m.x+std::sin(m.yaw)*k.speed*ahead,m.y+std::cos(m.yaw)*k.speed*ahead),z)) m.over=std::max(m.over,z+clear); }      // the ground is asked now and then
            const double want=std::max(h.base+m.lift,m.over);
            if (m.high<-1e29) { m.high=want; m.climb=0; continue; }
            if (!seen) m.pass=0; else if ((frame_+m.id)%5==0) m.pass=passes(h,m,k);
            const double to=std::clamp((want-m.high)*.9+m.pass*fast,-fast*.6,fast); m.climb+=std::clamp(to-m.climb,-fast*1.6*dt,fast*1.6*dt); m.high+=m.climb*dt; }
    }
    /// Two whose ways cross in the air pass over one another: how strongly this one has to climb, below 0 to sink.
    double passes(const Flock& h, const One& m, const Kind& k) const {
        const Room& a=roomOf(m); double up=0; const double vx=std::sin(m.yaw)*k.speed, vy=std::cos(m.yaw)*k.speed;
        for (const Flock* g:near_) { const Kind& q=kinds_[std::size_t(g->kind)]; if (!q.flies() || g->far>=kNear*1.3) continue; const bool own=g==&h; const Vec d=g->dir-h.dir; const double ox=own ? 0 : planet::dot(d,h.e)*radius_, oy=own ? 0 : planet::dot(d,h.n)*radius_;
            for (const One& p:g->all) { if (&p==&m || p.high<-1e29) continue; const Room& b=roomOf(p); const double need=(a.calm.around*m.size+b.calm.around*p.size)*1.15, x=p.x+ox-m.x, y=p.y+oy-m.y, wx=std::sin(p.yaw)*q.speed-vx, wy=std::cos(p.yaw)*q.speed-vy, w=wx*wx+wy*wy; if (std::hypot(x,y)>need+std::sqrt(w)*3) continue;
                const double t=std::clamp(-(x*wx+y*wy)/std::max(w,1e-9),0.,3.), least=std::hypot(x+wx*t,y+wy*t); if (least>need) continue;
                const double tall=std::max(double(a.high-b.low),double(b.high-a.low))*1.25+.15, off=m.high-p.high, side=off!=0 ? (off>0 ? 1 : -1) : m.id>p.id ? 1 : -1; if (std::fabs(off)>=tall) continue; up+=side*std::min(1.,(tall-std::fabs(off))/tall*2.2); } }
        return std::clamp(up,-1.2,1.2);
    }
    const Room& roomOf(const One& m) const { const Kind& k=kinds_[std::size_t(m.kind)]; return m.form>=0 && k.forms[std::size_t(m.form)].own ? k.forms[std::size_t(m.form)].room : k.room; }
    /// Who stands about of the other herds and groves, as this one sees them.
    void neighbours(Flock& h) const {
        h.others.clear(); if (h.far>kNear) return; double wide=0; for (const One& m:h.all) wide=std::max(wide,std::sqrt(m.x*m.x+m.y*m.y)+roomOf(m).swung.around); h.extent=wide+20;
        for (const Flock* g:near_) { if (g==&h || g->all.empty()) continue; const Kind& k=kinds_[std::size_t(g->kind)]; if (k.flies() || g->out==0) continue; const Vec d=g->dir-h.dir; const double x=planet::dot(d,h.e)*radius_, y=planet::dot(d,h.n)*radius_; if (std::hypot(x,y)>wide+(k.rooted() ? k.spread+30 : g->extent)) continue;
            for (const One& m:g->all) {      // of the hundreds around only the few beside the herd are looked at closer
                const double px=x+m.x, py=y+m.y, far=px*px+py*py; const Room& r=roomOf(m); const double most=wide+std::max(r.calm.around,r.swung.around)*double(m.size)+8; if (far>=most*most || (k.rooted() && (!r.known || r.open))) continue;
                const Stand s{px,py,m.yaw,double(m.size),Habits::swings(m.act) || (Habits::swings(m.was) && m.blend<1) ? &r.swung : &r.calm}; const double least=wide+s.row->around*s.size+8; if (far<least*least) h.others.push_back(s); } }
    }
    /// Herds on the ground: Habits.h says what they do, this what each can and where the ground lets them go.
    /// The stones and trunks round a herd, asked for anew three times a second: they come and go with the eye.
    void around(Flock& h) {
        if (!boulders || h.far>kNear) { h.rocks.clear(); return; } if (h.laid && frame_<h.laid+10) return; h.laid=frame_; double low=1e9; for (const One& m:h.all) low=std::min(low,Habits::step(kinds_[std::size_t(m.kind)].tall)*m.size);
        found_.clear(); boulders(h.dir*(radius_+h.base),h.extent+15,low,found_); std::vector<Rocks::One> all; all.reserve(found_.size()); for (const auto& q:found_) { const Vec d=planet::normalize(q.at)-h.dir; all.push_back({planet::dot(d,h.e)*radius_,planet::dot(d,h.n)*radius_,q.round,q.tall}); } h.rocks.lay(std::move(all));
    }
    void live(Flock& h, double dt, const Height& height) { neighbours(h); around(h);
        const auto ways=[&](const One& m) { const Kind& k=kinds_[std::size_t(m.kind)]; const Kind::Form* f=m.form>=0 && k.forms[std::size_t(m.form)].own ? &k.forms[std::size_t(m.form)] : nullptr;
            auto wheel=k.wheel; if (roomOf(m).wheel>0) wheel.radius=roomOf(m).wheel; if (wheel.as==Rolling::As::Ball && wind>=0) wheel.wind=wind;
            return f ? Habits::Ways{f->speed,f->run,f->stride,f->runStride>0 ? f->runStride : f->stride,k.length,k.hunts,f->lies,k.folk,&f->room,f->guards,wheel,k.tall,f->crawls} : Habits::Ways{k.speed,k.run,k.stride,k.runStride>0 ? k.runStride : k.stride,k.length,k.hunts,k.lies,k.folk,&k.room,k.guards,wheel,k.tall,k.crawls}; };
        const auto dry=[&](double x0, double y0, double x, double y) { double a, b, c; if (!height(at(h,x0,y0),a) || !height(at(h,(x0+x)/2,(y0+y)/2),b) || !height(at(h,x,y),c)) return false; const double l=std::max(1.,std::hypot(x-x0,y-y0)); return std::min(b,c)>shore+.3 && std::fabs(b-a)<.3*l && std::fabs(c-b)<.3*l; };
        const auto slope=[&](double x, double y) { constexpr double e=.6; double a, b, c, d; if (!height(at(h,x-e,y),a) || !height(at(h,x+e,y),b) || !height(at(h,x,y-e),c) || !height(at(h,x,y+e),d)) return Rolling::Slope{}; return Rolling::Slope{(b-a)/(2*e),(d-c)/(2*e)}; };
        Habits::live(h,dt,ways,dry,light ? light(h.dir) : .5,slope);
    }

    double radius_=1, sharp_=.0006; Vec look_; std::uint32_t seed_=0, ids_=0x10000; int level_=2; std::uint64_t frame_=1;
    std::vector<Kind> kinds_; std::unordered_map<std::uint64_t,Cell> cells_; std::unordered_map<std::uint64_t,Few> few_; std::vector<Flock*> near_; std::vector<Ask> asks_; std::vector<Beast> out_; std::vector<Boulder> found_; Seek seek_; std::vector<Host> host_; Host wing_; bool hosts_=false;
};

} // namespace genesis::world
