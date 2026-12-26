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
//   working limbs    a limb that cannot fold brings nothing near, a leg without a knee costs more to swing, eyes guide the hand, roots do not grow through each other, and what does no work is lost
//                    as soon as losing it costs nothing. A branch that loses its hands comes to no people: then it was another branch, or nobody.
//
// So a body with free limbs is worth more than one without, a small mouth costs less than before, and a large brain pays if there is something to hold. What comes of it is not known
// beforehand: nothing here asks for two legs, a face, hair or a hand. The kind belongs to the planet and is the same for all who come there; the last stretch has luck of its own,
// so that every visitor meets another people of the same kin.
#include "City.h"
#include "Fire.h"
#include "Flesh.h"
#include "Kindred.h"
#include "SkeletonLimbs.h"
#include "SkeletonTrunk.h"
#include "Face.h"
#include "SkeletonSoma.h"
#include "Thought.h"

namespace aiverse::genesis::becoming {
using embryo::Genome; using embryo::Small; using descent::Trait; using soma::V;

/// What came of it. from: the kind in the tree; tried, kept: children; hands: chains of the limbs that hold and do not carry; lost: what of a find is gone in the next generation.
struct People { descent::Kin kin; bool present=false, thinks=false; int from=-1, place=0; thought::No no=thought::No::nobody; Genome genome; Trait trait; soma::Kind kind; thought::Wit wit; soma::Body body; soma::Kind before; double worth=0, was=0, gained=0, kinWorth=0, brings=0; long tried=0, kept=0; std::vector<int> hands; double skull=0; };      // skull: m, 0: a mouth without a jaw (Face.h)

/// GIVEN(stretch): so many children are tried on the last stretch. Descent.h tries some fifty for one kind in the twenty million years that Thought.h gives a paw to become a hand, and leaves its
/// kinds half done; twice twelve thousand give 21 of 34 peoples less than a twentieth more, twice three thousand only 16. Counted by how much more they leave behind, not by what they came to look like.
inline constexpr long kStretch=12000;

/// GIVEN(hand): whoever holds half as well as a hand can work with things.
inline constexpr double kHand=.5;
/// GIVEN(least): who learns to work with things has at least three times the bark of a rat's brain, 1e8 neurons; crows and capuchins, who do, have ten times that. Below it nobody is called a people.
inline constexpr double kLeastBark=1e8;
/// What a brain of kLeastBark neurons burns, W: wits are counted from there. How well beasts solve what is new to them goes with the size of the whole brain and not with its share of the body (Deaner et al. 2007;
/// MacLean et al. 2014, 36 species): so a mouse that is all brain is no wiser than an ape. Were wits counted by the share, every people would shrink to a kilogram, for then the small get them for nothing and breed faster.
inline double leastW(thought::Pack how, double warm) {
    double lo=1e-6, hi=10; for (int i=0;i<60;++i) { const double m=std::sqrt(lo*hi); (thought::barkOf(m,how)<kLeastBark ? lo : hi)=m; } return thought::brainW(hi,warm); }

/// GIVEN(dying): whoever leaves fewer than one grown child for three is dying out, and out of it nobody comes.
inline constexpr double kDying=-1.1;

class Line {
public:
    Line(const descent::Descent& d, const thought::Place& p, thought::Pack how, int place, int self) : world_(d), place_(p), how_(how), where_(place), one_(d) {
        one_.gone.clear(); one_.living.resize(1); one_.numbers=1; left_.fill(1); base_=d.stock[std::size_t(place)]; for (const auto& k:d.living) if (k.place==place) { if (k.number!=self) { near_.push_back(k); continue; }
            // What its own forebears take is given back: they will be the ones who eat it.
            for (std::size_t f=0;f<std::size_t(descent::flesh);++f) if (const double gives=d.world.places[std::size_t(place)].gives[f];gives>0) base_[f]=std::min(1.,base_[f]+k.many*(k.diet[f]*descent::eats(k.trait,int(f),base_[f])+k.brood[f]*base_[f])/gives); } }

