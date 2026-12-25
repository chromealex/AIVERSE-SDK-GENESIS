#pragma once
// The common streets of a large town (docs/folk-houses.md): src/Nation.h tells only where a district lies, how full it is and what it lives on; here it gets its streets and
// its houses. Every district is a cell of one net that never changes, so the same street is there in every year; a house comes when the district is full enough for it,
// stays where it is and is built anew, each in its own year, when a new age has come. So old houses stand between new ones for a century. No renderer.
//
//   cell(number)                     the corners of a district, metres of the town, against the clock
//   streets(town, year)              ways between the cells
//   fill(town, district, year, free) plots of the houses that stand in a year
#include "AbodePlan.h"

namespace genesis::world::abode {

using Spot2=std::array<double,2>;
/// Middle of the district with this number, 1 and up: a spiral of even density round the old town. The same net as in src/Nation.h.
inline Spot2 net(std::uint32_t number) { const double r=150+130*.52*std::sqrt(double(number)), a=number*2.399963229728653; return {r*std::sin(a),r*std::cos(a)}; }
struct Cell { std::vector<Spot2> line; std::vector<std::uint32_t> beyond; };       // beyond: the district over the side that starts at the corner; 0: none
inline Cell cell(std::uint32_t number) {
    const auto c=net(number); constexpr double R=84; Cell o; for (int i=0;i<4;++i) { o.line.push_back({c[0]+R*(i==0 || i==3 ? 1 : -1),c[1]+R*(i<2 ? 1 : -1)}); o.beyond.push_back(0); }
    const auto cut=[&](Spot2 at, Spot2 n, std::uint32_t who) { std::vector<Spot2> p; std::vector<std::uint32_t> b; const std::size_t m=o.line.size(); for (std::size_t i=0;i<m;++i) { const auto a=o.line[i], q=o.line[(i+1)%m]; const double da=(a[0]-at[0])*n[0]+(a[1]-at[1])*n[1], dq=(q[0]-at[0])*n[0]+(q[1]-at[1])*n[1]; const double t=da/(da-dq); const Spot2 x{a[0]+(q[0]-a[0])*t,a[1]+(q[1]-a[1])*t}; if (da<=0) { p.push_back(a); b.push_back(o.beyond[i]); if (dq>0) { p.push_back(x); b.push_back(who); } } else if (dq<=0) { p.push_back(x); b.push_back(o.beyond[i]); } } o.line=std::move(p); o.beyond=std::move(b); };
    const double q=std::sqrt(double(number)); const auto lo=std::uint32_t(std::max(1.,(q-2.7)*(q-2.7)*(q>2.7))), hi=std::uint32_t((q+2.7)*(q+2.7))+1; for (std::uint32_t j=lo;j<=hi;++j) { if (j==number) continue; const auto k=net(j); const double dx=k[0]-c[0], dy=k[1]-c[1], l=std::hypot(dx,dy); if (l<2*R*1.42) cut({c[0]+dx/2,c[1]+dy/2},{dx/l,dy/l},j); }
    const double r=std::hypot(c[0],c[1]); if (number<14) cut({c[0]*(r-58)/r,c[1]*(r-58)/r},{-c[0]/r,-c[1]/r},0); return o;
}
/// The age a lot has reached: a new one comes to it some time in the hundred years after it has come to the people.
inline Era reached(const Town& t, std::uint64_t lot, double year, double& built) { int e=1; built=-1e9; for (int i=1;i<9;++i) { const double from=t.since[std::size_t(i)]+(t.since[std::size_t(i)]<-1e8 ? 0 : (i>=int(Era::Machine) ? 110 : 60)*chance(lot,unsigned(70+i))); if (from<=year) { e=i; built=from; } } return Era(e); }

/// Do two houses stand in each other? Half a metre is forgiven.
inline bool clash(const Plot& a, const Plot& b) {
    const double dx=b.x-a.x, dy=b.y-a.y; const std::array<double,2> h[2]{{a.depth/2-.25,a.width/2-.25},{b.depth/2-.25,b.width/2-.25}}; const double turn[2]{a.heading,b.heading}; for (int i=0;i<2;++i) for (int k=0;k<2;++k) { const double t=turn[i]+k*planet::kPi/2, cx=std::cos(t), cy=std::sin(t); double reach=0; for (int j=0;j<2;++j) reach+=std::fabs(std::cos(turn[j]-t))*h[j][0]+std::fabs(std::sin(turn[j]-t))*h[j][1]; if (std::fabs(dx*cx+dy*cy)>=reach) return false; } return true;
}
/// Ways between the cells of all districts, each drawn once. As wide and as well made as the age.
inline void streets(const Town& t, double year, std::vector<Way>& out) {
    std::vector<std::uint32_t> here; for (const auto& d:t.districts) if (d.built<=year) here.push_back(d.number); std::sort(here.begin(),here.end());
    for (const auto& d:t.districts) { if (d.built>year || !d.number) continue; const auto c=cell(d.number); const double r=std::hypot(d.x,d.y); for (std::size_t i=0;i<c.line.size();++i) { const auto b=c.beyond[i]; if (b && b<d.number && std::binary_search(here.begin(),here.end(),b)) continue; Way w; w.built=d.built; w.gone=d.gone; const auto &p=c.line[i], &q=c.line[(i+1)%c.line.size()]; if (std::hypot(p[0]-q[0],p[1]-q[1])<3) continue; const bool main=chance(std::min(b ? b : d.number,d.number)*7ull,3)<.28 || r<320; w.grade=t.era>=Era::Electric ? 3 : t.era>=Era::Metal ? 2 : 1; w.width=t.era>=Era::Electric ? (main ? 9.5 : 6.5) : t.era>=Era::Machine ? (main ? 8 : 5.5) : main ? 5 : 3.4; w.line={p,q}; out.push_back(std::move(w)); } }
}
/// The houses of a district. free(x, y, half): nothing older stands there and the ground is dry; size: bodies of the people against 1.7 m.
inline void fill(const Town& t, const District& d, double year, double size, const std::function<bool(double,double,double)>& free, std::vector<Plot>& out) {
    if (year<d.built || !d.number) return; using Use=District::Use; const double u=std::clamp(size,.6,1.5), back=7.5*std::clamp(u,.8,1.3), slot=9.6*u; const auto c=cell(d.number); const std::size_t n=c.line.size(), first=out.size(); if (n<3) return;
    const std::uint64_t base=1ull<<63|(t.id&0xffffull)<<32|std::uint64_t(d.number&0xffffu)<<16; double rooms=0; const auto lotOf=[&](std::size_t side, int k, int row) { return base|std::uint64_t(side&15)<<11|std::uint64_t(row&3)<<9|std::uint64_t(k&31)<<4; };
    const auto put=[&](std::uint64_t lot, Kind kind, Era e, double built, double x, double y, double turn, double w, double deep, int storeys, double wealth) { if (!free(x,y,std::hypot(w,deep)*.36)) return; Plot p; p.id=lot|std::uint64_t(e); p.kind=kind; p.x=x; p.y=y; p.heading=turn; p.width=w; p.depth=deep; p.storeys=storeys; p.era=int(e); p.seed=unsigned(lot>>4); p.wealth=wealth; p.built=std::max(built,d.built); p.gone=d.gone; p.progress=std::clamp((year-p.built)/1.5,.05,1.); for (std::size_t i=first;i<out.size();++i) if (clash(out[i],p)) return; if (kind==Kind::Home || kind==Kind::Hall) rooms+=w*deep*storeys; out.push_back(p); };
    // The line of the fronts: the sides of the cell moved in.
    std::vector<Spot2> way(n), at(n); std::vector<double> len(n); for (std::size_t i=0;i<n;++i) { const auto &a=c.line[i], &b=c.line[(i+1)%n]; const double l=std::max(std::hypot(b[0]-a[0],b[1]-a[1]),1e-6); way[i]={(b[0]-a[0])/l,(b[1]-a[1])/l}; at[i]={a[0]-way[i][1]*back,a[1]+way[i][0]*back}; }
    std::vector<Spot2> corner(n); for (std::size_t i=0;i<n;++i) { const std::size_t h=(i+n-1)%n; const double det=way[h][0]*way[i][1]-way[h][1]*way[i][0]; if (std::fabs(det)<1e-3) corner[i]=at[i]; else { const double k=((at[i][0]-at[h][0])*way[i][1]-(at[i][1]-at[h][1])*way[i][0])/det; corner[i]={at[h][0]+way[h][0]*k,at[h][1]+way[h][1]*k}; } }
    const double r=std::hypot(d.x,d.y), core=std::clamp(1.25-r/std::max(t.radius,600.),.0,1.); int plants=0;
    for (std::size_t i=0;i<n;++i) { const auto a=corner[i], b=corner[(i+1)%n], w=way[i]; const double L=(b[0]-a[0])*w[0]+(b[1]-a[1])*w[1]; if (L<slot) continue; const double deep=(d.use==Use::Middle ? 15 : 11)*u; const auto trim=[&](std::size_t h, std::size_t j) { const double cosine=-(way[h][0]*way[j][0]+way[h][1]*way[j][1]), half=std::acos(std::clamp(cosine,-1.,1.))/2; return std::min(deep/std::max(std::tan(half),.35),L*.45)+.4; };
        const double from=trim((i+n-1)%n,i), to=L-trim(i,(i+1)%n), turn=std::atan2(-w[0],w[1]); const int m=int((to-from)/slot); if (m<1) continue; const double sw=(to-from)/m; const auto spot=[&](double k, double in) { return Spot2{a[0]+w[0]*(from+k*sw)-w[1]*in,a[1]+w[1]*(from+k*sw)+w[0]*in}; };
        for (int k=0;k<m;k+=2) { const auto lot=lotOf(i,k,0); if (chance(lot,1)>d.density*1.08) continue; double built; Era e=reached(t,lot,year,built); const double luck=chance(lot,2); const bool pair=k+1<m; const auto mid=spot(pair ? k+1 : k+.5,deep/2); const double wide=pair ? 2*sw : sw;
            if (e>=Era::Machine && (d.use==Use::Works || d.use==Use::Port) && plants<2 && m>=4 && k==0) { const auto c2=spot(m/2.,13.5*u+1); const double W=std::min(m*sw,46*u); if (std::hypot(c2[0]-d.x,c2[1]-d.y)<70) { put(lot,Kind::Factory,e,built,c2[0],c2[1],turn,W,27*u,1,.4); ++plants; break; } }
            if (e>=Era::Machine) { const bool work=d.use==Use::Works || d.use==Use::Port || (d.use==Use::Craft && luck<.4); if (work) { if (luck<.75) put(lot,Kind::Factory,e,built,mid[0],mid[1],turn,wide*.96,deep*.98,1,.4); continue; }
                int high; if (e==Era::Machine) high=d.use==Use::Middle ? 4+int(luck*2.6) : 2+int((.4+core)*luck*3.6); else if (d.use==Use::Middle) high=e>=Era::Rocket ? 14+int(30*core*luck*luck)+int(8*luck) : 7+int(13*core*luck); else high=(e>=Era::Rocket ? 5 : 4)+int((e>=Era::Rocket ? 12 : 6)*(.35+core)*luck); put(lot,d.use==Use::Middle && e>=Era::Electric ? Kind::Hall : Kind::Home,e,built,mid[0],mid[1],turn,wide*(high>9 ? .82 : .985),deep*(high>9 ? 1.05 : 1),high,std::clamp(.25+.5*core+.4*(luck-.5),0.,1.)); continue; }
            for (int j=0;j<(pair ? 2 : 1);++j) { const auto one=lotOf(i,k+j,0); if (chance(one,3)>d.density*1.15) continue; const double l2=chance(one,4), deep2=deep*(.62+.25*chance(one,5)); const auto s=spot(k+j+.5,deep2/2); if (d.use==Use::Craft && l2<.45) put(one,Kind::Workshop,e,built,s[0],s[1],turn,sw*.9,deep2,1,.3); else if ((d.use==Use::Port || d.use==Use::Works) && l2<.5) put(one,Kind::Store,e,built,s[0],s[1],turn,sw*.7,deep2*.7,1,.3); else put(one,Kind::Home,e,built,s[0],s[1],turn,sw*(e>=Era::Metal ? .985 : .84),deep2,1+int(l2*(e>=Era::Metal ? 2.99 : 1.4)),std::clamp(.2+.4*core+.5*(l2-.5),0.,1.)); }
        }
        // Sheds in the yards behind.
        if (t.era<=Era::Machine) for (int k=0;k<m;++k) { const auto lot=lotOf(i,k,1); if (chance(lot,1)>d.density*.45) continue; double built; const Era e=reached(t,lot,year,built); const auto s=spot(k+.5,deep+6*u+4*u*chance(lot,2)); if (std::hypot(s[0]-d.x,s[1]-d.y)>50) continue; put(lot,chance(lot,3)<.5 ? Kind::Workshop : Kind::Store,std::min(e,Era::Metal),built,s[0],s[1],turn+(chance(lot,9)<.5 ? 0 : planet::kPi),4.6*u,3.6*u,1,.2); }
    }
    if (out.size()==first && d.population>0) return;
    double left=d.population*1.02+1; if (rooms>0) for (std::size_t i=first;i<out.size();++i) { auto& p=out[i]; if (p.kind!=Kind::Home && p.kind!=Kind::Hall) { p.jobs=p.kind==Kind::Factory ? 80 : 3; continue; } p.beds=int(std::ceil(left*p.width*p.depth*p.storeys/rooms)); if (p.kind==Kind::Hall) p.jobs=p.storeys*12; }
}
} // namespace genesis::world::abode
