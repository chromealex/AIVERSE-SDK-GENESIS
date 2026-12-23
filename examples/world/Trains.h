#pragma once
// Trains on the real railways of the open maps. The rails are measured, the trains are not: nobody publishes where all the trains of the
// Earth are, so how many run, of what kind and when is worked out here. No renderer.
//
// The network comes in tiles, detailed ones round the eye and simplified main lines of the whole Earth. A train is a thing that goes on: it keeps the way
// it has come and looks a kilometre ahead, passes from a simplified line to the detailed one when that arrives, and is put on the rails or
// taken off only where nobody sees it.
#include "../planet/Tile.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <unordered_map>
#include <vector>

namespace genesis::world {
using planet::Vec;

/// One track. Points in the body's axes, metres, on top of the rail; with `far` on the sphere of the body's radius, the height is not known.
struct Rail { std::vector<Vec> line; bool tram=false, metro=false, siding=false, tunnel=false, far=false; };

enum class Stock : int { FastEnd=12, FastMid, LocalEnd, LocalMid, Metro, Tram, Loco, Coach, Van, Tank, Flat, Hopper };     // after the airliners in models.bin
struct Car { Stock stock; bool back=false; float at=0; std::uint32_t seed=0; };         // at: its middle behind the head of the train, m
struct Train {
    std::vector<Car> cars; double length=0, top=30, speed=0;
    std::vector<Vec> way; std::vector<double> run, limit;       // the way from behind the tail to ahead of the head, metres along it, speed allowed
    std::vector<char> under;                                    // whether the piece that ends in a point has no rails in sight: a tunnel
    double head=0; bool far=false, ended=false; int kind=0;
    int line=-1; bool forward=true;                             // where `way` goes on
    Vec slip; double slid=0;                                    // from the simplified line to the detailed one
    std::uint32_t seed=0; double born=0, stuck=0, look=0, rest=0, again=0; int lost=0;       // lost: how often a hidden one looked for detailed rails in vain; look: when to ask again for detailed rails; rest: how long it has stood at the end of the line
    Vec here;                                                   // of the head, as of the last step
    Vec at(double s) const {
        s=std::clamp(s,run.front(),run.back()); const auto i=std::size_t(std::clamp<std::ptrdiff_t>(std::upper_bound(run.begin(),run.end(),s)-run.begin(),1,std::ptrdiff_t(run.size())-1));
        const double k=(s-run[i-1])/std::max(run[i]-run[i-1],1e-9); return way[i-1]+(way[i]-way[i-1])*k;
    }
    bool buried(double s) const { return under[std::size_t(std::clamp<std::ptrdiff_t>(std::upper_bound(run.begin(),run.end(),s)-run.begin(),1,std::ptrdiff_t(run.size())-1))]; }
};

class Trains {
public:
    struct Limits { int most=260; double nearEvery=5000, farEvery=45000; };         // trains in all; metres of track for one
    Limits limits;
    std::vector<Train> all;
    /// Length over the couplers and distance of the trucks of a car, from models.bin.
    std::function<std::pair<double,double>(Stock)> size=[](Stock) { return std::pair{20.,14.}; };

    /// Height of the ground over the sphere, m, for the simplified lines that come without one.
    std::function<double(Vec up)> height;

    /// Whether the detailed rails are what is drawn at a place: there the simplified ones are not in the picture, up to a hundred metres beside them.
    std::function<bool(Vec up)> detailed;

    /// The rails of a tile; none takes the tile away. `far`: the simplified net.
    void tile(std::uint64_t key, const std::vector<Rail>& rails) {
        if (auto t=tiles_.find(key); t!=tiles_.end()) { for (int i:t->second) drop(i); tiles_.erase(t); }
        if (rails.empty()) return;
        auto& ids=tiles_[key];
        for (const auto& r:rails) if (r.line.size()>1) { ids.push_back(put(r)); fresh_.push_back(ids.back()); }
    }
    /// Somebody looks at this train, on its card or from beside it: for some seconds it does not go, wherever the eye is.
    void keep(std::uint32_t seed) { kept_=seed; keptTo_=clock_+20; }
    /// The eye has come to another place at once: its rails get their trains as if they had just been loaded.
    void anew() { std::erase_if(all,[&](const Train& t) { return !kept(t); }); fresh_.clear(); late_.clear(); for (std::size_t i=0;i<lines_.size();++i) if (lines_[i].used) { lines_[i].born=clock_; fresh_.push_back(int(i)); } }
    std::size_t lines() const { return lines_.size()-free_.size(); }

