// The head as its bite has built it, for the scene: muscles that shut the jaw, the bone of the lower jaw, and the fangs that no lip covers. The numbers come from
// the mouth of the body and from SkeletonJaw.h; heads differ because bites and foods do. A mouth without jaws, a beak and a ring in the skin get none of it.
// Whether the scene gives it teeth of a hunter or of a grazer goes by the food as well.
#pragma once
#include "Integument.h"
#include "SkeletonJaw.h"

namespace aiverse::genesis::skeleton {

/// radius of the muscle on each cheek and on each temple, of each branch of the lower jaw, of the snout; how far a fang hangs out of the lips. m
struct Head { double cheek=0, temple=0, jaw=0, snout=0, fang=0; };

// GIVEN(jaw-arm): a jaw is shut from a third of the way between its hinge and its front teeth, by muscle of 300 kPa. Meat is torn by the temples (seven tenths of that muscle), plants are ground by the cheeks (seven tenths).
inline Head headOf(const soma::Body& b, double skull) {
    Head o; const auto t=teeth(b); const double F=b.mouth.bite; if (t.kind==Bites::none || F<=0 || skull<=0) return o;
    const double each=3*F/3e5/2, temple=t.kind==Bites::holds ? .7 : .3; o.temple=std::sqrt(each*temple/kPi); o.cheek=std::sqrt(each*(1-temple)/kPi);
    o.jaw=cone(.7*skull,F/2); o.snout=std::max(.5*b.mouth.wide,1.1*std::max(t.crown,.6*t.fang)+2*o.jaw); if (t.shows) o.fang=t.fang-lip(b); return o; }

/// Adds them to the form that the scene draws. `f.mouth.bone` is the head, its far end the snout.
inline Head headed(integument::Form& f, const soma::Body& b) {
    using creature::V; Head o; if (const auto t=teeth(b);t.kind!=Bites::none) f.mouth.bites=t.kind==Bites::holds; if (f.mouth.ring || f.mouth.beak || f.mouth.bone<0) return o; const int k=f.mouth.bone; auto& h=f.bones[std::size_t(k)]; const double skull=(creature::len(h.b-h.a)+h.rb*h.flat)/1.06; o=headOf(b,skull); if (o.jaw<=0) return o;
    // Before the muscles a head is only two jaws and what grows in them: the flesh that a rod of even girth has there lies behind.
    { const double was=h.ra*h.ra+h.ra*h.rb+h.rb*h.rb, thin=std::clamp(o.snout/std::sqrt(h.flat),.4*h.rb,h.rb), back=.5*(-thin+std::sqrt(std::max(0.,4*was-3*thin*thin))); o.snout=thin; h.rb=thin; h.ra=std::clamp(back,h.ra,1.25*h.ra); }
    const V d=creature::unit(h.b-h.a), raw=h.up-d*creature::dot(h.up,d), u=creature::unit(creature::len(raw)>1e-6 ? raw : V{0,1,0}-d*d.y), x=creature::unit(creature::cross(u,d));
    // A place under the skin: fore from the back of the head (0) to the snout (1), turn from the side up, on the side s, `deep` below the surface.
    const auto at=[&](double fore, double turn, int s, double deep) { const double r=std::max(0.,h.ra+(h.rb-h.ra)*fore-deep); return creature::mix(h.a,h.b,fore)+u*(std::sin(turn)*r*h.flat)+x*(s*std::cos(turn)*r); };
    // Muscle and bone lie in the flesh and swell it by half of their thickness; none is thicker than the head has room for.
    const double most=.5*std::min(1.,h.flat)*h.ra; const auto lay=[&](double f0, double t0, double f1, double t1, int s, double r) { r=std::min(r,most); if (r>.04*h.ra) f.muscles.push_back({k,k,at(f0,t0,s,.5*r),at(f1,t1,s,.5*r),r}); };
    for (int s:{1,-1}) { lay(-.10,1.0,.55,.05,s,o.temple); lay(.60,.15,.05,-.80,s,o.cheek); lay(.05,-.75,1,-1.15,s,o.jaw);
        // It leans out over the skin of the lower jaw, or it would stand in it.
        if (o.fang>.02*skull) f.horns.push_back({k,at(.93,-.35,s,0),creature::unit(x*(s*.45)-u),d*-.25-x*(s*.3),o.fang,std::min(teeth(b).thick*2,.4*o.fang),false}); }
    return o; }
}
