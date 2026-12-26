#pragma once
// GENESIS, what a people that walks upright would look like on a planet, and why. No engine and no pictures here; the bodies: UprightBody.h.
//
// There is no list of peoples. A body is a set of traits, and each trait is reckoned by itself: from the planet (its pull, warmth, rain, star and air), from
// the lives the forebears led before they rose (Life: which of them pays on such a planet, and by how much), and from a little luck of the planet's own seed.
// Every trait that stands out leaves its reason in words (`why`). Two planets alike give kin, not twins; an odd planet gives what nobody has drawn.
//
// Hovering is reckoned as for a helicopter: the air must be thrown down at v = sqrt(W/(2 rho A)), and the work for each kilogram is g v / 0.55.
#include "Biome.h"
#include "CloakLife.h"
#include "Senses.h"
#include "WildKin.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace aiverse::genesis::upright {

enum class No { none, young, air };                                             // why nobody: too little time for a large brain, too little oxygen for one
struct Hover { double downMps=0, wattKg=0; bool pays=false; };
/// How far the forebears lived each life, 0..1; the strongest is 1. night goes along with any of them.
/// hunt: how far they lived by large prey; it too goes along with any of them.
struct Life { double run=0, climb=0, swim=0, dig=0, browse=0, fly=0, night=0, hunt=0; };
struct Reason { std::string trait, reason; bool worn=false; };      // worn: of the clothes, not of the body
/// Lengths are shares of the height for the body and of the head for the head, unless said otherwise. 0 where there is none of it.
struct Shape {
    bool present=false; No no=No::none; std::uint64_t seed=0; Life life; Hover hover;
    double heavy=0, light=0, wet=0, dry=0, cold=0, hot=0, uv=0, dim=0;                                                                          // the planet as a body feels it, 0..1
    double heightM=1.7, massKg=65, girth=1, head=.15, hip=.5, arm=.44, thick=.052, shoulder=1, pelvis=1, throat=1, neck=.02, belly=0, stoop=0, tail=0, toe=1, web=0, hand=1, foot=1;
    int fingers=4, arms=1, wings=0;                                                                                                             // arms, wings: pairs
    double dome=.35, back=.1, face=1, jaw=.8, chin=.5, brow=.2, muzzle=0, eye=.08, eyeX=.158, eyeY=-.02, aside=.2, lid=.48; int eyes=2, pupil=0;  // aside: how far to the side the eyes look; eyes: 2, 3 or 4; pupil: 0 wide, 1 bead, 2 bar, 3 slit
    senses::Senses sense; double sharp=1, late=0;      // what it notices the world with; sharp: its eye against that of the same life on the Earth; dark: share of its waking life in the night
    double lobes=0, ridge=0, skew=0; bool across=false; double stern=-.22, deep=0, fangs=0, black=0;                                                                                         // the skull: flat lobes to the sides, a thin high crest, one side above the other
    double nose=.5, broad=1, trunk=0, mouth=.11, low=-.292, smile=1, lips=.7, folds=.2;
    int ear=0; double ears=0, point=.6;                                                                                                         // 1 a leaf, 2 round, 3 a fin
    double mane=0, horns=0, curl=0, gills=0, hood=0, knobs=0;
    double spots=0, spot=.02, core=0, bands=0, coat=0, veins=0, plates=0, gloss=0, saddle=0, strokes=0, stripe=0, eyeband=0, bib=0, pale=.5, dark=.5; bool blueBlood=false;      // the skin
    double sip=0, gape=0, sneer=0, tusk=0, tuskUp=1, jowl=0, bristle=0, bend=0, flare=0, hoops=14, span=0, vane=1, ribs=9; int tusks=0;      // who sips on the wing: as in Stand (Creature.h); span: the length of a wing in heights of the body
    wild::Wild wild;                                                                                                                           // takes after frogs or apes: WildKin.h
    // the finish of the head (Tresses.h): tresses of flesh, a great bare skull, pleats of loose skin, the marks of a face
    int locks=0, ringKind=0, pleats=0; bool nape=false, lockAhead=true; double lock=0, lockFat=.1, rise=0, lockCurl=0, rings=4, ringDark=1, bulb=0, bulbs[4]{1,1,1,1}, veil=0, veils[7]{}, lockFrom=1.02, lockTurn=1.33, lockHigh=.86, lockEven=0, tint=0, apart=0; int mids=0, lockForm=0, cap=0, showy=1, larger=1;
    std::vector<Reason> why;
};

/// What it costs a small thinker of that mass to hang in the air; its two pairs of wings sweep a disc as wide as it is tall, twice.
inline Hover hover(double gravityG, double airKg, double massKg=12) { const double g=gravityG*9.80665, area=2*std::pow(massKg/12,2./3), v=std::sqrt(massKg*g/(2*std::max(airKg,.01)*area)); Hover o; o.downMps=v; o.wattKg=g*v/.55; o.pays=v<2.75 && o.wattKg<32 && airKg>1.6; return o; }

