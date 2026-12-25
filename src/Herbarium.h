#pragma once
// GENESIS herbarium: what grows on a planet, from the planet's own numbers. The twin of Bestiary.h; the bodies are grown by FloraGrow.h.
//
// The climate of Biome.h cuts the land into a few lands, by warmth and by water. Each gets its plants storey by storey, as light falls
// through them: a few giants over the roof, the roof, trees between, great leaves in the shade, the floor, the water's edge. A body follows
// the load:
//
//   gravity    a stem as thick as keeps it from buckling under its own weight, trees as high as water climbs (height ~ g^-2/3, PlantPlan.h)
//   wind, air  small crowns and thick or plaited stems under a strong load; where the air is dense, bladders of gas that hold leaves up
//   water      wet heat fills all storeys: buttresses, lianas, guests on the boughs, huge leaves below. Dryness gives stores of water,
//              small leaves or none, thorns, nets that comb the fog
//   warmth     cold makes wood short and leaves narrow, then only cushions and dwarf wood are left
//   star       a red one asks for dark and large leaves, a hard white one for grey waxy ones; one that never moves for sails turned to it
//   rot        the wet dark floor feeds caps, brackets and cups, which need no light
//
// What the numbers do not say is drawn from the seed ONCE for a planet: a few lineages (Kin), each with its way to branch, its leaf, rind,
// flower and colours, and one number by which this life counts (petals, whorls, ribs, trunks). So plants of one planet are akin, and two
// planets with the same numbers are strangers. distance() measures it, and make() lets no two species of a planet come too close.
//
// Same numbers, same plants. No files, no renderer. Names and lines are keys of examples/atlas/lang, as those of the animals (Made.h).
#include "Biome.h"
#include "Flora.h"
#include <string>
#include <vector>

