#pragma once
#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis {

struct ChemicalWork {
    // All four energies are per mmol of carbon. Zero deltas are placeholders
    // when the state cannot be evaluated (valid == 0).
    int valid=0, carbonJ=0, methaneJ=0, carbonDeltaMilliJ=0, methaneDeltaMilliJ=0;
    bool operator==(const ChemicalWork&) const = default;
};

namespace chemical_work_detail {
struct Knot { int milliK, value; };

// Linear interpolation rounded up. Only water below 280 K uses the first
// segment's extension. The caller limits the range to 271.15 .. 400 K in cold mode.
template<std::size_t N>
inline int interpolate(const Knot (&points)[N],int t) {
    std::size_t i=1;
    while (i+1<N && t>points[i].milliK) ++i;
    const auto a=points[i-1], b=points[i];
    const auto d=std::int64_t(b.value-a.value)*(t-a.milliK);
    const int width=b.milliK-a.milliK;
    return a.value+int(d/width)+(d%width>0);
}

// Inputs 1..10^7. Reduce to [1,2), then ln(x) = 2 atanh((x-1)/(x+1)).
// The argument is < 1/3. All products fit in signed 64 bits.
inline std::int64_t logNano(int n) {
    constexpr std::int64_t scale=1000000000;
    const int exponent=int(std::bit_width(unsigned(n)))-1;
    const int power=1<<exponent;
    const auto z=scale*(n-power)/(n+power);
    const auto z2=z*z/scale;
    auto series=z, term=z;
    for (int i=3;i<=19;i+=2) {
        term=term*z2/scale;
        series+=term/i;
    }
    return 693147181LL*exponent+2*series;
}
} // namespace chemical_work_detail

// GPU-TWIN: exempt — two scalar work ceilings for an offline box, no spatial solver.
inline ChemicalWork chemicalWorkLimit(int temperatureMilliK,int pressurePa,int co2Mmol,
                                      int h2Mmol,int ch4Mmol,int waterActivityPermille,
                                      int inertMmol=1000000,bool coldLiquid=false) {
    using namespace chemical_work_detail;
    const int t=temperatureMilliK;
    if (t<1 || t>1200000 || pressurePa<0 || pressurePa>10000000 ||
        waterActivityPermille<0 || waterActivityPermille>1000 || inertMmol<1 || inertMmol>1000000)
        throw std::invalid_argument("Invalid chemical work state");
    for (int n:{co2Mmol,h2Mmol,ch4Mmol})
        if (n<0 || n>3000000) throw std::invalid_argument("Invalid chemical work inventory");
    if (t<(coldLiquid?271150:273160) || t>400000 || !waterActivityPermille || !co2Mmol || h2Mmol<2) return {};

    // Pure-water saturation pressure (Pa), IAPWS auxiliary equation,
    // rounded upward at the knots. See docs/chemical-work.md.
    // Sub-triple-point knots follow Murphy & Koop (2005), eq. 10 for
    // liquid water. The JANAF liquid standard state below 280 K is estimated.
    constexpr Knot saturation[]={
        {271150,528},{271650,548},{272150,569},{272650,590},
        {273160,612},{275000,699},{280000,992},{285000,1389},{290000,1920},
        {295000,2622},{298150,3170},{300000,3537},{305000,4720},{310000,6232},
        {315000,8146},{320000,10547},{325000,13533},{330000,17214},{335000,21719},
        {340000,27190},{345000,33785},{350000,41684},{355000,51082},{360000,62195},
        {365000,75261},{370000,90536},{375000,108300},{380000,128853},{385000,152518},
        {390000,179643},{395000,210595},{400000,245766}
    };
    const int vapour=(interpolate(saturation,t)*waterActivityPermille+999)/1000;
    const int dry=pressurePa-vapour;
    if (dry<=0) return {};

    // Standard formation Gibbs energies (J/mol = mJ/mmol) from NIST-JANAF.
    constexpr Knot co2[]={{200000,-394085},{298150,-394389},{300000,-394394},{400000,-394675}};
    constexpr Knot methane[]={{250000,-54536},{298150,-50768},{300000,-50618},
                              {350000,-46445},{400000,-42054}};
    constexpr Knot water[]={{280000,-240123},{298150,-237141},{300000,-236839},
                            {320000,-233598},{340000,-230396},{360000,-227231},{400000,-221006}};
    const int standardC=2*interpolate(water,t)-interpolate(co2,t);
    const int total=inertMmol+co2Mmol+h2Mmol+ch4Mmol;
    const auto common=logNano(dry)-logNano(100000)-logNano(total);
    const auto hydrogen=common+logNano(h2Mmol);
    const auto carbonQ=2*(logNano(waterActivityPermille)-logNano(1000))-
                       (common+logNano(co2Mmol))-2*hydrogen;
    // A one-mmol product floor keeps the first methane step finite.
    const auto methaneQ=carbonQ+common+logNano(std::max(1,ch4Mmol))-2*hydrogen;
    const auto rt=(8314462618LL*t+500000000)/1000000000; // 1000 R T
    auto correction=[&](std::int64_t logQ) {
        constexpr std::int64_t scale=1000000000000;
        const auto numerator=rt*logQ;
        return int(numerator/scale)+(numerator%scale>0);
    };
    ChemicalWork result;
    result.valid=1;
    result.carbonDeltaMilliJ=standardC+correction(carbonQ);
    result.methaneDeltaMilliJ=standardC+interpolate(methane,t)+correction(methaneQ);
    result.carbonJ=std::clamp(-result.carbonDeltaMilliJ/1000,0,80);
    if (h2Mmol>=4) result.methaneJ=std::clamp(-result.methaneDeltaMilliJ/1000,0,131);
    return result;
}

} // namespace aiverse::genesis
