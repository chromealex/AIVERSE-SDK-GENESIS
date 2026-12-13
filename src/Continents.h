#pragma once
#include "Interior.h"
#include <array>
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <string>

namespace aiverse::genesis {

inline constexpr int continentWidth=64, continentHeight=32;

struct Continents {
    int tick=0, phaseMilliDeg=0, motionPermille=0;
    int landPermille=0, tropicalLandPermille=0, polarLandPermille=0, coastPermille=0;
    int weatheringFactorPermille=1000, albedoOffsetPermille=0;
    std::array<std::uint64_t,continentHeight> rows{};
    bool operator==(const Continents&) const = default;
};

namespace continent_detail {
inline constexpr int scale=32000;
// cos(k * 360° / 64) rounded in units of 1/32000. Mirror around the date line.
inline constexpr int cosine[]={
    32000,31846,31385,30622,29564,28221,26607,24736,22627,20301,17778,15085,12246,9289,6243,3137,0,
    -3137,-6243,-9289,-12246,-15085,-17778,-20301,-22627,-24736,-26607,-28221,-29564,-30622,-31385,-31846,-32000
};

inline constexpr int horizontal(int y) {
    int lo=0, hi=scale+1;
    while (lo+1<hi) {
        const int mid=(lo+hi)/2;
        if (mid*mid<=scale*scale-y*y) lo=mid;
        else hi=mid;
    }
    return lo;
}

inline constexpr int sine(int row) { return 31000-2000*row; }
inline constexpr auto horizontalByRow=[] {
    std::array<int,continentHeight> result{};
    for (int i=0;i<continentHeight;++i) result[i]=horizontal(sine(i));
    return result;
}();

inline void validate(const Interior& p) {
    if (p.longitudeA<0 || p.longitudeA>=360000 || p.longitudeB<0 || p.longitudeB>=360000 ||
        p.tectonicPermille<0 || p.tectonicPermille>1000 || p.mobilityPermille<0 || p.mobilityPermille>1000)
        throw std::invalid_argument("Invalid interior markers or motion indices");
}

// Intersect a spherical cap with each parallel. Dot product decreases from
// centre to antipode, so each occupied row needs only one circular span.
inline void cap(Continents& s,int longitude,int y,int radiusCos) {
    const int column=((longitude+540000)%360000)/5625;
    const auto x=std::int64_t{horizontal(y)};
    for (int i=0;i<continentHeight;++i) {
        const auto limit=std::int64_t{scale}*(radiusCos*scale-y*sine(i));
        const auto product=x*horizontalByRow[i];
        if (product*scale<limit) continue;
        int k=0, hi=33;
        while (k+1<hi) {
            const int mid=(k+hi)/2;
            if (product*cosine[mid]>=limit) k=mid;
            else hi=mid;
        }
        const auto span=k==32 ? ~std::uint64_t{0} : (std::uint64_t{1}<<(2*k+1))-1;
        s.rows[i]|=std::rotl(span,column-k);
    }
}

inline void raster(Continents& s,const Interior& p) {
    s.rows.fill(0);
    const auto wave=[&](int offset) {
        return (90000-std::abs((s.phaseMilliDeg+offset)%360000-180000))/90;
    };
    // Two families of three caps. Radius in degrees: 27, 28, 30, 26, 23, 25.
    cap(s,p.longitudeA,        12000+9*wave( 90000),28512);
    cap(s,p.longitudeB,       -12000+9*wave( 30000),28254);
    cap(s,p.longitudeA+120000, 21000+8*wave(150000),27713);
    cap(s,p.longitudeB+120000,-22000+8*wave(210000),28761);
    cap(s,p.longitudeA-120000,  8000+6*wave(270000),29456);
    cap(s,p.longitudeB-120000, -9000+6*wave(330000),29002);
    int land=0, tropical=0, polar=0, coast=0;
    for (int i=0;i<continentHeight;++i) {
        const auto row=s.rows[i];
        const int n=std::popcount(row);
        land+=n;
        if (std::abs(sine(i))<398*32) tropical+=n;
        if (std::abs(sine(i))>917*32) polar+=n;
        const auto north=i>0?s.rows[i-1]:row;
        const auto south=i+1<continentHeight?s.rows[i+1]:row;
        coast+=std::popcount(row & ~(std::rotl(row,1)&std::rotr(row,1)&north&south));
    }
    const auto ratio=[](int n,int d) { return d?(1000*n+d/2)/d:0; };
    s.landPermille=ratio(land,continentWidth*continentHeight);
    s.tropicalLandPermille=ratio(tropical,land);
    s.polarLandPermille=ratio(polar,land);
    s.coastPermille=ratio(coast,land);
    s.weatheringFactorPermille=std::clamp(1000+(s.landPermille-290)+
        (s.tropicalLandPermille-375)+(s.coastPermille-300)/2,0,2000);
    s.albedoOffsetPermille=std::clamp((s.landPermille-290)/8+(s.polarLandPermille-63)/4,-40,40);
}
} // namespace continent_detail

inline Continents startContinents(const Interior& p) {
    if (p.tick!=0) throw std::invalid_argument("Expected initial interior");
    continent_detail::validate(p);
    Continents s{};
    s.motionPermille=p.mobilityPermille?p.tectonicPermille:0;
    continent_detail::raster(s,p);
    return s;
}

// GPU-TWIN: exempt — diagnostic strip masks for a single offline scenario, no spatial solver.
inline void advanceContinents(Continents& s,const Interior& p,int tick) {
    if (tick<1 || tick>512 || s.tick!=tick-1 || p.tick!=tick)
        throw std::invalid_argument("Expected matching next interior tick in 1..512");
    continent_detail::validate(p);
    if (p.mobilityPermille) {
        // Like Interior::drift, use the opening tectonic rate for this interval.
        s.phaseMilliDeg=(s.phaseMilliDeg+s.motionPermille)%360000;
        continent_detail::raster(s,p);
    }
    s.motionPermille=p.mobilityPermille?p.tectonicPermille:0;
    s.tick=tick;
}

inline std::string landMap(const Continents& s) {
    std::string out;
    out.reserve((continentWidth+1)*continentHeight-1);
    for (int i=0;i<continentHeight;++i) {
        if (i) out.push_back('\n');
        for (int j=0;j<continentWidth;++j) out.push_back((s.rows[i]>>j)&1?'#':'.');
    }
    return out;
}

} // namespace aiverse::genesis
