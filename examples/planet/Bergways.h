#pragma once
// Where icebergs of the Earth go, in any season. The map of the sea ice does not know: bergs come from glaciers and ice shelves, not from
// frozen sea, they outlive the pack by years and drift with the currents to where the sea never freezes, off Newfoundland for one.
// Laid by hand after the known ways: the currents along Greenland, Baffin Island and Labrador (International Ice Patrol), the coastal current
// round Antarctica and the way out of the Weddell Sea past the South Orkneys to South Georgia.
#include "Iceberg.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace genesis::planet {

/// many: how full the cells of kBergCells are, 1 as full as inside the pack, over 2 where hardly one is empty; great: the same of the great ones.
struct Haunt { double many=0, great=0; };
inline Haunt bergHaunt(const Vec& up) {
    struct Way { double lat, lon, toLat, toLon, wideKm, many, great; };          // a straight piece; it thins out over its width
    static constexpr Way ways[]={
        // West Greenland: from the glaciers of Disko Bay and Melville Bay, round by Baffin Island, down to Labrador and the Grand Banks.
        {69.2,-51.4,69.05,-53.4,55,2.6,1.6}, {69.0,-53.6,71.5,-57.5,120,.6,.45}, {71.5,-57.5,75.6,-61.5,130,.9,.7}, {75.6,-61.5,76.3,-70,110,.8,.6}, {76.3,-70,72.0,-73.0,110,.6,.4},
        {72.0,-73.0,67.0,-61.0,100,.6,.35}, {67.0,-61.0,61.0,-62.0,110,.55,.3}, {61.0,-62.0,55.5,-57.0,110,.55,.3}, {55.5,-57.0,51.5,-53.5,110,.6,.35}, {51.5,-53.5,48.0,-51.0,130,.6,.35}, {48.0,-51.0,44.5,-49.0,110,.25,.08},
        // East Greenland, Scoresby Sund to Cape Farewell.
        {79.0,-16.0,74.5,-17.0,90,.6,.4}, {74.5,-17.0,70.4,-21.0,90,.7,.5}, {70.4,-21.0,65.6,-36.5,80,.7,.5}, {65.6,-36.5,59.8,-42.5,80,.7,.4}, {59.8,-42.5,61.5,-49.5,70,.5,.2},
        // Out of the Weddell Sea.
        {-64.0,-54.0,-61.0,-46.0,300,.8,.9}, {-61.0,-46.0,-55.2,-35.0,260,.6,.7}, {-55.2,-35.0,-51.0,-22.0,260,.3,.3},
        // Before the great shelves: Ronne and Filchner, Brunt, Ross, Amery, Larsen, the glaciers of the Amundsen Sea.
        {-74.8,-60.0,-76.8,-34.0,170,1.6,1.5}, {-76.0,-30.0,-71.0,-10.0,150,1,1}, {-77.6,-170.0,-76.8,170.0,200,1,1}, {-68.2,71.0,-66.8,78.0,200,1,1}, {-66.0,-59.0,-70.5,-59.5,150,1,1}, {-73.8,-102.0,-72.8,-116.0,170,1,1}};
    const auto smooth=[](double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.0,1.0); return t*t*(3-2*t); };
    // The coastal current carries them all round Antarctica; north of sixty few are left, and more of them in the Atlantic.
    const double lat=latitude(up), ring=smooth(-58,-65,lat); Haunt o{.55*ring,.45*ring};
    if (lat>-48 && lat<43) return o;
    for (const auto& w:ways) {
        if (std::fabs(lat-(w.lat+w.toLat)*.5)>std::fabs(w.lat-w.toLat)*.5+w.wideKm/55.+2) continue;
        const Vec a=direction(w.lat,w.lon), b=direction(w.toLat,w.toLon), way=b-a; const double t=std::clamp(dot(up-a,way)/dot(way,way),0.0,1.0), km=length(up-normalize(a+way*t))*6371, k=smooth(w.wideKm,w.wideKm*.45,km);
        o.many=std::max(o.many,w.many*k); o.great=std::max(o.great,w.great*k);
    }
    return o;
}
/// The number of the bergs of the Earth, bergAt(): the viewer's layer and the ice of the sea speak of the same ones.
inline constexpr std::uint32_t kBergsOfEarth=11;
/// How deep a great berg reaches, metres.
inline double bergDraught(const BergSeed& b) { return std::min(b.length*.45,b.kind==Berg::Tabular ? kBergTable : kBergTall); }