    /// A body in its place with whatever it can do with things in its hands: ln of the grown children each leaves, as Descent.h counts them.
    struct Try { Genome grown{}; double holds=0; int parts=0; double crowd=0; int idle=0; descent::Kin kin; soma::Kind kind; thought::Wit wit; double brings=0, prey=0, killed=0, worth=-99; descent::Ages less{}, lost{}; };
    Try weigh(Genome g) {
        Try o; auto& k=o.kin; k.place=where_; k.number=0; k.parent=-1; k.many=1; { embryo::grow(g,embryo::Whole(g),body_); k.genome=g; k.trait=judged(g); }
        meet(o); k.worth=eaten(o); if (k.worth<=-19) return o; one_.living[0]=k; o.kind=descent::tree(one_).kinds[0];
        // The brain follows what there is to think about, by Thought.h: the best share of its power is purse A / (1 + A). Where finds gather tools open the food and all help with the young.
        const double grip=deft(o.kind); o.holds=deft(o.kind,false); o.parts=body_.n; o.crowd=crowd(); o.idle=idle(o.kind,k.trait); double A=thought::pays(o.kind,place_,thought::hard(o.kind,place_,grip),grip), purse=thought::kPurse; o.wit=thought::wit(o.kind,place_,purse*A/(1+A),grip,how_);
        if (o.wit.lost<thought::kGather) { A=thought::pays(o.kind,place_,std::max(.92,o.wit.hard),grip); purse*=thought::kShared; o.wit=thought::wit(o.kind,place_,purse*A/(1+A),grip,how_); o.wit.thinks=o.wit.lost<thought::kGather; }
        // A brain that the beast already grew, because Descent.h found it worth its keep for other things, is not thrown away: it thinks as well, and what it burns is paid for there. Only what thinking adds to it is paid for here.
        double paid=0; if (const double had=k.trait.brainKg;had>o.wit.brainKg && o.wit.share>0) { paid=thought::brainW(had,thought::quick(o.kind,place_))*o.wit.share/o.wit.brainW; o.wit=thought::wit(o.kind,place_,paid,grip,how_); if (o.wit.lost<thought::kGather) { A=thought::pays(o.kind,place_,std::max(.92,o.wit.hard),grip); purse=thought::kPurse*thought::kShared; const double best=purse*A/(1+A); if (best>paid) o.wit=thought::wit(o.kind,place_,best,grip,how_); o.wit.thinks=o.wit.lost<thought::kGather; } }
        const Genome own=g; if (o.wit.brainKg>k.trait.brainKg) g.g[embryo::gBrain]=std::int8_t(std::clamp(int(std::lround(127*o.wit.brainKg/(.06*embryo::power(k.trait.kg,.75)))),1,127)); k.genome=own; o.grown=g; k.trait=judged(g); o.kind.life.brainKg=k.trait.brainKg; o.kind.life.fieldW=k.trait.needW; o.kind.life.restW=k.trait.restW;
        const double least=leastW(how_,thought::quick(o.kind,place_)); o.brings=std::max(0.,A*dmath::log(std::max(o.wit.brainW,least)/least)+dmath::log(std::max(.05,1-std::max(0.,o.wit.share-paid)/purse))); armed(k.trait,grip*(1-o.wit.lost),dmath::exp(o.brings)); meet(o); o.prey*=dmath::exp(o.brings); for (auto& x:o.less) x*=dmath::exp(o.brings); count(o); return o; }
    /// Whether it lives by what has to be found out about, judged by what it really eats: who holds and has a large brain, but grazes, has nothing to teach its young. As much brain counts as such food pays for once tools and help are there.
    bool finds(const soma::Kind& k, double grip) const { const double A=thought::pays(k,place_,thought::hard(k,place_,grip),grip); return thought::wit(k,place_,thought::kPurse*thought::kShared*A/(1+A),grip,how_).lost<thought::kGather; }
    /// Descent.h judges it, and one thing more. GIVEN(stiff): legs without a knee cannot be drawn up as they swing, so a way costs up to a quarter more, by the share of such legs; by people who walk with a knee in plaster.
    Trait judged(const Genome& g) {
        Trait t=descent::judge(world_.world,world_.world.places[std::size_t(where_)],body_,embryo::Whole(g)); int legs=0, stiff=0; for (int i=0;i<body_.limbCount;++i) if (t.steps>>i&1) { ++legs; stiff+=!folds(i); } if (t.stands && legs) t.needW+=.25*stiff/legs*t.cost*t.kg*t.go; return t; }
    /// Whether a limb has a joint on its way, or bends all along.
    bool folds(int i) const { const auto& l=body_.limbs[std::size_t(i)]; return l.links>1 || body_.bits[std::size_t(l.first)].q<=.01; }
    /// Whether an eye looks to where the limb works: ahead of its root and a little below (rested()).
    bool sees(int i) const {
        const auto& l=body_.limbs[std::size_t(i)]; const auto& root=body_.bits[std::size_t(l.first)]; const auto& seat=body_.bits[std::size_t(l.row)]; V ahead=body_.bits[0].way*-1; ahead.y=0; ahead=soma::len(ahead)<.2 ? V{0,0,1} : soma::unit(ahead); V out=root.a-(seat.a+seat.b)*.5; out.y=0; out=soma::len(out)<1e-9 ? ahead : soma::unit(out); const V work=root.a+soma::unit(out*.5+ahead*.6+V{0,-.35,0})*(.72*l.length);
        for (int k=0;k<body_.eyeCount;++k) { const auto& e=body_.eyes[std::size_t(k)]; const auto& b=body_.bits[std::size_t(e.row)]; const V n=soma::unit(b.up*(dmath::cos(e.angle)*b.h)+b.side*(dmath::sin(e.angle)*b.w)+ahead*(.3*descent::detail::radius(b))), at=(b.a+b.b)*.5+n*descent::detail::radius(b); if (soma::dot(work-at,n)>0) return true; } return false; }
    /// Limbs that neither carry nor hold. GIVEN(idle): each costs a hundredth of the children, for what only hangs is caught, bitten and torn.
    int idle(const soma::Kind& k, const Trait& t) const { int n=0; for (std::size_t i=0;i<k.limbs.size() && int(i)<body_.limbCount;++i) n+=!(t.steps>>i&1) && body_.bits[std::size_t(body_.limbs[i].first)].sheet<=0 && (far(int(i))<.4 || thought::strength(k,k.limbs[i])<.5); return n; }
    /// Two limbs cannot grow out of one place: how much their roots run into each other, in roots. GIVEN(crowd): a root wholly inside another costs three tenths of the children, for neither swings freely.
    double crowd() const {
        double all=0; for (int i=0;i<body_.limbCount;++i) for (int j=0;j<i;++j) { const auto &a=body_.bits[std::size_t(body_.limbs[std::size_t(i)].first)], &b=body_.bits[std::size_t(body_.limbs[std::size_t(j)].first)]; const double r=descent::detail::radius(a)+descent::detail::radius(b), far=soma::len(a.a-b.a); if (far<r) all+=(r-far)/r; } return all; }
    /// Whether a limb gets to the mouth and past the body it grows from, 0..1: a stub grasps what is under it and no more.
    double far(int i) const { const auto& l=body_.limbs[std::size_t(i)]; const auto& root=body_.bits[std::size_t(l.first)]; return std::min(1.,l.length/std::max(soma::len(root.a-body_.bits[0].a),2*descent::detail::radius(body_.bits[std::size_t(l.row)]))); }
    /// Whether its root holds a thing out at the full length of the limb, 0..1: the muscle there against the weight of the limb and of what is in the hand, as Descent.h asks it for the limb alone.
    /// GIVEN(heft): a twentieth of its own weight, what an axe or a full bowl is to us.
    double heft(int i, double kg) const {
        const auto& l=body_.limbs[std::size_t(i)]; const auto& b=body_.bits[std::size_t(l.first)]; double own=0; for (int j=0;j<l.links+l.ends;++j) { const auto& q=body_.bits[std::size_t(l.first+j)]; const V d=(q.a+q.b)*.5-b.a; own+=q.kg*std::min(l.length,soma::len(d)); }
        return std::min(1.,descent::kPull*b.muscle*embryo::kPi*b.w*b.h*.25*.7*descent::detail::radius(b)/std::max(1e-30,world_.world.g*(own+.05*kg*l.length))); }
    /// How well it works with its best limb: Thought.h's hold, of which half is left to one that cannot fold (what it holds it cannot bring near, only swing about) and half to who does not see what it does. GIVEN(deft): the halves. A limb alone does half of what two do (Thought.h, both).
    double deft(const soma::Kind& k, bool lifts=true) const {
        double best=0; auto one=k; for (std::size_t i=0;i<k.limbs.size() && int(i)<body_.limbCount;++i) { if (!thought::spares(k,k.limbs[i])) continue; one=k; for (std::size_t j=0;j<one.limbs.size();++j) if (j!=i) { one.limbs[j].tips=1; one.limbs[j].bends=false; } best=std::max(best,thought::hold(one)*(folds(int(i)) ? 1 : .5)*far(int(i))*(sees(int(i)) ? 1 : .5)*(lifts ? .5+.5*heft(int(i),k.mass) : 1)); } return best*thought::both(k); }
    void count(Try& o) { o.kin.worth=eaten(o); o.worth=o.kin.worth-.3*o.crowd-.01*o.idle; }
    /// Whoever does well grows in number until its food feeds each no better than it must: what it lives from goes down, the rest stays as the others left it.
    void settle(Try& o) {
        const auto at=[&](double many) { many_=many; for (std::size_t f=0;f<left_.size();++f) left_[f]=1/(1+many_*load_[f]); count(o); return o.kin.worth; };
        for (int round=0;round<6;++round) { const double top=std::max(1e-9,*std::max_element(o.kin.diet.begin(),o.kin.diet.end())); for (std::size_t f=0;f<left_.size();++f) load_[f]+=(round ? .5 : .2)*(o.kin.diet[f]/top-load_[f]);
            double lo=1e-6, hi=1e9; if (at(lo)<=0) continue; if (at(many_*1e6)>0) lo=1; for (int i=0;i<26;++i) { const double m=std::sqrt(lo*hi); (at(m)>0 ? lo : hi)=m; } at(lo); } }       // the last number at which it still holds its own

private:
    const descent::Descent& world_; thought::Place place_; thought::Pack how_; int where_; descent::Descent one_; Small body_; std::vector<descent::Kin> near_; std::array<double,descent::foods> left_{}, load_{}, base_{}; double many_=1;
    /// Whom it hunts and who hunts it, among those who live there now.
    void meet(Try& o) const {
        o.prey=o.killed=0; o.less.fill(0); o.lost.fill(0); const auto& t=o.kin.trait; const descent::Brood kids(t); const descent::Prey own(t); const auto finds=[&](const descent::Prey& b, double joules) { const double meets=descent::hunts(t,b); if (meets<=0) return; o.prey+=meets*joules; for (std::size_t a=0;a<o.less.size();++a) o.less[a]+=descent::takes(t,kids.at[a].kg,b,meets)*joules; };
        for (const auto& q:near_) { if (const double by=q.many*q.hunt;by>1e-12) { o.killed+=descent::hunts(q.trait,own)*by; for (std::size_t a=0;a<o.lost.size();++a) o.lost[a]+=descent::hunts(q.trait,kids.at[a])*by; }
            for (std::size_t a=0;a<o.less.size();++a) if (q.young[a]>0) finds(q.small.at[a],q.many*q.young[a]*descent::kFare[descent::flesh].joule); finds(q.grown,q.many*q.trait.kg*descent::kFare[descent::flesh].joule); } }
    double eaten(Try& o) { auto& s=one_.stock[std::size_t(where_)]; for (std::size_t f=0;f<s.size();++f) s[f]=base_[f]*left_[f]; auto less=o.less; for (auto& x:less) x*=left_[descent::flesh]; return one_.leaves(o.kin.trait,where_,o.prey*left_[descent::flesh],less,o.killed,o.lost,o.kin.diet,nullptr,nullptr); }
    /// edge: how much of the hand's work is done with a hard edge, 0..1. Stone is as hard as any tooth, so what goes through the hand asks nothing of the mouth.
    void armed(Trait& t, double edge, double finds) const {
        const double was=t.hardMouth, now=was+(1-was)*edge; double arms=0; for (int i=0;i<body_.limbCount;++i) if (!(t.steps>>i&1)) { const auto& l=body_.limbs[std::size_t(i)]; const auto& b=body_.bits[std::size_t(l.first)]; if (soma::len(b.a-body_.bits[0].a)<l.length) arms+=descent::kPull*b.muscle*embryo::kPi*b.w*b.h*.15; }
        t.bite+=arms*(now-was); for (int k=0;k<descent::flesh;++k) { const double hard=descent::kFare[k].tough; t.finds[std::size_t(k)]*=finds*(1-hard*(1-now))/(1-hard*(1-was)); } t.hardMouth=now; }
};

namespace detail {
/// Takes rods away, and with them all that was fixed to them; every number that names a rod is put right. Who has a parent that goes must go too. Returns the new number of every old rod, -1: gone.
template<class Gone> std::vector<int> cut(soma::Body& b, Gone gone) {
    const int n=int(b.rods.size()); std::vector<int> to(std::size_t(n),-1); std::vector<soma::Rod> rods; std::vector<soma::Coat> coats; std::vector<char> out(std::size_t(n),0); for (int i=0;i<n;++i) out[std::size_t(i)]=gone(i);
    for (int i=0;i<n;++i) { if (out[std::size_t(i)]) { b.mass-=b.rods[std::size_t(i)].mass; continue; } to[std::size_t(i)]=int(rods.size()); rods.push_back(b.rods[std::size_t(i)]); coats.push_back(b.coats[std::size_t(i)]); }
    for (auto& r:rods) { if (r.parent>=0) r.parent=to[std::size_t(r.parent)]; if (r.twin>=0) r.twin=to[std::size_t(r.twin)]; } b.rods=std::move(rods); b.coats=std::move(coats); const auto at=[&](int i) { return i<0 ? -1 : to[std::size_t(i)]; };
    std::erase_if(b.muscles,[&](const soma::Muscle& m) { return at(m.from)<0 || at(m.to)<0 || at(m.joint)<0; }); for (auto& m:b.muscles) { m.from=at(m.from); m.to=at(m.to); m.joint=at(m.joint); } std::erase_if(b.senses,[&](const soma::Sense& q) { return at(q.rod)<0; }); for (auto& q:b.senses) q.rod=at(q.rod); std::erase_if(b.ground,[&](const soma::Touch& q) { return at(q.rod)<0; }); for (auto& q:b.ground) q.rod=at(q.rod); for (auto& w:b.membranes) for (int& i:w.rods) i=std::max(0,at(i)); return to; }
/// Takes the ends of one limb away and gives it `e.digits` others; every number that names a rod is put right. pull: N, what closes the hand.
/// flat: not a hand but a foot; its digits lie on the ground like a fan, the middle one that way.
inline void refit(soma::Body& b, int last, const skeleton::End& e, double pull, const V* flat=nullptr) {
    using soma::unit; using soma::cross; int lost=0; const auto gone=[&](int i) { return b.rods[std::size_t(i)].parent==last && b.rods[std::size_t(i)].order==2; }; for (int i=0;i<int(b.rods.size());++i) lost+=gone(i); if (int(b.rods.size())-lost+e.digits>soma::kMostRods) return;
    soma::Coat coat=b.coats[std::size_t(last)]; if (coat.cover==soma::Cover::fur || coat.cover==soma::Cover::feathers) coat.length*=.2; const auto to=cut(b,gone);
    const int seat=to[std::size_t(last)]; const soma::Rod palm=b.rods[std::size_t(seat)]; const V way=unit(palm.b-palm.a); const double r=e.thick, L=std::max(e.reach,3*r), wide=std::max(.3*r,std::min(palm.wideB,palm.highB)-.5*r);
    for (int k=0;k<e.digits;++k) {      // round the end, for whatever closes from all sides holds a thing of any shape
        const double a=2*soma::kPi*(k+.5)/e.digits; V out=palm.side*dmath::cos(a)+palm.up*dmath::sin(a), dir=unit(way+out*.55); soma::Rod d; d.parent=seat; d.at=1; d.a=palm.b+out*wide-way*(.5*r);
        if (flat) { const double q=e.digits>1 ? (k/(e.digits-1.)-.5)*std::min(4.5,.45*e.digits) : 0; const V side=cross({0,1,0},*flat); dir=*flat*dmath::cos(q)+side*dmath::sin(q); out={0,1,0}; d.a=palm.b+dir*(.3*wide); } d.b=d.a+dir*L; d.side=unit(cross(out,dir)); d.up=unit(cross(dir,d.side)); d.wideA=d.highA=r*1.05; d.wideB=d.highB=r*.75; d.chain=palm.chain; d.link=palm.link+1; d.order=2;
        const double all=skeleton::kFlesh*soma::kPi*r*r*.81*L, bone=e.hold==skeleton::Hold::shell ? .3 : .25; d.kg[soma::hard]=bone*all; d.kg[soma::muscle]=.25*all; d.kg[soma::soft]=(1-bone-.25)*all; for (double v:d.kg) d.mass+=v; d.centre=(d.a+d.b)*.5; d.inertia={d.mass*L*L/12,d.mass*L*L/12,d.mass*r*r/2}; d.shell=palm.shell; d.hardR=e.hold==skeleton::Hold::shell ? .95*r : .5*r; d.hardT=e.hold==skeleton::Hold::shell ? .2*r : .5*r;
        d.mineral=palm.mineral; d.stiff=palm.stiff; d.strong=palm.strong; d.dense=palm.dense; d.skin=std::min(palm.skin,.2*r); d.axis=d.side; d.low=-.4; d.high=1.5; d.swing=.3; const int i=int(b.rods.size()); if (flat) { const V m=(d.a+d.b)*.5; b.ground.push_back({i,{m.x,0,m.z},1.4*r*L,0}); } b.mass+=d.mass; b.rods.push_back(d); b.coats.push_back(coat);
        soma::Muscle m; m.from=seat; m.to=m.joint=i; m.start=palm.a+(palm.b-palm.a)*.3-out*(.4*wide); m.end=d.a+dir*(.2*L)-out*(.5*r); m.force=pull/e.digits; m.area=m.force/descent::kPull; const double far=soma::len(m.end-m.start); m.fibre=.4*far; m.tendon=far-m.fibre; m.tendonArea=m.force/3e7; m.kg=m.area*m.fibre*embryo::kMuscleKg; m.belly=std::sqrt(m.area/soma::kPi); m.lever=.8*r; m.sign=1; b.muscles.push_back(m); } }
}

/// Feet for legs that end in a stump: as many toes as the ground under them asks for (Skeleton.h: toes), ahead of the leg, or outwards where the body has no front to speak of.
inline void footed(People& p, double g, double dry) {
    auto& b=p.body; if (p.kind.realm==soma::Realm::open || !p.trait.stands) return; std::vector<int> legs; for (const auto& t:b.ground) { const auto& r=b.rods[std::size_t(t.rod)]; if (r.order==1) legs.push_back(r.chain); } std::sort(legs.begin(),legs.end()); legs.erase(std::unique(legs.begin(),legs.end()),legs.end()); V ahead=b.mouth.look; ahead.y=0; const bool front=soma::len(ahead)>.3; if (front) ahead=soma::unit(ahead);
    const int feet=std::max(1,p.trait.feet); for (const int chain:legs) { int last=-1; for (int i=0;i<int(b.rods.size());++i) { const auto& r=b.rods[std::size_t(i)]; if (r.chain==chain && r.order==1 && (last<0 || r.link>b.rods[std::size_t(last)].link)) last=i; } if (last<0) continue; const auto& shin=b.rods[std::size_t(last)]; const double load=2.5*p.kind.mass*g/std::max(1.,feet*.5); auto e=skeleton::foot(b,chain,load,skeleton::ground(1-dry)); if (e.digits<1 || e.thick<=0) continue; e.thick=std::min(e.thick,.8*std::sqrt(shin.wideB*shin.highB)); e.reach=std::max(e.reach,2.5*e.thick); V way=ahead; if (!front) { way=shin.b-b.centre; way.y=0; way=soma::len(way)<1e-9 ? V{0,0,1} : soma::unit(way); }
        const int before=int(b.ground.size()); detail::refit(b,last,e,load*.3,&way); if (int(b.ground.size())>before) std::erase_if(b.ground,[&](const soma::Touch& t) { return b.rods[std::size_t(t.rod)].chain==chain && b.rods[std::size_t(t.rod)].order==1; }); } }

/// The hands of a people: how many digits, how thick and how long, by the pull of the limb and the things it handles (SkeletonSoma.h). A limb that bears weight keeps the foot it grew.
/// GIVEN(things): from the thickness of an awl to that of a haft that its own hand goes round: 8 and 35 mm for a body like ours, by the cube root of the weight for others.
inline void handed(People& p, std::uint64_t who) {
    embryo::Dice dice(who^0x68616e64ull); const double lot=dice.roll(), size=std::cbrt(p.kind.mass/65); std::vector<std::pair<int,int>> pairs;
    for (const int chain:p.hands) { const auto l=std::find_if(p.kind.limbs.begin(),p.kind.limbs.end(),[&](const soma::Limb& q) { return q.chain==chain; }); if (l==p.kind.limbs.end() || l->bears) continue; auto e=skeleton::hand(p.body,chain,l->grip,.008*size,.035*size,0,lot); if (e.digits<2 || !e.enough) continue;
        int last=-1; for (int i=0;i<int(p.body.rods.size());++i) { const auto& r=p.body.rods[std::size_t(i)]; if (r.chain==chain && r.order==1 && (last<0 || r.link>p.body.rods[std::size_t(last)].link)) last=i; } if (last<0) continue; const auto& palm=p.body.rods[std::size_t(last)]; e.reach=std::min(e.reach,.28*l->length); e.thick=std::min(e.thick,.7*std::sqrt(palm.wideB*palm.highB)); if (e.thick>0 && e.reach>0) { detail::refit(p.body,last,e,l->grip); l->tips=e.digits; } } }

/// Room for the brain. A body grows its head before anyone knows how much there will be to think about, and Flesh.h lets the brain push the gut aside; here the gut gets its room back and the
/// brain lies on top of what was there, so the rod with the eyes swells by its volume and by as much hard tissue round it as that rod is made of. The narrow way first, for the
/// least wall round a brain is a ball. A head as thick as a barrel shows nothing of it, a thin one becomes a bulb.
inline void skulled(People& p) {
    auto& b=p.body; const double brain=p.wit.brainKg; if (brain<=0) return; const auto at=std::find_if(b.rods.begin(),b.rods.end(),[](const soma::Rod& r) { return r.kg[soma::nerve]>0; }); if (at==b.rods.end()) return; auto& r=*at; const int rod=int(at-b.rods.begin());
    const double L=soma::len(r.b-r.a), was=r.mass, hard=std::min(.6,r.kg[soma::hard]/r.mass), wall=brain*hard/(1-hard); r.kg[soma::organ]+=r.kg[soma::nerve]; r.kg[soma::nerve]=brain; r.kg[soma::hard]+=wall; r.mass=0; for (double v:r.kg) r.mass+=v; for (double& v:r.inertia) v*=r.mass/was; b.mass+=r.mass-was; b.life.brainKg=brain;
    const double wide=.5*(r.wideA+r.wideB), high=.5*(r.highA+r.highB), area=(brain/skeleton::kFlesh+wall/std::max(r.dense,skeleton::kFlesh))/L/soma::kPi+wide*high; double w=wide, h=high; (w<h ? w : h)=std::min(std::max(w,h),area/std::max(w,h)); const double k=std::sqrt(area/(w*h)); w*=k; h*=k;
    r.wideA*=w/wide; r.wideB*=w/wide; r.highA*=h/high; r.highB*=h/high; for (auto& q:b.senses) if (q.rod==rod && q.what==soma::Feels::light) { const V from=q.at-r.centre; q.at=q.at+r.side*(soma::dot(from,r.side)*(w/wide-1))+r.up*(soma::dot(from,r.up)*(h/high-1)); } }

/// What neither carries, holds nor flies and weighs next to nothing is gone before long, though the genes of the last child tried still make it. GIVEN(shed): under a hundredth of the body.
inline void shed(People& p) {
    std::vector<int> off; for (const auto& l:p.kind.limbs) { if (l.bears || std::find(p.hands.begin(),p.hands.end(),l.chain)!=p.hands.end()) continue; double kg=0; bool keeps=false; for (const auto& r:p.body.rods) if (r.chain==l.chain) kg+=r.mass; for (const auto& m:p.body.membranes) for (int i:m.rods) keeps|=p.body.rods[std::size_t(i)].chain==l.chain; for (const auto& t:p.body.ground) keeps|=p.body.rods[std::size_t(t.rod)].chain==l.chain; if (!keeps && kg<.01*p.body.mass) off.push_back(l.chain); }
    if (off.empty()) return; const auto out=[&](int chain) { return std::find(off.begin(),off.end(),chain)!=off.end(); }; detail::cut(p.body,[&](int i) { return p.body.rods[std::size_t(i)].order>0 && out(p.body.rods[std::size_t(i)].chain); }); std::erase_if(p.kind.limbs,[&](const soma::Limb& l) { return out(l.chain); }); std::erase_if(p.body.mouth.helpers,out); }

/// Limbs that do not stand and whose ends hardly come out of the trunk have nothing to reach with: they go, but for one hand. GIVEN(stub): less than as far as they are thick at the root.
inline void stubbed(People& p) {
    auto& b=p.body; std::vector<std::pair<double,int>> all; std::vector<int> off; bool hand=false; for (const auto& r:b.rods) { if (r.order!=1 || r.link!=0) continue; const int chain=r.chain; bool stands=false; for (const auto& t:b.ground) stands|=b.rods[std::size_t(t.rod)].chain==chain; if (stands) { hand|=std::find(p.hands.begin(),p.hands.end(),chain)!=p.hands.end(); continue; }
        double out=0; for (const auto& q:b.rods) if (q.chain==chain) { double least=1e9; for (const auto& t:b.rods) if (t.order==0) { const V u=t.b-t.a; const double f=std::clamp(soma::dot(q.b-t.a,u)/std::max(soma::dot(u,u),1e-30),0.,1.); least=std::min(least,soma::len(q.b-(t.a+u*f))-std::min(t.wideA+(t.wideB-t.wideA)*f,t.highA+(t.highB-t.highA)*f)); } out=std::max(out,least); } all.push_back({out/std::max(r.wideA,r.highA),chain}); }
    std::sort(all.rbegin(),all.rend()); for (const auto& [out,chain]:all) { const bool is=std::find(p.hands.begin(),p.hands.end(),chain)!=p.hands.end(); if (out<1 && !(is && !hand)) off.push_back(chain); else hand|=is; } if (off.empty()) return;
    const auto gone=[&](int chain) { return std::find(off.begin(),off.end(),chain)!=off.end(); }; detail::cut(b,[&](int i) { return b.rods[std::size_t(i)].order>0 && gone(b.rods[std::size_t(i)].chain); }); std::erase_if(p.kind.limbs,[&](const soma::Limb& l) { return gone(l.chain); }); std::erase_if(p.hands,gone); std::erase_if(b.mouth.helpers,gone); }

/// A trunk that took another shape (SkeletonTrunk.h) may have drawn back from limbs that grew on the old one: those that do not stand move in with all that is theirs until their root lies in the flesh again.
inline void seated(soma::Body& b) {
    for (std::size_t k=0;k<b.rods.size();++k) {
        const auto& r=b.rods[k]; if (r.order!=1 || r.link!=0 || r.parent<0) continue; const int chain=r.chain; const auto in=[&](int i) { return i>=0 && b.rods[std::size_t(i)].chain==chain; }; if (std::any_of(b.ground.begin(),b.ground.end(),[&](const soma::Touch& t) { return in(t.rod); })) continue;
        double least=1e18; V move; for (const auto& t:b.rods) { if (t.order!=0) continue; const V way=t.b-t.a; const double f=std::clamp(soma::dot(r.a-t.a,way)/std::max(soma::dot(way,way),1e-30),0.,1.); const V off=r.a-(t.a+way*f); const double far=soma::len(off); if (far<1e-9) { least=0; break; } const V n=off*(1/far); const double w=t.wideA+(t.wideB-t.wideA)*f, h=t.highA+(t.highB-t.highA)*f, x=soma::dot(n,t.side)/w, y=soma::dot(n,t.up)/h, edge=std::min(1/std::sqrt(std::max(x*x+y*y,1e-30)),std::max(w,h)), out=far-.7*edge; if (out<least) { least=out; move=n*-out; } }
        if (least<=0) continue; face::shift(b,in,move); } }

/// Two hips do not fit in one place: limbs whose roots overlap step aside, each with all that is theirs, as far as the trunk is wide there. What lies in another limb at rest could not swing past it.
inline void spaced(soma::Body& b) {
    int first=-1; bool walks=false; for (const auto& t:b.ground) if (const auto& r=b.rods[std::size_t(t.rod)];r.order>0) { if (first<0) first=r.chain; else walks|=r.chain!=first; } if (!walks) return;      // who creeps on its belly swings nothing
    struct Root { int rod, chain; double wide; V by; }; std::vector<Root> all; for (std::size_t k=0;k<b.rods.size();++k) { const auto& r=b.rods[k]; if (r.order==1 && r.link==0 && r.parent>=0) all.push_back({int(k),r.chain,std::max(r.wideA,r.highA),{}}); }
    const auto room=[&](V at) { double best=0; for (const auto& t:b.rods) { if (t.order!=0) continue; const V way=t.b-t.a; const double f=std::clamp(soma::dot(at-t.a,way)/std::max(soma::dot(way,way),1e-30),0.,1.); const V off=at-(t.a+way*f); const double w=t.wideA+(t.wideB-t.wideA)*f, h=t.highA+(t.highB-t.highA)*f, x=soma::dot(off,t.side)/w, y=soma::dot(off,t.up)/h, far=soma::len(off), along=std::sqrt(std::max(0.,far*far-std::pow(soma::dot(off,t.side),2)-std::pow(soma::dot(off,t.up),2)))/std::max(w,h); best=std::max(best,1-std::sqrt(x*x+y*y+along*along)); } return best; };
    for (int round=0;round<24;++round) for (std::size_t i=0;i<all.size();++i) for (std::size_t j=i+1;j<all.size();++j) { auto &p=all[i], &q=all[j]; const V at=b.rods[std::size_t(p.rod)].a+p.by, to=b.rods[std::size_t(q.rod)].a+q.by; V d=to-at; const double far=soma::len(d), want=1.15*(p.wide+q.wide)-far; if (want<=0) continue; d.y=0; d=soma::len(d)>1e-9 ? unit(d) : V{1,0,0}; const V step=d*(.25*want);
            if (room(at-step)>.15) p.by=p.by-step; if (room(to+step)>.15) q.by=q.by+step; }
    for (const auto& p:all) { if (soma::len(p.by)<=0) continue; const auto in=[&](int i) { return i>=0 && b.rods[std::size_t(i)].chain==p.chain; }; face::shift(b,in,p.by); } }

/// A hip turns where the thigh leaves the trunk, not at the spine: a limb that swings about a point deep in the body drags the skin round its root with it. So the first rod of every limb begins just under the
/// skin, and what lies deeper is trunk. GIVEN(hip): at nine tenths of the way out; no more than half of the rod is given up.
inline void hipped(soma::Body& b) {
    for (auto& r:b.rods) {
        if (r.order!=1 || r.link!=0 || r.parent<0) continue; const V a=r.a, way=r.b-r.a; const auto deep=[&](V p) { double least=9; for (const auto& t:b.rods) { if (t.order!=0) continue; const V u=t.b-t.a; const double f=std::clamp(soma::dot(p-t.a,u)/std::max(soma::dot(u,u),1e-30),0.,1.); const V off=p-(t.a+u*f); const double far=soma::len(off), w=t.wideA+(t.wideB-t.wideA)*f, h=t.highA+(t.highB-t.highA)*f; if (far<1e-9) return 0.; const V n=off*(1/far); const double x=soma::dot(n,t.side)/w, y=soma::dot(n,t.up)/h; least=std::min(least,far/std::min(1/std::sqrt(std::max(x*x+y*y,1e-30)),std::max(w,h))); } return least; };
        double t=0; while (t<.5 && deep(a+way*t)<.9) t+=.02; if (t<=0) continue; r.a=a+way*t; r.wideA+=(r.wideB-r.wideA)*t; r.highA+=(r.highB-r.highA)*t; r.centre=(r.a+r.b)*.5; const auto& up=b.rods[std::size_t(r.parent)]; const V u=up.b-up.a; r.at=std::clamp(soma::dot(r.a-up.a,u)/std::max(soma::dot(u,u),1e-30),0.,1.); } }

/// Turns a limb with all that is fixed to it round the upright through `o`.
inline void yawed(soma::Body& b, int chain, V o, double by) {
    const auto spin=[](V p, V o, double t) { const double c=dmath::cos(t), s=dmath::sin(t), x=p.x-o.x, z=p.z-o.z; return V{o.x+c*x+s*z,p.y,o.z-s*x+c*z}; };
    const auto in=[&](int k) { return k>=0 && b.rods[std::size_t(k)].chain==chain; }; const auto at=[&](V& p) { p=spin(p,o,by); }; const auto way=[&](V& v) { v=spin(v,V{},by); };
        for (std::size_t k=0;k<b.rods.size();++k) if (in(int(k))) { auto& r=b.rods[k]; at(r.a); at(r.b); at(r.centre); way(r.side); way(r.up); way(r.axis); } for (auto& m:b.muscles) { if (in(m.from)) at(m.start); if (in(m.to)) at(m.end); } for (auto& t:b.ground) if (in(t.rod)) at(t.at);
        for (auto& q:b.senses) if (in(q.rod)) { at(q.at); way(q.look); } for (auto& m:b.membranes) if (!m.rods.empty() && in(m.rods[0])) { for (auto& p:m.edge) at(p); for (auto& p:m.rim) at(p); } }
/// A limb that lies along the trunk would grow into its skin and tear off it in the first step: it turns outwards round its root, as an arm hangs beside a chest, until past the root there is air between them. GIVEN(beside): a quarter of both
/// thicknesses, from one and a half thicknesses of the root on; no further than 80 degrees, and who finds no room stays.
inline void beside(soma::Body& b) {
    const auto spin=[](V p, V o, double t) { const double c=dmath::cos(t), s=dmath::sin(t), x=p.x-o.x, z=p.z-o.z; return V{o.x+c*x+s*z,p.y,o.z-s*x+c*z}; }; const auto wide=[](const soma::Rod& r, double t) { return .5*((r.wideA+r.highA)*(1-t)+(r.wideB+r.highB)*t); };
    std::vector<int> all; for (const auto& r:b.rods) if (r.order==1 && !r.link) all.push_back(r.chain); for (const int chain:all) {
        std::vector<const soma::Rod*> limb; for (const auto& r:b.rods) if (r.chain==chain && r.order==1) limb.push_back(&r); const V o=limb[0]->a; const double root=1.5*std::max(wide(*limb[0],0),wide(*limb[0],1));
        const auto lacks=[&](double by) { double worst=0; for (const auto* m:limb) for (int k=1;k<=6;++k) { const V x=spin(m->a+(m->b-m->a)*(k/6.),o,by); if (soma::len(x-o)<root) continue; for (const auto& q:b.rods) if (!q.order) { const V d=q.b-q.a; const double t=std::clamp(soma::dot(x-q.a,d)/std::max(soma::dot(d,d),1e-18),0.,1.); worst=std::max(worst,1.25*(wide(*m,k/6.)+wide(q,t))-soma::len(x-(q.a+d*t))); } } return worst; };
        if (lacks(0)<=0) continue; double by=0; for (int k=1;k<=16 && by==0;++k) for (const double t:{k*soma::kPi/36,-k*soma::kPi/36}) if (lacks(t)<=0) { by=t; break; } if (by!=0) yawed(b,chain,o,by); } }

/// Two legs that cross or lie against each other below the hip cannot step one past the other, and the skin between them tears: they turn aside about the upright line through their own hips until there is room.
/// GIVEN(fan): a fifth more room than their flesh takes, and no leg turns by more than a right angle.
inline void fanned(soma::Body& b) {
    std::vector<int> all; for (const auto& t:b.ground) if (const auto& r=b.rods[std::size_t(t.rod)];r.order>0 && std::find(all.begin(),all.end(),r.chain)==all.end()) all.push_back(r.chain); if (all.size()<2) return; std::sort(all.begin(),all.end());
    struct Bit { V a, b; double wide; }; std::vector<std::vector<Bit>> legs; std::vector<V> hip; std::vector<double> by(all.size()), step(all.size());
    for (const int chain:all) { std::vector<Bit> l; V at; for (const auto& r:b.rods) if (r.chain==chain && r.order==1) { if (!r.link) at=r.a; l.push_back({r.a,r.b,.5*(std::max(r.wideA,r.highA)+std::max(r.wideB,r.highB))}); } legs.push_back(l); hip.push_back(at); }
    const auto spin=[](V p, V o, double t) { const double c=dmath::cos(t), s=dmath::sin(t), x=p.x-o.x, z=p.z-o.z; return V{o.x+c*x+s*z,p.y,o.z-s*x+c*z}; };
    for (int round=0;round<90;++round) { bool more=false; std::fill(step.begin(),step.end(),0.); for (std::size_t i=0;i<all.size();++i) for (std::size_t j=i+1;j<all.size();++j) {
            double worst=0; V p, q; for (const auto& m:legs[i]) for (const auto& n:legs[j]) for (int k=1;k<=6;++k) for (int l=1;l<=6;++l) { const V x=spin(m.a+(m.b-m.a)*(k/6.),hip[i],by[i]), y=spin(n.a+(n.b-n.a)*(l/6.),hip[j],by[j]); const double lack=1.2*(m.wide+n.wide)-soma::len(x-y), lever=std::min(std::hypot(x.x-hip[i].x,x.z-hip[i].z),std::hypot(y.x-hip[j].x,y.z-hip[j].z)); if (lack>worst && lever>.5*(m.wide+n.wide)) { worst=lack; p=x; q=y; } }
            if (worst<=0) continue; V away=hip[i]-hip[j]; away.y=0; if (soma::len(away)<1e-9) away=p-q; away.y=0; if (soma::len(away)<1e-9) continue; const auto turn=[&](V at, V o, V way) { const double x=at.x-o.x, z=at.z-o.z, side=way.x*z-way.z*x; return side>0 ? .03 : side<0 ? -.03 : 0.; }; step[i]+=turn(p,hip[i],away); step[j]+=turn(q,hip[j],away*-1); more=true; }
        if (!more) break; for (std::size_t i=0;i<all.size();++i) by[i]=std::clamp(by[i]+std::clamp(step[i],-.03,.03),-soma::kPi/2,soma::kPi/2); }
    for (std::size_t i=0;i<all.size();++i) if (by[i]!=0) yawed(b,all[i],hip[i],by[i]); }

/// Hands at rest. Flesh.h holds free limbs as they grew, stretched out; a limb with joints costs least to hold bent, its elbow below it and its end before the body, where the eyes and the mouth are.
/// Everything fixed to a rod goes with it. GIVEN(rest): the end lies at .72 of the length from the root, half outwards, the rest ahead and down.
inline void rested(People& p) {
    auto& b=p.body; const auto unit=soma::unit; double floor=1e18; for (const auto& r:b.rods) floor=std::min({floor,r.a.y,r.b.y}); V ahead=b.mouth.look; ahead.y=0; ahead=soma::len(ahead)<.2 ? V{0,0,1} : unit(ahead);
    for (const int chain:p.hands) {
        std::vector<int> line; for (int i=0;i<int(b.rods.size());++i) if (b.rods[std::size_t(i)].chain==chain && b.rods[std::size_t(i)].order==1) line.push_back(i); const std::size_t n=line.size(); if (n<2) continue;
        const auto in=[&](int i) { return i>=0 && b.rods[std::size_t(i)].chain==chain; }; if (std::any_of(b.ground.begin(),b.ground.end(),[&](const soma::Touch& t) { return in(t.rod); }) || std::any_of(b.membranes.begin(),b.membranes.end(),[&](const soma::Membrane& m) { return std::any_of(m.rods.begin(),m.rods.end(),in); })) continue;
        std::vector<V> at(n+1); std::vector<double> L(n); double all=0; for (std::size_t j=0;j<n;++j) { const auto& r=b.rods[std::size_t(line[j])]; at[j]=r.a; at[j+1]=r.b; L[j]=soma::len(r.b-r.a); all+=L[j]; }
        const auto& seat=b.rods[std::size_t(b.rods[std::size_t(line[0])].parent)]; V out=at[0]-seat.centre; out.y=0; out=soma::len(out)<1e-9 ? ahead : unit(out); V to=at[0]+unit(out*.5+ahead*.6+V{0,-.35,0})*(.72*all); to.y=std::max(to.y,floor+.15*all); if (soma::len(to-at[0])>.95*all) continue;
        double gone=0; for (std::size_t j=1;j<=n;++j) { gone+=L[j-1]; const double f=gone/all; at[j]=at[0]+(to-at[0])*f+(V{0,-.8,0}+out*.35)*(all*.45*dmath::sin(soma::kPi*f)); }
        // It lies beside the trunk and not in it.
        const auto aside=[&](V x, double own) { for (int pass=0;pass<2;++pass) for (const auto& r:b.rods) if (!r.order) { const V d=r.b-r.a; const double t=std::clamp(soma::dot(x-r.a,d)/std::max(soma::dot(d,d),1e-18),0.,1.), thick=.5*((r.wideA+r.highA)*(1-t)+(r.wideB+r.highB)*t)+1.1*own; V off=x-(r.a+d*t); if (soma::len(off)>=thick) continue; const V from=at[0]-(r.a+d*std::clamp(soma::dot(at[0]-r.a,d)/std::max(soma::dot(d,d),1e-18),0.,1.)); off=soma::len(off)<.3*thick ? from : off; if (soma::len(off)>1e-9) x=r.a+d*t+unit(off)*thick; } return x; };
        to=aside(to,b.rods[std::size_t(line[n-1])].highB);
        const V root=at[0]; for (int round=0;round<30;++round) { at[n]=to; for (std::size_t j=n;j-->0;) at[j]=at[j+1]+unit(at[j]-at[j+1])*L[j]; at[0]=root; for (std::size_t j=0;j<n;++j) { at[j+1]=at[j]+unit(at[j+1]-at[j])*L[j]; if (j) at[j+1]=aside(at[j+1],b.rods[std::size_t(line[j])].highB); at[j+1].y=std::max(at[j+1].y,floor+b.rods[std::size_t(line[j])].highB); } }
        struct Turn { V from, to, k; double c=1, q=0; V way(V x) const { return x*c+soma::cross(k,x)+k*(soma::dot(k,x)*q); } V spot(V x) const { return to+way(x-from); } }; std::vector<Turn> turns(b.rods.size()); std::vector<char> moved(b.rods.size(),0);
        for (std::size_t j=0;j<n;++j) { const auto& r=b.rods[std::size_t(line[j])]; Turn t; t.from=r.a; t.to=at[j]; const V u=unit(r.b-r.a), v=unit(at[j+1]-at[j]); t.c=soma::dot(u,v); if (t.c<-.999) t.c=1; else { t.k=soma::cross(u,v); t.q=1/(1+t.c); } turns[std::size_t(line[j])]=t; moved[std::size_t(line[j])]=1; }
        for (std::size_t i=0;i<b.rods.size();++i) if (in(int(i)) && !moved[i] && moved[std::size_t(b.rods[i].parent)]) { turns[i]=turns[std::size_t(b.rods[i].parent)]; moved[i]=1; }
        for (std::size_t i=0;i<b.rods.size();++i) if (moved[i]) { auto& r=b.rods[i]; const auto& t=turns[i]; const V side=t.way(r.side); r.a=t.spot(r.a); r.b=t.spot(r.b); r.centre=t.spot(r.centre); const V way=unit(r.b-r.a); r.side=unit(side-way*soma::dot(side,way)); const V up=soma::cross(way,r.side); r.up=soma::dot(up,t.way(r.up))<0 ? up*-1 : up; r.axis=t.way(r.axis); }
        for (auto& m:b.muscles) { if (m.from>=0 && moved[std::size_t(m.from)]) m.start=turns[std::size_t(m.from)].spot(m.start); if (m.to>=0 && moved[std::size_t(m.to)]) m.end=turns[std::size_t(m.to)].spot(m.end); } for (auto& q:b.senses) if (moved[std::size_t(q.rod)]) { q.at=turns[std::size_t(q.rod)].spot(q.at); q.look=turns[std::size_t(q.rod)].way(q.look); } }
    b.centre={}; for (const auto& r:b.rods) b.centre=b.centre+r.centre*(r.mass/b.mass); V lo{1e18,1e18,1e18}, hi=lo*-1; for (const auto& r:b.rods) for (const V q:{r.a,r.b}) { const double w=std::max(r.wideB,r.highB); lo={std::min(lo.x,q.x-w),std::min(lo.y,q.y-w),std::min(lo.z,q.z-w)}; hi={std::max(hi.x,q.x+w),std::max(hi.y,q.y+w),std::max(hi.z,q.z+w)}; } b.width=hi.x-lo.x; b.height=hi.y-std::max(lo.y,floor); b.length=hi.z-lo.z; }

/// How well a kind could take to work at all, 0..1: whether it holds, whether one limb holds while another works, and whether it gets anywhere with what it carries.
/// GIVEN(carries): 3 m/s at a run is halfway there; who swims carries as well.
inline double apt(const soma::Kind& k) { const double pace=std::max({k.life.run,k.life.swim,k.life.fly}); return thought::hold(k)*thought::both(k)*pace/(pace+3); }
/// Which branch came to think is history: had it begun again, another might have. Of the living kinds that hold at least half as well as a hand (kHand) each has a chance by the square of how much its young
/// take over from their elders and of how apt it is (GIVEN(branch)), and where some do think, only those. who: the luck of a visitor; 0: no luck, the one that Thought.h finds. Where nobody has a limb to hold with there is no people: No::hands.
inline thought::Mind branch(const soma::Tree& tree, const thought::Place& place, std::uint64_t who, const std::vector<int>& not_={}) {
    auto first=thought::find(tree,place); if (!who || first.kind<0) return first; auto one=tree; for (auto& k:one.kinds) k.alive=false; std::vector<std::pair<double,thought::Mind>> all; double sum=0; bool some=first.present;
    for (std::size_t i=0;i<tree.kinds.size();++i) { if (!tree.kinds[i].alive || thought::hold(tree.kinds[i])<kHand || std::find(not_.begin(),not_.end(),int(i))!=not_.end()) continue; one.kinds[i].alive=true; auto m=thought::find(one,place); one.kinds[i].alive=false; if (m.kind!=int(i) || m.present!=some) continue; const double w=m.wit.taught*apt(tree.kinds[i]); sum+=w*w; all.push_back({w*w,std::move(m)}); }
    if (all.empty() || sum<=0) { if (!some) { first.kind=-1; first.no=thought::No::hands; } return first; }
    embryo::Dice dice(who^0x6272616e6368ull); double at=dice.roll()*sum; for (auto& [w,m]:all) if ((at-=w)<=0) return m; return all.back().second; }

/// who: the luck of this visitor. mind: what thought::find() said of the tree of `d`.
inline People people(const descent::Descent& d, const soma::Tree& tree, const thought::Mind& mind, const thought::Place& place, std::uint64_t who, long children=0) {
    People o; o.no=mind.no; if (mind.kind<0 || std::size_t(mind.kind)>=tree.kinds.size()) return o; o.from=tree.kinds[std::size_t(mind.kind)].number; const auto* kin=descent::kin(d,o.from); if (!kin) return o;
    auto how=thought::Pack::loose; for (int i:mind.line) { const auto r=tree.kinds[std::size_t(i)].realm; if (r==soma::Realm::air) how=thought::Pack::closest; else if (how==thought::Pack::loose && (r==soma::Realm::crowns || r==soma::Realm::bed)) how=thought::Pack::close; }
    o.no=mind.no; o.place=kin->place; auto line=std::make_unique<Line>(d,place,how,o.place,o.from); embryo::Dice dice(who^0x6265636f6d696e67ull);
    auto best=line->weigh(kin->genome); line->settle(best); o.was=best.worth; o.before=best.kind; o.wit=best.wit; if (best.worth<kDying) { o.no=thought::No::nobody; return o; } if (best.holds<.2*kHand) { o.no=thought::No::hands; return o; }      // too far from work to begin with
    // Whoever eats otherwise or is five times as heavy is another kind, by the measure of Descent.h, and not this people.
    const auto start=best.kin; const auto akin=[&](const descent::Kin& k) { double ab=0, a=0, b=0; for (std::size_t f=0;f<k.diet.size();++f) { ab+=k.diet[f]*start.diet[f]; a+=k.diet[f]*k.diet[f]; b+=start.diet[f]*start.diet[f]; } return ab>=.7*std::sqrt(a*b) && std::fabs(dmath::log(k.trait.kg/start.trait.kg))<=1.6; };
    if (children<=0) children=kStretch; for (long i=0;i<children;++i) { const auto g=embryo::child(best.kin.genome,dice); const double luck=.002*dice.roll(); if (g==best.kin.genome) continue; ++o.tried; auto t=line->weigh(g); if (t.worth>best.worth-(t.parts<=best.parts ? luck : -1e-6) && akin(t.kin)) { o.gained+=t.worth-best.worth; best=std::move(t); line->settle(best); ++o.kept; } }
    o.present=best.worth>-19; o.genome=best.grown; o.trait=best.kin.trait; o.kind=best.kind; o.kin=*kin; o.kin.genome=o.genome; o.kin.trait=best.kin.trait; o.kin.diet=best.kin.diet; o.wit=best.wit; o.thinks=o.wit.thinks && line->finds(o.kind,o.wit.grip); o.worth=best.worth; o.kinWorth=best.kin.worth; o.brings=best.brings; for (const auto& l:o.kind.limbs) if (thought::spares(o.kind,l) && (l.tips>1 || l.bends) && thought::strength(o.kind,l)>.5 && l.length>.12*std::cbrt(o.kind.mass/1000)) o.hands.push_back(l.chain);
    if (o.hands.empty() || best.holds<kHand) { o.present=o.thinks=false; o.no=thought::No::hands; return o; }
    if (o.wit.bark<kLeastBark) { o.present=o.thinks=false; o.no=thought::No::brain; return o; }
    o.body=descent::body(d.world,o.place,o.genome); o.body.species=o.from; std::copy(o.kin.diet.begin(),o.kin.diet.end(),o.body.life.diet.begin()); o.body.parent=o.from; const auto& home=d.world.places[std::size_t(o.place)]; shed(o); { skeleton::Place at; at.g=d.world.g; at.fluid=descent::wet(home.realm) ? 1025 : d.world.air; skeleton::shaped(o.body,at); skeleton::jointed(o.body,at); seated(o.body); spaced(o.body); stubbed(o); o.skull=face::skull(o.body); hipped(o.body); beside(o.body); fanned(o.body); if (o.skull>0) face::lift(o.body); } skulled(o); rested(o); handed(o,who); footed(o,d.world.g,home.dry); return o; }

/// The people of a visitor. A branch that lost its hands on the way, because on its land they were worth less than they cost, is not the one that came to work: then it was another. None of the first six: nobody on this planet.
inline People arise(const descent::Descent& d, const soma::Tree& tree, const thought::Place& place, std::uint64_t who, long children=0) {
    People p; std::vector<int> not_; for (int i=0;i<6;++i) { const auto mind=branch(tree,place,who,not_); if (mind.kind<0) break; p=people(d,tree,mind,place,who,children); if (p.present) return p; not_.push_back(mind.kind); if (!who) break; } if (p.no==thought::No::none) p.no=thought::No::hands; return p; }

// ---- What the rest of the engine asks of a people, read off the body and its days --------------------------------------------------------------------------
/// How hard its hands hold together, N.
inline double grips(const People& p) { double n=0; for (const auto& l:p.kind.limbs) if (std::find(p.hands.begin(),p.hands.end(),l.chain)!=p.hands.end()) n+=l.grip; return n; }
/// What it eats a day, kg: its days cost so many joules, and its gut keeps its share of what each food holds.
inline double foodKgDay(const People& p) { double per=0; for (std::size_t f=0;f<p.kind.life.diet.size() && f<std::size_t(descent::foods);++f) per+=p.kind.life.diet[f]*descent::kFare[f].joule*p.trait.keeps[f]; return per>0 ? p.kind.life.fieldW*86400/per : 0; }
/// The largest measure of the rod its brain lies in, m.
inline double headM(const People& p) { for (const auto& r:p.body.rods) if (r.kg[soma::nerve]>0) return std::max({soma::len(r.b-r.a),r.wideA+r.wideB,r.highA+r.highB}); return 0; }
/// What it carries far, kg: what its hands can hold and its legs can bear besides itself; GIVEN(load): never more than its own weight, for then a way costs twice as much.
inline double loadKg(const People& p, double g) { const double legs=p.trait.stands ? p.kind.mass*(.45/std::max(p.trait.load,.05)-1) : .2*p.kind.mass, hands=p.hands.empty() ? .1*p.kind.mass : grips(p)/g; return std::max(0.,std::min({legs,hands,p.kind.mass})); }

/// For Nation.h, Choice.h and whoever else takes a Kindred.h Traits. Nothing is drawn by lot here.
inline kindred::Traits traits(const People& p, const biome::Planet& planet, const descent::World& world, std::uint64_t seed) {
    kindred::Traits t; t.present=p.present; t.seed=seed; if (!p.present) return t; const auto& e=planet.env; const auto& place=world.places[std::size_t(p.place)]; const auto& life=p.kind.life; const double g=world.g;
    t.no=kindred::No::none; t.gravity=g/9.80665; t.warmC=double(e.temperature_C); t.heightM=p.body.height; t.massKg=p.kind.mass; t.headM=headM(p); t.girth=std::sqrt(t.massKg/66/std::pow(t.heightM/1.72,3)); t.fingers=0; double far=0;
    for (const auto& l:p.kind.limbs) if (std::find(p.hands.begin(),p.hands.end(),l.chain)!=p.hands.end()) { t.fingers=std::max(t.fingers,l.tips); far=std::max(far,l.length); } t.limbs=far/(.44*t.heightM);
    double hair=0; for (const auto& c:p.body.coats) if (c.cover==soma::Cover::fur || c.cover==soma::Cover::feathers) hair=std::max(hair,c.length); t.fur=std::min(1.,hair/.03); t.dark=std::clamp(1-(.21*p.body.colour[0]+.72*p.body.colour[1]+.07*p.body.colour[2])/.5,0.,1.); t.bigEyes=p.kind.pupil/.012; t.snout=0; t.longEars=0;
    t.warmBlooded=life.warm>.5; t.food=p.kind.meat>.6 ? kindred::Food::meat : p.kind.meat<.1 ? kindred::Food::plants : kindred::Food::mixed; t.fire=!descent::wet(place.realm) && fire::lights(e.oxygen_permille,double(e.pressure_Pa)); t.settled=p.thinks; t.stage=p.thinks ? sapience::Stage::settler : sapience::Stage::wild;
    t.band=std::max(2,int(std::lround(p.wit.group))); t.lifeYears=p.wit.spanY; t.grownYears=p.wit.grownY; t.foodKgDay=foodKgDay(p); t.loadKg=loadKg(p,g); t.walkMps=std::max({p.trait.walk,p.trait.go,.01});
    // GIVEN(clothes): they bear the worst day of their home and twenty degrees below it in what they wear, five above it.
    t.coldC=place.C-place.year-place.day-20; t.hotC=place.C+place.year+place.day+5; t.forebear=place.name; return t; }

/// For City.h: a town of theirs.
inline city::Body town(const People& p, const biome::Planet& planet, const descent::World& world, std::uint64_t seed) {
    city::Body b; const auto& e=planet.env; const auto r=world.places[std::size_t(p.place)].realm; b.home=descent::wet(r) ? city::Body::seabed : p.trait.fly>0 ? city::Body::air : r==soma::Realm::shore ? city::Body::shore : city::Body::land; b.heightM=p.body.height; b.kg=p.kind.mass; b.gravityG=world.g/9.80665; b.warmC=double(e.temperature_C); b.airPa=double(e.pressure_Pa); b.oxygen=double(e.oxygen_permille)/1000;
    b.light=double(e.light_permille)/1000; b.legs=p.trait.stands ? p.trait.feet : 0; b.still=p.trait.go<1e-3; b.rainMm=double(e.rain_mm); b.seed=seed; return b; }

} // namespace aiverse::genesis::becoming
