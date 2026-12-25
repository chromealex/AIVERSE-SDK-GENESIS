#pragma once
// GENESIS bestiary: who lives on a planet, from the planet's own numbers. Many kinds, not one for every way of life.
//
// The model of biomes (Biome.h) says what lands there are, what grows and how much of it, who can feed on it and how heavy he is, warm or
// cold, furred or scaled. Here every large biome gets its grazers, its hunters and its flyers, each way of life split by size as food
// splits it: a giant where much grows, a herd, a small one between them. The body follows the load:
//
//   gravity    legs as thick as the weight asks, short under a heavy sky and long under a light one; more pairs of them where one fall kills
//   air        wings by the lift that this air gives at a speed the muscles keep; where it is thick enough, animals that float on gas
//   warmth     in the cold short necks, tails and ears under fur, in the heat ears and sails that give heat away
//   star       a hard white one makes backs pale and armoured; the ground of the planet gives the coat its colour
//   oxygen     sets how large an animal without bones grows
//
// Where it is warm and green the same loads that shaped the dinosaurs shape beasts like them (Kin): a neck as high as a heart can lift blood
// against this gravity, a hunter on two legs where a fall does not kill him, horns and collars of bone and armour where such hunters live, a
// wing of skin on one finger. They are kin to the other beasts of their planet, not to ours.
//
// What the numbers do not say (how many legs the first beast had, on how many eyes it looked) is drawn once for a planet from its seed,
// so the kinds of one planet are kin to one another and strangers to the next. Same numbers, same animals. No files, no renderer.
#include "Biome.h"
#include "Creature.h"
#include "Kindred.h"
#include "Upright.h"
#include "Minds.h"
#include "LivesBody.h"
#include "Own.h"
#include "Pelage.h"
#include <functional>
#include <string>
#include <vector>

