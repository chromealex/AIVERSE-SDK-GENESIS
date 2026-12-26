#pragma once
// GENESIS, why no two of a people out of the tree of life (Becoming.h) look alike: what their own genes let vary, and how far their men and women are apart. Out comes selves::People (Selves.h), which
// makes one of them out of a number; nothing here knows how many limbs a body has or what covers it.
//
//   1. What varies together. A child differs from its parent in a few genes (Embryo.h: child()). Every gene is moved a little both ways and the body grown again: how much larger, longer in the leg, the arm
//      or the trunk, thicker or larger of head it comes out. Those answers, each as often as its gene changes, give what varies in this people, how much against the rest, and what goes with what.
//      A gene that would add or take away a limb gives no neighbour but another kind of body: it is left out.
//   2. He and she. Whoever need not help with the young can have young with several; the more he can win, the more a large body wins (Clutton-Brock, Harvey and Rudder 1977). How much of the care a mother
//      cannot give alone comes out of Thought.h, and so does the size of the group.
//
// The body on the screen is finished after it has grown (Becoming.h: people()), so what goes from here to there are shares, never lengths.
#include "Becoming.h"
#include "Selves.h"
#include "Society.h"

namespace aiverse::genesis::becoming {
namespace detail {
/// ln of the measures of selves::Measure. false: not a body of that kind.
inline bool measured(const Small& b, std::uint64_t steps, std::array<double,selves::kMeasures>& o) {
    using soma::len; if (b.n<1 || !(b.kg>0)) return false; const double size=std::cbrt(b.kg/embryo::kFleshKg); double far[2]{}, wide[2]{}; int many[2]{};
    for (int i=0;i<b.limbCount;++i) { const auto& l=b.limbs[std::size_t(i)]; const int as=i<64 && (steps>>i&1) ? 0 : 1; far[as]+=l.length; wide[as]+=descent::detail::radius(b.bits[std::size_t(l.first)]); ++many[as]; }
    double round=0; for (int i=0;i<b.trunk;++i) round+=descent::detail::radius(b.bits[std::size_t(i)])/b.trunk; const auto ln=[](double v) { return dmath::log(std::max(v,1e-12)); }; o.fill(0);
    o[selves::Size]=ln(size); if (many[0]) o[selves::Leg]=ln(far[0]/many[0]/size); if (many[1]) o[selves::Arm]=ln(far[1]/many[1]/size); o[selves::Neck]=ln(b.L/size); o[selves::Head]=ln(descent::detail::radius(b.bits[0])/size); o[selves::Trunk]=ln(round/size); if (many[0]+many[1]) o[selves::Limbs]=ln((wide[0]+wide[1])/(many[0]+many[1])/size); return true; }
}

// GIVEN(standing): of all the spread that children bring, selection leaves as much as makes a height differ by five in a hundred. Of 210 kinds of animals nine in ten differ more in length than humans, whose four in a
// hundred are known (McKellar and Hendry 2009); by how fast a people loses those who came out too large or too small. GIVEN(held): and no share of a body more than that, for whoever has a third longer legs than its hips are made for falls.
inline constexpr double kStanding=.05, kHeld=.05;

/// The lower triangle of what turns seven throws of a bell curve into the seven measures of one of them.
inline std::array<float,selves::kSway> sway(const Genome& of, std::uint64_t steps) {
    constexpr int M=selves::kMeasures; std::array<double,M> own{}, more{}, less{}; std::array<std::array<double,M>,M> all{}; std::array<float,selves::kSway> o{}; auto b=std::make_unique<Small>(); const auto grown=[&](const Genome& g) { embryo::grow(g,embryo::Whole(g),*b); return b->limbCount; };
    const int limbs=grown(of), trunk=b->trunk; if (!detail::measured(*b,steps,own)) return o; constexpr int kStep=5;      // of 127: half the spread of a small change, so that rounding is not felt
    for (int k=0;k<embryo::kGenes;++k) {
        const double often=k<embryo::wholeGenes ? .35/embryo::wholeGenes : k<embryo::kStraight ? .30/(embryo::kStraight-embryo::kIn) : .35/(embryo::kGenes-embryo::kStraight); const int was=of.g[std::size_t(k)], up=std::min(127,was+kStep), down=std::max(-127,was-kStep); auto g=of;
        g.g[std::size_t(k)]=std::int8_t(up); const bool a=grown(g)==limbs && b->trunk==trunk && detail::measured(*b,steps,more); g.g[std::size_t(k)]=std::int8_t(down); const bool c=grown(g)==limbs && b->trunk==trunk && detail::measured(*b,steps,less); if (!a && !c) continue;
        if (!a) more=own; if (!c) less=own; const double per=1./((a ? up : was)-(c ? down : was)); if (!std::isfinite(per)) continue; for (int i=0;i<M;++i) for (int j=0;j<M;++j) all[std::size_t(i)][std::size_t(j)]+=often*per*per*(more[std::size_t(i)]-less[std::size_t(i)])*(more[std::size_t(j)]-less[std::size_t(j)]); }
    const double size=all[0][0]; if (!(size>0)) return o; std::array<double,M> scale{}; for (int i=0;i<M;++i) { const double s=std::sqrt(all[std::size_t(i)][std::size_t(i)]/size)*kStanding; scale[std::size_t(i)]=i ? std::min(1.,kHeld/std::max(s,1e-12)) : 1; }
    // Cholesky; a measure that says nothing new gets no throw of its own.
    std::array<std::array<double,M>,M> L{}; for (int i=0;i<M;++i) for (int j=0;j<=i;++j) { double v=all[std::size_t(i)][std::size_t(j)]/size*kStanding*kStanding*scale[std::size_t(i)]*scale[std::size_t(j)]; for (int k=0;k<j;++k) v-=L[std::size_t(i)][std::size_t(k)]*L[std::size_t(j)][std::size_t(k)]; L[std::size_t(i)][std::size_t(j)]=i==j ? std::sqrt(std::max(0.,v)) : L[std::size_t(j)][std::size_t(j)]>1e-6 ? v/L[std::size_t(j)][std::size_t(j)] : 0; o[std::size_t(i*(i+1)/2+j)]=float(L[std::size_t(i)][std::size_t(j)]); }
    return o; }

/// ln of his height over hers.
// GIVEN(contest): his weight over hers goes with the .65th power of how many each father has young with: 1.05 for a gibbon with one, 1.16 for us, 2.38 for a gorilla with four (weights: Smith and Jungers 1997).
inline double apart(const thought::Wit& w) { const double help=std::clamp(w.help,.02,1.), mates=std::clamp((1-help)/help,1.,std::max(1.,w.group/2)); return .65/3*std::log(std::min(mates,6.)); }

/// heads: of one of their places.
inline selves::People selvesOf(const People& p, const kindred::Traits& t, double heads, double plenty=.5) {
    auto o=selves::people(t,heads,plenty); o.sees=p.kind.eyes>0; o.knows=society::acquainted(p.wit.brainKg); o.sway=sway(p.genome,p.trait.steps); o.own=o.sway[0]>0; o.apart=t.oneMother || t.hive ? 0 : float(apart(p.wit)); return o; }

} // namespace aiverse::genesis::becoming
