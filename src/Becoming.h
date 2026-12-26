#pragma once
// GENESIS, how a people comes of a kind of its own planet. No engine, no pictures.
//
// Takes the tree that Descent.h grew and the kind that Thought.h points at, the one that came to think or, where nobody did, the one that came nearest to it, and lets the same
// selection go on: the same genes, the same growth, the same judge, the same neighbours who eat with it and hunt it. Two things are new, and both are counted, not drawn:
//
//   things in hand   a limb that can hold (Thought.h: hold) and is not needed for standing takes a hard edge to hard food and to prey. A mouth need not be hard any more for what the
//                    hand has opened, and what is hunted is cut with the strength of the arm. Only as much of it counts as outlives its finder (Thought.h: lost).
//   wits             what a brain brings and what it costs in young, by the law of Thought.h: r falls by share / purse and pays by A ln(share).
//
// So a body with free limbs is worth more than one without, a small mouth costs less than before, and a large brain pays if there is something to hold. What comes of it is not known
// beforehand: nothing here asks for two legs, a face, hair or a hand. The kind belongs to the planet and is the same for all who come there; the last stretch has luck of its own,
// so that every visitor meets another people of the same kin.
#include "Flesh.h"
#include "Thought.h"

namespace aiverse::genesis::becoming {
using embryo::Genome; using embryo::Small; using descent::Trait; using soma::V;

/// What came of it. from: the kind in the tree; tried, kept: children; hands: chains of the limbs that hold and do not carry; lost: what of a find is gone in the next generation.
struct People { bool present=false, thinks=false; int from=-1, place=0; thought::No no=thought::No::nobody; Genome genome; Trait trait; soma::Kind kind; thought::Wit wit; soma::Body body; soma::Kind before; double worth=0, was=0, gained=0, kinWorth=0; long tried=0, kept=0; std::vector<int> hands; };

/// GIVEN(stretch): how many children the last stretch takes; by the years since the first tool.
inline constexpr long kStretch=8000;

/// GIVEN(reflex): with less than a hundredth of its power a brain keeps the body going and finds out nothing: from there on wits pay.
inline constexpr double kReflex=.01;

class Line {
public:
    Line(const descent::Descent& d, const thought::Place& p, thought::Pack how, int place, int self) : world_(d), place_(p), how_(how), where_(place), one_(d) {
        one_.gone.clear(); one_.living.resize(1); one_.numbers=1; left_.fill(1); base_=d.stock[std::size_t(place)]; for (const auto& k:d.living) if (k.place==place && k.number!=self) near_.push_back(k); }

