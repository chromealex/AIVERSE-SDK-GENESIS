#pragma once
// The tail of a standing or walking animal: it rests, and now and then one slow wave runs from its base to its tip, a little to one side
// and back through the other. Every animal has its own hours for it, so a herd never swings in step. No renderer: Herd.h turns the bones,
// tail_check.cpp measures.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace genesis::world {

struct Tail {
    double length=1;                                            // metres of the grown animal, from the first bone to the end of the skin
    double heavy=0;                                             // 0: hangs down, a switch against flies; 1: stands out behind the body and balances it

    struct Across { double axis[3]{0,0,1}; double level=0; bool any=false; };
    /// The axis a tail that points this way (side, up, fore of the model) swings about, and how level it lies.
    static Across across(const double (&way)[3]) {
        const double y=way[1], z=way[2], l=std::hypot(y,z); Across a; if (!(l>1e-6)) return a;
        a.any=true; a.axis[1]=-z/l; a.axis[2]=y/l; a.level=std::clamp((std::fabs(z)/l-.7)/.25,0.0,1.0); return a;
    }

    static constexpr double kHang=.16, kLevel=.085;             // radians of one bone at the height of the wave
    /// Seconds of one wave: a long tail swings as slowly as a pendulum of its length.
    double wave() const { return std::max(1.1,2.3*std::sqrt(length)); }
    /// Seconds from one wave to the next, the wave with its way along the tail among them: rest is the longer part by far.
    double every() const { return wave()*(4.5+1.5*heavy)+4; }
    /// Turn of bone i of n, radians to the side, `t` seconds after some beginning.
    double turn(std::uint32_t id, double t, std::size_t i, std::size_t n) const {
        const double span=every(), at=t/span+chance(id,0x51ed27u), slot=std::floor(at); const auto k=std::uint32_t(std::int64_t(slot));
        const double late=double(i)/double(std::max<std::size_t>(n,1))*.45, whole=1.45*wave();
        const double start=chance(id,k*2+1)*(span-whole), x=((at-slot)*span-start)/wave()-late; if (x<=0 || x>=1) return 0;
        const double much=chance(id,k*2+2), side=much<.5 ? -1 : 1, bell=std::sin(kPi*x);
        return side*(.55+.45*std::fabs(2*much-1))*(kHang+(kLevel-kHang)*heavy)*1.54*bell*bell*std::sin(2*kPi*x);
    }
private:
    static constexpr double kPi=3.14159265358979323846;
    static double chance(std::uint32_t id, std::uint32_t k) { std::uint32_t h=id*2654435761u^k*0x9e3779b1u; h^=h>>15; h*=0x2c1b3c6du; h^=h>>12; h*=0x297a2d39u; h^=h>>15; return double(h>>8)/16777216.0; }
};

} // namespace genesis::world
