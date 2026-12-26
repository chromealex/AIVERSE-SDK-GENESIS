#pragma once
// GENESIS, how a people lives its life: whether the young have another body and another home than the grown, whether everybody sleeps through the long winter,
// whether the two sexes, or those of different work, are of different size. No engine and no pictures here; the bodies: LivesBody.h.
//
// Nothing of it is chosen from a list. Three sums are done for every people, and most of them come out as ours did:
//   1. Growing up. In every place a body of a given weight finds some food and meets some danger. The way from the egg to the grown weight goes where least of the
//      young die for each kilogram grown (Werner & Gilliam 1984); to change the place a body must be rebuilt, and that has a price. Where the cheapest way leads
//      through two places there are two bodies.
//   2. The lean season. What one eats awake in it, against what can be laid by in the good one; and what one burns asleep, cold, against the fat a body can carry.
//   3. Size. The best weight of a grown one is where a further gain in young is eaten up by the longer way to it. The gain is not the same for a mother of many, for
//      a father who must win a place, for a father who must find a mother, for a digger and for a nurse; so neither is the best weight.
// GIVEN marks a number that was set by us and not reckoned. The planet gives the rest; the dice are the people's own past: how many young, how much care.
#include "Biome.h"
#include "Larder.h"
#include "Society.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace aiverse::genesis::lives {

enum class Place { ground, water, seabed, soil, air };
inline constexpr int kPlaces=5;
struct Reason { std::string what, why; };

/// What has to be known of the grown body.
struct Grown { double massKg=60; Place place=Place::ground; bool still=false, many=false, shore=false; society::Eats eats=society::Eats::mixed; bool warm=true, digs=false; double headM=0; bool shows=false; };      // headM, shows: Society.h; still: does not walk; shore: its kin never left the water for good; many: one mind in several bodies, they are not weighed here
struct Stage { Place place=Place::ground; double fromKg=0, toKg=0, years=0, left=1; };              // left: share of the young that live to its end
enum class Lean { none, cold, dark, dry };
struct Winter { Lean why=Lean::none; double days=0, yearDays=365, soilC=10, airC=0; bool sleep=false, turns=false, leaves=false; double wayKm=0; double fat=0, bodyC=37, storeKg=0, sleepKg=0, effort=0; int wakes=0; };       // days of ours; storeKg: what one would eat awake; sleepKg: what one eats who sleeps; effort: work of the good season it would take, 1 is all of it
enum class Role { mother, father, breeder, worker, guard, nurse };
struct Rank { Role role=Role::worker; double massKg=60, share=.5; };
struct Life {
    std::vector<Stage> stages; double restDays=0;                 // restDays: closed in, while the body is made anew
    double eggKg=0, young=2, care=1, grownYears=0, spanYears=0;     // young: born to one mother in her life, to leave two
    Winter winter; std::vector<Rank> ranks; double ratio=1; bool castes=false;      // ratio: father to mother, by weight
    society::Found folk;                                            // how many keep together and how (Society.h), of those with one body to a mind
    double landT=0, nppLand=0, nppWater=0; bool twoBodies() const { return stages.size()>1; } std::vector<Reason> why;
};

namespace detail {
inline double ramp(double a, double b, double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3-2*t); }
struct Dice { std::uint64_t x; double in(double a, double b) { x+=0x9e3779b97f4a7c15ull; std::uint64_t z=x; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return a+(b-a)*double((z^z>>31)>>11)*0x1p-53; } };
inline std::string num(double v, int places=0) { const double k=std::pow(10.,places); const long n=std::lround(std::fabs(v)*k), part=n%long(k); std::string s=(v<0 && n ? "−" : "")+std::to_string(n/long(k)); if (places && part) { std::string p=std::to_string(part); while (int(p.size())<places) p="0"+p; while (p.back()=='0') p.pop_back(); s+=","+p; } return s; }
inline std::string word(long n, const char* one, const char* few, const char* many) { n%=100; return n>10 && n<20 ? many : n%10==1 ? one : n%10>1 && n%10<5 ? few : many; }
inline std::string times(double v) { const bool part=v<9.95 && std::fabs(v-std::round(v))>.05; return num(v,v<9.95 ? 1 : 0)+(part ? " раза" : " "+word(std::lround(v),"раз","раза","раз")); }
inline std::string kilos(double kg) { return kg<.0995 ? num(kg*1000,kg<.0095 ? 1 : 0)+" г" : num(kg,kg<9.95 ? 1 : 0)+" кг"; }
inline std::string span(double days) { if (days<75) { const long d=std::lround(days); return std::to_string(d)+" "+word(d,"день","дня","дней"); } if (days<700) { const long m=std::lround(days/30.4); return std::to_string(m)+" "+word(m,"месяц","месяца","месяцев"); } const double y=std::round(days/36.525)/10; const long w=std::lround(y); return num(y,1)+" "+(std::fabs(y-double(w))>.04 ? std::string("года") : word(w,"год","года","лет")); }
}

