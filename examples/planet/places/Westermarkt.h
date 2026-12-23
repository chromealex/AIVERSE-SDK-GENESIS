// Amsterdam: the Westermarkt round the Westerkerk (tools/landmarks/westerkerk.py) between Prinsengracht and Keizersgracht. How, Places.h tells. Outline and trees from
// the map; clinkers, stalls, bicycles and the pink triangles of the Homomonument by eye from photographs. Metres east and north of the middle of the church.
#pragma once
namespace genesis::town::places {
inline constexpr Spot kWestermarkt[]={{-40.5,-37},{-36,-42.5},{44,-47},{47,-15},{57,7},{55,9.5},{14,31},{11,31},{4,20},{-29,20},{-39,19},{-41,0}};
inline void westermarkt(Dresser& d) {
    constexpr Color kBrick{112,84,74}, kDark{90,73,66}, kStone{140,136,128}, kPink{150,108,98}, kKerb{150,146,138};
    d.area(Line{std::begin(kWestermarkt),std::end(kWestermarkt)},kBrick,Setts);
    d.area(Line{{-38,-15.5},{26.5,-19},{28,17},{5,18},{-28,19},{-37.5,19}},kDark,Setts);                                    // a darker border along the walls
    d.band(Line{{-39.5,-29.6},{44.5,-32.6}},4.2,kStone,Slabs); d.band(Line{{27.5,-20},{29.5,20}},.4,kKerb,Slabs); d.band(Line{{-38,-20.4},{27.5,-23.6}},.4,kKerb,Slabs);
    // The monument: three triangles of pink granite at the corners of a great one, joined by a line of the same stone.
    const auto triangle=[&](Spot m, double r, double turn) { Line t; for (int i=0;i<3;++i) t.push_back({m.e+r*std::cos(turn+i*2.0944),m.n+r*std::sin(turn+i*2.0944)}); d.area(t,kPink,Slabs); };
    d.band(Line{{36.5,-26.5},{42.5,8.5},{62.5,-11},{36.5,-26.5}},.45,kPink,Slabs); triangle({42.5,8.5},5.8,1.1); triangle({62.5,-11.5},4.6,0);
    for (const auto& [e,n,h]:{std::array{-23.4,-34.5,177.},{-5.6,-35.6,177.},{13.4,-36.4,177.}}) d.thing(e,n,Kiosk,h,Europe,{58,84,66});
    for (int i=0;i<7;++i) d.thing(-34+i*2.6,-17.6-i*.14,Rack,177,Europe); for (int i=0;i<16;++i) d.thing(-34.6+i*1.15,-17.7-i*.06,Bicycle,86+i*37%9,Europe,i%3 ? Color{40,42,44} : Color{120,40,36},i*23);
    for (int i=0;i<12;++i) d.thing(31.2+i*.1,-8+i*1.2,Bicycle,176+i*29%11,Europe,i%4 ? Color{36,38,42} : Color{52,86,120},i*41);
    for (const auto& [e,n,h]:{std::array{-14.,-25.6,177.},{4.,-26.4,177.},{34.,2.,268.},{39.,-6.,268.},{22.,24.6,152.}}) d.thing(e,n,Bench,h,Europe);
    for (const auto& [e,n]:{std::array{-16.,-25.7},{37.,-11.},{20.,25.6}}) d.thing(e,n,Bin,0,Europe);
    for (int i=0;i<20;++i) { const double f=i/19.; d.thing(-35+f*78,-41.6-f*4.3,Bollard,0,Europe); if (i<12) d.thing(17+f*2*18.5,29-f*2*9.6,Bollard,0,Europe); }
    for (const Spot q:std::initializer_list<Spot>{{-31,-23},{-10,-24.6},{12,-25.6},{31,-24.8},{33,8},{45,3},{24,23},{41,-36},{-36,-38}}) d.lamp(q.e,q.n);
    d.people(Line{{-37,-22},{27,-25},{42,-34},{42,-41},{-34,-38}}); d.people(Line{{30,-20},{43,-18},{50,4},{30,14}});
}
}
