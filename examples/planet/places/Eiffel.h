// The Eiffel Tower with the Champ de Mars, the Seine and the Trocadero, Paris: what lies and grows on the ground. The lie of the land is in Relief.h, the tower,
// the bridge, walls, basins and sculptures are models (tools/landmarks, docs/landmarks.md). Positions of lawns, paths, trees, benches and lamps are those of the
// open map (EiffelMap.h); widths of paths, colours and the pattern of the terrace are after photographs.
#pragma once
#include "EiffelMap.h"
namespace genesis::town::places {
/// From the axes of Relief.h to metres east and north.
constexpr Spot onAxis(double a, double b) { constexpr double s=.716911, c=-.697165; return {a*s-b*c,a*c+b*s}; }
inline constexpr Spot kChampWest[]={onAxis(-100,-131),onAxis(322,-131),onAxis(322,131),onAxis(-100,131)};
inline constexpr Spot kChampEast[]={onAxis(377,-131),onAxis(815,-131),onAxis(815,-78),onAxis(853,-78),onAxis(853,78),onAxis(815,78),onAxis(815,131),onAxis(377,131)};
inline constexpr Spot kRueff[]={onAxis(332,-22),onAxis(340,-34),onAxis(348,-37),onAxis(356,-34),onAxis(363,-22),onAxis(363,22),onAxis(356,34),onAxis(348,37),onAxis(340,34),onAxis(332,22)};
inline constexpr Spot kTrocadero[]={onAxis(-691,-57),onAxis(-600,-57),onAxis(-600,-70.5),onAxis(-392,-70.5),onAxis(-384,-34),onAxis(-377,-14),onAxis(-377,14),onAxis(-384,34),onAxis(-392,70.5),onAxis(-600,70.5),onAxis(-600,57),onAxis(-691,57)};
inline constexpr Spot kIena[]={onAxis(-324.5,-19),onAxis(-169.5,-19),onAxis(-169.5,19),onAxis(-324.5,19)};
inline constexpr Spot kSeine[]={onAxis(-352,-430),onAxis(-90,-430),onAxis(-140,430),onAxis(-352,430)};

namespace champ {
inline constexpr int kBenchThing=13, kBinThing=14;      // BenchParis, BinParis of Street.h, which comes later
inline constexpr Color kGrass{100,114,62}, kRough{92,106,60}, kSand{206,192,164}, kPath{190,176,150}, kStone{186,178,162}, kTar{128,125,119}, kPond{40,60,52};
inline Spot spot(std::int16_t e, std::int16_t n) { return {e*.1,n*.1}; }
inline bool in(const Spot* o, std::size_t count, Spot p) { bool q=false; for (std::size_t i=0,j=count-1;i<count;j=i++) if ((o[i].n>p.n)!=(o[j].n>p.n) && p.e<(o[j].e-o[i].e)*(p.n-o[i].n)/(o[j].n-o[i].n)+o[i].e) q=!q; return q; }
inline double a(Spot p) { return p.e*.716911-p.n*.697165; }
inline double b(Spot p) { return p.e*.697165+p.n*.716911; }
inline void box(Dresser& d, double a0, double a1, double b0, double b1, Color c, Look l) { d.area({onAxis(a0,b0),onAxis(a1,b0),onAxis(a1,b1),onAxis(a0,b1)},c,l); }
inline void both(Dresser& d, double a0, double a1, double b0, double b1, Color c, Look l) { box(d,a0,a1,b0,b1,c,l); box(d,a0,a1,-b1,-b0,c,l); }
/// Everything the map knows inside an outline: lawns, paths, trees, benches, lamps.
template <std::size_t N> void lay(Dresser& d, const Spot (&o)[N], Color ground) {
    const auto here=[&](Spot p) { return in(o,N,p); }; d.area(std::vector<Spot>(o,o+N),ground,Gravel);
    const auto areas=[&](bool water) { for (std::size_t i=0;i<std::size(map::kAreas);) { const int kind=map::kAreas[i++], rings=map::kAreas[i++]; std::vector<std::vector<Spot>> r; for (int k=0;k<rings;++k) { auto& q=r.emplace_back(); for (int n=map::kAreas[i++];n>0;--n,i+=2) q.push_back(spot(map::kAreas[i],map::kAreas[i+1])); }
        if ((kind==3)!=water || !here(r[0][0])) continue; if (kind==3) { d.area(r,kPond,Water_); continue; }
        const bool formal=std::fabs(b(r[0][0]))<20 && a(r[0][0])>0; d.area(r,kind==0 ? (formal ? kGrass : kRough) : kind==1 ? kRough : kind==2 ? Color{150,96,88} : kind==4 ? Color{172,120,84} : Color{160,104,70},kind<3 ? Grass : Gravel); } };
    areas(false);
    for (std::size_t i=0;i<std::size(map::kWays);) { const int broad=map::kWays[i++]; std::vector<Spot> l; for (int n=map::kWays[i++];n>0;--n,i+=2) l.push_back(spot(map::kWays[i],map::kWays[i+1])); if (here(l[l.size()/2]) && !(a(l[0])<0 && std::fabs(b(l[0]))<58)) { const Spot m=l[l.size()/2]; const bool walk=broad && a(m)>76 && std::fabs(b(m))<42; d.band(l,broad ? 7 : 2.8,walk ? kSand : broad ? kTar : kPath,broad && !walk ? Asphalt : Gravel); } }      // along the lawns one walks on sand
    areas(true);
    for (std::size_t i=0;i+1<std::size(map::kTrees);i+=2) { Spot p=spot(map::kTrees[i],map::kTrees[i+1]); if (!here(p)) continue; const double u=a(p), v=std::fabs(b(p)); const bool pool=u<-400 && v<18; if (pool) p=onAxis(u,b(p)>0 ? 17.2 : -17.2); const auto h=mix(std::uint32_t(map::kTrees[i]*7919+map::kTrees[i+1]));
        const bool row=u>75 && (v<42 || v>110) && v>22, troc=u<-380; d.tree(p.e,p.n,pool ? .12f : row ? .50f+.06f*chance(h) : troc ? .44f+.1f*chance(h) : u<75 ? .55f+.4f*chance(h) : .42f+.4f*chance(h),row || pool ? 6 : troc ? 7 : chance(h^77u)<.05f ? 3 : 0); }
    for (std::size_t i=0;i+1<std::size(map::kShrubs);i+=2) { const Spot p=spot(map::kShrubs[i],map::kShrubs[i+1]); if (here(p)) d.tree(p.e,p.n,.4f,5); }
    for (std::size_t i=0;i+2<std::size(map::kBenches);i+=3) { const Spot p=spot(map::kBenches[i],map::kBenches[i+1]); if (here(p)) d.thing(p.e,p.n,kBenchThing,map::kBenches[i+2],1); }
    for (std::size_t i=0;i+1<std::size(map::kBins);i+=2) { const Spot p=spot(map::kBins[i],map::kBins[i+1]); if (here(p)) d.thing(p.e,p.n,kBinThing,0,1); }
    for (std::size_t i=0;i+1<std::size(map::kLamps);i+=2) { const Spot p=spot(map::kLamps[i],map::kLamps[i+1]); if (here(p)) d.lamp(p.e,p.n); }
}
struct Hut { float a, b, along, across, high; bool green; };
inline constexpr Hut kHuts[]={{240,-36.5f,6,3.6f,3.2f,true},{240,35.7f,6,4,3.2f,true},{117.3f,-94.4f,6.4f,6.6f,4,true},{480,85.6f,17,11,5,true},{539,-90.2f,5,5,3.2f,true},{540.7f,100.5f,5.2f,5.2f,3.5f,true},{617.2f,62.8f,3.2f,6,3,true},{617.2f,87.4f,3,6,3,true},
    {646.8f,75,15.8f,15.4f,6,false},{582.7f,95.3f,3.4f,4.6f,3.2f,true},{456.7f,-36.6f,5.9f,3.2f,3.2f,true},{457.2f,35.7f,5.7f,3.2f,3.2f,true},{539,108,6,5.2f,3.5f,true},{319,-45.4f,3.4f,3.8f,3.2f,true},{503,-40.3f,2.6f,2.5f,3,true},{23.6f,-120.6f,8,7,3.6f,true},{-77.4f,98.3f,13,9,4.4f,false},{-51.4f,85,6,9,4.2f,false},{-78.4f,-11.4f,7,19.6f,4,false}};
inline void huts(Dresser& d, double from, double to) { for (const auto& h:kHuts) if (h.a>from && h.a<to) { const double x=h.along*.5, y=h.across*.5; auto& q=d.house({{onAxis(h.a-x,h.b-y),onAxis(h.a+x,h.b-y),onAxis(h.a+x,h.b+y),onAxis(h.a-x,h.b+y)}},h.high,h.green ? Color{52,74,58} : Color{196,186,164},h.green ? Color{70,84,72} : Color{120,122,120}); q.use=Shed; q.roof=Hipped; q.stuff=Wood; } }
}
/// From the quay past the tower to the Place Jacques-Rueff.
inline void champWest(Dresser& d) {
    using namespace champ; lay(d,kChampWest,kSand);
    // The court between the legs and round the ponds: pale stone, darker strips from pillar to pillar.
    std::vector<Spot> o; for (const auto& p:{Spot{-64,-64},Spot{-38,-64},Spot{-30,-50},Spot{-14,-42},Spot{14,-42},Spot{30,-50},Spot{38,-64},Spot{64,-64},Spot{64,-38},Spot{50,-30},Spot{42,-14},Spot{42,14},Spot{50,30},Spot{64,38},Spot{64,64},Spot{38,64},Spot{30,50},Spot{14,42},Spot{-14,42},Spot{-30,50},Spot{-38,64},Spot{-64,64},Spot{-64,38},Spot{-50,30},Spot{-42,14},Spot{-42,-14},Spot{-50,-30},Spot{-64,-38}}) o.push_back(onAxis(p.e,p.n)); d.area(o,kStone,Slabs);
    box(d,-96,-42,-20,20,kStone,Slabs); box(d,42,66,-24,24,kStone,Slabs); for (const double s:{-1.,1.}) { box(d,-62,62,s*19-.6,s*19+.6,{140,134,124},Slabs); box(d,s*19-.6,s*19+.6,-41,41,{140,134,124},Slabs); }
    box(d,66,76,-131,131,kTar,Asphalt); huts(d,-100,322);
}
inline void rueff(Dresser& d) {
    using namespace champ; d.area(std::vector<Spot>(kRueff,kRueff+std::size(kRueff)),kSand,Gravel); std::vector<Spot> o, i; for (int k=0;k<40;++k) { const double t=k*planet::kPi/20; o.push_back(onAxis(347.5+12.5*std::cos(t),33*std::sin(t))); i.push_back(onAxis(347.5+6*std::cos(t),23*std::sin(t))); }
    d.area(o,kGrass,Grass); d.area(i,{196,182,156},Gravel); for (const double s:{-1.,1.}) d.disc(onAxis(347.5,s*12),4.6,{150,96,88},Grass);
}
inline void champEast(Dresser& d) {
    using namespace champ; lay(d,kChampEast,kSand); box(d,728,842,-18.8,18.8,kGrass,Grass); both(d,728,842,30,60,kRough,Grass); huts(d,377,853); box(d,843,852,-77,77,kStone,Slabs);
    for (const double s:{-1.,1.}) for (const double v:{26.8,35.5}) d.row(onAxis(792,s*v),onAxis(840,s*v),8.2,.5f,6);
}
inline void trocadero(Dresser& d) {
    using namespace champ; constexpr Color pale{216,205,184}, dark{126,108,90}, warm{196,176,146}; lay(d,kTrocadero,kRough);
    d.area(std::vector<Spot>(kTrocadero,kTrocadero+std::size(kTrocadero)),kRough,Grass);
    // The terrace: pale marble with frames of darker stone.
    box(d,-691,-585,-57,57,pale,Slabs); for (double u=-676;u<-594;u+=11.6) for (int k=-1;k<=1;++k) { const double m=k*13., r=5.1; box(d,u-r+5.8,u+r+5.8,m-r-.6,m+r+.6,dark,Slabs); box(d,u-r+6.7,u+r+4.9,m-r+.3,m+r-.3,pale,Slabs); box(d,u-r+8.4,u+r+3.2,m-r+2,m+r-2,warm,Slabs); box(d,u-r+9,u+r+2.6,m-r+2.6,m+r-2.6,pale,Slabs); }
    both(d,-599,-572.4,42.4,55.6,pale,Slabs); box(d,-585,-572.4,-43,43,pale,Slabs); for (const double s:{-1.,1.}) box(d,-585,-572.4,s*11-.4,s*11+.4,dark,Slabs);
    // Paths and drives.
    box(d,-572.4,-543.6,-3.5,3.5,kSand,Gravel); box(d,-558,-549,-34,34,kTar,Asphalt); both(d,-558,-385,33.6,42.6,kTar,Asphalt); both(d,-570,-402,47.2,51.2,kPath,Gravel); both(d,-580,-405,55.6,57.8,kPath,Gravel); both(d,-582,-392,70,73.5,kPath,Gravel); for (const double u:{-552.7,-523.2,-493.,-463.7,-433.4,-406.7}) both(d,u-1.3,u+1.3,56,72,kPath,Gravel); for (const double u:{-522.7,-433.6}) both(d,u-1.5,u+1.5,42,56,kSand,Slabs);
    // The six trapezes of lawn stay as the map has them; the platform of the cannons and the basins.
    box(d,-539,-517.2,-30.4,30.4,kSand,Gravel); box(d,-539,-523.7,-12,12,pale,Slabs); both(d,-531.6,-519,11.2,23.8,pale,Slabs); 
    box(d,-517.2,-392,-30.6,30.6,kGrass,Grass); box(d,-519,-503,-31,31,pale,Slabs); box(d,-513,-504.4,-29.8,29.8,{44,82,92},Water_);
    std::vector<Spot> rim, pool, arc; const auto bow=[&](std::vector<Spot>& o, double half, double end, double deep, double from) { o.push_back(onAxis(from,half)); o.push_back(onAxis(from,-half)); for (int k=0;k<=16;++k) { const double t=-planet::kPi/2+k*planet::kPi/16; o.push_back(onAxis(end+deep*std::cos(t),half*std::sin(t))); } };
    bow(arc,22,-414,20.5,-414); d.area(arc,pale,Slabs); arc.clear(); bow(arc,20.6,-414,19.2,-414); d.area(arc,{44,82,92},Water_); bow(rim,14,-414,14,-523.7); d.area(rim,pale,Slabs); bow(pool,12.1,-414,12.1,-523.4); d.area(pool,{44,82,92},Water_);
    both(d,-396,-385,24,33,kStone,Slabs); for (const double s:{-1.,1.}) d.disc(onAxis(-389,s*51),5.5,kStone,Slabs); d.disc(onAxis(-379,-45),7,kTar,Asphalt);      // where the map is silent a tree of the wild wood would stand
    // The lanterns of varsovie.py.
    const auto glow=[&](double u, double v) { for (const double k:{-v,v}) { const Spot p=onAxis(u,k); d.pool(p.e,p.n,19,95,205); } };
    for (double u=-545;u<-390;u+=19) glow(u,32.9); for (double u=-684;u<-592;u+=13) glow(u,34); for (double u=-560;u<-400;u+=22) glow(u,50.5);
}
inline void iena(Dresser&) {}
/// Water from quay to quay, setts on the low quays.
inline void seine(Dresser& d) {
    using namespace champ; std::vector<Spot> water, right, left; constexpr double reach=427;
    for (double v=-reach;v<=reach;v+=12.5) { water.push_back(onAxis(lie::along(lie::kRightEdge,v)-.2,v)); right.push_back(onAxis(lie::along(lie::kRightWall,v)-.3,v)); left.push_back(onAxis(lie::along(lie::kLeftEdge,v)-.1,v)); }
    for (double v=reach;v>=-reach;v-=12.5) { water.push_back(onAxis(lie::along(lie::kLeftEdge,v)+.2,v)); right.push_back(onAxis(lie::along(lie::kRightEdge,v)+.1,v)); left.push_back(onAxis(lie::along(lie::kLeftWall,v)+.3,v)); }
    d.area(water,{58,74,62},Water_); d.area(right,{128,125,118},Cobbles); d.area(left,{134,131,124},Cobbles);
}
}
