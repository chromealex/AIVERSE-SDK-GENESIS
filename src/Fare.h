#pragma once
// GENESIS, what feeds a people, out of light, water and soil. No way of having food is named here. A meal is light that a leaf has bound, and only this is asked of it: who put the
// plant there (nobody, or they), whose water it drinks (rain, or water led to it), whose light it eats (the star's, or a lamp's), where it stands, and whether they eat it themselves
// or a beast that has eaten it. All that fit together are gone through by Choice.h; what each gives and what work it takes follows from watts, metres and cubic metres.
//
//   const auto f=fare::field(ground,landM2,areaM2,way,sea,living,foodW,soil);
//   f.most: how many it can feed; f.work: years of bare hands to bring one more to it; f.no: why it cannot be
//
// Seed that was chosen for longer gives more to eat: there is no kind of field called "bred", the share just grows with what they know of living things.
// Physics: light, water, soil that is turned. Estimates: what a leaf keeps, how fast ground gets its food back, what a beast leaves (docs/derived.md). No engine, no files, no chance.
#include "Craftwork.h"
#include "Nourish.h"
#include "Reach.h"
#include "Weigh.h"

namespace aiverse::genesis::fare {
using weigh::No; using nation::Said;
/// Bits of a way. 0: what grows by itself is gathered.
enum Bit : int { Sown=1, Led=2, Lamp=4, Beast=8 }; inline constexpr int kWays=16;
// GIVEN(leaf): what a leaf keeps, what a beast leaves and how fast ground rests, after the fields of the Earth; to come out of the leaves, beasts and soils of each planet.
constexpr double kLeaf=.0045;        // share of the light of a whole year that is bound and not breathed away: a good field; the best leaf in lamplight ten times that
constexpr double kYearHand=8e8;      // J of a year of bare hands
constexpr double kBare=.001;        // less of the land than this bears anything: there is nothing to begin with. Whoever has one green valley in a hundred can begin there.
struct Field { No no=No::None; double most=0, work=0, tilledM2=0, watts=0; int living=0, fine=0; double feedKg=0; };      // feedKg: nitrogen made of air a year for one fed; tilledM2: open ground for one fed; watts: of current for one fed

/// Share of the plant that is eaten. Wild seed: some hundredths; after some thousands of years of choosing nearly half, for it has to stand and to breathe as well.
inline double eaten(double living) { return .5/(1+40*dmath::exp(-living)); }
/// Share of the ground that they can keep under seed at a time, for weeds and the work of clearing: some thirty years of rest at first. What the ground can feed is another matter (Nourish.h): the lesser of the two holds.
inline double worked(double living) { return std::min(1.,.03*dmath::exp(.405465108*std::max(living-1,0.))); }

inline Field field(const nation::Ground& g, double landM2, double areaM2, int way, bool sea, double living, double foodW, double soil=1, bool made=false) {
    Field f; const bool sown=way&Sown, led=way&Led, lamp=way&Lamp, beast=way&Beast; const auto deny=[&](No n) { if (f.no==No::None) f.no=n; };
    if ((led && (!sown || sea || lamp)) || (lamp && (!sown || sea || beast)) || (beast && (sown || sea))) { f.no=No::Senseless; return f; }
    const double light=g.sunW(), plant=light*kLeaf;      // W/m2 that become plant where water and warmth are enough
    if (g.abode!=nation::Abode::Land && (sea || led || beast)) { f.no=No::Absent; return f; }      // all about them is one place, and nothing there grazes on grass
    if (g.wildFed>0 && !lamp) { f.most=sown ? g.mostFed : g.wildFed; if (f.most<=0) deny(No::Absent); f.living=sown ? 1 : 0; f.work=sown ? .2+.3 : 0; return f; }      // nets hung into rising water: a barn and the ropes
    if (!sown && !beast) {      // gathered: one part in a thousand can be eaten, one in a hundred is found in time. The shore is found better and feeds those who stand on it even where the land is bare.
        f.most=(landM2*.35*g.grow+g.sea*areaM2*.05*.02)*plant*1e-5/foodW; if (sea) f.most=g.sea*areaM2*.05*.4*plant*1e-5/foodW; if (g.grow<kBare && g.sea<=0) deny(No::Absent); if (sea && g.sea<.02) deny(No::Absent); f.living=sea ? 2 : 0; return f;
    }
    if (beast) {      // grass that nobody can eat, a tenth of it grazed, half a hundredth of that comes back as milk and meat: some thirty hectares for one fed. It needs no plough and dry land will do, but half a dozen big beasts for every one who is fed have to be caught and raised first, a tenth of a year each.
        f.most=landM2*.6*std::sqrt(g.grow)*g.grow*plant*.1*.005*soil/foodW; if (g.grow<kBare) deny(No::Absent); f.living=1; f.work=.65; return f;
    }
    const double e=eaten(living), share=worked(living); f.living=sea ? 3 : 1;
    if (lamp) {      // light where it is wanted and as much as a leaf can take: ten times what a field keeps of it; half of the current becomes light
        f.watts=foodW/(kLeaf*10*.5*e); f.most=1e30; f.work=.3+f.watts*2e-4; f.fine=reach::fine(1e-5); f.living=reach::up(5); return f;
    }
    double ground=landM2*.35*g.grow, dig=1, ditch=0;      // ditch: years for a square metre led to water: 0.06 hours a year over 23 years, as Watering.h finds on real ground
    if (sea) { if (g.sea<.02) deny(No::Absent); ground=g.sea*areaM2*.05*.4*.5; dig=1.6; }      // weed on ropes and rafts
    else if (led) {      // the rivers carry a third of the rain; half of that can be led away. A ditch has to be true to a hand in a hundred metres.
        const double lacks=.65-g.rainMm/1000; if (lacks<=0) { f.no=No::Senseless; return f; } if (g.rainMm<20 || g.warmC<2 || g.warmC>60) deny(No::Absent); const double wet=landM2*g.rainMm/1000/3*.5/lacks; ground=std::min(wet,landM2*.35*std::max(.6-g.grow,0.)); f.fine=reach::fine(1e-3); ditch=.06*23/3000;
    } else if (g.grow<kBare) deny(No::Absent);
    // The better the seed, the more it carries off, and nothing grows without nitrogen: what does not come by itself has to be made (made: they can).
    double bears=share; const double bound=plant*soil*(led ? .8 : 1); if (!sea) { const double eats=nourish::takes(bound*e*3.156e7), comes=nourish::comes(living); bears=std::min(share,comes/eats); if (made && share>bears) { f.feedKg=(share*eats-comes)*foodW/(share*bound*e); bears=share; } }
    f.watts=0; f.most=ground*bears*bound*e/foodW; f.tilledM2=foodW/(bound*e);
    // Who eats ten times as much also has ten times the strength (both go with the power of the body, 3/4 of its weight), so a year of its hands moves ten times the soil.
    // Ground is cleared and turned once with great work: a spade deep, 0.15 m of soil of some 2e5 Pa, four times over for roots and stones. Then the barn and the way to it.
    const double strong=foodW/110; f.work=dig*(f.tilledM2*(4*.15*2e5/kYearHand+ditch)/strong+.2)*std::clamp(std::sqrt(g.gravityG),.5,2.); return f;
}
inline std::string told(int way, bool ru) {
    if (!way) return ru ? "собирать, что растёт само" : "gather what grows by itself"; if (way&Beast) return ru ? "пасти зверей на том, чего не едят сами" : "graze beasts on what they cannot eat themselves"; std::string o=ru ? "сеять" : "sow";
    if (way&Led) o+=ru ? ", воду подводить" : ", with water led to it"; if (way&Lamp) o+=ru ? " под своим светом" : " under light of their own"; return o;
}
} // namespace aiverse::genesis::fare
