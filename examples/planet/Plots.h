#pragma once
// The pieces of land whose picture by a satellite lies on the ground (Scars.h). The city leaves what grows there to the picture (Town.h).
#include <cmath>

namespace genesis::planet {

/// The picture is <id>.webp, four squares one under another: colour (square root of linear); trees, grass, rock; sand, snow, the sea; broad leaves, the depth near a shore in 60 m, the most the ground may rise there in 60/.7 m, from .72 on: no such limit.
/// Its rows go from the north to the south, its middle is the place, `half` metres to each side.
struct Plot { const char* id; double lat, lon, half; bool limited=false; };      // limited: the picture says how high the ground may rise (FLAT in plots.py)

inline constexpr Plot kPlots[]={
    {"lituya",58.655,-137.545,8200,true},
    {"pointreyes",38.0408,-122.7987,3000},
    {"gekhasar",40.85,44.18,5000},
    {"tepehan",36.161,36.221,1500},
    {"rikuzentakata",39.0035,141.6251,3000},
    {"cruces",-39.72,-73.25,8000},
    {"huashan",34.45,109.70,5000},
    // Volcanoes and craters, docs/land-places.md.
    {"helens",46.2100,-122.1800,14000},
    {"krakatoa",-6.1020,105.4230,8000},
    {"tambora",-8.2470,118.0000,10000},
    {"pelee",14.7850,-61.1700,8000},
    {"santorini",36.4040,25.3960,11000},
    {"armero",4.9640,-74.9050,7000},
    {"nyos",6.4380,10.2980,4000},
    {"vredefort",-26.9500,27.3500,30000},
    {"tunguska",60.8860,101.8940,14000},
    {"chelyabinsk",54.9600,60.3200,5000},
    // Volcanoes at work, docs/volcanoes.md.
    {"kilauea",19.4059,-155.2850,3200},
    {"etna",37.7466,14.9995,5000},
    {"stromboli",38.7927,15.2122,2300},
    {"nyiragongo",-1.5214,29.2496,3500},
    {"masaya",11.9842,-86.1680,2500},
    {"erta-ale",13.6033,40.6632,2500},
    // Accidents, docs/places.md.
    {"chernobyl",51.398,30.078,3600},       // the station, its pond and Pripyat
    {"fukushima",37.4214,141.0325,1600},
    {"beirut",33.9010,35.5185,1600},
    {"vajont",46.2660,12.3400,3000},        // the dam, the slide behind it, Longarone
    {"banqiao",32.984,113.621,2400},
    {"moynaq",43.7890,59.0360,1500},
    {"bhopal",23.2808,77.4100,450},
};

/// Inside the square of a picture, `rim` metres and more from its edge.
inline bool pictured(double lat, double lon, double rim=0) {
    constexpr double k=6371000*3.14159265358979323846/180;
    for (const auto& p:kPlots) if (std::fabs(lat-p.lat)*k<p.half-rim && std::fabs(lon-p.lon)*k*std::cos(p.lat*3.14159265358979323846/180)<p.half-rim) return true;
    return false;
}

} // namespace genesis::planet
