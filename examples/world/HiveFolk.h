#pragma once
// Who is about in the city of a hive (AbodeHive.h, docs/hive.md). They have no homes to go to and no hours of their own: along every way two files go round without end,
// at its edges some talk with their crests and some mend what grew wrong, in the hall those who wait stand in rows. All of it follows from the clock and the place, so nothing
// is kept, nothing is told to anybody, and any part of the city can be looked at first. No renderer.
//
//   for (const auto& q:hivefolk::about(eyeX, eyeY, seconds, reach, hall, seed)) ...      metres of the city, x east, y north
#include "AbodeHive.h"
#include "AbodeHall.h"
#include "../../src/Manner.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace genesis::world::hivefolk {
enum class Does : std::uint8_t { Stand, Walk, Carry, Talk, Work, Build, Greet, Threat };
enum Caste : std::uint8_t { Builder, Speaker, Keeper, Carrier };      // as the four bodies of a people go: man, woman, elder, child
struct One { double x=0, y=0, turn=0, walked=0, size=1, off=0; std::uint32_t id=0; Caste caste=Builder; Does does=Does::Stand, was=Does::Stand; float blend=1, gaze=0, nod=0; };      // turn: radians from the east against the clock; off: metres to the eye; was, blend: how far it has gone over from the one to the other; gaze: to its left, down
inline constexpr std::size_t kMost=180; inline constexpr double kSeen=320;

/// The middle of the cell a place lies in.
inline std::array<double,2> cell(double x, double y) { double best=1e300; std::array<double,2> o{}; const double b=std::round(y/abode::kHiveCell/.8660254); for (int j=-1;j<=1;++j) for (int i=-1;i<=1;++i) { const double r=b+j, cx=(std::round(x/abode::kHiveCell-r*.5)+i+r*.5)*abode::kHiveCell, cy=r*abode::kHiveCell*.8660254, d=(x-cx)*(x-cx)+(y-cy)*(y-cy); if (d<best-1e-6) { best=d; o={cx,cy}; } } return o; }

