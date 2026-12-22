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
    std::size_t last=1u<<30;
    for (int detail=0;detail<3;++detail) {
        const auto m=town::mesh(c,detail,R,high); check(m.points.size()<=last,"farther is lighter",double(m.points.size())); last=m.points.size();
        for (const auto i:m.index) if (i>=m.points.size()) { check(false,"index of the houses",double(i)); break; }
        double top=0; const Vec mid{m.centre[0],m.centre[1],m.centre[2]}; for (const auto& p:m.points) top=std::max(top,std::sqrt(planet::dot(mid+Vec{p.at[0],p.at[1],p.at[2]},mid+Vec{p.at[0],p.at[1],p.at[2]}))-R-40);
        if (detail<2) check(top>18 && top<32,"the tallest roof",top);
        const auto o=town::parcel(c,m,detail); town::Parcel head; std::memcpy(&head,o.data(),sizeof head); check(o.size()==sizeof head+m.points.size()*sizeof(town::Vertex)+m.index.size()*4 && head.x==X && head.y==Y,"parcel of the houses",double(o.size()));
    }
    // Rails lie on the ground, pieces of one line meet, and the parcel gives them back bit for bit.
    const auto lines=town::tracks(c,R,high); check(lines.size()==3,"lines of rails",double(lines.size()));
    for (const auto& l:lines) for (const auto& p:l.line) { const double h=std::sqrt(planet::dot(p,p))-R-ground(planet::normalize(p)); if (h<.1 || h>12) { check(false,"a rail over the ground",h); break; } }
    int met=0; for (const auto& p:lines) for (const auto& q:lines) if (&p!=&q) for (const auto& u:{p.line.front(),p.line.back()}) for (const auto& v:{q.line.front(),q.line.back()}) { const Vec d=planet::normalize(u)-planet::normalize(v); met+=std::sqrt(planet::dot(d,d))*R<.2; } check(met==4,"ends of the pieces meet",met);
    const auto s=town::streets(c,R,high); town::Parcel head; std::memcpy(&head,s.data(),sizeof head);
    const auto* tail=s.data()+sizeof head+head.points*sizeof(town::FlatVertex)+head.index*4+head.lights*sizeof(town::LightVertex);
    const auto back=town::railLines(tail,head.rails); bool same=back.size()==lines.size(); for (std::size_t i=0;same && i<back.size();++i) same=back[i].line.size()==lines[i].line.size() && !std::memcmp(back[i].line.data(),lines[i].line.data(),back[i].line.size()*sizeof(Vec)); check(same,"rails through the parcel",double(back.size()));
    check(head.trees==1 && s.size()==std::size_t(tail-s.data())+head.rails+sizeof(Vec)+std::size_t(head.mask)*head.mask/8,"parcel of the streets",double(s.size()));
    const town::Mask mask(X,Y,14,int(head.mask),tail+head.rails+sizeof(Vec)); check(mask.taken(c.direction(8400,8200)) && mask.taken(c.direction(4000,12000)) && !mask.taken(c.direction(4800,4800)),"where nothing may grow",0);

    // Broken bytes: cut short and spoiled, the reader stays inside them.
    std::uint32_t seed=7; for (int k=0;k<4000;++k) {
        Bytes u=k%3==0 ? b : k%3==1 ? t : g; seed=seed*1664525u+1013904223u; if (k&1) u.resize(seed%u.size()); else for (int i=0;i<4;++i) { seed=seed*1664525u+1013904223u; u[(seed>>8)%u.size()]=std::uint8_t(seed>>24); }
        town::Cell q; town::readTiles(X,Y,k%3==0 ? u : b,k%3==1 ? u : t,k%3==2 ? u : g,q); if (k<200) { town::finish(q); town::streets(q,R,high); town::mesh(q,0,R,high); }
        town::Cell r; Bytes w{'T','W','N','1'}; w.insert(w.end(),u.begin(),u.end()); town::read(w.data(),w.size(),r);
    }
    if (!failures) std::puts("towns: ok");
    return failures!=0;
}