namespace aiverse::genesis::herbarium {
using creature::Dice; using creature::V; using creature::smooth; using creature::mix; using creature::kPi;
using namespace flora;

/// Fields as in bestiary::Input, so that one reader of a planet serves both.
struct Input { biome::Planet planet; std::uint64_t seed=1; double starK=5772, airKg=1.2; V soil{.18,.12,.08}, sand{.3,.24,.16}, cover{.06,.1,.03}; };
/// From the top down. climber: leans on others and grows as a thicket where light falls; guest: sits on boughs and fallen trunks.
enum class Storey { emergent, roof, middle, understorey, shrub, floor, shore, climber, guest };
inline constexpr int kStoreys=9;
struct Species {
    Genome genome; Storey storey=Storey::roof; std::string name, line;
    double share=1;                         // of the plants of its storey on its land; they add up to 1
    double tallM=1, wideM=1;                // of a grown one, by its numbers: height and width of the crown
    double warmFrom=-60, warmTo=80, rainFrom=0, rainTo=1e5;        // yearly means, degrees and millimetres
    int open=0;                             // 1: wants the open, -1: only under others, 0: both
    bool bush=false;                        // many stems or leaves from the ground, nothing to walk under
    bool giant=false;                       // far above every roof, in groves of its own: colossus()
    int land=0, kin=0;                      // which land of the planet (0: the one that has most) and which lineage
};

/// A land of the planet: one kind of warmth and water.
struct Land {
    double T=0, cold=0, hot=0, rain=0, arid=1, wind=1, light=1, season=1, food=1, area=0, roofM=0, cover=0;       // arid, wind load, light: the Earth 1; roofM: how high trees grow; cover: of their crowns
    int zone=1, dry=0;                      // cold, mild, hot; wet, half dry, dry
};

/// A way to build a trunk and to branch. The later ones the Earth has seldom or not at all.
enum class Way { boughs, tiers, fork, tuft, stems, weeping, bottle, stilts, props, plait, helix };
inline constexpr int kWays=11;
/// A lineage of trees and herbs: what all of its species have in common. A side branch of it may differ in one thing, its leaf or its way.
struct Kin { Way way=Way::boughs, sideWay=Way::stems; int leafKind=0, sideLeaf=0; Order order=Order::spiral; Pattern pattern=Pattern::plain; Bark bark=Bark::fissured; double hue=0, light=1, wave=0, teeth=0; V leaf, rind, young, mark; Corolla flower=Corolla::none; V petal, heart, fruit; bool onTrunk=false; };
/// All that is drawn once for a planet.
struct Stock { int count=5; std::vector<Kin> kin; double form[16]{}; V model, seen, leaf, wax, fungus, gill, flesh, glow; bool lights=false; };

namespace detail {
inline double lum(V c) { return .25*c.x+.65*c.y+.10*c.z; }
/// Turn, richness and lightness of a colour. In braces, for their dice then fall from left to right with every compiler; as arguments they need not.
struct Tint { double hue, rich, light; };
inline V colour(Tint t) { const auto [hue,rich,light]=t; V c{1+rich*std::cos(hue),1+rich*std::cos(hue-2.094),1+rich*std::cos(hue+2.094)}; return c*(light/std::max(lum(c),.05)); }
inline V bound(V c) { return {std::clamp(c.x,.006,.85),std::clamp(c.y,.006,.85),std::clamp(c.z,.006,.85)}; }
/// A colour turned about the grey axis, richer, to a given lightness.
inline V tone(V c, Tint t) { const auto [hue,rich,light]=t; const double co=std::cos(hue), si=std::sin(hue), k=(1-co)/3, q=std::sqrt(1./3)*si; const V r{c.x*(co+k)+c.y*(k-q)+c.z*(k+q),c.x*(k+q)+c.y*(co+k)+c.z*(k-q),c.x*(k-q)+c.y*(k+q)+c.z*(co+k)}; const double m=(r.x+r.y+r.z)/3; V o{std::max(.004,m+(r.x-m)*rich),std::max(.004,m+(r.y-m)*rich),std::max(.004,m+(r.z-m)*rich)}; return bound(o*(light/std::max(lum(o),1e-6))); }
/// A leaf: no purple by accident (what is redder and bluer than green keeps its red alone), blue only as deep slate, neither a pure paint nor
/// ashes, dark but never a black hole.
inline V leafy(V c) {
    if (std::min(c.x,c.z)>c.y) c.z=.8*c.y;
    if (c.z>c.y) { c.z=std::min(c.z,1.35*c.y); c.x=std::min(c.x,.8*c.y); }
    const bool green=c.z<=.86*c.y && c.x<=1.05*c.y; if (green) { c.x=std::min(c.x,.77*c.y); c.z=std::min(c.z,.55*c.y); }          // green is green, neither khaki nor teal
    double top=std::max({c.x,c.y,c.z}); const double low=std::min({c.x,c.y,c.z}), q=(top-low)/top; const double full=c.z>c.y ? .42 : .75; if (q<full) { const double k=full/std::max(q,.02), m=(c.x+c.y+c.z)/3; c=q<.05 ? V{m*.95,m*1.1,m*.62} : V{std::max(m+(c.x-m)*k,.3*m),std::max(m+(c.y-m)*k,.3*m),std::max(m+(c.z-m)*k,.3*m)}; top=std::max({c.x,c.y,c.z}); }
    c={std::max(c.x,.16*top),std::max(c.y,.22*top),std::max(c.z,.09*top)}; c.z=std::min(c.z,1.35*c.y); if (green) { c.x=std::clamp(c.x,.44*c.y,.76*c.y); c.z=std::clamp(c.z,.20*c.y,.40*c.y); } const double l=lum(c); return bound(c*(std::clamp(l,.026,.24)/l)); }

/// The climate of Biome.h in yearly means, without its animals and pigments, for they take half a second.
inline std::vector<Land> lands(const biome::Planet& p) {
    using namespace biome; using I=biome::I; const auto c=climate(p); const auto& e=p.env; const I tilt=p.tiltTenths>900 ? 1800-p.tiltTenths : std::clamp<I>(p.tiltTenths,0,900), ecc=std::clamp<I>(p.eccentricityPermille,0,800); const double ocean=std::clamp(double(e.ocean_permille)/1000,0.,1.), G=std::clamp(double(e.gravity_mg)/1000,.1,5.);
    if (ocean>=1) return {};
    double flux[bands][months], w[bands], total=0; for (int b=0;b<bands;++b) { w[b]=double(biome::detail::bandWeight(b))/2e6; for (int m=0;m<months;++m) { flux[b][m]=c.locked ? std::max(0.,double(cosT(100*I(b)+50))*4/1e6) : double(daily(-850+100*I(b),biome::detail::declination(tilt,m)).flux*biome::detail::distance(ecc,m))/1e6; total+=flux[b][m]*w[b]/months; } }
    const double column=std::clamp(double(e.pressure_Pa),1e3,1e7)/101325/G, inertia=2/(1+std::sqrt(column)), yf=std::min(double(c.yearEarthDays)/(double(c.yearEarthDays)+60)*425/365,1.15); double T[bands], swing[bands], rain[bands], light[bands], all=0;
    for (int b=0;b<bands;++b) { double q=0, lo=1e9, hi=0; for (auto& f:flux[b]) { f/=std::max(total,1e-9); q+=f/months; lo=std::min(lo,f); hi=std::max(hi,f); } light[b]=q; T[b]=double(e.temperature_C)+double(c.transportMilliC)/1000*(c.locked && q>1 ? std::sqrt(q)-1 : q-1); swing[b]=c.seasons ? 24*inertia*yf*(hi-lo)/2*std::clamp((T[b]+30)/30,.55,1.) : 0;
        double r=0; for (int m=0;m<months;++m) r+=(c.locked ? .3+1.7*std::max(0.,double(cosT(100*I(b)+50))/1e6) : 1+.8*double(cosT(c.nCells*2*std::min<I>(std::abs(-850+100*I(b)-(c.seasons ? biome::detail::declination(tilt,m)/2 : 0)),900)))/1e6)/months; rain[b]=r*std::exp2((std::clamp(T[b],-60.,60.)-15)/12); all+=rain[b]*w[b]; }
    Land sum[9]; for (auto& q:sum) q.light=0;
    const double lee=.15+.7*ocean*ocean, peak=4800/G; std::vector<Land> out;
    for (int b=0;b<bands;++b) for (int side=0;side<2;++side) for (int k=0;k<landClasses;++k) {
        Land l; l.T=T[b]-6.5e-3*G*peak*std::pow((2*k+1)/16.,3); l.rain=std::clamp(double(e.rain_mm),0.,1e4)*rain[b]/std::max(all,1e-9)*(side ? lee : 2-lee); l.light=light[b]; l.cold=l.T-swing[b]; l.hot=l.T+swing[b]; if (l.hot<0 || l.light<.02) continue;
        const auto f=plantplan::factors(biome::detail::local(p,I(l.T*1000),I(l.rain),I(l.light*1000),I(swing[b]*1000))); l.arid=double(f.aridity)/1000; l.area=w[b]*(1-ocean)/(2*landClasses); if (f.productivity<20 || l.T<-14) continue;
        l.zone=l.T<5 ? 0 : l.T<17 ? 1 : 2; l.dry=l.arid<1.5 ? 0 : l.arid<3 ? 1 : 2; auto& s=sum[l.zone*3+l.dry]; s.zone=l.zone; s.dry=l.dry; const double a=l.area; s.area+=a; s.T+=l.T*a; s.rain+=l.rain*a; s.light+=l.light*a; s.cold+=l.cold*a; s.hot+=l.hot*a; }
    for (auto& s:sum) { if (s.area<=0) continue; for (double* x:{&s.T,&s.rain,&s.light,&s.cold,&s.hot}) *x/=s.area; const auto env=biome::detail::local(p,I(s.T*1000),I(s.rain),I(s.light*1000),I((s.hot-s.cold)*500)); const auto f=plantplan::factors(env);
        s.arid=double(f.aridity)/1000; s.wind=double(f.wind)/1000; s.light=double(f.light)/1000; s.season=double(f.season)/1000; s.food=double(f.productivity)/1000; using plantplan::Leaf; const plantplan::Form form{plantplan::Habit::branched,plantplan::Stem::woody,s.cold<-6 ? Leaf::needle : Leaf::broad};
        s.roofM=std::min(double(plantplan::height(plantplan::Layer::canopy,form,f))/1000,62.); s.cover=s.roofM>=2.5 && s.food>=.12 ? std::min(1.,.6*std::sqrt(std::min(1/std::max(s.arid,.05),1.5))*std::clamp(std::sqrt(std::min(s.food,3.))*s.season,0.,1.5)) : 0; out.push_back(s); }
    const auto worth=[](const Land& l) { return l.area*(.35+std::min(1.,l.food*l.season/std::max(l.arid,1.))); }; std::stable_sort(out.begin(),out.end(),[&](const Land& a, const Land& b) { return worth(a)>worth(b); }); const double most=out.empty() ? 0 : worth(out[0]);
    while (out.size()>1 && (out.size()>4 || worth(out.back())<.06*most)) out.pop_back();
    return out;
}

/// Leaf architectures; `wet` and `dry`: how well they serve there. long_: of the whole leaf against a simple one.
struct LeafKind { Blade blade; Compound compound; Veins veins; double width; int lobes, leaflets; double deep, long_, wet, dry; };
inline constexpr LeafKind kLeaves[]={
    {Blade::oval,Compound::simple,Veins::pinnate,.46,0,1,0,1.1,1,.5},        {Blade::heart,Compound::simple,Veins::radial,.85,0,1,0,1.2,1,.2},
    {Blade::lobed,Compound::simple,Veins::pinnate,.62,5,1,.5,1.35,.8,.4},     {Blade::hand,Compound::simple,Veins::radial,.95,5,1,.6,1.4,.8,.3},
    {Blade::lance,Compound::pinnate,Veins::pinnate,.33,0,13,0,3.4,1,.8},      {Blade::oval,Compound::pinnate,Veins::net,.5,0,9,0,3,1,.8},
    {Blade::oval,Compound::twice_pinnate,Veins::pinnate,.42,0,11,0,4.2,.8,1.2}, {Blade::spoon,Compound::palmate,Veins::pinnate,.36,0,7,0,2.2,.9,.4},
    {Blade::round,Compound::trifoliate,Veins::net,.85,0,3,0,1.7,.6,.7},       {Blade::strap,Compound::simple,Veins::parallel,.11,0,1,0,3,.6,1},
    {Blade::ribbon,Compound::simple,Veins::parallel,.07,0,1,0,3.4,.6,.6},     {Blade::fan,Compound::simple,Veins::forked,1.25,20,1,.4,1.2,.8,.7},
    {Blade::round,Compound::simple,Veins::radial,.98,0,1,0,1.1,.8,.4},        {Blade::star,Compound::simple,Veins::radial,1,5,1,.6,1.3,.7,.4},
    {Blade::arrow,Compound::simple,Veins::net,.7,0,1,.3,1.3,.8,.2},           {Blade::lance,Compound::frond,Veins::forked,.14,0,27,0,4,.9,.3},
    {Blade::spoon,Compound::simple,Veins::parallel,.4,0,1,0,1,.5,.9},         {Blade::thread,Compound::twice_pinnate,Veins::forked,.05,0,15,0,3,.5,.8}};
inline constexpr int kLeafKinds=int(sizeof kLeaves/sizeof kLeaves[0]);

template <class F> int draw(Dice& d, int n, F weight) { double all=0; for (int i=0;i<n;++i) all+=std::max(0.,double(weight(i))); double r=d.roll()*all; for (int i=0;i<n;++i) { r-=std::max(0.,double(weight(i))); if (r<0) return i; } for (int i=n-1;i>=0;--i) if (weight(i)>0) return i; return 0; }

/// The radius a stem of height H needs: a column buckles under its own weight at (1.96 E r^2 / (density g))^(1/3) (Greenhill); it stands
/// `safe` times below that, more under wind. Green wood 11 GPa and 900 kg/m3; flesh swollen with water .05 GPa and 1000.
inline double stem(double H, double G, double wind, double safe=2.2, bool flesh=false) { const double E=flesh ? 5e7 : 1.1e10, m=flesh ? 1000 : 900; return std::sqrt(m*9.80665*G*std::pow(safe*std::pow(std::max(wind,.6),2./9)*H,3)/(1.96*E)); }
}

/// The lineages of a planet. Every one is drawn for the land that has most; elsewhere the climate bends it (Maker).
inline Stock stock(const Input& in, const std::vector<Land>& lands) {
    using namespace detail; Stock s; Dice d(in.seed^0x4e7ba); if (lands.empty()) return s; const Land& l=lands[0]; const double wet=smooth(1.8,.5,l.arid), dry=1-wet, windy=smooth(1.15,3,l.wind), G=double(in.planet.env.gravity_mg)/1000, red=smooth(4300,3300,in.starK), hard=smooth(6000,6900,in.starK), still=double(in.planet.env.locked!=0);
    s.count=3+d.pick(5); const auto pc=pigment::of(plantplan::light(plantplan::Leaf::broad,plantplan::Layer::canopy,in.planet.env)).leaf; const V model{double(pc[0])/1000,double(pc[1])/1000,double(pc[2])/1000};
    // The pigment of the model, half way to the green seen from afar; of a leaf, not of paint. Its lightness follows the star.
    const auto even=[](V c, double to) { return c*(to/std::max(lum(c),1e-4)); }; s.model=even(model,.08); s.seen=even(leafy(in.cover),.08); V c=mix(mix(s.model,s.seen,.4),V{.085,.085,.06},.15); s.leaf=leafy(tone(c,{d.in(-.16,.16),d.in(.85,1.15),mix(.092,.050,red)*d.in(.86,1.18)}));
    s.wax=leafy(mix(s.leaf,V{.17,.185,.165},.5)); const double warm=d.luck(.65) ? d.in(.15,1.1) : d.in(-kPi,kPi); s.fungus=colour({warm,d.in(.35,.9),d.in(.05,.2)}); s.gill=colour({warm+d.in(-.7,.7),d.in(.1,.6),d.in(.3,.6)}); s.flesh=leafy(tone(mix(s.leaf,V{.10,.10,.07},.3),{d.in(-.35,.2),d.in(.6,.95),d.in(.07,.14)})); s.lights=d.luck(.25+.5*red+.2*still); s.glow=colour({d.in(1.6,3.9),.9,.35});
    // How far this life went with each form without wood.
    for (auto& f:s.form) f=std::pow(d.in(.25,1),2.);
    const double bloom=d.in(-kPi,kPi), fruit=d.in(-1.2,1.2), bark=d.in(-.25,.3); const int family=d.pick(4);
    // Ways to branch by the loads of the land; one of the ways the Earth hardly knows is always among them.
    const double way[kWays]={1.,.7+.3*red,.3+.7*dry,.5+.5*windy+.2*(G>1.4),.35+.4*dry+.4*windy,.5*(1-windy),1.3*dry,.7*wet,.8*wet*(G<1.3 ? 1 : .5),.5+.8*windy+.4*(G>1.4),.45+.4*still+.3*windy}; bool had[kWays]{}, leaf[kLeafKinds]{};
    for (int i=0;i<5;++i) { Kin k; const int w=draw(d,kWays,[&](int q) { return had[q] || (i==1 && q<int(Way::stilts)) || (i==0 && q>=int(Way::bottle)) ? 0. : way[q]; }); had[w]=true; k.way=Way(w);
        k.leafKind=draw(d,kLeafKinds,[&](int q) { const auto& f=kLeaves[q]; return leaf[q] ? 0. : mix(f.dry,f.wet,wet)*(windy>.5 && f.long_>2.8 ? .6 : 1)*(k.way==Way::tuft || k.way==Way::fork ? (f.long_>1.5 ? 1.5 : .2) : f.blade==Blade::strap || f.blade==Blade::ribbon ? .35 : 1); }); leaf[k.leafKind]=true;
        // hue and light: from yellow green to blue green, light and dark, each lineage its own
        k.order=k.way==Way::tiers ? Order::whorl : std::array{Order::spiral,Order::opposite,Order::whorl,Order::two_rows}[std::size_t((family+(d.luck(.6) ? 0 : d.pick(4)))%4)]; k.hue=.17*((i*2+family)%5-2)+d.in(-.07,.07); k.light=std::array{1.0,1.55,.78,1.28,.9}[std::size_t((i+family)%5)]*d.in(.9,1.12); const double seen=d.luck(.55) ? d.in(.05,.3) : d.in(.6,.9); k.leaf=leafy(tone(mix(mix(s.model,s.seen,seen),V{.085,.085,.06},.15),{d.in(-.12,.12),1,lum(s.leaf)})); k.wave=d.luck(.4) ? d.in(.2,.6) : d.in(0,.15); k.teeth=d.luck(.35) ? d.in(.3,.8) : 0; k.pattern=d.luck(.3) ? Pattern(1+d.pick(6)) : Pattern::plain;
        const double o2=double(in.planet.env.oxygen_permille)/1000; k.bark=k.way==Way::plait ? Bark::plaited : k.way==Way::tuft ? (d.luck(.5) ? Bark::fibrous : Bark::rings) : Bark(draw(d,8,[&](int q) { return std::array{1.,.8,.9+.5*wet,.5+.4*hard,.4,.5,.25+.6*dry,.15+(o2>.28 ? 3 : 0)}[std::size_t(q)]; }));
        const double pale=k.bark==Bark::smooth || k.bark==Bark::peeling ? d.in(.13,.30) : d.in(.045,.13); k.rind=tone(mix(V{.16,.115,.08},in.soil,.35),{bark+d.in(-.35,.35),d.in(.3,1.45),mix(pale,.28,hard*.6)}); k.young=leafy(tone(s.leaf,d.luck(.3) ? Tint{-d.in(.55,.95),.9,lum(s.leaf)*1.25} : Tint{-d.in(.1,.3),1.1,lum(s.leaf)*1.7})); k.mark=bound(mix(colour({bloom+d.in(-.4,.4),.42,.12}),s.leaf,.5));
        k.flower=d.luck(.8) ? Corolla(1+d.pick(8)) : Corolla::none; k.petal=colour({bloom+(d.luck(.65) ? d.in(-.35,.35) : kPi+d.in(-.5,.5)),d.in(.25,.66),d.in(.2,.5)}); k.heart=colour({bloom+d.in(1.5,2.6),.55,.35}); k.fruit=colour({fruit+d.in(-.4,.4),d.in(.4,.8),d.in(.08,.3)}); k.onTrunk=wet>.6 && d.luck(.3); k.sideLeaf=draw(d,kLeafKinds,[&](int q) { return q==k.leafKind ? 0. : mix(kLeaves[q].dry,kLeaves[q].wet,wet)*(kLeaves[q].veins==kLeaves[k.leafKind].veins ? 3 : 1); }); k.sideWay=Way(draw(d,kWays,[&](int q) { return q==w ? 0. : way[q]; })); s.kin.push_back(k); }
    return s;
}

// ---- how unlike two plants are ---------------------------------------------------------------------------------------------------

namespace detail {
inline double apart(double a, double b, double full) { return std::min(1.,std::fabs(std::log(std::max(a,1e-4)/std::max(b,1e-4)))/std::log(full)); }        // 1 where one is `full` times the other
inline double hues(V a, V b) { const V d{std::cbrt(a.x)-std::cbrt(b.x),std::cbrt(a.y)-std::cbrt(b.y),std::cbrt(a.z)-std::cbrt(b.z)}; return std::min(1.,creature::len(d)/.38); }
inline double tall(const Genome& g) { return std::max(g.wood.present ? g.wood.height+(g.leaf.present && g.leaf.tuft ? g.leaf.length*.5 : 0) : 0,g.flesh.form!=Form::none ? g.flesh.height : 0); }
/// Width of the crown by the numbers.
inline double wide(const Genome& g) {
    double r=0; const auto& w=g.wood; if (w.present) { r=w.radius; if (w.fork>1) r+=w.height*.55*std::sin(std::min(80.,w.forkAngle*1.25)*kPi/180); else if (w.orders>0) { const auto& a=w.axis[0]; const flora::detail::Crown c=flora::detail::crownOf(g,w.height); const bool broad=c.broad; if (broad) r=c.reach; else r+=w.height*a.length*std::max(.35,std::sin(a.angle*kPi/180))*(w.orders>1 ? 1.12 : 1); if (!broad && w.trunks>1 && w.fused<.5) r+=w.height*.12; } if (g.leaf.present) r+=g.leaf.length*(g.leaf.tuft ? .85 : .4); }
    if (g.flesh.form!=Form::none) r=std::max(r,g.flesh.height*g.flesh.wide*(g.flesh.count>1 ? 1+.5*std::sqrt(double(g.flesh.count)) : 1));
    return 2*r; }
}
/// 0: the same, 1: nothing in common. Silhouette .3, build .2, leaf .25, rind .1, colours .15; for bodies without wood the flesh stands for build and leaf.
inline double distance(const Genome& a, const Genome& b) {
    using namespace detail; const auto no=[](bool same) { return same ? 0. : 1.; }; const auto differ=[](double p, double q, double full) { return std::min(1.,std::fabs(p-q)/full); }; const double ha=tall(a), hb=tall(b); const bool fa=a.flesh.form!=Form::none && !a.wood.present, fb=b.flesh.form!=Form::none && !b.wood.present;
    double shape=.45*apart(ha,hb,5)+.35*apart(wide(a)/ha,wide(b)/hb,4), build=0, leaf=0, rind=.6*no(a.rind.kind==b.rind.kind)+.4*hues(a.rind.base,b.rind.base), paint=0;
    if (fa!=fb) return .3*(shape+.2)+.2+.25+.1*rind+.15*hues(fa ? a.flesh.skin : a.leaf.top,fb ? b.flesh.skin : b.leaf.top);
    if (fa) { const auto &p=a.flesh, &q=b.flesh; shape+=.2*no(p.form==q.form); build=.7*no(p.form==q.form)+.1*apart(p.count,q.count,6)+.1*apart(p.joints,q.joints,6)+.1*differ(p.branch,q.branch,.8); leaf=.5*no(p.form==q.form)+.2*differ(p.ribs,q.ribs,12)+.15*differ(p.curve,q.curve,.8)+.15*differ(p.thin,q.thin,.8); paint=.7*hues(p.skin,q.skin)+.2*hues(p.inside,q.inside)+.1*no(p.pattern==q.pattern); }
    else { const auto &p=a.wood, &q=b.wood; shape+=.2*no(p.outline==q.outline); const auto &x=a.leaf, &y=b.leaf;
        build=.2*apart(p.trunks,q.trunks,5)+.15*differ(p.fused,q.fused,.7)+.15*no(p.fork==q.fork)+.1*differ(p.orders,q.orders,3)+.12*differ(p.coil,q.coil,1.5)+.08*differ(p.swell,q.swell,1)+.1*no(p.root==q.root)+.1*no(x.tuft==y.tuft); if (p.orders && q.orders) build+=.05*differ(p.axis[0].angle,q.axis[0].angle,60)+.05*differ(p.axis[0].lift,q.axis[0].lift,1); build=std::min(1.,build*1.5);
        leaf=x.present!=y.present ? 1 : !x.present ? 0 : .32*no(x.blade==y.blade)+.23*no(x.compound==y.compound)+.2*apart(x.length,y.length,8)+.1*apart(x.width,y.width,4)+.07*differ(x.holes,y.holes,.5)+.08*no(x.pattern==y.pattern); paint=.6*hues(x.top,y.top)+.4*(a.bloom.flower==Corolla::none && b.bloom.flower==Corolla::none ? 0 : a.bloom.flower!=b.bloom.flower ? 1 : hues(a.bloom.petal,b.bloom.petal)); }
    return .3*shape+.2*build+.25*leaf+.1*rind+.15*paint;
}
/// Of two lists: how far the nearest thing is that the other planet has, over all species, both ways.
inline double distance(const std::vector<Species>& a, const std::vector<Species>& b) {
    if (a.empty() || b.empty()) return a.empty()==b.empty() ? 0 : 1;
    const auto one=[](const auto& p, const auto& q) { double sum=0; for (const auto& x:p) { double best=1; for (const auto& y:q) best=std::min(best,distance(x.genome,y.genome)); sum+=best; } return sum/double(p.size()); }; return .5*(one(a,b)+one(b,a));
}

// ---- the plants ------------------------------------------------------------------------------------------------------------------

namespace detail {
enum class Role { tree, great, herb, tussock, bush, fungus, store, strange, cushion, climber, guest, shore };
struct Maker {
    const Input& in; const Stock& st; const Land& l; double G, wet, dry, windy, freeze, red, hard, still, dense, soft, moist, sway; Dice d{1};
    Maker(const Input& i, const Stock& s, const Land& land) : in(i), st(s), l(land), G(std::clamp(double(i.planet.env.gravity_mg)/1000,.1,5.)), wet(smooth(1.8,.5,land.arid)), dry(smooth(1.4,4,land.arid)), windy(smooth(1.15,3,land.wind)), freeze(smooth(3,-9,land.cold)), red(smooth(4300,3300,i.starK)), hard(smooth(6000,6900,i.starK)), still(i.planet.env.locked!=0), dense(smooth(1.5,2.4,i.airKg)), soft(std::pow(G,-.55)), moist(std::clamp(std::pow(land.arid,-.5),.4,1.3)), sway(std::pow(std::max(land.wind,.25),-1./3)) {}
    int weight=0; void say(Species& s, int w, const char* t) { if (w>weight) { weight=w; s.line=t; } }
    void again() { if (weight<46) weight=0; }       // a role has its own reason; only living light stands over it

