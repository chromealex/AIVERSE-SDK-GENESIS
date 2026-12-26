#pragma once
// GENESIS, the cloak of a body: what lies on its outside and what it looks like. Nobody says "fur" or "scales" here. A skin has six measures (Hide), every one of them
// costs something and is good for something where the body lives, and a lineage goes on changing them by small steps while that pays, from what its forebears wore.
//
//   cloak::Beast b=...; cloak::Place p=...;                      // CloakSoma.h makes both from a body that grew by descent and from its place
//   cloak::Hide h=cloak::grow(cloak::Hide{},b,p,60);              // sixty steps from the bare skin of the first animal
//   cloak::Colours c=cloak::paint(b,p,h);                         // back, belly, marks, the sign kin know each other by
//
// The cover, by what it does (loss()):
//   warmth   air held between fibres [Scholander et al. 1950], in water only if water cannot press in between them; heat that has to leave at noon
//   water    vapour goes through a skin by its horn and its fat [Lillywhite 2006]
//   breath   a wet skin without horn lets oxygen in, which pays for the small and cool ones [Feder & Burggren 1985]
//   rubbing  the ground takes the skin off whoever slides or digs; teeth have to get through it; germs like it warm and wet
//   weight   what is carried slows down, what is grown is flesh not used for children; fibres drag in water and in the air unless they branch and close
// The colours, by light (paint()):
//   light    that of the star after air or water (Pigment.h), on the ground, on leaves, under trees
//   eyes     of who hunts and who is hunted (Senses.h): as many kinds of cells as the light there is pays for; what they can tell apart by receptor noise [Vorobyev & Osorio 1998]
//   pigments a dark one, a rusty one, one out of plants that eat light, blood in a thin skin, and layers that throw back one colour; skin scatters the rest [Kubelka & Munk 1931]
//   hiding   like a random sample of what lies behind [Endler 1978]: its mean, its contrast, its grain and its direction; paler below, where the light does not come [Thayer 1909]
//   heat     a dark back takes the sun, which is good in the cold; ultraviolet and germs ask for dark too
// GIVEN marks what is put in by hand and what could take its place. SI units, temperatures in C; colours linear.
#include "Pigment.h"
#include "Senses.h"
#include <memory>
#include <vector>

