// Packs tiles of Overture Maps for the application without a network (docs/desktop.md): towns.py brings them, Towns.h says how they are kept.
//
//   g++ -std=c++20 -O3 -I../../examples towns.cpp -o towns
//   towns learn IN HABITS      where tiles start from, out of many: four times a byte for every bit of Model (whole towns, light blocks, whole grounds, shores)
//   towns pack IN HABITS OUT [check]
//     IN: records of u32 zoom + 256 when it is kept whole, x, y, bytes of the houses, bytes of the ways or of the ground, then these bytes, zipped or not
//     OUT: what relief.py joins: u32 zoom, x, y, size, a byte, the tile. Zoom 14 and 13 whole tiles, 11 shores, 10 blocks of light tiles
#include "planet/Tiles.h"
#include "Towns.h"
#include <cstdio>
#include <fstream>
#include <map>
#include <unordered_map>
#include <zlib.h>

using namespace genesis; using namespace genesis::towns; namespace td=genesis::town::detail;
namespace {

std::uint32_t curve(Point p) { std::uint32_t d=0, x=std::uint32_t(std::clamp(p.x+512,0,8191)), y=std::uint32_t(std::clamp(p.y+512,0,8191)); for (std::uint32_t s=4096;s;s/=2) { const std::uint32_t a=(x&s)>0, b=(y&s)>0; d+=s*s*((3*a)^b); if (!b) { if (a) { x=8191-x; y=8191-y; } std::swap(x,y); } } return d; }
/// In the order of the curve, what `at` names of every one.
template<class T,class F> void inOrder(std::vector<T>& all,const F& at) { std::vector<std::pair<std::uint32_t,std::uint32_t>> k; for (std::uint32_t i=0;i<all.size();++i) k.push_back({curve(at(all[i])),i}); std::sort(k.begin(),k.end()); std::vector<T> o; o.reserve(all.size()); for (const auto& [q,j]:k) o.push_back(std::move(all[j])); all=std::move(o); }
double off(Point p,Point a,Point b) { const double x=b.x-a.x, y=b.y-a.y, l=x*x+y*y, t=l>0 ? std::clamp(((p.x-a.x)*x+(p.y-a.y)*y)/l,0.,1.) : 0; return std::hypot(a.x+x*t-p.x,a.y+y*t-p.y); }
void thin(const Line& l,std::size_t a,std::size_t b,double most,std::vector<char>& keep) { double far=0; std::size_t at=a; for (auto i=a+1;i<b;++i) if (const double d=off(l[i],l[a],l[b%l.size()]);d>far) far=d, at=i; if (far>most) { keep[at]=1; thin(l,a,at,most,keep); thin(l,at,b,most,keep); } }
/// Points no nearer to the line than `most` steps of the map stay.
Line slim(Line l,double most,bool closed) {
    l.erase(std::unique(l.begin(),l.end()),l.end()); if (closed && l.size()>1 && l.front()==l.back()) l.pop_back(); if (l.size()<(closed ? 4u : 3u)) return l;
    std::vector<char> keep(l.size(),0); keep[0]=1; if (closed) { std::size_t f=0; double d=-1; for (std::size_t i=1;i<l.size();++i) if (const double q=std::hypot(l[i].x-l[0].x,l[i].y-l[0].y);q>d) d=q, f=i; keep[f]=1; thin(l,0,f,most,keep); thin(l,f,l.size(),most,keep); } else { keep.back()=1; thin(l,0,l.size()-1,most,keep); }
    Line o; for (std::size_t i=0;i<l.size();++i) if (keep[i]) o.push_back(l[i]); return o.size()<(closed ? 3u : 2u) ? l : o;
}
/// The scene counts 32768 steps to a tile, the map 4096.
std::vector<Line> lines(const td::Shape& s,double most,bool closed) { std::vector<Line> o; for (const auto& r:s.lines) { Line l; for (const auto& p:r) l.push_back({int(std::lround(p.x/8.)),int(std::lround(p.y/8.))}); if (most>0) l=slim(std::move(l),most,closed); if (l.size()>=(closed ? 3u : 1u)) o.push_back(std::move(l)); } return o; }
std::string_view text(const td::Value& v) { return v.kind==td::Value::Text ? v.text : std::string_view(); }
int color(std::string_view s) { town::Color c; if (!td::colorOf(s,c)) return 0; return ((c[0]/17)<<8|(c[1]/17)<<4|c[2]/17)+1; }

void houses(td::Span b,Tile& t) {
    static constexpr std::array<std::string_view,14> names{"id","height","num_floors","min_height","min_floor","class","subtype","roof_shape","roof_height","roof_color","facade_color","facade_material","is_underground","building_id"};
    static constexpr std::pair<std::string_view,int> roofs[]={{"flat",1},{"gabled",2},{"hipped",3},{"pyramidal",4},{"skillion",5},{"mansard",6},{"dome",7},{"onion",8},{"round",9},{"half_hipped",10},{"gambrel",11},{"saltbox",12}};
    static constexpr std::pair<std::string_view,int> stuffs[]={{"plaster",1},{"brick",2},{"concrete",3},{"glass",4},{"metal",5},{"stone",6},{"wood",7},{"cement_block",3},{"timber_framing",1},{"clay",2},{"marble",6},{"sandstone",6}};
    std::vector<std::string> ids, hosts; const auto take=[&](const auto& a,const td::Shape& s,bool part) {
        if (s.type!=3 || a[12].number!=0) return; Thing h; h.lines=lines(s,.75,true); if (h.lines.empty() || h.lines[0].size()<3) return;
        int x0=1<<20, x1=-x0, y0=x0, y1=-x0; for (const auto p:h.lines[0]) { x0=std::min(x0,p.x); x1=std::max(x1,p.x); y0=std::min(y0,p.y); y1=std::max(y1,p.y); }
        if (x0>-63 && y0>-63 && x1<4159 && y1<4159 && (x0+x1<0 || y0+y1<0 || x0+x1>=8192 || y0+y1>=8192)) return;      // it belongs to the next tile
        auto& w=h.says; auto use=td::useOf(text(a[5])); if (use==town::Unknown) use=td::useOf(text(a[6])); w[0]=use; const auto n=[&](int i,double k,double most) { return a[std::size_t(i)].kind==td::Value::Number ? int(std::lround(std::clamp(a[std::size_t(i)].number,0.,most)*k)) : 0; };
        w[1]=n(1,2,1000)*5; w[2]=n(2,1,200); w[3]=n(3,2,1000)*5; if (part && !w[3]) w[3]=n(4,3.1,200)*10; w[4]=td::pick(roofs,text(a[7]),0); w[5]=n(8,2,80)*5; w[6]=td::pick(stuffs,text(a[11]),0); w[7]=color(text(a[10])); w[8]=color(text(a[9]));
        if (part) { hosts.emplace_back(text(a[13])); t.parts.push_back(std::move(h)); } else { ids.emplace_back(text(a[0])); t.houses.push_back(std::move(h)); }
    };
    td::things(b,"building",names,[&](const auto& a,const td::Shape& s) { take(a,s,false); }); td::things(b,"building_part",names,[&](const auto& a,const td::Shape& s) { take(a,s,true); });
    std::vector<std::size_t> order(t.houses.size()); for (std::size_t i=0;i<order.size();++i) order[i]=i; inOrder(order,[&](auto a) { return t.houses[a].lines[0][0]; });
    std::unordered_map<std::string,int> at; std::vector<Thing> sorted; for (const auto i:order) { sorted.push_back(std::move(t.houses[i])); at[ids[i]]=int(sorted.size()); } t.houses=std::move(sorted);
    for (std::size_t i=0;i<hosts.size();++i) if (const auto q=at.find(hosts[i]);q!=at.end()) t.parts[i].host=q->second;
    std::stable_sort(t.parts.begin(),t.parts.end(),[](const Thing& a,const Thing& b) { return a.host<b.host; }); int was=0; for (auto& p:t.parts) { const int h=p.host; p.host-=was; was=h; }
}
void ways(td::Span b,Tile& t) {
    static constexpr std::array<std::string_view,7> names{"class","subtype","subclass","road_surface","road_flags","rail_flags","width_rules"};
    static constexpr std::pair<std::string_view,int> kinds[]={{"motorway",1},{"trunk",2},{"primary",3},{"secondary",4},{"tertiary",5},{"residential",6},{"unclassified",7},{"living_street",8},{"service",9},{"pedestrian",10},{"footway",11},{"cycleway",12},{"path",13},{"bridleway",13},{"steps",14},{"track",15}};
    td::things(b,"segment",names,[&](const auto& a,const td::Shape& s) {
        const auto name=text(a[0]), kind=text(a[1]), sub=text(a[2]), surface=text(a[3]); if (s.type!=2 || kind=="water" || name=="funicular" || name=="monorail") return;
        Thing w; w.kind=kind=="rail" ? name=="tram" ? 17 : 16 : td::pick(kinds,name,9); const auto has=[&](const char* q) { return surface.find(q)!=surface.npos; };
        w.says[0]=(name=="subway" || name=="light_rail" ? Metro : 0)|(sub=="siding" || sub=="yard" || sub=="spur" ? Siding : 0)|(sub=="link" || text(a[4]).find("is_link")!=std::string_view::npos ? Link : 0)|(sub=="crosswalk" ? Crossing : 0)|(sub=="sidewalk" ? Sidewalk : 0)|(has("gravel") || has("dirt") || has("unpaved") ? Earth : 0)|(has("paving_stones") ? Paved : 0);
        if (const auto r=text(a[6]), key=std::string_view("\"value\":"); r.find(key)!=r.npos) { const double v=std::atof(std::string(r.substr(r.find(key)+key.size(),12)).c_str()); if (v>.5 && v<60) w.says[1]=int(std::lround(v*2))*5; }
        for (const auto rules:{text(a[4]),text(a[5])}) for (std::size_t p=rules.find('{');p!=rules.npos;p=rules.find('{',p+1)) {
            const auto one=rules.substr(p,rules.find('}',p)-p); const auto is=[&](const char* q) { return one.find(q)!=one.npos; }; double from=0, to=1;
            if (const auto q=one.find("\"between\":[");q!=one.npos) { const std::string n(one.substr(q+11,60)); char* e=nullptr; from=std::strtod(n.c_str(),&e); if (*e==',') to=std::strtod(e+1,nullptr); }
            const int gone=is("is_abandoned") || is("is_under_construction") || is("is_indoor"), k=gone ? 1 : is("is_tunnel") ? 2 : is("is_bridge") ? 0 : -1; if (k>=0) w.parts.push_back({k,int(std::lround(std::clamp(from,0.,1.)*4096)),int(std::lround(std::clamp(to,0.,1.)*4096))});
        }
        w.lines=lines(s,w.parts.empty() ? 1. : 0.,false); std::erase_if(w.lines,[](const Line& l) { return l.size()<2; }); if (!w.lines.empty()) t.ways.push_back(std::move(w));
    });
    inOrder(t.ways,[](const Thing& a) { return a.lines[0][0]; });
}
void ground(td::Span g,bool shore,Tile& t) {
    static constexpr std::array<std::string_view,2> names{"class","subtype"};
    static constexpr std::pair<std::string_view,int> areas[]={{"park",1},{"grass",1},{"garden",1},{"village_green",1},{"recreation_ground",1},{"dog_park",1},{"flowerbed",1},{"golf_course",1},{"meadow",1},{"cemetery",1},{"grassland",1},{"orchard",1},{"traffic_island",1},{"wood",2},{"forest",2},{"scrub",2},{"shrubbery",2},{"pitch",3},{"track",4},{"playground",4},
        {"pedestrian",5},{"plaza",5},{"pier",5},{"platform",5},{"parking",6},{"garages",6},{"runway",6},{"taxiway",6},{"apron",6},{"railway",7},{"beach",8},{"sand",8},{"construction",9},{"brownfield",9},{"landfill",9}};
    Line points[3];
    for (const std::string_view layer:{"land_use","land","water","infrastructure"}) if (!shore || layer=="water") td::things(g,layer,names,[&](const auto& a,const td::Shape& s) {
        const auto name=text(a[0]), sub=text(a[1]);
        if (s.type==1) { const int k=name=="tree" ? 0 : name=="street_lamp" ? 1 : name=="traffic_signals" ? 2 : -1; if (k>=0 && !shore) for (const auto& l:lines(s,0,false)) for (const auto p:l) if (p.x>=0 && p.y>=0 && p.x<4096 && p.y<4096) points[k].push_back(p); return; }
        Thing w; if (s.type==2) { w.kind=name=="tree_row" ? TreeRow : name=="runway" ? Runway : name=="taxiway" ? Taxiway : 0; if (!w.kind || shore) return; w.lines=lines(s,1,false); std::erase_if(w.lines,[](const Line& l) { return l.size()<2; }); if (!w.lines.empty()) t.areas.push_back(std::move(w)); return; }
        if (layer=="water") {
            const bool flows=sub=="river" || sub=="canal" || name=="river" || name=="canal" || name=="dock"; if (shore && name!="ocean" && !(sub=="river" || sub=="canal" || sub=="water" || name=="lagoon" || name=="dock")) return; if (sub=="physical" && name!="ocean") return;
            w.kind=name=="ocean" ? int(Ocean) : name=="moat" ? int(Moat) : flows || shore ? int(Flowing) : 10; if (shore && w.kind==Moat) return;
        } else w.kind=td::pick(areas,name,0);
        if (!w.kind) return; w.lines=lines(s,1.,true); if (shore && w.kind!=Ocean) std::erase_if(w.lines,[](const Line& r) { double a=0; for (std::size_t i=0,j=r.size()-1;i<r.size();j=i++) a+=double(r[j].x)*r[i].y-double(r[i].x)*r[j].y; return std::fabs(a)<240; });      // a hectare: ponds do not count from up there
        if (!w.lines.empty()) t.areas.push_back(std::move(w));
    });
    for (int k=0;k<3;++k) if (!points[k].empty()) { inOrder(points[k],[](Point a) { return a; }); Thing w; w.kind=Trees+k; w.lines.push_back(std::move(points[k])); t.areas.push_back(std::move(w)); }
}

/// What is left of a tile that is not kept whole.
void lighten(Tile& t) {
    t.light=true; const auto size=[](const Line& r) { double a=0; for (std::size_t i=0,j=r.size()-1;i<r.size();j=i++) a+=double(r[j].x)*r[i].y-double(r[i].x)*r[j].y; return std::fabs(a)/2; };
    std::array<double,256> area{}; for (const auto& h:t.houses) { double x=0, y=0; const auto& r=h.lines[0]; for (const auto p:r) x+=p.x, y+=p.y; const auto k=std::size_t(std::clamp(int(y/double(r.size())),0,4095)/256*16+std::clamp(int(x/double(r.size())),0,4095)/256); ++t.many[k]; area[k]+=size(r); }
    for (std::size_t k=0;k<256;++k) if (t.many[k]) t.size[k]=std::clamp(int(std::lround(std::log2(std::max(area[k]/t.many[k],1.))*2)),0,40);
    t.houses.clear(); t.parts.clear();
    std::erase_if(t.ways,[](const Thing& w) { return (w.kind>8 && w.kind<16) || (w.says[0]&(Crossing|Sidewalk)) || std::any_of(w.parts.begin(),w.parts.end(),[&](const Part& p) { return p.kind==1 || (p.kind==2 && w.kind==16); }); });
    std::erase_if(t.areas,[&](const Thing& a) { return a.kind>=Trees || a.kind==Moat || a.kind==2 || size(a.lines[0])<(a.kind>=10 ? 1200 : 4000); });      // woods come from the satellite, planet/Cover.h
    for (auto* all:{&t.ways,&t.areas}) { const bool closed=all==&t.areas; const std::size_t least=closed ? 3 : 2;
        for (auto& w:*all) { std::erase_if(w.parts,[](const Part& p) { return p.from>0 || p.to<4096; }); if (!closed) w.says[1]=0; if (closed) std::erase_if(w.lines,[&](const Line& l) { return size(l)<1200; });
            for (auto& l:w.lines) { l=slim(std::move(l),closed ? 8 : 6,closed); for (auto& p:l) p={int(std::lround(p.x/4.)),int(std::lround(p.y/4.))}; l=slim(std::move(l),0,closed); } std::erase_if(w.lines,[&](const Line& l) { return l.size()<least; }); }
        std::erase_if(*all,[](const Thing& w) { return w.lines.empty(); }); }
}
std::vector<std::uint8_t> open(std::vector<std::uint8_t> z) {
    if (z.size()<20 || z[0]!=31 || z[1]!=139) return z; std::uint32_t n; std::memcpy(&n,&z[z.size()-4],4); std::vector<std::uint8_t> o(n+1); z_stream s{}; s.next_in=z.data(); s.avail_in=uInt(z.size()); s.next_out=o.data(); s.avail_out=uInt(o.size());
    if (inflateInit2(&s,47)!=Z_OK || inflate(&s,Z_FINISH)!=Z_STREAM_END) { std::fprintf(stderr,"a broken tile\n"); std::exit(3); } inflateEnd(&s); o.resize(s.total_out); return o;
}
/// each(kind of the habits, zoom, x, y, tile or block)
template<class F> void everything(const char* file,F&& each) {
    std::ifstream in(file,std::ios::binary); std::uint32_t h[5]; std::map<std::pair<int,int>,Block> blocks; if (!in) std::exit(2);
    while (in.read(reinterpret_cast<char*>(h),20)) {
        std::vector<std::uint8_t> a(h[3]), b(h[4]); in.read(reinterpret_cast<char*>(a.data()),h[3]); in.read(reinterpret_cast<char*>(b.data()),h[4]); a=open(std::move(a)); b=open(std::move(b)); const int z=h[0]&255, x=int(h[1]), y=int(h[2]); const bool whole=h[0]>255;
        Tile t; if (z==14) { houses(a,t); ways(b,t); } else ground(b,z==11,t); if (z!=11 && !whole) { lighten(t); if (!empty(t)) { const int s=z-10, w=1<<s; auto& q=blocks[{x>>s,y>>s}]; (z==14 ? q.towns : q.grounds)[std::size_t((y&(w-1))*w+(x&(w-1)))]=std::move(t); } continue; }
        if (!empty(t)) each(z==14 ? 0 : z==13 ? 2 : 3,z,x,y,t);
    }
    for (auto& [k,b]:blocks) each(1,10,k.first,k.second,b);
}

} // namespace

