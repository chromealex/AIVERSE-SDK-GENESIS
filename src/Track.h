#pragma once
// GENESIS, the smooth way under wheels with a rim: how thick its rail is, what lies across under it and how close, how deep the broken stone, so that the ground bears the heaviest wheel. Of all that hold, the one
// that takes the least work of a year. It lies on the ground all along: rises are dug through and hollows filled up. docs/cart.md
//
//   const auto w=track::seek(then, under::soil(then), {.wheelN=9000, .gaugeM=1.4, .rimM=.07, .rail=int(goods::Make::Iron)});      // w.known; w.stackM(): from the top of the rail to the ground
//   const auto g=track::grade(heights, 2., .02, w);                                                                    // heights of the ground every 2 m; g.shaped(x, y, h): what becomes of them; the bed lies on g.at(x)
#include "Under.h"

namespace aiverse::genesis::track {
using goods::Make;
struct Ask { double wheelN=5000, gaugeM=1.4, rimM=.07; int rail=int(Make::Iron); };      // gaugeM: between the middles of the rails; rimM: how broad a wheel is
/// Metres. sinkM: how deep the ties lie in the stone; overM: they reach so far past the rail to both sides; topM: half of the even top of the bed.
struct Track { bool known=false; int rail=0, tie=0; double gaugeM=0, railWideM=0, railHighM=0, tieLongM=0, tieWideM=0, tieHighM=0, stepM=0, overM=0, sinkM=0, bedM=0, topM=0, work=1e30; double stackM() const { return railHighM+tieHighM-sinkM+bedM; } };

// GIVEN(track-bed): broken stone weighs 1.7 t/m3, costs a thirtieth of the work of a stone that is shaped, bears 400 kPa under a tie and lies at a slope of one in a half more; a tie outlives nothing better than what it is of.
inline constexpr double kStoneKgM3=1700, kStoneWork=1/30., kStonePa=4e5, kFall=1.5;
inline Track seek(const goods::Then& t, const under::Soil& soil, const Ask& a) {
    Track best; const auto& r=t.stuff[std::size_t(a.rail)]; if (r.pa<=0) return best; const auto year=[&](const goods::Stuff& m) { return m.price*(1/std::max(m.lasts,.3)+1/t.patience); }; const auto& flint=t.of(Make::Flint); const double stone=(flint.price>0 ? year(flint) : year(r)*.1)*kStoneWork, P=2*a.wheelN;      // it sways, so a rail may bear double
    for (int k=0;k<goods::kMakes;++k) { const auto& m=t.stuff[std::size_t(k)]; if (m.price<=0 || m.pa<=0 || m.hard<5e6 || cabin::kWays[std::size_t(k)].limp || Make(k)==Make::Glass || Make(k)==Make::Flint || Make(k)==Make::Living || Make(k)==Make::Reed || Make(k)==Make::Crystal) continue;
        for (const double step:{.35,.45,.6,.8,1.05,1.4}) for (const double over:{.12,.2,.3,.45,.65}) for (const double wide:{.08,.12,.18,.26,.36}) { if (wide>.6*step || 2*over>a.gaugeM+over) continue; Track o; o.rail=a.rail; o.tie=k; o.gaugeM=a.gaugeM; o.stepM=step; o.overM=over; o.tieWideM=wide; o.tieLongM=a.gaugeM+2*over; if (P/(2*over*wide)>kStonePa) continue;
            o.railWideM=std::max(a.rimM,.02); o.railHighM=std::max(std::sqrt(6*P*step/4*cabin::kSafe/(o.railWideM*r.pa)),.02); o.tieHighM=std::max(std::sqrt(6*P*over/4*cabin::kSafe/(wide*m.pa)),.03); o.sinkM=.6*o.tieHighM;
            // Under a tie the load spreads by half a metre for every metre of depth, to both sides, until its neighbour's begins.
            o.bedM=.06; while (o.bedM<2 && P/(std::min(wide+o.bedM,step)*(2*over+o.bedM))>soil.most/cabin::kSafe) o.bedM+=.02; if (o.bedM>=2) continue; o.topM=o.tieLongM/2+.5*o.bedM+.08; const double stoneKg=(2*o.topM*(o.bedM+o.sinkM)+kFall*o.bedM*o.bedM)*kStoneKgM3;
            o.work=2*o.railWideM*o.railHighM*r.dense*year(r)+o.tieLongM*wide*o.tieHighM*m.dense/step*year(m)+stoneKg*stone; if (o.work<best.work) { best=o; best.known=true; } } }
    return best;
}
/// An even line over uneven ground, x from the middle: how high the ground is made for the bed to lie on.
struct Grade {
    double rise=0, high=0, halfM=1; double at(double x) const { return high+rise*x; }
    /// The ground of that place, h high, after the work: even under the bed, dug away or heaped up beside it as steep as earth lies.
    double shaped(double x, double y, double h) const { const double out=std::max(std::fabs(y)-halfM,0.)/kFall, z=at(x); return std::clamp(h,z-out,z+out); }
};
/// Through the ground as it is, no steeper than `most`: as much is dug from its rises as fills its hollows, so no earth is brought from afar.
inline Grade grade(const std::vector<double>& ground, double step, double most, const Track& w) {
    Grade g; g.halfM=w.topM+kFall*w.bedM+.25; const int n=int(ground.size()); if (n<2) return g; double sx=0, sh=0, all=0; for (int i=0;i<n;++i) { const double x=(i-(n-1)*.5)*step; sx+=x*x; sh+=x*ground[std::size_t(i)]; all+=ground[std::size_t(i)]; } g.rise=std::clamp(sh/sx,-most,most); g.high=all/n; return g;
}
} // namespace aiverse::genesis::track