namespace aiverse::genesis::cloak {
inline constexpr double kPi=3.14159265358979323846;
inline double e_(double x) { return dmath::exp(x); }
inline double pow_(double x, double y) { return x>0 ? dmath::exp(y*dmath::log(x)) : 0; }
inline double tanh_(double x) { const double a=e_(2*std::clamp(x,-20.,20.)); return (a-1)/(a+1); }
inline double mix(double a, double b, double t) { return a+(b-a)*t; }
inline double part(double x) { return std::clamp(x,0.,1.); }

/// The eye that looks at it: that of who hunts it, or of its prey if it hunts. radius: m; facets: like an insect's; any: false where nobody around has eyes.
struct Eye { double radius=.008; bool facets=false, any=true; };
// GIVEN(burrow): who digs itself a hole sits out the cold of the night in still air between walls as warm as the mean of the year, and that is worth two layers of cloth; by the nests that lives in descent would build.
inline constexpr double kBurrow=.3;       // m2 K/W, Beast::cloth
/// Who wears it.
struct Beast {
    double kg=1, area=.1, length=.4, round=.05;       // m2 of skin, m, m: half its thickness
    double warm=0, bodyC=20, restW=0, fieldW=0;        // warm: 1 keeps its own warmth
    double fat=0;                                     // m under the skin
    double run=1;                                     // m/s, its best
    double toil=1.25;                                  // heat of its hardest hour of the day against that of the mean one: 4 for who runs its food down
    double cloth=0;                                    // m2 K/W it puts on when it is cold and takes off again: clothes, a fire, a house, a hole in the ground
    double rubs=0;                                    // how much its skin slides on the ground: 0 stands on legs, .5 digs or squeezes through, 1 crawls on its belly
    bool flies=false; double night=0;                 // night: share of its life after dark
    double hunted=.5, hunterKg=0, seeks=0;            // hunted: share of the deaths that hunters are; hunterKg: 0: some ten times its own; seeks: share of its food that must not see it come
    double years=1;                                   // between two moults
    double plants=.5;                                 // share of its food that has the pigments of plants in it, through those it eats too
    double leaves=.3;                                 // share of its time among what is green, on it or up in it
    double venom=0;                                   // 0..1: how often whoever bites it is sorry
    Eye eye;                                          // who looks at it
    int kin=1;                                        // kinds of like body in the same place
    double band=0;                                    // how many of its own it lives among and has to tell apart, 0: nobody said
    double courts=0;                                   // 1: is chosen by the other sex and does little for the brood, -1: does it all, 0: both alike, or nobody said
    double old=0;                                      // 0..1: how far its dye cells have run out
    std::uint64_t seed=1;                              // of its lineage: which dyes come easily
    std::uint64_t own=0;                               // of the kind itself: which ground it keeps to
};
using RGB=std::array<double,3>;
/// Where.
struct Place {
    double C=15, day=5, year=8, dry=.3, wind=2, g=9.81, air=1.2, oxygen=.21;      // day, year: how far noon and summer are above the mean; oxygen: atm
    double depth=-1;                                   // m of water over it, below 0: in the air
    double open=1;                                     // in water: 1 only water lies behind it, 0 the bottom
    double shore=0;                                    // share of its life in the water, for who lives in both
    double moon=1;                                     // light of its nights, ours 1 (senses::nightlight())
    double iron=1; bool copper=false;                   // iron in the soil, ours 1: for the rusty dye; copper: the blood of the place carries its oxygen with copper and is blue
    double light=1, uv=1;                              // of an Earth noon above whatever shades it; uv: of the Earth's
    double starK=5772, pressurePa=101325;               // air over it
    double trees=.2, grass=.5, tall=5, snow=0;          // shares of the ground under crowns, under stalks and under snow; m: how high the crowns are
    RGB soil{.17,.12,.08}, sand{.45,.36,.24}; pigment::Light leaf;      // leaf: the light its plants are dyed for
};

/// The outside of a body. All of it can be there at once.
struct Hide {
    double hair=2e-5;          // m: how deep the fibres stand, at rest
    double dense=.002;         // share of that depth that is fibre
    double branch=.02;         // 0 plain fibres, 1 branched ones that hook into each other
    double horn=4e-6;          // m of dead skin
    double hard=.1;            // 0: that dead skin is soft and gives, as on a hand; 1: hard and dry, as on a snake: it has to be parted into scales to bend at all
    double bone=1e-6;          // m of bone in the skin of the back and the flanks
    double wax=.05;            // how much fat lies in it; that of a lizard 1
    double slime=2e-6;         // m of slime
};
enum class Kind { skin, slime, fur, feathers, scales, plates };
inline const char* name(Kind k) { static constexpr const char* n[]{"skin","slime","fur","feathers","scales","plates"}; return n[int(k)]; }

/// How much of the skin the fibres hide.
/// Where bone lies in the skin no hair takes root.
// GIVEN(rooted): a millimetre of bone leaves room for half of the hairs; by what feeds a hair.
inline double rooted(const Hide& h) { return 1-.55*h.bone*h.bone/(h.bone*h.bone+1e-6); }
inline double shaggy(const Hide& h) { return rooted(h)*(1-e_(-h.hair*h.dense/1.5e-5)); }
/// What one would call it.
inline Kind kind(const Hide& h, const Beast& b) {
    const double stiff=h.horn*(h.hard>.5)+h.bone, q=stiff/b.round;
    if (stiff>4e-4 && q>.004) return Kind::plates;
    if (shaggy(h)>.45) return h.branch>.5 ? Kind::feathers : Kind::fur;
    if (h.horn*(h.hard>.5)>1.2e-5 || h.bone>2e-4) return Kind::scales;
    return h.slime>1.2e-5 ? Kind::slime : Kind::skin; }

namespace detail {
/// Grams of water in a m3 of full air, over ice and over water [after Buck 1981].
inline double vapour(double C) { return 1323*e_(17.5*C/(C+241))/(C+273.15)*1e-3; }      // kg/m3
/// Thickness of a fibre: long ones must stand up.
// GIVEN(fibre): 12 um and 6 more for every centimetre, as in fine wool and in guard hairs; by the stiffness of the stuff and what bends it.
inline double fibre(const Hide& h) { return 1.2e-5+6e-4*h.hair; }
inline bool wet(const Place& p) { return p.depth>=0; }
/// W/m2/K from the surface into the air or the water.
inline double away(const Beast& b, const Place& p, bool water) { return water ? 250 : 5+3.9*std::sqrt(p.wind*std::min(1.,p.air/1.2)/std::max(b.length,.004)); }
/// Holds warmth: m2 K/W. In water the fibres keep their air as long as the gaps between them are too narrow for the pressure over the thickness of the body [Fish et al. 2002, sea otters].
inline double keeps(const Hide& h, const Beast& b, const Place& p, bool water) {
    const double T=p.C+273.15, d=fibre(h), fine=h.branch>.5 ? 2.2 : 1+2.4*h.branch, solid=h.dense, stop=4*solid*fine/(kPi*d);      // branched ones part the air finer for the same weight
    const double shine=16*5.67e-8*T*T*T/(3*std::max(stop,1.)), k=.0245+shine+.08*solid; double deep=h.hair/(1+p.wind*.10*std::min(1.,p.air/1.2)*std::sqrt(.012/std::max(solid*fine,1e-5)));
    if (water) { const double gap=d*std::max(.05,std::sqrt(.785/std::max(solid*fine,1e-6))-1), holds=4*.072*.35/gap, asks=1025*p.g*2*b.round; const double dryShare=1/(1+pow_(asks/std::max(holds,1e-9),4)); deep=h.hair*dryShare/(1+std::max(0.,p.depth)/10); }
    const double under=b.fat/.2+h.horn/.3, bald=1-rooted(h), film=1/away(b,p,water); return 1/((1-bald)/(deep/k+under+film)+bald/(under+film))-film; }
/// The four times of its life: noon and night, summer and winter. drinks: 1/K of W the body can shed or must find; the sun on it counts by how much of it the colours take.
struct Heat { double want=0, over=0, basks=0; };      // want: W missing in the mean; over: W too much; basks: share of the sun's warming that comes through the fibres
inline Heat heat(const Hide& h, const Beast& b, const Place& p, double takes) {
    Heat o; const double keepA=keeps(h,b,p,false), keepW=keeps(h,b,p,true), slow=2*kPi/86400*b.kg*3500/(10*b.area+1e-30), late=1/std::sqrt(1+slow*slow); const double inWater=wet(p) ? 1 : p.shore;
    for (int k=0;k<4;++k) { const bool noon=k&1; const double air=p.C+(noon ? p.day : -p.day)*(wet(p) ? 0 : late)+(k&2 ? p.year : -p.year)*(wet(p) ? .3 : 1);
        for (int w=0;w<2;++w) { const double share=.25*(w ? inWater : 1-inWater); if (share<=0) continue; const double out=away(b,p,w), keep=w ? keepW : keepA, through=(1/out)/(1/out+keep); const double sun=!w && noon ? 800*p.light*(1-.85*p.trees)*.22*takes*(1-b.night) : 0;       // a quarter of the skin meets the sun
            // GIVEN(windows): a ninth of the skin, ears, soles and belly, can be laid bare and wetted with blood or closed; by where its vessels run.
            const double bare=std::max(b.bodyC-air,0.)*b.area, warm=bare/(1/out+keep), dressed=bare/(1/out+keep+b.cloth), gain=sun*b.area*through, makes=.8*b.fieldW, loss=warm-gain, most=std::max(b.bodyC-air,0.)*b.area*.11/(1/out+.01)+warm*.89-gain;
            if (b.warm>0) { o.want+=share*std::max(0.,std::min(loss,dressed)-makes); o.over+=share*std::max(0.,makes*b.toil-most); } o.basks+=share*through; } }
    return o; }
/// s/cm: how a skin holds back vapour. That of a frog 1 to 3, of a beast 50 to 150, of a snake of the desert 1000 [Lillywhite 2006].
inline double holds(const Hide& h) { return (.4+35*(h.horn/1e-5)*(.05+h.wax))/(1+h.slime/8e-6); }
}

/// What a cover costs its wearer and what it fails to keep off, as a share of the children it would leave; the least is best. dark: 0..1, how much pigment is in the skin.
// GIVEN(weights): the shares before every line, by bodies and lives followed one by one, as Descent.h does for limbs; checked against the thirty animals of tests/Cloak.cpp.
struct Loss { double heat=0, water=0, breath=0, rubs=0, germs=0, bites=0, weight=0, drag=0, grown=0, sun=0; double all() const { return heat+water+breath+rubs+germs+bites+weight+drag+grown+sun; } };
inline Loss loss(const Hide& h, const Beast& b, const Place& p, double dark=.7) {
    using namespace detail; Loss o; const double shag=shaggy(h), day=1-b.night, inWater=wet(p) ? 1 : p.shore, inAir=1-inWater, damp=1-p.dry, solid=h.hair*h.dense, field=std::max(b.fieldW,1e-12);
    // GIVEN(sweat): panting gets rid of as much as the body makes in a mean hour, a bare wet skin of three times as much more; what is over that has to wait. By lungs and glands.
    const Heat q=heat(h,b,p,.75); o.heat=b.warm*(.9*q.want/field+(.10+.35*p.dry)*q.over/field)+(1-b.warm)*inAir*day*.45*(1-q.basks)*part((34-p.C)/14)
        +b.warm*.10*std::max(0.,q.over/field-1-3*(1-shag));      // who warms itself in the sun must let it in
    // Water. Who lives in the damp comes out when the air is full.
    const double r=holds(h), full=vapour(mix(p.C,b.bodyC,.3)), lack=full*(.03+.72*p.dry*(b.night>.5 ? .7 : 1)), lost=lack/((.6+r)*100)*b.area*86400*.5; o.water=inAir*(1-e_(-lost/b.kg*(.8+5*p.dry)*2))+inWater*.03/(1+r/8);      // in the sea and in rivers salt goes through what lets vapour through
    // Breath: through what is wet and thin.
    const double takes=8.3e-4*p.oxygen/(2.5e-5+.0035*b.round+8*(h.horn+.55*h.bone))*b.area*(inWater>.5 ? .5 : h.slime/(h.slime+6e-6))/(1+r/12)*(1-shag), rest=std::max(b.restW,1e-12); o.breath=.16*(1-takes/(takes+rest));
    o.rubs=.45*b.rubs*std::min(1.,std::sqrt(b.round/.05))*(inAir+.25*inWater)*e_(-(h.horn*mix(.7,1,h.hard)+.10*solid)/3.0e-5)/(1+h.slime/2.5e-5*std::min(1.,.05/b.round))+.02*e_(-h.horn/1.2e-5)*inAir*part(b.kg/.05)+.12*b.rubs*h.branch*shag;
    o.germs=.10*damp*part((p.C+5)/25)*e_(-h.horn/2e-5)/(1+h.slime/1.2e-5)+.03*shag*damp*part(p.C/25)*inAir;
    // Teeth: 30 MPa to shear horn round the tip of a tooth.
    // GIVEN(gulp): what weighs less than 150 g is mostly swallowed whole, by birds, snakes and fish, and no armour helps against that; by the hunters that live there.
    // GIVEN(bite): 60 N and the power .67 of the hunter's weight, a tooth .4 mm wide at one kilogram; by the hunters that live there.
    const double hunter=b.hunterKg>0 ? b.hunterKg : 10*b.kg, force=60*pow_(hunter,.67), tip=4e-4*pow_(hunter,1./3), horned=2*kPi*tip*h.horn*mix(6e6,3e7,h.hard), boned=horned+2*kPi*tip*h.bone*7e7, whole=.1*horned/(horned+force)+.9*boned/(boned+force), fast=b.run/(b.run+2.2*pow_(hunter,.17)), gulped=1/(1+b.kg/.15), carried=b.area*((h.horn+solid)*1300+.55*h.bone*1900)/b.kg; o.bites=b.hunted*(1-.8*fast)*.55*(1-whole*(1-gulped))*(1-.10*shag);
    o.weight=.9*carried*(.35+fast)*(wet(p) ? .4 : 1)*(b.flies ? 4 : 1)+.35*std::max(fast,b.rubs)*(h.horn*mix(.15,1,h.hard)+mix(.15,.8,std::max(b.rubs,.8*inWater))*h.bone)/(.04*b.round)+(.005+.025*b.warm)*h.hard+.2*h.hard*(1-h.hard)+.12*pow_(h.hair/(.60*b.round),2)*(1+b.rubs);
    // Drag: rough fibres in water; in the air they hold a wing back unless they close into vanes, which make it wider for less weight than skin.
    const double air=keeps(h,b,p,true)>.05 ? .3 : 1; o.drag=inWater*(.10*shag*air+.03/(1+h.slime/8e-6+h.hard*std::min(1.,h.horn/1.5e-5)*b.run/4)+.10*shag*h.branch*(1-.8*p.shore))+(b.flies ? .16*(1-h.branch*shag) : 0)+1.2*h.branch*(1-h.branch)*shag;      // half branched fibres felt
    // Slime stays on the ground behind who crawls, a thirtieth of it solid: most of what a slug pays for its way [Denny 1980].
    // Growth: 24 MJ in a kilogram of horn, a third of what is eaten for it stays.
    o.grown=(b.area*(h.horn*(1-.6*part(h.horn/8e-4))+solid)*1300*(1+.5*h.branch)*7e7/std::max(b.years,.05)+b.area*h.slime*30*(1+inWater*b.run*b.run)*365*2e6/1e2)/3.156e7/field+b.area*.55*h.bone*1900*1.2e7/(2e8*pow_(b.kg,.2))/field+inAir*b.rubs*(.05*b.run*2*b.round*h.slime*6e5)/field+.02*h.slime/(h.slime+3e-5)+.010*h.wax/(1+h.wax);
    o.sun=.10*std::min(p.uv*p.light*(1-.85*p.trees),3.)*day*(1-.75*dark)*e_(-h.horn/5e-5)*(1-.95*shag)*e_(-std::max(0.,p.depth)/3);
    return o; }

/// A lineage changes its hide while that pays: one small step of every measure in turn, `steps` times.
inline Hide grow(Hide h, const Beast& b, const Place& p, int steps) {
    double* all[]{&h.hair,&h.dense,&h.horn,&h.wax,&h.slime,&h.branch,&h.hard,&h.bone}; static constexpr double least[]{1e-5,.001,2.5e-6,.02,1e-6,0,0,1e-6}, most[]{.15,.25,.03,3,2e-4,1,1,.05};
    double best=loss(h,b,p).all(); for (int i=0;i<steps;++i) { bool any=false; for (int k=0;k<8;++k) { const double was=*all[k]; double own=was; for (int s=-1;s<2;s+=2) for (double much:{.12,.45}) { const double x=std::clamp(k==5 || k==6 ? was+s*much*.25 : was*e_(s*much),least[k],most[k]); *all[k]=x; const double l=loss(h,b,p).all(); if (l<best-1e-7) { best=l; own=x; any=true; } } *all[k]=own; }
        // Fibres that get longer and denser at once: neither pays alone while there are hardly any.
        for (int s=-1;s<2;s+=2) { const Hide was=h; h.hair=std::clamp(h.hair*e_(.4*s),least[0],most[0]); h.dense=std::clamp(h.dense*e_(.3*s),least[1],most[1]); const double l=loss(h,b,p).all(); if (l<best-1e-7) { best=l; any=true; } else h=was; } if (!any) break; }
    return h; }

// ---- Colours ------------------------------------------------------------------------------------------------------------------------------------------
enum class Marks { plain, stripes, spots, blotches, net };
inline const char* name(Marks m) { static constexpr const char* n[]{"plain","stripes","spots","blotches","net"}; return n[int(m)]; }
/// Why it looks as it does: what weighed most.
enum class Aim { hides, warns, warms, shades, free_ };
inline const char* name(Aim a) { static constexpr const char* n[]{"hides","warns","takes the sun","keeps the sun off","nobody looks"}; return n[int(a)]; }

inline constexpr int kBands=38;                        // 350 to 1090 nm, 20 nm each
using Spectrum=std::array<double,kBands>;
inline double nm(int i) { return 350+20*i; }
/// Amounts of what colours a skin: absorption against scattering, and layers that throw one colour back.
struct Dyes { double dark=0, rust=0, food=0, layers=0, nm=480; bool screen=false; };      // screen: what is eaten is the dye plants keep off strong light with, not the one that feeds them
struct Colours {
    RGB back{}, belly{}, mark{}, sign{}; Dyes backDyes, bellyDyes, markDyes, signDyes;
    Marks marks=Marks::plain; double contrast=0, grain=0, share=0;      // contrast 0..1; grain: m from one mark to the next; share: of the skin that is marked
    RGB iris{.3,.15,.03}, horn{.3,.2,.1}, blood{.5,.2,.17}; Dyes irisDyes, hornDyes;      // horn: of claws, beaks and horns; blood: how a thin skin looks that is full of it
    double signShare=0, gloss=.6, takes=.7, seen=0;      // signShare: of the skin that shows the sign of the kind; gloss: roughness; takes: share of the sun's heat; seen: 0..1, how well its hunters tell it from what is behind it
    RGB face{}; double faceShare=0, faceWorth=0, flush=0; bool faceBare=false; Dyes faceDyes;      // round eyes and mouth. faceShare: 0..1, how far it differs from the back; faceWorth: share of the children that a face others can read is worth; flush: 0..1, how well its own see blood come and go under it; faceBare: no hair grows there
    Aim aim=Aim::hides;
};

namespace detail {
/// What the light, the eyes and the land of a place look like.
struct Scene { Spectrum light{}, heat{}; std::array<Spectrum,4> cell{}; int kinds=0; double dim=0, behind[4]{}, blur=0, grains=0, grain=.05, along=0, shade=0, below=.1, under=0; Spectrum land{}, leaf{}, dirt{}; double foodNm=460, screenNm=520; };      // light: photons; heat: energy; dim: noise of the cells in this light; behind: what they catch of the land; grains: spread of its lightness (of logarithms); along: 1 the pattern stands upright, 0 it is the same all round; shade: share of the land in shadow; below: light from below against that from above; under: how much of the light comes from one side
inline double lobe(double l, double mu, double a, double b) { return pigment::detail::lobe(l,mu,a,b); }
/// A colour of three numbers as a spectrum: three broad curves, level beyond the visible.
inline Spectrum spread(const RGB& c) { Spectrum o; for (int i=0;i<kBands;++i) { const double l=nm(i), r=1/(1+e_(-(l-590)/14)), b=1/(1+e_((l-495)/12)); o[std::size_t(i)]=c[0]*r+c[2]*b+c[1]*std::max(0.,1-r-b); } return o; }
inline RGB rgb(const Spectrum& R) { double xyz[3]{}, w[3]{}; for (int i=0;i<kBands && nm(i)<=780;++i) { const double d=pigment::detail::planck(nm(i),6504,false); const auto c=pigment::detail::cie(nm(i)); for (int k=0;k<3;++k) { xyz[k]+=R[std::size_t(i)]*d*c[std::size_t(k)]; w[k]+=d*c[std::size_t(k)]; } }
    static constexpr double M[3][3]={{3.2406,-1.5372,-.4986},{-.9689,1.8758,.0415},{.0557,-.2040,1.0570}}; RGB o{}; for (int r=0;r<3;++r) { double a=0, b=0; for (int k=0;k<3;++k) { a+=M[r][k]*xyz[k]; b+=M[r][k]*w[k]; } o[std::size_t(r)]=std::clamp(a/b,.004,.95); } return o; }

inline Scene scene(const Beast& b, const Place& p) {
    Scene s; pigment::Light in=p.leaf; in.starK=p.starK; in.pressurePa=p.pressurePa; in.gravityG=p.g/9.80665; in.oxygen=p.oxygen/std::max(p.pressurePa/101325,1e-6); in.depthM=.35*std::max(0.,p.depth); /* nobody stays at one depth */ const auto top=pigment::detail::surface(in); const auto leaf=pigment::of(p.leaf);
    const auto at=[&](double l) { return std::size_t(std::clamp(int((l-pigment::detail::kLo)/pigment::detail::kStep+.5),0,pigment::detail::kN-1)); };
    for (int i=0;i<kBands;++i) { const auto k=std::size_t(i); s.light[k]=top.photons[at(nm(i))]; s.heat[k]=top.energy[at(nm(i))]; const double x=std::clamp((nm(i)-400)/50,0.,14.99); s.leaf[k]=mix(double(leaf.reflectance[std::size_t(x)]),double(leaf.reflectance[std::size_t(x)+1]),x-std::floor(x))/1000; }
    s.foodNm=double(leaf.accessoryNm)+40; s.screenNm=double(leaf.screenNm);
    // Land: wet soil is darker; snow; stalks and leaves; and in water the veil of the water itself, or the bottom where it is near.
    const Spectrum sand=spread(p.sand), soil=spread(p.soil);
    // GIVEN(keeps): of the grounds of one place every kind keeps to its own, by lot: drier or damper, among leaves or beside them; by where its food and its holes are.
    double lots[3]{0,0,0}; if (b.own) { std::uint64_t r=b.own*0x9e3779b97f4a7c15ull; for (double& v:lots) { r^=r>>30; r*=0xbf58476d1ce4e5b9ull; r^=r>>27; r*=0x94d049bb133111ebull; r^=r>>31; v=double(r>>11)/9007199254740992.*2-1; } } const double drier=part(p.dry+.6*lots[0]*(1-std::fabs(2*p.dry-1)*.4)), paler=e_(.55*lots[2]); const double up=1.7*b.leaves*b.leaves, green=part((.75*p.grass*(1-p.dry*.6)+.45*p.trees)*(.7+up)*(1+.8*lots[1])), straw=p.grass*p.dry*.5*(1-green); for (std::size_t k=0;k<std::size_t(kBands);++k) { double v=mix(soil[k],sand[k],drier)*paler; s.dirt[k]=v; v=mix(v,s.leaf[k],green); v=mix(v,sand[k]*1.15,straw); s.land[k]=mix(v,.82,p.snow); }
    if (wet(p)) { const double veil=p.open; for (std::size_t k=0;k<std::size_t(kBands);++k) { const double l=nm(int(k)), back=.00095*pow_(550/l,4.3)+.002; s.land[k]=mix(s.land[k],.33*back/(pigment::detail::water(l)+.02)+.004,veil); } }      // what clear water throws back
    // Trees let through what their leaves leave.
    const double canopy=p.trees*(wet(p) ? 0 : 1); for (std::size_t k=0;k<std::size_t(kBands);++k) { const double f=1-canopy+canopy*(.05+.5*s.leaf[k]); s.light[k]*=f; s.heat[k]*=f; }
    // Where no daylight comes there is what lives make themselves: a little blue, for as far as it goes.
    { double sum=0; for (double v:s.light) sum+=v; if (p.light<1e-5 || !(sum>0)) for (int i=0;i<kBands;++i) s.light[std::size_t(i)]=s.heat[std::size_t(i)]=lobe(nm(i),480,25,35); }
    // How many kinds of cells pay, one to four, and where they stand: their tops part the photons between 340 and 650 nm evenly, 45 nm wide at 500 (what catches longer waves fires by its own
    // warmth [Ala-Laurila et al. 2004]). Every kind takes cells from the others, so each of them counts less light; more kinds tell more of what there is to tell apart here.
    // GIVEN(noise): a cell counts a twentieth wrong in good light and fires sixteen times a glance by itself; a mark is looked at with a hundred cells, from 25 body lengths. By the eyes that come out of descent.
    double sum=0; for (int i=0;i<kBands && nm(i)<=650;++i) sum+=s.light[std::size_t(i)]; const double fine=senses::detail::fine(b.eye.radius,b.eye.facets), pupil=b.eye.facets ? 1.3*std::sqrt(b.eye.radius*5.5e-7) : .9*b.eye.radius;
    const double noon=std::max(1e-7,p.light*(1-.9*canopy)), lit=senses::kNoon*noon*e_(part(b.night)*dmath::log(std::max(senses::kNight*p.moon/senses::kNoon,1e-12))), counts=.617*fine*fine*pupil*pupil*lit*.3*.08; s.blur=fine*25*b.length;
    const auto cells=[&](int n, std::array<Spectrum,4>& to) { double run=0; int have=0; for (int i=0;i<kBands && have<n;++i) { run+=s.light[std::size_t(i)]; while (have<n && run>=sum*(have*2+1)/(2*n)) { const double c=nm(i), w=45*c/500; double all=0; auto& own=to[std::size_t(have)]; for (int j=0;j<kBands;++j) { const double v=lobe(nm(j),c,w,w*.8)*s.light[std::size_t(j)]; own[std::size_t(j)]=v; all+=v; } for (auto& v:own) v/=std::max(all,1e-300); ++have; } }
        const double share=counts/n; return std::sqrt(.0025*n/3+(share+16)/(share*share*100/n)); };
    // GIVEN(kinds): one more kind must make one more pair in twenty-four of the things around it, leaves, ripe fruit, soil, sand, snow, easier to tell apart; by what the nerves behind it cost.
    std::array<Spectrum,5> things{s.leaf,s.leaf,soil,sand,sand}; for (int i=0;i<kBands;++i) { const auto k=std::size_t(i); things[1][k]=mix(.05,.45,1-lobe(nm(i),s.foodNm,70,38)); things[4][k]=.8; }
    double most=-1; for (int n=1;n<=4;++n) { std::array<Spectrum,4> to{}; const double noise=cells(n,to); double c[5][4]; for (int t=0;t<5;++t) for (int q=0;q<n;++q) { double v=0; for (std::size_t k=0;k<std::size_t(kBands);++k) v+=to[std::size_t(q)][k]*things[std::size_t(t)][k]; c[t][q]=dmath::log(std::max(v,1e-6)); }
        double tells=0; for (int a=0;a<5;++a) for (int e=a+1;e<5;++e) { double hue=0, mean=0; for (int q=0;q<n;++q) { mean+=(c[a][q]-c[e][q])/n; for (int o=q+1;o<n;++o) { const double d=c[a][q]-c[e][q]-c[a][o]+c[e][o]; hue+=d*d/(n*noise*noise); } } const double dull=.10+noise*.4, steps=hue+mean*mean/(dull*dull); tells+=steps/(steps+20)/10; }
        if (const double gives=tells-n/24.;gives>most) { most=gives; s.cell=to; s.kinds=n; s.dim=noise; } }
    for (int c=0;c<s.kinds;++c) for (std::size_t k=0;k<std::size_t(kBands);++k) s.behind[c]+=s.cell[std::size_t(c)][k]*s.land[k];
    // Spots of sun under trees are pictures of the star: the longer the way from the gap and the larger the star in the sky, the wider they are. Haze and thick air blur the shadows away.
    const double column=p.pressurePa/101325/(p.g/9.80665), direct=e_(-.30*column-.4*(1-p.dry)*std::min(1.,column)), wide=.0093*std::sqrt(std::max(p.leaf.flux,1e-3))*pow_(5772/p.starK,2), day=p.light>0 ? 1 : 0; s.under=direct*day;
    const double flecks=1.5*direct*std::sqrt(std::max(0.,4*p.trees*(1-p.trees)))*part(p.trees*1.6), stalks=.9*direct*p.grass*(1-p.trees)*part(p.tall/1.), litter=.30*(1-p.snow);
    if (wet(p)) { s.grains=.7*direct*e_(-p.depth/9); s.grain=.12+.03*p.depth; s.shade=.6; s.below=mix(.35,.03,1-e_(-p.depth/8)); }      // light that waves gather
    else { const double a=flecks*flecks, c=stalks*stalks, d=litter*litter; s.grains=std::sqrt(a+c+d)*(1-.8*p.snow); s.grain=(a*(.012+.22*p.tall*wide)+c*.05+d*.02)/(a+c+d+1e-12); s.along=c/(a+c+d+1e-12); s.shade=(a*p.trees+c*.45+d*.5)/(a+c+d+1e-12); double g=0, w=0; for (int i=0;i<18;++i) { g+=s.land[std::size_t(i)]*s.light[std::size_t(i)]; w+=s.light[std::size_t(i)]; } s.below=std::clamp(.6*g/std::max(w,1e-300)+.15*(1-direct),.05,.9); }
    return s; }

/// What blood with iron in it, four fifths of it bright, takes out of light of l nm, 1 at 542 [the shape of Prahl's 1999 table].
inline double haem(double l) {
    static constexpr double at[]{380,400,415,430,450,470,500,520,542,560,577,590,600,620,650,700,760}, takes[]{2.5,5.2,9.2,5.6,1.15,.58,.42,.50,1.,.73,1.,.35,.11,.045,.022,.012,.012}; if (l<=at[0]) return takes[0];
    for (int i=1;i<17;++i) if (l<=at[i]) return mix(takes[i-1],takes[i],(l-at[i-1])/(at[i]-at[i-1]));
    return takes[16]; }
/// What a skin with these dyes throws back. scatters: how strongly its own stuff does; blood: how much of it shows.
struct Paper { double scatters=1, own=.02, blood=0; bool copper=false; };
/// The curves of the dyes, reckoned once.
struct Curves { Spectrum own{}, dark{}, rust{}, food{}, screen{}, blood{}; std::array<Spectrum,6> layer{}; static constexpr double tops[6]{400,440,480,520,560,610}; Paper paper; Spectrum dirt{}; double dust=0;
    Curves(const Paper& q, double foodNm, const Spectrum& mud, double much, double screenNm=520) : paper(q), dirt(mud), dust(much) { for (int i=0;i<kBands;++i) { const auto k=std::size_t(i); const double l=nm(i), t=550/l; own[k]=q.own*t*t/q.scatters; dark[k]=t*t*t/q.scatters; rust[k]=dark[k]*t*t*t; food[k]=2.2*lobe(l,foodNm,70,38)/q.scatters; screen[k]=2.2*lobe(l,screenNm,60,45)/q.scatters; blood[k]=q.blood*(q.copper ? 1.2*lobe(l,600,60,70)+1.6*lobe(l,345,30,30) : haem(l))/q.scatters; for (std::size_t n=0;n<6;++n) layer[n][k]=.5*lobe(l,tops[n],40,42); } }
    /// Light that is scattered back out of a thick layer: Kubelka and Munk.
    Spectrum looks(const Dyes& d) const { Spectrum o; for (std::size_t i=0;i<std::size_t(kBands);++i) { const double k=own[i]+blood[i]+d.dark*dark[i]+d.rust*rust[i]+d.food*(d.screen ? screen : food)[i]; o[i]=1+k-std::sqrt(k*k+2*k); } if (d.layers>0) { std::size_t n=0; while (n<5 && tops[n]<d.nm-1) ++n; const bool known=std::fabs(tops[n]-d.nm)<1; for (std::size_t i=0;i<std::size_t(kBands);++i) o[i]+=d.layers*(1-o[i])*(known ? layer[n][i] : .5*lobe(nm(int(i)),d.nm,40,42)); } for (std::size_t i=0;i<std::size_t(kBands);++i) o[i]=mix(.012+.965*o[i],dirt[i],dust); return o; } };

struct Seen { double c[4]{}, ln[4]{}; void known() { for (int k=0;k<4;++k) ln[k]=dmath::log(std::max(c[k],1e-6)); } };      // ln: its logarithms, by known()
inline Seen catches(const Spectrum& R, const Scene& s) { Seen o; for (int c=0;c<s.kinds;++c) for (std::size_t k=0;k<std::size_t(kBands);++k) o.c[c]+=R[k]*s.cell[std::size_t(c)][k]; o.known(); return o; }
/// Steps that an eye just tells apart. Lightness is a poor sign where shadows fall, so it counts for less than hue.
inline double apart(const Seen& a, const Seen& b, const Scene& s) {
    const int n=s.kinds; double d[4], hue=0, light=0; for (int k=0;k<n;++k) { d[k]=a.ln[k]-b.ln[k]; light+=d[k]/n; for (int i=0;i<k;++i) hue+=(d[k]-d[i])*(d[k]-d[i]); } const double dull=.10+s.dim*.4; return std::sqrt(hue/(n*s.dim*s.dim)+light*light/(dull*dull)); }
inline double notices(double steps) { return steps*steps/(steps*steps+20); }
inline double lightness(const Seen& a) { return (a.c[0]+a.c[1]+a.c[2]+a.c[3]); }
/// Dyes a cover can carry. Fibres hold the first two alone; vanes, horn and soft skin what is eaten and layers as well.
inline std::vector<Dyes> palette(Kind k, double plants) {
    std::vector<Dyes> o; const bool fur=k==Kind::fur; static constexpr double a[]{0,.03,.12,.4,1.2,4,14,30}, r[]{0,.1,.6,2.5}, f[]{0,.5,3}; for (double dark:a) for (double rust:r) for (double food:f) { if (food>0 && (fur || plants<.03)) continue; o.push_back({dark,rust,food,0,0}); if (food>0 && dark<=.4 && rust<=.1) o.push_back({dark,rust,food,0,0,true}); if (fur) continue; for (double l:{400.,440.,480.,520.,560.,610.}) for (double much:{.18,.6}) if (dark>=.1) o.push_back({dark,rust,food,much,l}); } return o; }
}

/// The colours of who wears `h`. others: the signs of its kin in the same place, not to be mistaken for.
inline Colours paint(const Beast& b, const Place& p, const Hide& h, const std::vector<RGB>& others={}) {
    using namespace detail; Colours o; const Kind k=kind(h,b); Place seen=p; if (p.depth<0 && p.shore>.45) { seen.depth=5; seen.snow=0; seen.open=std::min(p.open,.9); }      // who lives in both is hunted in the water
    const Scene s=scene(b,seen); Paper paper; const bool hairy=k==Kind::fur || k==Kind::feathers; paper.scatters=hairy ? 1.6 : k==Kind::skin || k==Kind::slime ? .8 : 1.2; paper.copper=p.copper; paper.own=hairy ? .025 : .05; paper.blood=hairy ? 0 : .10*e_(-h.horn/4e-5)*(b.warm>0 ? 1 : .5);
    // What a watt of sun is worth to it, by how its warmth stands with a dark and with a pale back.
    const auto need=[&](double takes) { const Heat q=heat(h,b,p,takes); return b.warm*(.9*q.want+(.10+.35*p.dry)*q.over)/std::max(b.fieldW,1e-12); }; // Half of the hot hours can be spent in the shade.
    const double heatDark=need(.9)-need(.3), cool=wet(p) ? 0 : (1-b.warm)*(1-b.night)*.18*std::min(p.light*(1-.85*p.trees),1.5)*(part((24-p.C-p.day*.5)/14)-part((p.C+p.day-30)/10));      // cold blood gains from it until it is too hot
    const double sunny=.12*tanh_((.5*heatDark-cool)/.12), bare=1-shaggy(h), look=b.eye.any ? part((.04+1.1*b.hunted+.6*b.seeks)*(1+.6*std::max(0.,-b.courts))) : 0, damp=(1-p.dry)*part((p.C+5)/25);
    // Dust and mud: whoever walks the ground wears some of it, and more who crawls; snow washes it off.
    const double dust=wet(p) ? 0 : (.12+.14*p.dry+.12*b.rubs)*(1-p.snow)*(1-.7*b.leaves)*(b.flies ? .3 : 1); const Curves curves(paper,s.foodNm,s.dirt,dust,s.screenNm); Seen land; for (int c=0;c<s.kinds;++c) land.c[c]=s.behind[c]; land.known();
    // GIVEN(leaning): every lineage makes some dyes a little more easily than others, and every kind once more, by lot; by its genes for them.
    std::uint64_t r=b.seed*0x9e3779b97f4a7c15ull; const auto lot=[&] { r^=r>>30; r*=0xbf58476d1ce4e5b9ull; r^=r>>27; r*=0x94d049bb133111ebull; r^=r>>31; return double(r>>11)/9007199254740992.; }; double leanDark=.02*(lot()-.5), leanRust=.06*(lot()-.5), leanFood=.05*(lot()-.35), leanLayers=.05*(lot()-.35); if (b.own) { r=b.own*0xd1342543de82ef95ull+5; leanDark+=.20*(lot()-.5); leanRust+=.26*(lot()-.5); leanFood+=.04*(lot()-.5); leanLayers+=.04*(lot()-.5); }
    double all=0; for (double v:s.heat) all+=v; struct One { Dyes d; Seen see; double takes=0, costs=0; }; std::vector<One> dyes; double brightest=0; const auto price=[&](One& q) { const auto& d=q.d; const double dark=d.dark/(d.dark+.5), rust=d.rust/(d.rust+.8), food=d.food/(d.food+1); q.costs=.006*dark+.003*dmath::log(1+d.dark)+leanDark*dark+(.008+leanRust)*rust/std::max(p.iron,.2)+(.02+leanFood)*food+(.02+leanLayers)*d.layers; q.costs+=.05*damp*(1-dark)*(hairy ? 1 : .4)+.10*bare*std::min(p.uv*p.light*(1-.85*p.trees),3.)*(1-b.night)*(1-.75*(d.dark+.5*d.rust)/(d.dark+.5*d.rust+.5))*e_(-h.horn/5e-5)*e_(-std::max(0.,p.depth)/3); };
    const auto dyed=[&](const Dyes& d) { One q; q.d=d; const auto R=curves.looks(d); q.see=catches(R,s); double back=0; for (std::size_t i=0;i<std::size_t(kBands);++i) back+=R[i]*s.heat[i]; q.takes=1-back/std::max(all,1e-300); price(q); return q; };
    // The coarse table. Layers lie on top of the dyes, so what they add is reckoned once for every wavelength and not for every amount.
    { const auto table=palette(k,b.plants); dyes.reserve(table.size()); std::array<std::array<double,5>,6> gain{}; const double through=.965*(1-dust); const auto sums=[&](const auto& f) { std::array<double,5> o{}; for (std::size_t i=0;i<std::size_t(kBands);++i) { const double v=f(i); for (int c=0;c<s.kinds;++c) o[std::size_t(c)]+=v*s.cell[std::size_t(c)][i]; o[4]+=v*s.heat[i]; } return o; }; std::array<double,5> bare_{};
      for (const auto& d:table) { if (d.layers<=0) { const auto R=curves.looks(d); bare_=sums([&](std::size_t i) { return R[i]; }); bool more=k!=Kind::fur && d.dark>=.1; if (more) for (std::size_t n=0;n<6;++n) gain[n]=sums([&](std::size_t i) { const double under=(R[i]-dust*curves.dirt[i]-.012*(1-dust))/through; return through*(1-under)*curves.layer[n][i]; }); }
        One q; q.d=d; auto v=bare_; if (d.layers>0) { std::size_t n=0; while (n<5 && Curves::tops[n]<d.nm-1) ++n; for (int c=0;c<5;++c) v[std::size_t(c)]+=d.layers*gain[n][std::size_t(c)]; } for (int c=0;c<4;++c) q.see.c[c]=v[std::size_t(c)]; q.see.known(); q.takes=1-v[4]/std::max(all,1e-300); price(q); brightest=std::max(brightest,lightness(q.see)); dyes.push_back(q); } }
    std::vector<std::unique_ptr<One>> fine; const auto best=[&](const auto& cost) -> const One* { const One* own=&dyes[0]; double least=1e18; for (const auto& q:dyes) { const double c=cost(q); if (c<least) { least=c; own=&q; } }
        One top=*own; for (double much:{.55,.28,.14,.07}) for (int v=0;v<5;++v) for (int s=-1;s<2;s+=2) { Dyes d=top.d; double* all[]{&d.dark,&d.rust,&d.food,&d.layers,&d.nm}; if (*all[v]<=0 || (v==4 && d.layers<=0)) continue; *all[v]=v==4 ? std::clamp(d.nm+s*much*50,390.,640.) : *all[v]*e_(s*much); d.layers=std::min(d.layers,.9); const One q=dyed(d); const double c=cost(q); if (c<least) { least=c; top=q; } }
        fine.push_back(std::make_unique<One>(top)); return fine.back().get(); };      // the best of a coarse table, then a little to every side
    // ---- the back: hiding, warmth, ultraviolet and germs in one sum. In shade and sun it is right in the mean.
    const One* back=best([&](const One& q) { return .55*look*notices(apart(q.see,land,s))+sunny*(q.takes-.6)/.6+q.costs; });
    // Whoever is no good to eat may as well be seen, if hunters learn it before all are gone: then loud pays more than hidden.
    const double hidden=notices(apart(back->see,land,s))*(1-b.venom), known=(1-.95*b.venom)*(1-b.venom)+.10*(1-b.venom)+.05; const One* loud=nullptr; if (b.venom>.2 && known<.35+.65*hidden) { loud=best([&](const One& q) { return -notices(apart(q.see,land,s)*.35)-.25*lightness(q.see)/std::max(brightest,1e-9)+q.costs; }); if (apart(loud->see,land,s)>8) { back=loud; o.aim=Aim::warns; } else loud=nullptr; }
    // ---- marks: the spread, grain and direction of what lies behind. A small animal lies on one patch, a large one covers many.
    const double fits=1/(1+pow_(s.grain/(.45*b.length),2)), rough=s.grains*fits*look; const One* mark=back; o.grain=std::clamp(s.grain,.035*b.length,.45*b.length); const double clear=e_(-.5*pow_(s.blur/o.grain,2)), step=std::min(1.6,rough*1.3)*clear; const bool light=s.shade>.55;
    if (loud) { mark=best([&](const One& q) { return -notices(apart(q.see,back->see,s)*.3)+q.costs; }); o.contrast=1; o.share=.4; o.grain=.16*b.length; o.marks=lot()<.5 ? Marks::stripes : Marks::blotches; }
    else if (step>.32) { Seen want=back->see; for (double& v:want.c) v=std::min(.85,v*e_(light ? step : -step)); want.known(); mark=best([&](const One& q) { return notices(apart(q.see,want,s))+q.costs; }); o.contrast=part(step/1.0); o.share=std::clamp(light ? 1-s.shade : s.shade,.15,.6); o.marks=s.along>.55 ? Marks::stripes : wet(p) ? Marks::net : o.grain>.12*b.length ? Marks::blotches : Marks::spots; }
    // ---- the belly: lighter by as much as less light falls on it, as far as white goes; where light is the same all round or nobody looks, the cheapest.
    { const double up=e_(-dmath::log(std::max(s.below,.02))*.75*(.35+.65*s.under)); Seen want=back->see; for (double& v:want.c) v=std::min(.8,v*up); want.known(); const double much=look*(p.light>1e-4 ? 1 : 0); const One* belly=best([&](const One& q) { return .4*much*notices(apart(q.see,want,s)*.5)+.02*notices(apart(q.see,back->see,s))+q.costs*.5; }); if (loud) belly=back; o.belly=rgb(curves.looks(belly->d)); o.bellyDyes=belly->d; }
    // ---- the sign: a small patch that kin see from near. The more kinds alike live there, the more it is worth and the larger it is; at night only its lightness tells.
    // GIVEN(faces): who lives in a band of twelve gains a fortieth of its children by faces that are easy to tell apart and to read, up to twice that in a large one; the faces of monkeys grow more colourful with both [Santana et al. 2012]; by the quarrels and the help counted in such bands.
    // GIVEN(sign): worth a tenth of all children where many kinds are alike; by matings with the wrong kind counted in the place.
    { std::vector<Seen> taken; for (const auto& c:others) taken.push_back(catches(spread(c),s)); const One* sign=best([&](const One& q) { double least=apart(q.see,back->see,s); for (const auto& t:taken) least=std::min(least,1.5*apart(q.see,t,s)); return -.10*notices(least*.6)+q.costs*.3; }); const double worth=.10*(1-1./(1+std::max(0,b.kin-1)*.5))+.05*(1-1./(1+std::max(0.,b.band-2)/10))+.10*std::max(0.,b.courts), risk=.55*look*notices(apart(sign->see,land,s)); o.signShare=p.light<1e-5 ? 0 : (.12+.12*std::max(0.,b.courts))*worth/(worth+risk*.25+1e-9); if (b.kin<2 && b.band<=2 && b.courts<=0) o.signShare=0; o.sign=rgb(curves.looks(sign->d)); o.signDyes=sign->d; }
    // ---- the face. Whoever lives with others is helped by seeing what they feel, and that is told by an eye and a mouth that move: the skin round them pays when both stand out against it.
    // GIVEN(reads): half as much as knowing a face, .025 of all children in a band of twelve; a second colour on one skin costs .002 of them; by quarrels that were seen coming and those that were not.
    // GIVEN(flush): bare skin that lets blood be seen come and go is worth another .02 where eyes tell its colours apart, as those of monkeys do whose faces are bare [Changizi et al. 2006]; the face is a sixtieth of the skin, and four times as much in the sun as the rest.
    const Seen lips=[&] { Paper lip; lip.scatters=.8; lip.own=.10; lip.blood=1.; lip.copper=p.copper; return catches(Curves(lip,s.foodNm,s.dirt,0,s.screenNm).looks({}),s); }();
    if (b.band>2 && p.light>1e-5) { const double lit=1-.7*b.night, far=s.blur*3/25/(.02*b.length), clear_=e_(-.5*far*far), band=1-1./(1+(b.band-2)/10), W=.05*band*lit*clear_; Spectrum black; black.fill(.02); const Seen pit=catches(black,s); o.faceWorth=W;
      const auto cost=[&](const One& q) { return -W*.5*(notices(apart(q.see,lips,s)*.7)+notices(apart(q.see,pit,s)*.5))+.55*look*.15*notices(apart(q.see,land,s))+q.costs*.15; }; const One* face=best(cost); const double gain=cost(*back)-cost(*face); o.faceShare=gain>0 ? gain/(gain+.002) : 0; o.face=rgb(curves.looks(face->d)); o.faceDyes=face->d;
      if (hairy) { Hide naked=h; naked.hair=1e-5; naked.dense=.001; const double cold=b.warm*.9*std::max(0.,heat(naked,b,p,.6).want-heat(h,b,p,.6).want)/std::max(b.fieldW,1e-12)/60; double top=0; for (double dark:{0.,.08,.25,.7,2.}) for (double rust:{0.,.2}) { Paper thin; thin.scatters=.8; thin.own=.05; thin.copper=p.copper; const Dyes d{dark,rust,0,0,0}; thin.blood=.05; const auto pale=Curves(thin,s.foodNm,s.dirt,0,s.screenNm).looks(d); thin.blood=.30; const auto red=Curves(thin,s.foodNm,s.dirt,0,s.screenNm).looks(d); const double tells=notices(apart(catches(pale,s),catches(red,s),s)*.7), sun=.10/60*4*std::min(p.uv*p.light*(1-.85*p.trees),3.)*(1-b.night)*(1-(dark+.5*rust)/(dark+.5*rust+.25)), v=.04*band*lit*clear_*tells-sun-cold-.004*dark/(dark+.5); if (v>top) { top=v; o.flush=tells; o.faceBare=true; o.faceDyes=d; thin.blood=.12; o.face=rgb(Curves(thin,s.foodNm,s.dirt,0,s.screenNm).looks(d)); o.faceShare=1; } } } }
    // GIVEN(grey): dye cells of hairs and feathers run out with age and are not made anew, those of the skin are; by cells that divide and wear out.
    if (b.old>0 && hairy) { const double left=1-.85*b.old; const auto fade=[&](const One* q) { Dyes d=q->d; d.dark*=left*left; d.rust*=left; d.layers*=.5+.5*left; return std::make_unique<One>(dyed(d)); }; fine.push_back(fade(back)); back=fine.back().get(); if (mark) { fine.push_back(fade(mark)); mark=fine.back().get(); } }
    const auto finish=[&](const One* q, RGB& c, Dyes& d) { c=rgb(curves.looks(q->d)); d=q->d; }; finish(back,o.back,o.backDyes); finish(mark,o.mark,o.markDyes); o.takes=back->takes; o.seen=notices(apart(back->see,land,s));
    if (!loud) { const double hides=.55*look*(1-o.seen); if (hides<.04 || p.light<1e-6) o.aim=std::fabs(sunny)>.02 ? (sunny<0 ? Aim::warms : Aim::shades) : Aim::free_; else if (std::fabs(sunny)>hides) o.aim=sunny<0 ? Aim::warms : Aim::shades; }
    // ---- the small things. Blood under a skin as thin as that of a lip.
    { Paper lip; lip.scatters=.8; lip.own=.10; lip.blood=1.; lip.copper=p.copper; o.blood=rgb(Curves(lip,s.foodNm,s.dirt,0,s.screenNm).looks({})); }
    // Another lot than that of the skin: eyes and claws have cells of their own.
    r=(b.own ? b.own : b.seed)*0x9e3779b97f4a7c15ull+77; const auto lean=[&](double much) { return much*(lot()-.5); }; const double seenBy=1-1./(1+std::max(0,b.kin-1)*.5+std::max(0.,b.band-2)/10), noon=std::min(p.light*(1-.85*p.trees),1.5)*(1-b.night); Paper thin; thin.scatters=1; thin.own=.04;
    // The iris is a thin sheet before a black room: without dyes it throws back only what the finest grains scatter, the short waves; every dye covers that with its own colour.
    // Or it has a layer of crystals at its back, as frogs, birds and fish have: that keeps light out as well as the dark dye does, and sends it through the dyes a second time, which makes gold and copper.
    // GIVEN(iris): light that comes through its sheet blurs the picture, one in eighty of all children at noon; its colour is a sign to kin from near, and an eye that stands out of the face gives a hidden one away; by eyes and lives followed one by one.
    { const Curves c(thin,s.foodNm,Spectrum{},0,s.screenNm); const double ld=lean(.050), lr=lean(.060), lf=lean(.060), ll=lean(.050), lc=lean(.050); std::vector<Seen> taken; for (const auto& q:others) taken.push_back(catches(spread(q),s)); double least=1e18; Spectrum own{};
      static constexpr double darks[]{0,.06,.25,1,4}, rusts[]{0,.4,1,3}, foods[]{0,.6,2}, tops[]{0,440,520,610}; static constexpr int layers[]{0,1,3,5};
      // What each dose lets through, once: every sheet is a product of four of them.
      Spectrum past[4][5]{}, sky, glass; for (std::size_t i=0;i<std::size_t(kBands);++i) { const double l=nm(int(i)); sky[i]=.20*pow_(450/std::max(l,400.),3.2); glass[i]=.5*e_(-.9*pow_(550/l,4)); for (std::size_t n=0;n<5;++n) { past[0][n][i]=e_(-1.6*darks[n]*c.dark[i]); if (n<4) past[1][n][i]=e_(-1.6*rusts[n]*c.rust[i]); if (n<3) past[2][n][i]=e_(-1.6*foods[n]*c.food[i]); if (n<4) past[3][n][i]=n ? e_(-.9*c.layer[std::size_t(layers[n])][i]) : 1; } } double sum=0; for (double v:s.light) sum+=v;
      for (std::size_t nd=0;nd<5;++nd) for (std::size_t nr=0;nr<4;++nr) for (std::size_t nf=0;nf<3;++nf) for (std::size_t nt=0;nt<4;++nt) { const double dark=darks[nd], rust=rusts[nr], food=foods[nf], top=tops[nt]; if (food>0 && b.plants<.03) continue; Dyes d{dark,rust,food,top>0 ? .3 : 0.,top>0 ? top : 480.}; const auto thick=c.looks({3*dark,3*rust,3*food,d.layers,d.nm}); for (int mirror=0;mirror<2;++mirror) { Spectrum R; double through=0; for (std::size_t i=0;i<std::size_t(kBands);++i) { const double t=past[0][nd][i]*past[1][nr][i]*past[2][nf][i]*past[3][nt][i]; R[i]=.02+t*sky[i]+.8*(1-t)*thick[i]+mirror*t*t*glass[i]; through+=t*(1-.9*mirror)*s.light[i]; }
          const Seen see=catches(R,s); double near=apart(see,back->see,s); const double shows=notices(near*.4); for (const auto& t:taken) near=std::min(near,1.5*apart(see,t,s)); const double cost=.0125*through/std::max(sum,1e-300)*noon+.05*look*shows-.08*seenBy*(p.light<1e-5 ? 0 : 1-.7*b.night)*notices(near*.15)+(.004+ld)*dark/(dark+.5)+(.006+lr)*rust/(rust+.5)/std::max(p.iron,.2)+(.010+lf)*food/(food+1)+(.012+ll)*d.layers/.3+(.016+lc)*mirror;
          if (cost<least) { least=cost; own=R; o.irisDyes=d; } } } o.iris=rgb(own); for (double& v:o.iris) v=std::min(v/.6,.9); }      // of its bright cords: the pits between them and the dark rim leave six tenths of it (CreatureEye.h)
    // Horn is clear and yellowish by itself. What makes it dark makes it hard, and it lies open to the sun and to germs.
    // GIVEN(claws): claws without that dye wear down a third faster, a hundredth of all children for who digs with them; by the ground and the work.
    { thin.own=.16; const Curves c(thin,s.foodNm,s.dirt,.5*dust,s.screenNm); const double ld=lean(.050), lr=lean(.030), lf=lean(.030); double least=1e18; Spectrum own{}; static constexpr double darks[]{0,.05,.2,.7,2.5,9}, rusts[]{0,.4,1.6}, foods[]{0,.5,2}; for (double dark:darks) for (double rust:rusts) for (double food:foods) { if (food>0 && b.plants<.03) continue; const Dyes d{dark,rust,food,0,0}; const auto R=c.looks(d); const Seen see=catches(R,s); const double full=dark/(dark+.6);
          const double cost=(.012*(.4+b.rubs)+.010*damp+.004*noon)*(1-full)+.05*look*notices(apart(see,land,s)*.5)-.02*seenBy*(1-b.night)*notices(apart(see,back->see,s)*.4)+(.006+ld)*full+(.006+lr)*rust/(rust+.6)/std::max(p.iron,.2)+(.012+lf)*food/(food+1); if (cost<least) { least=cost; own=R; o.hornDyes=d; } } o.horn=rgb(own); }
    o.gloss=k==Kind::slime ? .22 : k==Kind::skin ? mix(.62,.40,part(h.wax)) : k==Kind::scales ? .42 : k==Kind::plates ? .5 : .72; if (wet(p)) o.gloss=std::min(o.gloss,.4);
    return o; }
} // namespace aiverse::genesis::cloak
