// Lagos: the ring round the National Arts Theatre (tools/landmarks/lagos.py). How, Places.h tells. The ways are those of the map; aprons, palms, lawns and lamps by eye after
// photographs. Metres east and north of the middle of the theatre.
#pragma once
namespace genesis::town::places {
inline constexpr Spot kLagos[]={{118.0,0.0},{115.7,23.0},{109.0,45.2},{98.1,65.6},{83.4,83.4},{65.6,98.1},{45.2,109.0},{23.0,115.7},{0.0,118.0},{-23.0,115.7},{-45.2,109.0},{-65.6,98.1},{-83.4,83.4},{-98.1,65.6},{-109.0,45.2},{-115.7,23.0},{-118.0,0.0},{-115.7,-23.0},{-109.0,-45.2},{-98.1,-65.6},{-83.4,-83.4},{-65.6,-98.1},{-45.2,-109.0},{-23.0,-115.7},{-0.0,-118.0},{23.0,-115.7},{45.2,-109.0},{65.6,-98.1},{83.4,-83.4},{98.1,-65.6},{109.0,-45.2},{115.7,-23.0}};
inline void lagos(Dresser& d) {
    constexpr Color kSlab{150,146,138}, kPale{168,164,156}, kTurf{84,108,56}, kEarth{128,104,80};
    const auto at=[](double r, double bearing) { const double a=bearing*planet::kPi/180; return Spot{r*std::sin(a),r*std::cos(a)}; };
    d.disc({0,0},116,kTurf,Grass,64); d.disc({0,0},95,kSlab,Slabs,64);
    // The four courts between the wings, each with bands of pale slabs before its doors; the four flights of stairs come down on an apron.
    for (const double b:{64.4,153.,243.,333.}) for (int i=0;i<5;++i) { std::vector<Spot> l; for (int k=-4;k<=4;++k) l.push_back(at(66+i*6.,b+k*4.6)); d.band(l,.7,kPale,Slabs); }
    for (const double b:{20.8,111.,201.,293.}) { const Spot m=at(107,b), t=at(1,b+90); d.area(Line{{m.e-t.e*17-m.e*.1,m.n-t.n*17-m.n*.1},{m.e+t.e*17-m.e*.1,m.n+t.n*17-m.n*.1},{m.e+t.e*15+m.e*.09,m.n+t.n*15+m.n*.09},{m.e-t.e*15+m.e*.09,m.n-t.n*15+m.n*.09}},kSlab,Slabs); }
    std::vector<Spot> ring; for (int i=0;i<=72;++i) ring.push_back(at(97,i*5.)); d.band(ring,5.4,{92,91,90},Asphalt); std::vector<Spot> kerb; for (int i=0;i<=72;++i) kerb.push_back(at(100.2,i*5.)); d.band(kerb,.35,kPale,Slabs);
    for (int i=0;i<40;++i) { const double b=i*9.; bool stair=false; for (const double s:{20.8,111.,201.,293.}) stair|=std::fabs(std::remainder(b-s,360.))<12; if (stair) continue; const Spot q=at(105,b); d.tree(q.e,q.n,.62f+.03f*float(i%6),4); }      // palms round the ring
    for (int i=0;i<30;++i) { const double b=i*12.+4; const Spot q=at(135+(i*37)%32,b); if (std::fabs(std::remainder(b-153,360.))<14 || std::fabs(std::remainder(b-333,360.))<14) continue; d.tree(q.e,q.n,.7f+.05f*float(i%5),i%4==1 ? 4 : 0); }
    for (const double b:{64.4,153.,243.,333.}) { for (const double k:{-15.,15.}) { const Spot q=at(84,b+k*.9); d.disc(q,3.,kEarth,Gravel,16); for (int i=0;i<6;++i) d.thing(q.e+1.8*std::cos(i*1.047),q.n+1.8*std::sin(i*1.047),Flowers,i*60,Africa); d.tree(q.e,q.n,.5f,4); }
        for (const double k:{-9.,0.,9.}) { const Spot q=at(80,b+k); d.lamp(q.e,q.n); } for (const double k:{-6.,6.}) { const Spot q=at(74,b+k); d.thing(q.e,q.n,Bench,b,Africa); }
        d.people(Line{at(66,b-16),at(66,b),at(66,b+16),at(91,b+14),at(91,b),at(91,b-14)}); }
    for (int i=0;i<24;++i) { const Spot q=at(102.4,i*15.+6); d.lamp(q.e,q.n); }
}
}
