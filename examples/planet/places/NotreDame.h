// Notre-Dame with its square, the gardens and the walk along the Seine, Paris, made by hand: how, Places.h tells.
// Laid after the plan of Overture Maps and photographs of Open Images, without the huts of the works that began in 2019; docs/landmarks.md names what is by eye.
#pragma once
namespace genesis::town::places {
/// From the north-western corner of the square clockwise: along the hospital and the rue du Cloitre, the tip of the garden, back over the quay.
using Line=std::vector<Spot>;
inline constexpr Spot kNotreDame[]={{-152,93},{-80,60},{-57,55},{-46,52.5},{41,10.5},{92,-14.5},{146,-39},{153,-48},{152.5,-55},{121.5,-129},{85.3,-117.9},{65.7,-111.1},{-1.9,-84.8},{-15.2,-78.5},{-89.6,-36.4},{-108.5,-24.6},{-142,4.7},{-196.4,43.3},{-198.1,46.3},{-196,52.3},{-181.7,56.1},{-172,60.8},{-156.8,91.8}};
inline void notreDame(Dresser& d) {
    constexpr Color kPave{176,168,152}, kOld{150,140,124}, kPale{198,190,172}, kSand{196,178,146}, kSetts{128,122,112}, kKerb{170,164,150}, kTurf{92,104,66}, kEarth{96,78,56};
    // The axes of the cathedral: u along the nave to the east, v to the north; in the garden they start at the fountain.
    const auto from=[](Spot o) { return [o](double u, double v) { return Spot{o.e+u*.90944+v*.41582,o.n-u*.41582+v*.90944}; }; };
    const auto nave=from({0,0}), pool=from({107.8,-50.7});
    const auto box=[](const auto& f, double u0, double u1, double v0, double v1) { return std::vector<Spot>{f(u0,v0),f(u1,v0),f(u1,v1),f(u0,v1)}; };
    const auto closed=[](std::vector<Spot> l) { l.push_back(l.front()); return l; };
    // ---- the square before the front
    d.area(Line{std::begin(kNotreDame),std::end(kNotreDame)},kPave,Slabs);
    const std::vector<Spot> lawn{{-196,52.3},{-198,46.3},{-196.4,43.3},{-142,4.7},{-112.4,-16.8},{-108,-19},{-104.5,-16.9},{-98.3,-4.5},{-97.3,.7},{-98.6,4.5},{-100.1,4.7},{-106,2.3},{-114.4,.4},{-127.5,2.8},{-144.2,15.1},{-151.6,17.2},{-155.4,20.1},{-160.7,31.7},{-166.8,38.3},{-172.9,39.4},{-173.5,42.6},{-176.8,47.8},{-182.9,52.3},{-194.7,53.5}};
    d.area(Line{{-186,56},{-172,60},{-163,44},{-146,33},{-120,20},{-88,10},{-84,-10},{-104,-20},{-197,44}},kSand,Gravel);      // rolled sand along the trees
    // Streets and churches that stood here until the 18th and 19th centuries, drawn in other stones: the rue Neuve Notre-Dame runs at the middle door.
    for (const double v:{-3.6,3.6}) d.band(Line{nave(-68,v),nave(-172,v)},.5,kPale,Slabs);
    d.band(Line{nave(-68,0),nave(-172,0)},6.6,kOld,Cobbles);
    for (const auto& r:{box(nave,-128,-98,7,17),box(nave,-166,-140,9,21),box(nave,-120,-104,-19,-8)}) d.band(closed(r),.5,kPale,Slabs);
    d.disc(nave(-92,.9),.42,{120,112,98},Slabs,8); d.disc(nave(-92,.9),.13,{150,112,52},Marking,8);      // the point the roads of France are measured from
    for (int i=0;i<2;++i) {      // two clipped hedges round benches
        const std::vector<Spot> h=i ? std::vector<Spot>{{-143.7,38.9},{-141.4,43.5},{-131.4,38.7},{-133.6,34.1},{-130.4,32.5},{-126.5,40.6},{-143,48.5},{-146.8,40.4}} : std::vector<Spot>{{-163.5,48.3},{-161.3,52.9},{-151.3,48.1},{-153.5,43.5},{-150.3,41.9},{-146.3,50.1},{-162.8,57.9},{-166.6,49.8}};
        d.area(h,kEarth,Gravel); const auto mid=[&](int a, int b) { return Spot{(h[std::size_t(a)].e+h[std::size_t(b)].e)/2,(h[std::size_t(a)].n+h[std::size_t(b)].n)/2}; };
        const std::vector<Spot> line{mid(0,7),mid(1,6),mid(2,5),mid(3,4)}; for (const double o:{-.45,.45}) { auto l=line; for (auto& s:l) s.e+=o*.9, s.n+=o*.4; d.fence(l,Hedge); }
        for (const double t:{.3,.7}) d.thing(h[1].e+(h[2].e-h[1].e)*t+.8,h[1].n+(h[2].n-h[1].n)*t-1.6,BenchParis,24.57,France);
    }
    d.fence(Line{{-160,68},{-149,91}},Hedge); d.area(Line{{-158.6,65.8},{-147.2,89.5},{-150.1,90.9},{-161.3,67.1}},kTurf,Grass);
    d.area(lawn,kTurf,Grass); d.fence(Line{{-98.3,-4.5},{-97.3,.7},{-98.6,4.5},{-100.1,4.7},{-106,2.3},{-114.4,.4},{-127.5,2.8},{-144.2,15.1},{-151.6,17.2},{-155.4,20.1},{-160.7,31.7},{-166.8,38.3},{-172.9,39.4},{-173.5,42.6},{-176.8,47.8},{-182.9,52.3},{-194.7,53.5}},Railing);
    d.fence(Line{{-98.3,-4.5},{-104.5,-16.9},{-109,-20}},Railing);
    d.area(box([](double e, double n) { return Spot{e,n}; },-103.2,-92.8,4.6,12.4),kKerb,Slabs);      // under Charlemagne
    for (const Spot s:std::initializer_list<Spot>{{-104,-9},{-117,-7},{-128,-2},{-140,8.5},{-151,13},{-160,21},{-168,28},{-177,37},{-188,46}}) d.tree(s.e,s.n,.95f,0);
    for (const Spot s:std::initializer_list<Spot>{{-101,-3},{-111,-12},{-122,-1},{-134,4},{-146,9},{-157,17},{-163,30},{-171,35},{-181,42},{-190,49}}) d.tree(s.e,s.n,.45f,5);
    for (int i=0;i<13;++i) { const double f=i/12.; if (i%2) d.tree(-149+f*62,86.5-f*28.5,.62f,0); }
    for (const Spot s:std::initializer_list<Spot>{{-150,70},{-122,57},{-94,44},{-150,34},{-122,21},{-92,13},{-172,54},{-86,-6}}) d.lamp(s.e,s.n);
    for (int i=0;i<5;++i) d.thing(-114-i*11.,4.4+i*5.2,BenchParis,24,France);
    d.thing(-90,17,BinParis,0,France); d.thing(-131,14,BinParis,0,France); d.thing(-70,50,BinParis,0,France);
    // ---- between the river and the southern side: a walk under the wall of the church, the garden with the presbytery
    const std::vector<Spot> south{{-66.9,-7},{-75.1,-2.8},{-80.8,-14.6},{-88.6,-33},{-15,-75},{-1.9,-81},{52,-102},{52,-83},{57.4,-69.9},{47.9,-56.9},{30.1,-52.2},{19.8,-70.5},{0,-62.6},{-15.7,-53.6},{-17.8,-42.5},{-13.4,-33.1},{-39.6,-20.1}};
    d.area(south,kTurf,Grass);
    d.band(Line{{-73,2},{-7,-28.5},{-11,-43},{-8,-54},{2,-60}},5.2,kSetts,Cobbles); d.band(Line{{-89,-37.5},{-15,-79},{-2,-85},{65,-111},{120,-130}},4.6,kPave,Slabs);
    d.area(Line{{-60.5,-9},{-39,-19},{-39.5,-36},{-58,-28},{-63,-21}},kSand,Gravel);
    d.fence(Line{{-88.5,-33},{-75.3,-3.2},{-67,-7.2},{-14,-31.8},{-18,-42},{-15.5,-54}},Railing); d.fence(Line{{-86,-35.6},{-15,-75.8},{-2,-81.6},{50,-101.5}},Railing);
    { auto& h=d.house({{{-43.4,-32},{-59.2,-25.2},{-51.6,-15.7},{-49.6,-14},{-47.4,-15.6},{-41.2,-20.9}}},10.2,{186,174,148},{78,84,92}); h.rings.assign(1,d.ring({{-46.6,-31.4},{-59.3,-25.4},{-53,-14.8},{-41,-20.4}})); h.roof=Hipped; h.floors=2; h.counted=true; h.stuff=Stone; h.front=Classical; h.use=House; h.top={96,102,110}; }
    for (const Spot s:std::initializer_list<Spot>{{-71,-13},{-79,-27},{-66,-37},{-52,-42},{-37,-48},{-30,-39},{-24,-61},{-5,-74},{12,-79},{27,-86},{44,-90},{38,-66},{48,-75}}) d.tree(s.e,s.n,.7f,0);
    for (const Spot s:std::initializer_list<Spot>{{-69,-20},{-60,-35},{-45,-40},{-33,-28},{-22,-37},{-32,-54},{5,-73},{33,-75},{42,-82},{31,-58}}) d.tree(s.e,s.n,.4f,5);
    for (const Spot s:std::initializer_list<Spot>{{-62,1},{-40,-9},{-19,-18.6},{-16.5,-48},{-60,-49},{-20,-72},{20,-90.5}}) d.lamp(s.e,s.n);
    // ---- the garden of John XXIII behind the choir
    d.area(Line{{41,9},{92,-15.5},{146,-40},{152,-49},{151,-55.5},{120.6,-128},{85.3,-116},{52,-103},{52,-83},{57.4,-69.9},{47.9,-56.9},{30.1,-52.2},{36,-44},{50,-42},{60,-32},{64,-18},{60,-4},{50,4}},kSand,Gravel);
    const auto flowers=[&](const std::vector<Spot>& bed) {      // grass in a frame of flowers and low hoops
        d.area(bed,kTurf,Grass); Spot m{0,0}; for (const auto& s:bed) m.e+=s.e/double(bed.size()), m.n+=s.n/double(bed.size());
        const auto shrink=[&](double k) { auto r=bed; for (auto& s:r) { const double e=s.e-m.e, n=s.n-m.n, l=std::hypot(e,n); s.e-=e/l*k; s.n-=n/l*k; } r.push_back(r.front()); return r; };
        const auto r=shrink(1.5); d.band(r,1.7,kEarth,Gravel); for (const double o:{1.,2.}) d.fence(shrink(o),Flowers,1);
        auto edge=bed; edge.push_back(edge.front()); d.fence(edge,Hoops); };
    flowers(box(pool,-37,-9.5,-9,-1.6)); flowers(box(pool,-37,-9.5,1.6,9)); flowers(box(pool,9.5,24,-9,-1.6)); flowers(box(pool,9.5,24,1.6,9));
    d.area(box(pool,-33,28,-46,-19),kTurf,Grass); d.disc(pool(1.5,-31.5),8.2,kSand,Gravel,24); d.band(Line{pool(1.5,-31.5),pool(1.5,-15)},3.2,kSand,Gravel); d.fence(Line{pool(-.4,-19),pool(-33,-19),pool(-33,-46),pool(28,-46),pool(28,-19),pool(3.4,-19)},Hoops);
    for (const double v:{12.5,17.5}) for (int i=0;i<12;++i) if (const double u=-39+i*5.6; u>-36 || v<15) d.tree(pool(u,v).e,pool(u,v).n,.55f,0);      // limes in rows, clipped
    for (const double v:{-13.,-17.2}) for (int i=0;i<12;++i) if (const double u=-39+i*5.6; std::fabs(u-1.5)>3) d.tree(pool(u,v).e,pool(u,v).n,.55f,0);
    for (const double v:{-41.,-34.,-24.}) for (const double u:{-28.,-19.,-10.,12.,21.}) d.tree(pool(u,v).e,pool(u,v).n,v<-30 ? .8f : .62f,0);
    d.row(pool(-34,-51),pool(30,-51),8,.8f,0); d.row({72,-9},{84,-14},5,.7f,1);
    const std::vector<Spot> strip{{139.3,-84.1},{151.5,-55.7},{152.3,-49.4},{145.8,-49.5},{147.2,-53.1},{134.7,-79.3}}; d.area(strip,kTurf,Grass); d.row({148,-55},{138,-80},4,.42f,5); d.fence(Line{{144.9,-49.8},{146.6,-53.1},{134.1,-79.4}},Hedge);
    const std::vector<Spot> north{{66,-3},{88.5,-13.6},{84.5,-19},{69,-12}}; d.area(north,kTurf,Grass); for (const Spot s:std::initializer_list<Spot>{{72,-6},{80,-12}}) d.tree(s.e,s.n,.45f,5);
    for (int i=0;i<9;++i) { const double u=-36+i*7.2; if (std::fabs(u)<7) continue; const auto a=pool(u,10.7), b=pool(u+2,-10.7); d.thing(a.e,a.n,BenchParis,24.57,France); d.thing(b.e,b.n,BenchParis,24.57,France); }
    for (const double u:{-33.,-12.,12.,27.}) for (const double v:{-10.8,10.8}) { const auto s=pool(u+4,v); d.lamp(s.e,s.n); }
    for (const Spot s:std::initializer_list<Spot>{pool(-9,-10.7),pool(9,10.7),pool(-34,11)}) d.thing(s.e,s.n,BinParis,0,France);
    // The high railing on a stone kerb, with its gates.
    d.fence(Line{{64,-1.4},{88.4,-13.2}},RailingHigh); d.fence(Line{{95,-16.2},{140.8,-37}},RailingHigh); d.fence(Line{{145.6,-39.8},{151,-46},{152,-54.5},{124,-121}},RailingHigh);
    // ---- the walk above the river: planes, benches that look at the water
    for (int i=0;i<13;++i) { const Spot a=i<6 ? Spot{-80+i*13.,-39.6-i*7.35} : Spot{-2+(i-6)*17.,-81.8-(i-6)*6.55}; if (i%2) d.thing(a.e+1,a.n-1.1,BenchParis,i<6 ? 30 : 21,France); }
}
}
