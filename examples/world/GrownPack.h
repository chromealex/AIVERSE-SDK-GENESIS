#pragma once
// The four pictures of a plant grown on the spot, packed where it grew: a quarter of the memory on the card, and nothing of it passes the page's heap plain.
#include "Bc7.h"
#include "Grown.h"

namespace genesis::world {
/// how: 1 BC7, 2 ETC2 (Bc7::card()), 0 leaves them plain. Afterwards part() is all levels of the picture, the largest first.
inline void pack(Grown& g, int how) {
    if (how<1 || how>2) return;
    for (int k=1;k<Grown::kParts;++k) { auto& own=g.leaves; auto& rind=g.rind; auto& p=k==1 ? own.colour : k==2 ? own.relief : k==3 ? rind.colour : rind.relief; const int side=p.w; if (side<8 || side&(side-1) || p.h!=side) continue;
        Bc7 to(side,side,how==2); to.add(0,0,side,side,p.px.data()); to.finish(); p.px.assign(to.bytes(),to.bytes()+to.size()); p.px.shrink_to_fit(); }
}
} // namespace genesis::world
