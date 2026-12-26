#pragma once
// GENESIS, what a people can notice of nature with the body it has, before anybody has made an instrument.
//
//   senses::Senses s; s.volt=1e-4;                    // a skin that feels a current in the water
//   senses::asks(s,mark)                              // how fine a craft it takes to notice it: 0, their own body tells them
//
// Everything nature does leaves a mark that can be measured: so much brighter, so many degrees warmer, so many newtons, pascals, volts. A sense has a least mark it
// feels. What is fainter has to be made larger first, and an instrument makes a mark larger as far as it is made truly: two levels of craft are ten times, as in
// Reach.h. So nobody says at which level a thing is found: we need a coil and a needle to see that a magnet drives a current, whoever feels a thousandth of a volt
// has always known it, and who has no eyes finds the burning glass by its warmth. No engine, no files, no chance.
#include "DetMath.h"
#include <algorithm>
#include <array>

namespace aiverse::genesis::senses {
/// The least each body feels; 0: it has no such sense. As ours: a hundredth of the light, a tenth of a degree at the finger tips, a thousandth of a newton, the faintest sound, a volt on the tongue.
struct Senses { double light=.01, warmK=.1, newton=1e-3, pascal=2e-5, volt=1, tesla=0; };
/// What one sees, feels and hears of a thing at arm's length, with what lies about in nature; 0: nothing. light: change of brightness, a share.
struct Mark { double light=0, warmK=0, newton=0, pascal=0, volt=0, tesla=0; };
/// Level of craft from which it is noticed: by the sense that tells most. Where a body has no sense for it at all, another sense has to be led to it. GIVEN(led): that makes it a hundred times fainter, four levels.
inline double asks(const Senses& s, const Mark& m) {
    double best=1e9; const auto by=[&](double least, double mark) { if (least>0 && mark>0) best=std::min(best,2*dmath::log(least/mark)/2.302585093); };
    by(s.light,m.light); by(s.warmK,m.warmK); by(s.newton,m.newton); by(s.pascal,m.pascal); by(s.volt,m.volt); by(s.tesla,m.tesla);
    const Senses ours; const auto led=[&](double mark, double least) { if (mark>0) best=std::min(best,4+std::max(2*dmath::log(least/mark)/2.302585093,0.)); }; led(m.light,ours.light); led(m.warmK,ours.warmK); led(m.newton,ours.newton); led(m.pascal,ours.pascal); led(m.volt,ours.volt); led(m.tesla,3e-5); return std::clamp(best,0.,14.);
}
} // namespace aiverse::genesis::senses