/// other: they live by something else than oxygen, and whether that is enough is reckoned elsewhere (Adrift.h).
/// Who drinks from flowers on the wing need not be slight: what holds a body up is the air thrown down, and the thicker the air, the shorter the wing that throws enough of it.
/// So the weight is what the planet lets hang in the air (Hover), and the wings are as long as that weight asks for. All its throws come from a stream of its own.
inline void burly(Shape& o, double G, double airKg) {
    std::uint64_t y=o.seed^0xb0121ull; const auto own=[&](double a, double b) { y+=0x9e3779b97f4a7c15ull; std::uint64_t z=y; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return a+(b-a)*double((z^z>>31)>>11)*0x1p-53; };
    const auto drop=[&](std::initializer_list<const char*> all) { std::erase_if(o.why,[&](const Reason& k) { for (const char* a:all) if (k.trait==a) return true; return false; }); }; const auto say=[&](std::string a, std::string b) { o.why.push_back({std::move(a),std::move(b)}); };
    const auto mix_=[](double a, double b, double k) { return a+(b-a)*k; }; const double g=G*9.80665, down=std::min(2.75,17.6/g), area=o.massKg*g/(2*airKg*down*down);      // m2 of air to be thrown down at the speed the muscles can keep up
    o.sip=1; const double stout=own(0,1); o.girth=mix_(1.06,1.72,stout); o.heightM=1.72*std::cbrt(o.massKg/(66*o.girth*o.girth)); const double thick=std::clamp((airKg/1.2-2)/14,0.,1.); o.wings=own(0,1)<.15+.55*thick ? 1 : 2; o.span=std::clamp(std::sqrt(area/(3.14159265*o.wings))/o.heightM,.24,1.05); o.vane=own(.80,1.35); o.ribs=std::floor(own(6,13));
    o.hip=own(.315,.430); o.head=own(.205,.272); o.throat=own(1.35,2.05); o.belly=mix_(.55,2.05,std::clamp(.7*stout+own(0,.35),0.,1.)); o.shoulder=own(.82,1.24); o.pelvis=own(.84,1.14); o.arm=own(.405,.490); o.thick=mix_(.042,.062,std::clamp(.6*stout+own(0,.4),0.,1.)); o.foot=own(1.45,1.85); o.toe=own(1.70,2.15); o.hand=own(1.25,1.50); o.stoop=own(.10,.55); o.neck=0;
    o.face=own(.94,1.12); o.jaw=own(.85,1.20); o.chin=own(.2,1.); o.dome=own(0,.65); o.back=own(0,.45); o.brow=own(.25,1.); o.eye=own(.062,.084); o.eyeX=own(.186,.212); o.eyeY=own(.095,.150); o.aside=own(.18,.36); o.lid=own(.29,.46); o.stern=own(-.25,.62); o.folds=own(.55,1.); o.muzzle=0; o.nose=0;
    o.trunk=own(.45,1.05); o.broad=own(.84,1.16); o.bend=own(-.75,.85); o.flare=own(-.25,1.); o.hoops=std::floor(own(9,19)); o.mouth=own(.158,.215); o.low=own(-.245,-.205); o.smile=own(-1.9,.7); o.gape=own(.030,.074); o.sneer=own(-1,1); o.lips=own(.75,1.20); o.jowl=own(.15,1.);
    o.tusks=own(0,1)<.38 ? 2 : 1; o.tusk=own(.115,.245); o.tuskUp=own(0,1)<.62 ? 1 : -1; o.bristle=own(0,1)<.68 ? own(.45,1.15) : 0; o.ears*=own(0,1)<.5 ? 0 : .7; if (o.ears<.14) o.ears=o.ear=0; o.coat=0; if (o.pupil!=2 && o.pupil!=3) o.pupil=0; o.pale=own(.35,.85); if (!o.spots) o.spots=own(.2,.5);
    char wing[16]; std::snprintf(wing,sizeof wing,"%d",int(std::lround(o.span*o.heightM*100))); char held[16]; std::snprintf(held,sizeof held,"%d",int(std::lround(o.massKg)));
    drop({"Короткая шерсть","Короткие рога","Крупный нос"}); o.horns=0; say(o.span<.6 ? "Крылья короче роста" : "Широкие крылья",std::string("воздух плотный: чтобы держать ")+held+" кг, хватает крыла в "+wing+" см"); say("Коренастое тело","вес держит воздух, а не ноги, и тонким быть незачем"); say("Бивни","нектар прячется в твёрдых чашках, ими вскрывают стенку"); say("Перепончатые ступни","хвоста нет, и в полёте правят ступнями"); if (o.bristle>0) say("Щетина на подбородке","ею чуют цветок, когда хобот уже внутри");
}

/// The open ground of a planet for the senses.
// GIVEN(middle): the days of thirty degrees from the equator stand for those of all the land; by where the kind lives.
inline double swings(const biome::Planet& planet, double C, double rainMm) { return daily::swing(biome::dayAt(planet,30,C,rainMm)).air; }
inline senses::Site ground(const biome::Planet& planet, double airKg) {
    const auto& e=planet.env; senses::Site s; const double Pa=std::max(double(e.pressure_Pa),1.); s.light=std::max(double(e.light_permille)/1000,1e-6); s.dark=e.locked ? 0 : .5; s.C=double(e.temperature_C); s.air=airKg; s.bar=Pa/1e5; s.sound=std::sqrt(1.4*Pa/std::max(airKg,1e-6)); s.g=double(e.gravity_mg)/1000; s.night=double(planet.nightPermille)/1000; s.hours=double(planet.dayHours); s.swing=swings(planet,s.C,double(e.rain_mm));
    s.wind=3.3*double(bodyplan::surfaceWind(e,bodyplan::factors(e).density))/1000; return s; }

/// Who wears the skin of such a people and where, for Cloak.h.
struct Worn { cloak::Beast beast; cloak::Place place; cloak::Hide hide; cloak::Kind kind=cloak::Kind::skin; cloak::Colours looks; };
/// Their cover by the very rule of the beasts (Cloak.h): the coat of the forebears stayed, grew or went.
// GIVEN(folk-lives): a tenth of the forebears' deaths were hunters' doing; who ran its food down makes four times the heat of a mean hour doing so; clothes and fires keep .3 m2K/W off a cold night, two layers of cloth. By the lives Thought.h follows and the clothes of Attire.h.
inline Worn worn(const biome::Planet& planet, const Life& l, double massKg, double heightM, std::uint64_t seed) {
    Worn o; const auto& e=planet.env; const double T=double(e.temperature_C), rain=double(e.rain_mm); cloak::Life w; w.kg=massKg; w.length=heightM; w.night=l.night; w.leaves=std::clamp(.1+.6*std::max(l.climb,l.browse),0.,.8); w.shore=l.swim>.5 ? .5 : 0; w.flies=l.fly>.99; w.digs=l.dig>.7; w.hunted=.10; w.kin=4; w.seed=seed; w.own=seed^0x51f1;
    o.beast=cloak::beast(w,double(e.gravity_mg)/1000*9.80665,T); o.beast.seeks=.25*l.hunt; o.beast.toil=1.25+2.75*std::max(l.run*(1-l.night),.6*l.hunt); o.beast.cloth=.3;
    o.place=cloak::place(cloak::sky(e),e,5,8,rain,T,std::clamp(rain*1.2,60.,2200.),rain<350,l.climb>.5 || l.browse>.6,false); o.place.moon=double(planet.nightPermille)/1000;
    o.hide=cloak::best(o.beast,o.place); o.kind=cloak::kind(o.hide,o.beast); o.looks=cloak::paint(o.beast,o.place,o.hide); return o; }

