#pragma once
// What the animals of a herd do with their time. A herd has a mood: it feeds step by step, moves on, takes fright and runs, rests; some hunt.
// Meanwhile the young chase one another and the grown ones try their strength. Nobody is told about the camera, and no kind is known by name:
// everything follows from what a kind can do (its run, whether it lies down, whether it hunts, whether it is armed and need not run), from the light of the hour and from the dice.
// No body ever gets into another: every step and every turn is asked of the room both take (Room.h). Who fights roars in turn, mouth open.
// No renderer: Fauna.h keeps the herds, fauna_check.cpp runs these rules without a window.
#include "Beast.h"
#include "Rolling.h"
#include "Rocks.h"
#include <algorithm>
#include <cmath>

namespace genesis::world {

struct Habits {
    static constexpr double kDrift=450;      // metres from its place a ball in the wind goes
    /// Swings its neck about: then it needs more room.
    static constexpr bool swings(Deed d) { return d==Deed::Look || d==Deed::Groom; }
    enum class Mood : std::uint8_t { Feed, March, Alarm, Flee, Rest, Stalk, Chase };
    enum class Role : std::uint8_t { None, Leads, Chases, Spars, Hunts };
    /// What a kind can do. run: metres a second, 0: it only walks.
    struct Ways { double speed=1, run=0, stride=1, runStride=1, length=1; bool hunts=false, lies=false, folk=false; const Room* room=nullptr; bool guards=false; Rolling::Ways wheel{}; double tall=1;
        double kg=0; bool threat=false; };      // kg: of a grown one; threat: its body has a movement to threaten with
    /// What is lower it steps over, metres; stones and trunks that are higher it goes round (Rocks.h).
    static double step(double tall) { return std::min(.13*tall,.4); }
    /// Of one animal, beside its place and pose.
    struct Own { int dam=-1, facing=-1; double tends=0, faces=0; std::uint32_t heard=0;      // dam: whose young it is; tends: seconds until it looks after its own again; facing, faces: whom it stares down and for how many seconds more; heard: calls of its young it has answered
        int band=0, mate=-1; Role role=Role::None; bool task=false, fast=false, calf=false, placed=false; double wait=0, haste=1, spent=0, pace=1;
        double calls=-1, voice=1, gape=0, butts=1; std::uint32_t cry=0; float force=1; Rolling::Ride ride; int side=0; double around=0, wide=0; double spin=0, veers=0, still=0; int veer=0, stops=0; };       // spin: radians a second it turns; veer, veers: the way round it has taken because the other is shut, and for how many seconds more; still: seconds it does not try to turn; stops: how often somebody halted it on its way; side: on which it goes round what stands before it; calls: seconds since it began to call, below 0: it is still; voice: seconds the call lasts; around, wide: metres beyond which nothing of its body lies, and no less than its length
    /// Animals that keep together: a herd is one, the game a pack is after is another.
    struct Band { double goalX=0, goalY=0, room=0, face=0, left=20, spark=8, fear=0; Mood mood=Mood::Feed; int count=0; };

