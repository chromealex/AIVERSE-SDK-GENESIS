#pragma once
#include "Core20Types.h"
#include <limits>

namespace aiverse::genesis::core20::ancestry {

// GPU-TWIN: exempt — scalar validation of one journal reference, no model update.
namespace detail {
inline void require(bool valid, const char* message) {
    if (!valid) throw std::invalid_argument(message);
}
inline bool bitsValid(const Bits& b) {
    return (b.bias==0 || b.bias==1) && (b.share==0 || b.share==1) && (b.tag==0 || b.tag==1);
}
inline bool sameBits(const Bits& x, const Bits& y) {
    return x.bias==y.bias && x.share==y.share && x.tag==y.tag;
}
inline I address(I capacity, I index, I rank) {
    require(capacity>=2 && index>=0 && rank>=0 && rank<capacity &&
            index<=(std::numeric_limits<I>::max()-2-rank)/capacity, "birth address");
    return 2+capacity*index+rank;
}
inline bool validOrigin(const Node& n, I index, I capacity) {
    if (n.id<0 || n.founder<0 || n.founder>1 || !bitsValid(n.bits)) return false;
    if (n.id<2) return n.id==n.founder && n.parent==-1 && n.born==-1 && n.depth==0;
    return capacity>=2 && n.parent>=0 && n.parent<n.id && n.born>=0 && n.born<index &&
           (n.id-2)/capacity==n.born && n.depth>0 && n.depth<=n.born+1;
}
} // namespace detail

// Candidate only. C17 calls this for accepted bind claims and commits the window.
inline Birth birth(const State& s, const Node& parent, I child, const Bits& bits) {
    using detail::require;
    const auto cap=s.config.capacity;
    require(cap>=2 && s.index>=0 && s.index<s.config.windows &&
            s.nodes.size()<=static_cast<std::uint64_t>(cap), "birth scope");
    require(detail::validOrigin(parent,s.index,cap) && detail::bitsValid(bits), "parent origin or bits");
    const auto it=std::lower_bound(s.nodes.begin(),s.nodes.end(),parent.id,
        [](const Node& n, I id) { return n.id<id; });
    require(it!=s.nodes.end() && it->id==parent.id && it->founder==parent.founder &&
            it->parent==parent.parent && it->depth==parent.depth && it->born==parent.born &&
            it->energy_J==parent.energy_J && it->sleep==parent.sleep &&
            detail::sameBits(it->bits,parent.bits), "parent absent or changed");
    const auto rank=static_cast<I>(it-s.nodes.begin());
    require(child==detail::address(cap,s.index,rank) && child>parent.id &&
            child>s.nodes.back().id, "invalid child id");
    return Birth{child,parent.id,parent.founder,parent.depth+1,s.index,bits};
}
} // namespace aiverse::genesis::core20::ancestry
