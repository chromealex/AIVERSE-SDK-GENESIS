#pragma once
// GENESIS mechanics: can the finished body live on its planet? (docs/mechanics.md)
//
// A body plan (BodyPlan.h) is priced by formulas; what a player or a reader sees is a mesh with a
// skeleton and a gait. This header judges numbers measured on that mesh (MorphMeasure.h) against
// the strength of bone and cuticle, the force and power of muscle, the heat a body can make and the
// ground its feet cover. It knows nothing of meshes or plans, so tests feed it living animals.
//
// The rule is deliberately generous: every unknown (how thick the bone inside a leg is, how much of
// a body is flight muscle) takes the best value known in living animals, so `fail` means that no
// known biology holds this body. `strained` means it holds with less reserve than animals keep.
//
//   bone      peak stance force pi/2 x share x weight / duty (Alexander's half sine), compression
//             plus bending of each leg shaft in the pose of the walk clip at mid-stance, against
//             240 MPa (Currey 2002, in Biewener 2005); cuticle 72 MPa (Taylor & Dirks 2012)
//   muscle    joint moments of the same force against the muscle that fits in the leg above the
//             joint, 300 kPa
//   neck,tail the overhanging mass held by the muscle of the section it hangs from
//   stand     the centre of mass over the area the feet cover
//   flight    minimum power of level flight (induced + parasite + profile, Pennycuick) against
//             flight muscle; a glider: its landing speed
//   heat      an endotherm's loss through fur, blubber and air in the coldest month against 7 x
//             basal metabolism (Peterson et al. 1990), and its way to lose heat in the warm one
//   skin      only when the mesh lost over 30 % of a planned section (a warning about the mesher)
//   mass      the weight of the mesh against the mass the plan promised (a warning: the checks above
//             use the weight of the mesh)
//   wind      a storm against the width of the stance (a warning, never a rejection)
//
// Not modelled: impact and gallop, fatigue, tendon elasticity, muscle pennation beyond one factor,
// flapping lift in detail, behaviour (shelter, huddling, migration). Swimmers are weightless here.
#include "BodyPlan.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace aiverse::genesis::mechanics {

inline constexpr double kPi=3.14159265358979323846;

// The planet in SI units.
struct World {
    double g=9.81;            // m/s2
    double airDensity=1.225;  // kg/m3
    double wind=3.3;          // mean wind over land at 10 m, m/s (Earth 3.3, Archer & Jacobson 2005)
    double meanC=15, winterC=15;
};
// Wind at a height: the 1/7 power law, down to the grass.
inline double windAt(const World& w,double height) { return w.wind*std::pow(std::clamp(height,1e-3,10.)/10,1./7); }
inline World world(const bodyplan::Environment& e) {
    const auto f=bodyplan::factors(e);
    World w;
    w.g=9.81*double(f.gravity)/1000;
    w.airDensity=1.225*double(f.density)/1000;
    w.wind=3.3*double(f.wind)/1000;
    w.meanC=double(f.temperature);
    w.winterC=double(f.winter);
    return w;
}

// One rigid piece of a leg between two joints, hip first, measured on the mesh and posed at
// mid-stance. `out`: horizontal distance from the foot to the joint.
struct Shaft {
    double length=0;                    // m
    double area=0;                      // smallest outer cross-section, m2
    double outTop=0, outBottom=0;       // horizontal distance foot -> upper / lower joint, m
    double tilt=0;                      // angle of the shaft from the vertical, rad
    double topArea=0;                   // section at the upper joint, m2 (lever of the muscle)
};
struct Leg {
    double share=0;                     // of the body weight, averaged over the stride
    double duty=.6;                     // part of the stride on the ground
    std::vector<Shaft> shafts;
};
// A faithful mesh keeps mostly 0.8-1 of the planned sections (blended and lofted bodies); less than this is a flaw of the mesher.
inline constexpr double kSkinKept=.7;

// A mass hanging from one section: neck with head and horns, tail.
struct Overhang { double mass=0, arm=0, area=0, depth=0; };   // kg, m, m2, m (full height of the section)

