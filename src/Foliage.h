#pragma once
// THE ONE PLACE for the colour of what grows on a world: trees, grass, mats, floating leaves, water plants, the wood from orbit.
//
// Pigment.h places the pigments by the light at the leaf, with the edge of photosynthesis given. This header answers what the conditions of a world
// make of it where nobody has given anything:
//
//   reach    how far into the infrared its photosynthesis goes. A leaf takes the shortest edge that brings it as many photons as a leaf of the
//            Earth gets: the longer the wave, the less a photon can do. Under the Sun that is 750 nm; never beyond 900, where a photon is
//            left with little more than the 1.23 eV it takes to split water. Orange stars: bronze and gold. Red dwarfs: the antenna sits in
//            the infrared, almost all that is seen is taken too, and only the blue, of which there is hardly any, is not worth a pigment.
//   guard    how much more light arrives than the leaf can use. In drought pores close, in the cold enzymes are slow; the leaf thins its antenna and
//            screens it, as leaves of the Earth do with anthocyanin (Gould 2004; Landi et al. 2015): reddish.
//   wax      in drought a bloom of wax that reflects every colour alike: pale and grey.
//
// WHAT IS KNOWN: the spectra, the pigments of the Earth, red and waxy leaves in cold and drought. WHAT IS A HYPOTHESIS: that life elsewhere follows
// the same rules (Kiang et al. 2007), and that evolution moves the edge as far as it needs to. Nobody has seen a plant of another world.
//
// `given`: somebody has set the edge (photosynthesisEdgeNm), and it stays. The Earth comes out as it is: edge 750, no guard, no wax.
#include "PlantPlan.h"

namespace aiverse::genesis::foliage {
using RGB=std::array<double,3>;        // linear, 0 to 1

struct Leaf { RGB color{}; double edgeNm=750, guard=0, wax=0; pigment::Result pigments; };

namespace detail {
inline double rise(double a,double b,double x) { const double t=std::clamp((x-a)/(b-a),0.0,1.0); return t*t*(3-2*t); }
}

/// Photons the leaf gets a second, a leaf of the Earth 1.
inline double photons(pigment::Light l,double edge) {
    static const double earth=pigment::detail::usable(pigment::detail::surface(pigment::Light{}),pigment::detail::solarK,750);
    return pigment::detail::usable(pigment::detail::surface(l),l.starK,edge)/earth*l.flux;
}
inline double reach(const pigment::Light& l) {
    for (double edge=750;edge<=900;edge+=5) if (photons(l,edge)>=.97) return edge;       // .97: what the seasons of the Earth's own light make no colour of
    return 900;
}

/// What grows on land and on the surface of water under this sky (layer aquatic: below it).
inline Leaf leaf(const bodyplan::Environment& e,plantplan::Layer layer=plantplan::Layer::canopy,plantplan::Leaf form=plantplan::Leaf::broad,bool given=false) {
    using namespace detail; Leaf out; const auto f=plantplan::factors(e); auto light=plantplan::light(form,layer,e); const bool wet=layer==plantplan::Layer::aquatic;
    if (!given && !wet) light.edgeNm=reach(light);
    const double dry=double(f.aridity)/1000, T=double(f.temperature);
    if (!wet) {
        out.guard=std::clamp(.9*rise(1.7,4.5,dry)+.6*rise(9,-6,T),0.0,1.0)*std::min(light.flux,1.3); out.guard=std::min(out.guard,1.0);
        out.wax=.30*rise(1.7,6,dry);
    }
    light.guard=out.guard; out.edgeNm=light.edgeNm; out.pigments=pigment::of(light);
    const auto c=plantplan::pigment(form,layer,f,out.pigments); static constexpr double wax[3]={.17,.175,.17};
    for (std::size_t k=0;k<3;++k) out.color[k]=double(c[k])/1000*(1-out.wax)+wax[k]*out.wax;
    return out;
}
} // namespace aiverse::genesis::foliage
