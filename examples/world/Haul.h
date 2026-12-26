#pragma once
// How loads go about a settlement (docs/town-life.md): nation::Ways::carry says by what means a people carries, here each of its carriers gets a way, a load and a stop.
//   Hoops      one wheel round the load; somebody walks beside it until a force drives it
//   Striders   a tame beast under two baskets, later a thing on six legs
//   Threadway  pods that hang from a thread between masts
//   Gliders    a wing over the roofs, down only to load
//   Burrows    a pod that comes up out of the ground at a mouth and goes down again
//   Skids      a sled on runners, first drawn by a beast
//   Floats     a hull on the water, wherever a town has a dock
//   Wheels     a bed on wheels, or on none where a field bears it, in the size the model gives it
// With a cart::Cart (src/CartOf.h) kind, load, size, pace, who goes with it and how many there are come out of the people's own story; without one they are told by the kind.
// No renderer: Bustle.h draws what all() hands out, haul_check.cpp lets them run without a window. They do not stop at the reach of the camera, there are only some dozens:
// so a town seen from a hill has its traffic too.
//
//   Haul h; h.set(town, era, ways, folk, ground, year);  h.step(dt, busy, people);      busy: 0..1 of them on the way, the share of people awake
#include "Streets.h"
#include "../../src/Cart.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <vector>

namespace genesis::world {
namespace nation=aiverse::genesis::nation; namespace kindred=aiverse::genesis::kindred; namespace cart=aiverse::genesis::cart;

class Haul {
public:
    using Point=nation::Point; using Carry=nation::Carry;
    /// The land of the town. height: metres over any level that stays the same; water: metres of the surface over the same level, below -1e6 without any.
    struct Ground { std::function<double(double x, double z)> height, water; std::function<bool(double,double)> taken={}; };      // taken: a house stands there
    struct Knot { double x=0, z=0, y=0, at=0; };                         // y: of the way over the ground, or of a thread over the level; at: metres from its beginning
    struct Wain {
        std::uint32_t id=0; Carry kind=Carry::Hoops; double size=1, pace=1.4, top=1.4;      // pace: m/s now
        double x=0, z=0, lift=0, turn=0, pitch=0, roll=0, walked=0, load=1, out=1;          // lift: metres over the ground (over the level: see `level`); out: 1 in the open, 0 all under the ground
        bool level=false, led=false, driven=false, moving=false; int hue=0;                  // level: lift counts from the level of the heights, not from the ground; led: by somebody on foot; driven: by a force of its own
        int from=-1, to=-1; std::vector<Knot> way; double s=0, wait=0, ox=0, oz=0; std::uint32_t trip=0;
    };
    struct Mast { double x=0, z=0, turn=0, foot=0, high=5, arm=1; };     // foot: height of the ground; arm: metres from the mast to the middle of the road
    struct Span { double ax, az, ay, bx, bz, by; };                      // a piece of thread, heights over the level
    struct Mouth { double x=0, z=0, turn=0; };                           // of the burrows: the way out looks along turn

