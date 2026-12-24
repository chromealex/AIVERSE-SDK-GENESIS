#pragma once
// GENESIS, who lives in the water of an invented planet, by the same numbers that give the beasts of its land (Bestiary.h). Ten ways of life in
// three storeys: lit water, twilight, the bed. Which shapes, sizes and colours fill them hangs on warmth, light and the seed.
//
// Gravity says little here: water carries the weight. Cold makes bodies larger and slower, as in the polar seas of the Earth. Backs are dark
// and bellies pale where light comes from above. Below it nobody sees colours, eyes are large or gone, and light is made by the body itself.
// How many animals swim together is a choice for the picture, not a count.
#include "Bestiary.h"
#include "SeaCreature.h"

namespace aiverse::genesis::waters {
enum class Go { roam, school, cruise, drift, walk, sit };       // as Swims of examples/world/SeaKinds.h, and what is seated on the bed
struct Dweller { std::string name, line; bool film=false; Shape shape; Go go=Go::roam; double speed=.3; int count=1; double deep[2]{1,100}, off[2]{.5,9e3}; };      // metres down, metres over the bed

/// Nobody where there is no open water, or where the model lets no animal live.
inline std::vector<Dweller> dwellers(const bestiary::Input& in) {
    std::vector<Dweller> all; const auto& e=in.planet.env; if ((!in.cast.empty() && in.cast!="pandora" && in.cast!="yavin") || e.ocean_permille<=20 || e.temperature_C<-25 || e.temperature_C>55) return all;
    using detail::mix; const bool film=in.cast=="pandora"; const double t=double(e.temperature_C), cold=creature::smooth(14,-4,t), big=1+.35*cold, slow=1-.35*cold, red=creature::smooth(5200,3400,in.starK), glow=film ? 1 : 0;
    detail::Dice d{in.seed^0x5ea5ull}; const double kin=d.in(0,2*kPi);       // one hue runs through all of them, with its neighbours
    const auto tone=[&](double hue, double rich, double light) { return bestiary::detail::tone({.5,.28,.20},hue,rich,light); };
    // Light of a red star has no blue to give away: backs there are nearly black.
    const auto dress=[&](Shape& s, double light, double rich) { const double h=kin+d.in(-.9,.9), l=light*mix(1,.55,red); s.back=tone(h+d.in(1.6,2.6),rich*.7,l); s.belly=tone(h+d.in(-.3,.3),.35,std::min(.62,l*5+.18)); s.mark=tone(h+d.in(2,4),rich*.6,l*(d()<.35 ? 3.2 : .30)); s.accent=tone(h+d.in(-.6,.9),rich*1.35,mix(.16,.34,d())); s.coat=Coat(int(d()*5)); };
    const auto kind=[&](std::vector<const char*> names, const char* line, Form form, double length, double deep, double wide, Go go, double speed, int count, double a, double b, double low, double high) -> Shape& {
        all.emplace_back(); auto& k=all.back(); k.name=names[std::size_t(d()*double(names.size()))%names.size()]; k.line=line; auto& s=k.shape; s.form=form; s.seed=in.seed^(0xa24baed4963ee407ull*all.size()); s.length=length*big; s.deep=deep; s.wide=wide; k.go=go; k.speed=speed*slow; k.count=count; k.deep[0]=a; k.deep[1]=b; k.off[0]=low; k.off[1]=high; dress(s,.07,1.1); return s; };

    if (film) {
        {   auto& s=kind({"Тулкун"},"Разумный великан океана. Плавает семьями и дружит с жителями рифов.",Form::whale,42,.24,.27,Go::cruise,2.4,1,9,220,14,9e3); s.length=42; s.fins=2; s.dorsal=.3; s.eye=.045; s.back={.035,.060,.080}; s.belly={.30,.36,.36}; s.mark={.10,.16,.18}; s.accent={.08,.42,.50}; s.coat=Coat::net; s.organs=16; }
        {   auto& s=kind({"Илу"},"Быстрый и ласковый, с длинной шеей. На нём плавают жители рифов.",Form::swimmer,4.6,.22,.22,Go::school,2.6,5,1.5,60,1.2,9e3); s.length=4.6; s.fins=2; s.eye=.05; s.back={.030,.105,.140}; s.belly={.32,.42,.40}; s.mark={.012,.040,.070}; s.accent={.10,.46,.52}; s.coat=Coat::stripes; s.organs=9; }
        {   auto& s=kind({"Акула с рифов"},"Крупный хищник рифов с мощными челюстями.",Form::fish,9,.22,.20,Go::cruise,2.2,1,6,180,3,9e3); s.length=9; s.fork=.9; s.dorsal=.7; s.jaw=1; s.eye=.045; s.back={.040,.048,.055}; s.belly={.28,.26,.22}; s.mark={.36,.10,.03}; s.accent={.40,.15,.05}; s.coat=Coat::net; s.organs=6; }
    }
    for (auto& k:all) k.film=true;
    // Lit water.
    {   auto& s=kind({"Стайник","Блёстка","Серебрянка"},"Держится большой стаей у поверхности: в толпе труднее выбрать одного.",Form::fish,d.in(.16,.34),d.in(.18,.30),d.in(.09,.13),Go::school,.9,film ? 160 : 220,2,90,1.5,9e3); s.fork=d.in(.7,1); s.dorsal=d.in(.2,.5); s.eye=.17; s.gloss=.95; s.belly=tone(kin,.2,.6); if (s.coat==Coat::net) s.coat=Coat::bands; if (film) s.organs=4; }
    {   auto& s=kind({"Плоскобок","Дисковик","Парусник рифов"},"Плоское тело легко поворачивает среди камней и растений.",Form::fish,d.in(.30,.60),d.in(.55,.85),d.in(.12,.17),Go::roam,.45,8,1,60,.4,8); s.fork=d.in(0,.4); s.dorsal=d.in(.9,1.6); s.eye=.10; dress(s,.16,1.7); if (s.coat==Coat::plain) s.coat=Coat::stripes; if (film) s.organs=5; }
    {   auto& s=kind({"Стремглав","Длиннозуб","Гонец глубин"},"Охотник-одиночка. Острый хвост и гладкое тело дают короткий быстрый рывок.",Form::fish,d.in(2.2,4.2),d.in(.17,.24),d.in(.14,.18),Go::cruise,1.4,1,3,260,2,9e3); s.fork=1; s.dorsal=d.in(.5,1); s.jaw=.8; s.eye=.09; dress(s,.05,.6); }
    if (!film) { const bool wing=d()<.4; auto& s=kind({"Морской великан","Китовик","Громада моря"},"Самый крупный здесь. Вода держит его вес, поэтому он вырастает больше наземных зверей.",wing ? Form::swimmer : Form::whale,d.in(9,17),d.in(.20,.27),d.in(.20,.28),Go::cruise,1.5,1,6,300,8,9e3); s.fins=1+(wing || d()<.35); s.dorsal=d.in(0,1.4); s.eye=.045; dress(s,.045,.6); s.gloss=.6; }
    {   auto& s=kind({"Крылоплав","Плащеплав","Донный планёр"},"Машет боками, как крыльями, и парит над самым дном.",Form::ray,d.in(1.2,2.8),d.in(.16,.22),d.in(1.2,1.9),Go::cruise,.9,2,2,180,.8,60); s.fins=1+(d()<.5); s.eye=.30; dress(s,.07,1); if (s.coat==Coat::bands) s.coat=Coat::spots; s.organs=film ? 7 : 0; }
    {   auto& s=kind({"Купольник","Студенец","Парашютник"},"Прозрачный купол сжимается и толкает его вперёд, щупальца собирают мелочь из воды.",Form::jelly,d.in(.45,1.3),d.in(.22,.34),d.in(.5,.8),Go::drift,.07,7,1,200,1,9e3); s.arms=6+int(d()*8); dress(s,.22,1.5); s.organs=glow>0 || d()<.4 ? 10 : 0; s.gloss=.8; }
    {   auto& s=kind({"Лентохвост","Водяной змей","Вьюнец"},"Длинное тело изгибается волной от головы до хвоста и проходит в узкие щели.",Form::eel,d.in(1.6,4.8),d.in(.055,.085),d.in(.045,.06),Go::cruise,.55,2,3,400,.5,40); s.dorsal=d.in(.4,2); s.eye=.13; dress(s,.08,1.3); s.organs=film ? 12 : 0; }
    // The bed.
    {   auto& s=kind({"Донный панцирник","Клешненос","Щитоход"},"Ходит по дну и подбирает то, что падает сверху. Панцирь спасает от зубов.",Form::walker,d.in(.35,.85),d.in(.20,.30),d.in(.45,.75),Go::walk,.05,6,1,4000,0,0); s.arms=3+int(d()*3); s.jaw=d()<.6 ? d.in(.6,1.3) : 0; dress(s,.10,1.2); s.gloss=.7; s.organs=film ? 5 : 0; }
    {   auto& s=kind({"Донный венец","Щупальцевый цветок"},"Это животное, а не растение: сидит на камне и ловит щупальцами тех, кто проплывает мимо.",Form::flower,d.in(.35,.8),1,d.in(.8,1.2),Go::sit,0,1,2,250,0,0); s.arms=8+int(d()*8); dress(s,.16,1.7); s.organs=glow>0 ? 8 : 0; }
    {   auto& s=kind({"Трубочник","Каменный орган"},"Колония на дне: гонит воду через трубки и отцеживает из неё корм.",Form::tubes,d.in(.6,1.5),1,d.in(.5,.8),Go::sit,0,1,4,3500,0,0); dress(s,.18,1.5); }
    // Twilight and the dark.
    {   auto& s=kind({"Реактивник","Мешкорук"},"Набирает воду и выбрасывает её струёй, поэтому плывёт рывками.",Form::squid,d.in(.6,2.2),.2,d.in(.17,.25),Go::roam,.6,3,40,1200,6,9e3); s.arms=6+2*int(d()*3); s.dorsal=d.in(.6,1.6); s.eye=.06; dress(s,.13,1.5); s.organs=6; }
    {   auto& s=kind({"Искрун","Фонарник глубин"},"Живёт в сумерках. Огоньки на боках прячут его тень от тех, кто смотрит снизу.",Form::fish,d.in(.08,.16),d.in(.22,.34),d.in(.11,.15),Go::school,.3,60,180,1200,20,9e3); s.fork=.8; s.eye=.26; s.organs=7; s.gloss=.9; s.back=tone(kin+3,.5,.02); s.belly=tone(kin,.3,.25); }
    {   auto& s=kind({"Тёмный удильщик","Глубинный пастник"},"Ждёт в полной темноте и приманивает добычу собственным огнём.",Form::fish,d.in(.35,.9),d.in(.50,.70),d.in(.36,.46),Go::drift,.05,1,500,6000,3,9e3); s.fork=0; s.dorsal=.4; s.jaw=1.7; s.lure=1; s.eye=.05; s.coat=Coat::plain; s.back=tone(kin,.7,.012); s.belly=tone(kin,.7,.022); s.gloss=.25; }
    for (auto& k:all) if (k.deep[0]>=180) k.shape.accent=mix(k.shape.accent,creature::V{.10,.45,.60},.6);       // blue light goes farthest in water
    return all;
}
} // namespace aiverse::genesis::waters
