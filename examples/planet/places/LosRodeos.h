// The airfield of Tenerife North, once Los Rodeos: the runway of 27 March 1977 as it lies today. The asphalt, taxiways and grass are of the map; here no trees grow
// and no cars stand on it, and it has the marks of a runway. Their sizes are those of ICAO Annex 14 for one 45 m wide, the numbers 12 and 30 are its own.
#pragma once
namespace genesis::town::places {
inline constexpr double kStripLength=3393;        // of the line in the map, turning pads included
/// Metres along the runway from its western end and to the left of it, which is north, about 28.4830 N 16.3420 W.
inline constexpr Spot losRodeosAt(double along, double left) { return {-1539+.9357*along+.3531*left,559-.3531*along+.9357*left}; }
inline constexpr Spot kLosRodeos[]={losRodeosAt(-90,-130),losRodeosAt(3480,-130),losRodeosAt(3480,150),losRodeosAt(-90,150)};
inline void losRodeos(Dresser& d) {
    const Color white{224,224,218}, yellow{206,160,40};
    const auto box=[&](double a0, double a1, double l0, double l1, Color c) { d.area({losRodeosAt(a0,l0),losRodeosAt(a1,l0),losRodeosAt(a1,l1),losRodeosAt(a0,l1)},c,Marking); };
    const auto meadow=[&](double l0, double l1) { d.area({losRodeosAt(-60,l0),losRodeosAt(kStripLength+60,l0),losRodeosAt(kStripLength+60,l1),losRodeosAt(-60,l1)},Color{104,108,82},Grass); };
    meadow(25,111); meadow(-120,-25);                                                 // mown and half dry on both sides; taxiways lie over it
    const double first=110, last=kStripLength-112;                                   // thresholds, 3171 m apart
    for (double s:{-1.,1.}) box(first,last,s*21.6-.45,s*21.6+.45,white);             // edges
    for (double a=first+90;a<last-110;a+=50) box(a,a+30,-.45,.45,white);             // the middle: 30 m of paint, 20 m of asphalt
    for (int end=0;end<2;++end) {
        // From its own threshold inwards; `right` as the pilot sees it.
        const auto mark=[&](double a0, double a1, double r0, double r1) { end ? box(last-a1,last-a0,r0,r1,white) : box(first+a0,first+a1,-r1,-r0,white); };
        for (int k=0;k<6;++k) for (int s:{-1,1}) { const double r=s*(2.7+3.4*k); mark(6,36,r-.9,r+.9); }
        for (int s:{-1,1}) { mark(400,460,s*14.-4,s*14.+4); for (double a:{150.,300.,600.,750.}) for (int k=0;k<(a<200 ? 3 : a<700 ? 2 : 1);++k) { const double r=s*(10.5+3*k); mark(a,a+22.5,r-.9,r+.9); } }
        // Figures nine metres tall of strokes .9 m wide, from left to right.
        const auto stroke=[&](double x, double x0, double x1, double y0, double y1) { mark(48+y0,48+y1,x+x0,x+x1); };
        const auto digit=[&](int q, double x) {                                      // seven strokes
            static constexpr unsigned lit[]={0b1110111,0b0100100,0b1011101,0b1101101}; const unsigned m=lit[q];
            if (m&1) stroke(x,-1.5,1.5,8.1,9);
            if (m&2) stroke(x,-1.5,-.6,4.5,9);
            if (m&4) stroke(x,.6,1.5,4.5,9);
            if (m&8) stroke(x,-1.5,1.5,4.05,4.95);
            if (m&16) stroke(x,-1.5,-.6,0,4.5);
            if (m&32) stroke(x,.6,1.5,0,4.5);
            if (m&64) stroke(x,-1.5,1.5,0,.9);
        };
        if (end) digit(3,-2.6), digit(0,2.6); else digit(1,-2.6), digit(2,2.6);
    }
    // The taxiway beside it, its middle in yellow.
    const Spot taxi[]={{-621,342},{-152,165},{-57,129},{-33,124},{1497,-454}};
    for (std::size_t i=1;i<std::size(taxi);++i) d.band({taxi[i-1],taxi[i]},.3,yellow,Marking);
}
}
