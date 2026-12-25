#pragma once
// GENESIS, who lives in the water of an invented planet, by the same numbers that give the beasts of its land (Bestiary.h). Ten ways of life in
// three storeys: lit water, twilight, the bed. Which shapes, sizes and colours fill them hangs on warmth, light and the seed.
//
// Gravity says little here: water carries the weight. Cold makes bodies larger and slower, as in the polar seas of the Earth. Backs are dark
// and bellies pale where light comes from above. Below it nobody sees colours, eyes are large or gone, and light is made by the body itself.
// How many animals swim together is a choice for the picture, not a count.
#include "Bestiary.h"
#include "SeaCreature.h"
#include "Swimming.h"

namespace aiverse::genesis::waters {
enum class Go { roam, school, cruise, drift, walk, sit, glide };       // as Swims of examples/world/SeaKinds.h; sit: is seated on the bed; glide: sinks and rises on its wings
struct Dweller { std::string name, line; bool film=false; Shape shape; Go go=Go::roam; double speed=.3; int count=1; double deep[2]{1,100}, off[2]{.5,9e3}; std::vector<bestiary::Box> lands; int realm=-1; double beat=0; };      // metres down, metres over the bed; beat: strokes in a second where Swimming.h gives them

/// 0: one body twice, 1: nothing in common.
inline double unlike(const Shape& a, const Shape& b) {
    if (a.form!=b.form) return 1; const auto far=[](double x, double y, double full) { return std::min(1.,std::fabs(std::log(std::max(x,1e-3)/std::max(y,1e-3)))/std::log(full)); }; const auto hue=[](V c, V e) { const V u{std::cbrt(c.x)-std::cbrt(e.x),std::cbrt(c.y)-std::cbrt(e.y),std::cbrt(c.z)-std::cbrt(e.z)}; return std::min(1.,creature::len(u)/.35); };
    return .22*far(a.length,b.length,8)+.17*far(a.deep,b.deep,3)+.12*far(a.wide,b.wide,2.5)+.10*std::min(1.,std::fabs(a.fork-b.fork)*1.5)+.10*std::min(1.,std::fabs(a.dorsal-b.dorsal))+.06*((a.jaw>0)!=(b.jaw>0))+.05*((a.lure>0)!=(b.lure>0))+.05*(a.arms!=b.arms || a.fins!=b.fins)+.05*(a.coat!=b.coat)+.04*((a.organs>0)!=(b.organs>0))+.08*hue(a.belly,b.belly)+.06*hue(a.back,b.back); }

/// Nobody where there is no open water, or where the model lets no animal live.
inline std::vector<Dweller> dwellers(const bestiary::Input& in) {
    std::vector<Dweller> all; const auto& e=in.planet.env; if ((!in.cast.empty() && in.cast!="pandora" && in.cast!="yavin") || e.ocean_permille<=20 || e.temperature_C<-25 || e.temperature_C>55) return all;
    using detail::mix; const bool film=in.cast=="pandora"; const double t=double(e.temperature_C), cold=creature::smooth(14,-4,t), big=1+.35*cold, slow=1-.35*cold, red=creature::smooth(5200,3400,in.starK), glow=film ? 1 : 0;
    detail::Dice d{in.seed^0x5ea5ull}; const double kin=d.in(0,2*kPi);       // one hue runs through all of them, with its neighbours
    const auto tone=[&](double hue, double rich, double light) { return bestiary::detail::tone({.5,.28,.20},hue,rich,light); };
    // Light of a red star has no blue to give away: backs there are nearly black.
    const auto dress=[&](Shape& s, double light, double rich) { const double h=kin+d.in(-.9,.9), l=light*mix(1,.55,red); s.back=tone(h+d.in(1.6,2.6),rich*.7,l); s.belly=tone(h+d.in(-.3,.3),.35,std::min(.62,l*5+.18)); { const double turn=d.in(2,4), pale=d()<.35 ? 3.2 : .30; s.mark=tone(h+turn,rich*.6,l*pale); } { const double turn=d.in(-.6,.9), pale=d(); s.accent=tone(h+turn,rich*1.35,mix(.16,.34,pale)); } s.coat=Coat(int(d()*5)); };
    struct New { std::vector<const char*> names; const char* line; Form form; double length, deep, wide; Go go; double speed; int count; double a, b, low, high; };      // in braces: their dice fall from left to right with every compiler
    const auto kind=[&](const New& q) -> Shape& { const auto& [names,line,form,length,deep,wide,go,speed,count,a,b,low,high]=q;
        all.emplace_back(); auto& k=all.back(); k.name=names[std::size_t(d()*double(names.size()))%names.size()]; k.line=line; auto& s=k.shape; s.form=form; s.seed=in.seed^(0xa24baed4963ee407ull*all.size()); s.length=length*big; s.deep=deep; s.wide=wide; k.go=go; k.speed=speed*slow; k.count=count; k.deep[0]=a; k.deep[1]=b; k.off[0]=low; k.off[1]=high; dress(s,.07,1.1); return s; };

    if (film) {
        {   auto& s=kind({{"Тулкун"},"Разумный великан океана. Плавает семьями и дружит с жителями рифов.",Form::whale,42,.24,.27,Go::cruise,2.4,1,9,220,14,9e3}); s.length=42; s.fins=2; s.dorsal=.3; s.eye=.045; s.back={.035,.060,.080}; s.belly={.30,.36,.36}; s.mark={.10,.16,.18}; s.accent={.08,.42,.50}; s.coat=Coat::net; s.organs=16; }
        {   auto& s=kind({{"Илу"},"Быстрый и ласковый, с длинной шеей. На нём плавают жители рифов.",Form::swimmer,4.6,.22,.22,Go::school,2.6,5,1.5,60,1.2,9e3}); s.length=4.6; s.fins=2; s.eye=.05; s.back={.030,.105,.140}; s.belly={.32,.42,.40}; s.mark={.012,.040,.070}; s.accent={.10,.46,.52}; s.coat=Coat::stripes; s.organs=9; }
        {   auto& s=kind({{"Акула с рифов"},"Крупный хищник рифов с мощными челюстями.",Form::fish,9,.22,.20,Go::cruise,2.2,1,6,180,3,9e3}); s.length=9; s.fork=.9; s.dorsal=.7; s.jaw=1; s.eye=.045; s.back={.040,.048,.055}; s.belly={.28,.26,.22}; s.mark={.36,.10,.03}; s.accent={.40,.15,.05}; s.coat=Coat::net; s.organs=6; }
    }
    for (auto& k:all) k.film=true;
    // Lit water.
    {   auto& s=kind({{"Стайник","Блёстка","Серебрянка"},"Держится большой стаей у поверхности: в толпе труднее выбрать одного.",Form::fish,d.in(.16,.34),d.in(.18,.30),d.in(.09,.13),Go::school,.9,film ? 160 : 220,2,90,1.5,9e3}); s.fork=d.in(.7,1); s.dorsal=d.in(.2,.5); s.eye=.17; s.gloss=.95; s.belly=tone(kin,.2,.6); if (s.coat==Coat::net) s.coat=Coat::bands; if (film) s.organs=4; }
    {   auto& s=kind({{"Плоскобок","Дисковик","Парусник рифов"},"Плоское тело легко поворачивает среди камней и растений.",Form::fish,d.in(.30,.60),d.in(.55,.85),d.in(.12,.17),Go::roam,.45,8,1,60,.4,8}); s.fork=d.in(0,.4); s.dorsal=d.in(.9,1.6); s.eye=.10; dress(s,.16,1.7); if (s.coat==Coat::plain) s.coat=Coat::stripes; if (film) s.organs=5; }
    {   auto& s=kind({{"Стремглав","Длиннозуб","Гонец глубин"},"Охотник-одиночка. Острый хвост и гладкое тело дают короткий быстрый рывок.",Form::fish,d.in(2.2,4.2),d.in(.17,.24),d.in(.14,.18),Go::cruise,1.4,1,3,260,2,9e3}); s.fork=1; s.dorsal=d.in(.5,1); s.jaw=.8; s.eye=.09; dress(s,.05,.6); }
    if (!film) { const bool wing=d()<.4; auto& s=kind({{"Морской великан","Китовик","Громада моря"},"Самый крупный здесь. Вода держит его вес, поэтому он вырастает больше наземных зверей.",wing ? Form::swimmer : Form::whale,d.in(9,17),d.in(.20,.27),d.in(.20,.28),Go::cruise,1.5,1,6,300,8,9e3}); s.fins=1+(wing || d()<.35); s.dorsal=d.in(0,1.4); s.eye=.045; dress(s,.045,.6); s.gloss=.6; }
    {   auto& s=kind({{"Крылоплав","Плащеплав","Донный планёр"},"Машет боками, как крыльями, и парит над самым дном.",Form::ray,d.in(1.2,2.8),d.in(.16,.22),d.in(1.2,1.9),Go::cruise,.9,2,2,180,.8,60}); s.fins=1+(d()<.5); s.eye=.30; dress(s,.07,1); if (s.coat==Coat::bands) s.coat=Coat::spots; s.organs=film ? 7 : 0; }
    {   auto& s=kind({{"Купольник","Студенец","Парашютник"},"Прозрачный купол сжимается и толкает его вперёд, щупальца собирают мелочь из воды.",Form::jelly,d.in(.45,1.3),d.in(.22,.34),d.in(.5,.8),Go::drift,.07,7,1,200,1,9e3}); s.arms=6+int(d()*8); dress(s,.22,1.5); s.organs=glow>0 || d()<.4 ? 10 : 0; s.gloss=.8; }
    {   auto& s=kind({{"Лентохвост","Водяной змей","Вьюнец"},"Длинное тело изгибается волной от головы до хвоста и проходит в узкие щели.",Form::eel,d.in(1.6,4.8),d.in(.055,.085),d.in(.045,.06),Go::cruise,.55,2,3,400,.5,40}); s.dorsal=d.in(.4,2); s.eye=.13; dress(s,.08,1.3); s.organs=film ? 12 : 0; }
    // The bed.
    {   auto& s=kind({{"Донный панцирник","Клешненос","Щитоход"},"Ходит по дну и подбирает то, что падает сверху. Панцирь спасает от зубов.",Form::walker,d.in(.35,.85),d.in(.20,.30),d.in(.45,.75),Go::walk,.05,6,1,4000,0,0}); s.arms=3+int(d()*3); s.jaw=d()<.6 ? d.in(.6,1.3) : 0; dress(s,.10,1.2); s.gloss=.7; s.organs=film ? 5 : 0; }
    {   auto& s=kind({{"Донный венец","Щупальцевый цветок"},"Это животное, а не растение: сидит на камне и ловит щупальцами тех, кто проплывает мимо.",Form::flower,d.in(.35,.8),1,d.in(.8,1.2),Go::sit,0,1,2,250,0,0}); s.arms=8+int(d()*8); dress(s,.16,1.7); s.organs=glow>0 ? 8 : 0; }
    {   auto& s=kind({{"Трубочник","Каменный орган"},"Колония на дне: гонит воду через трубки и отцеживает из неё корм.",Form::tubes,d.in(.6,1.5),1,d.in(.5,.8),Go::sit,0,1,4,3500,0,0}); dress(s,.18,1.5); }
    // Twilight and the dark.
    {   auto& s=kind({{"Реактивник","Мешкорук"},"Набирает воду и выбрасывает её струёй, поэтому плывёт рывками.",Form::squid,d.in(.6,2.2),.2,d.in(.17,.25),Go::roam,.6,3,40,1200,6,9e3}); s.arms=6+2*int(d()*3); s.dorsal=d.in(.6,1.6); s.eye=.06; dress(s,.13,1.5); s.organs=6; }
    {   auto& s=kind({{"Искрун","Фонарник глубин"},"Живёт в сумерках. Огоньки на боках прячут его тень от тех, кто смотрит снизу.",Form::fish,d.in(.08,.16),d.in(.22,.34),d.in(.11,.15),Go::school,.3,60,180,1200,20,9e3}); s.fork=.8; s.eye=.26; s.organs=7; s.gloss=.9; s.back=tone(kin+3,.5,.02); s.belly=tone(kin,.3,.25); }
    {   auto& s=kind({{"Тёмный удильщик","Глубинный пастник"},"Ждёт в полной темноте и приманивает добычу собственным огнём.",Form::fish,d.in(.35,.9),d.in(.50,.70),d.in(.36,.46),Go::drift,.05,1,500,6000,3,9e3}); s.fork=0; s.dorsal=.4; s.jaw=1.7; s.lure=1; s.eye=.05; s.coat=Coat::plain; s.back=tone(kin,.7,.012); s.belly=tone(kin,.7,.022); s.gloss=.25; }
    // The seas of every part of the planet have kinds of their own, made of the same ten forms. Those above live in a half of the parts each.
    const std::size_t known=all.size(); if (in.cast.empty()) { const auto parts=bestiary::realms(in,true); const double age=bestiary::ripe(in);
        for (std::size_t i=0;i<known;++i) for (const auto& q:parts) if (d()<.5) { const double over=(q.north-q.south)*.1, side=(q.east-q.west)*.1; all[i].lands.push_back({std::max(-90.,q.south-over),std::min(90.,q.north+over),q.west-side,q.east+side}); }
        for (std::size_t r=0;r<parts.size();++r) {
            const auto& q=parts[r]; const int many=std::max(4,int(std::lround((9+4*d())*age*mix(.75,1,creature::smooth(-2,16,t))))); std::vector<int> ways{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15}; for (std::size_t i=ways.size()-1;i>0;--i) std::swap(ways[i],ways[std::size_t(d()*double(i+1))%(i+1)]);
            for (int n=0;n<many && n<int(ways.size());++n) for (int again=0;again<6;++again) {
                switch (ways[std::size_t(n)]) {
                    case 0: { auto& s=kind({{"Стайник","Блёстка","Серебрянка"},"Держится большой стаей у поверхности: в толпе труднее выбрать одного.",Form::fish,d.in(.10,.42),d.in(.15,.36),d.in(.08,.14),Go::school,d.in(.6,1.1),90+int(d()*120),2,d.in(50,120),1.5,9e3}); s.fork=d.in(.4,1); s.dorsal=d.in(.1,.8); s.eye=d.in(.13,.2); s.gloss=.9; s.belly=tone(kin+d.in(-.6,.6),.3,.55); break; }
                    case 1: { auto& s=kind({{"Плоскобок","Дисковик","Парусник рифов"},"Плоское тело легко поворачивает среди камней и растений.",Form::fish,d.in(.18,.75),d.in(.50,.95),d.in(.10,.18),Go::roam,.45,4+int(d()*8),1,60,.4,8}); s.fork=d.in(0,.5); s.dorsal=d.in(.7,1.8); s.eye=.10; dress(s,.16,1.7); break; }
                    case 2: { auto& s=kind({{"Стремглав","Длиннозуб","Гонец глубин"},"Охотник-одиночка. Острый хвост и гладкое тело дают короткий быстрый рывок.",Form::fish,d.in(1.1,5.4),d.in(.13,.27),d.in(.11,.19),Go::cruise,d.in(1,1.8),1+int(d()*2),3,d.in(120,400),2,9e3}); s.fork=d.in(.7,1); s.dorsal=d.in(.3,1.3); s.jaw=d.in(.5,1.1); s.eye=d.in(.06,.1); dress(s,.05,.6); break; }
                    case 3: { const bool wing=d()<.5; auto& s=kind({{"Морской великан","Китовик","Громада моря"},"Самый крупный здесь. Вода держит его вес, поэтому он вырастает больше наземных зверей.",wing ? Form::swimmer : Form::whale,d.in(4,19),d.in(.18,.29),d.in(.18,.30),Go::cruise,1.5,1+int(d()*3),6,300,8,9e3}); s.fins=1+(wing || d()<.35); s.dorsal=d.in(0,1.6); s.eye=.045; dress(s,.045,.6); s.gloss=.6; break; }
                    case 4: { auto& s=kind({{"Крылоплав","Плащеплав","Донный планёр"},"Машет боками, как крыльями, и парит над самым дном.",Form::ray,d.in(.6,4),d.in(.13,.25),d.in(1.,2.1),Go::cruise,.9,1+int(d()*5),2,180,.8,60}); s.fins=1+(d()<.5); s.eye=.30; dress(s,.07,1); if (s.coat==Coat::bands) s.coat=Coat::spots; break; }
                    case 5: { auto& s=kind({{"Купольник","Студенец","Парашютник"},"Прозрачный купол сжимается и толкает его вперёд, щупальца собирают мелочь из воды.",Form::jelly,d.in(.2,1.9),d.in(.18,.42),d.in(.4,.95),Go::drift,.07,3+int(d()*12),1,d.in(80,400),1,9e3}); s.arms=4+int(d()*10); dress(s,.22,1.5); s.organs=d()<.4 ? 10 : 0; s.gloss=.8; break; }
                    case 6: { auto& s=kind({{"Лентохвост","Водяной змей","Вьюнец"},"Длинное тело изгибается волной от головы до хвоста и проходит в узкие щели.",Form::eel,d.in(.7,7),d.in(.045,.10),d.in(.04,.07),Go::cruise,.55,1+int(d()*4),3,400,.5,40}); s.dorsal=d.in(.2,2.4); s.eye=.13; dress(s,.08,1.3); break; }
                    case 7: { auto& s=kind({{"Донный панцирник","Клешненос","Щитоход"},"Ходит по дну и подбирает то, что падает сверху. Панцирь спасает от зубов.",Form::walker,d.in(.18,1.3),d.in(.17,.34),d.in(.40,.85),Go::walk,.05,3+int(d()*7),1,4000,0,0}); s.arms=3+int(d()*4); s.jaw=d()<.6 ? d.in(.5,1.5) : 0; dress(s,.10,1.2); s.gloss=.7; break; }
                    case 8: { auto& s=kind({{"Донный венец","Щупальцевый цветок"},"Это животное, а не растение: сидит на камне и ловит щупальцами тех, кто проплывает мимо.",Form::flower,d.in(.2,1.1),1,d.in(.6,1.4),Go::sit,0,1,2,250,0,0}); s.arms=6+int(d()*14); dress(s,.16,1.7); break; }
                    case 9: { auto& s=kind({{"Трубочник","Каменный орган"},"Колония на дне: гонит воду через трубки и отцеживает из неё корм.",Form::tubes,d.in(.4,2),1,d.in(.4,1),Go::sit,0,1,4,3500,0,0}); dress(s,.18,1.5); break; }
                    case 10: { auto& s=kind({{"Реактивник","Мешкорук"},"Набирает воду и выбрасывает её струёй, поэтому плывёт рывками.",Form::squid,d.in(.25,3.4),.2,d.in(.13,.30),Go::roam,.6,1+int(d()*8),d.in(4,60),1200,6,9e3}); s.arms=6+2*int(d()*4); s.dorsal=d.in(.4,1.8); s.eye=.06; dress(s,.13,1.5); s.organs=d()<.5 ? 6 : 0; break; }
                    case 11: { auto& s=kind({{"Искрун","Фонарник глубин"},"Живёт в сумерках. Огоньки на боках прячут его тень от тех, кто смотрит снизу.",Form::fish,d.in(.06,.24),d.in(.16,.42),d.in(.09,.17),Go::school,.3,30+int(d()*60),180,1200,20,9e3}); s.fork=d.in(.4,1); s.dorsal=d.in(.1,1); s.eye=d.in(.2,.3); s.organs=4+int(d()*6); s.gloss=.9; s.back=tone(kin+3+d.in(-.8,.8),.5,.02); s.belly=tone(kin+d.in(-.8,.8),.3,.25); break; }
                    case 12: { auto& s=kind({{"Тёмный удильщик","Глубинный пастник"},"Ждёт в полной темноте и приманивает добычу собственным огнём.",Form::fish,d.in(.2,1.5),d.in(.38,.80),d.in(.28,.50),Go::drift,.05,1,500,6000,3,9e3}); s.fork=0; s.dorsal=d.in(.2,.9); s.jaw=d.in(1.2,2); s.lure=1; s.eye=.05; s.coat=Coat::plain; s.back=tone(kin,.7,.012); s.belly=tone(kin+d.in(-.8,.8),.7,.022); s.gloss=.25; break; }
                    case 13: { auto& s=kind({{"Длинношей моря","Ластоход"},"Гребёт ластами, а длинной шеей достаёт рыбу, не пугая стаю телом.",Form::swimmer,d.in(1.5,7),d.in(.17,.28),d.in(.16,.27),Go::cruise,d.in(.8,1.6),1+int(d()*4),1,d.in(60,200),2,9e3}); s.fins=2; s.dorsal=0; s.eye=d.in(.05,.08); dress(s,.07,1); break; }
                    case 14: { auto& s=kind({{"Донный увалень","Камнеед"},"Медленный и толстый. Обгрызает камни и водоросли у самого дна.",Form::fish,d.in(.4,1.8),d.in(.36,.55),d.in(.30,.46),Go::roam,.2,1+int(d()*4),2,250,.2,3}); s.fork=d.in(0,.3); s.dorsal=d.in(.3,1.2); s.jaw=.3; s.eye=.08; dress(s,.12,1.2); break; }
                    default: { auto& s=kind({{"Глубинный бродяга","Полуночник моря"},"Кочует в темноте над самым дном и находит корм по запаху.",Form::eel,d.in(.5,2.6),d.in(.07,.13),d.in(.05,.09),Go::roam,.18,1+int(d()*4),700,6000,.2,6}); s.dorsal=d.in(.3,1.4); s.eye=d()<.5 ? .05 : .2; dress(s,.05,.4); break; } }
                auto& k=all.back(); k.realm=int(r); const double over=(q.north-q.south)*.12, side=(q.east-q.west)*.12; k.lands={{std::max(-90.,q.south-over*d.in(.3,1.6)),std::min(90.,q.north+over*d.in(.3,1.6)),q.west-side*d.in(.3,1.6),q.east+side*d.in(.3,1.6)}};
                double near=1; for (std::size_t i=0;i+1<all.size();++i) near=std::min(near,unlike(all[i].shape,k.shape)); if (near>=.12) break; all.pop_back(); } }
    }
    // Lives that a tail or a bell serves badly. Six of them, each at a place in the water; Swimming.h says by what it moves there. They have dice of their own, so nobody above changes.
    if (in.cast.empty()) {
        detail::Dice r{in.seed^0x5717ull}; const auto parts=bestiary::realms(in,true); const double age=bestiary::ripe(in); using Food=swimming::Food; using Way=swimming::Way;
        const swimming::Water water{double(e.gravity_mg)*.00981,t,double(bodyplan::surfaceWind(e,bodyplan::factors(e).density))/1000};
        struct Place { Food food; double small, large, high, low, room, over, under; };      // lengths; depths; water to move up and down in; metres over the bed from and to
        static constexpr Place places[]{{Food::hunt,.35,6,3,220,40,2,9e3},{Food::graze,.2,1.4,1,60,2.5,.4,7},{Food::sift,.07,8,4,500,60,2,9e3},{Food::scavenge,1,5,60,900,350,6,9e3},{Food::scavenge,.4,2.6,3,4000,2,0,0},{Food::mire,.5,3.2,8,3000,1,.25,2}};
        const auto dweller=[&](const Place& q) -> bool {
            swimming::Life l; l.food=q.food; l.length=q.small*std::pow(q.large/q.small,r())*big; l.depth=q.high+(q.low-q.high)*.35*r(); l.room=q.room; const auto ways=swimming::ways(l,water); if (ways.empty()) return false;
            const bool other=r()<.35; const Way way=ways.size()>1 && other && swimming::worth(ways[1],l,water)>.7*swimming::worth(ways[0],l,water) ? ways[1] : ways[0]; const auto p=swimming::pace(way,l,water);
            all.emplace_back(); auto& k=all.back(); auto& s=k.shape; s.form=Form(int(Form::wings)+int(way)); s.seed=in.seed^(0xc2b2ae3d27d4eb4full*all.size()); s.length=l.length; k.speed=p.speed; k.beat=p.beat; k.deep[0]=q.high; k.deep[1]=q.low; k.off[0]=q.over; k.off[1]=q.under; k.go=Go::cruise;
            const auto call=[&](const char* a, const char* b, const char* line) { k.name=r()<.5 ? a : b; k.line=line; }; const double h=kin+r.in(-.9,.9), dim=mix(1,.55,red);
            const auto coat=[&](double light, double rich) { s.back=tone(h+r.in(1.6,2.6),rich*.7,light*dim); s.belly=tone(h+r.in(-.3,.3),.35,std::min(.62,light*5+.18)); const bool pale=r()<.35; s.mark=tone(h+r.in(2,4),rich*.6,light*dim*(pale ? 3.2 : .30)); s.accent=tone(h+r.in(-.6,.9),rich*1.35,r.in(.16,.34)); s.coat=Coat(int(r()*5)); };
            switch (way) {
                case Way::wings: call("Четырёхкрыл","Веслокрыл","Летит под водой на четырёх ластах. Задняя пара ловит вихри передней, поэтому сил уходит меньше."); s.deep=r.in(.20,.28); s.wide=r.in(.26,.36); s.dorsal=1; s.eye=.07; k.count=1+int(r()*3); coat(.07,1); break;
                case Way::ribbon: call("Волнопёр","Каймовник","Тело неподвижно, а по плавникам вдоль боков бежит волна. Может замереть на месте и плыть хвостом вперёд."); s.deep=r.in(.17,.28); s.wide=r.in(.24,.36); s.dorsal=r.in(.2,1); s.arms=r()<.5 ? 0 : 6+2*int(r()*2); s.eye=.15; k.count=2+int(r()*5); k.go=Go::roam; coat(.13,1.6); break;
                case Way::screw: call("Живой винт","Буравчик","Скручен штопором и ввинчивается в густой ил. Оси у него нет: по телу бежит изгиб, поэтому сосуды не перекручиваются."); s.deep=s.wide=r.in(.050,.075); s.dorsal=r.in(.4,1.2); s.eye=.16; k.count=1+int(r()*3); k.go=Go::roam; coat(.12,1.4); break;
                case Way::chain: call("Живой поезд","Насосная цепь","Колония прозрачных насосов. Пока одни набирают воду, другие её выталкивают, и цепочка идёт ровно, заодно процеживая корм."); s.arms=6+int(r()*7); s.wide=r.in(1.0,1.5)/s.arms; s.deep=s.wide; s.gloss=.8; k.count=1+int(r()*3); coat(.22,1.5); s.organs=r()<.5; break;
                case Way::strider: call("Донный прыгун","Ходулоног","Отталкивается от дна длинными ногами и парит до следующего толчка. В воде он почти ничего не весит."); s.deep=r.in(.17,.25); s.wide=r.in(.20,.30); s.arms=2+int(r()*2); s.gloss=.6; k.count=2+int(r()*4); k.go=Go::walk; coat(.11,1.2); break;
                case Way::glider: call("Глубинный планёр","Пузырекрыл","Не машет ничем. Сжимает пузырь и планирует вниз, раздувает и планирует вверх, поэтому почти не тратит сил."); s.deep=r.in(.14,.20); s.wide=r.in(.15,.21); s.dorsal=r.in(0,1); s.eye=.10; k.count=1+int(r()*3); k.go=Go::glide; coat(.06,.8); break;
                case Way::comb: call("Радужный гребневик","Реснитчатка","Гребёт восемью рядами крошечных пластинок. Свет дробится на них и бежит радугой, сам он при этом не светится."); s.wide=r.in(.50,.68); s.deep=s.wide*r.in(.8,1); s.gloss=.8; k.count=5+int(r()*8); k.go=Go::roam; coat(.24,1.2); break; }
            if (q.high>=60 && way!=Way::chain) s.organs=r()<.5 ? 5 : 0;
            return true; };
        for (const auto& q:places) if (dweller(q)) for (const auto& at:parts) if (r()<.5) { const double over=(at.north-at.south)*.1, side=(at.east-at.west)*.1; all.back().lands.push_back({std::max(-90.,at.south-over),std::min(90.,at.north+over),at.west-side,at.east+side}); }
        for (std::size_t i=0;i<parts.size();++i) for (const auto& q:places) for (int again=0;r()<.55*age && again<4;++again) {
            if (!dweller(q)) break; auto& k=all.back(); const auto& at=parts[i]; k.realm=int(i); const double over=(at.north-at.south)*.12, side=(at.east-at.west)*.12; k.lands={{std::max(-90.,at.south-over*r.in(.3,1.6)),std::min(90.,at.north+over*r.in(.3,1.6)),at.west-side*r.in(.3,1.6),at.east+side*r.in(.3,1.6)}};
            double near=1; for (std::size_t j=0;j+1<all.size();++j) near=std::min(near,unlike(all[j].shape,k.shape)); if (near>=.12) break; all.pop_back(); }
    }
    for (auto& k:all) if (k.deep[0]>=180) k.shape.accent=mix(k.shape.accent,creature::V{.10,.45,.60},.6);       // blue light goes farthest in water
    return all;
}
} // namespace aiverse::genesis::waters
