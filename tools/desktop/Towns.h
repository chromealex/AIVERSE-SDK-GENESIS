#pragma once
// Tiles of the open map (Overture Maps, vector tiles of Mapbox) without what the scene does not read, coded by their likes (docs/desktop.md).
//
// The same walk() writes and reads: with a Writer it says what it is given, with a Reader it gives back what was said. A corner of a house is a right
// angle more often than not, so then only the length of the wall is kept; no corner moves by more than a step of the map, half a metre.
#include "Relief.h"
#include <cstdlib>
#include <cstring>
#include <string>
#include <string_view>

namespace genesis::towns {

using relief::Bit; using relief::Writer; using relief::Reader;
struct Point { int x=0, y=0; bool operator==(const Point&) const=default; };
using Line=std::vector<Point>;
struct Part { int kind=0, from=0, to=4096; bool operator==(const Part&) const=default; };                 // 0 bridge, 1 not there (abandoned, being built), 2 tunnel; shares of the line in 1/4096
struct Thing { int kind=0; std::array<int,9> says{}; std::vector<Part> parts; std::vector<Line> lines; int host=0; bool operator==(const Thing&) const=default; };      // host: of a part of a house, the number + 1 of its house after that of the part before
/// Houses: use, height (dm), floors, foot (dm), roof, height of the roof (dm), stuff, colour of the walls and of the roof (12 bits + 1).
/// Ways: marks, width (dm). Ground: nothing but the kind.
/// A light tile has its ways to four steps of the map, without the foot paths, the larger grounds as coarse, and in place of the houses how many stand in
/// every square of 16 x 16 and how large they are there (build() sets them up along the ways).
struct Tile { std::vector<Thing> houses, parts, ways, areas; bool light=false; std::array<int,256> many{}, size{}; bool operator==(const Tile&) const=default; };
enum Mark { Metro=1, Siding=2, Link=4, Crossing=8, Sidewalk=16, Earth=32, Paved=64 };
enum Ground { Flowing=20, Ocean=21, Moat=22, Trees=30, Lamps=31, Signals=32, TreeRow=33, Runway=34, Taxiway=35 };         // below 20 the Area of Town.h

struct Out { Writer& w; static constexpr bool reads=false; int bit(Bit& b,int v) { w.bit(b,v); return v; } unsigned plain(unsigned v,int n) { w.plain(v,n); return v; } };
struct In { Reader& r; static constexpr bool reads=true; int bit(Bit& b,int) { return r.bit(b); } unsigned plain(unsigned,int n) { return r.plain(n); } };

/// A number: how many digits it has goes by its likes, and the first digit after the leading one; the rest is plain.
struct Number { std::array<Bit,32> size; std::array<Bit,32> next; std::array<Bit,2> less; };
template<class C> int number(C& c,Number& m,int v) {          // 0 and more
    unsigned u=C::reads ? 1u : unsigned(v)+1; int n=0; while (u>>(n+1)) ++n; int k=1; for (int i=4;i>=0;--i) k=k<<1|c.bit(m.size[std::size_t(i==4 ? 0 : std::min(k,31))],n>>i&1); n=k&31;
    if (n==0) return 0; unsigned o=1; o=o<<1|unsigned(c.bit(m.next[std::size_t(n)],int(u>>(n-1)&1))); if (n>1) o=o<<(n-1)|c.plain(u&((1u<<(n-1))-1),n-1); return int(o-1);
}
template<class C> int whole(C& c,Number& m,int v,int side=0) { int a=number(c,m,std::abs(v)); if (a && c.bit(m.less[std::size_t(side)],v<0)) a=-a; return a; }

struct Model {
    std::array<Number,8> count; std::array<std::array<Number,4>,9> says; std::array<std::array<Bit,4>,9> same; Number kind[4], parts, share, host; std::array<Bit,6> right; std::array<Bit,6> left;
    std::array<Number,4> wall, first; std::array<Number,16> x, y; std::array<Number,4> lines; std::array<Bit,8> last; std::array<Bit,4> along, met; Number back, street, many[8], size[4]; std::array<Bit,8> there;
};
/// What lies behind: the walls the last houses began with, for a street stands in line, and where the last ways went through.
struct Trail { Point wall[2]; std::vector<Point> met; int row=0, joined=0; };

inline Point corner(Point a,Point b,int length) { const double x=b.x-a.x, y=b.y-a.y, l=std::hypot(x,y); return l>0 ? Point{b.x+int(std::lround(-y/l*length)),b.y+int(std::lround(x/l*length))} : b; }
inline Point ahead(Point a,Point way,int length) { const double l=std::hypot(way.x,way.y); return l>0 ? Point{a.x+int(std::lround(way.x/l*length)),a.y+int(std::lround(way.y/l*length))} : a; }
inline int along(Point a,Point b,Point way) { const double l=std::hypot(way.x,way.y); return l>0 ? int(std::lround(((b.x-a.x)*double(way.x)+(b.y-a.y)*double(way.y))/l)) : 0; }
inline bool near(Point a,Point b) { return std::abs(a.x-b.x)<=1 && std::abs(a.y-b.y)<=1; }
/// The corner that closes a house of right angles: on the wall that goes on from b, straight across from the first corner.
inline Point closing(Point a,Point b,Point first) { const double x=-(b.y-a.y), y=b.x-a.x, l=x*x+y*y; if (l<=0) return b; const double t=((first.x-b.x)*x+(first.y-b.y)*y)/l; return {b.x+int(std::lround(x*t)),b.y+int(std::lround(y*t))}; }

template<class C> void ring(C& c,Model& m,Line& r,Point& at,int sort,Trail& t) {      // sort: 0 house, 1 area, 2 way, 3 points
    const bool house=sort==0; const int least=sort==3 ? 1 : sort==2 ? 2 : 3; const int n=number(c,m.count[std::size_t(sort)],int(r.size())-least)+least; r.resize(std::size_t(n));
    const auto free=[&](Point from,Point to,int s) { const int x=whole(c,m.x[std::size_t(s)],to.x-from.x), y=whole(c,m.y[std::size_t(s+(std::abs(x)>24 ? 8 : 0))],to.y-from.y); return Point{from.x+x,from.y+y}; };
    int row=0;            // 1, 2: the first wall runs as that of a house before
    if constexpr (!C::reads) if (house) for (int w=0;w<2 && !row;++w) { int best=2; std::size_t from=0; for (std::size_t i=0;i<r.size();++i) { const Point a=r[i], b=r[(i+1)%r.size()]; if (const int l=along(a,b,t.wall[w]);l>best && near(ahead(a,t.wall[w],l),b)) best=l, from=i; } if (best>2) { row=w+1; std::rotate(r.begin(),r.begin()+std::ptrdiff_t(from),r.end()); } }
    int back=0; if (sort==2) {
        if constexpr (!C::reads) for (std::size_t i=t.met.size(), k=1;i-->0 && k<512;++k) if (t.met[i]==r[0]) { back=int(k); break; }
        t.joined=c.bit(m.met[std::size_t(t.joined)],back>0); if (t.joined) { back=number(c,m.back,back-1)+1; if (std::size_t(back)<=t.met.size()) r[0]=t.met[t.met.size()-std::size_t(back)]; }
    }
    if (!back) r[0]=free(at,r[0],sort);
    at=r[0]; Point was[2]={r[0],r[0]}; int mode=1;
    if (house) { t.row=c.bit(m.along[std::size_t(t.row>0)],row>0); if (t.row) t.row=1+c.bit(m.along[2],row==2); }
    for (int i=1;i<n;++i) {
        auto& p=r[std::size_t(i)];
        if (house && i==1) {
            if (t.row) { const Point w=t.wall[t.row-1]; p=ahead(r[0],w,number(c,m.street,along(r[0],p,w))); if (t.row==2) std::swap(t.wall[0],t.wall[1]); } else { p=free(r[0],p,4); t.wall[1]=t.wall[0]; t.wall[0]={p.x-r[0].x,p.y-r[0].y}; }
            was[1]=p; continue;
        }
        if (house && i>1) {
            // `right`: a right angle, `last`: the one that closes the outline.
            if (i==n-1 && n>3) { const Point q=closing(was[0],was[1],r[0]); if (c.bit(m.last[std::size_t(n==4 ? 0 : 1+mode)],near(q,p))) { p=q; break; } }
            int length=0; if constexpr (!C::reads) { const double x=was[1].x-was[0].x, y=was[1].y-was[0].y, l=std::hypot(x,y); length=l>0 ? int(std::lround((-(p.x-was[1].x)*y+(p.y-was[1].y)*x)/l)) : 0; }
            mode=c.bit(m.right[std::size_t(i==2 ? 2 : 3+mode)],length!=0 && near(corner(was[0],was[1],length),p)); if (mode) { length=whole(c,m.wall[std::size_t(std::min(i-2,1))],length,i>2); p=corner(was[0],was[1],length); was[0]=was[1]; was[1]=p; continue; }
        }
        p=free(was[1],p,sort==3 ? 3 : 4+sort); was[0]=was[1]; was[1]=p;
    }
    if (sort==2) t.met.insert(t.met.end(),r.begin(),r.end());
}
template<class C> void things(C& c,Model& m,std::vector<Thing>& all,int sort,int hosts) {      // 0 houses, 1 their parts, 2 ways, 3 ground
    all.resize(std::size_t(number(c,m.count[std::size_t(4+sort)],int(all.size())))); Point at{2048,2048}; Trail trail; std::array<int,9> was{}; const int says=sort<2 ? 9 : sort==2 ? 2 : 0;
    for (auto& t:all) {
        if (sort>1) t.kind=number(c,m.kind[sort],t.kind); if (sort==1 && hosts) t.host=number(c,m.host,t.host);
        for (int i=0;i<says;++i) { const auto k=std::size_t(i); int& v=t.says[k]; const int by=sort==2 ? std::min(t.kind/6,3) : i ? std::min(t.says[0],3) : 0; if (c.bit(m.same[k][std::size_t(sort==2 ? 2 : sort)],v==was[k])) v=was[k]; else v=number(c,m.says[k][std::size_t(by)],v); was[k]=v; }
        if (sort==2) { t.parts.resize(std::size_t(number(c,m.parts,int(t.parts.size())))); for (auto& p:t.parts) { p.kind=int(c.plain(unsigned(p.kind),2)); p.from=number(c,m.share,p.from); p.to=4096-number(c,m.share,4096-p.to); } }
        const int how=sort<2 ? 0 : sort==2 ? 2 : t.kind>=TreeRow ? 2 : t.kind>=Trees ? 3 : 1; t.lines.resize(std::size_t(number(c,m.lines[std::size_t(how)],int(t.lines.size())-1))+1); for (auto& r:t.lines) ring(c,m,r,at,how,trail); at=t.lines[0][0];
    }
}
template<class C> void walk(C& c,Model& m,Tile& t) {
    t.light=c.plain(t.light,1); if (t.light) {
        for (int i=0;i<256;++i) { const auto k=std::size_t(i); const int a=i&15 ? t.many[k-1] : 0, b=i>15 ? t.many[k-16] : 0, s=a+b; t.many[k]=number(c,m.many[s<2 ? s : s<4 ? 2 : s<8 ? 3 : s<16 ? 4 : s<32 ? 5 : s<64 ? 6 : 7],t.many[k]); }
        int was=6; for (int i=0;i<256;++i) if (const auto k=std::size_t(i);t.many[k]) { t.size[k]=was+whole(c,m.size[t.many[k]>3],t.size[k]-was); was=t.size[k]; } else t.size[k]=0;
        things(c,m,t.ways,2,0); things(c,m,t.areas,3,0); return;
    }
    things(c,m,t.houses,0,0); things(c,m,t.parts,1,int(t.houses.size())); things(c,m,t.ways,2,0); things(c,m,t.areas,3,0); }

/// How often every bit was one in many tiles, a byte each: where a tile starts from. The file begins with it.
struct Count { std::vector<std::array<double,2>>& seen; const Model& m; static constexpr bool reads=false; int bit(Bit& b,int v) { ++seen[std::size_t(&b-reinterpret_cast<const Bit*>(&m))][std::size_t(v)]; return v; } unsigned plain(unsigned v,int) { return v; } };
constexpr std::size_t kBits=sizeof(Model)/sizeof(Bit);
inline Model habits(const std::uint8_t* p,std::size_t n) { Model m; if (n==kBits) for (std::size_t i=0;i<n;++i) { auto& b=reinterpret_cast<Bit*>(&m)[i]; b.a=b.b=std::uint16_t(p[i]<<8|128); } return m; }
/// `t` becomes what will be read.
inline std::vector<std::uint8_t> write(Tile& t,Model m) { Writer w; Out c{w}; walk(c,m,t); return w.end(); }
inline Tile read(const std::uint8_t* p,std::size_t n,Model m) { Reader r(p,n); In c{r}; Tile t; walk(c,m,t); return t; }
/// All light tiles of a square of zoom 10 lie together and know each other: 256 of zoom 14, 64 of zoom 13 with the ground.
struct Block { std::vector<Tile> towns=std::vector<Tile>(256), grounds=std::vector<Tile>(64); bool operator==(const Block&) const=default; };
inline bool empty(const Tile& t) { return t.houses.empty() && t.ways.empty() && t.areas.empty() && std::all_of(t.many.begin(),t.many.end(),[](int v) { return !v; }); }
template<class C> void walk(C& c,Model& m,Block& b) {
    for (auto* all:{&b.towns,&b.grounds}) { const int w=all==&b.towns ? 16 : 8; std::vector<int> is(all->size()); for (int i=0;i<w*w;++i) { const auto k=std::size_t(i); auto& t=(*all)[k]; is[k]=c.bit(m.there[std::size_t((w==8)*4+(i%w ? is[k-1] : 0)+(i>=w ? 2*is[k-std::size_t(w)] : 0))],!empty(t)); if (is[k]) walk(c,m,t); } }
}
inline std::vector<std::uint8_t> write(Block& b,Model m) { Writer w; Out c{w}; walk(c,m,b); return w.end(); }
inline Block block(const std::uint8_t* p,std::size_t n,Model m) { Reader r(p,n); In c{r}; Block b; walk(c,m,b); return b; }

// ---- the houses of a light tile -----------------------------------------------------------------------------------------------------------------------
/// As many as the map counts there and as large, along the ways: which stands where is not known any more.
inline void build(Tile& t,unsigned seed) {
    const auto roll=[&] { seed^=seed<<13; seed^=seed>>17; seed^=seed<<5; return float(seed&0xffffff)/float(0x1000000); };
    struct Wall { float x, y, u, v, l, wide; }; std::vector<std::vector<Wall>> near(256); struct Box { float x, y, r; }; std::vector<std::vector<Box>> full(4096);      // squares of 64 steps
    for (auto* all:{&t.ways,&t.areas}) for (auto& w:*all) for (auto& l:w.lines) for (auto& p:l) p={p.x*4,p.y*4};
    for (const auto& w:t.ways) if (w.kind<10) for (const auto& l:w.lines) for (std::size_t i=1;i<l.size();++i) {
        const float x=float(l[i-1].x), y=float(l[i-1].y), dx=float(l[i].x)-x, dy=float(l[i].y)-y, n=std::hypot(dx,dy); if (n<4) continue;
        for (float a=0;a<n;a+=128) { const float e=std::min(a+128,n), mx=x+dx*(a+e)/2/n, my=y+dy*(a+e)/2/n; if (mx>=0 && my>=0 && mx<4096 && my<4096) near[std::size_t(int(my)/256*16+int(mx)/256)].push_back({x+dx*a/n,y+dy*a/n,dx/n,dy/n,e-a,w.kind<4 ? 16.f : 9.f}); }
    }
    const auto clear=[&](float x,float y,float r) {
        for (int j=std::max(int(y)/64-1,0);j<=std::min(int(y)/64+1,63);++j) for (int i=std::max(int(x)/64-1,0);i<=std::min(int(x)/64+1,63);++i) for (const auto& b:full[std::size_t(j*64+i)]) if (std::hypot(b.x-x,b.y-y)<b.r+r) return false;
        for (int j=std::max(int(y)/256-1,0);j<=std::min(int(y)/256+1,15);++j) for (int i=std::max(int(x)/256-1,0);i<=std::min(int(x)/256+1,15);++i) for (const auto& w:near[std::size_t(j*16+i)]) { const float a=std::clamp((x-w.x)*w.u+(y-w.y)*w.v,0.f,w.l); if (std::hypot(w.x+w.u*a-x,w.y+w.v*a-y)<w.wide+r*.72f) return false; }
        return true;
    };
    for (int k=0;k<256;++k) {
        const auto& ways=near[std::size_t(k)]; float all=0; for (const auto& w:ways) all+=w.l; const float side=std::exp2(float(t.size[std::size_t(k)])*.5f*.5f);
        for (int n=0;n<t.many[std::size_t(k)];++n) for (int turn=0;turn<14;++turn) {
            const float s=side*(.75f+.5f*roll())*(turn>9 ? .8f : 1.f), a=s*(.95f+.4f*roll()), b=s*s/a; float x, y, u=1, v=0;
            if (all>0) {
                float at=roll()*all; const Wall* w=&ways[0]; for (const auto& q:ways) { w=&q; if (at<q.l) break; at-=q.l; } at=std::min(at,w->l); const float off=(w->wide+b*.5f+6+(turn>4 ? roll()*70 : roll()*5))*(roll()<.5f ? -1.f : 1.f); u=w->u; v=w->v; x=w->x+u*at-v*off; y=w->y+v*at+u*off;
            } else { x=float(k%16*256)+roll()*256; y=float(k/16*256)+roll()*256; const float q=float(k*37%90)*.01745f; u=std::cos(q); v=std::sin(q); }
            const float r=std::hypot(a,b)*.42f; if (x<2 || y<2 || x>4093 || y>4093 || (turn<13 && !clear(x,y,r))) continue;
            Thing h; Line o; for (const auto& [p,q]:std::array<std::array<float,2>,4>{{{-.5f,-.5f},{.5f,-.5f},{.5f,.5f},{-.5f,.5f}}}) o.push_back({int(std::lround(x+u*p*a-v*q*b)),int(std::lround(y+v*p*a+u*q*b))}); h.lines.push_back(std::move(o)); t.houses.push_back(std::move(h)); full[std::size_t(int(y)/64*64+int(x)/64)].push_back({x,y,r}); break;
        }
    }
    t.light=false;
}

// ---- back to the tile of the map, with the words Tiles.h and Shore.h look for ------------------------------------------------------------------------
class Tiled {
public:
    /// theme 0 houses, 1 ways, 2 ground
    static std::string make(const Tile& t,int theme) {
        std::string o; if (theme==0) { o+=houses(t.houses,"building",false); o+=houses(t.parts,"building_part",true); } else if (theme==1) o+=ways(t.ways);
        else for (const char* l:{"land_use","land","water","infrastructure"}) o+=ground(t.areas,l);
        return o;
    }
private:
    static void u(std::string& o,std::uint64_t v) { while (v>127) { o.push_back(char(v&127|128)); v>>=7; } o.push_back(char(v)); }
    static void field(std::string& o,int key,const std::string& b) { u(o,std::uint64_t(key)<<3|2); u(o,b.size()); o+=b; }
    struct Layer {
        std::string keys, values, all; std::vector<std::string> k, v;
        unsigned of(std::vector<std::string>& l,std::string& o,int key,const std::string& b) { for (std::size_t i=l.size();i-->0;) if (l[i]==b) return unsigned(i); l.push_back(b); field(o,key,b); return unsigned(l.size()-1); }
        void word(std::string& tags,const char* key,std::string_view text,bool once=false) { if (text.empty()) return; std::string b; field(b,1,std::string(text)); u(tags,of(k,keys,3,key)); if (once) { v.push_back({}); field(values,4,b); u(tags,v.size()-1); } else u(tags,of(v,values,4,b)); }
        void number(std::string& tags,const char* key,double x) { std::string b; const float f=float(x); b.push_back(char(2<<3|5)); b.append(reinterpret_cast<const char*>(&f),4); u(tags,of(k,keys,3,key)); u(tags,of(v,values,4,b)); }
        void add(const std::string& tags,int type,const std::vector<Line>& lines) {
            std::string g, f; Point at; const auto step=[&](Point p) { const auto z=[](int a) { return std::uint64_t(std::uint32_t(a<<1^a>>31)); }; u(g,z(p.x-at.x)); u(g,z(p.y-at.y)); at=p; };
            if (type==1) { std::size_t n=0; for (const auto& l:lines) n+=l.size(); u(g,n<<3|1); for (const auto& l:lines) for (const auto p:l) step(p); }
            else for (const auto& l:lines) { u(g,1<<3|1); step(l[0]); u(g,(l.size()-1)<<3|2); for (std::size_t i=1;i<l.size();++i) step(l[i]); if (type==3) u(g,1<<3|7); }
            if (!tags.empty()) field(f,2,tags); u(f,3<<3); u(f,std::uint64_t(type)); field(f,4,g); field(all,2,f);
        }
        std::string end(const char* name) const { if (all.empty()) return {}; std::string o; u(o,15<<3); u(o,2); field(o,1,name); o+=all+keys+values; u(o,5<<3); u(o,4096); std::string f; field(f,3,o); return f; }
    };
    static std::string color(int v) { char b[8]; std::snprintf(b,sizeof b,"#%x%x%x%x%x%x",v>>8&15,v>>8&15,v>>4&15,v>>4&15,v&15,v&15); return b; }
    static std::string houses(const std::vector<Thing>& all,const char* layer,bool part) {
        static constexpr const char *use[]={"","apartments","house","office","retail","industrial","church","school","shed","roof"}, *roof[]={"","flat","gabled","hipped","pyramidal","skillion","mansard","dome","onion","round","half_hipped","gambrel","saltbox"}, *stuff[]={"","plaster","brick","concrete","glass","metal","stone","wood"};
        Layer l; int n=0, host=0; for (const auto& h:all) {
            std::string t; const auto& s=h.says; ++n; if (!part) l.word(t,"id","h"+std::to_string(n),true); else if (host+=h.host; host) l.word(t,"building_id","h"+std::to_string(host));
            l.word(t,"class",use[std::min(s[0],9)]); if (s[1]) l.number(t,"height",s[1]*.1); if (s[2]) l.number(t,"num_floors",s[2]); if (s[3]) l.number(t,"min_height",s[3]*.1); l.word(t,"roof_shape",roof[std::min(s[4],12)]); if (s[5]) l.number(t,"roof_height",s[5]*.1);
            l.word(t,"facade_material",stuff[std::min(s[6],7)]); if (s[7]) l.word(t,"facade_color",color(s[7]-1)); if (s[8]) l.word(t,"roof_color",color(s[8]-1)); l.add(t,3,h.lines);
        }
        return l.end(layer);
    }
    static std::string ways(const std::vector<Thing>& all) {
        static constexpr const char* way[]={"","motorway","trunk","primary","secondary","tertiary","residential","unclassified","living_street","service","pedestrian","footway","cycleway","path","steps","track","standard_gauge","tram"};
        Layer l; for (const auto& w:all) {
            std::string t; const int k=std::clamp(w.kind,1,17), f=w.says[0]; l.word(t,"class",f&Metro ? "subway" : way[k]); l.word(t,"subtype",k>15 ? "rail" : "road"); l.word(t,"subclass",f&Siding ? "siding" : f&Link ? "link" : f&Crossing ? "crosswalk" : f&Sidewalk ? "sidewalk" : ""); l.word(t,"road_surface",f&Earth ? "gravel" : f&Paved ? "paving_stones" : "");
            std::string s; for (const auto& p:w.parts) { char b[120]; std::snprintf(b,sizeof b,"%s{\"between\":[%.4f,%.4f],\"values\":[\"%s\"]}",s.empty() ? "[" : ",",p.from/4096.,p.to/4096.,p.kind==0 ? "is_bridge" : p.kind==1 ? "is_abandoned" : "is_tunnel"); s+=b; } if (!s.empty()) l.word(t,"road_flags",s+"]");
            if (w.says[1]) { char b[40]; std::snprintf(b,sizeof b,"[{\"value\":%.1f}]",w.says[1]*.1); l.word(t,"width_rules",b); } l.add(t,2,w.lines);
        }
        return l.end("segment");
    }
    static std::string ground(const std::vector<Thing>& all,const char* layer) {
        static constexpr const char* area[]={"","park","wood","pitch","playground","plaza","parking","railway","sand","construction","lake"}; const std::string_view name=layer; Layer l;
        for (const auto& a:all) {
            const int k=a.kind; const char* where=k==10 || k>=20 && k<30 ? "water" : k>=30 && k!=TreeRow && k!=Trees ? "infrastructure" : k==2 || k==8 || k>=30 ? "land" : "land_use"; if (name!=where) continue; std::string t;
            if (k<11) { l.word(t,"class",area[std::max(k,0)]); if (k==10) l.word(t,"subtype","water"); } else if (k<30) { l.word(t,"class",k==Ocean ? "ocean" : k==Moat ? "moat" : "river"); l.word(t,"subtype",k==Ocean ? "ocean" : k==Moat ? "water" : "river"); }
            else l.word(t,"class",k==Trees ? "tree" : k==Lamps ? "street_lamp" : k==Signals ? "traffic_signals" : k==TreeRow ? "tree_row" : k==Runway ? "runway" : "taxiway");
            l.add(t,k<30 ? 3 : k<TreeRow ? 1 : 2,a.lines);
        }
        return l.end(layer);
    }
};

} // namespace genesis::towns