    /// Leaves of a lineage where they hang in light `lit` 0..1; the climate shrinks, narrows, greys them.
    void leaves(Species& s, const Kin& k, double lit, double size) {
        auto& f=s.genome.leaf; int kind=k.leafKind; const auto& q=kLeaves[kind]; f.present=true; f.blade=q.blade; f.compound=q.compound; f.veins=q.veins; f.width=q.width*d.in(.85,1.18); f.leaflets=std::max(3,int(std::lround(q.leaflets*d.in(.75,1.3)))); if (q.leaflets==3) f.leaflets=3; if (q.leaflets==1) f.leaflets=1; if (q.compound==Compound::palmate) f.leaflets=std::max(5,st.count+(st.count<5 ? 2 : 0)); f.lobes=q.lobes>9 ? 4*st.count : q.lobes ? std::max(3,st.count) : 0; f.deep=q.deep*d.in(.8,1.3); f.teeth=k.teeth; f.wave=k.wave; f.order=k.order; f.pattern=k.pattern; if (lit>.5 && f.pattern>Pattern::margined && d.luck(.75)) f.pattern=Pattern::plain;
        const double warmth=std::clamp(1+(l.T-15)*.015,.6,1.3), shade=mix(2.1,1.,lit)*std::clamp(std::pow(std::max(l.light,.05),-.3),.8,1.5); f.length=std::clamp(.105*q.long_*moist*sway*shade*warmth*size*d.in(.8,1.25),.012,6.); f.droop=std::clamp(.2+.35*wet+d.in(-.1,.15)-.2*hard,.02,.9); f.curl=d.in(.08,.35)+.25*dry; f.dense=mix(.75,1.15,wet)*d.in(.85,1.15)*(q.long_>2.5 && q.width<.45 ? 1.45 : 1); f.shine=mix(.35,.65,1-hard)*mix(1,.7,dry);
        f.gloss=std::clamp(.52-.2*wet+.12*dry+d.in(-.06,.08),.2,.85); f.thick=std::clamp(.15+.5*dry+.3*hard+.1*windy,0.,1.); double light=lum(st.leaf)*k.light*mix(.85,1.15,lit); V c=tone(k.leaf,{k.hue+d.in(-.09,.09),d.in(.95,1.25),light}); c=mix(c,st.wax,std::clamp(.6*hard+.5*dry,0.,.75)); f.top=leafy(c); f.under=leafy(tone(mix(f.top,st.wax,.5),{0,.8,lum(f.top)*1.75})); f.tip=wet*d.in(.45,1.); f.sere=std::clamp(.005+.05*dry+.03*(1-std::min(1.,l.season)),.004,.09); f.vein=leafy(tone(f.top,{-.12,.9,lum(f.top)*(d.luck(.8) ? 2.1 : .6)})); f.young=k.young; f.mark=lit<.4 && d.luck(.5) ? leafy(tone(st.leaf,{-.2,.8,lum(st.leaf)*2.4})) : k.mark; if (lit<.35 && f.pattern==Pattern::plain && d.luck(.45)) f.pattern=Pattern(1+d.pick(5));
        // The leaf part has added a stalk and the count of a rosette; asked for by name, as in wood().
        const double stalk=(f.compound==Compound::trifoliate || f.compound==Compound::palmate ? .85 : f.compound==Compound::simple ? (f.blade==Blade::fan || f.blade==Blade::heart || f.blade==Blade::arrow || f.blade==Blade::round || f.blade==Blade::hand || f.blade==Blade::star ? .75 : f.blade==Blade::strap || f.blade==Blade::ribbon ? 0. : .22) : .18)*d.in(.8,1.2); [&](auto& t) { if constexpr (requires { t.stalk; }) t.stalk=stalk; }(f);
        // Frost and drought cut a leaf down: narrow, whole, short.
        if (freeze>.35) { f.blade=kind%2 ? Blade::scale : Blade::needle; f.compound=Compound::simple; f.veins=Veins::parallel; f.width=f.blade==Blade::scale ? .45 : .07; f.lobes=0; f.leaflets=1; f.holes=0; f.length=f.blade==Blade::scale ? .012 : d.in(.025,.07); f.pattern=Pattern::plain; f.wave=0; f.thick=.55; f.dense*=1.3; f.top=leafy(f.top*.82); }
        else if (dry>.45 && f.length>.02) { f.length*=.55; f.width*=.8; }
        if (st.lights && lit<.3 && d.luck(.25)) { f.glow=d.in(.15,.4); say(s,46,"В вечной тени полога его жилки светятся: на свет слетаются те, кто переносит пыльцу."); }
    }
    void rosette(Species& s, int least, int more) { const int n=least+d.pick(more); [&](auto& t) { if constexpr (requires { t.rosette; }) t.rosette=n; }(s.genome.leaf); }
    void flowers(Species& s, const Kin& k, double size, double dense) { auto& b=s.genome.bloom; b.flower=k.flower; b.petals=st.count; b.petal=bound(tone(k.petal,{d.in(-.15,.15),1,lum(k.petal)*d.in(.85,1.15)})); b.heart=bound(k.heart); b.size=size*d.in(.7,1.4)*mix(1,.6,windy)*mix(1,.5,freeze); b.dense=k.flower==Corolla::none ? 0 : dense*d.in(.4,1.3); b.onTrunk=k.onTrunk; if (d.luck(.55)) { b.fruit=d.in(.1,.5); b.fruitSize=size*d.in(.5,1.6); b.fruitColour=bound(k.fruit); } }
    void rind(Species& s, const Kin& k, double r) { auto& b=s.genome.rind; b.kind=k.bark; b.base=bound(tone(k.rind,{d.in(-.05,.05),1,lum(k.rind)*d.in(.85,1.2)})); b.deep=bound(b.base*d.in(.2,.34)); b.patch=bound(tone(mix(b.base,V{.27,.26,.22},.45),{0,.8,lum(b.base)*1.7})); b.rough=d.in(.4,.8); b.tile=std::clamp(r*3.2,.15,1.8); b.moss=std::clamp(wet*(l.T<24 ? .65 : .4)*d.in(.6,1.3),0.,1.); b.lichen=std::clamp((.1+.6*freeze+.25*smooth(24,10,l.T))*d.in(.4,1.2),0.,1.); b.mossColour=leafy(tone(st.leaf,{-.1,1.05,lum(st.leaf)*.6})); }

