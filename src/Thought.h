#pragma once
// GENESIS, which branch of the tree of life of a planet comes to think, and why most never do. No engine, no pictures, no random numbers.
//
// Reads a tree of kinds (Soma.h: soma::Tree), whoever grew it. Every kind has a forebear, so what it brings along (its hands, its brain) is what the branch before
// it had, changed as fast as animals change and no faster. Four questions, one after another:
//
//   food     how much of what it eats has to be found, opened, dug up or caught (hard), 0..1
//   hold     how well it can take hold of a thing, and whether it can carry one while it walks (grip, free), 0..1
//   brain    the share of its power at rest that thinking may take. A brain is paid for with young: r falls by share / kPurse, and pays by A ln(brain), so the
//            best share is kPurse A / (1 + A), whatever the size of the body. A = kPlain + kWorth hard grip was fitted to 23 animals of the Earth (tests/Thought.cpp).
//   lessons  whether what one finds out outlives it: teachers about it, years beside them, brains and hands to follow them, a way to call to one another. Where more than
//            half of the finds is lost between parents and children nothing gathers (Lewis and Laland 2012). Past that, tools make more of the food hard and worth
//            it, the food is shared, others help to raise the young, and the purse for the brain grows by kShared: the branch runs away from its kin.
//
// Measured: a brain of m kilograms takes 15.5 m^0.86 W (Karbowski 2007; ours 20 W); power at rest 3.4 M^0.75 W (Kleiber); bark of the brain against its neurons (Herculano-Houzel
// et al. 2014); a brain costs young, and apes who raise them alone end at 600 to 700 cm3 (Isler and van Schaik 2009, 2012); years against mass (de Magalhaes et al. 2007); no brain grew faster
// than by a fifth in 0.3 My (Du et al. 2018). Sources and what was left out: docs/thought.md. What is set by hand is marked GIVEN(name) and listed in docs/thought.md.
#include "Soma.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace aiverse::genesis::thought {
using soma::Kind; using soma::Realm; using soma::Tree;

/// What of the planet decides it. Shares are 0..1.
struct Place { double G=1, airKg=1.2, oxygenBar=.21, warmC=15, light=1, trees=.4, dry=0, lean=.2, sea=.7; };      // light: at the ground, of ours; trees: share of the land under crowns; lean: how much of the year is poor

enum class No { none, nobody, hands, food, brain, lonely, brief, air, time };        // what the best branch wanted for; none: it thinks
enum class Sense { sight, echo, field, touch };
/// One kind as far as thinking goes, at the end of its days.
struct Wit {
    double hard=0, grip=0, free=0;               // see above; free: 1 if it walks with empty hands
    double pays=0, share=0;                      // A; the brain's share of the power at rest
    double bark=0, brainKg=0, brainW=0;             // neurons of the bark, those that weigh and plan; kg; W
    Sense by=Sense::touch; double aheadM=0, callM=0;      // by which sense and how far it knows of a thing the size of a fist; how far it is heard
    double group=1, spanY=0, grownY=0, help=0;      // of one group; years; share of the care that comes from others than the mother
    double taught=0, lost=1;                              // what of a find is gone in the next generation; below a half finds gather
    double wokeMy=-1; bool thinks=false; No no=No::nobody;
};
struct Mind { bool present=false; No no=No::nobody; int kind=-1; Wit wit; std::vector<int> line, hands; double handsMy=0; std::array<std::pair<No,double>,5> has{}; std::vector<std::pair<std::string,std::string>> why; };      // kind: who thinks, or who came nearest; line: its forebears, oldest first, itself last; hands: chains of the limbs it holds things with (Limb::chain), the best first;
//      handsMy: for how long its line has had a grip better than a paw's without a break, My; has: of each thing that is asked for how much there is, 1: enough by itself, all five together still have to do

// GIVEN(worth): what thinking pays without and with hard food in good hands, fitted to 23 animals of the Earth by hand-made marks for food and hands; replaced by foraging reckoned on the ground itself
inline constexpr double kPlain=.126, kWorth=2.68;      // see the fit in tests/Thought.cpp
// GIVEN(purse): the share of its power a mother alone can spare for brains before no young are left, and kShared times that where all help: set so that the brain costs apes what it was measured to cost
inline constexpr double kPurse=.218, kShared=1.75;
inline constexpr double kPace=.6;                           // the fastest a brain grows, of its logarithm in a million years: 0.08 of log10 in 0.3 My
inline constexpr double kGather=.5;                         // finds gather where less than this is lost
// GIVEN(lesson): how much one learns from ten about it in twenty years with the brain of a chimpanzee, both hands on the ground: set so that chimpanzees stay short of gathering and an ape who walks upright passes. One known example
inline constexpr double kLesson=.95, kApeBark=7.4e9;
inline constexpr double kOurs=16.3/7.4;                      // neurons in our bark against theirs: nobody was seen to learn more from more of them, so nothing is claimed past it

