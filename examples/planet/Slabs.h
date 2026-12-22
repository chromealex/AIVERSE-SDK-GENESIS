#pragma once
// The ground of a hot world under a thick sky, as Venera 9, 10, 13 and 14 saw it on Venus: flat slabs of layered basalt a few
// centimetres thick, cracked and tilted a little, and fine dark soil in between that buries the low ones.
// All of it is height, so slabs have edges, stand before the horizon and are lit as anything else. Same rules as the ice of Ice.h:
// a finer mesh only adds, and the same point asked twice gives the same bits.
//
// The sizes are those of the panoramas: slabs of 0.2 to 2 m, 2 to 12 cm thick. Where they lie is drawn. The loose pieces on them are stones: Scree.h.
#include "Ice.h"

namespace genesis::planet {

/// The ground at eight places.
template<class F> struct SlabAt {
    F up{0.};               // metres above the smooth ground
    F rock{0.};             // share of bare slab, pieces too small for the mesh included; the rest is soil
    F open{1.};             // share of the sky seen from there: less in cracks and at the foot of an edge
    F light{0.};            // brightness of the stone against the mean, about -1..1
};

template<class F> class SlabField : IceField<F> {
    using Base=IceField<F>;
    using Base::wave; using Base::drawn; using Base::value; using Base::piece; using Base::bend; using Base::lerp; using Base::ramp; using Base::step_;
public:
    using V=Vec3<F>;
    SlabField(const IceKind& kind, const Lattice::Frame<F>& frame, double step) : Base(kind,frame,step) {}

    /// P: metres from the frame's middle; n: directions; steep: slope of the land; dust: share of loose ground in the map.
    SlabAt<F> at(const V& P, const V& n, const F& steep, const F& dust) const {
        SlabAt<F> o;
        const F none(0), unit(1), half(.5);
        // Plains of slab and hollows full of soil take turns over tens and hundreds of metres.
        const F bare=clamp01(F(.70)-F(.30)*dust+F(.8)*value(8,P,701)+F(.7)*value(10,P,702)+F(.45)*value(12,P,703));
        // Fine soil lies level: it fills the ground between the slabs up to here.
        const F soil=F(.034)-F(.062)*bare+F(.05)*value(12,P,704)+F(.022)*value(14,P,705)+F(.008)*value(16,P,706);

        const F lift=F(.030)*bare-F(.02), foot=least(lift,soil)-F(.02); // of the beds under the slabs; a slab goes down below the soil, so no edge ends in the air
        const V q=P+bend(P)*F(.8);
        F top(-1), rest(1), mean(0), away(9), joint(9), hidden(0), crack(1), tone(0), face(1);       // away: metres to the nearest edge; hidden: how much of the sky stands behind it
        constexpr struct { int k; double keep, gap, thick, round; } sizes[]={{14,.78,.020,.085,.012},{16,.74,.030,.045,.016},{18,.62,.045,.020,.02}};
        for (const auto& z : sizes) {
            const double lam=wave(z.k), w=drawn(z.k,3,8);
            const F keep=F(z.keep)*smooth(.10,.62,bare)*(unit-smooth(.45,.85,steep));
            const F cover=keep*F(1-3.4*z.gap);
            if (w<=0) { mean+=rest*cover; rest*=unit-cover; continue; }
            const auto v=piece(z.k,q,n,711u+unsigned(z.k),keep,z.round);
            const auto mine=v.id<keep;
            const F a=fract(v.id*F(57.3)), b=fract(v.id*F(171.9)), gap=F(z.gap)*(F(.7)+F(.8)*v.border*v.border*v.fork)*(unit+F(.6)*value(z.k+2,P,721));
            // How many slabs lie there changes from place to place: one that is too many further on ends where it becomes so, on a slope like
            // any other edge, and does not stop at a wall.
            const F room=(keep-v.id)*F(2.);
            F in=pick(mine,least(v.edge-gap,room),most(-v.edge-gap,room))*F(lam);
            const F shade=pick(mine,-in,(v.other+gap)*F(lam));          // metres to the wall that hides the sky
            // Small slabs fill what the large ones left. How far the next large one is changes with a jump where two empty cells of its size
            // meet, so no small slab crosses that line: a joint runs there.
            const F before=away, ends=joint;
            in=least(in,least(away-F(.10*lam),joint-F(.02*lam)));
            // Beds peel off one by one: the edge goes down in steps, each worn back on its own.
            const F thick=F(z.thick)*(F(.45)+F(1.1)*a), worn=value(z.k+1,P,722)+F(.7)*value(z.k+2,P,723)+F(.18)*value(z.k+4,P,724);
            const F slope=most((thick+F(.06))*F(.32),F(4.5*step_));       // the mesh of the viewer has every fourth sample
            const auto rise=[&](const F& d) { return clamp01(d/slope); };
            const F back=F(.10*lam)*(F(.3)+most(worn,none)*F(2.4)), second=rise(in-back), third=rise(in-back*F(2.1)-F(.05*lam)*(unit+worn));
            const F stands=rise(in), profile=stands*(F(.50)+F(.28)*second+F(.22)*third);
            // Each lies a little askew, as its bed gave way under it.
            const F askew=(v.x*(a-half)+v.y*(b-half))*F(.075*lam);
            const F skin=F(.10*z.thick)*(value(z.k+2,P,725)+F(.7)*value(z.k+3,P,726));
            const F high=thick*profile+askew*stands+skin*stands+mix(foot,lift,stands);
            // Thin cracks run across the large ones.
            F split(0);
            if (z.k<18 && wave(z.k+3)>step_*2) {
                const auto u=piece(z.k+2,q+Base::slope(z.k+2,P,733u)*F(.05*wave(z.k+2)),n,731u+unsigned(z.k),unit,.01);
                split=pick(u.border>F(.58),thin(u.edge*F(wave(z.k+2)),F(.0022)+F(.006)*a)*u.fork,none)*smooth(0,.02*lam,in);
            }
            const F on=pick(stands>none,F(w),none)*pick(rest>F(.02),unit,none), body=high-split*thick*F(.55);
            top=pick(stands*on>none,pick(top<F(-.5),mix(F(-.02),body,F(w)),most(top,body)),top);
            face=pick(stands*on>none,stands,face);
            crack=least(crack,unit-on*(F(.62)*split+F(.22)*(unit-second)*smooth(-.02,0,in-back)));
            tone=pick(stands*on>none,(b-half)*F(1.2)+(second+third-unit)*F(.22)-split*F(.8),tone);
            const F d=most(-in,none), far=most(most(d,least(shade,F(9))),F(.002)), wall=most(pick(in>none,high,F(.6*z.thick)+lift)-soil,none);
            // Small slabs end before the large ones, so there no wall of theirs hides the sky; the smallest are too low to hide any.
            const F stay=z.k>=18 ? none : smooth(0,.30*lam,least(before,ends));
            hidden=most(hidden,half*F(w)*stay*(unit-far/root(far*far+wall*wall))); away=least(away,d);
            joint=least(joint,v.edge*F(lam));
            const F there=mix(cover,stands,F(w)); mean+=rest*there; rest*=unit-there;
        }

        // The ground is whichever stands higher.
        const F grains=F(.0016)*(value(19,P,761)+F(.6)*value(21,P,762)+F(.35)*value(23,P,763)), bed=soil+grains;
        const F stone=pick(top>F(-.5),top,F(-9)), blur=F(1/std::max(.004,.7*step_));
        const F out=clamp01(half+(stone-bed)*blur);
        o.up=most(stone,bed);
        const double seen=drawn(18,3,8);
        o.rock=clamp01(mix(mean,out,F(seen)));
        o.light=tone*F(drawn(16,3,8));
        o.open=clamp(mix(unit-hidden*F(1.5),crack*mix(F(.35),unit,face),out),F(.18),unit);
        return o;
    }

private:
    /// A crack of width w at d metres, not thinner than the mesh can follow but shallower instead.
    F thin(const F& d, const F& w) const { const F q=most(w,F(2.2*step_)); return bell(d/q)*least(F(1),w/q); }
    static GENESIS_LANES F bell(const F& x) { return exp2(x*x*F(-1.4426950409)); }
};

} // namespace genesis::planet
