#pragma once
// A settlement in the scene (docs/town-life.md): the houses of Abodes.h, who lives between them (Dwellers.h), what goes about (Haul.h, Bustle.h) and the smoke over it, on one clock
// and from one Township, which the worker of the page has made. The layers belong to the viewer; this one keeps them in step and answers what a place in the town is.
#include "MatLayer.h"
#include "Abodes.h"
#include "Bustle.h"
#include "Dwellers.h"
#include "HiveFolk.h"
#include "Paving.h"
#include "Township.h"
#include <array>
#include <unordered_map>

namespace genesis::world {

class Settlers {
public:
    using Point=nation::Point;
    static constexpr double kFar=9000, kNear=700;                      // metres to the edge: beyond, nobody and nothing moves; from here on their bodies are asked for
    /// What the scene knows at this moment. sun: the way to the star in the axes of the body; day: of the calendar, any whole number that goes on; wind: m/s.
    struct Now { Vec eye, sun; double day=0, hour=12, warm=15, rain=0, storm=0, wind=2, seconds=0; };      // seconds: of the picture, by which the herd moves its arms
    struct Ground { std::function<double(Vec)> height, water; };       // metres over the radius, NaN while nobody knows; water: of its surface there, -1e9 without any
    bool lean=false;                                                   // a phone
    Abodes* abodes=nullptr; Bustle* bustle=nullptr; MatLayer* mat=nullptr;
    unsigned changes=0;                                                // grows with another town

    void set(int body, double radius, Township t) {
        const bool other=body!=body_ || t.plan.id!=town_.plan.id; body_=body; radius_=radius; town_=std::move(t); up_=planet::normalize(town_.homes.up); x_=planet::normalize(planet::cross(std::fabs(up_.y)<.9999 ? Vec{0,1,0} : Vec{1,0,0},up_)); y_=planet::cross(up_,x_);
        customs_=Customs::of(town_.folk,town_.ways,town_.dayHours,town_.locked); life_.manner(town_.manner); life_.dig(town_.pit()); if (life_.flies()) life_.wings(0,{}); life_.set(town_.plan,town_.era,town_.folk,customs_,town_.year); crowd_.set(std::move(town_.walks)); town_.walks={}; wide_=0; for (const auto& q:town_.homes.trunks) wide_=std::max({wide_,std::fabs(q.x),std::fabs(q.y)}); laid_=housed_=false; roofs_.clear(); floor_=0; smoked_=-1e9; if (other) shown_.clear(); ++changes;
        if (abodes) { abodes->worn=town_.worn; std::vector<abode::Town> one; auto& plots=town_.homes.plots; { auto all=std::move(plots); plots.clear(); one.push_back(town_.homes); for (const auto& p:all) if (std::hypot(p.x,p.y)<400) plots.push_back(p); one[0].plots=std::move(all); } city_=abode::lived(one[0]); abodes->set(body_,radius_,town_.land,town_.build,std::move(one),town_.year); }      // thirty thousand plots of a great town are held once, here only those round the middle: outlook()
        if (mat) mat->set(body_,radius_,up_,std::move(town_.sod)); town_.sod.map.clear();
    }
    void clear() { body_=-1; wide_=0; shown_.clear(); if (bustle) { bustle->haul=nullptr; bustle->reeks.clear(); bustle->held.clear(); bustle->guests.clear(); } crowd_.clear(); if (abodes) abodes->set(-1,1,{},{},{}); if (mat) mat->set(-1,1,{0,1,0},{}); ++changes; }
    int body() const { return body_; }
    const Township& town() const { return town_; }
    const Dwellers& life() const { return life_; }
    const Haul& haul() const { return haul_; }
    const walks::Crowd& crowd() const { return crowd_; }
    bool hive() const { return body_>=0 && town_.folk.hive; }
    /// Metres from the edge of the town, 1e300 on another body. Up from its own ground: a town may stand on a plateau.
    double away(int body, Vec eye) const { if (body!=body_) return 1e300; const double r=planet::length(eye), side=planet::length(eye*(1/std::max(r,1.))-up_)*(radius_+floor_)-town_.homes.radius; return std::hypot(std::max(0.,side),std::max(0.,r-radius_-floor_)); }
    Point place(Vec at) const { const Vec d=planet::normalize(at); const double u=std::max(planet::dot(d,up_),.1); return {planet::dot(d,x_)*radius_/u,planet::dot(d,y_)*radius_/u}; }
    /// In a pit that is worked, or on its heap: nothing has had the time to grow there.
    bool dug(Vec d) const {
        if (planet::dot(d,up_)<.5) return false; for (const auto& q:town_.digs) for (const int i:{q.pit,q.heap}) if (i>=0 && std::size_t(i)<town_.works.size()) { const auto& w=town_.works[std::size_t(i)]; if (w.old>=.5) continue; const auto p=place(d); const double x=p.x-(i==q.pit ? q.x : q.heapX), z=p.z-(i==q.pit ? q.z : q.heapZ), far=std::max(w.along,w.across)*1.4+4; if (std::fabs(x)>far || std::fabs(z)>far) continue; const double s=std::sin(w.heading), c=std::cos(w.heading), u=s*x+c*z, v=s*z-c*x; if (planet::Delve::inside(w,u,v)>-1.5 || std::fabs(planet::Delve::shape(w,u,v,0))>.15) return true; } return false;
    }
    /// Its houses are trees, or hang in them: they are seen from farther off, and from the side.
    bool tall() const { const auto m=abode::manner(town_.land,town_.build); return m==abode::Manner::Canopy || m==abode::Manner::Grown; }
    /// Degrees from the north: the way to look at its middle from `back` metres off so that nothing big stands close before the eye. The usual one where all are as good.
    double outlook(double back=66) const {
        const auto& t=town_.homes; double best=-1e9, at=335; for (int k=0;k<24;++k) { const double way=335+15*k, a=way*planet::kPi/180; double clear=30; for (double u:{1.,.85,.7,.55}) { const double x=-std::sin(a)*back*u, y=-std::cos(a)*back*u; const auto by=[&](double px, double py, double wide, double from, double to) { if (town_.year>=from && town_.year<to) clear=std::min(clear,(std::hypot(px-x,py-y)-wide/2)/u); }; for (const auto& p:t.plots) if (p.kind!=abode::Kind::Field && p.kind!=abode::Kind::Yard) by(p.x,p.y,std::max(p.width,p.depth),p.built,p.gone); for (const auto& w:t.works) by(w.x,w.y,8,w.from,w.to); }
            if (clear>best+.5) { best=clear; at=way; } }
        return std::fmod(at,360);
    }
    Vec over(double x, double z) const { return planet::normalize(up_*radius_+x_*x+y_*z); }

