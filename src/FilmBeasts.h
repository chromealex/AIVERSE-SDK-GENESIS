#pragma once
// GENESIS, the beasts of other worlds of films: Tatooine, Yavin 4, Arrakis and the planet of three suns. As with Pandora.h, who they are,
// how large and what colour is the film's and its guides'; bodies, skin and gait are made here, and no file of a film is in them.
#include "Pandora.h"

namespace aiverse::genesis::bestiary {
namespace detail {
/// Beasts of one film, one after another. T: the length of the trunk, everything else a share of it.
struct Casting {
    const Input& in; std::uint64_t salt; std::vector<Species> all; double g9=in.planet.env.gravity_mg/1000.*9.80665;
    Species& beast(const char* name, const char* line, Way way, double T, double wide, double deep, double hip, double thick, double kg, Cover cover, int least, int most, double share) {
        all.emplace_back(); Species& s=all.back(); auto& c=s.genome; s.name=name; s.line=line; s.way=way; s.massKg=kg; s.hunts=way==Way::hunter || way==Way::stalker; c.seed=in.seed^(0x9e3779b97f4a7c15ull*std::uint64_t(all.size()+salt)); s.least=least; s.most=most; s.share=share;
        c.gravity=g9; c.legs=2; c.eyes=2; c.trunk=T; c.wide=T*wide; c.deep=T*deep; c.hip=T*hip; c.thick=T*thick; c.cover=cover; c.gloss=cover==Cover::fur ? .75 : .60; c.level=true; c.yoke=1e-3; c.wrinkle=.5; c.speed=.36*std::sqrt(g9*c.hip); s.warm={-40,70}; s.cover={0,1}; s.trees={0,1}; return s; }
    /// share: of the trunk.
    void head(Head h, double neck, double rise, double skull, double eye) { auto& c=all.back().genome; c.head=h; c.neck=c.trunk*neck; c.rise=rise; c.skull=c.trunk*skull; c.eye=c.skull*eye; }
    void tail(double length, double thick) { auto& c=all.back().genome; c.tail=c.trunk*length; c.tailThick=thick; }
    void colours(V base, V belly, V mark, V accent, Marks m=Marks::plain, double contrast=.6) { auto& c=all.back().genome; c.base=base; c.belly=belly; c.mark=mark; c.accent=accent; c.marks=m; c.contrast=contrast; }
    /// span: of both wings, metres.
    void wings(int pairs, double span, double chord, double sweep, int fingers, double low, double top, double speed) { auto& s=all.back(); auto& c=s.genome; c.plan=Plan::flyer; c.wings=pairs; c.legs=1; c.span=span/2; c.chord=chord; c.sweep=sweep; c.fingers=fingers; c.hip=c.trunk*.5; c.thick=c.trunk*.045; c.speed=speed; c.level=false; s.low=low; s.top=top; }
};
}

inline std::vector<Species> tatooine(const Input& in) {
    detail::Casting k{in,60}; const auto& last=[&]() -> creature::Genome& { return k.all.back().genome; };
    k.beast("Банта","Косматый великан пустыни. Стада идут гуськом, на бантах ездят тускены.",Way::herd,2.75,.46,.52,.50,.115,4200,Cover::fur,4,8,5); k.head(Head::blunt,.18,.05,.36,.050); k.tail(1.05,.62); last().horn=Horn::spiral; last().horns=1.15; last().shag=.32; last().hump=.35; last().pillar=.9; last().slope=.10; last().ears=.24; k.colours({.115,.062,.032},{.20,.125,.070},{.040,.022,.013},{.32,.26,.18});
    k.beast("Дюбэк","Ящер на четырёх толстых ногах, спокойно переносит жару. На нём ездят патрули.",Way::herd,2.25,.46,.44,.52,.110,1400,Cover::scales,2,5,4); k.head(Head::blunt,.34,.35,.30,.050); k.tail(.95,.62); last().pillar=.55; last().spines=.10; k.colours({.150,.165,.095},{.34,.31,.19},{.060,.070,.040},{.20,.14,.07},Marks::net,.5);
    k.beast("Ронто","Высокий вьючный зверь торговцев. Чутьё хорошее, зрение слабое, поэтому он пугается резких движений.",Way::giant,2.7,.36,.46,.80,.095,3500,Cover::skin,2,4,2.5); k.head(Head::blunt,.95,.85,.30,.045); k.tail(.80,.45); last().pillar=.85; last().slope=.12; last().ears=.62; k.colours({.24,.150,.092},{.36,.26,.18},{.095,.055,.034},{.30,.18,.11},Marks::saddle,.4);
    k.beast("Ипи","Белёсая кожа отражает свет двух солнц, а длинным носом он достаёт корм из-под песка.",Way::herd,1.15,.32,.38,.88,.085,230,Cover::skin,3,7,5); k.head(Head::trunk,.42,.75,.24,.070); k.tail(.30,.35); last().hump=.45; last().pillar=.5; last().nose=.34; k.colours({.52,.43,.32},{.62,.55,.45},{.30,.22,.15},{.48,.34,.24},Marks::plain,.4);
    k.beast("Вомп-крыса","Двухметровый грызун каньонов, держится стаей и кормится падалью.",Way::small,.78,.36,.38,.36,.075,40,Cover::fur,5,10,4); k.head(Head::snout,.14,.10,.36,.055); k.tail(1.15,.24); last().ears=.17; last().fangs=.045; last().sprawl=.25; k.colours({.235,.165,.090},{.36,.29,.20},{.10,.062,.035},{.30,.16,.10},Marks::saddle,.5);
    k.beast("Скарриер","Мелкий рогатый зверёк, бегает стайками у жилья и скал.",Way::small,.30,.36,.42,.48,.075,4,Cover::skin,8,16,4); k.head(Head::snout,.24,.45,.36,.075); k.tail(.55,.32); last().horn=Horn::curved; last().horns=.10; k.colours({.22,.155,.095},{.40,.32,.22},{.085,.055,.035},{.34,.24,.14},Marks::spots,.5);
    k.beast("Крайт-дракон","Тридцать метров от носа до хвоста. Живёт в каньонах, охотится на бант.",Way::stalker,10.5,.34,.36,.40,.105,60000,Cover::plates,1,1,.9); k.head(Head::maw,.62,.30,.40,.036); k.tail(1.35,.72); last().pillar=.7; last().horn=Horn::spikes; last().horns=2.2; last().mane=2.6; last().fangs=.46; last().spines=1.3; k.all.back().trees={0,.5}; k.colours({.27,.185,.095},{.40,.31,.18},{.12,.075,.040},{.36,.24,.12},Marks::net,.6);
    k.beast("Урусай","Крылатый падальщик, кружит над теми, кто отстал от стада.",Way::soarer,.62,.30,.32,.5,.05,7,Cover::skin,3,6,3); k.wings(1,3.1,.62,.24,3,10,60,9); k.head(Head::beak,.72,.30,.46,.075); k.tail(.35,.3); last().horn=Horn::blade; last().horns=.14; k.colours({.150,.095,.070},{.30,.20,.15},{.045,.030,.026},{.42,.16,.09},Marks::plain,.5);
    return std::move(k.all);
}

inline std::vector<Species> yavin(const Input& in) {
    detail::Casting k{in,80}; const auto& last=[&]() -> creature::Genome& { return k.all.back().genome; };
    k.beast("Вуламандр","Синий зверь с яркой мордой и длинным хвостом. Живёт у храмов массаси, по ночам протяжно зовёт своих.",Way::small,.62,.44,.46,.66,.095,28,Cover::fur,5,10,4); k.head(Head::snout,.16,.60,.34,.080); k.tail(1.45,.30); last().ears=.09; last().slope=.28; k.colours({.040,.090,.210},{.42,.26,.10},{.36,.050,.035},{.46,.34,.05},Marks::plain,.35);
    k.beast("Стинтарил","Древесный грызун с сильными челюстями. Идёт стаей и подъедает всё на пути.",Way::small,.42,.34,.38,.42,.080,6,Cover::fur,8,18,4); k.head(Head::snout,.14,.20,.38,.080); k.tail(1.15,.30); last().ears=.10; last().fangs=.028; k.colours({.115,.080,.050},{.30,.22,.14},{.040,.028,.020},{.26,.12,.06},Marks::stripes,.5);
    k.beast("Ранип","Неуклюжий травоядный лесных полян, роет землю мордой.",Way::herd,1.35,.44,.46,.42,.100,380,Cover::skin,5,10,5); k.head(Head::blunt,.20,.05,.34,.045); k.tail(.35,.35); last().pillar=.6; last().hump=.35; last().ears=.17; k.colours({.150,.105,.078},{.30,.22,.16},{.060,.042,.032},{.24,.16,.11},Marks::saddle,.6);
    k.beast("Ревун","Чешуйчатый хищник. Оглушает добычу криком и бросается на неё.",Way::stalker,1.55,.32,.34,.46,.085,260,Cover::scales,1,2,2); k.head(Head::maw,.30,.30,.38,.050); k.tail(1.15,.50); last().fangs=.075; last().spines=.14; last().sprawl=.15; k.colours({.23,.052,.030},{.40,.20,.10},{.060,.018,.014},{.42,.14,.04},Marks::stripes,.8);
    k.beast("Хрустальная змея","Почти прозрачная, поэтому в траве её не видно. Укус усыпляет.",Way::stalker,2.6,.040,.036,.3,.05,3,Cover::scales,1,2,1.6); { auto& c=last(); c.plan=Plan::serpent; c.head=Head::snout; c.wide=.095; c.deep=.080; c.skull=.115; c.neck=.32; c.rise=.9; c.eye=.010; c.speed=.28*std::sqrt(k.g9*c.wide*4); c.gloss=.18; } k.colours({.42,.52,.52},{.60,.66,.64},{.26,.36,.38},{.50,.62,.66},Marks::net,.35);
    k.beast("Шепчущая птица","Золотистая птица джунглей, летает без звука.",Way::flock,.42,.29,.31,.5,.05,1.6,Cover::feathers,7,14,4); k.wings(1,1.7,.34,.22,1,7,28,8); k.head(Head::beak,.36,.40,.36,.085); k.tail(.75,.30); k.colours({.52,.33,.055},{.62,.46,.16},{.24,.12,.025},{.58,.40,.08},Marks::plain,.4);
    k.beast("Жук-пиранья","Летает роем и гудит. Рой за минуты обгладывает крупного зверя.",Way::flock,.10,.52,.44,.5,.05,.02,Cover::chitin,24,40,2.5); k.wings(2,.30,.085,.25,2,.8,4.5,3.2); k.head(Head::blunt,.05,.05,.34,.16); last().tail=0; last().hind=.8; last().fangs=.012; last().gloss=.25; k.all.back().hunts=true; k.colours({.030,.070,.120},{.07,.11,.15},{.015,.022,.045},{.22,.30,.32},Marks::plain,.4);
    return std::move(k.all);
}

inline std::vector<Species> arrakis(const Input& in) {
    detail::Casting k{in,100}; const auto& last=[&]() -> creature::Genome& { return k.all.back().genome; };
    k.beast("Муад’диб","Пустынный тушканчик. Воду собирает из ночной росы, поэтому живёт там, где нет ни ручья.",Way::small,.085,.52,.56,.62,.13,.09,Cover::fur,3,8,6); { auto& c=last(); c.legs=1; c.foreleg=.032; c.slope=.05; c.level=true; } k.head(Head::snout,.08,.50,.52,.15); k.tail(2.0,.14); last().ears=.052; k.colours({.36,.235,.125},{.62,.52,.38},{.16,.095,.050},{.44,.30,.18});
    k.beast("Пустынная лиса","Большие уши отдают жар и слышат добычу под песком.",Way::hunter,.36,.34,.38,.66,.075,3.4,Cover::fur,1,3,4); k.head(Head::snout,.26,.55,.36,.080); k.tail(.85,.50); last().ears=.17; k.colours({.42,.285,.160},{.62,.52,.40},{.15,.090,.055},{.40,.25,.14},Marks::plain,.4);
    k.beast("Пустынный заяц","Днём лежит в тени скалы, к траве выходит в сумерках.",Way::small,.30,.40,.46,.58,.085,2.6,Cover::fur,2,6,4); k.head(Head::blunt,.14,.60,.36,.10); last().tail=.05; last().ears=.17; k.colours({.34,.235,.140},{.56,.46,.34},{.14,.088,.052},{.34,.22,.14},Marks::spots,.3);
    k.beast("Черепаха пустыни","Под панцирем держит запас воды.",Way::small,.30,.80,.46,.30,.115,5,Cover::plates,1,2,2.5); k.head(Head::blunt,.26,.35,.24,.080); last().tail=.05; last().shield=1; last().sprawl=.6; last().speed*=.4; k.colours({.24,.170,.095},{.36,.28,.17},{.110,.074,.044},{.32,.21,.11},Marks::net,.6);
    k.beast("Пустынный ястреб","Кружит над скалами и дюнами, высматривает мелких зверей.",Way::soarer,.30,.30,.32,.5,.05,1.1,Cover::feathers,1,3,4); k.wings(1,1.35,.26,.20,1,15,70,9); k.head(Head::beak,.14,.20,.32,.10); k.tail(.75,.34); k.all.back().hunts=true; k.colours({.23,.135,.070},{.50,.38,.25},{.080,.045,.026},{.32,.19,.10},Marks::stripes,.6);
    k.beast("Гриф","Падальщик, прилетает на запах с дальних скал.",Way::soarer,.52,.31,.33,.5,.05,6,Cover::feathers,2,5,3); k.wings(1,2.6,.46,.10,1,30,130,10); k.head(Head::beak,.45,.20,.28,.085); k.tail(.40,.34); k.colours({.070,.050,.038},{.17,.125,.095},{.026,.020,.017},{.40,.17,.12},Marks::plain,.4);
    for (auto& s:k.all) if (s.top<=0) s.sand={0,.6};      // rocks and their feet: the open sand belongs to somebody else
    return std::move(k.all);
}

/// They live under the ground and come out only when all three suns are gone.
inline std::vector<Species> threeSuns(const Input& in) {
    detail::Casting k{in,120}; const auto& last=[&]() -> creature::Genome& { return k.all.back().genome; };
    k.beast("Биораптор","Глаз нет, он слышит эхо своего крика, а голова раздвоена в стороны. Свет обжигает его, поэтому он выходит только во тьму.",Way::hunter,1.55,.27,.32,.60,.05,160,Cover::skin,4,8,3); k.wings(1,5.6,1.15,.32,4,4,26,9); k.head(Head::hammer,.42,.35,.52,.03); last().eyes=0; last().broad=1.9; last().tail=2.1; last().tailThick=.34; last().fangs=.07; last().gloss=.34; k.colours({.105,.115,.125},{.23,.22,.21},{.035,.040,.050},{.18,.16,.16},Marks::net,.5);
    k.beast("Детёныши биораптора","Вылетают из-под земли первыми, тучей, едва солнца погаснут.",Way::flock,.24,.30,.34,.5,.05,.9,Cover::skin,24,40,4); k.wings(1,.95,.22,.30,3,1.5,16,7); k.head(Head::hammer,.20,.25,.48,.03); last().eyes=0; last().broad=1.7; k.tail(1.1,.32); last().fangs=.012; last().gloss=.34; k.all.back().hunts=true; k.colours({.17,.155,.145},{.32,.27,.24},{.060,.052,.050},{.25,.20,.18},Marks::plain,.4);
    k.beast("Ползун-биораптор","Взрослый самец ходит по земле, крылья сложены. Держится края тени.",Way::stalker,1.55,.29,.34,.74,.080,190,Cover::skin,2,4,3); k.head(Head::hammer,.42,.55,.52,.03); { auto& c=last(); c.eyes=0; c.broad=1.9; c.fangs=.07; c.legs=2; c.slope=.18; c.gloss=.34; } k.tail(1.5,.42); k.colours({.085,.092,.100},{.20,.19,.18},{.030,.034,.042},{.16,.14,.14},Marks::net,.5);
    for (auto& s:k.all) s.dark=true;
    return std::move(k.all);
}

/// Not of a film: Iven, a snow world of our own (docs/alien-systems.md). Everybody there has six limbs, for the first beast had; the digger lives on what grows inside the ice.
inline std::vector<Species> iven(const Input& in) {
    detail::Casting k{in,140}; const auto& last=[&]() -> creature::Genome& { return k.all.back().genome; };
    k.beast("Рыхлун","Шестиногий копатель. Передними лапами взламывает наст, а широкой мордой достаёт водоросли, которые растут внутри льда.",Way::herd,1.9,.48,.50,.40,.105,620,Cover::fur,3,7,5); k.head(Head::blunt,.16,-.18,.38,.040); k.tail(.32,.55); { auto& c=last(); c.legs=3; c.shag=.20; c.pillar=.5; c.slope=.16; c.hump=.30; c.sprawl=.18; c.broad=1.5; c.ears=.05; c.yoke=.35; c.speed*=.75; } k.colours({.27,.29,.32},{.64,.66,.68},{.085,.098,.118},{.20,.17,.15},Marks::saddle,.8);
    k.beast("Наледник","Мелкий, на шести лапах. Идёт следом за рыхлуном и подбирает то, что тот поднял из-под снега.",Way::small,.36,.40,.42,.50,.080,5,Cover::fur,5,11,5); k.head(Head::snout,.16,.40,.36,.085); k.tail(.95,.62); { auto& c=last(); c.legs=3; c.ears=.045; } k.colours({.62,.64,.66},{.80,.82,.84},{.20,.22,.25},{.26,.20,.17},Marks::spots,.35);
    k.beast("Белокрыл","Две пары крыльев и пара лап. Парит над ледопадом, где ветер бьёт в стену льда и уходит вверх.",Way::soarer,.58,.30,.33,.5,.05,4.5,Cover::feathers,2,6,3); k.wings(2,2.9,.36,.20,1,20,90,9); k.head(Head::beak,.30,.25,.32,.085); k.tail(.50,.36); last().hind=.7; k.colours({.55,.58,.62},{.80,.82,.84},{.10,.12,.15},{.34,.24,.12},Marks::saddle,.6);
    k.all[2].hunts=true; k.all[0].with={1}; k.all[1].with={0}; for (auto& s:k.all) { s.warm={-95,12}; s.snow=true; } return std::move(k.all);
}

/// Everybody of a film, by the word its planet carries in `cast`; empty: such a film is not known.
inline std::vector<Species> cast(const Input& in) { const auto& w=in.cast; return w=="pandora" ? pandora(in) : w=="tatooine" ? tatooine(in) : w=="yavin" ? yavin(in) : w=="arrakis" ? arrakis(in) : w=="three-suns" ? threeSuns(in) : w=="iven" ? iven(in) : std::vector<Species>{}; }

} // namespace aiverse::genesis::bestiary
