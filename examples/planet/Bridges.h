#pragma once
// Bridges, viaducts and interchanges of a town. Part of Town.h, which includes it where the cell and its helpers are known.
//
// The map says which stretch of a road is a bridge, not how high it is nor where the climb begins. Here all roads that hang together
// are one web: it touches the ground where a street joins it, clears what runs below, climbs no steeper than such a road does, and
// what lies side by side has one height. approaches() (part of finish()) gives a bridge the stretches of plain road it needs for the climb,
// `Road::ramp`; class Decks finds the heights over the true ground and lays the pieces edge to edge. Heights are likely, not surveyed.
#include "Town.h"
#include <memory>
#include "Spans.h"
#include <queue>
namespace genesis::town {
namespace detail {
enum Traffic_ : std::uint8_t { Wheels, Feet, Rails };
inline Traffic_ trafficOf(const Road& r) { return r.way>=Rail ? Rails : r.way>=Pedestrian ? Feet : Wheels; }
inline bool raised(const Road& r) { return r.bridge && !r.tunnel && r.way!=NoWay && r.line.size()>1; }
inline std::uint64_t place(Point p) { return std::uint64_t(std::uint32_t(p.x))<<32|std::uint32_t(p.y); }
/// Climb per metre that suits a road, and the steepest one it bears where there is no room.
inline std::pair<double,double> climb(const Road& r) {
    if (r.way>=Rail) return {.025,.05}; if (r.way==Steps) return {.5,.62}; if (r.way>=Pedestrian) return {.07,.15}; if (r.way<=Trunk) return {.045,.08}; return r.way==Service ? std::pair{.08,.14} : std::pair{.06,.115};
}

/// Pieces of roads by the square they lie in.
class Near {
public:
    struct Piece { std::int32_t road; std::uint32_t i; };      // from point i-1 to i
    void add(const Road& r, std::int32_t k) { for (std::size_t i=1;i<r.line.size();++i) { const Point a=r.line[i-1], b=r.line[i]; for (int y=std::min(a.y,b.y)>>10;y<=std::max(a.y,b.y)>>10;++y) for (int x=std::min(a.x,b.x)>>10;x<=std::max(a.x,b.x)>>10;++x) at_[key(x,y)].push_back({k,std::uint32_t(i)}); } }
    /// All pieces whose square a box touches; one may come more than once.
    template <class F> void each(double x0, double y0, double x1, double y1, F&& f) const { for (int y=int(std::floor(y0))>>10;y<=int(std::floor(y1))>>10;++y) for (int x=int(std::floor(x0))>>10;x<=int(std::floor(x1))>>10;++x) if (const auto k=at_.find(key(x,y)); k!=at_.end()) for (const auto& p:k->second) f(p); }
private:
    static std::uint32_t key(int x, int y) { return std::uint32_t(y+512)<<16|std::uint32_t((x+512)&0xffff); }
    std::unordered_map<std::uint32_t,std::vector<Piece>> at_;
};

/// A great bridge (Great.h) as one cell sees it.
class Laid {
public:
    Laid(const Cell& c, const Great& of) : g(&of), unit_(c.metres/kUnit) { const double n=std::ldexp(1.,c.z); x_=((of.lon+180)/360*n-c.x)*kUnit; y_=((.5-std::asinh(std::tan(of.lat*planet::kPi/180))/(2*planet::kPi))*n-c.y)*kUnit; sin_=std::sin(of.turn); cos_=std::cos(of.turn); }
    /// Metres along it from its middle, and to the right of it.
    P2 at(double x, double y) const { x=(x-x_)*unit_; y=(y-y_)*unit_; return {x*sin_-y*cos_,x*cos_+y*sin_}; }
    P2 point(double s, double o) const { return {x_+(s*sin_+o*cos_)/unit_,y_+(-s*cos_+o*sin_)/unit_}; }
    bool holds(double x, double y, double more=1.5) const { const auto p=at(x,y); return std::fabs(p.x)<=g->length*.5 && std::fabs(p.y)<=g->width*.5+more; }
    /// Its middle lies in this cell, and this one builds it, whole.
    bool ours() const { return x_>=0 && y_>=0 && x_<kUnit && y_<kUnit; }
    bool near() const { const double far=(g->length*.5+g->width)/unit_; return x_>-far && y_>-far && x_<kUnit+far && y_<kUnit+far; }
    /// Over water, as far as this cell can see it.
    bool wet(const Cell& c, const Banks& b) const { int n=0; for (int i=0;i<=40;++i) { const auto p=point((i/40.-.5)*g->length,0); n+=blue(c,b,p.x,p.y); } return n>=4 || g->tall(); }
    static bool blue(const Cell& c, const Banks& b, double x, double y) { return x>=0 && y>=0 && x<kUnit && y<kUnit && (b.wet(x,y) || (!c.sea.empty() && within(c.sea,x,y))); }
    P2 way() const { return {sin_,-cos_}; }
    const Great* g;
private:
    double unit_, x_, y_, sin_, cos_;
};
/// Those of a cell that somebody builds.
inline std::vector<Laid> laid(const Cell& c, const Banks& banks) {
    std::vector<Laid> o; if (!greatWorks || c.z<14) return o;
    for (const auto& g:c.greats) if (const Laid l(c,g); l.near() && std::none_of(std::begin(kSpans),std::end(kSpans),[&](const Span_& s) { return std::hypot(s.lat-g.lat,s.lon-g.lon)<.012; }) && l.wet(c,banks)) o.push_back(l);
    return o;
}
/// Where its spans begin and end, metres from its middle. Of piers the map does not know, none on land stands in a street.
inline std::vector<double> footings(const Cell& c, const Laid& l, const Banks& banks) {
    std::vector<double> o; const double L=l.g->length, unit=c.metres/kUnit; const auto at=spansOf(*l.g); const bool guess=l.g->at.empty() || at.size()!=l.g->at.size()+2;
    const auto busy=[&](double s) { const auto p=l.point(s,0); const double half=l.g->width*.5; for (const auto& r:c.roads) { if (r.bridge || r.tunnel || r.way==NoWay || (r.way>Pedestrian && r.way<Rail)) continue; for (std::size_t i=1;i<r.line.size();++i) { const Point a=r.line[i-1], b=r.line[i]; const double e=(half+r.wide+4)/unit; if (std::min(a.x,b.x)-e>p.x || std::max(a.x,b.x)+e<p.x || std::min(a.y,b.y)-e>p.y || std::max(a.y,b.y)+e<p.y) continue;
                const auto u=l.at(a.x,a.y), v=l.at(b.x,b.y); for (int k=0;k<=8;++k) { const double t=k/8.; if (std::fabs(std::lerp(u.x,v.x,t)-s)<r.wide*.5+2.4 && std::fabs(std::lerp(u.y,v.y,t))<half+1) return true; } } } return false; };
    for (std::size_t i=0;i<at.size();++i) { double s=(at[i]-.5)*L; if (guess && i && i+1<at.size()) { const auto p=l.point(s,0); if (p.x>=0 && p.y>=0 && p.x<kUnit && p.y<kUnit && !Laid::blue(c,banks,p.x,p.y)) for (const double by:{0.,4.,-4.,8.,-8.,12.,-12.}) if (!busy(s+by)) { s+=by; break; } } o.push_back(s); }
    std::sort(o.begin(),o.end()); return o;
}

/// Roads that hang together, point by point, and how high each point is.
class Web {
public:
    struct Knot { double x, y; bool still=false, rim=false, open=false, known=false; double ground=0, base=0, lift=0, cap=1e9, need=0; std::vector<std::array<double,3>> next; };        // next: another knot, metres to it, its road; road -1: they lie side by side
    struct Span { std::int32_t road=-1; std::vector<int> knots; std::vector<double> s; };
    std::vector<Knot> knots; std::vector<Span> spans;