    /// A body in its place with whatever it can do with things in its hands: ln of the grown children each leaves, as Descent.h counts them, and what wits add.
    struct Try { descent::Kin kin; soma::Kind kind; thought::Wit wit; double wits=-99, prey=0, killed=0, worth=-99; };
    Try weigh(const Genome& g) {
        Try o; auto& k=o.kin; k.genome=g; k.place=where_; k.number=0; k.parent=-1; k.many=1; const embryo::Whole G(g); embryo::grow(g,G,body_); k.trait=descent::judge(world_.world,world_.world.places[std::size_t(where_)],body_,G);
        meet(o); k.worth=eaten(o); if (k.worth<=-19) return o; one_.living[0]=k; o.kind=descent::tree(one_).kinds[0];
        const double share=thought::brainW(k.trait.brainKg,thought::quick(o.kind,place_))/thought::rest(o.kind,place_), grip=thought::hold(o.kind); if (share<=0) return o; o.wit=thought::wit(o.kind,place_,share,grip,how_);
        const double learnt=1-o.wit.lost, purse=thought::kPurse*(1+(thought::kShared-1)*learnt); if (share>=.98*purse) return o; armed(k.trait,grip*learnt); meet(o);
        o.wits=dmath::log(1-share/purse)+thought::pays(o.kind,place_,o.wit.hard,grip)*dmath::log(share/kReflex); count(o); return o; }
    void count(Try& o) { o.kin.worth=eaten(o); o.worth=o.kin.worth<=-19 || o.wits<=-99 ? -99 : o.kin.worth+o.wits; }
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
    void armed(Trait& t, double edge) const {
        const double was=t.hardMouth, now=was+(1-was)*edge; double arms=0; for (int i=0;i<body_.limbCount;++i) if (!(t.steps>>i&1)) { const auto& l=body_.limbs[std::size_t(i)]; const auto& b=body_.bits[std::size_t(l.first)]; if (soma::len(b.a-body_.bits[0].a)<l.length) arms+=descent::kPull*b.muscle*embryo::kPi*b.w*b.h*.15; }
        t.bite+=arms*(now-was); for (int k=0;k<descent::flesh;++k) { const double hard=descent::kFare[k].tough; t.finds[std::size_t(k)]*=(1-hard*(1-now))/(1-hard*(1-was)); } t.hardMouth=now; }
};

/// who: the luck of this visitor. mind: what thought::find() said of the tree of `d`.
inline People people(const descent::Descent& d, const soma::Tree& tree, const thought::Mind& mind, const thought::Place& place, std::uint64_t who, long stretch=kStretch) {
    People o; if (mind.kind<0 || std::size_t(mind.kind)>=tree.kinds.size()) return o; o.from=tree.kinds[std::size_t(mind.kind)].number; const auto* kin=descent::kin(d,o.from); if (!kin) return o;
    auto how=thought::Pack::loose; for (int i:mind.line) { const auto r=tree.kinds[std::size_t(i)].realm; if (r==soma::Realm::air) how=thought::Pack::closest; else if (how==thought::Pack::loose && (r==soma::Realm::crowns || r==soma::Realm::bed)) how=thought::Pack::close; }
    o.thinks=mind.present; o.no=mind.no; o.place=kin->place; auto line=std::make_unique<Line>(d,place,how,o.place,o.from); embryo::Dice dice(who^0x6265636f6d696e67ull);
    // Descent.h knows brains only as better noses; the forebear starts with the one that Thought.h reckoned for it.
    Genome first=kin->genome; { const double all=.06*embryo::power(kin->trait.kg,.75); first.g[embryo::gBrain]=std::int8_t(std::clamp(int(std::lround(127*std::max(mind.wit.brainKg,kin->trait.brainKg)/all)),1,127)); }
    auto best=line->weigh(first); line->settle(best); o.was=best.worth; o.before=best.kind; if (best.worth<=-19) return o;
    // Whoever eats otherwise or is five times as heavy is another kind, by the measure of Descent.h, and not this people.
    const auto start=best.kin; const auto akin=[&](const descent::Kin& k) { double ab=0, a=0, b=0; for (std::size_t f=0;f<k.diet.size();++f) { ab+=k.diet[f]*start.diet[f]; a+=k.diet[f]*k.diet[f]; b+=start.diet[f]*start.diet[f]; } return ab>=.7*std::sqrt(a*b) && std::fabs(dmath::log(k.trait.kg/start.trait.kg))<=1.6; };
    for (long i=0;i<stretch;++i) { const auto g=embryo::child(best.kin.genome,dice); const double luck=.002*dice.roll(); if (g==best.kin.genome) continue; ++o.tried; auto t=line->weigh(g); if (t.worth>best.worth-luck && akin(t.kin)) { o.gained+=t.worth-best.worth; best=std::move(t); line->settle(best); ++o.kept; } }
    o.present=best.worth>-19; o.genome=best.kin.genome; o.trait=best.kin.trait; o.kind=best.kind; o.wit=best.wit; o.worth=best.worth; o.kinWorth=best.kin.worth; for (const auto& l:o.kind.limbs) if (!l.bears && (l.tips>1 || l.bends) && thought::strength(o.kind,l)>.5) o.hands.push_back(l.chain);
    o.body=descent::body(d.world,o.place,o.genome); o.body.species=o.from; o.body.parent=o.from; return o; }

} // namespace aiverse::genesis::becoming
