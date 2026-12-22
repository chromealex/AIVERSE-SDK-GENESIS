// The travelling palace in Tver with its court and garden, and Cathedral Square, made by hand: how, Places.h tells.
// Laid after the plan of Overture Maps and photographs; what is by eye docs/landmarks.md names. The palace brings its fences, posts and outbuildings itself.
#pragma once
namespace genesis::town::places {
/// From the south-western corner of the square: north along the avenue, over the garden, back along the outbuildings, west along Sovetskaya.
inline constexpr Spot kTver[]={{-65.4,-67.5},{-65,-58},{-60.5,-29},{-48.8,40},{-36.4,112},{40,112},{66,108},{86,98},{74,66},{60,46},{44,9.5},{95.5,.5},{92.8,-18},{89.5,-20},{86.6,-29},{83.2,-47},{79.2,-53.2},{65,-114.8},{20,-104.8},{-46,-92.4},{-54.6,-88.2},{-57.5,-84.5},{-61.3,-78}};
inline void tver(Dresser& d) {
    constexpr Color kPave{146,142,136}, kBrown{108,97,91}, kPale{176,170,160}, kDrive{122,120,118}, kPath{150,128,112}, kTurf{84,98,60}, kSand{176,160,132}, kKerb{170,166,158}, kEarth{88,72,56};
    const auto closed=[](std::vector<Spot> l) { l.push_back(l.front()); return l; };
    d.area(Line{std::begin(kTver),std::end(kTver)},kPave,Slabs);
    // ---- Cathedral Square: grey stones, bands of pale ones, a carpet of brown fields before the western porch. u along the nave, v to the north.
    const auto nave=[](double u, double v) { return Spot{-2.2+u*.99158-v*.12948,-64.4+u*.12948+v*.99158}; };
    const auto field=[&](double u0, double u1, double v0, double v1) { return std::vector<Spot>{nave(u0,v0),nave(u1,v0),nave(u1,v1),nave(u0,v1)}; };
    for (int i=0;i<3;++i) for (int k=-1;k<2;++k) if (i || k) d.area(field(-31.5-i*9.,-24-i*9.,-3.4+k*8.4,3.4+k*8.4),kBrown,Slabs);
    for (const double v:{-21.,-29.5}) d.band(Line{nave(-46,v),nave(68,v-9)},.6,kPale,Slabs);
    for (int i=0;i<12;++i) d.band(Line{nave(-42+i*9.,-15.5),nave(-42+i*9.,-33.-i*.7)},.45,kPale,Slabs);
    d.people(field(-44,-24,-12,12)); d.people(field(-20,60,-34,-17));
    for (int i=0;i<11;++i) { const double f=i/10.; if (i!=5) d.thing(-46+f*108,-91.2-f*23.4,Bollard,0,Russia); }
    for (int i=0;i<6;++i) d.thing(-25+i*7.,-46.2,Bollard,0,Russia);
    for (const auto& [e,n,h]:{std::array{-52.,-80.,30.},{-56.,-62.,80.},{-20.,-92.,12.},{34.,-100.,12.},{46.,-84.,100.},{-26.,-86.,190.}}) d.thing(e,n,Bench,h,Russia);
    for (const Spot s:std::initializer_list<Spot>{{-50,-82},{32,-97},{-24,-48}}) d.thing(s.e,s.n,Bin,0,Russia);
    // The posts stand in the models; here is only their light.
    for (const Spot s:std::initializer_list<Spot>{{-16.8,-14},{-13.8,15},{11.5,17},{8.6,-12},{-15.5,-40},{9.5,-42},{-46,-37},{38.5,-47},{-6,52},{24,48.5},{-30.5,-77},{-28,-52},{-52,-74},{22,-82},{-4,-92},{40,-93}}) d.pool(s.e,s.n,11,90,170);
    // ---- the court: a drive round a lawn with low hedges, a carpet of paths
    const std::vector<Spot> lawn{{-11.6,-19.5},{-14.6,-14.5},{-15.6,-10},{-12.4,13},{-10.2,16.6},{-6.5,18},{8,16.6},{10.6,14.4},{11.4,11},{8.4,-19.5},{5,-21.5},{-8,-21.2}};
    d.area(Line{{-22,-24},{-19,10},{-16.5,18.5},{-12,23},{-7,24.8},{12,23.4},{18.5,19},{21,9},{19.8,-8},{15,-29},{0,-33},{-18,-31}},kDrive,Slabs);
    d.area(lawn,kTurf,Grass); d.band(closed(lawn),.28,kKerb,Slabs);
    d.band(Line{{-2.4,-21.4},{.6,17.2}},2.2,kPath,Slabs); d.band(Line{{-14,-2},{9.8,-3.6}},2.2,kPath,Slabs); d.disc({-1.1,-2.8},3.6,kPath,Slabs,28); d.disc({-1.1,-2.8},1.9,kEarth,Gravel,24);
    for (int i=0;i<10;++i) { const double a=i*.6283; d.thing(-1.1+1.4*std::cos(a),-2.8+1.4*std::sin(a),Flowers,a*57.3,Russia); }
    d.fence(Line{{-4,-20},{-9.6,-19.8},{-13.2,-14},{-14.2,-10},{-13.4,-4}},Hedge); d.fence(Line{{0,-20},{4.6,-20.2},{7.4,-18},{9,-6}},Hedge); d.fence(Line{{-12.9,1},{-11.2,12.4},{-6,16.6},{-1.6,16.2}},Hedge); d.fence(Line{{2.6,15.8},{7.6,15.2},{10,11},{9.3,0}},Hedge);
    for (const auto& [e,n,h]:{std::array{-20.2,-12.,97.},{-19.4,-5.,97.},{-18.,4.,97.},{19.6,-4.,277.},{20.6,3.,277.}}) d.thing(e,n,Bench,h,Russia);
    // ---- lawn and walk between the western wing and the avenue
    d.area(Line{{-54.6,-24},{-46,26},{-32.2,108},{-16,108},{-24.4,66},{-28.4,51},{-30.6,46},{-39.5,8},{-42,-14},{-47,-20}},kTurf,Grass);
    d.band(Line{{-45.5,-25},{-41.2,-12},{-39,8},{-29.4,47},{-26.8,64},{-18,104},{-17,111}},3.6,kPath,Slabs);
    d.row({-50.5,-10},{-35.8,78},14,.34f,5); d.row({-36,64},{-27,106},9,.5f,1);
    // ---- the garden behind the house: a terrace, a round lawn among paths, limes, shrubs, white shells of flowers
    d.area(Line{{-24.5,50.5},{-20.5,66},{-12,108},{40,111},{66,107},{85,97.5},{73.4,66},{59.4,47},{44.6,16},{43,40}},kTurf,Grass);
    d.area(Line{{-25.4,50.4},{42.6,42.8},{42.2,39.6},{-25,47.2}},kPave,Slabs); d.band(Line{{-23.5,53.4},{44,45.6},{48,28},{45.5,10}},5.4,kPath,Slabs);
    const std::vector<Spot> loop{{.3,53},{-1.7,57.1},{-3.3,71.5},{-1.7,82.6},{2.6,92.4},{8.8,99.6},{17,107}};
    d.band(loop,2.6,kPath,Slabs); d.band(Line{{23.1,110.3},{34.2,105.8},{45.7,99.6},{53.2,90.7},{64.3,72.8},{55.1,65.9},{48.9,59.1},{46.3,49.6}},2.6,kPath,Slabs); d.band(Line{{8.5,49},{21,83},{23,110}},4.2,kPath,Slabs); d.band(Line{{64.3,72.8},{72.8,79.3},{82,97}},2.6,kPath,Slabs); d.band(Line{{-2.8,74},{18,75.2},{61,75}},2.4,kPath,Slabs);
    d.disc({18,75.2},7.6,kPath,Slabs,32); d.disc({18,75.2},4.6,kTurf,Grass,28); d.disc({18,75.2},2.8,kEarth,Gravel,24); for (int i=0;i<16;++i) { const double a=i*.3927; d.thing(18+2.1*std::cos(a),75.2+2.1*std::sin(a),Flowers,a*57.3,Russia); } for (int i=0;i<8;++i) { const double a=i*.7854; d.thing(18+1.*std::cos(a),75.2+1.*std::sin(a),Flowers,a*57.3,Russia); }
    for (const double k:{1.,-1.}) for (int i=0;i<5;++i) { const double t=.12+i*.17, e=8.5+12.5*t+k*4.2, n=49+34*t-k*1.5; d.tree(e,n,.3f,5); }
    for (const Spot s:std::initializer_list<Spot>{{-17,60},{-12,72},{-14,84},{-6,92},{-8,103},{3,104},{30,98},{42,90},{52,80},{36,64},{66,84},{70,70},{62,60},{56,50},{54,32},{52,20},{50,104},{66,98}}) d.tree(s.e,s.n,.72f+.02f*float(int(s.e)%7),0);
    for (const Spot s:std::initializer_list<Spot>{{-20,58},{-10,64},{5,62},{30,56},{38,52},{4,86},{12,96},{34,84},{44,72},{28,70},{58,70},{50,40},{-13,95}}) d.tree(s.e,s.n,.4f,5);
    for (const Spot s:std::initializer_list<Spot>{{10,64},{27,88},{40,78}}) d.tree(s.e,s.n,.6f,2);
    for (const auto& [e,n,h]:{std::array{10.,71.,63.},{26.,79.,243.},{11.,80.,117.},{25.,70.,297.},{-1.,66.,95.},{47.,62.,310.}}) d.thing(e,n,Bench,h,Russia);
    for (const Spot s:std::initializer_list<Spot>{{-4.8,64},{-.5,96},{14.6,58},{25,96},{46,95},{60,80},{49.6,55}}) d.lamp(s.e,s.n);
}
}
