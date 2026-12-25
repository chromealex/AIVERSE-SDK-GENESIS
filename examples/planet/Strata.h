#pragma once
// Beds of rock that are known by name: which rock lies at what height, how thick it is, whether it stands as a wall or falls apart into a slope, and its colour.
// The large shape of a canyon is measured (Heights.h); between two measurements, some ten metres apart, stand the ledges, joints and corners that Ground::ledges()
// makes of this table, and none of the measured walls and shelves is moved by more than a part of one bed.
//
// The Grand Canyon. Rocks, their thickness in the east and in the west, their colours and what makes a cliff: Billingsley, Geologic Map of the Grand Canyon
// 30' x 60' Quadrangle, USGS I-2688 (2000). At what height the beds lie was read off the measured relief: the top of the Redwall Limestone is where the walls
// and shelves of the column fit the mean slope at each height best, in squares of three kilometres (tools/places/strata.py; median misfit 8 m).
// Where one bed of ten metres ends and the next begins inside a rock, and which of them are the hard ones, is drawn.
#include "Tile.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace genesis::planet {
struct Strata {
    struct Rock {
        double east, west;                           // metres thick at 112.25 W and at 113.25 W
        double hard;                                 // 0: a slope of shale, 1: a wall
        double red, green, blue;                     // linear, of a clean face
        double play;                                 // how much its beds differ in tone
        double joint;                                // how deep joints cut its wall into pillars, 0..1
    };
    static constexpr double kTop=-1;                 // of nothing: over the last rock
    // From below; the first is the old crystalline rock of the inner gorge, the Redwall Limestone is number kRed.
    static constexpr std::array<Rock,18> kRocks{{
        {700,700,.45,.111,.097,.096,.45,.55},        // Vishnu Schist and Zoroaster Granite
        {60,75,.90,.283,.196,.131,.35,.60},          // Tapeats Sandstone
        {110,145,.10,.255,.242,.168,.30,.10},        // Bright Angel Shale
        {130,180,.50,.335,.292,.217,.30,.30},        // Muav Limestone
        {10,84,.60,.286,.204,.181,.20,.40},          // Temple Butte
        {160,215,.95,.374,.218,.156,.14,1.0},        // Redwall Limestone, stained by the red beds above
        {45,70,.30,.309,.197,.158,.35,.20},          // Watahomigi
        {60,60,.60,.381,.237,.175,.35,.40},          // Manakacha
        {45,40,.55,.351,.204,.149,.35,.40},          // Wescogame
        {105,140,.85,.396,.229,.163,.25,.60},        // Esplanade Sandstone
        {85,230,.08,.328,.157,.102,.25,.10},         // Hermit
        {110,30,1.0,.595,.525,.407,.10,.90},         // Coconino Sandstone
        {10,17,.25,.408,.303,.216,.25,.10},          // Seligman
        {14,40,.80,.431,.379,.301,.20,.40},          // Brady Canyon
        {38,60,.20,.409,.322,.243,.35,.10},          // Woods Ranch
        {80,95,.85,.499,.447,.355,.20,.60},          // Fossil Mountain
        {40,60,.35,.421,.360,.281,.30,.20},          // Harrisburg
        {400,400,0,.421,.360,.281,0,0}}};            // what lies on the plateau is its own ground
    static constexpr int kRed=5, kLast=int(kRocks.size())-1;

