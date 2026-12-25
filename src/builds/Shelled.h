#pragma once
// Those that carry a house: ribs and skin grown together to a shell, a low wide body under it, four legs like columns, head and legs drawn in when
// somebody hungry comes. A shell costs weight, so it pays where there are hunters and food enough for a slow life; weight also limits it. The largest
// tortoise of the Earth had two tonnes; legs carry as their section, so the limit goes with gravity as g^-3, bounded where a giant of the land is.
// On the backs of the largest, which grow old, moss and low shrubs find a place where the air is wet.
#include "../Bestiary.h"

namespace aiverse::genesis::builds {
inline void shelled(const bestiary::Ground& at, creature::Dice& d, const bestiary::Give& give) {
    using namespace bestiary; if (at.warmC<3 || !at.hunted || at.npp<120 || !d.luck(.55)) return;
    const double limit=std::clamp(9000*std::pow(at.G,-3.)*std::sqrt(std::min(at.npp,2800.)/1400),60.,30000.); const bool giant=at.npp>500 && d.luck(.6); const double kg=giant ? limit*d.in(.35,1) : std::clamp(limit*std::exp(d.in(-6.5,-2.5)),1.,900.);
    give({giant ? Way::giant : Way::small,kg,[=,wet=!at.dry && at.npp>700](Species& s, creature::Dice& e) {
        auto& c=s.genome; using creature::Head; c.plan=creature::Plan::walker; c.cover=creature::Cover::scales; c.gloss=.6; c.legs=2; c.sprawl=kg>800 ? .12 : e.in(.25,.5); c.level=false; c.horn=creature::Horn::none; c.ears=c.sail=c.hump=c.spines=c.stalk=c.shield=c.mane=c.whip=c.keel=c.fangs=c.flank=c.frill=0; c.foreleg=0;
        c.wide=e.in(.62,.80); c.deep=e.in(.40,.56); const double T=std::cbrt(kg/1000/(.62*c.wide*c.deep)); c.trunk=T; c.wide*=T; c.deep*=T; c.hip=T*e.in(.30,.38)*std::clamp(std::pow(at.G,-.4),.8,1.15); c.thick=T*.078*std::sqrt(std::sqrt(at.G))*std::pow(kg/300,.045); c.pillar=kg>200 ? .9 : .4; c.slope=.02;
        c.head=e.luck(.55) ? Head::beak : Head::blunt; c.skull=T*e.in(.17,.23); c.neck=T*e.in(.50,.78); c.rise=e.in(.12,.50); c.tail=T*e.in(.18,.45); c.tailThick=.22; c.eye=c.skull*.06; c.speed=.20*std::sqrt(9.8*at.G*c.hip);
        c.shell=1+e.pick(4); c.shellHigh=c.shell==2 ? e.in(.10,.22) : e.in(.34,.62); c.scutes=3+e.pick(4); c.moss=wet && giant ? e.in(.45,1.) : 0; c.lit=at.in.cover; if (c.shell==2) c.deep*=.8;
        s.least=1; s.most=giant ? 3 : 4; s.share=1.6; s.called=giant ? std::vector<const char*>{"Панцирный великан","Холмоспин","Черепахоход"} : std::vector<const char*>{"Щитонос","Куполоспин","Домосед"};
        s.line=c.moss>0 ? "Носит дом на себе и живёт очень долго: на спине у старых растут мох и кусты. Рост ограничен тяжестью: ноги держат и тело, и панцирь." : giant ? "Рёбра срослись в панцирь: хищнику не прокусить. Рост ограничен тяжестью: ноги держат и тело, и панцирь." : "Рёбра срослись в панцирь. При опасности он втягивает голову и ноги и ждёт.";
        s.telling=15; }});
}
} // namespace aiverse::genesis::builds