namespace detail {
inline double ramp(double a, double b, double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3-2*t); }
/// How far a thing of so many metres is seen: until the eye cannot tell it from a point, or haze or water swallows it.
inline double sight(double pupil, double size, double haze, double light) {
    if (pupil<=0) return 0; const double sharp=.77*size*pupil/(1.22*5.5e-7)*std::clamp(std::pow(light/.02,.25),.02,1.);       // GIVEN(blur): .77 of what the lens allows: a pupil of 1.2 cm finds a dark disc of 1 cm at 139 m by day (MacIver et al. 2017, their eyes of early walkers); in the dark an eye gathers light over wider angles
    double r=sharp; for (int i=0;i<12;++i) r=.5*(r+sharp*std::exp(-r/(2*haze))); return r; }
}

/// How warm it is while it lives its days, and how fast flesh works at that, of flesh at 37 degrees: GIVEN(cold): 2.5 times slower for every ten degrees less.
inline double bodyC(const Kind& k, const Place& p) { if (k.life.restW>0) return std::clamp(k.life.bodyC,0.,40.); return k.life.warm>.5 ? 37 : std::clamp(p.warmC,0.,40.); }
inline double quick(const Kind& k, const Place& p) { return std::pow(2.5,(bodyC(k,p)-37)/10); }
/// Power at rest, W: of the body itself where the tree says so.
inline double rest(const Kind& k, const Place& p) {
    if (k.life.restW>0) return k.life.restW;
    return 3.4*std::pow(k.mass,.75)*(k.life.warm>.5 ? 1 : .2)*quick(k,p); }      // GIVEN(cold): a cold body of the same warmth burns a fifth of ours

/// The share of its food that has to be found out about: hidden, shut, running away or ripe for a day.
inline double hard(const Kind& k, const Place& p, double grip) {
    // GIVEN(hard-food): marks for the food of each place, or for what the kind eats where the tree says so (Life::diet, in the order of descent::Food)
    double h=0, most=.42, of=0, sum=0; const double shut=.62+.15*p.lean; const double marks[]{.03,.3,.5,.08,.08,shut}; for (int i=0;i<6;++i) { of+=k.life.diet[std::size_t(i)]*marks[i]; sum+=k.life.diet[std::size_t(i)]; } const bool told=sum+k.life.diet[6]>.5; if (sum>0) of/=sum;      // what floats, slime on rock, what lies in the ground, grass, leaves, fruits and seeds
    switch (k.realm) { case Realm::crowns: h=told ? of : shut; break; case Realm::air: h=told ? .7*of : .45+.2*p.lean; break; case Realm::bed: h=told ? of : .60; most=.60; break; case Realm::open: h=told ? of : .30; break; case Realm::shore: h=told ? of : .50; break; default: h=grip>.45 ? std::max(of,.25+.30*(1-p.trees)+.35*p.lean) : .08; }      // under trees leaves and stems are at hand, in dry open land food lies in the ground, in shells and on the hoof
    // What is hard to get is got at 25 kcal M^0.526 an hour, and a body needs 70 M^0.75 a day (Fonseca-Azevedo and Herculano-Houzel 2012): past the weight of a chimpanzee more and more must be leaves.
    return std::clamp((h*(1-k.meat)+std::max(h,most)*k.meat)*std::min(1.,std::pow(std::max(k.mass,1e-6)/45,-.224)),0.,1.); }