    /// One frame. look: the bodies as the herd knows them, -1 while they are not here; stride(kind): metres of one cycle of its walk. The list holds until the next call.
    template<class Stride> const std::vector<Beast>& step(double dt, const Now& now, const Ground& ground, const Dwellers::Look& look, const Stride& stride, const std::vector<Vec>& hunters={}) {
        shown_.clear(); noises_.clear(); if (body_>=0) if (const double h=ground.height(up_);std::isfinite(h)) floor_=h;
        if (body_<0 || away(body_,now.eye)>kFar) return shown_; if (hive()) { swarm(now,look,stride); return shown_; }
        // The hour by the star over the town, so the day of the people is the day one sees.
        const double high=std::asin(std::clamp(planet::dot(now.sun,up_),-1.,1.))*180/planet::kPi; sky_.hour=now.hour; sky_.day=std::int64_t(now.day); sky_.warm=now.warm; sky_.rain=now.rain; sky_.storm=now.storm; sky_.dark=std::clamp(.5-high/12,0.,1.); sky_.star=std::atan2(planet::dot(now.sun,x_),planet::dot(now.sun,y_));
        if (!laid_ && std::isfinite(ground.height(up_))) { laid_=true; const auto h=[g=ground.height,this](double x, double z) { const double v=g(over(x,z)); return std::isfinite(v) ? v : 0; }; haul_.set(town_.plan,town_.era,town_.ways,town_.folk,{h,[w=ground.water,this](double x, double z) { return w(over(x,z)); }},town_.year,&town_.cart);
            if (bustle) { bustle->set(body_,radius_,up_,x_,y_,town_.ways.craft,haul_.strong(),haul_.body(),haul_.cart()); bustle->haul=&haul_; bustle->glow={float(customs_.light[0]),float(customs_.light[1]),float(customs_.light[2])}; } }
        const auto dry=[&](double x, double z) { const Vec d=over(x,z); const double h=ground.height(d); return !std::isfinite(h) || h>ground.water(d)+.05; }; std::vector<Point> prey; for (const auto& h:hunters) if (away(body_,h)<120) prey.push_back(place(h));
        if (!housed_ && abodes && abodes->ready()>=1) { houses(); wings(ground); }
        if (life_.flies() && seconds_-level_>1.5) { level_=seconds_; life_.level([&](const aloft::Perch& p) { return abodes->foot(town_.homes.id,p.x,p.z)+p.hold.floor; }); }
        { const double h=ground.height(planet::normalize(now.eye)); life_.visitor(std::isfinite(h) ? planet::length(now.eye)-radius_-h : 1e9); }
        seconds_+=dt; for (double left=std::min(dt,.2);left>1e-6;left-=.05) { const double t=std::min(left,.05); if (laid_) { haul_.step(t,life_.awake(sky_.hour,sky_.day),life_.open()); std::vector<Point> carts; for (const auto& w:haul_.all()) if (w.out>.3 && !w.level && w.lift<1) carts.push_back({w.x,w.z}); life_.yield(std::move(carts)); } life_.step(place(now.eye),t,sky_,prey,dry); }
        if (seconds_-smoked_>1.5) { smoked_=seconds_; if (abodes) { abodes->awake=lamps(); abodes->riding=riding(); } if (bustle) { bustle->reeks=reeks(town_.plan,town_.era,town_.ways,town_.folk,customs_,sky_,town_.year); for (auto& r:bustle->reeks) if (const auto it=roofs_.find(r.id);r.lift>1.5 && it!=roofs_.end()) { r.x=it->second[0]; r.z=it->second[1]; r.lift=it->second[2]; } bustle->wind={now.wind*.9,now.wind*.4}; } }
        if (away(body_,now.eye)<kNear) shown_=life_.beasts(up_,x_,y_,radius_,look,stride,laid_ ? &haul_ : nullptr); if (bustle) bustle->held=away(body_,now.eye)<160 ? life_.held(place(now.eye)) : std::vector<Dwellers::Held>{}; passing(now,dt,look,stride); if (const double h=ground.height(planet::normalize(now.eye)); std::isfinite(h)) ground_=h; heard(now,dt); return shown_;
    }
    /// What is heard of it. Blows, spades, words and knocks begin at a moment; fire, wheels and many voices go on: loudness as one metre from one of them would be 1.
    enum Sort { Hammer, Tool, Spade, Word, Knock, Hum };
    struct Noise { Sort sort; Vec dir; double force, pitch, size; };
    struct Murmur { double fire=0, wheels=0, strong=0; };
    const std::vector<Noise>& noises() const { return noises_; }
    Murmur murmur(int body, Vec eye) const {
        Murmur m; if (away(body,eye)>400) return m; const auto at=place(eye); const double up=std::max(0.,planet::length(eye)-radius_-ground_), k=laid_ && haul_.strong() ? 1 : 0; const auto near=[&](double x, double z, double y) { const double d=std::hypot(x-at.x,z-at.z,up-y); return 1/(1+d*d*.25); };
        if (bustle) for (const auto& r:bustle->reeks) if (r.sort==Reek::Smoke && r.lift<1.5) m.fire+=r.much*near(r.x,r.z,.5); for (const auto& w:haul_.all()) if (w.out>.3 && w.pace>.1) { const double v=near(w.x,w.z,w.level ? up : w.lift)*std::min(w.pace/2,1.5); (k>0 ? m.strong : m.wheels)+=v; } return m;
    }
    /// What it does to grass, stones and the trees of the wild.
    /// Where nobody lets a tree stand: on what is paved, and between the houses, where the wood was felled long ago. A few old ones are left for their shade, away from walls; past the rim it thickens again.
    bool felled(int body, Vec d) const {
        if (body!=body_ || !abodes) return false; if (paved(body,d)!=Paving::Wild) return true; const auto p=place(d*radius_); const double r=std::hypot(p.x,p.z)/std::max(town_.homes.radius,1.); if (r>1.6) return false;
        const auto cell=[](double v) { return std::uint32_t(std::int64_t(std::floor(v*4))); }; if (Dwellers::dice(cell(p.x)*7919u+cell(p.z),31)>.03+.97*std::clamp((r-.9)/.7,0.,1.)) return true;
        for (const auto& q:town_.plan.plots) if (Dwellers::solid(q.kind) && std::hypot(q.x-p.x,q.z-p.z)<(q.width+q.depth)*.35+7) return true; return false;
    }
    Paving::What paved(int body, Vec d) const { if (body!=body_ || !abodes) return Paving::Wild; if (dug(d) || (mat && mat->covers(body,d)>.16)) return Paving::Hard; const int g=abodes->ground(body,d); return g==1 ? Paving::Hard : g==3 ? Paving::Hard : Paving::Wild; }

