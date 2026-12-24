#pragma once
// Several stars and moons: the orbits a planet or a moon can keep and the light
// it gets there. Pure geometry and celestial mechanics; Exoplanet.h feeds the
// results into the same climate, air and life as on every planet.
//
//   orbit      a companion star closer in than the planet is circled together
//              with the first star (circumbinary, P-type); one further out
//              circles the planet's own star (S-type)
//   stability  critical orbits of Holman & Wiegert (1999) for coplanar
//              prograde planets, mu = share of the perturbing star
//   light      orbit means of 1/r^2 for every star, and the brightest and
//              faintest moments by geometry; the zone edges of a mixed light
//              are weighted by each star's share (Haghighipour & Kaltenegger 2013)
//   activity   stars closer than a 10 day orbit turn with it (Lurie et al. 2017)
//              and stay active: Rossby number from Wright et al. (2011)
//   moon       stays inside 0.4895 (1 - 1.0305 e_p - 0.2738 e_m) of the Hill radius
//              (Domingos et al. 2006; retrograde 0.9309 (1 - 1.0764 e_p - 0.9812 e_m))
//              and outside the fluid Roche limit; tides give it a longest life
//              (Barnes & O'Brien 2002)
//   moonlight  the planet's reflected light and its heat at the moon, the
//              starlight lost in its shadow (as in Heller & Barnes 2013), its
//              own glow while young (Heller & Barnes 2015)
//
// Not modelled: mutual inclinations (Kozai cycles), mean-motion resonances,
// eclipses between the stars, radiation belts, heat from a tilted moon's tides.
// Doubles with DetMath only: same bits everywhere.
#include "DetMath.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace aiverse::genesis::exoplanet::orbits {
namespace ref {
inline constexpr const char* holman99="Holman & Wiegert 1999, AJ 117, 621: long-term stability of planets in binary systems";
inline constexpr const char* haghighipour13="Haghighipour & Kaltenegger 2013, ApJ 777, 166: the habitable zone of binary stars, each star weighted by its spectrum";
inline constexpr const char* eggl12="Eggl et al. 2012, ApJ 752, 74: permanently, extended and averaged habitable zones in binary stars";
inline constexpr const char* moriwaki04="Moriwaki & Nakagawa 2004, ApJ 609, 1065: forced eccentricity of circumbinary orbits";
inline constexpr const char* heppenheimer78="Heppenheimer 1978, A&A 65, 421: forced eccentricity of planets around one star of a binary";
inline constexpr const char* lurie17="Lurie et al. 2017, AJ 154, 250: 79 % of Kepler eclipsing binaries under 10 days are synchronized";
inline constexpr const char* wright11="Wright et al. 2011, ApJ 743, 48: X-ray activity, Rossby number and convective turnover time";
inline constexpr const char* domingos06="Domingos, Winter & Yokoyama 2006, MNRAS 373, 1227: stable satellites around extrasolar giant planets";
inline constexpr const char* barnes02="Barnes & O'Brien 2002, ApJ 575, 1087: how long tides let a planet keep a moon";
inline constexpr const char* heller13="Heller & Barnes 2013, Astrobiology 13, 18: exomoon habitability constrained by illumination and tidal heating";
inline constexpr const char* heller15="Heller & Barnes 2015, Int. J. Astrobiology 14, 335: runaway greenhouse on exomoons from hot young giant planets";
inline constexpr const char* burrows01="Burrows et al. 2001, Rev. Mod. Phys. 73, 719: cooling of giant planets and brown dwarfs, L ~ t^-1.3";
inline constexpr const char* li18="Li et al. 2018, Nature Communications 9, 3709: Jupiter's internal heat 7.49 W/m2 and Bond albedo 0.50";
inline constexpr const char* chen17="Chen & Kipping 2017, ApJ 834, 17: probabilistic mass-radius relation";
}

inline constexpr double pi=3.14159265358979323846, G=6.674e-11;
inline constexpr double auM=1.495978707e11, earthM=6.371e6, earthKg=5.972e24, sunKg=1.989e30, sunW=3.828e26, sigma=5.670374419e-8;

// ---- stars ------------------------------------------------------------------------
// Critical semi-major axis over the binary's (Holman & Wiegert 1999, eqs 1 and 3).
// S-type: the largest stable orbit round one star, mu = the other star's share of
// the mass. P-type: the smallest stable orbit round both, mu = the lighter star's.
inline double criticalInside(double mu,double e) { return std::max(0.0,0.464-0.380*mu-0.631*e+0.586*mu*e+0.150*e*e-0.198*mu*e*e); }
inline double criticalAround(double mu,double e) {
    return 1.60+5.10*e-2.22*e*e+4.12*mu-4.27*e*mu-5.09*mu*mu+4.61*e*e*mu*mu;
}
// Their fit is good to several per cent and leaves out resonances: an orbit is
// called unstable only when it is more than this past the limit.
inline constexpr double stabilityDoubt=0.10;

// A star as the planet sees it. `weight`: the orbit mean of (1 AU / r)^2 for a
// circular orbit of the planet.
struct Body { double mass=1, a=0, e=0; bool inner=false; double meanR2=0, weight=1; };

