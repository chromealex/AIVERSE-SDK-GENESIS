#include "Solvents.h"
#include <algorithm>
#include <cstdint>
#include <span>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
struct Point { int milliK, pa; };

// Pure-fluid saturation data from NIST Chemistry WebBook SRD 69.
// See docs/solvents.md for sources, knot selection and limits.
constexpr Point water[] = {
    {273160,612}, {276328,768}, {279497,958}, {282665,1189}, {285834,1467},
    {289002,1802}, {292699,2275}, {296395,2853}, {300091,3556}, {303788,4405},
    {307484,5425}, {311709,6836}, {315933,8554}, {320158,10631}, {324383,13127},
    {329135,16521}, {333888,20637}, {338640,25596}, {343921,32256}, {349202,40325},
    {355010,51101}, {360819,64194}, {367156,81559}, {373493,102665}, {380358,130438},
    {387222,164128}, {394615,208071}, {402008,261177}, {409929,329782}, {418378,418305},
    {427356,532320}, {436861,678814}, {446894,866481}, {457455,1106050}, {468545,1410677},
    {480162,1796364}, {492308,2282451}, {505509,2920035}, {519239,3720158}, {534025,4759300},
    {549867,6104775}, {566237,7782231}, {583663,9934328}, {584191,10006000},
};
constexpr Point ammonia[] = {
    {195500,6058}, {198500,7673}, {201500,9642}, {204500,12023}, {207500,14883},
    {210500,18297}, {214000,23089}, {217500,28886}, {221000,35848}, {225000,45452},
    {229000,57086}, {233000,71059}, {237500,89996}, {242000,112843}, {247000,143501},
    {252000,180519}, {257500,229661}, {263000,288871}, {269000,366560}, {275500,468283},
    {282000,590759}, {289000,748963}, {296500,952687}, {304500,1214075}, {313000,1548076},
    {322000,1972952}, {331500,2510887}, {342000,3225849}, {353000,4127822}, {365000,5314193},
    {377500,6806460}, {390500,8680876}, {398500,10026160},
};
constexpr Point methane[] = {
    {90700,11705}, {92200,14149}, {94200,18037}, {96200,22744}, {98200,28389},
    {100200,35099}, {102200,43010}, {104700,54806}, {107200,69000}, {109700,85904},
    {112700,110230}, {115700,139527}, {118700,174415}, {122200,223041}, {125700,281205},
    {129700,360749}, {133700,455825}, {138200,583467}, {143200,753872}, {148200,957712},
    {153700,1224803}, {159700,1572998}, {166200,2024745}, {173200,2608516}, {180700,3361607},
    {188200,4271428}, {190200,4546926},
};

// GPU-TWIN: exempt — bounded lookup for one offline sample, no spatial field.
bool supportsLiquid(std::span<const Point> curve,int t,int p) {
    // A conservative cold cutoff substitutes for the pressure-dependent
    // freezing line. Never extrapolate beyond the last saturation sample.
    if (t<curve.front().milliK || t>curve.back().milliK) return false;
    const auto hi=std::lower_bound(curve.begin(),curve.end(),t,
                                  [](Point point,int value){return point.milliK<value;});
    if (t==hi->milliK) return p>=hi->pa;
    const auto& lo=*(hi-1);
    // Compare ambient pressure against interpolated saturation pressure.
    // Products can exceed 32 bits. Cross multiply to avoid rounding down.
    return std::int64_t(p-lo.pa)*(hi->milliK-lo.milliK)>=
           std::int64_t(t-lo.milliK)*(hi->pa-lo.pa);
}
} // namespace

Triplet liquidInventory(int temperatureMilliK,int pressurePa,Triplet inventory) {
    if (temperatureMilliK<1 || temperatureMilliK>1200000 || pressurePa<0 || pressurePa>10000000)
        throw std::invalid_argument("Invalid solvent temperature or pressure");
    constexpr std::array<std::span<const Point>,3> curves={water,ammonia,methane};
    for (std::size_t i=0;i<inventory.size();++i) {
        if (inventory[i]<0 || inventory[i]>1000)
            throw std::invalid_argument("Expected solvent inventory in 0..1000");
        if (!supportsLiquid(curves[i],temperatureMilliK,pressurePa)) inventory[i]=0;
    }
    return inventory;
}
} // namespace aiverse::genesis
