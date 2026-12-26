#pragma once
// GENESIS, verdure: which plants stay. The twin of Descent.h: a planet gives light, weight, wind, rain and soil; the first plant is a green thread a few centimetres
// long; children differ a little from their parents (Sprout.h); a kind that leaves more grown children than it loses takes the place. All plants of a planet are kin.
//
//   auto v=verdure::Verdure(verdure::world(planet),seed); v.run(100000);      // biome::Planet; that many children try their luck
//   for (const auto& k:v.living) ... k.plan, k.trait, k.many                  // what stands there now
//
// What a plant can do is reckoned from its axes and never from a name:
//   stands     its stem against its own weight and that of its crown (Greenhill 1881), and against the strongest gust of a year
//   drinks     water climbs through living wood against weight and friction (Darcy); what the leaves lose follows from how far the pores open (Prentice et al. 2014)
//   feeds      carbon by the light that others leave it: quantum yield, Rubisco, heat (Stocker et al. 2020, Farquhar et al. 1980), nitrogen from the soil
//   warms      a leaf takes the sun and sheds it into the air that moves past it, the worse the wider it is; near the ground the air is warmer by day
//   pays       breath of leaves, wood and roots; leaves worn out, eaten or dropped; new growth (Falster et al. 2016, the "plant" model, whose numbers of cost are used)
//   seeds      large ones start well, small ones are many; wind and beasts carry them
// Kinds share the light, water and nitrogen of a place. A wood is a quilt of patches of every age, for storms and fires clear them one by one, so there is room both
// for those who are quick and for those who bear shade. A child unlike its parent founds a kind of its own (adaptive dynamics: Geritz et al. 1998).
#include "Fodder.h"
#include "Herbarium.h"
#include "Pigment.h"
#include "Sprout.h"
#include <bit>
#include <memory>