    void set(const nation::Town& t, nation::Era era, const nation::Ways& ways, const kindred::Traits& folk, Ground ground, double year=0, const cart::Cart* by=nullptr) {
        const bool other=t.id!=town_.id || t.body!=town_.body; if (!other && t.version==town_.version && era==era_ && t.population==town_.population && (!all_.empty() || cart_.known) && (by && by->known ? by->id : 0)==cart_.id) { ground_=std::move(ground); return; }
        town_=t; era_=era; ways_=ways; cart_=by && by->known ? *by : cart::Cart{}; if (cart_.known) ways_.carry=cart_.carry; ground_=std::move(ground); year_=year; body_=std::clamp(folk.heightM/1.72,.6,1.7); walk_=std::clamp(folk.walkMps,.6,2.4); streets_.set(town_); all_.clear(); masts_.clear(); spans_.clear(); mouths_.clear(); stops_.clear(); piers_.clear(); lines_.clear(); hearth_={};
        for (const auto& p:town_.plots) if (p.kind==nation::Kind::Hearth) { hearth_={p.x,p.z}; break; }
        using K=nation::Kind; std::map<int,bool> seen; for (std::size_t i=0;i<town_.plots.size();++i) { const auto& p=town_.plots[i]; if (p.progress<1 || p.gone<=year || !streets_.joined(p.node)) continue; if (p.kind==K::Dock) piers_.push_back(int(i)); const bool goods=p.kind==K::Store || p.kind==K::Market || p.kind==K::Workshop || p.kind==K::Smithy || p.kind==K::Field || p.kind==K::Mill || p.kind==K::Factory || p.kind==K::Pen || p.kind==K::Dock || p.kind==K::Power; if (goods && !seen[p.node]) { seen[p.node]=true; stops_.push_back(int(i)); } }
        // It goes as far as the streets have room for it, and stops there.
        if (cart_.known && (cart_.on==cart::On::Ground || cart_.on==cart::On::Rail)) { std::vector<int> wide; for (const int k:stops_) { std::vector<int> each; streets_.way(town_,0,town_.plots[std::size_t(k)].node,&each); if (std::all_of(each.begin(),each.end(),[&](int r) { return town_.roads[std::size_t(r)].width>=cart_.wideM+.2; })) wide.push_back(k); } if (wide.size()>1) stops_=wide; }
        if (era==nation::Era::Wander || stops_.size()<2) return; const int people=town_.population; const bool strong=era>=nation::Era::Driven; int n=era==nation::Era::Rooted ? std::clamp(people/90,1,7) : era==nation::Era::Shaped ? std::clamp(people/60,3,26) : std::clamp(people/45,6,64); const Carry c=ways_.carry; const bool none=cart_.known && cart_.on==cart::On::Backs; if (cart_.known) n=none ? 0 : std::clamp(int(std::ceil(cart_.many)),1,64); if (c==Carry::Threadway && !none) thread(); if (c==Carry::Burrows && !none) dig(); if (cart_.known && cart_.on==cart::On::Rail) rails();
        if (c==Carry::Floats || (c==Carry::Burrows && mouths_.size()<2) || (c==Carry::Threadway && spans_.empty())) n=0;
        if (c==Carry::Burrows) n=std::min(n,int(mouths_.size()*.55));
        for (int i=0;i<n;++i) { Wain w; w.id=t.id*4096u+std::uint32_t(i); w.kind=c; w.driven=strong; w.led=!strong && (c==Carry::Hoops || c==Carry::Striders || c==Carry::Skids || c==Carry::Wheels); if (cart_.known) { w.driven=cart_.driven; w.led=cart_.crew>0; } common(w); if (cart_.known) w.size=sized(); w.top=c==Carry::Gliders ? 8+3*dice(w.id,2) : c==Carry::Burrows ? 6 : c==Carry::Threadway ? (strong ? 5.5 : 1.5) : strong ? 2.6*walk_*(.9+.3*dice(w.id,2)) : walk_*(.72+.12*dice(w.id,2)); if (cart_.known) w.top=cart_.mps*(.92+.16*dice(w.id,2)); if (c==Carry::Gliders) w.top=std::max(w.top,8.); w.from=int(dice(w.id,3)*stops_.size())%int(stops_.size()); all_.push_back(std::move(w)); }
        if (ground_.water && !piers_.empty()) { const int m=c==Carry::Floats ? std::clamp(people/80,3,24) : std::clamp(people/300,1,4); for (int i=0;i<m;++i) { Wain w; w.id=t.id*4096u+2048u+std::uint32_t(i); w.kind=Carry::Floats; w.driven=strong; common(w); w.top=(strong ? 4.5 : 1.7)*(.85+.3*dice(w.id,2)); w.from=piers_[std::size_t(i)%piers_.size()]; all_.push_back(std::move(w)); } }
        for (auto& w:all_) { leave(w); w.ox=w.oz=0; const auto room=[&] { for (const auto& o:all_) { if (&o==&w) break; if (o.kind==w.kind && std::hypot(o.x-w.x,o.z-w.z)<2.2*nose(w)) return false; } return true; }; for (std::uint32_t k=0;k<12;++k) { w.s=w.way.empty() ? 0 : w.way.back().at*dice(w.id,5+97*k); w.wait=0; set_(w,0); if (w.way.empty() || room()) break; } }      // somebody comes while they are on their ways
    }
    /// busy: share of them that go out again after a stop; people: those near the camera, metres of the town: who is in the way is waited for.
    void step(double dt, double busy=1, const std::vector<Point>& people={}) {
        dt=std::clamp(dt,0.,.25); for (std::size_t i=0;i<all_.size();++i) { auto& w=all_[i];
            if (w.way.empty()) { if ((w.wait-=dt)<=0) { if (dice(w.id,900+std::uint32_t(clock_/20))<.25+.9*busy) leave(w); if (w.way.empty()) w.wait=4+6*dice(w.id,w.trip); } w.moving=false; w.pace=0; if (w.kind==Carry::Burrows) w.out=std::max(0.,w.out-dt*.4); continue; }
            if (w.wait>0) { w.wait-=dt; w.pace=0; w.moving=false; if (w.kind==Carry::Burrows) w.out=std::min(1.,w.out+dt*.35); if (w.wait<=0) { w.load=dice(w.id,w.trip*7+60)<.75 ? .5+.5*dice(w.id,w.trip*7+61) : 0; leave(w); } continue; }
            const double left=w.way.back().at-w.s, soft=w.kind==Carry::Gliders ? 45 : std::max(1.5,w.top*1.4); double want=w.top*std::clamp(left/soft,.12,1.)*std::clamp((w.s+.3)/soft+.15,.15,1.); want*=1/(1+2.2*bend(w)); if (w.kind==Carry::Gliders) want=std::max(want,4.5); else if (w.kind!=Carry::Burrows) want*=clear(w,i,people);
            w.pace+=std::clamp(want-w.pace,-3.*dt,1.2*dt); w.pace=std::max(w.pace,0.); w.moving=w.pace>.05; const double go=std::min(left,w.pace*dt); w.s+=go; w.walked+=go; set_(w,dt);
            if (left-go<.05) { w.from=w.to; w.s=w.way.back().at; w.pace=0; w.wait=(w.kind==Carry::Gliders ? 14 : 9)+16*dice(w.id,w.trip*5+1); if (cart_.known && w.kind!=Carry::Floats && cart_.many<n_()) w.wait=std::min(900.,w.wait+w.s/std::max(w.top,.1)*(n_()/std::max(cart_.many,.02)-1)); } }
        clock_+=dt;
    }
    /// The ground of a viewer comes coarse and gets finer, or is not there at first: what stands on it is set anew when it has moved. True when it was.
    bool level() {
        const auto moved=[&](double was, double x, double z) { return std::fabs(high(x,z)-was)>.12; }; bool off=false; const bool rail=cart_.known && cart_.on==cart::On::Rail; for (const auto& m:masts_) if ((off=moved(m.foot,m.x,m.z))) break; if (!off && rail) for (std::size_t i=0;i<spans_.size();i+=8) if ((off=moved(spans_[i].ay-.03,spans_[i].ax,spans_[i].az))) break;
        if (!off) return false; masts_.clear(); spans_.clear(); lines_.clear(); if (rail) rails(); else { thread(); for (auto& w:all_) if (w.kind==Carry::Threadway && !w.way.empty()) { hung(w); set_(w,0); } } return true;
    }
    /// For a picture: one of them stands at a place on a straight piece of its way, and nothing else is there. Nothing where its form was not found.
    bool alone(double x, double z, double turn) {
        if (!cart_.cabin.known && !cart_.craft.known) return false; const bool hangs=cart_.on==cart::On::Thread; masts_.clear(); spans_.clear(); lines_.clear(); mouths_.clear(); all_.clear(); Wain w; w.kind=hangs ? Carry::Threadway : Carry::Wheels; w.level=true; w.out=1; w.size=1; w.x=x; w.z=z; w.turn=turn; const double s=std::sin(turn), c=std::cos(turn), fore=std::max(cart_.longM*.4,.4), side=cart_.wideM/2+cart_.under.wideM/2+.03; const bool rails=cart_.on==cart::On::Rail && cart_.under.known; w.lift=high(x,z)+(hangs ? hang() : rails ? .09 : 0); double rise=0, lean=0; if (!hangs) { rise=(high(x+s*fore,z+c*fore)-high(x-s*fore,z-c*fore))/(2*fore); lean=(high(x-c*side,z+s*side)-high(x+c*side,z-s*side))/(2*side); w.lift+=(high(x+s*fore,z+c*fore)+high(x-s*fore,z-c*fore))/2-high(x,z); w.pitch=std::atan(rise); w.roll=std::atan(lean); } all_.push_back(w); const double y=w.lift;
        if (rails) for (const int e:{-1,1}) { const double low=y-.045-e*lean*side; spans_.push_back({x+c*e*side-s*9,z-s*e*side-c*9,low-9*rise,x+c*e*side+s*9,z-s*e*side+c*9,low+9*rise}); }
        if (!hangs) return true; const double far=cart_.cabin.gapM/2; for (const int side:{-1,1}) { spans_.push_back({x,z,y,x+s*far*side,z+c*far*side,y+cart_.cabin.sagM}); Mast m; m.turn=turn; m.arm=1.2*body_+cart_.wideM/2; m.x=x+s*far*side+c*(m.arm+lane()); m.z=z+c*far*side-s*(m.arm+lane()); m.foot=high(m.x,m.z); m.high=y+cart_.cabin.sagM-m.foot; masts_.push_back(m); } return true;
    }
    const std::vector<Wain>& all() const { return all_; }
    const std::vector<Mast>& masts() const { return masts_; }
    const std::vector<Span>& spans() const { return spans_; }
    const std::vector<Mouth>& mouths() const { return mouths_; }
    const nation::Town& town() const { return town_; }
    double body() const { return body_; }
    bool strong() const { return cart_.known ? cart_.driven : era_>=nation::Era::Driven; }
    const cart::Cart& cart() const { return cart_; }
    /// Metres from the middle of the road to the middle of what goes on its one side.
    double lane() const { if (cart_.known) return std::max(ways_.carry==Carry::Threadway ? .85*body_ : .45*body_,cart_.wideM/2+.2); return (ways_.carry==Carry::Skids ? 1.0 : .85)*body_; }
    /// How large a mouth of the burrows is against one a body fits through.
    double wide() const { return cart_.known && ways_.carry==Carry::Burrows ? std::max(body_,sized()*.72) : body_; }
    static constexpr int kCrew=4, kPair=2;      // so many are shown with one of them at the most
    /// Where somebody walks who leads, pulls or pushes it, the first, the second...: metres of the town, false if there is nobody more.
    bool walker(const Wain& w, Point& at, int which=0) const {
        if (!w.led || which>=(cart_.known && !cart_.beasts ? std::min(cart_.crew,kCrew) : 1)) return false; double a=(w.kind==Carry::Hoops ? -.55 : w.kind==Carry::Skids ? 3.1 : 1.9)*body_, b=(w.kind==Carry::Hoops ? .95 : .55)*body_;
        if (cart_.known && w.kind!=Carry::Striders) { if (cart_.beasts) { a=cart_.longM/2+1.2*body_; b=(cart_.beasts>1 ? 1.15 : .75)*body_; } else { a=cart_.longM/2+(.75+.8*(which/2))*body_; b=cart_.crew>1 ? (which%2 ? -.32 : .32)*body_ : 0; } } const double s=std::sin(w.turn), c=std::cos(w.turn); at={w.x+s*a+c*b,w.z+c*a-s*b}; return true;
    }
    /// Where the beast goes that bears or draws it, and the one beside it.
    bool beast(const Wain& w, Point& at, int which=0) const {
        if (!w.led || w.kind==Carry::Hoops || which>=(cart_.known ? std::min(cart_.beasts,kPair) : 1)) return false; double a=w.kind==Carry::Skids ? 2.9*body_ : w.kind==Carry::Wheels ? 2.6*body_ : 0, b=0; if (cart_.known && w.kind!=Carry::Striders) { a=cart_.longM/2+1.45*body_; b=cart_.beasts>1 ? (which ? -.42 : .42)*body_ : 0; }
        const double s=std::sin(w.turn), c=std::cos(w.turn); at={w.x+s*a+c*b,w.z+c*a-s*b}; return true;
    }
    static double dice(std::uint32_t a, std::uint32_t b) { std::uint32_t h=a*2654435761u^(b+1)*0x9e3779b1u; h^=h>>15; h*=0x85ebca6bu; h^=h>>13; h*=0xc2b2ae35u; h^=h>>16; return double(h)/4294967296.; }

private:
    static constexpr double kPi=3.14159265358979323846;
    static double turned(double a) { return std::remainder(a,2*kPi); }
    void common(Wain& w) const { w.size=body_*(.92+.2*dice(w.id,1)); w.hue=int(dice(w.id,4)*4); w.load=dice(w.id,6)<.8 ? .5+.5*dice(w.id,7) : 0; w.walked=20*dice(w.id,8); }
    double high(double x, double z) const { return ground_.height ? ground_.height(x,z) : 0; }
    double n_() const { return double(std::max<std::ptrdiff_t>(1,std::count_if(all_.begin(),all_.end(),[](const Wain& w) { return w.kind!=Carry::Floats; }))); }
    /// Times the form of WainForm.h, by what it holds as it was made: a beast bears its baskets, a sled a metre wide, the drop under a wing 260, a capsule 1000. A bed on wheels and a cabin on a thread are made in their own size.
    double sized() const { switch (cart_.carry) { case Carry::Skids: return cart_.wideM; case Carry::Gliders: return std::cbrt(cart_.loadKg/260); case Carry::Burrows: return std::cbrt(cart_.loadKg/1000); case Carry::Threadway: case Carry::Wheels: return 1; default: return body_; } }
    /// Metres it takes of the road ahead of its middle, and half of its width.
    double nose(const Wain& w) const { return cart_.known && w.kind!=Carry::Floats ? cart_.longM/2+(w.led && w.kind!=Carry::Striders ? 2.2*body_ : .4) : 1.6*w.size; }
    double half(const Wain& w) const { return cart_.known && w.kind!=Carry::Floats ? cart_.wideM/2+.1 : .6*w.size; }
    double hang() const { return std::max(cart_.cabin.known ? 0. : (strong() ? 6.4 : 5.2)*body_,cart_.known ? .8+cart_.highM+2.2*body_+cart_.cabin.sagM : 0.); }        // of the thread over the road

