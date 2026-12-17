#pragma once
// GPU-TWIN: exempt — offline reference for two founders and two patches.
// Frequency model, units and empirical limitations in docs/feedback-traits.md.
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace feedback::traits {
struct Phenotype {
    double uv=0, heat=0, hypoxia=0, diet=0, contribution=0, moveBase=0;
};

// Marginal changes in log reproductive success over a generation.
// Contributions from the ecological model include the cost of each trait.
struct Selection {
    double uv=0, heat=0, hypoxia=0, diet=0, contribution=0, moveBase=0;
    Selection& operator+=(const Selection& s) {
        uv+=s.uv; heat+=s.heat; hypoxia+=s.hypoxia;
        diet+=s.diet; contribution+=s.contribution; moveBase+=s.moveBase;
        return *this;
    }
};

inline constexpr int axes=6, profiles=1<<axes;
using Frequencies=std::array<double,profiles>;
struct State {
    int id=0;
    Frequencies frequency=[] { Frequencies a; a.fill(1./profiles); return a; }();
};

namespace detail {
inline void normalise(Frequencies& p) {
    double sum=0;
    for (double v:p) {
        if (!(v>=0)) throw std::invalid_argument("negative or invalid profile frequency");
        sum+=v;
    }
    if (!(sum>0 && std::isfinite(sum))) throw std::invalid_argument("invalid profile total");
    for (double& v:p) v/=sum;
}

// Multiply a distribution by K(i,j) = mismatch^HammingDistance(i,j).
// The kernel factors into six 2x2 matrices. Never pool unrelated founders.
inline Frequencies acceptance(Frequencies p) {
    constexpr double mismatch=.25;
    for (int bit=1;bit<profiles;bit*=2) {
        for (int i=0;i<profiles;++i) if (!(i&bit)) {
            const double a=p[i], b=p[i+bit];
            p[i]=a+mismatch*b;
            p[i+bit]=b+mismatch*a;
        }
    }
    return p;
}

inline double dot(const Frequencies& a,const Frequencies& b) {
    double total=0;
    for (int i=0;i<profiles;++i) total+=a[i]*b[i];
    return total;
}
} // namespace detail

inline State founder(int ancestor,bool flipDiet=false) {
    if (ancestor!=0 && ancestor!=1) throw std::invalid_argument("unknown animal founder");
    State s;
    s.id=ancestor;
    const double hypoxia=ancestor ? .8 : .2;
    const double diet=flipDiet ? 1-hypoxia : hypoxia;
    for (int i=0;i<profiles;++i)
        s.frequency[i]=(i&4 ? hypoxia : 1-hypoxia)*(i&8 ? diet : 1-diet)/16;
    detail::normalise(s.frequency);
    return s;
}

inline Phenotype mean(const State& s) {
    std::array<double,axes> m{};
    for (int i=0;i<profiles;++i) for (int j=0;j<axes;++j)
        if (i&(1<<j)) m[j]+=s.frequency[i];
    for (double& v:m) v=std::clamp(v,0.,1.); // roundoff at fixation
    return {m[0],m[1],m[2],m[3],m[4],m[5]};
}

inline void evolve(State& s,const Selection& differential,double mutation=.001) {
    if (!(mutation>=0 && mutation<=1)) throw std::invalid_argument("invalid mutation probability");
    const auto& d=differential;
    const double gain[axes]={d.uv,d.heat,d.hypoxia,d.diet,d.contribution,d.moveBase};
    Frequencies logFitness{};
    double peak=0;
    bool occupied=false;
    for (int i=0;i<profiles;++i) {
        for (int j=0;j<axes;++j) if (i&(1<<j)) logFitness[i]+=gain[j];
        if (!std::isfinite(logFitness[i])) throw std::invalid_argument("invalid selection differential");
        if (s.frequency[i]>0) {
            if (!occupied || logFitness[i]>peak) peak=logFitness[i];
            occupied=true;
        }
    }
    // Relative recruitment changes only frequencies. The food web has
    // already charged mortality and maintains the sole biomass budget.
    for (int i=0;i<profiles;++i)
        if (s.frequency[i]>0) s.frequency[i]*=std::exp(logFitness[i]-peak);
    detail::normalise(s.frequency);
    // Independent symmetric inheritance errors on each binary character.
    for (int bit=1;bit<profiles;bit*=2) {
        for (int i=0;i<profiles;++i) if (!(i&bit)) {
            const double a=s.frequency[i], b=s.frequency[i+bit];
            s.frequency[i]=(1-mutation)*a+mutation*b;
            s.frequency[i+bit]=(1-mutation)*b+mutation*a;
        }
    }
    detail::normalise(s.frequency);
}

// Relative acceptance on contact, normalised by within-patch acceptance.
// A value of one means no reproductive barrier.
inline double compatibility(const State& a,const State& b,bool assortment=true) {
    if (a.id!=b.id) throw std::invalid_argument("different founders in isolation comparison");
    if (!assortment) return 1;
    const auto ka=detail::acceptance(a.frequency), kb=detail::acceptance(b.frequency);
    const double selfA=detail::dot(a.frequency,ka), selfB=detail::dot(b.frequency,kb);
    return std::clamp(detail::dot(a.frequency,kb)/std::sqrt(selfA*selfB),0.,1.);
}

// Pass a snapshot of the donor for each direction. The caller transfers
// carbon separately. This returns the expected immigrant parental share
// in the recruits, not the share of immigrant biomass.
inline double mix(const State& from,State& to,double retainedC,double receivedC,bool assortment=true) {
    if (from.id!=to.id) throw std::invalid_argument("cannot mix unrelated founders");
    if (!(retainedC>=0 && receivedC>=0 && std::isfinite(retainedC+receivedC)))
        throw std::invalid_argument("invalid immigrant or resident mass");
    if (receivedC==0) return 0;
    if (retainedC==0) { to=from; return 1; } // recolonisation, no local parent
    const double half=.5*(receivedC/(receivedC+retainedC));
    Frequencies residents{}, immigrants{};
    if (assortment) {
        residents=detail::acceptance(to.frequency);
        immigrants=detail::acceptance(from.frequency);
    } else {
        residents.fill(1.);
        immigrants.fill(1.);
    }
    const double share=half*detail::dot(from.frequency,residents);
    // Accepted pairs transmit either parent's profile with probability 1/2.
    // Rejected encounters fall back to local recruitment.
    for (int i=0;i<profiles;++i)
        to.frequency[i]=to.frequency[i]*(1-half*immigrants[i])+half*from.frequency[i]*residents[i];
    detail::normalise(to.frequency);
    return share;
}

struct Barrier {
    int streak=0;
    bool split=false;
};
inline void observe(Barrier& barrier,double relative,double maxGeneFlow,bool bothPresent) {
    if (!(relative>=0 && relative<=1 && maxGeneFlow>=0 && maxGeneFlow<=1))
        throw std::invalid_argument("invalid reproductive isolation metrics");
    if (bothPresent && relative<=.10 && maxGeneFlow<=.005) ++barrier.streak;
    else barrier.streak=0;
    barrier.split=barrier.streak>=20;
}

inline void verify() {
    auto check=[](bool ok,const char* why) {
        if (!ok) throw std::runtime_error(why);
    };
    auto near=[](double a,double b) { return std::abs(a-b)<1e-12; };
    auto valid=[&](const State& s) {
        double sum=0;
        for (double v:s.frequency) { check(v>=0 && v<=1,"invalid animal frequency"); sum+=v; }
        check(near(sum,1),"animal frequency normalisation");
    };
    const auto weak=founder(0), strong=founder(1), reversed=founder(0,true);
    check(near(mean(weak).hypoxia,.2) && near(mean(weak).diet,.2)
          && near(mean(strong).hypoxia,.8) && near(mean(strong).diet,.8)
          && near(mean(reversed).diet,.8) && near(mean(reversed).hypoxia,.2),
          "animal founder contrast");
    auto selected=weak;
    evolve(selected,{std::log(3.),0,0,0,0,0},0);
    check(near(mean(selected).uv,.75) && near(mean(selected).diet,.2),"selection odds");
    State fixed;
    fixed.frequency.fill(0); fixed.frequency[0]=1;
    auto mutant=fixed;
    evolve(mutant,{});
    check(near(mean(mutant).heat,.001) && near(mean(mutant).hypoxia,.001)
          && near(mutant.frequency[0],std::pow(.999,6)),"independent inheritance errors");

    State opposite;
    opposite.frequency.fill(0); opposite.frequency[profiles-1]=1;
    auto paired=fixed, random=fixed;
    const double restricted=mix(opposite,paired,9,1);
    const double free=mix(opposite,random,9,1,false);
    check(near(restricted,.05/4096) && near(free,.05)
          && near(restricted,mean(paired).diet) && near(free,mean(random).diet)
          && near(compatibility(fixed,opposite),1./4096)
          && compatibility(fixed,opposite,false)==1,"parental transmission on contact");
    check(mix(opposite,paired,0,1)==1 && paired.frequency==opposite.frequency,
          "recolonisation retains the donor");
    bool refused=false;
    try { (void)mix(strong,paired,1,1); }
    catch (const std::invalid_argument&) { refused=true; }
    check(refused,"cross-founder mixing");

    // Identical patches without movement cannot qualify through zero flow
    // alone. A genuine contact barrier must persist and can later dissolve.
    Barrier threshold;
    for (int i=0;i<30;++i) observe(threshold,compatibility(weak,weak),0,true);
    check(threshold.streak==0 && !threshold.split,"geography alone classified as isolation");
    for (int i=0;i<19;++i) observe(threshold,.10,.005,true);
    check(!threshold.split,"premature isolation");
    observe(threshold,.10,.005,true);
    check(threshold.split,"missing persistent isolation");
    observe(threshold,.10,.006,true);
    check(threshold.streak==0 && !threshold.split,"continued split after gene flow");
    observe(threshold,.01,0,false);
    check(threshold.streak==0 && !threshold.split,"missing population counted as species");

    // Synthetic paired controls. These effects are independent of any
    // historical scenario or survival observations.
    for (bool directional:{false,true}) for (bool assortment:{false,true}) {
        auto left=weak, right=weak;
        Barrier barrier;
        for (int generation=0;generation<100;++generation) {
            evolve(left,{.4,.4,.4,0,0,0});
            const double b=directional ? -.4 : .4;
            evolve(right,{b,b,b,0,0,0});
            const auto l=left, r=right;
            const double inLeft=mix(r,left,95,5,assortment);
            const double inRight=mix(l,right,95,5,assortment);
            observe(barrier,compatibility(left,right,assortment),std::max(inLeft,inRight),true);
            valid(left); valid(right);
            check(left.id==0 && right.id==0,"founder identity changed");
        }
        check(barrier.split==(directional && assortment),"paired isolation control");
    }
}
} // namespace feedback::traits