    /// One herd (Flock of Fauna.h) for dt seconds. ways(m): of an animal; dry(x,y,x,y): whether one may go from there to there; light: of a clear noon;
    /// slope(x,y): of the ground, asked for those that roll only.
    template<class Flock, class Can, class Dry, class Slopes> static void live(Flock& h, double dt, const Can& ways, const Dry& dry, double light, const Slopes& slope) {
        part(h,ways);
        for (auto& m:h.all) { const Ways k=ways(m); m.own.around=k.room ? std::max(k.room->calm.around,k.room->swung.around)*double(m.size) : 0; m.own.wide=std::max(k.length,m.own.around); }
        if (!h.awake) { h.awake=true; for (auto& b:h.bands) { b.left=6+9*h.roll(); b.spark=3+6*h.roll(); } }       // something goes on soon after one comes
        for (int b=0;b<2;++b) { auto& g=h.bands[b]; if (!g.count) continue; g.left-=dt; if (g.left<0) next(h,b,ways,dry,light); if ((g.spark-=dt)<0) spark(h,b,ways,dry); }
        if (h.bands[0].mood==Mood::Stalk || h.bands[0].mood==Mood::Chase) hunt(h,ways,dry);
        for (std::size_t i=0;i<h.all.size();++i) { auto& m=h.all[i]; const Ways k=ways(m); auto& o=m.own; auto& g=h.bands[o.band]; if ((o.tends-=dt)<0) { o.tends=.7+.6*h.roll(); if (o.calf) follows(h,int(i),k,ways,dry); } if (o.faces>0) stares(h,m,dt,ways);
            if (k.wheel.as==Rolling::As::Ball) { blown(h,m,k,dt,ways,dry,slope); continue; }
            slides(h,m,k,dt,ways); m.left-=dt; m.blend=std::min(1.0,m.blend+dt/change(m.was,m.act)); if (o.wait>0) o.wait-=dt; if (o.role!=Role::None) pair(h,m,k,dt,ways,dry); voice(m,dt);
            if (k.wheel.as==Rolling::As::Hoop && m.act==Deed::Walk && o.task && o.role==Role::None && m.blend>=1 && std::hypot(m.toX-m.x,m.toY-m.y)>4*Rolling::round(k.wheel.radius*m.size)) { const auto s=under(m,slope); if (s.x*std::sin(m.yaw)+s.y*std::cos(m.yaw)<-.08) go(m,Deed::Run,40); }      // downhill it need not walk
            if (k.wheel.as==Rolling::As::Hoop && (m.act==Deed::Run || o.ride.on())) { rolls(h,m,k,dt,ways,dry,slope); continue; }
            if (strides(m.act)) {
                aside(h,m,k); const double dx=m.toX-m.x, dy=m.toY-m.y, off=std::hypot(dx,dy); double want=std::atan2(dx,dy); bool shut=false;
                for (const auto& p:h.all) if (&p!=&m) { const double x=m.x-p.x, y=m.y-p.y; if (past(x,y,(o.wide+p.own.wide)*.9*(m.size+p.size))) continue; const double l=std::hypot(x,y), len=between(ways,m,p), room=len*.7*(m.size+p.size)*(m.act==Deed::Run ? 1.25 : 1); const double ahead=-(x*std::sin(m.yaw)+y*std::cos(m.yaw)); if (l<room && ahead>0 && !(o.mate>=0 && &h.all[std::size_t(o.mate)]==&p && o.role==Role::Spars)) { want+=(x*std::cos(m.yaw)-y*std::sin(m.yaw)<0 ? -1.6 : 1.6)*(1-l/room)*std::min(1.,ahead/(.35*l+1e-9)); shut|=l<len*1.05; } }
                const double seen=way(h,m,want,off,k); const bool bends=std::fabs(turned(seen-want))>.05; want=seen;
                const double rate=bends ? (m.act==Deed::Run ? 2.4 : 1.1) : m.act==Deed::Run ? 1.5 : m.act==Deed::Forage ? .45 : o.task ? .8 : .55; if (!steers(h,m,turned(want-m.yaw),rate,dt,ways)) shut=true;
                if (m.blend>=1) {
                    const bool there=off<k.length*(m.act==Deed::Run ? 1.1 : .5);
                    if (m.act==Deed::Run && there && o.role!=Role::Chases && o.role!=Role::Leads) { o.task=false; eases(h,m,h.roll()<.7 ? Deed::Alert : Deed::Look,2+4*h.roll(),ways); }
                    else if ((there && o.role==Role::None) || m.left<0 || (shut && m.act!=Deed::Run)) { if (there || m.left<0) o.task=false; o.role==Role::None && !shut ? settle(h,m,k,ways) : halts(h,m,1+2*h.roll(),ways); }
                }
            } else if (o.task && o.wait<=0 && m.blend>=1) { if (m.act==Deed::Lie) go(m,Deed::Alert,.4); else if (o.role!=Role::Spars || m.act!=Deed::Spar) { if (starts(h,m,k,ways)) set(m,k); else waits(h,m); } }
            else if (m.left<0 && m.blend>=1 && o.role==Role::None) after(h,g,m,k,ways,dry);
            // The pace follows the pose, so no foot slides while the pose changes.
            if (!strides(m.act)) o.spin=0;
            const double w=m.blend*m.blend*(3-2*m.blend); double way=0, turns_=0; const double own=std::sqrt(double(m.size))*m.beat;
            for (const auto& [d,much]:{std::pair{m.act,w},std::pair{m.was,1-w}}) { if (!strides(d)) continue; const bool runs=d==Deed::Run && k.run>0; const double v=(runs ? k.run*o.haste : d==Deed::Forage ? k.speed*.55 : k.speed*(o.task ? 1.12 : 1))*own*much; way+=v; turns_+=v/((runs ? k.runStride : k.stride)*m.size); }
            if (k.wheel.as==Rolling::As::Rider) way=rides(m,k,way,dt,slope);
            // Before somebody in its way it slows down and halts: never one body in another.
            if (way>0) { const double ahead=std::max(.05*k.length,way*.55); const bool shut=!free(h,m,m.x+std::sin(m.yaw)*ahead,m.y+std::cos(m.yaw)*ahead,m.yaw,ways); o.pace=std::clamp(o.pace+(shut ? -2.6 : 1.6)*dt,0.,1.); if (shut && o.pace<.15 && strides(m.act) && m.blend>=1) { halts(h,m,.5+1.5*h.roll(),ways); o.pace=.15; } else if (!shut && o.pace>=1 && m.blend>=1) o.stops=0; } else o.pace=1;
            way*=o.pace*dt; turns_*=o.pace; const double x=m.x+std::sin(m.yaw)*way, y=m.y+std::cos(m.yaw)*way;
            if (way>0 && !free(h,m,x,y,m.yaw,ways)) { o.pace=0; continue; }
            m.x=x; m.y=y; m.phase+=turns_*dt; if (k.wheel.as==Rolling::As::Rider) { o.ride.rolled+=way; if (o.pace<1) o.ride.v=std::min(o.ride.v,way/std::max(dt,1e-9)); }
        }
    }

private:
    // ---- those that roll (Rolling.h)
    /// Closed to a wheel: Deed::Run of a hoop. It rolls from fright, or because its way leads down.
    template<class Flock, class One, class Can, class Dry, class Slopes> static void rolls(Flock& h, One& m, const Ways& k, double dt, const Can& ways, const Dry& dry, const Slopes& slope) {
        auto& o=m.own; auto& r=o.ride; if (m.act!=Deed::Run && !r.on()) return; if (m.blend<1) return; const double dx=m.toX-m.x, dy=m.toY-m.y, far=std::hypot(dx,dy), C=Rolling::round(k.wheel.radius*m.size); const bool was=r.on(), goes=o.task && far>C*1.5;
        Rolling::hoop(r,m.x,m.y,m.yaw,std::atan2(dx,dy),far,goes,m.size,dt,of(k,m),[&](double, double) { return under(m,slope); },[&](double x, double y) { return free(h,m,x,y,m.yaw,ways) && ahead(m,x,y,dry); });
        if (r.on() || (goes && !was)) return;      // open again: it goes on upon its feet if it wanted farther, and looks back if not
        if (goes && was) { if (h.bands[o.band].mood!=Mood::Flee) go(m,Deed::Walk,70); return; } o.task=false; go(m,Deed::Alert,2+3*h.roll()); }
    /// The slope under one that rolls, asked anew when it has come half a metre.
    template<class One, class Slopes> static Rolling::Slope under(One& m, const Slopes& slope) { auto& r=m.own.ride; if (!r.asked || std::hypot(m.x-r.x,m.y-r.y)>.5) { r.asked=true; r.x=m.x; r.y=m.y; r.under=slope(m.x,m.y); } return r.under; }
    /// Whether the ground lets it go there: a stretch ahead is asked about at once.
    template<class One, class Dry> static bool ahead(One& m, double x, double y, const Dry& dry) {
        auto& r=m.own.ride; const double dx=x-m.x, dy=y-m.y, l=std::hypot(dx,dy); if (l<1e-9) return true; const double way=std::atan2(dx,dy); if (std::cos(way-r.sureWay)>.97 && std::hypot(x-r.fromX,y-r.fromY)<=r.sure) return true;
        const double k=(l+1.2)/l; if (dry(m.x,m.y,m.x+dx*k,m.y+dy*k)) { r.fromX=m.x; r.fromY=m.y; r.sure=l+1.2; r.sureWay=way; return true; } r.sure=0; return l>.4 && dry(m.x,m.y,x,y); }
    template<class One> static Rolling::Ways of(const Ways& k, const One& m) { auto w=k.wheel; w.drag/=std::max(.1,double(m.size)); return w; }
    /// A ball of rods: the wind carries it, now and then it holds on and feeds. Far from its place it waits.
    template<class Flock, class One, class Can, class Dry, class Slopes> static void blown(Flock& h, One& m, const Ways& k, double dt, const Can& ways, const Dry& dry, const Slopes& slope) {
        auto& r=m.own.ride; m.own.spent+=dt; m.act=m.was=Deed::Stand; m.blend=1; if ((m.left-=dt)<0) { const bool held=r.hold>0; r.hold=held ? 0 : 5+14*h.roll(); m.left=held ? 9+22*h.roll() : r.hold; } if (std::hypot(m.x,m.y)>kDrift) r.hold=1;
        Rolling::ball(r,m.x,m.y,m.yaw,m.own.spent,dt,of(k,m),[&](double, double) { return under(m,slope); },[&](double x, double y) { return free(h,m,x,y,m.yaw,ways) && ahead(m,x,y,dry); }); }
    template<class One, class Slopes> static double rides(One& m, const Ways& k, double pushes, double dt, const Slopes& slope) { const auto s=under(m,slope); return Rolling::ride(m.own.ride,pushes,s.x*std::sin(m.yaw)+s.y*std::cos(m.yaw),dt,of(k,m),std::max(pushes,k.speed*3.2)); }

