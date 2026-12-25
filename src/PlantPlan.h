#pragma once
// GENESIS plant plans: the planet decides what its vegetation looks like.
//
// The animal model (BodyPlan.h) has a twin for plants. Each vegetation layer
// (canopy, shrub, ground, aquatic) prices every growth form it allows on this
// planet and keeps the cheapest. Nothing is keyed by a preset name: Earth's
// numbers make broadleaf trees, bushes and grass the cheapest, and other
// numbers make other forms the cheapest.
//
//   gravity      hydraulic and buckling limits on height (H ~ g^-2/3), trunk
//                thickness (elastic similarity), heavy water-storing stems
//   air          density x wind^2 is the wind load: shorter, stockier plants,
//                columns and cushions instead of wide crowns; low pressure
//                speeds up water loss
//   temperature  frost (needles, cushions), heat (succulents), growing season
//   rain         aridity = evaporative demand / rain: succulents, spines,
//                sparse cover, smaller and waxier leaves
//   CO2          plants close their pores at high CO2, so lose less water
//   light        productivity and height; dim light favours broad leaves,
//                flatter crowns and darker foliage
//   spectrum     leaf pigments are placed by the light at the leaf (Pigment.h:
//                star, ozone, water vapour, water above aquatic fronds; Kiang
//                et al. 2007): green under a Sun-like star, orange-red under an
//                F star, near black under a red dwarf with an oxygenic edge,
//                pale teal with near-infrared photosynthesis
//   radiation    dose behind the magnetic field: thick, waxy, scale leaves and
//                red protective pigment
//   ocean        land share (cover) and the aquatic layer
//   nitrogen     soil nitrogen: fixed from the N2 partial pressure, washed out
//                by heavy rain. Poor, wet, sunny ground makes catching insects
//                pay (snap traps where it is mild, pitchers where it is hot)
//
// Discrete traits (habit, stem, leaf) switch where the costs of two forms
// cross; every alternative and its cost is reported in `options`. Continuous
// traits (heights, widths, leaf sizes, angles, colours, cover) move smoothly.
// Integer arithmetic only, so a plan is identical in both numeric modes.
#include "BodyPlan.h"
#include "Pigment.h"
#include <algorithm>
#include <array>
#include <stdexcept>
#include <string>
#include <vector>

