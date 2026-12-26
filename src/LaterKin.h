#pragma once
// GENESIS, the other houses of an age (docs/folk-houses.md). Later.h looks for the best house there is; a town is not a thousand times that one. Whoever builds has seen it, and builds it again for others: more or fewer who
// share it, more or less means, a hundred years later with what their hands have learnt by then, less light among neighbours. The house that was found is where they begin, and what suits these people is looked for from there: so many
// tiers and stems, how wide and how high its hollows are, how far apart, how much of its wall is open. It is judged by the same later::judge(), so nothing here is drawn by chance.
//
//   const auto n=later::need(fortune,site.f.kin,site.unitHeads,3);  const auto k=later::fitted(n.on(site),found,seed,3000);  k.any, k.plan, k.sum
#include "Fortune.h"
#include "Later.h"
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::later {
/// For whom a house is: how many share it, what they have against the mean, how far into the age it is built (0..1), how much of the sky its neighbours leave.
struct Need { double heads=100, means=1, when=0, sky=1;
    // GIVEN(later-rooms): who has twice as much lives on twice the floor, and an hour on the stairs is worth twice as much to them; by what else they could have for it (Purpose.h).
    double roomy() const { return std::clamp(means,.5,2.6); }
    Site on(Site s) const { s.unitHeads=std::clamp(heads,1.,s.unitHeads); s.roomM2*=roomy(); s.upHours*=roomy(); s.f.light*=sky; s.sky*=.5+.5*std::sqrt(sky); suns(s); return s; }
};
/// The k-th of the houses of a town: spread evenly over all there are, so that few of them stand for many. least, most: heads of the smallest and of the largest that comes about.
// GIVEN(later-shares): as many houses of ten heads as of a hundred and of a thousand on every scale of size; by who trusts whom with a roof (Hollows.h, shy) and how large the lots are.
inline Need need(const fortune::Fortune& f, double least, double most, int k) { const auto part=[&](double by) { const double v=.5+by*(k+1); return v-std::floor(v); }; const double u=part(.6180339887), v=part(.7548776662); Need n; n.means=fortune::mean(f,std::max(0.,u-.08),std::min(1.,u+.08)); n.heads=least*dmath::pow(std::max(most/least,1.),.15+.8*v); n.when=(k%3)*.5; n.sky=1-.5*part(.5698402910); return n; }
/// From a house that is known to what suits this site: small steps, taken while they pay, and at first a few that do not. any: it stands by later::judge(); whether it pays is for who builds it: they need a house.
/// refit() of Later.h begins with the house as it stands; here it is brought to their size first, or a house for ten would be looked for from one for a thousand.
inline Kept fitted(const Site& s, const Plan& from, std::uint64_t seed, int trials=3000) {
    if (from.bays.any()) {      // told bay by bay: rows are taken out until it is about theirs, then rooms, hollows and posts are changed one by one
        Kept k; auto d=seek::dice(seed*2654435761u+17); Heaps t(s); t.scale=std::max(1.,s.landHours); for (int go=0;go<4 && !k.any;++go) { auto p=from; auto& h=p.bays; const double less=std::clamp(s.unitHeads/std::max(judge(s,from).heads,1.),1e-3,1.)*(go>1 ? .6 : 1); int to[3]{std::max(1,int(std::lround(h.nx*dmath::pow(less,.3)))),std::max(1,int(std::lround(h.ny*dmath::pow(less,.3)))),std::max(1,int(std::lround(h.nz*dmath::pow(less,.4))))}; for (int n=0;n<40;++n) { const int have[3]{h.nx,h.ny,h.nz}, way=d.pick(3); if (have[way]>to[way]) Heaps::stretch(h,way,d.pick(have[way]),false); }
            t.now={p,judge(s,p)}; t.scale=std::max(t.scale,.2*std::fabs(t.now.sum.net)); const auto look=[&] { ++k.tried; if (t.now.sum.over<1e-6 && (!k.any || t.now.sum.net>k.sum.net)) { k.plan=t.now.plan; k.sum=t.now.sum; k.any=true; } }; look();
            for (int i=0;i<trials/3;++i) { const double at=.5+1.5*i/trials; if (!t.change(d,at)) continue; auto& q=t.trial.plan; q.bear=from.bear; q.tie=from.tie; q.skin=from.skin; const double was=t.mark(at), now=t.weigh(at,-1e300); if (now>=was || d.roll()<dmath::exp((now-was)/std::max(.4*t.heat(at),1e-9))) { t.take(); look(); } } } return k; }
    Kept best; auto d=seek::dice(seed*2654435761u+17); const bool one=from.threaded && from.stems==1 && from.ties==0; Trials t(s,0,seed,one); auto start=from; const double less=std::clamp(s.unitHeads/std::max(judge(s,from).heads,1.),1e-3,1.);
    /* what is too large for them is made smaller first, all ways alike, or the search would begin in the void */ start.tiers=std::clamp(int(std::lround(from.tiers*dmath::pow(less,.5))),1,kTiers); if (start.stems>1) start.stems=std::clamp(int(std::lround(from.stems*dmath::pow(less,.35))),1,kStems); if (start.stems<2) start.ties=0; t.keep(start); t.now={start,judge(s,start)}; const auto look=[&] { ++best.tried; if (t.now.sum.over<1e-6 && (!best.any || t.now.sum.net>best.sum.net)) { best.plan=t.now.plan; best.sum=t.now.sum; best.any=true; } }; look();
    for (int i=0;i<4*trials && (i<trials || !best.any);++i) { const double at=i<trials ? .55+.45*i/trials : .15+.85*(i%trials)/trials;      // whoever finds nothing near by has to look farther
        if (!t.change(d,at)) continue; auto& p=t.trial.plan; p.bear=from.bear; p.skin=from.skin; p.tie=from.tie; p.stacked=from.stacked; p.hung=from.hung; if (!from.threaded) p.threaded=false; t.keep(p);      /* their way to build stays: what bears, what covers, whether hollows stand or hang */
        const double was=t.mark(at), now=t.weigh(at,0), heat=.4*t.heat(at); if (now>=was || d.roll()<dmath::exp((now-was)/std::max(heat,1e-9))) { t.take(); look(); } }
    return best;
}
} // namespace aiverse::genesis::later