    /// Wood of a lineage at height H. crown: where boughs begin.
    void wood(Species& s, const Kin& k, double H, double crown, Way way) {
        auto& w=s.genome.wood; w.present=true; w.height=H; const int n=st.count; w.radius=std::max(stem(H,G,l.wind,2.2*d.in(.95,1.15))*mix(1.05,1.28,smooth(12,45,H)),.004+.004*H); w.lean=d.in(0,.05)+.05*windy+.09*still; const double spread=std::clamp(std::pow(std::max(l.light,.05),-.25),.85,1.3)*mix(1,.7,windy)*mix(1,.72,freeze)*std::pow(G,-.12)*std::sqrt(std::min(1.,38/H));
        w.orders=H>9 ? 3 : 2; w.axis[0]={9+d.pick(6),crown,1,.36*spread*d.in(.88,1.12),.72,d.in(54,70),12,d.in(0,.26),.2,k.order,n}; w.axis[1]={9,.25,1,.46,.72,48,12,.2,.2,k.order==Order::whorl ? Order::spiral : k.order,n}; w.axis[2]={6,.2,1,.42,.75,45,14,.1,.2,k.order==Order::whorl ? Order::spiral : k.order,n}; w.outline=freeze>.5 ? Outline::cone : Outline::dome;
        s.genome.leaf.tuft=false; w.roots=5+d.pick(5); w.root=wet>.5 && H>14 ? Root::buttress : H>4 ? Root::flare : Root::plain; w.rootHigh=w.root==Root::buttress ? d.in(.08,.17)*std::min(1.25,std::sqrt(G)+.15) : .05; w.rootWide=w.root==Root::buttress ? d.in(.09,.15) : .06; if (w.root==Root::buttress) { say(s,8,"Почва мокрая и мягкая, поэтому ствол стоит на досках-корнях."); }
        switch (way) {
            case Way::boughs: if (d.luck(.35)) { w.axis[0].count=8; w.axis[1].count=6; w.axis[0].wander=.4; } if (dry>.3) { w.outline=Outline::umbrella; w.axis[0].from=.6; w.axis[0].lift=.5; say(s,14,"Сухо: крона плоская, как зонт, и бережёт тень над своими корнями."); } break;
            case Way::tiers: w.outline=Outline::tiers; w.axis[0]={n*(5+d.pick(2)),crown*.75,1,.40*spread,.75,d.in(78,90),5,.08,.08,Order::whorl,n}; w.axis[1].order=Order::two_rows; w.axis[1].angle=55; w.axis[1].count=10; say(s,20,"Ветви ярусами, с просветами между ними: косой свет проходит до нижних."); break;
            case Way::fork: w.fork=n%2 ? 3 : 2; w.forkAngle=d.in(24,38); w.orders=w.fork==3 ? (H>9 ? 5 : 4) : H>9 ? 7 : 5; w.axis[0].from=mix(.36,.62,crown); w.axis[0].spread=7; for (auto& a:w.axis) a.length=.40;
                w.outline=Outline::umbrella; s.genome.leaf.tuft=true; w.root=Root::flare; say(s,18,"Каждая ветвь кончается развилкой и пучком листьев: новых почек по бокам у этого рода нет."); break;
            case Way::tuft: w.orders=0; w.axis[0].from=.9; w.radius=std::max(stem(H,G,l.wind,1.7),.03+std::min(.012*H,.06+.004*H)); s.genome.leaf.tuft=true; w.outline=Outline::umbrella; w.root=wet>.6 && d.luck(.4) ? Root::stilts : Root::mound; w.rootHigh=.07; w.rootWide=.05; say(s,16,windy>.4 ? "Один ствол без ветвей: ветру не за что взяться, а листья складываются по нему." : "Один ствол и один венец листьев: ветвиться этот род не умеет."); break;
            case Way::stems: if (H>13) { w.trunks=std::clamp(n,3,6); w.fused=d.in(.28,.4); w.radius*=1.35; w.outline=Outline::umbrella; w.axis[0].from=std::max(.6,crown); w.crook=.09; w.root=wet>.5 ? Root::buttress : Root::flare; say(s,37,"Несколько стволов от одного корня расходятся и держат одну крону: упадёт один, остальные устоят."); break; } w.trunks=std::clamp(n+d.pick(3),3,9); w.fused=0; w.radius=std::max(stem(H,G,l.wind,1.7),.003+.003*H)*std::sqrt(double(w.trunks))/1.2; w.outline=Outline::vase; w.axis[0].from=std::max(.3,crown*.8); w.axis[0].count=6; w.axis[0].length*=.7; w.root=Root::mound; say(s,17,"Много тонких стволов от одного корня: сломает один, останутся другие."); break;
            case Way::weeping: w.outline=Outline::weeping; w.orders=2; w.axis[0].count+=3; w.axis[0].length*=1.25; w.axis[0].lift=-.5; w.axis[1].count=13; w.axis[1].lift=-1; w.axis[1].length=.55; w.beard=std::max(w.beard,.3*wet); w.axis[0].from=std::min(crown,.4); say(s,17,"Ветви висят: дождь сбегает по ним к земле, и листья не гниют."); break;
            case Way::bottle: w.swell=d.in(.7,1.5); w.radius*=1.15; w.axis[0].from=std::max(crown,.72); w.axis[0].count=8; w.axis[0].length*=.85; w.axis[0].lift=.45; w.outline=Outline::umbrella; w.root=Root::flare; say(s,34,"Ствол раздут: в нём вода от одного дождя до другого."); break;
            case Way::stilts: w.root=Root::stilts; w.rootHigh=d.in(.14,.28); w.rootWide=d.in(.09,.16); w.roots=2*n; say(s,32,"Стоит на высоких корнях-ходулях: внизу вода и гниль, а корням нужен воздух."); break;
            case Way::props: w.props=d.in(.6,1.); w.axis[0].length*=1.35; w.axis[0].angle=d.in(68,82); w.axis[0].from=std::min(crown,.4); w.axis[0].count=8; w.outline=Outline::umbrella; w.root=Root::props; say(s,35,"С ветвей спускаются корни и становятся стволами: одно дерево растёт вширь, как роща."); break;
            case Way::plait: w.trunks=std::clamp(n,3,6); w.fused=d.in(.55,.88); w.radius*=1.15; w.axis[0].count+=8; w.coil=d.in(.25,.7); say(s,40,G>1.4 ? "Тяжесть велика: несколько стволов сплелись в один, и канат не ломается там, где сломалась бы палка." : windy>.35 ? "Ветер силён: сплетённые стволы гнутся и скользят друг по другу, как пряди каната." : "Несколько ростков сплелись в один ствол: вместе они раньше выходят к свету."); break;
            case Way::helix: w.coil=d.in(1.1,2.6); w.axis[0].count=7; w.axis[0].order=Order::spiral; say(s,40,still>.5 ? "Солнце стоит на месте, и ствол, пока рос, обходил винтом тени соседей." : windy>.35 ? "Ствол завит винтом: на ветру он пружинит, а не ломается." : "Ствол растёт винтом вслед за светом, который ходит по кругу между кронами."); break; }
        // How wide a crown is for its height is a law of the storey: roof trees .5 to .8, giants .5 to .7, those between slimmer; wind and weight take from it.
        if (auto& a=w.axis[0]; flora::detail::crownOf(s.genome,H).broad) { const bool giant=s.storey==Storey::emergent, roof=s.storey==Storey::roof; double ratio=way==Way::props ? d.in(.95,1.35) : giant ? d.in(.6,.76) : roof ? d.in(.54,.8) : s.storey==Storey::shrub || s.storey==Storey::climber ? d.in(.7,1.1) : d.in(.45,.75); ratio*=mix(1,.68,windy)*mix(1,.75,freeze)*std::pow(std::max(G,.3),-.1)*std::clamp(spread,.85,1.15); if (way==Way::props) ratio=std::min(ratio,1.4); a.length=.5*std::min(ratio,46/H); }
        // Fields the wood part has added: ribs down the trunk, their turn, knots, taper. Asked for by name, so that this file stands without them too.
        const bool one=w.orders==0; const double flute=one ? 0 : k.bark==Bark::smooth || k.bark==Bark::rings ? .08 : w.root==Root::buttress || w.root==Root::knees ? d.in(.25,.6) : d.in(.08,.35); const double twist=way==Way::helix ? d.in(1,2.5) : way==Way::plait ? .8 : 0; const int joints=way==Way::stems && (k.bark==Bark::rings || k.bark==Bark::smooth) ? 12+d.pick(14) : 0; const double taper=one ? .35 : freeze>.5 ? .92 : .68;
        [&](auto& t) { if constexpr (requires { t.flute; t.twist; t.joints; t.taper; }) { t.flute=flute; t.twist=twist; t.joints=joints; t.taper=taper; } }(w);
        if (G>1.8) say(s,15,"Тяжесть велика: дерево низкое, а ствол толстый, иначе он сложится под своим весом.");
        if (G<.45 && H>25) say(s,24,"Тяжесть мала: тонкий ствол поднимается туда, где на Земле он бы сложился.");
        if (still>.5) say(s,12,"Солнце не движется: ствол наклонён к нему, и вся листва с одной стороны.");
    }

