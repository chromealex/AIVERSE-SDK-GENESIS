#pragma once
// Towns straight from the public tiles of Overture Maps (vector tiles of Mapbox, unzipped): any settlement of the Earth.
// Houses and streets of a tile of zoom 14 become the same town::Cell that the files of the site give; docs/cities.md.
#include "Town.h"
#include <unordered_set>
#include <cstdlib>
#include <span>
#include <string>
#include <string_view>

namespace genesis::town {
namespace detail {
using Span=std::span<const std::uint8_t>;
struct Field { std::uint32_t key=0, type=0; std::uint64_t number=0; Span bytes; };
/// Protocol buffers, one field after another; anything broken ends the message.
struct Fields {
    Bytes b; explicit Fields(Span s) : b{s.data(),s.data()+s.size()} {}
    bool next(Field& f) {
        if (b.bad || b.p>=b.end) return false;
        const auto k=b.u(); f.key=std::uint32_t(k>>3); f.type=std::uint32_t(k&7); f.number=0; f.bytes={};
        if (f.type==0) f.number=b.u();
        else if (f.type==2) { const auto n=b.count(); if (b.bad) return false; f.bytes={b.p,n}; b.p+=n; }
        else if (f.type==5 || f.type==1) { const int n=f.type==5 ? 4 : 8; if (b.end-b.p<n) return false; for (int i=0;i<n;++i) f.number|=std::uint64_t(b.p[i])<<(8*i); b.p+=n; }
        else return false;
        return !b.bad;
    }
};
struct Value { enum { None, Text, Number } kind=None; std::string_view text; double number=0; };
struct Shape { int type=0; std::vector<Ring> lines; };
inline std::string_view words(Span s) { return {reinterpret_cast<const char*>(s.data()),s.size()}; }

/// Calls each(attributes, shape) for every thing of one layer. attribute(i): the value of names[i].
template <std::size_t N, class F> void things(Span tile, std::string_view layer, const std::array<std::string_view,N>& names, F&& each) {
    Field f; Fields t(tile);
    while (t.next(f)) {
        if (f.key!=3 || f.type!=2) continue;
        std::vector<int> keys; std::vector<Value> values; std::vector<Span> all; int extent=4096; bool mine=false; Field g; Fields l(f.bytes);
        while (l.next(g)) {
            if (g.key==1) { mine=words(g.bytes)==layer; if (!mine) break; }
            else if (g.key==2) all.push_back(g.bytes);
            else if (g.key==3) { int k=-1; for (std::size_t i=0;i<N;++i) if (names[i]==words(g.bytes)) k=int(i); keys.push_back(k); }
            else if (g.key==4) { Value v; Field q; Fields u(g.bytes); while (u.next(q)) { v.kind=q.key==1 ? Value::Text : Value::Number;
                if (q.key==1) v.text=words(q.bytes); else if (q.key==2) { const auto n=std::uint32_t(q.number); float x; std::memcpy(&x,&n,4); v.number=x; } else if (q.key==3) std::memcpy(&v.number,&q.number,8);
                else if (q.key==6) v.number=double(std::int64_t(q.number>>1)^-std::int64_t(q.number&1)); else v.number=double(std::int64_t(q.number)); } values.push_back(v); }
            else if (g.key==5) extent=int(std::clamp<std::uint64_t>(g.number,256,65536));
        }
        if (!mine) continue;
        const double scale=double(kUnit)/extent;
        for (const auto& s:all) {
            std::array<Value,N> at{}; Shape shape; Span drawn; Field q; Fields u(s);
            while (u.next(q)) {
                if (q.key==3) shape.type=int(q.number);
                else if (q.key==4) drawn=q.bytes;
                else if (q.key==2) { Bytes b{q.bytes.data(),q.bytes.data()+q.bytes.size()}; while (b.p<b.end && !b.bad) { const auto k=b.u(), v=b.u(); if (k<keys.size() && v<values.size() && keys[k]>=0) at[std::size_t(keys[k])]=values[v]; } }
            }
            Bytes b{drawn.data(),drawn.data()+drawn.size()}; std::int64_t x=0, y=0;
            while (b.p<b.end && !b.bad) {
                const auto c=b.u(); if ((c&7)==7) continue;
                if ((c>>3)>std::uint64_t(b.end-b.p)) break;
                for (auto n=c>>3;n>0 && !b.bad;--n) { x=std::clamp<std::int64_t>(x+b.i(),-1<<20,1<<20); y=std::clamp<std::int64_t>(y+b.i(),-1<<20,1<<20); if ((c&7)==1) shape.lines.emplace_back(); if (shape.lines.empty()) break; shape.lines.back().push_back({std::int32_t(std::lround(double(x)*scale)),std::int32_t(std::lround(double(y)*scale))}); }
            }
            each(at,shape);
        }
    }
}
template <class T, std::size_t N> T pick(const std::pair<std::string_view,T> (&table)[N], std::string_view word, T other) { for (const auto& [w,v]:table) if (w==word) return v; return other; }
inline Use useOf(std::string_view w) {
    static constexpr std::pair<std::string_view,Use> all[]={{"residential",Flats},{"apartments",Flats},{"dormitory",Flats},{"terrace",Flats},{"semidetached_house",Flats},
        {"house",House},{"detached",House},{"bungalow",House},{"villa",House},{"cabin",House},{"farm",House},{"hut",House},{"static_caravan",House},{"houseboat",House},{"ger",House},
        {"commercial",Office},{"office",Office},{"civic",Office},{"government",Office},{"public",Office},{"hotel",Office},{"medical",Office},{"hospital",Office},{"library",Office},{"retail",Shop},{"supermarket",Shop},{"kiosk",Shop},
        {"industrial",Works},{"warehouse",Works},{"manufacture",Works},{"factory",Works},{"hangar",Works},{"storage_tank",Works},{"silo",Works},{"digester",Works},{"service",Works},{"transformer_tower",Works},
        {"religious",Temple},{"church",Temple},{"cathedral",Temple},{"chapel",Temple},{"mosque",Temple},{"temple",Temple},{"synagogue",Temple},{"monastery",Temple},{"shrine",Temple},{"presbytery",Temple},{"wayside_shrine",Temple},
        {"education",Hall},{"school",Hall},{"university",Hall},{"college",Hall},{"kindergarten",Hall},{"entertainment",Hall},{"stadium",Hall},{"sports_hall",Hall},{"sports_centre",Hall},{"grandstand",Hall},{"pavilion",Hall},{"museum",Hall},{"transportation",Hall},{"train_station",Hall},
        {"outbuilding",Shed},{"garage",Shed},{"garages",Shed},{"shed",Shed},{"carport",Shed},{"agricultural",Shed},{"barn",Shed},{"greenhouse",Shed},{"stable",Shed},{"sty",Shed},{"cowshed",Shed},{"boathouse",Shed},{"toilets",Shed},{"guardhouse",Shed},{"parking",Shed},{"roof",Canopy}};
    return pick(all,w,Unknown);
}
inline bool colorOf(std::string_view s, Color& c) {
    if (!s.empty() && s[0]=='#') s.remove_prefix(1);
    if (s.size()!=6) return false;
    std::uint32_t v=0; for (const char q:s) { const int d=q>='0' && q<='9' ? q-'0' : q>='a' && q<='f' ? q-'a'+10 : q>='A' && q<='F' ? q-'A'+10 : -1; if (d<0) return false; v=v<<4|std::uint32_t(d); }
    c={std::uint8_t(v>>16),std::uint8_t(v>>8),std::uint8_t(v)}; return true;
}
/// What is left of a ring inside the cell.
inline Ring clipped(Ring r) {
    for (int side=0;side<4;++side) {
        Ring o; const auto in=[&](Point p) { return side==0 ? p.x>=0 : side==1 ? p.x<=kUnit : side==2 ? p.y>=0 : p.y<=kUnit; };
        for (std::size_t i=0;i<r.size();++i) {
            const Point a=r[i], b=r[(i+1)%r.size()]; if (in(a)) o.push_back(a);
            if (in(a)!=in(b)) { const double e=side&1 ? kUnit : 0, t=side<2 ? (e-a.x)/double(b.x-a.x) : (e-a.y)/double(b.y-a.y); o.push_back(side<2 ? Point{std::int32_t(e),std::int32_t(std::lround(a.y+(b.y-a.y)*t))} : Point{std::int32_t(std::lround(a.x+(b.x-a.x)*t)),std::int32_t(e)}); }
        }
        r=std::move(o);
    }
    return r;
}
/// Pieces of a line inside the cell, which may be wider by `margin`.
inline std::vector<Ring> pieces(const Ring& l, std::int32_t margin) {
    std::vector<Ring> o; const double lo=-margin, hi=kUnit+margin; bool open=false;
    for (std::size_t i=1;i<l.size();++i) {
        const double x=l[i-1].x, y=l[i-1].y, dx=l[i].x-x, dy=l[i].y-y; double a=0, b=1; const double p[4]={-dx,dx,-dy,dy}, q[4]={x-lo,hi-x,y-lo,hi-y}; bool out=false;
        for (int k=0;k<4;++k) { if (p[k]==0) { out|=q[k]<0; continue; } const double t=q[k]/p[k]; if (p[k]<0) a=std::max(a,t); else b=std::min(b,t); }
        if (out || a>=b) { open=false; continue; }
        const auto at=[&](double t) { return Point{std::int32_t(std::lround(x+dx*t)),std::int32_t(std::lround(y+dy*t))}; };
        if (!open || a>0) o.push_back({at(a)});
        const Point e=at(b); if (!(e==o.back().back())) o.back().push_back(e);
        open=b>=1;
    }
    std::erase_if(o,[](const Ring& r) { return r.size()<2; }); return o;
}
}

/// Houses and streets of one tile of zoom 14, water, parks, trees and lamps out of the tile of zoom 13 it lies in. Any of them
/// may be empty: a tile without houses is not in the archive.
inline bool readTiles(std::uint32_t x, std::uint32_t y, std::span<const std::uint8_t> buildings, std::span<const std::uint8_t> transport, std::span<const std::uint8_t> ground, Cell& c) {
    using namespace detail;
    c=Cell{}; c.z=14; c.x=x; c.y=y; c.live=true; c.place();
    const auto text=[](const Value& v) { return v.kind==Value::Text ? v.text : std::string_view(); };
    static constexpr std::array<std::string_view,16> kHouse{"id","height","num_floors","min_height","min_floor","class","subtype","roof_shape","roof_height","roof_color","facade_color","facade_material","has_parts","is_underground","building_id","level"};
    struct Host { double area=0, parts=0; Use use=Unknown; }; std::unordered_map<std::string,Host> hosts;
    const auto areaOf=[](const Shape& s) { double a=0; for (const auto& r:s.lines) a+=area2(r); return std::fabs(a)*.5; };
    const Span b=buildings, t=transport;
    things(b,"building_part",kHouse,[&](const auto& a, const Shape& s) { if (s.type==3 && a[13].number==0) hosts[std::string(text(a[14]))].parts+=areaOf(s); });
    if (!hosts.empty()) things(b,"building",kHouse,[&](const auto& a, const Shape& s) { if (const auto i=hosts.find(std::string(text(a[0])));i!=hosts.end()) { i->second.area=areaOf(s); const auto u=useOf(text(a[5])); i->second.use=u!=Unknown ? u : useOf(text(a[6])); } });
    const auto take=[&](const auto& a, const Shape& s, bool part) {
        if (s.type!=3 || a[13].number!=0) return;
        const auto i=hosts.find(std::string(text(a[part ? 14 : 0]))); const bool split=i!=hosts.end() && i->second.parts>.6*i->second.area;
        if (part ? !split && a[1].kind==Value::None && a[2].kind==Value::None : split) return;
        House_ h; h.part=part; h.use=useOf(text(a[5])); if (h.use==Unknown) h.use=useOf(text(a[6])); if (part && h.use==Unknown && i!=hosts.end()) h.use=i->second.use;
        if (a[1].kind==Value::Number && a[1].number>0) h.measured=true, h.height=float(std::min(a[1].number,1000.));
        if (a[2].kind==Value::Number && a[2].number>0) h.counted=true, h.floors=int(std::min(a[2].number,200.));
        h.low=a[3].kind==Value::Number ? float(std::clamp(a[3].number,0.,1000.)) : part && a[4].kind==Value::Number ? float(std::clamp(a[4].number,0.,200.)*3.1) : 0.f;
        static constexpr std::pair<std::string_view,Roof> roofs[]={{"flat",FlatRoof},{"gabled",Gabled},{"hipped",Hipped},{"pyramidal",Pyramid},{"skillion",Lean},{"mansard",Mansard},{"dome",Dome},{"onion",Onion},{"round",Round},{"half_hipped",HalfHipped},{"gambrel",Gambrel},{"saltbox",Saltbox}};
        static constexpr std::pair<std::string_view,Stuff> stuffs[]={{"plaster",Plaster},{"brick",Brick},{"concrete",Concrete},{"glass",Glass},{"metal",Metal},{"stone",Stone},{"wood",Wood},{"cement_block",Concrete},{"timber_framing",Plaster},{"clay",Brick},{"marble",Stone},{"sandstone",Stone}};
        h.roof=pick(roofs,text(a[7]),AnyRoof); h.stuff=pick(stuffs,text(a[11]),AnyStuff); if (a[8].kind==Value::Number) h.roofHeight=float(std::clamp(a[8].number,0.,80.));
        h.hasRoof=colorOf(text(a[9]),h.top); h.hasWall=colorOf(text(a[10]),h.wall);
        std::uint32_t name=2166136261u; for (const char q:text(a[0])) name=(name^std::uint8_t(q))*16777619u;
        // The first ring of a polygon runs the other way than its courts.
        std::vector<std::vector<Ring>> all; for (const auto& r:s.lines) { if (r.size()<3) continue; if (all.empty() || area2(r)>0) all.emplace_back(); all.back().push_back(r); }
        for (auto& rings:all) {
            std::int32_t x0=1<<30, x1=-x0, y0=x0, y1=-x0; for (const auto& p:rings[0]) { x0=std::min(x0,p.x); x1=std::max(x1,p.x); y0=std::min(y0,p.y); y1=std::max(y1,p.y); }
            // Tiles overlap by 64 of 4096. What fits belongs to the tile of its middle, what does not is cut along the border.
            const bool fits=x0>-504 && y0>-504 && x1<kUnit+504 && y1<kUnit+504; const std::int32_t mx=(x0+x1)>>1, my=(y0+y1)>>1;
            House_ g=h; g.rings=std::move(rings); g.name=name;
            if (fits) { if (mx<0 || my<0 || mx>=kUnit || my>=kUnit) continue; }
            else { for (auto& r:g.rings) r=clipped(std::move(r)); if (g.rings[0].size()<3) continue; std::erase_if(g.rings,[](const Ring& r) { return r.size()<3; }); g.cut=true; }
            measure(g,c.metres/kUnit); if (g.area<6) continue;
            c.houses.push_back(std::move(g));
        }
    };
    things(b,"building",kHouse,[&](const auto& a, const Shape& s) { take(a,s,false); });
    things(b,"building_part",kHouse,[&](const auto& a, const Shape& s) { take(a,s,true); });

    static constexpr std::array<std::string_view,7> kWay{"class","subtype","subclass","road_surface","road_flags","rail_flags","width_rules"};
    static constexpr std::pair<std::string_view,Way> ways[]={{"motorway",Motorway},{"trunk",Trunk},{"primary",Primary},{"secondary",Secondary},{"tertiary",Tertiary},{"residential",Residential},{"unclassified",Unclassified},{"living_street",Living},{"service",Service},{"pedestrian",Pedestrian},{"footway",Footway},{"cycleway",Cycleway},{"path",Path},{"bridleway",Path},{"steps",Steps},{"track",Track}};
    [[maybe_unused]] static constexpr float usual[]={6,15,14,13,11,9,7,7,5.5f,4,6,1.8f,2,1.2f,2.2f,2.6f,3.2f,2.8f};
    things(t,"segment",kWay,[&](const auto& a, const Shape& s) {
        if (s.type!=2) return;
        const auto kind=text(a[1]), name=text(a[0]), sub=text(a[2]); if (kind=="water" || name=="funicular" || name=="monorail") return;
        Road r; r.way=kind=="rail" ? name=="tram" ? Tram : Rail : pick(ways,name,Service); r.metro=name=="subway" || name=="light_rail"; r.siding=sub=="siding" || sub=="yard" || sub=="spur"; r.link=sub=="link" || text(a[4]).find("is_link")!=std::string_view::npos; r.crossing=sub=="crosswalk";
        r.wide=usual[r.way]*((r.link || sub=="sidewalk") && r.way<Footway ? .6f : 1.f);
        bool given=false; if (const auto w=text(a[6]), key=std::string_view("\"value\":"); w.find(key)!=w.npos) { const double v=std::atof(std::string(w.substr(w.find(key)+key.size(),12)).c_str()); if (v>.5 && v<60) r.wide=float(v), given=true; }
        const auto surface=text(a[3]); r.earth=surface.find("gravel")!=surface.npos || surface.find("dirt")!=surface.npos || surface.find("unpaved")!=surface.npos; r.paved=surface.find("paving_stones")!=surface.npos;
        if (r.earth && !given && r.way>=Motorway && r.way<=Service) r.wide=std::min(r.wide,7.f);      // a main road of a park is a dirt road all the same, not four lanes
        // Bridges and tunnels: {"between":[a,b],"values":["is_bridge"]}; without `between` it is the whole of it.
        struct Part { double a, b; bool bridge, gone, below; }; std::vector<Part> parts; std::vector<double> cuts{0,1};
        for (const auto rules:{text(a[4]),text(a[5])}) for (std::size_t p=rules.find('{');p!=rules.npos;p=rules.find('{',p+1)) {
            const auto one=rules.substr(p,rules.find('}',p)-p); Part q{0,1,one.find("is_bridge")!=one.npos,one.find("is_abandoned")!=one.npos || one.find("is_under_construction")!=one.npos || one.find("is_indoor")!=one.npos,one.find("is_tunnel")!=one.npos}; if (!q.bridge && !q.gone && !q.below) continue;
            if (const auto w=one.find("\"between\":[");w!=one.npos) { const std::string n(one.substr(w+11,60)); char* e=nullptr; q.a=std::strtod(n.c_str(),&e); if (*e==',') q.b=std::strtod(e+1,nullptr); }
            parts.push_back(q); cuts.push_back(std::clamp(q.a,0.,1.)); cuts.push_back(std::clamp(q.b,0.,1.));
        }
        // A line that the tile has cut no longer knows its own fractions: then only what holds for the whole of it counts.
        // A line mostly below the ground stays below: a railway of the underground must not come up in the middle of a street.
        double below=0; for (const auto& p:parts) if (p.below) below+=p.b-p.a;
        bool torn=s.lines.size()>1; for (const auto& l:s.lines) for (const auto& p:{l.front(),l.back()}) torn|=p.x<=-504 || p.y<=-504 || p.x>=kUnit+504 || p.y>=kUnit+504;
        if (torn) cuts={0,1}; std::sort(cuts.begin(),cuts.end());
        for (const auto& l:s.lines) {
            if (l.size()<2) continue;
            std::vector<double> way{0}; for (std::size_t i=1;i<l.size();++i) way.push_back(way.back()+std::hypot(l[i].x-l[i-1].x,l[i].y-l[i-1].y));
            for (std::size_t k=1;k<cuts.size();++k) {
                const double from=cuts[k-1], to=cuts[k]; if (to-from<1e-6) continue;
                Road q=r; bool gone=false; for (const auto& p:parts) if (torn ? p.a<=0 && p.b>=1 : p.a<=from+1e-9 && p.b>=to-1e-9) { q.bridge|=p.bridge; q.tunnel|=p.below; gone|=p.gone; }
                if (torn && q.way>=Rail && below>.5) q.tunnel=true;
                if (gone) continue;
                const double A=from*way.back(), B=to*way.back(); Ring o; const auto at=[&](double d) { std::size_t i=1; while (i+1<way.size() && way[i]<d) ++i; const double u=way[i]>way[i-1] ? (d-way[i-1])/(way[i]-way[i-1]) : 0; return Point{std::int32_t(std::lround(l[i-1].x+(l[i].x-l[i-1].x)*u)),std::int32_t(std::lround(l[i-1].y+(l[i].y-l[i-1].y)*u))}; };
                o.push_back(at(A)); for (std::size_t i=0;i<l.size();++i) if (way[i]>A+.5 && way[i]<B-.5) o.push_back(l[i]); o.push_back(at(B));
                for (auto& e:pieces(o,q.bridge || q.way>=Rail ? 0 : 500)) { Road f=q; f.line=std::move(e); c.roads.push_back(std::move(f)); }
            }
        }
    });

    static constexpr std::array<std::string_view,5> kGround{"class","subtype","id","is_intermittent","is_salt"}; const Beaches banks(c);
    // Scrub is left to the ground under it: as a wood it lay dark green, cut with scissors, over the salt of Death Valley.
    static constexpr std::pair<std::string_view,Area> areas[]={{"park",Lawn},{"grass",Lawn},{"garden",Lawn},{"village_green",Lawn},{"recreation_ground",Lawn},{"dog_park",Lawn},{"flowerbed",Lawn},{"golf_course",Lawn},{"meadow",Lawn},{"cemetery",Lawn},{"grassland",Lawn},{"orchard",Lawn},{"traffic_island",Lawn},
        {"wood",Wood_},{"forest",Wood_},{"shrubbery",Wood_},{"pitch",Pitch},{"track",Playground},{"playground",Playground},{"pedestrian",Plaza},{"plaza",Plaza},{"pier",Plaza},{"platform",Plaza},{"parking",Parking},{"garages",Parking},{"runway",Parking},{"taxiway",Parking},{"apron",Parking},{"railway",Railway},{"beach",Sand},{"sand",Sand},{"construction",Waste},{"brownfield",Waste},{"landfill",Waste}};
    const std::int32_t ox=std::int32_t(x&1)*kUnit, oy=std::int32_t(y&1)*kUnit; const double unit=c.metres/kUnit; std::vector<std::pair<double,Patch>> found;
    for (const std::string_view layer:{"land_use","land","water","infrastructure"}) things(ground,layer,kGround,[&](const auto& a, const Shape& s) {
        const auto name=text(a[0]); const auto put=[&](std::vector<Point>& l, double u, double v) { if (u>=0 && v>=0 && u<kUnit && v<kUnit) l.push_back({std::int32_t(u),std::int32_t(v)}); };
        std::vector<Ring> lines=s.lines; for (auto& l:lines) for (auto& p:l) p={p.x*2-ox,p.y*2-oy};
        if (s.type==1) { for (const auto& l:lines) for (const auto& p:l) if (name=="tree") put(c.trees,p.x,p.y); else if (name=="street_lamp") put(c.lamps,p.x,p.y); else if (name=="traffic_signals") put(c.signals,p.x,p.y); return; }
        if (s.type==2) {
            if (name=="tree_row") for (const auto& l:lines) { double left=0; const double gap=8/unit; for (std::size_t i=1;i<l.size();++i) { const double dx=l[i].x-l[i-1].x, dy=l[i].y-l[i-1].y, n=std::hypot(dx,dy); double t=left; for (;t<n;t+=gap) put(c.trees,l[i-1].x+dx*t/n,l[i-1].y+dy*t/n); left=t-n; } }
            else if (name=="runway" || name=="taxiway") for (const auto& l:lines) for (auto& e:pieces(l,500)) { Road r; r.way=Service; r.wide=name=="runway" ? 45 : 18; r.strip=true; r.line=std::move(e); c.roads.push_back(std::move(r)); }
            return;
        }
        if (layer=="water" && (name=="ocean")) { for (const auto& l:lines) if (l.size()>2) if (auto e=clipped(l); e.size()>2) c.sea.push_back(std::move(e)); return; }
        const bool fitful=layer=="water" && text(a[1])!="physical" && a[3].number>0;      // dry for most of the year
        const Area kind=fitful ? Waste : layer=="water" ? text(a[1])=="physical" ? NoArea : Water : pick(areas,name,NoArea); if (kind==NoArea) return;
        const bool flows=kind==Water && (text(a[1])=="river" || text(a[1])=="canal" || name=="river" || name=="canal" || name=="dock");
        std::uint32_t brine=0; if (layer=="water" && name=="salt_pond") { brine=2166136261u; for (const char l:text(a[2])) brine=(brine^std::uint8_t(l))*16777619u; brine|=1; }      // the same colour in every cell it reaches into
        // A lake, a pond; not what has been dug, and that has few corners.
        if (kind==Water ? !flows && !brine && (name=="lake" || name=="pond" || name=="water" || name=="oxbow" || name=="lagoon") : fitful) for (auto& l:lines) if (l.size()>=8) l=banks.worn(l,std::clamp(std::sqrt(std::fabs(area2(l))*.5)*unit/140,.12,1.));
        std::vector<Patch> all; bool skip=false;
        for (const auto& l:lines) { if (l.size()<3) continue; const bool outer=area2(l)>0; if (outer || (all.empty() && !skip)) { auto e=clipped(l); skip=e.size()<3; if (!skip) { all.emplace_back(); all.back().kind=kind; all.back().flows=flows; all.back().tidal=flows || (kind==Water && (text(a[1])=="water" || name=="lagoon")); if (brine) all.back().paint=brineOf(brine), all.back().look=kBrine; all.back().rings.push_back(std::move(e)); } } else if (!skip) { auto e=clipped(l); if (e.size()>=3) all.back().rings.push_back(std::move(e)); } }
        double whole=0; for (const auto& l:lines) whole+=area2(l);
        if (fitful && !all.empty()) {      // the bed lies open: silt at the rim, further in the crust, white where the water was salt
            const Color rim{150,129,98}, crust=a[4].number>0 ? Color{180,167,143} : Color{154,136,109}; const double wide=std::min(std::sqrt(std::fabs(whole)*.5)*unit*.10,9.)/kPans; all.clear();
            for (int k=0;k<kPans;++k) {
                Patch p; p.kind=Waste; p.look=std::uint8_t(kPan+k); for (std::size_t i=0;i<3;++i) p.paint[i]=std::uint8_t(rim[i]+(crust[i]-rim[i])*k/(kPans-1));
                for (auto& l:lines) { if (l.size()<3) continue; if (k) l=banks.within(l,wide,area2(l)<0); if (auto e=clipped(l); e.size()>2) p.rings.push_back(std::move(e)); } if (!p.rings.empty()) all.push_back(std::move(p));
            }
        }
        for (auto& p:all) found.push_back({std::fabs(whole),std::move(p)});
    });
    std::stable_sort(found.begin(),found.end(),[](const auto& a, const auto& b) { return a.first>b.first; });       // the small lie on the large
    for (auto& [size,p]:found) c.patches.push_back(std::move(p));
    // A flyover that runs through a house or under a roof is a tunnel to the map: between two bridges it stays one. Other tunnels are not drawn.
    { std::unordered_set<std::uint64_t> high; const auto at=[](Point p) { return std::uint64_t(std::uint32_t(p.x))<<32|std::uint32_t(p.y); }; const auto rim=[](Point p) { return p.x<=0 || p.y<=0 || p.x>=kUnit || p.y>=kUnit; };
      for (int pass=0;pass<3;++pass) { for (const auto& r:c.roads) if (r.bridge && !r.tunnel && r.way<Rail && !r.line.empty()) { high.insert(at(r.line.front())); high.insert(at(r.line.back())); }
          for (auto& r:c.roads) if (r.tunnel && r.way<=Living && r.line.size()>1) { const bool a=high.contains(at(r.line.front())), b=high.contains(at(r.line.back())); if ((a && (b || rim(r.line.back()))) || (b && rim(r.line.front()))) r.tunnel=false, r.bridge=true; } }
      std::erase_if(c.roads,[](const Road& r) { return r.tunnel && r.way<Rail; }); }
    std::stable_sort(c.roads.begin(),c.roads.end(),[](const Road& a, const Road& b) { return a.way>b.way; });
    return true;
}

} // namespace genesis::town
