#pragma once
// Who lives in the water of an invented planet (src/Waters.h), in the words of life::Computed (SeaKinds.h), and their models as the under-water
// layer takes them. Made in a worker of the page when somebody comes near the sea, like the beasts of the land (Made.h).
#include "Made.h"
#include "../../src/Call.h"
#include "../../src/Waters.h"

namespace genesis::world::made {
namespace S=aiverse::genesis::waters;

/// With what one of them makes a sound under water (src/Call.h). Who has neither a bladder, nor hard limbs, nor lungs is dumb: jellies, worms, squids, rays, all that sits.
// GIVEN(seabreath): the whale-like, the paddlers, the armoured and the four-winged of the upper water breathe air, as every such body of the Earth does; by the oxygen of the water against that of the air.
inline aiverse::genesis::call::Voice sung(const B::Input& in, const S::Dweller& k) {
    namespace C=aiverse::genesis::call; using F=S::Form; const auto& s=k.shape; const double kg=1025*.5*s.length*s.length*s.length*s.deep*s.wide, down=std::sqrt(std::max(1.,k.deep[0])*std::max(1.,k.deep[1]));
    const bool lungs=(s.form==F::whale || s.form==F::swimmer || s.form==F::turtle || s.form==F::wings) && k.deep[0]<60, hard=s.form==F::walker || s.form==F::strider, bag=s.form==F::fish || s.form==F::eel || s.form==F::puffer || s.form==F::glider || s.form==F::ribbon; C::Body b; b.kg=kg; b.dumb=!lungs && !hard && !bag; b.lungs=lungs; b.hard=hard; b.skull=s.length*(s.form==F::whale ? .22 : s.form==F::swimmer ? .08 : .16); b.neck=s.form==F::swimmer ? .3*s.length : .05*s.length; b.bodyC=s.form==F::whale ? 37 : double(in.planet.env.temperature_C);
    aiverse::genesis::senses::Site at; at.water=true; at.sound=1500; at.air=1025; at.C=double(in.planet.env.temperature_C); at.g=double(in.planet.env.gravity_mg)/1000; at.depth=down; aiverse::genesis::senses::Life w; w.kg=kg; w.head=b.skull; w.warm=s.form==F::whale; w.speed=k.speed; w.apart=k.count>12 ? 3*s.length : k.count>1 ? 30 : 600;       // GIVEN(sea apart): in a school a few lengths, else tens or hundreds of metres; by how many the water feeds
    // Who finds its food by echo has lips in its nose, as the toothed whales. GIVEN(sea prey): a mouthful is a five-hundredth of the hunter, and it hunts as much by night as by day; by what lives in that water.
    if (s.form==F::whale) { auto h=w; h.foodKg=kg*.002; h.search=.5; h.hunts=h.clear=true; h.night=.5; auto dim=at; dim.light=std::exp(-down/25); b.nosed=aiverse::genesis::senses::grown(dim,h).echo>0; }
    return C::voice(at,w,b,s.seed); }

/// A line for each kind, see life::Computed; behind the last of its words where it lives (pieces of the globe, south north west east) and what it is among those
/// a page names when it has room for a few only: one of each number. files: sea:PLANET:NUMBER, with ~ at the end for a body one sees through.
inline std::string waters(const std::string& id, const B::Input& in) {
    std::string text; int n=0; char t[400]; std::set<std::string> taken;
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
            case F::turtle: move=5; rate=std::clamp(2.6/std::sqrt(L),.5,2.6); stroke=1; break;
            case F::urchin: move=6; rate=.7; stroke=.02; break;
            case F::puffer: rate=2.6/std::sqrt(L); stroke=.35; break;
            default: move=10+int(s.form)-int(F::wings); rate=k.beat*2*S::kPi; stroke=1;      // the ways of Swimming.h, in its order
        }
        std::snprintf(t,sizeof t,"kind sea:%s:%d%s %d %.3g %.3g %d %.3g %d %.5g %.5g %.5g %.5g %.4g %d|",id.c_str(),n++,s.form==F::jelly || s.form==F::chain || s.form==F::comb ? "~" : "",move,rate,stroke,int(k.go),k.speed,k.count,k.deep[0],k.deep[1],k.off[0],k.off[1],L,int(s.form==F::fish && k.count>20 && k.deep[0]>150));
        if (k.hop.stride>0) { std::string line=t; line.pop_back(); std::snprintf(t,sizeof t,"%s %.3g %.3g %.3g %.3g %.3g %.3g|",line.c_str(),k.hop.duty,k.hop.carried,k.hop.rise/L,k.hop.brake,k.hop.sunk/L,k.hop.stride/L); }
        text+=t+(k.realm<0 && taken.insert(k.name).second ? k.name : named({k.name.c_str()},k.deep[0]>=180 || (k.go==S::Go::walk && s.seed%2) ? 9 : 8,s.seed>>7,taken))+"|"+k.line+"|"+(k.film ? "1" : "0")+"|";
        for (std::size_t q=0;q<k.lands.size();++q) { const auto& b=k.lands[q]; std::snprintf(t,sizeof t,"%s%.4g %.4g %.5g %.5g",q ? "," : "",b.south,b.north,b.west,b.east); text+=t; } text+="|"+std::to_string(s.lure>0 ? 10 : int(s.form)+(s.form>F::tubes))+"|"+aiverse::genesis::call::text(sung(in,k))+"\n";
    }
    return text;
}
/// One of them whole. Pictures of the small are smaller: nobody is close to a hand's length of fish for long.
inline bool dweller(const B::Input& in, int kind, bool lean, S::Model& out) {
    const auto all=S::dwellers(in); if (kind<0 || kind>=int(all.size())) return false;
    const auto& s=all[std::size_t(kind)].shape; out=S::model(s,(s.length>.8 ? 1024 : 512)/(lean ? 2 : 1)); return true;
}
} // namespace genesis::world::made
