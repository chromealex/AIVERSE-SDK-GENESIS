#pragma once
// Who lives in the water of an invented planet (src/Waters.h), in the words of life::Computed (SeaKinds.h), and their models as the under-water
// layer takes them. Made in a worker of the page when somebody comes near the sea, like the beasts of the land (Made.h).
#include "Made.h"
#include "../../src/Waters.h"

namespace genesis::world::made {
namespace S=aiverse::genesis::waters;

/// A line for each kind, see life::Computed. files: sea:PLANET:NUMBER, with ~ at the end for a body one sees through.
inline std::string waters(const std::string& id, const B::Input& in) {
    std::string text; int n=0; char t[400];
    for (const auto& k:S::dwellers(in)) {
        const auto& s=k.shape; const double L=s.length; using F=S::Form; int move=1; double rate=3.6/std::sqrt(L), stroke=.55;
        switch (s.form) {
            case F::fish: if (s.lure>0) { rate=1.3; stroke=.4; } break;
            case F::eel: rate=2.4/std::sqrt(L); stroke=.5; break;
            case F::whale: move=2; rate=std::clamp(2.6/std::sqrt(L),.35,3.); stroke=.9; break;
            case F::ray: move=3; rate=1.9/std::sqrt(L); stroke=1; break;
            case F::jelly: move=4; rate=1.9; stroke=1; break;
            case F::walker: move=8; rate=3; stroke=1; break;
            case F::squid: move=9; rate=1.8; stroke=1; break;
            case F::swimmer: move=5; rate=std::clamp(3/std::sqrt(L),.5,2.4); stroke=1; break;
            case F::flower: move=6; rate=1; stroke=.09; break;
            case F::tubes: move=6; rate=1; stroke=.015; break;
        }
        std::snprintf(t,sizeof t,"kind sea:%s:%d%s %d %.3g %.3g %d %.3g %d %.5g %.5g %.5g %.5g %.4g %d|",id.c_str(),n++,s.form==F::jelly ? "~" : "",move,rate,stroke,int(k.go),k.speed,k.count,k.deep[0],k.deep[1],k.off[0],k.off[1],L,int(s.form==F::fish && k.count>20 && k.deep[0]>150));
        text+=t+k.name+"|"+k.line+"|"+(k.film ? "1" : "0")+"\n";
    }
    return text;
}
/// One of them whole. Pictures of the small are smaller: nobody is close to a hand's length of fish for long.
inline bool dweller(const B::Input& in, int kind, bool lean, S::Model& out) {
    const auto all=S::dwellers(in); if (kind<0 || kind>=int(all.size())) return false;
    const auto& s=all[std::size_t(kind)].shape; out=S::model(s,(s.length>.8 ? 1024 : 512)/(lean ? 2 : 1)); return true;
}
} // namespace genesis::world::made
