#pragma once
// Cars on their way. Drive.h gives the lanes and the curves through the crossings, this gives everyone who drives there a mind of their own:
// keep behind the one in front, slow down for a bend, wait for the green, for who has the way and for room behind the crossing, stand on no zebra.
// A way through a crossing is taken by one stream at a time: whoever wants in first asks for it and holds it until the tail of the car is out.
// So two cars never drive through each other, however the streets meet. No graphics here; tests/PlanetTown.cpp drives the same cars.
#include "Town.h"
#include <array>
#include <memory>
namespace genesis::town {

class Drivers {
public:
    enum : std::uint8_t { Brake=1, Right=2, Left=4 };
    struct Pose { Vec at, ahead, up; std::uint32_t name; float length, speed, roll; std::uint8_t body, kit, way, lights; bool deck; std::uint32_t lane; };        // at: on the road under the middle of the car; deck: on a bridge
    float busy=1;                                   // share of the traffic of a day
    std::size_t most=900;
    double seconds=0;

    /// What is loaded now. Nothing happens as long as the list stays the same.
    struct Part { const void* key; Vec centre; const std::vector<Lane>* lanes; const std::vector<Run>* tracks; };
    void roads(const std::vector<Part>& parts) {
        std::uint64_t now=parts.size()+1; for (const auto& p:parts) { std::uint64_t h=std::uint64_t(reinterpret_cast<std::uintptr_t>(p.key))*0x9e3779b97f4a7c15ull^std::uint64_t(p.tracks->size()); h^=h>>31; now+=h*0xbf58476d1ce4e5b9ull; } if (now==parts_) return; parts_=now;
        std::unordered_map<std::uint32_t,int> was; was.swap(number_); std::vector<Way> old; old.swap(ways_);
        for (const auto& p:parts) for (const auto& t:*p.tracks) if (number_.emplace(t.id,int(ways_.size())).second) { Way w; w.track=t; w.fresh=!was.count(t.id); ways_.push_back(std::move(w)); }
        for (const auto& p:parts) for (const auto& l:*p.lanes) if (!(l.phase&128)) if (const auto k=number_.find(l.id); k!=number_.end()) { Bit b; b.s=l.s; b.at=p.centre+Vec{l.at[0],l.at[1],l.at[2]}; const Vec fore=planet::normalize(Vec{l.ahead[0]/127.,l.ahead[1]/127.,l.ahead[2]/127.}); b.end=b.at+fore*double(l.run); b.up=planet::normalize(Vec{l.up[0]/127.,l.up[1]/127.,l.up[2]/127.}); b.run=l.run; b.deck=l.ahead[3]!=0; ways_[std::size_t(k->second)].bits.push_back(b); }
        for (auto& w:ways_) { std::sort(w.bits.begin(),w.bits.end(),[](const Bit& a, const Bit& b) { return a.s<b.s; }); double sum=0; for (std::size_t i=0;i<w.bits.size();++i) { sum+=w.bits[i].run; if (i+1<w.bits.size()) w.bits[i].end=w.bits[i+1].at; } w.whole=!w.bits.empty() && sum>w.track.length-.2; for (std::size_t i=1;i<w.bits.size();++i) w.tight|=planet::dot(planet::normalize(w.bits[i].end-w.bits[i].at),planet::normalize(w.bits[i-1].end-w.bits[i-1].at))<.975; }
        for (std::size_t i=0;i<ways_.size();++i) { auto& w=ways_[i]; if (!w.whole) continue; const auto link=[&](const std::vector<std::uint32_t>& v, std::vector<int>& o) { for (const auto id:v) if (const auto k=number_.find(id); k!=number_.end() && ways_[std::size_t(k->second)].whole) o.push_back(k->second); }; link(w.track.next,w.next); link(w.track.cross,w.cross); w.open=(w.track.flags&Run::OpenEnd) || w.next.size()<w.track.next.size(); }
        // Over the border of two cells: the end of a lane and the beginning of the next one lie in one place.
        std::unordered_map<std::uint64_t,std::vector<int>> starts; const auto box=[](Vec p, int i, int j, int k) { const auto q=[](double v, int d) { return std::uint64_t(std::int64_t(std::floor(v/3))+d)&0x1fffff; }; return q(p.x,i)<<42|q(p.y,j)<<21|q(p.z,k); };
        for (std::size_t i=0;i<ways_.size();++i) if (ways_[i].whole && ways_[i].track.flags&Run::OpenStart) starts[box(ways_[i].bits[0].at,0,0,0)].push_back(int(i));
        for (std::size_t n=0;n<ways_.size();++n) if (auto& w=ways_[n]; w.whole && w.track.flags&Run::OpenEnd) { const Vec e=w.bits.back().end, d=planet::normalize(e-w.bits.back().at); int best=-1; double near=2.2; for (int i=-1;i<=1;++i) for (int j=-1;j<=1;++j) for (int k=-1;k<=1;++k) if (const auto s=starts.find(box(e,i,j,k)); s!=starts.end()) for (const int o:s->second) { const auto& v=ways_[std::size_t(o)]; const Vec q=v.bits[0].at-e; if (const double l=planet::length(q-v.bits[0].up*planet::dot(q,v.bits[0].up)); o!=int(n) && l<near && planet::dot(d,planet::normalize(v.bits[0].end-v.bits[0].at))>.7) near=l, best=o; } if (best>=0) { w.next.push_back(best); w.open=false; ways_[std::size_t(best)].fed=true; } }
        for (std::size_t i=0;i<ways_.size();++i) { ways_[i].live=ways_[i].whole; for (const int n:ways_[i].next) ways_[std::size_t(n)].before.push_back(int(i)); }
        // Ways that begin in one place: how far along the one a car still touches whoever took the other.
        for (auto& w:ways_) for (std::size_t a=0;a<w.next.size();++a) for (std::size_t b=a+1;b<w.next.size();++b) { auto &x=ways_[std::size_t(w.next[a])], &y=ways_[std::size_t(w.next[b])]; float until=0; bool apart=false; for (const auto& p:x.bits) { double best=1e9; for (const auto& q:y.bits) { const Vec d=q.end-q.at, e=p.end-q.at; const double t=std::clamp(planet::dot(d,e)/std::max(planet::dot(d,d),1e-9),0.,1.); best=std::min(best,planet::length(e-d*t)); } if (best>3.5) apart=true; if (best<(apart ? 2.6 : 3.5)) until=p.s+p.run; } x.beside.push_back({w.next[b],until}); y.beside.push_back({w.next[a],until}); }
        std::vector<int> dead; for (std::size_t i=0;i<ways_.size();++i) if (ways_[i].whole && !ways_[i].open && ways_[i].next.empty()) dead.push_back(int(i));       // nobody drives into a street without an end
        while (!dead.empty()) { auto& w=ways_[std::size_t(dead.back())]; dead.pop_back(); if (!w.live) continue; w.live=false; for (const int b:w.before) { auto& v=ways_[std::size_t(b)]; bool any=v.open; for (const int n:v.next) any|=ways_[std::size_t(n)].live; if (!any) dead.push_back(b); } }
        // Everybody finds their own way again.
        const auto move=[&](int i) { if (i<0) return -1; const auto k=number_.find(old[std::size_t(i)].track.id); return k==number_.end() || !ways_[std::size_t(k->second)].live ? -1 : k->second; };
        std::erase_if(cars_,[&](Car& c) { c.way=move(c.way); if (c.way<0) return true; for (auto& t:c.trail) t=move(t); std::vector<Hold> h; for (auto q:c.holds) if ((q.way=move(q.way))>=0) h.push_back(q); c.holds=h; int n=0; while (n<c.known && (c.route[std::size_t(n)]=move(c.route[std::size_t(n)]))>=0) ++n; c.known=n; if (!n) c.asked=false; return false; });
        lists(); for (const auto& c:cars_) for (const auto& h:c.holds) ++ways_[std::size_t(h.way)].held;
        want_=0; for (std::size_t i=0;i<ways_.size();++i) { const auto& w=ways_[i]; if (!w.live || w.track.flags&Run::Turn) continue; const double many=w.track.length*density(w); want_+=many; if (w.fresh) fill(int(i),many); }
        lists();
    }
    /// eye: nobody appears out of nothing where it could be seen.
    void step(double dt, Vec eye) {
        eye_=eye; dt=std::min(dt,.5); const int n=std::max(1,int(std::ceil(dt/.05))); for (int i=0;i<n;++i) { seconds+=dt/n; tick(float(dt/n)); }
        since_+=dt; if (since_>.4) { since_=0; come(); }
    }
    std::size_t size() const { return cars_.size(); }
    std::size_t lanes() const { std::size_t n=0; for (const auto& w:ways_) n+=w.live; return n; }
    template <class F> void each(F&& f) const { for (const auto& c:cars_) { Pose p; pose(c,p); f(p); } }
    /// Green, amber, red, red with amber: 0..3, for a stream of phase 0 or 1.
    static int light(double seconds, int phase) { double t=std::fmod(seconds-phase*32.,64.); if (t<0) t+=64; return t<25 ? 0 : t<28 ? 1 : t<62.5 ? 2 : 3; }
    static int body(std::uint32_t s, int kit, int way) {
        static constexpr float kShare[kKits][5]{{.40f,.57f,.74f,.76f,.92f},{.42f,.64f,.73f,.75f,.90f},{.22f,.27f,.63f,.73f,.95f},{.10f,.13f,.53f,.55f,.95f},{.22f,.60f,.80f,.81f,.90f},{.44f,.64f,.77f,.79f,.94f},{.18f,.26f,.68f,.78f,.88f},{.26f,.42f,.74f,.78f,.94f}};
        if (way>=Primary && way<=Tertiary) if (const float b=chance(s^0x1f); b<.035f) return Bus; if (way<=Tertiary && chance(s^0x2f)<.05f) return Lorry;
        const float k=chance(s); int i=0; while (i<5 && k>kShare[kit&7][i]) ++i; return i; }
private:
    struct Bit { float s=0, run=0; Vec at, end, up; bool deck=false; };
    struct Way { Run track; std::vector<Bit> bits; std::vector<int> next, cross, before, cars; std::vector<std::pair<int,float>> beside; int held=0; bool whole=false, open=false, live=false, fresh=false, fed=false, tight=false; };       // cars: whose front is here, the first one first
    struct Hold { int way; double until; };
    struct Car { std::uint32_t name=0; int way=0; float s=0, v=0, a=0, length=4, keen=1; double gone=0, waits=0, moved=-1e9; Vec drift{}; std::uint8_t body=0; bool asked=false; std::array<int,4> route{-1,-1,-1,-1}, trail{-1,-1,-1,-1}; int known=0; std::vector<Hold> holds; };
    std::vector<Way> ways_; std::vector<Car> cars_; std::unordered_map<std::uint32_t,int> number_; std::uint64_t parts_=~0ull; double want_=0, since_=0; std::uint32_t dice_=77; Vec eye_{};