    /// Of its length, the least there is between two bodies.
    static constexpr double kHand=.05, kClose=.015;      // kClose: between two heads in a fight
    /// The dice put them down before anybody knew their bodies: who has got his model now steps out of the others once, before he is seen.
    template<class Flock, class Can> static void part(Flock& h, const Can& ways) {
        const auto fresh=[&](const auto& m) { const Room* r=ways(m).room; return r && r->known && !m.own.placed; }; if (std::none_of(h.all.begin(),h.all.end(),fresh)) return;
        for (int turn=0;turn<80;++turn) { bool any=false; const auto away=[&](auto& m, const Stand& p, double share) { const double hand=1.5*kHand*ways(m).length, off=apart(stands(ways,m),p,hand); if (off>=hand) return; any=true; double x=m.x-p.x, y=m.y-p.y, l=std::hypot(x,y); if (l<1e-3) { x=std::sin(m.yaw+1.57); y=std::cos(m.yaw+1.57); l=1; } const double by=(hand-off+.01)*share; m.x+=x/l*by; m.y+=y/l*by; };
            for (auto& m:h.all) { if (!fresh(m)) continue; for (auto& p:h.all) if (&p!=&m && ways(p).room && (fresh(p) || p.own.placed)) { const Stand at=stands(ways,p); if (fresh(p)) away(p,stands(ways,m),.5); away(m,at,fresh(p) ? .5 : 1); } for (const auto& p:h.others) away(m,p,1); out(h,m,ways(m),1e9,ways); }
            if (!any) break; }
        for (auto& m:h.all) if (fresh(m)) { m.own.placed=true; m.toX=m.x; m.toY=m.y; }
    }
    /// Farther apart than so much. Most of a herd is, and nothing more has to be asked of them: every animal looks at every other in each frame.
    static bool past(double x, double y, double much) { return x*x+y*y>much*much*1.0001; }
    static double turned(double a) { return std::atan2(std::sin(a),std::cos(a)); }
    /// Seconds from one pose to another.
    static double change(Deed was, Deed act) { if (act==Deed::Guard) return .7; if (was==Deed::Guard) return 1.8; if (was==Deed::Lie || act==Deed::Lie) return 2.4; if (was==Deed::Shake || act==Deed::Shake) return .35; if (act==Deed::Run || was==Deed::Run) return .6; const auto low=[](Deed d) { return d==Deed::Graze || d==Deed::Forage; }; return low(was)!=low(act) ? 1.2 : .8; }
    template<class One> static void go(One& m, Deed d, double left) { if (d!=m.act) { m.was=m.act; m.act=d; m.blend=0; } m.left=left; }
    template<class Can, class One> static double between(const Can& ways, const One& a, const One& b) { const Ways p=ways(a), q=ways(b); return std::max(a.kind==b.kind ? p.length : (p.length+q.length)/2,((p.room ? p.room->calm.around : 0)*a.size+(q.room ? q.room->calm.around : 0)*b.size)*.95); }
    template<class Can, class One> static Stand stands(const Can& ways, const One& m, bool swung) { const Ways k=ways(m); return {m.x,m.y,m.yaw,double(m.size),!k.room ? nullptr : swung ? &k.room->swung : &k.room->calm}; }
    template<class Can, class One> static Stand stands(const Can& ways, const One& m) { return stands(ways,m,swings(m.act) || (swings(m.was) && m.blend<1)); }
    /// Whether it may be there: nobody is nearer than a hand, or it goes away from whoever is.
    template<class Flock, class One, class Can> static bool free(const Flock& h, const One& m, double x, double y, double yaw, const Can& ways) {
        const Stand now=stands(ways,m); Stand then=now; then.x=x; then.y=y; then.yaw=yaw; const double hand=kHand*ways(m).length;
        const auto shut=[&](const Stand& p) { const double off=apart(then,p,hand); return off<hand && off<apart(now,p)-1e-7; };
        for (const auto& p:h.all) if (&p!=&m && !past(p.x-x,p.y-y,m.own.around+p.own.around+hand) && shut(stands(ways,p))) return false;
        return std::none_of(h.others.begin(),h.others.end(),shut) && passes(h,now,then,ways(m));
    }
    // ---- stones, rocks and trunks
    /// Half of the width it needs to walk, and a hand more.
    template<class One> static double half(const Ways& k, const One& m) { return ((k.room ? std::max(k.length*.12,k.room->widest()) : k.length*.12)+.07*k.length)*m.size; }
    /// How deep a body is in one of them; to: which way out.
    template<class Flock> static double deep(const Flock& h, const Stand& s, const Ways& k, Rocks::One* in=nullptr) { double d=-1e9; if (h.rocks.empty() || !s.row) return d; h.rocks.near(s.x,s.y,s.row->around*s.size+.1*k.length,step(k.tall)*s.size,[&](const Rocks::One& q) { if (const double e=-Rocks::apart(s,q,k.tall*s.size);e>d) { d=e; if (in) *in=q; } }); return d; }
    /// Whether a body may move so: it comes no nearer than a hand to any, or it goes away from it.
    template<class Flock> static bool passes(const Flock& h, const Stand& now, const Stand& then, const Ways& k) {
        if (h.rocks.empty() || !now.row) return true; bool open=true; const double hand=now.x==then.x && now.y==then.y ? 0 : .015*k.length;
        h.rocks.near(then.x,then.y,then.row->around*then.size+hand,step(k.tall)*then.size,[&](const Rocks::One& q) { if (!open) return; const double off=Rocks::apart(then,q,k.tall*then.size); open=off>=hand || off>=Rocks::apart(now,q,k.tall*now.size)-1e-7; }); return open;
    }
    /// Whether one of them stands on the way from a to b, `more` metres past both ends.
    template<class Flock> static bool stony(const Flock& h, double ax, double ay, double bx, double by, double half, double step, double more=0) {
        if (h.rocks.empty()) return false; const double dx=bx-ax, dy=by-ay, l=std::hypot(dx,dy); bool any=false;
        h.rocks.near((ax+bx)/2,(ay+by)/2,l/2+more+half,step,[&](const Rocks::One& q) { const double t=l>1e-6 ? std::clamp(((q.x-ax)*dx+(q.y-ay)*dy)/l,-more,l+more)/l : 0; any=any || std::hypot(q.x-ax-dx*t,q.y-ay-dy*t)<half+q.round; }); return any;
    }
    /// Where a stone covers the place it is bound for, that place is beside the stone.
    template<class Flock, class One> static void aside(const Flock& h, One& m, const Ways& k) {
        if (h.rocks.empty() || m.own.role==Role::Hunts || m.own.role==Role::Chases || m.own.role==Role::Spars) return; const double w=half(k,m); double x=m.toX, y=m.toY;
        h.rocks.near(x,y,w,step(k.tall)*m.size,[&](const Rocks::One& q) { double dx=x-q.x, dy=y-q.y, l=std::hypot(dx,dy); if (l>=q.round+w) return; if (l<1e-3) { dx=m.x-q.x; dy=m.y-q.y; l=std::max(1e-3,std::hypot(dx,dy)); } x=q.x+dx/l*(q.round+w)*1.03; y=q.y+dy/l*(q.round+w)*1.03; }); m.toX=x; m.toY=y;
    }
    /// The heading on which it gets round what stands between it and where it wants to go, chosen early enough for its pace.
    template<class Flock, class One> static double way(const Flock& h, One& m, double want, double off, const Ways& k) {
        const double pace=(m.act==Deed::Run ? k.run*m.own.haste : k.speed)*std::sqrt(double(m.size)), w=half(k,m), far=std::min(off,k.length*m.size*1.2+pace*1.8+w); std::vector<Rocks::One>& list=h.seen; list.clear();
        if (!h.rocks.empty()) h.rocks.near(m.x,m.y,far+w,step(k.tall)*m.size,[&](const Rocks::One& q) { list.push_back(q); });
        for (const auto& s:h.others) if (s.row && std::hypot(s.x-m.x,s.y-m.y)<far+w+s.row->around*s.size) for (int i=0;i<s.row->n;++i) { const auto& d=s.row->discs[std::size_t(i)]; list.push_back({s.x+std::sin(s.yaw)*d.at*s.size,s.y+std::cos(s.yaw)*d.at*s.size,d.wide*s.size,1e9}); }
        if (list.empty()) { m.own.side=0; return want; } return Rocks::way(m.x,m.y,want,far,w,list,m.own.side);
    }
    /// Stones come with the eye, sooner or later than the herd: who stands in one then steps out of it, at most so far.
    template<class Flock, class One, class Can> static void out(const Flock& h, One& m, const Ways& k, double most, const Can& ways) {
        for (int i=0;i<24 && most>0;++i) { Rocks::One q; const Stand s=stands(ways,m); const double d=deep(h,s,k,&q); if (d<=0) return; double x=m.x-q.x, y=m.y-q.y, l=std::hypot(x,y); if (l<1e-3) { x=std::cos(m.yaw); y=-std::sin(m.yaw); l=1; } const double by=std::min(most,d+.02*k.length); most-=by; m.x+=x/l*by; m.y+=y/l*by; }
    }
    template<class Flock, class One, class Can> static void slides(const Flock& h, One& m, const Ways& k, double dt, const Can& ways) {
        if (h.rocks.empty() || !k.room) return; const Stand s=stands(ways,m); if (deep(h,s,k)<=.01*k.length) return; const double x=m.x, y=m.y; out(h,m,k,h.far>120 ? 1e9 : .5*dt,ways); const auto in=[&](const Stand& p) { const double off=apart(stands(ways,m),p,.1); return off<0 && off<apart(s,p); };
        for (const auto& p:h.all) if (&p!=&m && in(stands(ways,p))) { m.x=x; m.y=y; return; }
    }
    template<class Flock, class One, class Can> static bool turns(Flock& h, One& m, double a, const Can& ways) { if (a==0) return true; if (!free(h,m,m.x,m.y,m.yaw+a,ways)) return false; m.yaw+=a; return true; }
    /// Turns towards where it wants to go, gathering speed and losing it. Where a body shuts that side it goes round by the other and keeps to it for a while: asked anew
    /// in every picture it would turn to and fro on the spot. False: both sides are shut, and for a moment it tries neither.
    template<class Flock, class One, class Can> static bool steers(Flock& h, One& m, double need, double rate, double dt, const Can& ways) {
        auto& o=m.own; if (o.still>0) { o.still-=dt; o.spin=0; return false; } if (o.veers>0) o.veers-=dt; const bool veers=o.veers>0;
        const double aim=veers ? o.veer*rate : std::clamp(need*3,-rate,rate); o.spin+=std::clamp((aim-o.spin)*std::min(1.,7*dt),-rate*5*dt,rate*5*dt); if (turns(h,m,o.spin*dt,ways)) return true;
        const int side=o.spin>0 ? -1 : 1; o.spin=0; if (!veers && turns(h,m,side*.02,ways)) { m.yaw-=side*.02; o.veer=side; o.veers=1.5; return true; }
        o.veers=0; o.still=.6; return false;
    }
    /// Whether it can set out: the way before it is open, or it can turn to where it is bound.
    template<class Flock, class One, class Can> static bool starts(const Flock& h, const One& m, const Ways& k, const Can& ways) {
        const double l=.15*k.length*m.size; if (free(h,m,m.x+std::sin(m.yaw)*l,m.y+std::cos(m.yaw)*l,m.yaw,ways)) return true;
        const double need=turned(std::atan2(m.toX-m.x,m.toY-m.y)-m.yaw); return std::fabs(need)>.3 && free(h,m,m.x,m.y,m.yaw+(need>0 ? .3 : -.3),ways);
    }
    /// Somebody stands in its way: it lets him go on first, and after a few times it gives up.
    template<class Flock, class One> static void waits(Flock& h, One& m) { auto& o=m.own; o.wait=o.fast || o.role!=Role::None ? .8+1.2*h.roll() : 2.5+4*h.roll(); if (++o.stops<=3 || o.role==Role::Hunts) return; o.stops=0;
        if (o.role==Role::None) o.task=false; else for (auto* q:{&o,&h.all[std::size_t(o.mate)].own}) q->spent=std::max(q->spent,0.); }      // no race and no fight comes of it: pair() ends it
    template<class Flock, class One, class Can> static void halts(Flock& h, One& m, double left, const Can& ways) { eases(h,m,Deed::Look,left,ways); if (m.own.task) waits(h,m); }
    /// Comes to rest at something; the neck is thrown about only where there is room for it.
    template<class Flock, class One, class Can> static void eases(Flock& h, One& m, Deed d, double left, const Can& ways) {
        if (swings(d) && !swings(m.act)) { const Stand wide=stands(ways,m,true); const double hand=kHand*.5*ways(m).length; const auto shut=[&](const Stand& p) { return apart(wide,p,hand)<hand; };
            bool any=std::any_of(h.others.begin(),h.others.end(),shut); for (const auto& p:h.all) any=any || (&p!=&m && shut(stands(ways,p))); const Ways k=ways(m); any=any || deep(h,wide,k)>0; if (any) d=Deed::Alert; }
        go(m,d,left);
    }
    /// How far the mouth is open while it calls: quickly up, a tremble, and shut again.
    template<class One> static void voice(One& m, double dt) {
        auto& o=m.own; double want=0; if (o.calls>=0) { o.calls+=dt; const double t=o.calls/o.voice; if (t>=1) o.calls=-1; else want=std::min({1.,t*7,(1-t)*3.5})*(.9+.1*std::sin(o.calls*23))*(.35+.65*o.force); }
        o.gape+=std::clamp(want-o.gape,-7*dt,9*dt); if (m.act!=Deed::Spar) o.butts=1;
    }
    /// It calls; the larger, the longer.
    template<class One> static void call(One& m, const Ways& k, float force) { auto& o=m.own; o.calls=0; o.voice=std::clamp(.45+.42*std::sqrt(k.length*m.size),.45,2.2)*(.45+.55*force); o.force=force; ++o.cry; }
    /// Those with a shell or quills stay where they are when somebody hungry comes.
    template<class Flock> static void brace(Flock& h, int band) { for (auto& m:h.all) if (m.own.band==band && m.own.role==Role::None) { m.own.task=false; if (m.blend<1 && !strides(m.act)) m.blend=1; go(m,Deed::Guard,8+8*h.roll()); } }
    template<class One> static void set(One& m, const Ways& k) { go(m,m.own.fast && k.run>0 ? Deed::Run : Deed::Walk,m.own.fast ? 30 : 70); }
    /// Sends one somewhere, after so many seconds.
    template<class One> static void send(One& m, double x, double y, bool fast, double wait) { m.toX=x; m.toY=y; m.own.task=true; m.own.fast=fast; m.own.wait=wait; m.own.haste=m.own.calf ? 1.22 : 1; }
    template<class Flock> static double most(const Flock& h, const Band& g) { return std::max(5.0,h.reach-g.room); }

