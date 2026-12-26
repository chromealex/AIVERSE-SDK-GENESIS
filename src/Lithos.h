#pragma once
// GENESIS, what a planet is made of: from the make-up of its star and its weight, size and light to the elements of its rock, the kinds of rock at its surface, its soil, ores, clay,
// salts and glass. The one ground for whoever asks what lies there: colours of the land (Mineral.h, Surface.h), metals (Metals.h), walls (LithosStuff.h), bones and shells. docs/lithos.md.
//
//   lithos::Body b; b.massEarth=.107; b.radiusEarth=.532; b.flux=.43; ...      // the defaults are the Earth's
//   const auto p=lithos::planet({},b);                                         // {}: a star like the Sun
//   p.basalt[Fe], p.crust[Si]   % of weight as oxides; p.mantle; p.core; p.soil; p.why
//
// The way of it, each step with what it leans on:
//   star      elements in the Sun's proportions [Asplund et al. 2009], more or fewer metals; older stars poor in iron have more magnesium and silicon for it
//   dust      what boils off below 1391 K is missing in rock: log f = 3.676 log T - 11.556 [Wang, Lineweaver, Ireland 2019], T: where half of an element has condensed [Lodders 2003]
//   oxygen    how much iron stayed in the rock as oxide: less near the star, more far from it
//   core      the density says how much iron sank [Zeng et al. 2016 above the Earth's mass]; it took nickel, copper, phosphorus and sulphur with it, the more the less oxygen there was
//   crust     a tenth of the rock melts and rises as basalt. On a small dry body feldspar floats up on the first sea of melt. With water basalt melts again and gives granite
//   soil      rain takes sodium, lime and magnesium out of rock and leaves clay and rust; a sea with carbon dioxide lays down limestone, a drying one leaves salts
//
// Checked in tests/Lithos.cpp against rock of the Earth, Mars, Venus, the Moon and Mercury. No engine, no files, no chance but starOf() and born(); DetMath only, so all machines agree.
#include "DetMath.h"
#include "ExoplanetInterior.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>