/// kin: how the forebears lived, where the tree of life says it (Thought.h); reckoned from the planet else.
inline Shape look(const biome::Planet& planet, std::uint64_t seed, double starK, double ageGyr, double airKg, const Life* kin=nullptr, bool other=false) {
    Shape o; o.seed=seed^0x8c77f54504d60ff4ull; const auto& e=planet.env; const double G=std::max(.05,double(e.gravity_mg)/1000), T=double(e.temperature_C), rain=double(e.rain_mm), o2=double(e.pressure_Pa)/1e5*double(e.oxygen_permille)/1000, sea=double(e.ocean_permille)/1000;
    if (ageGyr<4) { o.no=No::young; return o; } if (o2<.10 && !other) { o.no=No::air; return o; }
    std::uint64_t x=o.seed; const auto roll=[&](double a, double b) { x+=0x9e3779b97f4a7c15ull; std::uint64_t z=x; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return a+(b-a)*double((z^z>>31)>>11)*0x1p-53; };
    const auto ramp=[](double a, double b, double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3-2*t); }; const auto unit=[](double v) { return std::clamp(v,0.,1.); };
    const auto num=[](double v, int places=1) { const double k=std::pow(10.,places); const long n=std::lround(std::fabs(v)*k), whole=n/long(k), part=n%long(k); std::string s=(v<0 ? "−" : "")+std::to_string(whole); if (places && part) { std::string p=std::to_string(part); while (int(p.size())<places) p="0"+p; while (p.back()=='0') p.pop_back(); s+=","+p; } return s; };
    const auto say=[&](std::string a, std::string b) { o.why.push_back({std::move(a),std::move(b)}); };
    o.present=true; o.hover=hover(G,airKg); const double heavy=o.heavy=ramp(1.25,2.3,G), light=o.light=ramp(.88,.34,G), wet=o.wet=ramp(850,2300,rain), dry=o.dry=ramp(720,260,rain), cold=o.cold=ramp(11,-8,T), hot=o.hot=ramp(20,38,T);
    const double dim=o.dim=std::max(ramp(4300,3200,starK),ramp(.55,.15,double(e.light_permille)/1000)), uv=o.uv=unit((starK-4200)/2400)*(1-.45*wet)*(1-dim), thin=ramp(1.0,.55,airKg/1.2), dense=ramp(1.4,2.6,airKg/1.2);

    // ---- the lives that pay here
    Life& l=o.life; { double* v[]{&l.run,&l.climb,&l.swim,&l.dig,&l.browse,&l.fly}; const double pays[]{.90*(1-.85*wet)*(1-.45*dry)*(1-heavy)*(1-.35*cold),wet*(.35+1.15*light)*(1-heavy),.78*wet+.40*ramp(.6,.95,sea),.72*dry+.80*cold+.60*heavy,1.15*light*(1-.55*wet)*(1-.55*dry),o.hover.pays ? 1.7 : 0.}; double top=1e-6; for (int i=0;i<6;++i) { *v[i]=std::max(0.,pays[i]+.12)*roll(.35,1.45); top=std::max(top,*v[i]); } for (double* k:v) *k=std::pow(*k/top,2.2); }
    if (kin) l=*kin;
    // Up by day or by night: whichever left the most to the forebears (senses::wakes()): climbers after fruit, diggers after grubs, those who browse, graze or hunt.
    // GIVEN(forebears): a kilogram and a half to forty, by the seed of the people.
    senses::Site here=ground(planet,airKg); here.trees=std::clamp(.75*l.climb+.15*wet,.02,.8); { std::uint64_t z=o.seed^0x6e19b7ull; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; const double size=double((z^z>>31)>>11)*0x1p-53;
        senses::Life w; w.kg=1.5*std::pow(26.,size); w.head=.08*std::pow(w.kg,.29); w.speed=std::min(16.,6*std::pow(w.kg,.2)); w.foeKg=std::min(150.,w.kg*12); w.foeSpeed=12; const double most=std::max({l.run,l.climb,l.dig,l.browse,l.swim}); w.hunts=l.hunt>.5; w.flies=l.fly>.99; w.climbs=!w.flies && l.climb>=most;
        if (w.hunts) { w.foodKg=w.kg*.3; w.search=1; } else if (w.flies || w.climbs) { w.foodKg=.05; w.search=.6; } else if (l.dig>=most) { w.foodKg=.002; w.search=.6; } else if (l.browse>=most) { w.foodKg=.5; w.search=.25; } else if (l.swim>=most) { w.foodKg=.02; w.search=.7; } else { w.foodKg=.3; w.search=.15; w.grazes=w.kg>5; } o.late=senses::wakes(here,w).dark;
        // Where the reckoning says less than two thirds for either half it knows little (tests/Waking.cpp): there the seed tells what the line kept to, night, day or both, by the same odds.
        if (o.late>1/3. && o.late<2/3.) { const double odds=3*o.late-1, lot=double(((z^z>>31)*0x2545f4914f6cdd1dull)>>11)*0x1p-53; if (lot<.6*odds) o.late=.8; else if (lot>1-.6*(1-odds)) o.late=.2; } if (e.locked) o.late=0; l.night=std::clamp((o.late-.40)/.35,0.,1.); }
    const double run=l.run, climb=l.climb, swim=l.swim, dig=l.dig, browse=l.browse, fly=l.fly>.99 ? 1 : 0, night=l.night;

    // ---- size: what the pull lets grow, and what the life wants
    if (fly) { double m=6; while (m<30 && hover(G,airKg,m+1).pays) ++m; o.massKg=m*roll(.80,1); o.heightM=1.02*std::cbrt(o.massKg/12); o.girth=1; o.wings=2; say("Крылья держат его в воздухе","воздух в "+num(airKg/1.2)+" раза плотнее земного, а тяжесть всего "+num(G,2)+" земной"); say("Маленький рост","на весу здесь можно держать килограммов "+num(m,0)+", тяжелее уже нет сил"); }
    else {
        o.heightM=std::clamp(1.72*std::pow(G,-.35)*(1-.12*climb-.15*swim-.09*dig+.05*browse)*(1-.06*night)*roll(.95,1.05),.80,3.2); o.girth=std::clamp(std::pow(G,.52)*(1+.24*cold-.10*hot-.10*night+.05*swim),.60,2.1); o.massKg=66*std::pow(o.heightM/1.72,3)*o.girth*o.girth;
        if (o.heightM>2.1) say("Очень высокий рост","тяжесть "+num(G,2)+" земной, и длинные кости не ломаются"); else if (heavy>.4) say("Низкое широкое тело","тяжесть "+num(G)+" земной: чем ниже рост, тем легче падение"); else if (cold>.5) say("Плотное тело","при "+num(T,0)+" °C среднем широкое тело теряет меньше тепла"); else say("Прямая спина","тяжесть "+num(G,2)+" земной, руки освободились для дела"); }
    const double small=std::pow(o.heightM/1.72,-.30);
    o.head=std::clamp((.150+.034*night+.040*swim+.016*climb+.045*fly+.050*heavy-.026*browse)*small*roll(.97,1.04),.098,.250); o.hip=std::clamp(.497+.036*browse-.085*swim-.060*climb-.125*heavy-.135*fly-.030*dig+roll(-.01,.01),.350,.550);
    o.arm=.442+.080*heavy+.024*climb-.040*fly+.020*dig; o.thick=std::clamp(.051*std::pow(o.girth,.65),.040,.080); o.shoulder=1.05+.14*heavy-.18*night-.10*browse+.03*swim; o.pelvis=.98+.05*swim-.08*night-.05*climb; o.throat=1.06+1.0*heavy-.20*night-.10*fly-.06*swim+.04*cold;
    o.neck=std::clamp((.013+.085*browse*light+.012*dry)*(1-heavy)*(1-.8*swim)*(1-fly),0.,.11); if (o.neck>.06) say("Длинная шея","обзор с высоты и листва, до которой другие не достают"); if (heavy>.5) say("Шея короткая и толстая","голова здесь весит втрое больше, её держат плечи");
    o.belly=fly ? 1 : std::max({.5*heavy,.65*cold,.32*swim}); if (fly) say("Большой живот","полёт съедает много, запас всегда с собой"); else if (cold>.6) say("Запас жира на животе","зимой еды не найти");
    o.stoop=unit(.35*climb+.30*dig*(1-heavy)+roll(-.05,.10)); o.toe=1+1.1*climb+.45*swim+.15*fly; o.web=swim>.5 || fly ? 1 : 0; o.hand=1.08+.62*heavy+.26*fly-.28*browse+.12*dig; o.foot=1+.62*heavy+.28*fly-.20*browse+.18*swim+.10*cold; if (climb>.55) say("Стопы с длинными пальцами","ими до сих пор держатся за ветку"); if (swim>.5 && !fly) say("Перепонки между пальцами","половину дороги они проплывают");
    if (heavy>.45) { o.tail=roll(.20,.27); say("Толстый короткий хвост","третья точка опоры, на нём отдыхают стоя"); } else if (swim>.5 && roll(0,1)<.35) { o.tail=roll(.26,.36); say("Хвост","им правят в воде"); }
    { const double k=roll(0,1); o.fingers=std::clamp(4+(k<.16 ? -1 : k>.80 ? 1 : 0)-(fly || heavy>.6 ? 1 : 0),3,5); if (o.fingers==3) say("Три пальца",heavy>.6 ? "толстые пальцы не ломаются под тяжестью" : fly ? "лишняя кость это лишний вес" : "столько же было у предков, и третий стоит против двух"); }
    { const double k=roll(0,1); if (!fly && climb>.55 && G<.8 && k<.85) { o.arms=2; say("Четыре руки","предки жили в кронах: при "+num(G,2)+" земной тяжести хватались всеми лапами сразу"); } else if (!fly && k<(heavy>.4 ? .30 : .13)) { o.arms=2; say("Четыре руки",heavy>.4 ? "предки ходили на шести лапах, чтобы разделить вес; передние четыре освободились" : "предки бегали на шести ногах; когда они поднялись, четыре освободились"); } }

    // ---- what its forebears noticed the world with (Senses.h), against a people of the Earth at the same way of life: the air, the light and the warmth of this planet change what an eye and an ear pay
    double& sharp=o.sharp; double listens=1; { const auto felt=[&](const senses::Site& at) { senses::Life w; w.kg=o.massKg; w.head=o.head*o.heightM; w.speed=fly ? 9 : 6; w.foeKg=60; w.foeSpeed=14; w.foodKg=browse>.6 ? 1 : .2; w.search=.6; w.night=night; w.flies=fly>0; w.climbs=climb>.5; w.hunts=l.hunt>.5; auto s=senses::grown(at,w); s.dark=at.dark>0 ? o.late : 0; return s; };
        senses::Site home=here; home.light=home.air=home.bar=home.g=1; home.air=1.2; home.C=15; home.sound=340; home.dark=.5; home.night=1; home.hours=24; home.swing=daily::swing({}).air; home.wind=3;
        o.sense=felt(here); const auto ours=felt(home); sharp=std::clamp(o.sense.eye/std::max(ours.eye,1e-4),.5,2.); listens=std::clamp((o.sense.ear/(o.head*o.heightM)+.25)/(ours.ear/(o.head*o.heightM)+.25),.4,2.); }

    // ---- the head
    const double wideSky=std::max({run,browse,dry})*(1-climb)*(1-night);
    o.eye=std::clamp(.074+.036*night+.012*climb+.010*fly+.022*swim-.010*heavy-.006*dig+.006*run*(1-uv)+.030*std::log(sharp)+roll(-.005,.005),.056,.112); o.eyeX=.156+.072*swim+.014*night+.014*wideSky+.014*fly; o.eyeY=-.015+.115*swim*(1-night)-.072*night+.055*fly; o.aside=std::clamp(.17+.10*wideSky+.14*dry+.20*swim+.06*fly-.05*climb+.05*night+roll(-.03,.03),.12,.44); o.lid=std::clamp(.49-.11*dry*uv-.06*heavy+.03*night,.36,.54);
    o.pupil=dry>.5 && uv>.2 && night<.4 ? 2 : night>.7 ? 1 : night>.35 ? 3 : 0; if (night>.7) say("Огромные тёмные глаза",dim>.5 ? "звезда даёт мало видимого света" : "предки выходили ночью"); else if (night>.35) say("Узкие зрачки","предки охотились в сумерках, а днём прикрывали глаза"); else if (o.pupil==2) say("Поперечные зрачки и тяжёлые веки","видят весь горизонт и не слепнут от света"); else if (climb>.55) say("Большие глаза смотрят вперёд","прыжок требует точно видеть расстояние"); else if (swim>.5) say("Глаза высоко на голове","предки сидели в воде по самые глаза"); else if (o.eye>.076) say("Большие глаза","предки кормились на рассвете и на закате");
    { roll(0,1); if (wideSky>.6 && senses::first(here,false)>2) { o.eyes=4; say("Вторая пара глаз","малые глаза смотрят в стороны и вверх: на открытом месте беда приходит отовсюду"); } else if ((night>.5 || dig>.7) && T<15) {      // GIVEN(heat-eye): the eye on the crown that the first with a backbone had, turned to warmth where the ground at night is twenty degrees colder than a body
        o.eyes=3; say("Третий глаз на лбу","видит тепло, когда света не хватает"); } else if (swim>.9 && night<.5) { o.eyes=4; say("Вторая пара глаз","одна пара смотрит над водой, другая под водой"); } }
    o.dome=unit(.32+.66*night+.10*climb-.28*heavy-.25*swim+roll(-.06,.10)); if (night>.7) say("Высокий череп","во тьме живут по звуку, и слуховой мозг разросся"); o.back=unit(.06+.30*night+.55*light*(1-fly)*roll(.1,1.5)*(1-.6*swim)); if (o.back>.5) say("Длинный затылок","при малой тяжести большой череп шее не в тягость");
    o.face=.99+.21*swim-.11*browse-.05*night+.10*heavy+.04*fly; o.jaw=std::clamp(.80+.50*heavy+.20*dig-.12*browse-.14*night+.12*fly+.10*swim+roll(-.05,.05),.58,1.4); o.chin=.55+.25*heavy-.30*swim-.20*night; o.brow=unit(.10+.55*heavy+.34*uv*(1-night)-.40*swim-.2*night+.10*dry); if (night>.7) o.brow=0;
    { const double k=roll(0,1), m=browse>.6 ? .75 : run>.6 ? .40 : dig>.6 ? .45 : swim>.6 ? .30 : .2; o.muzzle=fly || night>.7 || k<.45 ? 0 : m*(k-.45)/.55; if (o.muzzle>.22) say("Вытянутое лицо",cold>.4 ? "холодный воздух успевает согреться" : browse>.6 || run>.6 ? "предки щипали траву и листья" : "предки искали еду носом"); }
    const double sip=fly ? roll(0,1) : 0; if ((fly && sip<.45) || (browse>.6 && o.neck<.2 && roll(0,1)<.18)) { o.trunk=fly ? roll(.42,.68) : roll(.70,.95); o.nose=0; say(fly ? "Короткий хобот" : "Хобот",fly ? "предки пили нектар на лету" : "ветку наклоняют, не занимая рук"); }
    else if (dry>.5 || swim>.5 || night>.6) { o.nose=0; if (dry>.5) say("Ноздри закрываются","пыль несёт ветром круглый год"); else if (swim>.5) say("Ноздри закрываются","под водой нос не нужен"); }
    else { o.nose=std::clamp(.38+.55*cold+.10*heavy-.12*climb+roll(-.08,.12),.2,1.); o.broad=std::clamp(.74+.55*wet+.90*heavy-.15*browse+.25*hot+roll(-.06,.12),.6,1.8); if (cold>.5) say("Крупный нос","вдох согревается, прежде чем дойдёт до груди"); }
    o.mouth=std::clamp(.110+.085*swim+.040*heavy-.038*night-.020*browse+.010*dry+roll(-.006,.008),.065,.20); o.low=-.292+.060*swim*(1-night)-.030*fly-.030*night; o.smile=roll(1.0,1.5); o.lips=std::clamp(.80+.15*run-.30*dry-.25*swim-.20*climb*.5+roll(-.12,.12),.4,1.); o.folds=std::clamp(.14+.55*heavy+.40*dry+.50*fly+.06*browse-.05*swim+roll(-.03,.08),.05,.9);

    // ---- what grows on the head
    const double answer=roll(0,1), shown=roll(0,1);      // the same need has more than one answer, and which of them a people has is its own history
    if (swim>.5 && wet>.5 && !fly && answer<.5) { o.gills=roll(.50,.78); say("Перистые жабры за щеками","воздух так влажен, что можно дышать и кожей"); }
    if (dry>.5 && uv>.15 && answer<.34) { o.hood=roll(.85,1.10); say("Капюшон из собственной кожи","прикрывает шею от солнца и хранит жир"); }
    if (heavy>.45 || (dig>.7 && !o.hood && shown<.35) || (dry>.5 && !o.hood && answer>.82)) { o.knobs=roll(.7,1.1); say("Костяные бугры на темени",heavy>.45 ? "принимают удар при падении" : dig>.7 ? "предки рыли головой" : "отводят жар и берегут темя от солнца"); }
    if ((fly && sip>.62) || (!fly && browse>.55 && shown<.62) || (!fly && (run>.7 || climb>.7) && !o.gills && shown>.78)) { o.horns=browse>.55 ? roll(1.1,2.1) : roll(.45,.9); o.curl=roll(-1,1); say(o.horns>1 ? "Два длинных рога" : "Короткие рога",o.horns>1 ? "внутри пустые: разносят голос по долине и отводят тепло" : "ими мерились силой, теперь их украшают"); }
    // Whether there is a coat is reckoned as for any beast; luck only says how thick it is. `lot`: what the dice alone would have given.
    const Worn hide=worn(planet,l,o.massKg,o.heightM,o.seed); double lot=climb>.55 && answer<.6 ? roll(.85,1) : cold>.35 ? roll(.7,1) : 0; if (swim>.5) lot=0; if (fly) lot=sip>.30 && sip<.75 ? roll(.7,1) : 0;
    if (hide.hide.hair>1e-3 && (hide.kind==cloak::Kind::fur || hide.kind==cloak::Kind::feathers)) { o.coat=lot>0 ? lot : std::clamp(.6+hide.hide.hair/.05,.7,1.); say("Короткая шерсть",fly ? "на ветру высоты холодно, а пух почти ничего не весит" : "средняя температура "+num(T,0)+" °C"); }
    if (!o.hood && !o.gills && !fly && !o.horns && swim<.5 && night<.6 && (uv>.25 || cold>.2) && (lot<=0 || cold>.35) && shown<.74) { o.mane=std::clamp(.75+.55*cold+roll(-.2,.45),.5,1.6); if (o.coat && cold<=.35) o.mane=0; else say("Грива",cold>.35 ? "греет голову и шею" : "днём тело остывает само, а макушку надо прикрыть от солнца"); }
    if (!o.hood && !o.gills && heavy<.6) { o.ears=std::clamp((.44*run+.32*climb+.34*fly+.30*browse*(o.horns ? .4 : 1)+.35*dig+.30*night)*listens*roll(.92,1.08)+(swim>.5 && !o.gills ? .30 : 0.),0.,1.); if (o.ears<.16) o.ears=0; else { o.ear=fly || swim>.5 ? 3 : climb>.55 || cold>.5 ? 2 : 1; { const double far=here.trees<.3 ? 1 : 0, small=ramp(.34,.20,o.head*o.heightM); o.point=std::clamp(.35+.35*far*(1-night)+.30*small-.25*hot+roll(-.05,.05),.35,1.); }      // a narrow tip gathers high tones and turns to one side: a small head needs them to tell where from, open ground lets them come; a broad one lets the warmth out
        if (o.ear==1) say(o.ears>.45 ? "Длинные подвижные уши" : "Подвижные уши",hot>.4 ? "отдают лишнее тепло" : "в высокой траве опасность слышно раньше, чем видно"); } }

    // ---- what neither the pull nor the food decides: the few who began a people were built in their own way
    { std::uint64_t y=o.seed^0x3d61f7ull; const auto own=[&](double r) { y+=0x9e3779b97f4a7c15ull; std::uint64_t z=y; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return r*(2*double((z^z>>31)>>11)*0x1p-53-1); };
      const double long_=own(1), wide_=own(1); o.head=std::clamp(o.head*(1+own(.13)),.098,.250); { const double k=1+own(.10); o.heightM*=k; o.massKg*=k*k*k; } { const double was=o.girth; o.girth=std::clamp(o.girth*(1+.20*wide_),fly ? .60 : .74,2.1); o.massKg*=o.girth*o.girth/(was*was); } o.shoulder*=1+own(.10); o.pelvis*=1+own(.09); o.hip=std::clamp(o.hip+.030*long_,.350,.550); o.arm*=1+own(.10); if (heavy<.5 && !fly) o.neck=std::clamp(o.neck+std::max(0.,own(.055)),0.,.11);
      o.face=std::clamp(o.face+.09*own(1)-.11*long_,.78,1.32); o.jaw=std::clamp(o.jaw*(1+own(.30)),.56,1.5); o.chin=std::clamp(o.chin+own(.35),0.,1.); o.dome=std::clamp(o.dome+own(.45),0.,1.); o.back=std::clamp(o.back+std::max(0.,own(.55)),0.,1.); o.brow=std::clamp(o.brow+(night>.7 ? 0 : own(.22)),0.,1.); o.eye=std::clamp(o.eye*(1+own(.17)),.054,.114); o.eyeX=std::clamp(o.eyeX+own(.016),.140,.235); o.lid=std::clamp(o.lid+own(.05),.36,.56); o.mouth=std::clamp(o.mouth*(1+own(.22)),.062,.21); o.lips=std::clamp(o.lips+own(.22),.35,1.); if (o.nose>0) { o.nose=std::clamp(o.nose+own(.24),.18,1.); o.broad=std::clamp(o.broad*(1+own(.24)),.55,1.9); } if (!o.trunk && !o.muzzle && night<.7 && !fly && own(1)>.35) o.muzzle=.12+std::fabs(own(.42)); }

    // ---- the skull itself, where hearing or heat has more to say than the weight of it
    { std::uint64_t y=o.seed^0x5c011ull; const auto own=[&](double a, double b) { y+=0x9e3779b97f4a7c15ull; std::uint64_t z=y; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return a+(b-a)*double((z^z>>31)>>11)*0x1p-53; };
      const double ear=ramp(.35,.95,night)*(.62+.38*dense)*(1-.75*heavy)*(1-.6*swim)*own(.15,1.35), warm=hot*std::max(ramp(.25,.8,wet),ramp(.7,.95,sea))*(1-.55*heavy)*own(.35,1.45);
      if (ear>.38 && !o.horns && !o.trunk) { o.lobes=unit(.42+.85*(ear-.38)); say("Череп шире лица, с плоскими лопастями по бокам",std::string(dim>.5 ? "света мало, дорогу ищут по звуку" : "предки искали добычу в темноте по звуку")+(dense>.4 ? ", а плотный воздух несёт его далеко" : "")+": чем дальше уши друг от друга, тем точнее слышно, откуда он"); }
      if (warm>.42 && !fly) { o.ridge=unit(.52+.8*(warm-.42)); o.across=o.lobes>0 || own(0,1)<.45; say(o.across ? "Высокий плоский череп, как веер" : "Высокий тонкий гребень черепа","при "+num(T,0)+" °C воздух влажный и пот не сохнет; большой мозг отдаёт тепло через тонкий череп, под кожей видны сосуды"); }
      if ((o.lobes>0 || (night>.6 && o.ear)) && own(0,1)<.45) { o.skew=(own(0,1)<.5 ? -1 : 1)*own(.45,1.); say("Одно ухо выше другого","как у сов: по разнице слышно, сверху звук или снизу"); }
      if (o.lobes>0 || o.ridge>0) { if (light>.25 && o.back<.55) { o.back=own(.55,.9); std::erase_if(o.why,[](const Reason& k) { return k.trait=="Длинный затылок"; }); say("Длинный затылок","при малой тяжести большой череп шее не в тягость"); } o.mane=o.horns=o.knobs=o.hood=0; std::erase_if(o.why,[](const Reason& k) { return k.trait=="Грива" || k.trait=="Короткие рога" || k.trait=="Два длинных рога" || k.trait=="Костяные бугры на темени" || k.trait=="Капюшон из собственной кожи"; }); if (o.lobes>0 && !o.ear) { o.ear=2; o.ears=own(.16,.30); o.point=.5; } else if (o.lobes>0) o.ears=std::min(o.ears,.34); } }

    // ---- the forebears who lived by large prey: a face made to seize, and to stay unseen until then. Drawn apart from all the rest, so that the others keep their numbers
    { std::uint64_t y=o.seed^0x4a77e5ull; y+=0x9e3779b97f4a7c15ull; std::uint64_t z=y; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; const double luck=.45+.90*double((z^z>>31)>>11)*0x1p-53;
      const double h=l.hunt=o.trunk ? 0 : ramp(.72,.92,(.40+.60*std::max({night,.75*run,.55*swim}))*(1-.9*browse)*(1-fly)*luck), blind=h*ramp(.35,.85,night*dim), to=h; const auto mix=[](double a, double b, double t) { return a+(b-a)*t; };
      if (h>.25) {
        o.aside=mix(o.aside,.05,to); o.eyeX=mix(o.eyeX,.128,to); o.stern=mix(-.22,.95,to); o.deep=to; o.lid=mix(o.lid,.27,to); o.brow=std::max(o.brow,.35+.60*h); say("Глаза смотрят прямо вперёд","предки охотились: двумя глазами сразу виднее, сколько осталось до добычи"); say("Тяжёлые надбровья, глаза глубоко","добыча отбивается, и кость закрывает глаза от удара");
        o.jaw=std::max(o.jaw,mix(o.jaw,.92,to)); o.mouth=std::max(o.mouth,mix(o.mouth,.122,to)); o.muzzle=std::max(o.muzzle,.42*h); o.chin=mix(o.chin,.85,to); o.folds=std::max(o.folds,.30+.45*h); o.smile=mix(o.smile,-1.3,to); say("Широкие челюсти","держат добычу крупнее себя; от мышц укуса по щекам идут складки и опущены углы рта"); o.fangs=h; o.lips=mix(o.lips,.35,to); say("Зубы на виду","длинным зубам тесно за губами");
        o.girth*=1-.14*h; o.massKg*=(1-.14*h)*(1-.14*h); o.thick*=1-.08*h; o.belly*=1-h; say("Худое жилистое тело","к добыче подкрадываются часами, лишний вес шумит"); o.coat=o.mane=0; std::erase_if(o.why,[](const Reason& k) { return k.trait=="Короткая шерсть" || k.trait=="Грива" || k.trait=="Запас жира на животе" || k.trait=="Большие глаза"; });
        if (blind>.3) { o.eye=std::max(.040,o.eye*(1-.36*blind)); o.pupil=3; std::erase_if(o.why,[](const Reason& k) { return k.trait=="Огромные тёмные глаза" || k.trait=="Узкие зрачки"; }); say("Глаза почти исчезли","в темноте добычу слышно и чуют раньше, чем видно"); }
        if (h>.6) o.pupil=3;
        o.black=h*std::max(.55,ramp(.3,.8,night)); say(o.black>.75 ? "Почти чёрная кожа" : "Кожа темнее обычного",night>.5 ? "светлого охотника добыча заметит и при звёздах" : uv>.4 ? "звезда жжёт, а в тени тёмного не видно" : "ждут в тени, и светлого там видно издалека"); } }

    // ---- the finish of the head: each drawn apart from all the rest, so that the others keep their numbers
    { std::uint64_t y=o.seed^0x7e55e5ull; const auto own=[&](double a, double b) { y+=0x9e3779b97f4a7c15ull; std::uint64_t z=y; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return a+(b-a)*double((z^z>>31)>>11)*0x1p-53; }; const auto smoothly=[&](double x, double a, double b) { return ramp(a,b,x); }; const auto drop=[&](std::initializer_list<const char*> of) { std::erase_if(o.why,[&](const Reason& k) { return std::any_of(of.begin(),of.end(),[&](const char* t) { return k.trait==t; }); }); };
      const double open=std::max({run,.9*browse,.8*dry}), warm=std::max(hot,.75*uv), luck=own(.45,1.5), need=(.30+.70*open)*(.40+.60*warm)*(1-cold)*(1-.8*swim)*(1-night*.7)*luck, day=(1-ramp(.25,.6,night))*(1-dim)*(1-fly);
      if (need>.52 && !fly && !o.trunk && l.hunt<=.25 && o.lobes<=0 && o.ridge<=0) {
        const double k=own(0,1); o.locks=k<.30 ? 1 : k<.62 ? 2 : k<.82 ? 3 : 0; o.mids=!o.locks ? 2+int(own(0,1.999)) : o.locks<3 && own(0,1)<.5 ? 1 : 0; const int all=2*o.locks+o.mids; const double few=smoothly(all,3,6); o.lock=(own(0,1)<.28 ? own(.60,1.15) : own(1.5,3.2))*(1-.45*heavy); o.lockFat=own(.112,.185)*(1-.24*few)*(o.locks ? 1 : .92); o.rise=own(0,1)<.55 ? own(.18,.95)*(1-.6*heavy) : own(0,.08); o.lockCurl=own(0,1)<.5 ? own(-1.3,1.3) : 0; o.lockAhead=own(0,1)<.60; o.rings=own(1.6,6.5); o.ringKind=int(own(0,4.999)); o.ringDark=own(0,1)<.80 ? own(.70,1) : own(.10,.4);
        o.lockFrom=own(.80,1.75); o.lockTurn=std::min(own(.45,1.45),2.75-o.lockFrom); o.lockHigh=o.lockFrom<1.1 ? own(.72,1.10) : own(.25,1.0); o.lockEven=own(-.45,.25); { const double f=own(0,1); o.lockForm=f<.42 ? 0 : f<.62 ? 1 : f<.82 ? 2 : 3; } o.cap=own(0,1)<.5 ? 0 : 1; o.tint=own(0,1);
        o.mane=o.horns=o.knobs=o.hood=o.gills=o.coat=o.ears=0; o.ear=0; o.eyes=2; drop({"Грива","Короткие рога","Два длинных рога","Костяные бугры на темени","Капюшон из собственной кожи","Перистые жабры за щеками","Короткая шерсть","Длинные подвижные уши","Подвижные уши","Вторая пара глаз","Третий глаз на лбу"});
        say("Мясистые косы вместо волос",hot>.3 ? "в них много сосудов: на жаре они отдают лишнее тепло" : "внутри они полые и ловят низкий звук издалека, с открытой равнины"); if (o.rise>.1) say("Косы сначала растут вверх","чем выше начало, тем дальше слышно и тем сильнее обдувает ветер"); if (o.ringDark>.5) say("Полосы на косах","по их рисунку видно издали, кто идёт и сколько ему лет"); }
      if (day>.5 && !o.coat && !o.trunk && l.hunt<=.25 && o.nose>0 && own(0,1)<(o.locks || o.mids ? .75 : .34)) { o.veil=own(.80,1); o.veils[0]=own(1.7,2.9); o.veils[1]=own(1.25,2.05); o.veils[2]=own(-.25,.75); o.veils[3]=own(0,3.999); o.veils[4]=own(0,3.999); o.veils[5]=own(0,2.999); o.veils[6]=own(0,3.999); say("Светлый рисунок на лице","живут большими родами: по рисунку узнают своего раньше, чем услышат голос"); }
      if (day>.4 && l.hunt<=.25 && o.eyes==2 && o.pupil==0 && (o.veil>0 || own(0,1)<.35)) { o.pupil=4; o.lid=std::clamp(o.lid-.23,.21,.29); o.deep=.10; o.aside=std::min(o.aside,.17); o.eye=std::clamp(o.eye,.062,.082); std::erase_if(o.why,[](const Reason& k) { return k.trait=="Большие глаза"; }); say("Видны белки глаз","работают вместе и молча: по глазам видно, куда смотрит другой"); }
      if (night>.50 && o.dome>.64 && l.hunt<=.25 && !o.trunk && !o.horns && !o.hood && !o.coat && o.lobes<=0 && o.ridge<=0) { o.bulb=ramp(.52,.90,o.dome)*own(.7,1.15); o.bulbs[0]=own(.3,1.5); o.bulbs[1]=own(.4,1.5); o.bulbs[2]=own(.2,1.6)*(1+.4*light); o.bulbs[3]=own(0,1)<.65 ? own(.5,1.2) : 0; o.jaw*=.90; o.mane=0; o.eyes=2; o.pupil=1; o.eye=std::clamp(o.eye*1.14,.088,.126); o.lid=std::max(.36,o.lid-.05); o.deep=-.30; o.mouth*=.80; o.smile=own(-.4,.7); o.folds=std::max(o.folds,.35); drop({"Грива","Вторая пара глаз","Третий глаз на лбу","Узкие зрачки"}); if (night<=.7) say("Огромные тёмные глаза",dim>.5 ? "звезда даёт мало видимого света" : "предки выходили ночью"); if (own(0,1)<.68) { o.pleats=2+int(own(0,3.999)); say("Складки кожи на щеках","раздуваются, когда зовут в темноте: у каждого свой голос"); } }
      // Who is chosen and who chooses: where many live together in the open, one sex is seen more; where each pair is alone, both look alike.
      o.apart=std::clamp((.30+.70*open)*(1-.5*dim)*own(.55,1.40),0.,1.); o.larger=own(0,1)<.62 ? 1 : -1; o.showy=own(0,1)<.68 ? 1 : -1; if (o.apart>.45) say(o.showy>0 ? "Мужчины ярче женщин" : "Женщины ярче мужчин",o.showy>0 ? "живут большим родом, и выбирают женщины: яркого видно издалека" : "детей растят мужчины и сидят с ними тихо, а выбирают они ярких"); }

    // ---- the skin
    o.dark=unit(.12+.80*uv+.10*wet-.25*dim); o.gloss=swim>.5 ? 1 : 0; o.plates=unit(std::max(dry,heavy)*(1-swim)+(cold>.5 ? .2 : 0)); if (o.black>.3) { o.gloss=std::max(o.gloss,1.1*o.black); o.plates*=1-.85*o.black; say("Блестящий гладкий покров",dense>.4 ? "в плотном воздухе шорох слышно далеко, а гладкая твёрдая кожа не шуршит" : "ни шерсти, ни складок: ничто не шуршит и не цепляется"); } o.veins=(dim>.5 || o.ridge>0 ? 1 : 0)*(1-.6*o.black); o.saddle=unit(.85*dry*uv+.25*uv*(1-wet)); o.pale=std::clamp(.28+.35*climb+.45*swim+.45*dry+.45*heavy+.45*fly-.05*browse,.2,.85);
    const double cover=std::max({climb,swim,fly,.8*heavy}); { const double k=roll(0,1); if (k<.35+.45*cover) { o.spots=roll(.55,.85); o.spot=roll(.016,.022)+.012*std::max(heavy,fly)+.008*swim; o.core=fly || heavy>.5 || roll(0,1)<.25 ? roll(.35,.55) : 0; } else if (k<.62+.3*browse) { o.bands=roll(.6,.85); say("Полосы на коже",browse>.5 ? "в роще высоких стволов они прячут силуэт" : "издали по ним узнают своих"); } if (browse>.7 && !o.bands) { o.bands=roll(.6,.8); o.spots=0; say("Полосы на коже","в роще высоких стволов они прячут силуэт"); } }
    const double scaly=o.plates; if (run>.5 && !scaly) o.strokes=roll(.6,1); if (o.bands && roll(0,1)<.7) o.stripe=1; if (dry>.5 || roll(0,1)<.12) o.eyeband=roll(.7,1); if (swim>.5 || roll(0,1)<.2) o.bib=roll(.6,1); if (o.veil>0) o.strokes=o.stripe=o.eyeband=o.bib=0; if (o.bulb>0) { o.strokes=o.stripe=o.bands=0; std::erase_if(o.why,[](const Reason& k) { return k.trait=="Полосы на коже"; }); } 
    // What hides a beast here hides them; what is left of marks tells one's own from afar, and is as strong as that is worth. Their form is luck: any would do. Back and belly as the light asks.
    { const auto& q=hide.looks; const auto l=[](const cloak::RGB& c) { return .3*c[0]+.6*c[1]+.1*c[2]; }; const double over=l(q.belly)/std::max(l(q.back),1e-3), told=unit(q.signShare/.06); const auto silent=[&] { std::erase_if(o.why,[](const Reason& k) { return k.trait=="Полосы на коже"; }); };
      if (o.black<=.3) { o.plates=hide.kind==cloak::Kind::scales || hide.kind==cloak::Kind::plates ? 1 : unit((hide.hide.horn-1.2e-4)/1.6e-4)*(1-swim); o.saddle=unit((over-1.15)/1.5); o.pale=std::clamp(.2+.35*(over-1),.2,.85); o.dark=unit(1-1.7*l(q.back)); }
      if (o.veil<=0 && o.bulb<=0) { if (q.marks!=cloak::Marks::plain) { silent(); const double much=.5+.45*q.contrast; if (q.marks==cloak::Marks::stripes) { o.bands=much; o.spots=o.core=0; } else { o.spots=much; o.spot=std::clamp(.5*q.grain/o.heightM,.012,.045); o.bands=o.stripe=0; } } else { o.spots*=told; o.bands*=told; o.strokes*=told; o.eyeband*=told; o.bib*=told; if (told<.25) { o.spots=o.core=o.bands=o.stripe=o.strokes=o.eyeband=o.bib=0; silent(); } else for (auto& k:o.why) if (k.trait=="Полосы на коже") k.reason="издали по ним узнают своих"; } } }
    if (o.saddle>.4) say("Тёмная спина и светлый живот","солнце бьёт сверху"); if (o.black>.3) {} else if (dim>.5) say("Светлая кожа","ультрафиолета почти нет, прятаться от него незачем"); else if (o.gloss) say("Влажная гладкая кожа","дождя выпадает "+num(rain,0)+" мм в год");
    { const auto ore=cloak::metals(e); const auto b=cloak::blood(e,ore.iron,ore.copper,!other || o2>=.10); o.blueBlood=b.copper; if (b.copper) say("Голубая кровь",b.why==cloak::Blood::cold ? "медь носит кислород на холоде лучше железа" : b.why==cloak::Blood::air ? "медь удерживает кислород там, где его мало" : "меди в здешней породе больше, чем железа, по земной мерке"); }
    if (fly && o.trunk>0) burly(o,G,airKg); if (!other) wild::look(o,rain,T,airKg/1.2); return o;
}

} // namespace aiverse::genesis::upright