    float roll() { return chance(dice_=mix(dice_+0x9e3779b9u)); }
    static double density(const Way& w) { static constexpr float k[Living+1]{0,.022f,.021f,.021f,.016f,.010f,.0035f,.004f,.0015f}; return k[std::min<int>(w.track.way,Living)]; }
    void lists() { for (auto& w:ways_) w.cars.clear(); for (std::size_t i=0;i<cars_.size();++i) ways_[std::size_t(cars_[i].way)].cars.push_back(int(i)); for (auto& w:ways_) std::sort(w.cars.begin(),w.cars.end(),[&](int a, int b) { return cars_[std::size_t(a)].s>cars_[std::size_t(b)].s; }); }
    bool put(int way, float s, float v) {
        auto& w=ways_[std::size_t(way)]; Car c; c.name=mix(dice_=mix(dice_+0x9e3779b9u)); c.body=std::uint8_t(body(c.name,w.track.kit,w.track.way)); c.length=kCars[c.body][0]; c.way=way; c.s=s; c.v=v; c.keen=.86f+.22f*chance(c.name^0x71); if (s<c.length+.5f || s>w.track.length-.5f) return false; c.v=std::min(c.v,std::sqrt(3.6f*(w.track.length-s)));
        for (std::size_t j=0;j+1<w.track.keep.size();j+=2) if (s>w.track.keep[j]-1 && s-c.length<w.track.keep[j+1]+1) return false;
        for (const int o:w.cars) { const auto& q=cars_[std::size_t(o)]; if (q.s>s ? q.s-q.length-s<4+v : s-c.length-q.s<4+q.v) return false; }
        for (const int b:w.before) for (const int o:ways_[std::size_t(b)].cars) if (s-c.length<8+cars_[std::size_t(o)].v) return false;
        for (const int n:w.next) for (const int o:ways_[std::size_t(n)].cars) if (w.track.length-s+cars_[std::size_t(o)].s-cars_[std::size_t(o)].length<4+v) return false; if (c.length>6 && straight(way)<1500) return false;
        w.cars.push_back(int(cars_.size())); std::sort(w.cars.begin(),w.cars.end(),[&](int a, int b) { return (a==int(cars_.size()) ? s : cars_[std::size_t(a)].s)>(b==int(cars_.size()) ? s : cars_[std::size_t(b)].s); }); cars_.push_back(std::move(c)); return true; }
    /// How far one can go without a narrow turn: a bus is not sent where it cannot get round.
    bool bends(const Way& v) const { return v.tight || v.track.flags&(Run::Left|Run::Right|Run::Narrow); }
    double straight(int way) const { double all=0; for (int n=0;n<200 && all<1500;++n) { const auto& w=ways_[std::size_t(way)]; if (bends(w)) return all; all+=w.track.length; if (w.open) return 1500; int to=-1; for (const int q:w.next) if (ways_[std::size_t(q)].live && !bends(ways_[std::size_t(q)])) to=q; if (to<0) return all; way=to; } return all; }
    void fill(int i, double many) { const float L=ways_[std::size_t(i)].track.length; many*=busy; int n=int(many); n+=roll()<many-n; for (int k=0;k<n*2 && n>0 && cars_.size()<most;++k) if (put(i,roll()*L,ways_[std::size_t(i)].track.speed*.6f)) --n; }
    /// New ones come in where the loaded streets end, or far away.
    void come() {
        if (ways_.empty() || double(cars_.size())>=std::min(want_*busy,double(most))) return;
        for (int k=0;k<60;++k) { const int i=int(roll()*float(ways_.size())); if (i>=int(ways_.size())) continue; const auto& w=ways_[std::size_t(i)]; if (!w.live || w.track.flags&Run::Turn || w.track.length<8 || roll()>density(w)*46) continue; const bool gate=(w.track.flags&Run::OpenStart) && !w.fed && w.before.empty(); if (!gate && planet::length(w.bits[0].at-eye_)<330) continue; if (put(i,gate ? 7.5f : roll()*w.track.length,w.track.speed*.6f)) return; }
    }
    void plan(Car& c) {
        while (c.known<int(c.route.size())) { const auto& w=ways_[std::size_t(c.known ? c.route[std::size_t(c.known-1)] : c.way)]; double sum=0; for (const int n:w.next) if (const auto& v=ways_[std::size_t(n)]; v.live) sum+=weight(v,c); if (sum<=0) return; double r=chance(mix(c.name+std::uint32_t(w.track.id)*31u))*sum; int to=-1; for (const int n:w.next) if (const auto& v=ways_[std::size_t(n)]; v.live) { to=n; if ((r-=weight(v,c))<=0) break; } c.route[std::size_t(c.known++)]=to; }
    }
    double weight(const Way& v, const Car& c) const { return (.1+density(v)*40)*(c.length>6 && bends(v) ? .0002 : v.track.flags&(Run::Left|Run::Right) ? .4 : 1); }        // what is long keeps straight on if it can
    bool ask(const Car& c, int to, float left) {
        const auto& w=ways_[std::size_t(to)]; const bool lit=w.track.flags&Run::Lit; if (lit) { const int l=light(seconds,w.track.phase); if (l>1 || (l==1 && left>c.v*c.v/7)) return false; }
        for (const int x:w.cross) if (ways_[std::size_t(x)].held>0) return false;
        const bool turns=w.track.flags&(Run::Left|Run::Right);
        for (const int x:w.cross) { const auto& o=ways_[std::size_t(x)]; if (lit && o.track.phase!=w.track.phase) continue; const bool straight=!(o.track.flags&(Run::Left|Run::Right)); if (!(o.track.rank<w.track.rank && !lit) && !(turns && straight && o.track.rank<=w.track.rank)) continue;
            for (const int b:o.before) for (const int k:ways_[std::size_t(b)].cars) { const auto& q=cars_[std::size_t(k)]; if (&q!=&c && q.known && q.route[0]==x && q.v>1.5f && (ways_[std::size_t(b)].track.length-q.s)<q.v*4.f+3) return false; if (c.waits<20) continue; break; } }
        if (w.next.empty()) return true; const auto& out=ways_[std::size_t(w.next[0])]; float room=out.cars.empty() ? 1e9f : cars_[std::size_t(out.cars.back())].s-cars_[std::size_t(out.cars.back())].length+cars_[std::size_t(out.cars.back())].v*cars_[std::size_t(out.cars.back())].v*.2f;
        for (const int k:w.cars) room-=cars_[std::size_t(k)].length+2.5f; float need=c.length+2.5f; for (std::size_t j=0;j+1<out.track.keep.size();j+=2) if (out.track.keep[j]<c.length+3) need=out.track.keep[j+1]+c.length+2.5f; return room>=need;
    }
    void tick(float dt) {
        for (auto& w:ways_) for (std::size_t n=0;n<w.cars.size();++n) { auto& c=cars_[std::size_t(w.cars[n])]; plan(c); const float L=w.track.length, left=L-c.s; float gap=1e9f, lead=0; bool first=n==0;
            if (n) { const auto& o=cars_[std::size_t(w.cars[n-1])]; gap=o.s-o.length-c.s; lead=o.v; first=o.asked || o.known==0; }
            else { float d=left; for (int k=0;k<c.known && d<90;++k) { const auto& r=ways_[std::size_t(c.route[std::size_t(k)])]; if (!r.cars.empty()) { const auto& o=cars_[std::size_t(r.cars.back())]; if (&o==&c) break; gap=d+o.s-o.length; lead=o.v; break; } d+=r.track.length; } }
            // Those who have just left the same lane another way are still in the way.
            const auto beside=[&](int mine, float d) { for (const auto& [s,until]:ways_[std::size_t(mine)].beside) for (const int k:ways_[std::size_t(s)].cars) { const auto& o=cars_[std::size_t(k)]; const float t=o.s-o.length; if (t<until && d+t<gap && d+o.s>(d>0 ? 0.f : .01f)) gap=std::max(d+t,.05f), lead=o.v; } };
            if (c.known) beside(c.route[0],left); if (w.track.flags&Run::Turn) beside(c.way,-c.s);
            float fast=w.track.speed*c.keen; { float d=left; for (int k=0;k<c.known && d<120;++k) { const auto& r=ways_[std::size_t(c.route[std::size_t(k)])]; const float v=r.track.speed*c.keen; fast=std::min(fast,std::sqrt(v*v+3.2f*d)); d+=r.track.length; } }
            { float d=left; for (int k=0;k+1<c.known && d<60;++k) { const auto& r=ways_[std::size_t(c.route[std::size_t(k)])]; const auto& o=ways_[std::size_t(c.route[std::size_t(k+1)])]; d+=r.track.length; if (!(r.track.flags&Run::Turn) && (o.track.flags&Run::Lit || !o.cross.empty())) { fast=std::min(fast,2+std::sqrt(4.4f*d)); break; } } }        // a line behind a very short street
            if (c.known && !c.asked) { bool go=first && left<c.v*c.v*.26f+c.v*.8f+5; if (go && ask(c,c.route[0],left)) { c.asked=true; c.holds.push_back({c.route[0],1e30}); ++ways_[std::size_t(c.route[0])].held; } }
            const float line=c.known && !c.asked ? left+1.6f : 1e9f;            // stands with its nose just before the line
            if (line<gap) gap=line, lead=0;
            for (std::size_t j=0;j+1<w.track.keep.size();j+=2) if (const float a=w.track.keep[j], b=w.track.keep[j+1]; c.s<a+.2f) { const float p=c.s+gap-2+std::min(lead,c.v)*std::max(a-c.s,0.f)/std::max(c.v,1.f); if (p-c.length<b && a-c.s+1.4f<gap) gap=std::max(a-c.s+1.4f,.1f), lead=0; }
            const float close=c.v-lead, wish=1.9f+std::max(0.f,c.v*1.15f+c.v*close/(2*std::sqrt(1.8f*2.4f))), x=c.v/std::max(fast,.5f); c.a=1.8f*(1-x*x*x*x-(gap<1e8f ? wish*wish/std::max(gap*gap,.01f) : 0)); c.a=std::clamp(c.a,-7.f,1.8f); const float was=c.v; c.v=std::max(0.f,c.v+c.a*dt); float dx=(was+c.v)*.5f*dt; if (dx>gap-.5f) dx=std::max(0.f,gap-.5f), c.v=std::min(c.v,lead); if (c.known && !c.asked && dx>left-.05f) dx=std::max(0.f,left-.05f), c.v=0; c.s+=dx; c.gone+=dx; c.waits=c.v<.3f ? c.waits+dt : 0; }
        bool moved=false; for (auto& c:cars_) {
            if (c.length>6 && c.known && bends(ways_[std::size_t(c.route[0])]) && c.v<1 && planet::length(place(c,0,nullptr,nullptr)-eye_)>250) { for (const auto& h:c.holds) --ways_[std::size_t(h.way)].held; c.way=-1; moved=true; continue; }        // no way round for it, and nobody looks
            while (c.s>=ways_[std::size_t(c.way)].track.length) { const auto& w=ways_[std::size_t(c.way)]; if (!c.known) { for (const auto& h:c.holds) --ways_[std::size_t(h.way)].held; c.holds.clear(); c.way=-1; moved=true; break; } c.s-=w.track.length; for (int k=3;k>0;--k) c.trail[std::size_t(k)]=c.trail[std::size_t(k-1)]; c.trail[0]=c.way; if (w.track.flags&Run::OpenEnd) { const auto& to=ways_[std::size_t(c.route[0])]; const Vec d=w.bits.back().end-to.bits[0].at; c.drift=d-to.bits[0].up*planet::dot(d,to.bits[0].up); c.moved=c.gone-c.s; } for (auto& h:c.holds) if (h.way==c.way) h.until=std::min(h.until,c.gone-c.s+c.length+1.2); c.way=c.route[0]; for (int k=0;k<3;++k) c.route[std::size_t(k)]=c.route[std::size_t(k+1)]; --c.known; c.asked=false; moved=true;
                if (ways_[std::size_t(c.way)].track.flags&Run::Turn) { c.asked=true; plan(c); }        // out of a crossing there is nothing to ask for
            }
            for (std::size_t i=0;i<c.holds.size();) if (c.holds[i].until<=c.gone) { --ways_[std::size_t(c.holds[i].way)].held; c.holds.erase(c.holds.begin()+std::ptrdiff_t(i)); } else ++i; }
        if (moved) { std::erase_if(cars_,[](const Car& c) { return c.way<0; }); lists(); }
    }
    Vec place(const Car& c, float back, Vec* up, bool* deck) const {
        int way=c.way; float s=c.s-back; for (std::size_t k=0;s<0 && k<c.trail.size() && c.trail[k]>=0;++k) way=c.trail[k], s+=ways_[std::size_t(way)].track.length; const auto& b=ways_[std::size_t(way)].bits; std::size_t lo=0, hi=b.size(); while (hi-lo>1) { const auto m=(lo+hi)/2; (b[m].s<=s ? lo : hi)=m; } const auto& q=b[lo]; if (up) *up=q.up, *deck=q.deck; Vec at=q.at+(q.end-q.at)*double((s-q.s)/std::max(q.run,1e-3f)); if (const double d=c.gone-back-c.moved; d>=0 && d<22) { const double t=d/22; at=at+c.drift*(1-t*t*(3-2*t)); } return at; }        // two cells may see one street a little apart: moves over, does not jump
    void pose(const Car& c, Pose& p) const {
        const Vec a=place(c,c.length*.8f,nullptr,nullptr), b=place(c,c.length*.2f,nullptr,nullptr); place(c,c.length*.5f,&p.up,&p.deck); p.at=(a+b)*.5; const Vec d=b-a; p.ahead=planet::length(d)>.05 ? planet::normalize(d) : planet::normalize(ways_[std::size_t(c.way)].bits[0].end-ways_[std::size_t(c.way)].bits[0].at); p.name=c.name; p.length=c.length; p.speed=c.v; p.roll=float(std::fmod(c.gone,500.)); p.body=c.body; const auto& w=ways_[std::size_t(c.way)].track; p.kit=w.kit; p.way=w.way; p.lane=w.id; p.lights=std::uint8_t(c.a<-.8f || c.v<.25f ? Brake : 0);
        const auto turn=[&](const Run& t) { if (t.flags&Run::Right) p.lights|=Right; if (t.flags&Run::Left) p.lights|=Left; }; if (w.flags&Run::Turn) turn(w); else if (c.known && w.length-c.s<45) turn(ways_[std::size_t(c.route[0])].track); }
};
} // namespace genesis::town