    static void measure(std::vector<Knot>& w) { double s=0; for (std::size_t i=0;i<w.size();++i) { if (i) s+=std::hypot(w[i].x-w[i-1].x,w[i].z-w[i-1].z); w[i].at=s; } }
    /// The same line with a knot every `gap` metres.
    static std::vector<Knot> even(const std::vector<Knot>& w, double gap) { std::vector<Knot> o; if (w.size()<2) return w; const double L=w.back().at; const int n=std::max(1,int(L/gap)); std::size_t k=1; for (int i=0;i<=n;++i) { const double s=L*i/n; while (k+1<w.size() && w[k].at<s) ++k; const auto &a=w[k-1], &b=w[k]; const double u=std::clamp((s-a.at)/std::max(b.at-a.at,1e-9),0.,1.); o.push_back({a.x+(b.x-a.x)*u,a.z+(b.z-a.z)*u,a.y+(b.y-a.y)*u,s}); } return o; }
    static void round(std::vector<Knot>& w, int times) { for (int t=0;t<times;++t) { auto o=w; for (std::size_t i=1;i+1<w.size();++i) { o[i].x=(w[i-1].x+2*w[i].x+w[i+1].x)/4; o[i].z=(w[i-1].z+2*w[i].z+w[i+1].z)/4; } w.swap(o); } measure(w); }
    static void aside(std::vector<Knot>& w, double much) { const auto was=w; for (std::size_t i=0;i<w.size();++i) { const auto &a=was[i ? i-1 : 0], &b=was[i+1<w.size() ? i+1 : i]; const double dx=b.x-a.x, dz=b.z-a.z, l=std::max(std::hypot(dx,dz),1e-9); w[i].x+=dz/l*much; w[i].z-=dx/l*much; } measure(w); }

