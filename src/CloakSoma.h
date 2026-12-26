#pragma once
// GENESIS: the cloaks (Cloak.h) of all that came of one first animal (Descent.h). Hides are inherited: every kind starts from what its forebear wore when it left it and
// changes that where it lives, for as long as it has lived. So kin are alike, and two lineages may answer one winter with fibres that branch and fibres that do not.
//
//   const auto light=cloak::sky(environment);                          // bodyplan::Environment
//   cloak::Wardrobe w(descent,light); soma::Body b=descent::body(descent,kin); w.dress(b,kin);
#include "Cloak.h"
#include "Flesh.h"
#include <map>

namespace aiverse::genesis::cloak {
/// What a planet gives every place on it.
struct Sky { double starK=5772, pressurePa=101325, uv=1, wind=2; RGB soil{.17,.12,.08}, sand{.45,.36,.24}; pigment::Light leaf; };
inline Sky sky(const bodyplan::Environment& e) {
    Sky s; s.leaf=pigment::light(e.red_permille,e.pressure_Pa,e.gravity_mg,e.oxygen_permille,e.temperature_C,e.ocean_permille,e.light_permille,e.edge_nm); s.starK=s.leaf.starK; s.pressurePa=double(e.pressure_Pa);
    // Ultraviolet at the ground: what the star sends between 280 and 320 nm against the Sun, through its ozone.
    const auto near=[](double T) { double a=0; for (int l=290;l<=320;l+=5) a+=pigment::detail::planck(l,T,true); return a/(T*T*T*T); }; const double ozone=pigment::detail::ozone(s.leaf.oxygen,s.starK); s.uv=std::clamp(near(s.starK)/near(5772)*e_(-(ozone-300)/300),0.,6.); if (e.wind_permille>0) s.wind=std::clamp(2*double(e.wind_permille)/1000,.2,8.); return s; }

/// A place of descent as a cloak sees it.
inline Place place(const Sky& s, const descent::World& w, const descent::Place& q) {
    using soma::Realm; Place p; p.C=q.C; p.day=q.day; p.year=q.year; p.dry=q.dry; p.wind=s.wind*(q.tall>5 ? .3 : 1); p.g=w.g; p.air=w.air; p.oxygen=w.oxygen; p.starK=s.starK; p.pressurePa=s.pressurePa; p.uv=s.uv; p.soil=s.soil; p.sand=s.sand; p.leaf=s.leaf;
    const bool under=descent::wet(q.realm); p.light=under && q.light<1e-6 ? 0 : w.light; p.depth=under ? q.depth : -1; p.open=q.realm==Realm::open ? 1 : q.realm==Realm::shore ? .3 : 0; p.shore=q.realm==Realm::shore ? .5 : 0; p.tall=std::max(q.tall,.2);
    p.trees=under ? 0 : q.tall>5 ? .8 : .08; p.grass=under ? q.tall : q.tall>5 ? .35 : part(q.tall*1.6)*(1-.6*q.dry); p.snow=under || q.realm==Realm::shore ? 0 : part(.5-q.C/(2*std::max(q.year,2.)))*(1-.4*q.dry); return p; }      // snow: share of the year below freezing

class Wardrobe {
public:
    const descent::Descent& d; Sky sky_; std::vector<Place> places;
    Wardrobe(const descent::Descent& all, Sky s) : d(all), sky_(std::move(s)) { for (const auto& q:d.world.places) places.push_back(place(sky_,d.world,q)); for (const auto& k:d.gone) by_[k.number]=&k; for (const auto& k:d.living) by_[k.number]=&k; }
    /// Who wears it, by what descent reckoned of it.
    Beast beast(const descent::Kin& k, double fat=0) const {
        const auto& t=k.trait; const auto& q=d.world.places[std::size_t(k.place)]; Beast b; b.kg=t.kg; b.area=t.area; b.length=t.length; b.round=std::clamp(t.kg/1000/std::max(t.area,1e-30)*2,1e-5,2.); b.warm=t.hearth>.3 ? 1 : 0; b.bodyC=b.warm>0 ? 37 : t.C; b.restW=t.restW; b.fieldW=std::max(t.needW,t.restW*1.2); b.fat=fat; b.run=std::max({t.best,t.run,t.swim,t.fly,.001}); b.flies=t.fly>0;
        b.rubs=descent::wet(q.realm) ? (q.realm==soma::Realm::bed && !t.stands ? .4 : 0) : t.stands ? .05 : 1; b.leaves=part(.15+.8*t.climbs*(q.tall>5)+.6*(k.diet[descent::leaves]+k.diet[descent::grass]*.6)*(t.kg<1));
        double heavy=0, much=0; for (const auto& o:d.living) if (o.place==k.place && o.diet[descent::flesh]>.4 && o.trait.kg>.2*t.kg && o.trait.kg<1e4*t.kg) { heavy+=o.trait.kg*o.many; much+=o.many; } b.hunterKg=much>0 ? heavy/much : 0;       // nobody known: ten times itself
        b.hunted=part(k.hunted/std::max(k.hunted+t.deaths,1e-12)); if (k.gone>=0) b.hunted=std::max(b.hunted,.4); b.seeks=part(k.diet[descent::flesh]*1.2); b.plants=part(1-k.diet[descent::flesh]*.6-k.diet[descent::soil]*.7); b.years=std::clamp(1/std::max(t.deaths+k.hunted,1e-9),.05,1.); b.night=t.awake<.6 && b.warm>0 ? .5 : 0; b.kin=0;
        for (const auto& o:d.living) if (o.place==k.place && o.trait.kg>t.kg/3 && o.trait.kg<t.kg*3 && (o.trait.fly>0)==(t.fly>0)) ++b.kin; b.kin=std::max(b.kin,1); b.seed=std::uint64_t(root(k.number))*0x9e3779b97f4a7c15ull+7; b.own=std::uint64_t(k.number)*2654435761ull+11; return b; }
    /// Its hide, through all its forebears; each is worked out once.
    // GIVEN(pace): a step of a hide takes a million years of this reckoning, at least ten a kind; by how fast skins really change.
    const Hide& hide(int number) { if (const auto i=hides_.find(number);i!=hides_.end()) return i->second; const auto* k=by_.at(number); Hide h; if (k->parent>=0 && by_.count(k->parent)) h=hide(k->parent); const double lived=(k->gone<0 ? d.ageMy : k->gone)-k->born; return hides_[number]=grow(h,beast(*k),places[std::size_t(k->place)],10+int(std::min(60.,lived))); }
    /// Lays hide and colours on a full body. Signs already given to kinds of the same place are kept apart.
    void dress(soma::Body& B, const descent::Kin& k) {
        double fat=0, skin=0; for (const auto& r:B.rods) { const double a=soma::len(r.b-r.a)*(r.wideA+r.wideB+r.highA+r.highB); fat+=a*r.fat; skin+=a; } const Beast b=beast(k,fat/std::max(skin,1e-30)); const Place& p=places[std::size_t(k.place)]; const Hide h=grow(hide(k.number),b,p,20); worn[k.number]=h; auto& taken=signs_[k.place]; const Colours c=paint(b,p,h,taken); if (c.signShare>0) taken.push_back(c.sign); colours[k.number]=c;
        const Kind sort=kind(h,b); for (std::size_t i=0;i<B.rods.size();++i) { auto& o=B.coats[i]; const bool crust=B.rods[i].shell>.5 && B.rods[i].hardT>0; if (crust && B.stuff.chitin) continue;      // a skeleton outside is its own cover
            if (crust && sort!=Kind::fur && sort!=Kind::feathers) continue; o=soma::Coat{}; const double limb=B.rods[i].order ? .6 : 1; switch (sort) { case Kind::fur: case Kind::feathers: o.cover=sort==Kind::fur ? soma::Cover::fur : soma::Cover::feathers; o.length=h.hair*1.6*limb; o.density=h.dense/(kPi*.25*detail::fibre(h)*detail::fibre(h))*1e-6; o.share=1; break; case Kind::scales: o.cover=soma::Cover::scales; o.thick=h.horn; o.share=1; break; case Kind::plates: o.cover=soma::Cover::plates; o.thick=h.horn; o.share=limb<1 ? 0 : .45; o.facing=B.rods[i].up; if (limb<1) o.cover=soma::Cover::scales; break; default: break; } }       // a hair lies slanted: longer than the coat is deep
        for (auto& m:B.membranes) m.feathered=sort==Kind::feathers;
        B.cloaked=true; for (std::size_t i=0;i<3;++i) { B.colour[i]=c.back[i]; B.colour2[i]=c.mark[i]; B.belly[i]=c.belly[i]; B.sign[i]=c.sign[i]; } B.pattern=c.marks==Marks::plain ? 0 : .95;      // how far they stand out is in their colour already
         B.marks=int(c.marks); B.grain=c.grain; B.signShare=c.signShare; B.gloss=c.gloss; }
    std::map<int,Hide> worn; std::map<int,Colours> colours;
private:
    std::map<int,const descent::Kin*> by_; std::map<int,Hide> hides_; std::map<int,std::vector<RGB>> signs_;
    /// The forebear three kinds back: near kin lean to the same dyes.
    int root(int n) const { for (int i=0;i<3;++i) { const auto k=by_.find(n); if (k==by_.end() || k->second->parent<0) break; n=k->second->parent; } return n; }
};
} // namespace aiverse::genesis::cloak
