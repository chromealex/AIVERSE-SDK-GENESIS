#pragma once
#include "SpeciationData.h"
#include <algorithm>
#include <cstdint>

namespace aiverse::genesis {
struct Carbonate {
    int valid=0, phMilli=0;
    int co2Mmol=0, bicarbonateMmol=0, carbonateMmol=0;
    int residualNano=0; // signed charge mismatch in neq/L before reporting quantisation
};

namespace carbonate_detail {
using I=std::int64_t;
inline constexpr I unit=100000000; // 1e-8 pH units
constexpr I catalogPK(std::string_view equation) {
    for (std::size_t i=0;i<minteqCount;++i)
        if (equilibria[i].equation==equation)
            return static_cast<I>(equilibria[i].logK*unit+(equilibria[i].logK<0?-0.5:0.5));
    return 0;
}
inline constexpr I pK2=catalogPK("H+ + CO3-2 = HCO3-");
inline constexpr I pK1=catalogPK("2H+ + CO3-2 = H2CO3")-pK2;
inline constexpr I pKw=-catalogPK("H2O = OH- + H+");
static_assert(pK1==635200000 && pK2==1032900000 && pKw==1399700000);

// round(1e8 * (pK(T)-pK(25 C))) at 0..50 C, USGS table A2 (see docs/carbonate.md).
struct Shift { I first,second,water; };
inline constexpr Shift shifts[]={
    {22669756,29971730,94256529},{21345521,28424789,89963324},{20061609,26910213,85718809},
    {18817202,25427514,81522241},{17611505,23976218,77372893},{16443736,22555857,73270052},
    {15313135,21165974,69213018},{14218959,19806119,65201108},{13160481,18475852,61233652},
    {12136992,17174742,57309993},{11147800,15902365,53429488},{10192227,14658306,49591505},
    {9269612,13442157,45795428},{8379310,12253519,42040651},{7520688,11091999,38326581},
    {6693130,9957212,34652635},{5896033,8848781,31018244},{5128809,7766336,27422849},
    {4390881,6709513,23865903},{3681686,5677954,20346868},{3000676,4671310,16865217},
    {2347313,3689238,13420434},{1721072,2731399,10012012},{1121438,1797462,6639456},
    {547911,887102,3302278},{0,0,0},{-522775,-864158,-3267846},
    {-1020883,-1705679,-6501720},{-1494782,-2524866,-9702073},{-1944921,-3322016,-12869347},
    {-2371737,-4097420,-16003977},{-2775660,-4851364,-19106387},{-3157107,-5584131,-22176996},
    {-3516489,-6295995,-25216215},{-3854207,-6987229,-28224445},{-4170652,-7658100,-31202081},
    {-4466208,-8308869,-34149512},{-4741249,-8939793,-37067118},{-4996142,-9551125,-39955272},
    {-5231245,-10143115,-42814341},{-5446910,-10716006,-45644686},{-5643479,-11270038,-48446659},
    {-5821288,-11805447,-51220608},{-5980665,-12322466,-53966873},{-6121931,-12821321,-56685791},
    {-6245401,-13302237,-59377688},{-6351382,-13765434,-62042888},{-6440174,-14211129,-64681708},
    {-6512071,-14639534,-67294460},{-6567363,-15050859,-69881450},{-6606329,-15445310,-72442978},
};

// 10^-x times 1e16. Tabulated factors round(3e9 * 10^(-2^i/1e8)).
// Every product is <= 9e18. No dependence on host libm or rounding mode.
inline I power(I x) {
    constexpr I factors[]={
        2999999931,2999999862,2999999724,2999999447,2999998895,2999997790,2999995579,
        2999991158,2999982316,2999964633,2999929265,2999858533,2999717072,2999434170,
        2998868447,2997737320,2995476348,2990959516,2981946276,2964001197,2928434366,
        2858575945,2723818810,2473062970,2038680152,1385405587,639782880};
    constexpr I scale=3000000000;
    I v=scale;
    for (I bits=x%unit,i=0;bits;bits/=2,++i)
        if (bits&1) v=(v*factors[i]+scale/2)/scale;
    v=(v*10000000+1)/3;
    for (I i=x/unit;i>0;--i) v=(v+5)/10;
    return v;
}

// GPU-TWIN: exempt — one scalar offline equilibrium query, no spatial update.
// total and alkalinity use 1e-10 mol/L and eq/L (or per kg for seawater).
inline Carbonate partition(int carbon,I total,I alkalinity,I k1,I k2,I kw,I density=100000000) {
    struct Solution { I neutral,bicarb,sum,residual; };
    auto evaluate=[&](I ph) {
        // Relative concentrations normalised to the largest form.
        const I largest=std::max({k1-ph,I(0),ph-k2});
        auto fraction=[&](I logRatio){ return (power(largest-logRatio)+500000)/1000000; };
        const I x=fraction(k1-ph), y=fraction(0), z=fraction(ph-k2), sum=x+y+z;
        const I charge=(total*(y+2*z)+sum/2)/sum;
        return Solution{x,y,sum,(charge-alkalinity)*1000000+power(kw-ph)-power(ph)};
    };
    I lo=0,hi=kw;
    while (lo<hi) {
        const I mid=(lo+hi)/2;
        if (evaluate(mid).residual<0) lo=mid+1;
        else hi=mid;
    }
    const auto s=evaluate(lo);
    if (s.residual>10000000 || s.residual< -10000000) return {};
    const I residual=s.residual*density/100000000; // back to per litre
    // Round cumulative boundaries so that the reported stocks conserve carbon.
    const int neutral=int((carbon*s.neutral+s.sum/2)/s.sum);
    const int firstTwo=int((carbon*(s.neutral+s.bicarb)+s.sum/2)/s.sum);
    return {1,int((lo+50000)/100000),neutral,firstTwo-neutral,carbon-firstTwo,
            int((residual+(residual<0?-5000000:5000000))/10000000)};
}

inline Carbonate solve(int carbon,int volume,int alk,int temperature) {
    if (carbon<0 || carbon>3000000 || volume<1000 || volume>100000000 ||
        carbon>10*volume || alk<0 || alk>10000 ||
        temperature<273150 || temperature>323150) return {};
    const int t=temperature-273150;
    const auto a=shifts[t/1000], b=shifts[std::min(t/1000+1,50)];
    const auto interpolate=[&](I x,I y){ return x+(y-x)*(t%1000)/1000; };
    const I k1=pK1+interpolate(a.first,b.first), k2=pK2+interpolate(a.second,b.second);
    const I kw=pKw+interpolate(a.water,b.water);
    const I total=(I(carbon)*10000000+volume/2)/volume; // 1e-10 M
    return partition(carbon,total,I(alk)*10000,k1,k2,kw);
}
} // namespace carbonate_detail

inline Carbonate carbonateState(int carbonMmol,int volumeL,int alkalinityMicroEqL,int temperatureMilliK) {
    return carbonate_detail::solve(carbonMmol,volumeL,alkalinityMicroEqL,temperatureMilliK);
}
} // namespace aiverse::genesis