    /// Whether the beds of a place are known: `base` metres above the sea of the top of the Redwall, `west` 0..1 between the two columns, `share` fades at the edge of the map.
    static bool at(Vec d, double& base, double& west, double& share) {
        const double la=d.y; if (la<.5828 || la>.6012 || d.x>-.29 || d.z<.72) return false;
        const double lat=latitude(d), lon=longitude(d), y=(lat-kSouth)/kCell, x=(lon-kWest)/kCell; if (x<=0 || y<=0 || x>=kWide-1 || y>=kHigh-1) return false;
        const auto ramp=[](double t) { t=std::clamp(t,0.,1.); return t*t*(3-2*t); };
        share=ramp(x/2)*ramp(y/2)*ramp((kWide-1-x)/2)*ramp((kHigh-1-y)/2); if (share<=0) return false;
        const int i=std::clamp(int(x),1,kWide-3), j=std::clamp(int(y),1,kHigh-3); double w[4], v[4]; weights(x-i,w); weights(y-j,v);
        base=0; for (int b=0;b<4;++b) for (int a=0;a<4;++a) base+=w[a]*v[b]*kBase[std::size_t((j+b-1)*kWide+i+a-1)]*10;
        west=std::clamp(-112.25-lon,0.,1.); return true;
    }
    /// Which rock lies `y` metres over the top of the Redwall and how far up in it, 0..1.
    static int find(double y, double west, double& up, double& thick) {
        const auto of=[&](int k) { const auto& r=kRocks[std::size_t(k)]; return r.east+(r.west-r.east)*west; };
        double z=0; int k=kRed;
        if (y<0) { for (;;--k) { thick=of(k); z-=thick; if (y>=z || k==0) break; } } else for (k=kRed+1;;++k) { thick=of(k); if (y<z+thick || k==kLast) break; z+=thick; }
        up=std::clamp((y-z)/thick,0.,1.); return k;
    }
    /// A property of the column, smooth over `soft` metres to both sides of where two rocks meet.
    template <class F> static double soft(double y, double west, double wide, const F& of) {
        double up, thick; const int k=find(y,west,up,thick); const double here=of(k), lo=up*thick, hi=thick-lo, w=std::min(wide,thick*.45);
        if (lo<w && k>0) return here+(of(k-1)-here)*.5*(1-lo/w)*(1-lo/w);
        if (hi<w && k<kLast) return here+(of(k+1)-here)*.5*(1-hi/w)*(1-hi/w);
        return here;
    }
private:
    static void weights(double t, double (&w)[4]) { w[0]=(1-t)*(1-t)*(1-t)/6; w[1]=(3*t*t*t-6*t*t+4)/6; w[2]=(-3*t*t*t+3*t*t+3*t+1)/6; w[3]=t*t*t/6; }
    static constexpr double kSouth=35.65, kWest=-114.05, kCell=.05; static constexpr int kWide=51, kHigh=27;
    // Tens of metres above the sea, from the south-west corner eastward.
    static constexpr std::array<std::uint8_t,kWide*kHigh> kBase{{
    103,110,117,119,116,110,106,106,106,107,108,114,117,118,118,117,115,112,109,105,103,103,103,103,104,104,105,105,106,106,107,108,109,110,111,112,113,114,114,115,116,117,117,117,118,118,118,118,118,119,118,
    112,121,122,120,117,113,108,106,106,107,108,114,117,117,117,117,116,117,116,113,104,103,103,103,103,104,104,105,106,106,107,108,109,110,111,112,114,115,116,117,118,118,119,119,119,119,120,123,127,128,127,
    121,124,123,121,117,114,111,107,106,106,105,109,111,112,112,113,116,117,117,116,108,103,103,103,103,104,104,105,105,106,107,108,109,110,112,113,115,116,117,119,119,120,121,121,121,121,124,128,129,129,129,
    123,125,125,122,117,113,109,105,103,101,100,101,103,105,107,110,115,117,117,116,109,102,102,103,103,103,104,104,105,105,105,105,107,110,112,114,116,118,119,121,122,123,123,123,123,124,129,130,130,130,129,
    119,124,122,115,110,107,105,103,101,100,100,100,100,101,103,105,111,116,116,114,105,102,102,102,103,103,104,104,101,100,100,100,101,104,111,115,118,120,122,125,129,131,130,128,126,129,134,133,132,131,130,
    104,111,111,109,107,105,103,101,100,100,99,99,98,98,98,98,98,102,107,104,102,102,102,102,102,103,103,101,99,99,99,100,100,101,107,117,122,126,135,146,150,151,150,148,143,134,135,135,134,133,132,
    95,98,101,102,102,101,101,101,100,99,98,97,97,97,96,96,96,98,105,106,106,106,105,103,102,102,102,100,99,99,99,100,100,100,108,129,133,136,143,150,152,153,153,152,152,148,137,136,135,135,134,
    85,89,97,99,99,99,99,100,99,98,96,95,96,96,96,96,97,103,107,107,107,106,106,105,103,101,99,99,99,99,99,100,100,101,124,133,134,136,142,149,152,153,154,154,156,154,145,139,137,136,136,
    85,86,92,98,99,99,99,98,97,96,94,93,94,94,94,94,97,103,106,107,106,106,105,104,103,100,98,98,99,99,100,100,101,112,131,134,135,137,142,149,152,153,155,157,157,154,146,139,136,135,134,
    85,86,90,98,101,102,101,98,96,95,94,93,91,90,89,90,95,102,104,104,105,105,104,103,101,99,98,98,99,100,102,105,113,126,132,134,135,138,145,150,153,156,158,156,149,134,129,131,132,132,131,
    86,87,90,97,102,103,102,100,97,95,94,89,86,85,84,84,92,100,101,101,101,102,102,101,99,97,96,97,99,104,108,113,120,128,132,135,138,147,160,166,170,171,169,142,121,119,118,119,124,129,127,
    87,88,89,96,103,103,102,102,100,96,89,84,82,80,79,78,82,94,99,99,100,100,100,98,97,95,95,96,100,107,111,115,122,130,134,137,151,167,173,175,176,173,165,136,120,119,118,118,118,120,119,
    95,93,90,96,102,102,102,102,102,101,85,81,80,78,77,75,74,82,97,100,101,100,99,97,95,94,93,95,101,107,110,114,124,131,135,142,165,171,173,175,174,166,154,129,120,119,119,118,118,117,116,
    105,104,103,102,103,103,103,103,103,102,88,80,79,78,77,75,74,83,100,103,102,100,98,96,94,93,92,93,100,107,109,112,121,130,133,146,168,171,172,174,169,154,134,120,118,118,119,118,117,115,114,
    107,107,105,103,103,103,103,103,103,103,96,81,79,78,77,76,76,90,102,104,103,100,97,96,94,93,93,94,97,105,109,111,114,122,126,134,156,163,163,160,142,120,114,114,114,115,115,114,113,112,112,
    106,105,103,104,105,105,105,104,104,103,100,89,82,80,79,78,82,95,103,104,102,98,97,96,94,93,93,95,96,100,107,110,112,113,113,115,119,122,122,120,111,108,108,108,107,106,105,104,106,109,109,
    102,101,101,104,106,106,105,103,99,96,94,96,95,96,98,100,99,98,100,102,99,97,97,96,94,93,93,95,95,96,100,106,109,108,109,111,113,114,114,113,106,104,103,103,102,102,101,100,100,105,107,
    102,102,102,104,106,106,104,98,94,93,93,95,99,101,101,101,100,100,99,98,98,97,96,93,89,89,89,91,93,94,96,99,104,105,107,109,110,111,111,110,102,100,99,99,99,98,97,95,94,98,104,
    109,107,104,103,104,104,99,94,93,93,94,97,100,101,100,100,100,98,97,98,99,98,92,88,88,88,87,87,88,89,92,95,99,103,105,107,108,109,109,108,102,98,98,97,96,94,93,92,92,93,101,
    128,126,115,101,100,100,99,95,94,95,98,101,100,100,100,100,99,97,96,98,99,99,93,89,88,87,86,85,86,89,94,96,97,99,104,105,106,107,107,107,105,100,96,94,91,89,88,87,86,85,95,
    129,129,118,100,99,99,103,112,111,107,104,103,101,100,100,99,98,97,97,99,100,100,98,93,89,87,85,85,87,91,94,95,96,97,102,104,105,106,106,106,105,104,97,89,86,83,82,80,79,78,85,
    129,128,119,101,99,101,110,115,115,114,109,105,104,102,100,99,99,98,100,101,101,101,100,99,97,90,86,86,88,91,93,94,94,96,101,103,104,105,105,105,105,104,101,90,82,80,79,77,77,77,82,
    128,125,121,114,106,111,116,116,116,116,114,108,107,106,105,104,104,104,103,103,103,102,102,103,104,102,92,88,89,90,92,93,94,97,102,103,104,104,105,104,104,103,102,99,87,80,78,77,77,73,69,
    123,121,121,120,119,118,118,118,119,120,120,116,114,115,116,116,112,108,106,105,104,105,113,118,118,118,116,104,91,91,92,93,96,100,102,103,104,104,104,104,104,103,102,100,97,90,83,77,69,67,67,
    121,121,120,120,119,118,118,120,121,122,124,129,132,134,135,133,131,125,111,107,106,113,120,120,119,119,118,117,110,99,99,100,101,102,103,103,103,104,104,104,103,103,101,94,88,86,86,74,67,66,66,
    119,119,119,119,119,118,117,120,127,131,133,133,134,136,136,134,133,132,125,110,108,117,120,120,119,119,118,118,115,104,102,102,102,103,103,103,103,104,104,103,103,102,95,86,85,85,85,82,67,65,65,
    117,119,119,119,118,117,117,120,132,135,135,133,134,136,136,134,133,132,129,112,109,115,120,120,119,119,118,118,114,105,103,103,103,103,103,103,103,104,103,103,103,101,91,86,85,85,85,84,73,65,64,
    }};
};
} // namespace genesis::planet
