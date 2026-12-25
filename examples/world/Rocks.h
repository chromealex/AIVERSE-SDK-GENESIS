#pragma once
// What stands in the way of a herd: stones, rocks and the trunks of trees, and the way round them. Whoever walks sees them ahead and bends his way in time
// (Habits.h); what is lower than his step he goes over. The layers that draw them tell where they stand (Layer::stands). No renderer.
#include "Room.h"
#include "../planet/Tile.h"
#include <cmath>
#include <utility>
#include <vector>

namespace genesis::world {

/// A thing on the ground: metres from the middle of the body, round it and over the ground.
struct Boulder { planet::Vec at; double round=0, tall=0;
    /// How far the top of the highest of them rises over a place d*r: a foot that comes down there stands on it.
    static double over(const std::vector<Boulder>& all, planet::Vec d, double r) {
        double h=0; const planet::Vec p=d*r; for (const auto& q:all) { const planet::Vec v=p-q.at; const double u=planet::dot(v,d), off=(planet::dot(v,v)-u*u)/(q.round*q.round); if (off<1) h=std::max(h,q.tall*std::min(1.,1.5*(1-off))); } return h;
    }
};

/// Those round one flock, in its plane, metres.
class Rocks {
public:
    struct One { double x=0, y=0, round=0, tall=0; };
    bool empty() const { return all_.empty(); }
    std::size_t size() const { return all_.size(); }
    void clear() { all_.clear(); great_=0; }
    void lay(std::vector<One> all) {
        all_=std::move(all); great_=0; first_.clear(); if (all_.empty()) return;
        std::sort(all_.begin(),all_.end(),[](const One& a, const One& b) { return a.round>b.round; }); while (great_<all_.size() && all_[great_].round>kCell/2) ++great_;       // the great ones are asked one by one, the rest lie in cells
        double hiX=-1e30, hiY=-1e30; x_=y_=1e30; for (std::size_t i=great_;i<all_.size();++i) { const One& q=all_[i]; x_=std::min(x_,q.x); y_=std::min(y_,q.y); hiX=std::max(hiX,q.x); hiY=std::max(hiY,q.y); }
        if (great_==all_.size()) { w_=t_=0; return; } w_=int((hiX-x_)/kCell)+1; t_=int((hiY-y_)/kCell)+1; const auto cell=[&](const One& q) { return std::size_t(int((q.y-y_)/kCell)*w_+int((q.x-x_)/kCell)); };
        std::sort(all_.begin()+std::ptrdiff_t(great_),all_.end(),[&](const One& a, const One& b) { return cell(a)<cell(b); }); first_.assign(std::size_t(w_*t_)+1,0);
        for (std::size_t i=great_;i<all_.size();++i) ++first_[cell(all_[i])+1]; first_[0]=std::uint32_t(great_); for (std::size_t c=1;c<first_.size();++c) first_[c]+=first_[c-1];
    }
    /// All that reach into a circle and are higher than a step.
    template<class Say> void near(double x, double y, double reach, double step, const Say& say) const {
        const auto ask=[&](const One& q) { if (q.tall>step && std::hypot(q.x-x,q.y-y)<reach+q.round) say(q); };
        for (std::size_t i=0;i<great_;++i) ask(all_[i]); if (great_==all_.size()) return; const double r=reach+kCell/2;
        const auto at=[](double v, int n) { return int(std::clamp(std::floor(v/kCell),0.,double(n-1))); }; if (x+r<x_ || y+r<y_ || x-r>x_+w_*kCell || y-r>y_+t_*kCell) return;
        for (int j=at(y-r-y_,t_), J=at(y+r-y_,t_), a=at(x-r-x_,w_), b=at(x+r-x_,w_);j<=J;++j) for (std::uint32_t i=first_[std::size_t(j*w_+a)], n=first_[std::size_t(j*w_+b)+1];i<n;++i) ask(all_[i]);
    }

    /// Metres between a body and one of them, below 0: in it. Over a low one it may hold its head and tail: only the trunk with the legs counts.
    static double apart(const Stand& a, const One& q, double tall) {
        if (!a.row || !a.row->n) return 1e9; const double s=std::sin(a.yaw)*a.size, c=std::cos(a.yaw)*a.size, dx=q.x-a.x, dy=q.y-a.y, most=q.tall<tall*.45 ? a.row->around*.55 : 1e9; double best=1e9;
        for (int i=0;i<a.row->n;++i) { const auto& p=a.row->discs[std::size_t(i)]; if (std::fabs(p.at)<=most) best=std::min(best,std::hypot(dx-s*p.at,dy-c*p.at)-p.wide*a.size-q.round); }
        return best;
    }
    /// The heading nearest to `want` on which nothing stands for `far` metres before one who is `half` metres wide to each side. side: the way it went round the last one, 0: none;
    /// it keeps to it, or it would waver before a stone. Where every way is shut the longest is taken.
    template<class List> static double way(double x, double y, double want, double far, double half, const List& list, int& side) {
        const auto clear=[&](double a) { const double s=std::sin(a), c=std::cos(a); double best=far; for (const One& q:list) { const double dx=q.x-x, dy=q.y-y, r=q.round+half, along=dx*s+dy*c, off=dx*c-dy*s, l=std::hypot(dx,dy); if (along<=0) continue; if (l<r) { if (along>l*.35) best=std::min(best,0.); continue; } if (std::fabs(off)<r) best=std::min(best,along-std::sqrt(r*r-off*off)); } return best; };
        double most=clear(want), best=want; if (most>=far) { side=0; return want; } const int first=side ? side : 1;
        const auto open=[&](int way) { for (int i=1;i<=18;++i) { const double a=want+way*i*.14, l=clear(a); if (l>=far) return i; if (l>most+.05*i*half) { most=l; best=a; } } return 99; };
        const int a=open(first), b=open(-first); if (a==99 && b==99) return best;
        const int to=a<=b+(side ? 5 : 0) ? first : -first; side=to; return want+to*.14*(to==first ? a : b);
    }
private:
    static constexpr double kCell=3; std::vector<One> all_; std::vector<std::uint32_t> first_; std::size_t great_=0; double x_=0, y_=0; int w_=0, t_=0;
};

} // namespace genesis::world
