#pragma once
// GENESIS, where the mind of a people lives: in one head, shared out among a pack of small bodies, in a colony whose bodies have grown together, or in two kinds
// that cannot live apart. Included by Minds.h, called once at the end of minds::look. The bodies that come of it: MindBand.h.
//
// One reckoning for all four: how much flesh it takes to feed the thinking, how much food that flesh finds, whether the parts hear one another fast enough to
// be one, and what a fall, the cold or a death takes from them. The best of the four is taken; a throw of the dice, each visitor's own, tips it where they are close.
//
//   feeding    our brain burns 20 W, 19 to 24 % of what we make at rest (Kuzawa et al. 2014, Herculano-Houzel 2011); a warm body makes 3.4 M^0.75 W (Kleiber). So
//              a mind alone needs some 70 kg. Shared out among N bodies each needs less, but together they eat more than the one: a pack pays for itself elsewhere.
//   fed        whoever is fed by another may give its brain more: a child of four or five 66 % of the rate at rest (Kuzawa et al. 2014, by glucose), the elephantnose
//              fish 60 % of its oxygen (Nilsson 1996; it is cold-blooded, which makes the rest of it cheap). Six tenths here.
//   finding    how far a beast walks in a day hardly goes by its weight (Pearce et al. 2013, 82 primates). Bodies abreast see a wider strip, and no wider than the
//              distance they can still think across.
//   hearing    a thought must reach every part within 25 ms, as long as it takes between the halves of our own brain: Ringo et al. 1994. Sound in this very
//              air (its speed from pressure and density) or in water, or light, says how far apart they may stand; what the voice carries, how many they may be.
//   cold       a mammal of m grams keeps warm at rest down to 3.14 m^0.19 degrees below its own warmth (Riek and Geiser 2013); small ones pay sooner.
//   carrying   a horse carries a fifth of its weight with ease (Powell et al. 2008).
//   flying     no pack hovers; how heavy a body a beating wing lifts here: flies() below.
//   colonies   siphonophores are such: one gut, and bodies that swim, bodies that eat, bodies that breed (Church et al. 2015). None of them thinks.
//
// GIVEN, for want of a measurement: 2000 bits a second that a body born to it can say in our air, against 39 of our speech (Coupe et al. 2019); 250 from each to
// each for one mind and not a crowd, 25 times what a man's own decisions carry (Zheng and Meister 2025); two heads for every memory; 1.5 W of every head for its own
// body, as much as the whole brain of a macaque, and 0.3 to 1.2 W for each it listens to; hidden food is seen from 10 m; how readily each life grows together or lives in
// packs (habit below), how much a hard fall, thin food and cold weigh against one another. Whether many bodies can be one mind at all nobody knows.
//
// Reads Shape and the numbers of the planet, writes Shape. No engine, no pictures.