// Lays out the stars: bodies[0] is the first star. `a` of the others is the
// orbit against everything inside it. Fills inner, meanR2 and weight for a planet at `aAU`.
// Returns the mass the planet circles.
inline double centralMass(std::vector<Body>& v,double aAU) {
    std::vector<std::size_t> in;
    for (std::size_t i=1;i<v.size();++i) { v[i].inner=v[i].a<aAU; if (v[i].inner) in.push_back(i); }
    std::stable_sort(in.begin(),in.end(),[&](auto x,auto y) { return v[x].a<v[y].a; });
    double M=v[0].mass;
    std::vector<std::size_t> group{0};
    for (auto i : in) {
        const double m=v[i].mass, near=v[i].a*m/(M+m), far=v[i].a*M/(M+m), wide=1+1.5*v[i].e*v[i].e;
        for (auto j : group) v[j].meanR2+=near*near*wide;      // the inner group swings round the common centre
        v[i].meanR2=far*far*wide;
        group.push_back(i);
        M+=m;
    }
    return M;
}
inline void weigh(std::vector<Body>& v,double aAU) {
    for (std::size_t i=0;i<v.size();++i) {
        auto& b=v[i];
        // Two circular coplanar orbits: the mean of 1/r^2 is 1/|A^2 - a^2|.
        if (i==0 || b.inner) b.weight=1/std::max(aAU*aAU-b.meanR2,1e-9);
        else b.weight=1/(b.a*b.a*std::sqrt(1-b.e*b.e))/std::max(1-aAU*aAU/(b.a*b.a),0.05);
    }
}
// How far the planet is inside its stable room: a_crit / a for a star outside,
// a / a_crit for one inside; the smallest counts. Above 1: stable. 0: one star, nothing to check.
struct Room { double ratio=0; int star=-1; double criticalAU=0; bool around=false; };
inline Room room(const std::vector<Body>& v,double aAU,double central) {
    Room r;
    double inside=v[0].mass;
    std::vector<std::size_t> order;
    for (std::size_t i=1;i<v.size();++i) order.push_back(i);
    std::stable_sort(order.begin(),order.end(),[&](auto x,auto y) { return v[x].a<v[y].a; });
    for (auto i : order) {
        const auto& b=v[i];
        double crit, ratio;
        if (b.inner) {
            crit=b.a*criticalAround(std::min(b.mass,inside)/(b.mass+inside),b.e);
            ratio=aAU/crit;
            inside+=b.mass;
        } else {
            crit=b.a*criticalInside(b.mass/(b.mass+central),b.e);
            ratio=crit/aAU;
        }
        if (r.star<0 || ratio<r.ratio) r={ratio,int(i),crit,b.inner};
    }
    return r;
}
// The eccentricity the other star forces on an orbit that started circular (secular theory, lowest order).
inline double forced(const std::vector<Body>& v,double aAU) {
    double s=0, inside=v[0].mass;
    for (std::size_t i=1;i<v.size();++i) {
        const auto& b=v[i];
        if (b.inner) { s=std::max(s,1.25*std::fabs(inside-b.mass)/(inside+b.mass)*b.a/aAU*b.e); inside+=b.mass; }
        else s=std::max(s,1.25*aAU/b.a*b.e/(1-b.e*b.e));
    }
    return std::min(s,0.9);
}
// The faintest and the brightest moment, in the units of lum: every phase of the
// closest pair against the planet at its nearest and farthest, stars further out at their extremes.
struct Swing { double low=0, high=0; };
inline Swing swing(const std::vector<Body>& v,const std::vector<double>& lum,double aAU,double e) {
    Swing s;
    double outLow=0, outHigh=0, inside=v[0].mass;
    int pair=-1;
    const double q=aAU*(1-e), Q=aAU*(1+e);
    for (std::size_t i=1;i<v.size();++i) {
        const auto& b=v[i];
        if (b.inner) { if (pair<0 || b.a>v[std::size_t(pair)].a) pair=int(i); continue; }
        const double nearest=std::max(b.a*(1-b.e)-Q,0.01*b.a), furthest=b.a*(1+b.e)+Q;
        outLow+=lum[i]/(furthest*furthest); outHigh+=lum[i]/(nearest*nearest);
    }
    double together=lum[0];
    for (std::size_t i=1;i<v.size();++i) if (v[i].inner && int(i)!=pair) { together+=lum[i]; inside+=v[i].mass; }
    double low=together/(Q*Q), high=together/(q*q);
    if (pair>=0) {
        const auto& b=v[std::size_t(pair)];
        const double near=b.mass/(inside+b.mass), far=1-near;
        low=1e300; high=0;
        for (double r : {q,Q}) for (double d : {b.a*(1-b.e),b.a*(1+b.e)}) for (int k=0;k<=64;++k) {
            const double c=-1+k/32.0;                       // cosine between the planet and the companion
            const double x=d*near, y=d*far;
            const double f=together/(r*r+x*x+2*r*x*c)+lum[std::size_t(pair)]/(r*r+y*y-2*r*y*c);
            low=std::min(low,f); high=std::max(high,f);
        }
    }
    s.low=low+outLow; s.high=high+outHigh;
    return s;
}

