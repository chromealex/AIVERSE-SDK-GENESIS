#pragma once
// A walk among animals: a place on a body, a few herds that cross it, graze and look round. Gives Herd.h its list every frame.
// The kinds and their habits come from the page (walks.json); nothing here knows the name of a species.
#include "Herd.h"
#include <random>

namespace genesis::world {

class Stroll {
public:
    /// A herd: animals of one kind around a middle, metres east and north of the place, all heading one way.
    struct Group { int kind=0, count=1; double east=0, north=0, heading=0, spread=6, speed=1; float grown=1, young=0; bool grazes=true; };

    void open(int body, Vec place, double radius) { body_=body; place_=place; radius_=radius; all_.clear(); rocks_.clear(); looked_=0; }
    void close(Herd& herd) { all_.clear(); seen_.clear(); body_=-1; herd.show(-1,{}); }
    /// Its kinds, to be kept while the walk is open and its ground still comes.
    template<class Keep> void keeps(const Keep& keep) const { for (const auto& o:all_) keep(o.kind); }
    bool on() const { return body_>=0 && !all_.empty(); }
    int body() const { return body_; }
    /// The animals as they stood last, for labels.
    const std::vector<Beast>& beasts() const { return seen_; }
    /// Metres from the place to a direction of the body.
    double far(Vec dir) const { return length(dir-place_)*radius_; }
    void add(const Herd& herd, const Group& g) {
        std::mt19937 dice(std::uint32_t(all_.size()*977+13)); const auto roll=[&](double a, double b) { return a+(b-a)*double(dice()>>8)/16777216.0; };
        const double length=herd.long_(g.kind);
        for (int i=0;i<g.count;++i) {
            One o; o.kind=g.kind; o.size=float(roll(.94,1.06))*g.grown; if (roll(0,1)<double(g.young)) o.size*=float(roll(.5,.72));
            // Beside one another, not through one another.
            for (int tries=0;tries<120;++tries) { const double a=roll(0,2*planet::kPi), r=g.spread*std::sqrt(roll(0,1)); o.x=g.east+std::sin(a)*r*1.5; o.y=g.north+std::cos(a)*r;
                bool free=true; for (const auto& p:all_) free&=std::hypot(p.x-o.x,p.y-o.y)>(herd.long_(p.kind)*p.size+length*o.size)*.72; if (free) break; }
            o.heading=o.aim=o.base=g.heading+roll(-.16,.16); o.speed=g.speed*std::sqrt(double(o.size)); o.phase=roll(0,1); o.left=roll(1,14); o.grazes=g.grazes; for (float& t:o.tint) t=float(roll(.93,1.05)); o.dice=dice();
            o.act=roll(0,1)<.6 ? Deed::Walk : g.grazes ? Deed::Graze : Deed::Look; o.was=o.act; all_.push_back(o);
        }
    }
    void step(Herd& herd, double dt) {
        if (body_<0) return;
        const Vec e=normalize(cross({0,1,0},place_)), n=cross(place_,e); std::vector<Beast> out; out.reserve(all_.size());
        // The stones and trunks of the place, looked for anew now and then: they come with the eye.
        if (double h=0; herd.stones && (looked_-=dt)<=0 && herd.level(body_,place_,h)) { looked_=.7; std::vector<Boulder> found; double low=1e9; for (const auto& o:all_) low=std::min(low,Habits::step(herd.tall(o.kind))*o.size); herd.stones(body_,place_*(radius_+h),170,low,found);
            std::vector<Rocks::One> all; for (const auto& q:found) { const Vec d=normalize(q.at)-place_; all.push_back({planet::dot(d,e)*radius_,planet::dot(d,n)*radius_,q.round,q.tall}); } rocks_.lay(std::move(all)); }
        for (std::size_t i=0;i<all_.size();++i) { auto& o=all_[i];
            const auto roll=[&](double a, double b) { o.dice=o.dice*1664525u+1013904223u; return a+(b-a)*double(o.dice>>8)/16777216.0; };
            o.blend=std::min(1.,o.blend+dt/1.4);
            // Room for the neck and the next step; no one walks into another's flank.
            const auto shut=[&] { for (std::size_t k=0;k<all_.size();++k) if (k!=i) { const auto& p=all_[k]; const double dx=p.x-o.x, dy=p.y-o.y, ahead=dx*std::sin(o.heading)+dy*std::cos(o.heading), side=dx*std::cos(o.heading)-dy*std::sin(o.heading), across=std::fabs(std::sin(p.heading-o.heading));
                const double mine=herd.long_(o.kind)*o.size, its=herd.long_(p.kind)*p.size; if (ahead>mine*.2 && ahead<mine*.55+its*(.55-.35*across)+.4 && std::fabs(side)<mine*.16+its*(.16+.34*across)) return true; } return false; };
            if (o.act==Deed::Walk && o.blend>=1 && shut()) { o.was=o.act; o.act=Deed::Look; o.blend=0; o.left=roll(3,8); }
            else if ((o.left-=dt)<0 && o.blend>=1) {
                o.was=o.act; const double r=roll(0,1);
                if (o.act==Deed::Walk) { o.act=o.grazes && r<.7 ? Deed::Graze : r<.9 ? Deed::Look : Deed::Stand; o.left=o.act==Deed::Graze ? roll(9,30) : roll(4,9); }
                else if (o.act==Deed::Graze && r<.35) { o.act=Deed::Look; o.left=roll(3,7); }
                else if (shut()) o.left=roll(1,4);
                else { o.act=Deed::Walk; o.left=roll(8,26); o.aim=o.base+roll(-.35,.35); }
                if (o.act!=o.was) o.blend=0;
            }
            // Speed follows the pose, so no foot slides while the pose changes.
            const double w=o.blend*o.blend*(3-2*o.blend), going=(o.act==Deed::Walk ? w : 0)+(o.was==Deed::Walk ? 1-w : 0);
            double push=0; for (std::size_t k=0;k<all_.size();++k) if (k!=i) { const auto& p=all_[k]; const double dx=p.x-o.x, dy=p.y-o.y, ahead=dx*std::sin(o.heading)+dy*std::cos(o.heading), side=dx*std::cos(o.heading)-dy*std::sin(o.heading), room=(herd.long_(p.kind)*p.size+herd.long_(o.kind)*o.size)*.6;
                if (ahead>0 && ahead<room*2.2 && std::fabs(side)<room*.7) push+=(side>0 ? -1 : 1)*(1-ahead/(room*2.2)); }
            const double facing=o.heading, half=herd.room(o.kind).widest()*o.size+.07*herd.long_(o.kind), far=herd.long_(o.kind)*1.2+o.speed*5; near_.clear(); if (going>0) rocks_.near(o.x,o.y,far+half,Habits::step(herd.tall(o.kind))*o.size,[&](const Rocks::One& q) { near_.push_back(q); });
            const double aim=near_.empty() ? o.aim : Rocks::way(o.x,o.y,o.aim,far,half,near_,o.side); const bool bends=aim!=o.aim;
            o.heading+=(std::clamp(aim-o.heading,bends ? -1. : -.25,bends ? 1. : .25)*.5+std::clamp(push,-1.,1.)*.3)*going*dt; if (inside(herd,i,0,0,facing)) o.heading=facing;
            double way=o.speed*going*dt; if (way>0 && inside(herd,i,std::sin(o.heading)*way,std::cos(o.heading)*way)) { way=0; if (o.act==Deed::Walk && o.blend>=1) { o.was=o.act; o.act=Deed::Stand; o.blend=0; o.left=roll(3,8); } } o.x+=std::sin(o.heading)*way; o.y+=std::cos(o.heading)*way; o.phase+=way/(herd.stride(o.kind)*o.size);
            // Whoever walked far out of the place turns back.
            if (std::hypot(o.x,o.y)>120 && (o.x*std::sin(o.aim)+o.y*std::cos(o.aim))>0) o.base=o.aim=o.heading+planet::kPi*(o.dice&1 ? .9 : -.9);
            Beast b; b.id=std::uint32_t(i+1); b.kind=o.kind; b.dir=normalize(place_+(e*o.x+n*o.y)*(1/radius_)); b.heading=o.heading; b.phase=o.phase; b.size=o.size; for (int c=0;c<3;++c) b.tint[c]=o.tint[c]; b.was=o.was; b.act=o.act; b.blend=float(o.blend); out.push_back(b);
        }
        seen_=out; herd.show(body_,std::move(out));
    }
private:
    /// Whether this step, or this turn from `facing`, takes a body nearer to another than a hand (Room.h).
    bool inside(const Herd& herd, std::size_t i, double dx, double dy, double facing=NAN) const {
        const auto& o=all_[i]; const Stand now{o.x,o.y,std::isnan(facing) ? o.heading : facing,double(o.size),&herd.room(o.kind).calm}, then{o.x+dx,o.y+dy,o.heading,double(o.size),now.row}; const double hand=.05*herd.long_(o.kind);
        for (std::size_t k=0;k<all_.size();++k) if (k!=i) { const auto& p=all_[k]; const Stand q{p.x,p.y,p.heading,double(p.size),&herd.room(p.kind).calm}; const double off=apart(then,q,hand); if (off<hand && off<apart(now,q)-1e-7) return true; }
        bool in=false; const double tall=herd.tall(o.kind)*o.size; rocks_.near(then.x,then.y,then.row->around*then.size,Habits::step(herd.tall(o.kind))*o.size,[&](const Rocks::One& q) { const double off=Rocks::apart(then,q,tall); in=in || (off<0 && off<Rocks::apart(now,q,tall)-1e-7); });
        return in;
    }
    Rocks rocks_; std::vector<Rocks::One> near_; double looked_=0;
    struct One { int side=0, kind=0; float size=1, tint[3]{1,1,1}; double x=0, y=0, heading=0, aim=0, base=0, speed=1, phase=0, left=0, blend=1; Deed was=Deed::Walk, act=Deed::Walk; bool grazes=true; std::uint32_t dice=1; };
    int body_=-1; Vec place_; double radius_=1; std::vector<One> all_; std::vector<Beast> seen_;
};

} // namespace genesis::world
