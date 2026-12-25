#pragma once
// What the animals of a herd do with their time. A herd has a mood: it feeds step by step, moves on, takes fright and runs, rests; some hunt.
// Meanwhile the young chase one another and the grown ones try their strength. Nobody is told about the camera, and no kind is known by name:
// everything follows from what a kind can do (its run, whether it lies down, whether it hunts, whether it is armed and need not run), from the light of the hour and from the dice.
// No renderer: Fauna.h keeps the herds, fauna_check.cpp runs these rules without a window.
#include "Beast.h"
#include <algorithm>
#include <cmath>

namespace genesis::world {

struct Habits {
    enum class Mood : std::uint8_t { Feed, March, Alarm, Flee, Rest, Stalk, Chase };
    enum class Role : std::uint8_t { None, Leads, Chases, Spars, Hunts };
    /// What a kind can do. run: metres a second, 0: it only walks.
    struct Ways { double speed=1, run=0, stride=1, runStride=1, length=1; bool hunts=false, lies=false, folk=false, guards=false; };
    /// Of one animal, beside its place and pose.
    struct Own { int band=0, mate=-1; Role role=Role::None; bool task=false, fast=false, calf=false; double wait=0, haste=1, spent=0; };
    /// Animals that keep together: a herd is one, the game a pack is after is another.
    struct Band { double goalX=0, goalY=0, room=0, face=0, left=20, spark=8, fear=0; Mood mood=Mood::Feed; int count=0; };

