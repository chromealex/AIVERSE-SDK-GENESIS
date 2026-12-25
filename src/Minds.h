#pragma once
// GENESIS, who thinks on a planet when it is nobody like us, and why it is built so. No engine and no pictures here; the bodies: MindBody.h.
//
// A mind asks for little: something to hold and to make things with, senses, a way to speak to one another, a large brain or what does its work, a long life
// with a childhood in it. It does not ask for two legs and a face. So the body comes from the forebears: the beasts of this very planet (Forebear), those of
// its sea, and what grows. Which of these lives leads to a mind here is weighed by the planet (Ways); the body, what it stands on, the arms, the eyes, the
// covering and the speech are then reckoned each by itself, so that any of them may meet any other. Each leaves its reason in words.
//
// Craft: not every people can keep a fire. Under water there is none; below some 16 parts of oxygen in a hundred nothing burns, above 35 everything does. What
// they use instead is reckoned here too, for whoever builds their houses and reckons their history.
#include "Fire.h"
#include "Upright.h"

namespace aiverse::genesis::minds {

/// A beast of the planet, as far as it says what its thinking kin would be built like.
struct Forebear { enum Kind { walker, radial, serpent, flyer, floater } kind=walker; int legs=2, eyes=2; bool hard=false, shield=false, stalk=false; double share=1; };      // legs: pairs, of a radial one single
/// How far each life leads to a mind here, 0..1; the strongest is 1.
struct Ways { double sea=0, ring=0, herd=0, hard=0, crawl=0, wing=0, root=0, bag=0, swarm=0; };
enum class Home { land, shore, seabed, air };
enum class Heat { fire, water, thin, rich };                                    // why no fire, if none
struct Craft { Heat heat=Heat::fire; std::string why, instead, shelter, light, metal; };       // in words
struct Shape {
    bool present=false; upright::No no=upright::No::none; std::uint64_t seed=0; Ways ways; Home home=Home::land; Craft craft; double heightM=1.5, massKg=60, speed=1;
    // Lengths are shares of the height; the names are those of Form in Creature.h.
    int axis=0; double clear=.2, wide=.2, deep=.2, waist=.8, dome=.14, high=1, sweep=0, length=.8, pitch=1.1, snout=0, tail=0;
    int legs=0, legKind=0, toes=3; double reach=.3, leg=.05, knee=.3; int arms=2, armKind=1, tips=3, spare=0; double arm=.5, armThick=.03, armAt=.62, fan=.9;
    int eyes=2; double eyeOut=.45, eyeUp=.15, eye=.10, stalk=0; bool ring=false; double shell=0, crest=0, sac=0, beard=0, vane=0, lift=0; int crests=0, beards=0, vanes=0, leaves=0, swarm=1; bool suckers=false, still=false;
    double mouth=.12, low=-.24, smile=1.2, lid=.5, gloss=0, plates=0, core=0; int pupil=0;
    int cloak=0, belts=1, pouches=1; bool harness=false, beads=false, bands=false;
    std::vector<upright::Reason> why;
};

/// Whether a fire can be kept, and what serves in its place.
inline Craft craft(const biome::Planet& planet, Home home, double starK) {
    Craft o; const auto& e=planet.env; const double share=double(e.oxygen_permille)/10; const bool sun=starK>4300 && double(e.light_permille)>350; const auto num=[](double v) { return std::to_string(std::lround(v)); };
    if (home==Home::seabed) { o.heat=Heat::water; o.why="под водой огонь не горит"; o.instead="горячие источники на дне и едкий сок, который размягчает камень"; o.shelter="стены растят из живого рифа и склеивают известью, крыша не нужна от дождя, но нужна от течения"; o.light="светящиеся водоросли в прозрачных пузырях"; o.metal="медь осаждают из рассола горячих источников, железо почти не знают"; return o; }
    if (!fire::lights(e.oxygen_permille,double(e.pressure_Pa))) { o.heat=Heat::thin; o.why="кислорода в воздухе всего "+num(share)+" %, пламя гаснет"; o.instead=sun ? "вогнутые зеркала собирают свет звезды в одну точку" : "горячие ключи и тёплая земля у вулканов"; o.shelter=sun ? "кирпич сушат на свету, а печь стоит под зеркалом на крыше" : "дома стоят над горячими ключами, тепло идёт по каменным желобам"; o.light="светящиеся грибы и гнилушки"; o.metal=sun ? "медь и стекло плавят под зеркалом" : "куют самородную медь холодной"; return o; }
    if (share>35) { o.heat=Heat::rich; o.why="кислорода "+num(share)+" %: от искры горит даже сырое дерево"; o.instead="печи держат в камне под водой и топят глиняными брикетами"; o.shelter="дома из камня и глины стоят далеко друг от друга, между ними рвы с водой"; o.light="светящийся мох за стеклом"; o.metal="металл плавят легко, но только на островах"; return o; }
    o.why="огонь горит, как на Земле"; o.instead=""; o.shelter="очаг стоит внутри"; o.light="лампы на масле"; o.metal="плавят в печах"; return o; }

inline Shape look(const biome::Planet& planet, std::uint64_t seed, double starK, double ageGyr, double airKg, const std::vector<Forebear>& beasts) {
    const auto body=upright::look(planet,seed,starK,ageGyr,airKg); Shape o; o.seed=seed^0x3a9d1full; if (!body.present) { o.no=body.no; return o; } o.present=true;
    const auto& e=planet.env; const double G=std::max(.05,double(e.gravity_mg)/1000), T=double(e.temperature_C), sea=double(e.ocean_permille)/1000, air=airKg/1.2, heavy=body.heavy, light=body.light, wet=body.wet, dry=body.dry, cold=body.cold, dim=body.dim, o2=double(e.pressure_Pa)/1e5*double(e.oxygen_permille)/1000;
    std::uint64_t x=o.seed; const auto roll=[&](double a, double b) { x+=0x9e3779b97f4a7c15ull; std::uint64_t z=x; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return a+(b-a)*double((z^z>>31)>>11)*0x1p-53; }; const auto luck=[&](double p) { return roll(0,1)<p; }; const auto pick=[&](int a, int b) { return std::min(b,a+int(roll(0,1)*(b-a+1))); };
    const auto ramp=[](double a, double b, double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3-2*t); }; const auto say=[&](std::string a, std::string b) { o.why.push_back({std::move(a),std::move(b)}); }; const auto num=[](double v, int places=1) { const double k=std::pow(10.,places); const long n=std::lround(std::fabs(v)*k), whole=n/long(k), part=n%long(k); std::string s=(v<0 ? "−" : "")+std::to_string(whole); if (places && part) { std::string p=std::to_string(part); while (int(p.size())<places) p="0"+p; while (p.back()=='0') p.pop_back(); s+=","+p; } return s; };