    /// What one does where it has come to.
    template<class Flock, class One, class Can> static void settle(Flock& h, One& m, const Ways& k, const Can& ways) {
        const Band& g=h.bands[m.own.band]; const double r=h.roll();
        if (k.folk) { r<.30 ? eases(h,m,Deed::Graze,3+5*h.roll(),ways) : eases(h,m,r<.65 ? Deed::Look : r<.85 ? Deed::Alert : Deed::Stand,2+4*h.roll(),ways); return; }       // they gather, look round, listen
        if (const double v=watch(h,m,k); v>0 && (h.roll()<2*v/(1+v) || (g.mood==Mood::Rest && wakes(h,m,k)))) { eases(h,m,h.roll()<.7 ? Deed::Alert : Deed::Look,2+3*h.roll(),ways); return; }      // it looks up for half as long as it feeds
        if (g.mood==Mood::Rest && k.lies && r<(k.hunts ? .75 : .55)) { eases(h,m,Deed::Lie,20+45*h.roll(),ways); return; }
        if (k.hunts) { if (r<.26 && k.lies) eases(h,m,Deed::Lie,14+22*h.roll(),ways); else if (r<.46) eases(h,m,Deed::Groom,3+4*h.roll(),ways); else if (r<.56) eases(h,m,Deed::Shake,1+.6*h.roll(),ways); else eases(h,m,r<.78 ? Deed::Alert : Deed::Look,1.5+3*h.roll(),ways); return; }
        if (r<.80) eases(h,m,Deed::Graze,3+6*h.roll(),ways); else if (r<.86) eases(h,m,Deed::Look,1.5+2.5*h.roll(),ways); else if (r<.92) eases(h,m,Deed::Shake,1+.6*h.roll(),ways); else if (r<.97) eases(h,m,Deed::Groom,3+4*h.roll(),ways); else eases(h,m,Deed::Stand,1.5+2*h.roll(),ways);
    }
    /// And what comes after it.
    template<class Flock, class One, class Can, class Dry> static void after(Flock& h, Band& g, One& m, const Ways& k, const Can& ways, const Dry& dry) {
        const double off=std::hypot(m.x-g.goalX,m.y-g.goalY), r=h.roll();
        if (m.act==Deed::Lie && g.mood==Mood::Rest && r<.6) { m.left=15+20*h.roll(); return; }
        if (off>g.room*1.3 || r<(k.folk ? .60 : k.hunts ? .62 : .24)) { if (path(h,g,m,ways,dry)) { go(m,Deed::Walk,45); return; } }
        else if (!k.hunts && !k.folk && r<.72) {       // a few steps on with the muzzle in the grass
            for (int i=0;i<3;++i) { const double a=m.yaw+(h.roll()-.5)*1.5, l=std::max(1.2,k.length)*(1.1+1.3*h.roll()), x=m.x+std::sin(a)*l, y=m.y+std::cos(a)*l; if (std::hypot(x-g.goalX,y-g.goalY)>g.room*1.3 || !clear(h,m,x,y,ways) || !dry(m.x,m.y,x,y)) continue; m.toX=x; m.toY=y; go(m,Deed::Forage,14); return; } }
        settle(h,m,k,ways);
    }
    template<class Flock, class One, class Can> static bool clear(const Flock& h, const One& m, double x, double y, const Can& ways) {
        if (stony(h,x,y,x,y,half(ways(m),m),step(ways(m).tall)*m.size)) return false;
        return std::none_of(h.all.begin(),h.all.end(),[&](const One& p) { const double l=between(ways,m,p)*1.15; return &p!=&m && (std::hypot(p.x-x,p.y-y)<l || (strides(p.act) && std::hypot(p.toX-x,p.toY-y)<l)); });
    }
    /// A free place in the herd to walk to.
    template<class Flock, class One, class Can, class Dry> static bool path(Flock& h, const Band& g, One& m, const Can& ways, const Dry& dry) {
        // An animal turns while it walks, so what stands right before it keeps it where it is.
        for (const auto& p:h.all) if (&p!=&m) { const double x=p.x-m.x, y=p.y-m.y; if (std::hypot(x,y)<between(ways,m,p)*1.5 && x*std::sin(m.yaw)+y*std::cos(m.yaw)>std::hypot(x,y)*.5) return false; }
        for (int i=0;i<8;++i) { const double a=h.roll()*2*planet::kPi, r=g.room*std::sqrt(h.roll()), x=g.goalX+r*std::cos(a), y=g.goalY+r*std::sin(a);
            if (i<6 && std::cos(std::atan2(x-m.x,y-m.y)-m.yaw)<-.3) continue;
            if (!clear(h,m,x,y,ways) || !dry(m.x,m.y,x,y)) continue;
            m.toX=x; m.toY=y; return true; }
        return false;
    }
    /// The whole band to a place so far off, as it stands. False: there is nowhere to go.
    template<class Flock, class Can, class Dry> static bool lead(Flock& h, int band, double far, double way, double wide, bool fast, const Can& ways, const Dry& dry) {
        Band& g=h.bands[band]; const double edge=most(h,g)+(fast && !h.tight ? 60 : 0);
        for (int i=0;i<14;++i) { const double a=way+(h.roll()-.5)*wide*(1+i*.12), l=far*(1-i*.04), x=g.goalX+std::sin(a)*l, y=g.goalY+std::cos(a)*l; if (std::hypot(x,y)>edge || !dry(g.goalX,g.goalY,x,y)) continue;
            double cx=0, cy=0; int n=0; for (const auto& m:h.all) if (m.own.band==band) { cx+=m.x; cy+=m.y; ++n; } cx/=std::max(1,n); cy/=std::max(1,n);
            for (auto& m:h.all) if (m.own.band==band && m.own.role==Role::None) { const double sx=(m.x-cx)*.92, sy=(m.y-cy)*.92, s=std::min(1.,g.room*1.15/std::max(1e-6,std::hypot(sx,sy))); double tx=x+sx*s, ty=y+sy*s; if (!dry(m.x,m.y,tx,ty)) { tx=x+sx*.4; ty=y+sy*.4; if (!dry(m.x,m.y,tx,ty)) continue; }
                // Those before go first.
                const double ahead=((m.x-cx)*std::sin(a)+(m.y-cy)*std::cos(a))/std::max(1.,g.room); send(m,tx,ty,fast,std::max(0.,(fast ? .5 : 2.5)*(1-ahead)*.5+h.roll()*(fast ? .5 : 2))); (void)ways; }
            g.goalX=x; g.goalY=y; g.face=a; return true; }
        return false;
    }
    template<class Flock, class Can, class Dry> static void next(Flock& h, int band, const Can& ways, const Dry& dry, double light) {
        Band& g=h.bands[band]; const Mood was=g.mood; const auto of=[&](Mood m, double left) { g.mood=m; g.left=left; };
        const auto first=std::find_if(h.all.begin(),h.all.end(),[&](const auto& m) { return m.own.band==band; }); const Ways k=ways(*first);
        if (was==Mood::Alarm) { if (k.guards) { brace(h,band); of(Mood::Feed,18+15*h.roll()); return; } if (lead(h,band,std::min(65.,most(h,g)+(h.tight ? 0 : 38)),g.fear+planet::kPi,1.6,true,ways,dry)) of(Mood::Flee,16+6*h.roll()); else of(Mood::Feed,15+15*h.roll()); return; }
        if (was!=Mood::Feed && !(was==Mood::Flee && std::hypot(g.goalX,g.goalY)>most(h,g))) { if (was==Mood::Rest) for (auto& m:h.all) if (m.own.band==band && m.act==Deed::Lie) m.left=std::min(m.left,8*h.roll()); of(Mood::Feed,14+20*h.roll()); return; }
        // Back from where it ran to.
        if (std::hypot(g.goalX,g.goalY)>most(h,g)) { const double l=std::hypot(g.goalX,g.goalY); if (lead(h,band,l*.8,std::atan2(-g.goalX,-g.goalY),.5,false,ways,dry)) { of(Mood::March,30+15*h.roll()); return; } }
        if (band==0 && k.hunts && h.bands[1].count && h.roll()<.75) { of(Mood::Stalk,40); int n=0; for (auto& m:h.all) if (m.own.band==0 && !m.own.calf && m.own.role==Role::None && n<3) { ++n; m.own.role=Role::Hunts; m.own.spent=0; m.own.mate=quarry(h,m); m.own.task=true; m.own.fast=false; m.own.wait=h.roll()*3; m.own.haste=1; } if (n) return; }
        const double idle=k.folk ? 0 : light<.03 ? .45 : light>.85 ? .28 : k.hunts ? .22 : .08, frightened=(k.run>0 || k.guards) && !k.hunts && !k.folk && band==0 && (!h.tight || most(h,g)>16) ? .30 : 0; const double r=h.roll();
        if (r<idle) { of(Mood::Rest,45+40*h.roll()); for (auto& m:h.all) if (m.own.band==band && m.own.role==Role::None) m.left=std::min(m.left,12*h.roll()); return; }
        if (r<idle+frightened) { of(Mood::Alarm,2+1.4*h.roll()); g.fear=h.roll()*2*planet::kPi; for (auto& m:h.all) if (m.own.band==band && m.own.role==Role::None && m.blend>=1 && m.act!=Deed::Lie && !m.own.task) go(m,Deed::Alert,4); return; }
        const double far=std::clamp(most(h,g)*1.2,8.,k.hunts ? 60. : 48.); if (lead(h,band,far*(.6+.4*h.roll()),g.face,2.4,false,ways,dry)) { of(Mood::March,18+far/std::max(.3,k.speed)*.8); return; }
        of(Mood::Feed,12+18*h.roll());
    }