namespace aiverse::genesis::minds {

/// What of the planet decides it; shares are 0..1.
struct Causes { double G=1, airKg=1.2, pressurePa=1.013e5, warmC=15, dry=0, cold=0, dim=0, heavy=0, wet=0, oxygen=.21; };
namespace wits {
inline constexpr double kMind=20, kOwn=.24, kFed=.60, kStep=.025, kEach=250, kTwice=.30, kSelf=1.5, kHear=.40, kSee=10;      // W; shares of a body for its brain, alone and fed by another; s; bits/s; what the second copy of every memory costs; W to run a body of one's own and to follow each of the others; m
inline double rest(double kg) { return 3.4*std::pow(kg,.75); }
/// The smallest body that feeds so much thinking.
inline double feeds(double watts, double share) { return std::pow(watts/(share*3.4),4./3); }
/// The heaviest body a beating wing still lifts, kg: 16 on Earth, where the largest birds are (Norberg and Norberg 2012, after Pennycuick). The power it takes goes by
/// G^1.5 m^(1/6) rho^-.5 for every kilogram, the power muscles give by the beat, G^.5 m^(-1/6) rho^-.375; where they meet m goes by G^-3 rho^.375.
inline double flies(const Causes& c) { return 16*std::pow(c.airKg/1.2,.375)*std::pow(c.G,-3); }
struct Link { double metres=0, bits=0; const char* by=""; };
/// How the parts hear one another: how far a thought gets in time, how much of it.
inline Link link(const Causes& c, bool under, bool glows) {
    const double speed=under ? 1500 : std::sqrt(1.4*c.pressurePa/std::max(.02,c.airKg)), loud=under ? 1 : speed*c.airKg/415; Link o{speed*kStep,2000*std::log2(1+1000*loud*loud)/std::log2(1001.),under ? "звуком в воде" : "звуком"};
    if (glows) { const double bits=3000*(under ? .8 : 1)*std::exp(-c.airKg/1.2/12); if (bits>o.bits) o={under ? 20. : 60.,bits,"вспышками кожи"}; } return o; }
}

/// Settles where the mind of o lives and makes the body fit. other(n): the n-th other people this planet could have raised, never one of many bodies.
inline void settle(Shape& o, const Causes& c, const std::function<Shape(int)>& other) {
    enum { Sea, Ring, Herd, Hard, Crawl, Wing, Root, Bag, Swarm }; const Ways& w=o.ways; const double life[]{w.sea,w.ring,w.herd,w.hard,w.crawl,w.wing,w.root,w.bag,w.swarm}; int first=0; for (int i=1;i<9;++i) if (life[i]>life[first]) first=i; if (c.warmC<-24) first=Sea; double next=0; for (int i=0;i<9;++i) if (i!=first && i!=Bag && i!=Root) next=std::max(next,life[i]);
    std::uint64_t x=o.seed^0x3175ull; const auto roll=[&](double a, double b) { x+=0x9e3779b97f4a7c15ull; std::uint64_t z=x; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return a+(b-a)*double((z^z>>31)>>11)*0x1p-53; };
    const auto ramp=[](double a, double b, double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3-2*t); }; const auto num=[](double v, int places=0) { const double k=std::pow(10.,places); const long n=std::lround(v*k); std::string s=std::to_string(n/long(k)); if (places && n%long(k)) s+=","+std::to_string(n%long(k)); return s; };
    const bool under=o.home==Home::seabed; const double scarce=std::clamp(.12+.60*c.dry+.40*c.cold+.35*c.dim-.15*c.wet,0.,1.), alone=wits::feeds(wits::kMind,wits::kOwn), fall=under || o.lift>0 ? 0 : .38*ramp(1.05,2.2,c.G); const auto link=wits::link(c,under,o.core>0);
    const double dense=o.massKg/(o.heightM*o.heightM*o.heightM)/(first==Swarm ? .35 : 1);      // kilograms of a body of this build a metre tall
    const auto warm=[&](double kg) { return under ? 1. : std::max(1.,(37-c.warmC)/(3.14*std::pow(kg*1000,.19))); };
    // ---- the four
    const double hears=wits::kHear*roll(.75,3); struct Many { double worth=0, kg=0; int n=0; double one=1, strip=1, eats=1; } pack; for (int n=3;n<=11;++n) { const double kg=wits::feeds(wits::kMind*(1+wits::kTwice)/n+wits::kSelf+hears*(n-1),wits::kOwn), each=link.bits/(n-1), one=std::min(1.,each/wits::kEach), strip=1+std::min(link.metres,(n-1)*2*wits::kSee)/(2*wits::kSee), eats=n*wits::rest(kg)/wits::rest(alone), finds=strip/eats, worth=(1-scarce+scarce*std::sqrt(finds))*one*one/(warm(kg)/warm(alone))*(1-.4*fall)*(1+.04*std::log2(n/3.))*std::pow(eats,-.12); if (worth>pack.worth) pack={worth,kg,n,one,strip,eats}; }      // finds: how much wider a strip they look over, for how much more they eat; the last two: of many bodies fewer minds die with one, and the more one mind eats, the fewer of them a land can feed
    static constexpr double grows[]{.72,.40,.10,.14,.66,0,.98,.76,.46};      // how readily the young of each life stay on the parent: those that bud do, those that hatch and run do not
    const double single=first==Swarm ? 0 : 1-fall, many=first==Bag || first==Root ? 0 : (.40+.60*w.swarm)*pack.worth, grown=grows[first]*(under || o.lift>0 ? 1 : 1-.55*ramp(.5,1.6,c.G))*(1+.55*scarce), both=(first==Herd || first==Hard || first==Ring || (first==Sea && under)) && !o.still && o.lift<=0 ? (.30+.42*next)*(1+.40*c.cold+.45*c.heavy+.35*scarce) : 0;
    const double say_[]{single*roll(.86,1.16),many*roll(.80,1.22),grown*roll(.80,1.22),both*roll(.80,1.22)}; int best=0; for (int i=1;i<4;++i) if (say_[i]>say_[best]) best=i;
    o.swarm=1; o.linkM=link.metres; std::vector<upright::Reason> why; const auto say=[&](std::string a, std::string b) { why.push_back({std::move(a),std::move(b)}); }; const auto drop=[&](std::string_view head) { std::erase_if(o.why,[&](const auto& r) { return std::string_view(r.trait).starts_with(head); }); }; drop("Один ум на");
    const auto bodies=[](int n) { return std::to_string(n)+(n%10==1 && n!=11 ? " тело" : n%10>1 && n%10<5 && (n<10 || n>20) ? " тела" : " тел"); };
    if (best==3) {      // ---- two kinds: one that carries, one that thinks
        const double kg=wits::feeds(wits::kMind,wits::kFed); Shape m; for (int i=0;i<24 && !m.present;++i) { Shape q=other(i); double most=0; const double l[]{q.ways.sea,q.ways.ring,q.ways.herd,q.ways.hard,q.ways.crawl,q.ways.wing,q.ways.root,q.ways.bag,q.ways.swarm}; int k=0; for (int j=0;j<9;++j) if (l[j]>most) { most=l[j]; k=j; } if (q.present && (q.home==Home::seabed)==under && k!=first && !q.still && k!=Bag && k!=Swarm && q.lift<=0 && q.rock<=0 && q.drums==0 && q.arms>1) m=std::move(q); }
        if (!m.present) best=say_[0]>0 ? 0 : 1; else {
            const double bears=.20/std::sqrt(std::max(.3,under ? .4 : c.G)), need=kg/bears, now=o.massKg, big=std::max(now,need); o.heightM*=std::cbrt(big/now); o.massKg=big; m.heightM*=std::cbrt(kg/m.massKg); m.massKg=kg; m.dome*=1.16; m.legs=std::min(m.legs,6); m.cloak=0; m.vanes=0; m.shell*=m.shell>0 ? .8 : 1; m.spare=0; m.crown=0;
            // The strong one no longer needs a large head or fine fingers, the other neither long legs nor a large gut.
            o.dome*=.74; o.high=std::min(o.high,1.05); o.crown=0; o.spare=std::min(o.spare,2); o.arms=std::min(o.arms,2); o.waist=std::max(o.waist,.86); o.fan=std::clamp(o.fan,1.,1.4); o.armThick=std::min(o.armThick*1.35,.34*o.wide); o.leg*=1.12; o.tips=std::min(o.tips,3); o.crests=0; o.sac=0; o.cloak=0; o.stalk*=.7; o.pouches=2; o.harness=false; drop("Гребень"); drop("Горловой"); drop("Венец"); drop("Четыре руки"); drop("Сложенные крылья"); o.vanes=o.lift>0 ? o.vanes : 0;
            say("Два вида, один народ","один думает и мастерит, другой носит, греет и кормит обоих; порознь они гибнут"); say("Умный весит всего "+num(kg)+" кг","мозг берёт 6 десятых его сил, свою еду такому не добыть; одиночке с таким умом нужно "+num(alone)+" кг");
            say("Сильному большой мозг не нужен",c.cold>.35 ? "на морозе малыш остыл бы сам, а на тёплой спине ему хватает еды" : c.heavy>.35 ? "при тяжести "+num(c.G,1)+" земной падать опасно, и малыш держится за того, кто не падает" : scarce>.35 ? "еды мало, до неё далеко, и дорога на чужой спине почти ничего не стоит" : "он чует еду и дорогу, а решает за двоих всадник"); o.mate.push_back(std::move(m)); } }
    if (best==1) {      // ---- one mind in many bodies
        o.swarm=pack.n; o.unitKg=pack.kg; o.unitM=std::cbrt(pack.kg/dense); o.massKg=pack.kg*pack.n; o.heightM=o.unitM/.52; o.one=pack.one; o.dome=std::max(o.dome,1.12*std::cbrt(1.35*(1+wits::kTwice)/pack.n/4190)/o.unitM); if (first!=Swarm) { o.arms=std::min(o.arms,2); o.spare=0; o.crown=0; o.cloak=0; o.pouches=0; o.harness=false; o.beads=false; drop("Четыре руки"); drop("Венец"); }
        o.keeps=pack.n/2; say("Один ум на "+bodies(pack.n),"одному телу с таким умом нужно "+num(alone)+" кг, а здесь каждое весит "+num(pack.kg,pack.kg<10 ? 1 : 0)+" кг: мозг поделён, и память лежит сразу в двух головах");
        say(scarce>.35 ? "Ищут еду порознь, думают вместе" : c.heavy>.35 ? "Малые тела не разбиваются" : "Много глаз и рук у одного ума",scarce>.35 ? "в ряд они видят полосу в "+num(pack.strip,1)+" раза шире, чем один; но и едят вместе в "+num(pack.eats,1)+" раза больше одиночки" : c.heavy>.35 ? "при тяжести "+num(c.G,1)+" земной большое тело гибнет от падения, малое встаёт" : "одни держат, другие делают, третьи смотрят по сторонам; за это они едят в "+num(pack.eats,1)+" раза больше одиночки");

        // Wings: no pack hangs in the air, bodies of tens of kilograms cannot. They fly where a beating wing still lifts them, and stand to work.
        if (o.lift>0) { const double lifts=wits::flies(c); o.lift=0; o.legs=std::max(o.legs,4); o.clear=std::max(o.clear,.20); drop("Висят в воздухе"); drop("Сложенные крылья"); if (pack.kg<=lifts) say("Летают, но не висят на месте","крылья поднимут здесь тело до "+num(lifts)+" кг, это весит "+num(pack.kg)+" кг; висеть в воздухе может только совсем малый зверь"); else say("Крылья уже не поднимают","здесь взлетело бы тело до "+num(lifts)+" кг, а это весит "+num(pack.kg)+" кг: мозг отяжелил его"); }
        say("Держатся не дальше "+num(o.linkM)+" м","мысли идут "+std::string(link.by)+", и дальше ответ приходит слишком поздно; отставший глупеет, пока не вернётся"); say("Гибель одного не смерть","ум теряет "+std::to_string(std::lround(100./pack.n))+" % и растит нового; когда нет половины, это уже другой, простой ум"); }
    if (best==2) {      // ---- bodies grown together
        const double kg=std::clamp(roll(8,15)*std::pow(under ? .5 : c.G,-.25),6.,18.); auto& z=o.zooids; z[0]=std::clamp(int(std::ceil(wits::kMind/(wits::kFed*wits::rest(kg)))),1,3); z[3]=2; const bool rooted=o.still, floats=o.lift>0; const double load=(under || floats ? 5 : 3/c.G); z[1]=z[2]=2; for (int i=0;i<4;++i) { const int n=z[0]+z[1]+z[2]+z[3]; z[1]=rooted ? 0 : std::clamp(int(std::ceil(n/load)),under || floats ? 2 : 3,floats ? 4 : 6); z[2]=std::clamp(int(std::ceil(n*2/(8*(1-.55*scarce)))),1,4); } const int n=z[0]+z[1]+z[2]+z[3];
        o.colony=n; o.unitKg=kg; o.unitM=std::cbrt(kg/dense); o.massKg=kg*n; o.heightM=o.unitM*(rooted ? 1.5 : 1.75); if (floats) { o.bagM3=o.massKg/(z[1]*c.airKg*.9); o.heightM=o.unitM*2.05+1.3*std::cbrt(o.bagM3); }      // Archimedes; a tenth of what the air gives goes to the gas and the skin
        o.crown=0; o.spare=0; o.cloak=0; o.pouches=0; o.harness=false; o.beads=false; drop("Венец"); drop("Почти не сходят"); if (o.lift>0) drop("Крупное лёгкое");
        const auto count=[](int k, const char* one_, const char* few) { return std::to_string(k)+" "+(k==1 ? one_ : few); };
        say("Срослись из "+std::to_string(n)+" тел","дети отпочковались и остались на родителе: общая кровь и общие нервы, поэтому и ум один"); say(count(z[0],"думает, ","думают, ")+(rooted ? "" : count(z[1],floats ? "держит в воздухе, " : "ходит, ",floats ? "держат в воздухе, " : "ходят, "))+count(z[2],"ест, ","едят, ")+count(z[3],"мастерит","мастерят"),std::string("каждое тело умеет одно и кормится через других: ")+(!rooted && !under && !floats ? "сколько нужно ходячих, решает тяжесть "+num(c.G,1)+" земной, а едоков тем больше, чем реже еда" : "едоков тем больше, чем реже еда"));
        if (floats) say("Пузыри больше всех остальных","каждый по "+num(o.bagM3,o.bagM3<10 ? 1 : 0)+" м³: кубометр воздуха весит здесь "+num(c.airKg,1)+" кг, и меньшие не подняли бы "+num(o.massKg)+" кг");
        say("Потерянное тело отрастает","связь идёт по нервам и не рвётся, зато разойтись они не могут: дом у них один на всех, и двери в нём широкие"); if (rooted) say("Стоят на общих корнях","родитель и дети растут из одного места, как роща из одного корня"); }
    o.wits=best==1 ? Wits::pack : best==2 ? Wits::colony : best==3 ? Wits::pair : Wits::one; o.why.insert(o.why.begin(),std::make_move_iterator(why.begin()),std::make_move_iterator(why.end())); }

} // namespace aiverse::genesis::minds
