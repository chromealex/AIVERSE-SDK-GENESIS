#pragma once
// Those with quills: hairs grown stiff. They pay for a small slow one where there are hunters, and are light, so gravity hardly says a word: from the
// size of a hedgehog to that of a large porcupine. The small ones roll up, the large ones raise their quills.
#include "Bestiary.h"

namespace aiverse::genesis::builds {
inline void spiny(const bestiary::Ground& at, creature::Dice& d, const bestiary::Give& give) {
    using namespace bestiary; if (!at.hunted || at.npp<60 || !d.luck(.6)) return; const bool large=d.luck(.4); const double kg=(large ? std::exp(d.in(1.8,4.2)) : std::exp(d.in(-1,1.6)))*std::pow(at.G,-.6);
    give({Way::small,kg,[=](Species& s, creature::Dice& e) {
        auto& c=s.genome; using creature::Head; c.plan=creature::Plan::walker; c.cover=creature::Cover::fur; c.gloss=.6; c.legs=std::clamp(c.legs,2,3); c.sprawl=e.in(0,.25); c.horn=creature::Horn::none; c.level=false; c.sail=c.hump=c.spines=c.stalk=c.shield=c.mane=c.keel=c.fangs=c.flank=c.frill=c.whip=0; c.foreleg=0;
        c.wide=e.in(.44,.56); c.deep=e.in(.44,.58); const double T=std::cbrt(kg/1000/(.62*c.wide*c.deep)); c.trunk=T; c.wide*=T; c.deep*=T; c.hip=T*e.in(.36,.50); c.thick=T*.07*std::sqrt(std::sqrt(at.G)); c.slope=0; c.head=e.luck(.6) ? Head::snout : e.luck(.5) ? Head::jaw : Head::blunt; c.skull=T*e.in(.26,.34); c.neck=std::max(T*.10,c.skull*.5); c.rise=.1;
        c.tail=T*(large ? e.in(.2,.5) : .08); c.tailThick=.3; c.eye=c.skull*.075; c.ears=c.skull*e.in(.15,.5); c.speed=.30*std::sqrt(9.8*at.G*c.hip); c.quills=T*(large ? e.in(.32,.62) : e.in(.14,.24)); c.quillThick=e.in(.6,1.4); c.contrast=1;
        s.least=1; s.most=large ? 2 : 3; s.share=1.4; s.called=large ? std::vector<const char*>{"Дикобраз","Иглонос","Копьеспин"} : std::vector<const char*>{"Ёж","Иглошар","Колючник"};
        s.line=large ? "Иглы это жёсткие волосы. При опасности он поднимает их и пригибает голову." : "Иглы это жёсткие волосы. При опасности он прячет нос под живот, и снаружи остаются одни иглы."; s.telling=16; }});
}
} // namespace aiverse::genesis::builds
