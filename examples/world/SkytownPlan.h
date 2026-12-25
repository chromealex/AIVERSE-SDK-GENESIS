#pragma once
// The plan of Verenitsa, the city that hangs in the clouds of Eola (docs/eola.md): where hulls, terraces, houses, stalls and bridges stand, what is solid, what
// one walks on, and the ways the camera is led. Only numbers, no renderer: SkytownForm.h builds the bodies, Skytown.h draws them, tests/Skytown.cpp walks here.
#include "CampForm.h"
#include <array>
#include <vector>

namespace genesis::world::skytown {
using camp::V;
inline constexpr double kPi=planet::kPi;

/// Metres: x along the arc, y across it, z up; zero is the height where the air has 1.3 bar.
struct Hull { double x, y, z, r, half; int decks; };
inline constexpr int kHulls=7, kGores=28, kMain=3;
inline constexpr Hull kPlan[kHulls]={{-1130,250,-46,95,44,2},{-830,118,-22,130,58,3},{-452,30,4,170,74,3},{0,0,30,210,92,4},{452,30,8,170,74,3},{830,118,-26,130,58,3},{1130,250,-40,95,44,2}};
struct Deck { double z, wide, inner; };
inline constexpr Deck deck(const Hull& h, int k) { const double w=h.r*(.86-.17*k); return {h.z-h.half*.62-26-k*21,w,w-h.r*.30}; }
inline constexpr double kDeckThick=5.5, kEye=1.7, kBridgeHalf=3, kTongueHalf=3.5;

class Luck { std::uint32_t s_; public: explicit Luck(std::uint32_t s) : s_(s*2654435761u+1) {} double operator()(double a=0, double b=1) { s_^=s_<<13; s_^=s_>>17; s_^=s_<<5; return a+(b-a)*double(s_>>8)/16777216.; } };
inline V polar(const Hull& h, double t, double r, double z) { return {h.x+r*std::cos(t),h.y+r*std::sin(t),z}; }
inline double hyp(V p) { return std::sqrt(camp::dot(p,p)); }

/// What stands on a terrace: its middle at the angle t and radius r, `deep` along the radius, `wide` across it.
struct House { enum Kind { Home, Shop, Stall } kind; double t, r, deep, wide, tall; bool boat, slate; double face; };      // face: 1 to the rail, -1 to the middle
/// The way through the ring of houses into the hall under the main hull, and the workshop one may walk into, on its upper terrace.
inline constexpr double kGate=-kPi/2, kGateHalf=5, kShopAt=-1.07, kShopDeep=12, kShopWide=13, kShopTall=4.5, kWallThick=.35;
inline double shopR() { return deck(kPlan[kMain],0).inner+4+kShopDeep/2; }
inline const std::vector<House>& houses(int number, int k) {
    static const auto all=[] { std::array<std::array<std::vector<House>,4>,kHulls> a;
        for (int n=0;n<kHulls;++n) for (int k=0;k<kPlan[n].decks;++k) { auto& v=a[std::size_t(n)][std::size_t(k)]; if (n==kMain && k==3) continue;      // the lowest terrace of the main hull is the floor of the hall
            const Deck d=deck(kPlan[n],k); Luck luck(std::uint32_t(n*8+k+7)); const double back=d.inner+2; double turn=-kPi;
            while (turn<kPi-.02) { const double w=luck(9,17), step=w/(back+8), t=turn+step/2, gap=luck()<.22 ? luck(5,10)/back : 0, deep=luck(9,std::min(15.,std::max(10.,(d.wide-d.inner)*.42))); const int floors=1+int(luck(0,k ? 2.6 : 3.2)); const bool slate=luck()>=.68, boat=luck()<.55; turn+=step+gap; if (turn>kPi+.02) break;
                const auto free=[&](double at, double half) { return std::fabs(t-at)*(back+8)>w/2+half; };
                if (n==kMain && k<3 && (!free(kGate,kGateHalf) || (k==0 && !free(kShopAt,kShopWide/2+.5)))) continue;
                v.push_back({House::Home,t,back+deep/2+2,deep,w*.93,std::min(floors*3.6+.6,14.),boat,slate,1}); }
            if (n!=kMain) continue;
            if (k==0) v.push_back({House::Shop,kShopAt,shopR(),kShopDeep,kShopWide,kShopTall,false,false,1});
            if (k==1) for (const double r:{137.6,118.}) { const double step=5.2/r; for (double t=kGate-.72;t<kGate+.72;t+=step) if (std::fabs(t-kGate)*r>kGateHalf+1.6) v.push_back({House::Stall,t,r,2.4,3.6,2.9,false,luck()<.5,r>130 ? -1. : 1.}); } }
        return a; }();
    return all[std::size_t(number)][std::size_t(k)];
}
/// A long tongue where airboats lie, at both ends of the string; five to a hull.
struct Tongue { V at, along, across; double length; };
inline Tongue tongue(int number, int i) { const Hull& h=kPlan[number]; const Deck e=deck(h,0); const double t=(number ? 0 : kPi)+(i-2)*.36, l=74-9*std::abs(i-2); return {polar(h,t,e.wide+l/2,e.z),{std::cos(t),std::sin(t),0},{-std::sin(t),std::cos(t),0},l}; }
/// A bridge between hull n and the next: where it is, t from 0 to 1. It hangs 5 % of its length.
struct Bridge { V a, b, side; double length; V at(double t, double up=0) const { return a+(b-a)*t+V{0,0,up-4*t*(1-t)*length*.05}; } };
inline Bridge bridge(int n) { const Hull &p=kPlan[n], &q=kPlan[n+1]; const Deck d=deck(p,0), e=deck(q,0); const V w=camp::unit({q.x-p.x,q.y-p.y,0}); Bridge b; b.a=V{p.x,p.y,d.z}+w*d.wide; b.b=V{q.x,q.y,e.z}-w*e.wide; b.side={-w.y,w.x,0}; b.length=hyp(b.b-b.a); return b; }
/// Airboats: place, the turn of the nose, length.
inline constexpr double kBoats[][5]={{-1330,-40,-70,.5,46},{-760,-420,-60,.25,38},{-1390,330,-96,3.0,40},{-120,-520,-130,-.2,30},{360,-330,-40,2.7,34},{1390,260,-90,.1,44},{700,-700,60,2.9,42},{-240,-330,150,.4,26}};
/// Columns under the gallery of the hall.
inline constexpr int kColumns=14; inline constexpr double kColumnR=48.5, kColumn=.8;
/// Rings of lamps that hang from the hull over the hall: radius and height.
inline constexpr double kRings[][2]={{11,-66},{19,-72},{27,-78}};

// ---- what is solid
inline double box(double x, double y, double z) { return std::max({x,y,z})<0 ? std::max({x,y,z}) : std::hypot(std::max(x,0.),std::max(y,0.),std::max(z,0.)); }
/// Inside the workshop: a from its middle to the street, o along the street, z over the floor.
struct Hole { double a0, a1, o0, o1, z0, z1; };
inline constexpr Hole kDoor{4,8,-5.3,-3.5,0,2.5}, kWindow{5.3,6.3,-2.2,5.2,.95,3.1}, kBack{-6.3,-5.3,-3.2,3.2,1,3};
/// Its furniture, as boxes: the bench under the window, the table, shelves, the stove.
inline constexpr Hole kThings[]={{4.3,5.5,-1.8,5.0,0,.95},{-1.2,.6,-.4,2.4,0,.8},{-5.4,-.5,5.45,6.1,0,3.2},{-5.6,-4.4,-6.0,-4.6,0,1.5},{-2.0,-.4,-6.2,-4.3,0,1.2}};
inline double within(const Hole& h, double a, double o, double z) { return box(std::fabs(a-(h.a0+h.a1)/2)-(h.a1-h.a0)/2,std::fabs(o-(h.o0+h.o1)/2)-(h.o1-h.o0)/2,std::fabs(z-(h.z0+h.z1)/2)-(h.z1-h.z0)/2); }
inline double shop(double a, double o, double z) {
    const double shell=box(std::fabs(a)-kShopDeep/2,std::fabs(o)-kShopWide/2,std::fabs(z-kShopTall/2)-kShopTall/2), room=box(std::fabs(a)-kShopDeep/2+kWallThick,std::fabs(o)-kShopWide/2+kWallThick,std::fabs(z-2.05)-2.05), door=within(kDoor,a,o,z);
    double best=std::max(shell,-std::min(room,door)); for (const auto& t:kThings) best=std::min(best,within(t,a,o,z)); return best;
}
/// Metres from a place to the nearest thing one cannot pass: below zero inside. Never more than the true way, so the camera may trust it.
inline double solid(V p) {
    double best=1e9;
    for (int n=0;n<kHulls;++n) { const Hull& h=kPlan[n];
        const double x=p.x-h.x, y=p.y-h.y, r=std::hypot(x,y), z=p.z-h.z; if (std::hypot(r,z)>h.r*2.2+best) continue;
        const double half=h.half*(z<0 ? .80 : 1.08)+1, wide=h.r*1.04, k0=std::hypot(r/wide,z/half), k1=std::hypot(r/(wide*wide),z/(half*half)); best=std::min(best,k1>1e-9 ? std::max(k0*(k0-1)/k1*.5,std::hypot(std::max(r-wide,0.),std::max(std::fabs(z)-half,0.))) : -half);
        for (int k=0;k<h.decks;++k) { const Deck d=deck(h,k); const auto ring=[&](double in, double out, double low, double high) { const double a=std::max(in-r,r-out), b=std::max(low-p.z,p.z-high); return std::max(a,b)<0 ? std::max(a,b) : std::hypot(std::max(a,0.),std::max(b,0.)); }; best=std::min(best,ring(d.inner,d.wide+.8,d.z-kDeckThick,d.z));
            if (ring(d.inner+4,d.wide-6,d.z,d.z+18)<best) for (const auto& q:houses(n,k)) { const double c=std::cos(q.t), s=std::sin(q.t), a=x*c+y*s-q.r, o=y*c-x*s, up=p.z-d.z, tall=q.tall+(q.boat ? 3.6 : q.kind==House::Home ? 1.6 : 0);
                const double b=box(std::fabs(a)-q.deep/2-(q.boat ? .8 : 0),std::fabs(o)-q.wide/2,std::fabs(up-tall/2)-tall/2); if (b<best) best=std::min(best,q.kind==House::Shop ? shop(a,o,up) : b); } }
        if (n==kMain && r<60 && p.z<-90) { const Deck d=deck(h,3); const double turn=std::atan2(y,x)/(2*kPi)*kColumns-.5, t=(std::round(turn)+.5)/kColumns*2*kPi; best=std::min(best,std::max(std::hypot(x-kColumnR*std::cos(t),y-kColumnR*std::sin(t))-kColumn,std::fabs(p.z-d.z-8)-8.)); }
        if (n==kMain && r<60 && p.z<0) for (const auto& q:kRings) best=std::min(best,std::hypot(r-q[0],p.z-q[1])-.6);
        if (!n || n==kHulls-1) for (int i=0;i<5;++i) { const Tongue t=tongue(n,i); const V q=p-t.at; best=std::min(best,box(std::fabs(camp::dot(q,t.along))-t.length/2,std::fabs(camp::dot(q,t.across))-kTongueHalf,std::fabs(q.z+.25)-.25)); } }
    for (int n=0;n+1<kHulls;++n) { const Bridge b=bridge(n); const V d=b.b-b.a; const double t=std::clamp(camp::dot(p-b.a,d)/camp::dot(d,d),0.,1.); const V q=p-b.at(t); const double o=std::fabs(camp::dot(q,b.side)), u=std::max(-.3-q.z,q.z), along=std::fabs(camp::dot(q,camp::unit({d.x,d.y,0}))); best=std::min(best,(std::max(o-kBridgeHalf,u)<0 && along<.5) ? std::max(o-kBridgeHalf,u) : std::hypot(std::hypot(std::max(o-kBridgeHalf,0.),std::max(u,0.)),along)*.9); }
    for (const auto& b:kBoats) { const V q=p-V{b[0],b[1],b[2]}; const double c=std::cos(b[3]), s=std::sin(b[3]), l=b[4], along=std::clamp(q.x*c+q.y*s,-l*.4,l*.4); best=std::min(best,hyp(q-V{along*c,along*s,-l*.04})-l*.21); }
    return best;
}
/// The way out from the nearest solid.
inline V away(V p) { const double e=.02; const V g{solid(p+V{e,0,0})-solid(p-V{e,0,0}),solid(p+V{0,e,0})-solid(p-V{0,e,0}),solid(p+V{0,0,e})-solid(p-V{0,0,e})}; const double l=hyp(g); return l>1e-9 ? g*(1/l) : V{0,0,1}; }
/// Nobody comes nearer to a solid than this: moved out of it.
inline V clear(V p, double room=.32) { for (int i=0;i<12;++i) { const double g=solid(p); if (g>=room) break; p=p+away(p)*(room-g+.002); } return p; }

// ---- what one walks on
/// The floor under a place, no higher than half a metre over it; below -1e8: none. edge: metres one keeps from a rail.
inline double floorUnder(V p, double edge=0) {
    double best=-1e9; const auto have=[&](double z) { if (z<=p.z+.5) best=std::max(best,z); };
    for (int n=0;n<kHulls;++n) { const Hull& h=kPlan[n]; const double r=std::hypot(p.x-h.x,p.y-h.y); if (r>h.r+90) continue;
        for (int k=0;k<h.decks;++k) { const Deck d=deck(h,k); if (r>d.inner+edge && r<d.wide-edge) have(d.z); }
        if (!n || n==kHulls-1) for (int i=0;i<5;++i) { const Tongue t=tongue(n,i); const V q=p-t.at; const double a=camp::dot(q,t.along); if (a>-t.length/2-1.5 && a<t.length/2-edge && std::fabs(camp::dot(q,t.across))<kTongueHalf-edge*.6) have(t.at.z); } }
    for (int n=0;n+1<kHulls;++n) { const Bridge b=bridge(n); const V d=b.b-b.a; const double t=camp::dot(p-b.a,d)/camp::dot(d,d), more=1.5/b.length; if (t<-more || t>1+more) continue; const V q=b.at(std::clamp(t,0.,1.)); if (std::fabs(camp::dot(p-q,b.side))<kBridgeHalf-edge) have(q.z); }
    return best;
}
/// A step of somebody on foot: over a rail there is no way, along it there is.
inline V stride(V from, V to) {
    const auto stands=[&](V p) { return p.z-floorUnder({p.x,p.y,from.z},.45)<kEye+1.6; }; if (stands(to) || !stands(from)) return to;
    const Hull* h=kPlan; for (const auto& q:kPlan) if (std::hypot(from.x-q.x,from.y-q.y)<std::hypot(from.x-h->x,from.y-h->y)) h=&q;
    const V go=to-from, out=camp::unit({from.x-h->x,from.y-h->y,0}), round{-out.y,out.x,0}; V p=from+round*camp::dot(go,round); p.z=to.z; const double r=std::hypot(from.x-h->x,from.y-h->y), now=std::hypot(p.x-h->x,p.y-h->y); p.x=h->x+(p.x-h->x)*r/now; p.y=h->y+(p.y-h->y)*r/now;      // along the rail, not off its curve
    if (stands(p)) return p; p=from+out*camp::dot(go,out); p.z=to.z; if (stands(p)) return p; return {from.x,from.y,to.z};
}

// ---- where the camera is led
enum Stop { Out, Front, Terrace, Workshop, Market, Hall, Crossing, Moorings, Under, kStops };
struct Node { V at, look; int stop; };      // look: a place, for stops only
struct Ways { std::vector<Node> nodes; std::vector<std::array<int,2>> edges; };
inline const Ways& ways() {
    static const Ways all=[] { Ways w; const Hull& h=kPlan[kMain]; const Deck d0=deck(h,0), d1=deck(h,1), d3=deck(h,3);
        const auto node=[&](V at, int stop=-1, V look={}) { w.nodes.push_back({at,look,stop}); return int(w.nodes.size())-1; }; const auto edge=[&](int a, int b) { w.edges.push_back({a,b}); };
        const auto line=[&](int from, std::initializer_list<V> l) { for (const V& p:l) { const int k=node(p); edge(from,k); from=k; } return from; }; const auto last=[&](int from, V at, int stop, V look) { const int k=node(at,stop,look); edge(from,k); return k; };
        const auto on=[&](double t, double r, const Deck& d, double up=kEye) { return polar(h,t,r,d.z+up); };
        const int far=node({-1420,-1080,60},Out,{-120,60,-30}), front=last(far,{70,-600,25},Front,{0,0,-32});
        const int rail=line(front,{{0,-212,d0.z+7}}), street=line(rail,{on(kGate,166,d0)}), terrace=last(street,on(-1.32,164,d0),Terrace,on(-.98,151,d0,4.5));
        const double c=std::cos(kShopAt), s=std::sin(kShopAt), r=shopR(); const auto in=[&](double a, double o, double z) { return V{h.x+c*(r+a)-s*o,h.y+s*(r+a)+c*o,d0.z+z}; };
        const int porch=line(terrace,{in(16,-7,kEye),in(9.5,-4.4,kEye)}); last(line(porch,{in(5.8,-4.4,1.6)}),in(3.0,-4.2,1.65),Workshop,in(-1.8,2.4,1.25));
        const int walk=line(terrace,{on(-.98,166,d0),on(-.72,166,d0),on(-.45,166,d0),on(-.18,166,d0)}); const Bridge b=bridge(kMain); const V sail=camp::unit(b.b-b.a); last(line(walk,{b.a-sail*7+V{0,0,kEye},b.at(.12,kEye)}),b.at(.36,kEye)+b.side*1.2,Crossing,b.at(1,9));
        const int gate=line(street,{on(kGate,140,d0),on(kGate,121,d0,2.3)}); last(line(gate,{{0,-100,d0.z-1},{2,-66,-62},{4,-41,-76},{4,-38,-100}}),{3,-34,d3.z+kEye+.4},Hall,{-8,22,-93});
        const int below=line(rail,{{-4,-194,d0.z-10},{0,-160,d1.z+5.5},{0,-142,d1.z+2.2},on(kGate,128,d1)}); last(line(below,{on(kGate-.10,128,d1)}),on(kGate-.17,128.5,d1),Market,on(kGate-.34,139,d1,2.0));
        const Tongue t=tongue(kHulls-1,2); last(line(front,{{560,-520,10},{1060,-330,20},{1345,-60,-40},{1332,205,-78}}),t.at+t.along*(t.length/2-6)+V{0,-1.4,kEye},Moorings,{1010,215,-52});
        last(line(front,{{230,-520,-190}}),{250,-430,-320},Under,{0,10,-90});
        return w; }();
    return all;
}
inline int nodeOf(int stop) { const auto& n=ways().nodes; for (std::size_t i=0;i<n.size();++i) if (n[i].stop==stop) return int(i); return 0; }
/// Nothing stands on the straight line between two places.
inline bool sees(V a, V b, double room=.3) { const V d=b-a; const double l=hyp(d); if (l<1e-6) return true; for (double t=0;t<l;) { const double g=solid(a+d*(t/l)); if (g<room) return false; t+=std::max(g-room*.5,.05); } return true; }

/// The camera led to a stop along the ways above, soft at both ends, slow where it is narrow. The eyes look ahead and turn to the sight as it comes near.
class Ride {
public:
    bool on() const { return on_; }
    int stop() const { return stop_; }
    double left() const { return on_ ? length_-way_ : 0; }
    static V place(int stop) { return ways().nodes[std::size_t(nodeOf(stop))].at; }
    static V sight(int stop) { const auto& n=ways().nodes[std::size_t(nodeOf(stop))]; return camp::unit(n.look-n.at); }
    void quit() { on_=false; }
    /// look: where the eyes are turned now, unit.
    void start(V eye, V look, int stop) {
        const auto& w=ways(); const std::size_t n=w.nodes.size(); const int goal=nodeOf(stop); stop_=stop; look_=look; way_=speed_=0; on_=true;
        std::vector<double> far(n,1e18); std::vector<int> next(n,-1); std::vector<bool> done(n); far[std::size_t(goal)]=0;      // Dijkstra from the goal
        for (std::size_t k=0;k<n;++k) { int at=-1; for (std::size_t i=0;i<n;++i) if (!done[i] && (at<0 || far[i]<far[std::size_t(at)])) at=int(i); done[std::size_t(at)]=true;
            for (const auto& e:w.edges) for (int s=0;s<2;++s) if (e[std::size_t(s)]==at) { const int o=e[std::size_t(1-s)]; const double l=far[std::size_t(at)]+hyp(w.nodes[std::size_t(o)].at-w.nodes[std::size_t(at)].at); if (l<far[std::size_t(o)]) { far[std::size_t(o)]=l; next[std::size_t(o)]=at; } } }
        int from=-1; double best=1e18; for (int open=1;open>=0 && from<0;--open) for (std::size_t i=0;i<n;++i) { const double l=hyp(w.nodes[i].at-eye)*1.05+far[i]; if (l<best && (!open || sees(eye,w.nodes[i].at))) { best=l; from=int(i); } }
        for (std::size_t i=0;i<n;++i) if (hyp(w.nodes[i].at-eye)<4) from=int(i);
        std::vector<V> p{eye}; for (int i=from;i>=0;i=next[std::size_t(i)]) if (const V q=w.nodes[std::size_t(i)].at;hyp(q-p.back())>.3) p.push_back(q);
        if (p.size()<2) p.push_back(eye+V{0,0,.01}); lay(p);
    }
    void step(double dt) {
        if (!on_) return; const double room=std::max(solid(at(way_)),.3), left=length_-way_, fast=std::clamp(room*1.5+3,4.2,260.), v=std::min({fast,std::sqrt(2*std::max(fast*.35,2.)*std::max(left,0.))+.05,speed_+std::max(speed_*.9,3.)*dt}); speed_+=(v-speed_)*(1-std::exp(-dt*6)); way_=std::min(way_+speed_*dt,length_);
        const double turns=std::clamp(speed_*1.6,2.,60.), near=1-std::clamp((left-turns*.6)/(turns*1.6),0.,1.); V ahead=camp::unit(at(std::min(way_+std::max(speed_*1.1,2.),length_))-at(way_)); if (left<1) ahead=sight(stop_);
        { const double flat=std::hypot(ahead.x,ahead.y), own=std::max(.4-flat,0.), k=std::max(std::hypot(look_.x,look_.y),1e-3); ahead.x+=look_.x/k*own; ahead.y+=look_.y/k*own; const double h=std::hypot(ahead.x,ahead.y); ahead.z=std::clamp(ahead.z,-.45*h,.35*h); }      // straight up or down the eyes stay ahead, not at the feet
        const V want=camp::unit(ahead*(1-near)+sight(stop_)*near); const double c=std::clamp(camp::dot(want,look_),-1.,1.), a=std::acos(c), by=std::min(a*(1-std::exp(-dt*2.2)),dt*.95); if (a>1e-5) { V side=want-look_*c; if (hyp(side)<1e-6) side={-look_.y,look_.x,1e-3}; side=camp::unit(side); look_=camp::unit(look_*std::cos(by)+side*std::sin(by)); }
        if (left<.02 && a<.003) on_=false;
    }
    V eye() const { return at(way_); }
    V look() const { return look_; }
private:
    /// A smooth line through the places (centripetal Catmull and Rom), measured in steps of its length.
    void lay(const std::vector<V>& p) {
        line_.clear(); const auto q=[&](int i) { return i<0 ? p[0]*2-p[1] : i>=int(p.size()) ? p.back()*2-p[p.size()-2] : p[std::size_t(i)]; }; std::vector<V> fine;
        for (int i=0;i+1<int(p.size());++i) { const V a=q(i-1), b=q(i), c=q(i+1), d=q(i+2); const double t1=std::sqrt(std::max(hyp(b-a),1e-3)), t2=t1+std::sqrt(std::max(hyp(c-b),1e-3)), t3=t2+std::sqrt(std::max(hyp(d-c),1e-3));
            for (int k=0;k<48;++k) { const double t=t1+(t2-t1)*k/48; const auto mix=[&](V u, V v, double x, double y) { return u*((y-t)/(y-x))+v*((t-x)/(y-x)); }; const V e=mix(a,b,0,t1), f=mix(b,c,t1,t2), g=mix(c,d,t2,t3); fine.push_back(mix(mix(e,f,0,t2),mix(f,g,t1,t3),t1,t2)); } }
        fine.push_back(p.back()); length_=0; line_.push_back({fine[0],0}); for (std::size_t i=1;i<fine.size();++i) { length_+=hyp(fine[i]-fine[i-1]); line_.push_back({fine[i],length_}); }
    }
    V at(double s) const { std::size_t a=0, b=line_.size()-1; while (b-a>1) { const std::size_t m=(a+b)/2; (line_[m].s<=s ? a : b)=m; } const double l=line_[b].s-line_[a].s; return line_[a].p+(line_[b].p-line_[a].p)*(l>1e-9 ? std::clamp((s-line_[a].s)/l,0.,1.) : 1.); }
    struct Point { V p; double s; }; std::vector<Point> line_; V look_{0,1,0}; double length_=0, way_=0, speed_=0; int stop_=0; bool on_=false;
};
} // namespace genesis::world::skytown
