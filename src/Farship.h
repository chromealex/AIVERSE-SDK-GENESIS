#pragma once
// The ship that a people sends to another star, as a thing one could stand before: src/Starflight.h says who is aboard, how fast they live, what pushes and what
// stops them; here follows what has to be built for that, and src/Shipform.h looks for its form. No engine, no renderer, no chance. docs/starfaring.md.
//
//   const auto s=farship::design(crossing, road, folk);                   // s.can, s.heads, s.fuel, s.ship.parts
//   const auto f=farship::grow(s, folk, matter, seed);              // metres, +z is the way it is pushed
//
// Units: kg, m, s, W. What is assumed stands beside the numbers.
#include "Shipform.h"
#include "Starflight.h"

namespace aiverse::genesis::farship {
using namespace shipwright;
/// kg, tall: of one of them; weight: m/s2 at home; shieldDense: of what keeps the rays off, kg/m3; hotK: the hottest that sheds heat.
struct Folk { double kg=65, tall=1.7, weight=9.81, shieldDense=1050, hotK=1300; };
struct Farship { bool can=false; const char* why=""; double heads=0, years=0, aged=0, fuel=0, start=0, watts=0, ring=0, reach=0, dust=0; Ship ship; };      // aged: years their bodies live through on the way; fuel: kg; start: kg as it leaves; watts: of the jet; ring: kg of the coil that stops it; reach: m, how wide that is once it is laid out; dust: kg/m2 worn off its front

inline Farship design(const starflight::Crossing& c, const starflight::Road& road, const Folk& f) {
    using starflight::Push; using starflight::Stop; using starflight::Kept; Farship o; if (!c.can) { o.why=c.why; return o; } if (c.push!=Push::Tank) { o.why="it is a sheet, not a hull"; return o; }
    o.heads=c.heads; o.years=c.years; o.aged=c.kept==Kept::Bodies ? c.years*c.pace : 0; o.start=c.mass; const bool ring=c.stop==Stop::Field; const double end=c.payload*(ring ? 1.4 : 1.25), all=std::max(c.mass-end,0.); o.fuel=all/(1+c.engine.tank);
    // The shares of Starflight.h: a fifth of what is left without fuel is engine, a seventh of what is carried is the ring.
    const double engine=end*.2, live=c.kept==Kept::Bodies ? c.heads*(f.kg*4+(c.pace<1 ? 400 : 51000)) : 1e4, tools=c.kept==Kept::Bodies ? 5e6 : 4e7; o.watts=engine*c.engine.watts; o.ring=ring ? c.payload*.15 : 0;
    o.dust=.5*road.gas*starflight::kProton*.01*c.speed*c.speed*road.metres/1e7*2;      // as Starflight.h has it, and as much again to spare
    // The ring lies round the middle of a pushed-away gas: so wide that the gas stops the ship in ninety years, or as long as the wire lasts.
    if (ring) { const double press=road.gas*starflight::kProton*c.speed*c.speed; o.reach=std::sqrt(c.payload*1.15*c.speed/(90*kYear)/press/kPi); }
    // Flesh that lives a hundredth as fast still lives years on such a way, and more than half a year without weight is too much for it: then the halls go round.
    const bool turns=o.aged>.41; const double room=c.kept==Kept::Bodies ? live/250 : 400, wide=std::cbrt(room*6/kPi/1.6), warm=c.heads*std::max(c.pace,.02)*400+2e5; auto& s=o.ship;      // W: lamps, cold and thinking machines; assumed
    s.can=true; s.dry=end; s.wet=c.mass; s.propellant=o.fuel/.7; s.power=warm; s.is.weight=turns ? Weight::Pair : Weight::None; s.is.source=Source::Own; s.is.drive=Drive::Flash; s.is.shield=c.kept==Kept::Record ? 600 : 4500; s.spin=turns ? .4*f.weight/(.314*.314) : 0;
    // A hundredth of the force of the jet stays in its throat as heat; what sheds it is told in the mass of the engine. Assumed.
    const double k=f.hotK, cool=(o.watts*.01)/(2*.9*kWarm*k*k*k*k)+warm/(2*.9*kWarm*std::pow(285,4.));
    s.parts={{Part::Home,live,wide*1.6,wide,kPi*wide*wide*1.45,1},{Part::Tank,o.fuel*c.engine.tank,0,0,0,6},{Part::Hold,tools,std::cbrt(tools/300*3),std::cbrt(tools/900)*1.13,0,1},{Part::Engine,engine,0,0,0,3},{Part::Reactor,5e4+warm/1e3,1,1,0,1},{Part::Radiator,cool*4,0,0,cool,4}}; o.can=true; return o;
}
inline shipform::Form grow(const Farship& s, const Folk& f, const shipform::Matter& of, std::uint64_t seed=1, int tries=6000) {
    // What burns there touches no wall: an engine is a cage of coils, so its bodies are told as Part::Truss.
    shipform::Need n; if (!s.can) return {}; n.ship=s.ship; n.of=of; n.tall=f.tall; n.jolt=.01; n.dense=200; n.shieldDense=f.shieldDense; n.large=std::max(1.,std::cbrt(s.start/7e6)); n.rolled=s.ring; n.dust=s.dust; n.burns=true; auto g=shipform::grow(n,seed,tries); for (auto& b:g.bodies) if (b.kind==Part::Engine) b.kind=Part::Truss; return g;      // 200 kg/m3: frozen heavy hydrogen and helium
}
} // namespace aiverse::genesis::farship
