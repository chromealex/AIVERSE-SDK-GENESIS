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
    in.ageGyr=j.number("make.ageGyr",4.6); in.seed=std::strtoull(std::string(j.word("seed")).c_str(),nullptr,10); in.folk=j.yes("folk"); in.homes=j.yes("homes"); in.small=j.yes("small"); in.upright=j.yes("upright"); in.strange=j.yes("strange"); in.lives=j.yes("lives"); in.who=j.word("who"); in.cast=j.word("cast"); if (const auto w=j.word("make.world.kind");!w.empty()) { auto& o=in.world; o.kind=w=="giant" ? o.giant : w=="shell" ? o.shell : o.rock; o.barK=j.number("make.world.barK",o.barK); o.mu=j.number("make.world.mu",o.mu); o.heatWm2=j.number("make.world.heatWm2",0); o.waterKm=j.number("make.world.waterKm",0); } if (j.has("isles.lat")) { in.rocks[0]=j.number("isles.lat"); in.rocks[1]=j.number("isles.lon"); } in.starK=j.number("star.temperatureK",5772); in.airKg=1.2*j.number("air.densityPermille",1000)/1000;
    const auto colour=[&](const std::string& at, C::V& o) { if (j.has(at+".2")) o={j.number(at+".0"),j.number(at+".1"),j.number(at+".2")}; };
    colour("ground.soil",in.soil); colour("ground.sand",in.sand); colour("plants.ground.leafColor",in.cover); return true;
}