    /// One herd (Flock of Fauna.h) for dt seconds. ways(m): of an animal; dry(x,y,x,y): whether one may go from there to there; light: of a clear noon.
    template<class Flock, class Can, class Dry> static void live(Flock& h, double dt, const Can& ways, const Dry& dry, double light) {
        if (!h.awake) { h.awake=true; for (auto& b:h.bands) { b.left=6+9*h.roll(); b.spark=3+6*h.roll(); } }       // something goes on soon after one comes
        for (int b=0;b<2;++b) { auto& g=h.bands[b]; if (!g.count) continue; g.left-=dt; if (g.left<0) next(h,b,ways,dry,light); if ((g.spark-=dt)<0) spark(h,b,ways,dry); }
        if (h.bands[0].mood==Mood::Stalk || h.bands[0].mood==Mood::Chase) hunt(h,ways,dry);
        for (std::size_t i=0;i<h.all.size();++i) { auto& m=h.all[i]; const Ways k=ways(m); auto& o=m.own; auto& g=h.bands[o.band];
            m.left-=dt; m.blend=std::min(1.0,m.blend+dt/change(m.was,m.act)); if (o.wait>0) o.wait-=dt; if (o.role!=Role::None) pair(h,m,k,dt,ways,dry);
            if (strides(m.act)) {
                const double dx=m.toX-m.x, dy=m.toY-m.y, off=std::hypot(dx,dy); double want=std::atan2(dx,dy); bool shut=false;
                for (const auto& p:h.all) if (&p!=&m) { const double x=m.x-p.x, y=m.y-p.y, l=std::hypot(x,y), len=between(ways,m,p), room=len*.7*(m.size+p.size)*(m.act==Deed::Run ? 1.25 : 1); if (l<room && x*std::sin(m.yaw)+y*std::cos(m.yaw)<0 && !(o.mate>=0 && &h.all[std::size_t(o.mate)]==&p && o.role==Role::Spars)) { want+=(x*std::cos(m.yaw)-y*std::sin(m.yaw)<0 ? -1.6 : 1.6)*(1-l/room); shut|=l<len*1.05; } }
                const double rate=m.act==Deed::Run ? 1.5 : m.act==Deed::Forage ? .45 : o.task ? .8 : .55; m.yaw+=std::clamp(turned(want-m.yaw),-rate*dt,rate*dt);
                if (m.blend>=1) {
                    const bool there=off<k.length*(m.act==Deed::Run ? 1.1 : .5);
                    if (m.act==Deed::Run && there && o.role!=Role::Chases && o.role!=Role::Leads) { o.task=false; go(m,h.roll()<.7 ? Deed::Alert : Deed::Look,2+4*h.roll()); }
                    else if ((there && o.role==Role::None) || m.left<0 || (shut && m.act!=Deed::Run)) { if (there || m.left<0) o.task=false; o.role==Role::None && !shut ? settle(h,m,k) : go(m,Deed::Look,1+2*h.roll()); }
                }
            } else if (o.task && o.wait<=0 && m.blend>=1) { if (m.act==Deed::Lie) go(m,Deed::Alert,.4); else if (o.role!=Role::Spars || m.act!=Deed::Spar) set(m,k); }
            else if (m.left<0 && m.blend>=1 && o.role==Role::None) after(h,g,m,k,ways,dry);
            // The pace follows the pose, so no foot slides while the pose changes.
            const double w=m.blend*m.blend*(3-2*m.blend); double way=0, turns=0; const double own=std::sqrt(double(m.size))*m.beat;
            for (const auto& [d,much]:{std::pair{m.act,w},std::pair{m.was,1-w}}) { if (!strides(d)) continue; const bool runs=d==Deed::Run && k.run>0; const double v=(runs ? k.run*o.haste : d==Deed::Forage ? k.speed*.55 : k.speed*(o.task ? 1.12 : 1))*own*much; way+=v; turns+=v/((runs ? k.runStride : k.stride)*m.size); }
            way*=dt; const double x=m.x+std::sin(m.yaw)*way, y=m.y+std::cos(m.yaw)*way;
            // Before somebody in its way it halts: never one body in another.
            if (way>0 && std::any_of(h.all.begin(),h.all.end(),[&](const auto& p) { const double l=std::hypot(p.x-x,p.y-y); return &p!=&m && l<between(ways,m,p)*.5 && l<std::hypot(p.x-m.x,p.y-m.y); })) { if (strides(m.act) && m.blend>=1) go(m,Deed::Look,.5+1.5*h.roll()); continue; }
            m.x=x; m.y=y; m.phase+=turns*dt;
        }
    }

private:
    static double turned(double a) { return std::atan2(std::sin(a),std::cos(a)); }
    /// Seconds from one pose to another.
    static double change(Deed was, Deed act) { if (act==Deed::Guard) return .7; if (was==Deed::Guard) return 1.8; if (was==Deed::Lie || act==Deed::Lie) return 2.4; if (was==Deed::Shake || act==Deed::Shake) return .35; if (act==Deed::Run || was==Deed::Run) return .6; const auto low=[](Deed d) { return d==Deed::Graze || d==Deed::Forage; }; return low(was)!=low(act) ? 1.2 : .8; }
    template<class One> static void go(One& m, Deed d, double left) { if (d!=m.act) { m.was=m.act; m.act=d; m.blend=0; } m.left=left; }
    template<class Can, class One> static double between(const Can& ways, const One& a, const One& b) { return a.kind==b.kind ? ways(a).length : (ways(a).length+ways(b).length)/2; }
    /// Those with a shell or quills stay where they are when somebody hungry comes.
    template<class Flock> static void brace(Flock& h, int band) { for (auto& m:h.all) if (m.own.band==band && m.own.role==Role::None) { m.own.task=false; if (m.blend<1 && !strides(m.act)) m.blend=1; go(m,Deed::Guard,8+8*h.roll()); } }
    template<class One> static void set(One& m, const Ways& k) { go(m,m.own.fast && k.run>0 ? Deed::Run : Deed::Walk,m.own.fast ? 30 : 70); }
    /// Sends one somewhere, after so many seconds.
    template<class One> static void send(One& m, double x, double y, bool fast, double wait) { m.toX=x; m.toY=y; m.own.task=true; m.own.fast=fast; m.own.wait=wait; m.own.haste=m.own.calf ? 1.22 : 1; }
    template<class Flock> static double most(const Flock& h, const Band& g) { return std::max(5.0,h.reach-g.room); }