    Species tree(Storey z, const Kin& k) {
        Species s; s.storey=z; const double R=l.roofM; const bool closed=l.cover>=.35; double H=R*d.in(.88,1.1), crown=.52, lit=1; Way way=k.way;
        if (z==Storey::emergent) { H=std::min(R*d.in(1.35,1.62),88.); crown=.66; if (way==Way::stems || way==Way::tuft || way==Way::weeping) way=Way::boughs; } else if (z==Storey::middle) { H=R*d.in(.42,.62); crown=.38; lit=.55; } else if (z==Storey::understorey) { H=std::clamp(R*d.in(.16,.28),2.,9.); crown=.3; lit=.2; } if (!closed) { H*=.55; crown*=.8; } if (way==Way::tuft) H*=.72; if (way==Way::bottle || way==Way::props) H*=.8;
        leaves(s,k,lit,1); wood(s,k,H,crown,way); auto& g=s.genome; if (z==Storey::emergent) { if (g.wood.fork<2) { const bool heads=way!=Way::tiers && dry<.3 && d.luck(.4); g.wood.outline=way==Way::tiers ? Outline::tiers : heads ? Outline::dome : Outline::umbrella; g.wood.axis[0].count=way==Way::tiers ? 3*st.count : heads ? 7 : 11+d.pick(5); if (heads) { g.wood.axis[1].count=7; g.wood.axis[0].from=d.in(.52,.6); } g.wood.axis[0].lift=.03; g.wood.axis[0].angle=way==Way::tiers ? 84 : heads ? d.in(42,58) : d.in(64,82); g.wood.axis[0].wander=.3; } say(s,19,"Стоит над лесом: ветер там сильнее, поэтому крона плоская, а листья мелкие."); g.leaf.length*=.75; }
        if (g.leaf.tuft) { if (way==Way::tuft) rosette(s,16,8); const double L=way==Way::fork ? std::clamp(H*.09,.25,1.4) : std::clamp(H*.26,.5,5.); g.leaf.length=L*mix(1,.7,windy)*mix(1,.5,freeze)*d.in(.85,1.15); g.leaf.dense=1; }
        if (freeze>.35) say(s,22,"Зимой мороз: листья узкие, а крона острая, и снег с неё съезжает.");
        if (hard>.5) say(s,13,"Свет жёсткий: листья серые от воска и повёрнуты к солнцу ребром.");
        if (red>.5) say(s,11,"Звезда красная: лист тёмный и большой, чтобы не упустить ни крохи света.");
        const double hang=wet*smooth(8,24,l.T)*(z==Storey::emergent || z==Storey::roof ? 1 : .45); g.wood.lianas=std::max(0.,hang*d.in(.25,1)); g.wood.guests=std::max(0.,hang*d.in(.3,1)); if (way!=Way::weeping) g.wood.beard=wet*smooth(26,12,l.T)*d.in(.2,1); if (hard>.5) g.leaf.droop=std::max(g.leaf.droop,.75);
        rind(s,k,g.wood.radius); if (dry>.6 && d.luck(.4)) { g.rind.kind=Bark::thorny; } flowers(s,k,z==Storey::emergent ? .07 : .05,z==Storey::middle ? .3 : .15); s.open=closed ? (z==Storey::middle || z==Storey::understorey ? -1 : 0) : 1; return s; }

    /// Great leaves under the roof: little light, no wind, water enough.
    Species great(const Kin& k, bool ferny) {
        Species s; s.storey=Storey::understorey; leaves(s,k,.08,1); auto& g=s.genome; auto& f=g.leaf; const double tall=std::clamp(l.roofM*d.in(.09,.2),1.6,7.5), L=std::clamp(d.in(.9,2.1)*mix(.55,1.15,wet)*std::pow(G,-.2)*(red>.5 ? 1.25 : 1),.4,2.8);
        if (ferny) { f.length=std::min(L*1.7,4.); if (f.compound==Compound::simple || f.compound==Compound::trifoliate || f.compound==Compound::palmate) { f.compound=std::array{Compound::pinnate,Compound::frond,Compound::twice_pinnate}[std::size_t(d.pick(3))]; f.leaflets=17+2*d.pick(7); f.lobes=0; f.holes=0; f.width=f.compound==Compound::frond ? d.in(.09,.16) : std::clamp(f.width,.2,.5); if (f.blade==Blade::fan || f.blade==Blade::hand || f.blade==Blade::star) f.width=.6; }
            rosette(s,13,8); wood(s,k,tall,1,Way::tuft); g.wood.root=Root::mound; g.rind=Rind{}; rind(s,k,g.wood.radius); g.rind.kind=Bark::fibrous; g.wood.beard=wet*.5; f.droop=d.in(.35,.6); again(); say(s,26,"Ствол из старых черешков, а наверху венец перистых листьев: так лист шире, чем выдержал бы целый."); }
        else { f.length=L; if (f.compound!=Compound::simple && f.compound!=Compound::palmate && !(f.compound==Compound::trifoliate)) { f.blade=std::array{Blade::oval,Blade::heart,Blade::arrow,Blade::hand,Blade::lobed}[std::size_t(k.leafKind%5)]; f.compound=Compound::simple; f.leaflets=1; f.width=d.in(.45,.95); f.lobes=f.blade==Blade::hand || f.blade==Blade::lobed ? std::max(3,st.count) : 0; if (f.veins==Veins::forked) f.veins=Veins::parallel; }
            f.width=std::max(f.width,.22); const bool parted=f.compound==Compound::trifoliate || f.compound==Compound::palmate; if (parted) { f.width=std::min(f.width,f.compound==Compound::palmate ? .36 : .58); rosette(s,5,3); } else rosette(s,8,5); wood(s,k,tall*(k.way==Way::stems ? .8 : .55),1,Way::tuft); g.wood.orders=0; g.wood.radius=std::max(g.wood.radius,.035*L+.02); if (d.luck(.5)) { g.wood.trunks=std::clamp(st.count-1,2,parted ? 3 : 6); g.wood.radius*=1.3; } rind(s,k,g.wood.radius); g.rind.kind=d.luck(.5) ? Bark::rings : Bark::fleshy; again(); say(s,25,"Под пологом почти нет ветра и мало света: лист вырос огромным и ловит каждое пятно солнца.");
            f.droop=d.in(.3,.55); }
        f.tuft=true; f.dense=1; flowers(s,k,.16,.12); g.bloom.onTrunk=false; s.open=-1; s.bush=!ferny; return s; }

    /// A rosette on the floor or on a bough: a stem as short as a hand, all leaves from it.
    Species rosette(const Kin& k, Storey z, double L) {
        Species s; s.storey=z; const bool shady=l.cover>=.35 && z!=Storey::shore; leaves(s,k,shady ? .12 : 1,1); auto& g=s.genome; auto& f=g.leaf; f.length=std::max(.03,L*mix(1,.45,freeze)*mix(1,.6,dry)*std::pow(G,-.25)); f.width=std::max(f.width,.06); g.wood.present=true; g.wood.orders=0; g.wood.height=std::max(.02,f.length*d.in(.1,.22)); g.wood.radius=std::max(.004,f.length*.03); g.wood.root=Root::plain; g.wood.trunks=1; f.tuft=true; f.droop=d.in(.2,.5); f.dense=1; g.rind.kind=Bark::fleshy; g.rind.base=leafy(f.under); g.rind.deep=leafy(f.top*.6); g.rind.patch=g.rind.base; g.rind.tile=.15; flowers(s,k,f.length*.22,.4); g.bloom.onTrunk=false;
        s.bush=true; s.open=shady ? -1 : 1; return s; }

    Species bush(const Kin& k) {
        Species s; s.storey=Storey::shrub; leaves(s,k,.8,.8); auto& g=s.genome; const double H=std::clamp(1.7*std::pow(G,-1./3)*sway*mix(.25,1.1,l.season)*d.in(.75,1.5),.12,4.); wood(s,k,H,.2,k.way==Way::weeping || k.way==Way::tiers ? k.way : Way::stems); again(); g.wood.orders=2; g.wood.trunks=std::clamp(st.count+d.pick(3),3,9); g.wood.root=Root::plain; g.wood.axis[0].length=.5; if (g.leaf.compound!=Compound::simple) g.leaf.length=std::min(g.leaf.length,H*.35); rind(s,k,g.wood.radius); flowers(s,k,.04,.5); s.bush=true; s.open=l.cover>=.35 ? 0 : 1;
        if (dry>.5 && d.luck(.6)) { g.leaf.present=false; g.rind.kind=Bark::thorny; g.rind.base=leafy(mix(st.leaf,st.wax,.6)); g.rind.deep=leafy(g.rind.base*.4); g.wood.radius*=1.5; g.wood.axis[0].angle=d.in(25,75); g.wood.axis[1].angle=d.in(35,85); say(s,36,"Листьев нет: в сухости они теряли бы воду, и свет ловят сами зелёные ветви, закрытые шипами."); }
        else if (freeze>.35) { g.wood.lean=.2; g.wood.outline=Outline::umbrella; say(s,27,"Мороз и ветер срезают всё, что выше снега, поэтому дерево стелется."); } else say(s,10,l.cover>=.35 ? "Растёт там, где упало старое дерево и открылся свет." : dry>.2 ? "Стволики короткие, листья мелкие: воды здесь на дерево не хватает." : "Много стволиков от земли: съедят одни, отрастут другие.");
        return s; }

    Species tussock(const Kin& k) { Species s=rosette(k,Storey::floor,std::clamp(.8*sway*mix(.4,1.2,wet)*d.in(.6,1.5),.12,1.6)); auto& f=s.genome.leaf; f.compound=Compound::simple; f.blade=d.luck(.5) ? Blade::ribbon : Blade::thread; f.width=f.blade==Blade::ribbon ? .03 : .012; f.veins=Veins::parallel; f.lobes=0; f.leaflets=1; f.dense=2.2; f.droop=d.in(.3,.6); f.length=std::clamp(.8*sway*mix(.4,1.2,wet)*d.in(.6,1.5),.12,1.6); f.top=leafy(mix(f.top,V{.22,.18,.08},.55*dry)); f.under=leafy(f.top*1.25); if (k.flower!=Corolla::none) s.genome.bloom.flower=Corolla::plume; s.open=1; again(); say(s,12,"Узкие листья от самой земли: их объедают, сушат и жгут, а они отрастают от корня."); return s; }