    // ---- who keeps watch, whose young it is, who yields
    /// GIVEN(watch): one alone with nobody to rely on has its head up half of the time; in a herd each looks up the less the more there are, so that at any moment somebody of them sees as much (Pulliam 1973). By the hunters of its land.
    static constexpr double kWatch=.5;
    /// Share of its time a grown animal of this band looks out for hunters. A hunter has nobody to look out for.
    template<class Flock, class One> static double watch(const Flock& h, const One& m, const Ways& k) { if (k.hunts || k.folk || m.own.calf || (k.run<=0 && !k.guards)) return 0; int n=0; for (const auto& p:h.all) n+=!p.own.calf && p.own.band==m.own.band; return 1-std::pow(1-kWatch,1./std::max(1,n)); }
    /// While the others lie one of them stays up.
    template<class Flock, class One> static bool wakes(const Flock& h, const One& m, const Ways& k) { if (watch(h,m,k)<=0) return false; int down=0; for (const auto& p:h.all) if (&p!=&m && !p.own.calf && p.own.band==m.own.band) { if (p.act!=Deed::Lie) return false; ++down; } return down>0; }
    /// Ground is worth holding for whoever can go round it: whose way of a day is as long as its range is wide (Mitani & Rodman 1979). Way of a day: .875 kg^.22 km, of hunters 3.87 (Garland 1983); range: .002 g^1.02 ha, of hunters .11 g^1.36 (Harestad & Bunnell 1979).
    static bool holds(double kg, bool hunts) { if (kg<=0) return false; const double day=(hunts ? 3.87 : .875)*std::pow(kg,.22), ha=(hunts ? .11 : .002)*std::pow(kg*1000,hunts ? 1.36 : 1.02); return day>=2*std::sqrt(ha*.01/planet::kPi); }
    /// The young keep by the side of a grown one: they walk when it has gone too far, run at its flank when it flees, lie down where it lies. It comes when they call from afar, and cleans them while they are near.
    template<class Flock, class Can, class Dry> static void follows(Flock& h, int i, const Ways& k, const Can& ways, const Dry& dry) {
        auto& m=h.all[std::size_t(i)]; auto& o=m.own; if (k.wheel.as!=Rolling::As::None || k.folk) return;
        if (o.dam<0 || o.dam>=int(h.all.size()) || h.all[std::size_t(o.dam)].own.calf || h.all[std::size_t(o.dam)].kind!=m.kind || h.all[std::size_t(o.dam)].own.band!=o.band) { o.dam=-1; double best=1e30; for (std::size_t j=0;j<h.all.size();++j) { const auto& p=h.all[j]; if (p.own.calf || p.kind!=m.kind || p.own.band!=o.band) continue; const double d=std::hypot(p.x-m.x,p.y-m.y); if (d<best) { best=d; o.dam=int(j); } } }
        if (o.dam<0) return; auto& d=h.all[std::size_t(o.dam)]; const double l=std::max(between(ways,m,d),.6*k.length), off=std::hypot(d.x-m.x,d.y-m.y); const Mood mood=h.bands[o.band].mood; const bool flees=mood==Mood::Flee, idle=!strides(d.act) && d.own.role==Role::None && !d.own.task && d.blend>=1;
        if (o.cry!=o.heard) { o.heard=o.cry; if (idle && off>2*l && dry(d.x,d.y,m.x,m.y)) { const double q=1-1.3*l/off; send(d,d.x+(m.x-d.x)*q,d.y+(m.y-d.y)*q,off>8*l && k.run>0,.3); return; } }
        if (o.role!=Role::None || m.blend<1) return;
        // Beside her, or beside where she goes; the side it is on already first.
        const bool goes=d.own.task && strides(d.act); const double to=goes ? std::atan2(d.toX-d.x,d.toY-d.y) : d.yaw, own=(m.x-d.x)*std::cos(to)-(m.y-d.y)*std::sin(to)>=0 ? 1 : -1, x0=goes ? d.toX : d.x, y0=goes ? d.toY : d.y;
        if (goes ? o.task || off<1.5*l : off>2.2*l) { for (const double side:{own,-own}) { const double x=x0+std::cos(to)*side*1.25*l-std::sin(to)*.3*l, y=y0-std::sin(to)*side*1.25*l-std::cos(to)*.3*l; if (!clear(h,m,x,y,ways) || !dry(m.x,m.y,x,y)) continue; if (strides(m.act) && o.task) { m.toX=x; m.toY=y; } else if (m.act!=Deed::Guard) send(m,x,y,k.run>0 && (flees || off>7*l),.3*h.roll()); break; } return; }
        if (off<1.8*l && !strides(m.act) && !o.task) { if (d.act==Deed::Lie && m.act!=Deed::Lie && k.lies && h.roll()<.4) go(m,Deed::Lie,10+15*h.roll()); else if (idle && (d.act==Deed::Graze || d.act==Deed::Look || d.act==Deed::Stand) && h.roll()<.05) eases(h,d,Deed::Groom,3+3*h.roll(),ways); }
    }
    /// It keeps its eyes on the other and shows what it has.
    template<class Flock, class One, class Can> static void stares(Flock& h, One& m, double dt, const Can& ways) {
        auto& o=m.own; o.faces-=dt; if (o.facing<0 || o.facing>=int(h.all.size()) || strides(m.act) || o.role!=Role::None || o.task) { o.faces=0; return; } const auto& p=h.all[std::size_t(o.facing)]; const double off=turned(std::atan2(p.x-m.x,p.y-m.y)-m.yaw); if (m.blend>=1) turns(h,m,std::clamp(off,-.9*dt,.9*dt),ways);
        if (std::fabs(off)<.25 && m.act==Deed::Alert && m.blend>=1 && ways(m).threat) go(m,Deed::Threat,o.faces); }
    /// Nobody fights whom he sees to be stronger (Enquist & Leimar 1983). The larger one shows itself and the smaller one goes: out of the way, or off the ground of whoever holds it. False: neither sees a difference, and strength has to be tried.
    // GIVEN(match): a tenth of the weight is seen; by the eye and by how much a posture hides.
    template<class Flock, class Can, class Dry> static bool yields(Flock& h, int a, int b, const Can& ways, const Dry& dry) {
        auto *big=&h.all[std::size_t(a)], *less=&h.all[std::size_t(b)]; int of=b; if (less->size>big->size) { std::swap(big,less); of=a; } if (std::pow(double(big->size)/less->size,3)<1.1) return false;
        const Ways k=ways(*less); big->own.facing=of; big->own.faces=4+2*h.roll(); go(*big,Deed::Alert,big->own.faces); const double away=std::atan2(less->x-big->x,less->y-big->y), far=k.length*(holds(k.kg,k.hunts) ? 7+4*h.roll() : 3+2*h.roll());
        for (int i=0;i<4;++i) { const double q=away+(h.roll()-.5)*(.6+.5*i), x=less->x+std::sin(q)*far*(1-.2*i), y=less->y+std::cos(q)*far*(1-.2*i); if (std::hypot(x,y)<h.reach+k.length*3 && clear(h,*less,x,y,ways) && dry(less->x,less->y,x,y)) { send(*less,x,y,false,1+1.5*h.roll()); return true; } } eases(h,*less,Deed::Graze,3,ways); return true; }

