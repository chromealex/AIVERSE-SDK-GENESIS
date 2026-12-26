#pragma once
// GENESIS: what makes a limb look like a limb and not like a pipe. A rod of Soma.h is even from end to end; living limbs are not, and each of the reasons is mechanical:
//   - two bones meet in gristle, which bears a tenth of what bone bears, so a joint is wider than the shaft [Currey 2002];
//   - muscle sits near the trunk and pulls by a tendon, because weight far out costs the most to swing: flesh gathers at the upper end, the lower one is thin [Biewener & Patek 2018];
//   - a finger that closes round a thing has joints, rests half bent by the pull of its own muscles, has a soft pad where it presses and a hard edge on the other side.
// A limb without hard parts has none of it and only gets thinner. Nothing is told here of any one people or beast; lengths and girths stay those of the body.
#include "Integument.h"
#include "Soma.h"

namespace aiverse::genesis::integument::limbs {

// GIVEN(finger): joints of a finger lie at 45 and 77 hundredths of it, as in most hands and feet that hold; at rest they are bent by 14 and 16 degrees.
inline constexpr int kLinks=3; inline constexpr double kAt[kLinks+1]{0,.45,.77,1}, kBent[kLinks]{0,14,16};

/// Rods that end a limb, with bone inside, much shorter than what they hang on, and that nothing stands on.
inline std::vector<char> fingers(const soma::Body& b) {
    std::vector<char> o(b.rods.size(),0), kids(b.rods.size(),0), stands(b.rods.size(),0); for (const auto& r:b.rods) if (r.parent>=0) kids[std::size_t(r.parent)]=1; for (const auto& t:b.ground) stands[std::size_t(t.rod)]=1;
    for (std::size_t i=0;i<o.size();++i) { const auto& r=b.rods[i]; if (r.order<1 || r.parent<0 || kids[i] || stands[i] || r.hardT<=0 || r.shell>.5) continue; const auto& p=b.rods[std::size_t(r.parent)]; if (p.order<1) continue; const double l=soma::len(r.b-r.a), w=.25*(r.wideA+r.wideB+r.highA+r.highB); o[i]=l>3*w && w<.75*.5*(p.wideB+p.highB); }
    return o;
}
/// The joints of a finger from a to b, bent towards the way `on` its hand goes on, so that all fingers of a hand close on one place.
inline std::array<V,kLinks+1> bent(V a, V b, V on) {
    const V d=b-a; const double l=len(d); std::array<V,kLinks+1> o{a,a,a,a}; V way=unit(d), axis=cross(way,unit(on)); const bool turns=len(axis)>.05; axis=unit(axis);
    for (int i=0;i<kLinks;++i) { if (turns) { const double t=kBent[i]*kPi/180; way=unit(way*std::cos(t)+cross(axis,way)*std::sin(t)); } o[std::size_t(i)+1]=o[std::size_t(i)]+way*(l*(kAt[i+1]-kAt[i])); }
    return o;
}

/// After all bones, muscles and claws are laid: the girth along every limb, and what is hard at the ends of fingers. of: the bones of every rod.
inline void shape(Form& f, const soma::Body& b, const std::vector<std::vector<int>>& of, const std::vector<char>& finger) {
    std::vector<char> kids(b.rods.size(),0), flesh(b.rods.size(),0); for (const auto& r:b.rods) if (r.parent>=0) kids[std::size_t(r.parent)]=1; for (const auto& m:b.muscles) if (m.belly>0) flesh[std::size_t(m.to)]=1; int claws=0; for (std::size_t i=0;i<finger.size();++i) claws+=finger[i];
    for (std::size_t i=0;i<b.rods.size();++i) { const auto& r=b.rods[i]; if (r.order<1 || of[i].empty()) continue; const bool hard=r.hardT>0 && r.shell<.5, last=!kids[i];
        if (finger[i]) { for (std::size_t k=0;k<of[i].size();++k) { Bone& o=f.bones[std::size_t(of[i][k])]; o.shaft=.80; o.knob=k ? 1.06 : 1; if (k+1==of[i].size()) { o.shaft=.92; o.end=.70; } }
            // GIVEN(nail): horn on every finger with a bone in it, a little longer than the finger is thick; all that climb, dig or hold by bone on the Earth have it [Hamrick 2001]. Not where fingers are so many that horns would take the faces of the skin.
            if (claws<=24) { const int k=of[i].back(); const Bone& o=f.bones[std::size_t(k)]; const V d=unit(o.b-o.a), first=unit(f.bones[std::size_t(of[i][0])].b-f.bones[std::size_t(of[i][0])].a); V back=first-d*dot(first,d); back=len(back)>.02 ? unit(back) : unit(o.up-d*dot(o.up,d)); const double w=o.rb*std::min(1.,o.flat); f.horns.push_back({k,o.b+back*(w*.42)-d*(w*.35),unit(d-back*.10),back*(-w*.9),w*2.1,w*.42,false}); }
            continue; }
        if (!hard) continue; const double thick=.25*(r.wideA+r.wideB+r.highA+r.highB), core=std::clamp(r.hardR/std::max(thick,1e-12),0.,.95);
        // The more of the girth is bone, the less there is to gather and to thin out; the joint keeps what its bone asks for.
        for (std::size_t k=0;k<of[i].size();++k) { Bone& o=f.bones[std::size_t(of[i][k])]; o.shaft=mix(.80,.90,core); o.belly=flesh[i] ? 1 : mix(1.10,1.0,core); o.knob=1.02; if (last) o.end=.82; } }
}

} // namespace aiverse::genesis::integument::limbs