    // ---- whose descendants: the beasts of this planet, its sea, and what stands still
    Forebear of[5]; bool has[5]{}; for (const auto& b:beasts) { const int k=b.hard && b.kind==Forebear::walker ? 4 : b.kind==Forebear::radial ? 1 : b.kind==Forebear::serpent ? 2 : b.kind==Forebear::flyer ? 3 : 0; if (b.kind==Forebear::floater) continue; if (!has[k]) { of[k]=b; has[k]=true; } }
    Ways& w=o.ways; double* v[]{&w.sea,&w.ring,&w.herd,&w.hard,&w.crawl,&w.wing,&w.root,&w.bag,&w.swarm};
    const double pays[]{.55+.75*ramp(.45,.95,sea)-.45*dry,has[1] ? .95-.25*heavy : 0,has[0] ? .72+.40*heavy+.15*dry : 0,has[4] ? .80+.35*ramp(.18,.32,o2)+.15*dry : 0,(has[2] ? .85 : .45)+.35*heavy+.25*wet-.4*cold,has[3] ? .30+.65*light+.45*ramp(1.4,2.6,air) : 0,.30+.42*wet+.25*light+.30*dim-.7*cold-.5*dry,air>1.9 ? .9+.3*light : 0,.42+.25*ramp(.18,.32,o2)+.25*light-.3*cold};
    double top=1e-6; for (int i=0;i<9;++i) { *v[i]=std::max(0.,pays[i])*roll(.35,1.45); top=std::max(top,*v[i]); } for (double* k:v) *k=std::pow(*k/top,2.2); int first=0, second=0; for (int i=0;i<9;++i) if (*v[i]>*v[first]) first=i; second=first ? 0 : 1; for (int i=0;i<9;++i) if (i!=first && *v[i]>*v[second]) second=i;
    enum { Sea, Ring, Herd, Hard, Crawl, Wing, Root, Bag, Swarm };
    const bool ice=T<-24; if (ice && sea<.05) { o.present=false; o.no=upright::No::air; return o; } if (ice) { second=first; first=Sea; }      // where all is frozen only the sea under the ice is left
    // Where they live.
    o.home=ice ? Home::seabed : first==Bag ? Home::air : first==Sea ? (sea>.62 || luck(.35) ? Home::seabed : Home::shore) : (first==Root || first==Hard || first==Crawl) && sea>.80 && luck(.6) ? Home::seabed : Home::land; const bool under=o.home==Home::seabed; const double g=under ? .25 : G; o.craft=craft(planet,o.home,starK);
    if (ice) say("Живут подо льдом","на поверхности "+num(T,0)+" °C, а под льдом вода никогда не замерзает"); else if (under) say("Живут на дне","море занимает "+num(sea*100,0)+" % планеты, и вода держит тело: кости почти не нужны"); else if (o.home==Home::shore) say("Живут у самой воды","в воде рождаются дети, а мастерские стоят на берегу");