    // ---- two together
    template<class Flock, class Can, class Dry> static void spark(Flock& h, int band, const Can& ways, const Dry& dry) {
        Band& g=h.bands[band]; g.spark=6+10*h.roll(); if (g.mood==Mood::Alarm || g.mood==Mood::Flee || g.mood==Mood::Stalk || g.mood==Mood::Chase) return; (void)dry;
        const auto open=[&](const auto& m) { return m.own.band==band && m.own.role==Role::None && !m.own.task && m.blend>=1 && m.act!=Deed::Lie && m.act!=Deed::Guard; };
        const int n=int(h.all.size()); int a=-1, b=-1; double best=1e9; const bool play=h.roll()<.6;
        // Play is for the young, and for the grown now and then; strength is tried by the grown of one kind.
        for (int i=0;i<n;++i) for (int j=0;j<i;++j) { const auto &p=h.all[std::size_t(i)], &q=h.all[std::size_t(j)]; if (p.kind!=q.kind || !open(p) || !open(q)) continue; const Ways k=ways(p); if (k.wheel.as!=Rolling::As::None) continue; const double l=std::hypot(p.x-q.x,p.y-q.y)/k.length, near=gap(ways,p,q)/k.length; const int calves=p.own.calf+q.own.calf;
            if (play ? k.run<=0 || l>9 : k.hunts || k.folk || calves || l>near+4.5 || l<near || stony(h,p.x,p.y,q.x,q.y,half(k,p)*1.3,step(k.tall)*p.size,k.length*.5)) continue; const double score=l*(.6+.8*h.roll())+(play ? (2-calves)*5 : 0); if (score<best) { best=score; a=i; b=j; } }
        if (a<0 || (!play && yields(h,a,b,ways,dry))) return;
        auto &p=h.all[std::size_t(a)], &q=h.all[std::size_t(b)]; const Role first=play ? Role::Leads : Role::Spars, second=play ? Role::Chases : Role::Spars; const double long_=play ? 9+9*h.roll() : 18+8*h.roll();
        for (auto* m:{&p,&q}) { m->own.role=m==&p ? first : second; m->own.mate=m==&p ? b : a; m->own.spent=-long_; m->own.task=true; m->own.fast=play; m->own.wait=m==&p ? 0 : .5; m->own.haste=play ? (m==&p ? .92 : .86) : 1; m->toX=m->x; m->toY=m->y; }
        if (play) leads(h,p,ways,dry); else { const double x=(p.x+q.x)/2, y=(p.y+q.y)/2, d=std::hypot(p.x-q.x,p.y-q.y), half=gap(ways,p,q)*.5; for (auto* m:{&p,&q}) { m->toX=x+(m->x-x)/d*half; m->toY=y+(m->y-y)/d*half; } }
    }
    /// Metres between the places of two who fight: as far as both heads reach, or both with their heads low.
    template<class Can, class One> static double gap(const Can& ways, const One& a, const One& b, bool low=false) { const Ways p=ways(a), q=ways(b); const auto of=[&](const Ways& w) { return !w.room ? w.length*.5 : double(low ? w.room->butt : w.room->fore); }; return of(p)*a.size+of(q)*b.size+kClose*p.length; }
    /// Whether one of a pair may be moved there, for all but the other.
    template<class Flock, class One, class Can> static bool others(const Flock& h, const One& m, const One& mate, double x, double y, const Can& ways) {
        const Stand now=stands(ways,m); Stand then=now; then.x=x; then.y=y; const double hand=kHand*ways(m).length; const auto shut=[&](const Stand& p) { const double off=apart(then,p,hand); return off<hand && off<apart(now,p)-1e-7; };
        for (const auto& p:h.all) if (&p!=&m && &p!=&mate && !past(p.x-x,p.y-y,m.own.around+p.own.around+hand) && shut(stands(ways,p))) return false;
        return std::none_of(h.others.begin(),h.others.end(),shut) && passes(h,now,then,ways(m));
    }
    /// The next turn of a race round the herd.
    template<class Flock, class One, class Can, class Dry> static void leads(Flock& h, One& m, const Can& ways, const Dry& dry) {
        const Band& g=h.bands[m.own.band]; const double l=ways(m).length, r=std::min(g.room+2.2*l,h.tight ? h.reach+l : 1e9), a=std::atan2(m.x-g.goalX,m.y-g.goalY), way=std::sin(m.yaw-a)>=0 ? 1 : -1;
        for (double step:{.8,1.4,-.9}) { const double b=a+way*step, x=g.goalX+std::sin(b)*r, y=g.goalY+std::cos(b)*r; if (dry(m.x,m.y,x,y)) { m.toX=x; m.toY=y; return; } } m.own.spent=0;
    }
    template<class Flock, class One, class Can, class Dry> static void pair(Flock& h, One& m, const Ways& k, double dt, const Can& ways, const Dry& dry) {
        auto& o=m.own; if (o.role==Role::Hunts) return; auto& p=h.all[std::size_t(o.mate)]; const double dx=p.x-m.x, dy=p.y-m.y, off=std::hypot(dx,dy); o.spent+=dt;
        const auto over=[&] { for (auto* q:{&m,&p}) { q->own.role=Role::None; q->own.task=false; q->own.mate=-1; q->own.haste=1; } };
        if (o.role==Role::Leads) { if (o.spent>=0) { over(); return; } if (std::hypot(m.toX-m.x,m.toY-m.y)<k.length*1.6) leads(h,m,ways,dry); return; }
        if (o.role==Role::Chases) { if (o.spent>=0) { over(); return; } m.toX=p.x-std::sin(p.yaw)*k.length; m.toY=p.y-std::cos(p.yaw)*k.length;
            if (off<k.length*1.15 && o.spent>-6 && o.wait<=0 && p.own.role==Role::Leads) { o.role=Role::Leads; p.own.role=Role::Chases; p.own.wait=.6; std::swap(o.haste,p.own.haste); leads(h,m,ways,dry); } return; }        // caught: now the other way about
        // Head to head: they turn to one another where they stand, roar in turn, meet with their heads low and push, and one of them has enough.
        const double full=gap(ways,m,p), want=std::atan2(dx,dy), off_=turned(want-m.yaw); if (!strides(m.act)) turns(h,m,std::clamp(off_,-.9*dt,.9*dt),ways); else if (off<full*1.3) { m.toX=p.x; m.toY=p.y; }       // on its way live() turns it, and only that
        if (m.act==Deed::Walk && m.blend>=1 && off<full*1.06+(k.speed*m.beat*std::sqrt(double(m.size))+ways(p).speed*p.beat*std::sqrt(double(p.size)))*.45) { o.task=false; go(m,Deed::Alert,60); }
        if (!o.task && m.act!=Deed::Spar && m.blend>=1 && std::fabs(off_)<.12 && off<full*1.45) go(m,Deed::Spar,60);
        if (m.act==Deed::Spar && p.act==Deed::Spar && &m<&p && std::min(m.blend,p.blend)>=1) {
            // One round: the first roars, they push, the second roars, they push.
            const double roars=std::clamp(.45+.42*std::sqrt(k.length),.45,2.2)+.25, meets=.8+.25*std::sqrt(k.length), round=2*(roars+meets), t=std::fmod(o.spent+round*100,round), before=std::fmod(o.spent-dt+round*100,round); const bool second=t>=roars+meets; const double u=second ? t-roars-meets : t, v=before>=roars+meets ? before-roars-meets : before;
            One &loud=second ? p : m, &still=second ? m : p; const bool begins=v>u || o.cry+p.own.cry==0; if (begins && o.spent<-1) call(loud,ways(loud),1); if (v<roars && u>=roars && !begins && o.spent<-1) { call(m,ways(m),.35f); call(p,ways(p),.3f); }
            const double near=gap(ways,m,p,true), spare=std::clamp((off-near)/std::max(full-near,1e-6),0.,1.); const auto to=[&](One& q, double low) { low=std::max(low,1-spare); q.own.butts=std::max(1-spare,q.own.butts+std::clamp(low-q.own.butts,-3*dt,3*dt)); }; to(loud,u<roars-.3 ? 0 : 1); to(still,u<roars-.3 ? .45 : 1);
            // Their heads never meet nearer than the longest reach of both: back a little for the roar, close for the push.
            const double close=u<roars-.2 || o.spent>-1 ? full+k.length*.05 : near+k.length*.004, move=std::clamp(close-off,-.16*k.length*dt,.16*k.length*dt)*.5, push=std::cos(-o.spent*1.4)*k.length*.09*dt*(u>=roars ? 1 : .3), nx=dx/off, ny=dy/off;
            const double ax=m.x-nx*move+nx*push, ay=m.y-ny*move+ny*push, bx=p.x+nx*move+nx*push, by=p.y+ny*move+ny*push; if (others(h,m,p,ax,ay,ways) && others(h,p,m,bx,by,ways)) { m.x=ax; m.y=ay; p.x=bx; p.y=by; }
        }
        if (o.spent<0 || (o.spent<4 && m.act==Deed::Spar && p.act==Deed::Spar && off<full)) return;       // they part before one turns away
        const bool fought=m.act==Deed::Spar && p.act==Deed::Spar; over(); auto &lost=h.roll()<.5 ? m : p, &won=&lost==&m ? p : m; go(won,Deed::Alert,2+3*h.roll()); if (fought) call(won,ways(won),1); if (!fought) { eases(h,lost,Deed::Look,2+2*h.roll(),ways); return; }
        const double a=lost.yaw+planet::kPi+(h.roll()-.5), l=k.length*(3+2*h.roll()), x=lost.x+std::sin(a)*l, y=lost.y+std::cos(a)*l; if (std::hypot(x,y)<h.reach+k.length*3 && dry(lost.x,lost.y,x,y)) send(lost,x,y,h.roll()<.6,0); else eases(h,lost,Deed::Look,2,ways);
    }