int main(int n,char** v) {
    const std::string_view what=n>3 ? v[1] : "";
    if (what=="learn") {
        std::vector<std::vector<std::array<double,2>>> seen(4,std::vector<std::array<double,2>>(kBits,{.4,.4})); everything(v[2],[&](int kind,int,int,int,auto& t) { Model m; Count c{seen[std::size_t(kind)],m}; walk(c,m,t); });
        std::ofstream out(v[3],std::ios::binary); for (const auto& k:seen) for (const auto& s:k) out.put(char(std::clamp(int(s[0]/(s[0]+s[1])*256),1,254))); return 0;
    }
    if (what!="pack" || n<5) return 2;
    std::ifstream f(v[3],std::ios::binary); const std::string had((std::istreambuf_iterator<char>(f)),{}); if (had.size()!=4*kBits) return 2; Model start[4]; for (std::size_t k=0;k<4;++k) start[k]=habits(reinterpret_cast<const std::uint8_t*>(had.data())+k*kBits,kBits);
    std::ofstream out(v[4],std::ios::binary); std::array<std::array<double,2>,4> sum{}; bool good=true;
    everything(v[2],[&](int kind,int z,int x,int y,auto& t) {
        const auto o=write(t,start[kind]); if (n>5) { if constexpr (std::is_same_v<std::decay_t<decltype(t)>,Block>) good&=block(o.data(),o.size(),start[kind])==t; else good&=read(o.data(),o.size(),start[kind])==t; }
        const std::uint32_t head[4]={std::uint32_t(z),std::uint32_t(x),std::uint32_t(y),std::uint32_t(o.size())}; out.write(reinterpret_cast<const char*>(head),16); out.put(0); out.write(reinterpret_cast<const char*>(o.data()),std::streamsize(o.size())); ++sum[std::size_t(kind)][0]; sum[std::size_t(kind)][1]+=double(o.size());
    });
    for (std::size_t k=0;k<4;++k) std::printf("%s %.0f in %.0f bytes%s",std::array{"towns","blocks","grounds","shores"}[k],sum[k][0],sum[k][1],k<3 ? ", " : "\n"); if (!good) std::fprintf(stderr,"does not come back\n"); return good && out.good() ? 0 : 1;
}
