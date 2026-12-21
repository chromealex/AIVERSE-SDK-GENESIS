#pragma once
// ExoplanetOrganisms.h checked twice.
//
//   sites   places on Earth where people looked for life and found it, or did
//           not. The limits must allow the first and forbid the second. Two
//           Danakil micro ponds of Moors et al. are left out: cultures from
//           their area grew, but the paper does not say from which pond.
//   Apai    the four suitabilities Apai et al. (2025) publish for planets like
//           TRAPPIST-1 e and f. First their habitat model and limits are run
//           here, to see that the same number means the same thing; then the
//           same organisms meet this model's climate, so that what is left
//           between the two answers is the climate alone.
//
// Their habitat model is re-implemented from its description, not copied: the
// equilibrium temperature of a star of (5.53 +- 0.192) 1e-4 L_sun at a fixed
// orbit with a Bond albedo of 0.3 +- 0.13, plus a greenhouse. The article's text
// gives the greenhouse as a leaky layer, alpha = 0.77 +- 0.05, for both planets;
// the authors' published program (github.com/danielapai/QHF, commit 9932c48)
// adds 150 +- 30 K on e and 90 +- 15 K on f instead. Only the program gives the
// article's numbers.
//
// tests/ExoplanetOrganisms.cpp asserts the rows; `genesis_exoplanet --organisms`
// prints them as the tables of docs/organisms.md.
#include "ExoplanetCatalog.h"
#include "ExoplanetOrganisms.h"
#include "ExoplanetUncertainty.h"
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace aiverse::genesis::exoplanet::organisms::check {

// ---- places on Earth ------------------------------------------------------
struct Site {
    const char* name;
    const char* group;
    double celsius, activity, pressurePa, photons;
    bool alive;                      // what was found there
    bool knownMiss;                  // the limits here get it wrong, for the reason in `source`
    const char* source;
};

inline const std::vector<Site>& sites() {
    constexpr double air=101325, trench=1.09e8, sun=100;
    static constexpr const char* brine="Belilla et al. 2019, Nat. Ecol. Evol. 3, 1552: no cells, genes or cultures; water activity from Moors et al. 2023";
    static constexpr const char* acid="Belilla et al. 2019 and Moors et al. 2023 (Front. Microbiol. 14, 1134760): no active life; pH near -0.5, which these limits do not know";
    static const std::vector<Site> all{
        {"Octopus Spring mat, Yellowstone, 70 C","cyanobacteria",70,1,air,sun,true,false,"Miller et al. 1998: a living Synechococcus mat"},
        {"the same outflow at 80 C","cyanobacteria",80,1,air,sun,false,false,"Miller et al. 1998: photosynthetic life ends at ~73 C"},
        {"the same outflow at 80 C","bacteria",80,1,air,sun,true,false,"Clarke 2014: bacteria such as Aquifex grow above 90 C"},
        {"Lake Bonney under its ice, Antarctica, -1 C","algae",-1,0.98,air,1,true,false,"Morgan-Kiss et al. 2006, Microbiol. Mol. Biol. Rev. 70, 222"},
        {"Challenger Deep sediment, 11 km","bacteria",2.5,0.98,trench,0,true,false,"Glud et al. 2013, Nature Geoscience 6, 284: high microbial turnover"},
        {"Challenger Deep sediment, 11 km","cyanobacteria",2.5,0.98,trench,0,false,false,"no light"},
        {"Karum Lake, Danakil","any-cell",31.5,0.735,air,sun,true,false,"Moors et al. 2023: ATP in cultures; Belilla et al. 2019: diverse archaea in the same salt lake"},
        {"Asale karst hole, Danakil","any-cell",35.5,0.734,air,sun,true,false,"Moors et al. 2023: ATP in cultures"},
        {"Gaet'ale Pond, Danakil","any-cell",41.2,0.234,air,sun,false,false,brine},
        {"Black Lake, Danakil","any-cell",35.7,0.324,air,sun,false,false,brine},
        {"central green pool, Dallol","any-cell",46.1,0.725,air,sun,false,true,acid},
        {"left green pool, Dallol","any-cell",34.0,0.728,air,sun,false,true,acid},
        {"right yellow pool, Dallol","any-cell",35.5,0.731,air,sun,false,true,acid},
        {"Venus's cloud droplets, 27 C","any-cell",27,0.004,air,sun,false,false,"Hallsworth et al. 2021: water activity 0.004, no known cell could live (nobody has looked)"},
    };
    return all;
}

inline const Group& group(const std::string& id) {
    for (const auto& g : groups()) if (id==g.id) return g;
    throw std::invalid_argument("Unknown organism group "+id);
}
inline bool viable(const Site& s) {
    Conditions c;
    c.meanK=c.coldestK=c.warmestK=273.15+s.celsius;
    c.pressurePa=s.pressurePa; c.activity=s.activity; c.photons=s.photons;
    return judge(group(s.group),c).mean;
}

// ---- Apai et al. (2025) ------------------------------------------------------
// Low-discrepancy points (Kronecker sequence on the generalised golden ratio of
// four dimensions): the same on every platform.
inline double point(int i,int axis) {
    static constexpr double step[4]={0.8566748838545029,0.7338918566271260,0.6287067210378087,0.5385972572236101};
    const double x=0.5+double(i+1)*step[axis];
    return std::min(std::max(x-std::floor(x),1e-9),1-1e-9);
}
inline double normal(int i,int axis,double mean,double sigma) { return mean+sigma*uncertainty::detail::normalQuantile(point(i,axis)); }

struct Case {
    const char* planet;
    const char* organism;
    double published;                // %, their table 2
    double semiMajorAU, bar, barSigma, warmingK, warmingSigmaK;
    double minK, maxK, minAtm;       // their viability limits, as programmed
    const char* ours;                // the group here
};
inline constexpr Case cases[]={
    {"trappist-1e","methanogens",69,0.02925,5,2,150,30,257.25,395.25,0.07,"methanogens"},
    {"trappist-1f","methanogens",93,0.03849,1,0.5,90,15,257.25,395.25,0.07,"methanogens"},
    {"trappist-1e","cyanobacteria",13,0.02925,5,2,150,30,273,343,0.007,"cyanobacteria"},
    {"trappist-1f","cyanobacteria",80,0.03849,1,0.5,90,15,273,343,0.007,"cyanobacteria"},
};

inline double root4(double x) { return std::sqrt(std::sqrt(std::max(x,0.0))); }
inline double theirPressure(const Case& c,int i) { return std::max(normal(i,2,c.bar,c.barSigma),0.0); }
inline bool theirs(const Case& c,double T,double atm) { return T>c.minK && T<c.maxK && atm>c.minAtm; }

struct Habitat4 { double meanK=0, percent=0; };
// Their habitat with their limits: `text` takes the article's leaky layer.
inline Habitat4 reproduce(const Case& c,bool text,int n=65536) {
    int alive=0;
    double sum=0;
    for (int i=0;i<n;++i) {
        const double lum=normal(i,0,0.000553,1.92e-5)*3.939e26, A=std::clamp(normal(i,1,0.3,text ? 0.10 : 0.13),0.0,1.0);
        const double a=c.semiMajorAU*1.496e11;
        const double eq=root4(lum*(1-A)/(16*3.14159265358979323846*5.670373e-8*a*a));
        const double T=text ? eq*root4(2/(2-std::clamp(normal(i,3,0.77,0.05),0.0,1.0))) : eq+normal(i,3,c.warmingK,c.warmingSigmaK);
        sum+=T;
        alive+=theirs(c,T,theirPressure(c,i)) ? 1 : 0;
    }
    return {sum/n,100.0*alive/n};
}

// This model's climate for the same planet.
enum class Air { nitrogen, carbon, own, derived };
inline const char* name(Air a) {
    return a==Air::nitrogen ? "their pressures, N2 with 400 ppm CO2" : a==Air::carbon ? "their pressures, all CO2"
         : a==Air::own ? "air and ocean kept, CO2 from weathering" : "nothing assumed kept";
}
inline std::vector<Planet> climates(const Case& c,Air air,int n) {
    const Input base=find(c.planet)->make();
    std::vector<Input> in(std::size_t(n),base);
    for (int i=0;i<n;++i) {
        Input& x=in[std::size_t(i)];
        auto draw=[&](int axis,const char* key,double Input::* m) {
            const auto it=base.errors.find(key);
            if (it==base.errors.end()) return;
            const double z=uncertainty::detail::normalQuantile(point(i,axis));
            x.*m=base.*m+z*(z<0 ? it->second.minus : it->second.plus);
        };
        draw(0,"starLuminositySun",&Input::luminositySun);
        draw(1,"massEarth",&Input::massEarth);
        draw(3,"radiusEarth",&Input::radiusEarth);
        if (air!=Air::derived) x.retained=true;
        if (air==Air::nitrogen || air==Air::carbon) {
            x.pressurePa=101325*std::max(theirPressure(c,i),0.01);
            x.carbonDioxidePpm=air==Air::carbon ? 999000 : 400;
        }
    }
    return uncertainty::deriveAll(in);
}

struct Shares { double meanK=0, warmingK=0, theirLimits=0, mean=0, anywhere=0; };
inline Shares shares(const Case& c,const std::vector<Planet>& planets) {
    Shares s;
    const auto& g=group(c.ours);
    for (const auto& p : planets) {
        const auto k=surface(p);
        const auto v=judge(g,k);
        s.meanK+=k.meanK; s.warmingK+=k.meanK-value(p,"equilibriumK");
        s.theirLimits+=k.water && theirs(c,k.meanK,k.pressurePa/101325) ? 1 : 0;
        s.mean+=v.mean ? 1 : 0;
        s.anywhere+=v.anywhere ? 1 : 0;
    }
    const double n=double(planets.size());
    s.meanK/=n; s.warmingK/=n;
    s.theirLimits*=100/n; s.mean*=100/n; s.anywhere*=100/n;
    return s;
}

struct Comparison {
    const Case* what;
    Habitat4 program, text;
    std::vector<std::pair<Air,Shares>> ours;
};
inline std::vector<Comparison> compare(int samples=128) {
    std::vector<Comparison> out;
    for (const auto& c : cases) out.push_back({&c,reproduce(c,false),reproduce(c,true),{}});
    // The climates of a planet serve both organisms.
    for (Air air : {Air::nitrogen,Air::carbon,Air::own,Air::derived})
        for (std::size_t p=0;p<2;++p) {
            const auto planets=climates(cases[p],air,samples);
            for (std::size_t k=p;k<4;k+=2) out[k].ours.push_back({air,shares(cases[k],planets)});
        }
    return out;
}

inline std::string markdown(const std::vector<Comparison>& cs) {
    char b[512];
    std::string s="| place | group | life found | limits say | result | source |\n|---|---|---|---|---|---|\n";
    for (const auto& x : sites()) {
        const bool v=viable(x);
        std::snprintf(b,sizeof b,"| %s | %s | %s | %s | %s | %s |\n",x.name,x.group,x.alive ? "yes" : "no",v ? "viable" : "not viable",
                      v==x.alive ? "agrees" : x.knownMiss ? "known miss" : "FAIL",x.source);
        s+=b;
    }
    s+="\n| planet | organism | published, % | their program, % | mean K | the article's text, % | mean K |\n|---|---|---|---|---|---|---|\n";
    for (const auto& c : cs) {
        std::snprintf(b,sizeof b,"| %s | %s | %.0f | %.1f | %.0f | %.1f | %.0f |\n",c.what->planet,c.what->organism,c.what->published,
                      c.program.percent,c.program.meanK,c.text.percent,c.text.meanK);
        s+=b;
    }
    s+="\n| planet | organism | air | greenhouse, K | mean K | their limits, % | our limits at the mean, % | anywhere on the surface, % |\n|---|---|---|---|---|---|---|---|\n";
    for (const auto& c : cs) for (const auto& [air,o] : c.ours) {
        std::snprintf(b,sizeof b,"| %s | %s | %s | %.0f | %.0f | %.0f | %.0f | %.0f |\n",c.what->planet,c.what->organism,name(air),
                      o.warmingK,o.meanK,o.theirLimits,o.mean,o.anywhere);
        s+=b;
    }
    return s;
}
} // namespace aiverse::genesis::exoplanet::organisms::check
