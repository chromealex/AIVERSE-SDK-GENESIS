#pragma once
// Bodies that grew and were chosen by their planet (src/Descent.h), as the scene takes them: the same table and the same .glb with three pictures as those of Made.h, so that
// Fauna.h cannot tell them from kinds with files of their own. Nothing here knows a plan of a body: skin, eyes, mouth, cover and movements come from the rods and muscles
// (src/Integument.h). The numbers of a planet ask for them with "grown":true; without it they give the kinds of Bestiary.h, as before.
// Those of open water and of the bottom come out of the same choosing; the water has a table and models of another shape (DescendedSea.h).
#include "Made.h"
#include "../../src/BecomingLook.h"
#include "../../src/BecomingSelves.h"
#include "../../src/CloakSoma.h"
#include "../../src/Fitting.h"
#include "../../src/Flesh.h"
#include "../../src/IntegumentSkin.h"
#include "../../src/IntegumentSoma.h"

namespace genesis::world::made {
namespace G=aiverse::genesis::integument;
namespace D=aiverse::genesis::descent;

/// One grown animal whole; size: of its pictures, 512 on a phone.
inline Whole grown(const G::Form& form, int size) { Whole o; auto m=G::make(form,size<=512 ? 1 : 1.5); o.skin=G::paint(m,form,size); o.glb=C::glb(m.body); return o; }
inline Whole grown(const aiverse::genesis::soma::Body& body, const aiverse::genesis::locomotion::World& world, int size) { return grown(G::form(body,world),size); }

/// Who came of the first forebear of a planet and lives on its land now, the most common by their weight first.
struct Lineage {
    struct Kind { aiverse::genesis::soma::Body body; D::Place place; double speed=1, beat=1; std::string name, line, selves; bool hunts=false, flies=false, swims=false, folk=false; std::vector<int> hands; int legs=0, least=1, most=1, rank=0; };
    B::Input in; aiverse::genesis::locomotion::World world; std::vector<Kind> kinds, wet;      // on land and its shores; in the water
};
// GIVEN(lineage): how many children are tried (60000 leave most lands to crawlers, 200000 take 4 to 12 s on one core and give legs to nearly every planet), how many kinds a page takes (as many as the lists of Made.h have, so that all are shown), and the smallest animal that is shown, m: in the water one comes nearer.
inline constexpr long kTried=200000; inline constexpr std::size_t kShown=700, kShownWet=24; inline constexpr double kSeen=.04, kSeenWet=.02;

/// The words are those the kinds of Made.h have, for what is seen on the body and for how it lives.
inline std::vector<const char*> names(const Lineage::Kind& k) {
    std::vector<const char*> n; const auto say=[&](std::initializer_list<const char*> w) { n.insert(n.end(),w); }; const auto& d=k.body.life.diet;
    if (k.flies) say({"Порхун","Ветрокрыл","Верхолёт"}); if (k.hunts) k.legs ? say({"Ловчий","Гонец"}) : say({"Змей-охотник"}); if (!k.flies && d[D::leaves]>.4) say({"Листоед"});
    if (!k.legs) say({"Ползун"}); else if (k.legs==2) say({"Двуног"}); else if (k.legs>4) say({"Многоног"}); if (k.body.mass<2) say({"Мелкоход"}); if (k.body.mass>1500) say({"Исполин","Громада"}); say({"Степняк","Бродяга","Скиталец","Тихоход"}); return n;
}

/// folk: also the people of this visitor, grown out of the same tree (src/BecomingLook.h), first in the list. The numbers of a planet ask for them with "treefolk":true beside "grown"; nobody is there where no branch has a limb to work with.
inline Lineage lineage(const B::Input& in, bool folk=false) {
    Lineage o; o.in=in; const auto w=D::world(in.planet.env); o.world.g=w.g; o.world.air=w.air; if (w.places.empty()) return o;
    D::Descent d(w,in.seed); d.run(kTried); std::vector<const D::Kin*> all, wet; for (const auto& k:d.living) { const bool sea=D::wet(w.places[std::size_t(k.place)].realm); if (k.trait.length>=(sea ? kSeenWet : kSeen)) (sea ? wet : all).push_back(&k); }
    for (auto* list:{&all,&wet}) std::sort(list->begin(),list->end(),[&](const auto* a, const auto* b) { const double x=a->many*a->trait.kg*w.places[std::size_t(a->place)].share, y=b->many*b->trait.kg*w.places[std::size_t(b->place)].share; return x!=y ? x>y : a->number<b->number; });
    auto sky=aiverse::genesis::cloak::sky(in.planet.env); sky.soil={in.soil.x,in.soil.y,in.soil.z}; sky.sand={in.sand.x,in.sand.y,in.sand.z}; aiverse::genesis::cloak::Wardrobe cloaks(d,sky);      // fur, slime, scales and colours: src/Cloak.h
    std::set<std::string> taken; if (folk) { namespace BE=aiverse::genesis::becoming; namespace T=aiverse::genesis::thought; const auto place=T::place(in.planet,in.airKg); const std::uint64_t who=aiverse::genesis::own::seed(in.seed,in.who); auto p=BE::arise(d,T::aged(D::tree(d,in.seed),in.ageGyr),place,who); if (p.present) { BE::dress(cloaks,p,in.planet,in.airKg);
        if (aiverse::genesis::soma::wrong(p.body).empty()) { const auto t=BE::traits(p,in.planet,w,who); Lineage::Kind k; k.place=w.places[std::size_t(p.place)]; k.folk=true; k.selves=aiverse::genesis::selves::say(BE::selvesOf(p,t,std::max(20.,5.*p.wit.group))); k.hands=p.hands; k.body=std::move(p.body); const auto f=G::form(k.body,o.world); k.speed=std::max(.05,std::min(f.speed,t.walkMps)); k.flies=k.body.life.fly>0; for (const auto& b:f.bones) k.legs+=b.stands; k.least=3; k.most=std::clamp(t.band,3,9); k.rank=0; taken.insert(k.name="Народ этой земли"); k.line="Они выросли из здешнего дерева жизни: у их предков одна из конечностей осталась свободной, и с тех пор она работает."; (D::wet(k.place.realm) ? o.wet : o.kinds).push_back(std::move(k)); } } }
    for (const auto* a:all) { if (o.kinds.size()>=kShown) break; Lineage::Kind k; k.body=D::body(d,*a); cloaks.dress(k.body,*a); if (!aiverse::genesis::soma::wrong(k.body).empty()) continue; k.place=w.places[std::size_t(a->place)];
        const auto f=G::form(k.body,o.world); k.speed=f.speed; k.flies=k.body.life.fly>0; k.hunts=k.body.life.diet[D::flesh]>.5; for (const auto& b:f.bones) k.legs+=b.stands;
        // GIVEN(herds): grazers of open land keep together the more the larger they are, hunters and those of the woods hardly (Jarman 1974).
        const double kg=k.body.mass; const bool open=k.place.tall<5; k.least=1; k.most=k.hunts ? 2 : !open ? 3 : kg>3000 ? 4 : kg>20 ? 9 : 5; if (k.most>4) k.least=3;
        k.rank=k.flies ? 6 : k.hunts ? 4 : kg>1000 ? 3 : !k.legs ? 5 : k.legs>4 ? 7 : k.legs==2 ? 1 : kg<2 ? 10 : 2;
        k.line=k.flies ? "Размах крыльев такой, какого требуют здешние атмосфера и тяжесть." : !k.legs ? "Ног у него нет: он ползёт всем телом. Его предкам этого хватало, чтобы находить корм." : "Его тело никто не рисовал: оно выросло из генов, а такие гены остались потому, что с ними выживало больше детей.";
        const bool dry=k.place.dry>.5; k.name=named(names(k),k.place.tall>5 ? 6 : k.flies ? 7 : (k.place.belt==0 ? 2 : k.place.belt==1 ? 1 : 0)*2+dry,in.seed+std::uint64_t(a->number)*7919,taken); o.kinds.push_back(std::move(k)); }
    for (const auto* a:wet) { if (o.wet.size()>=kShownWet) break; Lineage::Kind k; k.body=D::body(d,*a); cloaks.dress(k.body,*a); if (!aiverse::genesis::soma::wrong(k.body).empty()) continue; k.place=w.places[std::size_t(a->place)]; k.hunts=k.body.life.diet[D::flesh]>.5;
        const auto f=G::form(k.body,o.world); k.speed=f.speed; k.beat=2/std::sqrt(k.body.length); for (const auto& t:f.told) if (t.name=="Swim") { k.swims=true; k.beat=t.seconds; } if (!k.swims) k.speed=std::min(k.speed,.05); o.wet.push_back(std::move(k)); }      // who only drifts goes with the water
    return o;
}

/// clad: they sew clothes, which are others in another year of theirs (dressed() of world.js).
/// {"grounds":{...},"kinds":[...]} as table() of Made.h. A kind stands where its place is: in its belt of warmth, on its land, among its plants.
inline std::string table(const std::string& id, const Lineage& l) {
    std::string grounds, kinds; const auto num=[](double v) { char t[32]; std::snprintf(t,sizeof t,"%.5g",v); return std::string(t); }; const double T=double(l.in.planet.env.temperature_C);
    for (std::size_t i=0;i<l.kinds.size();++i) { const auto& k=l.kinds[i]; const auto& p=k.place; const std::string n=std::to_string(i), ground="gen-"+id+"-"+n, comma=i ? "," : ""; const bool shore=p.realm==aiverse::genesis::soma::Realm::shore, woods=p.tall>5 && !l.in.unplanted, bare=std::string_view(p.name)=="barrens";
        // Where the woods are not planted yet (planet::waits()) their kinds stand on the open land that the maps have in place of them.
        // The belts of descent::world(): 8 above the mean of the planet, 3 and 22 below it; the bounds lie halfway.
        const double from=p.belt==0 ? T+2.5 : p.belt==1 ? T-12.5 : -200, to=p.belt==0 ? 200 : p.belt==1 ? T+2.5 : T-12.5;
        grounds+=comma+"\""+ground+"\":{\"trees\":["+(woods ? "0.25,1" : "0,0.6")+"],\"ice\":[0,"+(p.belt==2 ? "1" : "0.6")+"],\"grass\":["+(bare ? "0,0.4" : woods || shore ? "0,1" : "0.15,1")+"],\"warm\":["+num(from)+","+num(to)+"],\"high\":["+(l.in.planet.env.ocean_permille>20 ? "-500" : "-12000")+","+(shore ? "60" : "6000")+"]}";
        kinds+=comma+"{\"file\":\"gen:"+id+":"+n+"\",\"made\":true,\"name\":\""+k.name+"\",\"line\":\""+k.line+"\",\"ground\":\""+ground+"\",\"herd\":["+std::to_string(k.least)+","+std::to_string(k.most)+"],\"share\":"+num(k.hunts ? .3 : 1)+",\"speed\":"+num(k.speed)+",\"length\":"+num(k.body.length)+",\"tall\":"+num(k.body.height)+",\"massKg\":"+num(k.body.mass)+",\"rank\":"+std::to_string(k.rank);
        if (p.land>0) { const double west=-180+120*(p.land-1); kinds+=",\"lands\":[[-90,90,"+num(west)+","+num(west+120)+"]]"; } if (!k.selves.empty()) kinds+=",\"selves\":\""+k.selves+"\""; if (k.folk) kinds+=",\"clad\":true"; if (k.flies) kinds+=",\"fly\":[8,60]"; if (k.hunts) kinds+=",\"hunts\":true"; kinds+="}"; }
    return "{\"grounds\":{"+grounds+"},\"kinds\":["+kinds+"]}";
}
/// What the people of the tree have on, sewn to the measures of the body it grew: where weather, coat and work ask for cloth (src/Fitting.h), else belts and bags.
inline aiverse::genesis::attire::Outfit outfit(const Lineage& l, const Lineage::Kind& k, const aiverse::genesis::fitting::Fit& fit) {
    auto land=B::landOf(l.in,aiverse::genesis::upright::look(l.in.planet,1,l.in.starK,l.in.ageGyr,l.in.airKg)); auto who=aiverse::genesis::fitting::wearer(fit,k.body,k.hands,aiverse::genesis::own::seed(l.in.seed,l.in.who),land.gravityG);
    if (D::wet(k.place.realm)) { land.meanC=k.place.C; land.dim=std::clamp(-.25*std::log10(std::max(k.place.light,1e-9))-.5,0.,1.); who.bed=k.place.realm==aiverse::genesis::soma::Realm::bed; }      // in the water of its own place; an eye of a beast still sees by a millionth of an Earth noon
    return aiverse::genesis::fitting::outfit(who,land); }
/// The grown body, and on whoever sews what it has sewn; skin: how many sheets of every copy are the body itself.
inline G::Made clad(const Lineage& l, const Lineage::Kind& k, const G::Form& form, int size, std::vector<std::size_t>* skin=nullptr) {
    auto m=G::make(form,size<=512 ? 1 : 1.5); if (skin) for (const auto& c:m.body.copies) skin->push_back(c.size()); if (!k.folk) return m; const auto fit=aiverse::genesis::fitting::take(form); aiverse::genesis::fitting::dress(m,form,fit,outfit(l,k,fit).clothes,double(l.in.planet.env.gravity_mg)/1000); return m; }
inline Whole whole(const Lineage& l, int i, int size) {
    const auto& k=l.kinds.at(std::size_t(i)); if (!k.folk) return grown(k.body,l.world,size);
    const auto form=G::form(k.body,l.world); Whole o; auto m=clad(l,k,form,size); o.skin=G::paint(m,form,size); o.glb=C::glb(m.body); return o; }

} // namespace genesis::world::made
