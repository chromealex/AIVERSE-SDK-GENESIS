#pragma once
// GENESIS, the food of a planet as a people would find it: what its own plants give in each of its places, what its own grazers and hunters weigh, whether a tame one of them could carry a rider,
// what sown ground (Fare.h) and herds would give there. Society.h then says how they live on it. Nothing here is counted on the Earth but the few shares marked GIVEN, which are the same on every planet.
//
//   const auto all=larder::places(environment,years); const auto h=larder::home(all,who);      // h.ground, h.living: where most of them can live, and how
//
// Places and plants: Descent.h; the beasts: the bodies that cost least there, BodyPlan.h; riding: Mount.h; fields and herds: Fare.h. No engine, no files; the same numbers for the same planet.
#include "Biome.h"
#include "Choice.h"
#include "Descent.h"
#include "Fare.h"
#include "Mount.h"
#include "Society.h"
#include <vector>

namespace aiverse::genesis::larder {
/// Those who eat grass and those who eat them, kg; 0: there are none.
struct Beasts { double grazerKg=0, hunterKg=0; bool warm=true; mount::Body grazer{}; };
inline Beasts beasts(const bodyplan::Environment& e) {
    Beasts b; for (const auto n:{bodyplan::Niche::grazer,bodyplan::Niche::predator}) { const auto p=bodyplan::design(n,e); if (!p.viable) continue; if (p.niche==bodyplan::Niche::grazer) { b.grazerKg=double(p.massMg)*1e-6; b.warm=p.thermo==bodyplan::Thermo::endotherm; b.grazer=mount::body(p,e.gravity_mg); } if (p.niche==bodyplan::Niche::predator) b.hunterKg=double(p.massMg)*1e-6; } return b;
}
/// How many kinds share the same food. Each gets about as much as the next, whatever its size (Damuth 1981), so one gets one part of as many as there are.
/// Two of the same food live side by side when one weighs some 2.2 times the other (Hutchinson 1959: 1.3 in length), so their number is how many such steps lie between the smallest and the largest who can live on it here.
// GIVEN(least-eater): who lives on leaves needs a gut of 2 kg of body, a cold one half a kilogram; who hunts grazers 5 kg; an ant of a milligram lives on seeds. GIVEN(largest): a walker on land up to 10 t at our weight, and with the cube of it less where all weighs more, for a bone carries by its section; a hunter a tenth of that (Carbone 2007).
// GIVEN(sorts): seeds, fruit and roots are three sorts of food; trees make a second floor to eat on, and where there are nights a second shift eats seeds, for a find is gone when it is eaten. Leaves are eaten by day and night by the same ones.
struct Kinds { double hand=170, leaf=11, game=7; };      // hand: without trees; with them up to twice as many
inline double steps(double least, double most) { return std::max(1.,barter::ln(std::max(most/least,1.))/barter::ln(2.2)); }
inline Kinds kinds(const bodyplan::Environment& e, bool warm) { const double g=std::max(double(e.gravity_mg)/1000,.05), most=std::min(1e4/(g*g*g),1e5); return {steps(1e-6,most*.5)*3*(e.locked ? 1 : 2),steps(warm ? 2 : .5,most),steps(5,most*.1)}; }
inline double floors(double rainMm) { return 1+society::ramp(250,900,rainMm); }
// GIVEN(flesh): half of what a grazer eats goes into its blood, and of that a warm body makes a fiftieth into flesh, a cold one a fifth (Humphreys 1979).
inline constexpr double kKept=.5, kWarm=.02, kCold=.2;
// GIVEN(tame): half of the grass can be bitten off and grows again, and of that a kept herd gets half, the wild ones the rest; what suckles its young gives as much again in milk as in flesh.
inline constexpr double kTame=.25;
// GIVEN(bred): of the grazers the large kinds weigh twice the usual one, and a tame beast is bred to four times that within some thousands of years; it works a third of a day.
inline constexpr std::int64_t kBredMass=std::int64_t(society::kGrown*1000), kBredLength=2000; inline constexpr double kWorks=8*3600;

/// Days of work a year of bare hands for each who is fed. What has to be turned over and reaped grows as the harvest of a square metre shrinks, and the seed has to be left over from it.
// GIVEN(thirst): of the rain of a year 110 mm go off without having been through a plant (French and Schultz 1984), at 650 mm there is enough; of ten years one is so dry that rain a third and more below the usual falls where it is dry, and who sows has to live through that one too.
// GIVEN(toil): the ground is turned once a year, a spade deep as in Fare.h; to weed, to reap and to thresh is as much again. 150 kg of seed for a hectare. One who works two hundred and fifty days feeds himself and half another.
inline constexpr double kDry=.11, kEnough=.65, kSeedJ=.22e6, kToilDays=165;
inline double rarely(double rainMm) { return rainMm*(1-1.28*.2*std::sqrt(900/std::max(rainMm,50.))); }      // the rain of the driest year of ten
inline double toils(double rainMm, double flux, double cloud, double living, double hand) {
    const double wet=std::clamp((rainMm/1000-kDry)/(kEnough-kDry),0.,1.), gives=1361*flux/4*(1-.6*cloud)*fare::kLeaf*3.156e7*fare::eaten(living)*wet-kSeedJ; if (gives<=0) return 1e9; return 110*3.156e7/gives*.15*2e5*2/(fare::kYearHand/365)/std::max(hand,1.);
}
/// Days a beast of so many kg goes without a drink. A larger one holds more for what it loses, and the hotter it is the more it loses; where most of the year is dry only those are left who bear to lose twice as much.
// GIVEN(drink): of its weight a beast of 200 kg loses a twentieth in a day at 25 degrees, half of that at 15; an eighth it can bear to lose, a quarter where it is dry (horse against ass and camel, Schmidt-Nielsen 1964). It grazes twenty kilometres a day. Open water or a well on five thousand square kilometres at 100 mm of rain, four times as many at twice the rain.
inline double thirsts(double kg, double warmC, double rainMm) { return (.125+.125*society::ramp(500,150,rainMm))/(.05*barter::pow(200/std::max(kg,1.),.25)*barter::pow(2,(warmC-25)/10)); }
inline double watered(double days, double rainMm) { const double r=days*20/2, wells=rainMm*rainMm/1e4/5000; return std::min(1.,3.1416*r*r*wells); }      // share of the grass that lies near enough to a drink
/// Fills in what tame beasts and sown ground give; what grows wild is there already. grass: W/m2 of it.
struct Tamer { double ride=0, pack=0, ridden=0; Beasts beasts; Kinds kinds; bodyplan::Environment env; double riderKg=65; };
inline Tamer tamer(const bodyplan::Environment& e, double riderKg, double legM) {
    Tamer t; t.beasts=beasts(e); t.kinds=kinds(e,t.beasts.warm); t.env=e; t.riderKg=riderKg; if (t.beasts.grazerKg<=0) return t; mount::Use u; u.gravityMg=e.gravity_mg; u.massPermille=kBredMass; u.lengthPermille=kBredLength; u.riderMg=std::int64_t(riderKg*1e6); u.riderLegMm=std::int64_t(legM*1000); u.loadMg=u.riderMg; const auto c=mount::capacity(t.beasts.grazer,u);
    if (c.rideable) for (std::int64_t k=1000;k<=kBredMass && t.ridden<=0;k+=250) { auto y=u; y.massPermille=k; y.lengthPermille=std::int64_t(1000*barter::pow(double(k)/1000,1./3)+.5); if (mount::capacity(t.beasts.grazer,y).rideable) t.ridden=double(k)/1000; }
    if (c.rideable) t.ride=double(c.walkMmS)*1e-6*kWorks*1.6; t.pack=std::max(0.,double(c.comfortMg)*1e-6-(c.rideable ? riderKg : 0)); return t;      // walks and trots by turns
}
/// W/m2 of seeds and fruit, leaves and grass on land with that rain and warmth.
inline void feeds(society::Ground& g, const Tamer& t, double seedsW, double leavesW, double grassW, double living, double hand=1) {
    constexpr double kDay=.0864*1e6; const auto& b=t.beasts; const auto& e=t.env;      // W/m2 into MJ on a square kilometre in a day
    const double green=grassW+leavesW; g.handMJ=seedsW*kDay/(t.kinds.hand*floors(g.rainMm)); g.leafMJ=green*kDay/t.kinds.leaf; g.gameMJ=b.grazerKg>0 ? green*kDay*watered(thirsts(b.grazerKg,g.meanC,g.rainMm),g.rainMm)*kKept*(b.warm ? kWarm : kCold)/t.kinds.game : 0; g.preyKg=std::max(b.grazerKg,1e-3); g.foeKg=std::max(b.hunterKg,1e-3); g.foes=b.hunterKg>0 ? 1 : .1; g.rideKm=t.ride; g.packKg=t.pack; g.ridden=t.ridden; g.airPa=double(e.pressure_Pa); g.airKg=g.airPa*double(e.molar_mg)*1e-6/(8.314*(g.meanC+273.15));
    nation::Ground soil; soil.gravityG=double(e.gravity_mg)/1000; soil.warmC=g.meanC; soil.rainMm=g.rainMm; soil.flux=double(e.light_permille)/1000; soil.airPa=double(e.pressure_Pa); soil.oxygenPermille=double(e.oxygen_permille); soil.sea=double(e.ocean_permille)/1000; soil.grass=1; soil.of();
    // Craftwork.h spreads the rain of a whole planet over its lands; here it is known what falls.
    { using S=nation::Ground; const double usual=S::spread(200,700,900); soil.grow*=S::ramp(200,700,g.rainMm)/usual/std::max(std::min(1.,S::spread(200,700,g.rainMm)/usual),1e-9); }
    const auto sown=fare::field(soil,1e6,1e6,fare::Sown,false,living,100); g.fieldMJ=sown.no==weigh::No::None && toils(rarely(g.rainMm),soil.flux,soil.cloud,living,hand)<=kToilDays ? 2*sown.most*100*.0864 : 0; g.herdMJ=b.grazerKg>=.2*t.riderKg ? grassW*kDay*kTame*kKept*(b.warm ? 2*kWarm : kCold)*watered(thirsts(b.grazerKg*kBredMass/2000,g.meanC,g.rainMm),g.rainMm) : 0;      // twice: Society.h takes it that half can be had, and Fare.h has done so already
}
/// The same where only the growth of a year is known, g.nppGm2: the shares of grass, leaves and seeds are those of Descent.h, open land where some rain falls, barrens where little does; the more rain, the more of it lies under trees, where little grass grows.
inline void grown(society::Ground& g, const Tamer& t, double living, double hand=1) { const double W=g.nppGm2*1.8e4/3.156e7, open=society::ramp(150,450,g.rainMm), woods=std::clamp((g.rainMm-500)/1200,0.,.75)*std::clamp((g.meanC+2)/8,0.,1.); feeds(g,t,W*(.02+.01*open),W*(.01+.01*open+.06*woods),W*(.05+.17*open-.19*woods),living,hand); }
/// Any land of the planet by its rain and warmth, for choice::Home::lands.
inline choice::Lands lands(const bodyplan::Environment& e, double yearDays, double riderKg=65, double legM=.9) {
    return [t=tamer(e,riderKg,legM),yearDays](double rain, double warmC, double living, double hand, double river) {
        const auto& e=t.env; society::Ground g; g.rainMm=rain; g.meanC=warmC; g.yearDays=yearDays; const double light=double(e.light_permille)/1000, lit=light/(light+.3)*1.3, npp=std::min(3000/(1+dmath::exp(1.315-.119*warmC)),3000*(1-dmath::exp(-.000664*rain)))*lit; g.nppGm2=std::max(npp,1.); const double off=warmC-double(e.temperature_C);
        const double swing=e.locked ? 0 : (e.swing_C>0 ? double(e.swing_C)/10 : 1)*(off>2 ? 2 : off>-12 ? 10 : 16); society::lean(g,swing); if (e.locked) g.cold=false; grown(g,t,living,hand);
        if (river>0 && living>=2 && rain<kEnough*1000) { auto wet=g; wet.rainMm=kEnough*1400; society::lean(wet,swing); if (e.locked) wet.cold=false; grown(wet,t,living,hand); g.led=river; g.ledMJ=wet.fieldMJ; g.ledLean=wet.leanDays; g.ledCold=wet.cold; }      // who leads it knows what a root needs
        return g; };
}
struct Spot { society::Ground ground; double share=0; const char* name=""; };      // share: of the planet
/// riderKg, legM: of one of them; living: what they know of living things (Weigh.h). Water and shore are left out: who lives there has no fields or herds that Fare.h knows.
inline std::vector<Spot> places(const bodyplan::Environment& e, double yearDays, double riderKg=65, double legM=.9, double living=1) {
    std::vector<Spot> o; const auto w=descent::world(e); const auto t=tamer(e,riderKg,legM);
    for (const auto& p:w.places) { if (p.realm!=descent::Realm::ground || p.land!=1) continue; const bool bare=std::string_view(p.name)=="barrens"; Spot s; s.name=p.name; s.share=p.share*descent::kLands; auto& g=s.ground; g.yearDays=yearDays; g.meanC=p.C;
        g.rainMm=1500*(1-(std::string_view(p.name)=="woods" ? 2*p.dry : p.dry)); const double all=p.gives[descent::seeds]/(bare ? .02 : .03)*3.156e7/1.8e4, warm=3000/(1+dmath::exp(1.315-.119*p.C)), there=3000*(1-dmath::exp(-.000664*g.rainMm)), usual=3000*(1-dmath::exp(-.000664*double(e.rain_mm))), here=std::min(warm,there)/std::max(std::min(warm,usual),1e-9); g.nppGm2=std::max(1.,all*here);      // Descent.h has one rain for all of a belt; here the dry places get less and the woods more
        society::lean(g,p.year); if (p.year<=0) g.cold=false;
        feeds(g,t,p.gives[descent::seeds]*here,p.gives[descent::leaves]*here,p.gives[descent::grass]*here,living);
        o.push_back(s); }
    return o;
}
/// Where most of them can live, and how.
struct Homeland { Spot spot; society::Living living; };
inline Homeland home(const std::vector<Spot>& all, const society::Who& w, bool tames=false) {
    Homeland o; double most=0; for (const auto& s:all) { const auto l=society::living(s.ground,w,tames); const double many=l.found.lives ? l.found.perKm2*s.share : 0; if (many>most) { most=many; o={s,l}; } } return o;
}
/// A history whose peoples may live by robbing (Among.h): home as Choice.h has it, with the food of its own planet. The planet is read off the ground; its seasons come of the lean of its axis, its air and its year (Biome.h), and are the usual ones where home.leanDeg is not told.
// GIVEN(coasts): the mean land has four fifths of the swing that Biome.h gives a land without a sea near it, which makes ten degrees of ours.
inline choice::Home with(choice::Home home, bool warm=true, society::Eats eats=society::Eats::mixed) {
    const auto& g=home.ground; bodyplan::Environment e; e.gravity_mg=std::int64_t(g.gravityG*1000); e.pressure_Pa=std::int64_t(g.airPa); e.oxygen_permille=std::int64_t(g.oxygenPermille); e.temperature_C=std::int64_t(g.warmC); e.light_permille=std::int64_t(g.flux*1000); e.ocean_permille=std::int64_t(g.sea*1000); e.rain_mm=std::int64_t(g.rainMm); e.day_hours=std::max<std::int64_t>(1,std::int64_t(g.dayHours));
    auto& w=home.who; const auto& f=home.folk; w.kg=f.kg; w.grown=f.grown; w.lives=f.lives; w.headM=f.headM*std::cbrt(double(std::max(1,f.bodies))); w.eggKg=.05*f.kg; w.warm=warm; w.eats=eats; w.still=f.rooted; const double sun=home.sun.gm/starswarm::kSunGM, au=std::max(home.au,1e-3), years=au*std::sqrt(au/std::clamp(sun,.05,20.));
    if (home.leanDeg>=0) { biome::Planet p; p.dayHours=e.day_hours; p.tiltTenths=std::int64_t(10*home.leanDeg+.5); p.orbitMilliAU=std::max<std::int64_t>(1,std::int64_t(1000*barter::pow(years,2./3)+.5)); e.locked=g.dayHours>=.99*24*365.25*years; p.env=e; e.swing_C=std::max<std::int64_t>(1,std::int64_t(.8*biome::placeYear(p,45,g.warmC,g.rainMm).seasonK+.5)); }
    home.lands=lands(e,365.25*years,f.kg); return home;
}
} // namespace aiverse::genesis::larder
