#pragma once
// The rooms inside the rusty machine of the small folk (CrawlerForm.h draws the hull, CrawlerInside.h what stands in the rooms, CrawlerRooms.h lights them), as numbers alone:
// where the rooms lie, the doors between them, what is solid, the lamps, the way of the camera from room to room. Everything stays inside the hull.
// What lies where follows the known cutaways of such a machine: hold, workshop and gears below, the loading hall open to the nose, the furnace under its crusher and the
// reactor over them, cabins above the hall, the bridge with the driver's seat in the nose. Metres: x along the nose, z up from the ground.
#include "HamletKit.h"
#include <span>

namespace genesis::world::hamlet::rooms {

enum Room { kHold, kHall, kShop, kGears, kFurnace, kReactor, kCabins, kBridge, kRooms };
struct Box { V lo, hi; };
/// The hull they lie in, in numbers (the scheme after the cutaway): flat sides to the hinge of the ramp at x 8, before it cheeks that draw in to the leading face.
/// low, roof: heights of its lower and upper edge at x; half: half its width; nose: x of the leading face over the point where the opening ends.
struct Hull {
    static constexpr double kStern=-18.5, kHinge=8, kBelly=3.7, kPointX=16.6, kPointZ=15.1, kTip=18.5, kTipZ=21, kSide=7;
    static constexpr double stern() { return kStern; } static constexpr double tip() { return kTip; }
    static double door(double z) { return kHinge+(z-kBelly)*(kPointX-kHinge)/(kPointZ-kBelly); }
    static double sill(double x) { return kBelly+(x-kHinge)*(kPointZ-kBelly)/(kPointX-kHinge); }
    static double nose(double z) { return kPointX+(z-kPointZ)*(kTip-kPointX)/(kTipZ-kPointZ); }
    static double front(double z) { return z<kPointZ ? door(z) : nose(z); }
    static double low(double x) { return x<kHinge ? kBelly : x<kPointX ? sill(x) : kPointZ+(x-kPointX)*(kTipZ-kPointZ)/(kTip-kPointX); }
    static double roof(double x) { return x<-11.5 ? 18.5 : x<1.3 ? 18.4+.3*(x+11.5)/12.8 : x<kHinge ? 18.7+1.6*(x-1.3)/6.7 : 20.3+.7*(x-kHinge)/10.5; }
    static double half(double x, double z) { return x<kHinge ? kSide : std::max(kSide-.5581*(x-kHinge),kSide-.3814*(x-kHinge)+.2923*(z-20.3)); }
};
inline constexpr double kDoorFoot=Hull::kHinge, kDoorZ=Hull::kBelly, kDeck0=3.95, kTop0=7.55, kDeck1=8.1, kTop1=15.85, kDeck2=16.05, kTop2=18.25, kDeck3=16.05, kTop3=19.15, kGallery=12.1, kSeat=17.55;
inline double doorAt(double z) { return Hull::door(z); }
/// Before the hinge hold and hall draw in with the cheeks: half their width at x. The hall ends in a bulkhead over the upper edge of the opening.
inline double narrow(double x) { return x<kDoorFoot ? 6. : 6-.5581*(x-kDoorFoot); }
inline constexpr double kBulkhead=15.6;

inline constexpr Box kBox[kRooms]{
    {{-6.8,-6.0,kDeck0},{8.0,6.0,kTop0}}, {{-4.8,-6.0,kDeck1},{8.0,6.0,kTop1}}, {{-12.6,-6.0,kDeck0},{-7.2,6.0,kTop0}}, {{-17.9,-6.0,kDeck0},{-13.0,6.0,kTop0}},
    {{-12.2,-6.0,kDeck1},{-5.2,6.0,kTop1}}, {{-17.9,-5.8,kDeck1},{-12.6,5.8,14.9}}, {{-4.2,-5.4,kDeck2},{1.1,5.4,kTop2}}, {{3.9,-4.5,kDeck3},{12.2,4.5,kTop3}} };
/// The ladder from the hall up to cabins and bridge; the driver's seat in the nose.
inline constexpr Box kShaft{{1.5,4.0,kDeck1},{3.1,5.5,kTop2}}, kPassage{{1.5,3.0,kDeck3},{4.3,5.5,kTop2}}, kCab{{11.5,-2.5,kSeat},{16.9,2.5,20.0}};
/// Openings between them: each reaches a little into both rooms.
struct Door { Room a, b; Box box; };
inline constexpr std::array<Door,9> kDoors{{ {kHold,kShop,{{-7.6,1.2,kDeck0},{-6.4,3.4,6.35}}}, {kShop,kGears,{{-13.4,-3.4,kDeck0},{-12.2,-1.6,6.25}}}, {kHall,kFurnace,{{-5.6,-3.6,kDeck1},{-4.4,3.9,13.9}}},
    {kFurnace,kReactor,{{-13.0,-4.4,kDeck1},{-11.8,-2.2,10.7}}}, {kHold,kHall,{{-4.1,-1.3,7.1},{-1.7,1.5,8.6}}}, {kHold,kHall,{{-4.6,-5.85,7.1},{-1.6,-4.5,8.6}}}, {kHall,kFurnace,{{-5.6,-5.95,kGallery},{-4.4,-4.75,14.3}}},
    {kCabins,kBridge,{{.7,3.05,kDeck2},{1.9,4.4,18.0}}}, {kBridge,kBridge,{{3.5,3.05,kDeck3},{4.5,4.4,18.1}}} }};

/// Steps from the hold to the hall: so many, from the first x to the last, along the starboard wall.
inline constexpr int kSteps=13; inline constexpr double kStairFrom=-1.2, kStairTo=-4.5, kStairLeft=-5.85, kStairRight=-4.55;
inline constexpr double kDrumY=-2.7, kDrumZ=10.1, kDrumR=1.05, kTubeX=-6.0, kTubeY=-2.9, kTubeR=.62;
inline constexpr V kFurnaceAt{-9.0,.3,kDeck1}, kCoreAt{-15.5,0,kDeck1};

/// What stands in the rooms and is not to be passed through.
inline const std::vector<Box>& solids() {
    static const std::vector<Box> all=[] {
        std::vector<Box> s; const auto add=[&](double x0, double x1, double y0, double y1, double z0, double z1) { s.push_back({{x0,y0,z0},{x1,y1,z1}}); };
        for (int i=0;i<kSteps;++i) { const double x0=kStairFrom+(kStairTo-kStairFrom)*(i+1)/kSteps, x1=kStairFrom+(kStairTo-kStairFrom)*i/kSteps; add(x0,x1,kStairLeft,kStairRight,kDeck0,kDeck0+(kDeck1-kDeck0)*(i+.5)/kSteps); }
        add(kTubeX-kTubeR,kTubeX+kTubeR,kTubeY-kTubeR,kTubeY+kTubeR,kDeck0,13.4);
        // hold: heaps in the corners, the ranks of machines for sale
        add(-6.8,-4.7,3.9,6,kDeck0,5.6); add(-6.8,-6.0,-5.9,-4.0,kDeck0,5.2); add(-4.3,-.9,3.1,5.6,kDeck0,5.35); add(-4.6,-.9,-4.1,-2.5,kDeck0,5.3);
        // hall: the two drums, the belt, crates, the gallery
        for (double x:{-3.9}) { add(x,x+5.6,kDrumY-kDrumR,kDrumY+kDrumR,kDeck1,kDrumZ+kDrumR); } add(-4.8,1.4,2.0,3.4,kDeck1,10.9); add(-4.8,3.4,-6,-4.8,kGallery-.25,kGallery); add(.4,3.2,-5.9,-4.4,kDeck1,9.6);
        // workshop: benches, the table
        add(-12.6,-7.3,5.0,6,kDeck0,5.0); add(-12.2,-7.2,-6,-5.0,kDeck0,5.0); add(-11.0,-8.7,.2,1.7,kDeck0,4.95); add(-12.6,-11.7,-.9,4.7,kDeck0,6.4);
        // gears
        add(-17.2,-14.0,-1.1,1.3,kDeck0,7.4); add(-17.6,-13.6,2.6,5.6,kDeck0,6.2); add(-17.9,-15.4,-6,-4.2,kDeck0,6.4);
        // furnace, its crusher, the catwalk
        add(kFurnaceAt.x-1.9,kFurnaceAt.x+1.9,kFurnaceAt.y-1.9,kFurnaceAt.y+1.9,kDeck1,15.8); add(-7.1,-5.5,1.6,4.6,kDeck1,8.9); add(-12.2,-5.2,-6,-4.8,kGallery-.25,kGallery); add(-12.2,-10.4,3.4,6,kDeck1,10.6);
        // reactor: the core, the vessels, the desk
        add(kCoreAt.x-1.3,kCoreAt.x+1.3,-1.3,1.3,kDeck1,14.9); for (int e:{-1,1}) add(-17.9,-13.6,e>0 ? 3.6 : -5.8,e>0 ? 5.8 : -4.6,kDeck1,12.2); add(-13.5,-12.7,-.9,2.6,kDeck1,9.3);
        // cabins: bunks on both sides, the table
        add(-4.2,.4,-5.4,-3.6,kDeck2,kTop2); add(-4.2,-.6,3.6,5.4,kDeck2,kTop2); add(-2.4,-.9,-.6,.6,kDeck2,17.4);
        // front of the hold and of the hall
        add(1.0,4.4,3.1,5.6,kDeck0,5.35); add(.8,4.4,-4.4,-2.9,kDeck0,5.3); add(4.6,6.2,-5.7,-4.3,kDeck1,9.6); add(4.4,6.2,3.8,5.8,kDeck1,9.3);
        // bridge: desks along the walls, the table with the map, the look-out's stand, the step to the driver's seat
        add(4.5,11.5,-4.5,-3.5,kDeck3,kDeck3+1); add(5.9,11.5,3.5,4.5,kDeck3,kDeck3+1); add(6.3,8.1,-.7,.7,kDeck3,kDeck3+.8); add(9.5,10.5,-.5,.5,kDeck3,kDeck3+1.8); add(12.2,17.4,-2.7,2.7,kDeck3,kSeat); add(14.9,15.7,-.4,.4,kSeat,kSeat+.8); add(16.3,17.2,-1.6,1.6,kSeat,kSeat+.85);
        return s; }();
    return all;
}
inline double push(double v, double lo, double hi) { return hi<lo ? (lo+hi)/2 : std::clamp(v,lo,hi); }
inline V into(const Box& b, V p, double r) { return {push(p.x,b.lo.x+r,b.hi.x-r),push(p.y,b.lo.y+r,b.hi.y-r),push(p.z,b.lo.z+r,b.hi.z-r)}; }
inline double far2(V a, V b) { const V d=a-b; return dot(d,d); }
template<class F> void airy(const F& f) { for (const auto& b:kBox) f(b); f(kShaft); f(kPassage); f(kCab); for (std::size_t i=0;i<kDoors.size();++i) { Box b=kDoors[i].box; const bool up=i==4 || i==5; (up ? b.lo.z : b.lo.x)-=.3; (up ? b.hi.z : b.hi.x)+=.3; f(b); }      // a little further in, for one who has some room round him 
    for (double x=9;x<17;x+=1) { const double q=std::min(x,kBulkhead), y=narrow(q); f(Box{{7,-y,kDeck1},{q,y,kTop1}}); if (x<11.5) f(Box{{7,-y,kDeck0},{std::min(x,10.9),y,kTop0}}); }
}

/// The hull with its margin r; what lies before the leaning door is open air. Profile: struct with low(x), roof(x), half(x,z), stern(), door(z), nose(z), kPointZ, as Hull above.
template<class Hull> bool within(const Hull& h, V p, double r) {
    if (p.x<h.stern()-r || p.x>h.tip()+r || p.z<kDoorZ-r || p.z>h.roof(std::clamp(p.x,h.stern()+1e-3,h.tip()-1e-3))+r) return false;
    if (std::fabs(p.y)>h.half(p.x,p.z)+r) return false; return p.z<h.kPointZ ? p.x<h.door(p.z) : p.x<h.nose(p.z)+r;
}
/// Where a point may stand that has the room r round it: itself, or the nearest place that is free. Outside the hull the point stays where it is.
template<class Hull> V pass(const Hull& h, V p, double r) {
    bool in=false; airy([&](const Box& b) { in|=p.x>=b.lo.x+r-1e-9 && p.x<=b.hi.x-r+1e-9 && p.y>=b.lo.y+r-1e-9 && p.y<=b.hi.y-r+1e-9 && p.z>=b.lo.z+r-1e-9 && p.z<=b.hi.z-r+1e-9; });
    if (!in) {
        if (!within(h,p,r)) return p;
        V best=p; double least=1e300; const auto take=[&](V q) { if (const double d=far2(p,q); d<least) { least=d; best=q; } }; airy([&](const Box& b) { take(into(b,p,r)); });
        // Out through the hull: the ways that lead there at once.
        const double y=h.half(p.x,p.z)+r+1e-3; take({p.x,p.y<0 ? -y : y,p.z}); take({p.x,p.y,h.roof(std::clamp(p.x,h.stern()+1e-3,h.tip()-1e-3))+r+1e-3}); take({h.stern()-r-1e-3,p.y,p.z}); if (p.z<h.kPointZ) take({doorAt(p.z)+1e-3,p.y,p.z}); if (p.x<kDoorFoot || p.z>=h.kPointZ) take({p.x,p.y,h.low(p.x)-r-1e-3}); p=best;
    }
    for (int again=0;again<3;++again) { bool met=false;
        for (const auto& b:solids()) { if (p.x<=b.lo.x-r || p.x>=b.hi.x+r || p.y<=b.lo.y-r || p.y>=b.hi.y+r || p.z<=b.lo.z-r || p.z>=b.hi.z+r) continue;
            const double w[6]{p.x-b.lo.x+r,b.hi.x+r-p.x,p.y-b.lo.y+r,b.hi.y+r-p.y,p.z-b.lo.z+r,b.hi.z+r-p.z}; int k=-1; double least=1e300;
            for (int i=0;i<6;++i) { V q=p; (i<2 ? q.x : i<4 ? q.y : q.z)+=(i&1 ? 1 : -1)*(w[i]+1e-6); bool free=false; airy([&](const Box& a) { free|=q.x>=a.lo.x+r-1e-6 && q.x<=a.hi.x-r+1e-6 && q.y>=a.lo.y+r-1e-6 && q.y<=a.hi.y-r+1e-6 && q.z>=a.lo.z+r-1e-6 && q.z<=a.hi.z-r+1e-6; }); if ((free || !within(h,q,r)) && w[i]<least) { least=w[i]; k=i; } }
            if (k<0) continue; (k<2 ? p.x : k<4 ? p.y : p.z)+=(k&1 ? 1 : -1)*(w[k]+1e-6); met=true; }
        if (!met) break; }
    return p;
}
/// Metres along d to the first wall, below zero: none within `far`.
template<class Hull> double hit(const Hull& h, V o, V d, double far) {
    const auto shut=[&](V p) { return far2(pass(h,p,.02),p)>1e-10; }; if (shut(o)) return -1; double was=0;
    for (double t=.06;t<far+.06;t+=std::max(.06,t*.012)) { const double u=std::min(t,far); if (shut(o+d*u)) { double a=was, b=u; for (int i=0;i<10;++i) { const double m=(a+b)/2; (shut(o+d*m) ? b : a)=m; } return a>1e-3 ? a : -1; } was=u; }
    return -1;
}

// ----- lamps -----------------------------------------------------------------------------------------------------------------------------------------------------
/// The first four of a room throw shadows, in a cone; the others are small lights that fill. power: light on a white wall a metre away. beam: its way is seen in the dust.
struct Lamp { V at, to; double wide=60, power=1; Colour hue=kWarm; double beam=0; };
struct Lit { Colour round; std::vector<Lamp> lamps; };      // round: what the walls give back to each other
inline const std::array<Lit,kRooms>& light() {
    static const std::array<Lit,kRooms> all=[] {
        std::array<Lit,kRooms> l; const Colour warm{1,.62,.30}, pale{1,.86,.66}, fire{1,.36,.09}, cold{.55,.80,1}, green{.45,1,.62}, red{1,.16,.06}; const V down{0,0,-1};
        l[kHold]={{.030,.021,.014},{{{-2.9,.1,12.2},{.02,0,-1},22,70,pale,.34},{{-2.6,3.7,7.2},{-.1,.12,-1},66,7.5,warm,.10},{{-3.0,-3.0,7.2},{.1,.1,-1},66,7.0,warm,.10},{{3.6,.3,7.2},{-.05,0,-1},70,8.5,warm,.10},{{-6.5,2.3,6.9},{1,0,-.2},0,.35,red},{{2.4,5.8,6.6},{0,-1,-.3},0,.8,warm},{{-5.8,1.0,7.0},{0,0,-1},0,.9,warm},{{-5.9,-5.2,7.0},{0,0,-1},0,.5,warm}}};
        l[kHall]={{.026,.020,.015},{{{-1.2,3.4,15.3},{.05,-.15,-1},52,26,pale,.24},{{-2.6,-3.9,15.2},{.05,.2,-1},54,20,warm,.18},{{6.6,.7,15.4},{.06,0,-1},56,38,pale,.24},{{-4.2,.6,10.6},{1,.05,.05},58,6,fire,.10},{{-1.5,-5.4,11.6},{0,0,-1},0,1.2,warm},{{2.4,4.8,10.4},{0,0,-1},0,.8,warm},{{1.0,-.2,8.6},{0,0,1},0,.3,warm}}};
        l[kShop]={{.034,.026,.018},{{{-9.8,.9,7.0},{0,0,-1},58,6.5,pale,.14},{{-9.4,5.0,7.2},{0,.25,-1},62,3.2,warm,.08},{{-9.9,-4.6,7.2},{0,-.25,-1},62,3.2,warm,.08},{{-7.9,-1.5,7.2},{0,0,-1},60,2.0,warm,.05},{{-11.4,2.0,5.6},{1,0,0},0,.28,green},{{-9.2,.2,5.3},{0,0,1},0,.25,cold}}};
        l[kGears]={{.020,.016,.012},{{{-15.2,-2.4,7.2},{-.1,.55,-1},64,4.2,warm,.12},{{-14.2,4.2,7.2},{-.3,-.1,-1},62,2.6,warm,.09},{{-16.8,-3.6,7.1},{.3,.3,-1},60,2.2,red,.06},{{-13.6,-5.2,7.1},{0,.2,-1},60,1.6,warm,.05}}};
        l[kFurnace]={{.034,.017,.009},{{{-6.9,.3,9.6},{1,0,-.12},66,15,fire,.16},{{-9.0,.3,12.6},{0,.0,1},64,10,fire,.20},{{-6.2,-3.9,15.2},{-.2,.2,-1},52,14,warm,.16},{{-11.6,4.8,15.0},{.25,-.2,-1},54,10,warm,.12},{{-6.3,3.0,9.4},{0,0,1},0,3.0,fire},{{-11.5,-2.0,9.5},{0,0,1},0,.6,red},{{-7.0,-5.4,11.7},{0,0,-1},0,.9,warm}}};
        l[kReactor]={{.017,.021,.026},{{{-13.6,0,11.8},{-1,0,-.2},62,6,cold,.10},{{-14.2,-3.4,14.4},{.1,.1,-1},56,8,pale,.14},{{-13.8,3.2,14.4},{0,.1,-1},56,6,pale,.12},{{-17.2,0,14.4},{.2,0,-1},56,5,cold,.10},{{-15.5,-1.9,10.6},{0,0,1},0,2.2,cold},{{-15.5,1.9,10.6},{0,0,1},0,2.2,cold},{{-13.0,.9,9.7},{0,0,1},0,.30,green}}};
        l[kCabins]={{.040,.026,.014},{{{-1.6,0,kTop2-.25},{0,0,-1},66,2.4,warm,.05},{{.5,-1.5,kTop2-.25},{0,-.3,-1},62,1.4,warm,.04},{{-3.7,1.6,kTop2-.25},{.2,.3,-1},62,1.4,warm,.04},{{.3,2.7,kTop2-.3},{-.4,.2,-1},60,1.0,warm,.03}}};
        l[kBridge]={{.020,.020,.020},{{{7.2,0,18.75},{0,0,-1},58,7,warm,.10},{{10.5,-2.6,18.75},{0,-.35,-1},58,4,pale,.07},{{10.3,2.6,18.75},{0,.35,-1},58,4,pale,.07},{{16.4,0,20.0},{-.8,0,-.7},64,4,cold,.05},{{15.9,0,kSeat+1.2},{0,0,1},0,.35,warm},{{8.1,-3.6,17.55},{0,0,1},0,.5,green},{{8.3,3.6,17.55},{0,0,1},0,.5,warm},{{2.3,4.8,17.9},{0,0,-1},0,.8,warm}}};
        return l; }();
    return all;
}

// ----- the way of the camera -------------------------------------------------------------------------------------------------------------------------------------
/// Names of the places one can ask for; the page has them in the same order (ROOMS in world.js).
enum Stop { kAtHold, kAtHall, kAtShop, kAtGears, kAtFurnace, kAtReactor, kAtCabins, kAtBridge, kAtSeat, kOutside, kStops };
struct Node { V at, look; int next[4]; int stop=-1; Room room=kHold; };
inline constexpr std::array<Node,25> kNodes{{
    {{-1.9,.4,5.7},{-5.4,2.6,5.0},{24,22,9,-1},kAtHold,kHold},                      // 0 hold
    {{22.0,.3,5.4},{4,0,8.4},{24,-1,-1,-1},kOutside},                               // 1 over the ramp
    {{8.6,.6,10.2},{-6,-.4,10.4},{24,3,23,-1},kAtHall,kHall},                        // 2 the edge of the hall
    {{-1.6,.4,10.2},{-7,.2,10.3},{2,4,22,23},-1,kHall},                           // 3
    {{-5.0,-.6,10.4},{-9,.3,10.3},{3,5,-1,-1},-1,kFurnace},                       // 4 through the wide opening
    {{-6.5,-1.92,10.2},{-9.6,.9,10.4},{4,6,-1,-1},kAtFurnace,kFurnace},            // 5
    {{-10.6,-3.4,9.7},{-13,-3.3,9.6},{5,7,-1,-1},-1,kFurnace},                    // 6
    {{-12.5,-3.3,9.7},{-15,-2,10},{6,8,-1,-1},-1,kReactor},                       // 7
    {{-13.3,-2.6,10.4},{-16,.6,10.8},{7,-1,-1,-1},kAtReactor,kReactor},           // 8
    {{-5.9,2.3,5.5},{-9,2.3,5.4},{0,10,-1,-1},-1,kHold},                          // 9
    {{-7.9,2.4,5.6},{-10.4,.3,5.0},{9,11,-1,-1},-1,kShop},                        // 10
    {{-8.0,-1.2,5.9},{-10.4,1.6,4.9},{10,12,-1,-1},kAtShop,kShop},                // 11
    {{-11.6,-2.5,5.6},{-14,-2.5,5.4},{11,13,-1,-1},-1,kShop},                     // 12
    {{-13.5,-2.6,5.8},{-15.8,.4,5.6},{12,-1,-1,-1},kAtGears,kGears},              // 13
    {{2.3,4.75,10.4},{2.2,4.7,15},{23,15,-1,-1},-1,kHall},                         // 14 foot of the ladder
    {{2.3,4.5,17.1},{-1,3.4,17.0},{14,16,18,-1},-1,kCabins},                      // 15
    {{.6,3.75,17.15},{-2.4,-1.4,16.8},{15,17,-1,-1},-1,kCabins},                  // 16
    {{.6,2.4,17.2},{-2.6,-2.4,16.8},{16,-1,-1,-1},kAtCabins,kCabins},             // 17
    {{3.2,3.75,17.2},{6,3.4,17.2},{15,19,-1,-1},-1,kBridge},                      // 18
    {{4.9,3.7,17.55},{9.4,-1.5,17.45},{18,20,-1,-1},-1,kBridge},                  // 19
    {{4.9,2.2,18.0},{12.0,-1.0,17.7},{19,21,-1,-1},kAtBridge,kBridge},            // 20
    {{14.0,1.2,18.95},{17.8,-.4,18.9},{20,-1,-1,-1},kAtSeat,kBridge},                    // 21
    {{-2.6,.15,7.8},{-3,.2,12},{0,3,-1,-1},-1,kHold},                             // 22 the hatch from hold to hall
    {{2.5,1.5,10.4},{2.3,4.7,12},{2,3,14,-1},-1,kHall},                           // 23 round the end of the belt
    {{14.6,2.8,6.8},{4,0,8},{0,1,2,-1},-1,kHold} }};                              // 24 beside the claw of the crane
inline int nodeOf(int stop) { for (std::size_t i=0;i<kNodes.size();++i) if (kNodes[i].stop==stop) return int(i); return 0; }
/// The nodes between two of them, both with them: the shortest way.
inline std::vector<int> way(int from, int to) {
    constexpr std::size_t n=kNodes.size(); std::array<double,n> far; far.fill(1e300); std::array<int,n> by; by.fill(-1); std::array<bool,n> done{}; far[std::size_t(from)]=0; by[std::size_t(from)]=from;
    for (;;) { int k=-1; for (std::size_t i=0;i<n;++i) if (!done[i] && by[i]>=0 && (k<0 || far[i]<far[std::size_t(k)])) k=int(i); if (k<0 || k==to) break; done[std::size_t(k)]=true; for (int q:kNodes[std::size_t(k)].next) if (q>=0) if (const double d=far[std::size_t(k)]+std::sqrt(far2(kNodes[std::size_t(k)].at,kNodes[std::size_t(q)].at)); d<far[std::size_t(q)]) { far[std::size_t(q)]=d; by[std::size_t(q)]=k; } }
    std::vector<int> out; if (by[std::size_t(to)]<0) return out; for (int k=to;;k=by[std::size_t(k)]) { out.push_back(k); if (k==from) break; } std::reverse(out.begin(),out.end()); return out;
}
/// The room a point lies in, -1: none.
inline int roomAt(V p) { for (int i=0;i<kRooms;++i) { const auto& b=kBox[i]; if (p.x>=b.lo.x-.3 && p.x<=b.hi.x+.3 && std::fabs(p.y)<=b.hi.y+.3 && p.z>=b.lo.z-.3 && p.z<=b.hi.z+.3) return i; } if (p.x>kDoorFoot && std::fabs(p.y)<narrow(p.x)+.3) { if (p.z<kTop1 && p.x<doorAt(p.z)) return p.z<7.8 ? kHold : kHall; if (p.x>11 && p.z>kDeck3 && p.z<Hull::roof(std::min(p.x,Hull::kTip)) && p.x<Hull::nose(p.z)) return kBridge; } if (p.x>11 && p.x<17.6 && std::fabs(p.y)<2.8 && p.z>kSeat-.3 && p.z<20.8) return kBridge; if (p.x>1.2 && p.x<4.5 && p.y>2.8 && p.y<5.8 && p.z>kTop1-.3 && p.z<kTop2+.3) return kBridge; return -1; }

/// What a camera at p has below it: a deck, the driver's floor, the lowered ramp. False: none, there it is over the open ground. `into`: how far below a floor one is still put on it.
inline bool floor(V p, double& z, double into=.3) {
    bool any=false; double best=-1e9; const auto on=[&](double h) { if (p.z>h-into && h>best) { best=h; any=true; } };
    const double y=std::fabs(p.y); if (p.x>=kDoorFoot && p.x<21.8 && y<7-(p.x-kDoorFoot)*.35) on(kDoorZ-(p.x-kDoorFoot)*.2677);
    if (roomAt(p)>=0) {
        const auto in=[&](const Box& b) { return p.x>b.lo.x-.3 && p.x<b.hi.x+.3 && p.y>b.lo.y-.3 && p.y<b.hi.y+.3; }; bool open=false; for (int i=4;i<6;++i) { const auto& b=kDoors[std::size_t(i)].box; open|=p.x>b.lo.x && p.x<b.hi.x && p.y>b.lo.y && p.y<b.hi.y; }
        for (int i=0;i<kRooms;++i) if (in(kBox[i]) && !(open && i==kHall)) on(kBox[i].lo.z);
        if (p.x>=kDoorFoot && y<narrow(p.x)) { if (p.x<11) on(kDeck0); on(kDeck1); } if (in(kPassage) && !in(kShaft)) on(kDeck3); if (in(kCab)) on(kSeat);
    }
    z=best; return any;
}

/// The ride through the rooms: along the nodes, round the corners, slowly at both ends; the eyes go ahead and end at what the place is known for.
///   Tour t; t.start(eye, gaze, kAtShop); each frame: t.step(dt); t.eye(), t.gaze(); t.on() is false when it has arrived.
class Tour {
public:
    bool on() const { return on_; }
    int stop() const { return stop_; } int goal() const { return goal_; } double speed() const { return speed_; }
    void leave() { on_=false; speed_=0; }
    static int nearest(V p) {      // the node one gets to without a wall between, else the nearest one of the same room
        int best=1; double least=1e300; for (std::size_t i=0;i<kNodes.size();++i) { const V d=kNodes[i].at-p; const double l=std::sqrt(dot(d,d)); const bool free=l<.1 || hit(Hull{},p,d*(1/l),l)<0; if (l+(free ? 0 : 60)<least) { least=l+(free ? 0 : 60); best=int(i); } } return best;
    }
    void start(V eye, V gaze, int stop) {
        const int to=nodeOf(stop), from=nearest(eye); auto n=way(from,to); goal_=stop; line_={eye}; if (n.size()>1) { const V d=kNodes[std::size_t(n[1])].at-eye; const double l=std::sqrt(dot(d,d)); if (l<.1 || hit(Hull{},eye,d*(1/l),l)<0) n.erase(n.begin()); }
        for (int k:n) line_.push_back(kNodes[std::size_t(k)].at); run_={0}; for (std::size_t i=1;i<line_.size();++i) { const V d=line_[i]-line_[i-1]; run_.push_back(run_.back()+std::sqrt(dot(d,d))); }
        eye_=eye; gaze_=unit(gaze); last_=kNodes[std::size_t(to)].look; gone_=0; speed_=0; turn_=0; rest_=0; on_=true;
    }
    void step(double dt) {
        if (!on_) return; dt=std::min(dt,.1); const double all=run_.back(), left=all-gone_, out=at(gone_).x>kDoorFoot+2 ? 5.5 : 3; const double most=std::min({out,std::sqrt(2*1.3*left)+.02,speed_+1.6*dt}); speed_=std::max(0.,most); gone_=std::min(all,gone_+speed_*dt);
        // The mean of a piece of the way before and after: no corners; at both ends the piece gets short.
        const double w=std::min({1.1,gone_,all-gone_}); V e{0,0,0}; for (int i=0;i<9;++i) e=e+at(gone_+w*(i-4)/4.)*(1/9.); eye_=e;
        const V ahead=at(std::min(all,gone_+3.2))-e, end=last_-e; const double l=std::sqrt(dot(ahead,ahead)), k=std::clamp(1-(left-.5)/4.,0.,1.), s=k*k*(3-2*k); V want=unit(end); if (l>.3) { const V a=unit({ahead.x,ahead.y,ahead.z*.6}); const V m=a*(1-s)+want*s; if (dot(m,m)>.02) want=unit(m); }
        // Nobody turns faster than seventy degrees a second, and the turn itself begins and ends gently.
        const double off=std::acos(std::clamp(dot(gaze_,want),-1.,1.)); turn_=std::min({turn_+2.2*dt,1.22,off*2.6}); if (off>1e-4) { V side=want-gaze_*dot(want,gaze_); side=dot(side,side)>1e-8 ? unit(side) : unit(cross(gaze_,{0,0,1})); const double a=std::min(off,turn_*dt); gaze_=unit(gaze_*std::cos(a)+side*std::sin(a)); }
        for (std::size_t i=0;i<kNodes.size();++i) if (kNodes[i].stop>=0 && far2(kNodes[i].at,e)<2.5) stop_=kNodes[i].stop;
        if (left<1e-3) { rest_+=dt; speed_=0; if (off<.004 || rest_>6) { on_=false; stop_=goal_; } }
    }
    V eye() const { return eye_; } V gaze() const { return gaze_; }
    double length() const { return run_.back(); }
private:
    V at(double s) const { s=std::clamp(s,0.,run_.back()); std::size_t i=1; while (i+1<run_.size() && run_[i]<s) ++i; if (run_.size()<2) return line_[0]; const double l=run_[i]-run_[i-1]; return l>0 ? line_[i-1]+(line_[i]-line_[i-1])*((s-run_[i-1])/l) : line_[i]; }
    std::vector<V> line_{V{0,0,0}}; std::vector<double> run_{0}; V eye_{}, gaze_{1,0,0}, last_{}; double gone_=0, speed_=0, turn_=0, rest_=0; bool on_=false; int stop_=kOutside, goal_=-1;
};
/// The places one can go to from here without passing another: the stop, and where its sign hangs (the first thing on the way that is not at the eye itself).
struct Sign { int stop; V at; };
inline std::vector<Sign> signs(V eye) {
    std::vector<Sign> out; const int from=Tour::nearest(eye);
    for (int stop=0;stop<kStops;++stop) { const int to=nodeOf(stop); if (far2(kNodes[std::size_t(to)].at,eye)<4) continue; const auto line=way(from,to); if (line.empty()) continue; bool other=false; for (std::size_t i=1;i+1<line.size();++i) other|=kNodes[std::size_t(line[i])].stop>=0; if (other || (kNodes[std::size_t(from)].stop>=0 && from!=to && far2(kNodes[std::size_t(from)].at,eye)>16)) continue;
        for (int k:line) if (far2(kNodes[std::size_t(k)].at,eye)>6 || k==to) { out.push_back({stop,kNodes[std::size_t(k)].at}); break; } }
    return out;
}

} // namespace genesis::world::hamlet::rooms