    /// What one does where it has come to.
    template<class Flock, class One> static void settle(Flock& h, One& m, const Ways& k) {
        const Band& g=h.bands[m.own.band]; const double r=h.roll();
        if (k.folk) { r<.30 ? go(m,Deed::Graze,3+5*h.roll()) : go(m,r<.65 ? Deed::Look : r<.85 ? Deed::Alert : Deed::Stand,2+4*h.roll()); return; }       // they gather, look round, listen
        if (g.mood==Mood::Rest && k.lies && r<(k.hunts ? .75 : .55)) { go(m,Deed::Lie,20+45*h.roll()); return; }
        if (k.hunts) { if (r<.26 && k.lies) go(m,Deed::Lie,14+22*h.roll()); else if (r<.46) go(m,Deed::Groom,3+4*h.roll()); else if (r<.56) go(m,Deed::Shake,1+.6*h.roll()); else go(m,r<.78 ? Deed::Alert : Deed::Look,1.5+3*h.roll()); return; }
        if (r<.70) go(m,Deed::Graze,3+6*h.roll()); else if (r<.80) go(m,Deed::Look,1.5+2.5*h.roll()); else if (r<.86) go(m,Deed::Alert,1.5+2.5*h.roll()); else if (r<.92) go(m,Deed::Shake,1+.6*h.roll()); else if (r<.97) go(m,Deed::Groom,3+4*h.roll()); else go(m,Deed::Stand,1.5+2*h.roll());
    }
    /// And what comes after it.
    template<class Flock, class One, class Can, class Dry> static void after(Flock& h, Band& g, One& m, const Ways& k, const Can& ways, const Dry& dry) {
        const double off=std::hypot(m.x-g.goalX,m.y-g.goalY), r=h.roll();
        if (m.act==Deed::Lie && g.mood==Mood::Rest && r<.6) { m.left=15+20*h.roll(); return; }
        if (off>g.room*1.3 || r<(k.folk ? .60 : k.hunts ? .62 : .24)) { if (path(h,g,m,ways,dry)) { go(m,Deed::Walk,45); return; } }
        else if (!k.hunts && !k.folk && r<.72) {       // a few steps on with the muzzle in the grass
            for (int i=0;i<3;++i) { const double a=m.yaw+(h.roll()-.5)*1.5, l=std::max(1.2,k.length)*(1.1+1.3*h.roll()), x=m.x+std::sin(a)*l, y=m.y+std::cos(a)*l; if (std::hypot(x-g.goalX,y-g.goalY)>g.room*1.3 || !clear(h,m,x,y,ways) || !dry(m.x,m.y,x,y)) continue; m.toX=x; m.toY=y; go(m,Deed::Forage,14); return; } }
        settle(h,m,k);
    }
    template<class Flock, class One, class Can> static bool clear(const Flock& h, const One& m, double x, double y, const Can& ways) {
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

    // ---- two together
    template<class Flock, class Can, class Dry> static void spark(Flock& h, int band, const Can& ways, const Dry& dry) {
        Band& g=h.bands[band]; g.spark=6+10*h.roll(); if (g.mood==Mood::Alarm || g.mood==Mood::Flee || g.mood==Mood::Stalk || g.mood==Mood::Chase) return; (void)dry;
        const auto open=[&](const auto& m) { return m.own.band==band && m.own.role==Role::None && !m.own.task && m.blend>=1 && m.act!=Deed::Lie && m.act!=Deed::Guard; };
        const int n=int(h.all.size()); int a=-1, b=-1; double best=1e9; const bool play=h.roll()<.6;
        // Play is for the young, and for the grown now and then; strength is tried by the grown of one kind.
        for (int i=0;i<n;++i) for (int j=0;j<i;++j) { const auto &p=h.all[std::size_t(i)], &q=h.all[std::size_t(j)]; if (p.kind!=q.kind || !open(p) || !open(q)) continue; const Ways k=ways(p); const double l=std::hypot(p.x-q.x,p.y-q.y)/k.length; const int calves=p.own.calf+q.own.calf;
            if (play ? k.run<=0 || l>9 : k.hunts || k.folk || calves || l>6 || l<1.2) continue; const double score=l*(.6+.8*h.roll())+(play ? (2-calves)*5 : 0); if (score<best) { best=score; a=i; b=j; } }
        if (a<0) return;
        auto &p=h.all[std::size_t(a)], &q=h.all[std::size_t(b)]; const Role first=play ? Role::Leads : Role::Spars, second=play ? Role::Chases : Role::Spars; const double long_=play ? 9+9*h.roll() : 18+8*h.roll();
        for (auto* m:{&p,&q}) { m->own.role=m==&p ? first : second; m->own.mate=m==&p ? b : a; m->own.spent=-long_; m->own.task=true; m->own.fast=play; m->own.wait=m==&p ? 0 : .5; m->own.haste=play ? (m==&p ? .92 : .86) : 1; m->toX=m->x; m->toY=m->y; }
        if (play) leads(h,p,ways,dry); else { const double x=(p.x+q.x)/2, y=(p.y+q.y)/2, d=std::hypot(p.x-q.x,p.y-q.y), gap=ways(p).length*(p.size+q.size)*.5*.98; for (auto* m:{&p,&q}) { m->toX=x+(m->x-x)/d*gap; m->toY=y+(m->y-y)/d*gap; } }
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
        if (o.role==Role::Chases) { m.toX=p.x-std::sin(p.yaw)*k.length; m.toY=p.y-std::cos(p.yaw)*k.length;
            if (off<k.length*1.15 && o.spent>-6 && p.own.role==Role::Leads) { o.role=Role::Leads; p.own.role=Role::Chases; p.own.wait=.6; std::swap(o.haste,p.own.haste); leads(h,m,ways,dry); } return; }        // caught: now the other way about
        // Head to head: they turn to one another where they stand, push, and one of them has enough.
        const double gap=k.length*(m.size+p.size)*.5, want=std::atan2(dx,dy); if (m.act!=Deed::Walk || off<gap*1.5) m.yaw+=std::clamp(turned(want-m.yaw),-.9*dt,.9*dt);
        if (m.act==Deed::Walk && m.blend>=1 && off<gap*1.18) { o.task=false; go(m,Deed::Alert,60); }
        if (!o.task && m.act!=Deed::Spar && m.blend>=1 && std::fabs(turned(want-m.yaw))<.35 && off<gap*1.5) go(m,Deed::Spar,60);
        if (m.act==Deed::Spar && p.act==Deed::Spar && &m<&p) { const double push=std::cos(-o.spent*1.4)*k.length*.09*std::min(m.blend,p.blend)*dt, x=std::sin(m.yaw)*push, y=std::cos(m.yaw)*push; m.x+=x; m.y+=y; p.x+=x; p.y+=y; }
        if (o.spent<0) return;
        const bool fought=m.act==Deed::Spar && p.act==Deed::Spar; over(); auto &lost=h.roll()<.5 ? m : p, &won=&lost==&m ? p : m; go(won,Deed::Alert,2+3*h.roll()); if (!fought) { go(lost,Deed::Look,2+2*h.roll()); return; }
        const double a=lost.yaw+planet::kPi+(h.roll()-.5), l=k.length*(3+2*h.roll()), x=lost.x+std::sin(a)*l, y=lost.y+std::cos(a)*l; if (std::hypot(x,y)<h.reach+k.length*3 && dry(lost.x,lost.y,x,y)) send(lost,x,y,h.roll()<.6,0); else go(lost,Deed::Look,2);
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
            hx/=n; hy/=n; g.mood=Mood::Chase; g.left=6+3*h.roll(); const double away=std::atan2(r.goalX-hx,r.goalY-hy); for (auto& m:h.all) if (m.own.role==Role::Hunts) { m.own.fast=true; m.own.haste=1.08; if (m.blend>=1) set(m,ways(m)); }
            if (std::any_of(h.all.begin(),h.all.end(),[&](const auto& m) { return m.own.band==1 && ways(m).guards; })) { brace(h,1); r.mood=Mood::Feed; r.left=22; return; }
            if (lead(h,1,75,away,1.2,true,ways,dry) || lead(h,1,55,away,4,true,ways,dry)) { r.mood=Mood::Flee; r.left=16; for (auto& m:h.all) if (m.own.band==1) { const double own=std::max(.1,ways(m).run); m.own.wait*=.6; m.own.haste=std::clamp(fast*1.14/own,1.05,1.7); } } else over();
            return;
        }
        if (caught || g.left<.5) over();
    }
};

} // namespace genesis::world
