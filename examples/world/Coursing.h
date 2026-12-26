#pragma once
// The history of a planet's towns (src/Nation.h) by the course that its people takes in the general model: src/Choice.h weighs what pays, src/Phenomena.h what nature shows them,
// src/Course.h tells what changed and when. From it come the years in which they live by fields or herds, count in marks, have a force that does more than their bodies, one that does ten times
// as much, and leave their planet; and the tree of what they came upon (src/Discoveries.h). A second for a people, so where the history is made: in a worker. For those under water, under ice and in clouds as well: the ground of their history says what light, food and heat come to them. No renderer.
//   land.course=coursed;
#include "../../src/Course.h"
#include "../../src/Discoveries.h"
#include "../../src/Nation.h"
#include "../../src/Throng.h"
#include <algorithm>

namespace genesis::world {
/// The home of a people as the general model asks for it, out of the history of its planet.
inline aiverse::genesis::choice::Home homeOf(const aiverse::genesis::nation::History& h) {
    namespace choice=aiverse::genesis::choice; namespace nation=aiverse::genesis::nation; choice::Home o; const auto& g=h.work.ground; o.ground=g; o.folk=choice::folkOf(h.folk,g.rainMm); o.land=std::clamp(h.landShare*g.bears,g.abode==nation::Abode::Land ? .02 : .001,1.); if (g.abode!=nation::Abode::Land) { auto& q=o.ground; q.sea=q.shore=q.clear=0; if (!q.under) q.air=std::max(q.air,1e-3); } o.sun.watts=std::max(g.flux,.01)*o.sun.watts; choice::ores(o,h.seed);      // the light is told; how far and how large the star is does not matter here
    o=aiverse::genesis::phenomena::with(o,h.seed); if (g.abode!=nation::Abode::Land && g.abode!=nation::Abode::Floor) o.ways=[](const aiverse::genesis::weigh::Purse&) { return std::vector<choice::Way>{}; }; return o;      // no road is known that begins under ice or without a ground to stand on
}
/// Whose hands: no beast draws under water or over clouds.
inline aiverse::genesis::goods::Frame handsOf(const aiverse::genesis::nation::History& h) { auto f=aiverse::genesis::goods::frameOf(h.folk); const auto& g=h.work.ground; f.wet=g.under; f.flies=g.abode==aiverse::genesis::nation::Abode::Clouds; return f; }
/// From the first camp ten thousand years before our count to eight thousand after; who has not left by then is told as not leaving.
inline aiverse::genesis::nation::Told coursed(const aiverse::genesis::nation::History& h) {
    namespace nation=aiverse::genesis::nation; namespace choice=aiverse::genesis::choice; namespace course=aiverse::genesis::course; namespace phenomena=aiverse::genesis::phenomena; using nation::Era; constexpr double from=-10000, to=8000;
    const auto home=homeOf(h); const auto story=choice::live(home,from,to); const auto tale=aiverse::genesis::phenomena::unfold(home,story,h.seed); const auto c=course::of(home,story,tale); nation::Told o; o.due.fill(nation::kNever);
    const auto first=[&](Era e, course::Side side, auto is) { for (const auto& s:c.stages) for (const auto& t:s.turns) if (t.side==side && is(t.is)) { o.due[std::size_t(e)]=t.year-from; return; } };
    first(Era::Rooted,course::Side::Food,[](int key) { return key>=0 && ((key>>5)&15)!=0; }); first(Era::Shaped,course::Side::Lore,[](int k) { return k==1; }); first(Era::Driven,course::Side::Work,[](int k) { return k>=16; });
    // GIVEN(woven): a force ten times that of their bodies reaches every house, and word goes with it.
    for (const auto& y:story.years) if (y.homeW>10*home.folk.foodW*std::max(y.people-y.away,1.)) { o.due[std::size_t(Era::Woven)]=y.year-from; break; }
    for (const auto& y:story.years) { nation::Learned q; q.year=y.year-from; bool on=o.learned.empty(); for (std::size_t i=0;i<q.level.size();++i) { q.level[i]=std::round(2*double(y.skill[i]))/2; on|=!o.learned.empty() && q.level[i]!=o.learned.back().level[i]; } if (on) o.learned.push_back(q); }
    if (const double up=choice::upYear(story); up<to) o.due[std::size_t(Era::Leap)]=up-from;
    o.ends=story.ends==choice::Held::Few ? nation::Stall::Few : story.ends==choice::Held::Dark ? nation::Stall::Starved : nation::Stall::Time;
    for (const auto& s:c.stages) {
        Era asks=Era::Wander; const auto want=[&](Era e) { asks=std::max(asks,e); }; for (const auto& t:s.turns) switch (t.side) { case course::Side::Food: if (t.is>=0 && ((t.is>>5)&15)) want(Era::Rooted); break; case course::Side::Work: if (t.is>1) want(Era::Driven); break; case course::Side::Home: if (t.is) want(Era::Leap); break; default: break; }
        o.chapters.push_back({s.from-from,course::said(s),asks});
    }
    const auto hands=handsOf(h); { const aiverse::genesis::goods::Years years(home,story,h.seed); const double globe=4*3.14159265358979*h.radius*h.radius*1e-6; for (const auto& t:aiverse::genesis::throng::history(years,hands,globe*home.land,h.radius,from,to)) {
        // What their force leaves behind follows from where it comes from. Light, wind, water and leaves are there anyway and warm nothing; depths and old fuel bring new heat, and only old fuel, not what grew last year, brings new carbon.
        const auto* n=tale.at(t.year); using phenomena::Source; const double coal=n && n->net.source==Source::Wood && home.ground.coal ? 6e12/(6e12+globe*home.land*1e6*home.ground.fuel*.004) : 0;
        o.crowds.push_back({t.year-from,t.people,t.inland,t.port,t.watts,coal,n && n->net.source==Source::Deep ? 1. : coal}); } }
    o.finds=aiverse::genesis::discoveries::of(home,story,h.seed,&hands); for (auto& f:o.finds) if (f.year<nation::kNever) f.year-=from;
    return o;
}
} // namespace genesis::world
