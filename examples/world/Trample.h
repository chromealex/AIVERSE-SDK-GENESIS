#pragma once
// What walking bodies do to grass, flowers and low shrubs. A foot lays down what grows under it, and that rises again over half a minute; a trunk
// pushes aside or bends down whatever is taller than its belly, for as long as it is there. No renderer: Herd.h says where feet and bodies are,
// Grass.h and Forest.h ask how a plant leans and bend it, on the card with kGlsl and beside the eye with bend(), the same thing twice.
// The numbers are for the eye, not measured on real plants. Metres in the body's axes.
#include "../planet/Tile.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace genesis::world {

class Trample {
public:
    using Vec=planet::Vec;
    static constexpr double kFlat=1.42, kLow=.6, kLasts=45;      // radians: laid down; share of its height it then loses besides; seconds until the last trace of a step is gone
    static constexpr std::size_t kPrints=3000; static constexpr double kBeside=.5;      // metres to which a wide plant beside a print still feels it
    struct Told { Vec at; double radius; };

    /// Once a frame, before the feet of that frame.
    void step(int body, double now) {
        if (body!=body_ || now<now_-1e-6 || now>now_+kLasts) clear();
        body_=body; now_=now; trunks_.swap(coming_); coming_.clear(); told_.clear();
        for (std::size_t i=0;i<prints_.size();) {
            auto& p=prints_[i]; if (p.held && now-p.seen>.12) { p.held=false; if (const auto h=held_.find(p.key); h!=held_.end() && h->second==i) held_.erase(h); }
            // Shadows that are kept are told a few times, not every frame.
            static constexpr double kTell[]{1,5,12,24,kLasts}; const double age=now-p.seen;
            if (p.told<0 ? now-p.born>.2 : !p.held && p.told<4 && age>kTell[p.told]) { ++p.told; told_.push_back({p.at,p.reach+.8}); }
            if (!p.held && age>=kLasts) { told_.push_back({p.at,p.reach+.8}); drop(i); } else ++i;
        }
    }
    /// A foot that stands: the same key every frame. way: heading of the body; weight 0..1: how flat it presses.
    void foot(std::uint64_t key, Vec at, Vec way, double radius, double weight) {
        if (const auto h=held_.find(key); h!=held_.end()) {
            auto& p=prints_[h->second]; if (planet::length(p.at-at)<p.r*.5+.02) { p.seen=now_; return; }
            p.held=false; held_.erase(h);
        }
        if (prints_.size()>=kPrints) { std::size_t old=0; for (std::size_t i=1;i<prints_.size();++i) if (prints_[i].seen<prints_[old].seen) old=i; drop(old); }
        Print p; p.key=key; p.at=at; p.way=way; p.r=radius; p.reach=radius*1.35+.07; p.weight=std::clamp(weight,0.,1.); p.born=p.seen=now_; p.held=true;
        held_[key]=prints_.size(); prints_.push_back(p); cells(p,[&](std::int64_t c) { grid_[c].push_back(std::uint32_t(prints_.size()-1)); });
    }
    /// The trunk over the ground: counts from the next step() on, for one frame, so that it does not matter who is asked first. at: the ground under its middle; along, across: halves of it; belly, top: heights.
    void trunk(Vec at, Vec way, double along, double across, double belly, double top) { coming_.push_back({at,way,along,across,belly,top}); }

    /// How a plant leans that stands at `at`, `high` and `wide` metres: the way it goes, as long as the angle in radians.
    Vec press(Vec at, double high, double wide=0) const {
        const double near=std::min(wide+.35*high,kBeside); Vec sum;      // a leg catches what is tall from further away
         double most=0; const Vec up=planet::normalize(at);
        const auto add=[&](Vec way, double angle) { if (angle<=1e-3) return; way=way-up*planet::dot(way,up); const double l=planet::length(way); if (l<1e-6) return; sum=sum+way*(angle/l); most=std::max(most,angle); };
        if (const auto c=grid_.find(cell(at)); c!=grid_.end()) for (const auto i:c->second) {
            const Print& p=prints_[i]; const Vec d=at-p.at; const double far=planet::length(d); if (far<p.reach+near) add(p.way*.8+d*(1/p.r),strength(p)*(1-smooth(p.r*.75+near*.4,p.reach+near,far))*kFlat); }
        for (const auto& t:trunks_) {
            if (high<=t.belly*.9 || high>t.top*2) continue;
            const Vec d=at-t.at; if (planet::length(d)>t.along+t.across+1+wide) continue;
            const Vec side=planet::cross(planet::normalize(t.at),t.way); const double u=planet::dot(d,t.way), v=planet::dot(d,side), out=std::max(std::fabs(u)-t.along,std::fabs(v)-t.across), edge=.12+.3*t.across+.4*wide;
            // As far as it takes to pass under the belly; what is taller than the body itself gives way less.
            add(t.way*.7+side*(v/std::max(t.across,.01)),(1-smooth(0,edge,out))*std::acos(std::clamp(t.belly*.85/high,.12,1.))*(1-smooth(t.top,t.top*2,high)));
        }
        const double l=planet::length(sum); return l>most ? sum*(most/l) : sum;
    }
    /// Within `radius` of a place: 0 nothing lies, 1 it only rises slowly, 2 something moves there now.
    int stir(Vec at, double radius) const {
        for (const auto& t:trunks_) if (planet::length(t.at-at)<radius+t.along+t.across+1) return 2;
        int s=0; for (const auto& p:prints_) if (planet::length(p.at-at)<radius+p.reach) { if (p.held || now_-p.seen<1.5) return 2; s=1; }
        return s;
    }
    bool any(int body) const { return body==body_ && (!prints_.empty() || !trunks_.empty()); }
    std::size_t prints() const { return prints_.size(); }
    /// Where shadows that are kept have changed since the last frame.
    const std::vector<Told>& told() const { return told_; }
    void clear() { prints_.clear(); trunks_.clear(); coming_.clear(); told_.clear(); held_.clear(); grid_.clear(); }

