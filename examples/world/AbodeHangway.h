#pragma once
// A way that hangs between two houses in trees or on posts, made out of the numbers its people came to (src/HangwayWays.h, docs/hangway.md): one rope, two, or planks on ropes; how thick and how deep they hang is reckoned.
// Along x, metres, from -length/2 to length/2; the floors it goes between lie at z0 and z1.
#include "AbodeHomes.h"
#include "../../src/HangwayWays.h"

namespace genesis::world::abode {
// GIVEN(hang-look): boards lie across with a finger between them, every third metre a tie goes from what is held down to what bears, two short posts stand at either end. By the crafts of the people, as its houses are.
inline Form hangwayOf(const hangway::Hang& w, const Land& l, const Style& s, double length, double z0, double z1) {
    using Kind=aiverse::genesis::fabric::Kind; Form f; f.roots=false; const Hues h=hues(l,s); const double sag=w.sag*length, half=w.wide*.5; const Stuff cord=Kind(w.of)==Kind::Metal ? kIron : kRope; const Colour rope=tone(cord==kIron ? s.foot : h.rind,.25), wood=tone(times(s.timber,1.1),.2);
    const auto at=[&](double t, double y, double up) { return V{length*(t-.5),y,z0+(z1-z0)*t-4*sag*t*(1-t)+up}; };
    for (int far=0;far<2;++far) { Mesh& m=far ? f.far : f.near; m.lit(1,0,.3,.6); const int n=far ? 5 : std::max(8,int(length*1.2)), round=far ? 3 : 6;
        const auto line=[&](double y, double up, double r) { V a=at(0,y,up); for (int i=1;i<=n;++i) { const V b=at(double(i)/n,y,up); strand(m,a,b,0,r,r,rope,cord,1,round); a=b; } };
        if (w.how==std::uint8_t(hangway::How::Deck)) { for (int g:{-1,1}) { line(g*half*.8,-w.rope,w.rope); line(g*(half+w.hand),w.rail,w.hand); }
            const double board=far ? 1.2 : .17; const int boards=std::max(3,int(length/(board+.025))); for (int i=0;i<boards;++i) { const double t=(i+.5)/boards, e=.5/boards; const V d=at(std::min(1.,t+e),0,0)-at(std::max(0.,t-e),0,0), X=unit(d); const double off=far ? 0 : .03*(chance(unsigned(i),5)-.5); m.block(at(t,off,w.plank*.5),{length/boards*.5-(far ? 0 : .012),half*(far ? 1 : .96+.08*chance(unsigned(i),9)),w.plank*.5},wood,as(kPlank),X,{0,1,0}); }
            if (!far) for (int g:{-1,1}) { const int ties=std::max(1,int(length/1.1)); for (int i=1;i<ties;++i) { const double t=double(i)/ties; strand(m,at(t,g*half*.86,0),at(t,g*(half+w.hand),w.rail),0,w.hand*.55,w.hand*.55,rope,cord,1,4); } } }
        else { line(0,-w.rope,w.rope); if (w.how==std::uint8_t(hangway::How::Two)) line(0,w.rail,w.hand); }
        if (w.rail>0) for (int e=0;e<2;++e) for (int g:{-1,1}) { if (w.how!=std::uint8_t(hangway::How::Deck) && g>0) continue; const V foot=at(e,w.how==std::uint8_t(hangway::How::Deck) ? g*(half+w.hand) : 0,-.1); strand(m,foot,foot+V{0,0,w.rail+.2},0,.05+w.hand,.04+w.hand,tone(s.timber,.2),kTimber,1,far ? 4 : 8); } }
    f.high=std::max(z0,z1)+w.rail+.2; f.until=130; return f;
}
} // namespace genesis::world::abode
