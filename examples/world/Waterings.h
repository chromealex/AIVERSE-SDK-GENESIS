#pragma once
// Where a town leads water to, and by what works (docs/watering.md): from the ground of the planet, its rain and its warmth, the fields of the plan and the means of the year to src/Watering.h.
// For the worker, which has the whole ground. No renderer.
//   const auto w=waterings(surface, history, life, year, plan, numbers)      surface: the land as it was before anybody dug
//
// The square looks north with its middle in the middle of the town. A field asks from the day it is broken; every forty years they look round anew, with the means of that day, and what was dug stays as long as it serves a field.
#include "../../src/Watering.h"
#include "Diggings.h"

namespace genesis::world {
namespace watering=aiverse::genesis::watering;

struct Waterings { watering::Land land; watering::Sky sky; watering::Purse purse; std::vector<watering::Field> fields; std::vector<int> plots; watering::Plan plan; std::vector<double> begun; };      // plots: of the plan, by fields; begun: the year of each work

/// The year of a place in twelve parts: rain that falls in one season where the land is dry, and what the warmth and the light of each part draw out of a wet field (Hargreaves).
inline watering::Sky skyOf(const planet::Json& numbers, double warm, double rainMm, double latitude, double g) {
    watering::Sky s; s.g=g; const double tilt=numbers.number("tiltDeg",23), lean=std::clamp(std::fabs(latitude)*1.6,.12,1.), swing=std::min(.42*tilt*lean,22.), dry=std::clamp(1-(rainMm-150)/1100,0.,1.), once=.25+.70*dry, late=std::fabs(latitude)<.55 ? 0 : planet::kPi;      // near the equator it rains in the warm part, farther off in the cool one
    double sum=0; for (int m=0;m<12;++m) { const auto i=std::size_t(m); const double a=(m+.5)*planet::kPi/6, high=std::cos(a), T=warm+swing*high; s.rainMm[i]=std::max(0.,1+once*1.6*std::cos(a-late-.4)); sum+=s.rainMm[i]; const double light=15*std::cos(std::min(std::fabs(latitude),1.4))*(1+.45*lean*high*std::min(tilt/23,2.)); s.thirstMm[i]=30.4*std::max(0.,.0023*std::max(T+17.8,0.)*std::sqrt(9+8*dry)*std::max(light,0.)); s.grows[i]=std::clamp((T-3)/7,0.,1.); }
    for (auto& r:s.rainMm) r*=rainMm/std::max(sum,1e-9); return s;
}
/// The square of ground round a town: its heights, what stands open, where the water of the ground is and what nobody digs through.
inline watering::Land groundRound(const planet::Surface& surface, const nation::Land& land, const nation::Town& town, const watering::Sky& sky, double year, int side=80, double cell=13) {
    watering::Land o; o.make(side,cell); const double R=surface.radius(), sea=surface.sea(); const nation::V up=town.dir; const auto kind=groundOf(land.cover(up,30),town.stock,land.rainMm); double rain=0; for (const double v:sky.rainMm) rain+=v;
    const auto n=o.z.size(); for (std::size_t k=0;k<n;++k) { const auto d=vec(nation::over(up,R,o.x(int(k)),o.y(int(k)))); const double z=surface.height(d,cell*.5), w=surface.water(d,cell*.5); o.kind[k]=std::uint8_t(kind); if (w>z+.15) { o.open[k]=float(w); o.z[k]=float(w); } else o.z[k]=float(z); }
    // One water after the other: how large it is in the square, and whether it is the sea, which is salt. What a lake or a river gives in the dry months is what ten times its own land sends it, and more where it goes on beyond the square.
    int pools=0; std::vector<int> todo; for (std::size_t k=0;k<n;++k) if (o.open[k]>watering::kNone/2 && o.pool[k]<0) { std::vector<int> all; bool beyond=false, salt=false; todo.push_back(int(k)); o.pool[k]=pools; while (!todo.empty()) { const int q=todo.back(); todo.pop_back(); all.push_back(q); salt|=std::fabs(o.open[std::size_t(q)]-sea)<.3; for (int d=0;d<8;++d) { const int t=o.next(q,d); if (t<0) { beyond=true; continue; } if (o.open[std::size_t(t)]>watering::kNone/2 && o.pool[std::size_t(t)]<0) { o.pool[std::size_t(t)]=pools; todo.push_back(t); } } }
        const double gives=salt ? 0 : double(all.size())*cell*cell*(beyond ? 200 : 10)*rain/1000*.3/sky.seconds*.4; for (const int q:all) o.gives[std::size_t(q)]=float(gives); ++pools; }
    // The water in the ground lies under the lowest places and rises from there as gently as the rain can push it through the soil (Dupuit); the drier the land the deeper.
    { const auto s=dig::soil(kind); const double soak=std::max(rain*.10/1000/sky.seconds,1e-12), rise=std::clamp(std::sqrt(soak/std::max(s.seeps,1e-9)),.002,.2), deep=1+14*std::clamp(1-rain/900,0.,1.); std::vector<double> t(n); for (std::size_t k=0;k<n;++k) t[k]=o.open[k]>watering::kNone/2 ? o.open[k]-(std::fabs(o.open[k]-sea)<.3 ? .5 : 0) : o.z[k]-deep;
      const auto pass=[&](int k, std::initializer_list<int> from) { for (const int d:from) if (const int q=o.next(k,d);q>=0) t[std::size_t(k)]=std::min(t[std::size_t(k)],t[std::size_t(q)]+rise*cell*(d%2 ? 1.41421356 : 1)); }; for (int turn=0;turn<2;++turn) { for (int k=0;k<int(n);++k) pass(k,{4,5,6,7}); for (int k=int(n);k-->0;) pass(k,{0,1,2,3}); } for (std::size_t k=0;k<n;++k) if (o.open[k]<=watering::kNone/2) o.table[k]=float(t[k]); }
    // Houses and what belongs to them; a road is crossed, for a plank lies over a ditch.
    for (const auto& p:town.plots) if (p.kind!=nation::Kind::Field && p.gone>year) { const double r=.5*std::max(p.width,p.depth)+1.5; for (double dx=-r;dx<=r;dx+=std::min(r,cell*.5)) for (double dy=-r;dy<=r;dy+=std::min(r,cell*.5)) if (const int k=o.at(p.x+dx,p.z+dy);k>=0) o.shut[std::size_t(k)]=1; }
    o.drain(); return o;
}
inline Waterings waterings(const planet::Surface& surface, const nation::History& h, const nation::Land& land, std::size_t life, double year, const nation::Town& town, const planet::Json& numbers) {
    Waterings o; constexpr double kLook=40; if (town.population<=0 || year<h.since[std::size_t(nation::Era::Rooted)]) return o; std::vector<double> since; for (std::size_t i=0;i<town.plots.size();++i) if (const auto& p=town.plots[i];p.kind==nation::Kind::Field && p.gone>year && p.built<=year) { o.fields.push_back({p.x,p.z,p.width*p.depth}); o.plots.push_back(int(i)); since.push_back(p.built); } if (o.fields.empty()) return o;
    const auto cover=land.cover(town.dir,30); o.sky=skyOf(numbers,cover.warm,land.rainMm,std::asin(std::clamp(town.dir.y,-1.,1.)),h.gravityG); o.land=groundRound(surface,land,town,o.sky,year);
    // Who works all the year for food for one, on three thousand square metres for a body of ours, knows what a full field is worth.
    const double eats=h.folk.foodKgDay/1.7; o.purse.worth=900/(3000*eats); const double last=std::floor(year/kLook)*kLook; for (int back=2;back>=0;--back) { const double then=last-back*kLook; if (then<h.since[std::size_t(nation::Era::Rooted)] || then<h.lives[life].founded) continue; auto fields=o.fields; for (std::size_t i=0;i<fields.size();++i) if (since[i]>then) fields[i].m2=0; o.purse.spare=std::max(nation::detail::alive(h.lives[life],then)*.45*200,1.);      // a man's share of the weeks when the field does not need him
        for (std::size_t i=0;i<fields.size();++i) if (i<o.plan.share.size() && since[i]<=then && since[i]>then-kLook) o.plan.share[i]=-1; o.plan=watering::lead(o.land,o.sky,digger(h.folk),meansOf(h,then),fields,o.purse,std::move(o.plan)); o.begun.resize(o.plan.works.size(),then); }
    return o;
}
} // namespace genesis::world
