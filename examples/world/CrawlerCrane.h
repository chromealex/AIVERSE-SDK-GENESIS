#pragma once
// The front crane of the desert machine (CrawlerForm.h): a carriage on a rail under the brow, a mast of tubes that slide out of each other, a claw of five fingers. While the ramp is
// down it lifts a bundle of scrap at the ramp's foot, brings it up to the hold and takes the next one back; before the ramp shuts it takes hold of the bundle and goes in.
// Arm counts where everything is, without a picture; Settlement.h moves the parts by it. Metres of the machine: x along the nose, z up from the ground.
#include "HamletKit.h"

namespace genesis::world::hamlet::crane {
inline constexpr double kHome=12.0, kOut=14.6, kIn=12.6, kHub=12.3, kGrip=1.72;      // the carriage: shut in, over the ramp's foot, near the hold; the claw's hub when drawn up; from the hub to what it holds
inline constexpr int kTubes=6, kPoses=7;
enum Part { kNone, kCarriage, kTube, kClaw=kTube+kTubes, kScrap };        // kTube + i: the i-th from outside
/// The upper side of the lowered ramp: 14.3 m from its hinge (8, 3.7) down to the ground.
inline double ramp(double x) { return 3.7+.2-(x-8)*.2605; }

struct Arm {
    enum Step { kRest, kDown, kClose, kLift, kCarry, kLay, kOpen, kRise, kBack, kParked };
    double x=kHome, drop=0, grip=1, rest=0, lies=kOut; bool holds=true, met=false; Step step=kParked;
    /// Metres from the hub to the ramp when the claw stands on it.
    static double deep(double x) { return kHub-kGrip-ramp(x); }
    static bool to(double& v, double aim, double by) { v=v<aim ? std::min(v+by,aim) : std::max(v-by,aim); return v==aim; }
    /// `wanted`: the ramp is to be down; `open`: how far it is, 0..1. True while something moves.
    bool go(double dt, bool wanted, double open) {
        if (!met) { met=true; if (wanted && open>=1) { x=kOut; holds=false; grip=.35; lies=kOut; step=kRest; rest=2; } }
        const Arm was=*this; const double slide=.55*dt, fall=1.5*dt, hand=dt/1.1;
        switch (step) {
            case kParked: if (wanted && open>=1) step=kCarry; break;
            case kRest: rest-=dt; if (rest<=0 || !wanted) step=kDown; break;
            case kDown: { const bool a=to(grip,0,hand), b=to(drop,deep(x),fall); if (a && b) step=kClose; break; }
            case kClose: if (to(grip,1,hand)) holds=true, step=kLift; break;
            case kLift: if (to(drop,0,fall)) { step=wanted ? kCarry : kBack; } break;
            case kCarry: if (!wanted) step=kBack; else if (to(x,lies==kOut ? kIn : kOut,slide)) lies=x, step=kLay; break;
            case kLay: if (to(drop,deep(x),fall)) step=kOpen; break;
            case kOpen: if (to(grip,0,hand)) holds=false, step=kRise; break;
            case kRise: { const bool a=to(drop,0,fall), b=to(grip,.35,hand*.4); if (a && b) step=kRest, rest=5; break; }
            case kBack: if (to(x,kHome,slide)) step=kParked; else if (wanted) step=kCarry; break;
        }
        return was.x!=x || was.drop!=drop || was.grip!=grip;
    }
    /// The ramp may shut.
    bool away() const { return step==kParked; }
    int pose() const { return int(std::lround(grip*(kPoses-1))); }
    /// Where a part stands now; it is made with the hub at (0, 0, 0).
    V at(int part) const {
        if (part==kCarriage) return {x,0,0}; if (part>=kTube && part<kClaw) return {x,0,kHub-drop*(part-kTube+1)/kTubes}; if (part==kClaw) return {x,0,kHub-drop};
        return holds ? V{x,0,kHub-drop-kGrip} : V{lies,0,ramp(lies)};
    }
};

inline constexpr Colour kPale{.60,.57,.50,.55}, kSteel{.36,.345,.32,.6}, kBlack{.045,.040,.036,.25};
/// The rail stays where it is.
inline void rail(Mesh& m) {
    m.lit(.45,.05,.8,.3); for (int e:{-1,1}) { m.block({13.35,e*.52,14.62},{2.15,.09,.05},kIron*.5,kMetal); m.block({13.35,e*.52,14.50},{2.15,.03,.10},kIron*.45,kMetal); } for (int i=0;i<5;++i) m.block({11.4+i*.98,0,14.72},{.10,.95,.10},kIron*.35,kRust);
}
inline Form part(int which, int pose=0) {
    Form f; Mesh& m=f.near; m.lit(.65,.04,.65,.3); f.until=2500; f.part=which;
    if (which==kCarriage) {
        m.block({0,0,14.32},{.62,.74,.13},kSteel*.6,kPaint); for (int a:{-1,1}) for (int e:{-1,1}) m.turned({a*.42,e*.66,14.52},{0,double(e),0},{{.13,-.05},{.13,.05},{.05,.08},{0,.08}},14,kIron*.8,kMetal);
        m.turned({0,0,14.2},{0,0,-1},{{.52,0},{.52,.22},{.42,.30},{.42,1.35},{.50,1.42},{.50,1.58},{.38,1.62}},22,kBlack*2.2,kPaint); for (int i=0;i<5;++i) m.turned({0,0,13.72-i*.18},{0,0,-1},{{.42,0},{.455,.02},{.455,.07},{.42,.09}},22,kIron*.7,kMetal);
        for (int e:{-1,1}) { m.pipe({.46*e,.30,14.2},{.46*e,.30,12.75},.045,kBlack,kRubber,8); m.pipe({.30*e,-.46,14.2},{.30*e,-.46,12.9},.06,kSteel*1.2,kMetal,8); } m.block({-.55,0,13.95},{.20,.34,.24},{.30,.17,.07,.3},kPaint);
    } else if (which>=kTube && which<kClaw) {      // the i-th tube, 1.62 m long, its foot at the origin
        const int i=which-kTube; const double r=.35-i*.036; m.turned({0,0,1.62},{0,0,-1},{{r,0},{r,1.50},{r+.028,1.51},{r+.028,1.60},{r*.6,1.62}},18,(i%2 ? kSteel : kPale)*(.95-.05*i),kMetal);
    } else if (which==kClaw) {
        const double g=double(pose)/(kPoses-1); m.turned({0,0,.42},{0,0,-1},{{0,0},{.20,0},{.26,.06},{.26,.22},{.48,.28},{.80,.36},{.84,.42},{.84,.50},{.66,.58},{.40,.60},{.34,.72},{0,.74}},26,kPale,kPaint); m.turned({0,0,.47},{0,0,-1},{{.10,0},{.31,.02},{.31,.16},{.27,.18}},20,kBlack,kMetal);
        for (int i=0;i<5;++i) { const double a=2*planet::kPi*(i+.25)/5, c=std::cos(a), s=std::sin(a); const V out{c,s,0}, side{-s,c,0}, down{0,0,-1}; const auto P=[&](double r, double z) { return out*r+down*z; };
            const double u=(52-33*g)*planet::kPi/180, l=(12-42*g)*planet::kPi/180; const V hip=P(.70,.08), knee=hip+(out*std::sin(u)+down*std::cos(u))*.74, wrist=knee+(out*std::sin((u+l)/2)+down*std::cos((u+l)/2))*.34, tip=wrist+(out*std::sin(l-.25)+down*std::cos(l-.25))*.72;
            const auto bone=[&](V p, V q, double w0, double t, Colour k) { const V d=unit(q-p); m.block((p+q)*.5,{std::sqrt(dot(q-p,q-p))/2+.03,w0,t},k,kPaint,d,side,.02); }; bone(hip,knee,.085,.075,kPale); bone(knee,wrist,.080,.070,kPale*.9); { const V d=unit(tip-wrist), n=unit(cross(side,d)); const double w=.075; const V b0=wrist+side*w+n*.06, b1=wrist-side*w+n*.06, b2=wrist-side*w-n*.06, b3=wrist+side*w-n*.06; const Colour k=kPale*.75; m.quad(b0,b1,tip-side*.03,tip+side*.03,k,kPaint); m.quad(b2,b3,tip+side*.03,tip-side*.03,k,kPaint); m.quad(b1,b2,tip-side*.03,tip-side*.03,k,kPaint); m.quad(b3,b0,tip+side*.03,tip+side*.03,k,kPaint); }
            for (const V& j:{hip,knee}) m.pipe(j-side*.13,j+side*.13,.085,kBlack*1.6,kMetal,12); m.pipe(P(.36,.30),hip+(knee-hip)*.62-(out*.02),.045,kBlack,kMetal,8); m.pipe(P(.36,.30)+(hip+(knee-hip)*.62-P(.36,.30))*.45,hip+(knee-hip)*.62,.028,kPale,kMetal,8); }
    } else {      // a bundle: a barrel of a droid, plates, a bent frame, a wheel
        m.lit(.85,0,.8,.4); m.turned({-.25,0,.34},unit({.95,.25,.12}),{{0,-.42},{.26,-.42},{.31,-.34},{.31,.28},{.27,.34},{.15,.44},{0,.46}},18,{.42,.40,.36,.4},kPaint); m.block({.30,.10,.30},{.34,.42,.05},kRusty*1.4,kRust,unit({.8,.1,.5}),{0,1,0}); m.block({.12,-.30,.46},{.44,.20,.035},{.30,.28,.24,.4},kPaint,unit({.9,.3,-.25}),unit({-.3,.9,0}));
        m.turned({.34,-.10,.62},unit({.3,.5,.8}),{{.13,-.06},{.33,-.07},{.36,0},{.33,.07},{.13,.06}},18,kBlack*1.5,kRubber); m.pipe({-.6,.25,.12},{.55,.38,.82},.035,kSteel,kMetal,7); m.pipe({-.45,-.35,.10},{.50,-.12,.95},.03,{.40,.22,.09,.4},kPaint,7); m.pipe({-.1,.42,.05},{-.35,.05,.88},.028,kSteel,kMetal,7); m.block({-.05,.10,.70},{.20,.16,.12},{.20,.22,.24,.4},kPaint,unit({.7,.6,.2}),unit({-.6,.7,0}));
    }
    return f;
}
} // namespace genesis::world::hamlet::crane
