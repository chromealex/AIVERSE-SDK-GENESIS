#pragma once
// Checks of state that was read from bytes (a save, a late join, a rollback): the archive
// (Snapshot.h) proves that the bytes have the right shape, valid() of each simulation proves
// that the values can be stepped and drawn. Bytes that pass may still be a strange world, but
// never an index out of range, an unknown enum value, a NaN, a number that overflows the
// integer arithmetic, or a clock so far behind that catching up would hang the game.
//
// The bounds are wide on purpose: whatever a running world can produce has to pass, or a
// rollback and a good save would be refused.
#include <cmath>
#include <cstdint>

namespace aiverse::genesis::valid {

using I=std::int64_t;

// The land a world is played on: +-1000 km. World::setPlayer keeps players inside. Squares of
// distances in millimetres between two points of it fit 64 bits.
inline constexpr float kFarM=1.0e6f;
inline constexpr I kFarMm=1050000000;          // with a margin for what lives around a player at the edge
inline constexpr I kTicks=I(1)<<33;            // nine years of play without a break
inline constexpr I kMs=I(1)<<42;               // game clocks, milliseconds
inline constexpr I kCount=I(1)<<40;            // totals and levels
inline constexpr I kBehindMs=I(30)*86400000;   // most a clock may have to catch up in one step

inline bool number(float v,float limit=1.0e7f) { return std::abs(v)<=limit; }      // false for NaN
inline bool number(double v,double limit=1.0e10) { return std::abs(v)<=limit; }
inline bool place(float x,float z) { return number(x,kFarM*1.05f) && number(z,kFarM*1.05f); }
inline bool whole(I v,I limit=kCount) { return v>=-limit && v<=limit; }
inline bool place(I xMm,I zMm) { return whole(xMm,kFarMm) && whole(zMm,kFarMm); }
template<class E> bool known(E e,int count) { return int(e)>=0 && int(e)<count; }
inline bool index(I i,std::size_t size) { return i>=0 && std::uint64_t(i)<size; }
inline bool indexOrNone(I i,std::size_t size) { return i==-1 || index(i,size); }
template<class V,class F> bool all(const V& v,F&& f) { for (const auto& x:v) if (!f(x)) return false; return true; }

} // namespace aiverse::genesis::valid