    // ---- size
    double tall=std::clamp(1.55*std::pow(std::max(g,.22),-.30)*roll(.85,1.18),.75,2.9); if (first==Hard) tall*=.82; if (first==Swarm) tall*=1.05; if (first==Root) tall*=1.25; if (first==Wing) tall*=.62; if (first==Bag) tall*=1.05; o.heightM=tall; const double stout=std::clamp(std::pow(g,.22),.80,1.25)*(1+.10*cold);

    // ---- what it stands on, and the run of the body
    const double limb=std::clamp(std::pow(g,.30),.72,1.35); switch (first) {
    case Sea: o.axis=0; o.legKind=2; o.legs=pick(5,8); o.clear=roll(.08,.16); o.wide=o.deep=roll(.135,.175)*stout; o.waist=roll(.72,.95); o.dome=roll(.165,.215); o.high=roll(1.0,1.30); o.sweep=roll(.10,.62); o.reach=roll(.24,.34); o.leg=roll(.050,.064)*limb; say("Стоят на "+std::to_string(o.legs)+" мягких опорах","предки ползали по дну, и лишняя нога там нужнее быстрой"); break;
    case Ring: o.axis=0; o.legKind=luck(.25) ? 3 : 1; o.legs=std::clamp(of[1].legs,3,8); o.clear=roll(.24,.40)*(1-.35*heavy); o.wide=o.deep=roll(.19,.25)*stout; o.waist=roll(.74,1.02); o.dome=o.wide*roll(.70,.92); o.high=roll(.62,.85); o.reach=roll(.14,.24)+.05*heavy; o.leg=roll(.036,.044)*limb; o.knee=roll(.10,.20); o.toes=pick(2,3); say("Ноги растут по кругу, их "+std::to_string(o.legs),"здешние звери устроены так же: у них нет ни переда, ни зада"); break;
    case Herd: { o.axis=1; o.legKind=1; const int pairs=std::clamp(of[0].legs>1 ? of[0].legs : heavy>.4 ? 3 : 2,2,4); o.legs=2*pairs; o.clear=roll(.24,.46)*(1-.30*heavy); o.wide=roll(.105,.155)*stout; o.deep=o.wide*roll(.95,1.20); o.waist=roll(.62,.98); o.dome=roll(.090,.150); o.high=roll(.85,1.20); o.length=roll(.40,.66)+.09*(pairs-2); o.pitch=roll(.80,1.45); o.snout=roll(-.3,1.1); o.tail=roll(.10,.40); o.reach=.035+.10*heavy; o.leg=roll(.038,.046)*limb; o.knee=.02; o.toes=pick(2,4); say("Ходят на "+std::to_string(o.legs)+" ногах, а руки растут из груди",heavy>.4 ? "тяжесть "+num(G)+" земной, вес делят все ноги" : "у предков ног было больше, передняя пара освободилась для дела"); break; }
    case Hard: { const bool crab=luck(.35); o.axis=1; o.legKind=3; o.legs=std::clamp(2*of[4].legs,6,8); o.clear=roll(.16,.46); o.wide=roll(.13,.20)*stout; o.deep=roll(.10,.145)*stout; o.waist=roll(.52,.88); o.dome=roll(.095,.160); o.high=roll(.75,.95); o.length=roll(.44,.62); o.pitch=roll(.75,1.40); o.tail=luck(.4) ? roll(.2,.4) : 0; o.reach=roll(.18,.40); o.leg=roll(.024,.040)*limb; o.knee=roll(.05,.28); if (crab) { o.wide*=1.45; o.length*=.62; o.waist*=.72; o.reach*=1.1; o.clear*=.85; } else if (luck(.3)) o.snout=roll(.4,.9); say("Твёрдый покров и "+std::to_string(o.legs)+" ног","кислорода "+num(o2*100,0)+" кПа: его хватает и телу без лёгких, поэтому такие звери здесь выросли крупными"); break; }
    case Crawl: o.axis=1; o.legs=0; o.clear=0; o.wide=roll(.115,.155)*stout; o.deep=o.wide*roll(.78,.95); o.waist=roll(.68,.86); o.dome=roll(.105,.135); o.high=roll(.90,1.1); o.length=roll(.42,.62); o.pitch=roll(1.25,1.5); o.snout=luck(.4) ? roll(.2,.7) : 0; o.tail=roll(.45,.80); say("Ног нет, опираются на всё тело",has[2] ? "предки ползали, как здешние змеевики" : heavy>.4 ? "при тяжести "+num(G)+" земной падать просто неоткуда" : "по мокрой земле скользить легче, чем ходить"); break;
    case Wing: { const bool hangs=G/air<.42 || (light>.5 && air>1.2); o.axis=luck(.5); o.lift=hangs ? roll(.22,.34) : 0; o.vanes=luck(.5) ? 4 : 2; o.vane=roll(.85,1.10); o.legKind=1; o.legs=hangs && luck(.5) ? 0 : o.axis ? 4 : 3; o.clear=o.legs ? roll(.22,.28) : .02; o.wide=roll(.13,.16)*stout; o.deep=o.axis ? o.wide : o.wide*.95; o.waist=.85; o.dome=o.axis ? roll(.13,.16) : roll(.16,.19); o.high=roll(.8,1.); o.length=roll(.38,.48); o.pitch=1.25; o.tail=o.axis ? roll(.3,.5) : 0; o.reach=o.axis ? .05 : .12; o.leg=.026; o.knee=.05; o.toes=3; if (!o.legs) { o.beards=pick(4,6); o.beard=roll(.22,.34); } say(hangs ? "Висят в воздухе на крыльях" : "Сложенные крылья за спиной",hangs ? "воздух плотнее земного в "+num(air)+" раза, а тяжесть "+num(G,2)+" земной" : "предки летали, а потом отяжелели из-за большого мозга: теперь крыльями говорят и греются"); break; }
    case Root: o.axis=0; o.still=true; o.legKind=4; o.legs=pick(5,7); o.clear=.06; o.wide=o.deep=roll(.115,.150)*stout; o.waist=roll(.66,.86); o.dome=roll(.135,.170); o.high=roll(1.1,1.35); o.reach=roll(.26,.38); o.leg=roll(.048,.060); say("Почти не сходят с места",under ? "течение само приносит еду" : dim>.5 ? "света мало, и силы берегут" : "еду даёт свет, а думать можно и стоя; за год делают несколько шагов"); break;
    case Bag: o.axis=0; o.lift=roll(.30,.42); o.legs=0; o.clear=.03; o.wide=o.deep=roll(.25,.31); o.waist=roll(.95,1.1); o.dome=o.wide*roll(.88,1.0); o.high=roll(.70,.90); o.beards=pick(6,9); o.beard=roll(.30,.46); say("Висят в воздухе на мешке с лёгким газом","воздух плотнее земного в "+num(air)+" раза и держит их, как вода"); break;
    default: o.swarm=pick(7,11); o.axis=luck(.6); o.lift=air/G>1.1 ? .01 : 0; o.legKind=3; o.legs=6; o.clear=roll(.20,.28); o.wide=roll(.17,.21); o.deep=o.wide*.8; o.waist=roll(.7,.85); o.dome=roll(.16,.20); o.high=roll(.8,.95); o.length=roll(.40,.52); o.pitch=roll(1.0,1.3); o.reach=roll(.22,.30); o.leg=.026; o.knee=roll(.10,.18); if (o.lift>0) { o.vanes=4; o.vane=.75; } say("Один ум на "+std::to_string(o.swarm)+" тел","мозг каждого мал, но вместе они думают как один и держат орудие вместе"); }

