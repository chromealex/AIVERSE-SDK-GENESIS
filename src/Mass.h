#pragma once
// A thing that was built, as the matter that lies in it and nothing else: a block of cells, in each what it is made of, how full it is and when it was laid. No walls, no roofs,
// no names. Whoever thinks fills the cells, whoever shows them (examples/world/AbodeMass.h) finds the surfaces. Metres; x forward, y to the left, z up; the ground is z=0.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace genesis::world::mass {

/// What is left free is not all the same: outside, a room, a way through, a hole for light, a hole for smoke. Water stands in what was dug or dammed.
enum class Air : std::uint8_t { Outside, Room, Way, Light, Smoke };
inline constexpr std::uint8_t kNothing=0, kWater=255;
/// stuff: 0 nothing, 255 water, else aiverse::genesis::fabric::Kind + 1. fill: how much of the cell it takes, 255 all; in a cell of nothing: Air. laid: the how manieth step of the
/// work put it there; steps are seen as seams. Thinner than a cell (a film, a pole, a cord): one row of cells that are filled a little; the thickness follows from the fill.
struct Cell { std::uint8_t stuff=kNothing, fill=0; std::uint16_t laid=0; };
/// Of what size the pieces are that a stuff of the mass is laid of, metres: along the wall, across, high, the joint between them, how untrue they are.
/// shape, for whoever draws them: 0 straight rows, 1 honeycombs, 2 scales with a round foot, 3 stones as they came, 4 lozenges, 5 wedges by turns, 6 cushions; src/Pieces.h finds 0, 1, 3, 4 and 6. It
/// follows from the numbers beside it. slant: degrees by which the beds go up and down, along being the width of a piece and high from row to row; bulge: 0 flat sides, 1 round ones; taper: share by which one end is narrower.
struct Pieces { std::uint8_t stuff=kNothing; float along=0, across=0, high=0, joint=0, off=0; std::uint8_t shape=0; float slant=0, bulge=0, taper=0; };
struct Mass {
    std::uint32_t seed=1; double cell=.2; int nx=0, ny=0, nz=0; double x0=0, y0=0, z0=0;      // the corner of the block; z0 under the ground, or it stands on nothing
    std::vector<Cell> cells; std::vector<Pieces> pieces;      // pieces: only of what is laid of them, one for a stuff
    Pieces of(std::uint8_t stuff) const { for (const auto& p:pieces) if (p.stuff==stuff) return p; return {}; }
    static constexpr int kMost=600000;
    void make(double size, double x, double y, double z, int n, int m, int k) { cell=size; x0=x; y0=y; z0=z; nx=n; ny=m; nz=k; cells.assign(std::size_t(n)*std::size_t(m)*std::size_t(k),{}); }
    bool in(int i, int j, int k) const { return i>=0 && j>=0 && k>=0 && i<nx && j<ny && k<nz; }
    std::size_t at(int i, int j, int k) const { return (std::size_t(k)*std::size_t(ny)+std::size_t(j))*std::size_t(nx)+std::size_t(i); }
    Cell get(int i, int j, int k) const { return in(i,j,k) ? cells[at(i,j,k)] : Cell{}; }
    /// The middle of a cell.
    double x(int i) const { return x0+(i+.5)*cell; } double y(int j) const { return y0+(j+.5)*cell; } double z(int k) const { return z0+(k+.5)*cell; }
    bool good() const { return nx>0 && ny>0 && nz>0 && cell>.02 && std::isfinite(cell+x0+y0+z0) && cells.size()==std::size_t(nx)*std::size_t(ny)*std::size_t(nz) && cells.size()<=std::size_t(kMost); }
    /// The same without its repetitions, for a way between threads or a file; back: false if it is damaged.
    std::vector<std::uint32_t> packed() const { std::vector<std::uint32_t> o; for (std::size_t i=0;i<cells.size();) { std::size_t n=i+1; const auto& c=cells[i]; while (n<cells.size() && cells[n].stuff==c.stuff && cells[n].fill==c.fill && cells[n].laid==c.laid) ++n; o.push_back(std::uint32_t(n-i)); o.push_back(std::uint32_t(c.stuff)|std::uint32_t(c.fill)<<8|std::uint32_t(c.laid)<<16); i=n; } return o; }
    bool unpack(const std::vector<std::uint32_t>& p) { const std::size_t all=std::size_t(std::max(nx,0))*std::size_t(std::max(ny,0))*std::size_t(std::max(nz,0)); cells.clear(); if (all>std::size_t(kMost) || p.size()%2) return false; for (std::size_t i=0;i+1<p.size();i+=2) { if (p[i]>all-cells.size()) return false; cells.insert(cells.end(),p[i],Cell{std::uint8_t(p[i+1]),std::uint8_t(p[i+1]>>8),std::uint16_t(p[i+1]>>16)}); } return good(); }
    /// The same as bytes, for a file: "MASS", then the numbers of the block, then packed(); "MASH": after that the pieces; "MASP": pieces of an older file, without their form. Several may stand one after the other.
    void write(std::vector<std::uint8_t>& o) const { const auto put=[&](const auto& v) { const auto* b=reinterpret_cast<const std::uint8_t*>(&v); o.insert(o.end(),b,b+sizeof v); }; const auto p=packed(); put(pieces.empty() ? kMark : kShaped); put(seed); put(cell); put(x0); put(y0); put(z0); put(std::int32_t(nx)); put(std::int32_t(ny)); put(std::int32_t(nz)); put(std::uint32_t(p.size())); for (auto w:p) put(w); if (!pieces.empty()) { put(std::uint32_t(pieces.size())); for (const auto& q:pieces) { put(std::uint32_t(q.stuff)); put(q.along); put(q.across); put(q.high); put(q.joint); put(q.off); put(std::uint32_t(q.shape)); put(q.slant); put(q.bulge); put(q.taper); } } }
    /// Reads one from `at` on and moves `at` behind it; false: it is no mass, or damaged.
    bool read(const std::uint8_t* from, std::size_t size, std::size_t& at) { const auto get=[&](auto& v) { if (size<at || size-at<sizeof v) return false; std::memcpy(&v,from+at,sizeof v); at+=sizeof v; return true; }; std::uint32_t mark=0, n=0; std::int32_t a=0, b=0, c=0; if (!get(mark) || (mark!=kMark && mark!=kPieced && mark!=kShaped) || !get(seed) || !get(cell) || !get(x0) || !get(y0) || !get(z0) || !get(a) || !get(b) || !get(c) || !get(n) || n>(size-at)/4 || a<1 || b<1 || c<1 || a>4096 || b>4096 || c>4096) return false; nx=a; ny=b; nz=c; std::vector<std::uint32_t> p(n); for (auto& w:p) if (!get(w)) return false; pieces.clear(); if (mark!=kMark) { std::uint32_t k=0; if (!get(k) || k>255) return false; for (std::uint32_t i=0;i<k;++i) { Pieces q; std::uint32_t s=0; if (!get(s) || s<1 || s>254 || !get(q.along) || !get(q.across) || !get(q.high) || !get(q.joint) || !get(q.off)) return false; if (!(q.along>.01f && q.across>.01f && q.high>.01f && q.joint>=0 && q.off>=0 && q.along<20 && q.across<20 && q.high<20 && q.joint<1 && q.off<1)) return false; if (mark==kShaped) { std::uint32_t f=0; if (!get(f) || f>255 || !get(q.slant) || !get(q.bulge) || !get(q.taper) || !(q.slant>=0 && q.slant<90 && q.bulge>=0 && q.bulge<=1 && q.taper>-1 && q.taper<1)) return false; q.shape=std::uint8_t(f); } q.stuff=std::uint8_t(s); pieces.push_back(q); } } return unpack(p); }
    static constexpr std::uint32_t kMark=0x5353414Du, kPieced=0x5053414Du, kShaped=0x4853414Du;
};

} // namespace genesis::world::mass
