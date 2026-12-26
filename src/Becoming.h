#pragma once
// GENESIS, how a people comes of a kind of its own planet. No engine, no pictures.
//
// Takes the tree that Descent.h grew and the kind that Thought.h points at, the one that came to think or, where nobody did, the one that came nearest to it, and lets the same
// selection go on: the same genes, the same growth, the same judge, the same neighbours who eat with it and hunt it. Two things are new, and both are counted, not drawn:
//
//   things in hand   a limb that can hold (Thought.h: hold) and is not needed for standing takes a hard edge to hard food and to prey. A mouth need not be hard any more for what the
//                    hand has opened, and what is hunted is cut with the strength of the arm. Only as much of it counts as outlives its finder (Thought.h: lost).
//   wits             a brain as large as Thought.h finds best for such a body in such a place. What it costs is counted by Descent.h, what it brings, share^A (1 - share / purse), comes as food:
//                    whoever plans finds more of it.
//
// So a body with free limbs is worth more than one without, a small mouth costs less than before, and a large brain pays if there is something to hold. What comes of it is not known
// beforehand: nothing here asks for two legs, a face, hair or a hand. The kind belongs to the planet and is the same for all who come there; the last stretch has luck of its own,
// so that every visitor meets another people of the same kin.
#include "City.h"
#include "Fire.h"
#include "Flesh.h"
#include "Kindred.h"
#include "Thought.h"

namespace aiverse::genesis::becoming {
using embryo::Genome; using embryo::Small; using descent::Trait; using soma::V;

/// What came of it. from: the kind in the tree; tried, kept: children; hands: chains of the limbs that hold and do not carry; lost: what of a find is gone in the next generation.
struct People { bool present=false, thinks=false; int from=-1, place=0; thought::No no=thought::No::nobody; Genome genome; Trait trait; soma::Kind kind; thought::Wit wit; soma::Body body; soma::Kind before; double worth=0, was=0, gained=0, kinWorth=0, brings=0; long tried=0, kept=0; std::vector<int> hands; };

/// GIVEN(stretch): the last stretch lasts as long as Thought.h gives a paw to become a hand, million years; it takes as many children as Descent.h tried for one kind in that time.
inline constexpr double kStretchMy=20;
inline long stretch(const descent::Descent& d, const soma::Tree& t) { return std::max(1L,std::lround(kStretchMy*double(d.tries)/std::max<double>(1,double(d.living.size()))/std::max(1.,t.ageMy))); }

/// GIVEN(reflex): with a hundredth of its power a brain keeps the body going and finds out nothing: from there on wits pay.
inline constexpr double kReflex=.01;

class Line {
public:
    Line(const descent::Descent& d, const thought::Place& p, thought::Pack how, int place, int self) : world_(d), place_(p), how_(how), where_(place), one_(d) {
        one_.gone.clear(); one_.living.resize(1); one_.numbers=1; left_.fill(1); base_=d.stock[std::size_t(place)]; for (const auto& k:d.living) if (k.place==place) { if (k.number!=self) { near_.push_back(k); continue; }
            // What its own forebears take is given back: they will be the ones who eat it.
            for (std::size_t f=0;f<std::size_t(descent::flesh);++f) if (const double gives=d.world.places[std::size_t(place)].gives[f];gives>0) base_[f]=std::min(1.,base_[f]+k.many*k.diet[f]*descent::eats(k.trait,int(f),base_[f])/gives); } }

