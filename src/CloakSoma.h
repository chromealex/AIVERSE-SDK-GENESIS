#pragma once
// GENESIS: the cloaks (Cloak.h) of all that came of one first animal (Descent.h). Hides are inherited: every kind starts from what its forebear wore when it left it and
// changes that where it lives, for as long as it has lived. So kin are alike, and two lineages may answer one winter with fibres that branch and fibres that do not.
//
//   const auto light=cloak::sky(environment);                          // bodyplan::Environment
//   cloak::Wardrobe w(descent,light); soma::Body b=descent::body(descent,kin); w.dress(b,kin);
#include "CloakSky.h"
#include "Flesh.h"
#include <map>

namespace aiverse::genesis::cloak {
/// Which of its kind. sex: -1 bears the young, 1 the other, 0 the mean of both; age: 0..1 of a life, below 0 a grown one; season: -1 the depth of winter, 1 the height of summer, 0 the mean of the year.
struct Guise { int sex=0; double age=-1, season=0, help=-1, grown=-1; };      // help: share of the care for the young that comes from others than who bore them, grown: share of a life until then; below 0: by the body
/// A place of descent as a cloak sees it.
inline Place place(const Sky& s, const descent::World& w, const descent::Place& q) {
    using soma::Realm; Place p; p.C=q.C; p.day=q.day; p.year=q.year; p.dry=q.dry; p.wind=s.wind*(q.tall>5 ? .3 : 1); p.g=w.g; p.air=w.air; p.oxygen=w.oxygen; p.starK=s.starK; p.pressurePa=s.pressurePa; p.uv=s.uv; p.moon=s.moon; p.copper=s.copper; p.iron=s.iron; p.soil=s.soil; p.sand=s.sand; if (!descent::wet(q.realm)) ground(s,q.C,1500*(1-q.dry),p.soil,p.sand);      // of the rain: descent::world()
    p.leaf=s.leaf;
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
        double heavy=0, much=0, sharp=0; for (const auto& o:d.living) if (o.place==k.place && o.diet[descent::flesh]>.4 && o.trait.kg>.2*t.kg && o.trait.kg<1e4*t.kg) { heavy+=o.trait.kg*o.many; much+=o.many; sharp+=o.trait.sight*o.many; } b.hunterKg=much>0 ? heavy/much : 0; if (much>0) { b.eye.radius=std::max(2*sharp/much,1e-4); b.eye.any=sharp>0; }       // nobody known: ten times itself
        b.hunted=part(k.hunted/std::max(k.hunted+t.deaths,1e-12)); if (k.gone>=0) b.hunted=std::max(b.hunted,.4); b.seeks=part(k.diet[descent::flesh]*1.2); b.plants=part(1-k.diet[descent::flesh]*.6-k.diet[descent::soil]*.7); b.years=std::clamp(1/std::max(t.deaths+k.hunted,1e-9),.05,1.); b.night=t.awake<.6 && b.warm>0 ? .5 : 0; b.kin=0;
        for (const auto& o:d.living) if (o.place==k.place && o.trait.kg>t.kg/3 && o.trait.kg<t.kg*3 && (o.trait.fly>0)==(t.fly>0)) ++b.kin; b.kin=std::max(b.kin,1); b.seed=std::uint64_t(root(k.number))*0x9e3779b97f4a7c15ull+7; b.own=std::uint64_t(k.number)*2654435761ull+11; return b; }
    /// Its hide, through all its forebears; each is worked out once.
    // GIVEN(pace): a step of a hide takes a million years of this reckoning, at least ten a kind; by how fast skins really change.
    const Hide& hide(int number) { if (const auto i=hides_.find(number);i!=hides_.end()) return i->second; const auto* k=by_.at(number); Hide h; if (k->parent>=0 && by_.count(k->parent)) h=hide(k->parent); const double lived=(k->gone<0 ? d.ageMy : k->gone)-k->born; return hides_[number]=grow(h,beast(*k),places[std::size_t(k->place)],10+int(std::min(60.,lived))); }
    /// Lays hide and colours on a full body. Signs already given to kinds of the same place are kept apart.
    /// band, hunted: of a people (BecomingLook.h): how many faces each has to know, and the share of deaths that are hunters' doing now; below 0: as a beast.
    void dress(soma::Body& B, const descent::Kin& k, double band=-1, double hunted=-1, const Guise& who={}) {
        double fat=0, skin=0; for (const auto& r:B.rods) { const double a=soma::len(r.b-r.a)*(r.wideA+r.wideB+r.highA+r.highB); fat+=a*r.fat; skin+=a; } Beast b=beast(k,fat/std::max(skin,1e-30)); if (band>0) b.band=band; if (hunted>=0) b.hunted=std::min(b.hunted,hunted); Place p=places[std::size_t(k.place)]; Hide h=hide(k.number);
        // GIVEN(brood): one parent finds a quarter more than it needs itself, and a young one is fed for two fifths of the years it takes to grow. A brood that eats more than that is fed by both, and neither is chosen for its looks; one that eats less leaves one of them free to court, and so does one that nobody could feed. By lives followed one by one.
        if (who.sex) { const double eats=B.life.young*std::max(.4*B.life.matureY,.05)*k.trait.restW*pow_(std::clamp(B.life.youngKg/std::max(B.mass,1e-12),1e-6,1.),.75)*3, alone=eats/std::max(.25*b.fieldW,1e-12), all=alone/4, spare=who.help>=0 ? 1-std::min(1.,2*who.help) : 1-alone*alone/(1+alone*alone)/(1+all*all); b.courts=(who.sex>0 ? 1 : -1)*spare; }
        // The young court nobody, and more of them are eaten: they wear what hides. Who has hair wears it soft and loose until it is grown: down before feathers.
        const double grown=who.grown>0 ? who.grown : B.life.spanY>0 ? std::min(.5,B.life.matureY/B.life.spanY) : .2; const bool young=who.age>=0 && who.age<grown; if (young) { const double y=1-who.age/grown; b.courts=0; b.kin=1+int((b.kin-1)*(1-y)); b.band=std::max(b.band*(1-y),std::min(b.band,3.)); b.hunted=part(b.hunted*(1+1.5*y)); } else if (who.age>=0) b.old=part((who.age-.65)/.35);
        // Winter and summer. Who lives through several of them and does not make its coat for all the year at once changes it twice.
        if (who.season!=0 && p.depth<0) { const double much=who.season*std::min(1.,p.year/4); p.C+=p.year*much; p.snow=part(.5-(p.C)/(2*std::max(p.year*.35,2.)))*(1-.4*p.dry); if (p.shore>0) p.snow*=.3; if (much<0) p.grass*=1+.6*much; p.year*=1-.8*std::fabs(much); }
        h=grow(h,b,p,20); worn[k.number]=h; auto& all_=signs_[k.place]; std::vector<RGB> taken; for (const auto& [n,sign]:all_) if (n!=k.number) taken.push_back(sign); const Colours c=paint(b,p,h,taken); if (c.signShare>0 && !who.sex && who.age<0 && who.season==0) all_.push_back({k.number,c.sign}); colours[k.number]=c;
        const Kind sort=kind(h,b); for (std::size_t i=0;i<B.rods.size();++i) { auto& o=B.coats[i]; const bool crust=B.rods[i].shell>.5 && B.rods[i].hardT>0; if (crust && B.stuff.chitin) continue;      // a skeleton outside is its own cover
            if (crust && sort!=Kind::fur && sort!=Kind::feathers) continue; o=soma::Coat{}; const double limb=B.rods[i].order ? .6 : 1; switch (sort) { case Kind::fur: case Kind::feathers: o.cover=sort==Kind::fur || young ? soma::Cover::fur : soma::Cover::feathers; o.length=h.hair*1.6*limb; o.density=h.dense/(kPi*.25*detail::fibre(h)*detail::fibre(h))*1e-6; o.share=1; break; case Kind::scales: o.cover=soma::Cover::scales; o.thick=h.horn+h.bone; o.share=1; break; case Kind::plates: o.cover=soma::Cover::plates; o.thick=h.horn+h.bone; o.share=limb<1 ? 0 : .45; o.facing=B.rods[i].up; if (limb<1) o.cover=soma::Cover::scales; break; default: break; } }       // a hair lies slanted: longer than the coat is deep
        for (auto& m:B.membranes) m.feathered=sort==Kind::feathers;
        B.cloaked=true; for (std::size_t i=0;i<3;++i) { B.colour[i]=c.back[i]; B.colour2[i]=c.mark[i]; B.belly[i]=c.belly[i]; B.sign[i]=c.sign[i]; B.iris[i]=std::max(c.iris[i],.004); B.horn[i]=std::max(c.horn[i],.004); B.lip[i]=std::max(c.blood[i],.004); B.face[i]=std::max(c.face[i],.004); } B.faceShare=c.faceShare; B.faceBare=c.faceBare; B.pattern=c.marks==Marks::plain ? 0 : .95;      // how far they stand out is in their colour already
         B.marks=int(c.marks); B.grain=c.grain; B.signShare=c.signShare; B.gloss=c.gloss; }
    std::map<int,Hide> worn; std::map<int,Colours> colours;
private:
    std::map<int,const descent::Kin*> by_; std::map<int,Hide> hides_; std::map<int,std::vector<std::pair<int,RGB>>> signs_;
    /// The forebear three kinds back: near kin lean to the same dyes.
    int root(int n) const { for (int i=0;i<3;++i) { const auto k=by_.find(n); if (k==by_.end() || k->second->parent<0) break; n=k->second->parent; } return n; }
};
} // namespace aiverse::genesis::cloak
