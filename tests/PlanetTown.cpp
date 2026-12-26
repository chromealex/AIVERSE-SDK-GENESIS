// Towns of the Earth (examples/planet/Town.h, Tiles.h): a small tile of the public map becomes houses, streets and rails that
// stand where the map has them, and broken bytes never do more than leave them out.
#include "../examples/planet/Tiles.h"
#include "../examples/planet/Drivers.h"
#include "../examples/planet/Graded.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <string_view>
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
    for (int k=0;k<30;++k) { town::House_ h; const int x=1000+k*1000; h.rings={{{x,10800},{x+220,10800},{x+220,11000},{x,11000}}}; c.houses.push_back(h); }       // a row of small ones: without them the street would be a road in open country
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
            check(o.size()==sizeof head+m.points.size()*sizeof(town::Vertex)+m.index.size()*4+m.stands.size()*sizeof(town::Stand)+m.lanes.size()*sizeof(town::Lane)+head.tracks && head.x==X*z+std::uint32_t(detail ? 0 : sub&3) && head.y==Y*z+std::uint32_t(detail ? 0 : sub>>2),"parcel of the houses",double(o.size()));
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
    const auto lines=town::tracks(c,R,high); check(lines.size()==5,"lines of rails, two of them climb to the bridge",double(lines.size()));
    for (const auto& l:lines) for (const auto& p:l.line) { const double h=std::sqrt(planet::dot(p,p))-R-ground(planet::normalize(p)); if (h<.1 || h>12) { check(false,"a rail over the ground",h); break; } }
    int met=0; for (const auto& p:lines) for (const auto& q:lines) if (&p!=&q) for (const auto& u:{p.line.front(),p.line.back()}) for (const auto& v:{q.line.front(),q.line.back()}) { const Vec d=planet::normalize(u)-planet::normalize(v); met+=std::sqrt(planet::dot(d,d))*R<.2; } check(met==8,"ends of the pieces meet",met);
    const auto s=town::streets(c,R,high); town::Parcel head; std::memcpy(&head,s.data(),sizeof head);
    const auto* tail=s.data()+sizeof head+head.points*sizeof(town::FlatVertex)+head.index*4+head.lights*sizeof(town::LightVertex);
    const auto back=town::railLines(tail,head.rails); bool same=back.size()==lines.size(); for (std::size_t i=0;same && i<back.size();++i) same=back[i].line.size()==lines[i].line.size() && !std::memcmp(back[i].line.data(),lines[i].line.data(),back[i].line.size()*sizeof(Vec)); check(same,"rails through the parcel",double(back.size()));
    check(head.trees==c.wood.size() && head.trees>=1 && s.size()==std::size_t(tail-s.data())+head.rails+head.trees*sizeof(town::Tree)+town::Mask::bytes(int(head.mask)),"parcel of the streets",double(s.size()));
    {   // The map calls it land, the heights put it under water: no tree stands there, and all stand where the water is far below.
        const auto count=[&](double level) { const auto o=town::streets(c,R,high,[=](Vec) { return level; }); town::Parcel p; std::memcpy(&p,o.data(),sizeof p); return p.trees; };
        check(count(45)==0,"trees below the level of the water",count(45)); check(count(30)==head.trees && count(-1e300)==head.trees,"trees on dry land stay",count(30));
    }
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
    {   // Giza: the map has the pyramids and the Sphinx as houses. They go, Stoneworks.h builds them; the village before the paws and the streets stay.
        const auto giza=std::ranges::find_if(town::kPlaces,[](const town::Place& p) { return std::string_view(p.name)=="giza"; }); check(giza!=std::end(town::kPlaces),"Giza among the places",0);
        const double n=16384, fx=(giza->lon+180)/360*n, fy=(.5-std::asinh(std::tan(giza->lat*planet::kPi/180))/(2*planet::kPi))*n; town::Cell q; q.z=14; q.x=std::uint32_t(fx); q.y=std::uint32_t(fy); q.place(); town::Dresser d(q,*giza);
        for (const auto& [e,m]:{std::pair{0.,0.},std::pair{328.,344.},{-260.,-390.},{728.,-90.},{1000.,-90.},{700.,-500.}}) { town::House_ h; h.rings={d.ring({{e-20,m-20},{e+20,m-20},{e+20,m+20},{e-20,m+20}})}; town::detail::measure(h,q.metres/town::kUnit); q.houses.push_back(h); }
        d.way({{-900,100},{1100,100}},town::Residential,7); const auto ways=q.roads.size(); town::detail::clearPlaces(q); check(q.houses.size()==2,"houses of the map on the plateau",double(q.houses.size())); check(q.roads.size()==ways,"streets at Giza",double(q.roads.size()));
    }
    {   // The Great Wall: its towers and the way along its top are Stoneworks.h's, a road through it stays whole, a house down the slope stays.
        namespace st=planet::stones; const auto& a=st::kAreas[2]; int k=0; while (st::chain(k).area!=2 || st::chain(k).count<60) ++k; const auto chain=st::chain(k); const auto s=st::stand(chain,30); const Vec m=st::over(a,s.x,s.y);
        const double n=16384; town::Cell q; q.z=14; q.x=std::uint32_t((planet::longitude(m)+180)/360*n); q.y=std::uint32_t((.5-std::asinh(std::tan(planet::latitude(m)*planet::kPi/180))/(2*planet::kPi))*n); q.place();
        const auto at=[&](double x, double y) { const Vec v=st::over(a,x,y); return town::Point{std::int32_t(std::lround(((planet::longitude(v)+180)/360*n-q.x)*town::kUnit)),std::int32_t(std::lround(((.5-std::asinh(std::tan(planet::latitude(v)*planet::kPi/180))/(2*planet::kPi))*n-q.y)*town::kUnit))}; };
        const auto off=[&](double t, double o) { const auto w=st::stand(chain,t); return at(w.x-w.ay*o,w.y+w.ax*o); };
        for (const double o:{0.,6.,45.}) { town::House_ h; const auto w=st::stand(chain,30); const double x=w.x-w.ay*o, y=w.y+w.ax*o; h.rings={{at(x-3,y-3),at(x+3,y-3),at(x+3,y+3),at(x-3,y+3)}}; town::detail::measure(h,q.metres/town::kUnit); q.houses.push_back(h); }
        town::Road along; along.way=town::Residential; for (double t=20;t<=40;t+=1) along.line.push_back(off(t,1)); town::Road through=along; through.line={off(30,-60),off(30,0),off(30,60)}; town::Road leaves=along; leaves.line={off(10,60),off(12,30)}; for (double t=13;t<=30;++t) leaves.line.push_back(off(t,0)); leaves.line.push_back(off(31,40)); q.roads={along,through,leaves};
        town::detail::clearWall(q); check(q.houses.size()==1,"houses of the map in the wall",double(q.houses.size())); check(q.roads.size()==3 && q.roads[0].line.size()==3,"ways at the wall",double(q.roads.size()));
        double close=1e9; const st::WallMap map(2); for (const auto& w:q.roads) for (const auto& p:w.line) { double x, y; st::flat(a,q.direction(p.x,p.y),x,y); close=std::min(close,map.at(x,y).away); } check(close<4,"a way ends at the wall",close);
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

    {   // A bridge over a street: the street under it stays free, the road climbs to it on the plain pieces before it, nothing steps, a fork has no hole.
        town::Cell q; q.z=14; q.x=X; q.y=Y; q.place(); const double u=q.metres/town::kUnit; const auto at=[&](double e, double m) { return town::Point{std::int32_t(12000+e/u),std::int32_t(12000+m/u)}; };
        const auto way=[&](town::Way w, float wide, bool bridge, town::Ring l) { town::Road r; r.way=w; r.wide=wide; r.bridge=bridge; r.line=std::move(l); q.roads.push_back(r); };
        way(town::Primary,12,false,{at(-400,0),at(-15,0)}); way(town::Primary,12,true,{at(-15,0),at(15,0)}); way(town::Primary,12,false,{at(15,0),at(60,0)}); way(town::Primary,12,false,{at(60,0),at(400,0)}); way(town::Primary,8,false,{at(60,0),at(300,90)}); way(town::Secondary,10,false,{at(0,-300),at(0,300)});
        town::finish(q); const town::Decks decks(q,[](double, double) { return 0.; }); double top=0, steep=0, step=0, thin=1e9; std::map<std::pair<int,int>,std::vector<double>> ends; int ramps=0;
        for (const auto& d:decks.all()) { const auto& r=q.roads[std::size_t(d.road)]; ramps+=r.ramp; for (std::size_t i=0;i<d.top.size();++i) { if (std::hypot(r.line[i].x-12000,r.line[i].y-12000)*u<3) top=std::max(top,d.top[i]); if (i) steep=std::max(steep,std::fabs(d.top[i]-d.top[i-1])/std::max(d.s[i]-d.s[i-1],.5)); thin=std::min(thin,d.edge[i][0].off+d.edge[i][1].off); }
            for (const std::size_t i:{std::size_t(0),d.top.size()-1}) ends[{r.line[i].x,r.line[i].y}].push_back(d.top[i]); }
        for (const auto& [k,v]:ends) step=std::max(step,*std::max_element(v.begin(),v.end())-*std::min_element(v.begin(),v.end()));
        check(top>5 && top<9,"height of a bridge over a street",top); check(ramps>=2,"roads that climb to a bridge",ramps); check(steep<.12,"how steep a road climbs to a bridge",steep); check(step<.05,"a step between two decks",step); check(thin>-.01,"a deck turned inside out",thin);
        // A street right beside the wall of the ramp: whoever drives there gives way to the wall or does not drive, and the bridge itself stays open.
        { town::Cell e; e.z=14; e.x=X; e.y=Y; e.place(); std::swap(q.roads,e.roads); way(town::Primary,12,false,{at(-600,0),at(-15,0)}); way(town::Primary,12,true,{at(-15,0),at(15,0)}); way(town::Primary,12,false,{at(15,0),at(600,0)}); way(town::Secondary,10,false,{at(0,-300),at(0,300)}); way(town::Tertiary,9,false,{at(-600,10.5),at(-20,10.5)}); std::swap(q.roads,e.roads); town::finish(e);
            struct Wall { std::array<double,2> a, b; double low, top; }; std::vector<Wall> walls; const town::Decks level(e,[](double, double) { return 0.; }); level.fences([&](std::int32_t, std::array<double,2> a, std::array<double,2> b, double low, double, double t0, double t1) { walls.push_back({a,b,low,std::min(t0,t1)}); });
            double near=1e9; int over=0; for (const auto& n:e.lanes) { if (std::none_of(e.tracks.begin(),e.tracks.end(),[&](const auto& t) { return t.id==n.lane.id; })) continue; over+=n.road>=0; if (n.road>=0) continue; for (double s=0;s<=n.lane.run;s+=2) { const double x=n.at.x+n.dx*s/u, y=n.at.y+n.dy*s/u; for (const auto& w:walls) { if (w.low>1 || w.top<.3) continue; const double dx=w.b[0]-w.a[0], dy=w.b[1]-w.a[1], t=std::clamp(((x-w.a[0])*dx+(y-w.a[1])*dy)/std::max(dx*dx+dy*dy,1e-9),0.,1.); near=std::min(near,std::hypot(w.a[0]+dx*t-x,w.a[1]+dy*t-y)*u); } } }
            check(!walls.empty() && near>.85,"a lane keeps clear of the wall of a ramp",near); check(over>0,"lanes over the bridge",over); }
        // Two raised roads that part: each parapet knows how deep it lies in the other deck, so it can begin at the corner between them.
        town::Cell f; f.z=14; f.x=X; f.y=Y; f.place(); std::swap(q.roads,f.roads); way(town::Trunk,9,true,{at(-200,0),at(0,0)}); way(town::Trunk,9,true,{at(0,0),at(200,0)}); way(town::Trunk,8,true,{at(0,0),at(200,60)}); std::swap(q.roads,f.roads); town::finish(f); const town::Decks fork(f,[](double, double) { return 0.; });
        int crossing=0; for (const auto& d:fork.all()) for (const auto& e:d.edge) for (const auto& g:e) crossing+=g.inside!=(g.deep>=0); check(crossing==0,"depth of a parapet in another deck",crossing);
        // A piece of road without a length, as the map has them, at the foot of a bridge.
        { town::Cell e; e.z=14; e.x=X; e.y=Y; e.place(); std::swap(q.roads,e.roads); way(town::Footway,2,true,{at(-15,0),at(15,0)}); way(town::Steps,2,false,{at(15,0),at(15,0)}); way(town::Footway,2,false,{at(15,0),at(200,0)}); std::swap(q.roads,e.roads); town::finish(e); check(e.roads.size()>=3,"a road without a length",double(e.roads.size())); }
        const town::Mask m(q); const auto dir=[&](double e, double n) { const auto p=at(e,n); return q.direction(p.x,p.y); }; check(m.is(dir(0,0),town::Mask::Hard) && m.is(dir(0,100),town::Mask::Hard) && !m.is(dir(-200,60),town::Mask::Hard),"what is paved",0);
        { const town::Mask got(q.x,q.y,14,m.side(),m.bits().data()); int other=0; for (int k=0;k<60000;++k) { const Vec d=q.direction(town::chance(std::uint32_t(k*3))*town::kUnit,town::chance(std::uint32_t(k*3+1))*town::kUnit); for (const auto w:{town::Mask::Taken,town::Mask::Hard,town::Mask::Lawn}) other+=got.is(d,w)!=m.is(d,w); } check(!other && got.held()<town::Mask::bytes(m.side())/2,"the mask in squares",other); }
    }

    {   // The Golden Gate: roads of the map without a word of a bridge lie at its height over a deep bed, a path that passes below stays on the ground, cars drive there.
        town::Cell q; q.z=14; q.x=2617; q.y=6330; q.place(); const auto& b=town::kSpans[0]; const double n=16384, u=q.metres/town::kUnit, turn=b.bearing*planet::kPi/180, x0=((b.lon+180)/360*n-q.x)*town::kUnit, y0=((.5-std::asinh(std::tan(b.lat*planet::kPi/180))/(2*planet::kPi))*n-q.y)*town::kUnit;
        const auto at=[&](double s, double o) { return town::Point{std::int32_t(std::lround(x0+(s*std::sin(turn)+o*std::cos(turn))/u)),std::int32_t(std::lround(y0+(-s*std::cos(turn)+o*std::sin(turn))/u))}; };
        const auto way=[&](town::Way w, float wide, town::Ring l) { town::Road r; r.way=w; r.wide=wide; r.line=std::move(l); q.roads.push_back(r); };
        way(town::Motorway,15,{at(-300,5),at(500,4.4)}); way(town::Motorway,15,{at(500,-4.2),at(-300,-5)}); way(town::Cycleway,2,{at(-300,11.4),at(500,12.1)}); way(town::Service,4,{at(100,-200),at(100,200)});
        town::finish(q); const town::Decks decks(q,[](double, double) { return -90.; }); int known=0; double off=0, most=0;
        for (const auto& r:q.roads) if (r.known) { ++known; const auto* d=decks.of(std::int32_t(&r-q.roads.data())); if (!d) { off=1e9; continue; } for (std::size_t i=0;i<d->top.size();++i) { off=std::max(off,std::fabs(d->top[i]-town::detail::surveyed(q,r.line[i].x,r.line[i].y))); most=std::max(most,d->top[i]); } }
        check(known>=3,"roads on a known bridge",known); check(off<.05,"height of a known bridge",off); check(most>79 && most<80,"height in the middle of the Golden Gate",most);
        for (const auto& r:q.roads) if (r.way==town::Service) check(!r.known && !r.bridge,"a road below a known bridge",1);
        const auto flow=town::flows(q,planet::length(q.direction(0,0))*6371000,[](Vec) { return -90.; }); check(flow.size()>40,"lanes over the Golden Gate",double(flow.size())); check(q.tracks.size()>1,"tracks of cars over the Golden Gate",double(q.tracks.size()));
    }

    {   // A beach reaches the water, has no straight edge and no corner, and stays near its place.
        town::Cell q; q.z=14; q.x=X; q.y=Y; q.place(); const double u=q.metres/town::kUnit; const auto at=[&](double e, double m) { return town::Point{std::int32_t(12000+e/u),std::int32_t(12000+m/u)}; };
        town::Patch a; a.kind=town::Sand; a.rings={{at(0,0),at(300,0),at(300,60),at(0,60)}}; if (town::detail::area2(a.rings[0])<0) std::reverse(a.rings[0].begin(),a.rings[0].end()); q.sea={{at(-150,75),at(450,75),at(450,400),at(-150,400)}}; if (town::detail::area2(q.sea[0])<0) std::reverse(q.sea[0].begin(),q.sea[0].end());
        const town::Beaches b(q); const auto o=b.grown(a.rings,0,73); double low=-1e9, high=1e9, longest=0; check(o.size()==1,"rings of a beach",double(o.size())); if (!o.empty()) for (std::size_t i=0;i<o[0].size();++i) { const auto p=o[0][i], w=o[0][(i+1)%o[0].size()]; const double m=(p.y-12000)*u, e=(p.x-12000)*u; low=std::max(low,m); high=std::min(high,m); if (m<30) longest=std::max(longest,std::hypot(w.x-p.x,w.y-p.y)*u); (void)e; }
        check(low>76 && low<95,"the beach down in the water",low); check(high>-9 && high<4,"the upper edge of the beach",high); check(longest<9,"a straight edge of a beach",longest);
        town::Patch lawn; lawn.kind=town::Lawn; lawn.rings={{at(-140,-200),at(440,-200),at(440,-20),at(-140,-20)}}; if (town::detail::area2(lawn.rings[0])<0) std::reverse(lawn.rings[0].begin(),lawn.rings[0].end()); q.patches.push_back(lawn);
        town::finish(q); int wet=0, dry=0; for (const auto& t:q.wood) { const double e=(t.at.x-12000)*u, m=(t.at.y-12000)*u; const bool in=e>-140 && e<440 && m>85 && m<390; wet+=in; dry+=!in; } check(!wet && dry>20,"trees in the sea",wet);
        // A park whose outline runs out into the sea and over its own pond, and trees of the map drawn in the water.
        town::Cell e; e.z=14; e.x=X; e.y=Y; e.place(); const auto box=[&](double x0, double y0, double x1, double y1) { town::Ring r{at(x0,y0),at(x1,y0),at(x1,y1),at(x0,y1)}; if (town::detail::area2(r)<0) std::reverse(r.begin(),r.end()); return r; };
        town::Patch pond, park; pond.kind=town::Water; pond.rings={box(0,-80,60,-20)}; park.kind=town::Wood_; park.rings={box(-140,-200,440,200)}; e.patches={pond,park}; e.sea={box(-150,75,450,400)}; e.trees={at(100,150),at(30,-50),at(200,-100)};
        town::finish(e); wet=dry=0; for (const auto& t:e.wood) { const double x=(t.at.x-12000)*u, y=(t.at.y-12000)*u; const bool in=(x>-150 && x<450 && y>75) || (x>0 && x<60 && y>-80 && y<-20); wet+=in; dry+=!in; } check(!wet && dry>20,"trees of a park in its water",wet);
    }

    {   // Three streets cross two others; the traffic of three minutes: on the asphalt, never in one another, never in a parked car, without jumps, and it does not jam.
        const std::function<double(Vec)> flatland=[](Vec) { return 0.; }; town::Cell q; q.z=14; q.x=X; q.y=Y; q.place(); const double u=q.metres/town::kUnit; const auto at=[&](double e, double m) { return town::Point{std::int32_t(16384+e/u),std::int32_t(16384+m/u)}; };
        const auto street=[&](town::Way way, float wide, std::initializer_list<std::pair<int,int>> l) { town::Road r; r.way=way; r.wide=wide; for (const auto& [x,y]:l) r.line.push_back(at(x,y)); q.roads.push_back(r); };
        street(town::Primary,14,{{-500,0},{-120,0},{170,0},{500,0}}); street(town::Residential,9,{{-500,160},{-120,150},{170,140},{500,130}}); street(town::Secondary,11,{{-120,-500},{-120,-190},{-120,0},{-120,150},{-120,500}}); street(town::Residential,8,{{150,-500},{160,-190},{170,0},{170,140},{190,500}}); street(town::Residential,8,{{-500,-190},{-120,-190},{160,-190},{500,-190}});
        for (const int x:{-120,170}) { q.signals.push_back(at(x+9,9)); for (const int side:{-14,14}) { street(town::Footway,3,{{x+side,-12},{x+side,12}}); q.roads.back().crossing=true; street(town::Footway,3,{{x-12,side},{x+12,side}}); q.roads.back().crossing=true; } }
        town::finish(q); int zebras=0, stops=0; for (const auto& b:q.plan.bands) zebras+=b.what==town::Plan::Zebra, stops+=b.what==town::Plan::Stop; check(zebras==8,"zebras round two crossings",zebras); check(stops>=8,"lines to stop at",stops);
        std::vector<town::Mesh> m; m.reserve(16); for (int k=0;k<16;++k) m.push_back(town::mesh(q,0,R,flatland,k)); std::vector<town::Drivers::Part> parts; for (const auto& k:m) parts.push_back({&k,{k.centre[0],k.centre[1],k.centre[2]},&k.lanes,&k.tracks});
        struct Box { double x, y, ux, uy, l, w; }; const auto touch=[](const Box& a, const Box& b) { const double ex=b.x-a.x, ey=b.y-a.y, c1=std::fabs(a.ux*b.ux+a.uy*b.uy), n=std::fabs(a.ux*b.uy-a.uy*b.ux); return std::fabs(ex*a.ux+ey*a.uy)<a.l+b.l*c1+b.w*n && std::fabs(ey*a.ux-ex*a.uy)<a.w+b.l*n+b.w*c1 && std::fabs(ex*b.ux+ey*b.uy)<b.l+a.l*c1+a.w*n && std::fabs(ey*b.ux-ex*b.uy)<b.w+a.l*n+a.w*c1; };
        const Vec mid=q.direction(16384,16384), east=planet::normalize(planet::cross({0,1,0},mid)), south=planet::cross(east,mid); const auto box=[&](Vec p, Vec fore, double l, double w) { return Box{planet::dot(p,east),planet::dot(p,south),planet::dot(fore,east),planet::dot(fore,south),l*.5-.05,w*.5-.03}; };
        std::vector<Box> parked; for (const auto& s:q.cars) if (s.kind<town::Lamp) { const Vec p=q.direction(s.at.x,s.at.y)*R, n=q.direction(s.at.x+s.dx*100,s.at.y+s.dy*100)*R; parked.push_back(box(p,planet::normalize(n-p),town::kCars[s.kind][0],town::kCars[s.kind][1])); }
        for (std::size_t i=0;i<parked.size();++i) for (std::size_t j=i+1;j<parked.size();++j) if (touch(parked[i],parked[j])) { check(false,"parked cars in each other",parked[i].x); break; }
        town::Drivers cars; cars.roads(parts); check(cars.size()>12,"cars on the streets",double(cars.size())); std::unordered_map<std::uint32_t,Vec> was; int crash=0, parkedHit=0, jumps=0; double far=0; std::size_t seen=0;
        for (int t=0;t<360;++t) { cars.step(.5,mid*R); std::vector<Box> now; std::unordered_map<std::uint32_t,Vec> is; cars.each([&](const town::Drivers::Pose& p) { now.push_back(box(p.at,p.ahead,p.length,town::kCars[p.body][1])); is[p.name]=p.at; if (const auto k=was.find(p.name); k!=was.end()) { const double d=planet::length(p.at-k->second); far+=d; ++seen; jumps+=d>17; } }); was=std::move(is);
            for (std::size_t i=0;i<now.size();++i) { for (std::size_t j=i+1;j<now.size();++j) crash+=touch(now[i],now[j]); for (const auto& p:parked) parkedHit+=touch(now[i],p); } }
        check(crash==0,"cars drive through each other",crash); check(parkedHit==0,"cars drive through parked ones",parkedHit); check(jumps==0,"cars jump",jumps); check(seen>3000 && far/double(seen)*2>1.5,"the traffic flows, m/s",far/double(std::max<std::size_t>(seen,1))*2);
        // From high up the same streets flow as lamps by the clock: the lanes of the two main ones, end to end.
        const auto flow=town::flows(q,R,flatland); double length=0; for (const auto& p:flow) length+=p.length*.25; check(std::fabs(length/(1000*(town::share(q.roads[0],false).lanes+town::share(q.roads[2],false).lanes))-1)<.03,"lanes seen from afar",length);
        const auto o=town::streets(q,R,flatland); town::Parcel head; std::memcpy(&head,o.data(),sizeof head); check(head.kind==2 && head.lanes==flow.size() && o.size()==sizeof head+head.points*sizeof(town::FlatVertex)+head.index*4+head.lights*sizeof(town::LightVertex)+head.rails+head.trees*sizeof(town::Tree)+town::Mask::bytes(int(head.mask))+head.lanes*sizeof(town::Flow),"parcel of the streets",double(o.size()));
    }

    {   // A large bridge of the generator: its record is read, its piers stand where the map has them, never in a street; the plain piers go and the deck stays.
        town::Cell q; q.z=14; q.x=X; q.y=Y; q.place(); const double unit=q.metres/town::kUnit; const auto at=[&](double x, double y) { return town::Point{std::int32_t(std::lround(16384+x/unit)),std::int32_t(std::lround(16384+y/unit))}; };
        const auto road=[&](town::Way w, float wide, bool bridge, town::Ring l) { town::Road r; r.way=w; r.wide=wide; r.bridge=bridge; r.line=std::move(l); q.roads.push_back(std::move(r)); };
        road(town::Primary,14,false,{at(-600,0),at(-200,0)}); road(town::Primary,14,true,{at(-200,0),at(0,0),at(200,0)}); road(town::Primary,14,false,{at(200,0),at(600,0)}); road(town::Secondary,9,false,{at(-133,-300),at(-133,300)});
        town::Patch river; river.kind=town::Water; river.flows=true; river.rings={{at(-110,-900),at(110,-900),at(110,900),at(-110,900)}}; q.patches.push_back(river);
        Bytes rec; const auto num=[&](std::int64_t v, int n) { for (int i=0;i<n;++i) rec.push_back(std::uint8_t(std::uint64_t(v)>>8*i)); }; const Vec mid=q.direction(16384,16384);
        const auto record=[&](int scheme, int length, std::initializer_list<int> piers) { rec.clear(); num(std::llround(planet::longitude(mid)*1e7),4); num(std::llround(planet::latitude(mid)*1e7),4); num(16384,2); num(length*10,2); num(200,2); num(scheme,1); num(0,1); num(piers.size() ? 3 : 1,1); num(0,1); num(std::int64_t(piers.size()),1); for (const int a:piers) num(a*65535LL/100,2); return town::readGreat(rec); };
        check(record(town::Suspended,400,{20,80}).size()==1 && town::readGreat({rec.data(),rec.size()-1}).empty(),"a bridge cut short is read",double(rec.size()));
        int calls=0; std::vector<double> ends; double bed=0; town::greatWorks=[&](const town::Great& g, const std::vector<double>& e, double b, double, int) { ++calls; ends=e; bed=b; town::Bearers w; for (const double s:e) for (int k=0;k<3;++k) { w.index[2].push_back(std::uint32_t(w.points.size())); w.points.push_back({float(s),float(-1-k),float((k-1)*g.width*.5),1,0,0}); } return w; };
        const auto dip=[&](Vec v) { const double x=(planet::longitude(v)-planet::longitude(mid))*111195*std::cos(planet::latitude(mid)*planet::kPi/180); return std::fabs(x)<110 ? -4. : 0.; };
        q.greats=record(town::Suspended,400,{20,80}); town::Cell plain=q; plain.greats.clear(); town::Cell haunched=q; haunched.greats=record(town::Haunched,400,{});
        town::finish(q); town::finish(plain); town::finish(haunched); const auto a1=town::mesh(q,1,6371000,dip), b1=town::mesh(plain,1,6371000,dip); check(calls==1 && ends.size()==4 && std::fabs(ends[1]-80)<.1 && std::fabs(ends[2]-320)<.1,"pylons where the map has them",ends.size()>1 ? ends[1] : -1); check(bed>8 && bed<30,"from the road to the bed",bed);
        int steel=0; for (const auto& v:a1.points) steel+=v.deep==1 && v.form[2]==80 && v.tint[3]==40 && (v.normal[3]&15)==3; check(steel==12 && a1.points.size()<b1.points.size(),"the generator's parts instead of plain piers",steel);
        town::mesh(q,2,6371000,dip); check(calls==2,"a large bridge from afar",calls);
        const town::Banks banks(haunched); const auto w=town::detail::laid(haunched,banks); check(w.size()==1,"a large bridge over the river",double(w.size())); double least=1e9; if (w.size()==1) for (const double s:town::detail::footings(haunched,w[0],banks)) least=std::min(least,std::fabs(s+133)); check(least>6.8,"no pier in the street",least);
        // A long hanging bridge lets ships pass, on both sides of a border alike.
        town::greatWorks=nullptr; check(town::detail::laid(haunched,banks).empty(),"no generator, no large bridges",0); check(town::Great{0,0,0,1000,20,0,town::Suspended}.lift(0)>20 && town::Great{0,0,0,1000,20,0,town::Haunched}.lift(0)==0,"room for ships",town::Great{0,0,0,1000,20,0,town::Suspended}.lift(0));
    }

    // A road over humps: level lengthways and across, one height on both sides of a border of cells, the ground its own a little farther off.
    {
        struct Humps final : planet::Surface { double radius() const override { return R; } double sea() const override { return 0; } double height(Vec d, double) const override { return 20+4*std::sin(planet::longitude(d)*planet::kPi/180*R/9)+2*std::sin(planet::latitude(d)*planet::kPi/180*R/11); }
            void fill(const planet::Tile& t, int n, double* h, planet::Cover*) const override { for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) h[std::size_t((j+1)*(n+3)+i+1)]=height(planet::normalize(t.at(double(i)/n,double(j)/n)),1); } };
        planet::Graded g(std::make_unique<Humps>()); std::array<town::Cell,2> pair; for (int k=0;k<2;++k) { auto& q=pair[std::size_t(k)]; q.z=14; q.x=X+std::uint32_t(k); q.y=Y; q.place(); town::Road r; r.way=town::Secondary; r.wide=8; r.line={{0,16000},{32768,16000}}; q.roads.push_back(r); }
        const auto level=[](Vec, double& h) { h=20; return true; }; for (const auto& q:pair) g.lay(q,level); check(g.has(int(X),int(Y)) && !g.has(int(X)+2,int(Y)),"the roads of a cell are kept",0);
        const Humps bare; double rough=0, own=0, off=0, last=0, step=0; for (int k=0;k<4000;++k) { const auto& q=pair[std::size_t(k/2000)]; const double x=(k%2000)*16.384, unit=q.metres/town::kUnit; for (const double side:{-5.,0.,5.}) { const double h=g.height(q.direction(x,16000+side/unit),1); rough=std::max(rough,std::fabs(h-20)); if (side==0) { if (k) step=std::max(step,std::fabs(h-last)); last=h; } }
            const Vec far=q.direction(x,16000+120/unit); off=std::max(off,std::fabs(g.height(far,1)-bare.height(far,1))); own=std::max(own,std::fabs(bare.height(q.direction(x,16000),1)-20)); }
        check(own>3,"humps under the road",own); check(rough<.05,"a road is level over humps",rough); check(step<.02,"no step at a border of cells",step); check(off==0,"the ground keeps its shape far from the road",off);
        // A road along the shore: the bed beside it stays under the water, and what its bank covers is painted as stones and not as a bed seen through water.
        struct Coast final : planet::Surface { double line=0; double radius() const override { return R; } double sea() const override { return 0; } double height(Vec d, double) const override { return std::clamp((planet::latitude(d)-line)*111195*.3,-3.,9.); }
            void fill(const planet::Tile& t, int n, double* h, planet::Cover* c) const override { for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) { const auto k=std::size_t((j+1)*(n+3)+i+1); h[k]=height(planet::normalize(t.at(double(i)/n,double(j)/n)),1); if (c) c[k].color[1]=h[k]<=0 ? 200 : 50; } } };
        auto coast=std::make_unique<Coast>(); const Coast& bank=*coast; const auto& shore=pair[0]; const double metre=town::kUnit/shore.metres; coast->line=planet::latitude(shore.direction(16000,16000+20*metre)); planet::Graded c(std::move(coast)); c.lay(shore,[&](Vec v, double& h) { h=bank.height(v,1); return h>=0; }); const double high=c.height(shore.direction(12000,16000),1);
        double lifted=0, road=0; for (int k=0;k<200;++k) { const double x=6000+k*100; road=std::max(road,std::fabs(c.height(shore.direction(x,16000),1)-high)); for (double m=22;m<48;m+=2) lifted=std::max(lifted,c.height(shore.direction(x,16000+m*metre),1)); }
        check(road<.05,"a road along the shore is level",road); double wall=0; for (int k=0;k<200;++k) for (double m=0, last=high;m<48;++m) { const double h=c.height(shore.direction(6000+k*100,16000+m*metre),1); wall=std::max(wall,last-h); last=h; }
        check(high>4 && high<9,"a coast road lies as high as its shore",high); check(wall<1.2,"no wall under a coast road",wall); check(lifted<=0,"no bed is lifted out of the water beside a coast road",lifted);
        double a=0, e=0; planet::Tile t; t.level=17; const Vec mid=shore.direction(16000,16000+15*metre); t.face=planet::faceOf(mid,a,e); t.x=int((a+1)*.5*(1<<17)); t.y=int((e+1)*.5*(1<<17)); std::vector<double> h(67*67); std::vector<planet::Cover> cover(67*67); c.fill(t,64,h.data(),cover.data());
        int dry=0, wet=0; for (std::size_t k=0;k<h.size();++k) { dry+=h[k]>0 && cover[k].color[1]==200; wet+=h[k]<=0; } check(dry==0 && wet>0,"no ground above the water painted as a bed under it",dry);
        // A road at the foot of a cliff stays low: the sea beside it counts too, not only the cliff.
        const double line=planet::latitude(shore.direction(16000,16000+10*metre)); planet::Graded low(std::make_unique<Humps>()); low.lay(shore,[&](Vec v, double& h) { h=(planet::latitude(v)-line)*111195; if (h<0) return false; h*=1.2; return true; });
        const double foot=low.height(shore.direction(16000,16000),1); check(foot>8 && foot<20,"a road at the foot of a cliff",foot);
        // Water that is gone for most of the year is no pond: its bed lies dry, with no water in it. A lake that stays has no straight edge and no corner, and its halves meet where cells do.
        {   Layer wet; const auto lake=[](int x, int y, int r) { Line l; for (int i=0;i<10;++i) { const double w=i*.628318; l.push_back({x+int(std::lround(r*std::cos(w))),y+int(std::lround(r*std::sin(w)*.7))}); } return l; };
            wet.add(3,lake(1000,1000,200),{{"id","p"},{"class","lake"},{"subtype","lake"}},{{"is_intermittent",1},{"is_salt",1}}); wet.add(3,lake(2048,1500,300),{{"id","l"},{"class","lake"},{"subtype","lake"}},{{"is_intermittent",0}});
            wet.add(3,lake(500,400,200),{{"id","r"},{"class","reservoir"},{"subtype","reservoir"}}); const Bytes w=wet.tile("water"); town::Cell two[2];
            for (int k=0;k<2;++k) check(town::readTiles(X+k,Y,Bytes{},Bytes{},w,two[k]),"water is read",k);
            int pans=0, lakes=0, dug=0; for (const auto& p:two[0].patches) { pans+=p.look==town::kPan && p.kind==town::Waste; if (p.kind==town::Water) (p.rings[0].size()==10 ? dug : lakes)+=1; } check(pans==1 && lakes==1 && dug==1,"a dry lake, a lake and a reservoir",pans*100+lakes*10+dug); double last=1e30; for (const auto& p:two[0].patches) if (p.look>=town::kPan) { const double a=town::detail::area2(p.rings[0]); check(a<last && a>0,"the crust lies inside its rim",a); last=a; }
            std::vector<int> cut[2]; double longest=0, sharp=1; const double u=two[0].metres/town::kUnit;
            for (int k=0;k<2;++k) for (const auto& p:two[k].patches) if (p.kind==town::Water && p.rings[0].size()>10) { const auto& r=p.rings[0]; const int side=k ? 0 : town::kUnit; for (const auto& q:r) if (q.x==side) cut[k].push_back(q.y);
                const auto rim=[&](const town::Point& q) { return q.x==side || q.y==0 || q.y==town::kUnit; }; for (std::size_t i=0;i<r.size();++i) { const auto &a=r[i], &b=r[(i+1)%r.size()], &d=r[(i+2)%r.size()]; if (rim(a) || rim(b) || rim(d)) continue; const double x=b.x-a.x, y=b.y-a.y, v=d.x-b.x, z=d.y-b.y, m=std::hypot(x,y), n=std::hypot(v,z); longest=std::max(longest,m*u); if (m*u>.8 && n*u>.8) sharp=std::min(sharp,(x*v+y*z)/(m*n)); } }
            for (auto& c2:cut) std::sort(c2.begin(),c2.end()); check(cut[0].size()>=2 && cut[0]==cut[1],"the halves of a lake meet",double(cut[0].size())); check(longest<4,"a straight edge of a lake",longest); check(sharp>.3,"a corner of a lake",sharp);
            town::Cell e=two[0]; std::erase_if(e.patches,[](const auto& p) { return p.look<town::kPan; }); int crust=0, water=0; for (const auto& p:town::flat(e).points) crust+=p.kind==129, water+=p.kind>225; check(crust>50 && water==0,"a dry lake has a crust and no water",water+crust*.001); }
        // A salt pond has water of its own colour, the same in every cell, and a crust along its banks, none where the cell cuts it.
        { town::Cell e=pair[0]; e.houses.clear(); e.roads.clear(); e.patches.clear(); e.sea.clear(); town::Patch salt; salt.kind=town::Water; salt.look=town::kBrine; salt.paint=town::brineOf(77); salt.rings={{{0,8000},{16000,8000},{16000,20000},{0,20000}}}; e.patches={salt};
          const auto f=town::flat(e); int water=0, crust=0, cut=0, sea=0; const double far=30/(e.metres/town::kUnit); for (const auto& p:f.points) { water+=p.kind==241 && std::equal(p.color,p.color+3,salt.paint.begin()); crust+=p.kind==120; sea+=p.kind==236 || p.kind==255; cut+=p.kind==120 && p.x==0 && p.y*town::kUnit>8000+far && p.y*town::kUnit<20000-far; }
          check(water>3 && crust>20,"a salt pond with its crust",crust); check(cut==0 && sea==0,"no crust where a cell ends",cut+sea); }
        // A creek is as thick with silt as the sea at its mouth; a pond in a park is not.
        { town::Cell e=pair[0]; e.houses.clear(); e.roads.clear(); e.patches.clear(); e.sea.clear(); town::Patch creek, pond; creek.kind=pond.kind=town::Water; creek.flows=true; creek.rings={{{0,8000},{16000,8000},{16000,20000},{0,20000}}}; pond.rings={{{4000,24000},{4900,24000},{4900,24900},{4000,24900}}}; e.patches={creek,pond};
          const auto red=[&](bool mud, int kind) { e.waters(mud ? town::Cell::Tint{.108f,.107f,.072f} : town::Cell::kPond); int r=-1; for (const auto& p:town::flat(e).points) if (p.kind==kind) r=p.color[0]; return r; };
          check(red(0,255)==48 && red(1,255)==92,"a creek with silt",red(1,255)); check(red(1,236)==48,"a pond without it",red(1,236));
          e.patches[1].rings={{{4000,21000},{12000,21000},{12000,29000},{4000,29000}}}; check(red(1,236)==92,"a wide creek the map calls a pond",red(1,236)); e.patches[1].tidal=true; check(red(1,248)==92 && red(1,236)<0,"a lagoon has a mark of its own: by the sea the ground has it",red(1,248)); e.patches[1].tidal=false;
          e.water={town::Cell::kPond,town::Cell::Tint{.108f,.107f,.072f},town::Cell::kPond,town::Cell::Tint{.108f,.107f,.072f}}; int low=255, high=0; for (const auto& p:town::flat(e).points) if (p.kind==255) { low=std::min(low,int(p.color[0])); high=std::max(high,int(p.color[0])); }
          check(low==48 && high>70 && high<80,"water goes over from corner to corner",high); }
        // Open country: no pavements, two lanes, nobody parks; beside houses the street stays a street.
        town::Cell q=pair[0]; q.roads[0].wide=11; for (int k=0;k<12;++k) { town::House_ h; h.rings={{{1000+k*400,16300},{1200+k*400,16300},{1200+k*400,16500},{1000+k*400,16500}}}; q.houses.push_back(h); } town::country(q); check(q.roads.size()==2 && !q.roads[0].open && q.roads[1].open,"a road leaves the town",double(q.roads.size()));
        if (q.roads.size()==2) { check(town::detail::walks(q.roads[0]) && !town::detail::walks(q.roads[1]) && q.roads[1].through && q.roads[1].wide==7 && q.roads[0].wide==11,"a road in open country",q.roads[1].wide); const auto a=q.roads[0].line.back(), b=q.roads[1].line.front(); check(a.x==b.x && a.y==b.y,"its pieces meet",a.x-b.x); }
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
