#pragma once
// Trades: a kind for every way to move that is worth its cost on a planet and every food that such a body can reach there. A trade is a pair, how it gets
// about (Motion) and what it eats (Food); the place and what keeps it from being eaten follow from both and from the numbers of the planet. No planet has the same trade twice, so
// two kinds of trades never differ by colour or size alone: apart() says by how much, and those nearer than kApart to one already chosen are left out.
// Bestiary.h calls trades() once, behind all builds: it changes nobody's number. Words: tests/alien.py reads this file like the builds.
// To add a motion or a food: a row at the END of its table, its case in body() or feed(), words in examples/atlas/lang.
#include "Bargain.h"
#include "Bestiary.h"
#include <array>

namespace aiverse::genesis::builds {
enum class Motion { runner, hoofed, sixfoot, handed, blades, pincers, sting, tripod, star, spider, house, ribbon, leaper, flat, glider, digger, shoulders, highneck, wader, paddler, bird, skinwing, fourwing, balloon, beetle, crawler, fanbird, sailback, eelwing, raywing, tallmany, swinger, column, frilled, column6, whiptail, watcher, cross, count };
enum class Food { grass, crowns, nuts, roots, nectar, nests, silt, fish, small, big, dead, light, lichen, sap, wood, weed, fungi, clams, count };
enum class Guard { flight, horns, quills, shell, plates, spikes, club, crest, glow, brood, count };
inline constexpr unsigned eats(std::initializer_list<Food> l) { unsigned m=0; for (Food f:l) m|=1u<<unsigned(f); return m; }
inline constexpr unsigned kept(std::initializer_list<Guard> l) { unsigned m=0; for (Guard f:l) m|=1u<<unsigned(f); return m; }

/// group: bodies of one group look nearer to each other. kg: from and to at 1 g; hard: breathes through its shell, oxygen sets the size.
struct MotionRow { const char* called; const char* line; int group; double least, most; bool hard; unsigned foods, guards; };
inline const std::array<MotionRow,std::size_t(Motion::count)>& motions() {
    using F=Food; using G=Guard; static const std::array<MotionRow,std::size_t(Motion::count)> all{{
        {"Бегунок","Бегает на двух ногах, а длинный хвост держит равновесие на поворотах.",0,2,60,false,eats({F::small,F::nuts,F::nests,F::dead,F::clams,F::fungi}),kept({G::flight,G::crest,G::spikes})},
        {"Тонконог","Длинные тонкие ноги с копытами экономят силы на бегу: так уходят от погони по открытой земле.",1,25,320,false,eats({F::grass,F::crowns,F::lichen,F::fungi,F::weed,F::big}),kept({G::horns,G::flight,G::crest})},
        {"Шестиног","Шесть ног всегда держат его на трёх точках: он не падает на камнях и в вязкой земле.",2,20,900,false,eats({F::grass,F::roots,F::silt,F::wood,F::big,F::weed}),kept({G::horns,G::plates,G::spikes,G::club})},
        {"Рукоход","На ногах ходит, а двумя руками срывает и держит корм.",3,12,220,false,eats({F::crowns,F::nuts,F::fungi,F::sap,F::clams,F::small}),kept({G::flight,G::horns,G::crest,G::brood})},
        {"Лезвиерук","Подолгу стоит неподвижно, а потом хватает добычу двумя складными лезвиями.",4,2,40,true,eats({F::small,F::fish,F::big,F::nests}),kept({G::flight,G::glow,G::crest})},
        {"Клешнерук","Широкое тело прижато к земле, и ветер с волной его не опрокидывают. Клешнями держит и ломает.",5,1,60,true,eats({F::clams,F::dead,F::weed,F::nuts,F::silt}),kept({G::plates,G::spikes,G::brood})},
        {"Хвостожал","Держит добычу руками и бьёт жалом через спину, поэтому справляется с теми, кто крупнее.",4,1,35,true,eats({F::small,F::big,F::nests}),kept({G::flight,G::glow,G::brood})},
        {"Треног","Стоит на трёх высоких ногах, как табурет: для опоры не нужны мышцы, и стоять ничего не стоит.",6,30,700,false,eats({F::crowns,F::fish,F::weed}),kept({G::flight,G::glow})},
        {"Лучеход","У тела нет переда и зада: он идёт в любую сторону, не поворачиваясь.",7,4,120,false,eats({F::clams,F::lichen,F::dead,F::weed}),kept({G::horns,G::flight})},
        {"Высоколап","Маленькое тело висит на длинных ногах и переступает через кусты и трещины.",8,1,30,false,eats({F::small,F::sap,F::nectar,F::nests}),kept({G::flight,G::glow})},
        {"Домонос","Ползёт на одной широкой подошве и носит витой дом: в нём пережидает и засуху, и хищника.",9,1,90,false,eats({F::fungi,F::lichen,F::weed,F::grass,F::wood}),kept({G::flight,G::glow})},
        {"Петлеход","Без ног пролезает в норы и щели, куда другим хода нет.",10,1,50,false,eats({F::small,F::fish,F::nests,F::fungi}),kept({G::flight,G::glow,G::crest})},
        {"Дальнопрыг","Сухожилия ног работают как пружины: каждый прыжок возвращает часть сил для следующего.",11,3,90,false,eats({F::grass,F::nuts,F::roots,F::nectar,F::lichen}),kept({G::flight,G::brood,G::crest})},
        {"Плоскотел","Низкое тело с ногами в стороны греется о камни и держится на крутом склоне.",12,3,160,false,eats({F::light,F::lichen,F::small,F::nests,F::dead,F::weed}),kept({G::spikes,G::plates,G::crest,G::club})},
        {"Планерник","Прыгает с высоты и летит на складке кожи вдоль боков: спускаться на землю не нужно.",13,.5,14,false,eats({F::nuts,F::nectar,F::sap,F::crowns,F::small}),kept({G::flight,G::glow,G::brood})},
        {"Землерой","Роет передними лапами с большими когтями и живёт там, где нет ни жары, ни мороза.",14,1,120,false,eats({F::roots,F::nests,F::fungi,F::small,F::nuts}),kept({G::flight,G::quills,G::plates,G::spikes})},
        {"Плечевик","Высокие плечи и длинные передние ноги держат тяжёлую голову и толкают её вниз и вперёд.",15,150,2600,false,eats({F::roots,F::dead,F::wood,F::grass,F::big}),kept({G::horns,G::quills,G::shell})},
        {"Дальношей","Стоит на месте и собирает корм со всего круга, куда достаёт шея: ходить приходится меньше.",16,200,5200,false,eats({F::crowns,F::grass,F::weed,F::sap}),kept({G::club,G::spikes,G::horns})},
        {"Топеход","Длинные ноги и широкие ступни несут его по воде и топи, а тело остаётся сухим.",17,4,130,false,eats({F::fish,F::silt,F::clams,F::weed}),kept({G::flight,G::crest})},
        {"Плёсник","Живёт на границе воды и суши: плывёт хвостом-веслом, а дышит и в воде, и на воздухе.",18,3,420,false,eats({F::fish,F::weed,F::clams,F::silt,F::small}),kept({G::flight,G::brood,G::spikes})},
        {"Длиннопёр","Парит без взмахов, а длинными перьями хвоста правит в порывах ветра.",19,.4,14,false,eats({F::fish,F::nectar,F::dead,F::small}),kept({G::flight,G::crest})},
        {"Кожекрыл","Крыло из кожи меняет форму на каждом взмахе, и он вертится между стволами.",20,.3,22,false,eats({F::nuts,F::small,F::fish,F::nectar}),kept({G::flight,G::horns})},
        {"Стрекокрыл","Лёгкие жёсткие крылья бьют очень часто: он висит на месте и летит в любую сторону.",21,.05,1.6,true,eats({F::nectar,F::small,F::sap,F::fungi}),kept({G::flight,G::glow})},
        {"Воздухоплав","Плотная атмосфера держит мешок с лёгким газом, поэтому летать ничего не стоит.",22,60,600,false,eats({F::nectar,F::crowns,F::small}),kept({G::flight,G::glow})},
        {"Бронежук","Тело закрыто твёрдыми плитами, а короткие сильные ноги толкают его сквозь листву и мусор.",23,.5,45,true,eats({F::wood,F::dead,F::roots,F::sap,F::fungi,F::nuts}),kept({G::horns,G::plates,G::glow})},
        {"Волноход","По мягкому телу бежит волна, и короткие ноги переступают одна за другой.",24,1,60,false,eats({F::crowns,F::fungi,F::wood,F::lichen,F::silt}),kept({G::quills,G::spikes,G::glow})},
        {"Веерохвост","Крылья ему не нужны: врага он пугает огромным веером перьев и бьёт ногами.",25,8,150,false,eats({F::grass,F::nuts,F::nests,F::clams}),kept({G::crest,G::flight})},
        {"Парусоспин","Высокий парус на спине утром ловит тепло звезды, а в жару отдаёт лишнее.",26,40,900,false,eats({F::fish,F::weed,F::grass,F::big,F::roots}),kept({G::flight,G::club,G::plates})},
        {"Лентокрыл","Длинное тело несут несколько пар крыльев, и в воздухе он изгибается, как лента на ветру.",27,.3,9,false,eats({F::small,F::nectar,F::fish}),kept({G::flight,G::glow})},
        {"Плащекрыл","Крылья срослись с телом в один широкий плащ: он медленно скользит над самой землёй.",28,1,24,false,eats({F::fish,F::small,F::fungi}),kept({G::flight,G::glow})},
        {"Высокостоног","Много высоких ног несут узкое тело над травой: две оторвутся, а он идёт дальше.",29,1,30,true,eats({F::small,F::dead,F::fungi,F::sap}),kept({G::flight,G::glow,G::spikes})},
        {"Ветколаз","Длинными передними лапами перехватывает ветви, а по земле ходит, опираясь на них.",30,8,140,false,eats({F::crowns,F::nuts,F::sap,F::nectar}),kept({G::flight,G::crest,G::brood})},
        {"Столбошей","Ноги стоят по кругу, а над ними поднята шея: видно во все стороны сразу.",31,25,420,false,eats({F::crowns,F::nectar,F::weed}),kept({G::horns,G::flight,G::glow})},
        {"Воротун","Сначала убегает, а если догнали, раскрывает воротник вокруг головы.",32,3,120,false,eats({F::small,F::fungi,F::lichen,F::nests}),kept({G::flight,G::spikes})},
        {"Столпоног","Много ног-колонн держат тяжёлое тело: опор больше, и кости могут быть тоньше.",33,900,7000,false,eats({F::grass,F::crowns,F::wood,F::weed}),kept({G::horns,G::plates,G::flight})},
        {"Хлыстохвост","Хвост вдвое длиннее тела: им он отгоняет врага и держит равновесие на ветвях и камнях.",34,2,90,false,eats({F::lichen,F::small,F::nuts,F::roots}),kept({G::flight,G::spikes,G::crest})},
        {"Дозорник","Глаза подняты на стеблях: сам он скрыт в траве, а видит всю равнину.",35,6,180,false,eats({F::grass,F::nests,F::clams,F::silt}),kept({G::flight,G::shell,G::plates})},
        {"Крестоног","Четыре ноги стоят крестом, и на осыпи он не сползает ни в одну сторону.",36,8,300,false,eats({F::lichen,F::light,F::roots,F::small}),kept({G::horns,G::flight,G::glow})}}};
    return all; }

struct FoodRow { const char* from; const char* line; bool hunts; };
inline const std::array<FoodRow,std::size_t(Food::count)>& foods() {
    static const std::array<FoodRow,std::size_t(Food::count)> all{{
        {"сочных трав","Стрижёт траву широкими губами.",false},
        {"высоких крон","Объедает листья там, куда не достают другие.",false},
        {"ореховых рощ","Коротким сильным клювом раскалывает орехи и твёрдые семена.",false},
        {"корневых полей","Выкапывает корни и клубни: они есть и тогда, когда трава засохла.",false},
        {"цветущих полян","Пьёт нектар и переносит пыльцу с цветка на цветок.",false},
        {"земляных городков","Разрывает гнёзда мелких жителей почвы и собирает их сотнями.",false},
        {"илистых заводей","Процеживает воду и ил через частую щетину во рту.",false},
        {"рыбных заводей","Ловит рыбу на мелкой воде.",true},
        {"тихих засад","Ловит мелких зверей и летунов.",true},
        {"больших охот","Охотится на тех, кто крупнее его самого.",true},
        {"костяных полей","Находит павших зверей и разгрызает кости, которые другим не по зубам.",false},
        {"солнечных склонов","Часть пищи ему дают листья на спине, поэтому он держится на свету.",false},
        {"лишайных скал","Соскребает с камней лишайники: растут они медленно, зато есть везде.",false},
        {"смоляных стволов","Прокалывает кору и пьёт сок деревьев.",false},
        {"упавших стволов","Грызёт мёртвое дерево: микробы в животе превращают его в сахар.",false},
        {"приливных лугов","Ест водоросли, которые открывает отлив.",false},
        {"грибных низин","Ест грибы: им не нужен свет, и растут они круглый год.",false},
        {"ракушечных отмелей","Раскалывает раковины и съедает то, что внутри.",false}}};
    return all; }

/// How well a food feeds on a land, 0..1; 0: there is none.
inline double feeds(Food f, const bestiary::Ground& g) {
    using creature::smooth; const double green=std::min(1.,g.npp/1100), wet=g.dry ? 0 : 1, sea=std::clamp(double(g.in.planet.env.ocean_permille)/500,0.,1.), wood=g.dry ? 0 : smooth(450,900,g.npp);
    switch (f) { case Food::grass: return smooth(40,350,g.npp); case Food::crowns: return wood; case Food::nuts: return wood*smooth(2,10,g.warmC); case Food::roots: return smooth(30,200,g.npp)*(g.dry ? 1 : .7); case Food::nectar: return smooth(250,700,g.npp)*smooth(5,12,g.warmC);
        case Food::nests: return smooth(100,400,g.npp)*smooth(3,14,g.warmC); case Food::silt: return wet*sea*smooth(150,600,g.npp); case Food::fish: return wet*sea*.9; case Food::small: return smooth(40,260,g.npp); case Food::big: return g.hunted ? smooth(150,600,g.npp) : 0; case Food::dead: return g.hunted ? smooth(80,400,g.npp)*.8 : 0;
        case Food::light: return smooth(.35,.9,double(g.in.planet.env.light_permille)/1000)*smooth(4,14,g.warmC)*.7; case Food::lichen: return g.npp>15 ? (g.zone==0 || g.dry ? .9 : .35) : 0; case Food::sap: return wood*.8; case Food::wood: return wood*.8; case Food::weed: return wet*sea*.7; case Food::fungi: return wet*smooth(200,700,g.npp)*(.6+.4*green); case Food::clams: return wet*sea*.7; case Food::count: break; } return 0; }
/// How well a way to move serves on a land: from weight, oxygen, air, cold.
inline double moves(Motion m, const bestiary::Ground& g) {
    using creature::smooth; const double light=smooth(2.1,.9,g.G), warm=smooth(-2,12,g.warmC), o2=smooth(.10,.20,g.oxygen), air=g.in.airKg, wood=g.dry ? 0 : smooth(450,900,g.npp); const auto& row=motions()[std::size_t(m)]; double k=row.hard ? o2*warm : 1;
    switch (m) { case Motion::runner: case Motion::fanbird: return .4+.6*light; case Motion::hoofed: return .3+.7*light; case Motion::sixfoot: return .7+.3*smooth(1,1.7,g.G); case Motion::handed: return .5+.5*light; case Motion::tripod: return light*smooth(12,4,g.wind); case Motion::spider: return .3+.7*light; case Motion::house: return warm*(g.dry ? .5 : 1); case Motion::sailback: return smooth(0,8,g.warmC)*smooth(14,6,g.wind); case Motion::eelwing: case Motion::raywing: return smooth(.4,1.,air/std::max(g.G,.2)); case Motion::swinger: return wood*light; case Motion::column: case Motion::cross: return .4+.6*light; case Motion::frilled: case Motion::whiptail: return warm; case Motion::column6: return .8*smooth(150,600,g.npp); case Motion::ribbon: case Motion::flat: return warm;
        case Motion::leaper: return light; case Motion::glider: return wood*smooth(.25,.8,air)*light; case Motion::shoulders: return .8; case Motion::highneck: return light*smooth(150,600,g.npp); case Motion::wader: return g.dry ? 0 : .3+.7*light; case Motion::paddler: return g.dry ? 0 : warm; case Motion::bird: case Motion::skinwing: return smooth(.25,.7,air/std::max(g.G,.2)); case Motion::fourwing: return k*smooth(.4,.9,air); case Motion::balloon: return air>2.1 && !g.dry ? 1 : 0; case Motion::crawler: return warm; default: return k; } }

/// Leaves on the back as a food (Bargain.h): they feed small cold-blooded bodies alone, for need grows faster with the mass than the sun that falls on it.
/// The heaviest body of this motion that has at least 13 % of its food from them on this land, kg; 0: nobody.
inline constexpr double kFed=.13;
inline double sunny(Motion m, const bestiary::Ground& g) {
    const auto air=bargain::climate(g.in.planet.env,g.in.starK,g.in.airKg,g.warmC); const bool round=m==Motion::cross; if (bargain::freezes({1,false},air)) return 0;
    for (double kg=motions()[std::size_t(m)].most;kg>.2;kg*=.93) { const double T=(round ? 1.5 : 2.3)*std::cbrt(kg/1000), L=T*(round ? .85 : .5); if (bargain::leaves({kg,false},air,(round ? 3 : 4)*2*.42*L*L).net()>=kFed) return kg; } return 0; }
/// The leaves themselves, by what this body needs: no more than for seven tenths of its food, and none that do not pay.
inline void leafed(bestiary::Species& s, const bestiary::Ground& g) {
    using namespace creature; auto& c=s.genome; const bool round=c.plan==Plan::radial; c.coat=0; if (c.cover==Cover::fur || c.cover==Cover::feathers || c.cover==Cover::skin) c.cover=Cover::scales;      // no warm blood under them
    c.fans=round ? 3 : 4; c.fan=c.trunk*(round ? .72 : .38); const auto air=bargain::climate(g.in.planet.env,g.in.starK,g.in.airKg,s.airC); const auto deal=[&] { return bargain::leaves({s.massKg,false},air,c.fans*2*.42*c.fan*c.fan); };
    if (deal().net()<kFed) c.fan*=std::min(1.35,std::sqrt(kFed/std::max(deal().net(),1e-6))); if (deal().brings()>.7) c.fan*=std::sqrt(.7/deal().brings()); if (deal().net()<.10) c.fans=0; }

/// One trade as chosen: a pair, its guard and the land it is for.
struct Trade { Motion motion{}; Food food{}; Guard guard{}; int ground=0; double fit=0; int turn=0; };      // turn: how many of the same motion were chosen before it
inline constexpr double kApart=.34;
/// 0: the same trade, 1: nothing in common. How it moves weighs most, then what it eats, where and what guards it; colour and size do not count.
inline double apart(const Trade& a, const Trade& b, const std::vector<bestiary::Ground>& at) { const auto& m=motions(); const auto &p=at[std::size_t(a.ground)], &q=at[std::size_t(b.ground)]; const double way=a.motion==b.motion ? 0 : m[std::size_t(a.motion)].group==m[std::size_t(b.motion)].group ? .7 : 1;
    return .44*way+.30*(a.food!=b.food)+.14*(a.guard!=b.guard)+.12*(p.zone!=q.zone ? 1 : p.dry!=q.dry ? .7 : 0); }

/// Those of a planet: the best pairs first, then always the one farthest from all chosen so far.
inline std::vector<Trade> chosen(const std::vector<bestiary::Ground>& at, int most, std::uint64_t seed) {
    creature::Dice d(seed^0x7261de5ull); std::vector<Trade> open, all; const auto& M=motions();
    for (int m=0;m<int(Motion::count);++m) for (int f=0;f<int(Food::count);++f) { if (!(M[std::size_t(m)].foods>>f&1)) continue; for (int g=0;g<int(Guard::count);++g) { if (!(M[std::size_t(m)].guards>>g&1)) continue; Trade t{Motion(m),Food(f),Guard(g),-1,0};
            for (std::size_t i=0;i<at.size();++i) { if (Guard(g)!=Guard::flight && Guard(g)!=Guard::brood && !at[i].hunted) continue; const double k=feeds(t.food,at[i])*moves(t.motion,at[i])*d.in(.7,1); if (t.food==Food::light && k>t.fit && sunny(t.motion,at[i])<M[std::size_t(m)].least*.25) continue; if (k>t.fit) { t.fit=k; t.ground=int(i); } } if (t.ground>=0 && t.fit>.12) open.push_back(t); } }
    std::vector<double> near(open.size(),1); std::vector<int> crowd(at.size()), same(std::size_t(Motion::count),0);
    while (int(all.size())<most) { int best=-1; double top=0; for (std::size_t i=0;i<open.size();++i) { if (near[i]<kApart) continue; if (same[std::size_t(open[i].motion)]>=5) continue; const double k=near[i]+.30*open[i].fit-.02*crowd[std::size_t(open[i].ground)]-.10*same[std::size_t(open[i].motion)]; if (k>top) { top=k; best=int(i); } } if (best<0) break;
        Trade t=open[std::size_t(best)]; t.turn=same[std::size_t(t.motion)]; all.push_back(t); ++crowd[std::size_t(t.ground)]; ++same[std::size_t(t.motion)]; for (std::size_t i=0;i<open.size();++i) near[i]=t.motion==open[i].motion && t.food==open[i].food ? 0 : std::min(near[i],apart(t,open[i],at)); }
    return all; }

/// The body for a way to move. w, h: of the trunk against its length.
inline void body(bestiary::Species& s, const Trade& t, const bestiary::Ground& at, double kg, creature::Dice& e) {
    using namespace creature; auto& c=s.genome; bare(c); c.wings=0; c.roll=0; c.club=0; c.fingers=4; c.eyes=std::max(2,c.eyes/2*2); c.gloss=.6; c.yoke=0; c.broad=1; c.hind=.72;
    const double strong=std::sqrt(std::sqrt(at.G)), cold=smooth(12,-6,at.warmC), lank=std::clamp(std::pow(at.G,-.38),.72,1.3); double T=1; const auto build=[&](double w, double h, double hip, double thick) { T=std::cbrt(kg/1000/(.62*w*h)); c.trunk=T; c.wide=T*w; c.deep=T*h; c.hip=T*hip*lank; c.thick=T*thick*strong; }; const auto head=[&](double skull, double neck, double rise) { c.skull=T*skull; c.neck=T*neck; c.rise=rise; c.eye=c.skull*e.in(.07,.095); }; const auto tail=[&](double l, double thick) { c.tail=T*l; c.tailThick=thick; };
    const bool coat=at.warmC<9; const auto soft=[&](Cover warm) { c.cover=coat ? (e.luck(.7) ? Cover::fur : Cover::feathers) : warm; }; const auto ears=[&](double k) { if (c.cover==Cover::fur || c.cover==Cover::skin) c.ears=c.skull*k*(1+.8*smooth(18,30,at.warmC)-.5*cold); };
    switch (t.motion) {
        case Motion::runner: build(.28,.36,.92,.088); c.legs=1; head(.22,.42,.95); tail(1.35,.45); c.level=true; soft(e.luck(.5) ? Cover::feathers : Cover::scales); c.foreleg=T*.16; break;
        case Motion::hoofed: build(.25,.33,1.02,.054); c.legs=2; head(.22,.58,1.0); tail(.22,.16); soft(Cover::fur); c.slope=.04; ears(.7); break;
        case Motion::sixfoot: build(.30,.34,.52,.062); c.legs=3; head(.22,.28,.4); tail(.45,.5); soft(e.luck(.5) ? Cover::skin : Cover::scales); break;
        case Motion::handed: build(.30,.36,.66,.074); c.legs=2; head(.24,.36,1.1); c.slope=.16; tail(.7,.22); c.foreleg=T*.52; soft(Cover::fur); ears(.45); break;
        case Motion::blades: build(.19,.22,.50,.036); c.legs=2; c.cover=Cover::chitin; c.sprawl=.55; c.slope=.42; head(.17,.30,1.0); tail(.5,.7); c.foreleg=T*.60; c.nip=2; c.eye=c.skull*.17; break;
        case Motion::pincers: build(1.45,.48,.52,.064); c.legs=4; c.cover=Cover::chitin; c.sprawl=.85; head(.26,.06,.1); tail(0,.3); c.foreleg=T*1.05; c.nip=1; c.stalk=.65; break;
        case Motion::sting: build(.34,.20,.26,.040); c.legs=4; c.cover=Cover::chitin; c.sprawl=.75; head(.18,.05,.1); tail(1.35,.42); c.tailForm=3; c.tailSize=T*.26; c.foreleg=T*.50; c.nip=1; break;
        case Motion::tripod: case Motion::star: case Motion::spider: { const bool tall=t.motion==Motion::tripod, small=t.motion==Motion::spider; c.plan=Plan::radial; c.legs=tall ? 3 : small ? 8 : 5; c.eyes=c.legs; T=std::cbrt(kg/1000/(.62*.8*.6)); c.trunk=T; c.wide=T*(small ? .70 : .85); c.deep=c.wide*(tall ? .95 : small ? .72 : .50); c.hip=c.wide*(tall ? 2.1 : small ? 1.75 : .62)*lank; c.thick=c.wide*(tall ? .115 : small ? .050 : .145)*strong; c.sprawl=tall ? .22 : small ? .95 : .80; c.neck=tall ? c.wide*.75*lank : 0; c.skull=c.wide*(tall ? .34 : .30); c.eye=c.skull*.10; c.tail=0; c.cover=t.motion==Motion::star ? Cover::plates : coat ? Cover::fur : Cover::skin; break; }
        case Motion::house: case Motion::ribbon: { const bool home=t.motion==Motion::house; c.plan=Plan::serpent; c.legs=0; c.trunk=std::cbrt(kg/1000*(home ? 90 : 260)); c.wide=c.trunk*(home ? .11 : .060); c.deep=c.wide*(home ? .72 : .9); T=c.trunk; c.skull=c.wide*(home ? .95 : 1.25); c.neck=c.trunk*(home ? .14 : .12); c.rise=home ? .45 : e.in(.7,1.2); c.eye=c.skull*.09; c.cover=home ? Cover::skin : Cover::scales; if (home) { c.coil=c.trunk*.15; c.coils=1; c.gloss=.35; } c.thick=c.wide*.2; break; }
        case Motion::leaper: build(.36,.42,.62,.120); c.legs=1; c.slope=1.05; head(.27,.16,.5); tail(1.15,.62); c.foreleg=T*.26; soft(Cover::fur); ears(1.05); break;
        case Motion::flat: build(.46,.20,.22,.052); c.legs=2; c.sprawl=.95; head(.25,.10,.05); tail(1.05,.62); c.cover=Cover::scales; break;
        case Motion::glider: build(.34,.24,.30,.050); c.legs=2; c.sprawl=.80; head(.24,.12,.3); tail(1.0,.26); c.web=T*.36; soft(Cover::fur); ears(.5); c.eye=c.skull*.13; break;
        case Motion::digger: build(.42,.40,.26,.094); c.legs=2; head(.26,.08,.05); tail(.22,.34); c.spade=T*.17; soft(Cover::skin); c.eye=c.skull*.045; break;
        case Motion::shoulders: build(.36,.42,.56,.092); c.legs=2; c.slope=.62; head(.27,.34,.12); tail(.22,.3); c.hump=.5; soft(e.luck(.5) ? Cover::fur : Cover::skin); ears(.3); break;
        case Motion::highneck: build(.33,.41,.92,.094); c.legs=2; head(.14,1.35,1.12); c.pillar=.8; c.slope=.14; tail(.7,.45); soft(e.luck(.6) ? Cover::skin : Cover::scales); break;
        case Motion::wader: build(.30,.36,1.55,.050); c.legs=1; head(.22,.95,1.15); tail(.28,.4); soft(Cover::feathers); break;
        case Motion::paddler: build(.34,.30,.20,.056); c.legs=2; c.sprawl=.85; head(.24,.10,.1); tail(1.0,.62); c.tailForm=e.luck(.5) ? 1 : 5; c.tailSize=T*.42; c.gills=coat ? 0 : c.skull*.75; c.cover=Cover::skin; c.gloss=.3; break;
        case Motion::bird: case Motion::skinwing: case Motion::fourwing: case Motion::eelwing: case Motion::raywing: { const bool ray=t.motion==Motion::raywing, eel=t.motion==Motion::eelwing, skin=t.motion==Motion::skinwing || ray, four=t.motion==Motion::fourwing; c.plan=Plan::flyer; c.wings=eel ? 3 : four ? 2 : 1; const double air=std::max(at.in.airKg,.15), area=(four ? .24 : .20)*std::pow(kg,2./3)*std::pow(at.G*1.2/air,.35), aspect=ray ? 2.6 : eel ? 5 : skin ? 6 : four ? 8 : 9.5, both=std::sqrt(area/c.wings*aspect); T=std::cbrt(kg/1000/.050); c.trunk=T; c.wide=T*(four ? .20 : .30); c.deep=T*(four ? .22 : .31); if (eel) { T*=2.2; c.trunk=T; c.wide=T*.115; c.deep=T*.125; } if (ray) { c.wide*=1.35; c.deep*=.62; } c.span=both/2; c.chord=area/c.wings/both*1.35; c.sweep=ray ? .55 : skin ? .2 : four ? .08 : .4; c.hip=T*.5; c.thick=T*.045; c.legs=1; head(four ? .22 : .30,skin ? .12 : .34,.2); tail(ray ? 1.9 : eel ? .8 : four ? .95 : .35,ray ? .22 : four || eel ? .6 : .35); if (eel) c.skull=T*.15; c.cover=skin ? Cover::skin : four ? Cover::chitin : Cover::feathers; c.fingers=skin ? 3 : 4; c.hind=.9; if (skin && !ray) c.ears=c.skull*1.0; if (eel) c.cover=coat ? Cover::feathers : Cover::skin; if (t.motion==Motion::bird) { c.tailForm=4; c.tailSize=T*1.5; } if (four) c.eye=c.skull*.17; c.speed=std::sqrt(2*kg*9.8*at.G/(air*area*.8)); return; }
        case Motion::balloon: return;
        case Motion::beetle: build(.60,.42,.24,.044); c.legs=3; c.cover=Cover::chitin; c.sprawl=.65; head(.22,.05,.05); tail(0,.3); c.shield=.95; c.gloss=.25; break;
        case Motion::crawler: build(.20,.20,.13,.038); c.legs=5; head(.17,.05,.1); tail(.12,.7); c.cover=Cover::skin; c.eyes=4; c.sprawl=.15; break;
        case Motion::fanbird: build(.38,.44,.88,.098); c.legs=1; head(.19,.62,1.15); tail(.16,.4); c.cover=Cover::feathers; c.tailForm=2; c.tailSize=T*1.05; break;
        case Motion::sailback: build(.30,.38,.44,.080); c.legs=2; c.sprawl=.35; head(.27,.22,.25); tail(.95,.55); c.sail=c.deep*1.45; soft(e.luck(.5) ? Cover::scales : Cover::skin); break;
        case Motion::tallmany: build(.16,.15,.62,.020); c.legs=5; c.cover=Cover::chitin; c.sprawl=.75; head(.12,.05,.1); tail(.25,.5); break;
        case Motion::swinger: build(.36,.38,.46,.070); c.legs=2; c.slope=1.0; head(.27,.14,.5); tail(0,.3); soft(Cover::fur); ears(.3); break;
        case Motion::column: case Motion::cross: { const bool six=t.motion==Motion::column; c.plan=Plan::radial; c.legs=six ? 6 : 4; c.eyes=six ? 6 : 4; T=std::cbrt(kg/1000/(.62*.8*.6)); c.trunk=T; c.wide=T*(six ? .80 : .95); c.deep=c.wide*(six ? .62 : .42); c.hip=c.wide*(six ? .95 : 1.0)*lank; c.thick=c.wide*(six ? .095 : .120)*strong; c.sprawl=six ? .35 : .62; c.neck=six ? c.wide*1.9*lank : 0; c.skull=c.wide*(six ? .30 : .42); c.eye=c.skull*.11; c.tail=0; c.cover=coat ? Cover::fur : six ? Cover::skin : Cover::scales; break; }
        case Motion::frilled: build(.27,.33,.72,.082); c.legs=1; head(.25,.24,.8); tail(1.6,.35); c.level=true; c.foreleg=T*.24; c.cover=Cover::scales; c.frill=c.skull*1.5; break;
        case Motion::column6: build(.40,.42,.56,.098); c.legs=3; c.pillar=1; head(.20,.22,.2); tail(.35,.3); soft(Cover::skin); ears(.8); break;
        case Motion::whiptail: build(.28,.27,.34,.052); c.legs=2; c.sprawl=.55; head(.24,.14,.4); tail(2.5,.42); c.level=true; soft(e.luck(.5) ? Cover::scales : Cover::fur); break;
        case Motion::watcher: build(.44,.36,.40,.074); c.legs=2+int(t.food)%2; head(.24,.12,.2); tail(.12,.2); c.stalk=2.1; soft(Cover::skin); c.eyes=2; break;
        case Motion::count: break; }
    c.speed=c.plan==Plan::serpent ? .22*std::sqrt(9.8*at.G*c.wide*4) : .36*std::sqrt(9.8*at.G*c.hip)*(c.sprawl>.5 ? .65 : 1); }

/// The same motion found more than once is built another way each time: other legs, another back, another tail. Changes of size are left to the food.
inline void other(bestiary::Species& s, const Trade& t) {
    using namespace creature; auto& c=s.genome; const double T=c.trunk; const int v=t.turn; if (!v) return; const auto pick=[&](auto a, auto b, auto d) { return v%3==1 ? a : v%3==2 ? b : d; };
    const auto lean=[&](double w, double h) { c.wide*=w; c.deep*=h; const double k=std::cbrt(1/(w*h)); for (double* x:{&c.trunk,&c.wide,&c.deep}) *x*=k; };
    switch (t.motion) {
        case Motion::runner: if (v%3==1) { c.tail*=.15; c.slope=.55; c.foreleg=0; c.neck*=1.5; } else if (v%3==2) { c.foreleg=T*.55; c.slope=.25; c.level=false; c.tail*=.6; } else { lean(1.35,1.2); c.skull*=1.35; c.hip*=.72; } break;
        case Motion::hoofed: if (v%3==1) { c.legs=3; c.hip*=.85; } else if (v%3==2) { c.slope=.42; c.tail*=2.6; } else { lean(1.4,1.25); c.hip*=.68; } break;
        case Motion::sixfoot: if (v%3==1) { c.yoke=1; c.slope=.30; } else if (v%3==2) { c.sprawl=.6; c.hip*=.7; c.tail*=2; c.tailForm=1; c.tailSize=T*.3; } else { c.neck*=2.2; c.rise=1.1; c.hip*=1.25; } break;
        case Motion::handed: if (v%3==1) { c.legs=3; c.hip*=.8; } else if (v%3==2) { c.legs=1; c.slope=.65; c.foreleg*=1.45; c.tail*=1.5; } else { c.slope=.5; c.neck*=.4; c.foreleg*=1.3; c.tail=0; } break;
        case Motion::blades: if (v%3==1) { c.slope=.85; c.hip*=1.2; c.neck*=1.6; c.foreleg*=1.25; } else if (v%3==2) { c.legs=3; c.slope=.1; c.sprawl=.85; c.hip*=.6; c.shield=.8; } else { lean(.65,.65); c.legs=3; c.hip*=1.3; } break;
        case Motion::pincers: if (v%3==1) { lean(.72,1.05); c.hip*=1.35; c.thick*=.75; c.foreleg*=.8; } else if (v%3==2) { c.legs=3; lean(.42,.80); c.tail=T*.7; c.tailThick=.8; c.tailForm=1; c.tailSize=T*.42; c.hip*=.85; c.stalk=.6; } else { c.legs=3; c.foreleg*=1.5; } break;
        case Motion::sting: if (v%3==1) { lean(1.5,1.2); c.foreleg*=1.6; c.tail*=.65; c.tailSize*=1.5; } else { c.nip=2; c.legs=3; c.hip*=1.9; c.tail*=1.25; lean(.7,.9); } break;
        case Motion::tripod: if (v%3==1) { c.neck=0; c.deep*=.6; c.wide*=1.3; c.hip*=1.15; } else { c.hip*=1.3; c.neck*=2; c.wide*=.8; c.thick*=.85; } break;
        case Motion::star: if (v%3==1) { c.legs=6; c.deep*=.55; c.sprawl=.75; c.hip*=.95; c.thick*=.60; c.cover=Cover::scales; } else if (v%3==2) { c.neck=c.wide*.8; c.hip*=1.5; c.cover=Cover::skin; } else { c.deep*=1.7; c.wide*=.8; } break;
        case Motion::spider: if (v%3==1) { c.legs=6; c.thick*=2.2; c.hip*=.5; c.wide*=1.25; c.cover=Cover::fur; } else if (v%3==2) { c.neck=c.wide*1.5; c.legs=7; c.deep*=.7; } else { c.deep*=.45; c.wide*=1.5; c.sprawl=1.2; } break;
        case Motion::house: c.coils=pick(2,3,4); if (v%3==2) c.stalk=1.2; break;
        case Motion::ribbon: if (v%3==1) { c.wide*=1.9; c.deep*=1.9; c.trunk*=.62; c.tail=0; } else if (v%3==2) { c.gills=c.skull*1.1; c.wide*=1.35; c.deep*=1.2; c.cover=Cover::skin; } else { c.cover=Cover::chitin; c.deep*=.7; } break;
        case Motion::leaper: if (v%3==1) { c.foreleg=0; c.slope=.35; c.tail*=.18; lean(1.3,1.2); c.skull*=1.2; } else if (v%3==2) { c.legs=2; c.slope=.08; c.hip*=.9; c.foreleg=0; c.tail*=.7; } else { c.tail*=1.6; c.tailThick=.3; c.neck*=2.4; } break;
        case Motion::flat: if (v%3==1) { c.legs=3; c.tail*=.35; lean(1.4,.85); } else if (v%3==2) { c.sail=c.deep*1.3; c.hip*=1.35; } else { lean(.55,1); c.tail*=1.5; } break;
        case Motion::glider: if (v%3==1) { c.legs=3; c.tail=0; c.web*=1.35; c.ears*=1.8; } else if (v%3==2) { c.tailForm=1; c.tailSize=T*.7; c.neck*=3; } else { c.slope=.5; c.hip*=1.5; } break;
        case Motion::digger: if (v%3==1) { c.legs=3; lean(.65,.65); c.tail*=1.5; c.thick*=.8; } else if (v%3==2) { c.tail=0; lean(1.35,1.25); c.hip*=.95; } else { c.hip*=1.7; c.slope=.3; c.neck*=3; } break;
        case Motion::shoulders: if (v%3==1) { c.legs=3; c.yoke=1; } else if (v%3==2) { c.hump=0; c.slope=.9; c.tail=0; } else { c.slope=.35; c.hump=1.3; c.hip*=.7; } break;
        case Motion::highneck: if (v%3==1) { c.legs=3; c.rise=.55; c.tail*=1.7; } else if (v%3==2) { c.slope=.5; c.tail*=.2; c.hip*=1.2; c.neck*=.75; } else { c.neck*=.6; c.hump=.9; } break;
        case Motion::wader: if (v%3==1) { c.legs=2; c.hip*=.95; c.neck*=.8; } else if (v%3==2) { c.neck*=.25; c.skull*=1.9; } else { c.tail*=3; c.hip*=.7; } break;
        case Motion::paddler: if (v%3==1) { c.legs=3; c.gills=0; lean(1.4,1.); c.tailForm=1; } else if (v%3==2) { lean(.68,.76); c.tailForm=5; c.tail*=1.3; } else { c.legs=1; c.gills*=1.5; c.tail*=1.4; } break;
        case Motion::bird: if (v%3==1) { c.tailForm=1; c.tailSize*=.55; c.span*=.72; c.chord*=1.38; c.sweep=.1; } else if (v%3==2) { c.neck*=3.2; c.tailSize*=.6; c.skull*=1.15; c.tail*=.5; } else { c.wings=2; c.span*=.75; c.tailSize*=.7; } break;
        case Motion::skinwing: if (v%3==1) { c.tail*=4; c.ears=0; c.neck*=2.5; c.tailThick=.2; } else if (v%3==2) { c.wings=2; c.span*=.75; } else { c.skull*=1.6; c.span*=1.3; c.chord*=.75; } break;
        case Motion::fourwing: if (v%3==1) { c.tail*=.1; lean(2.1,2.1); c.span*=.8; } else if (v%3==2) { c.wings=1; c.span*=1.2; c.chord*=1.7; lean(1.3,1.3); } else { c.wings=3; } break;
        case Motion::beetle: if (v%3==1) { lean(.55,.75); c.hip*=1.8; c.neck*=2; } else if (v%3==2) { lean(1.45,1.5); c.hip*=.7; } else { c.legs=4; c.shield=.5; c.tail=T*.6; } break;
        case Motion::crawler: if (v%3==1) { c.legs=4; c.hip*=2.1; c.neck*=5; c.rise=.8; } else if (v%3==2) { lean(1.7,.8); } else { c.tail*=6; c.slope=.5; } break;
        case Motion::fanbird: if (v%3==1) { c.tailSize*=.62; c.neck*=1.7; c.hip*=1.15; } else if (v%3==2) { c.legs=2; c.hip*=.8; c.tailSize*=.8; } else { c.neck*=.3; c.skull*=1.5; c.hip*=.65; } break;
        case Motion::sailback: if (v%3==1) { c.legs=3; c.sail*=.65; c.tail*=1.3; } else if (v%3==2) { c.legs=1; c.level=true; c.sprawl=0; c.hip*=1.7; c.tail*=1.2; c.foreleg=T*.2; } else { c.sprawl=.8; c.hip*=.6; c.sail*=1.4; } break;
        case Motion::eelwing: if (v%3==1) { c.wings=2; c.span*=1.5; c.gills=0; c.neck*=3; } else { c.wings=4; c.span*=.75; c.tailForm=5; c.tailSize=T*.25; } break;
        case Motion::raywing: if (v%3==1) { c.tail*=.1; c.sweep=.9; c.span*=1.35; } else { c.tailForm=5; c.tailSize=T*.45; c.chord*=1.2; c.neck*=4; } break;
        case Motion::tallmany: if (v%3==1) { c.legs=4; c.slope=.7; c.hip*=.8; c.stalk=.6; } else if (v%3==2) { lean(2,1.8); c.sprawl=1.1; c.hip*=.75; c.tail=0; } else { c.tail*=6; } break;
        case Motion::swinger: if (v%3==1) { c.tail=T*1.4; c.tailThick=.2; c.slope=.6; } else { c.legs=3; c.slope=.7; c.neck*=2.5; } break;
        case Motion::column: if (v%3==1) { c.legs=9; c.neck*=.35; c.hip*=1.35; } else { c.legs=5; c.neck*=1.5; c.wide*=.82; } break;
        case Motion::frilled: if (v%3==1) { c.legs=2; c.hip*=.6; c.level=false; c.foreleg=0; } else { c.tail*=.3; c.slope=.7; c.frill*=.75; } break;
        case Motion::column6: if (v%3==1) { c.hump=1.1; c.slope=.25; c.tail*=2; } else { c.neck*=3; c.rise=.9; c.legs=4; } break;
        case Motion::whiptail: if (v%3==1) { c.legs=3; lean(.7,.8); } else { c.legs=1; c.sprawl=0; c.hip*=2.1; c.level=true; c.neck*=2; } break;
        case Motion::watcher: if (v%3==1) { c.legs=1; c.hip*=1.9; c.level=false; } else { lean(.7,1.35); c.legs=4; c.stalk=1.4; } break;
        case Motion::cross: if (v%3==1) { c.hip*=1.15; c.sprawl=.7; c.neck=c.wide*.6; } else { c.deep*=1.8; c.wide*=.75; c.hip*=.7; } break;
        default: break; } }

/// What a food makes of the whole body: who grazes carries a barrel, who breaks bones a heavy front, who drinks nectar next to nothing.
inline void mould(bestiary::Species& s, const Trade& t) {
    using namespace creature; auto& c=s.genome; if (c.plan==Plan::radial) { switch (t.food) { case Food::crowns: c.neck=std::max(c.neck,c.wide*.6)*1.35; c.hip*=1.15; break; case Food::fish: case Food::silt: c.hip*=1.35; c.thick*=.85; c.neck*=.5; break; case Food::weed: case Food::clams: c.wide*=1.15; c.deep*=.75; c.hip*=.8; break; case Food::light: c.deep*=.55; c.wide*=1.25; c.hip*=.7; c.neck*=.3; break; case Food::nests: c.deep*=1.35; c.wide*=.85; c.hip*=.75; break; case Food::lichen: c.deep*=1.3; c.hip*=.75; break; case Food::nectar: c.wide*=.8; c.hip*=1.2; break; default: break; } return; }
    struct Shape { double wide=1, deep=1, leg=1, neck=1, skull=1, tail=1, slope=0, hump=0; };
    static constexpr Shape all[std::size_t(Food::count)]{
        {1.22,1.18,.90,.85,.95,.7,-.04,0},{.92,.95,1.22,1.85,.85,.8,.20,0},{1.18,1.12,.86,.62,1.25,.45,.05,0},{1.15,1.05,.72,.5,1.18,.6,.22,.45},{.78,.80,1.15,1.2,.82,1.1,.0,0},{1.0,.92,.66,.8,.80,1.45,-.08,0},
        {1.38,.78,.70,.9,1.15,.8,.0,0},{.86,.84,.90,1.9,1.0,.9,.05,0},{.82,.85,1.02,1.05,1.0,1.25,.0,0},{1.05,1.12,1.0,.8,1.3,.8,.10,0},{1.0,.98,1.05,1.35,1.12,.35,.34,.3},{1.45,.72,.62,.7,.85,.8,.0,0},
        {1.12,1.22,.70,.6,1.0,.5,-.10,.5},{.84,1.05,.85,.7,.9,.8,.12,.6},{1.18,1.12,.82,.45,1.4,.6,.14,0},{1.15,.92,.62,1.1,.95,1.3,-.03,0},{1.1,1.3,.72,.7,.88,.55,-.12,0},{1.12,1.02,.80,.7,1.12,.9,.08,0}};
    const auto& q=all[std::size_t(t.food)]; const double size=std::cbrt(q.wide*q.deep); const bool flies=c.plan==Plan::flyer, crawls=c.plan==Plan::serpent; c.neck*=q.neck; c.skull*=q.skull; c.eye*=q.skull; c.frill*=q.skull; if (t.motion!=Motion::sting) c.tail*=q.tail; if (flies) return; if (crawls) { c.wide*=q.wide; c.deep*=q.wide; c.trunk/=q.wide*q.wide; return; }
    c.trunk/=size; c.wide*=q.wide/size; c.deep*=q.deep/size; c.web*=1/size; if (c.pillar<.9) c.hip*=q.leg; c.thick*=std::sqrt(q.wide); if (c.legs>1 && c.cover!=Cover::chitin && c.sprawl<.5) { c.slope+=q.slope; c.hump+=q.hump; } if (c.sail>0) c.hump=0; }

/// What was changed one by one has to stand and walk together: legs as long as their thickness asks for, a pace that fits them, a head the neck can hold.
inline void sound(bestiary::Species& s, const bestiary::Ground& at) {
    using namespace creature; auto& c=s.genome; const double T=c.trunk; if (c.plan==Plan::flyer) { c.skull=std::min(c.skull,T*.46); return; } if (c.plan!=Plan::walker) { if (c.plan==Plan::serpent) { c.deep=std::min(c.deep,c.deep/c.wide*T*.11); c.wide=std::min(c.wide,T*.11); c.speed=std::min(c.speed,T*.65); if (c.coil>0) { static constexpr double house[]{.20,.16,.110,.20}; c.coil=T*house[std::clamp(c.coils,1,4)-1]; } }      // a thicker or a faster one would stretch in its bends, a broader house catch on stones
        if (c.plan==Plan::radial) { c.deep=std::max(c.deep,c.wide*.44); c.thick=std::min({c.thick,c.hip*.27,c.wide*.115}); if (c.legs==4) { c.hip=std::clamp(c.hip,c.wide*.88,c.wide*.94); c.thick=std::min(c.thick,c.wide*.072); } if (c.legs==5) { c.thick=std::min(c.thick,c.wide*.076); c.neck=std::min(c.neck,c.wide*3.6); } c.speed=.36*std::sqrt(9.8*at.G*c.hip)*(c.sprawl>.5 ? .65 : 1); } return; }
    const bool hard=c.cover==Cover::chitin; c.wide=std::min(c.wide,T*(hard ? 1.06 : .64)); if (c.wide>T) c.deep=std::max(c.deep,c.wide*.30); if (hard && (c.skull<T*.12 || c.skull<c.deep*.58)) c.stalk=0;      // on a head so small against the body stalks hardly come out of it
    if (c.sprawl>.5) c.spade=0; if (c.spade>0 && c.legs==3 && c.spines>0) { c.spines=0; c.flank=c.deep*.3; } if (c.sprawl>.9 && c.club>0) c.tail=std::min(c.tail,T*.8); if (!hard && c.sprawl>.5 && c.sprawl<.9) c.hip=std::max(c.hip,T*.29);
    c.hip=std::max(c.hip,T*(hard ? c.wide>T*.8 ? .37 : .30 : c.spade>0 ? .26 : .22)); if (hard && c.wide>T) c.hip=std::min(c.hip,T*.58); if (hard && c.legs==3) c.sprawl=std::min(c.sprawl,.55); c.thick=std::min(c.thick,c.hip*(hard ? .17 : c.pillar>.5 ? .22 : c.spade>0 ? .18 : .205)); if (const Foot foot=footOf(c);foot==Foot::cloven || foot==Foot::whole) c.thick=std::min(c.thick,c.hip*.17); if (c.legs>1) c.slope=std::min(c.slope,hard ? .55 : .80); if (c.quills>0) c.slope=std::max(c.slope,0.); c.spade=std::min(c.spade,c.thick*2); c.speed=.36*std::sqrt(9.8*at.G*c.hip)*(c.sprawl>.5 ? .62 : 1)*(c.legs>2 ? .8 : 1); }

/// Colours: most are those of the ground they hide on, a few warn or call.
inline void paint(bestiary::Species& s, const Trade& t, const bestiary::Ground& at, creature::Dice& e) {
    using namespace creature; using bestiary::detail::tone; auto& c=s.genome; const V ground=at.dry ? at.in.sand : at.in.soil; const bool warns=t.guard==Guard::glow || t.motion==Motion::sting, calls=t.guard==Guard::crest || t.motion==Motion::fourwing || t.motion==Motion::skinwing || t.motion==Motion::beetle; const double pale=at.zone==0 ? .30 : at.dry ? .24 : at.npp>800 ? .10 : .16;
    const V own=mix(ground,mix(at.in.cover,at.in.sand,.4),e.in(0,.45)); c.base=tone(own,e.in(-.55,.55)*(calls ? 3 : 1),calls ? 1.45 : e.in(1.,1.8),pale*e.in(.55,1.7)); c.belly=tone(c.base,e.in(-.2,.2),.75,std::min(.6,pale*2.4)); c.mark=tone(c.base,e.in(-.4,.4),warns ? 1.4 : 1,(e.luck(.3) ? 3.2 : .28)*pale); c.accent=tone(c.accent,e.in(-2.6,2.6),1.25,e.in(.14,.30)); if (warns) { c.base=tone(c.base,0,.8,.045); c.mark=tone(c.accent,0,1.2,.26); c.marks=e.luck(.5) ? Marks::stripes : Marks::rings; } c.lit=tone(c.accent,0,1.5,.5); c.contrast=e.in(.7,1.2); }

/// The mouth and the tool for a food.
inline void feed(bestiary::Species& s, const Trade& t, creature::Dice& e) {
    using namespace creature; auto& c=s.genome; const double T=c.trunk, S=c.skull; const bool walks=c.plan==Plan::walker, hard=c.cover==Cover::chitin; (void)e;
    switch (t.food) {
        case Food::grass: c.head=Head::hammer; c.broad=walks && !hard ? 1.15 : 1; break; case Food::crowns: c.head=walks && t.motion!=Motion::highneck && t.motion!=Motion::crawler ? Head::trunk : Head::snout; if (c.head==Head::trunk) c.nose=S*1.5; break; case Food::nuts: c.head=Head::beak; c.skull*=1.12; break;
        case Food::roots: c.head=Head::snout; if (walks && !hard) c.tusk=S*.85; if (c.legs>1 && !hard) c.spade=std::max(c.spade,T*.09); break; case Food::nectar: c.head=Head::snout; if (c.plan==Plan::radial) { c.feelers=3; c.feeler=c.wide*1.0; } c.probe=S*(c.plan==Plan::flyer ? 1.5 : 1.25); if (c.plan==Plan::radial) c.probe=0; break; case Food::nests: c.head=Head::jaw; c.skull*=.92; if (t.motion==Motion::flat) c.skull*=1.25; if (c.plan==Plan::radial) { c.feelers=5; c.feeler=c.hip*.75; } if (c.legs>1 && !hard && walks) c.spade=std::max(c.spade,T*.12); break;
        case Food::silt: c.head=Head::hammer; if (walks) c.comb=S*.55; break; case Food::fish: c.head=Head::jaw; c.skull*=1.18; if (c.plan==Plan::radial) { c.feelers=8; c.feeler=c.hip*.85; } break; case Food::small: c.head=Head::snout; if (c.plan==Plan::radial) { c.feelers=6; c.feeler=c.wide*.8; } if (!hard) c.fangs=S*.07; break; case Food::big: c.head=Head::maw; c.skull*=1.2; if (!hard) c.fangs=S*.11; c.thick*=1.08; break;
        case Food::dead: c.head=c.plan==Plan::flyer || t.motion==Motion::runner ? Head::beak : Head::maw; c.skull*=1.1; break; case Food::light: c.head=Head::blunt; break;      // the leaves: leafed()
        case Food::lichen: c.head=Head::blunt; if (walks) c.keel=S*.22; break; case Food::sap: c.head=Head::beak; c.probe=walks || c.plan==Plan::flyer ? S*.7 : 0; break;
        case Food::wood: c.head=Head::blunt; c.skull*=1.15; if (walks && !hard) { c.tusk=S*.5; } break; case Food::weed: c.head=Head::blunt; if (walks && !hard) { c.feelers=6; c.feeler=S*.8; } break; case Food::fungi: c.head=Head::snout; if (walks && !hard) c.nose=0; if (walks) { c.feelers=2; c.feeler=S*1.1; } break; case Food::clams: c.head=Head::blunt; c.broad=1; if (walks && !hard) c.tusk=S*.65; break; case Food::count: break; } }

/// What keeps it from being eaten.
inline void guarded(bestiary::Species& s, const Trade& t, creature::Dice& e) {
    using namespace creature; auto& c=s.genome; const double S=c.skull;
    switch (t.guard) {
        case Guard::horns: { static constexpr Horn kinds[]{Horn::spikes,Horn::curved,Horn::branched,Horn::fan,Horn::blade,Horn::spiral,Horn::nose}; c.horn=c.cover==Cover::chitin ? Horn::nose : kinds[(int(t.motion)*3+int(t.food))%6]; if (c.plan==Plan::radial) c.horn=Horn::spikes; c.horns=c.plan==Plan::radial ? c.wide*.45 : S*e.in(.9,1.5); break; }
        case Guard::quills: c.cover=Cover::fur; c.quills=c.trunk*.20; c.quillThick=1; c.neck*=1.4; break; case Guard::shell: c.cover=c.cover==Cover::fur ? Cover::skin : c.cover; c.hump=0; c.slope=std::min(c.slope,.1); c.shell=1+e.pick(4); c.shellHigh=.42; c.coat=0; break; case Guard::plates: c.shield=.9; break; case Guard::spikes: if (c.cover==Cover::chitin) c.flank=c.deep*.4; else { c.spines=c.deep*.42; const bool sides=e.luck(.5); c.flank=sides && t.motion!=Motion::flat ? c.deep*.3 : 0; } break;
        case Guard::club: c.tail=std::max(c.tail,c.trunk*.8); c.tailThick=.45; c.club=c.trunk*.07; break; case Guard::crest: c.horn=(int(t.motion)+int(t.food))%2 && S>c.trunk*.18 ? Horn::veil : Horn::flags; c.horns=S*1.0; if (c.cover==Cover::fur) { c.horn=Horn::none; c.mane=S*.55; } break; case Guard::glow: c.glow=.75; break; case Guard::brood: c.brood=9; break; default: break; } }

/// The kinds of trades of a planet, each with the land it is for. give: false when the body came out like another of them after all; one more is then tried in its place.
inline void trades(const std::vector<bestiary::Ground>& at, std::uint64_t seed, const std::function<bool(int,const bestiary::Offer&)>& give) {
    using namespace bestiary; double rich=0, age=0; for (const auto& g:at) { rich=std::max(rich,g.npp); age=g.age; } const int most=int(std::lround(100*std::min(1.,age*1.15)*creature::smooth(0,500,rich))); std::uint64_t n=0; int done=0;
    for (const Trade& t:chosen(at,most+most/6,seed)) { if (done>=most) break; const Ground g=at[std::size_t(t.ground)]; const auto& row=motions()[std::size_t(t.motion)]; const auto& food=foods()[std::size_t(t.food)]; creature::Dice d(seed^(0x9d2c5680ull*(++n))); const double heavy=std::pow(g.G,-1.1)*(row.hard ? std::clamp(g.oxygen/.21,.3,3.) : std::clamp(std::sqrt(g.npp/900),.5,1.3)); double kg=std::exp(d.in(std::log(row.least),std::log(row.most)))*heavy; if (t.food==Food::light) kg=std::min(kg,sunny(t.motion,g)/1.3);
        const bool flies=t.motion==Motion::bird || t.motion==Motion::skinwing || t.motion==Motion::fourwing || t.motion==Motion::eelwing || t.motion==Motion::raywing, floats=t.motion==Motion::balloon; const Way way=floats ? Way::drifter : flies ? (t.motion==Motion::bird || t.motion==Motion::raywing ? Way::soarer : Way::flock) : food.hunts ? (kg>60 ? Way::hunter : Way::stalker) : kg>900 ? Way::giant : kg<12 ? Way::small : Way::herd;
        done+=give(t.ground,{way,kg,[=](Species& s, creature::Dice& e) {
            auto& c=s.genome; const auto was=c; if (floats) c.legs=4+e.pick(4); body(s,t,g,kg,e); if (floats) { c=was; c.legs=3+int(t.food)%5; c.wings=1+e.pick(3); }
            other(s,t); mould(s,t); feed(s,t,e); guarded(s,t,e); sound(s,g); if (t.food==Food::light) leafed(s,g); paint(s,t,g,e); s.hunts=food.hunts; s.motion=int(t.motion)+1; s.food=int(t.food)+1; s.called={row.called}; s.from=food.from; s.line=std::string(row.line)+"\u00a0"+food.line; s.telling=20; s.least=food.hunts ? 1 : 2; s.most=food.hunts ? 2 : kg>400 ? 4 : 7; s.share=food.hunts ? .8 : 1.4; }}); } }
} // namespace aiverse::genesis::builds
