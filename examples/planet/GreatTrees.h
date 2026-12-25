#pragma once
// Giants of the wood, as the redwoods of California are: how high a tree can grow under this sky, and where groves of giants stand. No renderer.
//
// What stops a tree is water, not its trunk: a trunk grows as thick as it must. Water hangs in the wood from the leaves down to the roots, and every
// metre pulls at it: by its weight, and by what the flow loses on its way, the more the drier the air. Leaves at the top close and stop growing where
// the pull reaches some 1.9 megapascals. With these numbers a foggy coast of the Earth gives about 125 metres: Koch and others, The limits to tree
// height, Nature 428, 2004, found 122 to 130 for the coast redwood, whose tallest has 116.
#include "Spot.h"
#include "Tile.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace genesis::planet::giants {

inline constexpr double kHighest=150;       // metres: higher trees would not fit the tiles of a wood, whatever a small moon allows
inline constexpr double kLeast=45;          // lower ones are no giants
inline constexpr double kAbove=1.3;         // times the tallest other tree of the planet: less, and nobody would see that they are giants

/// Metres a tree can lift water. arid: what the air drinks against the rain, 1 where they are even; a rain forest has .4, a savanna 2.
inline double reach(double gravityG, double arid) { return 1.9/(.0098*std::max(gravityG,.02)+.0053*(.6+.8*std::clamp(arid,.1,6.))); }
/// How high the giants of a land grow, 0: none. Means of the year. wind: its load, 1 on the Earth; light: that of the star, 1 on the Earth.
/// They take centuries: neither drought nor hard frost nor heat, light enough to feed such a trunk.
inline double height(double gravityG, double yearC, double rainMm, double arid, double wind=1, double light=1) {
    if (gravityG<=0 || arid>1.5 || rainMm<700 || yearC<4 || yearC>29 || light<.25) return 0;
    const double k=std::min(1.,.6+.4*(1.5-arid)/.7)*std::min(1.,.7+.3*(yearC-4)/5)*std::min(1.,.6+.4*(light-.25)/.35)*std::pow(std::clamp(wind,.8,8.),-.35);
    const double high=std::min(.88*reach(gravityG,arid)*std::min(k,1.),kHighest); return high<kLeast ? 0 : high;
}
/// The same from the numbers every planet has; what the air drinks grows with its warmth.
inline double height(double gravityG, double warmC, double rainMm) { return height(gravityG,warmC,rainMm,750*std::exp2((warmC-15)/12)/std::max(rainMm,1.)); }

/// Lands of the Earth where they are at home: the coast redwood in the fog of the Pacific, from Big Sur to the first river of Oregon and no farther
/// inland than the fog; the giant sequoia on the western side of the Sierra Nevada, half way up, where the snow lies long and the summer is dry.
enum Land : std::uint8_t { Anywhere=0, Coast=1, Sierra=2 };
/// Well-known groves: degrees, metres to the edge. There they stand whatever chance says.
struct Grove { double lat, lon, wide; Land land; };
inline constexpr std::array<Grove,16> kGroves{{{41.79,-124.09,3500,Coast},{41.21,-124.01,3500,Coast},{40.35,-123.98,4500,Coast},{39.23,-123.39,1500,Coast},{37.892,-122.572,1600,Coast},{37.172,-122.222,2500,Coast},{36.25,-121.79,1500,Coast},
    {39.057,-120.573,600,Sierra},{38.277,-120.305,1200,Sierra},{38.245,-120.239,1500,Sierra},{37.769,-119.805,900,Sierra},{37.514,-119.600,1500,Sierra},{36.750,-118.972,1800,Sierra},{36.692,-118.915,2600,Sierra},{36.572,-118.752,2800,Sierra},{36.233,-118.675,2400,Sierra}}};

namespace detail {
inline double soft(double a, double b, double x) { x=std::clamp((x-a)/(b-a),0.,1.); return x*x*(3-2*x); }
inline double along(const double (*line)[2], int n, double lat) { int i=0; while (i<n-2 && lat>line[i+1][0]) ++i; const double k=std::clamp((lat-line[i][0])/(line[i+1][0]-line[i][0]),0.,1.); return line[i][1]+(line[i+1][1]-line[i][1])*k; }
}
/// How much of a place belongs to that land, 0 to 1; high: metres over the sea.
inline double home(Land land, double lat, double lon, double high) {
    using detail::soft; const double km=111.3*std::cos(lat*kPi/180);
    if (land==Coast) {
        static constexpr double shore[][2]={{35.7,-121.30},{36.3,-121.90},{36.6,-121.95},{37.0,-122.15},{37.5,-122.48},{38.0,-122.95},{38.9,-123.70},{39.7,-123.83},{40.4,-124.38},{41.0,-124.13},{42.0,-124.28},{42.3,-124.41}};
        if (lat<35.6 || lat>42.3 || lon<-124.6 || lon>-121) return 0; const double in=(lon-detail::along(shore,12,lat))*km;
        return soft(35.65,35.9,lat)*soft(42.2,42.05,lat)*soft(-6,0,in)*soft(48,32,in)*soft(950,750,high);
    }
    if (land==Sierra) {
        static constexpr double crest[][2]={{35.8,-118.60},{36.5,-118.76},{37.0,-119.05},{37.5,-119.60},{38.25,-120.27},{39.1,-120.57}};
        if (lat<35.7 || lat>39.2 || lon<-120.9 || lon>-118.3) return 0; const double off=std::fabs(lon-detail::along(crest,6,lat))*km;
        return soft(35.8,35.9,lat)*soft(39.1,39.06,lat)*soft(24,14,off)*soft(1250,1450,high)*soft(2450,2250,high);
    }
    return 1;
}
/// Whether that land is within about thirty kilometres: only there does anybody pay for its giants.
inline bool near(Land land, double lat, double lon) { return land==Anywhere || (land==Coast ? lat>35.3 && lat<42.5 && lon>-124.9 && lon<-120.6 : lat>35.4 && lat<39.4 && lon>-121.2 && lon<-118); }

/// A place's own number, 0 to 1, that changes softly over `wave` metres.
template<class Soft> double grove(Vec d, double R, double high, Land land, int seed, const Soft& soft) {
    const double lat=latitude(d), lon=longitude(d), in=home(land,lat,lon,high); double known=0;
    if (land!=Anywhere) for (const auto& g:kGroves) if (g.land==land && std::fabs(g.lat-lat)<.1) { const double off=length(direction(g.lat,g.lon)-d)*R; if (off<g.wide*1.4) known=std::max(known,detail::soft(1.15,.75,off/g.wide+.5*(soft(d*(R/420),seed+91)-.5))); }
    if (in<=0 && known<=0) return 0;
    // Old groves with ordinary wood between them: some kilometres of a country that has them, in it patches of half a kilometre with ragged edges.
    const double wide=soft(d*(R/9000),seed+90), mid=.75*soft(d*(R/900),seed+92)+.25*soft(d*(R/170),seed+93);
    double g=std::max(known*(.35+.65*detail::soft(.30,.50,mid)),in*detail::soft(.50,.62,wide)*detail::soft(.46,.58,mid));
    // Where a herd may stand (Spot.h) there is no such trunk: nobody walks through one.
    if (g>0) g*=detail::soft(170,230,faunaFar(d,R)); return g;
}
} // namespace genesis::planet::giants
