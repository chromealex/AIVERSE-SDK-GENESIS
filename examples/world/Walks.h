#pragma once
// Who is on the streets of a city, out of what its people have to do (src/Trips.h, docs/trips.md). Dwellers.h knows some hundreds of residents one by one round the old middle; everybody else who
// is out of doors is told here: from the ways that are drawn a net is made, each need gets its ways through it, and in every moment as many are on them as leave the houses in that hour. No renderer.
//
//   walks::Crowd c; c.set(std::move(paths));                   Paths come out of a worker (WalksOf.h) with the settlement (Township.h)
//   c.step(eye, dt, hour, dayHours); c.all()                   those near the eye, metres of the town, x east, z north
//
// Somebody leaves a door, goes the whole way along the streets and in at another door; nobody turns up in the open. The same moment does not come twice, but the shares do.
#include "AbodePlan.h"
#include "../../src/Nation.h"
#include "../../src/TripKinds.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace genesis::world::walks {
namespace trips=aiverse::genesis::trips; namespace nation=aiverse::genesis::nation;
struct Spot { float x=0, z=0; };
struct Link { std::int32_t a=0, b=0; float m=0, wide=2; float feet=0, wheels=0; bool path=false; };      // feet, wheels: of everybody, a day, both ways; path: nobody has laid it, they go there all the same
/// One need, as plain memory.
struct Errand { trips::What what=trips::What::Work; trips::Go go=trips::Go::Foot; std::uint8_t pad[2]{}; float thereKg=0, backKg=0, young=0, old=0, mps=1.3f; std::array<float,trips::kHours> leave{}, home{}; };
/// Numbers of any size in one byte, right to a sixteenth.
inline std::uint8_t squeezed(double v) { return v<=1e-5 ? std::uint8_t(0) : std::uint8_t(std::clamp(std::round(std::log(v*1e5)*8.4)+1,1.,255.)); }
inline double loosed(std::uint8_t v) { static const auto all=[] { std::array<double,256> o{}; for (int i=1;i<256;++i) o[std::size_t(i)]=std::exp((i-1)/8.4)*1e-5; return o; }(); return all[v]; }
/// The ways of one need to one place, or to the nearest of many. next: from each node along which of its links (Paths::star()), 255: there, or nobody goes; out: ways that begin there in a day, by: all that go on from there, squeezed(). Of those whom nobody else tells.
struct Stream { std::int32_t errand=0; std::vector<std::uint8_t> next; std::vector<std::uint8_t> out, by; };
struct Paths { std::vector<Spot> nodes; std::vector<Link> links; std::vector<Errand> errands; std::vector<Stream> streams; double loadKg=20, bodyM=1.7, people=0; bool any() const { return !streams.empty(); }
    struct Star { std::vector<std::int32_t> from, link; };      // the links at each node, one after the other
    Star star() const { Star s; s.from.assign(nodes.size()+1,0); for (const auto& l:links) { ++s.from[std::size_t(l.a)+1]; ++s.from[std::size_t(l.b)+1]; } for (std::size_t i=1;i<s.from.size();++i) s.from[i]+=s.from[i-1]; s.link.resize(links.size()*2); auto at=s.from; for (std::size_t e=0;e<links.size();++e) for (int i:{links[e].a,links[e].b}) s.link[std::size_t(at[std::size_t(i)]++)]=std::int32_t(e); return s; }
    std::size_t bytes() const { std::size_t n=nodes.size()*sizeof(Spot)+links.size()*sizeof(Link)+errands.size()*sizeof(Errand); for (const auto& s:streams) n+=s.next.size()*3; return n; } };

namespace detail {
inline double dice(std::uint64_t a, std::uint64_t b) { std::uint64_t z=a+0x9e3779b97f4a7c15ull*(b+1); z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return double((z^z>>31)>>11)*0x1p-53; }
}

