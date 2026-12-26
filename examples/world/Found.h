#pragma once
// The houses a people came to by itself, for the scene: matter without parts (src/Mass.h), where each stands and in which years, the ways they have trodden or paved and the walls round them. One file for a people.
//   std::vector<std::uint8_t> o; found.write(o);        world_found writes such a file out of masses and a list of places
//   Found f; if (f.read(bytes, size) && f.at(year)) f.into(town);        then these stand instead of all that is planned on the plots
//   f.place={-2.99, 148.40, 27288};        a whole city with a place of its own on the planet: it does not ask where the history of the people has a town
#include "AbodePlan.h"
#include <functional>
#include <cstring>
#include <map>

namespace genesis::world::abode {

struct Found {
    std::vector<mass::Mass> masses; std::vector<mass::Raised> raised; std::vector<Work> works; std::vector<Way> ways; std::vector<Fence> walls; std::vector<Bole> trunks; bool loose=false;      // loose: houses only, nobody said where; on the plane of the settlement, metres east and north of its middle
    struct Place { double lat=0, lon=0; std::int32_t people=0; bool known() const { return people>0 || lat!=0 || lon!=0; } } place;      // degrees; people 0: they are those of the town of that year, which stands there, or, where nothing is said, where it always did
    /// Something of it stands in that year.
    bool at(double year) const { if (loose) return !masses.empty(); for (const auto& w:works) if (year>=w.from && year<w.to) return true; return false; }
    /// streets: the plan is of streets wall to wall, as on Earth; nothing of them stays beside houses of their own, so more of these stand. each: how many live in one house. Without places of their own the houses go to those of the plan that are old enough and far enough from each other, back from the way, until everybody has a bed.
    void into(Town& t, double year, int each, bool streets=false, const std::function<double(double,double,double)>& drop={}) const {      // drop: how far the ground falls under a house at x, y so many metres to its wall, as a part of its width
        if (!loose) { into(t); return; } t.masses=masses; t.raised=raised; another(t);
        t.works.clear(); std::vector<const Plot*> by; for (const auto& p:t.plots) if ((p.kind==Kind::Home || p.kind==Kind::Hall || p.kind==Kind::Store) && p.built<=year && p.gone>year) by.push_back(&p); std::stable_sort(by.begin(),by.end(),[](auto* a, auto* b) { return a->x*a->x+a->y*a->y<b->x*b->x+b->y*b->y; });      // from the middle outwards, first the old town and then the districts round it
        const auto across=[&](int k) { const auto& m=masses[std::size_t(k)]; return std::max(m.nx,m.ny)*m.cell; }; double most=8; for (std::size_t k=0;k<masses.size();++k) most=std::max(most,across(int(k))+3);
        struct Taken { double x, y, r; }; std::map<std::pair<int,int>,std::vector<Taken>> lots; const auto lot=[&](double v) { return int(std::floor(v/most)); };      // who stands where, in squares as wide as the widest house
        const auto free=[&](double x, double y, double r) { const int a=lot(x), b=lot(y); for (int i=-1;i<2;++i) for (int k=-1;k<2;++k) if (const auto at=lots.find({a+i,b+k}); at!=lots.end()) for (const auto& w:at->second) if (std::hypot(w.x-x,w.y-y)<=w.r+r) return false; return true; };
        for (const auto& p:t.plots) if (!streets && growth(p) && p.built<=year && p.gone>year) { const double r=p.width/2; for (int a=lot(p.x-r-most/2);a<=lot(p.x+r+most/2);++a) for (int b=lot(p.y-r-most/2);b<=lot(p.y+r+most/2);++b) lots[{a,b}].push_back({p.x,p.y,r}); }
        const std::size_t want=std::min(std::size_t(std::ceil(t.population/std::max(each,1))),streets ? 2*kTown : kTown); for (const auto* p:by) { if (t.works.size()>=std::max<std::size_t>(want,1)) break; const int which=int(chance(p->id,71)*double(masses.size())); const double wide=across(which), back=std::max(0.,(wide-p->depth)/2), r=wide*.5+1.5; double x=p->x-back*std::cos(p->heading), y=p->y-back*std::sin(p->heading); const bool stands=free(x,y,r);
            // Nobody builds on a slope with a gentler place a few steps away; where it is a cliff all round, nobody does at all.
            if (drop && stands) if (double least=drop(x,y,wide*.5); least>kGentle) { const double px=x, py=y; for (int ring=1;ring<4 && least>kGentle;++ring) for (int k=0;k<8;++k) { const double far=wide*.45*ring, a=p->heading+k*.7853981634, u=px+far*std::cos(a), v=py+far*std::sin(a); if (!free(u,v,r)) continue; if (const double d=drop(u,v,wide*.5)+.03*ring;d<least) { least=d; x=u; y=v; } } if (least>kCliff && !t.works.empty()) continue; }
            if (stands) { t.works.push_back({x,y,p->heading,p->built,p->gone,which}); lots[{lot(x),lot(y)}].push_back({x,y,r}); } } clear(t,!streets); if (streets) std::erase_if(t.plots,[](const Plot& p) { return p.id>>63 && p.kind!=Kind::Field; });
    }
    void into(Town& t) const { t.masses=masses; t.raised=raised; another(t); t.works=works; t.ways=ways; t.walls=walls; t.trunks=trunks; double far=0; for (const auto& w:works) far=std::max(far,std::hypot(w.x,w.y)+12); for (const auto& w:walls) for (const auto& p:w.line) far=std::max(far,std::hypot(p[0],p[1])+8); t.radius=std::max(t.radius,far); clear(t); }      // the map of its ground reaches as far as they built
    void write(std::vector<std::uint8_t>& o) const { const auto put=[&](const auto& v) { const auto* b=reinterpret_cast<const std::uint8_t*>(&v); o.insert(o.end(),b,b+sizeof v); }; put(trunks.empty() ? kMark : kWood); put(std::uint32_t(works.size())); put(std::uint32_t(masses.size())); for (const auto& w:works) { put(w.x); put(w.y); put(w.turn); put(w.from); put(w.to); put(std::int32_t(w.mass)); }
        const auto line=[&](const std::vector<std::array<double,2>>& l) { put(std::uint32_t(l.size())); for (const auto& p:l) { put(p[0]); put(p[1]); } }; put(std::uint32_t(ways.size())); for (const auto& w:ways) { put(w.width); put(std::int32_t(w.grade)); put(w.built); put(w.gone); line(w.line); } put(std::uint32_t(walls.size())); for (const auto& w:walls) { put(w.height); put(w.built); put(w.gone); line(w.line); line(w.gates); } for (std::size_t i=0;i<masses.size();++i) { masses[i].write(o); if (i<raised.size() && !raised[i].empty()) raised[i].write(o); }
        if (!trunks.empty()) { put(std::uint32_t(trunks.size())); for (const auto& q:trunks) { put(q.x); put(q.y); put(q.girth); put(q.high); put(q.gone); } }
        if (place.known() || std::any_of(works.begin(),works.end(),[](const Work& w) { return w.scale!=1; })) { put(kCity); put(place.lat); put(place.lon); put(place.people); for (const auto& w:works) put(w.scale); } }
    /// Other houses are another town for who draws it.
    void another(Town& t) const {
        const auto other=[&](std::uint64_t w) { t.version=(t.version^w)*0x100000001b3ull; }; for (const auto& r:raised) { std::vector<std::uint8_t> b; r.write(b); for (auto w:b) other(w); } for (const auto& m:masses) for (auto w:m.packed()) other(w);
        for (const auto& w:works) { other(std::uint64_t(std::int64_t(w.x*8))); other(std::uint64_t(std::int64_t(w.y*8))); other(std::uint64_t(std::int64_t(w.from))); }
    }
    /// No field lies under a house.
    static constexpr std::size_t kTown=2600;      // GIVEN(village.most): houses of their own drawn in one town; farther out the districts of the plan go on
    static constexpr double kGentle=.12, kCliff=.55;      // GIVEN(village.slope): how much of its width the ground may fall under a house before they look for a better place, and where they give up
    /// The great growth of a district, which many houses share.
    static bool growth(const Plot& p) { return p.id>>63 && p.kind!=Kind::Home && p.kind!=Kind::Hall && p.kind!=Kind::Store && p.kind!=Kind::Field; }
    /// What they built takes the place of what was planned there: fields under it, and the districts as far out as it goes. growths: the great ones among them stay, the houses have kept clear of them.
    static void clear(Town& t, bool growths=false) { double rim=0; for (const auto& w:t.works) rim=std::max(rim,std::hypot(w.x,w.y)); std::erase_if(t.plots,[&](const Plot& p) { return p.id>>63 && p.kind!=Kind::Field && !(growths && growth(p)) && std::hypot(p.x,p.y)<=rim+(growth(p) ? p.width/2 : 0); }); std::erase_if(t.plots,[&](const Plot& p) { if (p.kind!=Kind::Field) return false; for (const auto& w:t.works) if (std::hypot(w.x-p.x,w.y-p.y)<.5*std::hypot(p.width,p.depth)+9) return true; return false; }); }
    /// Back: false if it is damaged, and nothing is kept of it.
    bool read(const std::uint8_t* from, std::size_t size) {
        std::size_t at=0; const auto get=[&](auto& v) { if (size-at<sizeof v) return false; std::memcpy(&v,from+at,sizeof v); at+=sizeof v; return true; }; masses.clear(); raised.clear(); works.clear(); ways.clear(); walls.clear(); trunks.clear(); const auto bad=[&] { *this={}; return false; }; const auto over=[&](mass::Raised& r) { std::uint32_t q=0; if (size-at<4) return at==size; std::memcpy(&q,from+at,4); return q!=mass::Raised::kMark || r.read(from,size,at); };      // what stands over a mass, if anything does
        const auto line=[&](std::vector<std::array<double,2>>& l) { std::uint32_t c=0; if (!get(c) || c>(size-at)/16) return false; l.resize(c); for (auto& p:l) if (!get(p[0]) || !get(p[1]) || !std::isfinite(p[0]+p[1])) return false; return true; }; std::uint32_t mark=0, n=0, k=0; loose=false; if (size>=4) std::memcpy(&mark,from,4); if (mark==mass::Mass::kMark || mark==mass::Mass::kPieced || mark==mass::Mass::kShaped) { for (mass::Mass m;at<size;masses.push_back(m)) { if (!m.read(from,size,at)) return bad(); mass::Raised r; if (!over(r)) return bad(); raised.push_back(std::move(r)); } return loose=true; } if (!get(mark) || (mark!=kMark && mark!=kWood) || !get(n) || !get(k) || n>kMost || k>kMost) return false;
        for (std::uint32_t i=0;i<n;++i) { Work w; std::int32_t m=0; if (!get(w.x) || !get(w.y) || !get(w.turn) || !get(w.from) || !get(w.to) || !get(m) || m<0 || std::uint32_t(m)>=k || !std::isfinite(w.x+w.y+w.turn)) return bad(); w.mass=m; works.push_back(w); }
        std::uint32_t c=0; if (!get(c) || c>kMost) return bad(); for (std::uint32_t i=0;i<c;++i) { Way w; std::int32_t g=0; if (!get(w.width) || !get(g) || g<0 || g>3 || !get(w.built) || !get(w.gone) || !line(w.line)) return bad(); w.grade=g; ways.push_back(std::move(w)); }
        if (!get(c) || c>kMost) return bad(); for (std::uint32_t i=0;i<c;++i) { Fence w; if (!get(w.height) || !get(w.built) || !get(w.gone) || !line(w.line) || !line(w.gates)) return bad(); walls.push_back(std::move(w)); }
        for (std::uint32_t i=0;i<k;++i) { mass::Mass m; if (!m.read(from,size,at)) return bad(); masses.push_back(std::move(m)); mass::Raised r; if (!over(r)) return bad(); raised.push_back(std::move(r)); }
        if (mark==kWood) { if (!get(c) || c>(size-at)/40) return bad(); for (std::uint32_t i=0;i<c;++i) { Bole q; if (!get(q.x) || !get(q.y) || !get(q.girth) || !get(q.high) || !get(q.gone) || !std::isfinite(q.x+q.y) || !(q.girth>0) || !(q.high>0)) return bad(); trunks.push_back(q); } }
        if (at<size) { if (!get(mark) || mark!=kCity || !get(place.lat) || !get(place.lon) || !get(place.people) || place.people<0 || !(std::fabs(place.lat)<=90) || !(std::fabs(place.lon)<=360)) return bad(); for (auto& w:works) if (!get(w.scale) || !(w.scale>.2f && w.scale<5)) return bad(); } return true;
    }
    static constexpr std::uint32_t kMark=0x32444E46u, kWood=0x33444E46u, kCity=0x31595443u, kMost=20000;      // "FND2"; "FND3": the trees they counted on come after the houses; "CTY1"
};
} // namespace genesis::world::abode