    Web(const Cell& c, const std::vector<char>& in) : c_(c), in_(in), unit_(c.metres/kUnit) {
        for (std::size_t k=0;k<c.roads.size();++k) { const auto& r=c.roads[k]; if (r.tunnel || r.way==NoWay || r.line.size()<2) continue; all_.add(r,std::int32_t(k)); if (!in[k]) continue;
            up_.add(r,std::int32_t(k)); auto& s=spans.emplace_back(); s.road=std::int32_t(k); of_[std::int32_t(k)]=int(spans.size())-1;
            for (std::size_t i=0;i<r.line.size();++i) { const Point p=r.line[i]; const auto [at,fresh]=id_.try_emplace(place(p),int(knots.size())); if (fresh) { Knot n{}; n.x=p.x; n.y=p.y; knots.push_back(std::move(n)); } const int me=at->second; knots[std::size_t(me)].known|=r.known;
                double d=0; if (i) { d=std::max(std::hypot(p.x-r.line[i-1].x,p.y-r.line[i-1].y)*unit_,.05); const int was=s.knots.back(); if (was==me) continue; knots[std::size_t(was)].next.push_back({double(me),d,double(k)}); knots[std::size_t(me)].next.push_back({double(was),d,double(k)}); }
                s.knots.push_back(me); s.s.push_back(s.s.empty() ? 0 : s.s.back()+d); } }
        for (const auto& g:c.greats) if (const Laid l(c,g); greatWorks && g.lift(0)>0 && l.near()) tall_.push_back(l);
        beside();
    }
    const Span* span(std::int32_t road) const { const auto i=of_.find(road); return i==of_.end() ? nullptr : &spans[std::size_t(i->second)]; }
    int knot(Point p) const { const auto i=id_.find(place(p)); return i==id_.end() ? -1 : i->second; }
    double top(int k) const { const auto& n=knots[std::size_t(k)]; return n.base+n.lift; }
    const Near& up() const { return up_; }
    const Near& all() const { return all_; }

    /// Heights. `ground` in metres at a point; `still` and `rim` of the knots are set by now.
    void solve(const std::function<double(double,double)>& ground, const Banks* water, bool real=true) {
        const auto& R=c_.roads; std::vector<double> bound(knots.size(),-1e18);
        const auto lies=[&](const Knot& n) { if (n.known && real) return surveyed(c_,n.x,n.y); const double h=ground(n.x,n.y); return n.rim ? afloat(h) : h<0 && h>-300 && sea(n) ? 0 : h; };       // the height of a known bridge is told, not found
        for (auto& n:knots) { if (n.known) n.still=true, n.rim=false; n.ground=lies(n); }
        for (const auto& s:spans) { const auto& r=R[std::size_t(s.road)]; const double w=(r.wide*.5+(r.way>=Primary && r.way<=Living && !r.link ? 2 : .2))/unit_;       // the ground must not come through at an edge either
            for (std::size_t i=0;i<s.knots.size();++i) { auto& n=knots[std::size_t(s.knots[i])]; const auto [ux,uy]=way(s,i); if (n.known) { bound[std::size_t(s.knots[i])]=n.ground; continue; } auto& b=bound[std::size_t(s.knots[i])]; b=std::max({b,n.ground,ground(n.x-uy*w,n.y+ux*w),ground(n.x+uy*w,n.y-ux*w)}); } }
        base();
        // How high a knot may be: from every place where the web touches the ground.
        std::priority_queue<std::pair<double,int>> q; for (std::size_t k=0;k<knots.size();++k) { auto& n=knots[k]; n.cap=n.still ? 0 : n.rim ? rimLift(int(k)) : 1e9; if (n.cap<1e8) q.push({-n.cap,int(k)}); }
        while (!q.empty()) { const auto [d,k]=q.top(); q.pop(); if (-d>knots[std::size_t(k)].cap+1e-9) continue; for (const auto& e:knots[std::size_t(k)].next) { auto& n=knots[std::size_t(e[0])]; const double v=-d+(e[2]<0 ? 0 : e[1]*climb(R[std::size_t(e[2])]).second); if (v<n.cap-1e-9) { n.cap=v; q.push({-v,int(e[0])}); } } }
        struct Pair { std::int32_t a, b; std::uint32_t i, j; double x, y; }; std::vector<Pair> pairs;
        for (auto& n:knots) n.need=n.rim ? rimLift(int(&n-knots.data())) : 0;
        for (const auto& s:spans) { const auto& r=R[std::size_t(s.road)]; const bool high=r.way<=Trunk || r.link || r.way>=Rail; if (r.ramp || !raised(r)) continue;
            for (std::size_t i=0;i<s.knots.size();++i) { auto& n=knots[std::size_t(s.knots[i])]; const bool wet=(water && water->wet(n.x,n.y)) || (n.ground==0 && sea(n)); n.open|=wet; n.need=std::max(n.need,wet ? std::min(4.5,n.cap*.36) : high ? std::min(5.2,n.cap*.5) : std::min(1.4,n.cap*.2)); if (!tall_.empty()) n.need=std::max(n.need,std::min(sail(n),n.cap*.8)); }
            for (std::size_t i=1;i<r.line.size();++i) { const Point a=r.line[i-1], b=r.line[i]; all_.each(std::min(a.x,b.x),std::min(a.y,b.y),std::max(a.x,b.x),std::max(a.y,b.y),[&](const Near::Piece& p) { if (p.road==s.road) return; const auto& o=R[std::size_t(p.road)]; const Point u=o.line[p.i-1], v=o.line[p.i]; if (u==a || u==b || v==a || v==b) return;
                const double dx=b.x-a.x, dy=b.y-a.y, ex=v.x-u.x, ey=v.y-u.y, det=dx*ey-dy*ex; if (std::fabs(det)<1e-6) return; const double t=((u.x-a.x)*ey-(u.y-a.y)*ex)/det, h=((u.x-a.x)*dy-(u.y-a.y)*dx)/det; if (t<0 || t>1 || h<0 || h>1) return;
                const double x=a.x+dx*t, y=a.y+dy*t, along=std::hypot(x-a.x,y-a.y)*unit_; if (in_[std::size_t(p.road)]) { if (p.road<s.road || o.ramp || !raised(o)) pairs.push_back({s.road,p.road,std::uint32_t(i),p.i,x,y}); return; }
                over(s,i,along,ground(x,y)+clearance(o),(o.wide*.5+(o.way>=Primary && o.way<=Living ? 2.7 : .8))/std::max(std::fabs(det)/std::hypot(dx,dy)/std::hypot(ex,ey),.35)); }); } }
        spread();
        // Bridge over bridge: the one that has more room to climb goes above.
        for (int round=0;round<2 && !pairs.empty();++round) { for (const auto& p:pairs) { const auto *a=span(p.a), *b=span(p.b); const auto cap=[&](const Span& s, std::uint32_t i) { return std::min(knots[std::size_t(s.knots[std::min<std::size_t>(i,s.knots.size()-1)])].cap,1e8); };
                const auto rank=[&](const Span& s, std::uint32_t i) { const auto& r=R[std::size_t(s.road)]; return cap(s,i)*(r.ramp || !raised(r) ? .2 : 1)+(r.way>=Rail ? -.5 : r.way>=Pedestrian ? .7 : r.link ? .4 : 0)+chance(std::uint32_t(s.road))*.01; };
                const bool swap=rank(*a,p.i)<rank(*b,p.j); const Span &hi=swap ? *b : *a, &lo=swap ? *a : *b; const std::uint32_t i=swap ? p.j : p.i, j=swap ? p.i : p.j; const auto& o=R[std::size_t(lo.road)]; const auto& r=R[std::size_t(hi.road)]; const double under=std::max(top(lo.knots[std::min<std::size_t>(j-1,lo.knots.size()-1)]),top(lo.knots[std::min<std::size_t>(j,lo.knots.size()-1)]));
                if (i<r.line.size()) over(hi,i,std::hypot(p.x-r.line[i-1].x,p.y-r.line[i-1].y)*unit_,under+clearance(o)+.3,o.wide*.5+2); }
            spread(); }
        // No kinks; and never below the ground.
        for (int k=0;k<8;++k) { std::vector<double> t(knots.size()); for (std::size_t i=0;i<knots.size();++i) { const auto& n=knots[i]; double s=0, w=0; for (const auto& e:n.next) { const double g=1/std::max(e[1],1.); s+=top(int(e[0]))*g; w+=g; } t[i]=n.still || n.rim || w<=0 ? top(int(i)) : top(int(i))*.5+s/w*.5; } for (std::size_t i=0;i<knots.size();++i) knots[i].lift=t[i]-knots[i].base; }
        for (std::size_t i=0;i<knots.size();++i) { auto& n=knots[i]; n.lift=std::max(n.lift,bound[i]+(n.still ? .03 : .10)-n.base); }
    }
    /// The way of a span at a knot, y southwards.
    std::pair<double,double> way(const Span& s, std::size_t i) const { const auto &a=knots[std::size_t(s.knots[i ? i-1 : 0])], &b=knots[std::size_t(s.knots[std::min(i+1,s.knots.size()-1)])]; const double x=b.x-a.x, y=b.y-a.y, l=std::max(std::hypot(x,y),1e-9); return {x/l,y/l}; }
private:
    const Cell& c_; const std::vector<char>& in_; double unit_; Near all_, up_; std::vector<Laid> tall_; std::unordered_map<std::int32_t,int> of_; std::unordered_map<std::uint64_t,int> id_;