struct Ahead { Sense by=Sense::touch; double metres=0; };
inline bool wet(const Kind& k) { return k.realm==Realm::open || k.realm==Realm::bed; }
/// The sense that reaches furthest, and how far.
inline Ahead ahead(const Kind& k, const Place& p) {
    const bool w=wet(k); const double m=std::max(k.mass,1e-6), length=std::cbrt(m/1000)*2, pupil=k.pupil>0 ? k.pupil : k.eyes>0 ? .008*std::pow(m/60,.2) : 0; Ahead o{Sense::touch,length}; const auto better=[&](Sense s, double r) { if (r>o.metres) o={s,r}; };
    better(Sense::sight,detail::sight(pupil,.08,w ? 20 : 25000/std::max(.05,p.airKg/1.2),p.light*(k.realm==Realm::bed ? .1 : 1)));
    // GIVEN(echo): bats find a moth at 5 m in our air, dolphins a fish at 100 m; a denser air carries more. Current is felt a few lengths off, in water only.
    better(Sense::echo,w ? 100*std::pow(m/150,.3) : 5*std::sqrt(std::min(p.airKg,60.)/1.2)); if (w) better(Sense::field,3*length); return o; }

/// Whether it can take a limb off the ground to hold with: who walks on two cannot spare one, a bird on its perch can.
inline bool spares(const Kind& k, const soma::Limb& l) { if (!l.bears || (k.realm!=Realm::ground && k.realm!=Realm::shore)) return true; int n=0; for (const auto& q:k.limbs) n+=q.bears; return n>2; }
/// How hard it holds, of what lifting a fiftieth of its own weight takes, 0..1. A tree of bodies says so for every limb; any other says nothing and is taken at its best.
inline double strength(const Kind& k, const soma::Limb& l) { return l.grip>0 ? std::min(1.,l.grip/(9.8*.02*std::max(k.mass,1e-6))) : k.life.restW>0 ? 0 : 1; }
/// How fine a foot that carries weight can still be, 0..1. Soles press with 110 kPa under an alpaca of 50 kg and 200 under a camel of 630 (PMC7051995), as their breadth
/// that grows with the power .76 of the mass asks (Chi and Roth 2010); so toes grow with the load: 2 cm at a chimpanzee, 14 at four tonnes on eight legs of two toes. GIVEN(fine): what is worth holding, a fruit, a nut, a root, is 3 cm across, and a toe thicker than that takes hold of it so much the worse.
inline double fine(const Kind& k, const soma::Limb& l, double G) {
    const double kg=std::max(k.mass*G,1e-9), press=1.1e5*std::pow(kg/50,.24);
    if (!l.bears || (k.realm!=Realm::ground && k.realm!=Realm::shore)) return 1; int n=0; for (const auto& q:k.limbs) n+=q.bears; return std::min(1.,.03/std::sqrt(4/3.14159*kg*9.81/std::max(1.,n*.5)/std::max(1,l.tips)/press)); }
/// How well its best free or freeable limb holds a thing, before anything is learned with it.
inline double hold(const Kind& k, double G=1) {
    double best=0; for (const auto& l:k.limbs) { if (!spares(k,l)) continue; const double ends=l.bends ? .9 : l.tips>=3 ? 1 : l.tips==2 ? .6 : .1, strong=strength(k,l), far=l.length>0 && k.mass>0 ? std::min(1.,l.length/(.25*std::cbrt(k.mass/1000))) : 1; best=std::max(best,ends*strong*far*fine(k,l,G)); }      // it reaches its own mouth
    return best; }
/// Whether one holds while another works: a trunk alone does half of what two hands do.
inline double both(const Kind& k) { int n=0; for (const auto& l:k.limbs) n+=(l.bends || l.tips>=2) && spares(k,l) && strength(k,l)>.5; return n>1 ? 1 : .5; }
/// What use of its limbs its place asks for: climbers and those who live among stones hold, runners do not.
inline double wants(const Kind& k) {
    // GIVEN(freed): limbs that a tree of bodies keeps though they carry nothing bring food to the mouth, else they would be gone: worth as much as the feet of fliers
    if (k.life.restW>0 && !wet(k) && k.realm!=Realm::crowns) for (const auto& l:k.limbs) if (!l.bears && (l.tips>1 || l.bends) && strength(k,l)>.5) return .6;
    switch (k.realm) { case Realm::crowns: case Realm::bed: return 1; case Realm::air: return .6; case Realm::shore: return .5; case Realm::open: return 0; default: return .15; } }

/// What is left of a way when the hands are full and fewer than two limbs bear the body, so that it lies on its belly (one alone does not hold it up, as in Descent.h): it cannot push off with them and draws itself up fold by fold, at 8.49 ml of oxygen per g and km against 1.15 for a free crawl and 1.14 for legs (Walton, Jayne & Bennett 1990; Secor et al. 1992). That a load forces it to go so is assumed.
inline constexpr double kCrawls=1.15/8.49;       // GIVEN(crawls)

