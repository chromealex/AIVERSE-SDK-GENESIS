#pragma once
// Those that roll (CreatureRoll.h): one that closes to a wheel, one the wind blows about, one that rides on two nuts. No animal of the Earth has a wheel
// on an axle, and none here: a thing that turns for ever cannot be fed by vessels. Rolling pays only where the ground is even and open, so each of them
// says how uneven its land may be (Species::rise) and how many trees may stand there.
#include "../Bestiary.h"

namespace aiverse::genesis::builds {
/// What every plain body has and none of these: horns, sails, ears.
inline void bare(creature::Genome& c) { c.plan=creature::Plan::walker; c.horn=creature::Horn::none; c.level=false; c.slope=c.sprawl=c.pillar=0; c.ears=c.sail=c.hump=c.spines=c.stalk=c.shield=c.mane=c.whip=c.keel=c.fangs=c.flank=c.frill=c.foreleg=0; c.contrast=1; }

/// The hoop: long, low, under plates. It has to be able to lift itself into the ring, so it stays small, and the smaller the heavier the planet.
inline void hoop(const bestiary::Ground& at, creature::Dice& d, const bestiary::Give& give) {
    using namespace bestiary; if (!at.hunted || at.npp<40 || at.warmC<2 || !d.luck(at.dry ? .55 : .35)) return; const double kg=std::min(std::exp(d.in(-.7,2.6)),14*std::pow(at.G,-1.5));
    give({Way::small,kg,[=](Species& s, creature::Dice& e) {
        auto& c=s.genome; using creature::Head; bare(c); c.roll=1; c.cover=creature::Cover::plates; c.gloss=.5; c.legs=3+e.pick(2); c.head=Head::blunt; c.eyes=2; const double w=e.in(.21,.27), h=e.in(.14,.165), T=std::cbrt(kg/1000/(.80*w*h)); c.trunk=T; c.wide=T*w; c.deep=T*h; c.hip=T*e.in(.125,.150); c.thick=T*.0165*std::sqrt(std::sqrt(at.G)); c.skull=T*.105; c.neck=T*.03; c.rise=0; c.tail=0; c.eye=c.skull*.10; c.speed=.30*std::sqrt(9.8*at.G*c.hip);
        s.trees={0,.35}; s.woods=false; s.sand={0,.75}; s.rise=26; s.least=1; s.most=4; s.share=1.2; s.called={"Колесун","Кольцеспин","Катун"}; s.line="Сворачивается в кольцо спиной наружу и катится прочь от хищника. Под уклон разгоняется сам, на ровном месте хватает одного толчка."; s.telling=17; }});
}
/// The ball in the wind. Its rods are as light as straw; the wind must move it against the ground: that asks for air dense and fast enough for its weight.
inline void tumbler(const bestiary::Ground& at, creature::Dice& d, const bestiary::Give& give) {
    using namespace bestiary; if (!(at.dry || at.npp<650) || at.npp<15 || !d.luck(.6)) return; const double kg=std::exp(d.in(-2.6,.9))*std::pow(at.G,-.5), R=std::cbrt(kg/(4.19*4.2)), gust=at.wind*1.5, push=.5*at.in.airKg*.7*creature::kPi*R*R*gust*gust; if (push<.10*kg*9.8*at.G) return;
    give({Way::small,kg,[=](Species& s, creature::Dice& e) {
        auto& c=s.genome; bare(c); const double r=std::cbrt(kg*.45/1000/4.19)*2; c.roll=2; c.cover=creature::Cover::chitin; c.gloss=.8; c.legs=0; c.eyes=4+e.pick(3); c.hip=R*e.in(.94,1.06); c.wide=c.deep=c.trunk=r; c.thick=R*.024; c.fingers=26+e.pick(11); c.skull=r*.5; c.neck=0; c.tail=0; c.eye=r*.10; c.speed=std::max(.2,.45*at.wind);
        c.base=creature::mix(c.base,{.42,.31,.15},.6); c.mark=creature::mix(c.base,{.10,.065,.035},.5); c.belly=creature::mix(c.belly,{.60,.48,.27},.6);
        s.trees={0,.12}; s.woods=false; s.rise=30; s.least=1; s.most=5; s.share=1.3; s.called={"Перекати-поле","Ветрокат","Шар-бродяга"}; s.line="Лёгкий упругий шар: ветер гонит его по открытой земле туда, где есть корм. В затишье он цепляется за землю и ждёт."; s.telling=18; }});
}
/// The rider. It needs hard round fruit, so woods near by, and level ground beside them; clever paws are rare, and so is it.
inline void rider(const bestiary::Ground& at, creature::Dice& d, const bestiary::Give& give) {
    using namespace bestiary; if (at.dry || at.npp<600 || at.warmC<6 || at.G>1.6 || !d.luck(.07)) return; const double kg=std::exp(d.in(.7,2.4));
    give({Way::small,kg,[=](Species& s, creature::Dice& e) {
        auto& c=s.genome; using creature::Head; bare(c); c.roll=3; if (c.cover!=creature::Cover::fur && c.cover!=creature::Cover::feathers) c.cover=creature::Cover::skin; c.legs=1; const double w=e.in(.30,.36), h=e.in(.32,.38), T=std::cbrt(kg/1000/(.62*w*h)); c.trunk=T; c.wide=T*w; c.deep=T*h; c.wheel=T*e.in(.27,.33); c.wheelWide=c.wheel*e.in(.95,1.2); c.wheelBase=T*.78+c.wheel*1.5; c.hip=c.wheel*1.55; c.thick=T*.062*std::sqrt(std::sqrt(at.G)); c.slope=.10;
        c.head=e.luck(.6) ? Head::snout : Head::blunt; c.skull=T*e.in(.27,.33); c.neck=T*e.in(.26,.36); c.rise=1.0; c.tail=T*e.in(.06,.12); c.tailThick=.45; c.eye=c.skull*.085; c.ears=c.skull*e.in(.4,.8); c.speed=.34*std::sqrt(9.8*at.G*c.hip);
        s.trees={.02,.45}; s.woods=false; s.rise=16; s.sand={0,.3}; s.least=1; s.most=2; s.share=.3; s.called={"Орехокат","Ореховый ездок"}; s.line="Держит лапами два твёрдых ореха и едет на них, а средними ногами отталкивается. Орех мёртвый, поэтому крутится без конца: к живому колесу не провести сосуды."; s.telling=19; }});
}
} // namespace aiverse::genesis::builds