namespace aiverse::genesis::verdure {
using sprout::Dice; using sprout::Genome; using sprout::Plan; using sprout::Whole; using sprout::kPi; using sprout::power; using dmath::exp; using dmath::log;

// ---- The planet ----------------------------------------------------------------------------------------------------------------------------------------
enum class Ground { land, shore, sea };
/// Those who eat plants, by how high they reach: up to .1, 1, 4 m and above. Share of what grows that they take in a year where nothing keeps them off.
inline constexpr int kReaches=4; inline constexpr double kReachM[kReaches]{.1,1,4,1e9};
// GIVEN(eaters): until the animals of the planet are handed over (eaten()): a sixth of what grows near the ground, less higher up; and half of what flies visits flowers and carries fruit.
struct Eaters { std::array<double,kReaches> takes{.17,.15,.10,.08}; double visits=.5, carries=.5; };
struct Place {
    Ground ground=Ground::land; int land=0; double share=0, C=15, swing=10, day=5, rain=900, damp=.7;      // land: index in herbarium::lands(); swing: half the year's range; day: noon over the mean, C; damp: of the air, share of what it can hold
    double light=740e-6, slant=1, nitrogen=8, soilM=2, gust=22, wind=3, depth=0, murk=.12;                   // light: usable photons by day, mol a m2 s; slant: run over rise of the mean ray; nitrogen: g a m2 a year; gust: strongest of a year, m/s; murk: 1/m
    Eaters eaters; };
struct World { double g=9.81, air=1.2, pressure=101325, carbon=42.6, oxygen=21280, C=15; std::vector<Place> places; };       // carbon, oxygen: Pa

/// The lands of the planet as the herbarium cuts them, the wet edge of the first of them, and shallow water. Rounded, for the climate is not to the last bit the same on every machine and descent would make strangers of that.
inline World world(const biome::Planet& p) {
    const auto& e=p.env; World w; const auto even=[](double v, double step) { return std::floor(v/step+.5)*step; }; const double K=double(e.temperature_C)+273.15;
    w.g=9.80665*double(e.gravity_mg)/1000; w.pressure=double(e.pressure_Pa); w.air=w.pressure*double(e.molar_mg)*1e-6/(8.314*K); w.carbon=w.pressure*double(e.carbon_ppm)*1e-6; w.oxygen=w.pressure*double(e.oxygen_permille)/1000; w.C=double(e.temperature_C);
    const auto factors=plantplan::factors(e); const double usable=even(double(pigment::of(plantplan::light(plantplan::Leaf::broad,plantplan::Layer::canopy,e)).usablePermille)/1000,.02), light=740e-6*double(e.light_permille)/1000*usable, sea=double(e.ocean_permille)/1000;
    // GIVEN(airs): dampness of the air by how dry the land is, 10 degrees between noon and night on dry land and 4 on wet, loose ground of 2 m, 20 g of nitrogen a m2 and year that rot sets free where it is warm and wet as in an oakwood; by weather and rock.
    const double load=std::max(.02,double(factors.wind)/1000);
    const auto put=[&](Place q) { q.gust=22*std::sqrt(load*1.2/std::max(w.air,1e-3)); q.wind=3*std::sqrt(load*1.2/std::max(w.air,1e-3)); w.places.push_back(q); };
    const auto lands=herbarium::detail::lands(p);
    for (int i=0;i<int(lands.size());++i) { const auto& l=lands[std::size_t(i)]; Place q; q.land=i; q.share=even(l.area,.001); q.C=even(l.T,.5); q.swing=even((l.hot-l.cold)/2,.5); q.rain=even(l.rain,20); q.damp=std::clamp(even(.85-.13*l.arid,.02),.2,.9); q.day=even(3+6*(.9-q.damp),.5);
        q.light=light*std::clamp(even(l.light,.05),.05,2.5); const double up=std::clamp(.62*std::clamp(l.light,.1,1.4),.1,.9); q.slant=even(std::sqrt(1-up*up)/up,.05); const double warm=std::clamp(exp(.07*(q.C-10)),.15,3.), moist=std::clamp(q.rain/800,.1,1.); q.nitrogen=even(9*double(factors.soil)/1000*warm*moist,.1);
        if (q.share<=0) continue; put(q); if (i==0) { Place s=q; s.ground=Ground::shore; s.share=.01; s.rain=std::max(q.rain,4000.); s.damp=std::max(q.damp,.8); put(s); } }
    if (sea>.02) { Place q; q.ground=Ground::sea; q.land=-1; q.share=even(.08*sea,.001); q.C=std::max(w.C,-1.); q.swing=3; q.day=0; q.rain=1e6; q.damp=1; q.light=light*.9; q.slant=.6; q.depth=8; q.nitrogen=12; q.eaters.takes={.3,.3,.3,.3}; put(q); w.places.back().gust=2; w.places.back().wind=.25; }
    return w; }

// ---- Matter --------------------------------------------------------------------------------------------------------------------------------------------
/// The stuff of an axis by its dry density: from cells that only their water keeps firm to heavy wood. Green wood of 500 kg/m3: 10 GPa, 45 MPa in bending, and both go nearly with density (from memory, Wood Handbook; Niklas & Spatz 2010); below 150 the walls are those of a foam.
inline double foam(double dense) { const double x=150/dense; return 1/(1+x*x*x); }
inline double stiff(double dense) { return 1e10*dense/500*foam(dense); }
inline double strong(double dense) { return 4.5e7*dense/500*std::sqrt(foam(dense)); }
/// Living weight: walls of 1500 kg/m3 and water in most of what is left.
inline double fresh(double dense, double store) { return dense+(1-dense/1500)*(700+300*store); }
/// kg of water a second through a m2 of wood a metre long under a megapascal: dense wood has narrow pipes.
inline double leads(double dense) { return 2.5*power(500/std::max(dense,200.),2); }
/// How hard its water may be pulled before the pipes fill with air, MPa (Hacke et al. 2001: dense wood bears more). What is only firm by its water cannot pull at all.
inline double pulls(double dense) { return (.8+2.4*dense/600)*foam(dense); }

/// The same as exp to eight digits and several times quicker: plain sums and products, so the same on every machine. For the innermost loop.
inline double quick(double x) {
    if (x<-700) return 0; x=std::min(x,700.); const double n=x*1.4426950408889634+(x<0 ? -.5 : .5); const std::int64_t k=std::int64_t(n); const double r=x-double(k)*.6931471805599453;
    return (1+r*(1+r*(.5+r*(1./6+r*(1./24+r*(1./120+r*(1./720+r*(1./5040+r/40320))))))))*std::bit_cast<double>(std::uint64_t(k+1023)<<52); }

// ---- What a plant can do -------------------------------------------------------------------------------------------------------------------------------
inline constexpr double kDry=.0245, kYield=.7, kYear=3.156e7;      // kg of dry matter from a mole of carbon; what is left of it after building (Falster et al. 2016)
inline constexpr double kDrag=2*.02*.5*1025*4; inline constexpr int kSizes=12, kSeasons=3, kSlices=3;
/// The table of shade: green above a height, as much of it as counts for light (clump), even in the logarithm from a centimetre up.
inline constexpr int kBins=20; inline double bin(double h) { return std::clamp((log(std::max(h,1e-3))+4.6)*2,0.,kBins-1.001); }
struct Season { double yield=0, most=0, breath=0, drinks=0, weight=0, takes=0; bool on=true; };      // yield: carbon a photon; most: mol a m2 of leaf and year; breath: the same, lost; drinks: kg of water for a mole of carbon; weight: share of the year; takes: heat that its water carries off, W a m2
struct Size { double lnM=0, top=0, base=0, green=0, spread=0, radius=0, wood=0, leaves=0, roots=0, sap=0, store=0, falls=0, wears=0, pipes=1, own=0, crown=0, dry=0, bough=0, boughM=0, binTop=0, lnGreen=0, skin=0; std::array<double,kSlices> at{}, bin{}; std::array<Season,kSeasons> year{}; };      // top, base: of its green, m; green: m2; spread: m2 of ground it darkens; falls: a year; wears: kg a year; pipes: share of its thirst the wood can carry; own: green above its own lowest leaf, as much of it as counts; dry: kg of water a m2 of green loses in a day with its pores shut; bough: radius of the stoutest at its foot, m, and its length; bin: heights as places in the table of shade
struct Trait {
    std::array<Size,kSizes> grows{}; Plan plan; Whole whole{Genome{}};
    double tall=0, kg=0, pith=0, green=0, lma=0, bladeM=0, wideM=0, nitrogen=0, woodDense=0, foot=0, crownM=0, seedKg=0, far=0, fertile=1, rains=0, leafYears=0, needN=0, fixes=.018, extinct=.5, clump=1, share=0; bool evergreen=true;      // of a grown one; far: share of its seeds that leave their patch; rains: of a year
    double dies=0, builds=1; };                       // dies: a year, besides shade, storms and thirst; builds: seeds from a kg, times their mass

namespace detail {
/// Air by day at a height over the mean: heat has a long way out of still air at the ground (log law of wind; 100 W/m2 of heat on a mean day). Low cushions live warmer than trees.
inline double blows(const Place& p, double h) { return p.ground==Ground::sea ? p.wind : p.wind*std::max(.08,log(1+std::max(h,.001)/.03)/5.8); }
struct Air { double C=0, takes=0; };
inline double holds(double C) { return 611*exp(17.27*C/(C+237.3)); }          // Pa of vapour
inline double arrhenius(double J, double K) { return exp(J*(K-298.15)/(298.15*8.3145*K)); }
/// One season of a leaf: how much carbon for a photon, how much at the most, what it breathes and drinks.
inline Season leaf(const World& w, const Place& p, const Whole& G, double air, double wide, double top, double nitrogen, double walls, double store, double lma) {
    const bool sea=p.ground==Ground::sea;
    Season s; const double u=blows(p,top)*.6, dense=std::sqrt(w.pressure/101325), sheds=sea ? 1e6 : 29.3*(2*.189*std::sqrt(std::max(u,.02)/std::max(wide,5e-4))*dense+.2), sun=165*p.light/740e-6;      // W/m2 K, both faces and its glow; a leaf of the middle of a crown in the middle of a day keeps 165 W/m2 (Campbell & Norman 1998, from memory)
    const double still=sea ? 0 : std::min(12.,100*p.light/740e-6/(1200*std::max(u,.02)*.07)); double T=air+still; double C=T, ci=0, gamma=0, k=0, D=0, m=0; const double vapour=p.damp*holds(air-.5*p.day);
    for (int turn=0;turn<2;++turn) { C=std::min(T+(turn ? std::clamp((sun-s.takes)/sheds,-5.,25.) : .5*sun/sheds),70.); const double K=C+273.15; gamma=4.332*arrhenius(37830,K); k=39.97*arrhenius(79430,K)*(1+w.oxygen/(27480*arrhenius(36380,K))); D=sea ? 30 : std::max(60.,holds(C-still)-vapour);      // still air by the ground is as damp as it is warm
         D=D*(1-G.night)+G.night*std::max(60.,.12*D);
        gamma*=w.oxygen/21228; const double thick=exp(-1.9*(C-25)/60-.35*(C-25)/60), xi=std::sqrt(146*(k+gamma)/(1.6*std::clamp(thick,.4,2.2)))*G.thrift; ci=std::max(gamma*1.0001,gamma+(w.carbon-gamma)*xi/(xi+std::sqrt(D))); if (G.pump>0) ci=ci*(1-G.pump)+std::max(gamma*1.0001,.4*w.carbon)*G.pump;
        m=(ci-gamma)/(ci+2*gamma); m=m*(1-G.pump)+G.pump*.62; m=m*(1-G.night)+G.night*std::min(m,.52);                               // a pump that fills its cells with carbon pays two more ATP on three
        const double heat=1/(1+exp((C-44)*.6)), cold=1/(1+exp(-(C-1)*1.2)), warm=arrhenius(65000,std::min(C,44.)+273.15)*heat*cold; const double fill=(ci-gamma)/(ci+k)*(1-G.pump)+G.pump*.30;
        s.yield=.0872*std::clamp(.352+.022*C-.00034*C*C,0.,1.)*m*heat*cold*(1-.12*G.hardy)*(1-.05*G.wax); s.most=22e-6*nitrogen*warm*fill;       // by growing up in the warm it learns to breathe less (Atkin et al. 2015)
        s.breath=22e-6*(nitrogen+walls)*.015*arrhenius(20000,air+273.15); s.drinks=sea ? 0 : .018*1.6*D/std::max(w.carbon-ci,.1);
        if (G.night>0) { const double sours=(store+.5*lma)*.1/43200; s.most=s.most*(1-G.night)+G.night*std::min(s.most,sours); }      // carbon taken by night is kept as acid until morning: a tenth of a mole in a kilogram of water, and it costs half as much again to take it out
        const double a=s.yield*.35*p.light, now=a*s.most/(a+s.most+1e-30); s.takes=2.45e6*now*s.drinks; }
    s.yield*=.5*kYear; s.most*=.5*kYear; s.breath*=kYear; return s; }
}

/// How far a seed flies: it falls at the speed where the air holds its weight, on a wing or without, from the top of its plant, while the wind carries it (Nathan et al. 2011). Specks fall no faster than Stokes lets them.
inline double flies(const World& w, const Place& p, double seedKg, double wing, double top) {
    const double r=power(seedKg*3/(4*kPi*1000),1./3), area=kPi*r*r*(1+40*wing), fall=std::min(std::sqrt(2*seedKg*(1+.5*wing)*w.g/(1.1*std::max(w.air,1e-3)*area)),2./9*r*r*1000*w.g/1.8e-5+1e-4);
    const double blows=detail::blows(p,top), lift=.12*blows/fall; return p.ground==Ground::sea ? 60*p.wind/.25 : top*blows/fall*(1+lift*lift*lift); }      // GIVEN(lift): eddies rise at an eighth of the wind; what falls slower than that stays up

/// Everything about a plant in a place that does not depend on who else grows there.
inline Trait judge(const World& w, const Place& p, const Genome& genome) {
    const Whole G(genome); Trait t; t.whole=G; t.plan=sprout::plan(genome,G); const Plan& P=t.plan; const bool sea=p.ground==Ground::sea;
    const double g=sea ? .02*w.g : w.g, rho=P.stem.dense, E=stiff(rho), S=std::min(strong(rho),.067*E*(1-G.hollow)), stemWet=fresh(rho,P.stem.store);
    // S: a thin-walled pipe folds before its wall breaks (Brazier 1927; wood is twenty times softer across than along: from memory).
    // ---- the grown crown: how far it reaches at three heights, and where its green hangs
    double reach=0, blades=0, bladeKg=0, ribs=0, nitro=0, stores=0, widest=0, sinks=0, longest=0, path=0, walls=0; std::array<double,sprout::kHeights> out{}, part{}, foot{}, lift{};      // part: share of its green that a storey of boughs holds; foot: where they sit on the stem; lift: how far they rise over that
    const auto rise=[](double angle) { return dmath::cos(angle); }; const auto side=[](double angle) { return dmath::sin(angle); };
    const auto flat=[](const sprout::Axis& a, bool last) { return a.green>.05 && (last || a.wide>a.thick) ? a.all*a.length*std::max(a.wide,a.thick) : 0.; };
    if (P.forks) { double sum=0; for (int h=0;h<sprout::kHeights;++h) { const auto& b=P.bough[std::size_t(h)]; double x=b.length*side(b.angle), y=b.length*rise(b.angle), a=b.angle, r=0, up=0, holds=0;
            // A crown reaches as far as its green does: every order of buds counts by the green it bears, so a dead hair at the end widens nothing.
            for (int k=0;k<P.forks;++k) { const auto& c=P.axis[std::size_t(k)]; if (k) { a=.6*a+.6*c.angle; x+=.6*c.length*side(std::min(a,kPi/2)); y+=.6*c.length*rise(a); } const double m=flat(c,k==P.forks-1); holds+=m; r+=m*x; up+=m*y; }
            if (holds>0) { r/=holds; up/=holds; } else { r=x; up=y; }
            const double at=P.stem.length*(h==0 ? .12 : h==1 ? .5 : 1); out[std::size_t(h)]=std::max(r,1e-4); part[std::size_t(h)]=P.forks==1 ? (b.green>.05 ? b.many*b.length*std::max(b.wide,b.thick) : 0) : b.many; foot[std::size_t(h)]=at; lift[std::size_t(h)]=std::fabs(up)>.1*r ? up : .1*r; sum+=part[std::size_t(h)]; }      // only what is green darkens the ground
        if (sum<=0) { sum=3; part={1,1,1}; }
        for (int h=0;h<sprout::kHeights;++h) reach+=part[std::size_t(h)]/sum*out[std::size_t(h)] ; for (auto& q:part) q/=sum; }
    else { part={1./3,1./3,1./3}; }
    // Flat ends: a blade needs a rib that carries its wet weight and the wind on it, as a beam held at one end.
    // Side veins, ten to a width, do the same across it.
    // One without a web is a green rod. In the sea a blade is dragged along by both its faces and must not tear: kDrag Pa at 2 m/s.
    // Leaves fold in a gust and let it by: a m2 of them bears an eighth of what a board would (from memory, crowns in wind tunnels: Vogel 1989), blades and boughs alike; near the ground there is less of it.
    const auto presses=[&](double h) { const double at=p.gust*std::min(1.,detail::blows(p,h)/p.wind); return sea ? 0. : .5*w.air*at*at*.12; };
    double dead=0, tip=P.stem.thick; const auto spreads=[&](const sprout::Axis& a, bool last) { const bool lives=a.green>.05; if (!last && (a.wide<=a.thick || !lives)) return; const double wide=std::max(a.wide,a.thick), m2=(a.wide>a.thick ? .75 : 1.)*a.all*a.length*wide, load=a.thick*fresh(a.dense,a.store)*g+presses(P.stem.length+a.length), r3=4*3*load*wide*a.length*a.length*.375/(kPi*strong(420)), rb=sea ? std::sqrt(r3>0 ? kDrag*(a.length+wide)*wide/(kPi*strong(420)/3) : 0) : std::max(power(r3,1./3),.5*std::sqrt(a.length*a.length*a.length*900*g*4/(7.84*stiff(420)))*std::max(0.,rise(std::min(a.angle,kPi/2)))), across=sea || a.wide<=a.thick ? 0 : power(12*load*.1*wide*.125*wide*wide/(kPi*strong(420)),1./3), rib=420*kPi*rb*rb/wide/.75+.6*420*kPi*across*across/(.1*wide), lma=a.thick*a.dense*(1+1.0*G.poison+.15*G.wax+.1*G.hardy)+rib;
        if (!lives) { dead+=m2*lma; return; } if (last) tip=std::max(tip,std::sqrt(P.forks==1 ? P.axis[0].many : a.many)*rb); blades+=m2; bladeKg+=m2*lma; ribs+=m2*rib; nitro+=m2*std::min(a.green,40*lma); walls+=m2*(6*std::min(lma,.3)+.8*std::max(0.,lma-.3)); stores+=m2*a.thick*a.store*800; widest+=m2*std::min(wide,a.length); sinks+=m2*std::max(.15,side(std::min(a.angle,kPi-a.angle))); longest+=m2*a.length; };
    for (int k=0;k<P.forks;++k) { if (P.forks==1 && P.bough[0].many>0) for (const auto& b:P.bough) { auto a=b; a.all=a.many; spreads(a,true); } else spreads(P.axis[std::size_t(k)],k==P.forks-1); }
    const bool bare=blades<=0; t.bladeM=bare ? 0 : longest/blades; t.wideM=bare ? 0 : widest/blades; t.lma=bare ? 0 : bladeKg/blades; const double lean=bare ? .45 : .3+.6*sinks/blades;       // lean: how much of the light a m2 of it meets
    // Leaves that sit close on a twig stand in each other's light before anything else does, and twigs on a bough do: a crowd of them meets no more light than the space it fills. So of its green only a part counts,
    // for itself and for those under it (the clumping index: Nilson 1971; Chen & Black 1992). Space: as long as the buds stand along their axis and as wide as they reach; what is strewn about in it covers it by the law of Beer, and what stands in two rows lies side by side and covers it leaf by leaf until it is full.
    double clump=1; if (!bare && P.forks>1) { const auto& a=P.last(); double wide=.5*std::max(a.wide,a.thick), long_=a.length, meets=.75*a.length*std::max(a.wide,a.thick), all=meets;
        for (int k=P.forks-1;k>0;--k) { const auto &c=P.axis[std::size_t(k)], &on=P.axis[std::size_t(k-1)]; const double out=std::max(0.,side(std::min(c.angle,kPi-c.angle)))*long_+wide, along=.75*on.length+std::fabs(rise(c.angle))*long_+wide, space=2*out*along; meets*=c.many; all*=c.many; if (on.many<=0 || space<=0) break; const double cover=lean*meets/space, rows=std::clamp(c.rows,0.,1.); meets=space/lean*((1-rows)*(1-exp(-cover))+rows*std::min(1.,cover)); long_=along; wide=out; }
        clump=std::clamp(meets/std::max(all,1e-30),.001,1.); }
    // ---- the stem: as stiff as it must be under its own weight and its crown, times what the genes add; never thinner than a thread of cells
    // An axis grows at its tip and thickens from outside, so its pith is no wider than the tip was; and that is as stout as the bundle of the stalks it bears (Corner's rule: thick shoots go with large leaves), or as the green it is made of.
    // The foot of the stem bears the most, and it was laid down when the plant was a tenth as tall and its leaves were smaller.
    tip=std::max(P.stem.thick,tip*std::min(1.,std::sqrt(.1*std::max(1.,P.stem.length/std::max(t.bladeM,1e-6)))));
    const auto pith=[&](double radius) { return std::min(G.hollow,tip/std::max(radius,1e-9)); };
    const auto thick=[&](double H, double crownKg) { double r=0, pit=G.hollow; for (int turn=0;turn<4;++turn) { const double full=1-pit*pit, bends=1-pit*pit*pit*pit, a=kPi/4*E*bends, b=sea ? 0 : H*H*H*stemWet*g*kPi*full/7.84, c=H*H*crownKg*g/2.467, r2=(b+std::sqrt(b*b+4*a*c))/(2*a); r=std::max({std::sqrt(r2)*G.stout*(1-.8*G.lean),4e-5,.0012*H*(sea ? 2 : .3)}); if (pit*r<=1.001*tip) break; pit=tip/r; } return r; };
    double tips=1; for (int k=0;k+1<P.forks;++k) tips+=P.axis[std::size_t(k)].all;
    for (int k=0;k+1<P.forks;++k) path+=P.axis[std::size_t(k)].length*(k ? .5 : .6);
    // The green skin of a stem is a leaf wrapped round it: as thick as its genes make it, and it wears out, breathes and is eaten by the law of leaves.
    const auto coat=[&](double radius) { return std::min(P.stem.thick,radius)*rho*(1+G.poison+.15*G.wax+.1*G.hardy); }; const double green0=P.stem.green; const auto greenN=[&](double radius) { return std::min(green0,40*coat(radius)); };
    const auto made=[&](double s) {      // a plant of that share of its full length: the young has fewer ends and not smaller ones, but for a leaf longer than what bears it
        Size z; const double H=P.stem.length*s, q=std::min(1.,std::sqrt(s*std::max(1.,P.stem.length/std::max(t.bladeM,1e-6)))), fill=s*s*q*q; const double m2=blades*fill, crown=(m2*(bare ? 0 : t.lma)+dead*fill)*3;
        // Boughs carry what hangs on them, twice over, and themselves, and half of the stem goes on in them (pipes: Shinozaki et al. 1964).
        double boughs=0, limbs=0, far=0; if (P.forks>1) for (int h=0;h<sprout::kHeights;++h) { const auto& b=P.bough[std::size_t(h)]; const double L=std::max(b.length+.5*(path-.6*P.axis[0].length),std::sqrt(out[std::size_t(h)]*out[std::size_t(h)]+lift[std::size_t(h)]*lift[std::size_t(h)]))*s, load=2*crown*part[std::size_t(h)]/b.many*g+(presses(H+b.length*s)*m2*part[std::size_t(h)]/b.many), across=std::max(.2,side(std::min(b.angle,kPi/2))), hangs=4*load*L*.6*across/(kPi*strong(b.dense)), heavy=sea ? 0 : 2*1.6*fresh(b.dense,b.store)*g*L*L*across/strong(b.dense); double rb=power(hangs,1./3)+heavy; const double drags=sea ? 3*kDrag*m2*part[std::size_t(h)]/b.many/(kPi*strong(b.dense)) : 0; for (int turn=0;turn<4;++turn) rb=power(hangs+heavy*rb*rb,1./3); rb=std::max(rb,std::sqrt(drags));
            // And a long one must be stiff as well as strong: what cannot stand up as a stem would not hold its leaves out as a bough either (Greenhill again; McMahon & Kronauer 1976 find the same power in stems and boughs).
            if (!sea) { const double a=kPi/4*stiff(b.dense), own=L*L*L*fresh(b.dense,b.store)*g*kPi/7.84, bears=L*L*crown*part[std::size_t(h)]/b.many*g/2.467; rb=std::max(rb,std::sqrt((own+std::sqrt(own*own+4*a*bears))/(2*a))); }
            if (rb>z.bough) { z.bough=rb; z.boughM=L; } const double much=b.many*1.5*kPi*std::max(rb*rb,1.6e-9)*L; boughs+=much*b.dense; limbs+=much; far+=part[std::size_t(h)]*L; }      // limbs: m3 of them; far: how long the way through them is
        const double r=thick(H,crown*.6+boughs*1.6), pit=pith(r), full=1-pit*pit, area=kPi*r*r*full, stem=rho*area*H*(P.forks ? .65 : .8);
        const double twigs=P.forks>1 && !bare ? 500*kPi*4e-7*m2/std::max(t.bladeM*q,1e-3) : 0;      // whatever holds a leaf is no thinner than a millimetre or so: small leaves need more twig
        const double skin=green0>.05 ? P.round*r*s : 0; z.green=m2+skin; z.radius=r; z.leaves=bare ? 0 : m2*t.lma; const double deep=std::min(G.deep,p.soilM)*power(s,.7); z.roots=G.roots*z.green+.02*deep*std::max(z.green,1e-9); z.wood=stem+boughs+twigs+dead*fill; z.wood*=1+.35*G.reserve; z.skin=skin; z.leaves+=skin*coat(r);
        // Its green stands as high as it does by the middle and the spread of all of it, blades and skin: one long bare shoot lifts nothing.
        const double grows=P.forks>1 ? s : q; double mid=.5*H*skin, wide2=(H*H/3)*skin, all=skin, peak_=H; for (int h=0;h<sprout::kHeights;++h) { const auto i=std::size_t(h); const double m=m2*part[i], a=foot[i]*s, b=std::max(0.,a+lift[i]*grows); mid+=m*.5*(a+b); wide2+=m*(a*a+a*b+b*b)/3; all+=m; if (m>0) peak_=std::max(peak_,b); }
        if (all>0) { mid/=all; wide2/=all; } else { mid=.5*H; wide2=H*H/3; } const double spread_=std::sqrt(3*std::max(0.,wide2-mid*mid)); z.top=std::max(1e-3,std::min(peak_,mid+spread_));      // and no higher than the highest of it
        if (sea) z.top=std::min(z.top,p.depth); z.base=std::min(std::max(0.,mid-spread_),.95*z.top); const double R=(P.forks && z.green>0 ? reach*(P.forks>1 ? s : q)*m2/z.green : 0)+r, over=kPi*R*R, side_=(z.top-z.base)*2*R; z.crown=R; z.spread=std::max(1e-9,over+side_*std::min(p.slant,3.)*.7); z.own=z.green*clump/z.spread; z.store=.8*area*H*P.stem.store*800*(P.forks ? .65 : .8)+stores*fill;
        for (int i=0;i<kSlices;++i) z.at[std::size_t(i)]=z.base+(z.top-z.base)*(2*i+1)/(2*kSlices);
        // GIVEN(walls): what is not at work on light still holds 6 g of nitrogen a kg of leaf and .8 a kg of wood, and breathes; by its cells.
        // ---- what the leaves earn, in the cold, the middle and the warm of the year
        const double mg=z.green>0 ? (nitro*fill+skin*greenN(r))/z.green : 0, still=z.green>0 ? (walls*fill+6*std::min(coat(r),.3)*skin)/z.green : 0, wide=bare ? 2*r : t.wideM*q, lma=bare ? .3 : t.lma, perM2=z.green>0 ? z.store/z.green : 0; double peak=0;
        for (int y=0;y<kSeasons;++y) { const double swing=p.swing*(y-1), air=p.C+swing+.5*p.day; auto& o=z.year[std::size_t(y)]; o=detail::leaf(w,p,G,air,wide,z.top,mg,still,perM2,lma); o.weight=y==1 ? .5 : .25; const double sun=1+std::min(.6,p.swing/30)*(y-1); o.yield*=sun; peak=std::max(peak,1.6*o.drinks*(o.yield*.5*p.light*lean*clump*o.most/(o.yield*.5*p.light*lean*clump+o.most+1e-30))/(.5*kYear));
            // Frost: how cold its green may get, by what it pays for; wide leaves are colder than the air on a clear night (Wright et al. 2017).
            const double night=p.C+swing-p.day-(sea ? 0 : std::min(6.,50*(1-.5*p.damp)/(29.3*(2*.189*std::sqrt(.5/std::max(wide,5e-4))+.2)))), bears=-1.5-45*G.hardy; const double worth=o.yield*.5*p.light*lean*clump*o.most/(o.yield*.5*p.light*lean*clump+o.most+1e-30)-o.breath; const bool killed=night<bears; o.on=!killed && !(G.drops && worth<=0);
            if (killed && !G.drops) z.falls+=green0>.05 ? 1.5 : .1; if (killed && P.stem.store>.1) z.falls+=2*P.stem.store; }
        // ---- can it stand, can it drink
        if (!sea) { const double push=.5*w.air*p.gust*p.gust*power(detail::blows(p,z.top)/detail::blows(p,10),2)*(.12*std::min(z.green,z.spread*2)+.9*2*r*H), stress=push*(.5*H+.5*z.top)*4/(kPi*r*r*r*(1-pit*pit*pit*pit)), bearing=std::sqrt(S/std::max(stress,1.)); z.falls+=std::min(50.,exp(-9.2*(bearing-1))); }       // a gust of a hundred years is half as strong again as that of one
        else { const double soft=1/(1+2e9/E), push=.5*1025*p.gust*p.gust*(.02+.1*(1-soft))*std::min(z.green,3*z.spread), stress=push/std::max(kPi*r*r,1e-12); z.falls+=std::min(50.,exp(-9.2*(std::sqrt(.3*S/std::max(stress,1.))-1))); }
        // Everything grows from tips, and a leaf is none. Eaters take them as they take all that grows, less of what tastes bad; who has lost the last one is done, unless it kept something to sprout again from. So one tip is a risk and a hundred are not
        // (palms die of it: Tomlinson 2006).
        { double lose=p.eaters.takes[0]; for (int k=1;k<kReaches;++k) if (z.top>kReachM[std::size_t(k-1)]) lose=p.eaters.takes[std::size_t(k)]; z.falls+=power(lose*exp(-G.poison/.05),std::min(tips,60.)); }
        if (!sea && H>.02 && G.stout<1) z.falls+=50*(1-G.stout);      // it bends over under its own weight
        const double pull=std::max(0.,pulls(rho)-1e-3*w.g*z.top); const double flow=leads(rho)*pull/std::sqrt(std::max(z.top,.05)*std::max(.2,std::min(z.top,1.)));       // GIVEN(taper): pipes widen downward, so friction goes with the root of the height (West et al. 1999)
        const double need=peak*z.green; z.pipes=sea || need<=0 || z.top<.08 ? 1 : std::min(1.,area*flow/need); const double pipe=need/std::max(flow,1e-9)*1.2; z.sap=std::min(area,pipe)*H*.65+std::min(limbs,pipe*far)+twigs/500+(sea ? 0 : area*H*(P.forks ? .65 : .8)*P.stem.store*rho/608);      // the same pipes run through stem and boughs up to the leaves, and twigs are nothing else; cells that hold water live, and breathe by their dry weight as those of living wood do
        return z; };
    // ---- a year of it
    const Size grown=made(1); t.tall=grown.top; t.green=grown.green; t.foot=2*grown.radius; t.pith=pith(grown.radius); t.crownM=2*grown.crown; t.woodDense=rho; t.seedKg=G.seed; t.extinct=lean; t.clump=clump;
    double on=0; for (const auto& y:grown.year) on+=y.on ? y.weight : 0; t.evergreen=on>.99; const double lma=bare ? 1 : std::max(t.lma,.004);
    double bites=0; { double last=0; for (int k=0;k<kReaches;++k) { const double top=std::min(kReachM[std::size_t(k)],grown.top), part_=std::max(0.,top-std::max(last,grown.base))/std::max(grown.top-grown.base,1e-6); bites+=part_*p.eaters.takes[std::size_t(k)]; last=kReachM[std::size_t(k)]; } }
    // GIVEN(leaves): a leaf lasts by what it is made of, 2.2 years at 200 g a m2, with the power 1.71 (Wright et al. 2004), and 24 at the most, as long as any they measured. Tannins keep eaters off: a twentieth of the leaf leaves a third of them (from memory).
    const auto wears=[&](double m) { const double wear=std::max(.4565*power(m/.198,-1.71),1./24)*(p.C>0 ? 1 : .7); return wear+bites*8*wear/(8*wear+3)*exp(-G.poison/.05)/(1+m/.25); }; const double wear=wears(bare ? 1 : std::max(t.lma-ribs/blades,.004)); t.leafYears=1/std::max(wear,1e-3);      // it lasts as long as what lies between its veins, and the rib falls with it
    for (int i=0;i<kSizes;++i) { const double s=i==kSizes-1 ? 1 : exp(-9.2*(1-double(i)/(kSizes-1))); auto& z=t.grows[std::size_t(i)]; z=i==kSizes-1 ? grown : made(s); 
        z.binTop=bin(z.top); z.lnGreen=log(z.green); for (int k=0;k<kSlices;++k) z.bin[std::size_t(k)]=bin(z.at[std::size_t(k)]); z.dry=sea ? 0 : (.003*(1-.85*G.wax)*detail::holds(p.C+.5*p.day)*(1-p.damp)/std::max(w.pressure,100.)*.018*86400);
        const double hide=coat(z.radius); z.wears=(z.leaves-z.skin*hide)*(t.evergreen ? wear : std::max(1.,wear)*std::min(1.,on*4))+(z.skin>0 ? z.skin*hide*wears(hide) : 0)+z.roots*(p.C>5 ? 1 : .6); z.lnM=log(z.leaves+z.roots+z.wood+1e-14); }
    for (int i=1;i<kSizes;++i) t.grows[std::size_t(i)].lnM=std::max(t.grows[std::size_t(i)].lnM,t.grows[std::size_t(i-1)].lnM+1e-3);
    t.kg=exp(t.grows[kSizes-1].lnM); t.nitrogen=grown.green>0 ? (nitro+grown.skin*greenN(grown.radius))/grown.green : 0; t.needN=(t.nitrogen+(grown.green>0 ? walls/grown.green : 0))*.5*(t.evergreen ? wear*(1-grown.skin/std::max(grown.green,1e-12))+(grown.skin>0 ? wears(coat(grown.radius))*grown.skin/grown.green : 0) : 1)+8*G.roots;       // half is drawn back before a leaf falls
    t.dies=.01*std::clamp(608/rho,.4,6.)+.02*bites; const double far=flies(w,p,G.seed,G.wing,t.tall), carried=G.fruit/(G.fruit+.3)*p.eaters.carries; t.far=1-(1-exp(-15/std::max(far,.05)))*(1-carried);       // a patch is some 15 m from its middle to its edge
    // Bacteria that fix nitrogen take 5 g of carbon a g of it whatever the weather, and 3 more for the keep of their nodules at 25 degrees; in the cold they work slower and more nodules must be kept (the curve: Houlton et al. 2008, from memory; the split of the two: from memory).
    { double sum=0, over=0; for (int y=0;y<kSeasons;++y) { const auto& o=grown.year[std::size_t(y)]; if (!o.on) continue; const double T=std::clamp(p.C+p.swing*(y-1),-5.,40.); sum+=o.weight*exp(-3.395+.27*T*(1-.5*T/25.15)); over+=o.weight; } t.fixes=2.25e-3*(5+3/std::max(over>0 ? sum/over : 0,.01)); }
    t.fertile=1; t.builds=(1-G.show)/(1+3+G.wing+2*G.fruit);      // husk, stalk and flower take three times the seed (Falster et al. 2016)
    // GIVEN(rains): of 8 mm each; by weather.
    t.rains=std::max(1.,p.rain/8); return t;
}

// ---- Descent -------------------------------------------------------------------------------------------------------------------------------------------
inline constexpr int kAges=28; inline constexpr std::array<double,kAges> kAge{0,.004,.01,.018,.03,.045,.065,.09,.12,.155,.2,.25,.31,.38,.46,.55,.65,.77,.9,1.05,1.22,1.4,1.6,1.85,2.1,2.4,2.7,3};      // of a patch since it was cleared, over the mean time between two clearings
/// Seeds rain all the time; those of a while are followed as one: the ages at which each lot is sown.
inline constexpr int kSown=12; inline constexpr std::array<int,kSown+1> kFrom{0,1,2,3,5,7,9,12,15,18,21,24,kAges-1};
/// What a plant finds around it for so many years: m2 of green over a m2 of ground above each height of the table, roots, kg a m2, and all the green. age: which stretch of kAge it belongs to; begins: years since the patch was cleared.
struct Shade { std::array<double,kBins+1> above{}; double roots=0, green=0, begins=0, years=0; int age=0; };
/// What stands on a patch from the day it was cleared on, one after another. clears: years between two clearings; rest: how far its kinds are from bearing just as many as die, as a logarithm.
struct Stand { std::vector<Shade> at; double clears=100, rest=0; };
struct Life { double value=0, home=0, est=0, grew=0; };      // value: seeds of one that lands on any patch; home: of those that stay where they fell, weighed by what they are worth there; green, kg, builds: on a m2 for each seed that lands there in a year
struct Kin { int number=0, parent=-1, place=0; double born=0, gone=-1; Genome genome; Trait trait; double rain=0, worth=0, green=0, kgM2=0, growsM2=0, grownM2=0, fertile=.5, stride=.8; };      // rain: seeds that land on a m2 in a year; green: m2 a m2; growsM2: dry kg a m2 and year, without what is breathed; grownM2: full-grown ones on a m2

class Verdure {
public:
    static constexpr int kMost=160, kStir=12;      // a place is settled again when a new kind comes, or after so many small changes
    World world; std::vector<Kin> living, gone; std::vector<Stand> stands; std::vector<int> stirred; Dice dice; long tries=0, rounds=0, steps=0; int numbers=0; double ageMy=0, myPerTry=.004;
    explicit Verdure(World w, std::uint64_t seed) : world(std::move(w)), dice(seed) {
        stands.resize(world.places.size()); stirred.assign(world.places.size(),0); for (std::size_t i=0;i<stands.size();++i) { auto& s=stands[i]; s.clears=clears(world.places[i]); for (int j=0;j+1<kAges;++j) { Shade q; q.age=j; q.begins=kAge[std::size_t(j)]*s.clears; q.years=kAge[std::size_t(j+1)]*s.clears-q.begins; s.at.push_back(q); } }
        // GIVEN(first): the first plant: a green thread of three centimetres that sheds specks; by cells that stay together.
        Kin k; auto& g=k.genome.g; g[sprout::gTall]=-55; g[sprout::gSeed]=-70; g[sprout::gStout]=20; g[sprout::gRoots]=-60; g[std::size_t(sprout::direct(sprout::rOne,sprout::dGreen))]=25; g[std::size_t(sprout::direct(sprout::rOne,sprout::dDense))]=-60; k.number=numbers++;
        // Land plants came out of the green of wet edges, so it begins there, or in the water, or where it can. Before anything stood in its way it had time to become fit to live at all: the best of its children goes on until one leaves more than itself, though no other stands near and only two in five of its flowers are answered.
        // Where none does, the planet stays bare.
        // GIVEN(tries): eight times over, 1500 children each: life has long to begin.
        double best=-1; Kin first=k; const auto fit=[&](Kin& q) { q.trait=judge(world,world.places[std::size_t(q.place)],q.genome); const Life o=lives(q.trait,q.place); q.worth=grown(o,q.trait,.4)+hope(o); };
        for (int again=0;again<8 && best<1.2;++again) for (const Ground ground:{Ground::shore,Ground::sea,Ground::land}) for (int i=0;i<int(world.places.size()) && best<1.2;++i) { if (world.places[std::size_t(i)].ground!=ground) continue; Kin q=k; q.place=i; fit(q);
            for (int turn=0;turn<1500 && q.worth<1.2;++turn) { Kin c=q; c.genome=sprout::child(q.genome,dice); fit(c); if (c.worth>=q.worth) q=c; }
            if (q.worth>best) { best=q.worth; first=q; } }
        if (best<1.05) return; k=first; k.rain=1e-2*1e-6/k.trait.seedKg; living.push_back(k); stirred[std::size_t(k.place)]=kStir; }