    /// hidden(p, r): nobody can see a thing of radius r at p now, so a train may appear or go there.
    void step(double dt, Vec eye, double reach, const std::function<bool(Vec,double)>& hidden) {
        dt=std::min(dt,.5); clock_+=dt;
        populate(eye,reach,hidden);
        for (auto& t:all) advance(t,dt,eye);
        std::erase_if(all,[&](const Train& t) {
            if (t.lost>6) return true;
            if (kept(t)) return false;
            const Vec p=t.at(t.head-t.length*.5); const double d=planet::length(p-eye);
            return ((d>reach*1.6+3000 || (t.ended && t.speed<.1) || t.stuck>40) && hidden(p,t.length*.5)) || d>reach*3+10000;
        });
    }
    /// Nothing of the car can be seen: it is in a tunnel, or on a simplified line where the detailed ones are drawn.
    bool gone(const Train& t, const Car& c, Vec p) const { return t.buried(t.head-c.at) || (t.far && detailed && detailed(planet::normalize(p))); }
    /// Middle and axes of a car: x to the left, y up, z ahead of the car. on: metres farther than the train has come.
    static void place(const Train& t, const Car& c, double trucks, Vec& p, Vec& x, Vec& y, Vec& z, double on=0) {
        const Vec a=t.at(t.head+on-c.at+trucks*.5), b=t.at(t.head+on-c.at-trucks*.5); p=(a+b)*.5+t.slip*(t.slid*t.slid*(3-2*t.slid));
        z=planet::normalize(a-b)*(c.back ? -1. : 1.); const Vec up=planet::normalize(p); y=planet::normalize(up-z*planet::dot(up,z)); x=planet::cross(y,z);
    }

private:
    struct Line { Rail rail; std::vector<double> run; Vec middle; double radius=0, born=0; bool used=false; };
    struct End { int line; bool start; };
    std::vector<Line> lines_; std::vector<int> free_, fresh_, late_;       // late_: no train yet, for the rails it would stand on were not all there
    std::unordered_map<std::uint64_t,std::vector<int>> tiles_;
    std::unordered_multimap<std::uint64_t,End> ends_[2];        // detailed, simplified
    std::uint32_t kept_=0; double keptTo_=-1; bool covered(const Train& t) const { return t.far && detailed && detailed(planet::normalize(t.here)); }       // not drawn, see gone()
    bool kept(const Train& t) const { return t.seed==kept_ && clock_<keptTo_; }
    double lateAt_=0, clock_=0, sphere_=0;                                 // radius the simplified lines lie on

    static std::uint32_t mix(std::uint32_t h) { h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return h^(h>>16); }
    // By the place on the map alone: rails lie higher on a bridge than on the bed before it.
    static std::uint64_t cell(Vec p, bool far, int i=0, int j=0, int k=0) {
        p=planet::normalize(p)*6371000; const double side=far ? 30 : .6; const auto q=[&](double v, int d) { return std::uint64_t(std::int64_t(std::floor(v/side))+d)&0x1fffff; };
        return q(p.x,i)|q(p.y,j)<<21|q(p.z,k)<<42;
    }
    int put(const Rail& r) {
        Line l; l.rail=r; l.used=true; l.born=clock_; l.run.push_back(0); Vec sum{};
        for (std::size_t i=0;i<r.line.size();++i) { sum=sum+r.line[i]; if (i) l.run.push_back(l.run.back()+planet::length(r.line[i]-r.line[i-1])); }
        l.middle=sum*(1./double(r.line.size())); for (const auto& p:r.line) l.radius=std::max(l.radius,planet::length(p-l.middle));
        int id; if (free_.empty()) { id=int(lines_.size()); lines_.emplace_back(); } else { id=free_.back(); free_.pop_back(); }
        if (r.far) sphere_=planet::length(r.line[0]);
        ends_[r.far].emplace(cell(r.line.front(),r.far),End{id,true}); ends_[r.far].emplace(cell(r.line.back(),r.far),End{id,false});
        lines_[std::size_t(id)]=std::move(l); return id;
    }
    void drop(int id) {
        auto& l=lines_[std::size_t(id)]; auto& ends=ends_[l.rail.far];
        for (const Vec p:{l.rail.line.front(),l.rail.line.back()}) { const auto [a,b]=ends.equal_range(cell(p,l.rail.far)); for (auto i=a;i!=b;) i=i->second.line==id ? ends.erase(i) : std::next(i); }
        for (auto& t:all) if (t.line==id) t.line=-1;
        l=Line{}; free_.push_back(id); std::erase(fresh_,id); std::erase(late_,id);
    }
    static bool same(const Rail& a, int kind) { return a.tram==(kind==4) && a.metro==(kind==3); }

