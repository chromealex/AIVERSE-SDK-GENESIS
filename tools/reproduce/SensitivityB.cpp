// ROADMAP 2e. One-at-a-time stress tests of the catalogue clocks, with the
// Earth posterior held fixed. These are scenarios, not calibrated corrections.
#include "ExoplanetBiosphere.h"
#include <cstdio>

namespace ex=aiverse::genesis::exoplanet;
namespace bio=ex::biosphere;

// A deliberately pessimistic transfer of the dry Ben2 residual to wet terrain.
// Remove only marginal thaws on locked, CO2-dominated worlds. Omit the same
// interval from all three clocks. Never change the atmospheric loss date.
static bio::Track marginalThaw(ex::Input in,const bio::Track& base) {
    auto t=base;
    in.errors.clear();
    for (std::size_t i=1;i<t.age.size();++i) {
        if (base.liquid[i]==base.liquid[i-1]) {
            t.liquid[i]=t.liquid[i-1];
            t.light[i]=t.light[i-1];
            t.oxygen[i]=t.oxygen[i-1];
            continue;
        }
        in.atAgeGyr=t.age[i];
        const auto p=ex::derive(in);
        const bool remove=ex::value(p,"locked") && ex::value(p,"carbonDioxidePpm")>=500000
                          && ex::value(p,"warmestK")<=273+25;
        auto update=[&](auto& clock,const auto& original) {
            clock[i]=clock[i-1]+(remove ? 0 : original[i]-original[i-1]);
        };
        update(t.liquid,base.liquid);
        update(t.light,base.light);
        update(t.oxygen,base.oxygen);
    }
    t.liquidGyr=t.liquid.back();
    t.lightGyr=t.light.back();
    return t;
}

static void report(const char* planet,const char* scenario,const bio::Track& t) {
    for (auto h:{bio::Hypothesis::gated,bio::Hypothesis::hard}) {
        const auto result=bio::predict(t,bio::defaultPosterior(h),bio::Settings{},t.nowGyr,false);
        std::printf("%s,%s,%s,%.6g,%.6g,%.6g,%.6g,%.6g,%.6g\n",planet,scenario,bio::name(h),
                    t.liquidGyr,t.lightGyr,result.steps[bio::oxygen].byNow,
                    result.steps[bio::animals].byNow,result.steps[bio::animals].ever,
                    result.steps[bio::intelligence].ever);
    }
}

int main() {
    std::puts("planet,scenario,hypothesis,liquid_gyr,light_gyr,oxygen_now,animals_now,animals_ever,intelligence_ever");
    for (const auto& entry:ex::entries) {
        const auto planet=entry.make();
        const auto base=bio::track(planet);
        report(entry.id,"baseline",base);
        // Fit with LTT 1445 A b excluded (docs/validation.md, leave-one-out).
        auto held=planet;
        held.shorelineScale=2.24;
        held.shorelineExponent=3.25;
        held.saturationExponent=1.5;
        report(entry.id,"without_ltt",bio::track(held));
        if (planet.teffK<4000) {
            // How much could change over a flux interval the size of the
            // 3400 K outer-edge discrepancy? Move a twin inwards at fixed star.
            for (double edge:{0.2695,0.2962}) {
                auto twin=planet;
                twin.semiMajorAU*=std::sqrt(0.244/edge);
                twin.periodDays=ex::unknown;
                report(entry.id,edge<0.28 ? "thaw_flux" : "column_flux",bio::track(twin));
            }
            report(entry.id,"marginal_thaw",marginalThaw(planet,base));
        }
        std::fflush(stdout);
    }
    return std::ferror(stdout) ? 1 : 0;
}