namespace aiverse::genesis::bestiary {
using creature::Dice; using creature::V; using creature::Plan; using creature::Head; using creature::Cover; using creature::Marks; using creature::Horn;

struct Input { biome::Planet planet; std::uint64_t seed=1; std::string who; double starK=5772, airKg=1.2; V soil{.18,.12,.08}, sand{.3,.24,.16}, cover{.06,.1,.03}; bool folk=false, homes=false, small=false, upright=false, strange=false, lives=false; std::string cast; double rocks[2]{}; double radiusKm=0, ageGyr=4.5; };       // who: whose world it is (Own.h), for those who think there; folk: a people of the woods lives there; homes: in the crowns of giant trees; small: the leaf-eared folk (Folk.h); cast: beasts of a film in place of those (Pandora.h); rocks: latitude and longitude of rocks in the air; radiusKm: 0 gives the one list of old, a true size a fauna for every part of the planet (realms())
struct Range { double lo=-1e3, hi=1e3; };
enum class Way { giant, herd, small, hunter, stalker, soarer, flock, drifter, folk, home };
enum class Niche { plain, browser, digger, runner, armoured, leaper, strider, fisher, ribbon, swarm };       // how one of a part of the planet makes its living
enum class Kin { none, tyrant, tower, horned, armoured, membrane };      // like a dinosaur or a pterosaur of the Earth, and unlike
/// A part of the planet, degrees; west may lie below -180 and east over 180.
struct Box { double south=-90, north=90, west=-180, east=180; };
enum class Build { none, shelled, spiny, woolly, hoop, tumbler, rider, trade };      // bodies with files of their own, see Builds.h: new ones at the end
struct Species {
    creature::Genome genome; Way way=Way::herd; std::string name, line; double massKg=1, density=1; int biome=0;       // density: animals to a square kilometre, by the model
    int least=3, most=8; double share=1; Range warm, cover, trees{0,.97}; double low=0, top=0; bool hunts=false; Kin kin=Kin::none; double glade=0, spread=0; std::vector<int> with; double length=1, tall=1; bool dark=false, snow=false; Range sand{0,1}; std::vector<upright::Reason> why; double roost[4]{}; std::vector<Box> lands; Niche niche=Niche::plain; int realm=-1, zone=0; bool dry=false, woods=false; Build build=Build::none; std::vector<const char*> called; int telling=-1, one=0, gift=0; double fed=0, airC=15, npp=0, rise=0; int motion=0, food=0; const char* from=nullptr;      // dark: out only when no sun lights the place; snow: at home on ground that is all snow      // roost: latitude, longitude, metres over the ground there from and to: one flock always about that place      // lands: where on the globe, none: everywhere; realm: the part it belongs to, -1: known all over; zone: 0 cold, 1 mild, 2 hot; woods: keeps among trees
    // called: the nouns to choose its name from, when the build knows better than Made.h; telling: its number among ways of life (rank() of Made.h), a new one for a new build; one: kinds with the same number over 0 are one kind for whoever counts, as those of an age or a trade are; motion, food: of a trade (Trades.h), from: the second half of its name; rise: metres its ground may rise and fall within 70 m, 0: as for everybody
};

/// One land of one part of a planet, as a build sees it.
struct Ground { const Input& in; const biome::Biome& biome; Box part; int realm, zone; bool dry, hunted; double npp, warmC, G, oxygen, grazerKg, hunterKg, age, wind; };      // hunted: there are hunters; age: how ripe this life is, 0..1; wind: metres a second over open ground, of a usual day
/// shape: gives the body its form and the kind its words; called again with other dice when the body is too like another.
struct Offer { Way way; double kg; std::function<void(Species&, Dice&)> shape; };
using Give=std::function<void(const Offer&)>;

namespace detail {
inline V tone(V c, double hue, double rich, double light) {       // turned about the grey axis, richer, to a given lightness
    const double a=hue, co=std::cos(a), si=std::sin(a), k=(1-co)/3, q=std::sqrt(1./3)*si; const V r{c.x*(co+k)+c.y*(k-q)+c.z*(k+q),c.x*(k+q)+c.y*(co+k)+c.z*(k-q),c.x*(k-q)+c.y*(k+q)+c.z*(co+k)};
    const double m=(r.x+r.y+r.z)/3; V o{std::max(.004,m+(r.x-m)*rich),std::max(.004,m+(r.y-m)*rich),std::max(.004,m+(r.z-m)*rich)}; const double low=.17*std::max({o.x,o.y,o.z}); o={std::max(o.x,low),std::max(o.y,low*1.3),std::max(o.z,low)};      // no hide is a pure paint
     const double l=.3*o.x+.6*o.y+.1*o.z; o=o*(light/std::max(l,1e-6)); const double top=std::max({o.x,o.y,o.z}); return top>.9 ? o*(.9/top) : o; }
/// The kin all beasts of one kind of body come from.
struct Line { Plan plan=Plan::walker; int legs=2, eyes=2; double sprawl=0, tail=1, hue=0; bool hard=false; V accent; Head heads[3]{Head::snout,Head::beak,Head::blunt}; };
}

/// Life is not the same all round a planet: seas, mountains and distance part it, and each part has kinds of its own beside those known everywhere.
/// More land gives more parts, slowly, as the count of kinds grows with the area of islands on the Earth (power .25 to .3).
inline std::vector<Box> realms(const Input& in, bool sea=false) {
    const double area=std::pow(in.radiusKm/6371,2.), ocean=std::clamp(double(in.planet.env.ocean_permille)/1000,0.,1.), part=sea ? ocean/.71 : (1-ocean)/.29; std::vector<Box> all; if (in.radiusKm<=0 || part<=0) return all;
    const double want=std::clamp(18*std::pow(area*part,.3),5.,30.); const int rows=want<9 ? 3 : want<20 ? 5 : 6; Dice d(in.seed^(sea ? 0x5ea1ull : 0x1a4dull));
    for (int r=0;r<rows;++r) { const double a=std::asin(-1+2.*r/rows)*180/creature::kPi, b=std::asin(-1+2.*(r+1)/rows)*180/creature::kPi, turn=d.in(0,360); const int n=std::max(2,int(std::lround(want/rows)));
        for (int k=0;k<n;++k) { const double w=360./n, west=std::fmod(turn+k*w,360)-180; all.push_back({a,b,west,west+w}); } }
    return all; }
/// How long life had to split into kinds: a young one has few.
inline double ripe(const Input& in) { return .35+.65*creature::smooth(.5,4.,in.ageGyr); }

/// 0: one body twice, 1: nothing in common. What is seen first counts: the plan, legs, size, head and crown; colours least.
inline double unlike(const creature::Genome& a, const creature::Genome& b, double kgA, double kgB) {
    if (a.plan!=b.plan || a.roll!=b.roll) return 1; const auto far=[](double x, double y, double full) { return std::min(1.,std::fabs(std::log(std::max(x,1e-3)/std::max(y,1e-3)))/std::log(full)); }; const auto no=[](bool same) { return same ? 0. : 1.; }; const auto on=[&](double x, double y) { return no((x>0)==(y>0)); };
    const auto of=[](double x, const creature::Genome& g) { return x/std::max(g.trunk,1e-3)+.05; }; const auto hue=[](V c, V e) { const V u{std::cbrt(c.x)-std::cbrt(e.x),std::cbrt(c.y)-std::cbrt(e.y),std::cbrt(c.z)-std::cbrt(e.z)}; return std::min(1.,creature::len(u)/.35); };
    return .16*far(kgA,kgB,12)+.13*no(a.legs==b.legs && a.wings==b.wings)+.10*no(a.head==b.head)+.09*no(a.horn==b.horn)+.09*no(a.cover==b.cover)+.05*no(a.marks==b.marks)+.09*far(of(a.hip+a.span,a),of(b.hip+b.span,b),2.2)+.07*far(of(a.neck,a),of(b.neck,b),3.5)+.05*far(of(a.tail,a),of(b.tail,b),4)+.09*(on(a.sail,b.sail)+on(a.hump,b.hump)+on(a.shield,b.shield)+on(a.spines,b.spines)+on(a.ears,b.ears)+on(a.mane,b.mane)+on(a.foreleg,b.foreleg)+on(a.whip,b.whip))/2+.08*hue(a.base,b.base)+.30*on(a.shell,b.shell)+.10*no(a.shell==b.shell)+.25*on(a.quills,b.quills)+(a.quills>0 && b.quills>0 ? .10*far(of(a.quills,a),of(b.quills,b),3) : 0)+.12*on(a.fans,b.fans)+.07*on(a.pipes,b.pipes)+.07*on(a.feelers,b.feelers)+.05*on(a.sac,b.sac)+.03*on(a.ocelli,b.ocelli)
        +.16*no(a.tailForm==b.tailForm)+.14*no(a.nip==b.nip)+.12*on(a.comb,b.comb)+.10*on(a.spade,b.spade)+.10*on(a.probe,b.probe)+.20*on(a.web,b.web)+.10*on(a.gills,b.gills)+.35*on(a.coil,b.coil)+.08*on(a.brood,b.brood); }

/// Fur by the place a kind lives in, its colour by Pelage.h and its length by the climate: short in the heat, long where the middle of its warmth is below frost. The small wear less of it, or they could not walk.
inline void dressed(Species& s, const Input& in, std::uint64_t other=0) {
    auto& c=s.genome; if (c.cover==creature::Cover::fur && c.plan==creature::Plan::walker && s.way<Way::folk && !c.shell && !c.roll) {
        const auto& env=in.planet.env; const pelage::World w{in.starK,double(env.light_permille)/1000,in.soil,in.sand,in.cover}; const double warm=s.airC*.5+(std::max(s.warm.lo,-60.)+std::min(s.warm.hi,45.))*.25;
        const auto p=pelage::of(w,{s.massKg,warm,s.npp,s.dry,s.woods,s.snow,s.dark,c.quills>0},c.seed+other*0x9e3779b97f4a7c15ull); c.base=p.back; c.belly=p.belly; c.mark=p.mark; c.contrast*=p.contrast; c.dye=p.dye; c.bleach=p.bleach; c.winter=p.winter;
        if (s.gift==7) { c.base=creature::mix(c.base,in.cover,.50); c.mark=creature::mix(c.mark,in.cover*.5,.4); c.winter=0; }      // algae live in it
    }
    if (c.cover!=creature::Cover::fur || c.plan!=creature::Plan::walker || s.way>=Way::folk || c.coat>0 || c.shag>0 || c.quills>0 || c.shell || c.roll || c.span>0) return;
    c.wool=std::clamp((20-(s.warm.lo+s.warm.hi)/2)/30,0.,1.)*std::clamp(.55+.25*std::log10(std::max(s.massKg,1.)),.6,1.);
}
/// All kinds of a planet. Those that were told apart by colour alone must be so in their new one: whoever comes too near to another tries further draws of its lot.
inline void dressed(std::vector<Species>& all, const Input& in) {
    std::vector<std::size_t> furred; for (std::size_t i=0;i<all.size();++i) { const Species was=all[i]; dressed(all[i],in); if (all[i].genome.dye.x<=0) continue;
        const auto near=[&](const Species& s) { double d=1; for (std::size_t k:furred) d=std::min(d,unlike(s.genome,all[k].genome,s.massKg,all[k].massKg)); return d; };
        double best=was.realm<0 ? 1 : near(all[i]); for (std::uint64_t n=1;best<.15 && n<=40;++n) { Species s=was; dressed(s,in,n); if (const double d=near(s);d>best) { best=d; all[i]=std::move(s); } }
        furred.push_back(i); }
}

/// The people of the woods: upright, with two pairs of arms, one to climb and one to work, under a coat of long locks that the rain runs down.
/// Weight from food as for beasts of that size; legs and arms from gravity, the coat from warmth, its colour from the leaves they hide among. They live in glades and at the edges, where the light comes down.
inline Species people(const Input& in) {
    using namespace detail; Species s; s.way=Way::folk; auto& c=s.genome; c.seed=in.seed^0xf01cull; Dice d(c.seed); const double G=double(in.planet.env.gravity_mg)/1000, t=double(in.planet.env.temperature_C), cold=creature::smooth(24,4,t), tall=d.in(1.02,1.12)*std::pow(G,-.18), stout=std::pow(G,.30);
    c.plan=Plan::upright; c.cover=Cover::fur; c.marks=Marks::plain; c.gravity=G*9.80665; c.legs=1; c.arms=2; c.eyes=2; c.hip=.88*tall; c.trunk=.64*tall; c.wide=.49*tall*stout; c.deep=.35*tall*stout; c.thick=.112*tall*stout; c.neck=.05*tall; c.skull=.32*tall; c.arm=d.in(.95,1.08)*tall; c.shag=(.14+.08*cold)*d.in(.95,1.15); c.eye=c.skull*(in.starK<3900 ? .135 : .11); c.ears=c.skull*d.in(.65,.95); c.gloss=.7;
    c.base=tone(creature::mix(in.cover,in.soil,.30),d.in(-.25,.25),.75,.105); c.belly=tone(creature::mix(in.cover,in.soil,.6),0,.45,.40); c.mark=tone(c.base,0,.8,.034); c.accent=tone(in.cover,d.in(2.,4.2),1.5,.24);
    s.massKg=1000*.55*c.trunk*c.wide*c.deep*1.9; c.speed=.36*std::sqrt(c.gravity*c.hip); s.density=1; s.least=4; s.most=9; s.share=16; s.warm={-5,45}; s.cover={0,1}; s.trees={.12,.75}; return s; }

/// The leaf-eared folk of a mossy moon, up to a man's waist: one with a lamp on a pole, one who gathers, the eldest and a child.
inline Species leafEared(const Input& in, int guise) {
    using namespace detail; Species s; s.way=Way::folk; auto& c=s.genome; c.seed=in.seed^(0x1eafull+std::uint64_t(guise)*0x9e37ull); Dice d(c.seed); const double G=double(in.planet.env.gravity_mg)/1000, tall=(guise==4 ? .60 : guise==3 ? .92 : 1.0)*d.in(.98,1.03), head=guise==4 ? 1.22 : 1;
    c.plan=Plan::upright; c.guise=guise; c.cover=Cover::fur; c.marks=Marks::plain; c.gravity=G*9.80665; c.legs=1; c.arms=1; c.eyes=2; c.hip=.34*tall; c.trunk=.33*tall; c.wide=.255*tall; c.deep=.235*tall; c.thick=.066*tall; c.neck=.055*tall; c.skull=.225*tall*head; c.arm=.40*tall; c.eye=c.skull*.115; c.ears=c.skull*1.25; c.brush=.78*tall; c.gloss=.9;
    static constexpr V base[]{{.050,.075,.088},{.082,.090,.042},{.200,.195,.215},{.150,.135,.085}}, belly[]{{.42,.37,.27},{.44,.37,.22},{.55,.53,.50},{.50,.42,.28}}, mark[]{{.014,.019,.026},{.026,.024,.014},{.050,.048,.060},{.045,.036,.024}}, accent[]{{.42,.17,.045},{.40,.24,.05},{.30,.16,.12},{.45,.22,.08}};
    const auto i=std::size_t(guise-1); c.base=base[i]; c.belly=belly[i]; c.mark=mark[i]; c.accent=accent[i];
    s.massKg=guise==4 ? 5 : 15; c.speed=.36*std::sqrt(c.gravity*c.hip); s.density=1; s.least=guise==1 ? 2 : 1; s.most=guise==1 ? 4 : 2; s.share=16; s.warm={-5,45}; s.cover={0,1}; s.trees={.30,.85}; return s; }

/// One like us (Kindred.h, Hominid.h): a man, a woman, an elder or a child. Size and girth follow the planet, the face its forebears, the skin the star and the ground.
inline Species kindredOf(const Input& in, const kindred::Traits& t, int guise) {
    using namespace detail; namespace P=creature::hominid; Species s; s.way=Way::folk; auto& c=s.genome; auto& f=c.face; Dice all(t.seed), d(t.seed^(0x5bd1e995ull*std::uint64_t(guise))); const bool child=guise==P::Child, woman=guise==P::Woman, old=guise==P::Elder; const auto mix=[](double a, double b, double v) { return a+(b-a)*v; };
    // Whose descendants they are: where little pulls down, of plumed ones; in dry or cold land, of furred ones; in warm wet land, of bare ones with a crest.
    const int kin=f.kin=t.gravity<.45 ? P::Plumed : in.planet.env.rain_mm<600 || t.warmC<8 ? P::Furred : P::Crested; const bool fur=kin==P::Furred, bird=kin==P::Plumed;
    const double tall=t.heightM*(child ? .62 : woman ? .955 : old ? .955 : 1)*d.in(.985,1.015); c.seed=t.seed^(0x9e37ull*std::uint64_t(guise)); c.plan=Plan::upright; c.guise=guise; c.cover=fur ? Cover::fur : bird ? Cover::feathers : Cover::skin; c.marks=Marks::plain; c.gravity=t.gravity*9.80665; c.legs=1; c.arms=1; c.eyes=2; c.trunk=tall;
    c.hip=(fur ? .440 : bird ? .530 : .490)*tall*(child ? .92 : 1); c.wide=t.girth*(child ? 1.02 : woman ? .95 : old ? .96 : 1); c.deep=.085; c.thick=.050*std::sqrt(t.girth); c.neck=.05*tall; c.arm=(fur ? .390 : bird ? .400 : .425)*tall; c.skull=tall*(fur ? .178 : bird ? .150 : .142)*(child ? 1.32 : woman ? .975 : 1)*d.in(.985,1.015); c.eye=c.skull*(fur ? .106 : bird ? .128 : .112)*t.bigEyes*(child ? 1.08 : 1); c.ears=c.skull*(fur ? mix(.95,1.35,t.longEars) : bird ? .42 : .92)*(child ? .8 : woman ? .92 : 1); c.gloss=.6;
    // The kin share a face; each one differs from it a little.
    const auto own=[&](double lo, double hi, double each) { return all.in(lo,hi)+d.in(-each,each); }; f.fingers=std::clamp(t.fingers,3,fur ? 5 : 4); f.muzzle=std::clamp(mix(.15,.85,t.snout)*(child ? .35 : 1)+d.in(-.06,.06),0.,1.); f.broad=own(.97,1.05,.015); f.neck=fur ? .012 : bird ? .050 : .055; f.tail=(fur ? own(.42,.50,.01) : bird ? .17 : own(.52,.62,.01))*(child ? .9 : 1); f.heel=fur ? .115 : bird ? .165 : .135; f.hand=fur ? 1.12 : 1; f.foot=(fur ? 1.10 : 1.05)*(1+.06*(t.gravity-1)); f.marks=all.in(.45,1); f.hem=fur ? .33 : bird ? .39 : .37; f.waist=.60;
    {   const V land_=creature::mix(in.sand,in.soil,all.in(.2,.6)); const double pale=mix(1.12,.62,t.dark); const V earth=creature::mix(V{.42,.20,.075},land_,.35), leaf=creature::mix(V{.075,.21,.20},in.cover,.25), slate=creature::mix(V{.20,.23,.32},land_,.18); const double hue=all.in(-.16,.16);
        c.base=tone(fur ? earth : bird ? slate : leaf,hue,fur ? 1.05 : 1.1,(fur ? .25 : bird ? .24 : .17)*pale); c.belly=tone(fur ? V{.62,.50,.36} : bird ? V{.62,.58,.52} : V{.58,.52,.34},hue*.4,.95,(fur ? .60 : bird ? .60 : .46)*mix(1.06,.86,t.dark)); c.mark=tone(fur ? V{.09,.045,.028} : bird ? V{.05,.055,.085} : V{.025,.060,.075},hue,1,fur ? .045 : .045);
        static constexpr V dyes[]{{.62,.18,.045},{.70,.36,.050},{.50,.075,.085},{.62,.24,.16}}; c.accent=tone(dyes[all.pick(4)],0,1,.27); f.blood=fur ? V{.52,.27,.21} : V{.55,.27,.21}; f.horn=V{.36,.25,.115}; }
    f.garb=t.stage>=sapience::Stage::toolMaker; f.strap=all.luck(.4); f.furs=t.warmC<8 && !fur; c.speed=.45*std::sqrt(c.gravity*c.hip); s.massKg=t.massKg*(child ? .33 : woman ? .86 : 1); s.density=1; s.least=1; s.most=guise==P::Man || guise==P::Woman ? 3 : 1; s.share=16; s.warm={t.coldC,t.hotC}; s.cover={0,1}; s.trees={0,.6}; return s; }
/// Colours and clothes of a people that stands as we do. The skin takes after the ground, the leaves or the dusk the forebears hid in; where they had rather be seen, luck turns the hue. The clothes follow the weather, the work and the body.
/// A pigment of their own over what the planet makes of a skin: it colours the pale and leaves the coloured as they are.
struct Dye { V pigment; double full=0; V operator()(V k, double by=1) const { const auto l=[](V c) { return .3*c.x+.6*c.y+.1*c.z; }; const double hi=std::max({k.x,k.y,k.z}), lo=std::min({k.x,k.y,k.z}), sat=hi>0 ? (hi-lo)/hi : 0; return creature::mix(k,pigment*(l(k)/std::max(.12,l(pigment))),full*by*std::clamp(1-sat/.45,0.,1.)); } };
inline Dye dye(double hue, double full) { return {V{.5+.5*std::cos(hue),.5+.5*std::cos(hue-2.0944),.5+.5*std::cos(hue+2.0944)},full}; }
inline void dressed(const Input& in, const upright::Shape& u, creature::Genome& c) {
    using namespace detail; auto& f=c.face; auto& o=f.own; auto& w=o.wear; Dice all(u.seed^0xc01c); const auto& l=u.life; const auto mix=[](double a, double b, double v) { return a+(b-a)*v; };
    const V earth=creature::mix(V{.42,.185,.095},creature::mix(in.sand,in.soil,.4),.25), leaf=creature::mix(V{.055,.30,.27},in.cover,.22), bark{.40,.145,.050}, shade{.085,.085,.215}, sky{.10,.28,.30}, pale{.40,.37,.44}, snow{.52,.50,.50};
    const double k[]{l.run+.8*l.dig,l.swim,l.climb,l.browse,u.wings ? 3. : 0.,u.dim*4,u.cold*1.2}; const V of[]{earth,leaf,bark,shade,sky,pale,snow}; V base{}; double sum=1e-6; for (int i=0;i<7;++i) { base=base+of[i]*(k[i]*k[i]); sum+=k[i]*k[i]; } base=base*(1/sum);
    const double shown=all.luck(.30+.25*std::max({l.climb,l.swim,l.browse,double(u.wings>0)})) ? all.in(-.42,.42) : all.in(-.05,.05), lum=mix(.44,.13,u.dark)*mix(1,1.25,u.plates);
    c.base=tone(base,shown*(1-u.dim),all.in(.95,1.2),lum); c.belly=tone(creature::mix(base,V{.62,.54,.34},.62),shown*.5,.85,std::min(.58,mix(.58,.42,u.dark))); if (l.browse>.6 || u.dim>.5) c.belly=tone(creature::mix(base,V{.52,.48,.50},.75),shown*.4,.8,.48); c.mark=tone(base,shown+all.in(-.04,.04),1.1,mix(.075,.038,u.dark)); const auto lum_=[](V k) { return .3*k.x+.6*k.y+.1*k.z; };
    static constexpr V dyes[]{{.66,.115,.050},{.70,.38,.070},{.10,.30,.33},{.74,.30,.05},{.30,.10,.34},{.62,.14,.22},{.16,.34,.12}}; { Dice pg(u.seed^0x91637); const double at=pg.in(0,6.2832), full=u.dim>.5 ? pg.in(.15,.60) : pg.in(.15,.55); const Dye own=dye(at,full);      // each throw in a line of its own: compilers take the arguments of one call in different orders
        const double turn=pg.in(-1.1,1.1)*(1-u.dim); c.base=own(tone(c.base,turn,1.,.3*c.base.x+.6*c.base.y+.1*c.base.z)); c.belly=own(c.belly,.8); c.mark=own(c.mark,.8); } if (u.black>0) { const double k=u.black; const auto sink=[&](V v, double to) { return v*(mix(lum_(v),to,k)/std::max(1e-4,lum_(v))); }; c.base=sink(c.base,.036); c.belly=sink(c.belly,.060); c.mark=sink(c.mark,.010); } { const V& of_=dyes[all.pick(7)]; const double turn=all.in(-.04,.04); c.accent=tone(of_,turn,1,.25); } f.blood=u.blueBlood ? V{.20,.36,.58} : V{.58,.23,.18}; f.horn=V{.36,.25,.115}; f.blood=f.blood*mix(1,.22,u.black);
    static constexpr V eyes[]{{.46,.27,.045},{.42,.30,.06},{.30,.115,.030},{.20,.36,.46},{.52,.33,.030},{.18,.36,.14},{.40,.14,.30}}; o.iris=eyes[all.pick(7)]; if (l.night>.7 && u.black<=.3) o.iris={.10,.055,.06}; if (l.night>.6 && u.black>.3) o.iris={.56,.55,.40};      // an eye that is hardly used keeps no pigment
   
    // Cloth of what grows there: undyed, a little of the dye of the people in it.
    const V dye=c.accent*(1/std::max({c.accent.x,c.accent.y,c.accent.z,1e-3})); w.trim=dye*mix(1,.45,u.black); { const V plain=all.luck(.35) ? V{.74,.66,.50} : V{.62,.55,.44}; const double much=all.in(.05,.28); w.cloth=creature::mix(plain,dye,much)*mix(1,.30,u.black); } Dice cut(u.seed^0xfa5410); const int way=cut.pick(3); const double much=cut.in(.0,.55); const bool tail=u.tail>.1;
    if (u.wings) { w.body=4; w.low=3; w.beads=true; w.pouches=2; }
    else if (u.cold>.4) { w.legs=1; w.boots=u.toe<1.6; w.body=2; w.shoulders=2; w.pouches=1; w.cloth=creature::mix(w.cloth,V{.42,.30,.22},.4); }
    else if (u.heavy>.5) { w.low=1; w.straps=2; w.cuffs=all.luck(.7); w.beads=all.luck(.7); }
    else if (l.swim>.55 && u.wet>.4) { w.low=2; w.shoulders=all.luck(.75) ? 3 : 0; w.straps=1; w.beads=all.luck(.6); w.cloth=creature::mix(V{.40,.46,.16},dye,all.in(.05,.25)); }
    else if (u.dry>.5) { w.legs=2; w.body=way==0 ? 3 : 5; if (way==1) { w.shoulders=2; w.legs=0; } if (way==2 && cut.luck(.5)) { w.body=0; w.low=3; w.straps=1; w.beads=true; } w.sash=all.luck(.75); w.cuffs=all.luck(.3); w.cloth=creature::mix(V{.86,.70,.48},dye,all.in(.0,.15)); }
    else if (l.browse>.6) { w.body=way==0 ? 2 : way==1 ? 5 : 3; if (way) w.legs=w.body==3 ? 0 : 2; else w.legs=1; w.shoulders=all.luck(.75) ? 2 : 1; w.collar=true; w.beads=all.luck(.4); }
    else if (l.climb>.55) { w.legs=way==2 ? 2 : 1; w.body=way==0 ? 0 : 1; if (way==2) w.low=3; w.shoulders=1; w.straps=2; w.cuffs=true; w.collar=all.luck(.7); w.pouches=3; }
    else if (l.night>.6) { w.legs=1; w.boots=true; w.body=1; w.shoulders=1; w.waistcoat=way!=0; w.straps=1; w.loops=way!=0; if (way==0) w.body=2; if (way==1) w.shoulders=0; w.collar=all.luck(.7); w.pouches=2; }
    else { w.legs=1; w.boots=u.toe<1.6; w.body=way==0 ? 5 : way==1 ? 1 : 2; if (way==0) w.legs=2; w.shoulders=way==1 ? 0 : 1; w.waistcoat=way==1; w.sash=way==0; w.collar=true; w.beads=all.luck(.6); w.pouches=1+all.pick(2); }
    if (tail && w.legs==1) { w.legs=2; if (w.body==1) w.low=3; } if (u.neck>.06) w.collar=true; w.cloth=creature::mix(w.cloth,dye*std::max({w.cloth.x,w.cloth.y,w.cloth.z}),much);
}
/// One of a people that stands as we do (Upright.h, UprightBody.h): man, woman, elder or child of the one shape.
inline Species uprightOf(const Input& in, const upright::Shape& u, int guise) {
    using namespace detail; namespace P=creature::hominid; Species s; s.way=Way::folk; s.why=u.why; auto& c=s.genome; auto& f=c.face; auto& o=f.own; Dice d(u.seed^(0x5bd1e995ull*std::uint64_t(guise))); const bool child=guise==P::Child, woman=guise==P::Woman, old=guise==P::Elder;
    const double tall=u.heightM*(child ? .62 : woman ? .965 : old ? .96 : 1)*d.in(.985,1.015);
    c.seed=u.seed^(0x9e37ull*std::uint64_t(guise)); c.plan=Plan::upright; c.guise=guise; c.cover=Cover::skin; c.marks=Marks::plain; c.gravity=double(in.planet.env.gravity_mg)/1000*9.80665; c.legs=1; c.arms=u.arms; c.wings=u.wings; c.eyes=u.eyes; c.trunk=tall; c.hip=u.hip*tall*(child ? .88 : 1); c.wide=u.girth*(child ? 1.04 : woman ? .95 : old ? .95 : 1); c.deep=.085; c.thick=u.thick; c.neck=.05*tall; c.arm=u.arm*tall*(child ? .93 : 1); c.skull=u.head*tall*(child ? 1.46 : 1)*d.in(.985,1.015); c.eye=c.skull*u.eye*(child ? 1.10 : woman ? 1.03 : 1); c.ears=c.skull*u.ears*(child ? .8 : 1); c.gloss=.6;
    f.kin=P::Upright; f.fingers=u.fingers; f.hand=u.hand; f.foot=u.foot; f.neck=.05; f.garb=1; f.hem=.33; f.waist=.60;
    o.dome=u.dome; o.back=u.back; o.face=u.face; o.jaw=u.jaw; o.chin=u.chin; o.brow=u.brow; o.muzzle=u.muzzle; o.lobes=u.lobes*(child ? .7 : 1); o.ridge=u.ridge*(child ? .6 : woman ? .9 : 1); o.skew=u.skew; o.across=u.across; o.stern=u.stern; o.deep=u.deep; o.fangs=u.fangs*(child ? .4 : 1); o.eye={u.eyeX,u.eyeY,.09}; o.look={u.aside,u.eyeY>.05 ? .08 : 0.,1}; o.lid=u.lid; o.ball=c.eye/c.skull; o.eyes=u.eyes; o.pupil=u.pupil; if (u.eyes==3) { o.more={0,std::max(.21,u.eyeY+.24),.05}; o.wide={0,.30,1}; o.few=.62; } else if (u.eyes==4) { o.more={u.eyeX+.075,u.eyeY+.155,.0}; o.wide={.85,.45,1}; o.few=.50; }
    o.nose=u.nose; o.broad=u.broad; o.trunk=u.trunk; o.mouth=u.mouth; o.low=u.low; o.smile=u.smile; o.lips=u.lips; o.folds=u.folds; o.throat=u.throat; o.neck=u.neck; o.shoulder=u.shoulder; o.hip=u.pelvis; o.belly=u.belly; o.stoop=u.stoop; o.toe=u.toe; o.tail=u.tail; o.ear=u.ear; o.point=u.point; o.web=u.web; o.mane=u.mane; o.horns=u.horns; o.curl=u.curl; o.gills=u.gills; o.hood=u.hood; o.knobs=u.knobs;
    o.spots=u.spots; o.spot=u.spot; o.core=u.core; o.bands=u.bands; o.coat=u.coat; o.veins=u.veins; o.plates=u.plates; o.gloss=u.gloss; o.saddle=u.saddle; o.strokes=u.strokes; o.stripe=u.stripe; o.eyeband=u.eyeband; o.bib=u.bib; o.pale=u.pale; o.shade=u.black>.3 ? .60 : u.dim>.5 ? .03 : u.gloss>0 || u.wings ? .22 : .46; dressed(in,u,c);
    if (woman) { o.jaw*=.93; o.brow*=.5; o.lips*=1.15; o.shoulder*=.93; o.hip*=1.06; o.horns*=.7; } if (old) { o.folds=std::min(1.,o.folds+.45); o.stoop+=.95; o.lid*=.86; o.belly=std::max(o.belly,.15); auto& w=o.wear; if (!u.wings) { w.body=3; w.legs=w.low=0; w.waistcoat=false; w.sash=true; w.straps=0; if (w.shoulders<2) w.shoulders=2; w.pouches=1; } w.collar=true; }      // years bend the back; the long robe and the shawl keep a body warm that makes less heat
    if (child) { o.jaw*=.85; o.brow*=.3; o.dome=std::min(1.,o.dome+.25); o.folds*=.4; o.horns*=.25; o.muzzle*=.5; o.knobs*=.7; o.mane*=.6; auto& w=o.wear; w.straps=w.pouches=0; w.cuffs=w.waistcoat=w.loops=w.sash=w.boots=w.beads=false; if (w.shoulders==1 || w.shoulders==3) w.shoulders=0; if (w.body==2 || w.body==3) w.body=1; }      // the brain is nearly grown when the limbs are not
    c.speed=.45*std::sqrt(c.gravity*c.hip)*(old ? .75 : 1); s.massKg=u.massKg*(child ? .33 : woman ? .88 : 1); s.density=1; s.least=1; s.most=guise==P::Man || guise==P::Woman ? 3 : 1; s.share=16; const double T=double(in.planet.env.temperature_C); s.warm={T-25,T+22}; s.cover={0,1}; s.trees={0,.6}; return s; }
/// One of a people that is nothing like us (Minds.h, MindBody.h): two grown ones, an elder and a child of the one shape. u: what the planet does to any skin.
inline Species strangeOf(const Input& in, const minds::Shape& m, const upright::Shape& u, int guise) {
    using namespace detail; namespace P=creature::hominid; Species s; s.way=Way::folk; s.why=m.why; auto& c=s.genome; auto& f=c.face; auto& o=f.own; auto& w=f.form; Dice d(m.seed^(0x5bd1e995ull*std::uint64_t(guise))); const bool child=guise==P::Child, woman=guise==P::Woman, old=guise==P::Elder;
    const double tall=m.heightM*(child ? .58 : woman ? .93 : old ? 1.04 : 1)*d.in(.985,1.015); c.seed=m.seed^(0x9e37ull*std::uint64_t(guise)); c.plan=Plan::upright; c.guise=guise; c.cover=Cover::skin; c.marks=Marks::plain; c.gravity=double(in.planet.env.gravity_mg)/1000*9.80665; c.legs=1; c.arms=1; c.eyes=m.eyes; c.trunk=tall; c.hip=std::max(.1,m.clear)*tall; c.wide=m.wide*2; c.deep=m.deep*2; c.thick=m.leg*tall; c.skull=2*m.dome*tall*(child ? 1.30 : 1); c.eye=c.skull*m.eye*(child ? 1.10 : 1); c.arm=m.arm*tall*(child ? .90 : 1); c.gloss=.6;
    f.kin=P::Strange; f.fingers=m.tips; f.garb=1; o.eyes=m.eyes; o.ball=m.eye; o.lid=m.lid*(old ? .92 : 1); o.pupil=m.pupil; o.mouth=m.mouth; o.low=m.low; o.smile=m.smile; o.lips=u.lips; o.folds=u.folds;
    o.spots=u.spots; o.spot=u.spot*1.25; o.core=std::max(m.core,u.core); o.bands=u.bands; o.veins=u.veins; o.plates=std::max(m.plates,m.gloss>0 ? 0 : u.plates*.7); o.gloss=std::max(m.gloss,u.gloss); { Dice h(m.seed^0x9a7); const double k=h.roll(); if (m.core<=0) { if (k<.30) { o.spots=o.core=0; o.bands=h.in(.6,.95); } else if (k<.50) { o.spots=o.bands=o.core=0; o.saddle=std::max(o.saddle,h.in(.4,1.)); } else o.spot*=h.in(.6,1.9); } } if (o.core>0) o.spots=std::max(o.spots,.5); o.saddle=std::max(o.saddle,u.saddle); o.stripe=u.stripe; o.eyeband=u.eyeband; o.pale=std::max(.45,u.pale); o.shade=u.dim>.5 ? .05 : .30; auto v=u; v.wings=0; dressed(in,v,c); { Dice h(m.seed^0x4ce); const auto& q=m.ways; const double most=std::max({q.sea,q.bag,q.crawl,q.ring})>.99 ? 2.6 : std::max(q.hard,q.swarm)>.99 ? 2.4 : q.wing>.99 || q.herd>.99 ? 1.3 : .45, turn=h.in(-most,most); const auto l=[](V k) { return .3*k.x+.6*k.y+.1*k.z; }; Dice pg(m.seed^0x91637); const double hue=pg.in(0,6.2832), full=pg.in(.20,.66), deep=pg.luck(.45) ? pg.in(.28,.62) : pg.in(.75,1.10); const Dye dyed=dye(hue,full);      // a skin that the planet leaves pale still has a pigment of its own
        c.base=dyed(tone(creature::mix(c.base,V{.20,.17,.13},.22),turn,.95,l(c.base)*deep),1); c.belly=dyed(tone(c.belly,turn*.55,1.,l(c.belly)*std::sqrt(deep)),.5); c.mark=dyed(tone(c.mark,turn*h.in(.6,1.2),1.,l(c.mark)),.8); if (h.luck(.5)) c.accent=tone(c.accent,h.in(-2.,2.),1.,l(c.accent)); } f.blood=u.blueBlood || m.gloss>0 ? V{.24,.34,.52} : f.blood; c.wide=m.wide*2;
    w.axis=m.axis; w.clear=m.clear*(child ? .88 : old ? .90 : 1); w.wide=m.wide*(child ? 1.05 : woman ? .95 : 1); w.deep=m.deep*(child ? 1.05 : woman ? .95 : 1); w.waist=m.waist; w.dome=m.dome*(child ? 1.30 : 1); w.high=m.high; w.sweep=m.sweep; w.length=m.length*(child ? .86 : 1); w.pitch=m.pitch; w.snout=m.snout*(child ? .5 : 1); w.tail=m.tail*(child ? .8 : 1); w.legs=m.legs; w.legKind=m.legKind; w.toes=m.toes; w.reach=m.reach; w.leg=m.leg; w.knee=m.knee; w.arms=m.arms; w.armKind=m.armKind; w.tips=m.tips; w.spare=m.spare; w.arm=m.arm*(child ? .90 : 1); w.armThick=m.armThick; w.armAt=m.armAt; w.fan=m.fan;
    w.eyes=m.eyes; w.eyeOut=m.eyeOut; w.eyeUp=m.eyeUp; w.stalk=m.stalk; w.ring=m.ring; w.shell=m.shell*(child ? .7 : 1); w.crest=m.crest*(child ? .35 : woman ? .8 : old ? 1.2 : 1); w.sac=m.sac*(child ? .4 : 1); w.beard=m.beard*(old ? 1.45 : child ? .5 : 1); w.vane=m.vane; w.lift=m.lift; w.swims=m.swims; w.gills=m.gills; w.crests=m.crests; w.beards=m.beards; w.vanes=m.vanes; w.leaves=m.leaves; w.swarm=m.swarm; w.rock=m.rock*(child ? .22 : woman ? .85 : old ? 1.35 : 1); w.drums=m.drums; w.crown=m.crown; w.alike=m.alike; w.suckers=m.suckers; w.still=m.still; w.cloak=child ? 0 : m.cloak; w.belts=child ? std::min(1,m.belts) : m.belts; w.pouches=child ? 0 : m.pouches; w.harness=m.harness && !child; w.beads=(m.beads || old) && !child; w.bands=m.bands;
    c.speed=std::max(.02,m.speed*(old ? .75 : 1)); s.massKg=m.massKg*(child ? .25 : woman && !in.lives ? .80 : 1); s.density=1; s.least=1; s.most=guise==P::Man || guise==P::Woman ? 3 : 1; s.share=16; const double T=double(in.planet.env.temperature_C); s.warm={T-25,T+22}; s.cover={0,1}; s.trees={0,.6}; return s; }
/// What the beasts of a planet say of the bodies that grow there.
inline std::vector<minds::Forebear> forebears(const std::vector<Species>& all) { using K=minds::Forebear; std::vector<K> o; for (const auto& s:all) { const auto& g=s.genome; if (g.guise || s.kin!=Kin::none || s.realm>=0 || s.build!=Build::none || g.plan==Plan::upright || g.plan==Plan::home || g.plan==Plan::whirl || g.plan==Plan::seed) continue; K k; k.kind=g.plan==Plan::radial ? K::radial : g.plan==Plan::serpent ? K::serpent : g.plan==Plan::flyer ? K::flyer : g.plan==Plan::floater ? K::floater : K::walker; k.legs=g.legs; k.eyes=g.eyes; k.hard=g.cover==Cover::chitin; k.shield=g.shield>0; k.stalk=g.stalk>0; o.push_back(k); } return o; }
/// Whether those who think here stand as we do: a share of the planets, more where the forebears could rise on two legs.
inline bool standsLikeUs(const Input& in) { creature::Dice d(own::seed(in.seed,in.who)^0x71d5ull); return d.luck(.36); }
/// Where any body may come, those that Evolution.h leads to thought on two legs (Kindred.h) have their share too; absent on the other planets.
inline kindred::Traits risen(const Input& in) { const auto seed=own::seed(in.seed,in.who); return in.strange && in.upright && creature::Dice(seed^0x4b1fdull).luck(.2) ? kindred::look(in.planet,seed,in.starK,in.ageGyr) : kindred::Traits{}; }
/// Everybody of a people whose lives differ (Lives.h): the grown by sex or by work, the young of every place, and one before and after the long sleep.
struct Member { Species kind; const char* as=""; double massKg=0, heightM=0, lengthM=0; lives::Place place=lives::Place::ground; bool young=false; };
struct Family { bool present=false, stands=false; lives::Life life; std::vector<Member> all; std::vector<upright::Reason> why; double heightM=0, massKg=0; };
inline Family familyFor(const Input& in, const std::vector<Species>& beasts={}) {
    namespace P=creature::hominid; Family o; const auto seed=own::seed(in.seed,in.who); if (const auto t=risen(in);t.present) {      // they live as we do
        o.present=o.stands=true; for (int g:{P::Man,P::Woman,P::Elder,P::Child}) { Member q; q.kind=kindredOf(in,t,g); q.as=g==P::Man ? "отец" : g==P::Woman ? "мать" : g==P::Elder ? "старик" : "ребёнок"; q.young=g==P::Child; q.massKg=q.kind.massKg; q.heightM=q.kind.genome.trunk; o.all.push_back(std::move(q)); } o.massKg=o.all[0].massKg; o.heightM=o.all[0].heightM; return o; }
    const auto u=upright::look(in.planet,seed,in.starK,in.ageGyr,in.airKg); minds::Shape m; o.stands=in.upright && (!in.strange || standsLikeUs(in)); if (!o.stands) m=minds::look(in.planet,seed,in.starK,in.ageGyr,in.airKg,forebears(beasts)); if (!(o.stands ? u.present : m.present)) return o; o.present=true; o.why=o.stands ? u.why : m.why; o.heightM=o.stands ? u.heightM : m.heightM; o.massKg=o.stands ? u.massKg : m.massKg;
    const auto body=o.stands ? lives::grown(u) : lives::grown(m); o.life=lives::look(in.planet,seed^0x11febull,in.starK,in.airKg,body); const auto& l=o.life; using R=lives::Role;
    const auto put=[&](const char* as, int guise, double kg, R role, int season=0) { Member q; q.as=as; q.place=body.place; const double part=guise==P::Child ? .33 : 1, short_=guise==P::Child ? .6 : 1; q.young=guise==P::Child; if (o.stands) { auto v=lives::sized(u,kg,role); if (season) v=season>0 ? lives::fattened(v,l.winter.fat) : lives::starved(v); q.kind=uprightOf(in,v,guise); q.massKg=v.massKg*part; q.heightM=v.heightM*short_; } else { auto v=body.many ? m : lives::sized(m,kg,role); if (season) v=season>0 ? lives::fattened(v,l.winter.fat) : lives::starved(v); q.kind=strangeOf(in,v,u,guise); q.massKg=v.massKg*part; q.heightM=v.heightM*short_; } o.all.push_back(std::move(q)); };
    if (l.castes) for (const auto& r:l.ranks) put(r.role==R::breeder ? "мать" : r.role==R::guard ? "сторож" : r.role==R::nurse ? "нянька" : "копатель",r.role==R::breeder ? P::Woman : P::Man,r.massKg,r.role); else if (body.many || l.ranks.size()<2) put("взрослый",P::Man,body.massKg,R::worker); else { put("мать",P::Woman,l.ranks[0].massKg,R::mother); put("отец",P::Man,l.ranks[1].massKg,R::father); }
    if (l.winter.sleep && l.winter.fat>.10 && !body.many) { const double kg=l.castes ? body.massKg : l.ranks[1].massKg; put("перед сном",P::Man,kg,l.castes ? R::worker : R::father,1); put("после сна",P::Man,kg,l.castes ? R::worker : R::father,-1); }
    if (l.twoBodies()) { for (std::size_t i=0;i+1<l.stages.size();++i) { minds::Shape root=m; if (o.stands) { root.eyes=u.eyes; root.pupil=u.pupil; root.legKind=1; root.seed=u.seed; } const auto y=lives::young(root,l.stages[i],seed); Member q; q.as=i ? "подросток" : "ребёнок"; q.young=true; q.place=l.stages[i].place; q.kind=strangeOf(in,y,u,P::Man); q.massKg=y.massKg; q.heightM=y.heightM; if (y.axis) q.lengthM=y.heightM*(y.length+y.tail+.5); o.all.push_back(std::move(q)); } } else put("ребёнок",P::Child,l.ranks.empty() ? body.massKg : std::min(l.ranks.front().massKg,l.ranks.back().massKg),l.castes ? R::worker : R::mother);
    for (auto& q:o.all) { for (const auto& r:l.why) q.kind.why.push_back({r.what,r.why}); const std::string_view as=q.as; if (l.castes) q.kind.line=as=="копатель" ? "Копатель. Таких в доме больше всего: они добывают еду и роют ходы." : as=="сторож" ? "Сторож. Он крупнее других и охраняет вход в дом." : as=="нянька" ? "Нянька. Она невелика, проходит по узким ходам и растит детей." : ""; }
    return o; }
/// Those of them one meets on the street: not the one mother of a great house, nor the young that live elsewhere.
inline std::vector<Species> street(const Family& f) { std::vector<Species> o; for (const auto& q:f.all) if (q.kind.way==Way::folk && !(q.young && f.life.twoBodies()) && !(f.life.castes && q.massKg==f.life.ranks[0].massKg) && std::string_view(q.as)!="перед сном" && std::string_view(q.as)!="после сна") o.push_back(q.kind); return o; }

/// All of them, for a planet that has them; empty else.
inline std::vector<Species> kindredFor(const Input& in, const std::vector<Species>& beasts={}) { std::vector<Species> o; const auto seed=own::seed(in.seed,in.who);
    if (const auto t=risen(in);t.present) { for (int g:{creature::hominid::Man,creature::hominid::Woman,creature::hominid::Elder,creature::hominid::Child}) o.push_back(kindredOf(in,t,g)); return o; }
    if (in.lives && (in.strange || in.upright)) return street(familyFor(in,beasts));
    if (in.strange && !(in.upright && standsLikeUs(in))) { const auto m=minds::look(in.planet,seed,in.starK,in.ageGyr,in.airKg,forebears(beasts)); if (m.present) { const auto u=upright::look(in.planet,seed,in.starK,in.ageGyr,in.airKg); for (int g:{creature::hominid::Man,creature::hominid::Woman,creature::hominid::Elder,creature::hominid::Child}) o.push_back(strangeOf(in,m,u,g)); } return o; }
    if (in.upright) { const auto u=upright::look(in.planet,seed,in.starK,in.ageGyr,in.airKg); if (u.present) for (int g:{creature::hominid::Man,creature::hominid::Woman,creature::hominid::Elder,creature::hominid::Child}) o.push_back(uprightOf(in,u,g)); return o; } const auto t=kindred::look(in.planet,in.seed,in.starK,in.ageGyr,in.folk || in.small || !in.cast.empty()); if (t.present) for (int g:{creature::hominid::Man,creature::hominid::Woman,creature::hominid::Elder,creature::hominid::Child}) o.push_back(kindredOf(in,t,g)); return o; }

/// Their homes: giant trees round a glade, with decks, huts and stairs in the crown. How high a trunk may stand is set by gravity.
inline Species homes(const Input& in) {
    using namespace detail; Species s; s.way=Way::home; auto& c=s.genome; c.seed=in.seed^0x40e5ull; Dice d(c.seed); const double G=double(in.planet.env.gravity_mg)/1000, H=std::clamp(d.in(40,46)*std::pow(G,-.40),26.,72.);
    c.plan=Plan::home; c.gravity=G*9.80665; c.eyes=0; c.trunk=H; c.wide=H*d.in(.046,.054); c.deep=H*d.in(.36,.42); c.legs=H>50 ? 4 : 3; c.arms=6+d.pick(3); c.shag=H*d.in(.054,.062); c.gloss=.8; c.speed=1;
    c.base=tone(in.soil,d.in(-.15,.15),.8,.125); c.belly=tone(in.soil,d.in(.0,.2),1.3,.27); c.mark=tone(in.cover,d.in(-.15,.15),1.15,.070); c.accent=tone(in.cover,d.in(1.6,2.6),1.5,.17);
    s.massKg=600*creature::kPi*c.wide*c.wide*H*.42; s.density=.4; s.least=4; s.most=7; s.share=1; s.warm={-5,45}; s.cover={0,1}; s.trees={.12,.75}; s.glade=c.wide*8; s.spread=H*1.45; return s; }

/// The home of the leaf-eared folk: a broad tree with woven drops under its limbs (Nests.h).
inline Species nests(const Input& in) {
    using namespace detail; Species s; s.way=Way::home; auto& c=s.genome; c.seed=in.seed^0x4e575ull; Dice d(c.seed); const double G=double(in.planet.env.gravity_mg)/1000, H=std::clamp(d.in(16,18)*std::pow(G,-.40),14.,21.);
    c.plan=Plan::home; c.guise=1; c.gravity=G*9.80665; c.eyes=0; c.trunk=H; c.wide=H*d.in(.058,.064); c.deep=H*d.in(.58,.64); c.legs=8; c.arms=6+d.pick(2); c.shag=H*d.in(.066,.074); c.gloss=.8; c.speed=1;
    c.base=tone(in.soil,d.in(-.15,.15),.8,.150); c.belly=tone(in.soil,d.in(.0,.2),1.3,.29); c.mark=tone(in.cover,d.in(-.10,.15),1.1,.085); c.accent=tone(in.cover,d.in(1.6,2.6),1.5,.19);
    s.massKg=600*creature::kPi*c.wide*c.wide*H*.5; s.density=.4; s.least=2; s.most=4; s.share=1; s.warm={-5,45}; s.cover={0,1}; s.trees={.30,.85}; s.glade=c.deep*1.15; s.spread=c.deep*2.4; return s; }

std::vector<Species> make(const Input& in, int most=14);
} // namespace aiverse::genesis::bestiary
#include "Builds.h"
namespace aiverse::genesis::bestiary {
inline std::vector<Species> make(const Input& in, int most) {
    using namespace detail; std::vector<Species> all; const auto atlas=biome::atlas(in.planet); const auto& env=in.planet.env; const double G=double(env.gravity_mg)/1000, g9=G*9.80665, bar=double(env.pressure_Pa)/1e5, o2=bar*double(env.oxygen_permille)/1000, red=in.starK<3900 ? 1 : 0, hard=std::clamp((in.starK-6000)/900,0.,1.);
    Dice luck(in.seed^0xbe57);
    // The lands, one of each kind and warmth, the largest first.
    struct Land { const biome::Biome* b; int zone; }; std::vector<Land> lands; double dryLand=0; for (const auto& b:atlas.biomes) if (!biome::marine(b.kind)) dryLand+=double(b.areaPpm);
    for (const auto& b:atlas.biomes) { if (biome::marine(b.kind) || !b.animals[0].present || (!lands.empty() && double(b.areaPpm)<.02*dryLand)) continue; const double t=double(b.meanMilliC)/1000; const int zone=t<7 ? 0 : t<20 ? 1 : 2, kind=b.kind==biome::Kind::desert || b.kind==biome::Kind::shrubland ? 1 : 0; bool had=false; for (const auto& l:lands) had|=l.zone==zone*2+kind; if (!had) lands.push_back({&b,zone*2+kind}); }
    if (lands.empty()) { if (in.strange || in.upright) all=kindredFor(in); return all; }       // a planet without dry land may still think
    // Three lines of beasts. The first two come from the seed as far as gravity lets them; the third are those without bones, or without legs.
    std::vector<Line> lines; const V wild=in.cover; const auto line=[&](Plan p, int legs) { Line l; l.plan=p; l.legs=legs; l.eyes=std::array<int,5>{2,2,4,4,6}[std::size_t(luck.pick(5))]; l.sprawl=p==Plan::radial ? luck.in(.2,.75) : std::clamp(luck.in(-.15,.35)+.22*(G-1),0.,.8); l.tail=luck.luck(.3) ? 0 : luck.in(.5,1.6); l.hue=luck.in(-.9,.9)*.60; { /* earths and minerals: copper, ochre, ox blood, verdigris, slate blue, ivory, plum */ static constexpr V dyes[]{{.33,.125,.040},{.42,.24,.055},{.30,.055,.040},{.055,.17,.19},{.060,.105,.24},{.46,.36,.20},{.17,.075,.14}}; const double which=luck.in(0,6.999), rich=luck.in(.9,1.15), pale=luck.in(.13,.24); /* three throws, as always: one more and every planet would get other kinds */ l.accent=tone(dyes[int(which)],(which-std::floor(which))*.44-.22,rich,pale); } for (auto& h:l.heads) h=Head(luck.pick(6)); lines.push_back(l); return int(lines.size())-1; };
    const int pairs=G>1.8 ? 3+luck.pick(3) : G<.5 ? 1+luck.pick(3) : 1+luck.pick(3); line(Plan::walker,pairs); line(luck.luck(.62) ? Plan::radial : Plan::walker,0); if (lines[1].plan==Plan::radial) lines[1].legs=G>1.8 ? 6+luck.pick(3) : 3+luck.pick(4); else lines[1].legs=pairs%4+1;
    if (o2>.28 || luck.luck(.35)) { line(Plan::walker,4+luck.pick(2)); lines[2].hard=true; lines[2].sprawl=luck.in(.55,.95); } else line(Plan::serpent,0);
    line(Plan::flyer,1); lines[3].legs=luck.luck(.5) ? 2 : luck.luck(.6) ? 1 : 3;
    std::vector<Marks> marks{Marks::stripes,Marks::spots,Marks::rings,Marks::net,Marks::saddle,Marks::plain}; for (std::size_t i=marks.size()-1;i>0;--i) std::swap(marks[i],marks[std::size_t(luck.pick(int(i)+1))]); std::vector<Horn> horns{Horn::curved,Horn::fan,Horn::nose,Horn::branched,Horn::spikes}; for (std::size_t i=horns.size()-1;i>0;--i) std::swap(horns[i],horns[std::size_t(luck.pick(int(i)+1))]);
    int turn=0, crowned=0; std::uint64_t salt=0; const auto coat=[&](Species& s, const Line& l, const biome::Biome& b, bool dry) {
        auto& c=s.genome; Dice d(c.seed); const double t=double(b.meanMilliC)/1000; const V land_=dry ? in.sand : creature::mix(in.soil,in.cover,d.in(.25,.7)), ground=creature::mix(land_,V{.20,.155,.105}*(.6*land_.x+.9*land_.y+.6*land_.z)*3.,.40); double light=creature::mix(d.in(.10,.26),dry ? .30 : .17,.35); light=creature::mix(light,.52,hard*.8); if (red) light*=.72; if (t<2) light=creature::mix(light,.5,.55);
        const double turned=d.in(-.28,.28), full=d.in(.95,1.75); c.base=tone(ground,l.hue+turned,full,light*.85); c.belly=tone(creature::mix(ground,V{.47,.37,.26},.55),l.hue*.3,.75,std::min(.55,light*d.in(1.5,2.2))); c.mark=tone(creature::mix(ground,V{.05,.075,.10},.5),l.hue*.5,.9,light*d.in(.14,.34)); if (light<.10) c.mark=tone(l.accent,0,.8,light*3); c.accent=l.accent; c.marks=marks[std::size_t(turn++)%marks.size()]; c.contrast=d.in(.6,1); };
    const auto cover=[&](const bodyplan::Plan& p, const Line& l, Dice& d) { if (l.hard) return Cover::chitin; switch (p.cover) { case bodyplan::Cover::fur: return Cover::fur; case bodyplan::Cover::feathers: return Cover::feathers; case bodyplan::Cover::scales: return d.luck(.3) ? Cover::plates : Cover::scales; case bodyplan::Cover::plates: case bodyplan::Cover::shell: return Cover::plates; case bodyplan::Cover::chitin: return Cover::chitin; default: return Cover::skin; } };
    const auto add=[&](Way way, int li, const Land& land, double kg, const biome::Animal& a, Kin kin=Kin::none) {
        const Line& l=lines[std::size_t(li)]; const auto& b=*land.b; const double t=double(b.meanMilliC)/1000; const bool dry=land.zone%2; Species s; s.way=way; s.kin=kin; s.massKg=kg; s.biome=b.id; s.airC=t; s.npp=double(b.nppGm2); s.density=double(a.densityMilli)/1000; auto& c=s.genome; c.seed=in.seed^(0x9e3779b97f4a7c15ull*(std::uint64_t(all.size()+7)+salt)); Dice d(c.seed+3); c.plan=l.plan; c.gravity=g9; c.legs=l.legs; c.eyes=l.eyes; const double cold=creature::smooth(12,-6,t), hot=creature::smooth(18,30,t); const bool eats=way==Way::hunter || way==Way::stalker; s.hunts=eats;
        const double slim=eats ? .86 : 1; double w=d.in(.26,.36)*slim*(1+.18*cold), h=d.in(.30,.44)*slim*(1+.12*cold); if (G>1.7) { w*=1.35; h*=.72; } if (l.hard) { w*=1.25; h*=.75; } const double T=std::cbrt(kg/1000/(.62*w*h)); c.trunk=T; c.wide=T*w; c.deep=T*h; c.cover=cover(a.plan,l,d); c.gloss=c.cover==Cover::chitin ? .36 : c.cover==Cover::skin ? .55 : .62-.2*hard;
        const double lank=std::pow(G,-.42)*(1-.15*cold)*(1-.25*l.sprawl); c.hip=T*d.in(.46,.70)*lank*(eats ? .92 : 1)*(way==Way::giant ? 1.15 : 1); c.thick=T*.084*std::sqrt(std::sqrt(G))*std::pow(kg/100,.055)*(l.legs==1 ? 1.35 : l.legs>2 ? .82 : 1)*(l.hard ? .62 : 1); c.sprawl=l.sprawl; c.slope=l.legs==1 ? .12 : d.in(-.05,.22);
        c.head=eats ? (d.luck(.5) ? Head::maw : d.luck(.5) ? Head::snout : Head::hammer) : l.heads[std::size_t(d.pick(3))]; if (way==Way::small && c.head==Head::trunk) c.head=Head::blunt; if (c.head==Head::maw && !eats) c.head=Head::snout; c.skull=T*d.in(.20,.29)*(eats ? 1.12 : 1)*(way==Way::giant ? .82 : 1); c.neck=eats ? T*d.in(.16,.30) : c.head==Head::trunk ? T*.16 : std::max(T*.2,(c.hip+c.deep*.3)*d.in(.55,1.15))*(1-.35*cold); c.rise=eats ? d.in(.15,.55) : d.in(.35,1.2); if (l.hard) { c.neck=T*.10; c.rise=.1; }
        c.tail=T*l.tail*d.in(.5,1.1)*(1-.45*cold)*(l.legs==1 ? 1.35 : 1); if (l.legs==1) c.tail=std::max(c.tail,T*.85); c.tailThick=d.in(.35,.8); c.eye=c.skull*d.in(.06,.095)*(red ? 1.35 : 1); c.ears=(c.cover==Cover::fur || c.cover==Cover::skin) && !l.hard ? c.skull*(d.luck(.6) ? d.in(.35,.8) : 0)*(1+1.3*hot-.5*cold) : 0; c.stalk=l.hard && d.luck(.6) ? d.in(.35,.8) : 0;
        if (way==Way::giant || way==Way::herd) { if (d.luck(way==Way::herd ? .8 : .45)) { c.horn=horns[std::size_t(crowned++)%horns.size()]; c.horns=c.skull*d.in(.7,1.7); } if (d.luck(.25+.4*hot)) c.sail=c.deep*d.in(.5,1.2); else if (d.luck(.35)) c.hump=d.in(.5,1.1); }
        if (way==Way::small && d.luck(.5)) c.spines=c.deep*d.in(.35,.8); if (c.sail<=0 && !eats && d.luck(G>1.7 || hard>.4 ? .6 : .2)) { c.shield=d.in(.5,.95); c.spines=0; c.hump=0; } if (eats && d.luck(.3)) c.sail=c.deep*d.in(.25,.5);
        if (l.plan==Plan::radial) { c.trunk=T; c.wide=T*d.in(.62,.95); c.deep=c.wide*d.in(.5,1.1)*(G>1.7 ? .6 : 1); c.hip=c.wide*d.in(.8,1.7)*lank; c.thick=c.wide*d.in(.075,.11)*std::sqrt(std::sqrt(G)); c.neck=d.luck(.55) ? c.wide*d.in(.3,1.1)*lank : 0; c.skull=c.wide*d.in(.28,.42); c.eyes=std::max(3,l.legs); c.eye=c.skull*.085; c.tail=c.sail=c.hump=c.spines=c.shield=c.ears=0; if (c.horn!=Horn::none) c.horns=c.wide*d.in(.25,.6); }
        if (l.plan==Plan::serpent) { c.trunk=std::cbrt(kg/1000*150); c.wide=c.trunk*.085; c.deep=c.wide*.85; c.skull=c.wide*1.25; c.neck=c.trunk*.12; c.rise=d.in(.6,1.3); c.horn=Horn::none; c.eye=c.skull*.10; c.ears=c.sail=c.hump=c.spines=c.shield=0; c.eyes=std::max(2,l.eyes/2*2); }
        c.speed=l.plan==Plan::serpent ? .28*std::sqrt(g9*c.wide*4) : .36*std::sqrt(g9*c.hip)*(l.hard ? .7 : 1);
        if (way==Way::soarer || way==Way::flock) {      // S: wing area the weight asks in this air, at the speed a body of this size keeps up
            c.plan=Plan::flyer; const int wings=l.legs; c.wings=wings; const double air=std::max(in.airKg,.15), area=.19*std::pow(kg,2./3)*std::pow(G*1.2/air,.35)*(way==Way::soarer ? 1.5 : 1), aspect=way==Way::soarer ? d.in(7,10) : d.in(4.5,7); c.trunk=std::cbrt(kg/1000/.050); c.wide=c.trunk*.30; c.deep=c.trunk*.31; const double both=std::sqrt(area/wings*aspect); c.span=both/2; c.chord=area/wings/both*1.35; c.sweep=d.in(.1,.55); c.hip=c.trunk*.5; c.thick=c.trunk*.045; c.legs=1; c.neck=c.trunk*d.in(.12,.5); c.rise=d.in(.05,.3); c.skull=c.trunk*d.in(.26,.36); c.head=d.luck(.6) ? Head::beak : d.luck(.5) ? Head::snout : Head::hammer; c.tail=c.trunk*d.in(.3,1); c.tailThick=.35; c.eye=c.skull*.10; c.ears=c.sail=c.hump=c.spines=c.shield=0; c.horn=d.luck(.35) ? Horn::fan : Horn::none; c.horns=c.skull*.5; c.speed=std::sqrt(2*kg*g9/(air*area*.8)); if (c.cover==Cover::chitin || c.cover==Cover::plates) c.cover=Cover::skin; if (d.luck(.35)) c.cover=Cover::skin; s.low=way==Way::soarer ? 14 : 5; s.top=way==Way::soarer ? 60 : 26; }
        if (way==Way::drifter) { const double air=in.airKg; c.plan=Plan::floater; c.wings=1+d.pick(3); c.legs=4+d.pick(5); c.wide=T*d.in(.34,.46); c.deep=T*d.in(.34,.5); c.trunk=T; s.massKg=T*c.wide*c.deep*.52*air*.93; c.hip=T*d.in(.35,.8); c.thick=T*.014; c.span=T*d.in(.14,.26); c.chord=T*d.in(.16,.26); c.neck=0; c.rise=0; c.skull=c.deep*.62; c.head=d.luck(.5) ? Head::blunt : Head::maw; c.tail=T*d.in(.16,.3); c.tailThick=.3; c.cover=Cover::skin; c.gloss=.45; c.eye=c.skull*.055; c.ears=c.sail=c.hump=c.shield=c.spines=0; c.horn=Horn::none; c.speed=d.in(.9,1.8); s.low=6; s.top=34; }
        if (kin!=Kin::none) {
            c.ears=c.sail=c.hump=c.spines=c.shield=c.stalk=0; c.horn=Horn::none; c.sprawl=0; c.level=true; c.gloss=.58; c.cover=t<17 && kg<1500 ? Cover::feathers : Cover::scales; const double strong=std::sqrt(std::sqrt(G)), tall=std::clamp(lank,.7,1.3); struct Built { double w, h; }; const auto build=[&](Built q) { const auto [w,h]=q; c.trunk=std::cbrt(kg/1000/(.62*w*h)); c.wide=c.trunk*w; c.deep=c.trunk*h; return c.trunk; };
            if (kin==Kin::tyrant) { const double B=build({d.in(.25,.29),d.in(.35,.40)}); c.legs=1; c.hip=B*.86*std::min(tall,1.15); c.thick=B*.105*strong; c.slope=.05; c.head=Head::maw; c.skull=B*d.in(.36,.43); c.neck=B*.36; c.rise=.8; c.tail=B*d.in(1.05,1.3); c.tailThick=.82; c.pillar=.35; c.foreleg=B*d.in(.20,.42); c.eye=c.skull*.05; if (d.luck(.4)) { c.horn=Horn::blade; c.horns=c.skull*.25; } }
            if (kin==Kin::tower) { const double B=build({d.in(.33,.37),d.in(.40,.45)}); c.legs=G>1.25 ? 3 : 2; c.hip=B*.84*std::min(tall,1.15); c.thick=B*.106*strong; c.slope=d.in(.02,.22); c.head=d.luck(.5) ? Head::blunt : Head::snout; c.skull=B*.135; c.rise=d.in(.65,1.1); c.neck=std::min(B*d.in(1.4,2),9/G/std::sin(c.rise)); c.tail=B*d.in(1.2,1.7); c.tailThick=.66; c.pillar=1; c.eye=c.skull*.075; if (d.luck(.35)) c.spines=c.deep*.22; }
            if (kin==Kin::horned) { const double B=build({d.in(.36,.40),d.in(.42,.46)}); c.legs=2; c.hip=B*.52*std::min(tall,1.15); c.thick=B*.105*strong; c.slope=.02; c.head=Head::beak; c.skull=B*.30; c.neck=B*.17; c.rise=.25; c.tail=B*.6; c.tailThick=.72; c.pillar=.8; c.horn=Horn::brow; c.horns=c.skull*d.in(.7,1.2); c.frill=c.skull*d.in(1.05,1.45); c.eye=c.skull*.06; }
            if (kin==Kin::armoured) { const double B=build({d.in(.50,.56),d.in(.33,.37)}); c.legs=G>1.7 ? 3 : 2; c.hip=B*.34*std::min(tall,1.); c.thick=B*.085*strong; c.sprawl=.2; c.slope=0; c.head=Head::blunt; c.skull=B*.20; c.neck=B*.15; c.rise=.15; c.tail=B*d.in(.75,.95); c.tailThick=.45; c.shield=.95; c.pillar=.6; c.flank=c.deep*d.in(.35,.6); c.club=B*d.in(.06,.085); c.eye=c.skull*.055; c.cover=Cover::plates; }
            if (kin==Kin::membrane) { const double air=std::max(in.airKg,.15), area=.24*std::pow(kg,2./3)*std::pow(G*1.2/air,.35), both=std::sqrt(area*d.in(9,12)); c.wings=1; c.fingers=1; c.cover=Cover::skin; c.trunk=std::cbrt(kg/1000/.060); c.wide=c.trunk*.30; c.deep=c.trunk*.32; c.span=both/2; c.chord=area/both*1.4; c.sweep=d.in(.12,.3); c.head=Head::beak; c.skull=c.trunk*d.in(.42,.55); c.neck=c.trunk*d.in(.35,.6); c.rise=.35; c.tail=c.trunk*.14; c.horn=Horn::blade; c.horns=c.skull*d.in(.6,1.3); c.eye=c.skull*.05; c.speed=std::sqrt(2*kg*g9/(air*area*.8)); }
            if (c.plan==Plan::walker) c.speed=.36*std::sqrt(g9*c.hip)*(kin==Kin::armoured ? .7 : kin==Kin::tyrant ? 1 : .8); }
        c.hunts=eats; c.soft=dry ? .75 : t<2 ? .65 : creature::smooth(1200,2600,double(b.nppGm2))*.45;      // sand, snow, wet ground of a rich land
        coat(s,l,b,dry); if (way==Way::drifter) { c.base=creature::mix(c.base,l.accent,.35); c.contrast*=.7; }
        // Where it stands: the warmth of its biome, wider for those that wander; bare ground for those of the dry land.
        static constexpr double from[3]{-40,4,16}, to[3]{13,23,60}; const int z=land.zone/2; s.warm={from[z],to[z]+(z ? 0 : std::clamp(double(env.temperature_C)-18,0.,5.))}; /* on a warm planet the cold lands are small and mild: only there is 13 degrees too little */ if (way==Way::soarer || way==Way::drifter) s.warm={z ? -5. : -40.,60}; bool arid=false; for (const auto& q:lands) arid|=q.zone==z*2+1; s.cover=dry ? Range{0,.2} : Range{arid ? .04 : 0.,1}; if (way==Way::soarer || way==Way::flock || way==Way::drifter) s.cover={0,1};
        static constexpr int herd[8][3]{{2,5,2},{7,14,5},{8,16,3},{2,4,2},{1,2,1},{2,4,2},{8,18,4},{3,7,3}}; const auto& q=herd[int(way)]; s.least=q[0]; s.most=q[1]; s.share=q[2]; if (kin==Kin::armoured) { s.least=1; s.most=2; } all.push_back(s); };
    // The guilds of every land, the most telling ones first, until there are enough.
    const auto grazer=[](const Land& l) -> const biome::Animal& { return l.b->animals[0]; }; const auto hunter=[](const Land& l) -> const biome::Animal& { return l.b->animals[1].present ? l.b->animals[1] : l.b->animals[0]; }; const auto flyer=[](const Land& l) -> const biome::Animal& { return l.b->animals[2]; }; const auto kg=[](const biome::Animal& a) { return double(a.plan.massMg)/1e6; };
    std::size_t rich=0; for (std::size_t i=1;i<lands.size();++i) if (lands[i].b->nppGm2>lands[rich].b->nppGm2) rich=i;
    const auto many=[&] { return int(all.size())>=most; }; const std::size_t n=lands.size();
    add(Way::giant,int(luck.pick(2)),lands[rich],std::clamp(kg(grazer(lands[rich]))*3.2,40.,6000.),grazer(lands[rich]));
    for (std::size_t i=0;i<n && !many();++i) add(Way::herd,int(i%2),lands[i],std::clamp(kg(grazer(lands[i]))*(i%2 ? .7 : 1.),6.,2500.),grazer(lands[i]));
    if (flyer(lands[0]).present) { add(Way::flock,3,lands[0],std::clamp(kg(flyer(lands[0]))*.35,.06,4.),flyer(lands[0])); add(Way::soarer,3,lands[rich],std::clamp(kg(flyer(lands[rich]))*2.2,.6,60.),flyer(lands[rich])); }
    if (in.airKg>2.1) add(Way::drifter,1,lands[0],std::pow(luck.in(4.5,9),3.)*1000*.62*.31*.37*1e-0,grazer(lands[0]));
    add(Way::hunter,0,lands[0],std::clamp(kg(hunter(lands[0])),5.,700.),hunter(lands[0]));
    for (std::size_t i=0;i<n && i<3 && !many();++i) add(Way::small,i%2 ? 2 : 0,lands[i],std::clamp(kg(grazer(lands[i]))*.035,.8,30.)*(lines[2].hard && i%2 ? std::clamp(o2/.4,.4,1.3) : 1),grazer(lands[i]));
    if (!many()) add(Way::stalker,lines[2].plan==Plan::serpent ? 2 : 1,lands[n-1],std::clamp(kg(hunter(lands[n-1]))*.8,4.,500.),hunter(lands[n-1]));
    for (std::size_t i=1;i<n && !many();++i) if (flyer(lands[i]).present) add(Way::flock,3,lands[i],std::clamp(kg(flyer(lands[i]))*(i%2 ? .9 : .15),.05,8.),flyer(lands[i]));
    for (std::size_t i=1;i<n && !many();++i) add(Way::hunter,int(i%2),lands[i],std::clamp(kg(hunter(lands[i]))*.6,4.,400.),hunter(lands[i]));
    // Beasts like the dinosaurs, over and above: in the richest land that is warm and green, each where its own way of life holds.
    int green=-1; for (std::size_t i=0;i<n;++i) if (lands[i].zone%2==0 && lands[i].b->meanMilliC>=12000 && lands[i].b->nppGm2>=600 && (green<0 || lands[i].b->nppGm2>lands[std::size_t(green)].b->nppGm2)) green=int(i);
    if (green>=0 && o2>=.12) {
        const Land& land=lands[std::size_t(green)]; Line l=lines[0]; l.plan=Plan::walker; l.legs=2; l.sprawl=0; l.hard=false; l.hue+=.5; lines.push_back(l); lines.push_back(l); lines.back().plan=Plan::flyer; const int own=int(lines.size())-2; const double food=std::sqrt(std::min(double(land.b->nppGm2),4000.)/2000), giant=std::clamp(12000*food*std::pow(G,-1.5),2000.,60000.); const bool light=G<1.7;
        if (light) { add(Way::giant,own,land,giant,grazer(land),Kin::tower); add(Way::hunter,own,land,std::clamp(giant*.17,300.,9000.),hunter(land),Kin::tyrant); add(Way::herd,own,land,std::clamp(giant*.2,200.,8000.),grazer(land),Kin::horned); }
        add(Way::small,own,land,std::clamp(2500*food*std::pow(G,-1.2),300.,6000.),grazer(land),Kin::armoured);
        if (in.airKg>.5) add(Way::soarer,own+1,land,std::clamp(45*std::pow(in.airKg/1.2,.7)/G,8.,200.),grazer(land),Kin::membrane);
    }
    if (in.small) { all.insert(all.begin(),nests(in)); for (int guise=4;guise;--guise) all.insert(all.begin(),leafEared(in,guise)); for (int i=0;i<4;++i) for (int j=0;j<4;++j) if (i!=j) all[std::size_t(i)].with.push_back(j); }
    if (in.folk) { for (auto& s:all) if (s.way==Way::small && s.kin==Kin::none) s.trees.hi=1; if (in.homes) all.insert(all.begin(),homes(in)); all.insert(all.begin(),people(in)); }       // under closed crowns there is room for the small ones
    // Grazers of one land go together.
    const auto done=[&] { builds::strange(in,all); const auto kin=kindredFor(in,all); const int from=int(all.size()); for (int i=0;i<int(kin.size());++i) { all.push_back(kin[std::size_t(i)]); for (int j=0;j<int(kin.size());++j) if (i!=j) all.back().with.push_back(from+j); } return all; };      // a people last, so that nobody else changes a number
    const std::size_t known=all.size();
    for (std::size_t i=0;i<known;++i) for (std::size_t j=0;j<known;++j) if (i!=j && all[i].way<Way::folk && all[j].way<Way::folk && !all[i].hunts && !all[j].hunts && all[i].low==0 && all[j].low==0 && all[i].warm.lo==all[j].warm.lo && all[i].cover.hi==all[j].cover.hi) all[i].with.push_back(int(j));
    // The kinds of every part of the planet. Their forebears are those of the whole planet, changed: the same eyes, other legs, heads and colours.
    const auto parts=realms(in); if (parts.empty()) return done(); const double age=ripe(in);
    struct Mark { double mane=0, whip=0, keel=0, fangs=0, glow=0; };      // what all beasts of one part have from their forebear
    const auto settle=[&](Species& s, int r, bool dry, int zone, Dice& d) { const Box& q=parts[std::size_t(r)]; s.realm=r; s.zone=zone; s.dry=dry; const double over=(q.north-q.south)*.12, side=(q.east-q.west)*.12; s.lands={{std::max(-90.,q.south-over*d.in(.3,1.6)),std::min(90.,q.north+over*d.in(.3,1.6)),q.west-side*d.in(.3,1.6),q.east+side*d.in(.3,1.6)}}; };
    const auto cover_=[&](Species& s, double npp, Dice& d) { s.woods=!s.dry && npp>700 && s.top==0 && s.massKg<900 && d.luck(.4); if (s.woods) s.trees={.22,1}; else if (s.top>0) s.trees={0,1}; else s.trees={0,s.massKg>1500 ? .8 : s.dry ? .5 : .75}; if (s.zone==0 && d.luck(.5)) { s.snow=true; s.warm.lo=-60; } };
    const auto strange=[&](const Species& s) { double near=1; for (std::size_t i=0;i+1<all.size();++i) near=std::min(near,unlike(all[i].genome,s.genome,all[i].massKg,s.massKg)); return near>=.15; };
    /// Is there such a land at these latitudes at all?
    const auto lies=[&](const Land& land, const Box& q) { bool here=false;
        for (const auto& b:atlas.biomes) { if (biome::marine(b.kind) || !b.animals[0].present) continue; const double t=double(b.meanMilliC)/1000; const int zone=(t<7 ? 0 : t<20 ? 1 : 2)*2+(b.kind==biome::Kind::desert || b.kind==biome::Kind::shrubland); if (zone!=land.zone) continue; double lo=double(b.latMinTenths)/10, hi=double(b.latMaxTenths)/10; if (lo>hi) std::swap(lo,hi); here|=b.hemisphere==0 || (hi>=q.south && lo<=q.north) || (lo*hi>=0 && b.hemisphere<0 && lo>=0 && -lo>=q.south && -hi<=q.north); }
        return here; };
    std::vector<int> forebears;      // of every part: the first of its lines
    for (std::size_t r=0;r<parts.size();++r) {
        const Box& q=parts[r]; Dice d(in.seed^(0xd6e8feb86659fd93ull*std::uint64_t(r+3))); const int first=int(lines.size()); forebears.push_back(first);
        for (int from=0;from<4;++from) { Line l=lines[std::size_t(from)]; const V tint=lines[std::size_t(d.pick(4))].accent; { const double turn=d.in(-.9,.9), full=d.in(.9,1.2), pale=d.in(.13,.26); l.accent=tone(tint,turn,full,pale); } l.hue+=d.in(-.35,.35); l.tail=d.luck(.2) ? 0 : d.in(.4,1.7); for (auto& h:l.heads) h=Head(d.pick(6));
            if (from<2 && l.plan==Plan::walker) { l.legs=std::clamp(l.legs+d.pick(3)-1,G>1.8 ? 2 : 1,5); l.sprawl=std::clamp(l.sprawl+d.in(-.2,.3),0.,.8); }
            if (from==1 && d.luck(.35)) { const bool star=l.plan==Plan::radial; l.plan=star ? Plan::walker : Plan::radial; l.legs=star ? 2+d.pick(3) : (G>1.8 ? 6 : 3)+d.pick(4); l.sprawl=star ? d.in(0,.4) : d.in(.2,.75); } else if (l.plan==Plan::radial) l.legs=std::clamp(l.legs+d.pick(3)-1,G>1.8 ? 5 : 3,8);
            if (from==2) { l.hard=o2>.12 && d.luck(.5); l.plan=l.hard ? Plan::walker : Plan::serpent; l.legs=l.hard ? 3+d.pick(3) : 0; l.sprawl=l.hard ? d.in(.55,.95) : 0; }
            if (from==3) { l.plan=Plan::flyer; l.legs=d.luck(.5) ? 1 : 2+d.pick(2); }
            lines.push_back(l); }
        Mark own_; if (d.luck(.28)) own_.mane=d.in(.25,.6); if (d.luck(.25)) own_.whip=d.in(.6,1.4); if (d.luck(.3)) own_.keel=d.in(.18,.4); if (d.luck(.4)) own_.fangs=d.in(.05,.12); if (d.luck(red ? .5 : .15)) own_.glow=d.in(.4,.9);
        const std::size_t begins=all.size();
        for (std::size_t w=0;w<lands.size();++w) {
            const Land& land=lands[w]; if (!lies(land,q)) continue;
            const double npp=double(land.b->nppGm2), M=kg(grazer(land)), H=kg(hunter(land)); const bool dry=land.zone%2, mild=land.b->meanMilliC>=12000, air=flyer(land).present; const int many=std::max(2,int(std::lround((2.5+8.5*std::sqrt(std::min(npp,2800.)/2000))*age)));
            struct Guild { Way way; int line; double kg; Niche niche=Niche::plain; Kin kin=Kin::none; }; std::vector<Guild> guilds;
            const auto some=[&](const Guild& g) { guilds.push_back(g); }; const double f=d.in(.7,1.4);      // in braces: their dice then fall from left to right with every compiler
            some({Way::herd,first+d.pick(2),std::clamp(M*f,5.,2500.),std::array{Niche::plain,Niche::runner,Niche::browser,Niche::leaper,Niche::strider}[std::size_t(d.pick(5))]});
            if (air) some({d.luck(.5) ? Way::flock : Way::soarer,first+3,std::clamp(kg(flyer(land))*std::exp(d.in(-1.6,1.2)),.06,60.)});
            some({Way::hunter,first+d.pick(2),std::clamp(H*d.in(.4,1.1),3.,600.),std::array{Niche::plain,Niche::runner,Niche::leaper,Niche::fisher}[std::size_t(d.pick(4))]});
            some({Way::small,first+(d.luck(.5) ? 2 : 0),std::clamp(M*.035*f,.5,30.),d.luck(.5) ? Niche::digger : Niche::plain});
            std::vector<Guild> rest; std::swap(rest,guilds);
            some({Way::herd,first+d.pick(2),std::clamp(M*.22*f,2.,600.),d.luck(.5) ? Niche::runner : Niche::armoured}); some({Way::small,first+d.pick(2),std::clamp(M*.01*f,.3,8.),d.luck(.5) ? Niche::leaper : Niche::digger}); if (o2>.12) { some({Way::small,first+2,std::clamp(M*.012*f*o2/.2,.2,9.),Niche::ribbon}); some({Way::flock,first+3,.02*std::exp(d.in(-1.2,1.6))*o2/.2,Niche::swarm}); } some({Way::herd,first+d.pick(2),std::clamp(M*.12*f,2.,200.),Niche::strider}); some({Way::stalker,first+(d.luck(.5) ? 2 : 1),std::clamp(H*d.in(.1,.6),2.,300.)}); if (air) some({Way::flock,first+3,std::clamp(kg(flyer(land))*std::exp(d.in(-2.6,.3)),.04,6.)});
            if (npp>500) { some({Way::giant,first+d.pick(2),std::clamp(M*d.in(2.2,4.5),40.,6000.),d.luck(.5) ? Niche::browser : Niche::armoured}); some({Way::herd,first+d.pick(2),std::clamp(M*.6*f,4.,1500.),Niche::browser}); some({Way::small,first+2,std::clamp(M*.02*f,.4,12.)}); if (air) some({Way::soarer,first+3,std::clamp(kg(flyer(land))*d.in(1.2,3.5),.5,60.)}); }
            if (in.airKg>2.1 && !dry) some({Way::drifter,first+1,std::pow(d.in(3,9.5),3.)*1000*.62*.31*.37});
            if (!dry && mild && npp>=600 && o2>=.12) { const double food=std::sqrt(std::min(npp,4000.)/2000), giant=std::clamp(12000*food*std::pow(G,-1.5),2000.,60000.)*d.in(.35,1.1); Line l=lines[std::size_t(first)]; l.plan=Plan::walker; l.legs=2; l.sprawl=0; l.hard=false; lines.push_back(l); l.plan=Plan::flyer; lines.push_back(l); const int own=int(lines.size())-2;
                if (G<1.7) { some({Way::giant,own,giant,Niche::plain,Kin::tower}); some({Way::hunter,own,std::clamp(giant*d.in(.06,.17),120.,9000.),Niche::plain,Kin::tyrant}); some({Way::herd,own,std::clamp(giant*d.in(.08,.2),150.,8000.),Niche::plain,Kin::horned}); }
                some({Way::small,own,std::clamp(2500*food*std::pow(G,-1.2)*d.in(.2,1),200.,6000.),Niche::plain,Kin::armoured}); if (in.airKg>.5) some({Way::soarer,own+1,std::clamp(45*std::pow(in.airKg/1.2,.7)/G*d.in(.2,1.1),5.,200.),Niche::plain,Kin::membrane}); }
            for (std::size_t i=guilds.size()-1;i>0;--i) std::swap(guilds[i],guilds[std::size_t(d.pick(int(i)+1))]); rest.insert(rest.end(),guilds.begin(),guilds.end()); if (int(rest.size())>many) rest.resize(std::size_t(many));
            for (const auto& g:rest) for (int again=0;again<6;++again) {      // a body too like another of the planet is drawn anew, and left out if that does not help
                salt=std::uint64_t(again)*100003; const auto& a=g.way==Way::flock || g.way==Way::soarer ? flyer(land) : g.way==Way::hunter || g.way==Way::stalker ? hunter(land) : grazer(land); add(g.way,g.line,land,g.kg*(1+.12*again*(again%2 ? 1 : -.5)),a,g.kin); Species& s=all.back(); auto& c=s.genome;
                s.niche=g.kin==Kin::none ? g.niche : Niche::plain; settle(s,int(r),dry,land.zone/2,d);
                if (g.kin==Kin::none && c.plan==Plan::walker && !lines[std::size_t(g.line)].hard) switch (g.niche) {      // what it does for its living shows in its legs, neck and back
                    case Niche::browser: c.neck*=1.45; c.rise=std::max(c.rise,.95); c.hip*=1.08; break;
                    case Niche::digger: c.hip*=.72; c.neck*=.6; c.ears*=.5; c.thick*=1.1; break;
                    case Niche::runner: c.hip*=1.14; c.thick*=.92; c.shield=0; break;
                    case Niche::armoured: if (c.sail<=0) { c.shield=.9; c.hump=0; c.spines=0; } break;
                    case Niche::leaper: c.legs=1; c.slope=.05; c.hip*=1.12; c.thick*=1.15; c.foreleg=c.trunk*d.in(.14,.30); c.level=true; c.tail=std::max(c.tail,c.trunk*.95); c.sail=c.shield=0; break;
                    case Niche::strider: c.legs=std::min(c.legs,2); c.sprawl=0; c.hip*=1.42; c.thick*=.78; c.neck=std::max(c.neck,c.hip*.8); c.rise=std::max(c.rise,1.); c.skull*=.8; c.shield=c.hump=0; break;
                    case Niche::fisher: c.head=Head::jaw; c.hip*=.7; c.tail=std::max(c.tail,c.trunk*.8); c.ears=0; if (c.sail<=0) c.spines=c.deep*.3; break;
                    default: break; }
                if (g.niche==Niche::ribbon) { const double was=c.trunk; c.plan=Plan::walker; c.cover=Cover::chitin; c.gloss=.36; c.legs=5; c.trunk*=1.55; c.wide*=.68; c.deep*=.66; c.hip=was*.26; c.thick=was*.032; c.sprawl=.8; c.neck=was*.08; c.rise=.1; c.skull=was*.18; c.head=Head::blunt; c.eye=c.skull*.09; c.tail=was*.4; c.tailThick=.5; c.horn=Horn::none; c.stalk=d.luck(.5) ? .5 : 0; c.ears=c.sail=c.hump=c.spines=c.shield=0; c.whip=was*.35; c.speed=.25*std::sqrt(g9*c.hip); }
                if (g.niche==Niche::swarm) { c.cover=Cover::chitin; c.gloss=.25; c.wings=2; c.head=Head::blunt; c.horn=Horn::none; c.tail=c.trunk*d.in(0,.5); c.neck=c.trunk*.05; c.hind=.8; c.eye=c.skull*.15; s.least=14; s.most=26; }
                if (c.plan==Plan::walker && c.cover!=Cover::chitin && g.kin==Kin::none) { if (own_.mane>0 && c.shield<=0 && c.horn!=Horn::fan) c.mane=c.skull*own_.mane; if (own_.keel>0 && c.head!=Head::trunk) c.keel=c.skull*own_.keel; if (own_.fangs>0 && s.hunts) c.fangs=c.skull*own_.fangs; }
                if ((c.plan==Plan::walker || c.plan==Plan::flyer) && c.cover!=Cover::chitin && g.kin==Kin::none && own_.whip>0) c.whip=c.skull*own_.whip;
                if (own_.glow>0 && c.cover!=Cover::fur) { c.glow=own_.glow; c.lit=tone(lines[std::size_t(first)].accent,0,1.6,.5); }
                if (c.plan==Plan::walker) c.speed*=g.niche==Niche::digger ? .85 : g.niche==Niche::runner ? 1.07 : 1;
                cover_(s,npp,d);
                if (strange(s)) break; all.pop_back(); }
        }
        for (std::size_t i=begins;i<all.size();++i) for (std::size_t j=begins;j<all.size();++j) if (i!=j && !all[i].hunts && !all[j].hunts && all[i].top==0 && all[j].top==0 && all[i].zone==all[j].zone && all[i].dry==all[j].dry && all[i].woods==all[j].woods) all[i].with.push_back(int(j));
    }
    // Bodies with files of their own (Builds.h).
    const double wind=3.3*double(bodyplan::surfaceWind(env,bodyplan::factors(env).density))/1000;
    for (const auto& row:kBuilds) for (std::size_t r=0;r<parts.size();++r) for (const auto& land:lands) { if (!lies(land,parts[r])) continue;
        Dice d(in.seed^(0xb492b66fbe98f273ull*(std::uint64_t(row.build)*4096+r*8+std::uint64_t(land.zone)))); const Ground at{in,*land.b,parts[r],int(r),land.zone/2,land.zone%2!=0,land.b->animals[1].present,double(land.b->nppGm2),double(land.b->meanMilliC)/1000,G,o2,kg(grazer(land)),kg(hunter(land)),age,wind};
        row.offers(at,d,[&](const Offer& o) { Dice e(d.next()); for (int again=0;again<6;++again) { salt=std::uint64_t(again)*100003+std::uint64_t(row.build)*7919; add(o.way,forebears[r],land,o.kg*(1+.1*again),grazer(land)); Species& s=all.back(); s.build=row.build; settle(s,int(r),at.dry,at.zone,e); o.shape(s,e); cover_(s,at.npp,e); if (strange(s)) return; all.pop_back(); } }); }
    // Trades: one kind for every way to move and food that fit together here (Trades.h).
    { std::vector<Ground> at; std::vector<const Land*> on; for (std::size_t r=0;r<parts.size();++r) for (const auto& land:lands) if (lies(land,parts[r])) { on.push_back(&land); at.push_back({in,*land.b,parts[r],int(r),land.zone/2,land.zone%2!=0,land.b->animals[1].present,double(land.b->nppGm2),double(land.b->meanMilliC)/1000,G,o2,kg(grazer(land)),kg(hunter(land)),age,wind}); }
      std::uint64_t n=0; const std::size_t begins=all.size(); builds::trades(at,in.seed,[&](int i, const Offer& o) { const Ground& g=at[std::size_t(i)]; const Land& land=*on[std::size_t(i)]; Dice e(in.seed^(0xc2b2ae3d27d4eb4full*(++n))); for (int again=0;again<6;++again) { salt=std::uint64_t(again)*100003+n*15485863; add(o.way,forebears[std::size_t(g.realm)],land,o.kg*(1+.1*again),grazer(land)); Species& s=all.back(); s.build=Build::trade; settle(s,g.realm,g.dry,g.zone,e); o.shape(s,e); cover_(s,g.npp,e); bool own=true; for (std::size_t j=begins;j+1<all.size() && own;++j) own=unlike(all[j].genome,s.genome,1,1)>=.18; if (own && strange(s)) return true; all.pop_back(); } return false; }); }      // among themselves size counts for nothing
    // Those known all over live in some of the parts only, a half of them each: so a place has as many kinds as before, and others than the next. A people and the flocks of one place stay as they are.
    for (std::size_t i=0;i<known;++i) { auto& s=all[i]; if (s.way>=Way::folk || s.roost[3]>0) continue; Dice d(s.genome.seed^0x9a47ull); for (std::size_t r=0;r<parts.size();++r) if (d.luck(.5)) { const Box& q=parts[r]; const double over=(q.north-q.south)*.1, side=(q.east-q.west)*.1; s.lands.push_back({std::max(-90.,q.south-over),std::min(90.,q.north+over),q.west-side,q.east+side}); } }
    for (auto& s:all) if (auto& c=s.genome; s.realm>=0 && c.cover==Cover::chitin && c.plan==Plan::walker) c.neck=std::max(c.neck,c.skull*.75);      // a head set right against the chest folds the shell under it
    return done();
}

} // namespace aiverse::genesis::bestiary