    /// Years between two clearings of a patch: storms, and fire where it is dry and the air feeds it.
    // GIVEN(clears): a storm clears a patch every 120 years under our wind; litter burns once it has dried for a fortnight in dry air, longer in damp or cold air, and one such wait in thirty years meets a spark; none below 16 % of oxygen; by weather.
    double clears(const Place& p) const {
        if (p.ground==Ground::sea) return 6; const double wind=p.gust*p.gust*world.air/(22*22*1.2), share=world.oxygen/std::max(world.pressure,1.), rains=std::max(1.,p.rain/8), dries=15*1200/std::max(20.,(1-p.damp)*detail::holds(p.C+p.swing+.5*p.day)), waits=rains*exp(-std::min(60.,dries*rains/365));
        return 1/(.0083*std::max(wind,.2)+std::clamp((share-.16)/.05,0.,3.)*.033*std::min(1.,waits)*std::min(1.,p.rain/400)); }

    /// Those of one kind who sprouted on a patch at one age of it: how heavy each is and how many of them still stand.
    struct Cohort { double lnM=0, lives=1, est=0, heart=0; bool young=true, dead=false; };
    /// What one of them did in a stretch of the patch's age, summed over the time and over those who live.
    struct Sum { double seeds=0, green=0, kg=0, makes=0, roots=0, high=0, low=0, ripe=0; };
    static Cohort sown(const Trait& t) { Cohort c; c.lnM=log(t.seedKg*.6); return c; }
    /// So many years of life in the shade of `s`. Everything a plant earns, pays, bears and dies of is here. A seed that would starve where it lies does not sprout: it waits, and `c` stays young.
    Sum grow(const Trait& t, const Place& p, const Shade& s, double left, Cohort& c) const {
        const Whole& G=t.whole; const bool sea=p.ground==Ground::sea; const double warm=detail::arrhenius(46000,p.C+273.15), murk=sea ? p.murk/t.extinct : 0, deep=std::min(G.deep,p.soilM); Sum o; const auto& above=s.above;
        const auto shade=[&](double b) { const int i=int(b); const double f=b-i; return above[std::size_t(i)]*(1-f)+above[std::size_t(i+1)]*f; };
        for (int turn=0;turn<200 && left>1e-9;++turn) {
            int i=0; while (i<kSizes-2 && t.grows[std::size_t(i+1)].lnM<c.lnM) ++i; const auto &a=t.grows[std::size_t(i)], &b=t.grows[std::size_t(i+1)]; const double f=std::clamp((c.lnM-a.lnM)/(b.lnM-a.lnM),0.,1.), M=quick(c.lnM), less=c.lnM<a.lnM ? quick(c.lnM-a.lnM) : 1; const auto at=[&](double Size::*m) { return a.*m*(1-f)+b.*m*f; };
            const Size& near=f<.5 ? a : b; const double green=std::max(1e-12,(i==0 && f<=0 ? a.green : quick(a.lnGreen*(1-f)+b.lnGreen*f))*less), own=at(&Size::own), top=shade(a.binTop*(1-f)+b.binTop*f); double gain=0, drinks=0, breath=0;
            auto year=near.year; for (int q=0;q<kSeasons;++q) { const auto &x=a.year[std::size_t(q)], &y=b.year[std::size_t(q)]; auto& o_=year[std::size_t(q)]; if (x.on!=y.on) continue; o_.yield=x.yield*(1-f)+y.yield*f; o_.most=x.most*(1-f)+y.most*f; o_.breath=x.breath*(1-f)+y.breath*f; o_.drinks=x.drinks*(1-f)+y.drinks*f; }
            for (int q=0;q<kSlices;++q) { const double z=a.bin[std::size_t(q)]*(1-f)+b.bin[std::size_t(q)]*f, over=top+std::max(own*(2*(kSlices-q)-1)/(2*kSlices),shade(z)-top)+(sea ? murk*std::max(0.,p.depth-near.at[std::size_t(q)]) : 0), light=p.light*t.extinct*t.clump*quick(-t.extinct*over); for (const auto& y:year) if (y.on) { const double e=y.yield*light, n=y.weight/kSlices*e*y.most/(e+y.most+1e-30); gain+=n; drinks+=n*y.drinks; } }
            for (const auto& y:year) if (y.on) breath+=y.weight*y.breath;
            const double roots=at(&Size::roots)*less, share=roots/green/(s.roots+.15), thirst=sea ? 0 : drinks/std::max(.8*p.rain*share,1e-12), hunger=t.needN/std::max(p.nitrogen*share,1e-12);      // GIVEN(soaks): bare soil and rot take as much as 150 g of roots a m2
            const auto held=[](double x) { const double u=x*x; return 1/std::sqrt(std::sqrt(1+u*u)); }; const double fed=held(hunger), fixed=G.fix*(1-fed), carbon=gain*held(thirst)*at(&Size::pipes)*(fed+fixed);
            const double makes=green*(kDry*kYield*(carbon-breath)-t.fixes*fixed*t.needN)-kDry*kYield*warm*(217*roots+4012*at(&Size::sap)*less), wood=at(&Size::wood)*less, live=std::min(wood,at(&Size::sap)*less*t.woodDense), dies=.1*live,
                // A tenth of the living wood dies in a year and stays inside as heartwood. While a stem thickens as it grows, the new rings are there already; one that no longer grows has to lay them on besides, and only gets thicker (pipes: Shinozaki et al. 1964).
                slack=wood-live-c.heart, rings=dies*std::clamp(1-slack/(5*dies+1e-15),0.,1.), core=std::max(0.,-slack), P=makes-at(&Size::wears)*less-rings;
            if (c.young) { if (P<=0) return o; c.young=false; const double x=.1*green/P; c.est=1/(1+x*x); c.lives*=c.est; }
            // Drought. Rains come by chance, so waits longer than a plant can last come so many times a year. The ground dries from above, the deeper the slower, by the root of time (Ritchie 1972: 4 mm of water the first day), and slower in the shade; and
            // roots drink what is there: half with the pores open, the rest with them shut. Then the plant lives on what is in it.
            // GIVEN(depth): roots go as deep as twice the cube root of the weight of the plant; soil holds 120 kg of water in a m3; a leaf can lose 50 g a m2 of its own; by the rock.
            double harm=at(&Size::falls); if (p.ground==Ground::land) { const double depth=std::min(deep,2*quick(c.lnM/3)), leafy=s.green, stock=60*depth/std::max(leafy,.3), shut=(G.drops ? .2 : 1)*near.dry+1e-9, sun=.1+.9*quick(-.5*leafy), dries=900*depth*depth/sun, lasts=std::min(dries,stock/(shut+drinks/365)+stock/shut)+(at(&Size::store)*less/green+.05)/shut;
                harm+=t.rains*quick(-std::min(60.,lasts*t.rains/365))*(1-.9*G.hardy); }
            double d=t.dies+harm*(1-.7*G.reserve)+5.5*quick(-20*std::max(P/green,0.)); if (G.lean>0 && top<.4) d+=30*G.lean*std::max(0.,near.top-.3);      // who leans falls where nobody taller stands
            const double ripe=i==kSizes-2 ? std::clamp((quick(-.836*(1-f))-.75)/.25,0.,1.) : 0, bears=G.once ? 0 : ripe, builds=(P>0 ? P*(1-bears) : P)-.7*G.reserve*harm*M;      // what sprouts again begins small
            double dt=left; if (std::fabs(builds)>1e-9*M) dt=std::min(left,std::max(.6*M/std::fabs(builds),.01));
            const double after=quick(-std::min(d*dt,60.)), lived=d>1e-9 ? c.lives*(1-after)/d : c.lives*dt; if (P>0) o.seeds+=lived*P*bears*t.builds/t.seedKg;
            o.green+=lived*green; o.kg+=lived*(M+core); o.roots+=lived*roots; o.makes+=lived*std::max(0.,makes); o.ripe+=lived*(ripe>.5); o.high+=lived*green*(a.binTop*(1-f)+b.binTop*f); o.low+=lived*green*(a.bin[0]*(1-f)+b.bin[0]*f);
            c.lives*=after; c.heart+=dies*dt; c.lnM+=std::clamp(builds*dt/M,-.7,.7); c.lnM=std::min(c.lnM,t.grows[kSizes-1].lnM); left-=dt;
            if (G.once && ripe>.95) { o.seeds+=c.lives*.5*M*t.builds/t.seedKg; c.lives=0; }
            if (c.lives<1e-9) { c.dead=true; break; } }
        return o; }

