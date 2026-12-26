#pragma once
// GENESIS, what a carrier stands on: wheels, belts, legs, a creeping skin or rollers, how many, how large and of what, found by trying. It sinks into the ground until the ground bears it, and what the
// ground is pressed in for is the force it goes against. docs/cart.md
//
//   const auto g=under::seek(then, under::soil(then), under::Gear::Belt, {.kg=4000, .mps=3, .yearKm=5000});      // g.known; g.drag: share of its weight; g.pressPa: on the ground
//   under::going(under::soil(then), {.gear=under::Gear::Leg, .count=6, .radiusM=.15}, weightN);                  // of a given one: drag and pressure
#include "Cabin.h"
#include "Dig.h"

namespace aiverse::genesis::under {
using goods::Make; using nation::Said;
enum class Gear : std::uint8_t { Wheel, Belt, Leg, Skin, Log }; inline constexpr int kGears=5;
inline constexpr std::array<Said,kGears> kGearSaid{{{"колёса","wheels"},{"гусеницы","belts"},{"ноги","legs"},{"кожа, которая ползёт","a creeping skin"},{"катки","rollers"}}};
/// stiff: Pa for every metre it is pressed in; most: Pa it bears before it gives way sidewards; rough: metres of the bumps on it; broad: of what is laid for them to run on; step: what lies in the way, which it has to get over.
struct Soil { double stiff=8e6, most=2e5, rough=.004, broad=1e9, step=.1; };
// The ground of the place. Rain that does not dry up again, and warmth, turn rock into clay; where it is dry the grains stay whole and hold each other by their angle alone, and that weighs less on a small world.
// Water takes the hold out of clay, roots give some back, a mat of moss or humus is light and soft; under frost all of it is stone. What it bears before it gives way sidewards is Terzaghi's sum for a foot a hand wide.
// GIVEN(soils): in the uppermost hand of ground two thirds of what holds deeper down; it gives way when it is pressed in by four hundredths of a metre; roots add three thousand pascal. Grains and clay as in Dig.h.
inline Soil soil(const goods::Then& t) {
    const auto& g=t.state.ground; const auto mix=[](double a, double b, double q) { return a+(b-a)*q; }; const double dries=58.9*std::clamp(g.homeC,1.,35.), wet=g.rainMm/(g.rainMm+dries), warm=std::clamp(g.homeC/25,0.,1.), clay=std::clamp(1.1*wet*warm,0.,.6), sand=std::clamp(1-1.7*wet,0.,1-clay), loam=1-clay-sand, mat=std::clamp(.5*g.mats,0.,1.);
    const auto S=dig::soil(dig::Kind::Sand), L=dig::soil(dig::Kind::Loam), C=dig::soil(dig::Kind::Clay); double holds=(sand*S.cohesion+loam*L.cohesion+clay*C.cohesion)*2/3*(1-.7*std::pow(wet,.5)), leans=sand*S.friction+loam*L.friction+clay*C.friction, dense=sand*S.density+loam*L.density+clay*C.density; holds=holds*(1-.5*mat)+3e3*std::clamp(g.trees+g.grass,0.,1.); leans*=1-.25*mat; dense*=1-.4*mat;
    if (g.homeC<-3 && wet>.1) { holds=dig::soil(dig::Kind::Frozen).cohesion; leans=.6; } const double up=leans+std::sqrt(1+leans*leans), Nq=std::exp(3.14159265*leans)*up*up, Nc=(Nq-1)/leans, Nw=2*(Nq+1)*leans, wide=.1; const double bears=1.3*holds*Nc+.4*dense*std::max(g.gravityG,.02)*9.80665*wide*Nw;
    const double most=std::clamp(std::exp(mix(std::log(bears),std::log(3e6),std::clamp(g.rock,0.,1.)*.6)),1e4,3e6); return {most/.04,most,.006+.008*std::clamp(g.rock,0.,1.)};
}
inline constexpr Soil kPaved{2e9,3e6,.004,1e9,.03}, kRailed{4e11,4e8,.0005,.07,0};
/// radiusM: of a wheel, a roller, the ends of a belt, a sole; wideM: how broad each is; longM: what of a belt or a skin lies on the ground; thickM: of the rim, the belt; kg: of all of them.
struct Under { bool known=false; Gear gear=Gear::Wheel; int make=0, count=4; double radiusM=.4, wideM=.08, longM=0, thickM=.02, axleM=.02, kg=0, drag=0, pressPa=0, sinkM=0, work=1e30; };
struct Ask { double kg=1000, mps=2, yearKm=5000, wideM=1.4, longM=2.5, tallM=1.7, watt=0, haul=0; int count=0; };      // of all of it with its load; wideM, longM: of what stands on it; watt: work a year for a watt, 0: what a beast and who leads it cost; haul: what a kg costs a year to be carried; count: so many, 0: as many as is best

// GIVEN(gear-loss): what bends in it: of a belt six hundredths of the weight, and the wheels it runs round weigh an eighth of what they bear; of a leg that swings a tenth, of a skin a third, of a roller that is laid before it a hundredth.
inline constexpr std::array<double,kGears> kLoss{.002,.06,.10,.33,.01};
/// How a given one goes under so many N: how deep it sinks, how hard it presses, what force it asks.
inline Under going(const Soil& s, Under u, double newton) {
    const double P=newton/std::max(u.count,1); double z=0, back=0; switch (u.gear) {
        case Gear::Wheel: case Gear::Log: z=std::pow(1.5*P/(u.wideM*s.stiff*std::sqrt(2*u.radiusM)),2/3.); u.pressPa=P/(u.wideM*std::max(std::sqrt(2*u.radiusM*z),1e-4)); back=u.count*u.wideM*s.stiff*z*z/2+newton*s.rough/2/u.radiusM; break;      // a track is pressed in all along; over a bump the higher the wheel the less it is lifted
        case Gear::Belt: u.pressPa=P/(u.wideM*u.longM); z=u.pressPa/s.stiff; back=u.count*u.wideM*s.stiff*z*z/2; break;
        case Gear::Leg: { const double sole=3.1416*u.radiusM*u.radiusM; u.pressPa=2*P/sole; z=u.pressPa/s.stiff; back=newton*z/2/std::max(4*u.radiusM,.3); break; }      // half of them stand at a time, and only where they stand is it pressed in
        case Gear::Skin: u.pressPa=newton/(u.wideM*u.longM); z=u.pressPa/s.stiff; back=0; break; }
    u.sinkM=z; u.drag=back/std::max(newton,1.)+kLoss[std::size_t(u.gear)]; return u;
}
/// Of all sizes the one that takes the least work of a year: its stuff and hands, its weight carried along and the force it goes against.
inline Under seek(const goods::Then& t, const Soil& s, Gear gear, const Ask& a, double gravityG) {
    const double g=std::max(gravityG,.03)*9.80665, N=a.kg*g, ease=std::pow(.8,std::min(t.craft(),12.))/cabin::kHours, life=t.state.art(phenomena::Art::Life); Under best; const int stiff=cabin::stiffest(t,a.haul); if (stiff<0) return best;
    for (int k=0;k<goods::kMakes;++k) { const auto& m=t.stuff[std::size_t(k)]; const auto& way=cabin::kWays[std::size_t(k)]; if (m.price<=0 || m.pa<=0 || way.bends<=0 || Make(k)==Make::Glass || Make(k)==Make::Earth || (Make(k)==Make::Living && life<4)) continue; if ((gear==Gear::Wheel || gear==Gear::Log) && (m.hard<2.5e7 || Make(k)==Make::Reed)) continue; if (gear==Gear::Belt ? way.bends<.02 && m.pa<2e8 : gear==Gear::Skin ? Make(k)!=Make::Living : way.limp) continue;
        const double bears=m.pa/cabin::kSafe, year=m.price*(1/std::max(m.lasts,.3)+1/t.patience);
        for (const int count:{2,4,6,8}) { if (a.count && count!=a.count) continue; if ((gear==Gear::Belt && count!=2) || (gear==Gear::Leg && count<4) || (gear==Gear::Skin && count!=2)) continue;
            for (const double r:{.04,.06,.09,.13,.18,.25,.35,.5,.7,1.}) for (const double b:{.02,.035,.06,.1,.17,.28,.45}) { if (r>.45*a.tallM || b*2>a.wideM*.8 || b>s.broad || (gear!=Gear::Leg && gear!=Gear::Skin && r<1.2*s.step)) continue; Under u; u.gear=gear; u.make=k; u.count=count; u.radiusM=r; u.wideM=b; const double P=2*N/count; double hands=0;      // it swings, so each may bear double
                if (gear==Gear::Wheel || gear==Gear::Log) { if (count>2 && 2*r*(count/2)>a.longM*1.05) continue; u.thickM=std::max(std::sqrt(.75*P*r/(b*bears)),way.least); const double web=std::max({P/(bears*2*r),r/60,way.least}); if (u.thickM>.6*r || a.mps*a.mps*s.rough*1.2/r>4*g) continue;      // over bumps a small wheel leaps
                    u.axleM=std::cbrt(4*P*(b+.05)/(3.1416*t.stuff[std::size_t(stiff)].pa/cabin::kSafe)); u.kg=count*m.dense*(6.283*r*b*u.thickM+3.1416*r*r*web)+(count/2)*3.1416*u.axleM*u.axleM*a.wideM*t.stuff[std::size_t(stiff)].dense; hands=count*(2+4*r); }
                else if (gear==Gear::Belt) { u.longM=.85*a.longM; if (2*r>u.longM*.5 || b<.1) continue; u.thickM=std::max({std::sqrt(.75*(N*2/12)*.25/(b*bears)),way.least,.004}); u.axleM=r*.2; u.kg=2*m.dense*(2*u.longM+6.283*r)*b*u.thickM*1.6+.12*a.kg; hands=60; }
                else if (gear==Gear::Leg) { if (b>.07 || r>.3) continue; const double high=.6*a.tallM; u.longM=high; u.wideM=std::cbrt(4*(2*P)*high*.35/(3.1416*bears)); if (u.wideM>.2) continue; u.thickM=u.wideM; u.kg=count*m.dense*(3.1416*u.wideM*u.wideM*high*.8+3.1416*r*r*.03); hands=count*12; }
                else { u.longM=a.longM; u.wideM=a.wideM*.9; u.thickM=std::max(.02,std::sqrt(N*2/(u.longM*u.wideM)/bears)*.1); u.kg=m.dense*u.longM*u.wideM*u.thickM*3; hands=80; }
                u=going(s,u,(a.kg+u.kg)*g); if (u.pressPa>s.most || u.sinkM>.4*r) continue; const double watts=u.drag*(a.kg+u.kg)*g*a.mps; u.work=u.kg*(year+a.haul)+ease*hands*(1/8.+1/t.patience)+watts*(a.watt>0 ? a.watt : .3/500)*a.yearKm/std::max(a.mps*3.6,.1)/8766; if (u.work<best.work) { best=u; best.known=true; } } } }
    return best;
}
} // namespace aiverse::genesis::under