enum class Medium { land, air, water };
enum class Wings { none, flapping, gliding };

struct Body {
    Medium medium=Medium::land;
    Wings wings=Wings::none;
    bool exoskeleton=false, endotherm=true, hydrostatic=false, feathered=false;
    double mass=0;             // of the mesh, kg
    double plannedMass=0;      // of the plan, kg; 0 = unknown
    double volume=0;           // m3
    double skinArea=0;         // without feathers, wings, horns, m2
    double insulation=0;       // fur or feather depth, m
    double blubber=0;          // fat layer of a swimmer, m
    double openShare=0;        // of the mesh columns that never close (a hole in the skin)
    double thinnest=1;         // smallest section of the mesh over the planned one (neck, tail, legs, trunk)
    std::vector<Leg> legs;
    double trunkArea=0;        // section of the trunk at mid-length, m2
    Overhang neck, tail;
    double comHeight=0;        // above the feet, m
    double standMargin=0;      // from the centre of mass to the edge of the feet's area, m; < 0 outside
    double stanceHalfWidth=0;  // m
    double sideArea=0, frontalArea=0;   // m2, without wings
    double wingSpan=0, wingArea=0;      // m, m2 (with the strip of body between the wings)
    double wingRootArea=0;              // section of the wing near its root, m2
};

enum class Verdict { ok, strained, fail };
inline const char* name(Verdict v) { return v==Verdict::ok ? "ok" : v==Verdict::strained ? "strained" : "fail"; }

struct Check {
    std::string id;
    Verdict verdict=Verdict::ok;
    double value=0, limit=0;   // what the body asks for and what it has, in `unit`
    std::string unit, why;
    double margin() const { return value>0 ? limit/value : 1e9; }
};
struct Report {
    Verdict verdict=Verdict::ok;
    std::vector<Check> checks;
    const Check* find(const std::string& id) const {
        for (const auto& c:checks) if (c.id==id) return &c;
        return nullptr;
    }
};

// ---- material -----------------------------------------------------------------------------------
inline constexpr double kBoneStrength=240e6;      // Pa, compressive fracture (Currey 2002)
inline constexpr double kBoneModulus=17.9e9;      // Pa (Taylor & Dirks 2012, human femur)
inline constexpr double kCuticleStrength=72.1e6;  // Pa, whole locust tibia in bending (same)
inline constexpr double kCuticleModulus=3.05e9;   // Pa (same)
// Radius of the bone in a leg against the outer radius of the leg, at most: a shank is bone, tendon
// and skin. An assumption (ours), chosen high. The bone is a tube of r/t 2 (same source), a leg of
// cuticle one of r/t 8 (locust 11, crab 8.3), and is the whole leg.
inline constexpr double kBoneRadius=.7, kBoneHollow=.5, kCuticleHollow=.875;
inline constexpr double kMuscleStress=300e3;      // Pa, peak isometric
inline constexpr double kExtensorShare=.5;        // of the thickest section above a joint
inline constexpr double kPennation=2;             // fibres at an angle: twice the area in the same section

struct Tube { double area, bend, radius; };       // section area m2, section modulus m3, outer radius m
inline Tube tube(double outerArea,bool exo) {
    const double r=std::sqrt(outerArea/kPi)*(exo ? 1 : kBoneRadius), k=exo ? kCuticleHollow : kBoneHollow;
    return {kPi*r*r*(1-k*k),kPi*r*r*r*(1-k*k*k*k)/4,r};
}
// Peak force under one foot over a stance: a half sine whose mean over the stride is share x weight.
inline double peakForce(double weight,double share,double duty) { return kPi/2*share*weight/std::max(duty,.05); }

// Lever of the muscle at a joint: half the thickness of the leg there.
inline double lever(double area) { return std::sqrt(area/kPi); }