    Species climber(const Kin& k) { Species s; s.storey=Storey::climber; leaves(s,k,.7,1.2); const double H=std::clamp(l.roofM*d.in(.14,.3),1.5,9.); wood(s,k,H,.15,Way::stems); auto& g=s.genome; again(); g.wood.trunks=std::clamp(st.count+2,4,9); g.wood.fused=d.in(.1,.35); g.wood.radius=H*.011; g.wood.coil=d.in(.8,2.4); g.wood.lean=d.in(.15,.35); g.wood.orders=2; g.wood.axis[0].count=7; g.wood.axis[0].length=.45; g.wood.axis[0].lift=-.3; g.wood.axis[0].wander=.6; g.wood.axis[1].lift=-.7; g.wood.outline=Outline::weeping; g.wood.lianas=1; g.wood.root=Root::plain; rind(s,k,g.wood.radius); g.rind.kind=d.luck(.5) ? Bark::plaited : Bark::fibrous; flowers(s,k,.07,.7); g.bloom.onTrunk=false; s.open=0; s.bush=true; say(s,31,"Своего ствола почти нет: обвивает чужие и так без лишней древесины выходит к свету."); return s; }

    Species guest(const Kin& k) { Species s=rosette(k,Storey::guest,d.in(.35,.8)); rosette(s,18,12); again(); auto& f=s.genome.leaf; f.thick=.6; if (f.blade!=Blade::strap && f.blade!=Blade::ribbon && d.luck(.5)) { f.blade=Blade::strap; f.compound=Compound::simple; f.width=.13; f.veins=Veins::parallel; f.lobes=0; f.holes=0; } if (f.pattern==Pattern::plain) f.pattern=Pattern::striped; s.genome.bloom.dense=.9; s.genome.bloom.size=f.length*.35; s.open=0; say(s,31,"Живёт на чужих ветвях: пьёт дождь из чаши своих листьев и до земли не достаёт."); return s; }

    /// A body without wood. `H`: its height on the Earth.
    Species body(Form form, Storey z, double H, bool rot) {
        Species s; s.storey=z; auto& g=s.genome; g.wood.present=false; g.leaf.present=false; auto& f=g.flesh; f.form=form; const int n=st.count; f.height=std::clamp(H*soft*d.in(.8,1.25),.04,22.); f.ribs=0; f.lean=d.in(.02,.18)+.1*windy+.12*still; f.curve=d.in(.1,.35); f.ragged=d.in(.05,.3); f.thin=.2; f.gloss=mix(.55,.3,wet); f.shine=.3; f.count=1; f.pattern=d.luck(.45) ? Pattern(1+d.pick(6)) : Pattern::plain; double w=.4;
        if (rot) { f.skin=bound(tone(st.fungus,{d.in(-.3,.3),d.in(.8,1.2),lum(st.fungus)*d.in(.6,1.3)})); f.inside=bound(tone(st.gill,{d.in(-.2,.2),1,lum(st.gill)*d.in(.8,1.2)})); f.mark=bound(tone(st.gill,{d.in(-.5,.5),1.1,.35})); } else { const auto& k=st.kin[std::size_t(d.pick(int(st.kin.size())))]; f.skin=leafy(mix(tone(st.flesh,{d.in(-.2,.2),1,lum(st.flesh)*d.in(.75,1.3)}),st.wax,.5*dry+.4*hard)); f.skin=bound(mix(f.skin,mix(V{.13,.115,.075},in.soil,.4),.42)); f.inside=bound(mix(k.petal,st.gill,.4)); f.mark=bound(k.mark); if (d.luck(.6)) flowers(s,k,std::clamp(f.height*.12,.01,.14),.35); }
        switch (form) {
            case Form::cap: w=d.in(.3,.55); f.count=1+d.pick(n); f.curve=d.in(0,.8); f.thin=d.in(.1,.7); f.ribs=d.luck(.6) ? 3*n : 0; f.joints=d.luck(.2) ? 3 : 1; f.branch=d.luck(.3) ? d.in(.3,.8) : 0; say(s,28,f.height>1.2 ? "Кормится упавшими стволами. Тяжесть и воздух позволили шляпке вырасти выше человека." : "Света ему не нужно: он ест упавшие листья, а под шляпкой прячет споры от ливня."); break;
            case Form::bracket: w=d.in(.35,.6); f.count=n+d.pick(4); f.ribs=n; f.joints=1+d.pick(2); f.branch=d.in(0,.8); f.curve=d.in(.1,.5); say(s,28,"Полками сидит на мёртвом дереве и ест его изнутри."); break;
            case Form::cup: w=d.in(.24,.6); f.count=1+d.pick(n); f.joints=1+d.pick(2); f.ribs=d.luck(.5) ? 2*n : 0; f.curve=d.in(.2,.8); f.thin=d.in(.2,.6); say(s,29,rot ? "Чаша собирает капли: они выбивают из неё споры." : "Дождь вымыл из почвы пищу, и чаша с водой ловит мелкую живность."); break;
            case Form::puff: w=d.in(.4,.65); f.count=2+d.pick(n); f.ragged=d.in(.1,.5); say(s,28,"Ветра у земли нет, поэтому шар ждёт удара капли и выдыхает споры облаком."); break;
            case Form::coral: w=d.in(.45,.9); f.count=1; f.joints=3+d.pick(4); f.branch=d.in(.5,1); say(s,28,rot ? "Ветвится без листьев: чем больше поверхности, тем больше спор уносит сырой воздух." : "Ветвится, как коралл: холодный туман оседает на каждом отростке."); break;
            case Form::column: w=d.in(.075,.13); f.ribs=2*n+d.pick(4); f.depth=d.in(.15,.3); f.joints=d.luck(.5) ? 3+d.pick(4) : 1; if (d.luck(.3)) f.curve=.8; f.branch=d.luck(.5) ? d.in(.2,.8) : 0; f.count=1+d.pick(n); f.spines=dry*d.in(.4,1); say(s,33,"Столб с рёбрами запасает воду: после дождя рёбра расходятся, в засуху тень от них бережёт кожу."); break;
            case Form::barrel: w=d.in(.38,.62); f.ribs=3*n; f.depth=d.in(.08,.2); f.count=1+d.pick(3); f.spines=dry*d.in(.3,1); say(s,33,"Шар теряет меньше всего воды: кожи на нём мало, а запас большой."); break;
            case Form::pads: w=d.in(.5,.8); f.joints=3+d.pick(4); f.branch=d.in(.5,1); f.count=1+d.pick(3); f.thin=d.in(.15,.35); f.spines=dry*d.in(.2,.8); say(s,33,still>.5 ? "Плоские ломти развёрнуты к неподвижному солнцу и хранят воду." : "Плоские ломти стоят ребром к полуденному солнцу и хранят воду."); break;
            case Form::bladder: w=d.in(.17,.3); f.count=1+d.pick(n); f.joints=1+d.pick(3); f.branch=d.in(0,.8); f.ribs=d.luck(.5) ? n+2 : 0; f.depth=.12; f.shine=.7; f.thin=.7; f.curve=d.in(.3,.8); say(s,45,dense>.3 ? "Воздух плотный: пузырь с лёгким газом держит растение без ствола." : "Пузырь полон газа: так низкое тело поднимается над соседями без древесины."); break;
            case Form::sail: w=d.in(.35,.6); f.thin=.9; f.shine=.7; f.count=1+d.pick(n); f.joints=1+d.pick(3); f.ribs=n+3+d.pick(4); f.depth=.25; f.curve=d.in(.1,.5); say(s,44,still>.5 ? "Солнце стоит на месте, и парус раз и навсегда повёрнут к нему." : red>.5 ? "Свет слабый и красный: вместо листьев один широкий парус." : "Вместо листьев одна жилистая перепонка: в тихом воздухе её не рвёт."); break;
            case Form::tube: w=d.in(.25,.5); f.count=1+d.pick(3); f.shine=.6; f.thin=.6; f.branch=d.in(.2,1); say(s,42,hard>.4 ? "Свет жёсткий: живая ткань спрятана внутри трубки, а стенка его рассеивает." : "Пучок трубок тянет воздух снизу вверх и так остывает."); break;
            case Form::coil: w=d.in(.35,.5); f.count=2+d.pick(n); f.branch=d.in(.2,.9); f.spines=d.in(.1,.5); f.lean=d.in(.2,.4); f.curve=d.in(.2,.6); say(s,43,dry>.4 ? "В сухость свёрнут в спираль, после дождя раскручивается." : "Растёт витком, как пружина: распрямляясь, поднимает споры над травой."); break;
            case Form::lattice: w=d.in(.38,.55); f.thin=.4; f.ribs=14+d.pick(16); f.depth=d.in(.2,.32); f.joints=1+d.pick(2); f.count=1+d.pick(3); say(s,44,dry>.4 ? "Решётка вычёсывает воду из тумана, а ветер проходит насквозь." : windy>.4 ? "Ветер проходит сквозь решётку и не валит её." : "Решётка вместо сплошной стенки: столько же опоры, а весит вдвое меньше."); break;
            default: w=d.in(1.1,2.2); f.count=1+d.pick(n); f.ragged=d.in(.2,.6); f.thin=0; say(s,30,"Плотная подушка держит тепло: внутри неё теплее, чем снаружи."); break; }
        if (rot && d.luck(st.lights ? .7 : .12)) { f.glow=d.in(.25,.7); f.inside=st.glow; say(s,46,"В темноте у земли светится: на свет приходят те, кто разносит споры."); }
        f.wide=std::max(w*std::pow(G,.2),stem(f.height,G,l.wind,1.4,true)/f.height); g.rind.kind=form==Form::lattice ? Bark::fibrous : Bark::fleshy; g.rind.base=f.skin; g.rind.deep=bound(f.skin*.4); g.rind.patch=bound(mix(f.skin,V{.45,.46,.42},.4)); g.rind.tile=std::clamp(f.height*.5,.1,1.2); g.rind.rough=f.ragged; s.open=rot ? -1 : z==Storey::floor && l.cover>=.35 ? 0 : 1; s.bush=f.height<2.5; return s; }

