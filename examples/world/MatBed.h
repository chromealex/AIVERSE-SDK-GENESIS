#pragma once
// The living cover round a settlement (src/Mat.h) for the scene: whether this people needs one, and if so where it lies on the ground of the planet. For the worker; no renderer.
//   Sod s=sod(township, history, land, numbers, gait);      s.verdict.any, s.bed.map      MatLayer.h draws it
#include "../../src/Hive.h"
#include "../../src/Mat.h"
#include "../../src/Shelter.h"
#include "NationLand.h"
#include "Township.h"

namespace genesis::world {

/// How they get about, as their body in the bestiary has it; a people without one there goes on two legs. gait: a genome of theirs, null: none.
inline mat::Folk eaters(const kindred::Traits& t, const aiverse::genesis::creature::Genome* body, bool flies) {
    mat::Folk f; f.kg=t.massKg; f.foodW=t.foodKgDay*5.6e6/86400; f.wideM=.27*t.heightM*t.girth; f.loadKg=t.loadKg; f.walkMps=t.walkMps; f.band=t.band; f.minds=t.bodies; f.whole=t.oneMother; f.fire=t.fire; f.meat=t.food==kindred::Food::meat; if (flies) f.moves=mat::Moves::Flies; if (t.rooted) f.moves=mat::Moves::Stays;
    if (body) { using P=aiverse::genesis::creature::Plan; if (body->plan==P::serpent) f.moves=mat::Moves::Crawls; else if (body->plan==P::floater) f.moves=mat::Moves::Floats; f.legs=body->plan==P::upright ? 2 : body->plan==P::radial ? body->legs : body->legs*2; f.crust=body->cover==aiverse::genesis::creature::Cover::chitin || body->cover==aiverse::genesis::creature::Cover::plates; } return f;
}
/// Where a cover lies, or a hall stands.
inline mat::Place spot(const nation::History& h, const planet::Json& numbers, double starK) { mat::Place p; p.ground=h.work.ground; p.starK=starK; p.windMps=aiverse::genesis::shelter::place(p.ground,numbers.number("tiltDeg",23)).windMps; p.under=h.abode==aiverse::genesis::nation::Abode::Floor; return p; }
/// Those of a town who have to agree, for the hall of a hive (src/Hive.h).
inline aiverse::genesis::hive::Crowd gathers(const Township& o, const nation::History& h, const nation::Land& land, const planet::Json& numbers) {
    const auto f=eaters(h.folk,nullptr,false); const auto p=spot(h,numbers,5772); aiverse::genesis::hive::Crowd c; c.people=std::max(o.homes.population,1.); c.lieM2=1.35*h.folk.heightM*f.wideM; c.hoursW=mat::detail::price(f,p); c.mps=f.walkMps; c.gravityG=land.gravityG; c.airKg=1.2*p.ground.airPa/101325; c.stormMps=aiverse::genesis::shelter::place(p.ground,numbers.number("tiltDeg",23)).stormMps; return c;
}
inline Sod sod(const Township& o, const nation::History& h, const nation::Land& land, const planet::Json& numbers, double starK, const aiverse::genesis::creature::Genome* body) {
    Sod s; mat::Folk f=eaters(h.folk,body,o.wings>0); f.people=std::max(o.homes.population,1.); const auto p=spot(h,numbers,starK);
    const auto v=mat::judge(f,p); s.any=v.any; s.lit=v.lit; s.why=int(v.why); s.net=v.net; s.hours=v.hours; s.share=v.share; s.wet=v.wet; s.quick=v.quick; s.frontM=v.frontM; s.m2=v.m2; if (!v.any || o.homes.whole>=abode::kWhole) return s;
    const auto& t=o.homes; const Vec up=planet::normalize(t.up), X=planet::normalize(planet::cross(std::fabs(up.y)<.9999 ? Vec{0,1,0} : Vec{1,0,0},up)), Y=planet::cross(up,X); std::vector<mat::Mouth> mouths; double from=o.year;
    // Where they put its food down: at their houses. A city of one tissue feeds it from its rim.
    if (!t.works.empty()) { for (const auto& w:t.works) if (o.year>=w.from && o.year<w.to && abode::hung(t,std::size_t(w.mass)).floor<=0) { mouths.push_back({w.x,w.y,1}); from=std::min(from,w.from); } }
    else if (t.whole>0) for (int i=0;i<60;++i) { const double a=i*2*planet::kPi/60; mouths.push_back({t.whole*std::cos(a),t.whole*std::sin(a),1}); }
    else for (const auto& q:t.plots) if ((q.kind==abode::Kind::Home || q.kind==abode::Kind::Hall || q.kind==abode::Kind::Store) && q.built<=o.year && q.gone>o.year) { mouths.push_back({q.x,q.y,std::max(1.,double(q.beds))}); from=std::min(from,q.built); }
    if (mouths.empty()) return s; double sum=0; for (const auto& m:mouths) sum+=m.heads; for (auto& m:mouths) m.heads*=f.people/sum;
    // How long it has lain there: since the town was founded, a house may be younger than its street.
    if (o.plan.founded<o.year) from=std::min(from,double(o.plan.founded)); const double years=std::clamp(o.year-from,2.,400.); s.years=years;
    struct Seg { double ax, ay, bx, by, r; }; constexpr int G=96; double far=0; for (const auto& m:mouths) far=std::max(far,std::hypot(m.x,m.y)); const double most=std::clamp(far*2.2+260,300.,2600.), cell=2*most/G; std::vector<std::vector<int>> by(std::size_t(G)*G); std::vector<Seg> segs;
    const auto slot=[&](double q) { return std::clamp(int((q+most)/cell),0,G-1); }; const auto add=[&](Seg g) { const double R=g.r+2.5; const int k=int(segs.size()); segs.push_back(g); for (int j=slot(std::min(g.ay,g.by)-R);j<=slot(std::max(g.ay,g.by)+R);++j) for (int i=slot(std::min(g.ax,g.bx)-R);i<=slot(std::max(g.ax,g.bx)+R);++i) by[std::size_t(j)*G+std::size_t(i)].push_back(k); };
    for (const auto& w:t.ways) if (w.built<=o.year && o.year<w.gone) for (std::size_t i=0;i+1<w.line.size();++i) add({w.line[i][0],w.line[i][1],w.line[i+1][0],w.line[i+1][1],w.width/2}); for (const auto& q:t.plots) if (q.kind==abode::Kind::Field && q.built<=o.year) add({q.x,q.y,q.x+.01,q.y,std::min(q.width,q.depth)/2});
    mat::Ground g; const double R=land.radius; const auto at=[&](double x, double y) { const auto d=planet::normalize(up*R+X*x+Y*y); return nation::V{d.x,d.y,d.z}; }; const double lone=t.whole>0 ? t.whole-30 : 0;
    g.high=[&](double x, double y) { return land.high(at(x,y),6); }; g.dry=[&](double x, double y) { if (lone>0 && std::hypot(x,y)<lone) return false; const auto d=at(x,y); return land.high(d,6)-land.water(d,6)>.25; };
    g.way=[&](double x, double y) { double in=1e9; if (std::fabs(x)>=most || std::fabs(y)>=most) return in; for (const int k:by[std::size_t(slot(y))*G+std::size_t(slot(x))]) { const auto& q=segs[std::size_t(k)]; const double dx=q.bx-q.ax, dy=q.by-q.ay, u=std::clamp(((x-q.ax)*dx+(y-q.ay)*dy)/std::max(dx*dx+dy*dy,1e-9),0.,1.); in=std::min(in,std::hypot(x-q.ax-dx*u,y-q.ay-dy*u)-q.r); } return in; };
    double near=1e18; for (int j=-20;j<=20;++j) for (int i=-20;i<=20;++i) if (const double x=i*most/20, y=j*most/20, off=std::hypot(x,y);off<near) { const auto d=at(x,y); if (const double w=land.water(d,6);w>land.high(d,6)) { near=off; s.tideM=w; } }      // the level of the nearest water: no cover in the splash of it
    auto b=mat::grow(v,f.foodW,mouths,g,years,most,std::uint32_t(t.id*2654435761u)); if (b.empty()) return s; s.half=b.half; s.deepM=b.deepM; s.veinM=b.veinM; s.reachM=b.reachM; s.map=std::move(b.map);
    // What lives in it: on light, the green or black of the leaves here; on what is brought, threads the colour of rotten wood; by a red star, which flares, they are dark, as those are that live with hard light here.
    const auto& l=o.land; const double lit=.15+.6*v.byLight, burnt=mat::detail::ramp(4600,3500,starK); for (std::size_t i=0;i<3;++i) { static constexpr double thread[]{.235,.105,.075}, dark[]{.062,.022,.040}; s.tint[i]=float(l.leaf[i]*lit+(thread[i]*(1-burnt)+dark[i]*burnt)*(1-lit)); } return s;
}
} // namespace genesis::world
