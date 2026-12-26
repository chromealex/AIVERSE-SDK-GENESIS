#pragma once
// Who tends the machines of a town (docs/labour.md): on the seat, behind it, before what it works on, and the beasts that draw it. They come at the hours the people work, and then it runs;
// at night and in foul weather it stands alone. No renderer: Herd.h draws what hands() hands out, Toil.h the machines.
//   Shift s; s.set(&town.tools);  s.step(dt, [&](std::uint32_t who) { return customs.aim(hour,day,who)==Aim::Work; });  hands(out, s, look, place);
#include "Beast.h"
#include "Dwellers.h"
#include "LabourPost.h"
#include <limits>

namespace genesis::world::works {
struct Shift {
    const Works* all=nullptr; std::vector<double> worked; std::vector<char> on;      // seconds each has worked; does it now
    static std::uint32_t who(std::size_t post) { return 0x5a1000u+std::uint32_t(post)*7u; }
    void set(const Works* w) { all=w; const auto n=w ? w->posts.size() : 0; worked.resize(n); on.assign(n,0); for (std::size_t i=0;i<n;++i) worked[i]=600*hamlet::dice(who(i),3); }      // none begins with the others
    template<class On> void step(double dt, const On& works) { for (std::size_t i=0;i<on.size();++i) if ((on[i]=works(who(i)))) worked[i]+=dt; }
    /// Where nobody walks: along the whole of each.
    void keep(std::vector<Dwellers::Point>& out) const { if (!all) return; for (std::size_t i=0;i<on.size();++i) { const auto& p=all->posts[i]; const auto o=pose(p,worked[i]); const double s=std::sin(o.turn), c=std::cos(o.turn); for (double a=p.back;a<=p.front+.6;a+=1.2) for (double l=-p.side;l<=p.side+.6;l+=1.2) out.push_back({o.x+s*a-c*l,o.z+c*a+s*l}); } }
};
/// ground(x, z): its height. put(beast, x, z, turn, walked, height): gives it its place; height: of the seat, as ground gives it, NaN: they stand on the ground.
template<class Ground, class Put> void hands(std::vector<Beast>& out, const Shift& w, const Dwellers::Look& look, const Ground& ground, const Put& put) {
    if (!w.all) return; for (std::size_t i=0;i<w.on.size();++i) { if (!w.on[i]) continue; const auto& p=w.all->posts[i]; const auto o=pose(p,w.worked[i]); const auto l=lie(p,o,ground);
        for (int k=0;k<p.hands;++k) { const auto& h=p.hand[std::size_t(k)]; Beast b; b.id=0xa1000000u+std::uint32_t(i)*8u+std::uint32_t(k); const auto sort=Shift::who(i)+std::uint32_t(k); b.kind=h.does==Hand::Draws ? look.tame : look.grown[sort&1]; if (b.kind<0) b.kind=look.grown[0]; if (b.kind<0) continue; b.led=true; b.size=h.does==Hand::Draws ? 1.f : float(.92+.14*hamlet::dice(sort,5)); const float t=float(.8+.3*hamlet::dice(sort,6)); b.tint[0]=b.tint[1]=b.tint[2]=t;
            const bool goes=p.lanes>0 && h.does!=Hand::Sits; b.was=Deed::Stand; b.act=h.does==Hand::Sits ? Deed::Sit : goes ? Deed::Walk : h.does==Hand::Draws ? Deed::Stand : Deed::Work; const auto at=placed(o,l,h.ahead,h.left,h.up); put(b,at[0],at[1],o.turn+h.turn,goes ? o.rolled+.31*k : 0,h.up>0 ? at[2] : std::numeric_limits<double>::quiet_NaN()); out.push_back(b); } }
}
} // namespace genesis::world::works
