#pragma once
// Clefts that the open heights do not know: a sheet of thirty metres a pixel bridges a slot that is narrower than its walls are high. Each is a line along its bottom,
// from the map, with the height of the bottom from sources; the measured ground is cut down to a profile about that line and never raised.
#include "Tile.h"
#include <array>
#include <algorithm>
#include <cmath>
namespace genesis::planet {
struct Gorge {
    struct Point { double east, north, floor; };     // metres from `at`; height above the sea
    double lat, lon, reach;                          // no point of the cleft is farther from the place, metres
    double half, steep;                              // half the width of the bottom; metres up for a metre aside
    double lidEast, lidNorth, lid;                   // a dam shuts its head: east of the middle of this circle nothing is cut outside it
    std::array<Point,12> line; int points;
};
inline constexpr std::array kGorges{
    // The Vajont below its dam: the stream of OpenStreetMap, 461 m at the foot of the dam (crest 722.5 m less 261.6 m), 438 m where it leaves the rock. The slope of the walls by eye.
    Gorge{46.26723,12.32894,1560,8,3.4,-41.6,4.6,79,{{{12,8,461},{-137,36,459},{-185,-44,458},{-318,-94,456},{-425,-119,454},{-474,-78,453},{-567,-95,452},{-644,-68,451},{-865,-76,448},{-1093,-73,444},{-1294,-82,440},{-1402,-61,437}}},12},
    // The pool under the spillway of Banqiao: its place from Sentinel-2, its depth by eye. The measured ground keeps the hills between which it was dug.
    Gorge{32.98,113.62329,420,84,.6,1e9,0,0,{{{112,301,84},{168,318,84}}},2},
};
/// Cuts the height at a direction; true when it did, then the slopes to the east and north are those of the wall.
inline bool carve(Vec d, double step, double& height, double& east, double& north) {
    constexpr double R=6371000;
    for (const auto& g:kGorges) {
        const Vec at=direction(g.lat,g.lon), e=normalize({at.z+1e-12,0,-at.x}), n=cross(at,e); const double s=dot(d,at); if (s<.9999) continue;
        const double x=dot(d,e)/s*R, y=dot(d,n)/s*R; if (x*x+y*y>g.reach*g.reach) continue;
        double best=1e18, floor=0, dx=0, dy=0; for (int i=0;i+1<g.points;++i) {
            const auto &p=g.line[std::size_t(i)], &q=g.line[std::size_t(i+1)]; const double ux=q.east-p.east, uy=q.north-p.north, t=std::clamp(((x-p.east)*ux+(y-p.north)*uy)/(ux*ux+uy*uy),0.,1.), mx=x-p.east-ux*t, my=y-p.north-uy*t, r=std::hypot(mx,my);
            if (r<best) { best=r; floor=p.floor+(q.floor-p.floor)*t; dx=mx; dy=my; } }
        const auto& p=g.line[0]; if (x>g.lidEast && std::hypot(x-p.east,y-p.north)<400 && std::hypot(x-g.lidEast,y-g.lidNorth)>g.lid) continue;
        const double wave=1+.22*std::sin(x*.031+y*.017)+.13*std::sin(x*.083-y*.061), wall=floor+std::max(best-g.half*wave,0.)*g.steep*(.86+.14*wave), cut=height-wall, share=std::clamp(2.5-step/40,0.,1.); if (cut<=0 || share<=0) continue;
        height-=cut*share; const double k=best>g.half*wave ? g.steep/std::max(best,1e-6)*share : 0; east=east*(1-share)+dx*k; north=north*(1-share)+dy*k; return true;
    }
    return false;
}
}