    /// What a seed that lands on patches of every age is worth, out of what its plant bore at each: out[age it fell][age of the patch].
    using Bore=std::array<std::array<double,kAges>,kSown>;
    static void value(const Bore& out, const Trait& t, Life& o) {
        static const auto after=[] { std::array<double,kAges> q{}; for (int a=0;a<kAges;++a) q[std::size_t(a)]=exp(-kAge[std::size_t(a)]); return q; }(); std::array<double,kSown> v{}; double p1=0; o.value=o.home=0;
        for (int a=0;a<kSown;++a) for (int j=kFrom[std::size_t(a)];j+1<kAges;++j) v[std::size_t(a)]+=out[std::size_t(a)][std::size_t(j)]*after[std::size_t(j)]/after[std::size_t(kFrom[std::size_t(a)])];
        for (int a=0;a<kSown;++a) { double pa=0; for (int j=kFrom[std::size_t(a)];j<kFrom[std::size_t(a+1)];++j) pa+=after[std::size_t(j)]*(kAge[std::size_t(j+1)]-kAge[std::size_t(j)]); p1+=pa; o.value+=pa*v[std::size_t(a)];
            for (int b=a;b<kSown;++b) for (int j=std::max(kFrom[std::size_t(a)],kFrom[std::size_t(b)]);j<kFrom[std::size_t(b+1)];++j) o.home+=pa*out[std::size_t(a)][std::size_t(j)]*after[std::size_t(j)]/after[std::size_t(kFrom[std::size_t(a)])]*v[std::size_t(b)]; }
        o.value/=p1; o.home/=p1; if (t.whole.reserve>0 && o.est>0) o.value+=.3*t.whole.reserve*v[0]/o.est*.05; }