inline const char* in(Place p) { switch (p) { case Place::water: return "в толще воды"; case Place::seabed: return "на дне"; case Place::soil: return "в земле"; case Place::air: return "в воздухе"; default: return "на суше"; } }

/// What a year is: Kepler, with the weight of a star of that colour.
inline double yearDays(const biome::Planet& p, double starK) { const double sun=std::clamp(std::pow(starK/5772,1.9),.09,3.); return 365.25*std::pow(std::max(.001,double(p.orbitMilliAU)/1000),1.5)/std::sqrt(sun); }

inline Life look(const biome::Planet& planet, const biome::Atlas& map, std::uint64_t seed, double starK, double airKg, const Grown& body) {
    using namespace detail; Life o; Dice d{seed^0x11fe5ull}; const auto& e=planet.env; const double M=body.massKg, air=airKg/1.2, G=std::max(.05,double(e.gravity_mg)/1000); const auto say=[&](std::string a, std::string b) { o.why.push_back({std::move(a),std::move(b)}); };
    const bool wet=body.place==Place::water || body.place==Place::seabed;

    // ---- the homeland: one belt of the planet, the likelier the more grows on it
    const auto sea=[](const biome::Cell& c) { return c.landClass<0; }; const auto lean=[](const biome::Cell& c, int m) { double sum=0; for (auto q:c.growth) sum+=double(q); return double(c.growth[std::size_t(m%12)])<.30*sum/12; }; const auto worth=[&](const biome::Cell& c) { int good=0; for (int m=0;m<12;++m) good+=!lean(c,m); return double(c.areaPpm)*double(c.nppGm2)*good/12; }; std::vector<const biome::Cell*> lands; double all=0; for (const auto& c:map.cells) if (sea(c)==wet && c.ground!=biome::Ground::deep) { lands.push_back(&c); all+=worth(c); }
    double at=d.in(0,1)*all; const biome::Cell* home=nullptr; for (const auto* c:lands) { home=c; at-=worth(*c); if (at<=0) break; } if (!home || all<=0) { for (const auto& c:map.cells) if (!home || c.nppGm2>home->nppGm2) home=&c; } if (!home) return o;
    double land=0, landA=1e-9, shelf=0, shelfA=1e-9, best=0; for (const auto& c:map.cells) { best=std::max(best,double(c.nppGm2)); if (std::abs(c.band-home->band)>1) continue; const double a=double(c.areaPpm); if (sea(c)) { if (c.ground==biome::Ground::shelf) { shelf+=a*double(c.nppGm2); shelfA+=a; } } else { land+=a*double(c.nppGm2); landA+=a; } } land/=landA; shelf/=shelfA; if (!wet) land=double(home->nppGm2);
    const double dry=ramp(700,120,double(home->rainYearMm)), T=double(home->meanMilliC)/1000; o.landT=T;

    // ---- 2. the lean season, first, for it says how hard it is to live here
    auto& w=o.winter; w.yearDays=yearDays(planet,starK); const double moon=w.yearDays/12; { const auto& q=home->growth; const double most=double(*std::max_element(q.begin(),q.end())); int run=0, longest=0, end=0; if (most>0) for (int i=0;i<24;++i) { run=lean(*home,i) ? run+1 : 0; if (run>longest && run<=12) { longest=run; end=i%12; } }
        if (longest>0 && longest<12) { double cold=0, light=0, rain=0; for (int k=0;k<longest;++k) { const auto i=std::size_t((end-k+12)%12); cold+=double(home->tempMilliC[i])/1000/longest; light+=double(home->flux[i])/longest; rain+=double(home->rainMm[i])/longest; } w.airC=cold; w.days=longest*moon; w.why=cold<4 ? Lean::cold : light<250 ? Lean::dark : Lean::dry; (void)rain; } }
    w.soilC=std::max(wet ? 2. : -5.,T); const double awake=1.7*3.4*std::pow(M,.75), good=std::max(1.,w.yearDays-w.days);      // GIVEN: 3.4 W at rest for a kilogram to the 3/4 (Kleiber), 1.7 of it awake and about
    { const double lasting=180, meal=12e6, day=86400, spoils=3*365., need=std::max(0.,w.days-lasting); w.storeKg=need*day*awake/meal*(1+need/spoils); w.effort=need*(1+need/spoils)/good;      // GIVEN: herds, roots and fish are left for half a year of winter; one who works feeds himself and one other; stores lose half their worth in three years
        w.bodyC=std::clamp(w.soilC+2,3.,37.); const double asleep=3.4*std::pow(M,.75)*std::pow(2.5,-(37-w.bodyC)/10)*14/15+awake/15, burnt=w.days*day*asleep/39e6/M; constexpr double kFat=.42;      // GIVEN: two and a half times slower for every ten degrees colder; one day in fifteen warm, as all sleepers of the Earth, or the brain forgets; 39 MJ in a kilogram of fat; no more than .42 of a body is fat
        w.turns=w.effort>.55 && w.effort<=1; w.leaves=w.effort>.55 && (body.place==Place::air || (w.effort>1 && awake/asleep<3.5 && !body.still)); w.sleep=w.effort>1 && !w.leaves;      // in the heat sleep saves too little: they walk after the rain instead
         w.turns&=!w.leaves; w.wayKm=2*std::fabs(double(home->latTenths))/10*3.14159265/180*double(map.climate.radiusKm); if (w.sleep || w.turns) { w.wakes=std::max(0,int(std::ceil(burnt/kFat))-1); w.fat=std::min(kFat,burnt); w.sleepKg=std::max(0.,burnt-kFat)*M*39e6/meal; }
        const std::string what=w.why==Lean::cold ? "зима" : w.why==Lean::dark ? "тёмное время" : "засуха"; const std::string long_=what+" длится "+span(w.days)+(w.why==Lean::cold ? ", в среднем "+num(w.airC)+" °C" : "")+", а весь год "+span(w.yearDays);
        if (w.leaves && body.place!=Place::air) say("Живут в двух городах и кочуют",long_+". Копить еду на столько не выйдет, а сон при "+num(w.soilC)+" °C почти ничего не бережёт, поэтому весь народ уходит за дождём на "+num(std::round(w.wayKm/100)*100)+" км"); else if (w.leaves) say("Живут в двух городах и перелетают",long_+". Летуну дешевле улететь на "+num(std::round(w.wayKm/100)*100)+" км на другую сторону экватора, чем копить еду или спать: там в это время лето"); else if (w.sleep) say(w.why==Lean::dry ? "Спят всю засуху" : w.why==Lean::dark ? "Спят всё тёмное время" : "Спят всю зиму",long_+". Чтобы не спать, каждому нужно "+num(w.storeKg/1000,1)+" т еды, а за тёплое время столько не собрать. Во сне тело остывает до "+num(w.bodyC)+" °C и тратит в "+times(awake/asleep)+" меньше, хотя раз в две недели согревается на сутки, чтобы мозг не забыл прожитое"); else if (w.turns) say(w.why==Lean::dry ? "Спят в засуху по очереди" : "Спят зимой по очереди",long_+". Запасов хватает только на часть народа: одни сторожат и топят, другие спят");
        if (w.sleep) { if (w.wakes) say("Засыпают толстыми и едят во сне","жира, даже "+num(w.fat*100)+" % тела, до конца не хватит. "+std::to_string(w.wakes)+" "+word(w.wakes,"раз","раза","раз")+" за сон встают поесть, у каждой постели лежит "+num(w.sleepKg)+" кг еды"); else if (w.fat>.10) say("К концу лета толстеют","на весь сон нужно "+num(w.fat*M)+" кг жира, это "+num(w.fat*100)+" % тела; весной они снова худые"); } }

    // ---- 1. growing up
    // The people's own past: few young and much care, or many and little. A mind needs teachers, so care is never nothing.
    o.care=std::clamp(d.in(-.10,1.20)-(body.still ? .25 : 0),.10,1.); double egg=0, L=0, step=0;
    // Food in reach of small mouths, grams of dry matter from a square metre in a year. GIVEN: of what grows in open water half is eaten, on land a tenth, for wood and straw feed few (Cebrian 1999).
    const double ponds=wet ? 0 : std::min(1.,(body.shore ? 1. : 0)+.45*ramp(500,1500,double(home->rainYearMm))+.55*ramp(.10,.45,double(e.ocean_permille)/1000))*ramp(-2,6,T), water=wet ? shelf : std::max(shelf,.45*land)*ponds; o.nppLand=land; o.nppWater=water;
    const double dryFoot=wet ? 0 : 1; const double food[kPlaces]{.10*land*dryFoot,.50*water,.16*(wet ? shelf : water),.11*land*dryFoot*ramp(1,11,T)*(1-.7*dry)*(1-.75*ramp(1100,2300,double(home->rainYearMm))),.012*land*dryFoot*std::pow(std::min(air,12.),.7)*ramp(.7,2.5,air/std::sqrt(G))};
    const auto fit=[&](int p, double m) { switch (Place(p)) { case Place::water: return 1.2/(1+std::pow(m/3,.55)); case Place::seabed: return 1/(1+std::pow(m/400,.4)+std::pow(.01/m,.2)); case Place::soil: return 1/(1+std::pow(m/.4,.7)); case Place::air: return 1/(1+std::pow(m/2,.4)); default: return 1/(1+std::pow((.12+.6*dry)/m,.36)); } };      // GIVEN: whom each place feeds. Drifting food is for the small; on land the small dry out and cannot chew; in the soil one large does not get about
    static constexpr double danger[kPlaces]{1.,1.30,1.,.45,.70}; const int own=int(body.place), S=72; const double warm=std::clamp(std::pow(2.,(T-20)/10),.35,1.6);
    const auto gain=[&](int p, double m) { double f=food[p]/(food[p]+70)*fit(p,m); if (p==own) f=f+(1-f)*.75*o.care*o.care; return f; };      // the grown bring food to their own door
    const auto toll=[&](int p, double m) { double k=danger[p]*(p==own ? 1-.80*o.care : 1); if (p==own && body.still) k*=2.2; return .20*k/std::max(gain(p,m),.004); };      // of those that grow by a factor e, so many are lost
    const auto change=[&](int a, int b) { const auto w1=[](int p) { return p==1 || p==2; }; return w1(a) && w1(b) ? .35 : body.shore && (w1(a) || w1(b)) ? .55 : 1.05; };      // GIVEN: a new body costs half its weight and leaves one helpless for a time
    // A people whose mothers would have to lay more than they can, or whose young would never be grown, did not last: those are left who took more care.
    for (;;o.care=std::min(1.,o.care+.08)) { egg=M*std::pow(10.,-5.2+3.9*o.care); o.eggKg=egg; L=std::log(M/egg); step=L/S; o.stages.clear(); std::vector<std::array<double,kPlaces>> cost(std::size_t(S+1)); std::vector<std::array<int,kPlaces>> from(std::size_t(S+1)); for (int p=0;p<kPlaces;++p) { cost[0][std::size_t(p)]=food[p]>4 || p==own ? 0 : 1e9; from[0][std::size_t(p)]=p; }
        for (int i=1;i<=S;++i) for (int p=0;p<kPlaces;++p) { const double m=egg*std::exp(step*(i-.5)); double low=1e18; int who=p; for (int q=0;q<kPlaces;++q) { const double c=cost[std::size_t(i-1)][std::size_t(q)]+(q==p ? 0 : change(q,p)); if (c<low) { low=c; who=q; } } cost[std::size_t(i)][std::size_t(p)]=(food[p]>4 || p==own ? low+toll(p,m)*step : 1e9); from[std::size_t(i)][std::size_t(p)]=who; }
        std::vector<int> way(std::size_t(S+1)); way[std::size_t(S)]=own; for (int i=S;i>0;--i) way[std::size_t(i-1)]=from[std::size_t(i)][std::size_t(way[std::size_t(i)])]; way[0]=way[1];
        // a mind is taught by its own: the last tenth of the way is always at home
        double lost=0, years=0, start=egg; for (int i=1;i<=S;++i) { const int p=way[std::size_t(i)]; const double m=egg*std::exp(step*(i-.5)); lost+=toll(p,m)*step; years+=step*std::pow(m,.25)/(2.6*std::max(gain(p,m),.03)*warm*(1+.8*o.care)); if (i==S || way[std::size_t(i+1)]!=p) { const double to=egg*std::exp(step*i); o.stages.push_back({Place(p),start,to,years,std::exp(-lost)}); if (i<S) lost+=change(p,way[std::size_t(i+1)]); start=to; years=0; lost=lost; } }
        double before=1; double sum=0; for (auto& s:o.stages) { const double q=s.left; s.left=std::min(1.,q/before); before=q; sum+=s.years; } o.young=std::max(2.,2/std::max(before,1e-9)); const double study=8*std::pow(M/60,.25); o.stages.back().years+=study; o.grownYears=sum+study; o.spanYears=std::max(28*std::pow(M,.21),o.grownYears*3); if (o.care>=1 || (o.young<std::min(5000.,6*M/egg) && o.grownYears<45)) break; }
    if (o.twoBodies()) { const auto& a=o.stages.front(); const auto& b=o.stages[1]; o.restDays=9*std::pow(a.toKg*1000,.25)/std::max(.5,warm); const bool drift=body.still; double near=0, there=0; for (int i=0;i<40;++i) { const double m=egg*std::pow(a.toKg/egg,(i+.5)/40), dl=std::log(a.toKg/egg)/40; near+=toll(own,m)*dl; there+=toll(int(a.place),m)*dl; }
        say(std::string("Детство ")+in(a.place)+", взрослая жизнь "+in(body.place),drift ? "взрослый не сходит с места и сам заслоняет еду своим детям, поэтому они уходят искать её "+std::string(in(a.place)) : a.place==Place::water ? "мелкой еды в воде больше, "+num(food[1])+" г на квадратный метр в год против "+num(std::max(food[own],0.))+" г "+in(body.place)+", и маленькому её легче взять. Там до взрослого доживает "+(near-there>4.6 ? std::string("в сотни раз") : "в "+times(std::max(1.1,std::exp(near-there))))+" больше детей" : a.place==Place::soil ? "маленьких наверху съедают и сушит ветер, а в земле есть корни и почти нет врагов" : a.place==Place::air ? "воздух густой, в нём держится и плавает мелкая еда" : "маленькому там легче найти еду и спрятаться");
        say("Тело строится заново, когда весит "+kilos(a.toKg),"крупному "+std::string(in(a.place))+" уже не прокормиться. "+num(o.restDays)+" "+word(std::lround(o.restDays),"день","дня","дней")+" оно лежит закрытое"+(o.care>.3 ? ", и его сторожат взрослые" : a.place==Place::soil ? " в глухой норе" : ", спрятанное под камнем")); if (o.stages.size()>2) say("Потом ещё одно тело","среднюю часть детства проводят "+std::string(in(b.place))); }

    // ---- 3. size: a weight pays while the gain, b for each part more, is worth the longer way; the best is as b to the fourth
    if (!body.many) { constexpr double kHands=16;      // GIVEN: fewer cannot spare one for the door and one for the young all day long
        constexpr double kLeast=8;      // GIVEN: a smaller one does not carry a brain that thinks (as in Minds.h)
        const double patchy=std::clamp(1-double(home->nppGm2)/std::max(best,1.),0.,1.)*.45+.40*dry+.35*ramp(.1,.6,w.days/w.yearDays), sparse=ramp(420,60,double(home->nppGm2)*(wet ? 1.6 : 1.)); const double luck=d.in(0,1), kin=d.in(0,1);
        // How they keep together comes of the land and of these bodies; of their past only how many fathers the young of one mother have. Whoever sleeps through the winter or leaves it has no lean season.
        { society::Ground g; g.nppGm2=double(home->nppGm2)*(wet ? 1.6 : 1.); g.rainMm=wet ? 1200 : double(home->rainYearMm); g.meanC=T; g.yearDays=w.yearDays; g.leanDays=w.sleep || w.leaves ? 0 : w.days; g.cold=w.why==Lean::cold; g.elsewhereKm=g.cold ? std::max(w.wayKm*.4,500.) : 300; if (!wet) larder::grown(g,larder::tamer(planet.env,M,.9),0);      // by the water they live on what Society.h knows of rich land
            society::Who q; q.kg=M; q.eggKg=egg; q.care=o.care; q.grown=o.grownYears; q.lives=o.spanYears; q.kin=.25+.25*kin; q.eats=body.eats; q.warm=body.warm; q.digs=body.digs; q.wings=body.place==Place::air; q.still=body.still; q.headM=body.headM*std::cbrt(M/std::max(body.massKg,1e-9)); q.shows=body.shows; g.airKg=airKg; g.airPa=double(e.pressure_Pa); g.water=wet; o.folk=society::best(society::land(g,q),society::body(q)); }
        o.castes=o.folk.lives && o.folk.way.one && o.folk.way.n>=kHands && !body.still;
        if (o.castes) { const double threat=std::clamp(.35+.5*patchy,0.,1.); const auto best_=[](double b) { return std::pow(b/.75,4.); }; const double queen=std::min(5.,best_(1.02)*1.15), soldier=best_(.75+.22*threat), nurse=best_(.60); o.ranks={{Role::breeder,M*queen,.01},{Role::worker,M,.62},{Role::guard,M*soldier,.07+.10*threat},{Role::nurse,std::max(std::min(kLeast,M),M*nurse),0}}; o.ranks[3].share=1-.01-.62-o.ranks[2].share;
            say("Один дом, и рожает в нём одна",(w.effort>.4 ? "одной паре не собрать запас на "+span(w.days) : dry>.5 ? "еда лежит глубоко в сухой земле, редко и помногу: одна пара не находит её никогда, а сто копателей находят" : "еды мало, и одной паре не прокормить детей")+". Дети остаются дома и растят сестёр"); say("Тело по работе","мать весит "+kilos(o.ranks[0].massKg)+", сторож "+kilos(o.ranks[2].massKg)+", копатель "+kilos(M)+", нянька "+kilos(o.ranks[3].massKg)+": матери вес даёт больше детей, сторожу силу, а няньке хватает узкого хода"); }
        else { const double many=1-o.care, find=std::clamp((body.still ? .75 : 0)+.75*sparse*many+(wet && double(e.light_permille)<350 ? .3 : 0),0.,1.)*(.55+.45*luck), win=std::clamp(patchy*1.25,0.,1.)*(.25+.95*luck)*(1-find)*(1-.35*o.care); const double mother=.75+.30*many, father=.75+.40*win-.40*find; double r=std::pow(father/mother,4.);
            const double big=M*std::pow(std::max(r,1/r),.35); double small=big*std::min(r,1/r); const bool held=small<kLeast && M>kLeast; if (held) small=kLeast; if (M<=kLeast) small=std::max(small,M*.7); o.ratio=r>1 ? big/small : small/big; o.ranks={{Role::mother,r>1 ? small : big,.5},{Role::father,r>1 ? big : small,.5}};
            if (o.ratio>1.8) say("Отец тяжелее матери в "+times(o.ratio),std::string(w.days>.3*w.yearDays ? "всё растёт только "+span(good)+", а год длится "+span(w.yearDays) : dry>.5 ? "вода и зелень лежат островами среди сухой земли" : "богатой земли мало, вокруг неё бедная")+". Кто удержал хорошее место, у того и семья, поэтому сила отцу выгодна");
            else if (o.ratio<1/1.8) say("Мать тяжелее отца в "+times(1/o.ratio),std::string(body.still ? "матери стоят на месте, и отцу важнее дойти, чем быть сильным" : find>.25 ? "народ живёт редко, отцу важнее найти мать, чем быть сильным" : "чем больше мать, тем больше у неё яиц, их за жизнь около "+num(o.young<1000 ? o.young : std::round(o.young/100)*100)+"; отец детей не растит, и ему хватает малого тела")+(held ? ". Ещё меньше он быть не может: такому мозгу нужно хотя бы восемь килограммов тела" : "")); } }
    return o; }

inline Life look(const biome::Planet& planet, std::uint64_t seed, double starK, double airKg, const Grown& body) { return look(planet,biome::atlas(planet),seed,starK,airKg,body); }

} // namespace aiverse::genesis::lives
