#pragma once
// A house of any outline (src/Hollows.h) for a scene: its walls, covers and shells as one skin (src/Cast.h), and what is thinner than that skin can show as poles and sheets (src/Raised.h):
// trunks and posts, steps, the leaves of doors and shutters, clear sheets in the holes for light. Nothing is added that its people did not pay for: a leaf for each way out and, where they have
// nothing clear, for each hole; both are in the hours of the search.
//   hollows::Solid q(site,plan); auto r=hollows::raised(q); auto m=hollows::ground(q,seed);        // m.write(o); r.write(o): a file world_found reads. The middle of the house is the middle of the plane
#include "Hollows.h"
#include "Raised.h"

namespace aiverse::genesis::hollows {
namespace gm=::genesis::world::mass;
inline std::array<double,2> middle(const Solid& q) { return {(q.box[0]+q.box[3])/2,(q.box[1]+q.box[4])/2}; }
/// cell: metres; 0: as fine as its thinnest wall asks.
inline gm::Raised raised(Solid& q, double cell=0) {
    if (cell<=0) cell=std::clamp(.55*std::min(q.outT,q.inT),.06,.1);
    gm::Raised o; const auto [X,Y]=middle(q); const auto stuff=[](Kind k) { return std::uint8_t(int(k)+1); }; const auto P=[&](double x, double y, double z) { return gm::Point{float(x-X),float(y-Y),float(z)}; }; q.bare=true;
    auto box=q.box; box[2]=q.loft>0 ? std::min(q.loft-.6,-.05) : std::min(q.box[2],-.35); o.skin=gm::cast([&](double x, double y, double z, std::uint8_t& s) { Kind k; const double d=q.at(x,y,z,k); s=std::uint8_t(int(k)+1); return d; },[&](double x, double y, double z) { return q.room(x,y,z); },box,cell); for (auto& p:o.skin.p) { p[0]-=float(X); p[1]-=float(Y); }
    for (const auto& b:q.bars) o.poles.push_back({P(b.ax,b.ay,b.az+q.loft-(b.az+q.loft<.1 ? .5 : 0)),P(b.ax,b.ay,b.bz+q.loft),float(b.r),0,stuff(q.beam),0}); for (const auto& s:q.stems) if (s.top<100) o.poles.push_back({P(s.x,s.y,-.6),P(s.x,s.y,s.top),float(s.r),0,stuff(Kind::Timber),0});
    for (const auto& b:q.boxes) { gm::Leaf l; for (int i:{0,1,2,3}) { const double u=(i==1 || i==2 ? 1 : -1)*b.l, w=(i>1 ? 1 : -1)*b.w; l.rim.push_back(P(b.x+u*b.c-w*b.s,b.y+u*b.s+w*b.c,b.z-b.h+q.loft)); } l.out={0,0,1}; l.up={float(b.c),float(b.s),0}; l.thick=float(2*b.h); l.stuff=stuff(b.k); o.leaves.push_back(std::move(l)); }
    // A sheet across a hole: along c,s it looks out; t to its left as one looks out. grow: metres it reaches into the wall.
    const auto& B=q.site().base; const auto kind=[&](int i) { return B.from.have[std::size_t(i)].kind; }; const auto sheet=[&](const Solid::Hole& h, double out, double from, double turn, double grow, double thick, Kind k, bool moves) {
        const double R=h.wide*.5+grow, high=h.high+grow, tx=-h.s, ty=h.c, c=std::cos(turn), s=std::sin(turn), z=h.z+q.loft-(h.light ? grow : 0); std::vector<std::array<double,2>> e{{-R,0},{R,0}}; if (q.bent()) for (int i=0;i<=10;++i) { const double a=kPi*i/10; e.push_back({R*std::cos(a),high+(h.light ? grow : 0)-R+R*std::sin(a)}); } else { e.push_back({R,high+(h.light ? grow : 0)}); e.push_back({-R,high+(h.light ? grow : 0)}); }
        // turned about its upright edge at `from`
        gm::Leaf l; for (const auto& p:e) { const double u=from+(p[0]-from)*c, w=out+std::fabs(p[0]-from)*s; l.rim.push_back(P(h.x+tx*u+h.c*w,h.y+ty*u+h.s*w,z+p[1])); } const auto a=l.rim[0], b=l.rim[1]; const double dx=b[0]-a[0], dy=b[1]-a[1], n=std::max(1e-6,std::hypot(dx,dy)); l.out={float(dy/n),float(-dx/n),0}; l.up={0,0,1}; l.thick=float(thick); l.stuff=stuff(k); l.moves=moves; return l; };
    for (const auto& h:q.holes) { const bool door=!h.light && std::any_of(q.doors.begin(),q.doors.end(),[&](const auto& d) { return d.x==h.x && d.y==h.y; }); if (!door && !h.light) continue; o.skin.ways.push_back({P(h.x,h.y,h.z+q.loft+(door ? 0 : h.high/2)),{float(h.c),float(h.s),0},float(h.wide),std::uint8_t(h.light)});
        if (h.light && B.clear>=0) { auto l=sheet(h,q.outT*.5,0,0,.05,.02,kind(B.clear),false); o.leaves.push_back(std::move(l)); continue; } if (B.leaf<0) continue;
        // What is soft is rolled up over the hole by day.
        const auto k=kind(B.leaf); if (k==Kind::Hide || k==Kind::Felt || k==Kind::Woven || k==Kind::Thread || k==Kind::Film) { const double R=h.wide*.5+.06, w=q.outT+.05, z=h.z+q.loft+h.high+.05, r=std::clamp(.02+.018*h.high,.03,.06); o.poles.push_back({P(h.x+h.s*R+h.c*w,h.y-h.c*R+h.s*w,z),P(h.x-h.s*R+h.c*w,h.y+h.c*R+h.s*w,z),float(r),0,stuff(k),0}); continue; }
        // By day it stands open: laid back against the wall on that side where nothing is in its way, else half open.
        // It hangs on a wall only.
        bool done=false; for (int side:{1,-1}) { double wall=-1; const double beside=side*(h.wide*.5+.07); Kind k2; for (double w=q.outT+.1;w>-.1 && wall<0;w-=.01) if (q.at(h.x-h.s*beside+h.c*w,h.y+h.c*beside+h.s*w,h.z+q.loft+.5*h.high,k2)<0) wall=w+.02; bool holds=wall>=0; for (double z:{.15,.85}) holds&=q.at(h.x-h.s*beside+h.c*(wall-.06),h.y+h.c*beside+h.s*(wall-.06),h.z+q.loft+z*h.high,k2)<.03; if (!holds) continue; for (double turn:{2.9,1.6}) { const double R=h.wide*.5, from=side*(R+.02); auto l=sheet(h,wall,from,0,0,.045,kind(B.leaf),true); const double c=std::cos(turn), s=std::sin(turn); bool free=true; if (turn>2) for (const auto& e:q.holes) { const double dx=e.x-h.x, dy=e.y-h.y, u=(-dx*h.s+dy*h.c)*side; if (&e!=&h && u>0 && u<1.5*h.wide+.5*e.wide+.05 && std::fabs(e.z+e.high/2-h.z-h.high/2)<(e.high+h.high)/2 && std::hypot(dx,dy)<3*h.wide+e.wide) free=false; } for (double f:{.35,.7,1.}) for (double z:{.15,.5,.9}) { const double u=from-side*f*2*R*c, w=wall+f*2*R*s; Kind k; free&=q.at(h.x-h.s*u+h.c*w,h.y+h.c*u+h.s*w,h.z+q.loft+z*h.high,k)>.03; } if (!free) continue;
                for (auto& p:l.rim) { const double x=p[0]+X-h.x, y=p[1]+Y-h.y, a=std::fabs(-h.s*x+h.c*y-from), u=from-side*a*c, w=wall+a*s; p=P(h.x-h.s*u+h.c*w,h.y+h.c*u+h.s*w,p[2]); } const auto a=l.rim[0], b=l.rim[1]; const double dx=b[0]-a[0], dy=b[1]-a[1], n=std::max(1e-6,std::hypot(dx,dy)); l.out={float(dy/n),float(-dx/n),0}; o.leaves.push_back(std::move(l)); done=true; break; } if (done) break; } }
    q.bare=false; return o; }
/// What was dug for it; as good as empty where it stands on the ground. Its cells are coarse: the walls of what is sunk are in the skin.
inline gm::Mass ground(const Solid& q, std::uint32_t seed) {
    gm::Mass m; m.seed=seed; const auto [X,Y]=middle(q); double low=0; if (q.loft<=0) for (const auto& h:q.plan.all) low=std::min(low,h.z); const double e=low<-.05 ? .2 : .5; m.make(e,q.box[0]-X,q.box[1]-Y,-std::ceil((-low+e)/e)*e,int((q.box[3]-q.box[0])/e)+1,int((q.box[4]-q.box[1])/e)+1,int((q.box[5]-low+e)/e)+2);
    if (low<-.05) for (int k=0;k<m.nz && m.z(k)<0;++k) for (int j=0;j<m.ny;++j) for (int i=0;i<m.nx;++i) if (q.room(m.x(i)+X,m.y(j)+Y,m.z(k))<-.02) m.cells[m.at(i,j,k)]={0,std::uint8_t(gm::Air::Room),0}; return m; }
} // namespace aiverse::genesis::hollows
