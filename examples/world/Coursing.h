#pragma once
// The history of a planet's towns (src/Nation.h) by the course that its people takes in the general model: src/Choice.h weighs what pays, src/Phenomena.h what nature shows them,
// src/Course.h tells what changed and when. From it come the years in which they live by fields or herds, count in marks, have a force that does more than their bodies, one that does ten times
// as much, and leave their planet; and the tree of what they came upon (src/Discoveries.h). Half a second for a people, so where the history is made: in a worker. For those who live on land. No renderer.
//   land.course=coursed;
#include "../../src/Course.h"
#include "../../src/Discoveries.h"
#include "../../src/Nation.h"
#include <algorithm>

namespace genesis::world {
/// The home of a people as the general model asks for it, out of the history of its planet.
inline aiverse::genesis::choice::Home homeOf(const aiverse::genesis::nation::History& h) {
    namespace choice=aiverse::genesis::choice; choice::Home o; const auto& g=h.work.ground; o.ground=g; o.folk=choice::folkOf(h.folk,g.rainMm); o.land=std::clamp(h.landShare,.02,1.); o.sun.watts=std::max(g.flux,.01)*o.sun.watts; choice::ores(o,h.seed);      // the light is told; how far and how large the star is does not matter here
    return aiverse::genesis::phenomena::with(o,h.seed);
}
/// From the first camp ten thousand years before our count to eight thousand after; who has not left by then is told as not leaving.
inline aiverse::genesis::nation::Told coursed(const aiverse::genesis::nation::History& h) {
    namespace nation=aiverse::genesis::nation; namespace choice=aiverse::genesis::choice; namespace course=aiverse::genesis::course; using nation::Era; constexpr double from=-10000, to=8000;
    const auto home=homeOf(h); const auto story=choice::live(home,from,to); const auto tale=aiverse::genesis::phenomena::unfold(home,story,h.seed); const auto c=course::of(home,story,tale); nation::Told o; o.due.fill(nation::kNever);
    const auto first=[&](Era e, course::Side side, auto is) { for (const auto& s:c.stages) for (const auto& t:s.turns) if (t.side==side && is(t.is)) { o.due[std::size_t(e)]=t.year-from; return; } };
    first(Era::Rooted,course::Side::Food,[](int key) { return key>=0 && ((key>>5)&15)!=0; }); first(Era::Shaped,course::Side::Lore,[](int k) { return k==1; }); first(Era::Driven,course::Side::Work,[](int k) { return k>=16; });
    // GIVEN(woven): a force ten times that of their bodies reaches every house, and word goes with it.
    for (const auto& y:story.years) if (y.homeW>10*home.folk.foodW*std::max(y.people-y.away,1.)) { o.due[std::size_t(Era::Woven)]=y.year-from; break; }
    if (const double up=choice::upYear(story); up<to) o.due[std::size_t(Era::Leap)]=up-from;
    for (const auto& s:c.stages) {
        Era asks=Era::Wander; const auto want=[&](Era e) { asks=std::max(asks,e); }; for (const auto& t:s.turns) switch (t.side) { case course::Side::Food: if (t.is>=0 && ((t.is>>5)&15)) want(Era::Rooted); break; case course::Side::Work: if (t.is>1) want(Era::Driven); break; case course::Side::Home: if (t.is) want(Era::Leap); break; default: break; }
        o.chapters.push_back({s.from-from,course::said(s),asks});
    }
    o.finds=aiverse::genesis::discoveries::of(home,story,h.seed); for (auto& f:o.finds) if (f.year<nation::kNever) f.year-=from;
    return o;
}
} // namespace genesis::world
