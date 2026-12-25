#pragma once
// Numbers of a neutron star, no renderer: how its strong pull bends light near it, how fast it is shown turning, how wide its beam is.
// Lengths in GM/c2 where nothing else is said. Neutrons.h draws them; what is measured and what is drawn: docs/neutron-stars.md.
#include "Hole.h"

namespace genesis::world::neutron {
using hole::kPi;
inline constexpr double kLight=299792458.;

/// Light that leaves the surface along it passes the centre at this distance as seen from far away. Every star here is wider than 3.
inline double widest(double R) { return R/std::sqrt(1-2/R); }
/// Half the angle of the disc for an eye that hangs still at r.
inline double edge(double R, double r) { return std::asin(std::min(widest(R)*std::sqrt(1-2/r)/r,1.)); }
/// The angle at the centre between the eye and the place of the surface seen, for a ray that leaves the surface with cosine mu to the
/// upright. The integral of du/sqrt(1/b2-u2+2u3) in pieces, in a form that stays exact for an eye a metre over the ground: as in the shader.
inline double arc(double R, double r, double mu, int pieces=8) {
    const double a=1/R, D=a-1/r, big=widest(R), b2=big*big*(1-mu*mu), A=mu*mu/std::max(b2,1e-30); if (b2<1e-18) return 0; double sum=0;
    for (int i=0;i<pieces;++i) {
        const double t0=double(i)/pieces, t1=double(i+1)/pieces, u=a-D*(t0+t1)*.5, K=(a+u)-2*(a*a+a*u+u*u);
        sum+=2*(t1-t0)*D/(std::sqrt(A+D*K*t0)+std::sqrt(A+D*K*t1));
    }
    return sum;
}
/// The share of the whole surface that is seen from far away; a ball without its pull shows one half.
inline double shown(double R) { return .5*(1-std::cos(std::min(arc(R,1e9,0,4096),kPi))); }
/// Frequency far away over that at the surface.
inline double fades(double R) { return std::sqrt(1-2/R); }
/// Speed of the equator over that of light.
inline double equator(double metres, double turn) { return turn>0 ? 2*kPi*metres/turn/kLight : 0; }
/// From here on nothing can turn with the star: it would have to outrun light. Metres.
inline double cylinder(double turn) { return kLight*turn/(2*kPi); }
/// Half the width of the radio beam, radians: measured on many pulsars, 2.45 degrees over the root of the turn in seconds (Rankin 1990).
/// Beyond 14 degrees it is not followed and below 3 nothing would be seen: the page says that the beam is drawn.
inline double beam(double turn) { return std::clamp(2.45/std::sqrt(std::max(turn,1e-4)),3.,14.)*kPi/180; }
/// How many times slower than in nature the star is shown turning. Thirty flashes a second cannot be shown on a screen and may harm people;
/// close to the ground the surface would run away under the eye, so there it slows down further, and under half a kilometre the eye
/// stands on the star: infinity.
inline double slower(double turn, double altitude, double radius) {
    constexpr double kTurn=7;
    const double k=std::clamp(std::log(std::max(altitude,1.)/500)/std::log(30.),0.,1.), free=k*k*(3-2*k);
    return std::max(turn>0 ? kTurn/turn : 1.,1.)*std::max(1.,std::pow(.6*radius/std::max(altitude,1.),1.2))/free;
}
/// Pull at the surface, m/s2, for somebody who stands there.
inline double pull(double suns, double metres) { const double gm=1.32712440018e20*suns; return gm/(metres*metres)/std::sqrt(1-2*gm/(kLight*kLight*metres)); }
} // namespace genesis::world::neutron
