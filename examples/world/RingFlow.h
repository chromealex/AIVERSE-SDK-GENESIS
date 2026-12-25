#pragma once
// How the rings of a planet turn: every radius at its own speed, the inner overtaking the outer. Only numbers, no renderer.
//
//   RingFlow flow; flow.gm=..; flow.run(seconds, r);       // time goes by, seen from somebody who flies with the ring at r metres from the axis
//   eye turned about the axis by flow.drift(r)*seconds     // that somebody, in the axes of the planet
//   const auto h=flow.spot(place); const auto w=flow.row(h,shift); w.along(band)      // where a band of a lattice of blocks has got to
//
// The blocks stand on lattices of bands kBand metres wide. A band is stiff and moves at the speed of its middle, so two that touch slip past
// each other by some millimetres a second, as the streams of a real ring do. Metres, seconds, axes of the planet; angles are atan2(z,x) there.
#include "../planet/Tile.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace genesis::world {

class RingFlow {
    using Vec=planet::Vec;
public:
    static constexpr double kBand=16;
    /// m3/s2; flattening of the pull; radius of the equator; how fast the planet's axes turn about y, radians a second. The ring turns the same way.
    double gm=0, j2=0, radius=1, spin=0;

    /// Radians a second on a circle, Kepler round a flattened planet.
    double rate(double r) const { return r>0 ? std::sqrt(gm/(r*r*r)*(1+1.5*j2*(radius/r)*(radius/r))) : 0; }
    /// The same in the axes of the planet, as an angle atan2(z,x) grows.
    double drift(double r) const { return spin-way()*rate(r); }

    /// Time goes by. The frame of the pattern flies with the ring at r.
    void run(double seconds, double r) { clock_+=seconds; lag_+=rate(r)*seconds; frame_=std::remainder(frame_+drift(r)*seconds,2*planet::kPi); }
    double clock() const { return clock_; }
    /// Share of a day, for whatever swings and spins: all of it does so a whole number of times a day.
    double day() const { const double d=clock_/86400; return d-std::floor(d); }

    /// A place: from the axis, over the plane, its angle in the flying frame, outwards (x, z) in the axes of the planet.
    struct Spot {
        double r=0, y=0, turn=0, c=1, s=0;
        /// Outwards, up, along: from there to the axes of the planet and back.
        Vec out(Vec p) const { return {p.x*c-p.z*s,p.y,p.x*s+p.z*c}; }
        Vec in(Vec p) const { return {p.x*c+p.z*s,p.y,p.z*c-p.x*s}; }
    };
    Spot spot(Vec p) const { Spot h; h.r=std::hypot(p.x,p.z); h.y=p.y; if (h.r>0) { h.c=p.x/h.r; h.s=p.z/h.r; } h.turn=std::remainder(std::atan2(p.z,p.x)-frame_,2*planet::kPi); return h; }

    /// The place among the bands of a lattice that begins at `shift` metres from the axis.
    struct Row {
        std::int64_t band=0; double in=0;         // the band and metres into it
        double u=0, v=0, w=0;                     // the place along band+n, in widths of a band: u+n*v+n*n*w
        double along(std::int64_t b) const { const double n=double(b-band); return u+n*(v+n*w); }
    };
    Row row(const Spot& h, double shift) const {
        Row q; q.band=std::int64_t(std::floor((h.r-shift)/kBand)); q.in=h.r-shift-double(q.band)*kBand; constexpr int kStep=16;
        const auto at=[&](double b) { const double r=std::max((b+.5)*kBand+shift,1.0); return r*(h.turn+way()*(rate(r)*clock_-lag_))/kBand; };
        const double b=double(q.band), low=at(b-kStep), high=at(b+kStep); q.u=at(b); q.v=(high-low)/(2*kStep); q.w=(high+low-2*q.u)/(kStep*kStep);
        return q;
    }

private:
    double clock_=0, lag_=0, frame_=0;
    double way() const { return spin<0 ? -1 : 1; }
};

} // namespace genesis::world