    /// A new way begins on the other side of the road: they come over to it in the first metres.
    void leave(Wain& w) { lay(w); if (w.way.size()<2 || w.kind==Carry::Burrows) return; w.ox=w.out>0 ? w.x-w.way[0].x : 0; w.oz=w.out>0 ? w.z-w.way[0].z : 0; }
    void lay(Wain& w) {
        ++w.trip; w.way.clear(); w.s=0; if (w.kind==Carry::Floats) { sail(w); return; }
        if (w.kind==Carry::Burrows) { const int n=int(mouths_.size()); w.to=int(dice(w.id,w.trip*3+10)*n)%n; for (int k=0;k<n;++k) { const bool taken=std::any_of(all_.begin(),all_.end(),[&](const Wain& o) { return &o!=&w && o.to==w.to; }); const auto &p=mouths_[std::size_t(w.from%n)], &q=mouths_[std::size_t(w.to)]; if (!taken && std::hypot(p.x-q.x,p.z-q.z)>12) break;      // it has to be down before it can be elsewhere
            w.to=(w.to+1)%n; if (k==n-1) { w.to=w.from; w.wait=8; return; } } const auto a=mouths_[std::size_t(w.from%n)], b=mouths_[std::size_t(w.to)]; w.way={{a.x,a.z,0,0},{b.x,b.z,0,0}}; measure(w.way); return; }
        const int n=int(stops_.size()); for (int k=0;k<6 && w.way.empty();++k) { w.to=int(dice(w.id,w.trip*11+20+std::uint32_t(k))*n)%n; if (w.to==w.from) continue; const auto &a=town_.plots[std::size_t(stops_[std::size_t(w.from%n)])], &b=town_.plots[std::size_t(stops_[std::size_t(w.to)])];
            if (w.kind==Carry::Gliders) { fly(w,a,b); continue; }
            for (const auto& p:streets_.way(town_,a.node,b.node)) w.way.push_back({p.x,p.z,0,0}); measure(w.way); if (w.way.size()<2 || w.way.back().at<14*body_) { w.way.clear(); continue; }
            if (w.kind==Carry::Threadway) { w.way=even(w.way,1.2); aside(w.way,lane()); round(w.way,2); hung(w); }
            else { w.way=even(w.way,1.3); aside(w.way,lane()); around(w.way); w.way=even(w.way,1.2); round(w.way,cart_.known && cart_.on==cart::On::Rail ? 2 : 6); } }
    }
    /// Round the square of the hearth and those who meet there, the shorter way.
    void around(std::vector<Knot>& w) const {
        const double r=11.2*body_; std::size_t a=w.size(), b=0; for (std::size_t i=0;i<w.size();++i) if (std::hypot(w[i].x-hearth_.x,w[i].z-hearth_.z)<r) { a=std::min(a,i); b=i; } if (a>=w.size()) return;
        const auto angle=[&](const Knot& p) { return std::atan2(p.x-hearth_.x,p.z-hearth_.z); }; const double p=angle(w[a]), q=angle(w[b]); double d=turned(q-p); if (a==0 && b+1==w.size()) return; const int n=std::max(2,int(std::fabs(d)*r/1.2)); std::vector<Knot> o(w.begin(),w.begin()+std::ptrdiff_t(a)); if (a==0) { const double e=std::hypot(w[0].x-hearth_.x,w[0].z-hearth_.z); if (e<r*.6) return; }
        for (int i=0;i<=n;++i) { const double t=p+d*i/n; o.push_back({hearth_.x+r*std::sin(t),hearth_.z+r*std::cos(t),0,0}); } o.insert(o.end(),w.begin()+std::ptrdiff_t(b)+1,w.end()); w.swap(o); measure(w);
    }
    /// Up from one stop and down to the other, in a curve; one in three goes to where the next town lies.
    void fly(Wain& w, const nation::Plot& a, const nation::Plot& b) {
        const bool off=dice(w.id,w.trip*13+2)<.33; const double t=2*kPi*dice(town_.id,77+std::uint32_t(dice(w.id,w.trip)*3)), far=town_.radius+420; const Point from=pad(a), to=off ? Point{far*std::sin(t),far*std::cos(t)} : pad(b); const double dx=to.x-from.x, dz=to.z-from.z, l=std::hypot(dx,dz); if (l<50) return; const double side=(dice(w.id,w.trip*13+3)<.5 ? -1 : 1)*(.16+.22*dice(w.id,w.trip*13+4))*l; const Point mid{(from.x+to.x)/2+dz/l*side,(from.z+to.z)/2-dx/l*side}; const double h=(15+13*dice(w.id,w.trip*13+5))*body_;
        const auto at=[&](double u) { const double a=(1-u)*(1-u), b=2*u*(1-u), c=u*u; return Point{from.x*a+mid.x*b+to.x*c,from.z*a+mid.z*b+to.z*c}; }; const auto back=[&](std::vector<Knot>& o, double from_, double to_) { constexpr int n=40; for (int i=o.empty() ? 0 : 1;i<=n;++i) { const auto p=at(from_+(to_-from_)*i/n); o.push_back({p.x,p.z,0,0}); } };
        back(w.way,0,1); if (off) w.to=w.from; measure(w.way); w.way=even(w.way,3); if (off) { auto home=w.way; std::reverse(home.begin(),home.end()); aside(home,-26); w.way.insert(w.way.end(),home.begin(),home.end()); measure(w.way); w.way=even(w.way,3); round(w.way,14); w.way.front()={from.x,from.z,0,0}; w.way.back()={from.x,from.z,0,0}; measure(w.way); }
        const double L=w.way.back().at; const auto ease=[](double x) { x=std::clamp(x,0.,1.); return x*x*(3-2*x); }; for (auto& p:w.way) p.y=h*ease(p.at/75)*ease((L-p.at)/95);
    }
    Point pad(const nation::Plot& p) const { const double s=std::sin(p.heading), c=std::cos(p.heading), d=p.depth/2+3.2*body_; return {p.x+s*d,p.z+c*d}; }
    /// From a dock out over the water in a loop and back. Without water in front of it nothing goes out.
    void sail(Wain& w) {
        const auto& p=town_.plots[std::size_t(w.from)]; const auto wet=[&](double x, double z) { const double s=ground_.water(x,z); return s>-1e6 && s-high(x,z)>.45*body_; }; w.to=w.from; Point start; bool found=false; double way=0;
        for (int k=0;k<16 && !found;++k) { const double a=p.heading+(k%2 ? -1 : 1)*((k+1)/2)*kPi/8; for (double d=p.depth/2+1;d<p.depth/2+46 && !found;d+=3) if (wet(p.x+d*std::sin(a),p.z+d*std::cos(a)) && wet(p.x+(d+16)*std::sin(a),p.z+(d+16)*std::cos(a))) { start={p.x+d*std::sin(a),p.z+d*std::cos(a)}; way=a; found=true; } } if (!found) { w.wait=60; return; }
        std::vector<Knot> o{{start.x,start.z,0,0}}; double a=way, x=start.x, z=start.z; const double bent=(dice(w.id,w.trip*3)<.5 ? -1 : 1)*(.05+.07*dice(w.id,w.trip*3+1)), reach=150+260*dice(w.id,w.trip*3+2); double gone=0; for (int i=0;i<80 && gone<reach*2;++i) { bool ok=false; for (int k=0;k<9 && !ok;++k) { const double b=a+bent+(k%2 ? -1 : 1)*((k+1)/2)*.35, nx=x+6*std::sin(b), nz=z+6*std::cos(b); if (wet(nx,nz) && wet(x+14*std::sin(b),z+14*std::cos(b))) { a=b; x=nx; z=nz; ok=true; } } if (!ok) break; o.push_back({x,z,0,0}); gone+=6; if (gone>40 && std::hypot(x-start.x,z-start.z)<14) break; }
        if (o.size()<5) { w.wait=60; return; } if (std::hypot(x-start.x,z-start.z)>16) { auto home=o; std::reverse(home.begin(),home.end()); measure(home); aside(home,-4*body_); o.insert(o.end(),home.begin(),home.end()); } o.push_back(o.front()); measure(o); w.way=even(o,3); round(w.way,5); for (const auto& k:w.way) if (!wet(k.x,k.z)) { w.way.clear(); w.wait=20; return; }
    }