    /// What a bridge must leave free over such a road, its own thickness in it.
    static double clearance(const Road& o) { return o.way>=Rail ? 7.2 : o.way<=Service ? (o.way==Service && o.wide<4 ? 4.6 : 5.7) : o.way==Pedestrian ? 4.2 : 3.6; }
    /// A ship must pass under a long hanging bridge.
    double sail(const Knot& n) const { double o=0; for (const auto& l:tall_) if (l.holds(n.x,n.y)) o=std::max(o,l.g->lift(l.at(n.x,n.y).x)); return o; }
    /// A bridge cut by the border over the sea does not begin at its bed; below 300 m under the sea lie lakes and no straits.
    static double afloat(double h) { return h<-8 && h>-300 ? 0 : h; }
    bool sea(const Knot& n) const { return !c_.sea.empty() && within(c_.sea,n.x,n.y); }
    /// Both sides of the border of a cell must come to the same height without knowing of each other.
    double rimLift(int k) const { double o=0; for (const auto& e:knots[std::size_t(k)].next) if (e[2]>=0) { const auto& r=c_.roads[std::size_t(e[2])]; o=std::max(o,r.way>=Rail ? 6. : r.way>=Pedestrian ? 4.2 : r.way<=Primary ? 5.5 : 5.); } return std::max(o,sail(knots[std::size_t(k)])); }
    void over(const Span& s, std::size_t i, double along, double height, double half) { if (i>=s.knots.size()) return; const double at=s.s[i-1]+along; for (std::size_t k=0;k<s.knots.size();++k) if (k==i || k+1==i || std::fabs(s.s[k]-at)<half) { auto& n=knots[std::size_t(s.knots[k])]; n.need=std::max(n.need,height-n.base); n.open=true; } }
    /// The two carriageways of one bridge, and the path along it, are one bridge.
    void beside() {
        const auto& R=c_.roads;
        for (const auto& s:spans) { const auto& r=R[std::size_t(s.road)]; if (r.ramp || !raised(r)) continue; for (std::size_t i=0;i<s.knots.size();++i) { const int me=s.knots[i]; const double x=knots[std::size_t(me)].x, y=knots[std::size_t(me)].y, reach=24/unit_; const auto [ux,uy]=way(s,i); std::unordered_map<std::int32_t,std::pair<double,int>> best;
            up_.each(x-reach,y-reach,x+reach,y+reach,[&](const Near::Piece& p) { if (p.road==s.road) return; const auto& o=R[std::size_t(p.road)]; if (o.ramp || !raised(o)) return; const Point a=o.line[p.i-1], b=o.line[p.i]; const double dx=b.x-a.x, dy=b.y-a.y, l=std::max(std::hypot(dx,dy),1e-9), t=((x-a.x)*dx+(y-a.y)*dy)/(l*l); if (t<-.02 || t>1.02 || std::fabs(dx*ux+dy*uy)<.94*l) return;
                const double off=std::fabs((x-a.x)*dy-(y-a.y)*dx)/l*unit_, gap=off-(r.wide+o.wide)*.5; const bool rails=r.way>=Rail || o.way>=Rail; if (gap>(gapOf(r,o)) || (rails && r.way!=o.way && gap<0)) return; const int k=knot(t<.5 ? a : b); if (k<0 || k==me) return; auto& w=best.try_emplace(p.road,1e9,-1).first->second; if (off<w.first) w={off,k}; });
            for (const auto& [road,w]:best) { knots[std::size_t(me)].next.push_back({double(w.second),1,-1}); knots[std::size_t(w.second)].next.push_back({double(me),1,-1}); } } }
    }
public:
    /// Two decks nearer than this are built as one: the map often leaves the walk or the strip between them out.
    static double gapOf(const Road& r, const Road& o) { const auto walk=[](const Road& q) { return q.way>=Primary && q.way<=Living && !q.link; }; return walk(r) || walk(o) ? 5.4 : r.way>=Rail || o.way>=Rail ? 2.4 : 2.2; }
private:
    /// Between its feet a bridge leans on the ground of its ends, not on the valley: every knot is the mean of its neighbours.
    void base() {
        const std::size_t n=knots.size(); std::vector<double> x(n), r(n), p(n), q(n); const auto fix=[&](std::size_t k) { return knots[k].still || knots[k].rim; };
        for (std::size_t k=0;k<n;++k) x[k]=knots[k].ground;
        constexpr double pull=1e-5; const auto times=[&](const std::vector<double>& v, std::vector<double>& o) { for (std::size_t k=0;k<n;++k) { if (fix(k)) { o[k]=0; continue; } double s=pull*v[k]; for (const auto& e:knots[k].next) s+=(v[k]-v[std::size_t(e[0])])/e[1]; o[k]=s; } };
        times(x,q); double rr=0; for (std::size_t k=0;k<n;++k) { r[k]=fix(k) ? 0 : pull*knots[k].ground-q[k]; p[k]=r[k]; rr+=r[k]*r[k]; }
        for (std::size_t step=0;step<n+20 && rr>1e-9;++step) { times(p,q); double pq=0; for (std::size_t k=0;k<n;++k) pq+=p[k]*q[k]; if (pq<=0) break; const double a=rr/pq; double now=0; for (std::size_t k=0;k<n;++k) { x[k]+=a*p[k]; r[k]-=a*q[k]; now+=r[k]*r[k]; } const double b=now/rr; rr=now; for (std::size_t k=0;k<n;++k) p[k]=r[k]+b*p[k]; }
        for (std::size_t k=0;k<n;++k) knots[k].base=x[k];
    }
    void spread() {
        std::priority_queue<std::pair<double,int>> q; for (std::size_t k=0;k<knots.size();++k) { auto& n=knots[k]; n.lift=n.still ? 0 : n.rim ? rimLift(int(k)) : std::max(std::min(n.need,n.cap),0.); if (n.lift>0) q.push({n.lift,int(k)}); }
        while (!q.empty()) { const auto [v,k]=q.top(); q.pop(); if (v<knots[std::size_t(k)].lift-1e-9) continue; for (const auto& e:knots[std::size_t(k)].next) { auto& n=knots[std::size_t(e[0])]; if (n.still || n.rim) continue; const double w=std::min(v-(e[2]<0 ? 0 : e[1]*climb(c_.roads[std::size_t(e[2])]).first),n.cap); if (w>n.lift+1e-9) { n.lift=w; q.push({w,int(e[0])}); } } }
    }
};

/// A line with a point at least every `step` metres; the points it had stay.
inline Ring dense(const Ring& l, double step, double unit) {
    Ring o{l[0]}; for (std::size_t i=1;i<l.size();++i) { const double x=l[i].x-l[i-1].x, y=l[i].y-l[i-1].y; const int n=std::max(1,int(std::ceil(std::hypot(x,y)*unit/step))); for (int k=1;k<=n;++k) { const Point p=k==n ? l[i] : Point{std::int32_t(std::lround(l[i-1].x+x*k/n)),std::int32_t(std::lround(l[i-1].y+y*k/n))}; if (!(p==o.back())) o.push_back(p); } }
    return o;
}
inline Color gray8(int v) { return {std::uint8_t(v),std::uint8_t(v),std::uint8_t(v)}; }
inline double lengthOf(const Ring& l, double unit) { double s=0; for (std::size_t i=1;i<l.size();++i) s+=std::hypot(l[i].x-l[i-1].x,l[i].y-l[i-1].y)*unit; return s; }
inline bool onRim(Point p) { return p.x<=0 || p.y<=0 || p.x>=kUnit || p.y>=kUnit; }

/// Which roads come together at a point: arms of plain roads and of bridges by what goes on them.
struct Meeting { int plain[3]{}, high[3]{}, stairs=0; bool street=false, inner=false; double x=0, y=0; };      // x, y: the sum of the directions in which the bridges for wheels leave
inline std::unordered_map<std::uint64_t,Meeting> meetings(const Cell& c) {
    std::unordered_map<std::uint64_t,Meeting> o; for (const auto& r:c.roads) if (raised(r)) for (const auto& p:r.line) o.try_emplace(place(p));
    const auto reach=[&](const Road& r) { for (std::size_t i=0;i<r.line.size();++i) { auto& m=o[place(r.line[i])]; const int arms=i && i+1<r.line.size() ? 2 : 1, k=trafficOf(r); (raised(r) ? m.high : m.plain)[k]+=arms; m.stairs+=r.way==Steps; if (k==Wheels && raised(r)) for (const int d:{-1,1}) if (const std::size_t j=i+std::size_t(d); j<r.line.size()) { const double x=r.line[j].x-r.line[i].x, y=r.line[j].y-r.line[i].y, l=std::max(std::hypot(x,y),1e-9); m.x+=x/l; m.y+=y/l; } m.street|=k==Wheels && r.way>Trunk && !r.link; m.inner|=raised(r) && !r.ramp && arms==2; } };
    for (const auto& r:c.roads) if (!r.tunnel && r.way!=NoWay && r.line.size()>1) reach(r);
    return o;
}
}

/// A tile that cuts a road no longer says which stretch of it is a bridge, and the longest ones lay on the water. What runs along a large
/// bridge, and over water somewhere, is one from end to end.
inline void span(Cell& c) {
    using namespace detail; if (c.greats.empty()) return; const Banks banks(c); const auto greats=laid(c,banks); if (greats.empty()) return;
    // The map has some pylons as houses.
    for (const auto& g:greats) if (g.g->tall() && g.g->towers) std::erase_if(c.houses,[&](const House_& h) { const auto p=g.at(h.middle.x,h.middle.y); return std::fabs(p.y)<g.g->width*.5+7 && std::any_of(g.g->at.begin(),g.g->at.end(),[&](float a) { return std::fabs((a-.5)*g.g->length-p.x)<13; }); });
    for (const auto& g:greats) { std::vector<Road> all; all.reserve(c.roads.size()+8); const double far=g.g->length*.5, half=g.g->width*.5+.5;
        for (auto& r:c.roads) {
            const auto& l=r.line; if (r.bridge || r.tunnel || r.way==NoWay || r.way==Steps || l.size()<2) { all.push_back(std::move(r)); continue; }
            // The part of every piece that lies on the bridge.
            std::vector<std::array<double,2>> on(l.size(),{0,0}); bool wet=false; for (std::size_t i=1;i<l.size();++i) { const auto a=g.at(l[i-1].x,l[i-1].y), b=g.at(l[i].x,l[i].y); const double x=b.x-a.x, y=b.y-a.y, d=std::hypot(x,y); if (d<.05 || std::fabs(x)<.93*d) continue; const double u=(-far-a.x)/x, v=(far-a.x)/x, t0=std::max(std::min(u,v),0.), t1=std::min(std::max(u,v),1.); if ((t1-t0)*d<1 || std::fabs(a.y+y*t0)>half || std::fabs(a.y+y*t1)>half) continue;
                on[i]={t0*d<3 ? 0 : t0,(1-t1)*d<3 ? 1 : t1}; const int n=1+int((t1-t0)*d/12); for (int k=0;k<=n && !wet;++k) { const auto p=g.point(a.x+x*std::lerp(t0,t1,double(k)/n),a.y+y*std::lerp(t0,t1,double(k)/n)); wet=Laid::blue(c,banks,p.x,p.y); } }
            if (!wet) { all.push_back(std::move(r)); continue; }
            Road part=r; part.line={l[0]}; const auto lay=[&](Point q, bool bridge) { if (q==part.line.back()) return; if (part.line.size()>1 && part.bridge!=bridge) { all.push_back(part); part.line={part.line.back()}; } part.bridge=bridge; part.line.push_back(q); };
            for (std::size_t i=1;i<l.size();++i) { const auto [t0,t1]=on[i]; const auto at=[&](double t) { return t<=0 ? l[i-1] : t>=1 ? l[i] : Point{std::int32_t(std::lround(l[i-1].x+(l[i].x-double(l[i-1].x))*t)),std::int32_t(std::lround(l[i-1].y+(l[i].y-double(l[i-1].y))*t))}; }; if (t1>t0) { lay(at(t0),false); lay(at(t1),true); } lay(l[i],false); }
            if (part.line.size()>1) all.push_back(std::move(part)); }
        c.roads=std::move(all); }
}
/// The stretches of plain road on which a bridge comes down to the ground become part of it.
inline void approaches(Cell& c) {
    using namespace detail; if (c.z<14) return; const double unit=c.metres/kUnit; const std::size_t n=c.roads.size(); bool any=false; for (const auto& r:c.roads) any|=raised(r); if (!any) return;
    const auto meet=meetings(c); std::unordered_map<std::uint64_t,std::vector<std::int32_t>> at; for (std::size_t k=0;k<n;++k) { const auto& r=c.roads[k]; if (!r.tunnel && r.way!=NoWay && r.line.size()>1) for (const auto& p:r.line) at[place(p)].push_back(std::int32_t(k)); }
    const auto still=[&](Point p, Traffic_ kind, bool bridge) {      // here the web lies on the ground
        const auto& m=meet.at(place(p)); if (bridge && m.inner) return false; const int plain=m.plain[kind], arms=plain+m.high[kind];
        if (kind!=Wheels && m.plain[Wheels]) return true; if (kind==Wheels && !bridge && (m.plain[Feet] || m.plain[Rails])) return true;
        if (kind==Feet) return arms>=3 && plain && !m.stairs; if (kind==Rails) return arms>=3 && plain; return arms>=3 && plain && m.street; };
    // From the ends of the bridges outwards.
    std::vector<char> in(n,0); std::unordered_map<std::uint64_t,double> way; std::priority_queue<std::pair<double,std::pair<std::uint64_t,std::int32_t>>> q; std::vector<Ring> old(n);
    for (std::size_t k=0;k<n;++k) if (const auto& r=c.roads[k]; raised(r)) { in[k]=1; for (const Point p:{r.line.front(),r.line.back()}) if (!onRim(p) && !still(p,trafficOf(r),true)) q.push({0,{place(p),std::int32_t(k)}}); }
    std::unordered_map<std::uint64_t,char> stop; const auto limit=[](Traffic_ k) { return k==Rails ? 260. : k==Feet ? 70. : 150.; };
    while (!q.empty()) { const auto [d,w]=q.top(); q.pop(); const auto i=way.find(w.first); if (i!=way.end() && i->second<=-d+1e-9) continue; way[w.first]=-d; const auto kind=trafficOf(c.roads[std::size_t(w.second)]);
        for (const auto k:at[w.first]) { const auto& r=c.roads[std::size_t(k)]; if (raised(r) || trafficOf(r)!=kind || r.crossing) continue; const auto& l=old[std::size_t(k)].empty() ? r.line : old[std::size_t(k)]; in[std::size_t(k)]=1;
            for (std::size_t j=0;j<l.size();++j) if (place(l[j])==w.first) for (const int side:{-1,1}) { double s=-d; for (std::ptrdiff_t e=std::ptrdiff_t(j)+side;e>=0 && e<std::ptrdiff_t(l.size());e+=side) { s+=std::hypot(l[std::size_t(e)].x-l[std::size_t(e-side)].x,l[std::size_t(e)].y-l[std::size_t(e-side)].y)*unit; const auto here=place(l[std::size_t(e)]); if (onRim(l[std::size_t(e)]) || s>limit(kind) || still(l[std::size_t(e)],kind,false)) { stop[here]=1; break; } if (e==0 || e+1==std::ptrdiff_t(l.size())) { q.push({-s,{here,k}}); break; } } } } }
    for (std::size_t k=0;k<n;++k) if (in[k]) { auto& r=c.roads[k]; old[k]=r.line; const bool high=raised(r); const double l=lengthOf(r.line,unit); r.line=dense(r.line,high && l<60 ? 1.6 : 5,unit); }
    { Web web(c,in);
      for (std::size_t k=0;k<n;++k) if (in[k]) { const auto& r=c.roads[k]; const bool high=raised(r); const auto kind=trafficOf(r);
          for (const auto& p:old[k]) { auto& m=web.knots[std::size_t(web.knot(p))]; const auto& w=meet.at(place(p)); if (high && onRim(p) && (p==old[k].front() || p==old[k].back())) m.rim=true; else if (!w.inner && (stop.contains(place(p)) || still(p,kind,high && !r.ramp) || (!high && onRim(p)))) m.still=true; } }
      const Banks banks(c); web.solve([](double, double) { return 0.; },banks ? &banks : nullptr,false);
      std::vector<Road> made; for (std::size_t k=0;k<n;++k) if (in[k] && !raised(c.roads[k])) { auto& r=c.roads[k]; const Ring line=r.line; const auto high=[&](std::size_t i) { const int a=web.knot(line[i-1]), b=web.knot(line[i]); return std::max(web.knots[std::size_t(a)].lift,web.knots[std::size_t(b)].lift)>.12; };
          std::vector<Road> part; for (std::size_t i=1;i<line.size();++i) { const bool h=high(i); if (part.empty() || part.back().bridge!=h) { Road o=r; o.line={line[i-1]}; o.bridge=o.ramp=h; part.push_back(std::move(o)); } part.back().line.push_back(line[i]); }
          for (auto& o:part) if (!o.bridge) { Ring l; for (std::size_t i=0;i<o.line.size();++i) if (!i || i+1==o.line.size() || std::find(old[k].begin(),old[k].end(),o.line[i])!=old[k].end()) l.push_back(o.line[i]); o.line=std::move(l); }        // back to the points of the map
          if (part.empty()) continue;        // all its points in one place
          r=std::move(part[0]); for (std::size_t i=1;i<part.size();++i) made.push_back(std::move(part[i])); }
      for (auto& r:made) c.roads.push_back(std::move(r)); }
}

/// The decks of a cell over its true ground, after finish().
class Decks {
public:
    /// One side of a deck at a knot: metres from the middle line to its edge, the height there, whether another deck begins at it, whether it has a walk, whether it lies on another deck, where roads meet, and by how many metres.
    struct Edge { double off=0, top=0; bool joined=false, walk=false, inside=false; double deep=-1e9; };
    struct Deck { std::int32_t road=-1; std::vector<double> s, top, ground; std::vector<char> open, air; std::vector<std::array<double,2>> side; std::vector<std::array<Edge,2>> edge; bool on[2]={false,false}; };       // side: across the way to its left (y southwards), stretched at a bend; edge: left and right air[i]: free below between point i-1 and i; on: at its first or last point another one goes on that is free below as well