struct LegLoad { double stress=0, euler=0, muscle=0, muscleHas=0; };   // Pa, share of buckling load, N, N at the worst joint
inline LegLoad load(const Leg& leg,double weight,double trunkArea,bool exo) {
    LegLoad out;
    const double F=peakForce(weight,leg.share,leg.duty);
    double worst=0, above=trunkArea*.25;   // the hip muscles sit on the trunk
    std::vector<double> pull(leg.shafts.size()+1,0.);
    for (std::size_t i=0;i<leg.shafts.size();++i) {
        const auto& s=leg.shafts[i];
        pull[i]=F*s.outTop/std::max(lever(s.topArea),1e-9);
        const double has=above*kExtensorShare*kPennation*kMuscleStress;
        if (pull[i]/std::max(has,1e-12)>=worst) { worst=pull[i]/std::max(has,1e-12); out.muscle=pull[i]; out.muscleHas=has; }
        above=std::max(above,s.topArea);
    }
    for (std::size_t i=0;i<leg.shafts.size();++i) {
        const auto& s=leg.shafts[i];
        const Tube t=tube(s.area,exo);
        // Muscles that balance the joints press the shaft as well; the force across it bends it.
        const double along=F*std::cos(s.tilt)+std::max(pull[i],pull[i+1]);
        const double bend=F*std::sin(s.tilt)*s.length/2;
        out.stress=std::max(out.stress,along/t.area+bend/t.bend);
        const double I=t.bend*t.radius, E=exo ? kCuticleModulus : kBoneModulus;
        out.euler=std::max(out.euler,along*s.length*s.length/(kPi*kPi*E*I));
    }
    return out;
}

// ---- flight -------------------------------------------------------------------------------------
// Pennycuick's model: induced power with factor 1.1, body drag 0.1, profile power 8.4 / aspect
// ratio of the least induced + parasite power; not slower than the stall at a lift
// coefficient of 1.8 (3 for an insect, whose vortices lift more than a steady wing; Ellington 1984).
struct Flight { double power=0, speed=0, stall=0, beat=0; };
inline Flight flight(double mass,double span,double area,double frontal,const World& w,double lift=1.8) {
    Flight f;
    const double W=mass*w.g, rho=std::max(w.airDensity,1e-6);
    f.stall=std::sqrt(2*W/(rho*area*lift));
    const double A=1.1*W*W/(2*rho*kPi*span*span/4), B=.5*rho*frontal*.1;
    const double vmp=std::pow(A/(3*B),.25);
    const auto ideal=[&](double v) { return A/v+B*v*v*v; };
    const double profile=8.4/(span*span/area)*ideal(vmp);
    f.speed=std::max(vmp,f.stall);
    f.power=ideal(f.speed)+profile;
    f.beat=std::pow(mass,3./8)*std::sqrt(w.g)*std::pow(span,-23./24)*std::pow(area,-1./3)*std::pow(rho,-3./8);
    return f;
}
// What the muscle gives: at most 200 W/kg for minutes, and no more than 57 J/kg a beat; large birds
// beat slowly, which is what limits them. At most 35 % of the body is flight muscle.
inline constexpr double kFlightMuscle=.35, kFlightPower=200, kBeatWork=57;
inline double flightPower(double mass,double beat) { return mass*kFlightMuscle*std::min(kFlightPower,kBeatWork*beat); }

