#pragma once
// Running water: the bed that a river makes for itself. Whoever has a river (Vistas.h) says where its middle line runs and how wide the bed is, and gets
// the height of the ground there. No line of the water is drawn: the bed is worked out as a relief and the water stands wherever that lies under
// its level, so its edge, its islands and its backwaters are as torn as the ground is.
//
//   in one bed    the stream swings from side to side in its bed, deep on the outside of a bend under a cut bank, shallow on the inside over a bar of
//                 gravel; between two bends it runs thin over a riffle, wider there and broken by islands
//   in arms       stones, more than the river can carry: arms of every width that part and join round bars shaped as lenses
//   up close      every size of a wave down to the step of the mesh; far off the arms keep the width of a texel, so that no thread breaks into beads
//
// Lengths are metres, heights count from the level of the water. No renderer here.
#include "Tile.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace genesis::planet {

/// Numbers and noise on a plane, for everything that draws land in metres.
struct Waves {
    static double ramp(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    static double line(double a, double b, double x) { return std::clamp((x-a)/(b-a),0.,1.); }
    static double mix(double a, double b, double t) { return a+(b-a)*t; }
    static std::uint32_t hash(int x, int y, std::uint32_t s) {
        std::uint32_t h=s*0x9E3779B1u^std::uint32_t(x)*0x85EBCA77u; h^=h>>15; h=(h^std::uint32_t(y))*0xC2B2AE3Du; h^=h>>13; h*=0x27D4EB2Fu; return h^h>>16;
    }
    struct Turns { double c[89], s[89]; Turns() { for (int i=0;i<89;++i) c[i]=std::cos(double(i)*.0706), s[i]=std::sin(double(i)*.0706); } };
    inline static const Turns turns_{};                          // sines are dearer than all the rest of a wave
    /// Gradient noise on the plane, about -1..1, waves of `l` metres.
    static double wave(double x, double y, double l, std::uint32_t s) {
        const std::uint32_t way=s%89u; const double c=turns_.c[way], q=turns_.s[way], was=x; x=(was*c-y*q)/l+.37; y=(was*q+y*c)/l+.71;
        const double fx=std::floor(x), fy=std::floor(y), u=x-fx, w=y-fy;
        const auto corner=[&](int i, int j) { const std::uint32_t h=hash(int(fx)+i,int(fy)+j,s); return ((h&0xffffu)/32767.5-1)*(u-i)+((h>>16)/32767.5-1)*(w-j); };
        const auto fade=[](double t) { return t*t*t*(t*(t*6-15)+10); };
        return mix(mix(corner(0,0),corner(1,0),fade(u)),mix(corner(0,1),corner(1,1),fade(u)),fade(w))*1.5;
    }
    static double seen(double l, double step) { return ramp(1.9,3.6,l/step); }
    /// A wave as far as a mesh can carry it.
    static double fine(double x, double y, double l, std::uint32_t s, double step) { const double on=seen(l,step); return on>0 ? on*wave(x,y,l,s) : 0; }
};

struct Rivers : Waves {
    /// Where a point lies to the middle line of a river.
    struct Guide {
        double way=0;                       // metres to the line, plus on its left
        double bend=0;                      // -1..1: the outside of the bend lies on the side of this sign
        double rx=1, ry=0;                  // the way the water runs, a unit vector
    };
    struct Bed {
        double height=1e9;                  // of the ground over the water; below 0 it is under it
        double inside=0;                    // 1: the river has made this ground, 0: the land has it
        double washed=0, gravel=0;          // how often it is flooded: nothing roots there; pebbles
        double run=0, rx=1, ry=0;           // how fast the water runs, 0..1, and where to
        double riffle=0, sand=0;                    // it breaks over the stones, 0..1
    };

    /// How deep a stream `half` metres to each side is where it is deepest: a brook to the knee, a river of a hundred metres two men.
    static double depth(double half) { return std::clamp(.21*std::sqrt(half),.18,3.2); }