    Decks(const Cell& c, const std::function<double(double,double)>& ground, bool edges=true) : c_(c), unit_(c.metres/kUnit) {
        using namespace detail; std::vector<char> in(c.roads.size(),0); bool any=false; for (std::size_t k=0;k<c.roads.size();++k) any|=(in[k]=raised(c.roads[k]))!=0; if (!any) return;
        const auto meet=meetings(c); Web web(c,in);
        for (const auto& s:web.spans) { const auto& r=c.roads[std::size_t(s.road)]; const auto kind=trafficOf(r); for (std::size_t i=0;i<r.line.size();++i) { const Point p=r.line[i]; auto& n=web.knots[std::size_t(web.knot(p))]; const auto& m=meet.at(place(p)); const bool end=!i || i+1==r.line.size();
            // Where the map loses the road at the end of a flyover, it comes down.
            if (end && onRim(p) && !r.ramp) n.rim=true; else if (end && kind==Wheels && !m.plain[Wheels] && std::hypot(m.x,m.y)>.6*m.high[Wheels]) n.still=true; else if (m.inner) continue; else if (m.plain[kind] || (kind!=Wheels && m.plain[Wheels]) || (r.ramp && (m.plain[Feet] || m.plain[Rails] || onRim(p)))) n.still=true; } }
        for (auto& n:web.knots) if (n.rim) n.still=false;
        const Banks banks(c); web.solve(ground,banks ? &banks : nullptr);
        for (const auto& s:web.spans) { Deck d; d.road=s.road; d.s=s.s; for (const int k:s.knots) { const auto& n=web.knots[std::size_t(k)]; d.top.push_back(web.top(k)); d.ground.push_back(n.ground); d.open.push_back(n.open); } of_[s.road]=int(decks_.size()); decks_.push_back(std::move(d)); }
        if (edges) { shape(web); up_=web.up(); lighten(); }
    }
    explicit operator bool() const { return !decks_.empty(); }
    const std::vector<Deck>& all() const { return decks_; }
    const detail::Near& web() const { return up_; }
    const Deck* of(std::int32_t road) const { const auto i=of_.find(road); return i==of_.end() ? nullptr : &decks_[std::size_t(i->second)]; }
    /// The height of a deck so many metres along its road.
    static double at(const Deck& d, double s) { std::size_t i=1; while (i+1<d.s.size() && d.s[i]<s) ++i; return i<d.s.size() ? d.top[i-1]+(d.top[i]-d.top[i-1])*std::clamp((s-d.s[i-1])/std::max(d.s[i]-d.s[i-1],1e-9),0.,1.) : d.top[0]; }
    /// Half of what a deck is wide by itself: the carriageway and a hand's breadth; a walk comes on top of it.
    static double half(const Road& r) { return r.way>=Rail ? 2.1 : std::max(r.wide*.5,.9)+(r.way>=Pedestrian ? .15 : .3); }
    /// A short bridge of a town, on arches.
    static bool arched(const Road& r, double whole) { return r.way<Rail && r.way>Trunk && !r.link && !r.ramp && whole<62 && r.way!=Steps && (r.way<Pedestrian || r.wide>=2.4); }
    /// Lamps along a deck, now on one side and now on the other, the first after half a gap: clearDecks() puts them up and the shader of Cities.h lays their pools on the road, the side by the number of the road.
    static bool lit(const Road& r) { return detail::raised(r) && !r.known && r.way<=Living && r.way!=NoWay; }
    static double lampGap(const Road& r) { return r.way<=Trunk ? 38 : 30; }
    static bool walks(const Road& r) { return r.way>=Primary && r.way<=Living && !r.link; }
    static constexpr double kWalk=2.3;
    /// What stands up along the edges, as mesh() of Town.h draws it: f(road, one end, other end, height of its foot at both, height of its top at both), the ends in units of the cell. The foot is on the ground unless somebody can pass below.
    template <class F> void fences(F&& f) const {
        for (const auto& d:decks_) { const auto& r=c_.roads[std::size_t(d.road)]; const auto& l=r.line; const std::size_t n=l.size(); if (d.edge.size()!=n || d.side.size()!=n || n<2) continue; const bool rail=r.way>=Rail, fast=r.way<=Trunk;
            for (std::size_t i=1;i<n;++i) { const std::size_t j=i-1; if (d.edge[j][0].off+d.edge[j][1].off<.08 && d.edge[i][0].off+d.edge[i][1].off<.08) continue; const double t0=d.top[j]-d.ground[j], t1=d.top[i]-d.ground[i]; const bool air=d.air[i]!=0;
                for (int k=0;k<2;++k) { const auto &a=d.edge[j][std::size_t(k)], &b=d.edge[i][std::size_t(k)]; const double out=k ? -1 : 1, cut=a.inside!=b.inside ? std::clamp(a.deep/(a.deep-b.deep),0.,1.) : 0, from=a.inside && !b.inside ? cut : 0, to=b.inside && !a.inside ? cut : 1; if ((a.joined && b.joined) || (a.inside && b.inside) || (a.joined!=b.joined && std::fabs(a.off-b.off)>1.5) || to-from<.02) continue;
                    const auto part=[&](double t) { const double z0=out*a.off/unit_, z1=out*b.off/unit_; return std::array{std::lerp(l[j].x+d.side[j][0]*z0,l[i].x+d.side[i][0]*z1,t),std::lerp(l[j].y+d.side[j][1]*z0,l[i].y+d.side[i][1]*z1,t)}; };
                    const double kerb=a.walk && b.walk ? .14 : 0, liftA=std::max(t0,d.open[j] ? 3. : 0.), liftB=std::max(t1,d.open[i] ? 3. : 0.); const auto tall=[&](double t) { return (fast || rail ? .9 : 1.05)*std::clamp((std::lerp(liftA,liftB,t)-.35)/.9,0.,1.); }; if (tall(from)<.02 && tall(to)<.02) continue;
                    const auto top=[&](double t) { return std::lerp(a.top,b.top,t)+kerb; }; f(d.road,part(from),part(to),air ? top(from)-1 : std::lerp(d.ground[j],d.ground[i],from),air ? top(to)-1 : std::lerp(d.ground[j],d.ground[i],to),top(from)+tall(from),top(to)+tall(to)); } } }
    }
private:
    const Cell& c_; double unit_; std::vector<Deck> decks_; std::unordered_map<std::int32_t,int> of_; detail::Near up_;