    /// Masts beside every road that is more than a path, and the two threads over it.
    void thread() {
        const double gap=cart_.cabin.ropeM>0 ? cart_.cabin.gapM : 17*body_; const auto over=[&](double x, double z) { return high(x,z)+hang(); }; std::vector<char> used(town_.roads.size(),0);
        for (const int s:stops_) { std::vector<int> each; streets_.way(town_,0,town_.plots[std::size_t(s)].node,&each); for (const int r:each) used[std::size_t(r)]=1; }
        for (std::size_t r=0;r<town_.roads.size();++r) { if (!used[r]) continue; const auto& road=town_.roads[r]; std::vector<Knot> w; for (const auto& p:road.way) w.push_back({p.x,p.z,0,0}); measure(w); if (w.size()<2 || w.back().at<1) continue; w=even(w,gap); for (auto& p:w) p.y=over(p.x,p.z);
            for (std::size_t i=0;i<w.size();++i) { const auto &a=w[i ? i-1 : 0], &b=w[i+1<w.size() ? i+1 : i]; if (std::hypot(w[i].x-hearth_.x,w[i].z-hearth_.z)<10*body_ || (i==0 && road.from!=0) ) continue; double t=std::atan2(b.x-a.x,b.z-a.z); const double off=road.width/2+.7*body_; Mast m; const auto stand=[&](double way) { m.turn=way; m.x=w[i].x+std::cos(way)*off; m.z=w[i].z-std::sin(way)*off; return !ground_.taken || !ground_.taken(m.x,m.z); }; if (!stand(t) && !stand(t+kPi)) continue; m.arm=off; m.foot=high(m.x,m.z); m.high=w[i].y-m.foot; masts_.push_back(m); }
            for (std::size_t i=0;i+1<w.size();++i) lines_.push_back({w[i].x,w[i].z,w[i].y,w[i+1].x,w[i+1].z,w[i+1].y}); }
        constexpr int parts=5; for (const auto& l:lines_) for (const int side:{-1,1}) { const double dx=l.bx-l.ax, dz=l.bz-l.az, d=std::max(std::hypot(dx,dz),1e-9), ox=dz/d*lane()*side, oz=-dx/d*lane()*side; for (int i=0;i<parts;++i) { const auto at=[&](int k, double& x, double& z, double& y) { const double u=double(k)/parts; x=l.ax+dx*u+ox; z=l.az+dz*u+oz; y=l.ay+(l.by-l.ay)*u-sag(d)*4*u*(1-u); }; Span s; at(i,s.ax,s.az,s.ay); at(i+1,s.bx,s.bz,s.by); spans_.push_back(s); } }
    }
    /// Two smooth tracks in every street they go by, one each way, as thick as they stand out; not where all meet round the hearth.
    void rails() {
        std::vector<char> used(town_.roads.size(),0); for (const int s:stops_) { std::vector<int> each; streets_.way(town_,0,town_.plots[std::size_t(s)].node,&each); for (const int r:each) used[std::size_t(r)]=1; }
        for (std::size_t r=0;r<town_.roads.size();++r) { if (!used[r]) continue; std::vector<Knot> mid; for (const auto& p:town_.roads[r].way) mid.push_back({p.x,p.z,0,0}); measure(mid); if (mid.size()<2 || mid.back().at<1) continue; mid=even(mid,4); for (const int side:{-1,1}) for (const int hand:{-1,1}) { auto w=mid; aside(w,side*lane()+hand*cart_.wideM*.42); for (std::size_t i=0;i+1<w.size();++i) { const auto &a=w[i], &b=w[i+1]; if (std::hypot(a.x-hearth_.x,a.z-hearth_.z)<11*body_ || std::hypot(b.x-hearth_.x,b.z-hearth_.z)<11*body_) continue; spans_.push_back({a.x,a.z,high(a.x,a.z)+.03,b.x,b.z,high(b.x,b.z)+.03}); } } }
    }
    void hung(Wain& w) const { for (auto& p:w.way) p.y=line(p.x,p.z); for (int t=0;t<3;++t) { const auto o=w.way; for (std::size_t i=1;i+1<w.way.size();++i) w.way[i].y=(o[i-1].y+2*o[i].y+o[i+1].y)/4; } }
    double sag(double d) const { return cart_.cabin.ropeM>0 ? d*d/(25*cart_.cabin.gapM) : .0022*d*d; }
    /// Height of the thread nearest to a place.
    double line(double x, double z) const { double best=1e18, y=0; for (const auto& l:lines_) { const double dx=l.bx-l.ax, dz=l.bz-l.az, d2=std::max(dx*dx+dz*dz,1e-9), u=std::clamp(((x-l.ax)*dx+(z-l.az)*dz)/d2,0.,1.), e=std::hypot(x-l.ax-dx*u,z-l.az-dz*u); if (e<best) { best=e; y=l.ay+(l.by-l.ay)*u-sag(std::sqrt(d2))*4*u*(1-u); } } return y; }
    void dig() {
        for (const int s:stops_) { if (mouths_.size()>=40) break; const auto& p=town_.plots[std::size_t(s)]; const auto n=town_.nodes[std::size_t(p.node)]; for (int k=0;k<24;++k) { const double r=(4.2+1.6*(k/8))*wide(), a=p.heading+2*kPi*(k%8)/8; const Point at{n.x+r*std::sin(a),n.z+r*std::cos(a)}; if (!open(at,2.9*wide())) continue; mouths_.push_back({at.x,at.z,std::atan2(n.x-at.x,n.z-at.z)}); break; } }
    }
    /// No house, no road and no other mouth within `r` metres.
    bool open(Point a, double r) const {
        if (std::hypot(a.x-hearth_.x,a.z-hearth_.z)<13*body_) return false; for (const auto& m:mouths_) if (std::hypot(a.x-m.x,a.z-m.z)<r*2.2) return false; for (const auto& p:town_.plots) { if (p.gone<=year_) continue; const double dx=a.x-p.x, dz=a.z-p.z, s=std::sin(p.heading), c=std::cos(p.heading); if (std::fabs(c*dx-s*dz)<p.width/2+r*.8 && std::fabs(s*dx+c*dz)<p.depth/2+r*.8) return false; }
        for (const auto& w:town_.roads) for (std::size_t i=0;i+1<w.way.size();++i) { const double dx=w.way[i+1].x-w.way[i].x, dz=w.way[i+1].z-w.way[i].z, u=std::clamp(((a.x-w.way[i].x)*dx+(a.z-w.way[i].z)*dz)/std::max(dx*dx+dz*dz,1e-9),0.,1.); if (std::hypot(a.x-w.way[i].x-dx*u,a.z-w.way[i].z-dz*u)<r*.75+w.width/2) return false; } return true;
    }