    /// A trunk its people counted on, a house round it or none (abode::Hung), 0 for none. told(): the trees of this place are those and no others.
    struct Stem { Vec dir; double girth=0, high=0, floor=0, grip=0; std::uint32_t id=0; };
    bool told(int body, Vec d) const { if (body!=body_ || !(wide_>0) || planet::dot(d,up_)<.5) return false; const auto p=place(d); return std::fabs(p.x)<wide_ && std::fabs(p.z)<wide_; }
    template<class F> void stems(int body, F&& each) const {
        if (body!=body_) return; const auto& t=town_.homes; for (std::size_t i=0;i<t.trunks.size();++i) { const auto& q=t.trunks[i]; if (q.gone<=town_.year) continue; Stem s{over(q.x,q.y),q.girth,q.high,0,0,std::uint32_t(i)};
            for (const auto& w:t.works) if (town_.year>=w.from && town_.year<w.to && std::hypot(w.x-q.x,w.y-q.y)<.3) if (const auto h=abode::hung(t,std::size_t(w.mass));h.floor>0) { s.floor=h.floor; s.grip=h.grip; break; }
            each(s); }
    }

private:
    /// Whoever is on the streets beside those told one by one (Walks.h), the nearest first, with what they bear, and the carriers among them.
    template<class Stride> void passing(const Now& now, double dt, const Dwellers::Look& look, const Stride& stride) {
        if (bustle) bustle->guests.clear(); if (!crowd_.any()) return; const double off=away(body_,now.eye); if (off>kNear) return; const auto at=place(now.eye); const double up=std::max(0.,planet::length(now.eye)-radius_-ground_); crowd_.step(at,std::min(dt,.2),sky_.hour,town_.dayHours); struct Near { double off; const walks::Crowd::One* one; }; std::vector<Near> all; for (const auto& q:crowd_.all()) all.push_back({std::hypot(q.x-at.x,q.z-at.z),&q});
        if (const std::size_t most=lean ? 80 : 240;all.size()>most) { std::nth_element(all.begin(),all.begin()+std::ptrdiff_t(most),all.end(),[](const Near& a, const Near& b) { return a.off<b.off; }); all.resize(most); }      // each has bones of its own: more of them cost a tenth of the picture
        for (const auto& n:all) { const auto& q=*n.one; if (q.cart) { Haul::Wain w; if (!bustle || !laid_ || !haul_.guest(w,q.id,q.x,q.z,q.turn,q.walked,q.pace,q.kg>0 ? 1 : 0)) continue; Point p; for (int k=0;haul_.walker(w,p,k);++k) { auto one=q; one.id=q.id*8u+std::uint32_t(k); one.x=p.x; one.z=p.z; one.kg=0; one.cart=false; Beast b; if (life_.passer(one,up_,x_,y_,radius_,look,stride,b)) shown_.push_back(b); } if (look.tame>=0) for (int k=0;haul_.beast(w,p,k);++k) { Beast b; b.id=Dwellers::kFirst+0x0c000000u+((q.id*8u+4u+std::uint32_t(k))&0x03ffffffu); auto one=q; one.x=p.x; one.z=p.z; if (!life_.passer(one,up_,x_,y_,radius_,look,stride,b)) continue; b.id=Dwellers::kFirst+0x0c000000u+((q.id*8u+4u+std::uint32_t(k))&0x03ffffffu); b.kind=look.tame; b.size=1; b.was=b.act=Deed::Walk; b.need={}; b.self={}; b.phase=q.walked/std::max(stride(b.kind),.05); shown_.push_back(b); } bustle->guests.push_back(w); continue; }
            Beast b; if (!life_.passer(q,up_,x_,y_,radius_,look,stride,b)) continue; shown_.push_back(b); if (!bustle || q.kg<=.02*town_.folk.loadKg || n.off>110 || up>160) continue;
            // What it is tells the form it is borne in: water in a jar, fuel in a sheaf, what grew and what was fetched on the back or in the arms.
            using H=Dwellers::Held; using W=aiverse::genesis::trips::What; const auto what=crowd_.paths().errands[std::size_t(q.errand)].what; const bool heavy=q.kg>.35*town_.folk.loadKg; const double tall=town_.folk.heightM*b.size, s=std::sin(q.turn), c=std::cos(q.turn), bob=.008*tall*std::sin(q.walked*7/tall); const auto put=[&](H::What w, double ahead, double side, double high, double size) { bustle->held.push_back({w,q.x+s*ahead*tall+c*side*tall,q.z+c*ahead*tall-s*side*tall,high*tall+bob,q.turn,size*tall/1.72,q.id}); };
            if (what==W::Water) put(H::Jar,.215,0,.555,.9); else if (what==W::Fuel) put(H::Poles,.04,.13,.80,1); else if (heavy || what==W::Field) put(H::Basket,-.07,0,.66,.8+.3*Dwellers::dice(q.id,63)); else put(H::Bundle,.215,0,.555,.8+.3*Dwellers::dice(q.id,63)); } }
    /// The people of a hive, from the clock (HiveFolk.h), on the floor of its city.
    template<class Stride> void swarm(const Now& now, const Dwellers::Look& look, const Stride& stride) {
        if (!abodes) return; const double high=std::asin(std::clamp(planet::dot(now.sun,up_),-1.,1.))*180/planet::kPi; abodes->awake=std::clamp(.5-high/12,0.,1.); if (away(body_,now.eye)>0) return; const auto at=place(now.eye); double floor=0; const bool walks=abodes->floor(body_,planet::normalize(now.eye),floor); const double above=walks ? planet::length(now.eye)-radius_-floor : 1e9;
        for (auto& q:hivefolk::about(at.x,at.z,now.seconds,town_.homes.whole,town_.homes.hall,town_.homes.seed)) { hivefolk::minds(q,at.x,at.z,above,town_.folk.heightM,town_.manner,now.seconds); Beast b; b.kind=q.caste==hivefolk::Carrier ? look.child : q.caste==hivefolk::Keeper ? look.elder : look.grown[q.caste==hivefolk::Speaker]; if (b.kind<0) b.kind=look.grown[0]; if (b.kind<0) continue; b.dir=over(q.x,q.y); double h=0; if (!abodes->floor(body_,b.dir,h)) continue;
            b.id=0xa0000000u+q.id; b.flies=true; b.high=h; b.led=true; { auto& own=swarm_[q.id]; if (!own.on) { if (swarm_.size()>4096) { swarm_.clear(); } const auto key=Dwellers::key(q.id); if (!(kin_.grows[32]>0) || kin_.seed!=town_.folk.seed) { kin_=selves::people(town_.folk,town_.homes.whole>0 ? 1e6 : town_.plan.population); swarm_.clear(); } swarm_[q.id]=selves::self(kin_,{key,0,town_.homes.seed,.4,1},kin_.grownYears+(.7*kin_.lifeYears-kin_.grownYears)*Dwellers::dice(q.id,1)); } b.self=swarm_[q.id]; b.size=float(q.size)*b.self.size; } b.phase=q.walked/std::max(stride(b.kind)*b.size,.05); static constexpr Deed as[]{Deed::Stand,Deed::Walk,Deed::Carry,Deed::Talk,Deed::Work,Deed::Build,Deed::Greet,Deed::Threat}; b.was=as[int(q.was)]; b.act=as[int(q.does)]; b.blend=q.blend; b.gaze=q.gaze; b.nod=q.nod; b.stalks=town_.manner.gaze==aiverse::genesis::manners::Gaze::Stalks; const float t=float(.92+.16*(q.id*2654435761u>>24)/255.); b.tint[0]=b.tint[1]=b.tint[2]=t;
            Vec e=planet::cross({0,1,0},b.dir); e=planet::length(e)>1e-9 ? planet::normalize(e) : Vec{1,0,0}; const Vec n=planet::cross(b.dir,e), w=x_*std::cos(q.turn)+y_*std::sin(q.turn); b.heading=std::atan2(planet::dot(w,e),planet::dot(w,n)); shown_.push_back(b); }
    }
    /// The houses stand: from now on everybody goes in where the door is, and smoke leaves where the roof is highest. A house of no plot is a shed.
    void houses() {
        housed_=true; const auto homes=abodes->homes(town_.homes.id); if (homes.empty()) return; bool moved=false; const bool city=city_;      // the doors of a city are known from its forms
        for (auto& p:town_.plan.plots) { const Abodes::Home* own=nullptr; double best=std::max(1.5,.35*std::min(p.width,p.depth)); for (const auto& h:homes) if (const double off=std::hypot(h.x-p.x,h.y-p.z);off<best) { best=off; own=&h; } if (!own) continue;
            roofs_[p.id]={own->smoke[0],own->smoke[1],own->smoke[2]}; if (city) continue; const double way=planet::kPi/2-own->out, turn=std::fabs(std::remainder(way-p.heading,2*planet::kPi)); const bool square=std::fabs(p.width-p.depth)<.25*std::max(p.width,p.depth); if (turn>.6 && !square) continue;
            p.door={own->door[0],own->door[1]}; if (square) p.heading=way; moved=true; }
        if (moved) { life_.dig(town_.pit()); life_.set(town_.plan,town_.era,town_.folk,customs_,town_.year); }
    }
    /// Who has wings and lives in houses that hang goes from door to door through the air. Asked once the houses stand: their floors are as high as the ground under them says.
    void wings(const Ground& ground) {
        if (!(town_.wings>0)) return; const auto& t=town_.homes; std::vector<aloft::Perch> perches; std::vector<aloft::Post> posts; for (const auto& q:t.trunks) if (q.gone>town_.year) posts.push_back({q.x,q.y,q.girth/2});
        for (std::size_t i=0;i<t.works.size();++i) { const auto& w=t.works[i]; if (town_.year<w.from || town_.year>=w.to || w.mass<0) continue; aloft::Perch p; p.hold=aloft::hold(t,std::size_t(w.mass)); if (!(p.hold.half>0)) continue; p.x=w.x; p.z=w.y; p.turn=w.turn; const double foot=abodes->foot(t.id,w.x,w.y), h=std::isfinite(foot) ? foot : ground.height(over(w.x,w.y)); if (!std::isfinite(h)) { housed_=false; return; } p.y=h+p.hold.floor; perches.push_back(p); }
        if (perches.empty()) return; aloft::Air air; air.set(std::move(perches),std::move(posts),[g=ground.height,this](double x, double z) { return g(over(x,z)); },town_.folk.heightM); level_=seconds_; life_.dig(town_.pit()); life_.wings(town_.wings,std::move(air)); life_.set(town_.plan,town_.era,town_.folk,customs_,town_.year);
    }
    /// A blow falls when the arm in the picture comes down: the clips of src/Hominid.h, their length and where in them it lands, on the clock Herd.h plays them by.
    void heard(const Now& now, double dt) {
        const double was=now.seconds-dt; if (!(dt>0) || dt>.5) return; const auto falls=[&](const Beast& b, double length, double at) { const double own=b.id*.37-at; return std::floor(now.seconds/length+own)>std::floor(was/length+own); };
        for (const auto& b:shown_) { if (b.blend<.8f || noises_.size()>=48) continue; const double own=Dwellers::dice(b.id,71); const auto put=[&](Sort s, double force) { noises_.push_back({s,b.dir,force*(.8+.4*own),own,b.size*town_.folk.heightM}); };
            if (b.act==Deed::Build && falls(b,1.5,.76)) put(Hammer,1); else if (b.act==Deed::Work && (falls(b,1.8,0) || falls(b,1.8,.5))) put(Tool,.5); else if (b.act==Deed::Dig && falls(b,2.4,.22)) put(Spade,.6); }
        life_.words(dt,[&](const Dwellers::One& q, double force, double pitch) { if (noises_.size()<48) noises_.push_back({customs_.speech==Speech::Knock ? Knock : customs_.speech==Speech::Thrum ? Hum : Word,over(q.x,q.z),force,pitch,town_.folk.heightM*q.size}); });
    }
    double riding() const { const auto& g=town_.goes; if (g.empty()) return 1; const double n=double(g.size()), h=std::fmod(sky_.hour/24*n+2*n-.5,n); const auto i=std::size_t(h); const double k=h-double(i); return std::min(1.,(g[i%g.size()]*(1-k)+g[(i+1)%g.size()]*k)/abode::kNow); }
    double lamps() const { return sky_.dark<=0 ? 0 : .85*life_.awake(sky_.hour,sky_.day); }
    int body_=-1; double radius_=1, seconds_=0, smoked_=-1e9, level_=0; bool laid_=false, housed_=false, city_=false; std::unordered_map<std::uint32_t,std::array<double,3>> roofs_; std::unordered_map<std::uint32_t,selves::Self> swarm_; selves::People kin_; Vec up_{0,1,0}, x_{1,0,0}, y_{0,0,1}; Township town_; Customs customs_; walks::Crowd crowd_; Dwellers life_; Haul haul_; Dwellers::Sky sky_; std::vector<Beast> shown_; std::vector<Noise> noises_; double ground_=0, floor_=0, wide_=0;      // the ground under the eye and under the middle of the town
};

} // namespace genesis::world