    /// Open below only over what it crosses, if it is short; a viaduct wherever a man can walk under it. A ramp stands on a wall until a car has room below, then on piers: the wall would shut the street beside it.
    void lighten() {
        const auto key=[](Point p) { return (std::int64_t(p.x)<<32)^std::uint32_t(p.y); }; std::unordered_map<std::int64_t,int> free;
        for (auto& d:decks_) { const auto& r=c_.roads[std::size_t(d.road)]; const std::size_t n=std::min(r.line.size(),d.top.size()); d.air.assign(d.top.size(),r.known); const bool old=arched(r,d.s.back()); const double room=!r.ramp ? 2.6 : r.way>=Pedestrian ? 3 : 3.6;
            if (!r.known) for (std::size_t i=1;i<n;++i) d.air[i]=(!r.ramp && d.open[i-1] && d.open[i]) || (!old && !(r.ramp && r.way==Steps) && std::min(d.top[i-1]-d.ground[i-1],d.top[i]-d.ground[i])>room);
            for (std::size_t i=0;i<n;++i) free[key(r.line[i])]+=(i && d.air[i]) || (i+1<n && d.air[i+1]); }
        for (auto& d:decks_) { const auto& l=c_.roads[std::size_t(d.road)].line; const std::size_t n=std::min(l.size(),d.top.size()); if (n<2) continue; d.on[0]=d.air[1] && free[key(l[0])]>1; d.on[1]=d.air[n-1] && free[key(l[n-1])]>1; }
    }
    /// Where two decks lie side by side or over each other at one height, the lesser one ends at the edge of the greater, and a narrow gap is closed.
    void shape(const detail::Web& web) {
        const auto& R=c_.roads; const auto rank=[&](std::int32_t k) { const auto& r=R[std::size_t(k)]; return (r.way>=Rail ? 0. : r.way>=Pedestrian ? 1000. : 2000.-r.way*50-(r.link ? 400 : 0))+r.wide+k*1e-6; };
        for (std::size_t q=0;q<decks_.size();++q) { auto& d=decks_[q]; const auto& s=web.spans[q]; const auto& r=R[std::size_t(d.road)]; const double mine=half(r);
            for (std::size_t i=0;i<s.knots.size();++i) { const auto& n=web.knots[std::size_t(s.knots[i])]; const auto [ux,uy]=web.way(s,i); double stretch=1; if (i && i+1<s.knots.size()) { const auto& a=web.knots[std::size_t(s.knots[i-1])]; const double x=n.x-a.x, y=n.y-a.y, l=std::max(std::hypot(x,y),1e-9); stretch=1/std::max((x*ux+y*uy)/l,.6); }
                d.side.push_back({uy*stretch,-ux*stretch}); std::array<Edge,2> e; for (int k=0;k<2;++k) { e[std::size_t(k)]={mine+(walks(r) ? kWalk : 0),d.top[i],false,walks(r)}; double least=1e9; const double sx=k ? -uy : uy, sy=k ? ux : -ux, reach=30/unit_;
                    web.up().each(n.x-reach,n.y-reach,n.x+reach,n.y+reach,[&](const detail::Near::Piece& p) { if (p.road==d.road) return; const auto& o=R[std::size_t(p.road)]; const Point a=o.line[p.i-1], b=o.line[p.i]; const double dx=b.x-a.x, dy=b.y-a.y, l=std::max(std::hypot(dx,dy),1e-9); if (std::fabs(dx*ux+dy*uy)<.8*l) return;
                        const double det=dx*sy-dy*sx; if (std::fabs(det)<1e-9) return; const double t=((n.x-a.x)*sy-(n.y-a.y)*sx)/det; if (t<-.001 || t>1.001) return; const double off=((a.x+dx*t-n.x)*sx+(a.y+dy*t-n.y)*sy)*unit_, theirs=half(o); const bool greater=rank(p.road)>rank(d.road); if (off<0 || (off<.05 && !greater)) return;
                        const auto *w=web.span(p.road); const int u=web.knot(a), v=web.knot(b); if (!w || u<0 || v<0 || u==s.knots[i] || v==s.knots[i]) return; const double top=web.top(u)+(web.top(v)-web.top(u))*std::clamp(t,0.,1.); if (std::fabs(top-d.top[i])>.9) return; const double gap=off-theirs-mine; if (gap>detail::Web::gapOf(r,o) || off>=least) return; least=off;
                        auto& g=e[std::size_t(k)]; g.joined=true; g.walk=false; g.top=(top+d.top[i])*.5; g.off=gap>=0 ? mine+gap*.5+.02 : greater ? std::max(off-theirs,-mine) : mine; }); }
                if (const double over=-(e[0].off+e[1].off); over>0) e[0].off+=over*.5, e[1].off+=over*.5;
                d.edge.push_back(e); } }
        // Where a road joins another on the deck no parapet runs across, and of two surfaces in one place the lesser lies lower by a finger.
        for (std::size_t q=0;q<decks_.size();++q) { auto& d=decks_[q]; const auto& line=R[std::size_t(d.road)].line; for (std::size_t i=0;i<d.edge.size();++i) for (int k=0;k<2;++k) { auto& e=d.edge[i][std::size_t(k)]; const double out=(k ? -1 : 1)*e.off/unit_, x=line[i].x+d.side[i][0]*out, y=line[i].y+d.side[i][1]*out, reach=16/unit_;
            web.up().each(x-reach,y-reach,x+reach,y+reach,[&](const detail::Near::Piece& p) { if (p.road==d.road) return; const auto& o=R[std::size_t(p.road)]; const Point a=o.line[p.i-1], b=o.line[p.i]; const double dx=b.x-a.x, dy=b.y-a.y, t=std::clamp(((x-a.x)*dx+(y-a.y)*dy)/std::max(dx*dx+dy*dy,1e-9),0.,1.), deep=half(o)-.12-std::hypot(a.x+dx*t-x,a.y+dy*t-y)*unit_; if (deep<=e.deep) return; const int u=web.knot(a), v=web.knot(b); if (u<0 || v<0) return;
                const double top=web.top(u)+(web.top(v)-web.top(u))*t; if (std::fabs(top-e.top)>1.3) return; e.deep=deep; const bool first=!e.inside; e.inside=deep>=0; if (e.inside && first && rank(p.road)>rank(d.road)) e.top=std::min(e.top,top)-.03; }); } }
        // Two pieces of one road meet without a step: at a shared end both take the mean.
        struct End { int deck; bool last; double ux, uy; }; std::unordered_map<int,std::vector<End>> ends; for (std::size_t q=0;q<decks_.size();++q) { const auto& s=web.spans[q]; for (const bool last:{false,true}) { const std::size_t i=last ? s.knots.size()-1 : 0; const auto [x,y]=web.way(s,i); ends[s.knots[i]].push_back({int(q),last,last ? x : -x,last ? y : -y}); } }
        for (auto& [k,v]:ends) while (v.size()>1) { std::size_t a=0, b=0; double best=-.5; for (std::size_t i=0;i<v.size();++i) for (std::size_t j=i+1;j<v.size();++j) if (const double t=v[i].ux*v[j].ux+v[i].uy*v[j].uy; t<best) best=t, a=i, b=j; if (a==b) break; const End p=v[a], q=v[b]; v.erase(v.begin()+std::ptrdiff_t(b)); v.erase(v.begin()+std::ptrdiff_t(a));
            auto &d=decks_[std::size_t(p.deck)], &e=decks_[std::size_t(q.deck)]; const std::size_t i=p.last ? d.top.size()-1 : 0, j=q.last ? e.top.size()-1 : 0; double x=p.ux-q.ux, y=p.uy-q.uy; const double l=std::max(std::hypot(x,y),1e-9), g=1/std::max((p.ux*x+p.uy*y)/l,.6); x*=g/l; y*=g/l;      // out of p, into q
            d.side[i]=p.last ? std::array{y,-x} : std::array{-y,x}; e.side[j]=q.last ? std::array{-y,x} : std::array{y,-x};
            for (int k2=0;k2<2;++k2) { auto &m=d.edge[i][std::size_t(p.last ? k2 : 1-k2)], &w=e.edge[j][std::size_t(q.last ? 1-k2 : k2)]; m.off=w.off=(m.off+w.off)*.5; m.top=w.top=(m.top+w.top)*.5; m.joined=w.joined=m.joined && w.joined; m.inside=w.inside=m.inside && w.inside; m.deep=w.deep=std::min(m.deep,w.deep); } }
    }
};

inline std::function<double(int, double)> detail::fencesOf(const Cell& c, const detail::Bars& f) {
    const auto d=std::make_shared<const Decks>(c,[](double, double) { return 0.; }); d->fences([&](std::int32_t, std::array<double,2> a, std::array<double,2> b, double low0, double low1, double top0, double top1) { f(a,b,low0,low1,top0,top1); });
    return [d](int road, double s) { const auto* q=d->of(road); return q ? Decks::at(*q,s) : 0.; };
}
/// What stood on the ground a bridge now takes, and lamps along the bridges.
inline void clearDecks(Cell& c) {
    using namespace detail; const double unit=c.metres/kUnit; Near near; bool any=false; for (std::size_t k=0;k<c.roads.size();++k) if (raised(c.roads[k])) near.add(c.roads[k],std::int32_t(k)), any=true; if (!any) return;
    const auto under=[&](double x, double y, double more, bool ramps) { bool hit=false; const double e=26/unit; near.each(x-e,y-e,x+e,y+e,[&](const Near::Piece& p) { const auto& r=c.roads[std::size_t(p.road)]; if (hit || (ramps && !r.ramp)) return; const Point a=r.line[p.i-1], b=r.line[p.i]; const double dx=b.x-a.x, dy=b.y-a.y, t=std::clamp(((x-a.x)*dx+(y-a.y)*dy)/std::max(dx*dx+dy*dy,1e-9),0.,1.); hit=std::hypot(a.x+dx*t-x,a.y+dy*t-y)*unit<Decks::half(r)+(Decks::walks(r) ? Decks::kWalk : 0)+more; }); return hit; };
    std::erase_if(c.trees,[&](const Point& p) { return under(p.x,p.y,1.5,false); }); std::erase_if(c.wood,[&](const Sapling& t) { return under(t.at.x,t.at.y,1.5,false); });
    std::erase_if(c.lamps,[&](const Point& p) { return under(p.x,p.y,.3,false); }); std::erase_if(c.signals,[&](const Point& p) { return under(p.x,p.y,.2,true); }); std::erase_if(c.cars,[&](const Car& q) { if (q.road>=0) return false; const double l=std::max(double(std::hypot(q.dx,q.dy)),1e-9); if (q.kind>=Lamp) return under(q.at.x,q.at.y,1.3,false) || (q.kind==Lamp && under(q.at.x+q.dx/l*1.8/unit,q.at.y+q.dy/l*1.8/unit,0,false)); const double e=kCars[q.kind][0]*.4/unit/l; for (const double k:{-e,0.,e}) if (under(q.at.x+q.dx*k,q.at.y+q.dy*k,1.1,true)) return true; return false; });
    for (std::size_t k=0;k<c.roads.size();++k) { const auto& r=c.roads[k]; if (!Decks::lit(r)) continue; const double gap=Decks::lampGap(r); double left=gap*.5; int side=int(k&1); const double off=Decks::half(r);
        for (std::size_t i=1;i<r.line.size();++i) { const double dx=r.line[i].x-r.line[i-1].x, dy=r.line[i].y-r.line[i-1].y, l=std::max(std::hypot(dx,dy)*unit,1e-6); for (;left<l;left+=gap,side^=1) { const double t=left/l, s=side ? 1 : -1; Car q; q.at={std::int32_t(std::lround(r.line[i-1].x+dx*t+dy/l*off*s)),std::int32_t(std::lround(r.line[i-1].y+dy*t-dx/l*off*s))}; if (q.at.x<0 || q.at.y<0 || q.at.x>=kUnit || q.at.y>=kUnit) continue; q.dx=float(-dy/l*unit*s); q.dy=float(dx/l*unit*s); q.kind=Lamp; q.seed=std::uint8_t(i); q.kit=std::uint8_t(kit(c.lat,c.lon)); q.road=std::int32_t(k); c.cars.push_back(q); } left-=l; } }
}
} // namespace genesis::town