    /// Where a river has shrunk to nothing its bed has given way to the land.
    static double begins(double full) { return ramp(.03,.40,full); }
    /// One stream in a bed that reaches `half` metres to each side of the line. `full`: how much of the river is left, 0..1; towards its ends it is but a brook.
    /// `calm`: 0 a mountain stream among gravel, 1 a slow river of the plain that fills its bed, sand inside its bends, steep green banks outside.
    /// `size`: metres, the same all along the river, by which its bends, bars and torn edges are laid out where `half` itself changes on the way; 0: `half`.
    static Bed stream(const Guide& g, double x, double y, double half, double full, std::uint32_t s, double step, double calm=0, double size=0) {
        if (size<=0) size=half;
        Bed o; const double u=g.way/half, far=std::fabs(u); if (far>6 || full<=0 || step>half*4) return o;
        // Where in its bed the water runs: to the outside of a bend, in the straights now left, now right.
        const double swing=std::clamp(.45*g.bend+2.0*wave(x,y,size*6.2,s+161),-1.,1.), at=mix(.50,.38,calm)*swing;
        const double thin=ramp(.0,.42,wave(x,y,size*5.5,s+162))*(1-.7*std::fabs(swing))*(1-.3*calm), narrow=(mix(.37,.56,calm)+mix(.17,.30,calm)*wave(x,y,size*3.4,s+163)+.07*fine(x,y,size*1.3,s+178,step)+.16*thin)*mix(.18,1,full);
        const double b=std::max(std::min(narrow,1.02-std::fabs(at)),step*.75/half), d=std::fabs(u-at), side=u>at ? 1 : -1;
        const double nibbled=.055*half*wave(x,y,size*.8,s+179)+.026*half*fine(x,y,size*.30,s+180,step)+.8*fine(x,y,8,s+181,step)+.38*fine(x,y,3,s+182,step)+.15*fine(x,y,1.1,s+183,step), edge=(d-b)*half+nibbled;       // metres from the stream, plus on dry ground
        const double deep=depth(half)*mix(1.45,.42,thin), outer=ramp(mix(.05,-.60,calm),mix(.75,.25,calm),side*swing);
        double h=edge<0 ? deep*(std::pow(std::max(1+edge/(b*half),0.),mix(1.6,3.2,outer))-1) : 0;
        if (edge>0) {
            const double top=.55+.35*std::min(half/40,1.5), bar=top*(1-std::exp(-edge*.045/top));
            h=mix(bar,1.5*ramp(-.2,2.2,edge)+.05*edge,outer);
        }
        // Bars thrown up in the middle of a riffle, hollows left behind on the bars, the pebbles themselves.
        const double still=ramp(-deep*1.1,-deep*.3,h), loose=1-.75*outer;
        h+=still*loose*(1-.35*calm)*(depth(half)*(1.7*thin*wave(x,y,size*.95,s+164)*seen(size*.95,step)+.55*fine(x,y,size*.40,s+165,step))+.17*fine(x,y,11,s+166,step));
        h+=(.075*fine(x,y,4.3,s+167,step)+.034*fine(x,y,1.7,s+168,step)+.016*fine(x,y,.62,s+169,step)+.007*fine(x,y,.21,s+170,step))*(.35+.65*still);
        // The bank, where the bed ends: slumped here, steep there, never a line.
        const double torn=(.13*wave(x,y,size*1.9,s+171)+.05*fine(x,y,size*.6,s+172,step))*half+.9*fine(x,y,9,s+173,step)+.35*fine(x,y,2.8,s+174,step)+.12*fine(x,y,.9,s+175,step), out=(far-1)*half+torn;
        o.inside=begins(full)*(1-ramp(-1.2-half*.05*(1-outer),2.5+half*.55*(1-outer)+step,out)); o.height=h;
        o.washed=ramp(1.05,.35,h+.16*fine(x,y,7,s+176,step)+.09*fine(x,y,1.9,s+177,step))*o.inside; o.gravel=o.inside*ramp(1.6,.5,h)*(1-.6*outer*ramp(0,.5,h)); o.sand=calm;
        o.run=h<.1 ? mix(.45,1,std::max(thin,ramp(.5,.0,d/b)))*ramp(1.15,.7,d/b) : 0; o.rx=g.rx; o.ry=g.ry; o.riffle=thin*ramp(-deep*1.3,-.05,h)*ramp(.10,-.02,h);
        return o;
    }