// Orbital period of a companion (days) against `inside` solar masses within its orbit.
inline double periodDays(double aAU,double massSun) { return 365.25*std::sqrt(aAU*aAU*aAU/massSun); }
// The steady activity of a star whose spin tides hold to its orbit: saturated below
// Rossby 0.13, then a power law. Its slope, 1.8 instead of the X-ray's 2.7, takes the Sun
// at 26 days to the level this model gives it today (xuvNow: the EUV falls slower than the X-ray).
inline constexpr double synchronousDays=10;
inline double turnoverDays(double massSun) {
    const double x=dmath::log(std::clamp(massSun,0.09,1.36))/2.302585092994046;
    return dmath::exp(2.302585092994046*(1.16-1.49*x-0.54*x*x));
}
inline double activityFloor(double massSun,double spinDays) {
    const double ro=spinDays/turnoverDays(massSun)/0.13;
    return ro<=1 ? 1 : dmath::pow(ro,-1.79);
}

// ---- moons ------------------------------------------------------------------------
// A planet's radius from its mass when it is not measured (Earth units).
inline double radiusOf(double mass) {
    if (mass<2.04) return 1.008*dmath::pow(mass,0.279);
    if (mass<132) return 0.808*dmath::pow(mass,0.589);
    return 17.74*dmath::pow(mass,-0.044);
}
// The heat a planet still has from its birth (W): Jupiter's 7.49 W/m2 today, fading as
// t^-1.3; with mass^1.77, which joins Jupiter to the published cooling law of 10 Jupiter
// masses at 1 Gyr (Burrows et al. 2001). Saturn comes out 0.6 of measured, Neptune 0.8.
inline double glowW(double massEarth,double ageGyr) {
    return 4.6e17*dmath::pow(massEarth/317.8,1.77)*dmath::pow(std::max(ageGyr,0.01)/4.57,-1.3);
}
inline double hillM(double aAU,double hostEarth,double starSun) {
    return aAU*auM*std::cbrt(hostEarth*earthKg/(3*starSun*sunKg));
}
inline double farthestM(double hill,double ePlanet,double eMoon,bool retrograde) {
    return hill*std::max(0.0,retrograde ? 0.9309*(1-1.0764*ePlanet-0.9812*eMoon) : 0.4895*(1-1.0305*ePlanet-0.2738*eMoon));
}
inline double rocheM(double hostEarth,double moonEarth,double moonRadiusM) { return 2.44*moonRadiusM*std::cbrt(hostEarth/moonEarth); }
// The longest a moon can last between the planet and its farthest stable orbit (Gyr):
// Barnes & O'Brien (2002) eq 8. Q / k2 = 1e5 / 0.51 for giants, 100 / 0.3 for rock.
inline double lifeGyr(double hostEarth,double hostRadiusM,double moonEarth,double farthest) {
    const bool giant=hostEarth>10;
    const double k=giant ? 0.51/1e5 : 0.3/100, r2=hostRadiusM*hostRadiusM;
    return 2.0/13*dmath::pow(farthest,6.5)/(3*k*r2*r2*hostRadiusM*moonEarth*earthKg)*std::sqrt(hostEarth*earthKg/G)/3.15576e16;
}
// Share of the starlight a moon loses in its planet's shadow, over a year of the
// planet: the planet's disc hides the star for asin(sqrt(R^2 - h^2) / sqrt(d^2 - h^2)) / pi of an
// orbit, h = d |sin b|, sin b = sin(tilt) sin(phase).
inline double eclipsed(double hostRadiusM,double d,double tiltDeg) {
    double t=std::fmod(std::fabs(tiltDeg),180.0);
    if (t>90) t=180-t;
    const double tilt=dmath::sin(t*pi/180);
    double s=0;
    const int n=720;
    for (int i=0;i<n;++i) {
        const double b=tilt*dmath::sin(2*pi*(i+0.5)/n), h2=d*d*b*b, in=hostRadiusM*hostRadiusM-h2;
        if (in<=0) continue;
        const double x=std::sqrt(std::min(1.0,in/(d*d-h2)));
        s+=dmath::atan2(x,std::sqrt(std::max(0.0,1-x*x)))/pi;
    }
    return s/n;
}
// The planet's reflected light on the moon's disc over the starlight on it: a Lambert sphere,
// geometric albedo 2/3 A, the phase averaged round the orbit (4 / pi^2).
inline double reflected(double albedo,double hostRadiusM,double d) { return 8/(3*pi*pi)*albedo*(hostRadiusM/d)*(hostRadiusM/d); }
// The heat of the planet per m^2 of the moon's whole surface: what it takes from the star
// (starW W/m2) and `innerW` of its own, sent out evenly.
inline double heatW(double albedo,double starW,double innerW,double hostRadiusM,double d) {
    const double out=starW*(1-albedo)/4+innerW/(4*pi*hostRadiusM*hostRadiusM);
    return out*(hostRadiusM/d)*(hostRadiusM/d)/4;
}
} // namespace aiverse::genesis::exoplanet::orbits