    o.snout=std::max(0.,o.snout);

    // ---- what it holds with: what the first life gives, or the second one
    const auto hands=[&](int way) { return way==Sea ? 2 : way==Hard ? 3 : way==Root ? 4 : way==Bag ? 2 : way==Crawl ? (luck(.6) ? 2 : 1) : way==Swarm ? 3 : way==Ring ? (luck(.5) ? 2 : 1) : 1; }; o.armKind=hands(luck(.28) ? second : first); if (o.armKind==4 && first!=Root) o.armKind=1; if (first==Swarm) o.armKind=luck(.5) ? 1 : 3;
    { const double k=roll(0,1); o.arms=first==Swarm ? 2 : k<.52 ? 2 : k<.70 ? 3 : 4; if (o.axis==1 && o.arms==3) o.arms=luck(.5) ? 2 : 4; if (o.arms==3) o.arms=4; if (o.axis==1 && first==Herd && o.armKind==2 && luck(.5)) o.arms=1; if (o.armKind==3 && o.arms>2) o.arms=luck(.4) ? 4 : 2; }
    if (o.armKind!=2 && o.arms>2 && o.legs>6 && o.legKind!=2 && o.legKind!=4) o.arms=2;      // so many joints are more than a small brain leads
    o.spare=(first==Ring || first==Bag || (first==Sea && luck(.3))) ? (first==Ring ? std::max(1,o.legs-2) : pick(2,4)) : 0; if (o.spare && o.arms>2) o.arms=2; if (first==Ring && o.armKind!=2) { o.spare=0; if (luck(.6) && o.legs<7) o.arms=4; }
    o.arm=roll(.46,.56)*(o.axis ? .92 : 1)*(o.armKind==2 ? 1.18 : 1)*(first==Root ? 1.1 : 1); o.armThick=(o.armKind==2 ? .036 : o.armKind==3 ? .036 : o.armKind==4 ? .030 : .031)*limb*roll(.92,1.1); o.armAt=o.axis ? roll(.55,.85) : roll(.70,.92); o.fan=roll(.75,1.15); o.tips=o.armKind==2 ? 3 : pick(3,5);
    switch (o.armKind) { case 2: o.suckers=first==Sea || luck(.5); say(o.arms==1 ? "Одна длинная хватка вместо рук" : "Держат щупальцами","мягкая рука обойдёт любой камень, а три усика на конце завяжут узел"); break; case 3: say("Работают клешнями","одна половина держит, другая режет; тонкое дело доверяют кончикам"); break; case 4: say("Руки похожи на ветви","тонкие побеги чувствуют ветер и плетут мелкие узлы"); break; default: say(o.arms==4 ? "Четыре руки с "+std::to_string(o.tips)+" пальцами" : "Руки с "+std::to_string(o.tips)+" пальцами",o.arms==4 ? "две держат, две делают" : "палец против остальных держит орудие"); }