    /// Many arms in a floor of stones `half` metres to each side; `a` runs down the valley, `b` across it from its middle. `slope`: how the middle line leans.
    static Bed arms(double a, double b, double half, double full, std::uint32_t s, double step) {
        Bed o; const double torn=.55*half*wave(a,0,1300,s+121)+.13*half*wave(a,b,150,s+122)+5*fine(a,b,38,s+123,step)+1.6*fine(a,b,9,s+124,step)+.5*fine(a,b,2.7,s+125,step), out=std::fabs(b)-half-torn;
        if (out>70 || full<=0) return o;
        o.inside=begins(full)*(1-ramp(-10,34,out)); double h=1e9, run=0, lean=0, wide=1, thin=0;
        for (int k=0;k<9;++k) {
            const std::uint32_t q=hash(k,13,s); const auto part=[&](int n) { return ((q>>(n*6))&63)/63.; }; const bool main=k<2;
            const double own=main ? 8+6*part(4) : k<5 ? 3+3.5*part(4) : 1.3+1.6*part(4); if (!main && step>own*2.2) continue; if (step>own*7) continue;
            // Each arm swells and shrinks on its way, a small one runs dry for a while; its bends are as long as it is wide.
            const double swell=.5+.5*wave(a,k*555.,190+150*part(3),s+130)*1.5, w=own*(main ? .55+.95*std::clamp(swell,0.,1.) : 1.7*ramp(.18,.95,swell))*full; if (w<.3) continue;
            const double l=560+460*part(0), sway=half*(.62+.40*part(1)), at0=half*(part(2)-.5)*1.25, bends=own<4 ? 74 : 150, e=2;
            const auto line=[&](double p) { return at0+sway*(.80*wave(p,k*777.,l,s+129)+.36*wave(p,k*777.+300,l*.37,s+131))+own*(1.9*wave(p,k*333.,bends,s+132)+.55*wave(p,k*333.+90,bends*.33,s+133)); };
            const double y0=line(a), t=(line(a+e)-y0)/e, g=std::sqrt(1+t*t), off=(b-y0)/g, d=std::fabs(off), reach=std::max(w,step*.75);
            const double shallow=ramp(.05,.5,wave(a,k*911.,90,s+134)), deep=depth(w)*1.25*mix(1.2,.5,shallow), bank=(off>0 ? 1 : -1)*wave(a,k*431.,bends*.8,s+135);
            const double z=(d<reach ? deep*((d/reach)*(d/reach)-1) : (d-reach)*mix(.045,.26,ramp(-.1,.5,bank)))+1.8*ramp(1.4,.3,w);     // one that runs dry leaves the ground little by little
            // Two arms that meet flow into each other over a shared bed.
            const double soft=.22, m=std::clamp(.5+.5*(h-z)/soft,0.,1.); if (z<h) { run=ramp(1.1,.55,d/reach); lean=t/g; wide=1/g; thin=shallow; } h=h>1e8 ? z : mix(h,z,m)-soft*m*(1-m);
        }
        if (h>1e8) h=3;
        // Bars: lenses as long as the arms leave them, grown over the oldest and highest; chutes across them that hold water after a flood.
        const double top=.75+.65*wave(a/3.2,b,46,s+136)+.30*wave(a/2.4,b,17,s+137)*seen(17,step); h=h<0 ? h : top*(1-std::exp(-h/std::max(top,.12)));
        const double calm=ramp(-.7,-.12,h); h+=calm*(.20*fine(a/2.2,b,9,s+138,step)-.05+.085*fine(a,b,4.1,s+139,step))+(.040*fine(a,b,1.7,s+140,step)+.018*fine(a,b,.62,s+141,step)+.008*fine(a,b,.21,s+142,step))*(.35+.65*calm);
        o.height=h; o.washed=ramp(1.25,.75,h+.22*fine(a,b,7,s+143,step))*o.inside; o.gravel=ramp(14,-4,out)*ramp(1.7,1.0,h);
        o.run=h<.1 ? .45+.55*run : 0; o.rx=wide; o.ry=lean; o.riffle=thin*ramp(-.75,-.05,h)*ramp(.08,-.02,h);
        return o;
    }

    /// Boulders that no flood has moved, one place in a square of kRock metres. In the water they stand far apart.
    static constexpr double kRock=11;
    struct Rock { double x=0, y=0, r=0; };
    static bool rock(int i, int j, std::uint32_t s, Rock& o) {
        const std::uint32_t h=hash(i,j,s+191), g=hash(j,i,s+192); if ((h&255u)>46u) return false; const double t=((h>>8)&1023)/1023.;
        o.r=.28/std::sqrt(1-.93*t); o.x=(i+.15+.7*((g&0xffff)/65535.))*kRock; o.y=(j+.15+.7*((g>>16)/65535.))*kRock; return true;
    }
    /// White water round the boulders at a point: a collar before each, two arms and a tail behind it. (rx, ry): the way the water runs; `deep`: how deep it is there.
    static double wake(double x, double y, double rx, double ry, double deep, std::uint32_t s) {
        double froth=0; const int i0=int(std::floor(x/kRock)), j0=int(std::floor(y/kRock));
        for (int j=j0-1;j<=j0+1;++j) for (int i=i0-1;i<=i0+1;++i) if (Rock o; rock(i,j,s,o) && deep<o.r*.9) {      // one that lies deeper is not seen
            const double a=((x-o.x)*rx+(y-o.y)*ry)/o.r, b=((y-o.y)*rx-(x-o.x)*ry)/o.r; if (a<-2.5 || a>9 || std::fabs(b)>5) continue;
            const double torn=.35*wave(x,y,o.r*.8,s+193)+.25*wave(x,y,o.r*.3,s+194), r=std::hypot(a,b), arm=std::fabs(b)-(.85+.30*std::max(a,0.));
            const double much=ramp(.9,.6,deep/o.r); froth=std::max({froth,much*ramp(.42,.05,std::fabs(r-1.12)+.4*torn)*ramp(.4,-.6,a)*.9,a>0 ? much*ramp(.42,.03,std::fabs(arm+torn*.5))*ramp(8,.5,a)*.75 : 0.,a>0 ? much*ramp(1,.2,std::fabs(b)+torn)*ramp(4.2,.8,a)*.6 : 0.});
        }
        return froth;
    }
};

} // namespace genesis::planet