    /// A body in its place with whatever it can do with things in its hands: ln of the grown children each leaves, as Descent.h counts them.
    struct Try { descent::Kin kin; soma::Kind kind; thought::Wit wit; double brings=0, prey=0, killed=0, worth=-99; };
    Try weigh(Genome g) {
        Try o; auto& k=o.kin; k.place=where_; k.number=0; k.parent=-1; k.many=1; const auto& at=world_.world.places[std::size_t(where_)]; { const embryo::Whole G(g); embryo::grow(g,G,body_); k.genome=g; k.trait=descent::judge(world_.world,at,body_,G); }
        meet(o); k.worth=eaten(o); if (k.worth<=-19) return o; one_.living[0]=k; o.kind=descent::tree(one_).kinds[0];
        // The brain follows what there is to think about, by Thought.h: the best share of its power is purse A / (1 + A). Where finds gather tools open the food and all help with the young.
        const double grip=thought::hold(o.kind); double A=thought::pays(o.kind,place_,thought::hard(o.kind,place_,grip),grip), purse=thought::kPurse; o.wit=thought::wit(o.kind,place_,purse*A/(1+A),grip,how_);
        if (o.wit.lost<thought::kGather) { A=thought::pays(o.kind,place_,std::max(.92,o.wit.hard),grip); purse*=thought::kShared; o.wit=thought::wit(o.kind,place_,purse*A/(1+A),grip,how_); o.wit.thinks=o.wit.lost<thought::kGather; }
        g.g[embryo::gBrain]=std::int8_t(std::clamp(int(std::lround(127*o.wit.brainKg/(.06*embryo::power(k.trait.kg,.75)))),1,127)); k.genome=g; k.trait=descent::judge(world_.world,at,body_,embryo::Whole(g)); o.kind.life.brainKg=k.trait.brainKg; o.kind.life.fieldW=k.trait.needW; o.kind.life.restW=k.trait.restW;
        o.brings=std::max(0.,A*dmath::log(std::max(o.wit.share,kReflex)/kReflex)+dmath::log(std::max(.05,1-o.wit.share/purse))); armed(k.trait,grip*(1-o.wit.lost),dmath::exp(o.brings)); meet(o); o.prey*=dmath::exp(o.brings); count(o); return o; }
    void count(Try& o) { o.kin.worth=eaten(o); o.worth=o.kin.worth; }
    /// Whoever does well grows in number until its food feeds each no better than it must: what it lives from goes down, the rest stays as the others left it.
    void settle(Try& o) {
        const auto at=[&](double many) { many_=many; for (std::size_t f=0;f<left_.size();++f) left_[f]=1/(1+many_*load_[f]); count(o); return o.kin.worth; };
        for (int round=0;round<6;++round) { const double top=std::max(1e-9,*std::max_element(o.kin.diet.begin(),o.kin.diet.end())); for (std::size_t f=0;f<left_.size();++f) load_[f]+=(round ? .5 : .2)*(o.kin.diet[f]/top-load_[f]);
            double lo=1e-6, hi=1e9; if (at(lo)<=0) continue; if (at(many_*1e6)>0) lo=1; for (int i=0;i<26;++i) { const double m=std::sqrt(lo*hi); (at(m)>0 ? lo : hi)=m; } at(lo); } }       // the last number at which it still holds its own

private:
    const descent::Descent& world_; thought::Place place_; thought::Pack how_; int where_; descent::Descent one_; Small body_; std::vector<descent::Kin> near_; std::array<double,descent::foods> left_{}, load_{}, base_{}; double many_=1;
    /// Whom it hunts and who hunts it, among those who live there now.
    void meet(Try& o) const { o.prey=o.killed=0; for (const auto& q:near_) { o.prey+=descent::hunts(o.kin.trait,q.trait)*q.many*q.trait.kg*descent::kFare[descent::flesh].joule; const double h=descent::hunts(q.trait,o.kin.trait); if (h>0) o.killed+=h*q.many*q.diet[descent::flesh]*q.full; } }
    double eaten(Try& o) { auto& s=one_.stock[std::size_t(where_)]; for (std::size_t f=0;f<s.size();++f) s[f]=base_[f]*left_[f]; return one_.leaves(o.kin.trait,where_,o.prey*left_[descent::flesh],o.killed,o.kin.diet,nullptr,nullptr); }
    /// edge: how much of the hand's work is done with a hard edge, 0..1. Stone is as hard as any tooth, so what goes through the hand asks nothing of the mouth.
    void armed(Trait& t, double edge, double finds) const {
        const double was=t.hardMouth, now=was+(1-was)*edge; double arms=0; for (int i=0;i<body_.limbCount;++i) if (!(t.steps>>i&1)) { const auto& l=body_.limbs[std::size_t(i)]; const auto& b=body_.bits[std::size_t(l.first)]; if (soma::len(b.a-body_.bits[0].a)<l.length) arms+=descent::kPull*b.muscle*embryo::kPi*b.w*b.h*.15; }
        t.bite+=arms*(now-was); for (int k=0;k<descent::flesh;++k) { const double hard=descent::kFare[k].tough; t.finds[std::size_t(k)]*=finds*(1-hard*(1-now))/(1-hard*(1-was)); } t.hardMouth=now; }
};

/// Which branch came to think is history: had it begun again, another might have. Of the living kinds each has a chance by the square of how much its young take over from their elders
/// (GIVEN(branch)), and where some do think, only those. who: the luck of a visitor; 0: no luck, the one that Thought.h finds.
inline thought::Mind branch(const soma::Tree& tree, const thought::Place& place, std::uint64_t who) {
    auto first=thought::find(tree,place); if (!who || first.kind<0) return first; auto one=tree; for (auto& k:one.kinds) k.alive=false; std::vector<std::pair<double,thought::Mind>> all; double sum=0; bool some=first.present;
    for (std::size_t i=0;i<tree.kinds.size();++i) { if (!tree.kinds[i].alive) continue; one.kinds[i].alive=true; auto m=thought::find(one,place); one.kinds[i].alive=false; if (m.kind!=int(i) || m.present!=some) continue; const double w=m.wit.taught*m.wit.taught; sum+=w; all.push_back({w,std::move(m)}); }
    embryo::Dice dice(who^0x6272616e6368ull); double at=dice.roll()*sum; for (auto& [w,m]:all) if ((at-=w)<=0) return m; return first; }

/// who: the luck of this visitor. mind: what thought::find() said of the tree of `d`.
inline People people(const descent::Descent& d, const soma::Tree& tree, const thought::Mind& mind, const thought::Place& place, std::uint64_t who, long children=0) {
    People o; if (mind.kind<0 || std::size_t(mind.kind)>=tree.kinds.size()) return o; o.from=tree.kinds[std::size_t(mind.kind)].number; const auto* kin=descent::kin(d,o.from); if (!kin) return o;
    auto how=thought::Pack::loose; for (int i:mind.line) { const auto r=tree.kinds[std::size_t(i)].realm; if (r==soma::Realm::air) how=thought::Pack::closest; else if (how==thought::Pack::loose && (r==soma::Realm::crowns || r==soma::Realm::bed)) how=thought::Pack::close; }
    o.no=mind.no; o.place=kin->place; auto line=std::make_unique<Line>(d,place,how,o.place,o.from); embryo::Dice dice(who^0x6265636f6d696e67ull);
    auto best=line->weigh(kin->genome); line->settle(best); o.was=best.worth; o.before=best.kind; if (best.worth<=-19) return o;
    // Whoever eats otherwise or is five times as heavy is another kind, by the measure of Descent.h, and not this people.
    const auto start=best.kin; const auto akin=[&](const descent::Kin& k) { double ab=0, a=0, b=0; for (std::size_t f=0;f<k.diet.size();++f) { ab+=k.diet[f]*start.diet[f]; a+=k.diet[f]*k.diet[f]; b+=start.diet[f]*start.diet[f]; } return ab>=.7*std::sqrt(a*b) && std::fabs(dmath::log(k.trait.kg/start.trait.kg))<=1.6; };
    if (children<=0) children=stretch(d,tree); for (long i=0;i<children;++i) { const auto g=embryo::child(best.kin.genome,dice); const double luck=.002*dice.roll(); if (g==best.kin.genome) continue; ++o.tried; auto t=line->weigh(g); if (t.worth>best.worth-luck && akin(t.kin)) { o.gained+=t.worth-best.worth; best=std::move(t); line->settle(best); ++o.kept; } }
    o.present=best.worth>-19; o.genome=best.kin.genome; o.trait=best.kin.trait; o.kind=best.kind; o.wit=best.wit; o.thinks=o.wit.thinks; o.worth=best.worth; o.kinWorth=best.kin.worth; o.brings=best.brings; for (const auto& l:o.kind.limbs) if (thought::spares(o.kind,l) && (l.tips>1 || l.bends) && thought::strength(o.kind,l)>.5) o.hands.push_back(l.chain);
    o.body=descent::body(d.world,o.place,o.genome); o.body.species=o.from; o.body.parent=o.from; return o; }

// ---- What the rest of the engine asks of a people, read off the body and its days --------------------------------------------------------------------------
/// How hard its hands hold together, N.
inline double grips(const People& p) { double n=0; for (const auto& l:p.kind.limbs) if (std::find(p.hands.begin(),p.hands.end(),l.chain)!=p.hands.end()) n+=l.grip; return n; }
/// What it eats a day, kg: its days cost so many joules, and its gut keeps its share of what each food holds.
inline double foodKgDay(const People& p) { double per=0; for (std::size_t f=0;f<p.kind.life.diet.size() && f<std::size_t(descent::foods);++f) per+=p.kind.life.diet[f]*descent::kFare[f].joule*p.trait.keeps[f]; return per>0 ? p.kind.life.fieldW*86400/per : 0; }
/// What it carries far, kg: what its hands can hold and its legs can bear besides itself; GIVEN(load): never more than its own weight, for then a way costs twice as much.
inline double loadKg(const People& p, double g) { const double legs=p.trait.stands ? p.kind.mass*(.45/std::max(p.trait.load,.05)-1) : .2*p.kind.mass, hands=p.hands.empty() ? .1*p.kind.mass : grips(p)/g; return std::max(0.,std::min({legs,hands,p.kind.mass})); }

/// For Nation.h, Choice.h and whoever else takes a Kindred.h Traits. Nothing is drawn by lot here.
inline kindred::Traits traits(const People& p, const biome::Planet& planet, const descent::World& world, std::uint64_t seed) {
    kindred::Traits t; t.present=p.present; t.seed=seed; if (!p.present) return t; const auto& e=planet.env; const auto& place=world.places[std::size_t(p.place)]; const auto& life=p.kind.life; const double g=world.g;
    t.no=kindred::No::none; t.gravity=g/9.80665; t.warmC=double(e.temperature_C); t.heightM=p.body.height; t.massKg=p.kind.mass; t.headM=soma::len(p.body.rods[0].b-p.body.rods[0].a); t.girth=std::sqrt(t.massKg/66/std::pow(t.heightM/1.72,3)); t.fingers=0; double far=0;
    for (const auto& l:p.kind.limbs) if (std::find(p.hands.begin(),p.hands.end(),l.chain)!=p.hands.end()) { t.fingers=std::max(t.fingers,l.tips); far=std::max(far,l.length); } t.limbs=far/(.44*t.heightM);
    double hair=0; for (const auto& c:p.body.coats) if (c.cover==soma::Cover::fur || c.cover==soma::Cover::feathers) hair=std::max(hair,c.length); t.fur=std::min(1.,hair/.03); t.dark=std::clamp(1-(.21*p.body.colour[0]+.72*p.body.colour[1]+.07*p.body.colour[2])/.5,0.,1.); t.bigEyes=p.kind.pupil/.012; t.snout=0; t.longEars=0;
    t.warmBlooded=life.warm>.5; t.food=p.kind.meat>.6 ? kindred::Food::meat : p.kind.meat<.1 ? kindred::Food::plants : kindred::Food::mixed; t.fire=!descent::wet(place.realm) && fire::lights(e.oxygen_permille,double(e.pressure_Pa)); t.settled=p.thinks; t.stage=p.thinks ? sapience::Stage::settler : sapience::Stage::wild;
    t.band=std::max(2,int(std::lround(p.wit.group))); t.lifeYears=p.wit.spanY; t.grownYears=p.wit.grownY; t.foodKgDay=foodKgDay(p); t.loadKg=loadKg(p,g); t.walkMps=std::max(p.trait.walk,.01);
    // GIVEN(clothes): they bear the worst day of their home and twenty degrees below it in what they wear, five above it.
    t.coldC=place.C-place.year-place.day-20; t.hotC=place.C+place.year+place.day+5; t.forebear=place.name; return t; }

/// For City.h: a town of theirs.
inline city::Body town(const People& p, const biome::Planet& planet, const descent::World& world, std::uint64_t seed) {
    city::Body b; const auto& e=planet.env; const auto r=world.places[std::size_t(p.place)].realm; b.home=descent::wet(r) ? city::Body::seabed : p.trait.fly>0 ? city::Body::air : r==soma::Realm::shore ? city::Body::shore : city::Body::land; b.heightM=p.body.height; b.kg=p.kind.mass; b.gravityG=world.g/9.80665; b.warmC=double(e.temperature_C); b.airPa=double(e.pressure_Pa); b.oxygen=double(e.oxygen_permille)/1000;
    b.light=double(e.light_permille)/1000; b.legs=p.trait.stands ? p.trait.feet : 0; b.still=p.trait.go<1e-3; b.rainMm=double(e.rain_mm); b.seed=seed; return b; }

} // namespace aiverse::genesis::becoming
