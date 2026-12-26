#pragma once
// What somebody carries, made out of its numbers (src/BorneWays.h, docs/borne.md): no jar and no basket is kept here, only a wall round a load, a cord round sticks, a strap where a back holds it.
// Metres; the middle of it at 0, x where its bearer looks, y to their left, z up. tall: how high the bearer is, for the strap. Bustle.h draws it, Dwellers.h says where it hangs.
#include "WainForm.h"
#include "../../src/BorneWays.h"

namespace genesis::world::wain {
namespace borne=aiverse::genesis::borne;
// GIVEN(borne-look): the colour of each stuff, by goods::Make. By the light the stuffs of the planet give back, as the walls of its houses have it.
inline Colour toned(int make) { static constexpr Colour of[]{{.30f,.20f,.11f,.2f},{.42f,.34f,.17f,.15f},{.70f,.65f,.53f,.45f},{.27f,.17f,.10f,.3f},{.31f,.30f,.28f,.2f},{.41f,.22f,.13f,.3f},{.24f,.32f,.12f,.4f},{.60f,.55f,.42f,.15f},{.60f,.62f,.50f,.7f},{.17f,.17f,.18f,.6f},{.55f,.28f,.14f,.75f},{.60f,.62f,.64f,.75f},{.34f,.48f,.45f,.9f},{.05f,.05f,.05f,.5f},{.7f,.7f,.72f,.9f}}; return of[std::clamp(make,0,14)]; }

/// One vessel, full or on its way to be filled.
inline void vessel(Mesh& m, const borne::Burden& b, V at, bool full) {
    using borne::In; const double r=b.radius, h=b.high, n=b.neck*.01*r, t=std::clamp<double>(b.wall,.003,.2*r); const auto in=In(b.in); const Colour c=toned(b.of); const V foot=at+V{0,0,-h/2}; const std::size_t from=m.points.size(); const auto load=borne::Load(b.load);
    if (in==In::Bag) { const double k=full ? 1 : .45; m.turned(foot,{0,0,1},{{0,0},{r*.6*k,.02*h},{r*k,.28*h},{r*.93*k,.6*h},{r*.45*k,.88*h},{r*.24*k,.93*h},{r*.34*k,h},{0,.97*h}},16,c,as(kLoad)); m.uneven(from,.05*r,.5*r,7); ring(m,r*.26*k,.012,.010,c*.6f,kCord,12); return; }
    const Stuff wall=in==In::Weave ? kWoven : kShell; const double low=n<.95*r ? .82 : 1; m.turned(foot,{0,0,1},n<.95*r ? std::vector<std::array<double,2>>{{0,0},{r*.72,0},{r*.95,.18*h},{r,.42*h},{r*.86,.66*h},{n*1.05,low*h},{n,.92*h},{n*1.12,h},{std::max(n*1.12-t,.3*n),h},{std::max(n-t,.3*n),.9*h},{0,.86*h}} : std::vector<std::array<double,2>>{{0,0},{r*.80,0},{r*.90,.3*h},{r,h},{r-t,h},{r*.90-t,full ? .8*h : .3*h},{r*.8-t,full ? .8*h : .04*h},{0,full ? .8*h : .04*h}},18,c,as(wall)); m.uneven(from,.02*r,.6*r,3);
    if (in==In::Weave) for (double z:{.04,.96}) { const std::size_t was=m.points.size(); ring(m,r*(z<.5 ? .82 : 1),.02*r+.006,.02*r+.004,c*.7f,kCord,20); for (std::size_t i=was;i<m.points.size();++i) { auto& q=m.points[i]; const float y=q.y; q.y=float(at.y)+q.z; q.z=float(foot.z+z*h)+y; q.x+=float(at.x); } }      // a ring lies round y: here round the upright
    if (!full || n<.95*r) return; const std::size_t heap=m.points.size();
    if (load==borne::Load::Water) m.turned(foot+V{0,0,.86*h},{0,0,1},{{0,-.02*h},{(r-t)*.96,0},{0,0}},16,{.05f,.07f,.07f,.95f},as(kInner));
    else if (load==borne::Load::Food) for (int i=0;i<9;++i) { const double a=2.4*i, d=.62*r*std::sqrt(i/9.+.05); egg(m,foot+V{d*std::cos(a),d*std::sin(a),.93*h+.05*r*(i%3)},{.26*r,.21*r,.20*r},Colour{.42f,.30f,.14f,.15f}*float(.7+.07*i),kLoad,9,6,.7); }
    else { m.turned(foot+V{0,0,.78*h},{0,0,1},{{0,0},{(r-t)*.97,.02*h},{r*.62,.24*h},{r*.2,.36*h},{0,.38*h}},14,{.20f,.13f,.08f,.05f},as(kLoad)); m.uneven(heap,.08*r,.35*r,5); }
}
/// Sticks side by side, as many as there are, tied twice: along x, or across the bearer.
inline void sticks(Mesh& m, const borne::Burden& b, bool across) {
    const int n=std::clamp<int>(b.many,1,24); const double r=b.radius, L=b.high, one=std::sqrt(r*r*.62/n); const Colour c=toned(b.holds); const auto lie=[&](double u, double v, double w) { return across ? V{v,u,w} : V{u,v,w}; };
    for (int i=0;i<n;++i) { const double a=2.4*i, d=(r-one)*std::sqrt((i+.3)/n), o=.05*L*(hamlet::dice(5,unsigned(i))-.5); m.pipe(lie(-L/2+o,d*std::cos(a)*1.05,d*std::sin(a)),lie(L/2+o,d*std::cos(a)*.95,d*std::sin(a)),one*(.75+.4*hamlet::dice(6,unsigned(i))),c*float(.7+.6*hamlet::dice(7,unsigned(i))),as(kCord),n>12 ? 5 : 6); }
    for (int g:{-1,1}) m.turned(lie(g*.28*L,0,0),lie(1,0,0),{{r*.98,-.014},{r*1.05,-.008},{r*1.05,.008},{r*.98,.014}},12,toned(b.of)*.8f,as(kCord));
}
inline Mesh borneBy(const borne::Burden& b, double tall, bool full) {
    using borne::By; using borne::In; Mesh m; m.lit(1,0,.35,.5); const auto by=By(b.by); const double r=b.radius; const Colour cord=toned(1)*.7f; if (!full && b.in<int(In::Pot)) return m;
    if (b.in==int(In::Tied)) sticks(m,b,by==By::Back || by==By::Hands); else if (b.in==int(In::Bare)) { const std::size_t from=m.points.size(); m.block({0,0,0},{r*.8,r,r*.62},toned(b.holds),as(kShell),{1,0,0},{0,1,0},.14*r); m.uneven(from,.07*r,.5*r,11); }
    else if (by==By::Yoke) { const double side=b.pole/2, drop=.30*tall; m.pipe({0,-side,0},{0,side,0},.012*tall,toned(0),as(kCord),7); for (int g:{-1,1}) { vessel(m,b,{0,g*side*.94,-drop},full); for (int k:{-1,1}) m.pipe({0,g*side*.94,0},{k*r*.9,g*side*.94,-drop+b.high*.48},.006,cord,as(kCord),4); } } else vessel(m,b,{0,0,0},full);
    if (by==By::Back) for (int g:{-1,1}) { V p{r*.7,g*.07*tall,.16*tall}; for (const V q:{V{r+.05*tall,g*.075*tall,.19*tall},V{r+.13*tall,g*.075*tall,.13*tall},V{r+.155*tall,g*.08*tall,.03*tall},V{r+.10*tall,g*.10*tall,-.06*tall},V{r*.7,g*.09*tall,-.09*tall}}) { m.pipe(p,q,.006*tall,cord,as(kCord),5); p=q; } }      // round both shoulders
    if (by==By::Under || by==By::Tow) { const bool pull=by==By::Tow; const V to=pull ? V{r+.45*tall,0,.05*tall} : V{0,0,.5*b.high*(b.in==int(In::Tied) ? 0 : 1)+.16*tall}; for (int g:{-1,1}) m.pipe(b.in==int(In::Tied) ? V{g*.28*b.high,0,r*.9} : pull ? V{0,g*r*.9,.4*b.high} : V{g*r*.7,0,.42*b.high},to,.005*tall,cord,as(kCord),4); }
    return m; }
} // namespace genesis::world::wain