/// Whether it can carry a thing and walk: limbs left over, or a pair set free where a fall does not kill. 0..1.
inline double empty(const Kind& k, const Place& p) {
    int bear=0, spare=0; for (const auto& l:k.limbs) { if (l.bears) ++bear; else if ((l.tips>1 || l.bends) && strength(k,l)>.5) ++spare; } const bool afloat=k.realm==Realm::bed; if (afloat) return bear+spare>3 ? 1 : 0; if (k.realm!=Realm::ground && k.realm!=Realm::shore) return 0;
    if (bear<2) return spare ? kCrawls : 0; if (spare) return 1; if (bear>=6) return 1; if (bear<4) return 0; return 1-detail::ramp(1.3,2.2,p.G); }      // GIVEN(fall): on two legs up to 1.3 of our weight without harm, never past 2.2; a walking ape pays a tenth more (Sockol et al. 2007)

/// How close neurons lie: as in most beasts, as in monkeys, as in birds (four times closer yet: Olkowicz et al. 2016).
enum class Pack { loose, close, closest };
/// Neurons in the bark of a brain of so many kilograms, of which the bark is GIVEN(bark) eight tenths. Rats and people are the two ends the laws were measured at.
inline double barkOf(double brainKg, Pack how) { const double kg=.8*brainKg; return how==Pack::loose ? 31e6*std::pow(kg/.00077,1/1.688) : 16.3e9*std::pow(kg/1.233,1/1.087)*(how==Pack::closest ? 4 : 1); }
inline double brainW(double kg, double q) { return 15.5*std::pow(kg,.86)*q; }

/// A: what thinking brings. Less where food cannot be found from afar, for there is nothing to plan (GIVEN(ahead): full from twenty lengths; Mugan and MacIver 2020 for why), where the air
/// starves the brain, for cold bodies on land that wake with the sun (GIVEN(basking): a quarter, evenly more the more of its warmth is its own),
/// and by as much as cold nerves are slower than warm ones: what is thought too late is worth nothing. Beasts of our size that stay cold have some twenty times fewer neurons than warm ones (Kverkova et al. 2022).
inline double pays(const Kind& k, const Place& p, double hard, double grip) {
    const double length=std::cbrt(std::max(k.mass,1e-6)/1000)*2; return (kPlain+kWorth*hard*grip)*(.2+.8*detail::ramp(.07,.14,p.oxygenBar))*(.4+.6*detail::ramp(2,20,ahead(k,p).metres/length))*(wet(k) ? 1 : .25+.75*std::clamp(k.life.warm,0.,1.))*std::min(1.,quick(k,p)); }

/// How much of a brain its mother can pay for, against a mammal of the same mass: brains grow while she feeds them, so a heavy newborn stands for a large one. Among mammals and birds a heavier newborn goes with a
/// heavier brain at the same mass of body (2580 vertebrates; not so in cold ones), and the 23 animals the worth of thought was fitted to say how much: what is left of them follows the power .2 of it.
/// 1 where the tree says nothing. GIVEN(newborn): a thirtieth of its mother is the mean of the same 23, whose newborns lie between a third and four times that; nothing is claimed past it.
inline double care(const Kind& k) { if (k.life.youngKg<=0 || k.life.warm<=0) return 1; return std::pow(std::clamp(k.life.youngKg/(.031*std::max(k.mass,1e-6)),.35,4.),.2*std::clamp(k.life.warm,0.,1.)); }