/// Those who are out now, near the eye. Nothing far off is reckoned: whoever comes from there comes in over the rim, as many as go that way in that hour.
class Crowd {
public:
    static constexpr double kReach=420, kKeep=560;      // metres from the eye: handed out; kept
    static constexpr std::size_t kMost=4000;
    // GIVEN(walks-room): half of one of them in a second passes over a metre of the width of a street without pushing (Fruin 1971: 23 to 33 a minute for the third of his six levels); for whoever does not fit the way lies under the ground or over the roofs.
    static constexpr double kPasses=.5;
    struct One { std::uint32_t id=0; int errand=0; double x=0, z=0, turn=0, walked=0, pace=1.3; float kg=0, age=.5f; bool cart=false, child=false, old=false, home=false; };      // age: share of a life; turn: radians from north towards east; home: on the way back
    void set(Paths p) { p_=std::move(p); star_=p_.star(); now_.clear(); here_.clear(); near_.clear(); rim_.clear(); fresh_=true; peak_=0;
        for (std::size_t i=0;i<p_.streams.size();++i) for (const auto v:{&p_.streams[i].next}) if (v->size()!=p_.nodes.size()) return clear(); }
    void clear() { p_={}; star_={}; now_.clear(); here_.clear(); near_.clear(); rim_.clear(); }
    bool any() const { return p_.any(); }
    const Paths& paths() const { return p_; }
    /// eye: metres of the town. hour: 0..24 of its day. A leap of the clock or of the eye begins anew.
    void step(nation::Point eye, double dt, double hour, double dayHours) {
        here_.clear(); if (!any()) return; const bool leap=fresh_ || std::fabs(std::remainder(hour-hour_,24.))>.6 || std::hypot(eye.x-mid_.x,eye.z-mid_.z)>kKeep; hour_=hour; if (leap) { now_.clear(); mid_=eye; fresh_=false; survey(dayHours); fill(dayHours,-1,eye); } else if (std::hypot(eye.x-mid_.x,eye.z-mid_.z)>kKeep-kReach-30) { const auto was=mid_; mid_=eye; survey(dayHours); std::erase_if(now_,[&](const Walker& q) { return !in(q.one.x,q.one.z); }); fill(dayHours,kKeep,was); }
        for (auto& r:rim_) { const auto& e=p_.errands[std::size_t(p_.streams[std::size_t(r.stream)].errand)]; r.owed+=r.day*thin_*rate(r.home ? e.home : e.leave,hour,dayHours)*dt; for (int k=0;r.owed>0 && k<20;++k) { r.owed-=1; send(r,-1); } if (r.owed>0) r.owed=0; }
        std::size_t keep=0; for (std::size_t i=0;i<now_.size();++i) { auto& q=now_[i]; q.s+=q.one.pace*dt; q.one.walked+=q.one.pace*dt; if (!go(q)) continue; aim(q,dt); if (keep!=i) now_[keep]=now_[i]; ++keep; } now_.resize(keep);
        for (const auto& q:now_) if (std::hypot(q.one.x-eye.x,q.one.z-eye.z)<kReach) here_.push_back(q.one);
    }
    const std::vector<One>& all() const { return here_; }
    std::size_t kept() const { return now_.size(); }
    /// The share of those who should be there that the streets near the eye have room for.
    double thin() const { return thin_; }
private:
    /// On its way from node a over link e to the node beyond; the piece before and the one after, for the bend.
    struct Walker { One one; std::int32_t stream=0, a=0, link=-1, was=-1, then=-1; double s=0; float side=0; };
    struct Source { std::int32_t stream=0, node=0, link=-1; bool home=false; double day=0, owed=0; };      // link: whoever comes over the rim comes along it, -1: out of a door or a workplace at the node
    Paths p_; Paths::Star star_; std::vector<Walker> now_; std::vector<One> here_; std::vector<std::int32_t> near_; std::vector<Source> rim_; nation::Point mid_; double hour_=0, thin_=1, peak_=0; bool fresh_=true; std::uint64_t count_=0;
    double luck() { return detail::dice(++count_,0x77); }
    bool in(double x, double z) const { return std::hypot(x-mid_.x,z-mid_.z)<kKeep; } bool in(int i) const { return in(p_.nodes[std::size_t(i)].x,p_.nodes[std::size_t(i)].z); }
    int beyond(int e, int i) const { const auto& l=p_.links[std::size_t(e)]; return l.a==i ? l.b : l.a; }
    int next(const Stream& s, int i) const { const int k=s.next[std::size_t(i)]; return k==255 ? -1 : star_.link[std::size_t(star_.from[std::size_t(i)]+k)]; }
    /// Share of the ways of a day that begin in a second of it, without steps from hour to hour.
    static double rate(const std::array<float,trips::kHours>& h, double hour, double dayHours) { const double t=hour-.5, f=t-std::floor(t); const int a=(int(std::floor(t))%24+24)%24; return (h[std::size_t(a)]*(1-f)+h[std::size_t((a+1)%24)]*f)*24/(std::max(dayHours,.1)*3600); }
    double metre(const One& q) const { return std::max(q.pace,.05); }
    /// What lies within reach: the links, where somebody comes in over the rim or out of a door, and how much of it all the streets have room for.
    void survey(double dayHours) {
        near_.clear(); rim_.clear(); for (std::size_t e=0;e<p_.links.size();++e) if (in(p_.links[e].a) || in(p_.links[e].b)) near_.push_back(std::int32_t(e)); std::vector<std::int32_t> nodes; for (int e:near_) for (int i:{p_.links[std::size_t(e)].a,p_.links[std::size_t(e)].b}) nodes.push_back(i); std::sort(nodes.begin(),nodes.end()); nodes.erase(std::unique(nodes.begin(),nodes.end()),nodes.end());
        std::unordered_map<std::int32_t,double> busy; double heads=0; for (std::size_t k=0;k<p_.streams.size();++k) { const auto& s=p_.streams[k]; const auto& e=p_.errands[std::size_t(s.errand)]; double top=0; for (int h=0;h<24;++h) top=std::max({top,double(e.leave[std::size_t(h)]),double(e.home[std::size_t(h)])}); top*=24/(std::max(dayHours,.1)*3600);
            for (int i:nodes) { const double out=loosed(s.out[std::size_t(i)]); const int l=next(s,i); if (l>=0) { const double by=loosed(s.by[std::size_t(i)]); busy[l]+=by*top; heads+=by*top*p_.links[std::size_t(l)].m/std::max(e.mps,.05f); const int j=beyond(l,i); if (!in(i) && in(j)) rim_.push_back({std::int32_t(k),i,l,false,by,0}); if (in(i) && !in(j)) rim_.push_back({std::int32_t(k),j,l,true,by,0}); if (in(i) && out>0) rim_.push_back({std::int32_t(k),i,-1,false,out,0}); }
                else if (in(i)) { const double by=loosed(s.by[std::size_t(i)])-out; if (by>1e-4) rim_.push_back({std::int32_t(k),i,-1,true,by,0}); } } }
        // The streets that are fuller than they can be take their share from all: of those who are on the way each goes a long piece of it.
        std::vector<std::pair<double,double>> full; double sum=0; for (const auto& [l,v]:busy) { const double c=v/(kPasses*std::max(p_.links[std::size_t(l)].wide-.4*p_.bodyM/1.7,.3)); full.push_back({c,v*p_.links[std::size_t(l)].m}); sum+=v*p_.links[std::size_t(l)].m; } std::sort(full.rbegin(),full.rend()); thin_=1; for (const auto& [c,v]:full) { sum-=v; thin_=std::min(1.,1/std::max(c,1e-9)); if (sum<.75*(sum+v) || c<1) break; } thin_=std::min(thin_,double(kMost)*.8/std::max(heads,1.)); for (auto& r:rim_) r.owed=-luck()*1.0; }
    /// Those who are on their way already. outside: only where nobody was kept, so far from the old middle.
    void fill(double dayHours, double outside, nation::Point was) {
        for (std::size_t k=0;k<p_.streams.size();++k) { const auto& s=p_.streams[k]; const auto& e=p_.errands[std::size_t(s.errand)]; for (int l:near_) for (int i:{p_.links[std::size_t(l)].a,p_.links[std::size_t(l)].b}) if (next(s,i)==l) { const double by=loosed(s.by[std::size_t(i)])*thin_*p_.links[std::size_t(l)].m/std::max(e.mps,.05f); for (bool home:{false,true}) { const int n=int(by*rate(home ? e.home : e.leave,hour_,dayHours)+luck()); for (int q=0;q<n;++q) send({std::int32_t(k),home ? beyond(l,i) : i,l,home,0,0},luck(),outside,was); } } } }
    /// Onto the first piece of the way: along `link`, or from a node on.
    void send(const Source& r, double share, double outside=-1, nation::Point was={}) {
        if (now_.size()>=kMost) return; const auto& s=p_.streams[std::size_t(r.stream)]; const auto& e=p_.errands[std::size_t(s.errand)]; Walker w; w.stream=r.stream; w.a=r.node; w.one.home=r.home; w.link=r.link>=0 ? r.link : onward(w,r.node); if (w.link<0) return; auto& q=w.one; q.id=std::uint32_t(++count_); q.errand=s.errand; q.cart=e.go==trips::Go::Cart; const double u=detail::dice(q.id,1), own=detail::dice(q.id,2); q.child=!q.cart && u<e.young; q.old=!q.cart && !q.child && u<e.young+e.old; q.age=float(q.child ? .1+.1*own : q.old ? .8+.15*own : .25+.5*own);
        q.kg=r.home ? e.backKg : e.thereKg; if (e.what==trips::What::Haul) q.kg=r.home ? e.thereKg : 0;      // carriers live at neither end: from the edge to the stores full, and out empty
        q.pace=e.mps*(q.cart ? .92+.16*own : (.86+.28*own)*(q.child ? .85 : q.old ? .68 : 1))*(q.cart ? 1 : 1-.18*std::min(1.,q.kg/std::max(p_.loadKg,.1))); w.side=float(q.cart ? .30 : .30+.62*detail::dice(q.id,3)); w.s=share<0 ? 0 : share*p_.links[std::size_t(w.link)].m; q.walked=20*detail::dice(q.id,4); w.then=onward(w,beyond(w.link,w.a)); aim(w,-1); if (outside>=0 && std::hypot(q.x-was.x,q.z-was.z)<outside) return; now_.push_back(w); }
    /// From node i on: towards the goal there is one way; homewards as many turn into each street as came out of it, and some are at home. -1: here they go in.
    int onward(const Walker& w, int i) { const auto& s=p_.streams[std::size_t(w.stream)]; if (!w.one.home) return next(s,i); double left=luck()*(loosed(s.by[std::size_t(i)])+1e-9); for (int k=star_.from[std::size_t(i)];k<star_.from[std::size_t(i)+1];++k) { const int l=star_.link[std::size_t(k)], j=beyond(l,i); if (next(s,j)==l) if ((left-=loosed(s.by[std::size_t(j)]))<0) return l; } return -1; }
    bool go(Walker& w) { for (int k=0;k<50;++k) { const double l=p_.links[std::size_t(w.link)].m; if (w.s<l) return true; const int j=beyond(w.link,w.a); if (w.then<0 || !in(j)) return false; w.s-=l; w.was=w.link; w.a=j; w.link=w.then; w.then=onward(w,beyond(w.link,w.a)); } return false; }
    /// Where they are, on the right hand of the street, round the corners in a bow. dt below nought: at once.
    void aim(Walker& w, double dt) const {
        struct Piece { double x=0, z=0, wide=2; }; const auto piece=[&](int e, int a) { const int b=beyond(e,a); const auto &p=p_.nodes[std::size_t(a)], &q=p_.nodes[std::size_t(b)]; const double l=std::max<double>(p_.links[std::size_t(e)].m,1e-6); return Piece{(q.x-p.x)/l,(q.z-p.z)/l,p_.links[std::size_t(e)].wide}; }; const auto off=[&](const Piece& p) { return std::max(.12,std::min(p.wide*.5*w.side,p.wide*.5-.3*p_.bodyM)); };
        const Piece d=piece(w.link,w.a); const double l=p_.links[std::size_t(w.link)].m, turn=std::min(3.,l*.5); Piece e=d; double mix=0; if (w.s<turn && w.was>=0) { e=piece(w.was,beyond(w.was,w.a)); mix=.5*(1-w.s/turn); } else if (l-w.s<turn && w.then>=0) { e=piece(w.then,beyond(w.link,w.a)); mix=.5*(1-(l-w.s)/turn); } if (d.x*e.x+d.z*e.z<-.9) mix=0;
        double hx=d.x*(1-mix)+e.x*mix, hz=d.z*(1-mix)+e.z*mix; const double n=std::max(std::hypot(hx,hz),1e-6); hx/=n; hz/=n; const auto& a=p_.nodes[std::size_t(w.a)]; const double r=off(d)*(1-mix)+off(e)*mix+.12*std::sin(w.one.walked*.21+w.one.id), x=a.x+d.x*w.s+hz*r, z=a.z+d.z*w.s-hx*r, face=std::atan2(hx,hz); auto& q=w.one; if (dt<0) { q.x=x; q.z=z; q.turn=face; return; }
        // Nobody is quicker on their feet than one and a half times their walk, nor turns on the spot.
        const double dx=x-q.x, dz=z-q.z, far=std::hypot(dx,dz), most=1.5*q.pace*dt, k=far>most ? most/far : 1; q.x+=dx*k; q.z+=dz*k; const double to=far>.02 && far>.3*most ? std::atan2(dx,dz) : face; q.turn+=std::clamp(std::remainder(to-q.turn,2*planet::kPi),-4*dt,4*dt); }
};
} // namespace genesis::world::walks