/// Nearest first, at most kMost. reach: metres of the city; hall: of its hall, half across, 0: none.
inline std::vector<One> about(double ex, double ey, double seconds, double reach, double wide, unsigned seed) {
    std::vector<One> o; const auto luck=[](std::uint64_t k, unsigned i) { return abode::chance(k*2654435761ull+977,i); }; const double share=abode::hallShare(wide);
    const auto put=[&](One q) { q.off=std::hypot(q.x-ex,q.y-ey); if (q.off<kSeen) o.push_back(q); };
    // Two files on a way: down one side, round, and back on the other. s: metres along the round.
    const auto round=[](double L, double r, double s, double& x, double& y, double& turn) { const double bend=planet::kPi*r, all=2*L+2*bend; s-=all*std::floor(s/all); if (s<L) { x=s-L/2; y=-r; turn=0; } else if (s<L+bend) { const double a=(s-L)/r; x=L/2+r*std::sin(a); y=-r*std::cos(a); turn=a; } else if (s<2*L+bend) { x=L/2-(s-L-bend); y=r; turn=planet::kPi; } else { const double a=(s-2*L-bend)/r; x=-L/2-r*std::sin(a); y=r*std::cos(a); turn=planet::kPi+a; } };
    const auto file=[&](double cx, double cy, double way, double L, double r, int n, double pace, std::uint64_t key) { const double all=2*L+2*planet::kPi*r, c=std::cos(way), k=std::sin(way); for (int i=0;i<n;++i) { One q; const double s=all*(i+.55*luck(key,unsigned(i)))/n+seconds*pace; double x=0, y=0, t=0; round(L,r+1.2*(luck(key,unsigned(i+400))-.5),s,x,y,t); q.x=cx+x*c-y*k; q.y=cy+x*k+y*c; if (std::hypot(q.x-ex,q.y-ey)>kSeen) continue; q.turn=way+t; q.walked=s; q.id=std::uint32_t(key*512+unsigned(i)); const double v=luck(key,unsigned(i+800)); q.caste=v<.45 ? Carrier : v<.80 ? Builder : v<.93 ? Speaker : Keeper; q.does=q.caste==Carrier ? Does::Carry : Does::Walk; q.size=.95+.10*luck(key,unsigned(i+1200)); put(q); } };
    const int n=int(reach/abode::kHiveCell/.8660254)+2; for (int j=-n;j<=n;++j) for (int i=-n;i<=n;++i) { const double x=(i+j*.5)*abode::kHiveCell, y=j*abode::kHiveCell*.8660254; if (std::hypot(x-ex,y-ey)>kSeen+230 || !abode::hiveCell(x,y,reach,wide)) continue; const auto key=std::uint64_t(unsigned(i+64)*128+unsigned(j+64)); const double way=abode::hiveWay(i,j,seed), c=std::cos(way), k=std::sin(way);
        file(x,y,way,390,3.2,34,1.05,key*2+1); file(x,y,way,380,7.0,30,.82,key*2+2);
        for (int g=0;g<9;++g) { const double at=-180+45*g+20*luck(key,unsigned(g+2000)), side=g&1 ? 1 : -1, lane=side*(10.2+1.2*luck(key,unsigned(g+2020))), v=luck(key,unsigned(g+2040)); const int many=v<.55 ? 2+int(luck(key,unsigned(g+2060))*2) : 1; for (int m=0;m<many;++m) { One q; const double a=2*planet::kPi*m/many+luck(key,unsigned(g+2080))*6, r=many>1 ? 1.25 : 0, px=at+r*std::cos(a), py=lane+r*std::sin(a); q.x=x+px*c-py*k; q.y=y+px*k+py*c; q.turn=way+(many>1 ? a+planet::kPi : side*planet::kPi/2); q.id=std::uint32_t(0x1000000u+key*64+unsigned(g*4+m)); q.caste=many>1 ? (m ? Keeper : Speaker) : Builder; q.does=many>1 ? Does::Talk : v<.8 ? Does::Build : Does::Work; q.size=.95+.1*luck(key,unsigned(g*4+m+2100)); put(q); } } }
    if (share>0 && std::hypot(ex/1130,ey/940)<1.3*share+.3) {
        if (share>=abode::kHallCells) { file(0,0,0,1080*share,3.6,int(150*share),1.05,0x7001); file(0,0,0,1060*share,8.5,int(110*share),.9,0x7002); }      // through a small one goes the way of its cell
        for (int g:{-1,1}) for (int r=0;r<5;++r) for (int i=0, n=std::max(1,int(250*std::min(share,1.)));i<n && 13.+3.4*r<340*share;++i) { One q; q.x=3.1*(i-.5*(n-1))+.12*(luck(unsigned(i*5+r),g>0)-.5); q.y=g*(13.+3.4*r); if (std::hypot(q.x-ex,q.y-ey)>kSeen) continue; q.turn=0; q.id=std::uint32_t(0x2000000u+unsigned(i*16+r*2+(g>0))); const double v=luck(q.id,7); q.caste=v<.12 ? Speaker : v<.17 ? Keeper : Builder; q.size=.97+.06*luck(q.id,8); put(q); } }
    std::sort(o.begin(),o.end(),[](const One& a, const One& b) { return a.off<b.off || (a.off==b.off && a.id<b.id); }); if (o.size()>kMost) o.resize(kMost); return o;
}
/// How they take one another and a guest (src/Manner.h, docs/manners.md): two who talk greet each other first, over and over, for a hive knows its own by scent and has to ask each time; who is not at work looks at the guest,
/// and of those who only stand the near ones face it and threaten: there a stranger has no scent of the house. None of them runs, and none quarrels with a sister. From the clock and the place, like the rest:
/// nothing is kept, and it all fades in with the way to the guest, so nobody jerks. high: metres of the eye over the floor; tall: of the people.
inline void minds(One& q, double ex, double ey, double high, double tall, const aiverse::genesis::Manner& m, double seconds) {
    q.was=q.does; if (!m.known) return; const auto fades=[](double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); };
    if (q.does==Does::Talk) { const double t=std::fmod(seconds+abode::chance((q.id>>2)*2654435761ull,3)*16,16.); q.does=t<2.8 ? Does::Greet : Does::Talk; q.was=t<2.8 ? Does::Talk : Does::Greet; q.blend=float(std::min(1.,(t<2.8 ? t : t-2.8)/.4)); }
    const double room=m.roomM; if (q.off>=room || high>2.5*std::max(tall,1.7) || q.does==Does::Work || q.does==Does::Build) return;
    const double off=std::remainder(std::atan2(ey-q.y,ex-q.x)-q.turn,2*planet::kPi), sees=fades(2.5,1.9,std::fabs(off))*fades(room,.75*room,q.off); if (sees<=0) return;
    double left=off; if (q.does==Does::Stand) { const double near=sees*fades(.55*room,.35*room,q.off); if (near>0) { q.does=Does::Threat; q.was=Does::Stand; q.blend=float(near); q.turn+=off*near; left=off*(1-near); } }
    using aiverse::genesis::manners::Gaze; if (m.gaze==Gaze::Round) return; if (m.gaze==Gaze::Aside || m.gaze==Gaze::Sway || m.gaze==Gaze::Listen) left-=(q.id&1 ? 1 : -1)*m.turn; q.gaze=float(std::clamp(left,-1.25,1.25)*sees); q.nod=float(std::clamp(std::atan2(.9*tall*q.size-high,std::max(q.off,.4)),-.6,.6)*sees);
}
} // namespace genesis::world::hivefolk