/// What a branch hands on: brains grow and dwindle by their logarithm, hands by evenness of the years.
struct State { double share=.01, grip=0; };
namespace detail {
inline double toward(double from, double to, double my) { const double a=std::log(std::max(from,1e-5)), b=std::log(std::max(to,1e-5)); return std::exp(a+std::clamp(b-a,-kPace*my,kPace*my)); }
/// The kind on its ground, reckoned once for all of its years.
struct Ground { double hands=0, use=0, paws=0, held=0, per=1, purse=kPurse; bool keeps=false; };
inline Ground ground(const Kind& k, const Place& p) { Ground g; g.hands=hold(k,p.G); g.use=wants(k); g.paws=hard(k,p,0); g.held=hard(k,p,1); g.per=pays(k,p,0,0)/kPlain; g.purse=kPurse*care(k); g.keeps=k.realm==Realm::ground && k.meat<.8; return g; }
inline State after(const Ground& g, State s, double my) {      // steps, because the hands lead and the brain follows
    // GIVEN(hands): a paw becomes a hand, or a hand a hoof, in twenty million years
    const int n=std::clamp(int(my/2)+1,1,40); const double dt=my/n; for (int i=0;i<n;++i) {
        // Hands that came down from the trees stay hands while they find food; feet of runners turn to hooves.
        const bool good=s.grip>.45; const double to=std::min(g.hands,good && g.keeps ? std::max(g.use,s.grip) : g.use), A=(kPlain+kWorth*(good ? g.held : g.paws)*std::min(s.grip,g.hands))*g.per, next=toward(s.share,g.purse*A/(1+A),dt); s.grip+=std::clamp(to-s.grip,-.05*dt,.05*dt); s.share=next; } return s; }
}

/// A kind with such a brain and such hands, all that follows from them.
inline Wit wit(const Kind& k, const Place& p, double share, double grip, Pack how) {
    Wit w; const double R=rest(k,p), warm=quick(k,p); w.grip=grip; w.share=share; w.hard=hard(k,p,grip); w.free=empty(k,p); w.pays=pays(k,p,w.hard,grip);
    const double most=k.headKg>0 ? k.headKg : .065*std::pow(k.mass,.75);      // GIVEN(head): as much as we carry for our weight, where the body does not say
    w.brainKg=std::min(most,std::pow(share*R/(15.5*warm),1/.86)); w.brainW=brainW(w.brainKg,warm); w.share=w.brainW/R; w.bark=barkOf(w.brainKg,how);
    const auto far=ahead(k,p); w.by=far.by; w.aheadM=far.metres;
    // A voice spreads over a sphere, and air thinner than ours carries less of it; in water it goes four times as far (GIVEN(voice)).
    w.callM=100*std::pow(std::max(k.mass,1e-3)/60,.4)*(wet(k) ? 4 : std::sqrt(std::max(p.airKg,.01)/1.2)); 
    // GIVEN(band): groups are for being many eyes in the open and for food that comes in heaps; hunters and those who hide are few
    const double open=k.realm==Realm::ground ? 1-.6*p.trees : k.realm==Realm::crowns ? .7 : k.realm==Realm::air ? .6 : k.realm==Realm::open ? .8 : k.realm==Realm::shore ? .5 : .08; w.group=1+(k.meat>.6 ? 6 : 16)*open*std::min(1.,w.callM/20);
    // The tree says how long one lives in the mean; the longest life, which the numbers below are about, is the one that a hundredth reach: at 45 kg 30 years by Descent.h, 25 by the law of mammals.
    // Years: 4.88 g^0.153 for a mammal of plain brain; a brain twice the share, half as many years more. Soft bodies in clear water are eaten before they are old (Amodio et al. 2019).
    const double brainy=1+10*std::max(0.,w.share-.02); w.spanY=k.life.spanY>0 ? std::log(100.)*k.life.spanY*brainy : 4.88*std::pow(std::max(k.mass,1e-6)*1000,.153)*brainy*(k.realm==Realm::bed && k.life.warm<.5 ? .12 : 1); w.grownY=std::max(k.life.matureY,w.spanY*.22);      // childhood is a fairly even share of a life; the tree reckons only how soon the flesh can be made
    const double beside=std::min(1.,w.grownY/12)*std::min(1.5,w.spanY/55), taught=kLesson*std::min(1.5,(w.group-1)/9)*beside*std::min(kOurs,w.bark/kApeBark)*grip*both(k)*(.6+.4*w.free)*std::min(1.,w.callM/15); w.taught=taught; w.lost=std::exp(-taught); w.help=std::clamp(.15+.35*w.free*w.hard,0.,1.); return w; }