    /// The life of a stranger among those who stand there.
    Life lives(const Trait& t, int place) const { return lives(t,world.places[std::size_t(place)],stands[std::size_t(place)]); }
    Life lives(const Trait& t, const Place& p, const Stand& s) const {
        Life o; Bore out{}; for (int from=0;from<kSown;++from) { Cohort c=sown(t); const double start=kAge[std::size_t(kFrom[std::size_t(from)])]*s.clears, end=kAge[std::size_t(kFrom[std::size_t(from+1)])]*s.clears;
            for (const auto& q:s.at) { if (q.age<kFrom[std::size_t(from)]) continue; if (c.dead) break; if (c.young) { if (q.begins>=end*(1-1e-9)) break; c.lives=(end-q.begins)/(end-start); } out[std::size_t(from)][std::size_t(q.age)]+=grow(t,p,q,q.years,c).seeds; }
            if (from==0) { o.est=c.est; const double small=log(t.seedKg*.6); o.grew=c.est*std::clamp((c.lnM-small)/std::max(t.grows[kSizes-1].lnM-small,1.),0.,1.); } }
        value(out,t,o); return o; }

    /// Grown children one seed leaves, among those who stand there now.
    double worth(const Trait& t, int place, double fertile, Life* life=nullptr) const { const Life o=lives(t,place); if (life) *life=o; return grown(o,t,fertile); }
    /// Where nobody lives to bear seed, the ones who get furthest: only to tell bad from worse.
    static double hope(const Life& o) { return 1e-3*o.est+1e-2*o.grew; }
    static double grown(const Life& o, const Trait& t, double fertile) { return o.value<=0 ? 0 : .25*fertile*(t.far*o.value+(1-t.far)*o.home/o.value); }
    /// How many of its flowers are answered: by wind, where enough of its kind stand and the air moves; by those who fly, for show. Two in five need no other plant.
    // GIVEN(enemies): blights and grubs that live from one kind alone find its seedlings the sooner, the more of it stands (Janzen 1970, Connell 1971); by the small life of the planet.
    double answered(const Place& p, double green, double show, double top) const { const double few=1/(1+4*p.eaters.takes[1]*green); if (p.ground!=Ground::land) return .9*few; const double near=green/(green+.5)*detail::blows(p,top)/p.wind, wind=near/(near+.1), flown=p.eaters.visits*show/(show+.03); return few*(.4+.6*(1-(1-wind)*(1-flown))); }

