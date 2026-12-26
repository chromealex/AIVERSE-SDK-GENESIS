#pragma once
// Animals the planet's own numbers give (src/Bestiary.h), in the words of fauna.json: the page adds them to its table, and Fauna.h cannot
// tell them from kinds with files of their own. Their bodies are made when somebody comes near, by the same worker that made the list.
#include "../planet/Json.h"
#include "../../src/FilmBeasts.h"
#include "../../src/CreatureFile.h"
#include "../../src/CreatureSkin.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <set>
#include <string>
#include <vector>

namespace genesis::world {
namespace made {
namespace B=aiverse::genesis::bestiary; namespace C=aiverse::genesis::creature;

/// The numbers of a planet (systems.json, worlds.json) as the bestiary takes them. False: not such numbers, or no animals there.
inline bool read(const planet::Json& j, B::Input& in) {
    if (!j.has("make.env.13") || !(j.number("radiusKm")>0) || (j.word("stage")!="animals" && !j.has("cast") && !j.has("make.world.kind"))) return false;
    auto& P=in.planet; auto& e=P.env; int k=0;
    for (auto* x:{&e.gravity_mg,&e.pressure_Pa,&e.oxygen_permille,&e.temperature_C,&e.light_permille,&e.red_permille,&e.ocean_permille,&e.rain_mm,&e.carbon_ppm,&e.locked,&P.tiltTenths,&P.dayHours,&P.orbitMilliAU,&P.eccentricityPermille}) *x=std::llround(j.number("make.env."+std::to_string(k++)));
    in.seed=std::strtoull(std::string(j.word("seed")).c_str(),nullptr,10); in.folk=j.yes("folk"); in.homes=j.yes("homes"); in.small=j.yes("small"); in.hive=j.yes("hive"); in.upright=j.yes("upright"); in.strange=j.yes("strange"); in.lives=j.yes("lives"); in.lineage=j.yes("lineage"); in.who=j.word("who"); in.cast=j.word("cast"); if (const auto w=j.word("make.world.kind");!w.empty()) { auto& o=in.world; o.kind=w=="giant" ? o.giant : w=="shell" ? o.shell : o.rock; o.barK=j.number("make.world.barK",o.barK); o.mu=j.number("make.world.mu",o.mu); o.heatWm2=j.number("make.world.heatWm2",0); o.waterKm=j.number("make.world.waterKm",0); } if (j.has("isles.lat")) { in.rocks[0]=j.number("isles.lat"); in.rocks[1]=j.number("isles.lon"); } in.radiusKm=j.number("radiusKm"); in.ageGyr=j.number("make.ageGyr",4.5); in.starK=j.number("star.temperatureK",5772); in.airKg=1.2*j.number("air.densityPermille",1000)/1000;
    const auto colour=[&](const std::string& at, C::V& o) { if (j.has(at+".2")) o={j.number(at+".0"),j.number(at+".1"),j.number(at+".2")}; };
    colour("ground.soil",in.soil); colour("ground.sand",in.sand); colour("plants.ground.leafColor",in.cover); return true;
}

/// A name from what is seen first on the body; keys of examples/atlas/lang.
inline std::vector<const char*> names(const B::Species& s) {
    if (!s.called.empty()) return s.called; using W=B::Way; using P=C::Plan; using H=C::Horn; const auto& g=s.genome; std::vector<const char*> n; const auto say=[&](bool is, const char* w) { if (is) n.push_back(w); };
    using K=B::Kin; const std::vector<std::vector<const char*>> like{{"Страхозуб","Двуногий ловец"},{"Башнешей","Высокошей"},{"Воротничник","Трирог"},{"Булавохвост","Панцирник"},{"Гребнелёт","Пальцекрыл"}}; if (s.kin!=K::none) { n=like[std::size_t(s.kin)-1]; if (g.seed/7%2) std::swap(n[0],n[1]); return n; }
    if (g.guise && g.plan==P::home) return {"Дерево-гнездовье"};
    if (g.guise>=10) return {std::array{"Житель","Жительница","Старейшина","Ребёнок"}[std::size_t(g.guise-10)%4]};
    if (g.guise) return {std::array{"Листвяк-фонарщик","Листвяк-собиратель","Старейшина листвяков","Маленький листвяк"}[std::size_t(g.guise-1)%4]};
    if (g.plan==P::upright) return {g.gravity<6 ? "Верховники" : "Шелохи"};
    if (g.plan==P::home) return {"Дом-дерево"};
    if (s.realm>=0) switch (s.niche) { case B::Niche::leaper: return {"Прыгун","Скакун"}; case B::Niche::strider: return {"Ходульник","Голенастик"}; case B::Niche::fisher: return {"Рыболов","Береговик"}; case B::Niche::ribbon: return {"Лентоход","Стоножник"}; case B::Niche::swarm: return {"Роевик","Мошкара","Жужелётка"}; default: say(s.niche==B::Niche::digger,"Норник"); say(s.niche==B::Niche::browser,"Листоед"); say(s.niche==B::Niche::runner,"Быстроног"); break; }
    if (g.plan==P::floater) return {"Небесный кит","Пузырник","Облачник"};
    if (g.plan==P::flyer) { if (s.way==W::soarer) n.push_back(std::array{"Парильщик","Кружильщик","Парусокрыл"}[g.seed/7%3]); say(g.wings==1 && g.cover==C::Cover::skin,"Перепончатник"); say(g.horn==H::fan,"Хохлатка"); say(g.wings==2,"Четырёхкрыл"); say(g.wings==3,"Шестикрыл"); say(g.head==C::Head::hammer,"Лопатонос"); say(g.head==C::Head::beak,"Острокрыл"); for (auto w:{"Порхун","Ветрокрыл","Свистун","Стрекотун","Верхолёт"}) n.push_back(w); return n; }
    if (g.plan==P::serpent) return {s.hunts ? "Змей-охотник" : "Змеевик","Ползун"};
    if (g.plan==P::radial) { say(s.hunts,"Хватальщик"); say(s.way==W::giant,"Башенник"); say(g.horns>0,"Венценосец"); say(g.neck>g.wide*.5,"Столбоход"); for (auto w:{"Кругоход","Паукоход","Бочкоход","Звездоног"}) n.push_back(w); return n; }
    if (g.cover==C::Cover::chitin) { say(g.stalk>0,"Стебельчатоглаз"); for (auto w:{"Членистоход","Жуковик"}) n.push_back(w); return n; }
    if (s.way==W::hunter) { say(g.sail>0,"Гребенчатый охотник"); for (auto w:{"Ловчий","Клыкач","Гонец"}) n.push_back(w); }
    if (s.way==W::stalker) for (auto w:{"Лазутчик","Засадник"}) n.push_back(w);
    if (s.way==W::giant) n.push_back(std::array{"Исполин","Великан","Тяжелоступ","Громада"}[g.seed/7%4]); say(g.sail>g.deep*.4 && !s.hunts,"Парусник"); say(g.shield>0,"Щитоспин"); say(g.horn==H::curved,"Рогач"); say(g.horn==H::branched,"Ветворог"); say(g.horn==H::nose,"Рогонос"); say(g.horn==H::fan,"Веерник"); say(g.horn==H::spikes,"Шиполоб"); say(g.head==C::Head::trunk,"Хоботник"); say(g.spines>0,"Шипоспин"); say(g.hump>0,"Горбач"); say(g.head==C::Head::hammer,"Молотоглав"); say(g.head==C::Head::beak,"Клюворыл");
    say(s.way==W::small,"Мелкоход"); say(g.neck>g.trunk*.55,"Долгошей"); say(g.legs==1,"Двуног"); say(g.legs>=3,"Многоног"); say(g.marks==C::Marks::stripes,"Полосатик"); say(g.marks==C::Marks::spots || g.marks==C::Marks::rings,"Пятнистик"); for (auto w:{"Степняк","Бродяга","Скиталец","Тихоход"}) n.push_back(w); return n;
}
/// Where it lives, behind the name of a kind of one part of the planet: there are hundreds of them. The two stand apart by a no-break space, so that a page can
/// translate each (say() of examples/atlas/i18n.js).
inline constexpr const char* kGap="\u00a0";
inline const std::vector<const char*>& epithets(int which) {       // 0 to 5: cold, mild, warm, and one more on dry land; 6 woods, 7 the air, 8 lit water, 9 the dark, 10 anywhere
    static const std::vector<const char*> all[]{
        {"снежных равнин","холодных лугов","мшистых болот","талых озёр","каменистой тундры","долгой зимы"},
        {"мёрзлой пустыни","ледяных ветров","голых скал","сухого мороза","серых осыпей","инистых камней"},
        {"зелёных долин","высоких трав","пологих холмов","речных лугов","прохладных туманов","цветущих равнин"},
        {"сухих степей","пыльных ветров","бурых холмов","солёных озёр","редких кустов","глиняных оврагов"},
        {"тёплых дождей","душных низин","влажных равнин","красных берегов","густых трав","жарких долин"},
        {"горячих песков","каменной пустыни","раскалённых скал","высоких дюн","сухих русел","соляных полей"},
        {"тенистого леса","глухой чащи","лесных опушек","старых деревьев","лесных ручьёв","палой листвы"},
        {"высоких облаков","тёплых ветров","утреннего неба","скальных карнизов","вечерних гроз","дальних перелётов"},
        {"светлых отмелей","высоких волн","тёплых течений","каменных рифов","тихих заливов","солёных брызг","песчаных банок","открытого моря"},
        {"глубокой тьмы","морских впадин","холодных глубин","донного ила","вечной ночи","чёрных скал"},
        {"дальних краёв","туманных берегов","восходного края","закатного края","тихих мест","больших рек","горных склонов","широких просторов","южных ветров","северных ветров","долгих дорог","старых гор","ранней зари","поздних сумерек","ясных дней","грозовых туч"}};
    return all[std::size_t(which)];
}
/// The first of these names that nobody has yet, behind it where it lives.
inline std::string named(const std::vector<const char*>& nouns, int where, std::uint64_t seed, std::set<std::string>& taken) {
    std::string one; for (int list:{where,10}) { const auto& e=epithets(list); for (std::size_t i=0;i<e.size();++i) for (const char* w:nouns) { one=std::string(w)+kGap+e[(i+std::size_t(seed%997))%e.size()]; if (taken.insert(one).second) return one; } } return one;
}
/// Why it is so, from the numbers that made it.
inline constexpr const char* kGut="Траву и листья для него переваривают микробы в желудке: от них {1} % его пищи.";
inline const char* reason(const B::Species& s, const B::Input& in) {
    using W=B::Way; const double g=double(in.planet.env.gravity_mg)/1000; const bool cold=s.warm.hi<19, dry=s.cover.hi<.5;
    if (s.gift && s.way!=W::folk && (s.gift==3 || s.gift>5 || s.kin!=B::Kin::none || s.genome.seed%5<3)) switch (s.gift) {      // what it has from the first forebear of all here (Strange.h)
        case 1: return "Дышит трубами на спине: воздух идёт насквозь, и дышать легче. Это бережёт ему {1} % сил.";
        case 2: return "Вокруг рта растут мягкие щупальца. Ими он пробует почву и корм на вкус, ощупывает дорогу и здоровается с сородичами.";
        case 3: return "Листья на спине дают ему {1} % пищи: тело маленькое и холоднокровное, поэтому расходует мало.";
        case 4: return "Вдоль боков тянутся ряды маленьких глаз: они замечают движение со всех сторон. Главные глаза на голове нужны, чтобы рассмотреть.";
        case 5: return "Под горлом у него пузырь с тонкой яркой кожей. Этим пузырём он говорит: гудит низко, и слышно далеко.";
        case 6: return "В коже живут водоросли, и он целыми днями лежит на свету. Свет даёт ему {1} % пищи, а водорослям достаются дом и вода.";
        case 7: return "В мокрой шерсти живут водоросли. Света им хватает лишь на {1} % его пищи, зато зелёного зверя труднее заметить в лесу.";
        default: break; }
    switch (s.kin) {
        case B::Kin::tyrant: return "Похож на хищных динозавров Земли, но не родня им: крупная добыча и две быстрые ноги дают похожее тело.";
        case B::Kin::tower: return "Похож на длинношеих динозавров: достаёт листву, до которой другим не дотянуться. Высоту головы ограничивает тяжесть: сердцу надо поднять туда кровь.";
        case B::Kin::horned: return "Похож на рогатых динозавров: рога и костяной воротник защищают стадо от крупных хищников.";
        case B::Kin::armoured: return "Похож на панцирных динозавров: вместо быстрых ног у него броня и тяжёлый хвост.";
        case B::Kin::membrane: return "Похож на птерозавров: крыло из кожи натянуто на один длинный палец. Размах посчитан по тяжести и атмосфере.";
        case B::Kin::none: break;
    }
    if (s.genome.guise) { if (s.way==W::home) return "Дом листвяков: под ветвями раскидистого дерева на толстых верёвках висят плетёные гнёзда. На ветру они качаются, но не ломаются, а хищнику до них не достать.";
        if (!s.why.empty()) switch (s.genome.guise) {
            case 12: return "Самый старый в роду. Прожил много лет, учит молодых и хранит память народа.";
            case 13: return "Ребёнок. Голова у него уже почти взрослая, а тело ещё растёт.";
            default: return "Разумный народ этой планеты. Его тело модель вывела из тяжести, атмосферы, света и здешних зверей. У каждого гостя здесь живёт свой народ."; }
        switch (s.genome.guise) {
            case 10: case 11: return "Разумный народ этой планеты. Его предки бегали на четырёх лапах, но встали на две ноги, и руки освободились для орудий.";
            case 12: return "Самый старый в роду. Учит молодых делать орудия и помнит, где искать еду и воду.";
            case 13: return "Ребёнок разумного народа. Растёт долго, потому что большому мозгу нужны годы, чтобы научиться всему.";
            case 1: return "Ходит по лесу в сумерках и носит фонарь на шесте. Большие уши похожи на листья: ими он слушает лес и прячется в зелени.";
            case 2: return "Собирает ягоды, семена и травы и носит их домой в корзине. Рост небольшой, поэтому еды ему хватает и под деревьями.";
            case 3: return "Самый старый в роду: шерсть у него поседела. Помнит, где растёт еда и куда уходить от непогоды.";
            default: return "Детёныш листвяков. Голова у него кажется большой, потому что тело ещё не выросло."; } }
    switch (s.niche) {
        case B::Niche::leaper: return "Передвигается прыжками на двух сильных ногах, а длинный хвост держит равновесие.";
        case B::Niche::strider: return "Высокие тонкие ноги поднимают тело над травой и мелкой водой: издали видно и корм, и хищника.";
        case B::Niche::fisher: return "Держится у воды и хватает добычу длинными челюстями.";
        case B::Niche::ribbon: return "Много пар ног несут длинное низкое тело под камнями и корнями. Дышит через покровы, поэтому размер ограничен кислородом.";
        case B::Niche::swarm: return "Мелкие летуны держатся роем: в толпе труднее поймать одного.";
        case B::Niche::digger: return "Роет норы: короткие сильные ноги и маленькие уши под землёй удобнее.";
        case B::Niche::browser: if (!s.hunts) return "Длинная шея достаёт листву, до которой не дотянуться тем, кто ест траву."; break;
        default: break;
    }
    switch (s.way) {
        case W::folk: return "Лесной народ. Верхними руками лазают, нижними работают, а по длинной шерсти стекает дождь.";
        case W::home: return "Дерево-великан: в кроне настилы, плетёные хижины и лестницы лесного народа. Тяжесть мала, поэтому ствол вырос таким высоким.";
        case W::drifter: return "Атмосфера здесь такая плотная, что мешок с лёгким газом держит всё тело на весу.";
        case W::soarer: return in.airKg>1.8 ? "Плотная атмосфера хорошо держит крылья: он кружит часами почти без взмахов." : "Размах крыльев такой, какого требуют здешние атмосфера и тяжесть.";
        case W::flock: return "Летает стаей. Размер крыльев посчитан по весу тела и плотности атмосферы.";
        case W::hunter: return "Охотится на стада, держится парой или небольшой стаей.";
        case W::stalker: return "Охотник-одиночка: подкрадывается, а не гонится.";
        case W::giant: return g<.8 ? "Тяжесть здесь мала, а еды много, поэтому он вырос таким большим." : "Самый крупный зверь там, где больше всего корма.";
        case W::small: return cold ? "Мелкий зверь холодных земель: кормится тем, что не достают большие." : dry ? "Мелкий зверь сухих земель: ему хватает и редкого корма." : "Мелкий зверь: кормится тем, что не достают большие.";
        default: break;
    }
    if (s.way==W::herd && !s.hunts && s.genome.seed%3==0) return kGut;
    if (cold) return "Живёт в холоде: короткие уши, шея и хвост берегут тепло."; if (dry) return "Живёт на сухих землях. Корма мало, поэтому стадо всё время в пути.";
    if (g>1.7) return "Тяжесть велика, поэтому тело низкое, а ноги толстые."; if (g<.7) return "Тяжесть мала, поэтому ноги длинные и тонкие."; if (in.starK>6400) return "Светлая спина отражает жёсткий свет горячей звезды."; return "Пасётся стадами там, где больше корма.";
}
/// The line with its number: what light, breath or microbes bring him, in per cent of all he spends (src/Bargain.h).
inline std::string told(std::string line, const B::Species& s) {
    const auto at=line.find("{1}"); if (at==std::string::npos) return line; namespace A=aiverse::genesis::bargain; const auto& c=s.genome; const double part=100*(line!=kGut ? s.fed : A::gut({s.massKg,c.cover==C::Cover::fur || c.cover==C::Cover::feathers || s.massKg>60}));
    char n[16]; if (part>=1) std::snprintf(n,sizeof n,"%.0f",part); else { std::snprintf(n,sizeof n,"%.1f",std::max(part,.1)); if (char* dot=std::strchr(n,'.')) *dot=','; } return line.replace(at,3,n); }

/// Of those that roll: metres a second of a usual day's wind; how much it speeds them up, m/s² for every (m/s)² by which it is faster than they: half its density by drag and section over mass.
inline double wind(const B::Input& in) { namespace P=aiverse::genesis::bodyplan; const auto& e=in.planet.env; return 3.3*double(P::surfaceWind(e,P::factors(e).density))/1000; }
inline double drag(const B::Species& s, const B::Input& in) { const double r=C::rolling::radius(s.genome); return .5*in.airKg*(s.genome.roll==2 ? .7*C::kPi*r*r : .9*2*r*s.genome.wide)/std::max(s.massKg,1e-3); }

/// What of the planet made the body, for the words of examples/site/why.js: the numbers of the planet it hung on and what came of them. Nothing for those of a film and for the folk, whose bodies are drawn.
inline std::string causes(const B::Species& s, const B::Input& in) {
    if (!in.cast.empty() || s.way>=B::Way::folk) return {};
    static constexpr const char* plans[]{"walker","radial","serpent","flyer","floater","upright","home","whirl","seed"}; static constexpr const char* covers[]{"fur","feathers","scales","skin","chitin","plates"};
    const auto& g=s.genome; const auto& e=in.planet.env; std::string o="{\"plan\":\""+std::string(plans[std::size_t(g.plan)])+"\",\"cover\":\""+covers[std::size_t(g.cover)]+"\""; const auto put=[&](const char* k, double v) { if (v==0) return; char t[48]; std::snprintf(t,sizeof t,",\"%s\":%.4g",k,v); o+=t; };
    put("g",double(e.gravity_mg)/1000); put("air",in.airKg); put("star",in.starK); put("o2",double(e.pressure_Pa)/1e5*double(e.oxygen_permille)/1000); put("legs",g.legs); put("eyes",g.eyes); put("kin",s.kin!=B::Kin::none); put("small",s.way==B::Way::small);
    if (!s.top) { put("cold",s.warm.hi<15); put("hot",s.warm.lo>=16); }
    put("tail",g.tail); put("ears",g.ears); put("sail",g.sail); put("horns",g.horn==C::Horn::none ? 0 : g.horns); put("marks",g.marks!=C::Marks::plain); put("span",g.wings && g.plan==C::Plan::flyer ? 2*g.span+g.wide : 0); return o+"}";
}

/// What one of a people wears, piece by piece as Garb.h, UprightBody.h and MindBody.h draw it, and by what of their life it is cut: for the words of examples/site/why.js. Empty: nothing.
inline std::string outfit(const B::Species& s) {
    namespace P=C::hominid; const auto& f=s.genome.face; const bool child=s.genome.guise==P::Child; if (s.way!=B::Way::folk || !s.cut || f.kin==P::Hived || (f.kin==P::Strange && f.form.swarm>1)) return {}; std::string o; const auto put=[&](bool on, const char* piece) { if (on) o+=std::string(o.empty() ? "\"" : ",\"")+piece+'"'; };
    if (f.kin==P::Upright) { const auto& w=f.own.wear; put(w.body==1,"shirt"); put(w.body==2,"coat"); put(w.body==3,"robe"); put(w.body==4,"vest"); put(w.body==5,"mantle"); put(w.legs==1,"breeches"); put(w.legs==2,"wraps"); put(w.low==1,"kilt"); put(w.low==2,"leaves"); put(w.low==3,"loincloth"); put(w.boots,"boots"); put(w.shoulders==2,"shawl"); put(w.shoulders==3,"cape"); put(w.waistcoat,"waistcoat"); put(w.sash,"sash"); put(w.collar,"collar"); put(w.cuffs,"cuffs"); put(w.straps>0,"straps"); put(w.pouches>0,"pouches"); put(w.beads && w.shoulders!=2,"beads"); }
    else if (f.kin==P::Strange) { const auto& w=f.form; put(w.cloak==1,"cloak"); put(w.cloak==2,"leaves"); put(w.belts>0,"belt"); put(w.harness,"harness"); put(w.pouches>0,"pouches"); put(w.bands,"bands"); put(w.beads,"beads"); }
    else { put(f.garb>0,"wrap"); put(f.garb<=0,"hide"); put(true,"belt"); put(!child,"pouches"); put(!child,"bands"); put(!child && f.kin!=P::Plumed,"beads"); put(f.furs>0,"furs"); }
    static constexpr const char* by[]{"none","wings","cold","weight","water","dry","leaves","climb","night","plain","custom"}; return o.empty() ? o : "{\"as\":["+o+"],\"by\":\""+by[s.cut]+"\""+(child ? ",\"child\":true" : s.genome.guise==P::Elder ? ",\"elder\":true" : "")+"}";
}

struct List { B::Input in; std::vector<B::Species> kinds; std::vector<C::Body> bodies; std::string text; };

/// Ways of life in the order a page names them when it has room for a few kinds only: one of each is enough.
inline int rank(const B::Species& s) {
    if (s.telling>=0) return s.telling;
    using W=B::Way; using K=B::Kin; switch (s.kin) { case K::tyrant: return 5; case K::tower: return 7; case K::horned: return 9; case K::membrane: return 11; case K::armoured: return 14; case K::none: break; }
    switch (s.way) { case W::folk: return 0; case W::home: return 1; case W::herd: return 2; case W::giant: return 3; case W::hunter: return 4; case W::soarer: return 6; case W::drifter: return 8; case W::small: return 10; case W::stalker: return 12; case W::flock: return 13; } return 13;
}
/// {"grounds":{...},"kinds":[...]} for the table of fauna.json. id: of the body; tag: other for a planet that was changed.
/// Everybody of a planet: by its numbers, or those a film shows there (src/FilmBeasts.h).
inline std::vector<B::Species> kinds(const B::Input& in, int most=14) { if (!in.cast.empty()) return B::cast(in); auto all=B::make(in,most); B::dressed(all,in); return all; }

/// only: numbers of those to write (census::Living, as the page leaves them), none: all. Files and names are the same either way.
inline std::string table(const std::string& id, List& l, int most=14, const std::vector<int>* only=nullptr) {
    l.kinds=kinds(l.in,most); l.bodies.clear(); std::string grounds, kinds; std::set<std::string> taken; const auto num=[](double v) { char t[32]; std::snprintf(t,sizeof t,"%.5g",v); return std::string(t); }; const auto file=[&](int i) { return "gen:"+id+":"+std::to_string(i); };
    for (int i=0;i<int(l.kinds.size());++i) { auto& s=l.kinds[std::size_t(i)]; if (s.realm<0) { const auto body=C::make(s.genome,false); s.length=body.length; s.tall=body.tall; } else C::measure(s.genome,s.length,s.tall);      // hundreds of them: their size without a skin
        const bool cold=s.warm.hi<19;
        if (s.name.empty()) { if (s.realm>=0) s.name=s.from && taken.insert(s.called[0]+std::string(kGap)+s.from).second ? s.called[0]+std::string(kGap)+s.from : named(names(s),s.woods ? 6 : s.top>0 ? 7 : s.zone*2+s.dry,s.genome.seed,taken); else for (const char* w:names(s)) { s.name=w; if (taken.insert(w).second) break; } if (s.line.empty()) s.line=told(reason(s,l.in),s); } const std::string ground="gen-"+id+"-"+std::to_string(i);
        if (only && std::find(only->begin(),only->end(),i)==only->end()) continue;
        grounds+=(grounds.empty() ? "" : ",")+std::string("\"")+ground+"\":{\"trees\":["+num(s.trees.lo)+","+(s.realm>=0 || s.way>=B::Way::folk || s.trees.hi==1 || !l.in.cast.empty() ? num(s.trees.hi) : s.top>0 ? "1" : s.way==B::Way::giant ? "0.8" : s.massKg>1500 ? "0.88" : "0.97")+"],"+(s.sand.hi<1 ? "\"sand\":["+num(s.sand.lo)+","+num(s.sand.hi)+"]," : "")+"\"ice\":[0,"+(s.snow ? "1" : cold ? "0.85" : "0.25")+"],\"grass\":["+num(s.cover.lo)+","+num(s.cover.hi)+"],\"warm\":["+num(s.warm.lo)+","+num(s.warm.hi)+"],\"high\":["+(l.in.planet.env.ocean_permille>20 ? "-500" : "-12000")+",6000]"+(s.rise>0 ? ",\"rise\":[0,"+num(s.rise)+"]" : "")+"}";
        kinds+=(kinds.empty() ? "{" : ",{")+std::string("\"file\":\"")+file(i)+"\",\"made\":true,\"name\":\""+s.name+"\",\"line\":\""+s.line+"\",\"ground\":\""+ground+"\",\"herd\":["+std::to_string(s.least)+","+std::to_string(s.most)+"],\"share\":"+num(s.share)+",\"speed\":"+num(s.genome.speed)+",\"length\":"+num(s.length)+",\"tall\":"+num(s.tall)+",\"massKg\":"+num(s.massKg)+",\"rank\":"+std::to_string(rank(s)); if (const auto why=causes(s,l.in); !why.empty()) kinds+=",\"body\":"+why;
        if (!s.lands.empty()) { kinds+=",\"lands\":["; for (std::size_t q=0;q<s.lands.size();++q) { const auto& b=s.lands[q]; kinds+=(q ? ",[" : "[")+num(b.south)+","+num(b.north)+","+num(b.west)+","+num(b.east)+"]"; } kinds+="]"; }
        if (s.genome.roll) kinds+=",\"roll\":["+std::to_string(s.genome.roll)+","+num(C::rolling::radius(s.genome))+","+num(s.genome.gravity)+","+num(wind(l.in))+","+num(drag(s,l.in))+"]"; if (s.top>0) kinds+=",\"fly\":["+num(s.low)+","+num(s.top)+"]"; if (s.hunts) kinds+=",\"hunts\":true"; if (const int one=s.genome.guise>0 && s.genome.plan!=C::Plan::home ? 1 : s.one) kinds+=",\"one\":"+std::to_string(one); if (s.way==B::Way::folk) kinds+=",\"folk\":true"; if (const auto wears=outfit(s); !wears.empty()) kinds+=",\"wear\":"+wears; if (!s.why.empty()) { kinds+=",\"mind\":["; for (std::size_t q=0;q<s.why.size();++q) kinds+=std::string(q ? "," : "")+"[\""+s.why[q].trait+"\",\""+s.why[q].reason+"\"]"; kinds+="]"; } if (s.dark) kinds+=",\"dark\":true"; if (!l.in.cast.empty()) kinds+=",\"film\":true"; if (s.roost[3]>0) kinds+=",\"roost\":["+num(s.roost[0])+","+num(s.roost[1])+","+num(s.roost[2])+","+num(s.roost[3])+"]"; if (s.spread>0) kinds+=",\"grove\":["+num(s.glade)+","+num(s.spread)+"]"; if (!s.with.empty()) { kinds+=",\"with\":["; for (std::size_t w=0;w<s.with.size();++w) kinds+=(w ? ",\"" : "\"")+file(s.with[w])+"\""; kinds+="]"; } kinds+="}"; }
    return l.text="{\"grounds\":{"+grounds+"},\"kinds\":["+kinds+"]}";
}

/// One animal whole: the .glb without pictures, and its three pictures, four bytes a pixel.
struct Whole { std::string glb; C::Skin skin; };
inline Whole whole(const List& l, int i, int size) { Whole o; auto b=C::make(l.kinds.at(std::size_t(i)).genome,true,size<=512 ? 1 : 1.5); o.skin=C::paint(b,size); o.glb=C::glb(b); return o; }

} // namespace made
} // namespace genesis::world