/// Why they think, or why nobody does: a trait and its reason, in the words of examples/atlas/lang.
inline std::vector<std::pair<std::string,std::string>> words(const Tree& t, const Mind& m) {
    std::vector<std::pair<std::string,std::string>> o; const auto say=[&](const std::string& a, const std::string& b) { o.emplace_back(a,b); }; const auto num=[](double v) { return std::to_string(std::lround(v)); };
    if (!m.present) { switch (m.no) { case No::hands: say("Здесь никто не думает","зверям нечем взять вещь и держать её"); break; case No::food: say("Здесь никто не думает","еда лежит под ногами, и большой мозг не окупается"); break; case No::brain: say("Здесь никто не думает","телу не прокормить мозг побольше"); break; case No::lonely: say("Здесь никто не думает","звери живут порознь, и находка умирает вместе с тем, кто её сделал"); break; case No::brief: say("Здесь никто не думает","звери живут слишком мало, чтобы выучить детей"); break; case No::air: say("Здесь никто не думает","большому мозгу не хватает кислорода"); break; default: say("Здесь никто не думает","звери сюда ещё не дошли"); } return o; }
    const auto& w=m.wit; const auto& k=t.kinds[std::size_t(m.kind)]; bool trees=false; for (int q:m.line) trees|=t.kinds[std::size_t(q)].realm==Realm::crowns; int bear=0; for (const auto& l:k.limbs) bear+=l.bears;
    if (k.realm==Realm::crowns) say("Живут в кронах","на ветках лапа стала хваткой, а плоды надо искать и открывать"); else if (k.realm==Realm::air) say("Предки летали","клювом и лапой вместе держат и открывают, а в лёгкой голове нервные клетки лежат тесно"); else if (k.realm==Realm::bed) say("Предки жили среди камней на дне","мягкие руки достают еду из щелей и раковин"); else if (trees) say("Предки спустились с деревьев","на ветках лапа стала хваткой и осталась рукой, потому что ею добывают еду"); else say("Передние ноги стали руками","ими добывают еду, а ходить можно на остальных");
    if (k.realm==Realm::ground) say(bear>=6 ? "Ходят, не занимая рук" : "Встали на задние ноги",bear>=6 ? "ног много, и двух можно не ставить на землю" : "еду и орудия можно нести с собой, а падать отсюда не страшно");
    say("Мозг берёт "+num(w.share*100)+" % сил тела","еду здесь надо искать, открывать и ловить, поэтому думать выгодно"); say("Находки не умирают","взрослых рядом: "+num(w.group)+", лет до взрослости: "+num(w.grownY)+"; дети успевают перенять больше половины"); return o; }

/// Where in the list the forebear of each kind stands, -1: it has none. A kind names it by its number.
inline std::vector<int> forebears(const Tree& t) {
    std::vector<int> o(t.kinds.size(),-1); std::unordered_map<int,int> at; for (std::size_t i=0;i<o.size();++i) { if (const auto f=at.find(t.kinds[i].parent); t.kinds[i].parent>=0 && f!=at.end()) o[i]=f->second; at[t.kinds[i].number]=int(i); } return o; }

/// The limbs it takes hold of things with, the best first: the same that `hold` counts.
inline std::vector<int> hands(const Kind& k) {
    std::vector<std::pair<double,int>> o; for (const auto& l:k.limbs) if ((l.bends || l.tips>=2) && spares(k,l) && strength(k,l)>.5) o.push_back({-(l.bends ? .9 : l.tips>=3 ? 1 : .6)*strength(k,l),l.chain}); std::stable_sort(o.begin(),o.end(),[](auto& a, auto& b) { return a.first<b.first; }); std::vector<int> r; for (const auto& q:o) r.push_back(q.second); return r; }

