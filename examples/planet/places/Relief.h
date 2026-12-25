// The lie of the land at places made by hand (Places.h): what no survey of ten metres sees, a river below its quays, a terrace, stairs. The
// survey asks last (Heights.h), so everything that stands on the ground follows. The models of the place repeat its tables: tools/landmarks/places_kit.py.
#pragma once
#include <algorithm>
#include <cmath>
#include <iterator>
namespace genesis::town::places {
/// Metres of the map from the Eiffel Tower: a along the axis to the Ecole militaire (a bearing of 134.2 degrees), b to its left.
struct Axis { double a, b; };
inline Axis paris(double lat, double lon) {
    constexpr double turn=134.2*3.14159265358979323846/180, metre=6378137*3.14159265358979323846/180, lat0=48.8582603, lon0=2.2945005;
    const double c=std::cos(lat0*3.14159265358979323846/180), e=(lon-lon0)*metre*c, n=(lat-lat0)*metre, s=std::sin(turn), k=std::cos(turn); return {e*s+n*k,-e*k+n*s};
}
namespace lie {
struct Bend { double at, value; };
template <std::size_t N> double along(const Bend (&t)[N], double x) { if (x<=t[0].at) return t[0].value; for (std::size_t i=1;i<N;++i) if (x<t[i].at) return t[i-1].value+(t[i].value-t[i-1].value)*(x-t[i-1].at)/(t[i].at-t[i-1].at); return t[N-1].value; }
inline double ramp(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
inline double line(double a, double b, double x) { return std::clamp((x-a)/(b-a),0.,1.); }
// Across the river, by b: the upper wall and the edge of the water on the right bank, the edge of the low quay and the upper wall on the left one.
inline constexpr Bend kRightWall[]={{-432,-280},{-291,-298},{-29,-323.5},{19,-325.5},{149,-337},{286,-347},{322,-345},{346,-339},{473,-291}};
inline constexpr Bend kRightEdge[]={{-450,-270.5},{-375,-281.7},{-300,-289},{-225,-296.3},{-150,-304},{-75,-312.8},{0,-319.6},{75,-325.6},{149,-331.5},{225,-336},{300,-337.5},{346,-332},{473,-283}};
inline constexpr Bend kLeftEdge[]={{-450,-114},{-375,-152.6},{-300,-181.7},{-225,-192.7},{-150,-196.9},{-75,-201.1},{-30,-200},{30,-200.7},{75,-204.7},{225,-205.4},{300,-200.3},{375,-187.1},{450,-166.3}};
inline constexpr Bend kLeftWall[]={{-450,-102},{-400,-122.3},{-350,-145.5},{-300,-160},{-241,-165},{-84,-167.5},{-20,-169.5},{124,-170},{228,-169},{294,-168},{338,-164},{397,-152},{440,-144}};
inline constexpr double kWater=27, kLow=29.4, kRight=34, kLeft=33.2, kTower=33.5;
inline constexpr Bend kField[]={{-160,kLeft},{-62,kTower},{90,kTower},{340,34.2},{880,36.2}};                                  // the Champ de Mars
inline constexpr Bend kHill[]={{-690,66},{-620,63.5},{-585,56},{-553,49.5},{-520,45.6},{-480,43},{-440,39.6},{-400,36},{-345,34}};      // the gardens beside the fountain
inline constexpr Bend kWing[]={{57,-633},{70,-633},{108,-630},{124,-625},{140,-619},{152,-613},{162,-607},{168,-601},{177,-583},{186,-556},{214,-553}};      // the wings of the palace towards the garden, by |b|
inline constexpr Bend kDrive[]={{-553,44.5},{-400,34.6},{-345,34}};                                                          // both drives down to the bridge
inline constexpr Bend kPool[]={{-523.7,35.2},{-403,35.2},{-385,34.7},{-345,34}};

/// The axis of the Trocadero, |b| under 57: the terrace, stairs, the garden before them, the long basin between its lawns. Walls are models, and the ground
/// falls some metres behind their faces, under floors of the model (varsovie.py): the mesh of the ground is too coarse for a wall when seen from the air.
inline double trocadero(double a, double b) {
    b=std::fabs(b); constexpr double top=64.5; const double drive=along(kDrive,a), hill=along(kHill,a);
    if (a<-597) return a<-604 || b<43.4 ? top : b<56 ? 64.5+(56-64.5)*line(-604,-598,a) : top;
    if (a<-586) return b<43.4 ? top+(47.6-top)*line(-597,-595,a) : b<55.4 ? 56+(47.6-56)*line(-594,-590,a) : along(kHill,a);
    if (a<-578) return b<55.4 ? 47.6 : hill;
    double h=drive;
    if (a<-553) h=b<44 ? drive+3.1*line(-553,-572,a) : std::min(hill-1.7,47.6);
    if (a>=-569 && a<-401) { const double k=line(-401,-420,a); const double mid=std::min(drive+1.7*k,hill); if (b>=46.2) h=drive+(mid-drive)*line(48,48.6,b); if (b>=54.4) h=mid+(hill-mid)*line(56.4,57,b); }
    if (b<30.8 && a>-541) { if (a<-538) return drive; const double pool=along(kPool,std::max(a,-523.7)); return a<-385 ? pool+(drive-pool)*line(-536,-538,a) : pool; }
    if (b<37 && a>-538.8 && a<-385) { const double low=along(kPool,std::max(a,-523.7)); h=low+(drive-low)*ramp(30.8,35.4,b); }
    return h;
}
/// Metres above the sea, and in `share` how far the survey gives way to it.
inline double eiffel(double a, double b, double& share) {
    share=std::min({ramp(-760,-690,a),1-ramp(900,1000,a),1-ramp(a>-355 && a<-90 ? 425 : 270,430,std::fabs(b))}); if (share<=0) return 0;
    const double rw=along(kRightWall,b), re=along(kRightEdge,b), le=along(kLeftEdge,b), lw=along(kLeftWall,b);
    if (a>=lw) return kLow+(along(kField,a)-kLow)*line(lw+1.6,lw+2.6,a);      // the wall itself is a model that covers the edge
    if (a>=le) return kWater+(kLow-kWater)*line(le,le+.5,a);
    if (a>=re) return kWater;
    if (a>=rw) return kLow+(kWater-kLow)*line(re-.5,re,a);
    if (a>=rw-2.6) return kRight+(kLow-kRight)*line(rw-2.6,rw-1.6,a);
    const double s=std::fabs(b); if (a>-345) return kRight;
    double hill=along(kHill,a)+4*ramp(62,150,s)*ramp(-400,-560,a)*ramp(-700,-600,a);
    if (s>57) hill=std::max(hill,hill+(60.8-hill)*(1-ramp(5,62,a-along(kWing,s)))*(1-ramp(215,240,s)));      // the garden climbs to their foot
    return s<57 ? trocadero(a,s) : a<-585 && s<66 ? 64.5+(hill-64.5)*line(57,66,s)*line(-600,-585,a) : hill;
}
}
/// Changes the height the survey gave for a mesh of `step` metres; false: no such place here.
inline bool relief(double lat, double lon, double step, double& height) {
    if (lat<48.848 || lat>48.870 || lon<2.278 || lon>2.312) return false;
    const auto p=paris(lat,lon); double share=0; double h=lie::eiffel(p.a,p.b,share); if (share<=0) return false;
    // A coarse mesh draws a line from the top of a wall to its foot, out of the model's face: by the walls of the Trocadero it takes the lowest ground a step around.
    if (step>.6 && p.a>-640 && p.a<-396 && std::fabs(p.b)<66) {
        const bool front=p.a<-556, basin=!front && p.a<-528 && std::fabs(p.b)<34; const double r=std::min(1.2*step,front ? 10. : basin ? 6. : 4.); double other;
        for (int i=-1;i<=1;++i) for (int j=-1;j<=1;++j) if ((front || basin || !i) && (i || j)) h=std::min(h,lie::eiffel(p.a+i*r,p.b+j*r,other));
    }
    else if (step>.6 && p.a<-90 && p.a>-370) {      // so do the walls of the quays and the edge of the water
        const bool right=p.a<-255; const double wall=right ? lie::along(lie::kRightWall,p.b) : lie::along(lie::kLeftWall,p.b), edge=right ? lie::along(lie::kRightEdge,p.b) : lie::along(lie::kLeftEdge,p.b), r=std::min(1.45*step,7.); double other;
        if (std::fabs(p.a-wall)<11) for (const double d:{-r,r}) h=std::min(h,std::max(lie::eiffel(p.a+d,p.b,other),lie::kLow));
        if (std::fabs(p.a-edge)<9) for (const double d:{-r,r}) h=std::min(h,lie::eiffel(p.a+d,p.b,other)); }
    height+=(h-height)*share; return true;
}
}
