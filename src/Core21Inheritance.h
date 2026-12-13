#pragma once
#include "Core21Types.h"

namespace aiverse::genesis::core21::inheritance {

struct Trace {
    Bits bits;
    std::array<int,3> bytes;
};

inline bool binary(Bits b) {
    return (b.bias == 0 || b.bias == 1) && (b.share == 0 || b.share == 1)
        && (b.tag == 0 || b.tag == 1);
}

// GPU-TWIN: exempt — scalar draw on an accepted proposal, no state or cursor.
[[nodiscard]] inline Trace trace(const State& s, I id, Bits parent,
                                 bool transmit=true, bool change=true) {
    if (s.index < 0 || id < 0 || s.config.pairId.empty() ||
        s.config.pairId.find('/') != std::string::npos || !binary(parent))
        throw std::invalid_argument("C5 invalid address or field");
    const auto draw = [&](const char* label) {
        const auto h = key(s,id,label);
        const auto digit = [](char c) { return c <= '9' ? c-'0' : c-'a'+10; };
        return 16*digit(h[0])+digit(h[1]);
    };
    Trace out{transmit ? parent : Bits{}, {draw("bias"),draw("share"),draw("tag")}};
    if (change && enabled(s.config,"metabolism")) {
        out.bits.bias ^= out.bytes[0] < 32;
        out.bits.share ^= out.bytes[1] < 32;
        out.bits.tag ^= out.bytes[2] < 32;
    }
    return out;
}

inline void apply(const State& s, Step& t) {
    if (t.rows.size()!=s.nodes.size()) throw std::invalid_argument("C5 row count");
    I previous=-1;
    for (std::size_t i=0; i<t.rows.size(); ++i) {
        const auto& r=t.rows[i];
        if (r.id!=s.nodes[i].id || r.id<=previous || r.child < -1 || r.lot < -1 ||
            (r.child==-1)!=(r.lot==-1) ||
            (r.child!=-1 && (r.dead || r.sleep || r.child==r.id || !binary(s.nodes[i].bits))))
            throw std::invalid_argument("C5 invalid birth row");
        previous=r.id;
    }
    for (std::size_t i=0; i<t.rows.size(); ++i) {
        auto& r=t.rows[i];
        if (r.child!=-1) r.bits=trace(s,r.id,s.nodes[i].bits).bits;
    }
}

} // namespace aiverse::genesis::core21::inheritance