    // ---- the hunt: it never ends with a kill
    template<class Flock, class One> static int quarry(const Flock& h, const One& m) { int best=-1; double d=1e9; for (std::size_t i=0;i<h.all.size();++i) if (const auto& p=h.all[i];p.own.band==1) if (const double l=std::hypot(p.x-m.x,p.y-m.y);l<d) { d=l; best=int(i); } return best; }
    template<class Flock, class Can, class Dry> static void hunt(Flock& h, const Can& ways, const Dry& dry) {
        Band &g=h.bands[0], &r=h.bands[1]; double near=1e9; bool caught=false; int n=0; double hx=0, hy=0, fast=0;
        for (auto& m:h.all) if (m.own.role==Role::Hunts) { const auto& p=h.all[std::size_t(m.own.mate)]; const double off=std::hypot(p.x-m.x,p.y-m.y), l=ways(m).length; near=std::min(near,off/l); caught|=off<between(ways,m,p)*1.5; m.toX=p.x; m.toY=p.y; hx+=m.x; hy+=m.y; ++n; fast=std::max(fast,ways(m).run); if (!dry(m.x,m.y,m.x+std::sin(m.yaw)*l*3,m.y+std::cos(m.yaw)*l*3)) caught=true; }
        const auto over=[&] { for (auto& m:h.all) if (m.own.role==Role::Hunts) { m.own.role=Role::None; m.own.mate=-1; m.own.task=false; m.own.haste=1; if (m.blend>=1) go(m,Deed::Stand,1.5+2.5*h.roll()); else m.left=0; } g.mood=Mood::March; g.left=20+15*h.roll(); };
        if (!n) { g.mood=Mood::Feed; g.left=10; return; }
        const double begins=std::max(5.5,14/std::max(.5,ways(h.all[0]).length));
        if (g.mood==Mood::Stalk) {
            if (near>begins && g.left>1) return;
            if (near>begins*2.5) { over(); return; }
            // The game has seen them.
            hx/=n; hy/=n; g.mood=Mood::Chase; g.left=6+3*h.roll(); const double away=std::atan2(r.goalX-hx,r.goalY-hy); for (auto& m:h.all) if (m.own.role==Role::Hunts) { m.own.fast=true; m.own.haste=1.08; call(m,ways(m),1); if (m.blend>=1) set(m,ways(m)); }
            if (std::any_of(h.all.begin(),h.all.end(),[&](const auto& m) { return m.own.band==1 && ways(m).guards; })) { brace(h,1); r.mood=Mood::Feed; r.left=22; return; }
            if (lead(h,1,75,away,1.2,true,ways,dry) || lead(h,1,55,away,4,true,ways,dry)) { r.mood=Mood::Flee; r.left=16; for (auto& m:h.all) if (m.own.band==1) { const double own=std::max(.1,ways(m).run); m.own.wait*=.6; m.own.haste=std::clamp(fast*1.14/own,1.05,1.7); } } else over();
            return;
        }
        if (caught || g.left<.5) over();
    }
};

} // namespace genesis::world
