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
#include <string>
#include <vector>

namespace aiverse::genesis::bestiary {
using creature::Dice; using creature::V; using creature::Plan; using creature::Head; using creature::Cover; using creature::Marks; using creature::Horn;

struct Input { biome::Planet planet; std::uint64_t seed=1; double starK=5772, airKg=1.2, ageGyr=4.6; V soil{.18,.12,.08}, sand{.3,.24,.16}, cover{.06,.1,.03}; bool folk=false, homes=false, small=false, upright=false; std::string cast; double rocks[2]{}; };       // folk: a people of the woods lives there; homes: in the crowns of giant trees; small: the leaf-eared folk (Folk.h); cast: beasts of a film in place of those (Pandora.h); rocks: latitude and longitude of rocks in the air
struct Range { double lo=-1e3, hi=1e3; };
enum class Way { giant, herd, small, hunter, stalker, soarer, flock, drifter, folk, home };
enum class Kin { none, tyrant, tower, horned, armoured, membrane };      // like a dinosaur or a pterosaur of the Earth, and unlike
struct Species {
    creature::Genome genome; Way way=Way::herd; std::string name, line; double massKg=1, density=1; int biome=0;       // density: animals to a square kilometre, by the model
    int least=3, most=8; double share=1; Range warm, cover, trees{0,.97}; double low=0, top=0; bool hunts=false; Kin kin=Kin::none; double glade=0, spread=0; std::vector<int> with; double length=1, tall=1; bool dark=false, snow=false; Range sand{0,1}; double roost[4]{};      // dark: out only when no sun lights the place; snow: at home on ground that is all snow      // roost: latitude, longitude, metres over the ground there from and to: one flock always about that place
};

namespace detail {
inline V tone(V c, double hue, double rich, double light) {       // turned about the grey axis, richer, to a given lightness
    const double a=hue, co=std::cos(a), si=std::sin(a), k=(1-co)/3, q=std::sqrt(1./3)*si; const V r{c.x*(co+k)+c.y*(k-q)+c.z*(k+q),c.x*(k+q)+c.y*(co+k)+c.z*(k-q),c.x*(k-q)+c.y*(k+q)+c.z*(co+k)};
    const double m=(r.x+r.y+r.z)/3; V o{std::max(.004,m+(r.x-m)*rich),std::max(.004,m+(r.y-m)*rich),std::max(.004,m+(r.z-m)*rich)}; const double low=.17*std::max({o.x,o.y,o.z}); o={std::max(o.x,low),std::max(o.y,low*1.3),std::max(o.z,low)};      // no hide is a pure paint
     const double l=.3*o.x+.6*o.y+.1*o.z; o=o*(light/std::max(l,1e-6)); const double top=std::max({o.x,o.y,o.z}); return top>.9 ? o*(.9/top) : o; }
/// The kin all beasts of one kind of body come from.
struct Line { Plan plan=Plan::walker; int legs=2, eyes=2; double sprawl=0, tail=1, hue=0; bool hard=false; V accent; Head heads[3]{Head::snout,Head::beak,Head::blunt}; };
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
    const auto own=[&](double lo, double hi, double each) { return all.in(lo,hi)+d.in(-each,each); }; f.fingers=std::clamp(t.fingers,3,fur ? 5 : 4); f.muzzle=std::clamp(mix(.15,.85,t.snout)*(child ? .35 : 1)+d.in(-.06,.06),0.,1.); f.broad=own(.97,1.05,.015); f.neck=fur ? .012 : bird ? .050 : .055; f.tail=(fur ? own(.42,.50,.01) : bird ? .17 : own(.52,.62,.01))*(child ? .9 : 1); f.heel=fur ? .115 : bird ? .165 : .135; f.hand=fur ? 1.12 : 1; f.foot=(fur ? 1.10 : 1.05)*(1+.06*(t.gravity-1)); f.marks=all.in(.45,1); f.hem=.33; f.waist=.60;
    {   const V land_=creature::mix(in.sand,in.soil,all.in(.2,.6)); const double pale=mix(1.12,.62,t.dark); const V earth=creature::mix(V{.42,.20,.075},land_,.35), leaf=creature::mix(V{.075,.21,.20},in.cover,.25), slate=creature::mix(V{.20,.23,.32},land_,.18); const double hue=all.in(-.16,.16);
        c.base=tone(fur ? earth : bird ? slate : leaf,hue,fur ? 1.05 : 1.1,(fur ? .25 : bird ? .24 : .17)*pale); c.belly=tone(fur ? V{.62,.50,.36} : bird ? V{.62,.58,.52} : V{.58,.52,.34},hue*.4,.95,(fur ? .60 : bird ? .60 : .46)*mix(1.06,.86,t.dark)); c.mark=tone(fur ? V{.09,.045,.028} : bird ? V{.05,.055,.085} : V{.025,.060,.075},hue,1,fur ? .045 : .045);
        static constexpr V dyes[]{{.62,.18,.045},{.70,.36,.050},{.50,.075,.085},{.62,.24,.16}}; c.accent=tone(dyes[all.pick(4)],0,1,.27); f.blood=fur ? V{.52,.27,.21} : V{.55,.27,.21}; f.horn=V{.36,.25,.115}; }
    f.garb=t.stage>=sapience::Stage::toolMaker; f.strap=all.luck(.4); f.furs=t.warmC<8 && !fur; c.speed=.45*std::sqrt(c.gravity*c.hip); s.massKg=t.massKg*(child ? .33 : woman ? .86 : 1); s.density=1; s.least=1; s.most=guise==P::Man || guise==P::Woman ? 3 : 1; s.share=16; s.warm={t.coldC,t.hotC}; s.cover={0,1}; s.trees={0,.6}; return s; }
/// Colours and clothes of a people that stands as we do. The skin takes after the ground, the leaves or the dusk the forebears hid in; where they had rather be seen, luck turns the hue. The clothes follow the weather, the work and the body.
inline void dressed(const Input& in, const upright::Shape& u, creature::Genome& c) {
    using namespace detail; auto& f=c.face; auto& o=f.own; auto& w=o.wear; Dice all(u.seed^0xc01c); const auto& l=u.life; const auto mix=[](double a, double b, double v) { return a+(b-a)*v; };
    const V earth=creature::mix(V{.42,.185,.095},creature::mix(in.sand,in.soil,.4),.25), leaf=creature::mix(V{.055,.30,.27},in.cover,.22), bark{.40,.145,.050}, shade{.085,.085,.215}, sky{.10,.28,.30}, pale{.40,.37,.44}, snow{.52,.50,.50};
    const double k[]{l.run+.8*l.dig,l.swim,l.climb,l.browse,u.wings ? 3. : 0.,u.dim*4,u.cold*1.2}; const V of[]{earth,leaf,bark,shade,sky,pale,snow}; V base{}; double sum=1e-6; for (int i=0;i<7;++i) { base=base+of[i]*(k[i]*k[i]); sum+=k[i]*k[i]; } base=base*(1/sum);
    const double shown=all.luck(.30+.25*std::max({l.climb,l.swim,l.browse,double(u.wings>0)})) ? all.in(-.42,.42) : all.in(-.05,.05), lum=mix(.44,.13,u.dark)*mix(1,1.25,u.plates);
    c.base=tone(base,shown*(1-u.dim),all.in(.95,1.2),lum); c.belly=tone(creature::mix(base,V{.62,.54,.34},.62),shown*.5,.85,std::min(.58,mix(.58,.42,u.dark))); if (l.browse>.6 || u.dim>.5) c.belly=tone(creature::mix(base,V{.52,.48,.50},.75),shown*.4,.8,.48); c.mark=tone(base,shown+all.in(-.04,.04),1.1,mix(.075,.038,u.dark));
    static constexpr V dyes[]{{.66,.115,.050},{.70,.38,.070},{.10,.30,.33},{.74,.30,.05},{.30,.10,.34},{.62,.14,.22},{.16,.34,.12}}; c.accent=tone(dyes[all.pick(7)],all.in(-.04,.04),1,.25); f.blood=u.blueBlood ? V{.20,.36,.58} : V{.58,.23,.18}; f.horn=V{.36,.25,.115};
    static constexpr V eyes[]{{.46,.27,.045},{.42,.30,.06},{.30,.115,.030},{.20,.36,.46},{.52,.33,.030},{.18,.36,.14},{.40,.14,.30}}; o.iris=eyes[all.pick(7)]; if (l.night>.7) o.iris={.10,.055,.06};
    // Cloth of what grows there: undyed, a little of the dye of the people in it.
    const V dye=c.accent*(1/std::max({c.accent.x,c.accent.y,c.accent.z,1e-3})); w.trim=dye; w.cloth=creature::mix(all.luck(.35) ? V{.74,.66,.50} : V{.62,.55,.44},dye,all.in(.05,.28)); const bool tail=u.tail>.1;
    if (u.wings) { w.body=4; w.low=3; w.beads=true; w.pouches=2; }
    else if (u.cold>.4) { w.legs=1; w.boots=u.toe<1.6; w.body=2; w.shoulders=2; w.pouches=1; w.cloth=creature::mix(w.cloth,V{.42,.30,.22},.4); }
    else if (u.heavy>.5) { w.low=1; w.straps=2; w.cuffs=all.luck(.7); w.beads=all.luck(.7); }
    else if (l.swim>.55 && u.wet>.4) { w.low=2; w.shoulders=all.luck(.75) ? 3 : 0; w.straps=1; w.beads=all.luck(.6); w.cloth=creature::mix(V{.40,.46,.16},dye,all.in(.05,.25)); }
    else if (u.dry>.5) { w.legs=2; w.body=5; w.sash=all.luck(.75); w.cuffs=all.luck(.3); w.cloth=creature::mix(V{.86,.70,.48},dye,all.in(.0,.15)); }
    else if (l.browse>.6) { w.body=3; w.shoulders=all.luck(.75) ? 2 : 1; w.collar=true; w.beads=all.luck(.4); }
    else if (l.climb>.55) { w.legs=1; w.body=1; w.shoulders=1; w.straps=2; w.cuffs=true; w.collar=all.luck(.7); w.pouches=3; }
    else if (l.night>.6) { w.legs=1; w.boots=true; w.body=1; w.shoulders=1; w.waistcoat=true; w.straps=1; w.loops=true; w.collar=all.luck(.7); w.pouches=2; }
    else { w.legs=1; w.boots=u.toe<1.6; w.body=2; w.shoulders=1; w.collar=true; w.beads=all.luck(.6); w.pouches=1+all.pick(2); }
    if (tail && w.legs==1) { w.legs=2; if (w.body==1) w.low=3; } if (u.neck>.06) w.collar=true;
}
/// One of a people that stands as we do (Upright.h, UprightBody.h): man, woman, elder or child of the one shape.
inline Species uprightOf(const Input& in, const upright::Shape& u, int guise) {
    using namespace detail; namespace P=creature::hominid; Species s; s.way=Way::folk; auto& c=s.genome; auto& f=c.face; auto& o=f.own; Dice d(u.seed^(0x5bd1e995ull*std::uint64_t(guise))); const bool child=guise==P::Child, woman=guise==P::Woman, old=guise==P::Elder;
    const double tall=u.heightM*(child ? .62 : woman ? .965 : old ? .96 : 1)*d.in(.985,1.015);
    c.seed=u.seed^(0x9e37ull*std::uint64_t(guise)); c.plan=Plan::upright; c.guise=guise; c.cover=Cover::skin; c.marks=Marks::plain; c.gravity=double(in.planet.env.gravity_mg)/1000*9.80665; c.legs=1; c.arms=u.arms; c.wings=u.wings; c.eyes=u.eyes; c.trunk=tall; c.hip=u.hip*tall*(child ? .92 : 1); c.wide=u.girth*(child ? 1.02 : woman ? .95 : 1); c.deep=.085; c.thick=u.thick; c.neck=.05*tall; c.arm=u.arm*tall; c.skull=u.head*tall*(child ? 1.30 : 1)*d.in(.985,1.015); c.eye=c.skull*u.eye*(child ? 1.10 : woman ? 1.03 : 1); c.ears=c.skull*u.ears*(child ? .8 : 1); c.gloss=.6;
    f.kin=P::Upright; f.fingers=u.fingers; f.hand=u.hand; f.foot=u.foot; f.neck=.05; f.garb=1; f.hem=.33; f.waist=.60;
    o.dome=u.dome; o.back=u.back; o.face=u.face; o.jaw=u.jaw; o.chin=u.chin; o.brow=u.brow; o.muzzle=u.muzzle; o.eye={u.eyeX,u.eyeY,.09}; o.look={u.aside,u.eyeY>.05 ? .08 : 0.,1}; o.lid=u.lid; o.ball=c.eye/c.skull; o.eyes=u.eyes; o.pupil=u.pupil; if (u.eyes==3) { o.more={0,std::max(.21,u.eyeY+.24),.05}; o.wide={0,.30,1}; o.few=.62; } else if (u.eyes==4) { o.more={u.eyeX+.075,u.eyeY+.155,.0}; o.wide={.85,.45,1}; o.few=.50; }
    o.nose=u.nose; o.broad=u.broad; o.trunk=u.trunk; o.mouth=u.mouth; o.low=u.low; o.smile=u.smile; o.lips=u.lips; o.folds=u.folds; o.throat=u.throat; o.neck=u.neck; o.shoulder=u.shoulder; o.hip=u.pelvis; o.belly=u.belly; o.stoop=u.stoop; o.toe=u.toe; o.tail=u.tail; o.ear=u.ear; o.point=u.point; o.web=u.web; o.mane=u.mane; o.horns=u.horns; o.curl=u.curl; o.gills=u.gills; o.hood=u.hood; o.knobs=u.knobs;
    o.spots=u.spots; o.spot=u.spot; o.core=u.core; o.bands=u.bands; o.coat=u.coat; o.veins=u.veins; o.plates=u.plates; o.gloss=u.gloss; o.saddle=u.saddle; o.strokes=u.strokes; o.stripe=u.stripe; o.eyeband=u.eyeband; o.bib=u.bib; o.pale=u.pale; o.shade=u.dim>.5 ? .03 : u.gloss>0 || u.wings ? .22 : .46; dressed(in,u,c);
    if (woman) { o.jaw*=.93; o.brow*=.5; o.lips*=1.15; o.shoulder*=.93; o.hip*=1.06; o.horns*=.7; } if (old) { o.folds=std::min(1.,o.folds+.35); o.stoop+=.5; o.lid*=.9; } if (child) { o.jaw*=.85; o.brow*=.3; o.dome=std::min(1.,o.dome+.25); o.folds*=.4; o.horns*=.25; o.muzzle*=.5; o.knobs*=.7; }
    c.speed=.45*std::sqrt(c.gravity*c.hip); s.massKg=u.massKg*(child ? .33 : woman ? .88 : 1); s.density=1; s.least=1; s.most=guise==P::Man || guise==P::Woman ? 3 : 1; s.share=16; const double T=double(in.planet.env.temperature_C); s.warm={T-25,T+22}; s.cover={0,1}; s.trees={0,.6}; return s; }
/// All of them, for a planet that has them; empty else.
inline std::vector<Species> kindredFor(const Input& in) { std::vector<Species> o; if (in.upright) { const auto u=upright::look(in.planet,in.seed,in.starK,in.ageGyr,in.airKg); if (u.present) for (int g:{creature::hominid::Man,creature::hominid::Woman,creature::hominid::Elder,creature::hominid::Child}) o.push_back(uprightOf(in,u,g)); return o; } const auto t=kindred::look(in.planet,in.seed,in.starK,in.ageGyr,in.folk || in.small || !in.cast.empty()); if (t.present) for (int g:{creature::hominid::Man,creature::hominid::Woman,creature::hominid::Elder,creature::hominid::Child}) o.push_back(kindredOf(in,t,g)); return o; }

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

inline std::vector<Species> make(const Input& in, int most=14) {
    using namespace detail; std::vector<Species> all; const auto atlas=biome::atlas(in.planet); const auto& env=in.planet.env; const double G=double(env.gravity_mg)/1000, g9=G*9.80665, bar=double(env.pressure_Pa)/1e5, o2=bar*double(env.oxygen_permille)/1000, red=in.starK<3900 ? 1 : 0, hard=std::clamp((in.starK-6000)/900,0.,1.);
    Dice luck(in.seed^0xbe57);
    // The lands, one of each kind and warmth, the largest first.
    struct Land { const biome::Biome* b; int zone; }; std::vector<Land> lands; double dryLand=0; for (const auto& b:atlas.biomes) if (!biome::marine(b.kind)) dryLand+=double(b.areaPpm);
    for (const auto& b:atlas.biomes) { if (biome::marine(b.kind) || !b.animals[0].present || (!lands.empty() && double(b.areaPpm)<.02*dryLand)) continue; const double t=double(b.meanMilliC)/1000; const int zone=t<7 ? 0 : t<20 ? 1 : 2, kind=b.kind==biome::Kind::desert || b.kind==biome::Kind::shrubland ? 1 : 0; bool had=false; for (const auto& l:lands) had|=l.zone==zone*2+kind; if (!had) lands.push_back({&b,zone*2+kind}); }
    if (lands.empty()) return all;
    // Three lines of beasts. The first two come from the seed as far as gravity lets them; the third are those without bones, or without legs.
    std::vector<Line> lines; const V wild=in.cover; const auto line=[&](Plan p, int legs) { Line l; l.plan=p; l.legs=legs; l.eyes=std::array<int,5>{2,2,4,4,6}[std::size_t(luck.pick(5))]; l.sprawl=p==Plan::radial ? luck.in(.2,.75) : std::clamp(luck.in(-.15,.35)+.22*(G-1),0.,.8); l.tail=luck.luck(.3) ? 0 : luck.in(.5,1.6); l.hue=luck.in(-.9,.9)*.60; { /* earths and minerals: copper, ochre, ox blood, verdigris, slate blue, ivory, plum */ static constexpr V dyes[]{{.33,.125,.040},{.42,.24,.055},{.30,.055,.040},{.055,.17,.19},{.060,.105,.24},{.46,.36,.20},{.17,.075,.14}}; const double which=luck.in(0,6.999), rich=luck.in(.9,1.15), pale=luck.in(.13,.24); /* three throws, as always: one more and every planet would get other kinds */ l.accent=tone(dyes[int(which)],(which-std::floor(which))*.44-.22,rich,pale); } for (auto& h:l.heads) h=Head(luck.pick(6)); lines.push_back(l); return int(lines.size())-1; };
    const int pairs=G>1.8 ? 3+luck.pick(3) : G<.5 ? 1+luck.pick(3) : 1+luck.pick(3); line(Plan::walker,pairs); line(luck.luck(.62) ? Plan::radial : Plan::walker,0); if (lines[1].plan==Plan::radial) lines[1].legs=G>1.8 ? 6+luck.pick(3) : 3+luck.pick(4); else lines[1].legs=pairs%4+1;
    if (o2>.28 || luck.luck(.35)) { line(Plan::walker,4+luck.pick(2)); lines[2].hard=true; lines[2].sprawl=luck.in(.55,.95); } else line(Plan::serpent,0);
    line(Plan::flyer,1); lines[3].legs=luck.luck(.5) ? 2 : luck.luck(.6) ? 1 : 3; const int wings=lines[3].legs;
    std::vector<Marks> marks{Marks::stripes,Marks::spots,Marks::rings,Marks::net,Marks::saddle,Marks::plain}; for (std::size_t i=marks.size()-1;i>0;--i) std::swap(marks[i],marks[std::size_t(luck.pick(int(i)+1))]); std::vector<Horn> horns{Horn::curved,Horn::fan,Horn::nose,Horn::branched,Horn::spikes}; for (std::size_t i=horns.size()-1;i>0;--i) std::swap(horns[i],horns[std::size_t(luck.pick(int(i)+1))]);
    int turn=0, crowned=0; const auto coat=[&](Species& s, const Line& l, const biome::Biome& b, bool dry) {
        auto& c=s.genome; Dice d(c.seed); const double t=double(b.meanMilliC)/1000; const V land_=dry ? in.sand : creature::mix(in.soil,in.cover,d.in(.25,.7)), ground=creature::mix(land_,V{.20,.155,.105}*(.6*land_.x+.9*land_.y+.6*land_.z)*3.,.40); double light=creature::mix(d.in(.10,.26),dry ? .30 : .17,.35); light=creature::mix(light,.52,hard*.8); if (red) light*=.72; if (t<2) light=creature::mix(light,.5,.55);
        c.base=tone(ground,l.hue+d.in(-.28,.28),d.in(.95,1.75),light*.85); c.belly=tone(creature::mix(ground,V{.47,.37,.26},.55),l.hue*.3,.75,std::min(.55,light*d.in(1.5,2.2))); c.mark=tone(creature::mix(ground,V{.05,.075,.10},.5),l.hue*.5,.9,light*d.in(.14,.34)); if (light<.10) c.mark=tone(l.accent,0,.8,light*3); c.accent=l.accent; c.marks=marks[std::size_t(turn++)%marks.size()]; c.contrast=d.in(.6,1); };
    const auto cover=[&](const bodyplan::Plan& p, const Line& l, Dice& d) { if (l.hard) return Cover::chitin; switch (p.cover) { case bodyplan::Cover::fur: return Cover::fur; case bodyplan::Cover::feathers: return Cover::feathers; case bodyplan::Cover::scales: return d.luck(.3) ? Cover::plates : Cover::scales; case bodyplan::Cover::plates: case bodyplan::Cover::shell: return Cover::plates; case bodyplan::Cover::chitin: return Cover::chitin; default: return Cover::skin; } };
    const auto add=[&](Way way, int li, const Land& land, double kg, const biome::Animal& a, Kin kin=Kin::none) {
        const Line& l=lines[std::size_t(li)]; const auto& b=*land.b; const double t=double(b.meanMilliC)/1000; const bool dry=land.zone%2; Species s; s.way=way; s.kin=kin; s.massKg=kg; s.biome=b.id; s.density=double(a.densityMilli)/1000; auto& c=s.genome; c.seed=in.seed^(0x9e3779b97f4a7c15ull*std::uint64_t(all.size()+7)); Dice d(c.seed+3); c.plan=l.plan; c.gravity=g9; c.legs=l.legs; c.eyes=l.eyes; const double cold=creature::smooth(12,-6,t), hot=creature::smooth(18,30,t); const bool eats=way==Way::hunter || way==Way::stalker; s.hunts=eats;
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
            c.plan=Plan::flyer; c.wings=wings; const double air=std::max(in.airKg,.15), area=.19*std::pow(kg,2./3)*std::pow(G*1.2/air,.35)*(way==Way::soarer ? 1.5 : 1), aspect=way==Way::soarer ? d.in(7,10) : d.in(4.5,7); c.trunk=std::cbrt(kg/1000/.050); c.wide=c.trunk*.30; c.deep=c.trunk*.31; const double both=std::sqrt(area/wings*aspect); c.span=both/2; c.chord=area/wings/both*1.35; c.sweep=d.in(.1,.55); c.hip=c.trunk*.5; c.thick=c.trunk*.045; c.legs=1; c.neck=c.trunk*d.in(.12,.5); c.rise=d.in(.05,.3); c.skull=c.trunk*d.in(.26,.36); c.head=d.luck(.6) ? Head::beak : d.luck(.5) ? Head::snout : Head::hammer; c.tail=c.trunk*d.in(.3,1); c.tailThick=.35; c.eye=c.skull*.10; c.ears=c.sail=c.hump=c.spines=c.shield=0; c.horn=d.luck(.35) ? Horn::fan : Horn::none; c.horns=c.skull*.5; c.speed=std::sqrt(2*kg*g9/(air*area*.8)); if (c.cover==Cover::chitin || c.cover==Cover::plates) c.cover=Cover::skin; if (d.luck(.35)) c.cover=Cover::skin; s.low=way==Way::soarer ? 14 : 5; s.top=way==Way::soarer ? 60 : 26; }
        if (way==Way::drifter) { const double air=in.airKg; c.plan=Plan::floater; c.wings=1+d.pick(3); c.legs=4+d.pick(5); c.wide=T*d.in(.34,.46); c.deep=T*d.in(.34,.5); c.trunk=T; s.massKg=T*c.wide*c.deep*.52*air*.93; c.hip=T*d.in(.35,.8); c.thick=T*.014; c.span=T*d.in(.14,.26); c.chord=T*d.in(.16,.26); c.neck=0; c.rise=0; c.skull=c.deep*.62; c.head=d.luck(.5) ? Head::blunt : Head::maw; c.tail=T*d.in(.16,.3); c.tailThick=.3; c.cover=Cover::skin; c.gloss=.45; c.eye=c.skull*.055; c.ears=c.sail=c.hump=c.shield=c.spines=0; c.horn=Horn::none; c.speed=d.in(.9,1.8); s.low=6; s.top=34; }
        if (kin!=Kin::none) {
            c.ears=c.sail=c.hump=c.spines=c.shield=c.stalk=0; c.horn=Horn::none; c.sprawl=0; c.level=true; c.gloss=.58; c.cover=t<17 && kg<1500 ? Cover::feathers : Cover::scales; const double strong=std::sqrt(std::sqrt(G)), tall=std::clamp(lank,.7,1.3); const auto build=[&](double w, double h) { c.trunk=std::cbrt(kg/1000/(.62*w*h)); c.wide=c.trunk*w; c.deep=c.trunk*h; return c.trunk; };
            if (kin==Kin::tyrant) { const double B=build(d.in(.25,.29),d.in(.35,.40)); c.legs=1; c.hip=B*.86*std::min(tall,1.15); c.thick=B*.105*strong; c.slope=.05; c.head=Head::maw; c.skull=B*d.in(.36,.43); c.neck=B*.36; c.rise=.8; c.tail=B*d.in(1.05,1.3); c.tailThick=.82; c.pillar=.35; c.foreleg=B*d.in(.20,.42); c.eye=c.skull*.05; if (d.luck(.4)) { c.horn=Horn::blade; c.horns=c.skull*.25; } }
            if (kin==Kin::tower) { const double B=build(d.in(.33,.37),d.in(.40,.45)); c.legs=G>1.25 ? 3 : 2; c.hip=B*.84*std::min(tall,1.15); c.thick=B*.106*strong; c.slope=d.in(.02,.22); c.head=d.luck(.5) ? Head::blunt : Head::snout; c.skull=B*.135; c.rise=d.in(.65,1.1); c.neck=std::min(B*d.in(1.4,2),9/G/std::sin(c.rise)); c.tail=B*d.in(1.2,1.7); c.tailThick=.66; c.pillar=1; c.eye=c.skull*.075; if (d.luck(.35)) c.spines=c.deep*.22; }
            if (kin==Kin::horned) { const double B=build(d.in(.36,.40),d.in(.42,.46)); c.legs=2; c.hip=B*.52*std::min(tall,1.15); c.thick=B*.105*strong; c.slope=.02; c.head=Head::beak; c.skull=B*.30; c.neck=B*.17; c.rise=.25; c.tail=B*.6; c.tailThick=.72; c.pillar=.8; c.horn=Horn::brow; c.horns=c.skull*d.in(.7,1.2); c.frill=c.skull*d.in(1.05,1.45); c.eye=c.skull*.06; }
            if (kin==Kin::armoured) { const double B=build(d.in(.50,.56),d.in(.33,.37)); c.legs=G>1.7 ? 3 : 2; c.hip=B*.34*std::min(tall,1.); c.thick=B*.085*strong; c.sprawl=.2; c.slope=0; c.head=Head::blunt; c.skull=B*.20; c.neck=B*.15; c.rise=.15; c.tail=B*d.in(.75,.95); c.tailThick=.45; c.shield=.95; c.pillar=.6; c.flank=c.deep*d.in(.35,.6); c.club=B*d.in(.06,.085); c.eye=c.skull*.055; c.cover=Cover::plates; }
            if (kin==Kin::membrane) { const double air=std::max(in.airKg,.15), area=.24*std::pow(kg,2./3)*std::pow(G*1.2/air,.35), both=std::sqrt(area*d.in(9,12)); c.wings=1; c.fingers=1; c.cover=Cover::skin; c.trunk=std::cbrt(kg/1000/.060); c.wide=c.trunk*.30; c.deep=c.trunk*.32; c.span=both/2; c.chord=area/both*1.4; c.sweep=d.in(.12,.3); c.head=Head::beak; c.skull=c.trunk*d.in(.42,.55); c.neck=c.trunk*d.in(.35,.6); c.rise=.35; c.tail=c.trunk*.14; c.horn=Horn::blade; c.horns=c.skull*d.in(.6,1.3); c.eye=c.skull*.05; c.speed=std::sqrt(2*kg*g9/(air*area*.8)); }
            if (c.plan==Plan::walker) c.speed=.36*std::sqrt(g9*c.hip)*(kin==Kin::armoured ? .7 : kin==Kin::tyrant ? 1 : .8); }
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
    for (std::size_t i=0;i<all.size();++i) for (std::size_t j=0;j<all.size();++j) if (i!=j && all[i].way<Way::folk && all[j].way<Way::folk && !all[i].hunts && !all[j].hunts && all[i].low==0 && all[j].low==0 && all[i].warm.lo==all[j].warm.lo && all[i].cover.hi==all[j].cover.hi) all[i].with.push_back(int(j));
    { const auto kin=kindredFor(in); const int from=int(all.size()); for (int i=0;i<int(kin.size());++i) { all.push_back(kin[std::size_t(i)]); for (int j=0;j<int(kin.size());++j) if (i!=j) all.back().with.push_back(from+j); } }      // last, so that nobody else changes a number
    return all;
}

} // namespace aiverse::genesis::bestiary