/// Goes down the tree from the oldest to the youngest and finds the first branch whose finds gather. ageMy: now.
inline Mind find(const Tree& t, const Place& p) {
    Mind m; const std::size_t n=t.kinds.size(); struct Way { State born; Pack how=Pack::loose, heirs=Pack::loose; double aloftMy=0; detail::Ground g; }; std::vector<Way> ways(n); std::vector<Wit> wits(n); std::vector<char> leads(n); const auto up=forebears(t); for (std::size_t i=n;i--;) { leads[i]|=t.kinds[i].alive; const int q=up[i]; if (leads[i] && q>=0 && std::size_t(q)<i) leads[std::size_t(q)]=1; }      // only what leads to the living
    const auto lasts=[&](const Kind& k) { return (k.alive || k.goneMy<0 ? t.ageMy : k.goneMy)-k.bornMy; };
    int best=-1, near=-1; for (std::size_t i=0;i<n;++i) { if (!leads[i]) continue; const auto& k=t.kinds[i]; Way w; if (up[i]>=0) { const auto& q=t.kinds[std::size_t(up[i])]; const auto& from=ways[std::size_t(up[i])]; w.born=detail::after(from.g,from.born,std::max(0.,k.bornMy-q.bornMy)); w.how=w.heirs=from.heirs; w.born.share*=std::min(1.,rest(q,p)/quick(q,p)/(rest(k,p)/quick(k,p))); }      // what is handed on is the brain itself, and its pace was measured in cubic centimetres: a body that grows faster than that leaves its brain behind; one that dwindles takes it along
        // GIVEN(packing): neurons lie close in lineages of climbers and fliers, for whom a heavy head is a loss, and stay so in all that come of them; GIVEN(hands): twenty million years of it, for a head is rebuilt no faster than a paw; on the sea bed too, but every tree begins there, so who leaves it does not keep that
        const double my=lasts(k); const bool high=k.realm==Realm::crowns || k.realm==Realm::air; const auto close=[](Realm r) { return r==Realm::air ? Pack::closest : Pack::close; };
        if (up[i]>=0) { const auto u=std::size_t(up[i]); const auto& from=ways[u]; const double years=from.aloftMy>0 ? from.aloftMy+std::max(0.,k.bornMy-t.kinds[u].bornMy) : 0; if (years>=20) w.how=w.heirs=std::max(w.heirs,close(t.kinds[u].realm)); if (high) w.aloftMy=years; }
        if (high) { w.aloftMy=std::max(w.aloftMy,1e-9); if (w.aloftMy+std::max(0.,my)>=20) w.how=std::max(w.how,close(k.realm)); } else if (k.realm==Realm::bed) w.how=std::max(w.how,Pack::close);
        w.g=detail::ground(k,p); ways[i]=w; if (my<=0) continue; const auto s=detail::after(w.g,w.born,my); Wit v=wit(k,p,s.share,s.grip,w.how);
        if (v.lost<kGather) {      // when it happened: halve the years until it had only just
            double a=0, b=my; for (int j=0;j<14;++j) { const double c=(a+b)/2; const auto q=detail::after(w.g,w.born,c); (wit(k,p,q.share,q.grip,w.how).lost<kGather ? b : a)=c; } v.wokeMy=k.bornMy+b;
            // From there on tools find the food, all share it, and the purse grows; as fast as brains grow.
            const double left=my-b; const auto q=detail::after(w.g,w.born,b); const double A=pays(k,p,std::max(.92,v.hard),std::min(1.,q.grip)), purse=w.g.purse*kShared; const double woke=v.wokeMy;
            v=wit(k,p,detail::toward(q.share,purse*A/(1+A),left),q.grip,w.how); v.wokeMy=woke; v.help=.5; v.hard=.92; v.thinks=k.alive; v.no=k.alive ? No::none : No::time; }
        wits[i]=v; if (v.thinks && (best<0 || v.wokeMy<wits[std::size_t(best)].wokeMy)) best=int(i); if (k.alive && (near<0 || v.taught>wits[std::size_t(near)].taught)) near=int(i); }
    const int who=best>=0 ? best : near; if (who<0) return m; m.present=best>=0; m.kind=who; m.wit=wits[std::size_t(who)]; for (int k=who;k>=0;k=up[std::size_t(k)]) m.line.push_back(k); std::reverse(m.line.begin(),m.line.end());
    m.hands=hands(t.kinds[std::size_t(who)]); for (std::size_t i=0;i<m.line.size();++i) { const auto q=std::size_t(m.line[i]); const double from=t.kinds[q].bornMy, to=i+1<m.line.size() ? t.kinds[std::size_t(m.line[i+1])].bornMy : from+std::max(0.,lasts(t.kinds[q])); const int n=8; for (int j=1;j<=n;++j) { const double my=(to-from)*j/n; m.handsMy=detail::after(ways[q].g,ways[q].born,my).grip>.45 ? m.handsMy+(to-from)/n : 0; } }
    const auto& w=m.wit; m.has={{{No::hands,w.grip*(.6+.4*w.free)},{No::food,w.hard/.8},{p.oxygenBar<.12 ? No::air : No::brain,std::min(1.,w.bark/kApeBark)},{No::lonely,(w.group-1)/9},{No::brief,w.spanY/55}}};
    if (!m.present) {      // what was furthest from enough
        m.no=std::min_element(m.has.begin(),m.has.end(),[](auto& a, auto& b) { return a.second<b.second; })->first; m.wit.no=m.no; }
    else m.no=No::none; m.why=words(t,m); return m; }

} // namespace aiverse::genesis::thought
