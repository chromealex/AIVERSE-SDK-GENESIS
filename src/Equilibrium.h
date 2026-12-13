#pragma once
#include "SpeciationData.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <vector>

namespace aiverse::genesis {
struct Activity {
    std::string_view species;
    int log10Milli; // 1000 log10(a), dimensionless activity a > 0
};
struct EquilibriumTerm {
    std::string_view species;
    int coefficient; // negative on the left, positive on the right
};

// GPU-TWIN: exempt — offline reference catalog lookup, no simulation update.
inline std::vector<std::size_t> equilibriumIndices(std::string_view symbol) {
    std::vector<std::size_t> matches;
    if (symbol.empty() || symbol.size()>2 || symbol.find(' ')!=symbol.npos) return matches;
    for (std::size_t i=0;i<equilibria.size();++i) {
        auto list=equilibria[i].symbols;
        while (!list.empty()) {
            const auto space=list.find(' ');
            if (list.substr(0,space)==symbol) {
                matches.push_back(i);
                break;
            }
            if (space==list.npos) break;
            list.remove_prefix(space+1);
        }
    }
    return matches;
}

inline std::vector<EquilibriumTerm> equilibriumTerms(std::size_t index) {
    if (index>=equilibria.size()) return {};
    const auto eq=equilibria[index].equation;
    const auto split=eq.find(" = ");
    if (split==eq.npos) return {};
    std::vector<EquilibriumTerm> terms;
    // The audited export separates terms with spaces on both sides of +.
    // Charge suffixes such as H+ or CO3-2 belong to the species name.
    auto parse=[&](std::string_view side,int sign) {
        while (!side.empty()) {
            const auto sep=side.find(" + ");
            auto name=side.substr(0,sep);
            int multiplier=1;
            const auto first=name.find_first_not_of("0123456789");
            if (first==name.npos) return false;
            if (first) {
                const auto n=std::from_chars(name.data(),name.data()+first,multiplier);
                if (n.ec!=std::errc{} || multiplier<1 || multiplier>10000) return false;
                name.remove_prefix(first);
            }
            if (name.find_first_of(" =")!=name.npos || terms.size()>=64) return false;
            terms.push_back({name,sign*multiplier});
            if (sep==side.npos) return true;
            side.remove_prefix(sep+3);
        }
        return false;
    };
    if (!parse(eq.substr(0,split),-1) || !parse(eq.substr(split+3),1)) return {};
    return terms;
}

// GPU-TWIN: exempt — a single diagnostic over a small, explicit activity list.
// Return 1000 log10(Q/K), rounded to the nearest integer. Never infer an
// activity from a total elemental inventory or silently set water to unity.
inline std::optional<int> equilibriumOffsetMilli(std::size_t index,std::span<const Activity> activities,
                                                 int temperatureMilliK,int pressurePa) {
    if (temperatureMilliK!=298150 || pressurePa!=101325 || activities.empty() ||
        activities.size()>64) return std::nullopt;
    const auto terms=equilibriumTerms(index);
    if (terms.empty()) return std::nullopt;
    std::int64_t logQ=0;
    for (const auto& term:terms) {
        const auto match=std::find_if(activities.begin(),activities.end(),
                                       [&](const Activity& a){return term.species==a.species;});
        if (match==activities.end() || match->log10Milli< -1000000 || match->log10Milli>1000000)
            return std::nullopt;
        logQ+=std::int64_t(term.coefficient)*match->log10Milli;
    }
    for (const auto& a:activities) {
        if (std::none_of(terms.begin(),terms.end(),[&](const auto& t){return a.species==t.species;}) ||
            std::count_if(activities.begin(),activities.end(),
                          [&](const auto& b){return a.species==b.species;})!=1)
            return std::nullopt;
    }
    const double offset=std::round(double(logQ)-1000*equilibria[index].logK);
    if (!std::isfinite(offset) || offset<std::numeric_limits<int>::min() ||
        offset>std::numeric_limits<int>::max()) return std::nullopt;
    return static_cast<int>(offset);
}
} // namespace aiverse::genesis