/// A name from what is seen first on the body; keys of examples/atlas/lang.
inline std::vector<const char*> names(const B::Species& s) {
    using W=B::Way; using P=C::Plan; using H=C::Horn; const auto& g=s.genome; std::vector<const char*> n; const auto say=[&](bool is, const char* w) { if (is) n.push_back(w); };
    using K=B::Kin; const std::vector<std::vector<const char*>> like{{"Страхозуб","Двуногий ловец"},{"Башнешей","Высокошей"},{"Воротничник","Трирог"},{"Булавохвост","Панцирник"},{"Гребнелёт","Пальцекрыл"}}; if (s.kin!=K::none) { n=like[std::size_t(s.kin)-1]; if (g.seed/7%2) std::swap(n[0],n[1]); return n; }
    if (g.guise && g.plan==P::home) return {"Дерево-гнездовье"};
    if (g.guise>=10) return {std::array{"Житель","Жительница","Старейшина","Ребёнок"}[std::size_t(g.guise-10)%4]};
    if (g.guise) return {std::array{"Листвяк-фонарщик","Листвяк-собиратель","Старейшина листвяков","Маленький листвяк"}[std::size_t(g.guise-1)%4]};
    if (g.plan==P::upright) return {g.gravity<6 ? "Верховники" : "Шелохи"};
    if (g.plan==P::home) return {"Дом-дерево"};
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
/// Why it is so, from the numbers that made it.
inline const char* reason(const B::Species& s, const B::Input& in) {
    using W=B::Way; const double g=double(in.planet.env.gravity_mg)/1000; const bool cold=s.warm.hi<19, dry=s.cover.hi<.5;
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
    if (cold) return "Живёт в холоде: короткие уши, шея и хвост берегут тепло."; if (dry) return "Живёт на сухих землях. Корма мало, поэтому стадо всё время в пути.";
    if (g>1.7) return "Тяжесть велика, поэтому тело низкое, а ноги толстые."; if (g<.7) return "Тяжесть мала, поэтому ноги длинные и тонкие."; if (in.starK>6400) return "Светлая спина отражает жёсткий свет горячей звезды."; return "Пасётся стадами там, где больше корма.";
}

/// What of the planet made the body, for the words of examples/site/why.js: the numbers of the planet it hung on and what came of them. Nothing for those of a film and for the folk, whose bodies are drawn.
inline std::string causes(const B::Species& s, const B::Input& in) {
    if (!in.cast.empty() || s.way>=B::Way::folk) return {};
    static constexpr const char* plans[]{"walker","radial","serpent","flyer","floater","upright","home","whirl","seed"}; static constexpr const char* covers[]{"fur","feathers","scales","skin","chitin","plates"};
    const auto& g=s.genome; const auto& e=in.planet.env; std::string o="{\"plan\":\""+std::string(plans[std::size_t(g.plan)])+"\",\"cover\":\""+covers[std::size_t(g.cover)]+"\""; const auto put=[&](const char* k, double v) { if (v==0) return; char t[48]; std::snprintf(t,sizeof t,",\"%s\":%.4g",k,v); o+=t; };
    put("g",double(e.gravity_mg)/1000); put("air",in.airKg); put("star",in.starK); put("o2",double(e.pressure_Pa)/1e5*double(e.oxygen_permille)/1000); put("legs",g.legs); put("eyes",g.eyes); put("kin",s.kin!=B::Kin::none); put("small",s.way==B::Way::small);
    if (!s.top) { put("cold",s.warm.hi<15); put("hot",s.warm.lo>=16); }
    put("tail",g.tail); put("ears",g.ears); put("sail",g.sail); put("horns",g.horn==C::Horn::none ? 0 : g.horns); put("marks",g.marks!=C::Marks::plain); put("span",g.wings && g.plan==C::Plan::flyer ? 2*g.span+g.wide : 0); return o+"}";
}

struct List { B::Input in; std::vector<B::Species> kinds; std::vector<C::Body> bodies; std::string text; };

/// {"grounds":{...},"kinds":[...]} for the table of fauna.json. id: of the body; tag: other for a planet that was changed.
/// Everybody of a planet: by its numbers, or those a film shows there (src/FilmBeasts.h).
inline std::vector<B::Species> kinds(const B::Input& in, int most=14) { return in.cast.empty() ? B::make(in,most) : B::cast(in); }

inline std::string table(const std::string& id, List& l, int most=14) {
    l.kinds=kinds(l.in,most); l.bodies.clear(); std::string grounds, kinds; std::set<std::string> taken; const auto num=[](double v) { char t[32]; std::snprintf(t,sizeof t,"%.5g",v); return std::string(t); }; const auto file=[&](int i) { return "gen:"+id+":"+std::to_string(i); };
    for (int i=0;i<int(l.kinds.size());++i) { auto& s=l.kinds[std::size_t(i)]; auto body=C::make(s.genome,false); s.length=body.length; s.tall=body.tall; const bool cold=s.warm.hi<19;
        if (s.name.empty()) { for (const char* w:names(s)) { s.name=w; if (taken.insert(w).second) break; } if (s.line.empty()) s.line=reason(s,l.in); } const std::string ground="gen-"+id+"-"+std::to_string(i);
        grounds+=(i ? "," : "")+std::string("\"")+ground+"\":{\"trees\":["+num(s.trees.lo)+","+(s.way>=B::Way::folk || s.trees.hi==1 || !l.in.cast.empty() ? num(s.trees.hi) : s.top>0 ? "1" : s.way==B::Way::giant ? "0.8" : s.massKg>1500 ? "0.88" : "0.97")+"],"+(s.sand.hi<1 ? "\"sand\":["+num(s.sand.lo)+","+num(s.sand.hi)+"]," : "")+"\"ice\":[0,"+(s.snow ? "1" : cold ? "0.85" : "0.25")+"],\"grass\":["+num(s.cover.lo)+","+num(s.cover.hi)+"],\"warm\":["+num(s.warm.lo)+","+num(s.warm.hi)+"],\"high\":["+(l.in.planet.env.ocean_permille>20 ? "-500" : "-12000")+",6000]}";
        kinds+=(i ? ",{" : "{")+std::string("\"file\":\"")+file(i)+"\",\"made\":true,\"name\":\""+s.name+"\",\"line\":\""+s.line+"\",\"ground\":\""+ground+"\",\"herd\":["+std::to_string(s.least)+","+std::to_string(s.most)+"],\"share\":"+num(s.share)+",\"speed\":"+num(s.genome.speed)+",\"length\":"+num(s.length)+",\"tall\":"+num(s.tall)+",\"massKg\":"+num(s.massKg); if (const auto why=causes(s,l.in); !why.empty()) kinds+=",\"body\":"+why;
        if (s.top>0) kinds+=",\"fly\":["+num(s.low)+","+num(s.top)+"]"; if (s.hunts) kinds+=",\"hunts\":true"; if (s.way==B::Way::folk) kinds+=",\"folk\":true"; if (!s.why.empty()) { kinds+=",\"mind\":["; for (std::size_t q=0;q<s.why.size();++q) kinds+=std::string(q ? "," : "")+"[\""+s.why[q].trait+"\",\""+s.why[q].reason+"\"]"; kinds+="]"; } if (s.dark) kinds+=",\"dark\":true"; if (!l.in.cast.empty()) kinds+=",\"film\":true"; if (s.roost[3]>0) kinds+=",\"roost\":["+num(s.roost[0])+","+num(s.roost[1])+","+num(s.roost[2])+","+num(s.roost[3])+"]"; if (s.spread>0) kinds+=",\"grove\":["+num(s.glade)+","+num(s.spread)+"]"; if (!s.with.empty()) { kinds+=",\"with\":["; for (std::size_t w=0;w<s.with.size();++w) kinds+=(w ? ",\"" : "\"")+file(s.with[w])+"\""; kinds+="]"; } kinds+="}"; }
    return l.text="{\"grounds\":{"+grounds+"},\"kinds\":["+kinds+"]}";
}

/// One animal whole: the .glb without pictures, and its three pictures, four bytes a pixel.
struct Whole { std::string glb; C::Skin skin; };
inline Whole whole(const List& l, int i, int size) { Whole o; auto b=C::make(l.kinds.at(std::size_t(i)).genome,true,size<=512 ? 1 : 1.5); o.skin=C::paint(b,size); o.glb=C::glb(b); return o; }

} // namespace made
} // namespace genesis::world
