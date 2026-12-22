// Towns of the Earth (examples/planet/Town.h, Tiles.h): a small tile of the public map becomes houses, streets and rails that
// stand where the map has them, and broken bytes never do more than leave them out.
#include "../examples/planet/Tiles.h"
#include <cstdio>
#include <string>
#include <utility>

using namespace genesis;
using planet::Vec;
namespace {
int failures=0;
void check(bool ok, const char* what, double value) { if (!ok) { ++failures; std::fprintf(stderr,"FAILED %s: %g\n",what,value); } }

// ---- a writer of vector tiles, only what the test needs
using Bytes=std::vector<std::uint8_t>;
void number(Bytes& b, std::uint64_t v) { while (v>127) { b.push_back(std::uint8_t(v&127)|128); v>>=7; } b.push_back(std::uint8_t(v)); }
void bytes(Bytes& b, int key, const Bytes& v) { number(b,std::uint64_t(key)*8+2); number(b,v.size()); b.insert(b.end(),v.begin(),v.end()); }
void bytes(Bytes& b, int key, const std::string& v) { bytes(b,key,Bytes(v.begin(),v.end())); }
using Line=std::vector<std::pair<int,int>>;
struct Layer {
    Bytes things, keys, values; int count=0;
    void add(int type, const Line& l, const std::vector<std::pair<std::string,std::string>>& texts, const std::vector<std::pair<std::string,double>>& numbers={}) {
        Bytes tags, shape, thing;
        const auto tag=[&](const std::string& k, const Bytes& v) { bytes(keys,3,k); bytes(values,4,v); number(tags,std::uint64_t(count)); number(tags,std::uint64_t(count++)); };
        for (const auto& [k,v]:texts) { Bytes q; bytes(q,1,v); tag(k,q); }
        for (const auto& [k,v]:numbers) { Bytes q; q.push_back(3*8+1); std::uint64_t n; std::memcpy(&n,&v,8); for (int i=0;i<8;++i) q.push_back(std::uint8_t(n>>(8*i))); tag(k,q); }
        int x=0, y=0; const auto step=[&](int v) { number(shape,std::uint64_t(v<0 ? -2*v-1 : 2*v)); };
        for (std::size_t i=0;i<l.size();++i) { if (i==0) number(shape,9); if (i==1) number(shape,(l.size()-1)*8+2); step(l[i].first-x); step(l[i].second-y); x=l[i].first; y=l[i].second; }
        if (type==3) number(shape,15);
        bytes(thing,2,tags); number(thing,3*8); number(thing,std::uint64_t(type)); bytes(thing,4,shape); bytes(things,2,thing);
    }
    Bytes tile(const std::string& name) const { Bytes l, t; bytes(l,1,name); l.insert(l.end(),things.begin(),things.end()); l.insert(l.end(),keys.begin(),keys.end()); l.insert(l.end(),values.begin(),values.end()); number(l,5*8); number(l,4096); bytes(t,3,l); return t; }
};
double areaOf(const town::Flat& f, int from, int to, double metres) {
    double a=0; for (auto i=f.first[from];i+2<f.first[to];i+=3) { const auto &p=f.points[f.index[i]], &q=f.points[f.index[i+1]], &r=f.points[f.index[i+2]]; a+=std::fabs((q.x-p.x)*(r.y-p.y)-(r.x-p.x)*(q.y-p.y))*.5; } return a*metres*metres;
}
}

