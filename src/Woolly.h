#pragma once
// The great woolly grazers of cold open land: a body as large as food and gravity let it be loses little warmth, a coat to the knees keeps the rest, a hump
// of fat lasts the winter, and tusks clear the snow. What reaches the grass is a trunk in some parts of a planet and a pair of long soft arms in others.
#include "Bestiary.h"

namespace aiverse::genesis::builds {
inline void woolly(const bestiary::Ground& at, creature::Dice& d, const bestiary::Give& give) {
    using namespace bestiary; if (at.zone!=0 || at.warmC<-32 || at.npp<40 || at.oxygen<.10 || !d.luck(.85)) return;
    const double limit=std::clamp(7500*std::pow(at.G,-2.)*std::sqrt(std::min(at.npp,900.)/300),250.,14000.), kg=limit*d.in(.45,1); const int form=d.pick(3); const bool arms=d.luck(.35); const int pairs=d.luck(.6) ? 2 : 1;
    give({Way::giant,kg,[=](Species& s, creature::Dice& e) {
        auto& c=s.genome; using creature::Head; using creature::Horn; const double strong=std::sqrt(std::sqrt(at.G)); c.plan=creature::Plan::walker; c.cover=creature::Cover::fur; c.gloss=.8; c.legs=c.legs>=3 ? 3 : 2; c.sprawl=0; c.level=false; c.sail=c.spines=c.shield=c.stalk=c.mane=c.keel=c.fangs=c.flank=c.frill=c.whip=0; c.foreleg=0; c.horn=Horn::none;
        c.wide=e.in(.38,.44); c.deep=e.in(.46,.54); const double T=std::cbrt(kg/1000/(.62*c.wide*c.deep)); c.trunk=T; c.wide*=T; c.deep*=T; c.hip=T*e.in(.56,.66)*std::clamp(std::pow(at.G,-.35),.78,1.2); c.thick=T*.104*strong; c.pillar=1; c.slope=form==1 ? .16 : e.in(.04,.10); c.hump=e.in(.55,1.05);
        c.head=arms ? Head::blunt : Head::trunk; c.skull=T*e.in(.24,.29); c.neck=T*(arms ? .30 : .18); c.rise=arms ? .10 : .35; c.nose=0; c.tail=T*e.in(.16,.3); c.tailThick=.18; c.eye=c.skull*.05; c.ears=c.skull*e.in(.22,.36); if (arms) { c.feelers=2; c.feeler=(c.hip+c.deep*.3)*e.in(.62,.76); }
        c.tusk=c.skull*e.in(1.5,2.6); c.tusks=pairs; c.coat=c.hip*e.in(.34,.52); c.speed=.30*std::sqrt(9.8*at.G*c.hip); c.contrast*=.6; c.base=creature::mix(c.base,creature::V{.13,.080,.045},.55); c.belly=creature::mix(c.belly,creature::V{.26,.19,.12},.5); c.mark=creature::mix(c.mark,creature::V{.05,.032,.022},.5);
        s.least=4; s.most=9; s.share=2.2; s.snow=true; s.warm={-60,9}; s.trees={0,.45}; s.called=form==1 ? std::vector<const char*>{"Снегопах","Горбач","Шерстогор"} : std::vector<const char*>{"Шерстогор","Мохнач","Снегопах"};
        s.line=arms ? "Большое тело медленно остывает, шерсть висит до колен, а горб жира кормит зимой. Траву из-под снега достаёт двумя длинными щупальцами." : "Большое тело медленно остывает, шерсть висит до колен, а горб жира кормит зимой. Бивнями разгребает снег, хоботом рвёт траву."; s.telling=15; }});
}
} // namespace aiverse::genesis::builds