    // ---- eyes and the other senses
    const int kin=first==Ring ? of[1].eyes : first==Hard ? of[4].eyes : first==Herd ? of[0].eyes : first==Wing ? of[3].eyes : pick(1,6); o.eyes=std::clamp(kin,1,6); if (first==Root) o.eyes=pick(1,3); if (first==Crawl && o.eyes==1) o.eyes=2; if (o.axis==1 && o.eyes==1) o.eyes=2; if (o.eyes==5) o.eyes=4; if (first==Swarm) o.eyes=luck(.5) ? 2 : 1;
    const double glow=.5+.5*dim; o.eye=(o.eyes==1 ? .185 : o.eyes==2 ? roll(.105,.140) : roll(.095,.120))*(.88+.26*glow)*(o.axis==1 ? 1. : 1.02)*(first==Swarm ? 1.12 : 1); o.eyeOut=o.eyes==1 ? 0 : roll(.44,.62)+(first==Herd ? .10 : 0)+(o.eyes>2 ? -.04 : 0); o.eyeUp=roll(.06,.20)*std::min(1.,o.high); o.lid=body.lid+.04; o.pupil=first==Sea ? (luck(.6) ? 2 : 0) : first==Hard || first==Swarm ? 1 : body.pupil;
    if ((first==Ring || first==Bag) && luck(.62)) { o.ring=true; o.eyes=std::clamp(o.legs ? o.legs : 6,4,8); o.eye=roll(.080,.100); say("Глаза кругом, "+std::to_string(o.eyes)+" штук","со спины к ним не подойти, поэтому они никуда не торопятся"); }
    else if (o.legKind==3 || first==Crawl ? luck(first==Swarm ? .2 : .42) : luck(.12) && o.axis==1) { o.stalk=roll(.07,.15); o.eyes=o.eyes>3 ? 4 : 2; o.eye=roll(.110,.135); say("Глаза на стебельках","можно выглянуть, не показав себя, и рассмотреть работу с двух сторон"); }
    else if (o.eyes==1) say("Один большой глаз",dim>.5 ? "света мало, и вся линза собрана в одну" : "дальность он меряет, покачивая головой"); else if (o.eyes>2) say(std::to_string(o.eyes)+" глаза"+(o.eyes>4 ? " и больше" : ""),"крупные рассматривают вещь в руках, мелкие следят за небом и спиной"); else if (dim>.5) say("Большие тёмные глаза","звезда даёт мало видимого света");