// ---- heat ---------------------------------------------------------------------------------------
inline double basal(double mass) { return 3.4*std::pow(mass,.75); }   // W, Kleiber
inline constexpr double kBodyC=38, kSustained=7;                      // x basal (Peterson et al. 1990)
// The most heat a body makes in the cold, W. Small birds make more than seven times Kleiber's
// basal rate: summit metabolism 0.83 g^0.626 ml O2/min (Swanson & Garland 2009).
inline double sustained(const Body& b) {
    const double all=kSustained*basal(b.mass);
    return b.feathered ? std::max(all,.279*std::pow(1000*b.mass,.626)) : all;
}
// The heat a coat lets through out of the wind, W/K: living mammals 0.91 g^0.56 and birds
// 0.83 g^0.51 ml O2/h/K (Fristoe et al. 2015). The mesh knows the coat only as it is drawn,
// and small animals fluff theirs up thicker than that.
inline double coatConductance(const Body& b) {
    const double g=1000*b.mass;
    return b.feathered ? 4.64e-3*std::pow(g,.51) : 5.09e-3*std::pow(g,.56);
}
// Heat through the skin at still effort, W: tissue, cover and boundary layer in series.
inline double heatLoss(const Body& b,const World& w,double airC,double cover) {
    const double d=6*b.volume/std::max(b.skinArea,1e-9);              // thickness of the body
    double r;
    if (b.medium==Medium::water) r=b.blubber/.2+cover/.04+.002;       // fat 0.2 W/m/K; water carries the rest off
    else {
        const double re=w.airDensity*std::max(windAt(w,d),.2)*d/1.8e-5;
        const double h=.24*std::pow(re,.6)*.025/std::max(d,1e-6)+5;   // forced air + radiation
        r=std::min(.05,.1*d/.2)+cover/.04+1/h;                        // fur 0.04 W/m/K (still air 0.025)
    }
    return b.skinArea*(kBodyC-airC)/r;
}