namespace aiverse::genesis::plantplan {
using I=bodyplan::I;
using bodyplan::Environment;
using bodyplan::isqrt;
using bodyplan::sqrtP;
using bodyplan::cbrtP;
using bodyplan::mul;
using bodyplan::divp;

enum class Layer { canopy, shrub, ground, aquatic };
inline constexpr std::array<Layer,4> layers{Layer::canopy,Layer::shrub,Layer::ground,Layer::aquatic};
// branched: woody crown of branches; columnar: one unbranched stem with leaves on top or none;
// rosette: leaves from one base; tuft: a clump of blades; cushion: a dense dome of tiny shoots;
// frond: a flexible stalk with blades, carried by water.
enum class Habit { branched, columnar, rosette, tuft, cushion, frond };
enum class Stem { woody, succulent, herbaceous, flexible };
enum class Leaf { broad, needle, frond, spine, fleshy, blade, scale, trap, pitcher };

inline const char* name(Layer l) {
    switch (l) {
        case Layer::canopy: return "canopy";
        case Layer::shrub: return "shrub";
        case Layer::ground: return "ground";
        case Layer::aquatic: return "aquatic";
    }
    return "canopy";
}
inline Layer layer(const std::string& s) {
    for (auto l:layers) if (s==name(l)) return l;
    throw std::invalid_argument("Expected layer canopy, shrub, ground or aquatic");
}
inline const char* name(Habit h) {
    switch (h) {
        case Habit::branched: return "branched";
        case Habit::columnar: return "columnar";
        case Habit::rosette: return "rosette";
        case Habit::tuft: return "tuft";
        case Habit::cushion: return "cushion";
        case Habit::frond: return "frond";
    }
    return "branched";
}
inline const char* name(Stem s) {
    switch (s) {
        case Stem::woody: return "woody";
        case Stem::succulent: return "succulent";
        case Stem::herbaceous: return "herbaceous";
        case Stem::flexible: return "flexible";
    }
    return "woody";
}
inline const char* name(Leaf l) {
    switch (l) {
        case Leaf::broad: return "broad";
        case Leaf::needle: return "needle";
        case Leaf::frond: return "frond";
        case Leaf::spine: return "spine";
        case Leaf::fleshy: return "fleshy";
        case Leaf::blade: return "blade";
        case Leaf::scale: return "scale";
        case Leaf::trap: return "trap";
        case Leaf::pitcher: return "pitcher";
    }
    return "broad";
}

// 1000 * 2^(x/12), continuous and monotonic (linear between powers of two).
inline I exp2Twelfths(I x) {
    x=std::clamp<I>(x,-120,120);
    const I whole=x>=0 ? x/12 : -((-x+11)/12);
    const I frac=x-whole*12;   // 0..11
    I base=1000;
    if (whole>=0) base<<=whole; else base=std::max<I>(base>>(-whole),1);
    return base+base*frac/12;
}

// Derived planet factors for plants, permille of Earth unless noted.
struct Factors {
    I gravity=1000, light=1000, productivity=1000, aridity=1000, wind=1000, season=1000;
    I need=0;                  // radiation dose to block (BodyPlan units)
    I soil=1000;               // soil nitrogen, Earth 1000
    I temperature=15, ocean=710;
    I red=500;                 // red share of the spectrum, Sun 500
    I edge=750;                // photosynthesis edge, nm
};

inline Factors factors(const Environment& e) {
    const auto b=bodyplan::factors(e);
    Factors f;
    f.gravity=b.gravity;
    f.temperature=b.temperature;
    f.light=std::clamp<I>(e.light_permille,0,5000);
    f.productivity=b.productivity;
    f.ocean=b.ocean;
    f.red=std::clamp<I>(e.red_permille,0,1000);
    f.edge=std::clamp<I>(e.edge_nm,600,1100);
    // Evaporative demand doubles every 12 C, grows as thin air speeds diffusion,
    // falls when CO2 lets the pores close. Earth (15 C, 1 atm, 420 ppm, 900 mm) is 1000.
    const I P=std::clamp<I>(e.pressure_Pa,1000,2000000);
    I demand=exp2Twelfths(f.temperature-15);
    demand=mul(demand,std::clamp<I>(sqrtP(101325*1000/P),500,6000));
    demand=mul(demand,std::clamp<I>(divp(1000,cbrtP(std::clamp<I>(e.carbon_ppm,50,20000)*1000/420)),400,2000));
    f.aridity=std::clamp<I>(demand*900/std::max<I>(std::clamp<I>(e.rain_mm,0,10000),10),10,500000);
    // Wind load: air density times wind speed squared.
    f.wind=std::clamp<I>(mul(b.density,mul(b.wind,b.wind)),10,50000);
    // Growing season: none at a mean of -15 C, full at 15 C and above.
    f.season=std::clamp<I>((f.temperature+15)*1000/30,0,1000);
    f.need=std::max<I>(b.dose-1000,0)/8;
    // Fixation follows the N2 partial pressure; rain above 1200 mm leaches it.
    const I nitrogen=P*std::clamp<I>(e.nitrogen_permille,0,1000)/101325*1000/780;
    const I rain=std::clamp<I>(e.rain_mm,0,10000);
    const I leach=rain>1200 ? sqrtP(1200*1000/rain) : 1000;
    f.soil=std::clamp<I>(mul(nitrogen,leach),0,3000);
    return f;
}

// ---- costs -------------------------------------------------------------------
// One leaf type's sensitivities. Quadratic terms are in tenths.
struct LeafInfo {
    I base;          // slower growth than a broad leaf in good conditions
    I water;         // per unit of aridity above 1.5
    I frostStart, frost;   // below frostStart C, frost*(dT^2)/10
    I heatStart, heat;     // above heatStart C, heat*(dT^2)/10
    I wind;          // per unit of wind load above Earth's
    I protect;       // permille of the radiation dose blocked
    I shade;         // per unit of missing light
};
inline LeafInfo info(Leaf l,Layer layer) {
    switch (l) {
        case Leaf::broad: return layer==Layer::ground ? LeafInfo{40,35,8,12,34,30,20,100,0}
                                                      : LeafInfo{0,40,8,30,32,30,40,100,0};
        case Leaf::needle: return {120,15,8,3,28,30,15,500,80};
        case Leaf::frond: return {60,25,24,20,40,10,5,300,20};
        case Leaf::spine: return {170,2,6,15,60,0,0,800,120};
        case Leaf::fleshy: return {layer==Layer::ground ? I(90) : I(110),4,4,15,55,2,5,700,60};
        case Leaf::blade: return layer==Layer::aquatic ? LeafInfo{50,0,0,0,35,20,0,400,0}
                                                       : LeafInfo{0,15,8,8,38,20,5,400,40};
        case Leaf::scale: return {200,1,0,1,35,30,0,900,0};
        // Traps photosynthesise poorly and need wet, bright ground.
        case Leaf::trap: return {150,60,6,15,24,30,10,100,150};
        case Leaf::pitcher: return {170,70,14,20,36,20,15,100,120};
    }
    return {0,0,0,0,0,0,0,0,0};
}

struct Form { Habit habit; Stem stem; Leaf leaf; };

// Forms each layer allows. The cost model chooses among them.
inline std::vector<Form> forms(Layer l) {
    switch (l) {
        case Layer::canopy: return {{Habit::branched,Stem::woody,Leaf::broad},{Habit::branched,Stem::woody,Leaf::needle},
                                    {Habit::columnar,Stem::woody,Leaf::frond},{Habit::columnar,Stem::succulent,Leaf::spine}};
        case Layer::shrub: return {{Habit::branched,Stem::woody,Leaf::broad},{Habit::branched,Stem::woody,Leaf::needle},
                                   {Habit::columnar,Stem::succulent,Leaf::spine},{Habit::rosette,Stem::succulent,Leaf::fleshy}};
        case Layer::ground: return {{Habit::tuft,Stem::herbaceous,Leaf::blade},{Habit::rosette,Stem::herbaceous,Leaf::broad},
                                    {Habit::rosette,Stem::succulent,Leaf::fleshy},{Habit::cushion,Stem::herbaceous,Leaf::scale},
                                    {Habit::rosette,Stem::herbaceous,Leaf::trap},{Habit::rosette,Stem::herbaceous,Leaf::pitcher}};
        case Layer::aquatic: return {{Habit::frond,Stem::flexible,Leaf::frond},{Habit::tuft,Stem::herbaceous,Leaf::blade}};
    }
    return {};
}

// The price of a form, item by item.
enum class Term { base, water, frost, heat, wind, radiation, shade, habit, nitrogen };
inline constexpr std::size_t terms=9;
using Costs=std::array<I,terms>;
inline Costs costs(const Form& form,Layer layer,const Factors& f) {
    const auto k=info(form.leaf,layer);
    const I T=f.temperature;
    Costs c{};
    const auto at=[&](Term t)->I& { return c[std::size_t(t)]; };
    // Under water there is no drought and no wind; the frond's cold-water preference
    // is its heat term (kelp fades above 22 C).
    if (layer==Layer::aquatic) {
        if (form.leaf==Leaf::frond) { const I d=std::max<I>(T-22,0); at(Term::heat)=30*d*d/10; }
        else { const I d=std::max<I>(T-k.heatStart,0); at(Term::base)=k.base; at(Term::heat)=k.heat*d*d/10; }
        return c;
    }
    const I cold=std::max<I>(k.frostStart-T,0), hot=std::max<I>(T-k.heatStart,0);
    at(Term::base)=k.base;
    at(Term::water)=k.water*std::max<I>(f.aridity-1500,0)/1000;
    at(Term::frost)=k.frost*cold*cold/10;
    at(Term::heat)=k.heat*hot*hot/10;
    const I windy=std::max<I>(f.wind-1000,0);
    at(Term::wind)=k.wind*windy/1000;
    at(Term::radiation)=f.need*(1000-k.protect)/1000;
    at(Term::shade)=k.shade*std::max<I>(1000-f.light,0)/1000;
    // A wide crown catches the wind and carries heavy branches; a column does neither.
    I& h=at(Term::habit);
    if (form.habit==Habit::branched) h+=150*windy/1000+30*std::max<I>(f.gravity-1000,0)/1000;
    if (form.habit==Habit::columnar) h+=(layer==Layer::canopy ? 40 : 0)+40*windy/1000;
    if (form.habit==Habit::rosette && layer==Layer::shrub) h+=20;
    // Water stored in a stem is weight to hold up.
    if (form.stem==Stem::succulent) h+=25*f.gravity/1000;
    // Nitrogen-poor ground starves every plant that does not catch insects.
    if (form.leaf!=Leaf::trap && form.leaf!=Leaf::pitcher) at(Term::nitrogen)=450*std::max<I>(800-f.soil,0)/1000;
    return c;
}
inline I cost(const Form& form,Layer layer,const Factors& f) {
    I sum=0;
    for (I x : costs(form,layer,f)) sum+=x;
    return sum;
}

// ---- the plan ----------------------------------------------------------------
struct Option { Habit habit; Stem stem; Leaf leaf; I cost; };

struct Plan {
    Layer layer=Layer::canopy;
    bool viable=true;          // false: the layer cannot grow here (too cold, dry, dark; no sea)
    Habit habit=Habit::branched;
    Stem stem=Stem::woody;
    Leaf leaf=Leaf::broad;
    I heightMm=0;              // top of the plant (frond: stalk length)
    I crownMm=0;               // crown or rosette diameter
    I stemMm=0;                // trunk or stem diameter at the base
    I stems=1;                 // stems from the base
    I branchAngleMrad=0;       // branches from the vertical
    I leafMm=0, leafWidthMm=0, leafAngleMrad=0;
    I leaves=0;                // leaves per shoot (vector)
    I coverPermille=0;         // share of the land this layer covers
    bool ribs=false, floats=false, waxy=false;
    std::array<I,3> leafColor{}, stemColor{}, accent{};   // linear RGB, thousandths
    std::array<I,3> autumnColor{}, chillColor{};         // leaves losing their pigment; after cold nights
    pigment::Result pigments;                            // where the pigments sit and why (Pigment.h)
    std::vector<Option> options;   // every alternative, cheapest first
};

// Height of a form on this planet (mm), before viability.
inline I height(Layer l,const Form& form,const Factors& f) {
    const I G=f.gravity;
    const I c=cbrtP(G);
    const I gTwoThirds=divp(1000,mul(c,c));              // g^-2/3: hydraulics and buckling
    const I gThird=divp(1000,c);                          // g^-1/3
    const I wind=divp(1000,cbrtP(f.wind));                // load^-1/3
    const I grow=mul(sqrtP(std::min<I>(f.productivity,3000)),f.season);
    I h=0;
    switch (l) {
        case Layer::canopy: {
            h=mul(mul(mul(24000,gTwoThirds),wind),grow);
            switch (form.leaf) {
                case Leaf::needle: h=mul(h,1150); break;
                case Leaf::frond: h=mul(h,800); break;
                case Leaf::spine: h=mul(h,450); break;
                default: break;
            }
            break;
        }
        case Layer::shrub: {
            // Low plants outlast trees in a short season: the treeline comes before the shrub line.
            h=mul(mul(mul(1500,gThird),wind),isqrt(std::max<I>(grow,0)*1000));
            if (form.leaf==Leaf::needle) h=mul(h,800);
            if (form.leaf==Leaf::spine) h=mul(h,500);
            if (form.leaf==Leaf::fleshy) h=mul(h,600);
            break;
        }
        case Layer::ground: {
            const I base=form.habit==Habit::tuft ? 450 : form.habit==Habit::cushion ? 60 : form.leaf==Leaf::fleshy ? 120 : 180;
            // Ground plants feel the wind less; a short season still keeps them small.
            h=mul(mul(mul(base,gThird),isqrt(wind*1000)),std::max<I>(isqrt(grow*1000),400));
            break;
        }
        case Layer::aquatic:
            // Water carries the frond: no gravity limit, light sets the reach.
            h=mul(mul(form.leaf==Leaf::frond ? 8000 : 600,sqrtP(std::clamp<I>(f.light,10,3000))),
                  sqrtP(std::clamp<I>(f.productivity,10,3000)));
            break;
    }
    return std::max<I>(h,1);
}

// The light at the leaf: the planet's star, air and, for aquatic plants, the
// water above the fronds (kelp floats its blades near the surface, seagrass
// grows a little deeper).
inline pigment::Light light(Leaf leaf,Layer layer,const Environment& e) {
    return pigment::light(e.red_permille,e.pressure_Pa,e.gravity_mg,e.oxygen_permille,e.temperature_C,e.ocean_permille,
                          e.light_permille,e.edge_nm,layer==Layer::aquatic ? (leaf==Leaf::frond ? 1.5 : 2.0) : 0.0);
}

// Leaf pigment: the reflectance the pigments of this light leave (Pigment.h),
// then what the leaf adds: needles are darker, succulents waxy, scales lichen-
// grey, traps carry red nectar guides; drought straws grass, radiation adds red
// protective pigment.
inline std::array<I,3> pigment(Leaf leaf,Layer layer,const Factors& f,const pigment::Result& r) {
    std::array<I,3> c=r.leaf;
    switch (leaf) {
        case Leaf::needle: c={c[0]*70/100,c[1]*75/100,c[2]*90/100}; break;
        case Leaf::blade: if (layer!=Layer::aquatic) c[0]=c[0]*130/100; break;
        case Leaf::spine: case Leaf::fleshy: {
            // Wax reflects every colour alike: a grey bloom over the pigment.
            const std::array<I,3> wax{170,175,170};
            for (int k=0;k<3;++k) c[k]+=(wax[k]-c[k])*35/100;
            break;
        }
        case Leaf::scale: {
            const std::array<I,3> lichen{170,175,110};
            for (int k=0;k<3;++k) c[k]+=(lichen[k]-c[k])*45/100;
            break;
        }
        case Leaf::trap: case Leaf::pitcher: {
            // Red nectar guides lure the prey.
            const std::array<I,3> lure{420,90,70};
            for (int k=0;k<3;++k) c[k]+=(lure[k]-c[k])*30/100;
            break;
        }
        default: break;
    }
    if (layer!=Layer::aquatic) {
        // Dry grass yellows toward straw.
        if (leaf==Leaf::blade) {
            const I dry=std::clamp<I>((f.aridity-1500)/8,0,700);
            const std::array<I,3> straw{380,330,140};
            for (int k=0;k<3;++k) c[k]+=(straw[k]-c[k])*dry/1000;
        }
        // Anthocyanin against radiation: it absorbs green and blue (a screen), so it
        // reddens a leaf by taking light away; it cannot add red a dark leaf does not reflect.
        const I uv=std::clamp<I>(f.need*4,0,500);
        c[0]=c[0]*(1000+uv/2)/1000;
        c[1]=c[1]*(1000-uv*6/10)/1000;
        c[2]=c[2]*(1000-uv*4/10)/1000;
    }
    for (auto& x:c) x=std::clamp<I>(x,5,1000);
    return c;
}
inline std::array<I,3> pigment(Leaf leaf,Layer layer,const Factors& f,const Environment& e) {
    return pigment(leaf,layer,f,pigment::of(light(leaf,layer,e)));
}

inline Plan design(Layer l,const Environment& e) {
    const auto f=plantplan::factors(e);
    Plan p;
    p.layer=l;
    for (const auto& form:forms(l)) p.options.push_back({form.habit,form.stem,form.leaf,cost(form,l,f)});
    std::stable_sort(p.options.begin(),p.options.end(),[](const Option& a,const Option& b){ return a.cost<b.cost; });
    const auto& best=p.options.front();
    p.habit=best.habit; p.stem=best.stem; p.leaf=best.leaf;
    const Form form{p.habit,p.stem,p.leaf};
    const I H=height(l,form,f);
    p.heightMm=H;
    const I T=f.temperature, G=f.gravity;

    // Where the layer can grow at all.
    switch (l) {
        case Layer::canopy: p.viable=H>=2500 && f.productivity>=120; break;
        case Layer::shrub: p.viable=H>=250 && f.productivity>=60; break;
        case Layer::ground: p.viable=f.productivity>=20 && T>=-30; break;
        case Layer::aquatic: p.viable=f.ocean>=20 && T>-2 && T<45 && f.light>=50; break;
    }
    if (f.ocean>=1000 && l!=Layer::aquatic) p.viable=false;

    // Cover: wet, warm, bright planets close the canopy; deserts leave bare ground.
    const I wet=std::clamp<I>(divp(1000,std::max<I>(f.aridity,1)),20,1500);
    I grow=std::clamp<I>(mul(sqrtP(std::min<I>(f.productivity,3000)),f.season),0,1500);
    if (l==Layer::ground) grow=std::max<I>(grow,300);   // mosses and lichens cover cold ground
    const I base=l==Layer::canopy ? 600 : l==Layer::shrub ? 380 : l==Layer::ground ? 900 : 300;
    p.coverPermille=p.viable ? std::clamp<I>(mul(mul(base,sqrtP(wet)),grow),5,1000) : 0;

    // Crown shape: dim light spreads crowns flat (more light caught per leaf), heavy
    // gravity lowers and widens them, cold needles keep them narrow (snow sheds).
    const I dimSpread=std::clamp<I>(divp(1000,sqrtP(std::clamp<I>(f.light,50,5000))),750,1600);
    const I squat=cbrtP(G);
    switch (p.habit) {
        case Habit::branched: {
            const I ratio=p.leaf==Leaf::needle ? 320 : l==Layer::shrub ? 1100 : 620;
            p.crownMm=mul(mul(mul(H,ratio),p.leaf==Leaf::needle ? 1000 : dimSpread),squat);
            p.branchAngleMrad=std::clamp<I>(mul(mul(p.leaf==Leaf::needle ? 1350 : 750,p.leaf==Leaf::needle ? 1000 : dimSpread),
                                                divp(1000,squat)),300,1550);
            p.stems=l==Layer::shrub ? 5 : 1;
            break;
        }
        case Habit::columnar:
            p.crownMm=p.leaf==Leaf::frond ? mul(H,380) : mul(H,l==Layer::canopy ? 380 : 900);
            p.branchAngleMrad=p.leaf==Leaf::spine ? 1250 : 0;
            p.stems=1;
            break;
        case Habit::rosette: p.crownMm=mul(H,p.leaf==Leaf::fleshy ? (l==Layer::shrub ? 1500 : 1700) : 1800); p.stems=1; break;
        case Habit::tuft: p.crownMm=mul(H,550); p.stems=1; break;
        case Habit::cushion: p.crownMm=mul(H,6000); p.stems=24; break;
        case Habit::frond: p.crownMm=mul(H,150); p.stems=3; break;
    }

    // Stem diameter: elastic similarity d ~ H^1.5 * g^0.5, thicker in the wind.
    switch (p.stem) {
        case Stem::woody: {
            const I h=std::max<I>(H*1000/24000,1);
            I d=mul(mul(mul(450,mul(h,sqrtP(h))),sqrtP(G)),cbrtP(f.wind));
            if (p.habit==Habit::columnar) d=mul(d,450);
            if (l==Layer::shrub) d=std::max<I>(d,H*25/1000);
            p.stemMm=std::max<I>(d,H*12/1000);
            break;
        }
        case Stem::succulent: p.stemMm=p.habit==Habit::rosette ? mul(H,250) : mul(mul(H,l==Layer::canopy ? 110 : 700),sqrtP(G)); break;
        case Stem::herbaceous: p.stemMm=std::max<I>(H*15/1000,1); break;
        case Stem::flexible: p.stemMm=std::max<I>(H*3/1000,4); break;
    }

    // Leaves: big in wet shade, small in dry, cold, windy or bright places.
    const I moist=std::clamp<I>(sqrtP(wet),450,1300);
    const I windLeaf=divp(1000,cbrtP(f.wind));
    const I shadeLeaf=std::clamp<I>(divp(1000,sqrtP(std::clamp<I>(f.light,50,5000))),700,1600);
    const I warmLeaf=std::clamp<I>(1000+(T-15)*15,600,1300);
    const I size=mul(mul(mul(moist,windLeaf),shadeLeaf),warmLeaf);
    switch (p.leaf) {
        case Leaf::broad: p.leafMm=mul(l==Layer::ground ? 110 : 95,size); p.leafWidthMm=p.leafMm*55/100;
            p.leaves=l==Layer::ground ? 9 : 10; p.leafAngleMrad=l==Layer::ground ? 1350 : 700; break;
        case Leaf::needle: p.leafMm=mul(30,mul(moist,warmLeaf)); p.leafWidthMm=std::max<I>(p.leafMm/18,1); p.leaves=18; p.leafAngleMrad=900; break;
        case Leaf::frond:
            if (l==Layer::aquatic) { p.leafMm=mul(H,180); p.leafWidthMm=p.leafMm*12/100; p.leaves=14; p.leafAngleMrad=500; }
            else { p.leafMm=mul(H,230); p.leafWidthMm=p.leafMm*30/100; p.leaves=12; p.leafAngleMrad=1150; }
            break;
        case Leaf::spine: p.leafMm=std::max<I>(mul(35,divp(1000,moist)),5); p.leafWidthMm=std::max<I>(p.leafMm/20,1); p.leaves=0; p.leafAngleMrad=1500; break;
        case Leaf::fleshy: p.leafMm=mul(H,l==Layer::shrub ? 900 : 800); p.leafWidthMm=p.leafMm*20/100; p.leaves=l==Layer::shrub ? 22 : 16;
            p.leafAngleMrad=l==Layer::shrub ? 750 : 1000; break;
        case Leaf::blade: p.leafMm=mul(H,l==Layer::aquatic ? 950 : 1000); p.leafWidthMm=std::max<I>(mul(6,moist),2); p.leaves=l==Layer::aquatic ? 8 : 26;
            p.leafAngleMrad=mul(320,windLeaf)+120; break;
        case Leaf::scale: p.leafMm=std::max<I>(H*6/100,2); p.leafWidthMm=std::max<I>(p.leafMm/2,1); p.leaves=0; p.leafAngleMrad=0; break;
        case Leaf::trap: p.leafMm=mul(60,size); p.leafWidthMm=std::max<I>(p.leafMm*22/100,1); p.leaves=6; p.leafAngleMrad=1250; break;
        case Leaf::pitcher: p.leafMm=mul(80,size); p.leafWidthMm=std::max<I>(p.leafMm*25/100,1); p.leaves=5; p.leafAngleMrad=1200; break;
    }
    p.ribs=p.leaf==Leaf::spine;
    p.floats=l==Layer::aquatic && p.leaf==Leaf::frond;
    p.waxy=p.leaf==Leaf::spine || p.leaf==Leaf::fleshy || f.need>60;

    p.pigments=pigment::of(light(p.leaf,l,e));
    p.leafColor=pigment(p.leaf,l,f,p.pigments);
    p.autumnColor=p.pigments.autumn;
    p.chillColor=p.pigments.chill;
    const I dark=std::clamp<I>(1000-f.need*2,500,1000);
    switch (p.stem) {
        case Stem::woody: p.stemColor={mul(330,dark),mul(250,dark),mul(180,dark)}; break;
        case Stem::succulent: p.stemColor=p.leafColor; break;
        case Stem::herbaceous: p.stemColor={p.leafColor[0]*90/100,p.leafColor[1]*90/100,p.leafColor[2]*90/100}; break;
        case Stem::flexible: p.stemColor={p.leafColor[0]*80/100,p.leafColor[1]*80/100,p.leafColor[2]*80/100}; break;
    }
    // Flowers stand out from the foliage for pollinators: the leaf colour's complement, bright.
    {
        const I mx=std::max({p.leafColor[0],p.leafColor[1],p.leafColor[2]});
        for (int k=0;k<3;++k) p.accent[k]=std::clamp<I>((mx-p.leafColor[k])*1000/std::max<I>(mx,1)*85/100+120,5,1000);
    }
    return p;
}

inline std::vector<Plan> flora(const Environment& e) {
    std::vector<Plan> out;
    for (auto l:layers) out.push_back(design(l,e));
    return out;
}

// A short description built from the features, never from a reference label.
inline std::string describe(const Plan& p) {
    std::string s;
    switch (p.habit) {
        case Habit::branched: s=p.layer==Layer::shrub ? "branched woody bush" : "branched woody plant"; break;
        case Habit::columnar: s=p.stem==Stem::succulent ? "succulent column" : "unbranched woody column"; break;
        case Habit::rosette: s=p.stem==Stem::succulent ? "succulent rosette" : "leafy rosette"; break;
        case Habit::tuft: s="tuft"; break;
        case Habit::cushion: s="low cushion"; break;
        case Habit::frond: s="flexible stalk"; break;
    }
    switch (p.leaf) {
        case Leaf::broad: s+=", broad leaves"; break;
        case Leaf::needle: s+=", needle leaves"; break;
        case Leaf::frond: s+=p.layer==Layer::aquatic ? ", strap blades" : ", large divided leaves on top"; break;
        case Leaf::spine: s+=", ribbed, leaves reduced to spines"; break;
        case Leaf::fleshy: s+=", thick fleshy leaves"; break;
        case Leaf::blade: s+=" of narrow blades"; break;
        case Leaf::scale: s+=" of tiny scale leaves"; break;
        case Leaf::trap: s+=", leaves ending in toothed snap traps"; break;
        case Leaf::pitcher: s+=", leaves ending in lidded pitchers"; break;
    }
    if (p.floats) s+=", gas floats";
    if (p.waxy && p.leaf!=Leaf::spine && p.leaf!=Leaf::fleshy) s+=", waxy";
    return s;
}

// ---- JSON -------------------------------------------------------------------
using bodyplan::milli;
using bodyplan::num;
using bodyplan::rgbText;
// Where the pigments sit: antenna at the photon peak, core at the long end of
// the window, accessory at the short end, screen (autumn red), red edge; the
// air and usable light that placed them; the leaf's reflectance 400-1150 nm.
inline std::string pigmentText(const pigment::Result& r) {
    std::string o="{\"peakNm\":"+num(r.peakNm)+",\"coreNm\":"+num(r.coreNm)+",\"accessoryNm\":"+num(r.accessoryNm)+
        ",\"screenNm\":"+num(r.screenNm)+",\"redEdgeNm\":"+num(r.redEdgeNm)+",\"ozoneDu\":"+num(r.ozoneDu)+
        ",\"vapourMm\":"+num(r.vapourMm)+",\"usablePermille\":"+num(r.usablePermille)+",\"absorbPermille\":"+num(r.absorbPermille)+
        ",\"broadPermille\":"+num(r.broadPermille)+",\"reflectance\":[";
    for (std::size_t i=0;i<r.reflectance.size();++i) o+=(i ? "," : "")+num(r.reflectance[i]);
    return o+"]}";
}

inline std::string json(const Plan& p) {
    std::string o="{\"layer\":\""+std::string(name(p.layer))+"\",\"viable\":"+(p.viable ? "true" : "false")+
        ",\"description\":\""+describe(p)+"\""+
        ",\"habit\":\""+name(p.habit)+"\",\"stem\":\""+name(p.stem)+"\",\"leaf\":\""+name(p.leaf)+"\""+
        ",\"heightMm\":"+num(p.heightMm)+",\"crownMm\":"+num(p.crownMm)+",\"stemMm\":"+num(p.stemMm)+
        ",\"stems\":"+num(p.stems)+",\"branchAngleMrad\":"+num(p.branchAngleMrad)+
        ",\"leafMm\":"+num(p.leafMm)+",\"leafWidthMm\":"+num(p.leafWidthMm)+",\"leafAngleMrad\":"+num(p.leafAngleMrad)+
        ",\"leaves\":"+num(p.leaves)+",\"coverPermille\":"+num(p.coverPermille)+
        ",\"ribs\":"+(p.ribs ? "true" : "false")+",\"floats\":"+(p.floats ? "true" : "false")+
        ",\"waxy\":"+(p.waxy ? "true" : "false")+
        ",\"leafColor\":"+rgbText(p.leafColor)+",\"stemColor\":"+rgbText(p.stemColor)+",\"accent\":"+rgbText(p.accent)+
        ",\"autumnColor\":"+rgbText(p.autumnColor)+",\"chillColor\":"+rgbText(p.chillColor)+
        ",\"pigments\":"+pigmentText(p.pigments)+
        ",\"options\":[";
    for (std::size_t i=0;i<p.options.size();++i) {
        const auto& x=p.options[i];
        if (i) o+=",";
        o+="{\"habit\":\""+std::string(name(x.habit))+"\",\"stem\":\""+name(x.stem)+"\",\"leaf\":\""+name(x.leaf)+
           "\",\"cost\":"+num(x.cost)+"}";
    }
    return o+"]}";
}

// ---- morphospace/1 ----------------------------------------------------------
// The plan as a plant trait vector (morphospace/plants.py): stems, branch orders and leaves.
// Carnivorous organs at the leaf tips (morphospace kinds trap and pitcher).
inline std::string organs(const Plan& p) {
    if (p.leaf!=Leaf::trap && p.leaf!=Leaf::pitcher) return "";
    std::array<I,3> c{};
    for (int k=0;k<3;++k) c[k]=std::clamp<I>(p.leafColor[k]+(std::array<I,3>{700,120,90}[k]-p.leafColor[k])*55/100,5,1000);
    const I leaf=std::max<I>(p.leafMm,1);
    const bool trap=p.leaf==Leaf::trap;
    // A trap is two lobes 0.3 leaf long; a pitcher a vase 1.6 leaf tall.
    const I length=trap ? leaf*30/100 : leaf*160/100, width=trap ? leaf*38/100 : leaf*50/100;
    const I depth=std::max<I>(trap ? leaf*6/100 : leaf*4/100,1);
    return std::string(",\"appendages\":[{\"kind\":\"")+(trap ? "trap" : "pitcher")+"\",\"layout\":\"single\""+
        ",\"count\":"+num(p.leaves)+",\"length\":"+milli(std::max<I>(length,1))+",\"width\":"+milli(std::max<I>(width,1))+
        ",\"depth\":"+milli(depth)+",\"segments\":"+(trap ? "4" : "6")+
        ",\"pitch\":"+(trap ? "0.950" : "0.150")+",\"bend\":"+(trap ? "0.700" : "-0.200")+
        ",\"digits\":"+(trap ? "5" : "0")+",\"color\":"+rgbText(c)+"}]";
}

inline std::string vector(const Plan& p) {
    const I H=std::max<I>(p.heightMm,1);
    I axes=1, orders=0, branches=0, leaves=p.leaves, divisions=0, ribs=0, segments=8;
    I length=H, spread=0, branchStart=300, branchScale=550, branchAngle=p.branchAngleMrad;
    I leafLen=p.leafMm, leafAngle=p.leafAngleMrad, leafBend=300, bend=0, taper=350;
    const char* cover="bark";
    switch (p.habit) {
        case Habit::branched:
            axes=p.stems; spread=p.stems>1 ? 450 : 0;
            orders=p.layer==Layer::shrub ? 1 : 2;
            branches=p.leaf==Leaf::needle ? 9 : 5;
            branchStart=p.leaf==Leaf::needle ? 150 : p.layer==Layer::shrub ? 200 : 380;
            branchScale=p.leaf==Leaf::needle ? 330 : 560;
            break;
        case Habit::columnar:
            if (p.leaf==Leaf::frond) { branchStart=880; divisions=12; leafBend=900; taper=700; }
            else { orders=1; branches=p.layer==Layer::canopy ? 3 : 0; branchStart=450; branchScale=380; ribs=12; taper=850; cover="smooth"; }
            break;
        case Habit::rosette: length=std::max<I>(H/8,5); branchStart=0; cover=p.stem==Stem::succulent ? "smooth" : "leaf"; break;
        case Habit::tuft: length=std::max<I>(H/12,3); branchStart=0; leafBend=500; cover="leaf"; break;
        case Habit::cushion: axes=24; spread=1350; length=H; taper=600; segments=3; cover="leaf"; break;
        case Habit::frond: axes=p.stems; spread=250; bend=350; branchStart=150; segments=12; cover="leaf"; leafBend=200; break;
    }
    const I width=std::max<I>(p.stemMm,1);
    return std::string("{\"version\":\"morphospace/1\",\"plant\":1,\"symmetry\":\"radial\"")+
        ",\"segments\":"+num(segments)+",\"length\":"+milli(length)+",\"width\":"+milli(width)+",\"depth\":"+milli(width)+
        ",\"tilt\":0,\"bend\":"+milli(bend)+",\"taper\":"+milli(taper)+",\"cover\":\""+cover+"\""+
        ",\"ribs\":"+num(ribs)+",\"color\":"+rgbText(p.stemColor)+",\"accent\":"+rgbText(p.accent)+
        ",\"axes\":"+num(axes)+",\"spread\":"+milli(spread)+",\"orders\":"+num(orders)+",\"branches\":"+num(branches)+
        ",\"branchStart\":"+milli(branchStart)+",\"branchAngle\":"+milli(std::clamp<I>(branchAngle,0,3141))+
        ",\"branchScale\":"+milli(branchScale)+",\"leaves\":"+num(std::min<I>(leaves,128))+
        ",\"leafLength\":"+milli(std::max<I>(leafLen,1))+",\"leafWidth\":"+milli(std::max<I>(p.leafWidthMm,1))+
        ",\"leafAngle\":"+milli(leafAngle)+",\"leafBend\":"+milli(leafBend)+",\"leafDivisions\":"+num(divisions)+
        ",\"leafColor\":"+rgbText(p.leafColor)+",\"variation\":0.100"+organs(p)+"}";
}
} // namespace aiverse::genesis::plantplan