    Knot on(const Wain& w, double s) const { const auto& v=w.way; s=std::clamp(s,0.,v.back().at); auto it=std::upper_bound(v.begin(),v.end(),s,[](double q, const Knot& k) { return q<k.at; }); const std::size_t k=std::clamp<std::size_t>(std::size_t(it-v.begin()),1,v.size()-1); const auto &a=v[k-1], &b=v[k]; const double u=(s-a.at)/std::max(b.at-a.at,1e-9); return {a.x+(b.x-a.x)*u,a.z+(b.z-a.z)*u,a.y+(b.y-a.y)*u,s}; }
    /// How much the way turns just ahead, radians in some metres.
    double bend(const Wain& w) const { if (w.kind==Carry::Burrows) return 0; const double g=w.kind==Carry::Gliders ? 9 : 1.6; const auto a=on(w,w.s-g), b=on(w,w.s), c=on(w,w.s+g); if (std::hypot(b.x-a.x,b.z-a.z)<.1 || std::hypot(c.x-b.x,c.z-b.z)<.1) return 0; return std::fabs(turned(std::atan2(c.x-b.x,c.z-b.z)-std::atan2(b.x-a.x,b.z-a.z))); }
    /// 1: nothing in the way, 0: stand. The one with the smaller number goes first where two want the same place.
    /// One going the same way just ahead: nobody drives into its back, however long it stands there; in a bend the later of two waits. True when it has been dealt with.
    bool behind(const Wain& w, const Wain& o, double& k, bool& stuck) const {
        const double off=std::fabs(turned(o.turn-w.turn)); if (off>=1.4 || (off>=.8 && o.id>w.id)) return false; const double s=std::sin(w.turn), c=std::cos(w.turn), dx=o.x-w.x, dz=o.z-w.z, f=dx*s+dz*c, b=std::fabs(dx*c-dz*s), room=f-nose(w)-nose(o)-.35; if (b>=half(w)*1.4 || f<=.2) return true;
        if (room<=0) stuck=true; else k=std::min(k,room/(1+.8*w.pace)); return true;
    }
    double clear(const Wain& w, std::size_t self, const std::vector<Point>& people) const {
        const double s=std::sin(w.turn), c=std::cos(w.turn); double k=1; bool stuck=false; const auto look=[&](double x, double z, double ahead, double wide) { const double dx=x-w.x, dz=z-w.z, f=dx*s+dz*c, b=std::fabs(dx*c-dz*s); if (f>.2 && f<ahead && b<wide) k=std::min(k,std::clamp((f-ahead*.45)/(ahead*.5),0.,1.)); };
        const double ahead=cart_.known ? 2*nose(w)+1+.8*w.pace : (3.2+.6*w.pace)*w.size*1.3; for (std::size_t i=0;i<all_.size();++i) if (i!=self && all_[i].kind==w.kind && all_[i].out>.5 && !(cart_.known && behind(w,all_[i],k,stuck)) && std::fabs(all_[i].x-w.x)<12 && std::fabs(all_[i].z-w.z)<12 && (all_[i].id<w.id || std::fabs(turned(all_[i].turn-w.turn))<.8)) look(all_[i].x,all_[i].z,ahead,cart_.known ? half(w)*1.4 : .85*w.size); if (stuck) return 0; if (w.kind==Carry::Threadway || w.kind==Carry::Floats) return std::max(k,.06);
        std::array<Point,kCrew> own; int with=0; while (with<kCrew && walker(w,own[std::size_t(with)],with)) ++with; for (const auto& p:people) if (std::fabs(p.x-w.x)<8 && std::fabs(p.z-w.z)<8 && std::none_of(own.begin(),own.begin()+with,[&](const Point& o) { return std::hypot(p.x-o.x,p.z-o.z)<.3; })) look(p.x,p.z,nose(w)+1,half(w)); return std::max(k,.05);      // it creeps on: nobody waits for ever
    }
    void set_(Wain& w, double dt) {
        if (w.way.size()<2) { if (!piers_.empty() && w.kind==Carry::Floats) { w.out=0; } else if (!stops_.empty() && w.kind!=Carry::Burrows) { const auto& p=town_.plots[std::size_t(stops_[std::size_t(w.from)%stops_.size()])]; const auto n=town_.nodes[std::size_t(p.node)]; w.x=n.x; w.z=n.z; } return; }
        if (w.kind==Carry::Burrows) { const double L=w.way.back().at; const auto& m=mouths_[std::size_t(w.s<L*.5 ? w.from : w.to)%mouths_.size()]; w.out=std::max(0.,1-std::min(w.s,L-w.s)/4.5); w.x=m.x; w.z=m.z; w.turn=w.s<L*.5 ? m.turn : m.turn; w.level=false; return; }
        w.out=1; const double over=std::max(4.,2.2*std::hypot(w.ox,w.oz)), k0=std::clamp(1-w.s/over,0.,1.), ease=k0*k0*(3-2*k0); const auto p=on(w,w.s), q=on(w,w.s+(w.kind==Carry::Gliders ? 4 : .7)), o=on(w,w.s-(w.kind==Carry::Gliders ? 2 : .7)); w.x=p.x+w.ox*ease; w.z=p.z+w.oz*ease; const double face=std::hypot(q.x-o.x,q.z-o.z)>.01 ? std::atan2(q.x-o.x-(q.at-o.at)/over*w.ox*(k0>0),q.z-o.z-(q.at-o.at)/over*w.oz*(k0>0)) : w.turn, off=turned(face-w.turn), most=w.kind==Carry::Gliders ? 1.1 : 2.6, was=w.turn; w.turn=dt>0 ? turned(w.turn+std::clamp(off,-most*dt,most*dt)) : face; const double l=std::max(q.at-o.at,.01);
        w.level=w.kind==Carry::Threadway; w.lift=w.kind==Carry::Threadway || w.kind==Carry::Gliders ? p.y : 0; double climb=(q.y-o.y)/l;
        if (w.kind==Carry::Hoops || w.kind==Carry::Skids || w.kind==Carry::Striders || w.kind==Carry::Wheels) { const double a=w.kind==Carry::Wheels ? std::max(.8*body_,cart_.longM*.36) : .8*w.size, s=std::sin(w.turn), c=std::cos(w.turn); climb=(high(p.x+s*a,p.z+c*a)-high(p.x-s*a,p.z-c*a))/(2*a); }
        if (w.kind==Carry::Floats) { w.level=true; w.lift=ground_.water(p.x,p.z)+.05*body_*std::sin(clock_*.9+w.id); climb=.03*std::sin(clock_*.7+w.id*1.7); } const double want=w.kind==Carry::Gliders ? std::clamp(turned(w.turn-was)/std::max(dt,1e-3)*std::max(w.pace,1.)/9.8,-.6,.6)*std::min(1.,p.y/6) : w.kind==Carry::Floats ? .05*std::sin(clock_*.8+w.id) : w.kind==Carry::Hoops ? -.06*std::clamp(turned(w.turn-was)/std::max(dt,1e-3),-1.,1.) : 0; const double k=dt>0 ? std::min(1.,2.5*dt) : 1; w.pitch+=(std::atan(climb)-w.pitch)*k; w.roll+=((dt>0 ? want : 0)-w.roll)*k;
    }

    cart::Cart cart_; nation::Town town_; nation::Era era_=nation::Era::Wander; nation::Ways ways_; Ground ground_; Streets streets_; Point hearth_; double year_=0, body_=1, walk_=1.3, clock_=0;
    std::vector<int> stops_, piers_; std::vector<Span> lines_, spans_; std::vector<Mast> masts_; std::vector<Mouth> mouths_; std::vector<Wain> all_;
};

} // namespace genesis::world