// ---- verdict ------------------------------------------------------------------------------------
inline Report check(const Body& b,const World& w) {
    Report out;
    const double W=b.mass*w.g;
    // ok from `good` times the demand, strained down to one, fail below (never, when `warn`).
    const auto add=[&](const char* id,double value,double limit,double good,const char* unit,std::string why,bool warn=false) {
        Check c;
        c.id=id; c.value=value; c.limit=limit; c.unit=unit; c.why=std::move(why);
        const double m=c.margin();
        c.verdict=!(m>=1) ? (warn ? Verdict::strained : Verdict::fail) : m<good ? Verdict::strained : Verdict::ok;
        out.verdict=std::max(out.verdict,c.verdict);
        out.checks.push_back(std::move(c));
    };
    const bool stands=b.medium!=Medium::water && !b.legs.empty();
    if (stands) {
        LegLoad bone, muscle;
        double ratio=-1;
        for (const auto& l:b.legs) {
            const auto x=load(l,W,b.trunkArea,b.exoskeleton);
            if (x.stress>bone.stress) bone.stress=x.stress;
            bone.euler=std::max(bone.euler,x.euler);
            const double q=x.muscle/std::max(x.muscleHas,1e-12);
            if (q>ratio) { ratio=q; muscle=x; }
        }
        const double strength=b.exoskeleton ? kCuticleStrength : kBoneStrength;
        add(b.exoskeleton ? "cuticle" : "bone",bone.stress/1e6,strength/1e6,4,"MPa","peak stress in a leg at a walk; a gallop doubles it and animals keep a factor of two on top");
        add("buckling",bone.euler,1,2,"","load on the leg's thinnest piece against its Euler load");
        add("muscle",muscle.muscle,muscle.muscleHas,1.5,"N","force the worst leg joint needs at a walk against the muscle that fits above it");
        // A body may lean or shift its feet: outside by more than half its height it cannot.
        const double lean=std::max(-b.standMargin,0.)/std::max(b.comHeight,1e-9);
        add("stand",lean,.5,b.legs.size()>2 ? 1e6 : 2,"","how far the centre of mass hangs outside the feet, in its own height");
        const double storm=5*windAt(w,b.comHeight);
        add("wind",.5*w.airDensity*storm*storm*b.sideArea*b.comHeight,W*std::max(b.stanceHalfWidth,1e-9),1,"N m",
            "a storm of five times the mean wind from the side against the width of the stance",true);
    }
    if (b.medium!=Medium::water && !b.hydrostatic)
        for (const auto* o:{&b.neck,&b.tail}) {
            if (o->mass<=0 || o->arm<=0) continue;
            add(o==&b.neck ? "neck" : "tail",o->mass*w.g*o->arm/std::max(o->depth/2,1e-9),o->area*.35*kMuscleStress,2,"N",
                o==&b.neck ? "pull of the neck muscles that hold the head up" : "pull of the muscles that hold the tail up");
        }
    if (b.wings==Wings::flapping && b.wingArea>0) {
        const auto f=flight(b.mass,b.wingSpan,b.wingArea,b.frontalArea,w,b.exoskeleton ? 3 : 1.8);
        char why[160];
        std::snprintf(why,sizeof why,"least power of level flight, at %.1f m/s, against 35 %% of the body as flight muscle beating at %.1f Hz",f.speed,f.beat);
        add("flight",f.power,flightPower(b.mass,f.beat),2.5,"W",why);   // Argentavis, 70 kg, has 1.9: it soared
        add("headwind",w.wind,f.speed*1.3,1,"m/s","mean wind against the bird's cruising speed",true);
        if (!b.exoskeleton && b.wingRootArea>0) {
            // Each wing lifts the whole weight in a downstroke of load factor two, centred at 0.42 of the half span.
            const Tube t=tube(b.wingRootArea,false);
            add("wing",W*.42*b.wingSpan/2/t.bend/1e6,kBoneStrength/1e6,2,"MPa","bending of the wing bone near its root in a downstroke");
        }
    }
    if (b.wings==Wings::gliding && b.wingArea>0) {
        // Flying squirrels land at 6-10 m/s; the limit is our judgement.
        const double v=std::sqrt(2*W/(w.airDensity*b.wingArea*1.8));
        add("glide",v,20,1.7,"m/s","slowest glide, which is the landing speed");
    }
    if (b.endotherm && b.skinArea>0) {
        const double B=basal(b.mass);
        const bool wet=b.medium==Medium::water;
        double cold=heatLoss(b,w,wet ? std::max(w.winterC,-2.) : w.winterC,b.insulation);
        if (!wet && b.insulation>0) cold=std::min(cold,coatConductance(b)*(kBodyC-w.winterC));
        add("cold",std::max(cold,0.),sustained(b),2,"W","heat lost in the coldest month against seven times the basal metabolism");
        // Warm month: twice the basal heat has to leave through a thin coat, up to twice basal by evaporation.
        const double warm=2*w.meanC-w.winterC;
        const double dry=heatLoss(b,w,warm,b.medium==Medium::water ? b.insulation : std::min(b.insulation,.003));
        add("heat",std::max(2*B-dry,0.),2*B,b.medium==Medium::water ? 1 : 1.2,"W","heat left to evaporate in the warmest month against what water can carry off");
    }
    if (b.plannedMass>0 && b.mass>0) {
        const double off=std::max(b.mass/b.plannedMass,b.plannedMass/b.mass);
        add("mass",off,1.5,1,"x","weight of the mesh against the mass of the plan",true);
    }
    if (b.thinnest<kSkinKept)
        add("skin",kSkinKept,b.thinnest,1,"","the mesh is much thinner than its plan somewhere: a flaw of the mesh, the planned section is judged there",true);
    add("closed",b.openShare,.05,2,"","share of the body where the skin does not close");
    return out;
}

inline std::string num(double v) {
    char s[32];
    std::snprintf(s,sizeof s,"%.4g",std::isfinite(v) ? std::clamp(v,-1e30,1e30) : 1e30);
    return s;
}
inline std::string json(const Report& r,const Body& b) {
    std::string s="{\"version\":\"genesis-mechanics/1\",\"verdict\":\""+std::string(name(r.verdict))+"\",\"massKg\":"+num(b.mass)+
        ",\"plannedMassKg\":"+num(b.plannedMass)+",\"checks\":[";
    for (std::size_t i=0;i<r.checks.size();++i) {
        const auto& c=r.checks[i];
        s+=std::string(i ? "," : "")+"{\"id\":\""+c.id+"\",\"verdict\":\""+name(c.verdict)+"\",\"value\":"+num(c.value)+
           ",\"limit\":"+num(c.limit)+",\"unit\":\""+c.unit+"\",\"why\":\""+c.why+"\"}";
    }
    return s+"]}";
}
} // namespace aiverse::genesis::mechanics