int main() {
    // Two houses, one of a known height and one that the border of the tile cuts; a street, a railway with a bridge, a pond, a tree.
    Layer houses, ways, land;
    houses.add(3,{{1000,1000},{1100,1000},{1100,1050},{1000,1050}},{{"id","a"},{"class","apartments"},{"roof_shape","gabled"}},{{"height",20}});
    houses.add(3,{{4000,2000},{4160,2000},{4160,2100},{4000,2100}},{{"id","b"}});
    ways.add(2,{{0,1500},{4096,1500}},{{"class","residential"},{"subtype","road"}});
    ways.add(2,{{500,200},{3500,200}},{{"class","standard_gauge"},{"subtype","rail"},{"rail_flags","[{\"between\":[0.4,0.6],\"values\":[\"is_bridge\"]}]"}});
    land.add(1,{{600,600}},{{"class","tree"}});
    const Bytes b=houses.tile("building"), t=ways.tile("segment"), g=land.tile("land");
    constexpr std::uint32_t X=9824, Y=5030; constexpr double R=6371000;      // even: the ground tile of zoom 13 starts at the same corner
    town::Cell c; check(town::readTiles(X,Y,b,t,g,c),"the tile is read",0);
    check(c.houses.size()==2,"houses",double(c.houses.size())); check(c.trees.size()==1,"trees",double(c.trees.size()));
    int rail=0, bridge=0; for (const auto& r:c.roads) if (r.way==town::Rail) { ++rail; bridge+=r.bridge; } check(rail==3 && bridge==1,"a railway falls into three pieces at its bridge",rail+bridge*.1);
    if (failures) return 1;
    const auto& a=c.houses[0].measured ? c.houses[0] : c.houses[1]; const auto& cut=c.houses[0].measured ? c.houses[1] : c.houses[0];
    const double side=c.metres/4096, want=100*50*side*side; check(std::fabs(a.area/want-1)<.01,"area of a house",a.area/want); check(a.height==20,"measured height",a.height); check(!cut.measured,"a height nobody measured is not called measured",0);
    town::finish(c); for (const auto& h:c.houses) check(h.height>2 && h.height<60,"height of a house",h.height);

    const auto ground=[](Vec d) { return 40+d.y*3; }; const std::function<double(Vec)> high=ground;
    const auto f=town::flat(c); double roofs=0; for (const auto& h:c.houses) roofs+=h.area; const double drawn=areaOf(f,town::Flat::Roofs,town::Flat::Crowns,c.metres); check(std::fabs(drawn/roofs-1)<.02,"roofs on the sheet cover the houses",drawn/roofs);
    for (const auto i:f.index) if (i>=f.points.size()) { check(false,"index of the sheet",double(i)); break; }
    // The nearest houses come by sixteenths of the cell; together they hold everything that the lighter mesh holds.
    std::size_t last=1u<<30;
    for (int detail=0;detail<3;++detail) {
        std::size_t points=0, stands=0; double top=0;
        for (int sub=0;sub<(detail ? 1 : 16);++sub) {
            const auto m=detail ? town::mesh(c,detail,R,high) : town::mesh(c,0,R,high,sub); points+=m.points.size(); stands+=m.stands.size();
            for (const auto i:m.index) if (i>=m.points.size()) { check(false,"index of the houses",double(i)); break; }
            const Vec mid{m.centre[0],m.centre[1],m.centre[2]}; for (const auto& p:m.points) top=std::max(top,std::sqrt(planet::dot(mid+Vec{p.at[0],p.at[1],p.at[2]},mid+Vec{p.at[0],p.at[1],p.at[2]}))-R-40);
            const auto o=detail ? town::parcel(c,m,detail) : town::parcel(c,m,0,sub); town::Parcel head; std::memcpy(&head,o.data(),sizeof head); const std::uint32_t z=detail ? 1 : 4;
            check(o.size()==sizeof head+m.points.size()*sizeof(town::Vertex)+m.index.size()*4+m.stands.size()*sizeof(town::Stand)+m.lanes.size()*sizeof(town::Lane) && head.x==X*z+std::uint32_t(detail ? 0 : sub&3) && head.y==Y*z+std::uint32_t(detail ? 0 : sub>>2),"parcel of the houses",double(o.size()));
        }
        check(points<=last,"farther is lighter",double(points)); if (detail) last=points; if (detail<2) check(top>18 && top<32,"the tallest roof",top); if (!detail) check(stands>0 && stands<=c.cars.size(),"what stands in the streets",double(stands));
    }
    // Lamps keep off the carriageway, and nothing of the invented is in a house.
    for (const auto& q:c.cars) if (q.kind==town::Lamp || q.kind==town::Lantern) for (const auto& r:c.roads) if (r.way<town::Pedestrian) for (std::size_t i=1;i<r.line.size();++i) { const double dx=r.line[i].x-r.line[i-1].x, dy=r.line[i].y-r.line[i-1].y, l=std::max(std::hypot(dx,dy),1e-9), t=std::clamp(((q.at.x-r.line[i-1].x)*dx+(q.at.y-r.line[i-1].y)*dy)/(l*l),0.,1.);
        if (const double d=std::hypot(r.line[i-1].x+dx*t-q.at.x,r.line[i-1].y+dy*t-q.at.y)*c.metres/town::kUnit; d<r.wide*.5) { check(false,"a lamp stands on the road",d); break; } }
    for (const auto& p:c.wood) for (const auto& h:c.houses) { bool in=false; for (const auto& q:h.rings) for (std::size_t i=0,k=q.size()-1;i<q.size();k=i++) if ((q[i].y>p.at.y)!=(q[k].y>p.at.y) && p.at.x<double(q[k].x-q[i].x)*(p.at.y-q[i].y)/(q[k].y-q[i].y)+q[i].x) in=!in; if (in) check(false,"a tree in a house",p.at.x); }
    // A dome drawn as a pile of slices becomes one; a part that hangs over nothing comes down.
    {
        town::Cell d; d.z=14; d.x=X; d.y=Y; d.place(); const auto part=[&](int x, int y, int half, float low, float high) { town::House_ h; h.part=h.measured=true; h.low=low; h.height=high; h.rings={{{x-half,y-half},{x+half,y-half},{x+half,y+half},{x-half,y+half}}}; d.houses.push_back(h); };
        part(9000,9000,90,0,20); for (int i=0;i<10;++i) part(9000,9000,100-i*9,20+float(i),21+float(i)); part(20000,20000,60,30,40); town::finish(d); int domes=0, hang=0; for (const auto& h:d.houses) { domes+=h.roof==town::Onion || h.roof==town::Dome; hang+=h.low>25; }
        check(d.houses.size()==3 && domes==1,"a pile of slices is a dome",double(d.houses.size())); check(hang==0,"nothing hangs in the air",hang);
    }
    // Rails lie on the ground, pieces of one line meet, and the parcel gives them back bit for bit.
    const auto lines=town::tracks(c,R,high); check(lines.size()==3,"lines of rails",double(lines.size()));
    for (const auto& l:lines) for (const auto& p:l.line) { const double h=std::sqrt(planet::dot(p,p))-R-ground(planet::normalize(p)); if (h<.1 || h>12) { check(false,"a rail over the ground",h); break; } }
    int met=0; for (const auto& p:lines) for (const auto& q:lines) if (&p!=&q) for (const auto& u:{p.line.front(),p.line.back()}) for (const auto& v:{q.line.front(),q.line.back()}) { const Vec d=planet::normalize(u)-planet::normalize(v); met+=std::sqrt(planet::dot(d,d))*R<.2; } check(met==4,"ends of the pieces meet",met);
    const auto s=town::streets(c,R,high); town::Parcel head; std::memcpy(&head,s.data(),sizeof head);
    const auto* tail=s.data()+sizeof head+head.points*sizeof(town::FlatVertex)+head.index*4+head.lights*sizeof(town::LightVertex);
    const auto back=town::railLines(tail,head.rails); bool same=back.size()==lines.size(); for (std::size_t i=0;same && i<back.size();++i) same=back[i].line.size()==lines[i].line.size() && !std::memcmp(back[i].line.data(),lines[i].line.data(),back[i].line.size()*sizeof(Vec)); check(same,"rails through the parcel",double(back.size()));
    check(head.trees==c.wood.size() && head.trees>=1 && s.size()==std::size_t(tail-s.data())+head.rails+head.trees*sizeof(town::Tree)+std::size_t(head.mask)*head.mask/8,"parcel of the streets",double(s.size()));
    const town::Mask mask(X,Y,14,int(head.mask),tail+head.rails+head.trees*sizeof(town::Tree)); check(mask.taken(c.direction(8400,8200)) && mask.taken(c.direction(4000,12000)) && !mask.taken(c.direction(4800,4800)),"where nothing may grow",0);

    {   // A place made by hand: the map gives way inside its outline, ways are cut there, the rest stays.
        static constexpr town::Spot outline[]={{-60,-60},{60,-60},{60,60},{-60,60}};
        const town::Place place[]={{"test",48.8566,2.3522,outline,4,town::GoneAll,[](town::Dresser& d) { d.area({{-50,-50},{50,-50},{50,50},{-50,50}},{120,120,120},town::Cobbles); d.lamp(5,5); d.row({-40,0},{40,0},10,.6f,0); d.thing(0,9,town::Bench,90); d.house({{{20,20},{30,20},{30,30},{20,30}}},8,{200,190,170},{90,90,90}); }}};
        const double n=16384; const double fx=(2.3522+180)/360*n, fy=(.5-std::log(std::tan(planet::kPi/4+48.8566*planet::kPi/360))/(2*planet::kPi))*n;
        town::Cell q; q.z=14; q.x=std::uint32_t(fx); q.y=std::uint32_t(fy); q.place(); town::Dresser d(q,place[0]);
        const auto box=[&](double e, double m) { town::House_ h; h.rings={d.ring({{e,m},{e+10,m},{e+10,m+10},{e,m+10}})}; town::detail::measure(h,q.metres/town::kUnit); q.houses.push_back(h); }; box(0,0); box(100,0);
        d.way({{-200,3},{200,3}},town::Residential,7); q.lamps={d.at(1,1),d.at(90,1)}; town::detail::clearPlaces(q,place); town::detail::settle(q,town::GoneLamps); town::detail::settle(q,town::GoneTrees|town::GoneThings);
        double inside=0; for (const auto& r:q.roads) for (const auto& v:r.line) inside=std::max(inside,60-std::fabs(double(v.x)-d.at(0,0).x)*q.metres/town::kUnit);
        check(q.houses.size()==2 && q.houses[1].made && std::fabs(q.houses[1].area-100)<3,"houses of a place",double(q.houses.size())); check(q.roads.size()==2 && inside<.5,"ways cut at a place",inside);
        check(q.lamps.size()==2 && q.wood.size()==9 && q.cars.size()==1 && q.patches.size()==1,"what a place puts",double(q.wood.size()));
    }

    {   // Where people went away nothing drives and no lamp burns; the towns beside live.
        const double n=16384, la=51.4053, lo=30.0585; town::Cell p; p.z=14; p.metres=1526; p.x=std::uint32_t((lo+180)/360*n); p.y=std::uint32_t((.5-std::asinh(std::tan(la*planet::kPi/180))/(2*planet::kPi))*n); town::detail::Zones zones(p);
        check(zones.at(16384,16384)==town::Deserted,"Pripyat lies deserted",zones.at(16384,16384)); p.x+=40; check(town::detail::Zones(p).near.empty(),"another town lives",0);
    }

    {   // A street eight metres wide from wall to wall keeps pavements on both sides, with a stone along each of them.
        town::Cell q; q.z=14; q.x=X; q.y=Y; q.place(); const double u=q.metres/town::kUnit; const auto at=[&](double e, double m) { return town::Point{std::int32_t(12000+e/u),std::int32_t(12000+m/u)}; };
        for (int side=0;side<2;++side) for (int k=0;k<6;++k) { town::House_ h; const double y0=side ? 4 : -16, x0=k*15; h.rings={{at(x0,y0),at(x0+15,y0),at(x0+15,y0+12),at(x0,y0+12)}}; h.height=15; h.measured=true; town::detail::measure(h,u); q.houses.push_back(h); }
        town::Road r; r.way=town::Residential; r.wide=8; r.line={at(0,0),at(90,0)}; q.roads={r}; town::detail::furnish(q);
        const double wide=q.roads[0].wide; check(wide>=2.8 && wide<5.4,"the carriageway between the houses",wide); double length[2]{}; int off=0, ends=0;
        for (const auto& s:q.cars) if (s.kind==town::Kerb) { const double y=(s.at.y-12000)*u; length[y>0]+=s.paint[0]*.05; ends+=(s.paint[1]&1)+(s.paint[1]>>1); off+=std::fabs(std::fabs(y)-wide*.5)>.06 || (s.dx>0)!=(y<0); }       // on the edge, the pavement on its left
        check(std::fabs(length[0]-90)<1 && std::fabs(length[1]-90)<1,"the kerb is as long as the street",length[0]+length[1]); check(off==0,"stones off the edge",off); check(ends==4,"a kerb sinks only at its ends",ends);
    }

    // Broken bytes: cut short and spoiled, the reader stays inside them.
    std::uint32_t seed=7; for (int k=0;k<4000;++k) {
        Bytes u=k%3==0 ? b : k%3==1 ? t : g; seed=seed*1664525u+1013904223u; if (k&1) u.resize(seed%u.size()); else for (int i=0;i<4;++i) { seed=seed*1664525u+1013904223u; u[(seed>>8)%u.size()]=std::uint8_t(seed>>24); }
        town::Cell q; town::readTiles(X,Y,k%3==0 ? u : b,k%3==1 ? u : t,k%3==2 ? u : g,q); if (k<200) { town::finish(q); town::streets(q,R,high); town::mesh(q,0,R,high,k&15); town::mesh(q,1,R,high); }
        town::Cell r; Bytes w{'T','W','N','1'}; w.insert(w.end(),u.begin(),u.end()); town::read(w.data(),w.size(),r);
    }
    if (!failures) std::puts("towns: ok");
    return failures!=0;
}
