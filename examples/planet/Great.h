#pragma once
// Large bridges as they are built. Part of Town.h; what a cell makes of them is in Bridges.h (`Laid`).
//
// The map says of many bridges how they are made (suspension, arch, truss ...) and where their piers and pylons stand; tools/cities/bridges.py
// puts that into cities/bridges.bin, a block for every square of zoom 6. The road, its parapets and its lamps stay those of Bridges.h, on the
// heights found there; what carries it comes from the generator of bridges of the engine (examples/world/Archon.h), bent to the deck and
// moved so that its piers stand where the map has them. Which schemes the map does not tell is a guess by length.
#include "Tile.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <span>
#include <vector>
namespace genesis::town {
enum Scheme_ : std::uint8_t { PlainBeam, Haunched, Cantilevered, Framed, HungFrame, ArchBelow, ArchAbove, TrussBelow, TrussAbove, CableStayed_, Suspended, Combined_, Bascule, LiftSpan, SwingSpan, Floating };       // as BridgeScheme of the engine
/// length and width in metres; at: places of the piers or, for tall ones, of the pylons, 0..1 along it; high: of the pylons, metres, 0 not known.
struct Great { double lat=0, lon=0, turn=0; float length=0, width=0, high=0; std::uint8_t scheme=0, stuff=0; bool told=false, towers=false; std::vector<float> at;
    bool tall() const { return scheme==CableStayed_ || scheme==Suspended; }
    /// How high over the water a ship wants the middle of a long one, metres along it from its middle; nought for the others.
    double lift(double s) const { return !tall() || length<300 ? 0 : std::min(std::clamp(length*.03,6.,48.),std::max(length*.5-std::fabs(s),0.)*.045); } };
/// One block of bridges.bin, inflated.
inline std::vector<Great> readGreat(std::span<const std::uint8_t> b) {
    std::vector<Great> o; std::size_t p=0; const auto num=[&](int n) { std::uint32_t v=0; for (int i=0;i<n;++i) v|=std::uint32_t(b[p++])<<8*i; return v; };
    while (p+19<=b.size()) { Great g; g.lon=std::int32_t(num(4))*1e-7; g.lat=std::int32_t(num(4))*1e-7; g.turn=num(2)/65536.*2*planet::kPi; g.length=float(num(2))*.1f; g.width=float(num(2))*.1f; g.scheme=std::uint8_t(num(1)); g.stuff=std::uint8_t(num(1)); const auto f=num(1); g.told=f&1; g.towers=(f&2)!=0; g.high=float(num(1)*2);
        const auto n=num(1); if (p+2*n>b.size() || g.scheme>Floating || g.stuff>4) return o; for (std::uint32_t i=0;i<n;++i) g.at.push_back(float(num(2))/65535); o.push_back(std::move(g)); }
    return o;
}
/// Where the deck of a bridge changes from one span to the next, 0..1 along it, both ends with it.
inline std::vector<double> spansOf(const Great& g) {
    std::vector<double> o{0}; const double L=g.length;
    if (!g.at.empty() && (!g.tall() || g.towers)) { double most=0, last=0; std::vector<double> at; for (const float a:g.at) if ((a-last)*L>=5 && (1-a)*L>=5) at.push_back(a), last=a; last=0; for (const double a:at) most=std::max(most,a-last), last=a; most=std::max(most,1-last);
        // A map that knows two of nine piers is no plan of the bridge.
        if (!at.empty() && (g.tall() || most*L<160)) { o.insert(o.end(),at.begin(),at.end()); o.push_back(1); return o; } }
    if (g.tall() || ((g.scheme==Cantilevered || g.scheme==HungFrame) && L<350) || g.scheme==Bascule || g.scheme==LiftSpan) return {0,.22,.78,1};
    const double each=g.scheme==Cantilevered || g.scheme==HungFrame ? 90 : g.scheme==PlainBeam ? 18 : g.scheme==ArchBelow ? (g.stuff==3 ? 19 : 42) : g.scheme==ArchAbove ? 170 : g.scheme==TrussAbove || g.scheme==TrussBelow || g.scheme==Combined_ ? 70 : g.scheme==SwingSpan ? L/2 : g.scheme==Floating ? L : 46;
    const int n=std::clamp(int(std::lround(L/each)),1,240); for (int i=1;i<=n;++i) o.push_back(double(i)/n); return o;
}
/// What carries a deck, in metres: along it from its beginning, up from the road, to the right from the middle. stuff: 0 concrete, 1 stone, 2 steel, 3 cables, 4 timber, 5 road.
struct Bearers { struct Spot3 { float s, up, o, ns, nu, no; }; std::vector<Spot3> points; std::array<std::vector<std::uint32_t>,6> index; };
/// Set by who has the generator: the bridge, where its spans begin and end in metres along it, metres from the road down to the bed and to the water, detail as in mesh().
/// Not set: every bridge is a deck on plain piers.
inline std::function<Bearers(const Great&, const std::vector<double>&, double, double, int)> greatWorks;
}
