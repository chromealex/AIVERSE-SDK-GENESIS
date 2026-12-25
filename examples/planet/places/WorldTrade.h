// The World Trade Center in New York: the memorial with its two pools and oaks, the square of the station, the pit of the last tower. How, Places.h tells.
// The trees are those of the map, each oak where it stands; the stones between them by eye after photographs. The pools, the museum, the vents and the
// station are models (tools/landmarks/wtcpool.py, wtcmuseum.py, oculus.py). Metres east and north of One World Trade Center.
#pragma once
namespace genesis::town::places {
/// From the north-western corner of the memorial east along Fulton Street, south along Greenwich Street, back along Liberty and West Street.
inline constexpr Spot kMemorial[]={{-59,-23},{91,-107.5},{79,-152},{66,-207},{41,-301},{33,-299},{-8,-268},{-46,-240},{-86,-214},{-78,-160},{-68,-90}};
inline void memorial(Dresser& d) {
    constexpr Color kStone{136,136,133}, kPale{160,159,154}, kDark{112,113,112}, kTurf{74,98,52}, kIvy{52,72,44};
    d.area(Line{std::begin(kMemorial),std::end(kMemorial)},kStone,Slabs);
    // Rows run from west to east along the sides of the pools: u to the east, v to the north, from the middle between the pools.
    const auto at=[](double u, double v) { return Spot{5.2+u*.87715+v*.48022,-157.5-u*.48022+v*.87715}; };
    const auto strip=[&](double u0, double u1, double v0, double v1, Color c, Look l) { d.area(Line{at(u0,v0),at(u1,v0),at(u1,v1),at(u0,v1)},c,l); };
    for (int i=0;i<13;++i) { const double v=-30+i*5.; if (std::fabs(v)<26) strip(-72,-3,v,v+1.2,kPale,Slabs); }                 // between the pools
    for (int i=0;i<10;++i) { strip(-78,-30,40+i*6.2,41.3+i*6.2,kPale,Slabs); strip(-86,-30,-102+i*6.2,-100.7+i*6.2,kPale,Slabs); strip(30,68,38+i*6.4,39.3+i*6.4,kPale,Slabs); strip(30,54,-100+i*6.4,-98.7+i*6.4,kPale,Slabs); }
    for (int i=0;i<6;++i) strip(-52+i%2*4,-16-i%3*5,-19+i*6.2,-16.2+i*6.2,kTurf,Grass);                                          // the glade
    for (int i=0;i<9;++i) { strip(-66+i%3*3,-40+i%2*5,43+i*6.2,45+i*6.2,kIvy,Grass); strip(-72+i%3*4,-40+i%2*4,-99+i*6.2,-97+i*6.2,kIvy,Grass); strip(38+i%2*3,60-i%3*4,41+i*6.4,43+i*6.4,kIvy,Grass); strip(37,50-i%2*3,-97+i*6.4,-95+i*6.4,kIvy,Grass); }
    for (const double v:{70.4,-70.4}) { const double u=-.05; for (const double k:{33.,30.}) { const Color c=k>32 ? kPale : kDark; d.area(Line{at(u-k,v-k),at(u+k,v-k),at(u+k,v+k),at(u-k,v+k)},c,Slabs); } }   // the walk round each pool
    d.people(Line{at(-74,-38),at(-2,-38),at(6,-14),at(-4,22),at(-2,38),at(-74,38)}); d.people(Line{at(-62,40),at(-32,40),at(-32,118),at(-62,118)}); d.people(Line{at(-70,-104),at(-32,-104),at(-32,-40),at(-70,-40)}); d.people(Line{at(32,42),at(60,42),at(60,104),at(32,104)}); d.people(Line{at(32,-102),at(48,-102),at(48,-42),at(32,-42)});
    for (const auto& [u,v,h]:{std::array{-20.,-8.,28.},{-34.,4.,208.},{-44.,-14.,28.},{-26.,16.,208.},{-50.,60.,118.},{-50.,84.,298.},{46.,60.,118.},{46.,84.,298.},{-56.,-60.,118.},{-56.,-84.,298.},{42.,-64.,118.},{42.,-88.,298.}}) { const Spot s=at(u,v); d.thing(s.e,s.n,Bench,h,America); }
    for (int i=0;i<34;++i) { const double f=i/33.; d.thing(89+f*(40-89),-110+f*(-296+110),Bollard,0,America); d.thing(-57+f*(88+57),-25.5+f*(-106+25.5),Bollard,0,America); }
    for (const double v:{70.4,-70.4}) for (int k=0;k<4;++k) for (int i=-1;i<2;++i) { const double t=i*19., a=36; const Spot s=k==0 ? at(t,v+a) : k==1 ? at(a,v+t) : k==2 ? at(t,v-a) : at(-a,v+t); d.lamp(s.e,s.n); }
}
/// The square round the station.
inline constexpr Spot kStation[]={{109,-111},{222,-165},{205,-203},{172,-190},{96,-166}};
inline void station(Dresser& d) {
    constexpr Color kStone{152,152,149}, kPale{172,171,167}; d.area(Line{std::begin(kStation),std::end(kStation)},kStone,Slabs); d.people(Line{std::begin(kStation),std::end(kStation)});
    for (int i=0;i<9;++i) { const double f=(i+.5)/9; d.band(Line{{109+f*113,-111-f*54},{96+f*109,-166-f*37}},.5,kPale,Slabs); }
    for (int i=0;i<20;++i) { const double f=i/19.; d.thing(112+f*106,-114-f*50.7,Bollard,0,America); }
}
/// The pit of the last tower: broken ground on July 9, 2026.
inline constexpr Spot kPit[]={{122,-40},{136,-37},{243,-91},{222,-154},{111,-103}};
inline void pit(Dresser& d) {
    constexpr Color kEarth{126,112,94}, kSlab{140,138,132}; d.area(Line{std::begin(kPit),std::end(kPit)},kEarth,Gravel); d.area(Line{{146,-60},{212,-92},{203,-124},{132,-94}},kSlab,Slabs); d.area(Line{{160,-74},{194,-90},{188,-108},{152,-93}},{98,96,92},Slabs);
    d.fence(Line{{122,-40},{136,-37},{243,-91},{222,-154},{111,-103},{122,-40}},RailingHigh);
    for (const auto& [e,n,h]:{std::array{135.,-60.,60.},{140.,-52.,60.},{216.,-100.,150.},{206.,-136.,240.}}) d.thing(e,n,Lorry,h,America,{196,150,40}); for (int i=0;i<4;++i) d.thing(126+i*6.,-88-i*2.8,Dumpster,24,America);
    for (int i=0;i<4;++i) d.house({{{214-i*7.,-118-i*3.6},{220-i*7.,-121-i*3.1},{217-i*7.,-127-i*3.1},{211-i*7.,-124-i*3.6}}},2.9,i%2 ? Color{178,60,44} : Color{58,92,130},{150,150,150}).use=Shed;
}
}
