#pragma once
// Whose house stands on which lot. The houses that were found are few and a town is large; what makes one unlike the next is who lives there: how many, with what means, since when, on what ground, in whose shade
// (src/LaterKin.h reckons houses for such people, here each lot gets the one that fits it best and is cut to the rest of the difference). Nothing here knows the scene or a file.
#include "AbodePlan.h"
#include "../../src/Fortune.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace genesis::world::abode {
namespace fortune=aiverse::genesis::fortune;
/// A house to choose from. heads, means: for whom it was reckoned; built: the first year it can stand; high, wide: metres; sky: how much of it was left to it.
struct House { double heads=8, means=1, built=-1e9, high=4, wide=8, sky=1; };
/// Who comes to a lot, and what the lot is like. slope: metres it falls to a metre; sky: what the houses round it leave; openX, openY: where most of it is.
struct Comer { double heads=8, means=1, built=0, slope=0, sky=1, openX=0, openY=0; };
/// What a house of that heads and means misses of what they would build: 0 is theirs.
// GIVEN(whose-fit): a wrong size weighs as much as wrong means, a century of another time a quarter of that; by what moving house costs against what a house lacks.
inline double misfit(const Comer& c, const House& h) { if (h.built>c.built+1) return 1e9; return std::fabs(std::log(c.heads/std::max(h.heads,1e-3)))+std::fabs(std::log(c.means/std::max(h.means,.05)))*.9+std::min(1.,(c.built-h.built)*(h.built>-1e8)/400)*.5+c.slope*h.wide/std::max(h.high,2.)*1.5+std::fabs(c.sky-h.sky)*.6; }
class Whose {
public:
    /// bond: how much goes round among them (Fortune.h); year: now.
    Whose(double bond, double year) : year_(year) { const auto f=fortune::of(bond); for (int i=0;i<kRanks;++i) purse_[std::size_t(i)]=fortune::mean(f,double(i)/kRanks,double(i+1)/kRanks); }
    /// Means go by quarters: who has more lives where others have more, and only half of it is their own luck.
    // GIVEN(whose-quarters): quarters 90 m wide; by what one pays for water, height and quiet (metro-ease).
    double means(double x, double y, std::uint64_t id) const { const double u=x/90, v=y/90; const int i=int(std::floor(u)), j=int(std::floor(v)); const auto at=[&](int a, int b) { return chance(std::uint64_t(std::uint32_t(a+4096))<<20|std::uint32_t(b+4096),83); }; const auto e=[](double t) { return t*t*(3-2*t); }; const double a=e(u-i), b=e(v-j), round=(at(i,j)*(1-a)+at(i+1,j)*a)*(1-b)+(at(i,j+1)*(1-a)+at(i+1,j+1)*a)*b; return purse_[std::size_t(std::clamp(int((.55*(round-.5)*1.5+.45*(chance(id,84)-.5)*1.3+.5)*kRanks),0,kRanks-1))]; }
    /// Since when a house stands there that nobody has rebuilt since: 0 new .. 1 as old as a house gets. Who has little mends late.
    // GIVEN(whose-lasts): a house is rebuilt after 60 to 110 years; by what its stuffs last (Later.h, rate).
    double wear(double built, double means, std::uint64_t id) const { const double lasts=60+50*chance(id,85), age=std::max(0.,std::min(year_-built,1e6)), old=std::fmod(age+lasts*chance(id,86)*(age>lasts),lasts)/lasts; return std::clamp(old*(1.25-.35*std::min(means,2.)),0.,1.); }
    /// The rest of the difference: a little larger or smaller, a little longer along the lot. No more than a door bears.
    static void cut(Work& w, const Comer& c, const House& h, double width, double depth) { w.scale=float(std::clamp(std::cbrt(c.heads/std::max(h.heads,1e-3)*c.means/std::max(h.means,.05)),.9,1.14)); w.wide=float(std::clamp(std::pow(std::max(width,1.)/std::max(depth,1.),.35),.9,1.12)); }
private:
    static constexpr int kRanks=24; std::array<double,kRanks> purse_{}; double year_=0;
};
} // namespace genesis::world::abode