    /// Numbers follow light: a patch is grown from bare ground through all its ages, every kind sown by what it bore the year before; then each is worth what it bore now.
    void settle(int place) {
        auto& s=stands[std::size_t(place)]; const Place& p=world.places[std::size_t(place)]; struct Line { std::size_t kin; std::array<Cohort,kSown> now{}, then{}; std::array<double,kSown> open{}, bore{}; Bore out{}; double green=0, kg=0, makes=0, ripe=0; }; std::vector<Line> lines;
        for (std::size_t i=0;i<living.size();++i) if (living[i].place==place) { lines.emplace_back(); auto& l=lines.back(); l.kin=i; for (auto& c:l.now) c=sown(living[i].trait); auto& k=living[i]; k.green=k.kgM2=k.growsM2=k.grownM2=0; }
        // Step by step, each in the shade of the one before; a step in which the shade changes by more than a half is taken anew and shorter. Where they stand too thick they starve one after another, and those who are left have light again.
        // Nothing is kept from the last time, so the same seed rain always gives the same patch.
        Shade now; double step=.02; s.at.clear(); for (int j=0;j+1<kAges;++j) {
            const auto J=std::size_t(j); const double begin=kAge[J]*s.clears, whole=kAge[J+1]*s.clears-begin, age=exp(-kAge[J])*(kAge[J+1]-kAge[J]); double done=0; for (auto& l:lines) for (auto& o:l.out) o[J]=0;
            while (done<whole*(1-1e-9)) {
                const double dt=std::min(step,whole-done), at=begin+done; Shade next; ++steps;
                for (auto& l:lines) { const auto& k=living[l.kin]; l.then=l.now; l.green=l.kg=l.makes=l.ripe=0; l.bore.fill(0);
                    for (int from=0;from<kSown && kFrom[std::size_t(from)]<=j;++from) { auto& c=l.then[std::size_t(from)]; if (c.dead) continue; const double start=kAge[std::size_t(kFrom[std::size_t(from)])]*s.clears, end=kAge[std::size_t(kFrom[std::size_t(from+1)])]*s.clears;
                        if (c.young) { if (at>=end*(1-1e-9)) { c.dead=true; continue; } c.lives=(end-at)/(end-start); l.open[std::size_t(from)]=at; }
                        const Sum o=grow(k.trait,p,now,dt,c); l.bore[std::size_t(from)]=o.seeds; if (o.green<=0) continue;
                        const double open=l.open[std::size_t(from)], n=.25*k.rain*(end-start)*std::clamp((at+.5*dt-open)/(end-open),0.,1.)/dt, m2=n*o.green, hi=o.high/o.green, lo=o.low/o.green;      // of a lot, those that have come by now
                        next.green+=m2; next.roots+=n*o.roots; for (int b=0;b<=kBins;++b) next.above[std::size_t(b)]+=m2*k.trait.clump*std::clamp((hi+.5-b)/(hi-lo+1),0.,1.); l.green+=m2; l.kg+=n*o.kg; l.makes+=n*o.makes; l.ripe+=n*o.ripe; } }
                const double turns=std::fabs(log((next.green+.1)/(now.green+.1))); if (turns>.5 && dt>.002) { step=.4*dt; continue; } if (turns<.2 && dt>=step) step*=1.6;
                for (auto& l:lines) { l.now=l.then; for (std::size_t q=0;q<kSown;++q) l.out[q][J]+=l.bore[q]; auto& k=living[l.kin]; const double w=age*dt/whole; k.green+=l.green*w; k.kgM2+=l.kg*w; k.growsM2+=l.makes*w; k.grownM2+=l.ripe*w; }
                // Every step is kept, so that a stranger is judged in the very same light, and one like those who live there is found to be worth just as much.
                now.age=j; now.begins=at; now.years=dt; s.at.push_back(now);
                now=next; done+=dt; } }
        s.rest=0; for (auto& l:lines) { auto& k=living[l.kin]; Life o; o.est=l.now[0].est; value(l.out,k.trait,o); k.fertile=answered(p,k.green,k.trait.whole.show,k.trait.tall); const double was=k.worth; k.worth=grown(o,k.trait,k.fertile); if (k.green>.05 || k.worth>1) s.rest=std::max(s.rest,std::fabs(log(std::max(k.worth,1e-9))));
            k.stride=(was>1)!=(k.worth>1) ? std::max(.01,k.stride*.5) : std::min(1.5,k.stride*1.25); k.rain*=exp(k.stride*std::clamp(log(std::max(k.worth,1e-9)),-2.,2.));      // the longer it goes one way, the longer the steps
            k.rain=std::min(k.rain,1.5/k.trait.seedKg); }
        for (std::size_t i=0;i<living.size();) { if (living[i].place==place && living[i].green<1e-4 && living[i].worth<1) remove(i); else ++i; } }
    void rest(std::size_t p, int most=8) { int turn=0; for (;turn<most && (turn<3 || stands[p].rest>.2);++turn) settle(int(p)); rounds+=turn; stirred[p]=0; }
    /// So many children, and no rest at the end: whoever goes on in many short stretches comes to the same plants as in one.
    void go(long children) { const long until=tries+children; while (tries<until && !living.empty()) { step(); for (std::size_t p=0;p<stirred.size();++p) if (stirred[p]>=kStir) rest(p); } }      // numbers go on settling while the line goes on changing
    void run(long children) {
        go(children);
        for (std::size_t p=0;p<stirred.size();++p) rest(p,60); }