    struct Spot { int line=-1; std::size_t part=0; double k=0, away=1e300; bool forward=true; };
    // Of two points how far apart they are on the map, m; nothing near if one is over the other, as on a bridge.
    static double apart(Vec a, Vec b) { const Vec up=planet::normalize(a), v=b-a; const double h=planet::dot(v,up); return std::fabs(h)>3 ? 1e300 : planet::length(v-up*h); }
    // The track that leads on from p in direction d with the least bend: one that begins or ends there, or else one that p lies on, for a branch
    // often ends in the middle of the line it comes from. first: the point of that line to go to.
    struct Next { int line=-1; bool forward=true; std::size_t first=0; };
    bool follow(Vec p, Vec d, int from, int kind, bool far, Next& o) const {
        double best=.94; bool found=false; if (far) p=planet::normalize(p)*sphere_; const double slack=far ? 30 : .5;
        for (int i=-1;i<2;++i) for (int j=-1;j<2;++j) for (int k=-1;k<2;++k) {
            const auto [a,b]=ends_[far].equal_range(cell(p,far,i,j,k));
            for (auto e=a;e!=b;++e) {
                const auto& l=lines_[std::size_t(e->second.line)]; const auto& w=l.rail.line; const bool s=e->second.start;
                if (e->second.line==from || l.rail.far!=far || !same(l.rail,kind) || apart(s ? w.front() : w.back(),p)>slack) continue;
                const double c=planet::dot(planet::normalize(s ? w[1]-w[0] : w[w.size()-2]-w.back()),d)-(l.rail.siding ? .03 : 0);
                if (c>best) { best=c; o={e->second.line,s,s ? 0 : w.size()-1}; found=true; }
            }
        }
        if (found || far) return found;
        for (std::size_t n=0;n<lines_.size();++n) {
            const auto& l=lines_[n]; const auto& w=l.rail.line; if (!l.used || l.rail.far || int(n)==from || !same(l.rail,kind) || planet::length(l.middle-p)>l.radius+5) continue;
            for (std::size_t i=0;i+1<w.size();++i) {
                const Vec ab=w[i+1]-w[i]; const double q=planet::dot(ab,ab); if (q<1e-6) continue;
                const double k=std::clamp(planet::dot(p-w[i],ab)/q,0.,1.), c=planet::dot(ab,d)/std::sqrt(q); if (std::fabs(c)<=best || apart(w[i]+ab*k,p)>.7) continue;
                const bool forward=c>0; if (forward ? i+2==w.size() && k>.999 : i==0 && k<.001) continue;      // it ends here too
                best=std::fabs(c); o={int(n),forward,forward ? i+1 : i}; found=true;
            }
        }
        return found;
    }
    // The nearest track to p that runs along d, either way.
    Spot nearest(Vec p, Vec d, double most, int kind, bool far) const {
        Spot o; o.away=most;
        for (std::size_t n=0;n<lines_.size();++n) {
            const auto& l=lines_[n]; if (!l.used || l.rail.far!=far || l.rail.siding || !same(l.rail,kind) || planet::length(l.middle-p)>l.radius+most+(far ? 9000 : 0)) continue;
            for (std::size_t i=0;i+1<l.rail.line.size();++i) {
                const Vec a=l.rail.line[i], ab=l.rail.line[i+1]-a; const double q=planet::dot(ab,ab); if (q<1e-6) continue;
                const double k=std::clamp(planet::dot(p-a,ab)/q,0.,1.), c=planet::dot(planet::normalize(ab),d); Vec e=a+ab*k-p; e=e-planet::normalize(p)*planet::dot(e,planet::normalize(p));
                if (const double w=planet::length(e); w<o.away && std::fabs(c)>.9) o={int(n),i,k,w,c>0};
            }
        }
        return o;
    }
    // The points of a line, from `part` on; a simplified one gets the height of the ground, every quarter of a kilometre.
    void run(Train& t, const Rail& rail, bool forward, std::size_t part) const {
        const auto& l=rail.line; const bool under=rail.tunnel;
        const auto lift=[&](Vec p) { return height ? p+planet::normalize(p)*height(planet::normalize(p)) : p; };
        const auto n=std::ptrdiff_t(l.size());
        for (std::ptrdiff_t i=std::ptrdiff_t(part);i>=0 && i<n;i+=forward ? 1 : -1) {
            if (t.far && height) if (const auto b=i-(forward ? 1 : -1); b>=0 && b<n && i!=std::ptrdiff_t(part)) {
                const Vec a=l[std::size_t(b)], d=l[std::size_t(i)]-a; const int parts=int(planet::length(d)/250)+1; for (int k=1;k<parts;++k) append(t,lift(a+d*(double(k)/parts)),under);
            }
            const Vec to=t.far ? lift(l[std::size_t(i)]) : l[std::size_t(i)]; if (i==std::ptrdiff_t(part) && t.way.size()>1 && planet::length(to-t.way.back())<1) continue;      // the same point of the line before, up to a step in the height
            append(t,to,under);
        }
    }
    static void append(Train& t, Vec p, bool under) {
        if (!t.way.empty()) { const double l=planet::length(p-t.way.back()); if (l<.02) return; t.run.push_back(t.run.back()+l); } else t.run.push_back(0);
        t.way.push_back(p); t.under.push_back(under); t.limit.push_back(t.top); const auto n=t.way.size();
        if (n<3) return;
        const Vec a=t.way[n-2]-t.way[n-3], b=t.way[n-1]-t.way[n-2]; const double la=planet::length(a), lb=planet::length(b), c=std::clamp(planet::dot(a,b)/(la*lb),-1.,1.), turn=std::acos(c);
        if (turn>1e-4) t.limit[n-2]=std::clamp(std::sqrt(.75*(la+lb)*.5/turn),t.kind==4 ? 3. : 7.,t.top);
    }
    // Adds the points of the line the train is on, then goes over to the next one.
    bool extend(Train& t) {
        if (t.way.size()<2) return false;
        const Vec p=t.way.back(), d=planet::normalize(p-t.way[t.way.size()-2]); Next n;
        if (!follow(p,d,t.line,t.kind,t.far,n)) return false;
        t.line=n.line; t.forward=n.forward; run(t,lines_[std::size_t(n.line)].rail,n.forward,n.first);
        return true;
    }
    // Puts the train's way anew from a place on a line, back for its whole length and on from there; where it was fades out as a slip.
    // False, and nothing is done, if there are no rails for the whole of it.
    bool start(Train& t, const Spot& s, bool far) {
        const bool was=!t.way.empty(); const Vec old=was ? t.at(t.head) : Vec{}; Train b; b.kind=t.kind; b.top=t.top; b.far=far;
        // Behind the head, walked backwards and turned round.
        const auto walk=[&](bool ahead) {
            Train w; w.kind=t.kind; w.top=t.top; w.far=far; w.line=s.line; w.forward=ahead; const auto& rail=lines_[std::size_t(s.line)].rail; const auto& l=rail.line; const Vec at=l[s.part]+(l[s.part+1]-l[s.part])*s.k; append(w,far && height ? at+planet::normalize(at)*height(planet::normalize(at)) : at,rail.tunnel);
            run(w,rail,ahead,ahead ? s.part+1 : s.part);
            if (w.way.size()<2) { const Vec d=(l[s.part+1]-l[s.part])*(ahead ? 1. : -1.); append(w,w.way[0]+planet::normalize(d)*.05,rail.tunnel); }
            for (int i=0;i<400 && w.run.back()<(ahead==s.forward ? 1200 : t.length+60);++i) {
                Next n; if (!follow(w.way.back(),planet::normalize(w.way.back()-w.way[w.way.size()-2]),w.line,t.kind,far,n)) break;
                w.line=n.line; w.forward=n.forward; run(w,lines_[std::size_t(n.line)].rail,n.forward,n.first);
            }
            return w;
        };
        const Train on=walk(s.forward), back=walk(!s.forward);
        if (back.run.back()<t.length-.5) return false;
        for (std::size_t i=back.way.size();i-->0;) append(b,back.way[i],back.under[std::min(i+1,back.way.size()-1)]);      // a mark belongs to the piece before its point, and that is now the other one
        t.head=b.run.back(); for (std::size_t i=1;i<on.way.size();++i) append(b,on.way[i],on.under[i]);
        t.way=std::move(b.way); t.run=std::move(b.run); t.limit=std::move(b.limit); t.under=std::move(b.under); t.line=on.line; t.forward=on.forward; t.far=far; t.ended=false;
        if (was) { const Vec now=t.at(t.head); t.slip=old-now; t.slid=planet::length(t.slip)<3 ? 1 : 0; }       // a longer way across the field would be seen as one: at once
        return true;
    }
    void advance(Train& t, double dt, Vec eye) {
        t.slid=std::max(0.,t.slid-dt/4);
        const auto change=[&](double most) {     // to the other net, where that one runs along here
            const Vec p=t.at(t.head); const auto s=nearest(p,planet::normalize(p-t.at(t.head-20)),most,t.kind,!t.far); if (s.line<0 || !start(t,s,!t.far)) return false;
            t.look=clock_+(t.far ? 45 : 5); return true;
        };
        if (t.far && clock_>t.look) { t.look=clock_+1+(t.seed&3)*.5; if (planet::length(t.here-eye)<30000) if (!change(covered(t) ? 150 : 60) && covered(t)) ++t.lost; else t.lost=0; }
        const bool asks=!t.ended || clock_>t.again; if (asks) { t.ended=false; t.again=clock_+1; }      // at the end of the rails: every second whether more have come
        for (int i=0;asks && i<60 && t.run.back()-t.head<900;++i) if (!extend(t)) { t.ended=t.far || clock_<t.look || !change(80); if (!t.ended) continue; if (!t.far && clock_>=t.look) t.look=clock_+3; break; }
        double allowed=t.top;
        for (auto i=std::size_t(std::lower_bound(t.run.begin(),t.run.end(),t.head-t.length)-t.run.begin());i<t.run.size() && t.run[i]<t.head+900;++i) allowed=std::min(allowed,std::sqrt(t.limit[i]*t.limit[i]+2*.5*std::max(0.,t.run[i]-t.head)));
        if (t.ended) allowed=std::min(allowed,std::sqrt(std::max(0.,2*.5*(t.run.back()-t.head-25))));
        // Never into the train ahead.
        const Vec here=t.here=t.at(t.head), d=planet::normalize(t.at(t.head+5)-t.at(t.head-5)); bool wait=false;
        for (const auto& o:all) if (&o!=&t && planet::length(o.here-here)<o.length+1500) for (double s=0;s<=o.length;s+=std::max(o.length/6,8.)) {
            const Vec v=o.at(o.head-s)-here; const double a=planet::dot(v,d), side=planet::length(v-d*a-planet::normalize(here)*planet::dot(v,planet::normalize(here)));
            if (a>0 && a<900 && side<2.2+a*.004) { const double free=a-60; if (free<allowed*allowed) allowed=std::min(allowed,std::sqrt(std::max(0.,free))); wait|=free<5; }
        }
        t.stuck=wait && t.speed<.2 ? t.stuck+dt : 0;
        t.speed=allowed>t.speed ? std::min(allowed,t.speed+(t.kind>=3 ? .9 : .35)*dt) : std::max(allowed,t.speed-1.1*dt);
        t.head=std::min(t.head+t.speed*dt,t.run.back());
        t.rest=t.ended && t.speed<.1 ? t.rest+dt : 0;
        if (t.rest>45 && t.kind!=2 && t.kind!=5) return turn(t);
        if (const double cut=t.head-t.length-400; cut>800) {     // what lies far behind is forgotten
            const auto n=std::ptrdiff_t(std::lower_bound(t.run.begin(),t.run.end(),t.head-t.length-120)-t.run.begin())-1;
            if (n>0) { t.way.erase(t.way.begin(),t.way.begin()+n); t.run.erase(t.run.begin(),t.run.begin()+n); t.limit.erase(t.limit.begin(),t.limit.begin()+n); t.under.erase(t.under.begin(),t.under.begin()+n); const double z=t.run[0]; for (auto& r:t.run) r-=z; t.head-=z; }
        }
    }