    // ---- how it speaks
    { const double k=roll(0,1); const bool soft=first==Sea || first==Crawl || first==Bag; o.mouth=roll(.085,.150)*(o.axis==0 ? .9 : 1.05); o.low=-roll(.17,.26); o.smile=roll(1.1,1.7); if (o.ring) o.mouth=0; if (o.legKind==3 && luck(.45)) { o.mouth=0; o.beards=o.lift>0 && !o.legs ? o.beards : pick(4,6); o.beard=roll(.09,.15); say("Говорят щелчками и движением усов у рта","твёрдое лицо не улыбается, зато усы показывают всё"); }
        else if (soft && k<.45) { o.core=roll(.5,.8); say("Говорят цветом","пятна на коже вспыхивают и гаснут; ночью разговор видно издали"); if (o.legs || o.lift<=0) { if (luck(.6)) { o.beards=pick(4,7); o.beard=roll(.09,.16); } } } else if (k<.70 && !under && !o.ring && o.swarm==1) { o.sac=roll(.75,1.15); say("Горловой мешок","воздух в "+num(air)+" плотности земного "+(air>1 ? "далеко несёт низкий голос" : "глушит звук, и голосу нужен запас")); } else { o.crests=pick(3,6); o.crest=roll(.11,.20); say("Гребень на голове","он поднимается и складывается: по нему видно, о чём говорят"); } }

    // ---- covering
    if (first==Hard || first==Swarm) { o.plates=.7; o.shell=luck(.7) ? roll(.6,.95) : 0; if (o.shell) say("Панцирь из пластин","его чинят и расписывают всю жизнь"); } else if (first==Crawl && luck(.45)) { o.shell=roll(.85,1.05); say("Панцирь на спине",heavy>.4 ? "спасает при падении камней" : "дом, который всегда с собой: в нём хранят и вещи"); } else if (first==Herd && (of[0].shield || heavy>.5) && luck(.7)) { o.shell=roll(.6,.9); say("Пластины на спине","солнце и камни им не страшны"); }
    if (first==Root) { o.leaves=under ? 0 : pick(16,30); if (o.leaves) say("Крона из листьев","днём она кормит, ночью складывается"); o.crests=o.leaves ? 0 : std::max(o.crests,5); if (!o.leaves) o.crest=std::max(o.crest,.18); }
    o.gloss=under || first==Sea || first==Bag ? 1 : first==Crawl ? .6 : 0; if (heavy>.45) say("Приземистое крепкое тело","тяжесть "+num(G)+" земной"); else if (light>.45 && !under) say("Тонкие конечности","тяжесть всего "+num(G,2)+" земной");
    // What they wear says what they do.
    o.belts=pick(1,2); o.pouches=o.swarm>1 ? 0 : pick(1,3); o.harness=o.swarm==1 && !o.ring && o.shell<=0 && luck(.45); o.beads=o.swarm==1 && luck(.6); o.bands=luck(.65); o.cloak=o.swarm>1 || o.shell>0 || first==Bag ? 0 : first==Sea && luck(.55) ? 2 : (cold>.3 || luck(.40)) && !under && o.legKind!=4 ? 1 : 0; if (o.cloak) o.harness=false;
    o.massKg=std::max(.4,1000*tall*tall*tall*(o.axis ? o.wide*o.deep*(o.length+.8)*3.0 : o.wide*o.deep*(1-o.clear)*3.4)*(first==Bag ? .12 : first==Swarm ? .35 : 1)); o.speed=o.still ? .02 : (o.legs ? .40 : .24)*std::sqrt(9.80665*g*tall*std::max(.12,o.clear))*(o.lift>0 ? 1.5 : 1); if (o.craft.heat!=Heat::fire) say("Живут без огня",o.craft.why+"; вместо него "+o.craft.instead); return o; }

} // namespace aiverse::genesis::minds