    /// A few seeds are cast on ground that others have hardly reached: an island, a slide, the land behind the ice. There a line may change in ways that would not have paid in the old crowd, and comes back.
    // GIVEN(isles): one child in 1000 is cast away, half of them to another land; half of those begin with an order of buds more or less; its line lives apart for 2500 children; its isle fills up meanwhile till it is like the land they came from.
    Genome apart(const Kin& of, int place) {
        const Place& p=world.places[std::size_t(place)]; const Stand crowd=stands[std::size_t(place)]; Stand s=crowd; Genome g=of.genome; if (dice.roll()<.5) { auto& v=g.g[sprout::gForks]; v=std::int8_t(std::clamp(int(v)+(dice.roll()<.6 ? 22 : -22),0,127)); }      // where few others stand, one with a whole order of buds more or less can live long enough to learn its use
        const auto fit=[&](const Genome& x) { const Trait t=judge(world,p,x); const Life o=lives(t,p,s); return grown(o,t,.6)+hope(o); }; double best=0;
        for (int i=0;i<2500;++i) {
            if (i%125==0) { const double full=double(i)/2375; for (std::size_t a=0;a<s.at.size();++a) { s.at[a].roots=crowd.at[a].roots*full; s.at[a].green=crowd.at[a].green*full; for (std::size_t b=0;b<=kBins;++b) s.at[a].above[b]=crowd.at[a].above[b]*full; } best=fit(g); }      // the isle fills up
            ++tries; const Genome c=sprout::child(g,dice); const double v=fit(c); if (v>=best) { best=v; g=c; } }
        return g; }

