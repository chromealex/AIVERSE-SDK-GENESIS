#pragma once
// GENESIS, which people that walks upright a planet would raise, and why it looks as it does. No engine and no pictures here; the bodies: UprightBody.h.
//
// To stand upright costs falls and a weak back, and it pays where free hands bring more than that. What brings most is asked of the numbers of the planet:
// the pull, the warmth, the rain, the light of the star, how dense the air is. Every trait has its reason, told in words (`why`).
// Hovering is reckoned as for a helicopter: the air must be thrown down at v = sqrt(W/(2 rho A)), and the work for each kilogram is g v / 0.55.
#include "Biome.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace aiverse::genesis::upright {

enum class Way { plains, dusk, heavy, climber, hoverer, tall, dry, wet };       // which life made them stand up
enum class No { none, young, air };                                             // why nobody: too little time for a large brain, too little oxygen for one
struct Hover { double downMps=0, wattKg=0; bool pays=false; };
struct Shape { bool present=false; No no=No::none; Way way=Way::plains; double heightM=1.7, massKg=65, girth=1; int fingers=4, arms=1, wings=0; double dark=.5; Hover hover; std::uint64_t seed=0; std::vector<std::array<const char*,2>> why; };      // arms, wings: pairs; why: trait, reason

/// What it costs a small thinker of that mass to hang in the air; its two pairs of wings sweep a disc as wide as it is tall, twice.
inline Hover hover(double gravityG, double airKg, double massKg=12) { const double g=gravityG*9.80665, area=2*std::pow(massKg/12,2./3), v=std::sqrt(massKg*g/(2*std::max(airKg,.01)*area)); Hover o; o.downMps=v; o.wattKg=g*v/.55; o.pays=v<2.75 && o.wattKg<32 && airKg>1.6; return o; }

inline Shape look(const biome::Planet& planet, std::uint64_t seed, double starK, double ageGyr, double airKg) {
    Shape o; o.seed=seed^0x57a4dull; const auto& e=planet.env; const double G=double(e.gravity_mg)/1000, T=double(e.temperature_C), rain=double(e.rain_mm), o2=double(e.pressure_Pa)/1e5*double(e.oxygen_permille)/1000;
    if (ageGyr<4) { o.no=No::young; return o; } if (o2<.10) { o.no=No::air; return o; }
    std::uint64_t x=o.seed; const auto roll=[&](double a, double b) { x+=0x9e3779b97f4a7c15ull; std::uint64_t z=x; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return a+(b-a)*double((z^z>>31)>>11)*0x1p-53; };
    o.present=true; o.hover=hover(G,airKg); o.dark=std::clamp(.20+(T-8)/45+(starK-5200)/3000,.05,1.);
    // The strongest reason wins.
    o.way=G>1.7 ? Way::heavy : starK<3900 ? Way::dusk : o.hover.pays ? Way::hoverer : G<.45 ? Way::tall : rain>2000 && G<.6 ? Way::climber : rain>1800 ? Way::wet : rain<500 ? Way::dry : Way::plains;
    const auto say=[&](const char* a, const char* b) { o.why.push_back({a,b}); };
    switch (o.way) {
        case Way::plains: o.heightM=1.72*std::pow(G,-.22); o.girth=std::pow(G,.3); o.fingers=roll(0,1)<.7 ? 4 : 5; say("Прямая спина и длинные ноги","тяжесть почти земная, а еду на равнине приходится искать далеко"); say("Длинные подвижные уши","в высокой траве опасность слышно раньше, чем видно"); say("Большие глаза","предки кормились в сумерках"); say("Короткая грива и гладкая кожа","днём тело остывает само, а макушку надо прикрыть от солнца"); break;
        case Way::dusk: o.heightM=1.58; o.girth=.86; o.fingers=4; o.dark=.08; say("Огромные тёмные глаза","красная звезда даёт мало видимого света"); say("Высокий череп","в вечных сумерках они живут по звуку, и слуховой мозг разросся"); say("Бледная кожа","ультрафиолета почти нет, краска ей не нужна"); say("Маленький рот","пища мягкая: грибы и ростки"); break;
        case Way::heavy: o.heightM=1.18; o.girth=1.85; o.fingers=3; say("Низкое широкое тело","тяжесть 2,7 земной: чем ниже рост, тем легче падение"); say("Нет тонкой шеи","голову удерживают плечи"); say("Руки почти до земли","при ходьбе в гору они служат опорой"); say("Толстый короткий хвост","третья точка опоры, на нём отдыхают стоя"); break;
        case Way::climber: o.heightM=1.62; o.girth=.88; o.fingers=4; o.arms=2; say("Четыре руки","предки жили в кронах, при половине земной тяжести хватались всеми лапами сразу"); say("Стопы с длинными пальцами","ими до сих пор держатся за ветку"); say("Большие тёплые глаза смотрят вперёд","прыжок требует точно видеть расстояние"); say("Круглые уши и короткая шерсть","в мокром лесу она отводит воду"); break;
        case Way::hoverer: o.heightM=1.02; o.massKg=12; o.fingers=3; o.wings=2; say("Крылья держат его в воздухе","воздух в 2,1 раза плотнее земного, а тяжесть вдвое меньше"); say("Маленький рост","двенадцать килограммов ещё можно держать на весу, сорок уже нельзя"); say("Большой живот","полёт съедает много, запас всегда с собой"); say("Короткий хобот","предки пили нектар на лету"); break;
        case Way::tall: o.heightM=2.65; o.girth=.62; o.fingers=5; say("Очень высокий рост","тяжесть втрое меньше земной"); say("Два длинных рога","внутри пустые: разносят голос по долине и отводят тепло"); say("Длинная шея","обзор с высоты и листва, до которой другие не достают"); say("Полосы на коже","в роще высоких стволов они прячут силуэт"); break;
        case Way::dry: o.heightM=1.64; o.girth=.86; o.fingers=4; say("Капюшон из собственной кожи","прикрывает шею от солнца и хранит жир"); say("Ноздри закрываются","пыль несёт ветром круглый год"); say("Поперечные зрачки и тяжёлые веки","видят весь горизонт и не слепнут от света"); say("Тёмная спина и светлый живот","солнце бьёт сверху"); break;
        case Way::wet: o.heightM=1.40; o.girth=1.04; o.fingers=4; say("Перистые жабры за щеками","воздух так влажен, что можно дышать и кожей"); say("Влажная гладкая кожа","дождь почти не прекращается"); say("Глаза высоко на голове","предки сидели в воде по самые глаза"); say("Перепонки между пальцами","половину дороги они проплывают"); break;
    }
    o.heightM*=roll(.98,1.02); if (o.way!=Way::hoverer) o.massKg=66*std::pow(o.heightM/1.72,3)*o.girth*o.girth; return o;
}

} // namespace aiverse::genesis::upright
