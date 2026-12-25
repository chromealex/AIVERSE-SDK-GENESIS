#pragma once
// What all beasts of one planet have from their first forebear and no beast of Earth has: CreatureStrange.h grows it, this file says who has it and why.
// Every planet has an order of such gifts, first the answer to what is hardest there: little oxygen, a dim red star, thick air, bright light. A beast takes
// the first one or two it can afford: Bargain.h counts for this body in this climate what a part brings and what it costs in food and heat. Kin with the same gift differ in
// its size and number. It is given after all kinds are made, by dice of its own, so nobody's number or place changes. People, homes, those that roll and the beasts of
// films are left alone.
#include "Bargain.h"
#include "Bestiary.h"

namespace aiverse::genesis::builds {
inline void strange(const bestiary::Input& in, std::vector<bestiary::Species>& all) {
    using namespace bestiary; using creature::Plan; using creature::Cover; if (!in.cast.empty() || all.empty()) return; creature::Dice d(in.seed^0x57a49e11ull);
    const auto& env=in.planet.env; const double o2=double(env.pressure_Pa)/1e5*double(env.oxygen_permille)/1000; const bool red=in.starK<3900;
    double fit[6]{0,o2<.16 ? 3 : .8,1,in.starK>5400 ? 2 : red ? 0 : .9,red ? 3 : .8,in.airKg>2 ? 2.6 : in.airKg<.5 ? 0 : .8}; int gift[5]{}; for (int k=0;k<5;++k) { double best=0; for (int i=1;i<6;++i) if (const double v=fit[i]*d.in(.55,1.45);fit[i]>0 && v>best) { best=v; gift[k]=i; } if (gift[k]) fit[gift[k]]=0; }
    static constexpr int looks[]{3,4,6,1,5,4}; const int eyes=looks[d.pick(6)]; int many=0; for (const auto& s:all) if (s.genome.plan==Plan::walker && !s.genome.guise && s.way!=Way::folk && s.kin==Kin::none && s.build==Build::none) { many=s.genome.legs; break; }
    for (auto& s:all) { auto& c=s.genome; if (c.guise || c.roll || s.way==Way::folk || s.way==Way::home || c.plan==Plan::upright || c.plan==Plan::home || c.plan==Plan::seed || c.plan==Plan::whirl) continue; creature::Dice e(c.seed^0x57a49eull);
        if (c.eyes==2 && c.stalk<=0 && (c.plan==Plan::walker || c.plan==Plan::flyer)) { c.eyes=eyes; if (eyes==1) c.eye*=1.7; }
        // A beast on two legs with a long tail is how it went on Earth. In a part of the lands here the forebear kept six limbs, in another it stands on three.
        if (c.plan==Plan::walker && c.legs==1 && s.kin==Kin::none && s.build==Build::none && s.niche!=Niche::leaper && !(c.cover==Cover::chitin)) { creature::Dice q(in.seed^(0x3c6ef372fe94f82bull*std::uint64_t(s.realm+2))); const int way=q.pick(5); const double T=c.trunk, G=double(env.gravity_mg)/1000;
            if (way<2) { c.legs=3; c.thick*=.70; c.hip*=.82; c.tail*=way ? .12 : .4; c.slope=e.in(-.05,.3); c.foreleg=0; c.speed=.36*std::sqrt(c.gravity*c.hip); }
            else if (way<4 && !s.hunts) { const double lank=std::pow(G,-.42); c.plan=Plan::radial; c.legs=way==2 ? 3 : 5; c.wide=T*e.in(.62,.85); c.deep=c.wide*e.in(.55,1.05); c.hip=c.wide*e.in(1.1,1.7)*lank; c.thick=c.wide*e.in(.075,.105)*std::sqrt(std::sqrt(G)); c.neck=c.wide*e.in(.3,1.2)*lank; c.skull=c.wide*e.in(.28,.40); c.eyes=std::max(3,eyes); c.eye=c.skull*.085; c.tail=c.sail=c.hump=c.spines=c.shield=c.ears=c.mane=c.whip=c.keel=c.fangs=c.foreleg=0; if (c.horn!=creature::Horn::none) c.horns=c.wide*e.in(.25,.6); c.speed=.36*std::sqrt(c.gravity*c.hip); } }
        if (s.build==Build::trade) continue;      // a trade has made its body what it is
        if (c.plan!=Plan::walker) continue; if (many>=3 && c.legs==2 && (s.kin==Kin::tower || s.kin==Kin::horned || s.kin==Kin::armoured)) c.legs=3;      // the forebear had six
        const bool hard=c.cover==Cover::chitin, eats=s.hunts, hides=c.shell || c.quills>0 || c.coat>0; const bargain::Beast b{s.massKg,c.cover==Cover::fur || c.cover==Cover::feathers || (c.cover==Cover::skin && s.massKg>60)}; const auto air=bargain::climate(env,in.starK,in.airKg,s.airC); int had=0;
        const double back=c.trunk*c.wide*.8, pi=creature::kPi;
        // First of all the partners that need no part of their own: algae in a bare wet skin (it gives up scales, grows flat and lies in the sun), or in the fur of a wet wood.
        if (!hides && !hard && (c.cover==Cover::skin || c.cover==Cover::scales) && !b.warm && s.massKg<60 && !s.dry && !bargain::freezes(b,air)) { const double flat=1.5; const auto deal=bargain::algae(b,air,back*flat,false,true); if (deal.net()>=.02 && e.luck(.5)) { s.gift=6; s.fed=deal.brings(); c.cover=Cover::skin; c.wide*=flat; c.deep/=flat; c.speed*=.6; c.hump=0; c.spines=0; c.base=creature::mix(c.base,in.cover,.62); ++had; } }
        if (!had && c.cover==Cover::fur && !c.quills && s.airC>8 && s.npp>800 && !s.dry && e.luck(.2)) { s.gift=7; s.fed=bargain::algae(b,air,back,true).brings(); c.base=creature::mix(c.base,in.cover,.50); c.mark=creature::mix(c.mark,in.cover*.5,.4); }
        for (int k=0;k<5 && had<2;++k) { const double luck=e.roll(), size=e.in(.75,1.3); const int n=e.pick(3); if (!gift[k] || luck>(had ? .45 : .75)) continue; double brings=0; bool has=false;
            switch (gift[k]) {
            case 1: { if (c.shell || c.quills>0 || c.sail>0) break; const int pipes=2+2*n+(size>1); const double L=c.deep*.62*size*(pipes>4 ? .8 : 1); const auto deal=bargain::breath(b,air,pipes*2*pi*std::min(L*.17,c.trunk*.055)*L); if (deal.net()<.01) break;
                c.pipes=pipes; c.pipe=L; c.spines=0; c.hump=0; brings=deal.net(); has=true; break; }
            case 2: { if (c.feelers>0 || c.head==creature::Head::beak || c.head==creature::Head::trunk || c.head==creature::Head::hammer) break; const int arms=3+n+(hard ? 0 : 2); const double L=c.skull*(eats ? .7 : 1.05)*size; if (bargain::freezes(b,air) || bargain::bare(b,air,arms*2*pi*c.skull*.035*L).costs()>.02) break; c.feelers=arms; c.feeler=L; has=true; break; }
            case 3: { if (eats || hides) break; const int pairs=3+n%2; double L=c.trunk*.5*size; auto deal=bargain::leaves(b,air,pairs*2*.42*L*L); if (deal.brings()>.7) { L*=std::sqrt(.7/deal.brings()); deal=bargain::leaves(b,air,pairs*2*.42*L*L); } if (bargain::freezes(b,air) || deal.net()<.10) break; c.fans=pairs; c.fan=L; c.leaf=in.cover; c.spines=0; c.sail=0; c.pipes=0; brings=deal.net(); has=true; break; }
            case 4: if (hides) break; c.ocelli=3+2*n; if (red || luck<.2) c.glow=std::max(c.glow,.55*size); has=true; break;      // an eye of a few millimetres costs next to nothing; under long hair it would see nothing
            case 5: {      // room for it is the length of the neck; one that rolls up or has a frill has none
                 if (hard || c.shell || c.quills>0 || c.shield>0) break; const double r=std::min({.62,(eats ? .34 : .48)*size,.10+.45*c.neck/c.skull}); if (r<.24 || bargain::freezes(b,air) || bargain::bare(b,air,2*pi*r*r*c.skull*c.skull).costs()>.02) break; c.sac=r; has=true; break; } }
            had+=has;
            if (has && !s.gift) { s.gift=gift[k]; s.fed=brings; } } }
    // What went from two legs to six or to a ball may have come out like a neighbour. Such a one gets another neck, colour and pattern, never another place; one of a trade keeps its shape, and changes its colour alone.
    for (std::size_t i=0;i<all.size();++i) { auto& s=all[i]; auto& c=s.genome; if (s.realm<0 || (s.build!=Build::none && s.build!=Build::trade) || (c.plan!=Plan::walker && c.plan!=Plan::radial)) continue;
        const auto near=[&](const creature::Genome& g) { double least=1; for (std::size_t j=0;j<all.size();++j) if (j!=i) least=std::min(least,unlike(g,all[j].genome,s.massKg,all[j].massKg)); return least; };
        if (near(c)>=(s.build==Build::trade ? .15 : .16)) continue; creature::Dice e(c.seed^0x791dull); auto best=c; double far=near(c);
        for (int t=0;t<80 && far<.16;++t) { auto g=c; if (s.build==Build::none) { g.neck*=e.in(1.1,2.6); g.tail*=e.in(.5,1.5); } g.base=detail::tone(g.base,e.in(-1.2,1.2),1,e.in(.06,.3)); g.mark=detail::tone(g.mark,e.in(-1.,1.),1.1,e.in(.03,.4)); g.marks=creature::Marks(e.pick(4)); if (const double v=near(g);v>far) { far=v; best=g; } }
        c=best; }
}
} // namespace aiverse::genesis::builds
