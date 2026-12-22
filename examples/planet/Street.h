#pragma once
// What stands in the streets of a town: parked cars, lamps, traffic lights, benches, bins. Part of Town.h, which includes it
// where the cell and its helpers are known; the same things stand in the same places every time. Everything goes to
// `Cell::cars` with the number of its model in examples/world/town/cars.bin (tools/blender/cars.py); Cities.h draws them.
#include "Town.h"
namespace genesis::town::detail {
struct Kerb { float length, width, share; };
inline constexpr Kerb kCars[]{{4.12f,1.78f,.36f},{4.78f,1.83f,.70f},{4.5f,1.9f,.90f},{5.8f,2.02f,.975f},{7.1f,2.44f,1}};
/// Cars at the kerbs of quiet streets and in rows on car parks; the same ones every time.
inline void park(Cell& c) {
    const double unit=c.metres/kUnit; constexpr int N=1024; const double q=double(N)/kUnit;
    std::vector<std::uint8_t> full(std::size_t(N)*N,0);     // houses, and where other streets run
    const auto at=[&](double x, double y) -> std::uint8_t* { const int i=int(std::floor(x*q)), j=int(std::floor(y*q)); return i<0 || j<0 || i>=N || j>=N ? nullptr : &full[std::size_t(j)*N+std::size_t(i)]; };
    for (const auto& h:c.houses) if (h.low<3) for (const auto& r:h.rings) for (std::size_t i=0;i<r.size();++i) { const Point a=r[i], b=r[(i+1)%r.size()]; const int n=1+int(std::hypot(b.x-a.x,b.y-a.y)*q); for (int k=0;k<=n;++k) if (auto* v=at(a.x+double(b.x-a.x)*k/n,a.y+double(b.y-a.y)*k/n)) *v=1; }
    // Nobody parks on a square.
    for (const auto& a:c.patches) if (a.kind==Plaza) for (int j=0;j<N;++j) { std::vector<double> x; const double y=(j+.5)/q; for (const auto& r:a.rings) for (std::size_t i=0,k=r.size()-1;i<r.size();k=i++) if ((r[i].y>y)!=(r[k].y>y)) x.push_back(double(r[k].x-r[i].x)*(y-r[i].y)/(r[k].y-r[i].y)+r[i].x);
        std::sort(x.begin(),x.end()); for (std::size_t i=0;i+1<x.size();i+=2) for (int k=std::max(int(x[i]*q),0);k<=std::min(int(x[i+1]*q),N-1);++k) full[std::size_t(j)*N+std::size_t(k)]=1; }
    std::unordered_map<std::uint64_t,int> met; const auto id=[](Point p) { return std::uint64_t(std::uint32_t(p.x))<<32|std::uint32_t(p.y); };
    for (const auto& r:c.roads) if (r.way<=Pedestrian) for (const auto& p:r.line) ++met[id(p)];
    std::vector<Point> corners; for (const auto& r:c.roads) if (r.way<=Pedestrian) for (const auto& p:r.line) if (met[id(p)]>1) corners.push_back(p);
    std::unordered_map<std::uint32_t,std::vector<Point>> near; for (const auto& p:corners) near[std::uint32_t(p.y>>9)<<16|std::uint32_t(p.x>>9&0xffff)].push_back(p);
    const auto crossing=[&](double x, double y, double metres) { const int i=int(x)>>9, j=int(y)>>9; for (int b=j-1;b<=j+1;++b) for (int a=i-1;a<=i+1;++a) if (const auto k=near.find(std::uint32_t(b)<<16|std::uint32_t(a&0xffff)); k!=near.end()) for (const auto& p:k->second) if (std::hypot(p.x-x,p.y-y)*unit<metres) return true; return false; };
    static constexpr std::uint32_t kPaint[16]={0xdcddda,0xd4d5d3,0xcbcdcc,0xdddcd6,0x17181a,0x1c1d20,0x232529,0x5c6066,0x74787c,0x8c9094,0xb4b7ba,0xa4a8ac,0x22375e,0x7c1714,0x39566e,0x5a4a38};
    const auto stand=[&](double x, double y, double dx, double dy, std::uint32_t s, bool lorries) {
        if (x<0 || y<0 || x>=kUnit || y>=kUnit) return; for (const double e:{-2.2,0.,2.2}) if (const auto* v=at(x+dx*e/unit,y+dy*e/unit); v && *v) return;
        Car o; o.at={std::int32_t(x),std::int32_t(y)}; const float k=chance(s)*(lorries ? 1.f : .9f); while (o.kind<4 && k>kCars[o.kind].share) ++o.kind; const double turn=(chance(s^5)-.5)*.05; o.dx=float(dx-dy*turn); o.dy=float(dy+dx*turn); if (chance(s^9)<.25f && !lorries) o.dx=-o.dx, o.dy=-o.dy;
        o.paint=paint(hex(o.kind>=3 && chance(s^3)<.75f ? 0xd8d9d9 : kPaint[mix(s^17)&15]),.80f); c.cars.push_back(o); };
    for (const auto& r:c.roads) {
        if (r.bridge || r.tunnel || r.earth || r.crossing || r.link || r.strip || !(r.way==Secondary || r.way==Tertiary || r.way==Residential || r.way==Unclassified || r.way==Living || (r.way==Service && r.wide>=4))) continue;
        const float want=r.way==Service ? .22f : r.way==Secondary ? .25f : r.way==Tertiary ? .42f : .60f; double s=3;
        for (std::size_t i=1;i<r.line.size();++i) {
            const double dx=r.line[i].x-r.line[i-1].x, dy=r.line[i].y-r.line[i-1].y, l=std::hypot(dx,dy)*unit; if (l<.01) continue; const double ux=dx/l*unit, uy=dy/l*unit;
            for (;s<l;s+=6.1) for (const double side:{-1.,1.}) {
                const double x=r.line[i-1].x+ux*s/unit, y=r.line[i-1].y+uy*s/unit; const std::uint32_t k=mix(std::uint32_t(x*7)+std::uint32_t(y*13)*31u+(side>0 ? 77u : 0u)), block=mix(std::uint32_t(int(x)>>10)*91u+std::uint32_t(int(y)>>10)+(side>0));
                if (chance(k)>want*(.45f+1.1f*chance(block)) || crossing(x,y,11)) continue;
                const double off=(r.wide*.5-(r.wide>=6.5 ? 1.05 : .35))*side; stand(x-uy*off/unit,y+ux*off/unit,ux*side,uy*side,mix(k^0x51),false);
            }
            s-=l;
        }
    }
    for (const auto& a:c.patches) if (a.kind==Parking && !a.rings.empty() && a.rings[0].size()>2) {
        const auto& o=a.rings[0]; double best=0, ux=1, uy=0, x0=1e18, x1=-1e18, y0=1e18, y1=-1e18; for (std::size_t i=0;i<o.size();++i) { const Point p=o[i], n=o[(i+1)%o.size()]; const double l=std::hypot(n.x-p.x,n.y-p.y); if (l>best) best=l, ux=(n.x-p.x)/l, uy=(n.y-p.y)/l; }
        for (const auto& p:o) { const double u=p.x*ux+p.y*uy, v=-p.x*uy+p.y*ux; x0=std::min(x0,u); x1=std::max(x1,u); y0=std::min(y0,v); y1=std::max(y1,v); }
        const auto in=[&](double x, double y) { bool b=false; for (const auto& r:a.rings) for (std::size_t i=0,j=r.size()-1;i<r.size();j=i++) if ((r[i].y>y)!=(r[j].y>y) && x<double(r[j].x-r[i].x)*(y-r[i].y)/(r[j].y-r[i].y)+r[i].x) b=!b; return b; };
        const double bay=2.6/unit, full2=17/unit, deep=2.6/unit; const float share=.35f+.5f*chance(mix(std::uint32_t(o[0].x*3+o[0].y))); int row=0;
        for (double v=y0+deep;v<y1-deep*.6 && row<200;v+=row&1 ? full2-5.2/unit*1. : 5.2/unit*1.02,++row) for (double u=x0+bay*.6;u<x1-bay*.4;u+=bay) {      // two rows back to back, then a lane
            const double x=u*ux-v*uy, y=u*uy+v*ux; const std::uint32_t k=mix(std::uint32_t(int(x))*31u+std::uint32_t(int(y))); if (chance(k)>share) continue; const double e=2.4/unit, w=1/unit;
            if (!in(x-uy*e+ux*w,y+ux*e+uy*w) || !in(x+uy*e-ux*w,y-ux*e-uy*w)) continue; const double way=row&1 ? -1 : 1; stand(x,y,-uy*way,ux*way,mix(k^9),false); }
    }
}
/// Lamps, traffic lights, benches and bins, turned to the road they belong to.
inline void furnish(Cell& c) {
    const double unit=c.metres/kUnit; const Habit way=habit(c.lat,c.lon); struct Side { Point a, b; Way way; float wide; };
    std::unordered_map<std::uint32_t,std::vector<Side>> near; const auto id=[](int i, int j) { return std::uint32_t(j)<<16|std::uint32_t(i&0xffff); };
    for (const auto& r:c.roads) if (r.way<=Pedestrian && !r.tunnel) for (std::size_t i=1;i<r.line.size();++i) { const Point a=r.line[i-1], b=r.line[i]; for (int y=std::min(a.y,b.y)>>9;y<=std::max(a.y,b.y)>>9;++y) for (int x=std::min(a.x,b.x)>>9;x<=std::max(a.x,b.x)>>9;++x) near[id(x,y)].push_back({a,b,r.way,r.wide}); }
    // on whose carriageway the point is: a lamp drawn there goes to its edge, a bench is left out
    const auto on=[&](Point p, double more, Point* edge) {
        bool any=false; for (int y=(p.y>>9)-1;y<=(p.y>>9)+1;++y) for (int x=(p.x>>9)-1;x<=(p.x>>9)+1;++x) if (const auto k=near.find(id(x,y)); k!=near.end()) for (const auto& s:k->second) { if (s.way>=Footway) continue;
            const double dx=s.b.x-s.a.x, dy=s.b.y-s.a.y, l=std::hypot(dx,dy), t=((p.x-s.a.x)*dx+(p.y-s.a.y)*dy)/std::max(l*l,1e-9), half=s.wide*.5/unit; if (l<1e-6 || t<0 || t>1) continue;
            const double side=((p.y-s.a.y)*dx-(p.x-s.a.x)*dy)/l; if (std::abs(side)>=half+more/unit) continue; any=true;
            if (edge) { const double go=(half+(more+.15)/unit)*(side<0 ? -1 : 1); *edge={std::int32_t(s.a.x+dx*t-dy/l*go),std::int32_t(s.a.y+dy*t+dx/l*go)}; } }
        return any; };
    const auto stand=[&](Point p, int kind, Color paint) {
        if (Point e; on(p,.35,&e)) { p=e; if (on(p,.2,nullptr)) return; }
        double best=40/unit; Car o; o.at=p; o.kind=std::uint8_t(kind); o.paint=paint; for (int y=(p.y>>9)-1;y<=(p.y>>9)+1;++y) for (int x=(p.x>>9)-1;x<=(p.x>>9)+1;++x) if (const auto k=near.find(id(x,y)); k!=near.end()) for (const auto& s:k->second) {
            const double dx=s.b.x-s.a.x, dy=s.b.y-s.a.y, t=std::clamp(((p.x-s.a.x)*dx+(p.y-s.a.y)*dy)/std::max(dx*dx+dy*dy,1e-9),0.,1.), ex=s.a.x+dx*t-p.x, ey=s.a.y+dy*t-p.y, d=std::hypot(ex,ey); if (d<best && d>1e-6) { best=d; o.dx=float(ex/d); o.dy=float(ey/d); } }
        c.cars.push_back(o); };
    const bool old=way.palette==1; for (const auto& p:c.lamps) if (p.x>=0 && p.y>=0 && p.x<kUnit && p.y<kUnit) stand(p,old || chance(mix(std::uint32_t(p.x>>11)*31u+std::uint32_t(p.y>>11)))<.12f ? 6 : 5,{});
    for (const auto& p:c.signals) if (p.x>=0 && p.y>=0 && p.x<kUnit && p.y<kUnit) {       // the map has them in the middle of the road: they stand at its edge
        double best=6/unit; const Side* road=nullptr; if (const auto k=near.find(id(p.x>>9,p.y>>9)); k!=near.end()) for (const auto& s:k->second) { const double dx=s.b.x-s.a.x, dy=s.b.y-s.a.y, t=std::clamp(((p.x-s.a.x)*dx+(p.y-s.a.y)*dy)/std::max(dx*dx+dy*dy,1e-9),0.,1.), d=std::hypot(s.a.x+dx*t-p.x,s.a.y+dy*t-p.y); if (d<best && s.way<Pedestrian) best=d, road=&s; }
        if (!road) continue; const double dx=road->b.x-road->a.x, dy=road->b.y-road->a.y, l=std::max(std::hypot(dx,dy),1e-9), off=(road->wide*.5+.7)/unit; for (const double e:{-1.,1.}) { Car o; o.at={std::int32_t(p.x-dy/l*off*e),std::int32_t(p.y+dx/l*off*e)}; o.kind=7; o.dx=float(-dx/l*e); o.dy=float(-dy/l*e); c.cars.push_back(o); } }
    for (const auto& r:c.roads) if ((r.way==Footway || r.way==Pedestrian) && !r.crossing && !r.bridge && !r.tunnel && !r.earth) {
        double s=14; for (std::size_t i=1;i<r.line.size();++i) { const double dx=r.line[i].x-r.line[i-1].x, dy=r.line[i].y-r.line[i-1].y, l=std::hypot(dx,dy)*unit; if (l<.01) continue;
            for (;s<l;s+=34) { const auto k=mix(std::uint32_t(r.line[i-1].x+int(s))*131u+std::uint32_t(r.line[i-1].y)); if (chance(k)>.42f) continue; const double e=(k&64 ? 1 : -1)*(r.wide*.5+.7)/unit, ux=dx/l, uy=dy/l; const double x=r.line[i-1].x+ux*s-uy*e*unit, y=r.line[i-1].y+uy*s+ux*e*unit; if (x<0 || y<0 || x>=kUnit || y>=kUnit || on({std::int32_t(x),std::int32_t(y)},1,nullptr)) continue;
                Car o; o.at={std::int32_t(x),std::int32_t(y)}; o.kind=8; const double n=std::hypot(ux,uy), g=k&64 ? 1 : -1; o.dx=float(uy/n*g); o.dy=float(-ux/n*g); c.cars.push_back(o); if (k&128) { o.kind=9; o.at.x+=std::int32_t(ux/n*1.5/unit); o.at.y+=std::int32_t(uy/n*1.5/unit); c.cars.push_back(o); } }
            s-=l; } }
}
} // namespace genesis::town::detail