    /// A point of a plant, from its root, leaned by `f`: a rod that bends near the ground and stays straight above, pressed `sink` of its height
    /// lower when it lies flat. A broad plant would only stand on its edge: it leans less. turn, if given, is a direction there.
    static Vec bend(Vec o, Vec up, Vec f, double high, double wide=0, double sink=kLow, Vec* turn=nullptr) {
        const double full=planet::length(f), y=planet::dot(o,up); if (full<1e-3 || y<=0) return o; const double a=full/std::max(1.,2.2*wide/high);
        const Vec d=f*(1/full); const double h=high*(.55-.48*std::min(a/kFlat,1.)), low=std::min(y,h), s=a*low/h, c=std::cos(s), n=std::sin(s), u=planet::dot(o,d);
        const double x=(1-c)*h/a+(y-low)*n+u*c, z=std::max(n*h/a+(y-low)*c-u*n,std::min(y,.008+.05*y));
        if (turn) { const double p=planet::dot(*turn,up), q=planet::dot(*turn,d); *turn=*turn+up*(p*c-q*n-p)+d*(q*c+p*n-q); }
        return o+d*(x-u)+up*(z*(1-sink*std::min(full/kFlat,1.))-y);
    }
    static constexpr const char* kGlsl=R"(
vec3 trodden(vec3 o,vec3 up,vec3 f,float high,float wide,inout vec3 turn){ float full=length(f), y=dot(o,up); if(full<0.001||y<=0.0) return o;
  vec3 d=f/full; float a=full/max(1.0,2.2*wide/high); float h=high*(0.55-0.48*min(a/1.42,1.0)), low=min(y,h), s=a*low/h, c=cos(s), n=sin(s), u=dot(o,d), p=dot(turn,up), q=dot(turn,d);
  float x=(1.0-c)*h/a+(y-low)*n+u*c, z=max(n*h/a+(y-low)*c-u*n,min(y,0.008+0.05*y));
  turn+=up*(p*c-q*n-p)+d*(q*c+p*n-q); return o+d*(x-u)+up*(z*(1.0-0.6*min(full/1.42,1.0))-y); }
)";
private:
    struct Print { std::uint64_t key=0; Vec at, way; double r=0, reach=0, weight=1, born=0, seen=0; int told=-1; bool held=false; };
    struct Trunk { Vec at, way; double along, across, belly, top; };
    static double smooth(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    /// It goes down with the foot, springs back a little at once, the rest slowly.
    double strength(const Print& p) const { const double age=std::max(now_-p.seen-.12,0.); return p.weight*smooth(-.02,.14,now_-p.born)*(.25*std::exp(-age/.5)+.75*std::exp(-age/16))*(1-smooth(kLasts*.6,kLasts-1,age)); }
    static std::int64_t cell(std::int64_t x, std::int64_t y, std::int64_t z) { return (x&0x1fffff)<<42|(y&0x1fffff)<<21|(z&0x1fffff); }
    static std::int64_t cell(Vec p) { return cell(std::int64_t(std::floor(p.x)),std::int64_t(std::floor(p.y)),std::int64_t(std::floor(p.z))); }
    template<class F> static void cells(const Print& p, const F& f) {
        const auto lo=[&](double v) { return std::int64_t(std::floor(v-p.reach-kBeside)); }; const auto hi=[&](double v) { return std::int64_t(std::floor(v+p.reach+kBeside)); };
        for (auto x=lo(p.at.x);x<=hi(p.at.x);++x) for (auto y=lo(p.at.y);y<=hi(p.at.y);++y) for (auto z=lo(p.at.z);z<=hi(p.at.z);++z) f(cell(x,y,z)); }
    void drop(std::size_t i) {
        const auto off=[&](std::size_t k, bool gone, std::uint32_t to) { cells(prints_[k],[&](std::int64_t c) { const auto g=grid_.find(c); if (g==grid_.end()) return; auto& v=g->second; const auto at=std::find(v.begin(),v.end(),std::uint32_t(k)); if (at==v.end()) return; if (!gone) { *at=to; return; } *at=v.back(); v.pop_back(); if (v.empty()) grid_.erase(g); }); };
        if (const auto h=held_.find(prints_[i].key); h!=held_.end() && h->second==i) held_.erase(h);
        off(i,true,0); const std::size_t last=prints_.size()-1;
        if (i!=last) { off(last,false,std::uint32_t(i)); if (const auto h=held_.find(prints_[last].key); h!=held_.end() && h->second==last) h->second=i; prints_[i]=prints_[last]; }
        prints_.pop_back();
    }
    std::vector<Print> prints_; std::vector<Trunk> trunks_, coming_; std::vector<Told> told_; std::unordered_map<std::uint64_t,std::size_t> held_; std::unordered_map<std::int64_t,std::vector<std::uint32_t>> grid_; int body_=-1; double now_=0;
};

} // namespace genesis::world