/// Open water a great berg leaves in the pack: the wind moves the floes past it, a keel of two hundred metres goes with the deep water.
/// Satellites find the tables by it, white on white they are hardly seen otherwise.
struct BergLane {
    Vec at, along, side; double half=0, wide=0, bend=0;       // the berg, from the planet's centre; the way the lane runs and across it; half of the berg along and across; how far the lane swings to a side
    /// 0..1 at q, metres from the berg: how much of the ice is gone.
    template<class F> F open(const Vec3<F>& q) const {
        const auto axis=[&](const Vec& v) { return q.x*F(float(v.x))+q.y*F(float(v.y))+q.z*F(float(v.z)); };
        const F unit(1), none(0), s=axis(along)*F(float(1/half)), over=(s-F(1))*F(float(half/(wide*kLong))), x=clamp01(over);
        // The way bends, and floes break off its banks. Before the berg the ice is pushed against the wall.
        const F t=axis(side)*F(float(1/wide)), u=t-F(float(bend))*x*x, v=over*F(9)+F(float(bend*40));
        const F bank=(sway(v+F(5)*u)+F(.6)*sway(v*F(2.7)-u*F(8)))*F(.17), w=F(1.1)-F(.5)*x+bank*smooth(0,.3,x);
        const F far=smooth(-.4,.6,s), ring=unit-smooth(1.02,1.3,root(s*s+t*t)+bank*F(.5)+F(.12)*(unit-far));
        const F lane=(unit-smooth(.62,1.15,planet::size(u)/w))*smooth(-.1,.1,s)*(unit-smooth(.35,1,over+bank*F(1.4)));
        return most(ring,lane);
    }
    static constexpr double kLong=2.8;                // of the lane behind the berg, in half widths
private:
    template<class F> static F sway(const F& x) { F c, a, b; turn(x*F(.16),c,a); turn(x*F(.27)+F(.2),c,b); return a*F(.6)+b*F(.4); }
};
/// The lanes that may cross a tile. bed(direction): height of the sea floor, a berg stands only where it floats.
template<class Bed> void bergLanes(const Tile& t, double R, const Bed& bed, std::vector<BergLane>& out) {
    out.clear(); const auto& c=kBergCells[3]; const int level=bergLevel(c,R), n=1<<level; const double q=std::ldexp(1.0,level-t.level);
    const int x0=int(std::floor(t.x*q))-1, x1=int(std::ceil((t.x+1)*q)), y0=int(std::floor(t.y*q))-1, y1=int(std::ceil((t.y+1)*q));
    for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) {
        Tile cell{t.face,level,x,y};
        if (x<0 || y<0 || x>=n || y>=n) {             // past the edge of the face
            double a, b; const int face=faceOf(onFace(t.face,-1+(x+.5)*2/n,-1+(y+.5)*2/n),a,b); if (face==t.face) continue;
            cell={face,level,std::clamp(int((a+1)*n/2),0,n-1),std::clamp(int((b+1)*n/2),0,n-1)};
        }
        const auto p=bergAt(3,cell,kBergsOfEarth,cell.at(.5,.5).y<0);
        if (p.chance>=c.share*bergHaunt(p.up).great || bed(p.up)>-bergDraught(p.seed)-3) continue;
        // The winds of those latitudes blow the pack one way over hundreds of kilometres, and never quite the same.
        const double lon=longitude(p.up)*kPi/180, way=1.2+.6*std::sin(3*lon)+.5*std::sin(7*lon+1)+(bergPart(p.seed.seed,91)-.5)*.5;
        const Vec east=normalize(cross({0,1,0},p.up)), north=cross(p.up,east), along=east*std::sin(way)+north*std::cos(way), side=cross(p.up,along);
        const Vec x_=east*std::cos(p.turn)+north*std::sin(p.turn), z_=cross(x_,p.up); const double half=p.seed.length/2, broad=.7;
        out.push_back({p.up*R,along,side,half*std::hypot(dot(x_,along),broad*dot(z_,along)),half*std::hypot(dot(x_,side),broad*dot(z_,side)),bergPart(p.seed.seed,97)*1.6-.8});
    }
}

} // namespace genesis::planet