    /// Back from the end of the line: the last car leads. Only trains with a cab at both ends.
    void turn(Train& t) {
        const Vec tail=t.at(t.head-t.length), d=planet::normalize(tail-t.at(t.head-t.length+10)); const auto s=nearest(tail,d,t.far ? 60 : 8,t.kind,t.far); t.rest=0; if (s.line<0 || !start(t,s,t.far)) return;
        t.slid=0; t.here=t.at(t.head); std::reverse(t.cars.begin(),t.cars.end()); for (auto& c:t.cars) { c.at=float(t.length)-c.at; c.back=!c.back; }
    }

    void couple(Train& t) const {
        const auto h=[&](int i) { return mix(t.seed*31u+std::uint32_t(i)*977u); }; std::vector<std::pair<Stock,bool>> c;
        switch (t.kind) {
        case 0: c.push_back({Stock::FastEnd,false}); for (int i=0;i<6;++i) c.push_back({Stock::FastMid,false}); c.push_back({Stock::FastEnd,true}); t.top=55+h(1)%20; break;
        case 1: c.push_back({Stock::LocalEnd,false}); for (unsigned i=0;i<2+h(2)%4;++i) c.push_back({Stock::LocalMid,false}); c.push_back({Stock::LocalEnd,true}); t.top=28+h(1)%10; break;
        case 2: if (h(3)%2) { c.push_back({Stock::Loco,false}); for (unsigned i=0;i<7+h(2)%7;++i) c.push_back({Stock::Coach,false}); t.top=36+h(1)%8; break; } [[fallthrough]];
        case 5: { for (unsigned i=0;i<1+h(4)%2;++i) c.push_back({Stock::Loco,false}); const unsigned all=22+h(2)%20; const Stock one=Stock(int(Stock::Van)+int(h(5)%4)); for (unsigned i=0;i<all;++i) c.push_back({h(6)%3 ? one : Stock(int(Stock::Van)+int(h(100+int(i)/3)%4)),false}); t.top=18+h(1)%7; break; }
        case 3: for (unsigned i=0,n=5+h(2)%3;i<n;++i) c.push_back({Stock::Metro,i+1==n}); t.top=18; break;
        case 4: { const unsigned n=2; for (unsigned i=0;i<n;++i) c.push_back({Stock::Tram,i+1==n}); t.top=11; break; }
        }
        double at=0; t.cars.clear();
        for (std::size_t i=0;i<c.size();++i) { const double l=size(c[i].first).first; t.cars.push_back({c[i].first,c[i].second,float(at+l*.5),h(200+int(i))}); at+=l; }
        t.length=at;
    }
    void populate(Vec eye, double reach, const std::function<bool(Vec,double)>& hidden) {
        // New rails first, once each, seen or not: they have just come into the picture themselves. Later trains come in from out of sight.
        if (fresh_.empty() && !late_.empty() && clock_>lateAt_) { fresh_.swap(late_); lateAt_=clock_+1.5; }
        std::vector<int> todo; const bool first=!fresh_.empty();
        if (fresh_.size()>400) std::stable_partition(fresh_.begin(),fresh_.end(),[&](int i) { return lines_[std::size_t(i)].rail.far; });      // the detailed ones first, they are taken from the end
        if (first) { const auto n=std::min<std::size_t>(fresh_.size(),400); todo.assign(fresh_.end()-std::ptrdiff_t(n),fresh_.end()); fresh_.resize(fresh_.size()-n); }
        else if (!lines_.empty() && int(all.size())<limits.most) for (int i=0;i<6;++i) todo.push_back(int(mix(std::uint32_t(clock_*1000)+std::uint32_t(i)*7919u)%lines_.size()));
        for (int id:todo) {
            const auto& l=lines_[std::size_t(id)]; if (!l.used || l.rail.siding || int(all.size())>=limits.most || planet::length(l.middle-eye)>reach+l.radius) continue;
            const std::uint32_t h=mix(std::uint32_t(std::int64_t(l.middle.x*7))^mix(std::uint32_t(std::int64_t(l.middle.z*7)))^(first ? 0u : std::uint32_t(clock_*977)));
            const double every=(l.rail.far ? limits.farEvery : l.rail.tram ? 1400 : l.rail.metro ? 2500 : limits.nearEvery);
            // A short piece gets a train by lot, a long one several.
            for (double want=l.run.back()/every, n=0;n<want && int(all.size())<limits.most;++n) {
                if (want-n<1 && double(mix(h+std::uint32_t(n)*13u)&0xffff)/65536>(want-n)*(first ? 1 : .15)) break;
                Train t; t.seed=mix(h+std::uint32_t(n)*101u); t.kind=l.rail.tram ? 4 : l.rail.metro ? 3 : std::array<int,8>{1,1,5,2,1,5,2,0}[t.seed%8]; t.born=clock_; couple(t);
                Spot s; s.line=id; const double r=l.run.back()*double(mix(t.seed)&0xffff)/65536; s.part=std::size_t(std::clamp<std::ptrdiff_t>(std::upper_bound(l.run.begin(),l.run.end(),r)-l.run.begin(),1,std::ptrdiff_t(l.run.size())-1))-1; s.k=std::clamp((r-l.run[s.part])/std::max(l.run[s.part+1]-l.run[s.part],1e-9),0.,1.);
                const Vec p=l.rail.line[s.part]+(l.rail.line[s.part+1]-l.rail.line[s.part])*s.k, d=planet::normalize(l.rail.line[s.part+1]-l.rail.line[s.part]); s.forward=right(id,p,d,t.seed);
                if (!first && !hidden(p,t.length)) continue;
                bool free=true; const double gap=l.rail.tram ? 500 : l.rail.metro ? 900 : 2200; for (const auto& o:all) free&=(o.kind!=t.kind && std::max(o.kind%5,t.kind%5)>2) || (o.far && !l.rail.far && covered(o)) || apart(o,p,d,t.length,o.far || l.rail.far ? 9000 : gap);
                if (!free) continue;
                if (l.rail.far && detailed && detailed(planet::normalize(p))) continue;
                if (!start(t,s,l.rail.far)) { if (first && clock_-l.born<20 && (late_.empty() || late_.back()!=id)) late_.push_back(id); continue; }
                if (t.run.back()-t.head<30 && !l.rail.far) continue;
                double v=t.top; for (std::size_t i=0;i<t.run.size();++i) if (t.run[i]>t.head-t.length && t.run[i]<t.head+300) v=std::min(v,t.limit[i]); t.speed=v; t.slid=0; t.here=t.at(t.head); all.push_back(std::move(t));
            }
        }
    }
    // Room for a train of this length with its head at p, along d: `gap` metres free on its own track, on the ones beside it only no collision. Without this a
    // station with thirty tracks would have one train.
    static bool apart(const Train& o, Vec p, Vec d, double length, double gap) {
        const Vec up=planet::normalize(p); if (planet::length(o.here-p)>o.length+length+gap) return true;
        if (o.far) return planet::length(o.at(o.head-o.length*.5)-p)>(o.length+length)*.5+gap;
        for (double s=0;s<=o.length;s+=std::max(o.length/12,5.)) {
            const Vec v=o.at(o.head-s)-p; const double a=planet::dot(v,d), side=planet::length(v-d*a-up*planet::dot(v,up));
            if (planet::length(v)<length+gap && side<3+std::fabs(a)*.02) return false;
        }
        return true;
    }
    // Which way the trains of a track go: of two tracks side by side the right one. A single one is for both.
    bool right(int id, Vec p, Vec d, std::uint32_t seed) const {
        const Vec side=planet::cross(d,planet::normalize(p)); double best=9; bool found=false, on=false;
        for (std::size_t n=0;n<lines_.size();++n) {
            const auto& l=lines_[n]; if (!l.used || int(n)==id || l.rail.siding || l.rail.far!=lines_[std::size_t(id)].rail.far || planet::length(l.middle-p)>l.radius+9) continue;
            for (std::size_t i=0;i+1<l.rail.line.size();++i) {
                const Vec a=l.rail.line[i], ab=l.rail.line[i+1]-a; const double q=planet::dot(ab,ab); if (q<1e-6) continue; const Vec e=a+ab*std::clamp(planet::dot(p-a,ab)/q,0.,1.)-p; const double w=planet::length(e);
                if (w>1.8 && w<best && std::fabs(planet::dot(planet::normalize(ab),d))>.95) { best=w; found=true; on=planet::dot(e,side)<0; }
            }
        }
        return found ? on : (seed&1)!=0;
    }
};

} // namespace genesis::world