    /// One child tries its luck.
    void step() {
        ++tries; ageMy+=myPerTry; const std::size_t from=std::size_t(dice.pick(int(living.size()))); const Kin& of=living[from]; Kin k; const bool cast=dice.roll()<1./1000; k.place=of.place; if (dice.roll()<(cast ? .5 : .12)) { const int to=dice.pick(int(world.places.size())); if (near(of.place,to)) k.place=to; }
        k.genome=cast ? apart(of,k.place) : sprout::child(of.genome,dice); if (k.genome==of.genome && k.place==of.place) return; const Place& p=world.places[std::size_t(k.place)];
        k.trait=judge(world,p,k.genome); k.fertile=answered(p,k.place==of.place ? of.green : .1,k.trait.whole.show,k.trait.tall); k.worth=worth(k.trait,k.place,k.fertile); const bool same=k.place==of.place, own=!same || unlike(k.trait,of.trait)>1; if (k.worth<(own ? 1.03 : .5*of.worth)) return;
        if (own) { k.number=numbers++; k.parent=of.number; k.born=ageMy; k.rain=std::max(.01*of.rain*of.trait.seedKg,1e-9)/k.trait.seedKg; if (int(living.size())>=kMost) drop(); living.push_back(k); stirred[std::size_t(k.place)]=kStir; return; }
        if (k.worth>worth(of.trait,of.place,k.fertile)*(1-.001*dice.roll())) { k.number=of.number; k.parent=of.parent; k.born=of.born; k.rain=of.rain*of.trait.seedKg/k.trait.seedKg; k.green=of.green; living[from]=k; ++stirred[std::size_t(k.place)]; } }

    /// 1: as far apart as two kinds are. Heights and seeds count by their logarithm, build and leaf too.
    static double unlike(const Trait& a, const Trait& b) { const auto by=[](double x, double y, double full) { const double q=log(std::max(x,1e-6)/std::max(y,1e-6))/full; return q*q; }; return std::sqrt(by(a.tall,b.tall,.7)+by(a.green/(a.crownM*a.crownM),b.green/(b.crownM*b.crownM),1.6)+by(a.bladeM+.002,b.bladeM+.002,1.2)+by(a.wideM+.001,b.wideM+.001,1.2)+by(a.lma+.01,b.lma+.01,.9)+by(a.seedKg,b.seedKg,3)+(a.evergreen!=b.evergreen ? 1 : 0)+(a.plan.forks!=b.plan.forks ? .25 : 0)); }

private:
    void remove(std::size_t i) { living[i].gone=ageMy; gone.push_back(living[i]); living.erase(living.begin()+long(i)); }
    void drop() { std::size_t w=0; double least=1e300; for (std::size_t i=0;i<living.size();++i) { const auto& k=living[i]; const double v=(k.green+1e-9)*(ageMy-k.born<2000*myPerTry ? 1e6 : 1); if (v<least) { least=v; w=i; } } remove(w); }
    /// Seeds cross from water to its edge, from there to the first land, and between lands.
    bool near(int a, int b) { const auto x=world.places[std::size_t(a)].ground, y=world.places[std::size_t(b)].ground; return a!=b && !(x==Ground::sea && y==Ground::land) && !(x==Ground::land && y==Ground::sea); }
};

// ---- For the others --------------------------------------------------------------------------------------------------------------------------------------
/// What stands on every place, for those who eat it, climb it and build of it (Fodder.h). A mean over patches of all ages.
inline std::vector<fodder::Belt> fodder_of(const Verdure& v) {
    std::vector<fodder::Belt> out;
    for (std::size_t i=0;i<v.world.places.size();++i) {
        const Place& p=v.world.places[i]; const Stand& s=v.stands[i]; fodder::Belt b; b.ground=int(p.ground); b.land=p.land; b.share=p.share; const Kin* tall=nullptr;
        // Green by height out of the table of shade, as shares of all of it.
        std::array<double,fodder::kReaches+1> over{}; double all=0, weight=0; for (const auto& q:s.at) weight+=exp(-(q.begins+.5*q.years)/s.clears)*q.years;
        for (const auto& q:s.at) { const double age=exp(-(q.begins+.5*q.years)/s.clears)*q.years/weight; const auto& up=q.above; const auto shade=[&](double h) { const double x=bin(h); const int k=int(x); const double f=x-k; return up[std::size_t(k)]*(1-f)+up[std::size_t(k+1)]*f; };
            for (int r=0;r+1<fodder::kReaches;++r) over[std::size_t(r+1)]+=age*std::min(shade(fodder::kReachM[std::size_t(r)]),q.green); all+=age*q.green; if (shade(4)>1) b.forest+=age; }
        over[0]=all; std::array<double,fodder::kReaches> at{}; for (int r=0;r<fodder::kReaches;++r) at[std::size_t(r)]=all>0 ? std::max(0.,over[std::size_t(r)]-over[std::size_t(r+1)])/all : 0;
        double green=0; for (const auto& k:v.living) { if (k.place!=int(i) || k.green<=0) continue; const Trait& t=k.trait; const Whole& G=t.whole; const Size& z=t.grows[kSizes-1]; green+=k.green; b.kinds++;
            const double leaf=std::min(k.kgM2,k.green*z.leaves/std::max(z.green,1e-12)), leafYear=leaf*std::min(4.,1/std::max(t.leafYears,.1)), seed=k.rain*t.seedKg/std::max(k.fertile,.1), pulp=seed*G.fruit, store=std::max(0.,k.kgM2-leaf)*.35*G.reserve/(1+.35*G.reserve), wood=std::max(0.,k.kgM2-leaf-store);
            const auto reach=[&](double h) { for (int r=0;r+1<fodder::kReaches;++r) if (h<=fodder::kReachM[std::size_t(r)]) return r; return fodder::kReaches-1; }; auto& fruit=b.at[std::size_t(reach(z.top))];      // seeds ripen where the light is, at the top
            for (int r=0;r<fodder::kReaches;++r) { auto& q=b.at[std::size_t(r)]; q.leafKg+=leaf*at[std::size_t(r)]; q.leafYear+=leafYear*at[std::size_t(r)]; } fruit.seedYear+=seed; fruit.fruitYear+=pulp; b.woodKg+=wood; b.woodYear+=std::max(0.,k.growsM2-leafYear-seed-pulp); b.storeKg+=store; b.storeM+=store*std::min(G.deep,p.soilM);
            b.leafLma+=k.green*(k.green>0 ? z.leaves/std::max(z.green,1e-12) : 0); b.leafN+=k.green*t.nitrogen; b.leafPoison+=k.green*G.poison; b.seedKg+=k.green*log(t.seedKg); if (k.green>.1 && (!tall || t.tall>tall->trait.tall)) tall=&k; }
        if (green>0) { b.leafLma/=green; b.leafN/=green; b.leafPoison/=green; b.seedKg=exp(b.seedKg/green); } if (b.storeKg>0) b.storeM/=b.storeKg; b.green=green;
        if (tall) { const Trait& t=tall->trait; const Size& z=t.grows[kSizes-1]; b.tallM=t.tall; b.baseM=z.base; b.crownM=t.crownM; b.trunkM=t.foot; b.trunkDense=t.woodDense; b.trunkHollow=t.pith; b.trunkStiffPa=stiff(t.woodDense); b.trunkStrongPa=strong(t.woodDense); b.boughM=z.boughM; b.boughFootM=2*z.bough;
            b.stems=0; for (const auto& k:v.living) if (k.place==int(i) && k.trait.tall>.5*t.tall) b.stems+=k.grownM2; b.stemGapM=b.stems>0 ? 1/std::sqrt(b.stems) : 1e9; b.crownGapM=std::max(0.,b.stemGapM-b.crownM); }
        out.push_back(b); }
    return out; }
} // namespace aiverse::genesis::verdure
