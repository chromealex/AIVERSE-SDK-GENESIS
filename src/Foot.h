#pragma once
// GENESIS, how wide a thing that stands must be, height by height, and how wide its foot. Nobody gives a proportion: weight, storm, shaking and the ground are asked, from the top down.
//
//   foot::Matter m{press,pull,dense,stiff,weak};  foot::Ground g{9.81,2.5e5,1.22,28,.05};
//   foot::Load loads[]={{12,8000,900},{20,8000,1100}};          // at 12 m and at 20 m: so many kg, so many newtons of storm on them
//   const auto s=foot::stem(m,g,loads,2,20);                    // s.r[i]: half its width at height s.at(i); s.foot: half the width of its foot; s.rise: where the foot begins to spread
//
// What makes it wider downwards:
//   weight      every slice carries all that is above it, itself included; its stuff bears only so much, and heavy worlds make it more
//   storm       pushes at the top and bends the bottom: the moment grows with height squared, for a slim stem it is what counts
//   buckling    a thin one gives way sidewards long before it is crushed
//   sway        the top may move by a hundred-and-fiftieth of the height
//   ground      bears a tenth to a hundredth of what stone bears, and cannot pull: so the foot spreads until the ground bears it, on one side too while the storm leans on it
// What cracks where it is pulled has to be so wide that its own weight holds the storm down: such stems are cones by nature.
#include "DetMath.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace aiverse::genesis::foot {
struct Matter { double press=5e6, pull=0, dense=1900, stiff=6e9; bool weak=true; };      // press, pull: what it may bear all its life, safety taken off; pull 0 and weak: cracks
struct Ground { double G=9.81, bearPa=2.5e5, rho=1.22, stormMps=28, quake=.05; bool sea=false; };      // quake: share of the weight that shaking pushes sidewards with
struct Load { double z=0, kg=0, push=0; };      // at a height; push: newtons sidewards
inline constexpr int kSlices=16;
struct Stem {
    std::array<double,kSlices> r{}; double high=0, foot=0, rise=0, kg=0, footKg=0, sway=0, N=0, M=0, wall=1;      // kg: with the foot; sway: of the top, share of the height; N, M: newtons and newton metres at the ground; wall: how thick against r
    double at(int i) const { return (i+.5)*high/kSlices; }
    /// Half its width at a height, the foot with it.
    double wide(double z) const { if (high<=0) return 0; const double f=std::clamp(z/high*kSlices-.5,0.,double(kSlices-1)); const int i=std::min(int(f),kSlices-2); double v=r[std::size_t(i)]+(r[std::size_t(i+1)]-r[std::size_t(i)])*(f-i); if (z<rise) { const double u=1-std::max(z,0.)/rise; v+=(foot-v)*u*u; } return v; }
};
// GIVEN(foot-soil): what a square metre of ground bears: 250 kPa for firm earth, four times that on bedrock; by rules of builders. The callers say which.
/// least: narrower it may not be, for what runs inside it; wall: how much of its half width is matter, 1: solid. arm: several stems tied to one another at so many metres from their midst
/// (0: it stands alone), panel: from tie to tie. Then the storm presses one and lifts another, and bends each only between two ties.
inline Stem stem(const Matter& m, const Ground& g, const Load* loads, int n, double high, double least=0, double wall=.25, double arm=0, double panel=0) {
    Stem s; s.high=high; s.wall=wall; constexpr double pi=3.14159265358979323846; const double hole=1-wall, a=pi*(1-hole*hole), J=pi/4*(1-hole*hole*hole*hole), dz=high/kSlices; double N=0, F=0, Mall=0;
    const auto storm=[&](double z) { const double v=g.stormMps*(g.sea ? 1 : dmath::pow(std::max(z,3.)/10,.15)); return .5*g.rho*v*v; };
    std::array<double,kSlices> bends{};
    for (int turn=0;turn<2;++turn) { N=F=Mall=0; s.kg=0; double above=least;
        for (int i=kSlices;i-->0;) { const double z=s.at(i), lo=i*dz; double w=0, push=0, more=0; for (int k=0;k<n;++k) if (loads[k].z>=lo && (loads[k].z<lo+dz || i==kSlices-1)) { w+=loads[k].kg*g.G; push+=loads[k].push+g.quake*loads[k].kg*g.G; more+=(loads[k].push+g.quake*loads[k].kg*g.G)*(loads[k].z-lo); }
            double r=std::max({least,above*.7,.02}); const double q=storm(z); double M=0, W=0, f=0, bend=0, axial=0;
            for (int t=0;t<60;++t) { W=a*r*r*dz*m.dense*g.G; f=q*.7*2*r*dz+g.quake*W; M=Mall+F*dz+more+f*dz*.5; const double down=N+w+W; if (arm>0) { bend=(F+push+f)*std::max(panel,dz)*.5; axial=M/(arm*1.2); } else { bend=M; axial=0; }
                const double A=a*r*r, S=J*r*r*r, sigma=(down+axial)/A, tau=bend/S; bool ok; if (m.weak) ok=sigma+tau<=m.press && tau+axial/A<=.9*down/A; else ok=sigma+tau<=m.press && tau+axial/A-down/A<=m.pull;
                // Sidewards: a mast on one foot gives way at pi^2 E I/(4 L^2); a third of that is let on it. It is thinner above, which costs it little, and carries less there.
                const double L=arm>0 ? std::max(panel,dz) : 2*high; if (m.stiff*J*r*r*r*r*(turn && !arm ? 1 : 1)*pi*pi/(L*L)<3*(down+axial)*(arm>0 ? 1 : .45)) ok=false; if (ok) break; r*=1.08; }
            s.r[std::size_t(i)]=r; bends[std::size_t(i)]=bend; above=r; Mall=M; F+=push+f; N+=w+W; s.kg+=W/g.G; }
        double slope=0, moved=0; for (int i=0;i<kSlices;++i) { const double r=s.r[std::size_t(i)]; slope+=bends[std::size_t(i)]/(m.stiff*J*r*r*r*r)*dz*(arm>0 ? .3 : 1); moved+=slope*dz; } s.sway=moved/std::max(high,.1);
        if (turn || s.sway<1/150.) break; least=std::max(least,s.r[0]*dmath::pow(s.sway*150,.25)*.5); { const double k=dmath::pow(s.sway*150,.25); for (auto& r:s.r) r*=k; s.kg*=k*k; N+=s.kg*(1-1/(k*k))*g.G; s.sway=1/150.; } break; }
    s.N=N; s.M=Mall; double B=s.r[0]; const double lift=arm>0 ? Mall/(arm*1.2) : 0, tip=arm>0 ? bends[0] : Mall; for (int t=0;t<80;++t) { const double A=pi*B*B; if ((N+lift)/A+4*tip/(A*B)<=g.bearPa && tip<=.5*N*B) break; B*=1.05; }
    s.foot=B; const double out=B-s.r[0]; s.rise=out*(m.weak ? 1.7 : .8); s.footKg=pi*(B*B+B*s.r[0]+s.r[0]*s.r[0])/3*std::max(s.rise,.1)*.45*m.dense; s.footKg=out>.02*s.r[0] ? s.footKg-a*s.r[0]*s.r[0]*s.rise*m.dense*.45 : 0; s.footKg=std::max(0.,s.footKg); s.kg+=s.footKg; return s; }
} // namespace aiverse::genesis::foot
