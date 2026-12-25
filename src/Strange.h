#pragma once
// What all beasts of one planet have from their first forebear and no beast of Earth has: CreatureStrange.h grows it, this file says who has it and why.
// Every planet gets two such gifts. The first is the answer to what is hardest there: little oxygen, a dim red star, thick air, bright light, dry land;
// the second comes from the seed. Kin with the same gift differ in its size and number. It is given after all kinds are made, by dice of its own,
// so nobody's number, name or place changes. People, homes, those that roll and the beasts of films are left alone.
#include "Bestiary.h"

namespace aiverse::genesis::builds {
inline void strange(const bestiary::Input& in, std::vector<bestiary::Species>& all) {
    using namespace bestiary; using creature::Plan; using creature::Cover; if (!in.cast.empty() || all.empty()) return; creature::Dice d(in.seed^0x57a49e11ull);
    const auto& env=in.planet.env; const double o2=double(env.pressure_Pa)/1e5*double(env.oxygen_permille)/1000; const bool red=in.starK<3900;
    double fit[6]{0,o2<.16 ? 3 : .8,1,in.starK>5400 ? 2 : red ? 0 : .9,red ? 3 : .8,in.airKg>2 ? 2.6 : in.airKg<.5 ? 0 : .8}; int gift[2]{}; for (int k=0;k<2;++k) { double best=0; for (int i=1;i<6;++i) if (const double v=fit[i]*d.in(.55,1.45);fit[i]>0 && v>best) { best=v; gift[k]=i; } if (gift[k]) fit[gift[k]]=0; }
    static constexpr int looks[]{3,4,6,1,5,4}; const int eyes=looks[d.pick(6)]; int many=0; for (const auto& s:all) if (s.genome.plan==Plan::walker && !s.genome.guise && s.way!=Way::folk && s.kin==Kin::none && s.build==Build::none) { many=s.genome.legs; break; }
    for (auto& s:all) { auto& c=s.genome; if (c.guise || c.roll || s.way==Way::folk || s.way==Way::home || c.plan==Plan::upright || c.plan==Plan::home || c.plan==Plan::seed || c.plan==Plan::whirl) continue; creature::Dice e(c.seed^0x57a49eull);
        if (c.eyes==2 && c.stalk<=0 && (c.plan==Plan::walker || c.plan==Plan::flyer)) { c.eyes=eyes; if (eyes==1) c.eye*=1.7; }
        // A beast on two legs with a long tail is how it went on Earth. In a part of the lands here the forebear kept six limbs, in another it stands on three.
        if (c.plan==Plan::walker && c.legs==1 && s.kin==Kin::none && s.build==Build::none && s.niche!=Niche::leaper && !(c.cover==Cover::chitin)) { creature::Dice q(in.seed^(0x3c6ef372fe94f82bull*std::uint64_t(s.realm+2))); const int way=q.pick(5); const double T=c.trunk, G=double(env.gravity_mg)/1000;
            if (way<2) { c.legs=3; c.thick*=.70; c.hip*=.82; c.tail*=way ? .12 : .4; c.slope=e.in(-.05,.3); c.foreleg=0; c.speed=.36*std::sqrt(c.gravity*c.hip); }
            else if (way<4 && !s.hunts) { const double lank=std::pow(G,-.42); c.plan=Plan::radial; c.legs=way==2 ? 3 : 5; c.wide=T*e.in(.62,.85); c.deep=c.wide*e.in(.55,1.05); c.hip=c.wide*e.in(1.1,1.7)*lank; c.thick=c.wide*e.in(.075,.105)*std::sqrt(std::sqrt(G)); c.neck=c.wide*e.in(.3,1.2)*lank; c.skull=c.wide*e.in(.28,.40); c.eyes=std::max(3,eyes); c.eye=c.skull*.085; c.tail=c.sail=c.hump=c.spines=c.shield=c.ears=c.mane=c.whip=c.keel=c.fangs=c.foreleg=0; if (c.horn!=creature::Horn::none) c.horns=c.wide*e.in(.25,.6); c.speed=.36*std::sqrt(c.gravity*c.hip); } }
        if (c.plan!=Plan::walker) continue; if (many>=3 && c.legs==2 && (s.kin==Kin::tower || s.kin==Kin::horned || s.kin==Kin::armoured)) c.legs=3;      // the forebear had six
        const bool hard=c.cover==Cover::chitin, eats=s.hunts; for (int k=0;k<2;++k) { const double luck=e.roll(), size=e.in(.75,1.3); const int n=e.pick(3); if (luck>(k ? .5 : .75)) continue; bool has=false;
            switch (gift[k]) {
            case 1: if (c.shell || c.quills>0 || c.sail>0) break; c.pipes=2+2*n+(size>1); c.pipe=c.deep*.62*size*(c.pipes>4 ? .8 : 1); c.spines=0; c.hump=0; has=true; break;
            case 2: if (c.feelers>0 || c.head==creature::Head::beak || c.head==creature::Head::trunk || c.head==creature::Head::hammer) break; c.feelers=3+n+(hard ? 0 : 2); c.feeler=c.skull*(eats ? .7 : 1.05)*size; has=true; break;
            case 3: if (eats || c.shell || c.quills>0 || hard) break; c.fans=2+n; c.fan=c.deep*1.15*size; c.leaf=in.cover; c.spines=0; c.sail=0; c.pipes=0; has=true; break;
            case 4: if (c.shell || c.quills>0) break; c.ocelli=3+2*n; if (red || luck<.2) c.glow=std::max(c.glow,.55*size); has=true; break;
            case 5: if (hard) break; c.sac=std::min(.62,(eats ? .34 : .48)*size); has=true; break; }
            if (has && !s.gift) s.gift=gift[k]; } }
}
} // namespace aiverse::genesis::builds