namespace aiverse::genesis::lithos {

enum Element : int { Si, Ti, Al, Cr, Fe, Mn, Mg, Ca, Na, K, P, S, Cl, Ni, Cu, Zn, kElements };
inline constexpr int kOxides=S;       // the first of them are counted as oxides, % of weight; S, Cl, Ni, Cu, Zn as such, in ppm
inline constexpr std::array<const char*,kElements> kNames{"SiO2","TiO2","Al2O3","Cr2O3","FeO","MnO","MgO","CaO","Na2O","K2O","P2O5","S","Cl","Ni","Cu","Zn"};
using Rock=std::array<double,kElements>;

/// dex: how many there are in the Sun, log, hydrogen 12; mass; oxide: weight of the oxide over that of the element; halfK: half of it has condensed; alpha: goes with magnesium in old stars;
/// likes, needs: how gladly it goes with iron at the Earth's oxygen (its share in metal over that in rock) and how fast that falls when there is more oxygen; melt, granite: what stays behind
/// when rock melts to basalt, basalt to granite (share in the rest over that in the melt).
struct Known { double dex, mass, oxide, halfK, alpha, likes, needs, melt, granite; };
// GIVEN(lithos-likes): likes, melt and granite are read off the Earth's own rock (mantle, ocean floor, upper crust), rounded; they stand for the pressure and heat of its core and melts. By a reckoning of melts under each planet's own pressure.
inline constexpr std::array<Known,kElements> kKnown{{
    /*Si*/{7.51,28.086,2.1393,1310,1,0,0,1,1},      /*Ti*/{4.95,47.867,1.6683,1582,.7,0,0,.03,2.6},   /*Al*/{6.45,26.982,1.8895,1653,.5,0,0,.20,1.05},  /*Cr*/{5.64,51.996,1.4616,1296,0,1.7,1,8,8},
    /*Fe*/{7.50,55.845,1.2865,1334,0,0,0,.80,2.1},  /*Mn*/{5.43,54.938,1.2912,1158,0,2,1,.8,1.8},      /*Mg*/{7.60,24.305,1.6583,1336,1,0,0,5.5,3.2},    /*Ca*/{6.34,40.078,1.3992,1517,.6,0,0,.22,3.6},
    /*Na*/{6.24,22.990,1.3480,958,0,0,0,.03,.85},   /*K*/ {5.03,39.098,1.2046,1006,.3,0,0,.003,0},     /*P*/ {5.41,30.974,2.2914,1229,.3,30,2.5,.02,1.2},  /*S*/ {7.12,32.06,1,664,.7,63,.5,.15,2},
    /*Cl*/{5.50,35.45,1,472,0,0,0,.003,.5},         /*Ni*/{6.22,58.693,1,1353,0,26,1,10,5},             /*Cu*/{4.19,63.546,1,1037,0,4,.5,.3,3},            /*Zn*/{4.56,65.38,1,726,0,0,0,.6,1.3}}};

/// metals: log of its iron against the Sun's; alpha: of magnesium and silicon over iron; 9: not measured, then as the stars about us have it.
struct Star { double metals=0, alpha=9; };
struct Body {
    double massEarth=1, radiusEarth=1;      // radius 0: not known, or the body is wrapped in water or gas
    double flux=1;                          // light of its star, the Earth 1
    double formed=0;                        // the light where most of its rock came from; 0: where it is now
    double heat=1, ageGyr=4.57;             // heat: what comes up from its depths, the Earth 1
    double warmC=15, rainMm=900, seaShare=.71, airPa=101325, oxygenPa=21000, carbonPa=40;
    bool liquidWater=true;
};
/// Minerals of a fresh rock, shares of weight.
enum Grain : int { Quartz, Orthoclase, Albite, Anorthite, Pyroxene, Olivine, Ilmenite, Apatite, kGrains };
inline constexpr std::array<const char*,kGrains> kGrainNames{"quartz","orthoclase","albite","anorthite","pyroxene","olivine","ilmenite","apatite"};
using Grains=std::array<double,kGrains>;

struct Soil {
    double worn=0;                          // share of the rock that rain has turned into something else
    double clay=0, quartz=0, rust=0, lime=0, salt=0, sulfate=0;       // shares of weight of the loose ground; lime and salts: where they gather, 0..1 of what the Earth has
    Rock of{};                              // what it is made of
};
struct Planet {
    double core=.325, oxidised=.0805;       // core: share of the mass; oxidised: iron oxide in the mantle, share of weight
    double starCore=.29;                    // the core it would have if it had kept all the iron of its star
    Rock mantle{}, basalt{}, granite{}, crust{};
    double felsic=0, floats=0, graphite=0;  // shares of the crust: granite; feldspar that floated up; black carbon where there was no oxygen for it
    bool lostIron=false, lostRock=false;    // against its star
    Soil soil{};
    std::string why;
};

namespace detail {
inline double ramp(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
inline double power(double x, double y) { return x>0 ? dmath::exp(y*dmath::log(x)) : 0; }
/// About a normal number out of a seed: the sum of twelve even ones.
inline double lot(std::uint64_t seed, std::uint64_t k) { double o=-6; for (std::uint64_t i=1;i<=12;++i) { std::uint64_t z=seed+(k*16+i)*0x9e3779b97f4a7c15ull; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; o+=double((z^z>>31)>>11)*0x1p-53; } return o; }
inline constexpr double kLn10=2.302585092994046;
/// The rest up to a hundred is silica: rock is little else than oxides.
inline void close(Rock& r) { double sum=0; for (int i=0;i<kOxides;++i) if (i!=Si) sum+=r[std::size_t(i)]; for (int i=S;i<kElements;++i) sum+=r[std::size_t(i)]*1e-4; r[Si]=std::max(100-sum,30.); if (sum>70) for (int i=0;i<kOxides;++i) if (i!=Si) r[std::size_t(i)]*=70/sum; }
inline Rock mix(const Rock& a, const Rock& b, double t) { Rock o{}; for (std::size_t i=0;i<o.size();++i) o[i]=a[i]*(1-t)+b[i]*t; return o; }
/// Density of the body if its own weight did not squeeze it, kg/m3; 0: it is not bare rock.
inline double loose(double M, double R) {
    if (!(M>0) || !(R>0)) return 0; if (M<=1) return 5514*M/(R*R*R)/(1+.36*power(M,.86));
    namespace in=exoplanet::interior; if (M>32 || R>in::radius(M,0,0)) return 0; double lo=0, hi=1; for (int i=0;i<40;++i) { const double c=.5*(lo+hi); (in::radius(M,c,0)>R ? lo : hi)=c; } return 1/((1-lo)/3335+lo/7200);
}
}

/// Weight of every element beside one of magnesium, in the dust round the star after the heat took its share. flux: of the place where the planet was put together.
inline Rock dust(const Star& s, double flux, bool struck=false) {
    using namespace detail; const double alpha=s.alpha<8 ? s.alpha : std::clamp(-.2*s.metals,-.05,.3); Rock o{};
    // GIVEN(lithos-heat): how much more boils off nearer the star: as the square root of its light; read off sodium on Mars. By the heat of the disk when dust came together.
    for (int i=0;i<kElements;++i) { const auto& k=kKnown[std::size_t(i)]; const double dry=dmath::exp(kLn10*-11.556)*power(k.halfK,3.676);
        double left=k.halfK>1290 ? 1 : std::min(1.,dry/std::sqrt(std::clamp(flux,.05,20.)));
        // GIVEN(lithos-struck): rubble of a great blow lost four fifths of what boils below 1100 K; read off potassium on the Moon.
        if (struck && k.halfK<1100) left*=.2;
        o[std::size_t(i)]=dmath::exp(kLn10*(k.dex-kKnown[Mg].dex+(k.alpha-1)*alpha))*k.mass/kKnown[Mg].mass*left; }
    return o;
}
/// Rock of a planet above its core. core: share of its mass; feo: iron oxide in it, share of weight.
inline Rock mantle(const Rock& dust, double core, double feo, double mass) {
    using namespace detail; Rock o{}; const double metal=core/(1-core), oxygen=feo/.0805; double sum=0; Rock left=dust;
    // Under the weight of a large planet some silicon goes into the iron, six parts in a hundred of the Earth's core.
    for (int i=0;i<kElements;++i) { const auto& k=kKnown[std::size_t(i)]; if (k.likes>0) left[std::size_t(i)]/=1+k.likes*power(oxygen,-k.needs)*metal; }
    for (int i=0;i<kOxides;++i) if (i!=Fe) sum+=left[std::size_t(i)]*kKnown[std::size_t(i)].oxide; const double sunk=.06*ramp(.05,1,mass)*metal*sum/(1-feo); left[Si]=std::max(left[Si]-sunk,.7*left[Si]);
    sum=0; for (int i=0;i<kOxides;++i) if (i!=Fe) sum+=left[std::size_t(i)]*kKnown[std::size_t(i)].oxide;
    for (int i=0;i<kElements;++i) o[std::size_t(i)]=i==Fe ? 100*feo : left[std::size_t(i)]*kKnown[std::size_t(i)].oxide/sum*(1-feo)*(i<kOxides ? 100 : 1e6); return o;
}
/// Share `much` of a rock melts; granite: the rock is basalt and the melt granite.
inline Rock melt(const Rock& from, double much, bool granite=false) { Rock o{}; for (int i=0;i<kElements;++i) { const auto& k=kKnown[std::size_t(i)]; const double stays=granite ? k.granite : k.melt; o[std::size_t(i)]=from[std::size_t(i)]/(stays+much*(1-stays)); } detail::close(o); return o; }

/// The minerals a melt of that make-up sets into, after the norm of Cross, Iddings, Pirsson and Washington, without its rare ones.
inline Grains grains(const Rock& r) {
    const auto mol=[&](Element e, double m) { return r[std::size_t(e)]/m; }; Grains g{}; double si=mol(Si,60.084), al=mol(Al,101.961), fe=mol(Fe,71.844)+mol(Mn,70.937), mg=mol(Mg,40.304), ca=mol(Ca,56.077); const double na=mol(Na,61.979), k=mol(K,94.196), ti=mol(Ti,79.866), p=mol(P,141.945);
    g[Apatite]=p*336.2; ca=std::max(0.,ca-p*10/3); const double il=std::min(ti,fe); g[Ilmenite]=il*151.7; fe-=il;
    const double o=std::min(k,al); g[Orthoclase]=o*556.7; al-=o; si-=6*o; const double ab=std::min(na,al); g[Albite]=ab*524.4; al-=ab; si-=6*ab; const double an=std::min(ca,al); g[Anorthite]=an*278.2; al-=an; ca-=an; si-=2*an;
    const double di=ca, dark=fe+mg, part=dark>0 ? fe/dark : 0, hy=std::max(0.,dark-di); g[Pyroxene]=di*(216.55+31.54*part); si-=2*di;      // what is left of iron and magnesium: pyroxene while there is silica for it, olivine below that
    const double ol=std::clamp(2*(hy-std::max(si,0.)),0.,hy); g[Olivine]=ol*(70.35+31.54*part); g[Pyroxene]+=(hy-ol)*(100.39+31.54*part); si-=hy-ol/2; g[Quartz]=std::max(0.,si)*60.084;
    double all=0; for (double v:g) all+=v; for (double& v:g) v/=std::max(all,1e-9); return g;
}
/// Its name among rocks.
inline const char* named(const Rock& r) { const auto g=grains(r); if (g[Anorthite]+g[Albite]>.7 && r[Si]<55 && r[Al]>22) return "anorthosite"; return r[Si]>=68 ? "granite" : r[Si]>=57 ? "andesite" : r[Mg]>18 ? "komatiite" : r[Si]>=52 ? "basaltic andesite" : r[Si]>=43 ? "basalt" : "picrite"; }

/// K, at which it runs like honey and can be shaped as glass: chains of silica, cut by alkalis and lime; alumina heals the cuts. An estimate through quartz glass, window glass, basalt and rhyolite, good to 100 K.
inline double flowsK(const Rock& r) {
    const auto mol=[&](Element e, double m) { return r[std::size_t(e)]/m; }; const double al=2*mol(Al,101.961), alkali=2*(mol(Na,61.979)+mol(K,94.196)), nets=mol(Si,60.084)+al, cuts=std::max(0.,alkali+2*(mol(Ca,56.077)+mol(Mg,40.304)+mol(Fe,71.844)+mol(Mn,70.937))-al); return 1350+1250*dmath::exp(-2.3*cuts/nets-6*alkali/nets-1.8*al/nets);
}

inline Planet planet(const Star& star, const Body& b) {
    using namespace detail; Planet p; const double flux=std::clamp(b.formed>0 ? b.formed : b.flux,.01,1000.);
    // GIVEN(lithos-oxygen): iron oxide in the rock against the light of the star, through the Earth (8.05 %) and Mars (14.7 %); not used and near it: Mercury and Vesta. A planet that has wandered since keeps what it was born with, and the model does not know that. By the water and heat of the disk.
    const double feo=std::clamp(.0805*power(flux,-.72),.004,.28); p.oxidised=feo;
    Rock d=dust(star,flux); const double rock=3230+1300*feo;       // uncompressed, kg/m3
    { double sum=0; for (int i=0;i<kOxides;++i) if (i!=Fe) sum+=d[std::size_t(i)]*kKnown[std::size_t(i)].oxide; const double q=std::max(.02,d[Fe]/sum*(1-feo)-feo/kKnown[Fe].oxide)/.85; p.starCore=q/(1+q); }      // iron is 85 parts in a hundred of a core
    const double loose=detail::loose(b.massEarth,b.radiusEarth); const bool told=loose>.93*3230; p.core=told ? std::clamp((1/rock-1/loose)/(1/rock-1/7200.),.01,.9) : p.starCore;
    p.why=told ? "core from the density" : "core from the iron of the star: the density says nothing about the rock";
    p.lostIron=told && p.core<.35*p.starCore; p.lostRock=told && p.core>1.7*p.starCore; if (p.lostIron) { d=dust(star,flux,true); p.why+=", far less iron than its star has: rubble of another planet's rock"; } if (p.lostRock) p.why+=", far more iron than its star has: much of its rock was lost";
    p.mantle=lithos::mantle(d,p.lostIron ? p.starCore : p.core,feo,p.lostIron ? 1 : b.massEarth);      // what goes with iron went down in the planet the rubble came from
    // GIVEN(lithos-melt): a tenth of the rock melts on the Earth, more on a hotter planet, as the fourth root of its heat. By the heat of its mantle.
    p.basalt=melt(p.mantle,.10*power(std::clamp(b.heat,.02,30.),.25)); p.crust=p.basalt;
    // GIVEN(lithos-floats): two thirds of the upper crust of the Moon is that feldspar. Feldspar is made only under less than 1 GPa. On a small body that is a large part of the first sea of melt; what was made there swam up. Water keeps it from being made.
    if (told) { const double R=6.371e6*b.radiusEarth, g=9.81*b.massEarth/(b.radiusEarth*b.radiusEarth), deep=std::min(1.,1e9/(3300*g)/R), part=1-(1-deep)*(1-deep)*(1-deep); p.floats=b.liquidWater ? 0 : .65*ramp(.12,.25,part); }
    if (p.floats>0) { Rock an{}; an[Al]=35.3; an[Ca]=19; an[Na]=std::min(.6,p.basalt[Na]*.4); an[Fe]=.3; close(an); p.crust=mix(p.basalt,an,p.floats); p.why+=", feldspar floated up on the first sea of melt"; }
    // As Mineral.h: no water, no granites [Campbell, Taylor 1983].
    if (b.liquidWater && b.ageGyr>=1) { p.felsic=.6; p.granite=melt(p.basalt,.10,true); p.crust=mix(p.basalt,p.granite,p.felsic); p.why+=", water melted basalt again into granite"; }
    // GIVEN(lithos-carbon): where hardly any iron is oxidised carbon is not either and swims up as graphite, four parts in a hundred, the most that was seen on Mercury.
    p.graphite=.04*ramp(.035,.02,feo); if (p.graphite>.002) p.why+=", black with graphite";
    auto& s=p.soil; const auto g=grains(p.crust); if (b.liquidWater) {
        // The law of Mineral.h: rain R gives R/(R+400 mm), scaled by warmth.
        const double rain=std::max(b.rainMm,0.); s.worn=std::clamp(rain/(rain+400)*std::clamp(b.warmC+10,0.,40.)/30,0.,.85); }
    else if (b.airPa>=100 && b.seaShare>0) s.worn=.1;
    // Water takes away salts first, silica last; iron only where there is no oxygen to rust it.
    const bool rusts=b.oxygenPa>=200; Rock left=p.crust; const auto goes=[&](Element e, double share) { left[std::size_t(e)]*=1-share*s.worn; }; if (b.liquidWater) { goes(Na,.95); goes(Ca,.95); goes(Mg,.8); goes(K,.6); goes(Si,.25+.35*ramp(18,28,b.warmC)*ramp(900,2000,b.rainMm)); goes(P,.3); goes(Cl,1); goes(S,.6); if (!rusts) goes(Fe,.5); }
    double sum=0; for (int i=0;i<kElements;++i) sum+=left[std::size_t(i)]*(i<kOxides ? 1 : 1e-4); for (double& v:left) v*=100/sum; s.of=left;
    const double soft=1-g[Quartz]; s.quartz=g[Quartz]; s.clay=soft*s.worn*(1-p.crust[Fe]/100); s.rust=rusts ? p.crust[Fe]/100*1.11*s.worn : !b.liquidWater && b.airPa>=100 ? p.crust[Fe]/100*.3 : 0;
    // Carbon dioxide and lime out of the rock meet in a sea; more of the gas makes it sour, but over ages the rock pays that back. 6: per cent of lime in the crust of the Earth.
    if (b.liquidWater && b.seaShare>.01 && b.carbonPa>1) s.lime=std::min(2.,p.crust[Ca]/6)*ramp(0,.3,s.worn);
    if (b.seaShare>.005 && b.airPa>=100) { const double dries=b.liquidWater ? .15+.85*ramp(1200,200,b.rainMm) : 1; s.salt=dries*std::min(2.,p.mantle[Cl]/30); s.sulfate=dries; }
    return p;
}
/// For a planet nobody has measured: its star and the place its rock came from, by lot. The same seed, the same planet; those that share a star share `star` and differ in `seed`.
// GIVEN(lithos-lot): stars about us have as much iron as the Sun, give or take 1.6 times; planets gather rock from places with half to twice their light, as growth out of small bodies stirs them. By the place in the galaxy and a reckoning of that growth.
inline Star starOf(std::uint64_t star) { Star s; s.metals=std::clamp(-.03+.2*detail::lot(star,1),-.6,.45); return s; }
inline Body born(Body b, std::uint64_t seed) { b.formed=b.flux*detail::power(2,std::clamp(detail::lot(seed,2),-2.,2.)); return b; }
/// The Earth as this model has it: what others are measured against.
inline const Planet& earth() { static const Planet p=planet({},{}); return p; }

/// How easily what lives comes by an element out of the ground, the Earth 1: crust over the Earth's crust. For bones and shells (Ca, P, Si), blood and dyes (Fe, Cu, Mn).
inline double have(const Planet& p, Element e) { return p.crust[std::size_t(e)]/std::max(earth().crust[std::size_t(e)],1e-9); }

/// What the colour of the land asks for (Mineral.h, Input), in thousandths.
template<class Input> inline void tint(const Planet& p, Input& in) {
    const auto whole=[](double v) { return decltype(in.iron)(v+.5); }; in.iron=whole(1000*std::clamp(p.basalt[Fe]/earth().basalt[Fe],0.,2.5)); in.feldspar=whole(1000*p.floats); in.graphite=whole(1000*p.graphite);
}
} // namespace aiverse::genesis::lithos
