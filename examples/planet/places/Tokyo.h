// Tokyo between the tower and the gate: the forecourt of Zojo-ji and the yard of Tokyo Tower. How, Places.h tells. Halls, gate, bell and tower are models
// (tools/landmarks/zojohall.py, zojogate.py, tokyotower.py). Outlines from the map; stones, mounds and plantings by eye from photographs.
#pragma once
namespace genesis::town::places {
// ---- the temple: metres from 35.6577, 139.7487; u from the hall to the gate, v to the north.
inline constexpr Spot temple(double u, double v) { return {-31.1+u*.99337+v*.1149,-31.-u*.1149+v*.99337}; }
inline constexpr Spot kZojoji[]={temple(-36,-28),temple(-36,58),temple(34,58),temple(34,51),temple(157,51),temple(157,-31),temple(36,-31),temple(30,-31)};
inline void zojoji(Dresser& d) {
    constexpr Color kSlab{158,157,152}, kPale{172,170,164}, kTan{146,136,120}, kTar{84,85,86}, kKerb{136,135,130}, kTurf{70,92,50}, kEarth{112,100,82};
    const auto quad=[](double u0, double u1, double v0, double v1) { return Line{temple(u0,v0),temple(u1,v0),temple(u1,v1),temple(u0,v1)}; };
    d.area(Line{std::begin(kZojoji),std::end(kZojoji)},kSlab,Slabs);
    d.area(quad(-34,-19,-27,57),kEarth,Gravel); d.area(quad(-18,18,57,24),kEarth,Gravel); d.area(quad(47,78,-29,-10),kTar,Asphalt); d.area(quad(47,78,10,49),kTar,Asphalt);
    for (int i=0;i<8;++i) d.band(Line{temple(26.5+i*2.7,-27),temple(26.5+i*2.7,46)},.12,kPale,Slabs);
    d.area(quad(47,152,-9.5,9.5),kTan,Slabs); for (const double v:{-9.5,9.5}) d.band(Line{temple(47,v),temple(150,v)},.5,kKerb,Slabs); for (int i=0;i<13;++i) d.band(Line{temple(51+i*7.6,-9.3),temple(51+i*7.6,9.3)},.3,kKerb,Slabs);
    // Mounds of grass and clipped azaleas on both sides of the approach.
    const std::vector<Spot> north{temple(80,13),temple(84,11.5),temple(136,11.5),temple(139,14),temple(139,44),temple(134,48),temple(86,48),temple(80,42)}, south{temple(80,-13),temple(84,-11.5),temple(136,-11.5),temple(139,-14),temple(139,-26),temple(135,-29.4),temple(85,-29.4),temple(80,-25)};
    for (const auto& m:{north,south}) { d.area(m,kTurf,Grass); auto l=m; l.push_back(m[0]); d.band(l,.3,kKerb,Slabs); }
    d.area(quad(98,118,24,42),kEarth,Gravel); d.band(Line{temple(108,11),temple(108,24)},3,kSlab,Slabs);      // the yard of the bell
    for (const double s:{1.,-1.}) for (int r=0;r<3;++r) { const double v=s*(13.4+r*1.5), a=83+r*2., b=r==1 && s>0 ? 104. : 136-r*3.; if (s>0) { d.fence(Line{temple(a,v),temple(104,v)},r==1 ? Flowers : Hedge,1.4); if (b>112) d.fence(Line{temple(112,v),temple(b,v)},r==1 ? Flowers : Hedge,1.4); } else d.fence(Line{temple(a,v),temple(b,v)},r==1 ? Flowers : Hedge,1.4); }
    for (const double s:{1.,-1.}) d.fence(Line{temple(81.4,s*14),temple(81.4,s*25)},Hedge,1.4);
    for (int i=0;i<34;++i) { const double u=84+std::fmod(i*17.3,52.), v=i%2 ? 18+std::fmod(i*7.7,27.) : -18-std::fmod(i*5.1,10.); if (v>22 && v<44 && u>95 && u<121) continue; const Spot q=temple(u,v); d.tree(q.e,q.n,.28f+.03f*float(i%5),5); }
    for (const auto& [u,v,a]:{std::array{134.,15.,.62},{128.,17.5,.7},{136.,-15.,.66},{129.,-17.,.58},{122.,-19.,.7},{90.,20.,.5},{88.,-19.,.55}}) { const Spot q=temple(u,v); d.tree(q.e,q.n,float(a),3); }      // pines by the gate
    for (const auto& [u,v,a]:{std::array{86.,30.,.8},{90.,42.,.9},{94.,46.,.8},{126.,30.,.9},{124.,44.,.85},{135.,36.,.8},{110.,46.,.75},{97.,-25.,.8},{106.,-22.,.75},{114.,-27.,.9},{88.,-26.,.8},{132.,-26.,.85},{60.,46.,.7},{72.,46.,.75},{-28.,-22.,.8},{-27.,34.,.85},{-29.,46.,.8},{28.,-28.,.5}}) { const Spot q=temple(u,v); d.tree(q.e,q.n,float(a),0); }
    for (int i=0;i<5;++i) for (const double v:{10.6,-10.6}) { const Spot q=temple(50+i*21.,v); d.lamp(q.e,q.n); }
    for (const double v:{27.,-24.}) for (int i=0;i<2;++i) { const Spot q=temple(28+i*17.,v); d.lamp(q.e,q.n); }
    for (const auto& [u,v,h]:{std::array{44.,20.,186.6},{44.,26.,186.6},{44.,-20.,6.6},{44.,-26.,6.6},{100.,22.,96.},{116.,22.,276.}}) { const Spot q=temple(u,v); d.thing(q.e,q.n,Bench,h,Japan); }
    for (int i=0;i<4;++i) { const Spot q=temple(52+i*3.1,-25.5); d.thing(q.e,q.n,Saloon,6.6,Japan,i%2 ? Color{210,210,206} : Color{40,42,46},i*37); }
    d.people(quad(26,47,-22,30)); d.people(quad(47,140,-8.5,8.5)); d.people(quad(47,76,12,40));
}
// ---- the tower: metres from its axis. The house of cars to the north-west and the ways stay those of the map.
inline constexpr Spot kTokyoTower[]={{-20,63},{-4,61},{71,13},{61,-3},{40,-34},{20,-57},{12,-68},{0,-62},{-22,-36},{-60,-22},{-66,-8},{-58,0},{-46,8},{-24,42}};
inline void tokyoTower(Dresser& d) {
    constexpr Color kSlab{150,148,143}, kDark{112,111,108}, kTurf{72,94,52};
    d.area(Line{std::begin(kTokyoTower),std::end(kTokyoTower)},kSlab,Slabs);
    for (int i=0;i<9;++i) { const double f=(i+.5)/9; d.band(Line{{-13+f*66,52-f*42},{-19+f*63,40-f*42}},.35,kDark,Slabs); }
    d.area(Line{{46,-6},{58,-3},{40,-33},{22,-54},{19,-50},{38,-24}},kDark,Slabs);
    for (const Spot q:{Spot{-13.8,55},{59.6,11.8},{-55.8,-10.6},{11.2,-57}}) d.disc(q,6.6,kTurf,Grass,20);
    for (int i=0;i<30;++i) { const double f=i/29.; d.thing(0+f*66,58.5-f*42.5,Bollard,0,Japan); if (i<18) d.thing(66-f*62,10-f*62,Bollard,0,Japan); }
    for (const auto& [e,n,h]:{std::array{14.,38.,34.},{26.,30.,34.},{38.,22.,34.},{50.,-8.,124.},{42.,-20.,124.}}) d.thing(e,n,Bench,h,Japan);
    for (const Spot q:std::initializer_list<Spot>{{2,46},{20,34},{40,20},{52,-2},{36,-28},{24,-46}}) d.lamp(q.e,q.n);
    for (const Spot q:std::initializer_list<Spot>{{8,49.5},{17,43.7},{26,38},{35,32.3},{44,26.5}}) d.tree(q.e,q.n,.45f,0);
    for (const Spot q:std::initializer_list<Spot>{{44,-6},{42,-14},{30,-32}}) { d.thing(q.e,q.n,Planter,34,Japan); }
    for (int i=0;i<3;++i) d.thing(56-i*9.4,-4-i*13.6,Saloon,214,Japan,{38,92,70},i*51);
    d.people(Line{{-8,50},{52,12},{46,2},{-14,42}}); d.people(Line{{48,-6},{54,-6},{26,-48},{20,-42}});
}
}
