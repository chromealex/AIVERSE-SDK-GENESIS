#pragma once
// What the choosing of a planet came to, as a small file: so many children are tried for it (kTried) that a page would wait a quarter of a minute for the names alone, and again after
// every rest of its worker. Kept is who lives there: the genome of each kind, its place, its hide and colours and what others do to it. The body grows out of the genome again, in the
// same way, in a hundredth of a second for all.
//   const std::string file=made::keep(l);                 made::Lineage l; if (!made::recall(file,in,l)) l=made::lineage(in);
// The file knows the planet it was reckoned for (sign): with other numbers recall() says no and the choosing runs as ever. When Descent.h, Embryo.h, Flesh.h or Cloak.h change, make
// the files anew: world_grown --keep DIR; the test world_kept tells when they are old.
#include "Descended.h"
#include <cstring>
namespace genesis::world::made {
namespace kept {
inline constexpr std::uint32_t kMagic=0x3144474b, kForm=1;      // "KGD1"
struct Out { std::string o; template<class T> void put(const T& v) { static_assert(std::is_trivially_copyable_v<T>); o.append(reinterpret_cast<const char*>(&v),sizeof v); } void word(const std::string& s) { put(std::uint32_t(s.size())); o+=s; } };
struct In { std::string_view s; std::size_t at=0; bool whole=true; template<class T> void get(T& v) { if (!whole || at+sizeof v>s.size()) { whole=false; return; } std::memcpy(&v,s.data()+at,sizeof v); at+=sizeof v; }
    void word(std::string& v) { std::uint32_t n=0; get(n); if (!whole || n>s.size()-at) { whole=false; return; } v.assign(s.substr(at,n)); at+=n; } };
/// Of all that the choosing starts from. In five figures: a browser reckons the last ones of a power another way than the computer that made the file.
inline std::uint64_t sign(const B::Input& in) {
    std::uint64_t h=1469598103934665603ull; const auto eat=[&](double v) { char t[32]; std::snprintf(t,sizeof t,"%.5g ",v); for (const char* c=t;*c;++c) h=(h^std::uint8_t(*c))*1099511628211ull; }; const auto w=D::world(in.planet.env); const auto seed=paged(in.seed); for (int i=0;i<4;++i) eat(double((seed>>(16*i))&0xffff)); eat(double(kTried)); eat(double(kShown)); eat(double(kShownWet));
    for (double v:{w.g,w.air,w.airMu,w.oxygen,w.light,w.lime[0],w.lime[1],w.phosphate[0],w.phosphate[1],in.soil.x,in.soil.y,in.soil.z,in.sand.x,in.sand.y,in.sand.z}) eat(v);
    for (const auto& p:w.places) { for (double v:{double(int(p.realm)),p.share,p.C,p.light,p.depth,p.dry,p.tall,p.current,double(p.belt),double(p.land),p.day,p.year}) eat(v); for (double v:p.gives) eat(v); } return h;
}
/// The same fields there and back. X: Out, putting them, or In, getting them.
template<class X, class K> void kind(const X& each, K& k) {
    auto& b=k.body; each(b.species); each(b.parent); each(b.bornMy); each(b.life.diet); each(b.life.perKm2); each(b.life.spanY); each(b.life.young);
    each(b.cloaked); each(b.colour); each(b.colour2); each(b.belly); each(b.sign); each(b.pattern); each(b.signShare); each(b.gloss); each(b.grain); each(b.marks);
    each(k.speed); each(k.beat); each(k.hunts); each(k.flies); each(k.swims); each(k.legs); each(k.least); each(k.most); each(k.rank);
}
} // namespace kept

inline std::string keep(const Lineage& l) {
    kept::Out o; o.put(kept::kMagic); o.put(kept::kForm); o.put(kept::sign(l.in)); o.put(std::uint32_t(sizeof(D::Genome))); const auto each=[&](const auto& v) { o.put(v); };
    for (const auto* list:{&l.kinds,&l.wet}) { o.put(std::uint32_t(list->size())); for (const auto& k:*list) { o.put(std::int32_t(k.where)); o.put(k.genome); o.word(k.name); o.word(k.line); kept::kind(each,k); std::uint8_t feathered=0; for (const auto& m:k.body.membranes) feathered|=m.feathered; o.put(feathered);
        // A coat is the same on many rods: which of the few there are.
        std::vector<aiverse::genesis::soma::Coat> coats; std::vector<std::uint8_t> which; const auto same=[](const auto& a, const auto& c) { return a.cover==c.cover && a.length==c.length && a.density==c.density && a.share==c.share && a.thick==c.thick && a.facing.x==c.facing.x && a.facing.y==c.facing.y && a.facing.z==c.facing.z; };
        for (const auto& c:k.body.coats) { std::size_t i=0; while (i<coats.size() && !same(coats[i],c)) ++i; if (i==coats.size()) coats.push_back(c); which.push_back(std::uint8_t(i)); }
        o.put(std::uint32_t(coats.size())); for (const auto& c:coats) { o.put(std::int32_t(c.cover)); for (double v:{c.length,c.density,c.share,c.thick,c.facing.x,c.facing.y,c.facing.z}) o.put(v); } o.put(std::uint32_t(which.size())); for (auto i:which) o.put(i); } }
    return std::move(o.o);
}
/// False when the file is not of this planet, of another form or broken: `l` is then empty.
inline bool recall(std::string_view file, const B::Input& numbers, Lineage& l) {
    auto in=numbers; in.seed=paged(in.seed); l={}; kept::In i{file}; std::uint32_t magic=0, form=0, size=0; std::uint64_t sign=0; i.get(magic); i.get(form); i.get(sign); i.get(size); if (!i.whole || magic!=kept::kMagic || form!=kept::kForm || size!=sizeof(D::Genome) || sign!=kept::sign(in)) return false;
    Lineage o; o.in=in; const auto w=D::world(in.planet.env); o.world.g=w.g; o.world.air=w.air; const auto each=[&](auto& v) { i.get(v); };
    for (auto* list:{&o.kinds,&o.wet}) { std::uint32_t n=0; i.get(n); if (!i.whole || n>kShown) return false; for (std::uint32_t q=0;q<n;++q) { Lineage::Kind k; std::int32_t where=-1; i.get(where); i.get(k.genome); i.word(k.name); i.word(k.line); if (!i.whole || where<0 || where>=int(w.places.size())) return false;
        k.where=where; k.place=w.places[std::size_t(where)]; k.body=D::body(w,where,k.genome); kept::kind(each,k); std::uint8_t feathered=0; i.get(feathered); for (auto& m:k.body.membranes) m.feathered=feathered; std::uint32_t c=0; i.get(c); if (!i.whole || c>256) return false; std::vector<aiverse::genesis::soma::Coat> coats(c);
        for (auto& t:coats) { std::int32_t cover=0; i.get(cover); if (cover<0 || cover>4) return false; t.cover=aiverse::genesis::soma::Cover(cover); for (double* v:{&t.length,&t.density,&t.share,&t.thick,&t.facing.x,&t.facing.y,&t.facing.z}) i.get(*v); }
        i.get(c); if (!i.whole || c!=k.body.coats.size()) return false; for (auto& t:k.body.coats) { std::uint8_t one=0; i.get(one); if (!i.whole || one>=coats.size()) return false; t=coats[one]; } if (!aiverse::genesis::soma::wrong(k.body).empty()) return false; list->push_back(std::move(k)); } }
    if (!i.whole || i.at!=file.size()) return false; l=std::move(o); return true;
}
} // namespace genesis::world::made
