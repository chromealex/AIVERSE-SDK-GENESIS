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

/// The year of a place in twelve parts, as the planet turns and leans (src/Biome.h, placeYear): its rain, and what the warmth, the light and the swing of a day of each part draw out of a wet field (Hargreaves).
inline watering::Sky skyOf(const planet::Json& numbers, double warm, double rainMm, double latitude, double g) {
    watering::Sky s; s.g=g; const auto y=placeOf(numbers,latitude,warm,rainMm); const double sun=numbers.number("star.fluxEarth",1);      // the light over a mean place of the Earth would evaporate 12 mm a day
    for (int m=0;m<12;++m) { const auto i=std::size_t(m); const double T=y.tempC[i]; s.rainMm[i]=y.rainMm[i]; s.thirstMm[i]=30.4*.0023*std::max(T+17.8,0.)*std::sqrt(std::max(y.dayK,0.))*12*y.light[i]*sun; s.grows[i]=std::clamp((T-3)/7,0.,1.); }
    return s;
}
/// The square of ground round a town: its heights, what stands open, where the water of the ground is and what nobody digs through.
inline watering::Land groundRound(const planet::Surface& surface, const nation::Land& land, const nation::Town& town, const watering::Sky& sky, double year, std::span<const Digging> digs={}, int side=80, double cell=13) {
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
    for (const auto& q:digs) for (int k=0;k<int(n);++k) if (std::hypot(o.x(k)-q.x,o.y(k)-q.z)<q.rim+4 || (q.heaped>0 && std::hypot(o.x(k)-q.heapX,o.y(k)-q.heapZ)<.6*std::cbrt(q.heaped)*3.2)) o.shut[std::size_t(k)]=1;
    o.drain(); return o;
}
inline Waterings waterings(const planet::Surface& surface, const nation::History& h, const nation::Land& land, std::size_t life, double year, const nation::Town& town, const planet::Json& numbers, std::span<const Digging> digs={}) {      // digs: pits and heaps, which no water crosses
    Waterings o; constexpr double kLook=40; if (town.population<=0 || year<h.since[std::size_t(nation::Era::Rooted)]) return o; std::vector<double> since; for (std::size_t i=0;i<town.plots.size();++i) if (const auto& p=town.plots[i];p.kind==nation::Kind::Field && p.gone>year && p.built<=year) { o.fields.push_back({p.x,p.z,p.width*p.depth}); o.plots.push_back(int(i)); since.push_back(p.built); } if (o.fields.empty()) return o;
    const auto cover=land.cover(town.dir,30); o.sky=skyOf(numbers,cover.warm,land.rainMm,std::asin(std::clamp(town.dir.y,-1.,1.)),h.gravityG); o.land=groundRound(surface,land,town,o.sky,year,digs);
    // Who works all the year for food for one, on three thousand square metres for a body of ours, knows what a full field is worth.
    const double eats=h.folk.foodKgDay/1.7; o.purse.worth=900/(3000*eats); const double last=std::floor(year/kLook)*kLook; for (int back=1;back>=0;--back) { const double then=last-back*kLook; if (then<h.since[std::size_t(nation::Era::Rooted)] || then<h.lives[life].founded) continue; auto fields=o.fields; for (std::size_t i=0;i<fields.size();++i) if (since[i]>then) fields[i].m2=0; o.purse.spare=std::max(nation::detail::alive(h.lives[life],then)*.45*200,1.);      // a man's share of the weeks when the field does not need him
        for (std::size_t i=0;i<fields.size();++i) if (i<o.plan.share.size() && since[i]<=then && since[i]>then-kLook) o.plan.share[i]=-1; o.plan=watering::lead(o.land,o.sky,digger(h.folk),meansOf(h,then,dig::Kind(o.land.kind[0]),{1,2,0}),fields,o.purse,std::move(o.plan)); o.begun.resize(o.plan.works.size(),then); }
    return o;
}
/// What was led as works of the ground (planet/Delve.h): every way from its beginning to where it joins another or ends in a field, its corners worn round. look: the colours of what lies there, `rock` that of leaves.
inline std::vector<planet::Work> leads(const Waterings& w, const nation::Town& town, const planet::Surface& surface, const planet::Work& look) {
    const double R=surface.radius();
    std::vector<planet::Work> o; const auto& l=w.land; const nation::V up=town.dir; struct P { double x, y, bed, water, half; bool under, shaft; }; std::map<std::array<int,2>,P> laid;      // by work and cell: where its middle line went
    for (std::size_t n=0;n<w.plan.works.size();++n) { const auto& k=w.plan.works[n]; const double run=l.kind.empty() ? .6 : 1/std::min(dig::slope(dig::soaked(dig::soil(dig::Kind(l.kind[0]))),w.sky.g,1),1.4); std::size_t i=0; while (i<k.way.size()) { std::size_t j=i+1; while (j<k.way.size() && k.way[j].from==k.way[j-1].to) ++j;
            std::vector<P> line; const auto point=[&](int cell, double level, const watering::Stretch& q) { line.push_back({l.x(cell),l.y(cell),level-q.deep,q.deep,.5*std::max(q.wide,.24),q.way==watering::Way::Hollow,false}); }; point(k.way[i].from,k.way[i].level0,k.way[i]); for (std::size_t a=i;a<j;++a) { line.back().under=k.way[a].way==watering::Way::Hollow; point(k.way[a].to,k.way[a].level1,k.way[a]); line.back().under=false; }
            // It leaves the older way where that really runs.
            for (const int by:{int(n),k.joins}) if (by>=0) if (const auto it=laid.find({by,k.way[i].from});it!=laid.end()) { line.front().x=it->second.x; line.front().y=it->second.y; line.front().bed=std::max(line.front().bed,it->second.bed); break; }
            for (int turn=0;turn<3;++turn) { auto was=line; for (std::size_t a=1;a+1<line.size();++a) { line[a].x=.5*was[a].x+.25*(was[a-1].x+was[a+1].x); line[a].y=.5*was[a].y+.25*(was[a-1].y+was[a+1].y); } }
            // Whoever digs it walks along the slope and looks for the place where the land is as high as the water: up to six metres aside, no sharp bends, the best of all lines (one pass of dynamic programming over nine places a point).
            { std::vector<P> fine; for (std::size_t a=0;a<line.size();++a) { fine.push_back(line[a]); if (a+1<line.size()) { const auto &p=line[a], &q=line[a+1]; fine.push_back({.5*(p.x+q.x),.5*(p.y+q.y),.5*(p.bed+q.bed),.5*(p.water+q.water),.5*(p.half+q.half),p.under,false}); } } line=std::move(fine);
              constexpr int kPlaces=9; const std::size_t n2=line.size(); std::vector<std::array<double,kPlaces>> cost(n2); std::vector<std::array<int,kPlaces>> by(n2); std::vector<std::array<double,2>> aside(n2); const auto off=[](int q) { return (q-kPlaces/2)*1.5; };
              for (std::size_t a=0;a<n2;++a) { const auto &p=line[a ? a-1 : 0], &q=line[std::min(a+1,n2-1)]; const double dx=q.x-p.x, dy=q.y-p.y, L=std::max(std::hypot(dx,dy),1e-6); aside[a]={-dy/L,dx/L}; const bool tied=!a; for (int c=0;c<kPlaces;++c) { double own=0; if (tied) own=c==kPlaces/2 ? 0 : 1e9; else if (!line[a].under) { const double land=surface.height(vec(nation::over(up,R,line[a].x+aside[a][0]*off(c),line[a].y+aside[a][1]*off(c))),1), over=land-line[a].bed-line[a].water-.15; own=over>0 ? over*(1+over) : -1.6*over*(1-over); }
                      double best=a ? 1e18 : 0; int from=c; if (a) for (int b=0;b<kPlaces;++b) if (const double v=cost[a-1][std::size_t(b)]+.12*(off(c)-off(b))*(off(c)-off(b));v<best) { best=v; from=b; } cost[a][std::size_t(c)]=best+own; by[a][std::size_t(c)]=from; } }
              int c=int(std::min_element(cost[n2-1].begin(),cost[n2-1].end())-cost[n2-1].begin()); std::vector<double> moved(n2); for (std::size_t a=n2;a-->0;) { moved[a]=off(c); c=by[a][std::size_t(c)]; } auto even=moved; for (std::size_t a=1;a+1<n2;++a) even[a]=.5*moved[a]+.25*(moved[a-1]+moved[a+1]); for (std::size_t a=0;a<n2;++a) { line[a].x+=aside[a][0]*even[a]; line[a].y+=aside[a][1]*even[a]; } }
            for (std::size_t a=i;a<j;++a) laid.insert({{int(n),k.way[a].to},line[2*(a-i+1)]});
            // Water rounds every corner off.
            { std::vector<P> round{line.front()}; const auto mix=[](const P& p, const P& q, double t) { P o=t<.5 ? p : q; o.x=std::lerp(p.x,q.x,t); o.y=std::lerp(p.y,q.y,t); o.bed=std::lerp(p.bed,q.bed,t); o.water=std::lerp(p.water,q.water,t); o.half=std::lerp(p.half,q.half,t); o.under=p.under; return o; }; for (std::size_t a=0;a+1<line.size();++a) { if (a) round.push_back(mix(line[a],line[a+1],.25)); if (a+2<line.size()) round.push_back(mix(line[a],line[a+1],.75)); } round.push_back(line.back()); line=std::move(round); }
            double since=0; bool was=false; for (std::size_t a=0;a+1<line.size();++a) { if (line[a].under) { if (!was || since>=38) { line[a].shaft=was; since=0; } since+=std::hypot(line[a+1].x-line[a].x,line[a+1].y-line[a].y); } was=line[a].under; }
            for (std::size_t from=0;from+1<line.size();from+=std::size_t(planet::Work::kWays-1)) { const auto to=std::min(line.size(),from+std::size_t(planet::Work::kWays)); double x0=1e9, x1=-1e9, y0=1e9, y1=-1e9, low=1e9; for (auto a=from;a<to;++a) { x0=std::min(x0,line[a].x); x1=std::max(x1,line[a].x); y0=std::min(y0,line[a].y); y1=std::max(y1,line[a].y); low=std::min(low,line[a].bed); }
                planet::Work t=look; t.kind=planet::Work::Ditch; t.seed=std::uint32_t(nation::detail::mix(town.id*977ull+n*131+from+i)); const double mx=.5*(x0+x1), my=.5*(y0+y1); t.at=vec(nation::over(up,R,mx,my)); t.heading=0; t.along=.5*(y1-y0)+6; t.across=.5*(x1-x0)+6; t.side=run; t.level=low; t.grid=double(to-from); t.way=0; t.old=0; t.deep=.3; for (auto a=from;a<to;++a) if (!line[a].under) t.deep=std::max(t.deep,surface.height(vec(nation::over(up,R,line[a].x,line[a].y)),1)-line[a].bed);
                const planet::Vec e=std::fabs(t.at.y)<.9999 ? planet::normalize(planet::cross(planet::Vec{0,1,0},t.at)) : planet::Vec{1,0,0}, north=planet::cross(t.at,e);
                for (auto a=from;a<to;++a) { const auto d=(vec(nation::over(up,R,line[a].x,line[a].y))-t.at)*R; planet::Work::Way q; q.x=std::int16_t(std::lround(std::clamp(planet::dot(d,north)*20,-32000.,32000.))); q.y=std::int16_t(std::lround(std::clamp(-planet::dot(d,e)*20,-32000.,32000.))); q.bed=std::int16_t(std::lround(std::clamp((line[a].bed-low)*100,0.,32000.))); q.water=std::uint8_t(std::clamp(line[a].water*100,1.,255.)); q.form=std::uint8_t(std::clamp(int(std::lround(line[a].half/.04)),1,63)|(line[a].under ? 64 : 0)|(line[a].shaft ? 128 : 0)); t.way_(int(a-from),q); } o.push_back(t); }
            i=j; } }
    return o;
}
} // namespace genesis::world