    Species make(Role role, Storey z, const Kin& k, std::uint64_t seed) {
        d=Dice(seed); weight=0; Species s; const auto form=[&](std::initializer_list<std::pair<Form,double>> of) { std::vector<std::pair<Form,double>> v(of); return v[std::size_t(draw(d,int(v.size()),[&](int i) { return v[std::size_t(i)].second*st.form[int(v[std::size_t(i)].first)]; }))].first; };
        switch (role) {
            case Role::tree: s=tree(z,k); break;
            case Role::great: s=great(k,z==Storey::middle); break;
            case Role::herb: s=rosette(k,Storey::floor,d.in(.18,.6)); say(s,9,l.cover>=.35 ? "Листья лежат у самой земли: света там мало, и тянуться вверх не к чему." : "Розетка у земли: там теплее и меньше ветра."); break;
            case Role::tussock: s=tussock(k); break;
            case Role::bush: s=bush(k); break;
            case Role::fungus: { const Form f=form({{Form::cap,1.3},{Form::bracket,.8},{Form::cup,.8},{Form::puff,.6},{Form::coral,.7}}); s=body(f,Storey::floor,d.luck(.3) ? d.in(.7,1.8) : d.in(.12,.5),true); break; }
            case Role::store: { const Form f=form({{Form::column,1.2},{Form::barrel,.9},{Form::pads,1.},{Form::coil,.4}}); s=body(f,z,z==Storey::shrub ? d.in(.8,2.6) : d.in(3,7),false); if (s.genome.flesh.form==Form::barrel) { s.genome.flesh.height=std::min(s.genome.flesh.height,1.6); s.storey=s.genome.flesh.height<.7 ? Storey::floor : Storey::shrub; } break; }
            case Role::strange: { const Form f=form({{Form::bladder,.15+3*dense},{Form::sail,.3+2.2*still+.8*red-.25*windy},{Form::lattice,.4+1.2*dry+.5*windy},{Form::tube,.4+1.5*hard},{Form::coil,.5},{Form::coral,.3+1.2*freeze},{Form::cup,.5*wet}}); s=body(f,z,z==Storey::floor ? d.in(.25,.7) : z==Storey::shrub ? d.in(.8,2.2) : d.in(2.2,6)*(l.season),false); break; }
            case Role::cushion: { const Form f=d.luck(.8) ? Form::cushion : Form::coral; s=body(f,Storey::floor,d.in(.08,.3),false); break; }
            case Role::climber: s=climber(k); break;
            case Role::guest: s=guest(k); break;
            case Role::shore: if (d.luck(.45) && l.cover>=.35) { s=tree(Storey::middle,k); s.genome.wood.root=d.luck(.5) ? Root::knees : Root::stilts; s.genome.wood.rootHigh=.16; s.genome.wood.rootWide=.14; s.genome.wood.lianas*=.5; again(); say(s,32,"Стоит в воде: корни поднимаются над ней, чтобы дышать."); } else { s=rosette(k,Storey::shore,d.in(.9,1.9)); auto& f=s.genome.leaf; f.droop=.15; f.dense=1.5; if (f.compound==Compound::simple && f.length>.7 && f.width>.3) { f.wave=.4; } s.genome.wood.trunks=st.count; again(); say(s,21,"У воды света и влаги вдоволь: листья встают прямо из ила."); } s.storey=Storey::shore; s.open=1; break; }
        // A whole blade of a metre reads as a sheet, and tears as one: great ones are cut, holed or folded.
        if (auto& f=s.genome.leaf; f.present && f.compound==Compound::simple && f.length>.5 && f.width>.3) {
            if (f.lobes) f.deep=std::max(f.deep,f.lobes>9 ? .35 : .55);
            else if (d.luck(.55) || f.blade==Blade::round) { f.holes=d.in(.3,.75); say(s,30,"В огромном листе окна: струи ливня проходят сквозь него и не рвут край."); }
            else { f.wave=std::max(f.wave,d.in(.45,.75)); if (f.veins==Veins::net) f.veins=Veins::pinnate; if (d.luck(.7)) f.torn=d.in(.35,.9); } }
        if (s.line.empty()) s.line=s.storey==Storey::middle ? "Стоит в полутени под кровлей леса: крона рыхлая, и листья не заслоняют друг друга." : "Держит крону вровень с соседями: выше ветер, ниже темно.";
        s.genome.seed=seed; s.tallM=detail::tall(s.genome); s.wideM=detail::wide(s.genome); if (s.wideM>62 && !flora::detail::crownOf(s.genome,s.genome.wood.height).broad) { s.genome.wood.axis[0].length*=62/s.wideM; s.wideM=detail::wide(s.genome); }
        return s; }
};

inline std::vector<std::pair<Role,Storey>> plan(const Land& l) {
    using R=Role; using S=Storey; const bool warm=l.T>=11 && l.dry==0;
    if (l.cover>=.35 && l.roofM>=5 && warm) return {{R::tree,S::roof},{R::great,S::understorey},{R::tree,S::emergent},{R::fungus,S::floor},{R::tree,S::middle},{R::herb,S::floor},{R::guest,S::guest},{R::climber,S::climber},{R::great,S::middle},{R::shore,S::shore},{R::tree,S::roof},{R::strange,S::shrub},{R::fungus,S::floor},{R::great,S::understorey},{R::tree,S::emergent},{R::tree,S::middle},{R::bush,S::shrub},{R::tree,S::roof},{R::strange,S::understorey},{R::fungus,S::floor},{R::herb,S::floor},{R::guest,S::guest},{R::tree,S::understorey}};
    if (l.cover>=.2 && l.roofM>=2.5 && l.dry==0) return {{R::tree,S::roof},{R::cushion,S::floor},{R::bush,S::shrub},{R::tree,S::roof},{R::fungus,S::floor},{R::herb,S::floor},{R::strange,S::shrub},{R::tree,S::middle},{R::shore,S::shore},{R::fungus,S::floor},{R::great,S::middle},{R::tree,S::roof},{R::bush,S::shrub},{R::tussock,S::floor}};
    if (l.dry==1 && l.cover>=.12) return {{R::tree,S::roof},{R::tussock,S::floor},{R::store,S::shrub},{R::bush,S::shrub},{R::strange,S::shrub},{R::tree,S::roof},{R::shore,S::shore},{R::store,S::middle},{R::herb,S::floor},{R::tree,S::middle},{R::strange,S::middle},{R::tussock,S::floor},{R::bush,S::shrub}};
    if (l.T<5) return {{R::cushion,S::floor},{R::bush,S::shrub},{R::strange,S::floor},{R::tussock,S::floor},{R::cushion,S::floor},{R::shore,S::shore},{R::herb,S::floor},{R::strange,S::shrub},{R::bush,S::shrub},{R::fungus,S::floor}};
    return {{R::store,S::shrub},{R::bush,S::shrub},{R::strange,S::shrub},{R::tussock,S::floor},{R::store,S::middle},{R::tree,S::roof},{R::strange,S::floor},{R::store,S::shrub},{R::shore,S::shore},{R::cushion,S::floor},{R::bush,S::shrub},{R::strange,S::middle},{R::herb,S::floor},{R::store,S::shrub}};
}

/// What a tree is told by from afar; 0: no tree.
inline int silhouette(const Genome& g) { const auto& w=g.wood; if (!w.present) return 0; if (w.fork>1) return 1; if (w.orders==0) return w.height<3 ? 0 : 2; if (w.props>.5) return 3; if (w.outline==Outline::tiers) return 4; if (w.outline==Outline::weeping) return 5; if (w.trunks>2) return w.fused>.5 ? 6 : 7; if (w.coil>1) return 8; if (w.swell>.5) return 9; if (w.root==Root::stilts) return 10; return w.outline==Outline::umbrella ? 11 : w.outline==Outline::cone ? 12 : 13; }

/// Names by what is seen first; the later ones are for a planet that has the first already.
inline std::vector<const char*> names(const Species& s) {
    const auto& g=s.genome; std::vector<const char*> n; const auto say=[&](bool is, const char* w) { if (is) n.push_back(w); }; const auto many=[&](std::initializer_list<const char*> w) { std::vector<const char*> v(w); for (std::size_t i=0;i<v.size();++i) n.push_back(v[(i+g.seed/7)%v.size()]); };
    if (!g.wood.present) { /* plain rows: MSVC loses lists inside a list */ static constexpr const char* of[][3]={{"Безымянник"},{"Зонтогриб","Крышевик","Шлемовик"},{"Свечник","Рёбростол","Столбец"},{"Ломтевик","Блинница","Плоскостой"},{"Бочонник","Водохлёб","Кадушник"},{"Пузырница","Газовик","Висюн"},{"Чашница","Росопивец","Капельник"},{"Трубочник","Органник","Дудник"},{"Парусница","Перепонник","Солнцестав"},{"Завиток","Пружинник","Спиральник"},{"Кораллица","Рогатик","Ветвеплоть"},{"Полочник","Ступенник","Карнизник"},{"Решётник","Сетевик","Туманник"},{"Подушечник","Кочковник","Теплокоч"},{"Дымовик","Пыхтун","Шаровик"}}; const auto& row=of[int(g.flesh.form)]; if (row[1]) many({row[0],row[1],row[2]}); else say(true,row[0]); say(true,"Сосочник"); return n; }
    if (s.storey==Storey::climber) { many({"Вьюнник","Петлевик","Хватень"}); return n; } if (s.storey==Storey::guest) { many({"Верхосед","Гостевик","Ветвежил"}); return n; }
    if (g.wood.orders==0 && g.wood.height<.4) { say(g.leaf.blade==Blade::thread,"Космач"); say(g.leaf.blade==Blade::ribbon && s.storey==Storey::floor,"Лентотрав"); say(g.leaf.glow>0,"Светожил"); if (s.storey==Storey::shore) many({"Илолист","Заводник","Бродолист"}); say(g.leaf.lobes>0,"Лапник"); many({"Прижимник","Стелилист","Розетник","Низколист"}); return n; }
    if (s.storey==Storey::shrub) { say(!g.leaf.present,"Голошип"); say(g.wood.lean>=.2,"Стланец"); many({"Кустодрев","Пруток","Многопрут","Щетинник"}); return n; }
    if (g.wood.orders==0) { say(g.leaf.glow>0,"Светолист"); say(g.leaf.holes>.2,"Окнолист"); say(g.leaf.compound!=Compound::simple && s.tallM<12,"Перовник"); say(g.leaf.blade==Blade::fan,"Веерник"); say(s.storey==Storey::understorey,"Лопушатник"); many({"Венечник","Макушечник","Пероствол","Зонтолист"}); return n; }
    say(s.storey==Storey::shore,"Водостой"); say(g.wood.fused>.5,"Косоствол"); say(g.wood.coil>1,"Винтоствол"); say(g.wood.swell>.5,"Кувшинодрев"); say(g.wood.root==Root::stilts,"Ходулекорень"); say(g.wood.props>.5,"Рощедрев"); say(g.wood.fork>1,"Вилочник"); say(g.wood.outline==Outline::tiers,"Ярусник"); say(g.wood.outline==Outline::weeping,"Плакучник"); say(g.wood.trunks>2 && g.wood.fused<.5,"Пучкоствол"); if (s.storey==Storey::emergent) many({"Надлесник","Башнедрев"}); say(g.wood.outline==Outline::umbrella,"Плоскокрон"); say(g.leaf.blade==Blade::needle || g.leaf.blade==Blade::scale,"Иглодрев"); say(s.storey==Storey::middle,"Полутенник"); many({"Кровельник","Тенекрон","Листобор","Дождедрев","Широколап","Густолист"}); return n;
}
}

/// The plants of a planet, those of the land that has most first. Empty where nothing can grow.
inline std::vector<Species> make(const Input& in, int most=16) {
    using namespace detail; std::vector<Species> all; const auto L=lands(in.planet); if (L.empty() || most<1) return all; const Stock st=stock(in,L);
    std::vector<int> room(L.size(),0); { std::vector<double> want; double sum=0; for (std::size_t i=0;i<L.size();++i) { want.push_back(i ? .33*std::pow(std::min(4.,L[i].area/L[0].area),.6) : 1); sum+=want.back(); } int left=most; for (std::size_t i=L.size();i-->1;) { room[i]=std::min(left-1,std::max(1,int(std::lround(most*want[i]/sum)))); left-=room[i]; }
        // Warm and wet: all storeys of the main land first.
        room[0]=left; if (L[0].zone==2 && !L[0].dry) for (std::size_t i=L.size();i-->1 && room[0]<std::min(most,11);) { const int take=std::min(room[i]-(i<3),std::min(most,11)-room[0]); if (take>0) { room[i]-=take; room[0]+=take; } } }
    int turn=0; for (std::size_t i=0;i<L.size();++i) { Maker m(in,st,L[i]); const auto slots=plan(L[i]);
        for (int j=0;j<room[i] && j<int(slots.size());++j) { const auto [role,storey]=slots[std::size_t(j)]; Species best; double far=-1;
            for (int tryIt=0;tryIt<72;++tryIt) { const int kin=(turn+tryIt)%int(st.kin.size()); Kin k=st.kin[std::size_t(kin)]; if (tryIt>=10) { if (role==Role::tree && tryIt>=20) k.way=Way((turn*3+tryIt)%kWays); else if (tryIt/5%2) k.leafKind=k.sideLeaf; else k.way=k.sideWay; }
                Species s=m.make(role,storey,k,in.seed^(0x9e3779b97f4a7c15ull*std::uint64_t(1+i*64+std::size_t(j))+0xd1b54a32d192ed03ull*std::uint64_t(tryIt+1))); s.kin=kin; if (tryIt<60 && role==Role::tree && std::any_of(all.begin(),all.end(),[&](const Species& o) { return o.land==int(i) && silhouette(o.genome)==silhouette(s.genome); })) continue; double near=1; for (const auto& o:all) near=std::min(near,distance(s.genome,o.genome)); if (near>far) { far=near; best=std::move(s); best.land=int(i); } if (far>=.32) break; }
            if (far<.2) continue;
            ++turn; best.land=int(i); Dice d(best.genome.seed^0x51a7e); best.share=d.in(.5,1.2); all.push_back(std::move(best)); } }
    // Names, each once.
    std::vector<std::string> had; for (auto& s:all) { std::string name; for (const char* w:names(s)) if (std::find(had.begin(),had.end(),w)==had.end()) { name=w; break; } for (const char* w:{"Сродник","Тихолист","Чужестой","Странник","Поздноцвет","Молчун"}) if (name.empty() && std::find(had.begin(),had.end(),w)==had.end()) name=w; s.name=name.empty() ? "Побег" : name; had.push_back(s.name); }
    // Where each lives: borders of its land, moved out where the planet has no neighbour land; a little over them, as woods mix.
    static constexpr double warm[4]{-60,5,17,90}, arid[4]{0,1.5,3,1e9};
    for (auto& s:all) { const Land& l=L[std::size_t(s.land)]; int lo=l.zone, hi=l.dry; const auto has=[&](auto&& f) { for (const auto& q:L) if (f(q)) return true; return false; };
        while (lo>0 && !has([&](const Land& q) { return q.zone==lo-1; })) --lo;
        s.warmFrom=lo ? warm[lo]-2.5 : warm[0]; s.warmTo=has([&](const Land& q) { return q.zone>l.zone; }) ? warm[l.zone+1]+2.5 : warm[3]; const double mm=l.rain*l.arid;
        while (hi<2 && !has([&](const Land& q) { return q.zone==l.zone && q.dry==hi+1; })) ++hi;
        s.rainFrom=hi==2 ? 0 : .9*mm/arid[hi+1]; s.rainTo=has([&](const Land& q) { return q.zone==l.zone && q.dry<l.dry; }) ? 1.1*mm/arid[l.dry] : 1e5; }
    for (std::size_t i=0;i<L.size();++i) for (int z=0;z<kStoreys;++z) { double sum=0; for (const auto& o:all) if (o.land==int(i) && int(o.storey)==z) sum+=o.share; for (auto& o:all) if (o.land==int(i) && int(o.storey)==z) o.share/=sum; }
    return all;
}

/// The giant of a planet, `high` metres tall: the tallest tree of a land in its great age, by the same laws. The trunk is as thick as that weight and
/// that wind ask, bare to half its height; the crown stays narrow, for no bough grows with the trunk. An empty list has none, nor a land without trees.
inline std::vector<Species> colossus(const Input& in, const std::vector<Species>& all, const Land& l, int land, double high) {
    using namespace detail; const Species* from=nullptr; const auto fits=[](const Species& s) { return s.genome.wood.present && s.genome.wood.orders>0 && s.genome.wood.fork<2 && s.genome.wood.trunks<2 && s.genome.wood.outline!=Outline::weeping && s.genome.wood.swell<=0; };
    for (const auto& s:all) if ((s.storey==Storey::emergent || s.storey==Storey::roof) && s.land==land && (!from || std::pair{fits(s),s.tallM}>std::pair{fits(*from),from->tallM})) from=&s;
    if (!from) return {};
    Species s=*from; s.giant=true; s.storey=Storey::emergent; s.name+="-исполин"; s.open=0; s.bush=false; auto& g=s.genome; auto& w=g.wood; g.seed^=0x61a27ull; Dice d(g.seed); const double G=double(in.planet.env.gravity_mg)/1000;
    w.height=high; w.radius=std::clamp(stem(high,G,l.wind)*d.in(1.45,1.7),.018*high,.034*high); w.trunks=1; w.fused=0; w.fork=0; w.orders=3; w.lean=std::min(w.lean,.02); w.crook=std::min(w.crook,.04); w.coil=std::min(w.coil,.3); w.props=0; w.lianas*=.5; w.taper=.8; w.rootHigh=std::min(w.rootHigh,.09); w.rootWide=std::min(w.rootWide,.06);
    if (w.root==Root::props || w.root==Root::stilts) w.root=Root::buttress; if (w.outline==Outline::umbrella) w.outline=Outline::dome; w.axis[0].from=d.in(.42,.52); w.axis[0].count=std::max(w.axis[0].count,16); g.leaf.tuft=false;
    const double want=high*d.in(.26,.32); for (int i=0;i<6;++i) w.axis[0].length*=std::clamp(want/std::max(wide(g),.1),.4,2.); g.rind.tile=std::max(g.rind.tile,1.8);
    s.line="Старейшие деревья планеты, рощами вдали друг от друга. Выше они не растут: воду на такую высоту уже не поднять."; s.tallM=tall(g); s.wideM=wide(g); return {std::move(s)};
}

/// Showy flowers of the warm wet floor for a world that is known for them, up to `most`, no two of one colour: great heads over low leaves, spikes, bushes in
/// full bloom. Colours go round the wheel from blue by way of violet to red, a warm one among them; `in.seed` turns each a little.
inline std::vector<Species> blooming(const Input& in, int most=5) {
    using namespace detail; std::vector<Species> all; const auto L=lands(in.planet); if (L.empty()) return all; const Stock st=stock(in,L); Maker m(in,st,L[0]);
    // stands, wide: metres with the flowers, by which the scene sizes the model.
    struct Of { Corolla flower; Role role; double tall, size, dense, share, stands, wide; V petal, heart; const char *name, *line; };
    static constexpr const char* kSeen="Под горами много тени и тумана: крупный яркий цветок видно издалека тем, кто переносит пыльцу.";
    const Of of[]={
        {Corolla::globe,Role::herb,.62,.20,1.,.55,1.,1.7,{.035,.085,.62},{.30,.42,.80},"Шароцвет",kSeen},
        {Corolla::disc,Role::herb,.42,.21,1.,.9,.75,1.2,{.20,.030,.50},{.75,.38,.05},"Лиловник",kSeen},
        {Corolla::spike,Role::herb,.75,.55,1.,.9,1.6,1.8,{.62,.018,.022},{.80,.25,.04},"Огнесвечник","Красная свеча поднята над листьями: у земли ветра нет, и пыльцу уносят те, кто летает."},
        {Corolla::plume,Role::bush,1.5,.34,1.,.5,1.9,2.6,{.50,.040,.36},{.85,.60,.12},"Пурпурный куст","Цветёт весь сразу: куст заметен среди зелени, и опылителям незачем искать другой."},
        {Corolla::trumpet,Role::bush,1.1,.26,1.,.45,1.6,2.3,{.030,.30,.52},{.62,.75,.40},"Бирюзовник","Цветёт весь сразу: куст заметен среди зелени, и опылителям незачем искать другой."}};
    for (int i=0;i<std::min(most,int(std::size(of)));++i) {
        const Of& o=of[i]; const Kin& k=st.kin[std::size_t(i)%st.kin.size()]; const std::uint64_t seed=in.seed^(0x9e3779b97f4a7c15ull*std::uint64_t(901+i)); Species s=m.make(o.role,o.role==Role::bush ? Storey::shrub : Storey::floor,k,seed); Dice d(seed^0xf10); auto& g=s.genome;
        // A clump: stems from one foot, a tuft of leaves and a flower on each. The bushes hold theirs higher and closer.
        const bool high=o.role==Role::bush; g.leaf.present=true; g.leaf.tuft=true; g.leaf.length=std::max(.12,o.tall*(high ? .22 : .42)*d.in(.85,1.15)); g.leaf.width=std::clamp(g.leaf.width,.18,.6); g.leaf.sere=0; [&](auto& f) { if constexpr (requires { f.rosette; }) f.rosette=high ? 7 : 6; }(g.leaf);
        auto& w=g.wood; w.present=true; w.orders=0; w.fork=0; w.fused=0; w.swell=0; w.trunks=high ? 13 : 8; w.height=o.tall*(high ? .72 : .34); w.radius=.035; w.lean=high ? .30 : .75; w.coil=0; w.root=Root::plain; w.lianas=w.guests=w.beard=w.props=0;
        auto& b=g.bloom; b.flower=o.flower; b.petals=st.count+(o.flower==Corolla::disc ? 5 : 1); b.petal=bound(tone(o.petal,{d.in(-.12,.12),1,lum(o.petal)*d.in(.9,1.15)})); b.heart=o.heart; b.size=o.size*d.in(.9,1.1); b.dense=o.dense; b.onTrunk=false; b.fruit=0; g.leaf.glow=0;
        s.name=o.name; s.line=o.line; s.share=o.share; s.open=0; s.bush=true; s.tallM=o.stands; s.wideM=o.wide; s.warmFrom=8; all.push_back(std::move(s));
    }
    return all;
}

} // namespace aiverse::genesis::herbarium
